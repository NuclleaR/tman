#include "ui/widgets/icon_grid.hpp"

#include <algorithm>

#include "ui/transition.hpp"
#include "ui/widgets/scroll_bar.hpp"

namespace tman::ui {
namespace {

constexpr std::size_t kColumns = 5;
constexpr float kPadding = 6;

}  // namespace

float IconGrid::max_scroll(std::size_t count) const {
    const std::size_t rows = (count + kColumns - 1) / kColumns;
    return std::max(0.0f, rows * style_.cell_height + 2 * kPadding - area_.h);
}

Rect IconGrid::cell(std::size_t index) const {
    const float left = area_.x + (area_.w - kColumns * style_.cell_width) / 2;
    return {left + index % kColumns * style_.cell_width,
            area_.y + kPadding + index / kColumns * style_.cell_height - scroll_, style_.cell_width,
            style_.cell_height};
}

std::pair<std::size_t, std::size_t> IconGrid::visible(std::size_t count) const {
    const auto row_at = [&](float y) {
        return static_cast<std::size_t>(std::max(0.0f, (y - kPadding) / style_.cell_height));
    };
    return {std::min(row_at(scroll_) * kColumns, count),
            std::min((row_at(scroll_ + area_.h) + 1) * kColumns, count)};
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
    } else if (style_.for_files && input.long_press) {
        event.mark = item_at(*input.long_press, count);
        long_pressed_ = event.mark.has_value();
    } else if (input.tap) {
        const std::optional<std::size_t> item = item_at(*input.tap, count);
        if (item && !std::exchange(long_pressed_, false)) {
            event.activate = *item == selected || style_.for_files;
            if (*item != selected) {
                event.select = item;
                target = *item;
                scroll_to(target);
            }
        }
    } else if (input.dragged(area_)) {
        scroll_ -= input.drag_dy;
    }

    // A drag after a long press ends without a tap.
    if (!input.hold && !input.long_press) {
        long_pressed_ = false;
    }

    event.activate = event.activate || input.button(KEY_A);
    shown_selection_ = target;
    scroll_ = std::clamp(scroll_, 0.0f, max_scroll(count));
    move_frame(target);
    return event;
}

void IconGrid::draw(Canvas& canvas, std::size_t count, const CellSource& cell_of,
                    std::string_view empty_message) const {
    if (count == 0) {
        canvas.text(empty_message, area_.x + area_.w / 2, area_.y + area_.h / 2 - 8, theme::kTextBody,
                    theme::kSecondary, Align::Center);
        return;
    }

    const Canvas::Clip clip(canvas, area_);

    if (frame_) {
        const Rect frame = {frame_->x, frame_->y - scroll_, style_.cell_width, style_.cell_height};
        canvas.rounded_rect(frame.inset(1), theme::kAccent);
        canvas.rounded_rect(frame.inset(3), theme::kBackground, theme::kRadius - 2);
    }

    const auto [first, last] = visible(count);
    for (std::size_t i = first; i < last; i++) {
        draw_cell(canvas, cell(i), cell_of(i));
    }

    draw_scroll_bar(canvas, area_, scroll_, max_scroll(count));
}

void IconGrid::draw_cell(Canvas& canvas, const Rect& area, const Cell& cell) const {
    constexpr float kNameHeight = theme::line_height(theme::kTextTiny);
    constexpr float kCheckSize = 24;

    const float height = style_.icon_size + (style_.names ? kNameHeight : 0);
    const Rect box = {area.x + (area.w - style_.icon_size) / 2, area.y + (area.h - height) / 2, style_.icon_size,
                      style_.icon_size};
    const float scale = cell.icon != nullptr ? std::min(1.0f, style_.icon_size / cell.icon->width()) : 1;
    const float size = cell.icon != nullptr ? cell.icon->width() * scale : cell.placeholder_size;
    const float x = box.x + (box.w - size) / 2;
    const float y = box.y + (box.h - size) / 2;
    // A card behind icons that are smaller than their place, such as DS icons.
    if (size < box.w || cell.icon == nullptr) {
        canvas.rounded_rect(box, theme::kSurface);
    }
    if (cell.icon != nullptr) {
        canvas.image(*cell.icon, x, y, scale);
    } else {
        canvas.icon(cell.placeholder, x, y, theme::kSecondary);
    }
    if (cell.marked) {
        const float left = box.right() - kCheckSize / 2 - 4;
        const float top = box.y - 2;
        canvas.rounded_rect({left - 1, top - 1, kCheckSize + 2, kCheckSize + 2}, theme::kBackground, kCheckSize);
        canvas.icon(Icon::Check, left, top, theme::kAccent);
    }
    if (style_.names) {
        canvas.text_fit(cell.name, area.x + area.w / 2, box.bottom(), area.w - 8, theme::kTextTiny, theme::kText,
                        Align::Center);
    }
}

}  // namespace tman::ui
