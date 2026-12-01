#pragma once
#include <QDateTime>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QObject>
#include <QTimer>
#include <filesystem>
#include <functional>
#include <utility>

/**
 * Calls onChange (debounced) when a JSON store file is changed on disk by another process, e.g. a sync
 * tool. The parent directory is watched too, so an atomic replace (write to a temp file, rename over the
 * original) is caught even though it drops the inode a plain file watch follows.
 *
 * The owner calls markSeen() right after writing the file itself, so its own writes are not reported back.
 */
class JsonFileWatcher : public QObject {
public:
  static constexpr int DEBOUNCE_MS = 300;

  JsonFileWatcher(const std::filesystem::path &path, std::function<void()> onChange, QObject *parent = nullptr)
      : QObject(parent), m_path(QString::fromStdString(path.string())), m_onChange(std::move(onChange)) {
    m_debounce.setSingleShot(true);
    m_debounce.setInterval(DEBOUNCE_MS);
    connect(&m_debounce, &QTimer::timeout, this, [this]() {
      watchFile();
      if (changedOnDisk()) m_onChange();
    });
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, &m_debounce, qOverload<>(&QTimer::start));
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, &m_debounce, qOverload<>(&QTimer::start));
    m_watcher.addPath(QString::fromStdString(path.parent_path().string()));
    watchFile();
    markSeen();
  }

  void markSeen() { m_seen = stamp(); }

private:
  using Stamp = std::pair<qint64, qint64>; // mtime in ms, size

  Stamp stamp() const {
    const QFileInfo info(m_path);
    if (!info.exists()) return {-1, -1};
    return {info.lastModified().toMSecsSinceEpoch(), info.size()};
  }

  bool changedOnDisk() {
    const auto current = stamp();
    if (current.first < 0 || current == m_seen) return false;
    m_seen = current;
    return true;
  }

  void watchFile() {
    if (!m_watcher.files().contains(m_path) && QFileInfo::exists(m_path)) m_watcher.addPath(m_path);
  }

  QString m_path;
  std::function<void()> m_onChange;
  QFileSystemWatcher m_watcher;
  QTimer m_debounce;
  Stamp m_seen{-1, -1};
};
