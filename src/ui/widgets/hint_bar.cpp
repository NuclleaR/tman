#include "ui/widgets/hint_bar.hpp"

#include <algorithm>

namespace tman::ui {

void draw_hint_bar(Canvas& canvas, std::string_view hints) {
    constexpr float kMaxWidth = theme::kBottomWidth - 16;

    canvas.rect({0, theme::kContentBottom, theme::kBottomWidth, theme::kHintBarHeight}, theme::kSurface);
    if (hints.empty()) {
        return;
    }

    const float scale = theme::kTextSmall * std::min(1.0f, kMaxWidth / canvas.text_width(hints, theme::kTextSmall));
    const float y = theme::kContentBottom + (theme::kHintBarHeight - theme::line_height(scale)) / 2;
    canvas.text(hints, theme::kBottomWidth / 2, y, scale, theme::kSecondary, Align::Center);
}

}  // namespace tman::ui
