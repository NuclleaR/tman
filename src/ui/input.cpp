#include "ui/input.hpp"

#include <cmath>

namespace tman::ui {
namespace {

// FBI repeats after 500 ms and then every 100 ms. One frame is 1/60 s.
constexpr u32 kRepeatDelayFrames = 30;
constexpr u32 kRepeatIntervalFrames = 6;
constexpr u32 kLongPressFrames = 30;

// A smaller movement is still a tap.
constexpr float kDragDistance = 6;

}  // namespace

InputReader::InputReader() {
    hidSetRepeatParameters(kRepeatDelayFrames, kRepeatIntervalFrames);
}

Input InputReader::read() {
    hidScanInput();

    Input input;
    input.pressed = hidKeysDown();
    input.repeated = hidKeysDownRepeat();

    if ((hidKeysHeld() & KEY_TOUCH) != 0) {
        touchPosition position;
        hidTouchRead(&position);
        const Point now = {static_cast<float>(position.px), static_cast<float>(position.py)};

        if (!touching_) {
            touching_ = true;
            dragging_ = false;
            hold_frames_ = 0;
            start_ = now;
            last_ = now;
        }
        if (!dragging_ && std::hypot(now.x - start_.x, now.y - start_.y) >= kDragDistance) {
            dragging_ = true;
        }

        if (dragging_) {
            input.drag_start = start_;
            input.drag_dy = now.y - last_.y;
        } else {
            input.hold = start_;
            if (++hold_frames_ == kLongPressFrames) {
                input.long_press = start_;
            }
        }
        last_ = now;
    } else if (touching_) {
        touching_ = false;
        if (!dragging_) {
            input.tap = start_;
        }
    }

    return input;
}

}  // namespace tman::ui
