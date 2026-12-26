#pragma once

#include <string>

#include "ui/canvas.hpp"
#include "ui/input.hpp"

namespace tman::ui {

struct Button {
    Rect area;
    std::string label;
    // Smaller text with less space beside it, for a long label on a narrow button.
    bool compact = false;

    // True when the button was tapped, or when it has the focus and A was pressed.
    bool activated(const Input& input, bool focused) const;
    void draw(Canvas& canvas, bool focused, bool held) const;
};

}  // namespace tman::ui
