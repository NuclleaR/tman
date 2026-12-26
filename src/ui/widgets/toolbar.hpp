#pragma once

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "ui/canvas.hpp"
#include "ui/input.hpp"

namespace tman::ui {

// Tabs at the top of the bottom screen, changed with L, R or touch, and a gear for the settings.
class Toolbar {
public:
    explicit Toolbar(std::vector<std::string> labels) : labels_(std::move(labels)) {}

    void update(const Input& input);
    // Call every frame. Moves the line to the active tab.
    void animate();
    void draw(Canvas& canvas) const;

    std::size_t active() const { return active_; }
    // True in the frame when the user pressed SELECT or tapped the gear.
    bool settings_chosen() const { return settings_chosen_; }
    // A dot on the gear.
    void mark_settings(bool marked) { settings_marked_ = marked; }

private:
    float tab_width() const;
    Rect tab_area(std::size_t index) const;

    std::vector<std::string> labels_;
    std::size_t active_ = 0;
    float line_x_ = 0;
    bool settings_chosen_ = false;
    bool settings_marked_ = false;
    bool gear_held_ = false;
};

}  // namespace tman::ui
