#include "ui/widgets/list.hpp"

#include <algorithm>

#include "ui/widgets/scroll_bar.hpp"

namespace tman::ui {
namespace {

constexpr float kPadding = 4;
constexpr float kIconSize = 24;
// From the left edge of a row to its text.
constexpr float kIconColumn = kIconSize + 18;

constexpr float kSwitchWidth = 34;

void draw_switch(Canvas& canvas, float right, float center, bool on) {
    constexpr float kHeight = 18;
    constexpr float kKnob = 14;
    constexpr float kGap = (kHeight - kKnob) / 2;

    const Rect track = {right - kSwitchWidth, center - kHeight / 2, kSwitchWidth, kHeight};
    canvas.rounded_rect(track, on ? theme::kAccent : theme::kSwitchOff, kHeight / 2);
    const float x = on ? track.right() - kGap - kKnob : track.x + kGap;
    canvas.rounded_rect({x, track.y + kGap, kKnob, kKnob}, theme::kText, kKnob / 2);
}

}  // namespace

float List::max_scroll(std::size_t count) const {
    return std::max(0.0f, count * row_height_ + 2 * kPadding - area_.h);
}

Rect List::row_area(std::size_t index) const {
    constexpr float kSide = 8;
    return {area_.x + kSide, area_.y + kPadding + index * row_height_ - scroll_, area_.w - 2 * kSide, row_height_};
}

void List::scroll_to(std::size_t index) {
    const Rect target = row_area(index);
    if (target.y < area_.y + kPadding) {
        scroll_ -= area_.y + kPadding - target.y;
    } else if (target.bottom() > area_.bottom() - kPadding) {
        scroll_ += target.bottom() - (area_.bottom() - kPadding);
    }
}

List::Event List::update(const Input& input, std::size_t count, std::size_t selected) {
    Event event;
    held_.reset();
    if (count == 0) {
        scroll_ = 0;
        shown_selection_ = 0;
        return event;
    }

    // Other content, with another selection.
    if (selected != shown_selection_) {
        scroll_to(selected);
    }

    const auto row_at = [&](const std::optional<Point>& point) -> std::optional<std::size_t> {
        if (point && area_.contains(point->x, point->y)) {
            for (std::size_t i = 0; i < count; i++) {
                if (row_area(i).contains(point->x, point->y)) {
                    return i;
                }
            }
        }
        return std::nullopt;
    };

    std::size_t target = selected;
    if (input.move(KEY_UP) && target > 0) {
        target--;
    } else if (input.move(KEY_DOWN) && target + 1 < count) {
        target++;
    } else if (const std::optional<std::size_t> tapped = row_at(input.tap)) {
        const Rect area = row_area(*tapped);
        if (with_marks_ && input.tap->x < area.x + kIconColumn) {
            event.mark = tapped;
        } else {
            target = *tapped;
            event.activate = true;
        }
    } else if (input.dragged(area_)) {
        scroll_ -= input.drag_dy;
    } else {
        event.activate = input.button(KEY_A);
        held_ = row_at(input.hold);
    }

    if (target != selected) {
        event.select = target;
        scroll_to(target);
    }
    shown_selection_ = target;
    scroll_ = std::clamp(scroll_, 0.0f, max_scroll(count));
    return event;
}

void List::draw(Canvas& canvas, std::size_t count, std::size_t selected, const RowSource& row_of,
                std::string_view empty_message) const {
    if (count == 0) {
        canvas.text(empty_message, area_.x + area_.w / 2, area_.y + area_.h / 2 - 8, theme::kTextBody,
                    theme::kSecondary, Align::Center);
        return;
    }

    const Canvas::Clip clip(canvas, area_);

    for (std::size_t i = 0; i < count; i++) {
        const Rect area = row_area(i);
        if (area.bottom() <= area_.y || area.y >= area_.bottom()) {
            continue;
        }

        const Rect card = area.inset(1);
        if (i == selected) {
            canvas.rounded_rect(card, theme::kAccent);
            canvas.rounded_rect(card.inset(2), theme::kSurface, theme::kRadius - 2);
        } else if (held_ == i) {
            canvas.rounded_rect(card, theme::kPressed);
        }

        const Row row = row_of(i);
        const float text_y = area.y + (row_height_ - theme::line_height(theme::kTextBody)) / 2;
        float left = area.x + 10;
        float right = area.right() - 10;
        if (row.icon) {
            canvas.icon(row.marked ? Icon::Check : *row.icon, area.x + 9, area.y + (row_height_ - kIconSize) / 2,
                        row.marked ? theme::kAccent : theme::kSecondary);
            left = area.x + kIconColumn;
        }
        if (row.on) {
            draw_switch(canvas, right, area.y + row_height_ / 2, *row.on);
            right -= kSwitchWidth + 10;
        } else if (!row.value.empty()) {
            canvas.text(row.value, right, text_y, theme::kTextBody, theme::kSecondary, Align::Right);
            right -= canvas.text_width(row.value, theme::kTextBody) + 10;
        }
        canvas.text_fit(row.text, left, text_y, right - left, theme::kTextBody, theme::kText);
    }

    draw_scroll_bar(canvas, area_, scroll_, max_scroll(count));
}

}  // namespace tman::ui
