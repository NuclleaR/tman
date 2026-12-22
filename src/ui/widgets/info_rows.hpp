#pragma once

#include <span>
#include <string>

#include "ui/canvas.hpp"

namespace tman::ui {

struct InfoRow {
    std::string label;
    std::string value;
};

// Labels in the left column and values in the right one.
void draw_info_rows(Canvas& canvas, const Rect& area, std::span<const InfoRow> rows);

}  // namespace tman::ui
