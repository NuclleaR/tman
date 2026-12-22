#include "ui/widgets/scroll_bar.hpp"

#include <algorithm>

namespace tman::ui {

void draw_scroll_bar(Canvas& canvas, const Rect& area, float scroll, float range) {
    constexpr float kPadding = 6;
    constexpr float kMinThumb = 16;

    if (range <= 0) {
        return;
    }
    const float track = area.h - 2 * kPadding;
    const float thumb = std::max(kMinThumb, track * area.h / (area.h + range));
    const float y = area.y + kPadding + (track - thumb) * scroll / range;
    canvas.rounded_rect({area.right() - 5, y, 3, thumb}, theme::kSecondary, 1.5f);
}

}  // namespace tman::ui
