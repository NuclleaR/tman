// File details migrated from FBI (source/fbi/task/uitask.c), MIT, Copyright (C) 2015-2019 Steveice10.
#include "ui/screens/files_screen.hpp"

#include <strings.h>

#include <algorithm>
#include <format>
#include <memory>
#include <utility>

#include "files/protection.hpp"
#include "ftp/ftp_server.hpp"
#include "system/error.hpp"
#include "system/fs.hpp"
#include "system/text.hpp"
#include "titles/smdh.hpp"
#include "ui/keyboard.hpp"
#include "ui/screens/file_actions_screen.hpp"
#include "ui/screens/file_operation_screen.hpp"
#include "ui/screens/install_screen.hpp"
#include "ui/widgets/info_rows.hpp"
#include "ui/widgets/title_heading.hpp"

namespace tman::ui {
namespace {

using files::CiaInfo;
using files::FileBrowser;
using files::FileOperation;
using files::Item;
using sys::FilesLayout;
using sys::FilesView;

constexpr float kPathBarHeight = 24;
constexpr float kPathBarBottom = theme::kToolbarHeight + kPathBarHeight;
constexpr float kMenuWidth = 32;
constexpr float kRowHeight = 28;
constexpr float kSmallIcon = 24;
static_assert(theme::kHeaderHeight == theme::kToolbarHeight);

constexpr Rect kTopFiles = {0, kPathBarBottom, theme::kTopWidth, theme::kHeight - kPathBarBottom};
constexpr Rect kBottomFiles = {0, kPathBarBottom, theme::kBottomWidth, theme::kContentBottom - kPathBarBottom};
// Both work only with the files at the bottom.
constexpr Rect kPathButton = {0, theme::kToolbarHeight, theme::kBottomWidth - kMenuWidth, kPathBarHeight};
constexpr Rect kMenuButton = {kPathButton.w, theme::kToolbarHeight, kMenuWidth, kPathBarHeight};

constexpr Rect kActionsArea = {8, 82, theme::kBottomWidth - 16, theme::kContentBottom - 82 - 4};

constexpr IconGrid::Style kTopGrid = {.cell_width = 76, .cell_height = 58, .icon_size = 40, .names = true, .for_files = true};
constexpr IconGrid::Style kBottomGrid = {.cell_width = 60, .cell_height = 52, .icon_size = 34, .names = true, .for_files = true};

Icon icon_of(const Item& item) {
    switch (item.kind) {
        case Item::Kind::Folder:
            return Icon::Folder;
        case Item::Kind::Cia:
            return Icon::Cia;
        default:
            return Icon::File;
    }
}

std::vector<std::string> paths_of(const std::vector<Item>& items) {
    std::vector<std::string> paths;
    for (const Item& item : items) {
        paths.push_back(item.path);
    }
    return paths;
}

std::vector<std::string> cia_paths(const std::vector<Item>& items) {
    std::vector<std::string> paths;
    for (const Item& item : items) {
        if (item.kind == Item::Kind::Cia) {
            paths.push_back(item.path);
        }
    }
    return paths;
}

// The end of a path is more useful than its start.
std::string shorten_path(const Canvas& canvas, const std::string& path, float max_width, float scale) {
    std::string text = path;
    std::size_t start = 0;
    while (canvas.text_width(text, scale) > max_width) {
        const std::size_t slash = path.find('/', start + 1);
        if (slash == std::string::npos || slash + 1 == path.size()) {
            break;
        }
        start = slash;
        text = "…" + path.substr(start);
    }
    return text;
}

// Returns false and tells the user when a transfer runs.
bool block_ftp(App& app) {
    if (ftp::Server::block_transfers()) {
        return true;
    }
    app.show(DialogContent::message("Error", "An FTP transfer is running. Try again when it ends."));
    return false;
}

void show_error(App& app, const char* what, const std::string& name, Result result) {
    app.show(DialogContent::message(
        "Error", result == sys::kNameExists ? name + " already exists." : sys::error_text(what, result)));
}

}  // namespace

FilesScreen::FilesScreen(titles::TitleList& titles, sys::SettingsStore& settings)
    : titles_(titles),
      settings_(settings),
      layout_(settings.get().files_layout),
      view_(settings.get().files_view),
      saved_view_(view_),
      list_(kTopFiles),
      grid_(kTopFiles),
      action_grid_(kActionsArea) {
    make_views();
}

void FilesScreen::make_views() {
    const Rect& area = files_at_top() ? kTopFiles : kBottomFiles;
    list_ = List(area, kRowHeight, true);
    grid_ = IconGrid(area, files_at_top() ? kTopGrid : kBottomGrid);
}

void FilesScreen::apply_settings() {
    const sys::Settings& settings = settings_.get();
    browser_.show_hidden(settings.show_hidden_files);
    if (settings.files_view != saved_view_) {
        saved_view_ = settings.files_view;
        view_ = saved_view_;
    }
    if (settings.files_layout != layout_) {
        layout_ = settings.files_layout;
        actions_focused_ = false;
        make_views();
    }
}

void FilesScreen::choose_view(App& app, FilesView view) {
    if (view == view_) {
        return;
    }
    view_ = view;
    sys::Settings settings = settings_.get();
    settings.files_view = view;
    const Result result = settings_.save(settings);
    if (R_FAILED(result)) {
        app.show(DialogContent::message("Error", sys::error_text("Failed to save the settings.", result)));
    }
    saved_view_ = settings_.get().files_view;
}

void FilesScreen::on_show(App&) {
    actions_focused_ = false;
    if (browser_.opened()) {
        browser_.reload();
    } else {
        browser_.open(FileBrowser::kRoot);
    }
}

FilesScreen::Actions FilesScreen::actions() const {
    const bool has_targets = browser_.selected() != nullptr;
    const bool waiting = !waiting_.paths.empty();
    Actions actions = {{
        {"Install", browser_.target_cia_count() > 0},
        {"Install all", browser_.cia_count() > 1 && browser_.mark_count() == 0},
        {"Paste", waiting},
        {"Copy", has_targets},
        {"Move", has_targets},
        {"Delete", has_targets},
        {"Rename", has_targets && browser_.mark_count() <= 1},
        {"New folder", true},
        {"Mark all", browser_.mark_count() < browser_.items().size()},
        {"Clear waiting items", waiting},
        {"Refresh", true},
    }};
    return actions;
}

void FilesScreen::update(App& app, const Input& input) {
    apply_settings();

    const FileBrowser::State before = browser_.state();
    const auto [first, last] = grid_.visible(browser_.items().size());
    browser_.want_icons(first, view_ == FilesView::Grid ? last : first);
    browser_.update();
    if (before == FileBrowser::State::Loading && browser_.state() == FileBrowser::State::Failed) {
        app.show(DialogContent::message("Error", sys::error_text("Failed to read the folder.", browser_.error())));
    }

    if (input.button(KEY_ZL) || input.button(KEY_ZR)) {
        choose_view(app, input.button(KEY_ZL) ? FilesView::List : FilesView::Grid);
        return;
    }

    if (files_at_top()) {
        const Actions possible = actions();
        if (const std::optional<std::size_t> pressed = action_grid_.update(input, possible, actions_focused_)) {
            // The marks are usually for another action.
            actions_focused_ = actions_focused_ && *pressed == kMarkAll;
            run(app, static_cast<Action>(*pressed));
            return;
        }
        if (actions_focused_) {
            actions_focused_ = !input.button(KEY_B);
        } else {
            // The stylus is on the other screen.
            Input buttons;
            buttons.pressed = input.pressed;
            buttons.repeated = input.repeated;
            update_files(app, buttons);
        }
    } else {
        path_held_ = input.held(kPathButton);
        menu_held_ = input.held(kMenuButton);
        if (input.tapped(kPathButton)) {
            go_back();
            return;
        }
        if (input.tapped(kMenuButton)) {
            open_actions(app);
            return;
        }
        update_files(app, input);
    }
    install_wanted(app);
}

void FilesScreen::update_files(App& app, const Input& input) {
    if (input.button(KEY_B)) {
        go_back();
        return;
    }
    if (input.button(KEY_X)) {
        open_actions(app);
        return;
    }

    const std::size_t count = browser_.items().size();
    const std::size_t selected = browser_.selected_index();
    if (input.button(KEY_Y) && count > 0) {
        browser_.toggle_mark(selected);
        browser_.select(std::min(selected + 1, count - 1));
        return;
    }

    std::optional<std::size_t> select;
    std::optional<std::size_t> mark;
    bool activate = false;
    if (view_ == FilesView::List) {
        const List::Event event = list_.update(input, count, selected);
        select = event.select;
        mark = event.mark;
        activate = event.activate;
    } else {
        const IconGrid::Event event = grid_.update(input, count, selected);
        select = event.select;
        mark = event.mark;
        activate = event.activate;
    }
    if (mark) {
        browser_.toggle_mark(*mark);
    }
    if (select) {
        browser_.select(*select);
    }

    const Item* item = browser_.selected();
    if (!activate || item == nullptr) {
        return;
    }
    if (item->is_folder()) {
        browser_.open(std::string(item->path));
    } else {
        open_actions(app);
    }
}

void FilesScreen::go_back() {
    if (browser_.mark_count() > 0) {
        browser_.clear_marks();
    } else if (!browser_.in_root()) {
        const std::string folder = browser_.folder();
        browser_.open(std::string(sys::parent_path(folder)), folder);
    }
}

void FilesScreen::open_actions(App& app) {
    const Actions all = actions();
    if (files_at_top()) {
        actions_focused_ = true;
        action_grid_.focus_first(all);
        return;
    }

    std::vector<FileActionsScreen::Option> options;
    for (std::size_t i = 0; i < all.size(); i++) {
        if (all[i].possible) {
            options.push_back({std::string(all[i].label), i});
        }
    }
    const std::vector<Item> targets = browser_.targets();
    app.push(std::make_unique<FileActionsScreen>(
        targets.empty() ? browser_.folder() : items_text(paths_of(targets)), std::move(options),
        [this](Canvas& canvas) { draw_details(canvas); },
        [this, &app](std::size_t action) { run(app, static_cast<Action>(action)); }));
}

void FilesScreen::run(App& app, Action action) {
    install_wanted_.clear();
    switch (action) {
        case kInstall: {
            const std::vector<Item> targets = browser_.targets();
            std::vector<std::string> paths = cia_paths(targets);
            if (paths.size() == 1 && browser_.selected() != nullptr && browser_.selected()->path == paths.front()) {
                install_wanted_ = paths.front();
            } else {
                install(app, std::move(paths));
            }
            break;
        }
        case kInstallAll:
            install(app, cia_paths(browser_.items()));
            break;
        case kPaste:
            paste(app);
            break;
        case kCopy:
        case kMove:
            set_waiting(app, action == kMove);
            break;
        case kDelete:
            start(app, {.kind = FileOperation::Kind::Delete, .sources = paths_of(browser_.targets())});
            break;
        case kRename:
            rename(app);
            break;
        case kNewFolder:
            make_folder(app);
            break;
        case kMarkAll:
            browser_.mark_all();
            break;
        case kClearWaiting:
            waiting_ = {};
            break;
        case kRefresh:
            browser_.reload();
            break;
        case kActionCount:
            break;
    }
}

void FilesScreen::install_wanted(App& app) {
    if (install_wanted_.empty()) {
        return;
    }
    const Item* item = browser_.selected();
    if (item == nullptr || item->path != install_wanted_) {
        install_wanted_.clear();
        return;
    }
    const CiaInfo* cia = browser_.selected_cia();
    if (cia == nullptr) {
        return;
    }
    std::string path = std::exchange(install_wanted_, {});
    if (cia->valid) {
        install(app, {std::move(path)});
    } else {
        app.show(DialogContent::message("Error", "This file is not a valid CIA."));
    }
}

void FilesScreen::install(App& app, std::vector<std::string> paths) {
    const std::string question =
        paths.size() == 1 ? "Install the selected CIA?" : std::format("Install {} CIA files?", paths.size());
    confirm_install(app, {install::RequestSource::SdFile, std::move(paths)}, question, [this](bool installed) {
        if (installed) {
            titles_.refresh();
            // The files can be deleted now.
            browser_.reload();
        }
    });
}

void FilesScreen::confirm_change(App& app, const std::vector<std::string>& paths, std::function<void()> on_yes) {
    const std::string loss = files::loss_text(paths);
    if (loss.empty()) {
        on_yes();
        return;
    }
    app.show(DialogContent::yes_no("Warning", std::format("{}\n{}\nContinue?", items_text(paths), loss)),
             [on_yes = std::move(on_yes)](int answer) {
                 if (answer == Dialog::kYes) {
                     on_yes();
                 }
             });
}

void FilesScreen::set_waiting(App& app, bool move) {
    std::vector<std::string> paths = paths_of(browser_.targets());
    if (!move) {
        waiting_ = {.paths = std::move(paths), .move = false};
        return;
    }
    confirm_change(app, paths, [this, paths] { waiting_ = {.paths = paths, .move = true}; });
}

void FilesScreen::paste(App& app) {
    const std::string& folder = browser_.folder();
    // They all come from one folder. A copy in the same folder can get another name.
    if (waiting_.move && strcasecmp(std::string(sys::parent_path(waiting_.paths.front())).c_str(), folder.c_str()) == 0) {
        app.show(DialogContent::message("Error", std::format("{} {} already in this folder.", items_text(waiting_.paths),
                                                             waiting_.paths.size() == 1 ? "is" : "are")));
        return;
    }
    for (const std::string& path : waiting_.paths) {
        if (path.ends_with('/') && strncasecmp(path.c_str(), folder.c_str(), path.size()) == 0) {
            app.show(DialogContent::message(
                "Error", std::format("The folder {} cannot be pasted into itself.", sys::path_file(path))));
            return;
        }
    }
    start(app, {.kind = waiting_.move ? FileOperation::Kind::Move : FileOperation::Kind::Copy,
                .sources = waiting_.paths,
                .destination = folder});
}

void FilesScreen::start(App& app, FileOperation::Request request) {
    if (!block_ftp(app)) {
        return;
    }
    app.push(std::make_unique<FileOperationScreen>(app, std::move(request), [this](const FileOperation& operation) {
        ftp::Server::unblock_transfers();
        const FileOperation::Kind kind = operation.request().kind;
        if (kind == FileOperation::Kind::Move) {
            // Empty after a success.
            waiting_.paths = operation.remaining();
        } else if (kind == FileOperation::Kind::Copy && R_SUCCEEDED(operation.result())) {
            waiting_ = {};
        }
        browser_.reload();
    }));
}

void FilesScreen::rename(App& app) {
    const std::vector<Item> targets = browser_.targets();
    if (targets.size() != 1) {
        return;
    }
    confirm_change(app, paths_of(targets), [this, &app, item = targets.front()] { enter_new_name(app, item); });
}

void FilesScreen::enter_new_name(App& app, const Item& item) {
    const std::optional<std::string> name = enter_name(app, "New name", item.name);
    if (!name || *name == item.name) {
        return;
    }
    if (const char* problem = sys::name_problem(*name)) {
        app.show(DialogContent::message("Error", problem));
        return;
    }
    if (!block_ftp(app)) {
        return;
    }
    const Result result = sys::rename_item(item.path, *name, item.is_folder());
    ftp::Server::unblock_transfers();
    if (R_FAILED(result)) {
        show_error(app, "Failed to rename.", *name, result);
        browser_.reload();
        return;
    }
    browser_.reload(std::string(sys::parent_path(item.path)) + *name + (item.is_folder() ? "/" : ""));
}

void FilesScreen::make_folder(App& app) {
    const std::optional<std::string> name = enter_name(app, "Name of the new folder", {});
    if (!name) {
        return;
    }
    if (const char* problem = sys::name_problem(*name)) {
        app.show(DialogContent::message("Error", problem));
        return;
    }
    if (!block_ftp(app)) {
        return;
    }
    const std::string path = browser_.folder() + *name + "/";
    const Result result = sys::create_folder(path);
    ftp::Server::unblock_transfers();
    if (R_FAILED(result)) {
        show_error(app, "Failed to create the folder.", *name, result);
        return;
    }
    browser_.reload(path);
}

std::string FilesScreen::waiting_text() const {
    const std::size_t count = waiting_.paths.size();
    return count == 0 ? std::string()
                      : std::format("{} {} to {}", count, count == 1 ? "item" : "items", waiting_.move ? "move" : "copy");
}

void FilesScreen::draw_path_bar(Canvas& canvas) const {
    constexpr float kTextY = theme::kToolbarHeight + (kPathBarHeight - theme::line_height(theme::kTextSmall)) / 2;
    constexpr float kSide = 10;

    const float width = files_at_top() ? theme::kTopWidth : theme::kBottomWidth;
    canvas.rect({0, theme::kToolbarHeight, width, kPathBarHeight}, theme::kPressed);

    float left = kSide;
    float right = width - kSide;
    if (files_at_top()) {
        if (browser_.mark_count() > 0) {
            const std::string marked = std::format("{} marked", browser_.mark_count());
            canvas.text(marked, right, kTextY, theme::kTextSmall, theme::kAccent, Align::Right);
            right -= canvas.text_width(marked, theme::kTextSmall) + kSide;
        }
    } else {
        constexpr float kIconSize = 16;
        if (path_held_ && !browser_.in_root()) {
            canvas.rect(kPathButton, theme::kSurface);
        }
        if (menu_held_) {
            canvas.rect(kMenuButton, theme::kSurface);
        }
        canvas.icon(Icon::Menu, kMenuButton.x + (kMenuWidth - kIconSize) / 2,
                    kMenuButton.y + (kPathBarHeight - kIconSize) / 2, theme::kText);
        if (!browser_.in_root()) {
            canvas.text("←", 8, kTextY, theme::kTextSmall, theme::kSecondary);
            left = 28;
        }
        right = kPathButton.right() - 4;
    }
    canvas.text_fit(shorten_path(canvas, browser_.folder(), right - left, theme::kTextSmall), left, kTextY, right - left,
                    theme::kTextSmall, theme::kText);
}

void FilesScreen::draw_files(Canvas& canvas) const {
    const auto& items = browser_.items();
    const char* message = "This folder is empty.";
    if (browser_.state() == FileBrowser::State::Loading) {
        message = "Loading…";
    } else if (browser_.state() == FileBrowser::State::Failed) {
        message = "The folder could not be read.";
    }

    if (view_ == FilesView::List) {
        list_.draw(
            canvas, items.size(), browser_.selected_index(),
            [&](std::size_t index) {
                const Item& item = items[index];
                return List::Row{.icon = icon_of(item),
                                 .text = item.name,
                                 .value = item.is_folder() ? std::string() : sys::format_size(item.size),
                                 .marked = browser_.marked(index)};
            },
            message);
    } else {
        grid_.draw(
            canvas, items.size(),
            [&](std::size_t index) {
                const Item& item = items[index];
                return IconGrid::Cell{.icon = browser_.icon(index),
                                      .placeholder = icon_of(item),
                                      .placeholder_size = kSmallIcon,
                                      .name = item.name,
                                      .marked = browser_.marked(index)};
            },
            message);
    }
    draw_path_bar(canvas);
}

void FilesScreen::draw_details(Canvas& canvas) const {
    constexpr Rect kDetails = {theme::kMargin, kDetailsTop, theme::kTopWidth - 2 * theme::kMargin, 108};
    constexpr float kStatusY = 222;

    std::string status = browser_.mark_count() > 0 ? std::format("{} marked", browser_.mark_count()) : std::string();
    if (!waiting_.paths.empty()) {
        status += (status.empty() ? "" : ", ") + waiting_text();
    }
    canvas.text(status, theme::kMargin, kStatusY, theme::kTextSmall, theme::kAccent);

    const Item* item = browser_.selected();
    if (item == nullptr) {
        return;
    }

    TitleHeading heading{.placeholder = icon_of(*item), .placeholder_size = kSmallIcon, .name = item->name};
    const CiaInfo* cia = browser_.selected_cia();
    if (cia == nullptr || !cia->valid) {
        draw_title_heading(canvas, heading);
        std::vector<InfoRow> rows;
        if (!item->is_folder()) {
            rows.push_back({"Size", sys::format_size(item->size)});
        }
        if (cia != nullptr) {
            rows.push_back({"Type", "Not a valid CIA"});
        }
        draw_info_rows(canvas, kDetails, rows);
        return;
    }

    if (!sys::is_blank(cia->name)) {
        heading.name = cia->name;
    }
    heading.icon = cia->icon.get();
    heading.description = cia->description;
    heading.publisher = cia->publisher;
    draw_title_heading(canvas, heading);

    const std::array<InfoRow, 6> rows = {{
        {"File", item->name},
        {"Size", sys::format_size(item->size)},
        {"Title ID", std::format("{:016X}", cia->title_id)},
        {"Version", sys::format_version(cia->version)},
        {"Region", titles::region_text(cia->region)},
        {"Installed Size", sys::format_size(cia->installed_size)},
    }};
    draw_info_rows(canvas, kDetails, rows);
}

void FilesScreen::draw_short_details(Canvas& canvas) const {
    constexpr float kLeft = 10;
    constexpr float kWidth = theme::kBottomWidth - 2 * kLeft;
    constexpr float kTop = theme::kToolbarHeight + 5;

    if (const Item* item = browser_.selected()) {
        canvas.text_fit(item->name, kLeft, kTop, kWidth, theme::kTextBody, theme::kText);

        std::string line = item->is_folder() ? "Folder" : sys::format_size(item->size);
        if (const CiaInfo* cia = browser_.selected_cia()) {
            if (!cia->valid) {
                line += ", not a valid CIA";
            } else {
                line += ", version " + sys::format_version(cia->version);
                if (!sys::is_blank(cia->name)) {
                    line = cia->name + ", " + line;
                }
            }
        }
        canvas.text_fit(line, kLeft, kTop + 16, kWidth, theme::kTextSmall, theme::kSecondary);
    }
    canvas.text(waiting_text(), kLeft, kTop + 31, theme::kTextSmall, theme::kAccent);
}

void FilesScreen::draw_top(Canvas& canvas) {
    if (files_at_top()) {
        draw_files(canvas);
    } else {
        draw_details(canvas);
    }
}

void FilesScreen::draw_bottom(Canvas& canvas) {
    if (!files_at_top()) {
        draw_files(canvas);
        return;
    }
    draw_short_details(canvas);
    action_grid_.draw(canvas, actions(), actions_focused_);
}

std::string FilesScreen::hints() const {
    if (actions_focused_) {
        return "B: Files";
    }
    std::string hints = "X: Actions, Y: Mark";
    if (browser_.mark_count() > 0) {
        hints += ", B: Clear marks";
    } else if (!browser_.in_root()) {
        hints += ", B: Back";
    }
    return hints;
}

}  // namespace tman::ui
