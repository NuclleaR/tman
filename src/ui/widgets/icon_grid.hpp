#pragma once

#include <cstddef>
#include <functional>
#include <optional>
#include <string_view>
#include <utility>

#include "system/texture.hpp"
#include "ui/canvas.hpp"
#include "ui/input.hpp"

namespace tman::ui {

// Icons in 5 columns with vertical scrolling, with or without names.
class IconGrid {
public:
    struct Style {
        float cell_width = 60;
        float cell_height = 60;
        // Larger icons get smaller.
        float icon_size = 48;
        bool names = false;
        // A tap on another item also activates it, and holding the stylus on an item marks it.
        bool for_files = false;
    };

    struct Cell {
        // Null shows the placeholder.
        const sys::Texture* icon = nullptr;
        Icon placeholder = Icon::TitlePlaceholder;
        // Side of the placeholder in pixels.
        float placeholder_size = 48;
        std::string_view name = {};
        bool marked = false;
    };
    using CellSource = std::function<Cell(std::size_t index)>;

    struct Event {
        // The user moved to this item.
        std::optional<std::size_t> select;
        // A was pressed, or the selected item was tapped.
        bool activate = false;
        std::optional<std::size_t> mark;
    };

    explicit IconGrid(const Rect& area) : IconGrid(area, Style()) {}
    IconGrid(const Rect& area, const Style& style) : area_(area), style_(style) {}

    Event update(const Input& input, std::size_t count, std::size_t selected);
    // The message appears when the grid is empty.
    void draw(Canvas& canvas, std::size_t count, const CellSource& cell_of,
              std::string_view empty_message) const;
    // The visible items, from first to second, without second.
    std::pair<std::size_t, std::size_t> visible(std::size_t count) const;

private:
    float max_scroll(std::size_t count) const;
    Rect cell(std::size_t index) const;
    std::optional<std::size_t> item_at(const Point& point, std::size_t count) const;
    void scroll_to(std::size_t index);
    void move_frame(std::size_t index);
    void draw_cell(Canvas& canvas, const Rect& area, const Cell& cell) const;

    Rect area_;
    Style style_;
    // The tap at the end of a long press does nothing.
    bool long_pressed_ = false;
    float scroll_ = 0;
    std::size_t shown_selection_ = 0;
    // Where the frame of the selection is, without scrolling. It follows the selection.
    std::optional<Point> frame_;
};

}  // namespace tman::ui
