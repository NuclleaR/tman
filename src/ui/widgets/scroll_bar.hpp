#pragma once

#include "ui/canvas.hpp"

namespace tman::ui {

// A thin indicator at the right edge of a scrolling area. range is the largest scroll position.
void draw_scroll_bar(Canvas& canvas, const Rect& area, float scroll, float range);

}  // namespace tman::ui
