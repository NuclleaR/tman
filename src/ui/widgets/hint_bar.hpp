#pragma once

#include <string_view>

#include "ui/canvas.hpp"

namespace tman::ui {

// The bar at the bottom of the bottom screen that names the buttons, as in FBI.
// A text that is too wide gets smaller.
void draw_hint_bar(Canvas& canvas, std::string_view hints);

}  // namespace tman::ui
