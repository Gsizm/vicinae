#pragma once
#include <cstdint>
#include <expected>
#include <filesystem>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace shortcut {

struct SerializedShortcut {
  std::string id;
  std::string name;
  std::string icon;
  std::string url;
  std::string app;
  int openCount = 0;
  std::uint64_t createdAt = 0;
  std::uint64_t updatedAt = 0;
  std::optional<std::uint64_t> lastUsedAt;
};

} // namespace shortcut

class ShortcutDatabase {
public:
  static constexpr size_t MAX_SHORTCUTS = 10000;

  ShortcutDatabase(const std::filesystem::path &path);

  std::expected<shortcut::SerializedShortcut, std::string>
  addShortcut(std::string_view name, std::string_view icon, std::string_view url, std::string_view app);
  std::expected<void, std::string> updateShortcut(std::string_view id, std::string_view name,
                                                  std::string_view icon, std::string_view url,
                                                  std::string_view app);
  std::expected<shortcut::SerializedShortcut, std::string> removeShortcut(std::string_view id);
  std::expected<void, std::string> registerVisit(std::string_view id);

  const std::vector<shortcut::SerializedShortcut> &shortcuts() const;
  shortcut::SerializedShortcut *findById(std::string_view id);

  std::expected<void, std::string> setShortcuts(std::span<shortcut::SerializedShortcut> shortcuts);
  /// Re-read the file. Keeps the current shortcuts and returns false if the file cannot be parsed.
  bool reload();
  /// Called after every successful write of the file.
  void setWriteHook(std::function<void()> hook) { m_writeHook = std::move(hook); }

private:
  std::expected<std::vector<shortcut::SerializedShortcut>, std::string> loadShortcuts();
  std::string m_buf;
  std::filesystem::path m_path;
  std::vector<shortcut::SerializedShortcut> m_shortcuts;
  std::function<void()> m_writeHook;
};
