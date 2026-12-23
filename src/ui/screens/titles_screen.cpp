// Title details migrated from FBI (source/fbi/task/uitask.c), MIT, Copyright (C) 2015-2019 Steveice10.
#include "ui/screens/titles_screen.hpp"

#include <array>
#include <format>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "ftp/ftp_server.hpp"
#include "system/error.hpp"
#include "system/task.hpp"
#include "system/text.hpp"
#include "titles/smdh.hpp"
#include "titles/title_actions.hpp"
#include "ui/widgets/info_rows.hpp"
#include "ui/widgets/progress_view.hpp"
#include "ui/widgets/title_heading.hpp"

namespace tman::ui {
namespace {

using titles::Title;
using titles::TitleList;

constexpr Rect kGridArea = {0, theme::kToolbarHeight, theme::kBottomWidth, theme::kContentHeight};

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

// Options of the action dialog. A title offers only those that are possible for it.
enum Action { kLaunch, kDelete, kDeleteWithTicket };

// The title that an action works on.
struct Target {
    u64 id;
    FS_MediaType media;
    std::string name;
};

// Covers the tabs while an action runs, so that the user cannot start another one.
class ActionScreen : public Screen {
public:
    ActionScreen(std::string heading, Target target) : target_(std::move(target)), heading_(std::move(heading)) {}

    void update(App&, const Input&) override {}

    void draw_top(Canvas& canvas) override {
        constexpr std::size_t kMaxLines = 9;
        canvas.text(heading_, theme::kMargin, 60, theme::kTextTitle, theme::kText);
        canvas.text_wrapped(target_.name, theme::kMargin, 90, theme::kTopWidth - 2 * theme::kMargin,
                            theme::kTextSmall, theme::kSecondary, kMaxLines);
    }

    void draw_bottom(Canvas&) override {}

protected:
    const Target target_;

private:
    std::string heading_;
};

class DeleteScreen : public ActionScreen {
public:
    DeleteScreen(TitleList& list, Target target, bool with_ticket)
        : ActionScreen("Deleting", std::move(target)), list_(list), with_ticket_(with_ticket) {}

    void on_show(App& app) override {
        const Result result = worker_.start([this](sys::Worker&) { return run(); }, sys::Worker::kListPriority);
        if (R_FAILED(result)) {
            finish(app, result);
        }
    }

    void update(App& app, const Input&) override {
        if (!ended_ && !worker_.running()) {
            finish(app, worker_.result());
        }
    }

private:
    // Runs in the worker.
    Result run() {
        const Result result = titles::delete_title(target_.media, target_.id);
        title_deleted_ = R_SUCCEEDED(result);
        return title_deleted_ && with_ticket_ ? titles::delete_ticket(target_.id) : result;
    }

    void finish(App& app, Result result) {
        ended_ = true;
        app.pop();

        if (title_deleted_) {
            list_.refresh();
        }
        if (R_SUCCEEDED(result)) {
            app.show(DialogContent::message("Success", "Title deleted."));
        } else {
            const char* what = title_deleted_ ? "Title deleted, but its ticket could not be deleted."
                                              : "Failed to delete title.";
            app.show(DialogContent::message("Error", sys::error_text(what, result)));
        }
    }

    TitleList& list_;
    const bool with_ticket_;
    bool title_deleted_ = false;
    bool ended_ = false;

