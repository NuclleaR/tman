#pragma once

#include <span>
#include <string>
#include <string_view>

namespace tman::files {

// What the console, the custom firmware or homebrew apps need. It covers everything inside these folders.
enum class Protection { None, Titles, Firmware, Homebrew, GodMode9 };

// Compares without case, as the card does. Works for a file and for a folder.
Protection protection_of(std::string_view path);

// What can be lost with these items, for a warning. Each kind appears once. Empty when nothing is protected.
std::string loss_text(std::span<const std::string> paths);

}  // namespace tman::files
