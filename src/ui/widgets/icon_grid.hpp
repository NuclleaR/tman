#pragma once

#include <cstddef>
#include <functional>
#include <optional>
#include <string_view>

#include "system/texture.hpp"
#include "ui/canvas.hpp"
#include "ui/input.hpp"

namespace tman::ui {

// Icons in 5 columns with vertical scrolling.
class IconGrid {
public:
    // Returns the icon of an item, or null for the placeholder.
    using IconSource = std::function<const sys::Texture*(std::size_t index)>;

    struct Event {
        // The user moved to this item.
        std::optional<std::size_t> select;
        // A was pressed, or the selected item was tapped.
        bool activate = false;
    };

    explicit IconGrid(const Rect& area) : area_(area) {}

    Event update(const Input& input, std::size_t count, std::size_t selected);
    // The message appears when the grid is empty.
    void draw(Canvas& canvas, std::size_t count, const IconSource& icon_of,
              std::string_view empty_message) const;

private:
    float max_scroll(std::size_t count) const;
    Rect cell(std::size_t index) const;
    std::optional<std::size_t> item_at(const Point& point, std::size_t count) const;
    void scroll_to(std::size_t index);
    void move_frame(std::size_t index);

    Rect area_;
    float scroll_ = 0;
    std::size_t shown_selection_ = 0;
    // Where the frame of the selection is, without scrolling. It follows the selection.
    std::optional<Point> frame_;
};

}  // namespace tman::ui
