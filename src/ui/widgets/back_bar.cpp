#include "ui/widgets/back_bar.hpp"

namespace tman::ui {

void draw_back_bar(Canvas& canvas, std::string_view text, bool held) {
    constexpr float kTextY = 6;
    constexpr float kTextX = 28;

    canvas.rect(kBackBar, held ? theme::kPressed : theme::kSurface);
    canvas.text("←", 8, kTextY, theme::kTextBody, theme::kSecondary);
    canvas.text_fit(text, kTextX, kTextY, theme::kBottomWidth - kTextX - 8, theme::kTextBody, theme::kText);
}

}  // namespace tman::ui
