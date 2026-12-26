#include "files/protection.hpp"

#include <strings.h>

#include <algorithm>
#include <array>
#include <utility>

namespace tman::files {
namespace {

constexpr std::array<std::pair<std::string_view, Protection>, 6> kProtectedNames = {{
    {"Nintendo 3DS", Protection::Titles},
    {"luma", Protection::Firmware},
    {"boot.firm", Protection::Firmware},
    {"3ds", Protection::Homebrew},
    {"boot.3dsx", Protection::Homebrew},
    {"gm9", Protection::GodMode9},
}};

constexpr std::array<std::pair<Protection, const char*>, 4> kLosses = {{
    {Protection::Titles, "installed games, updates, DLC and saves"},
    {Protection::Firmware, "the settings of the custom firmware, which can also stop starting"},
    {Protection::Homebrew, "homebrew apps and their data, also the settings of tman"},
    {Protection::GodMode9, "GodMode9 scripts and backups"},
}};

}  // namespace

Protection protection_of(std::string_view path) {
    path.remove_prefix(std::min(path.find_first_not_of('/'), path.size()));
    const std::string_view first = path.substr(0, path.find('/'));
    for (const auto& [name, protection] : kProtectedNames) {
        if (first.size() == name.size() && strncasecmp(first.data(), name.data(), name.size()) == 0) {
            return protection;
        }
    }
    return Protection::None;
}

std::string loss_text(std::span<const std::string> paths) {
    std::string text;
    for (const auto& [protection, loss] : kLosses) {
        if (std::ranges::any_of(paths, [&](const std::string& path) { return protection_of(path) == protection; })) {
            text.append(text.empty() ? "You can lose " : "; ").append(loss);
        }
    }
    return text.empty() ? text : text + ".";
}

}  // namespace tman::files
