#include "ui/widgets/toolbar.hpp"

namespace tman::ui {
namespace {

constexpr float kGearWidth = 32;
constexpr float kTabsWidth = theme::kBottomWidth - kGearWidth;
constexpr Rect kGearArea = {kTabsWidth, 0, kGearWidth, theme::kToolbarHeight};

}  // namespace

Rect Toolbar::tab_area(std::size_t index) {
    constexpr float kWidth = kTabsWidth / 2;
    return {static_cast<float>(index) * kWidth, 0, kWidth, theme::kToolbarHeight};
}

void Toolbar::update(const Input& input) {
    settings_chosen_ = input.button(KEY_SELECT) || input.tapped(kGearArea);
    gear_held_ = input.held(kGearArea);

    if (input.button(KEY_L)) {
        active_ = 0;
    } else if (input.button(KEY_R)) {
        active_ = 1;
    }

    for (std::size_t i = 0; i < labels_.size(); i++) {
        if (input.tapped(tab_area(i))) {
            active_ = i;
        }
    }
}

void Toolbar::draw(Canvas& canvas) const {
    constexpr float kTextY = 6;
    constexpr float kGearSize = 16;
    canvas.rect({0, 0, theme::kBottomWidth, theme::kToolbarHeight}, theme::kSurface);

    for (std::size_t i = 0; i < labels_.size(); i++) {
        const Rect area = tab_area(i);
        const bool active = i == active_;
        canvas.text(labels_[i], area.x + area.w / 2, kTextY, theme::kTextBody, active ? theme::kText : theme::kSecondary,
                    Align::Center);
        if (active) {
            canvas.rect({area.x + 24, area.bottom() - 2, area.w - 48, 2}, theme::kAccent);
        }
    }

    canvas.text("L", 8, kTextY + 1, theme::kTextSmall, theme::kSecondary);
    canvas.text("R", kTabsWidth - 4, kTextY + 1, theme::kTextSmall, theme::kSecondary, Align::Right);

    if (gear_held_) {
        canvas.rect(kGearArea, theme::kPressed);
    }
    canvas.icon(Icon::Gear, kGearArea.x + (kGearWidth - kGearSize) / 2, (theme::kToolbarHeight - kGearSize) / 2,
                theme::kSecondary);
}

}  // namespace tman::ui
