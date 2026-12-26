// Migrated from FBI (source/core/ui/kbd.*), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <cstddef>
#include <optional>
#include <string>

#include "ui/app.hpp"

namespace tman::ui {

// Opens the system keyboard for one or more lines and waits until the user closes it.
// Returns nothing when the user cancels. Shows an error when the keyboard cannot open.
// max_size is in bytes, with the terminator.
std::optional<std::string> enter_text(App& app, const char* hint, std::size_t max_size);

// One line for the name of a file or folder, which starts with the given text.
std::optional<std::string> enter_name(App& app, const char* hint, const std::string& initial);

// The same with a number pad that starts with the given digits.
std::optional<std::string> enter_number(App& app, const char* hint, std::size_t max_digits, const std::string& initial);

}  // namespace tman::ui
