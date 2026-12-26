#include "ui/screens/settings_screen.hpp"

#include <array>
#include <format>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>

#include "system/error.hpp"
#include "system/version.hpp"
#include "ui/keyboard.hpp"
#include "ui/screens/about_screen.hpp"
#include "ui/screens/install_screen.hpp"
#include "ui/widgets/back_bar.hpp"

namespace tman::ui {
namespace {

using sys::Settings;
using CheckState = update::UpdateCheck::State;

constexpr Rect kListArea = {0, theme::kToolbarHeight, theme::kBottomWidth, theme::kContentHeight};

struct RowText {
    std::string_view name;
    std::string_view description;
};

// In the order of SettingsScreen::Row.
constexpr std::array<RowText, 12> kRowTexts = {{
    {"Remote Install port", "FBI's tools for a PC send links to port 5000. Change it only if your tool can use another one."},
    {"FTP", "Gives access to the SD card from a PC, without a password. Turn it off if you do not use it."},
    {"FTP port", "The port for the FTP client on your PC."},
    {"Start servers with the app", "When this is off, the servers start when you open the Remote Install tab."},
    {"Show hidden titles", "Shows the parts of the system that have no name or icon. They cannot be deleted."},
    {"Sort titles by", "Name, size with the largest first, or date of installation with the newest first."},
    {"Show hidden files", "Shows the files and folders in the Files tab that are hidden on the SD card."},
    {"Files layout", "The screen that shows the files in the Files tab. At the top you choose them with buttons, at the bottom also with the stylus."},
    {"Files view", "Shows the files as a list or as a grid with icons. In the Files tab, ZL chooses the list and ZR the grid."},
    {"Check for updates at start", "Asks GitHub for a newer version of tman when the app starts. A dot on the gear shows that there is one."},
    {"Check for updates", "Asks GitHub for a newer version of tman. You choose whether to install it."},
    {"About", "The version, the project and its authors."},
}};

// In the order of sys::TitleOrder.
constexpr std::array<const char*, 3> kOrderNames = {"Name", "Size", "Date"};
// In the order of sys::FilesLayout and sys::FilesView.
constexpr std::array<const char*, 2> kLayoutNames = {"Files at the top", "Files at the bottom"};
constexpr std::array<const char*, 2> kViewNames = {"List", "Grid"};

bool same_servers(const Settings& a, const Settings& b) {
    return a.remote_port == b.remote_port && a.ftp_port == b.ftp_port && a.ftp_enabled == b.ftp_enabled;
}

}  // namespace

SettingsScreen::SettingsScreen(sys::SettingsStore& store, std::function<bool()> restart_needed,
                               update::UpdateCheck& check, const update::Package& package, titles::TitleList& list)
    : store_(store),
      restart_needed_(std::move(restart_needed)),
      check_(check),
      package_(package),
      list_of_titles_(list),
      before_(store.get()),
      list_(kListArea) {
    static_assert(kRowTexts.size() == kRowCount);
}

void SettingsScreen::update(App& app, const Input& input) {
    back_held_ = input.held(kBackBar);
    if (input.button(KEY_B) || input.tapped(kBackBar)) {
        close(app);
        return;
    }

    const List::Event event = list_.update(input, kRowCount, selected_);
    selected_ = event.select.value_or(selected_);
    if (event.activate) {
        change(app, static_cast<Row>(selected_));
    }
}

void SettingsScreen::close(App& app) {
    app.pop();
    if (!same_servers(before_, store_.get()) && restart_needed_()) {
        app.show(DialogContent::message(
            "Settings", "Restart the servers with the button in the Remote Install tab to use the new settings."));
    }
}

void SettingsScreen::change(App& app, Row row) {
    Settings settings = store_.get();
    switch (row) {
        case kRemotePort:
            change_port(app, &Settings::remote_port, settings.ftp_port, "Remote Install port");
            return;
        case kFtpPort:
            change_port(app, &Settings::ftp_port, settings.remote_port, "FTP port");
            return;
        case kFtpEnabled:
            settings.ftp_enabled = !settings.ftp_enabled;
            break;
        case kStartServers:
            settings.start_servers_with_app = !settings.start_servers_with_app;
            break;
        case kShowHidden:
            settings.show_hidden_titles = !settings.show_hidden_titles;
            break;
        case kTitleOrder:
            choose(app, "Sort titles by", kOrderNames, &Settings::title_order);
            return;
        case kShowHiddenFiles:
            settings.show_hidden_files = !settings.show_hidden_files;
            break;
        case kFilesLayout:
            choose(app, "Files layout", kLayoutNames, &Settings::files_layout);
            return;
        case kFilesView:
            choose(app, "Files view", kViewNames, &Settings::files_view);
            return;
        case kCheckAtStart:
            settings.check_updates_at_start = !settings.check_updates_at_start;
            break;
        case kUpdate:
            update_app(app);
            return;
        case kAbout:
            app.push(std::make_unique<AboutScreen>());
            return;
        case kRowCount:
            return;
    }
    save(app, settings);
}

void SettingsScreen::change_port(App& app, u16 Settings::* port, u16 other_port, const char* hint) {
    constexpr std::size_t kMaxDigits = 5;

    Settings settings = store_.get();
    const std::optional<std::string> text = enter_number(app, hint, kMaxDigits, std::to_string(settings.*port));
    if (!text) {
        return;
    }
    const u16 entered = sys::parse_port(*text);
    if (entered == 0) {
        app.show(DialogContent::message("Error", "Enter a number from 1 to 65535."));
    } else if (entered == other_port) {
        app.show(DialogContent::message("Error", "Remote Install and FTP cannot use the same port."));
    } else if (entered != settings.*port) {
        settings.*port = entered;
        save(app, settings);
    }
}

template <typename Value, std::size_t kCount>
void SettingsScreen::choose(App& app, const char* title, const std::array<const char*, kCount>& names,
                            Value Settings::* setting) {
    app.show(DialogContent::choice(title, {names.begin(), names.end()}), [this, &app, setting](int answer) {
        if (answer != Dialog::kCancelled) {
            Settings settings = store_.get();
            settings.*setting = static_cast<Value>(answer);
            save(app, settings);
        }
    });
}

void SettingsScreen::update_app(App& app) {
    if (check_.state() != CheckState::Available) {
        check_.start();
        return;
    }
    if (package_.homebrew && package_.path.empty()) {
        app.show(DialogContent::message(
            "Error", "This copy of tman was not started from the SD card, so it cannot be updated."));
        return;
    }

    const std::string version = sys::to_text(check_.version());
    std::string question = std::format("Update tman from {} to {}?", sys::to_text(sys::app_version()), version);
    if (!package_.homebrew) {
        question += " If the update fails, do not close tman. Try again instead.";
    }
    confirm_update(app,
                   {
                       .link = update::release_file(check_.version(), package_.homebrew ? "tman.3dsx" : "tman.cia"),
                       .homebrew_path = package_.path,
                       .question = std::move(question),
                       .success = std::format("tman {} is installed. Close tman and open it again to use it.", version),
                   },
                   [this](bool installed) {
                       if (installed && !package_.homebrew) {
                           list_of_titles_.refresh();
                       }
                   });
}

void SettingsScreen::save(App& app, const Settings& settings) {
    const Result result = store_.save(settings);
    if (R_FAILED(result)) {
        app.show(DialogContent::message("Error", sys::error_text("Failed to save the settings.", result)));
    }
}

std::optional<bool> SettingsScreen::switch_value(Row row) const {
    const Settings& settings = store_.get();
    switch (row) {
        case kFtpEnabled:
            return settings.ftp_enabled;
        case kStartServers:
            return settings.start_servers_with_app;
        case kShowHidden:
            return settings.show_hidden_titles;
        case kShowHiddenFiles:
            return settings.show_hidden_files;
        case kCheckAtStart:
            return settings.check_updates_at_start;
        default:
            return std::nullopt;
    }
}

std::string SettingsScreen::value_text(Row row) const {
    const Settings& settings = store_.get();
    switch (row) {
        case kRemotePort:
            return std::to_string(settings.remote_port);
        case kFtpPort:
            return std::to_string(settings.ftp_port);
        case kTitleOrder:
            return kOrderNames[static_cast<std::size_t>(settings.title_order)];
        case kFilesLayout:
            return kLayoutNames[static_cast<std::size_t>(settings.files_layout)];
        case kFilesView:
            return kViewNames[static_cast<std::size_t>(settings.files_view)];
        case kUpdate:
            switch (check_.state()) {
                case CheckState::NotChecked:
                    return {};
                case CheckState::Checking:
                    return "Checking…";
                case CheckState::Latest:
                    return "Latest";
                case CheckState::Available:
                    return std::format("{} available", sys::to_text(check_.version()));
                case CheckState::Failed:
                    return "Failed";
            }
            return {};
        default:
            break;
    }
    return {};
}

void SettingsScreen::draw_top(Canvas& canvas) {
    constexpr float kTop = 60;
    constexpr std::size_t kMaxLines = 6;

    const RowText& text = kRowTexts[selected_];
    canvas.text(text.name, theme::kMargin, kTop, theme::kTextTitle, theme::kText);
    constexpr float kWidth = theme::kTopWidth - 2 * theme::kMargin;
    constexpr float kDescription = kTop + 30;
    const float height = canvas.text_wrapped(text.description, theme::kMargin, kDescription, kWidth, theme::kTextBody,
                                             theme::kSecondary, kMaxLines);
    if (selected_ == kUpdate && check_.state() == CheckState::Failed) {
        canvas.text_wrapped(check_.error(), theme::kMargin, kDescription + height + 8, kWidth, theme::kTextBody,
                            theme::kError, kMaxLines);
    }
}

void SettingsScreen::draw_bottom(Canvas& canvas) {
    list_.draw(
        canvas, kRowCount, selected_,
        [&](std::size_t index) {
            const Row row = static_cast<Row>(index);
            return List::Row{std::nullopt, kRowTexts[index].name, value_text(row), switch_value(row)};
        },
        {});
    draw_back_bar(canvas, "Settings", back_held_);
}

std::string SettingsScreen::hints() const {
    if (selected_ == kAbout) {
        return "A: Open, B: Back, START: Exit";
    }
    if (selected_ != kUpdate) {
        return "A: Change, B: Back, START: Exit";
    }
    switch (check_.state()) {
        case CheckState::Checking:
            return "B: Back, START: Exit";
        case CheckState::Available:
            return "A: Update, B: Back, START: Exit";
        default:
            return "A: Check, B: Back, START: Exit";
    }
}

}  // namespace tman::ui
