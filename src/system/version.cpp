// CMakeLists.txt rebuilds this file when another source changes, so the time is right.
#include "system/version.hpp"

#include <charconv>
#include <format>

namespace tman::sys {

std::optional<Version> parse_tag(std::string_view tag) {
    Version version;
    char before = 'v';
    for (unsigned* part : {&version.major, &version.minor, &version.patch}) {
        if (!tag.starts_with(before)) {
            return std::nullopt;
        }
        tag.remove_prefix(1);
        const auto [end, error] = std::from_chars(tag.data(), tag.data() + tag.size(), *part);
        if (error != std::errc()) {
            return std::nullopt;
        }
        tag.remove_prefix(end - tag.data());
        before = '.';
    }
    return tag.empty() ? std::optional(version) : std::nullopt;
}

std::string to_text(const Version& version) {
    return std::format("{}.{}.{}", version.major, version.minor, version.patch);
}

Version app_version() {
    return parse_tag("v" TMAN_VERSION).value_or(Version());
}

std::string version_text() {
    // "Dec 22 2026" and "18:45:01".
    constexpr std::string_view kDate = __DATE__;
    constexpr std::string_view kTime = __TIME__;
    return std::format("{} · {} {}", TMAN_VERSION, kDate.substr(0, 6), kTime.substr(0, 5));
}

}  // namespace tman::sys
