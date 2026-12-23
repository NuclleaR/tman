#pragma once

#include <compare>
#include <optional>
#include <string>
#include <string_view>

namespace tman::sys {

struct Version {
    unsigned major = 0;
    unsigned minor = 0;
    unsigned patch = 0;

    auto operator<=>(const Version&) const = default;
};

// Reads the tag of a release, "v<major>.<minor>.<patch>".
std::optional<Version> parse_tag(std::string_view tag);
std::string to_text(const Version& version);

Version app_version();

}  // namespace tman::sys
