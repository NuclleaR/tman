#pragma once

namespace tman::ui {

// The next frame's value on the way to a target: fast first, then slower. It takes about 0.15 s.
// Values closer than snap reach the target.
constexpr float approach(float value, float target, float snap = 0.5f) {
    const float next = value + (target - value) * 0.35f;
    const float left = target - next;
    return left < snap && left > -snap ? target : next;
}

}  // namespace tman::ui