    // Last member: its destructor waits for the thread that uses the others.
    sys::Worker worker_;
};

void launch(App& app, sys::Wireless& wireless, const Target& target) {
    const bool turned_off = wireless.restore();
    const Result result = titles::launch_title(target.media, target.id);
    if (R_FAILED(result)) {
        if (turned_off) {
            wireless.turn_on();
        }
        ftp::Server::unblock_transfers();
        app.show(DialogContent::message("Error", sys::error_text("Failed to launch title.", result)));
        return;
    }
    // Stays until the system closes the app.
    app.push(std::make_unique<ActionScreen>("Launching", target));
}

// Launching closes the app and its servers, so it asks only when that stops an FTP transfer.
void start_launch(App& app, sys::Wireless& wireless, const Target& target) {
    if (ftp::Server::block_transfers()) {
        launch(app, wireless, target);
        return;
    }
    app.show(DialogContent::yes_no(
                 "Launch", "An FTP transfer is running. Launching this title will stop it. Launch anyway?"),
             [&app, &wireless, target](int answer) {
                 if (answer == Dialog::kYes) {
                     launch(app, wireless, target);
                 }
             });
}

void confirm_delete(App& app, TitleList& list, const Target& target, bool with_ticket) {
    const char* question = with_ticket ? "Delete the selected title and ticket?\n" : "Delete the selected title?\n";
    app.show(DialogContent::yes_no("Delete", question + target.name),
             [&app, &list, target, with_ticket](int answer) {
                 if (answer == Dialog::kYes) {
                     app.push(std::make_unique<DeleteScreen>(list, target, with_ticket));
                 }
             });
}

void draw_loading(Canvas& canvas, const TitleList::Progress& progress) {
    constexpr float kCenter = theme::kBottomWidth / 2;
    constexpr float kBarWidth = 200;
    constexpr float kTop = 94;

    canvas.text("Loading titles…", kCenter, kTop, theme::kTextBody, theme::kText, Align::Center);
    const bool counted = progress.total != 0;
    draw_progress_bar(canvas, kCenter - kBarWidth / 2, kTop + 26, kBarWidth,
                      counted ? static_cast<double>(progress.done) / progress.total : 0);
    if (counted) {
        canvas.text(std::format("{} of {}", progress.done, progress.total), kCenter, kTop + 44, theme::kTextSmall,
                    theme::kSecondary, Align::Center);
    }
}

}  // namespace

TitlesScreen::TitlesScreen(TitleList& list, const sys::SettingsStore& settings, sys::Wireless& wireless)
    : list_(list), settings_(settings), wireless_(wireless), grid_(kGridArea) {
    apply_settings();
    list_.refresh();
}

void TitlesScreen::apply_settings() {
    const sys::Settings& settings = settings_.get();
    list_.set_view({.show_hidden = settings.show_hidden_titles, .order = settings.title_order});
}

void TitlesScreen::update(App& app, const Input& input) {
    apply_settings();
    const TitleList::State before = list_.state();
    list_.update();
    if (before == TitleList::State::Loading && list_.state() == TitleList::State::Failed) {
        app.show(DialogContent::message("Error", sys::error_text("Failed to load titles.", list_.error())));
    }

    // Only the progress is visible until the list is complete.
    if (list_.state() == TitleList::State::Loading) {
        return;
    }

    if (input.button(KEY_X)) {
        list_.refresh();
        return;
    }

    const IconGrid::Event event = grid_.update(input, list_.titles().size(), list_.selected_index());
    if (event.select) {
        list_.select(*event.select);
    }
    if (event.activate) {
        open_actions(app);
    }
}

void TitlesScreen::open_actions(App& app) {
    const Title* title = list_.selected();
    if (title == nullptr) {
        return;
    }

    // The list can change while the dialogs are open, so they keep their own copy.
    const Target target = {.id = title->id, .media = title->media, .name = title->list_name};

    const bool on_card = target.media == MEDIATYPE_GAME_CARD;
    std::vector<std::string> options;
    std::vector<int> actions;
    if (on_card || titles::is_launchable(target.id)) {
        options.emplace_back("Launch");
        actions.push_back(kLaunch);
    }
    // Without its system titles the console can stop working.
    if (!on_card && !titles::is_system_title(target.id)) {
        options.insert(options.end(), {"Delete", "Delete with ticket"});
        actions.insert(actions.end(), {kDelete, kDeleteWithTicket});
    }
    if (actions.empty()) {
        app.show(DialogContent::message(target.name, "This part of the system cannot be launched or deleted."));
        return;
    }

    app.show(DialogContent::choice(target.name, std::move(options)), [this, &app, target, actions](int option) {
        if (option == Dialog::kCancelled) {
            return;
        }
        const int action = actions[option];
        switch (action) {
            case kLaunch:
                start_launch(app, wireless_, target);
                break;
            case kDelete:
            case kDeleteWithTicket:
                confirm_delete(app, list_, target, action == kDeleteWithTicket);
                break;
            default:
                break;
        }
    });
}

void TitlesScreen::draw_top(Canvas& canvas) {
    const Title* title = list_.selected();
    if (title == nullptr || list_.state() == TitleList::State::Loading) {
        return;
    }

    draw_title_heading(canvas, {.icon = title->icon.get(),
                                .name = sys::is_blank(title->name) ? title->list_name : title->name,
                                .description = title->description,
                                .publisher = title->publisher});

    const std::array<InfoRow, 6> rows = {{
        {"Title ID", std::format("{:016X}", title->id)},
        {"Media Type", media_text(title->media)},
        {"Version", sys::format_version(title->version)},
        {"Product Code", title->product_code},
        {"Region", titles::region_text(title->region)},
        {"Size", sys::format_size(title->size)},
    }};
    draw_info_rows(canvas, {theme::kMargin, kDetailsTop, theme::kTopWidth - 2 * theme::kMargin, 108}, rows);
}

void TitlesScreen::draw_bottom(Canvas& canvas) {
    if (list_.state() == TitleList::State::Loading) {
        draw_loading(canvas, list_.progress());
        return;
    }

    const auto& titles = list_.titles();
    const char* message =
        list_.state() == TitleList::State::Failed ? "Titles could not be loaded. Press X to retry." : "No titles";

    grid_.draw(
        canvas, titles.size(), [&](std::size_t index) { return titles[index].icon.get(); },
        message);
}

std::string TitlesScreen::hints() const {
    const bool loading = list_.state() == TitleList::State::Loading;
    return loading ? "SELECT: Settings, START: Exit" : "X: Refresh, SELECT: Settings, START: Exit";
}

}  // namespace tman::ui
