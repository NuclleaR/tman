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

// The app version and the time of the build, such as "0.1.0 · Dec 22 18:45".
std::string version_text();

}  // namespace tman::sys
