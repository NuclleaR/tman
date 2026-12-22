#pragma once

#include "install/data_operation.hpp"
#include "ui/canvas.hpp"

namespace tman::ui {

inline constexpr float kProgressBarHeight = 8;

// Only the bar. The fraction is from 0 to 1.
void draw_progress_bar(Canvas& canvas, float x, float y, float width, double fraction);

// A bar with the transferred size, speed and remaining time.
void draw_progress(Canvas& canvas, const Rect& area, const install::Progress& progress);

}  // namespace tman::ui
