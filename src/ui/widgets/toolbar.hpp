#pragma once

#include <array>
#include <cstddef>
#include <string>

#include "ui/canvas.hpp"
#include "ui/input.hpp"

namespace tman::ui {

// Two tabs at the top of the bottom screen, changed with L, R or touch.
class Toolbar {
public:
    Toolbar(std::string left, std::string right) : labels_{std::move(left), std::move(right)} {}

    void update(const Input& input);
    void draw(Canvas& canvas) const;

    std::size_t active() const { return active_; }

private:
    static Rect tab_area(std::size_t index);

    std::array<std::string, 2> labels_;
    std::size_t active_ = 0;
};

}  // namespace tman::ui
