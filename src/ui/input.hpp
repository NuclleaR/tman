#pragma once

#include <3ds.h>

#include <optional>

#include "ui/canvas.hpp"

namespace tman::ui {

struct Point {
    float x = 0;
    float y = 0;
};

// What the user did in one frame. An empty Input means "nothing", for a screen that is covered.
struct Input {
    u32 pressed = 0;
    // Pressed, or repeated while held. For movement.
    u32 repeated = 0;

    // The stylus went up and did not drag.
    std::optional<Point> tap;
    // Where the stylus went down, while it is down and did not drag.
    std::optional<Point> hold;
    // Set for one frame when the stylus was held for half a second. A tap still follows.
    std::optional<Point> long_press;
    // Where a drag started, and how far it moved in this frame.
    std::optional<Point> drag_start;
    float drag_dy = 0;

    bool button(u32 key) const { return (pressed & key) != 0; }
    bool move(u32 key) const { return (repeated & key) != 0; }
    bool tapped(const Rect& area) const { return tap && area.contains(tap->x, tap->y); }
    bool held(const Rect& area) const { return hold && area.contains(hold->x, hold->y); }
    bool dragged(const Rect& area) const { return drag_start && area.contains(drag_start->x, drag_start->y); }
};

class InputReader {
public:
    InputReader();

    // Call once per frame.
    Input read();

private:
    bool touching_ = false;
    bool dragging_ = false;
    u32 hold_frames_ = 0;
    Point start_;
    Point last_;
};

}  // namespace tman::ui
