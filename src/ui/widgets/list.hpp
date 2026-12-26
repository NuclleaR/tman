#pragma once

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

#include "ui/canvas.hpp"
#include "ui/input.hpp"

namespace tman::ui {

// Rows with a text, and with an icon, a value or a switch, with vertical scrolling.
class List {
public:
    struct Row {
        // 24x24 px.
        std::optional<Icon> icon;
        std::string_view text;
        // At the right edge.
        std::string value = {};
        // A switch at the right edge instead of the value.
        std::optional<bool> on = {};
        // A check mark in place of the icon.
        bool marked = false;
    };
    using RowSource = std::function<Row(std::size_t index)>;

    struct Event {
        // The user moved to this row.
        std::optional<std::size_t> select;
        // A was pressed, or a row was tapped. A tap also selects the row.
        bool activate = false;
        // The icon of this row was tapped. Only for a list with marks.
        std::optional<std::size_t> mark;
    };

    static constexpr float kRowHeight = 34;

    explicit List(const Rect& area, float row_height = kRowHeight, bool with_marks = false)
        : area_(area), row_height_(row_height), with_marks_(with_marks) {}

    Event update(const Input& input, std::size_t count, std::size_t selected);
    // The message appears when the list is empty.
    void draw(Canvas& canvas, std::size_t count, std::size_t selected, const RowSource& row_of,
              std::string_view empty_message) const;

private:
    float max_scroll(std::size_t count) const;
    Rect row_area(std::size_t index) const;
    void scroll_to(std::size_t index);

    Rect area_;
    float row_height_;
    bool with_marks_;
    float scroll_ = 0;
    std::size_t shown_selection_ = 0;
    std::optional<std::size_t> held_;
};

}  // namespace tman::ui
