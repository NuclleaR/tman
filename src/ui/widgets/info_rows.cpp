#include "ui/widgets/info_rows.hpp"

namespace tman::ui {

void draw_info_rows(Canvas& canvas, const Rect& area, std::span<const InfoRow> rows) {
    constexpr float kRowHeight = 18;
    constexpr float kLabelWidth = 104;

    float y = area.y;
    for (const InfoRow& row : rows) {
        canvas.text(row.label, area.x, y, theme::kTextSmall, theme::kSecondary);
        canvas.text_fit(row.value, area.x + kLabelWidth, y, area.w - kLabelWidth, theme::kTextSmall, theme::kText);
        y += kRowHeight;
    }
}

}  // namespace tman::ui
