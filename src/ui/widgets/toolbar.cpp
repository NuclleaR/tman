#include "ui/widgets/toolbar.hpp"

namespace tman::ui {

Rect Toolbar::tab_area(std::size_t index) {
    constexpr float kWidth = theme::kBottomWidth / 2;
    return {static_cast<float>(index) * kWidth, 0, kWidth, theme::kToolbarHeight};
}

void Toolbar::update(const Input& input) {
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
    canvas.text("R", theme::kBottomWidth - 8, kTextY + 1, theme::kTextSmall, theme::kSecondary, Align::Right);
}

}  // namespace tman::ui
