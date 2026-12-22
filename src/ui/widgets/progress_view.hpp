#pragma once

#include "install/data_operation.hpp"
#include "ui/canvas.hpp"

namespace tman::ui {

// A bar with the transferred size, speed and remaining time.
void draw_progress(Canvas& canvas, const Rect& area, const install::Progress& progress);

}  // namespace tman::ui
