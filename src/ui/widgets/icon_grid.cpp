#include "ui/widgets/icon_grid.hpp"

#include <algorithm>

#include "ui/transition.hpp"
#include "ui/widgets/scroll_bar.hpp"

namespace tman::ui {
namespace {

constexpr std::size_t kColumns = 5;
constexpr float kCellSize = 60;
constexpr float kIconSize = 48;
constexpr float kPadding = 6;

}  // namespace

float IconGrid::max_scroll(std::size_t count) const {
    const std::size_t rows = (count + kColumns - 1) / kColumns;
    return std::max(0.0f, rows * kCellSize + 2 * kPadding - area_.h);
}

Rect IconGrid::cell(std::size_t index) const {
    const float left = area_.x + (area_.w - kColumns * kCellSize) / 2;
    return {left + index % kColumns * kCellSize, area_.y + kPadding + index / kColumns * kCellSize - scroll_, kCellSize,
            kCellSize};
}

std::optional<std::size_t> IconGrid::item_at(const Point& point, std::size_t count) const {
    if (area_.contains(point.x, point.y)) {
        for (std::size_t i = 0; i < count; i++) {
            if (cell(i).contains(point.x, point.y)) {
                return i;
            }
        }
    }
    return std::nullopt;
}

void IconGrid::scroll_to(std::size_t index) {
    const Rect target = cell(index);
    if (target.y < area_.y + kPadding) {
        scroll_ -= area_.y + kPadding - target.y;
    } else if (target.bottom() > area_.bottom() - kPadding) {
        scroll_ += target.bottom() - (area_.bottom() - kPadding);
    }
}

void IconGrid::move_frame(std::size_t index) {
    const Rect target = cell(index);
    const Point wanted = {target.x, target.y + scroll_};
    frame_ = frame_ ? Point{approach(frame_->x, wanted.x), approach(frame_->y, wanted.y)} : wanted;
}

IconGrid::Event IconGrid::update(const Input& input, std::size_t count, std::size_t selected) {
    Event event;
    if (count == 0) {
        scroll_ = 0;
        shown_selection_ = 0;
        frame_.reset();
        return event;
    }

    // Titles were added above the selected one, or it was restored after a refresh.
    if (selected != shown_selection_) {
        scroll_to(selected);
        frame_.reset();
    }

    std::size_t target = selected;
    if (input.move(KEY_LEFT) && target > 0) {
        target--;
    } else if (input.move(KEY_RIGHT) && target + 1 < count) {
        target++;
    } else if (input.move(KEY_UP) && target >= kColumns) {
        target -= kColumns;
    } else if (input.move(KEY_DOWN) && target / kColumns < (count - 1) / kColumns) {
        target = std::min(target + kColumns, count - 1);
    }

    if (target != selected) {
        event.select = target;
        scroll_to(target);
    } else if (input.tap) {
        if (const std::optional<std::size_t> item = item_at(*input.tap, count)) {
            if (*item == selected) {
                event.activate = true;
            } else {
                event.select = item;
                target = *item;
                scroll_to(target);
            }
        }
    } else if (input.dragged(area_)) {
        scroll_ -= input.drag_dy;
    }

    event.activate = event.activate || input.button(KEY_A);
    shown_selection_ = target;
    scroll_ = std::clamp(scroll_, 0.0f, max_scroll(count));
    move_frame(target);
    return event;
}

void IconGrid::draw(Canvas& canvas, std::size_t count, const IconSource& icon_of,
                    std::string_view empty_message) const {
    if (count == 0) {
        canvas.text(empty_message, area_.x + area_.w / 2, area_.y + area_.h / 2 - 8, theme::kTextBody,
                    theme::kSecondary, Align::Center);
        return;
    }

    const Canvas::Clip clip(canvas, area_);

    if (frame_) {
        const Rect frame = {frame_->x, frame_->y - scroll_, kCellSize, kCellSize};
        canvas.rounded_rect(frame.inset(1), theme::kAccent);
        canvas.rounded_rect(frame.inset(3), theme::kBackground, theme::kRadius - 2);
    }

    for (std::size_t i = 0; i < count; i++) {
        const Rect area = cell(i);
        if (area.bottom() <= area_.y || area.y >= area_.bottom()) {
            continue;
        }

        const sys::Texture* icon = icon_of(i);
        const float size = icon != nullptr ? icon->width() : kIconSize;
        const float x = area.x + (kCellSize - size) / 2;
        const float y = area.y + (kCellSize - size) / 2;
        // A card behind icons that are smaller than the cell, such as DS icons.
        if (size < kIconSize || icon == nullptr) {
            canvas.rounded_rect(area.inset((kCellSize - kIconSize) / 2), theme::kSurface);
        }
        if (icon != nullptr) {
            canvas.image(*icon, x, y);
        } else {
            canvas.icon(Icon::TitlePlaceholder, x, y, theme::kSecondary);
        }
    }

    draw_scroll_bar(canvas, area_, scroll_, max_scroll(count));
}

}  // namespace tman::ui
