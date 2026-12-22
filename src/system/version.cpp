// CMakeLists.txt rebuilds this file when another source changes, so the time is right.
#include "system/version.hpp"

#include <format>
#include <string_view>

namespace tman::sys {

std::string version_text() {
    // "Dec 22 2026" and "18:45:01".
    constexpr std::string_view kDate = __DATE__;
    constexpr std::string_view kTime = __TIME__;
    return std::format("{} · {} {}", TMAN_VERSION, kDate.substr(0, 6), kTime.substr(0, 5));
}

}  // namespace tman::sys
