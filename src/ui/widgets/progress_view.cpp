// Texts migrated from FBI (source/fbi/action/installurl.c), MIT, Copyright (C) 2015-2019 Steveice10.
#include "ui/widgets/progress_view.hpp"

#include <algorithm>
#include <format>

#include "system/text.hpp"

namespace tman::ui {

void draw_progress(Canvas& canvas, const Rect& area, const install::Progress& progress) {
    constexpr float kBarHeight = 8;
    constexpr float kTextTop = kBarHeight + 10;

    const double fraction =
        progress.total != 0 ? std::min(static_cast<double>(progress.done) / progress.total, 1.0) : 0.0;

    canvas.rounded_rect({area.x, area.y, area.w, kBarHeight}, theme::kPressed, kBarHeight / 2);
    if (fraction > 0) {
        const float width = std::max(static_cast<float>(area.w * fraction), kBarHeight);
        canvas.rounded_rect({area.x, area.y, width, kBarHeight}, theme::kAccent, kBarHeight / 2);
    }

    const std::string size = progress.total != 0 ? std::format("{} / {}", sys::format_size(progress.done),
                                                               sys::format_size(progress.total))
                                                 : sys::format_size(progress.done);
    const float first = area.y + kTextTop;
    canvas.text(size, area.x, first, theme::kTextSmall, theme::kText);

    const float second = first + theme::line_height(theme::kTextSmall) + 4;
    canvas.text(std::format("{}/s", sys::format_size(progress.bytes_per_second)), area.x, second, theme::kTextSmall,
                theme::kSecondary);

    if (progress.total == 0) {
        return;
    }
    canvas.text(std::format("{}%", static_cast<int>(fraction * 100)), area.right(), first, theme::kTextSmall,
                theme::kText, Align::Right);
    canvas.text(std::format("ETA {}", sys::format_duration(progress.remaining_seconds)), area.right(), second,
                theme::kTextSmall, theme::kSecondary, Align::Right);
}

}  // namespace tman::ui
