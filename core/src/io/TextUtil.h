#pragma once

// Small string helpers shared by the io/ sources. Internal: not in include/.

#include <string_view>
#include <vector>

namespace kfchess::text {

inline bool isSpace(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f' || c == '\v';
}

inline std::string_view trim(std::string_view s) {
    while (!s.empty() && isSpace(s.front())) s.remove_prefix(1);
    while (!s.empty() && isSpace(s.back())) s.remove_suffix(1);
    return s;
}

// Files saved by Windows editors may start with a UTF-8 byte order mark.
inline std::string_view stripBom(std::string_view s) {
    constexpr std::string_view bom = "\xEF\xBB\xBF";
    return s.starts_with(bom) ? s.substr(bom.size()) : s;
}

// Splits on '\n'; a trailing '\r' stays on the line (trim removes it).
inline std::vector<std::string_view> lines(std::string_view s) {
    std::vector<std::string_view> result;
    while (!s.empty()) {
        const auto end = s.find('\n');
        result.push_back(s.substr(0, end));
        if (end == std::string_view::npos) break;
        s.remove_prefix(end + 1);
    }
    return result;
}

inline std::vector<std::string_view> words(std::string_view s) {
    std::vector<std::string_view> result;
    std::size_t i = 0;
    while (i < s.size()) {
        while (i < s.size() && isSpace(s[i])) ++i;
        const std::size_t start = i;
        while (i < s.size() && !isSpace(s[i])) ++i;
        if (i > start) result.push_back(s.substr(start, i - start));
    }
    return result;
}

// Keeps empty fields: "a,,b" gives {"a", "", "b"}.
inline std::vector<std::string_view> splitOn(std::string_view s, char separator) {
    std::vector<std::string_view> result;
    while (true) {
        const auto end = s.find(separator);
        result.push_back(s.substr(0, end));
        if (end == std::string_view::npos) break;
        s.remove_prefix(end + 1);
    }
    return result;
}

}  // namespace kfchess::text
