// Title details migrated from FBI (source/fbi/task/uitask.c), MIT, Copyright (C) 2015-2019 Steveice10.
#include "ui/screens/titles_screen.hpp"

#include <array>
#include <format>

#include "system/error.hpp"
#include "system/text.hpp"
#include "titles/smdh.hpp"
#include "ui/widgets/info_rows.hpp"

namespace tman::ui {
namespace {

using titles::Title;
using titles::TitleList;

constexpr Rect kGridArea = {0, theme::kToolbarHeight, theme::kBottomWidth, theme::kHeight - theme::kToolbarHeight};

const char* media_text(FS_MediaType media) {
    switch (media) {
        case MEDIATYPE_NAND:
            return "NAND";
        case MEDIATYPE_SD:
            return "SD";
        default:
            return "Game Card";
    }
}

std::string version_text(u16 version) {
    return std::format("{} ({}.{}.{})", version, (version >> 10) & 0x3F, (version >> 4) & 0x3F, version & 0xF);
}

void draw_heading(Canvas& canvas, const Title& title) {
    constexpr float kTop = 38;
    constexpr float kCard = 56;
    constexpr float kTextX = theme::kMargin + kCard + 12;
    constexpr float kTextWidth = theme::kTopWidth - theme::kMargin - kTextX;

    canvas.rounded_rect({theme::kMargin, kTop, kCard, kCard}, theme::kSurface);
    const float size = title.icon != nullptr ? title.icon->size() : 48;
    const float x = theme::kMargin + (kCard - size) / 2;
    const float y = kTop + (kCard - size) / 2;
    if (title.icon != nullptr) {
        canvas.image(*title.icon, x, y);
    } else {
        canvas.icon(Icon::TitlePlaceholder, x, y, theme::kSecondary);
    }

    const std::string& name = sys::is_blank(title.name) ? title.list_name : title.name;
    canvas.text_fit(name, kTextX, kTop - 1, kTextWidth, theme::kTextTitle, theme::kText);
    canvas.text_fit(title.description, kTextX, kTop + 21, kTextWidth, theme::kTextSmall, theme::kSecondary);
    canvas.text_fit(title.publisher, kTextX, kTop + 38, kTextWidth, theme::kTextSmall, theme::kSecondary);
}

}  // namespace

TitlesScreen::TitlesScreen(TitleList& list) : list_(list), grid_(kGridArea) {
    list_.refresh();
}

void TitlesScreen::update(App& app, const Input& input) {
    const TitleList::State before = list_.state();
    list_.update();
    if (before == TitleList::State::Loading && list_.state() == TitleList::State::Failed) {
        app.show(DialogContent::message("Error", sys::error_text("Failed to load titles.", list_.error())));
    }

    if (input.button(KEY_X)) {
        list_.refresh();
        return;
    }

    const IconGrid::Event event = grid_.update(input, list_.titles().size(), list_.selected_index());
    if (event.select) {
        list_.select(*event.select);
    }
}

void TitlesScreen::draw_top(Canvas& canvas) {
    const Title* title = list_.selected();
    if (title == nullptr) {
        return;
    }

    draw_heading(canvas, *title);

    const std::array<InfoRow, 6> rows = {{
        {"Title ID", std::format("{:016X}", title->id)},
        {"Media Type", media_text(title->media)},
        {"Version", version_text(title->version)},
        {"Product Code", title->product_code},
        {"Region", titles::region_text(title->region)},
        {"Size", sys::format_size(title->size)},
    }};
    draw_info_rows(canvas, {theme::kMargin, 112, theme::kTopWidth - 2 * theme::kMargin, 108}, rows);
}

void TitlesScreen::draw_bottom(Canvas& canvas) {
    const auto& titles = list_.titles();
    const char* message = "No titles";
    if (list_.state() == TitleList::State::Loading) {
        message = "Loading titles…";
    } else if (list_.state() == TitleList::State::Failed) {
        message = "Titles could not be loaded. Press X to retry.";
    }

    grid_.draw(
        canvas, titles.size(), list_.selected_index(), [&](std::size_t index) { return titles[index].icon.get(); },
        message);
}

}  // namespace tman::ui
