#include "ui/widgets/toolbar.hpp"

#include "ui/transition.hpp"

namespace tman::ui {
namespace {

constexpr float kGearWidth = 32;
constexpr float kTabsWidth = theme::kBottomWidth - kGearWidth;
// Place for L and R at both ends, so that a long label does not touch them.
constexpr float kKeyWidth = 18;
constexpr Rect kGearArea = {kTabsWidth, 0, kGearWidth, theme::kToolbarHeight};

}  // namespace

float Toolbar::tab_width() const {
    return (kTabsWidth - 2 * kKeyWidth) / labels_.size();
}

Rect Toolbar::tab_area(std::size_t index) const {
    return {kKeyWidth + index * tab_width(), 0, tab_width(), theme::kToolbarHeight};
}

void Toolbar::update(const Input& input) {
    settings_chosen_ = input.button(KEY_SELECT) || input.tapped(kGearArea);
    gear_held_ = input.held(kGearArea);

    if (input.button(KEY_L) && active_ > 0) {
        active_--;
    } else if (input.button(KEY_R) && active_ + 1 < labels_.size()) {
        active_++;
    }

    for (std::size_t i = 0; i < labels_.size(); i++) {
        Rect area = tab_area(i);
        // L and R belong to the tabs next to them.
        if (i == 0) {
            area.x -= kKeyWidth;
            area.w += kKeyWidth;
        }
        if (i + 1 == labels_.size()) {
            area.w += kKeyWidth;
        }
        if (input.tapped(area)) {
            active_ = i;
        }
    }
}

void Toolbar::animate() {
    line_x_ = approach(line_x_, tab_area(active_).x);
}

void Toolbar::draw(Canvas& canvas) const {
    constexpr float kTextY = 6;
    constexpr float kGearSize = 16;
    constexpr float kLineMargin = 10;
    canvas.rect({0, 0, theme::kBottomWidth, theme::kToolbarHeight}, theme::kSurface);

    for (std::size_t i = 0; i < labels_.size(); i++) {
        const Rect area = tab_area(i);
        const bool active = i == active_;
        canvas.text(labels_[i], area.x + area.w / 2, kTextY, theme::kTextBody, active ? theme::kText : theme::kSecondary,
                    Align::Center);
    }
    canvas.rect({line_x_ + kLineMargin, theme::kToolbarHeight - 2, tab_width() - 2 * kLineMargin, 2}, theme::kAccent);

    canvas.text("L", 8, kTextY + 1, theme::kTextSmall, theme::kSecondary);
    canvas.text("R", kTabsWidth - 4, kTextY + 1, theme::kTextSmall, theme::kSecondary, Align::Right);

    if (gear_held_) {
        canvas.rect(kGearArea, theme::kPressed);
    }
    canvas.icon(Icon::Gear, kGearArea.x + (kGearWidth - kGearSize) / 2, (theme::kToolbarHeight - kGearSize) / 2,
                theme::kSecondary);
    if (settings_marked_) {
        constexpr float kDot = 8;
        canvas.rounded_rect({kGearArea.x + 20, 4, kDot, kDot}, theme::kAccent, kDot / 2);
    }
}

}  // namespace tman::ui
