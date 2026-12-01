#pragma once
// Older Apple libc++ (Intel macOS runner images) lacks std::views::join_with.
// Every use in this tree joins ranges of chars and ends in a string, so the fallback
// joins eagerly into std::string; a following `| std::ranges::to<std::string>()` still works.
#if defined(__cplusplus) && __cplusplus >= 202002L
#include <version>
#if defined(__cpp_lib_ranges) && !defined(__cpp_lib_ranges_join_with) || defined(VICINAE_FORCE_JOIN_WITH_FALLBACK)
#include <ranges>
#include <string>
#include <utility>

namespace std::ranges::views {
template <class Sep> struct JoinWithFallback {
  Sep sep;
};

template <class Sep> constexpr JoinWithFallback<Sep> join_with(Sep sep) { return {std::move(sep)}; }

template <std::ranges::input_range R, class Sep> std::string operator|(R &&range, JoinWithFallback<Sep> j) {
  std::string out;
  bool first = true;
  for (auto &&part : range) {
    if (!first) out += j.sep;
    first = false;
    out.append(std::ranges::begin(part), std::ranges::end(part));
  }
  return out;
}
} // namespace std::ranges::views
#endif
#endif
