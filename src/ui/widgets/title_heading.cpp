#include "ui/widgets/title_heading.hpp"

namespace tman::ui {

void draw_title_heading(Canvas& canvas, const TitleHeading& heading) {
    constexpr float kTop = 38;
    constexpr float kCard = 56;
    constexpr float kTextX = theme::kMargin + kCard + 12;
    constexpr float kTextWidth = theme::kTopWidth - theme::kMargin - kTextX;

    canvas.rounded_rect({theme::kMargin, kTop, kCard, kCard}, theme::kSurface);
    const float size = heading.icon != nullptr ? heading.icon->width() : heading.placeholder_size;
    const float x = theme::kMargin + (kCard - size) / 2;
    const float y = kTop + (kCard - size) / 2;
    if (heading.icon != nullptr) {
        canvas.image(*heading.icon, x, y);
    } else {
        canvas.icon(heading.placeholder, x, y, theme::kSecondary);
    }

    canvas.text_fit(heading.name, kTextX, kTop - 1, kTextWidth, theme::kTextTitle, theme::kText);
    canvas.text_fit(heading.description, kTextX, kTop + 21, kTextWidth, theme::kTextSmall, theme::kSecondary);
    canvas.text_fit(heading.publisher, kTextX, kTop + 38, kTextWidth, theme::kTextSmall, theme::kSecondary);
}

}  // namespace tman::ui
