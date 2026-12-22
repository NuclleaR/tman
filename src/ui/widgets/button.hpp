#pragma once

#include <string>

#include "ui/canvas.hpp"
#include "ui/input.hpp"

namespace tman::ui {

struct Button {
    Rect area;
    std::string label;

    // True when the button was tapped, or when it has the focus and A was pressed.
    bool activated(const Input& input, bool focused) const;
    void draw(Canvas& canvas, bool focused, bool held) const;
};

}  // namespace tman::ui
