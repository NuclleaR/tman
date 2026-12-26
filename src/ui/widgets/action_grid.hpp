#pragma once

#include <cstddef>
#include <optional>
#include <span>
#include <string_view>

#include "ui/canvas.hpp"
#include "ui/input.hpp"

namespace tman::ui {

// Buttons in 3 columns. Each one keeps its place, and is dim when it is not possible now.
class ActionGrid {
public:
    struct Action {
        std::string_view label;
        bool possible;
    };

    explicit ActionGrid(const Rect& area) : area_(area) {}

    // Moves the focus to the first possible action.
    void focus_first(std::span<const Action> actions);
    // Returns the pressed action. Buttons work only with the focus, touch works always.
    std::optional<std::size_t> update(const Input& input, std::span<const Action> actions, bool has_focus);
    void draw(Canvas& canvas, std::span<const Action> actions, bool has_focus) const;

private:
    Rect button_area(std::size_t index, std::size_t count) const;

    Rect area_;
    std::size_t focused_ = 0;
    std::optional<std::size_t> held_;
};

}  // namespace tman::ui
