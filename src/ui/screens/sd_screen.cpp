// File details migrated from FBI (source/fbi/task/uitask.c), MIT, Copyright (C) 2015-2019 Steveice10.
#include "ui/screens/sd_screen.hpp"

#include <array>
#include <format>

#include "system/error.hpp"
#include "system/text.hpp"
#include "titles/smdh.hpp"
#include "ui/screens/install_screen.hpp"
#include "ui/widgets/info_rows.hpp"
#include "ui/widgets/title_heading.hpp"

namespace tman::ui {
namespace {

using install::CiaInfo;
using install::SdBrowser;
using install::SdEntry;

constexpr Rect kPathBar = {0, 0, theme::kBottomWidth, theme::kToolbarHeight};
constexpr Rect kListArea = {0, theme::kToolbarHeight, theme::kBottomWidth, theme::kHeight - theme::kToolbarHeight};

Icon icon_of(const SdEntry& entry) {
    return entry.kind == SdEntry::Kind::Folder ? Icon::Folder : Icon::Cia;
}

}  // namespace

SdScreen::SdScreen(titles::TitleList& list) : titles_(list), list_(kListArea) {}

void SdScreen::update(App& app, const Input& input) {
    const SdBrowser::State before = browser_.state();
    browser_.update();
    if (before == SdBrowser::State::Loading && browser_.state() == SdBrowser::State::Failed) {
        app.show(DialogContent::message("Error", sys::error_text("Failed to populate file list.", browser_.error())));
    }

    back_held_ = input.held(kPathBar);
    if (input.button(KEY_B) || input.tapped(kPathBar)) {
        go_back(app);
        return;
    }

    const List::Event event = list_.update(input, browser_.entries().size(), browser_.selected_index());
    if (event.select) {
        browser_.select(*event.select);
        install_wanted_ = false;
    }

    const SdEntry* entry = browser_.selected();
    if (entry == nullptr) {
        return;
    }
    if (event.activate && entry->kind == SdEntry::Kind::Folder) {
        browser_.open(entry->path);
        return;
    }
    install_wanted_ = install_wanted_ || event.activate;
    if (const CiaInfo* cia = browser_.selected_cia(); cia != nullptr && install_wanted_) {
        install_wanted_ = false;
        install(app, *entry, *cia);
    }
}

void SdScreen::go_back(App& app) {
    install_wanted_ = false;
    const std::string folder = browser_.folder();
    if (folder == SdBrowser::kRoot) {
        app.pop();
    } else {
        browser_.open(std::string(sys::parent_path(folder)), folder);
    }
}

void SdScreen::install(App& app, const SdEntry& entry, const CiaInfo& cia) {
    if (!cia.valid) {
        app.show(DialogContent::message("Error", "This file is not a valid CIA."));
        return;
    }
    confirm_install(app, {install::RequestSource::SdFile, {entry.path}}, "Install the selected CIA?",
                    [this](bool installed) {
                        if (installed) {
                            titles_.refresh();
                            // The CIA can be deleted now.
                            browser_.reload();
                        }
                    });
}

void SdScreen::draw_top(Canvas& canvas) {
    constexpr float kSmallIcon = 24;

    const SdEntry* entry = browser_.selected();
    if (entry == nullptr) {
        return;
    }

    const CiaInfo* cia = browser_.selected_cia();
    TitleHeading heading{.placeholder = icon_of(*entry), .placeholder_size = kSmallIcon, .name = entry->name};
    if (cia == nullptr) {
        draw_title_heading(canvas, heading);
        return;
    }

    if (!sys::is_blank(cia->name)) {
        heading.name = cia->name;
    }
    heading.icon = cia->icon.get();
    heading.description = cia->description;
    heading.publisher = cia->publisher;
    draw_title_heading(canvas, heading);

    constexpr Rect kDetails = {theme::kMargin, kDetailsTop, theme::kTopWidth - 2 * theme::kMargin, 108};
    if (!cia->valid) {
        const std::array<InfoRow, 2> rows = {{
            {"Size", sys::format_size(cia->file_size)},
            {"Type", "Not a valid CIA"},
        }};
        draw_info_rows(canvas, kDetails, rows);
        return;
    }
    const std::array<InfoRow, 6> rows = {{
        {"File", entry->name},
        {"Size", sys::format_size(cia->file_size)},
        {"Title ID", std::format("{:016X}", cia->title_id)},
        {"Version", sys::format_version(cia->version)},
        {"Region", titles::region_text(cia->region)},
        {"Installed Size", sys::format_size(cia->installed_size)},
    }};
    draw_info_rows(canvas, kDetails, rows);
}

void SdScreen::draw_bottom(Canvas& canvas) {
    constexpr float kTextY = 6;
    constexpr float kPathX = 28;

    const auto& entries = browser_.entries();
    const char* message = "No folders or CIA files";
    if (browser_.state() == SdBrowser::State::Loading) {
        message = "Loading…";
    } else if (browser_.state() == SdBrowser::State::Failed) {
        message = "The folder could not be read.";
    }
    list_.draw(
        canvas, entries.size(), browser_.selected_index(),
        [&](std::size_t index) { return List::Row{icon_of(entries[index]), entries[index].name}; }, message);

    canvas.rect(kPathBar, back_held_ ? theme::kPressed : theme::kSurface);
    canvas.text("B", 8, kTextY + 1, theme::kTextSmall, theme::kSecondary);
    canvas.text_fit(browser_.folder(), kPathX, kTextY, theme::kBottomWidth - kPathX - 8, theme::kTextBody,
                    theme::kText);
}

}  // namespace tman::ui
