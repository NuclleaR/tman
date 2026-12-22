#pragma once

#include <string_view>

#include "ui/canvas.hpp"

namespace tman::ui {

// The bar at the top of the bottom screen on a screen above the tabs. A tap on it is the same as B.
inline constexpr Rect kBackBar = {0, 0, theme::kBottomWidth, theme::kToolbarHeight};

void draw_back_bar(Canvas& canvas, std::string_view text, bool held);

}  // namespace tman::ui
