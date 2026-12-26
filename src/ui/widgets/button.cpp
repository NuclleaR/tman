#include "ui/widgets/button.hpp"

namespace tman::ui {

bool Button::activated(const Input& input, bool focused) const {
    return input.tapped(area) || (focused && input.button(KEY_A));
}

void Button::draw(Canvas& canvas, bool focused, bool held) const {
    constexpr float kBorder = 2;

    canvas.rounded_rect(area, focused ? theme::kAccent : theme::kPressed);
    canvas.rounded_rect(focused ? area.inset(kBorder) : area.inset(1), held ? theme::kPressed : theme::kSurface,
                        theme::kRadius - (focused ? kBorder : 1));

    const float scale = compact ? theme::kTextSmall : theme::kTextBody;
    const float side = compact ? 4 : 8;
    const float y = area.y + (area.h - theme::line_height(scale)) / 2;
    canvas.text_fit(label, area.x + area.w / 2, y, area.w - 2 * side, scale, theme::kText, Align::Center);
}

}  // namespace tman::ui
