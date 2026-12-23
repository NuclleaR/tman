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

}  // namespace tman::sys
