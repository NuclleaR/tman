#pragma once

#include <string_view>

#include "system/texture.hpp"
#include "ui/canvas.hpp"

namespace tman::ui {

struct TitleHeading {
    // Null shows the placeholder.
    const sys::Texture* icon = nullptr;
    Icon placeholder = Icon::TitlePlaceholder;
    // Side of the placeholder in pixels.
    float placeholder_size = 48;
    std::string_view name = {};
    std::string_view description = {};
    std::string_view publisher = {};
};

// Icon and texts at the top of the top screen. Details can start at y = kDetailsTop.
inline constexpr float kDetailsTop = 112;
void draw_title_heading(Canvas& canvas, const TitleHeading& heading);

}  // namespace tman::ui
