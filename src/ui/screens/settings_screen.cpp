#include "ui/screens/settings_screen.hpp"

#include <array>
#include <optional>
#include <string_view>
#include <utility>

#include "system/error.hpp"
#include "ui/keyboard.hpp"
#include "ui/widgets/back_bar.hpp"

namespace tman::ui {
namespace {

using sys::Settings;

constexpr Rect kListArea = {0, theme::kToolbarHeight, theme::kBottomWidth, theme::kContentHeight};

struct RowText {
    std::string_view name;
    std::string_view description;
};

// In the order of SettingsScreen::Row.
constexpr std::array<RowText, 4> kRowTexts = {{
    {"Remote Install port", "FBI's tools for a PC send links to port 5000. Change it only if your tool can use another one."},
    {"FTP", "Gives access to the SD card from a PC, without a password. Turn it off if you do not use it."},
    {"FTP port", "The port for the FTP client on your PC."},
    {"Start servers with the app", "When this is off, the servers start when you open the Remote Install tab."},
}};

std::string on_off(bool value) {
    return value ? "On" : "Off";
}

bool same_servers(const Settings& a, const Settings& b) {
    return a.remote_port == b.remote_port && a.ftp_port == b.ftp_port && a.ftp_enabled == b.ftp_enabled;
}

}  // namespace

SettingsScreen::SettingsScreen(sys::SettingsStore& store, std::function<bool()> restart_needed)
    : store_(store), restart_needed_(std::move(restart_needed)), before_(store.get()), list_(kListArea) {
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

void SettingsScreen::save(App& app, const Settings& settings) {
    const Result result = store_.save(settings);
    if (R_FAILED(result)) {
        app.show(DialogContent::message("Error", sys::error_text("Failed to save the settings.", result)));
    }
}

std::string SettingsScreen::value_text(Row row) const {
    const Settings& settings = store_.get();
    switch (row) {
        case kRemotePort:
            return std::to_string(settings.remote_port);
        case kFtpEnabled:
            return on_off(settings.ftp_enabled);
        case kFtpPort:
            return std::to_string(settings.ftp_port);
        case kStartServers:
            return on_off(settings.start_servers_with_app);
        case kRowCount:
            break;
    }
    return {};
}

void SettingsScreen::draw_top(Canvas& canvas) {
    constexpr float kTop = 60;
    constexpr std::size_t kMaxLines = 6;

    const RowText& text = kRowTexts[selected_];
    canvas.text(text.name, theme::kMargin, kTop, theme::kTextTitle, theme::kText);
    canvas.text_wrapped(text.description, theme::kMargin, kTop + 30, theme::kTopWidth - 2 * theme::kMargin,
                        theme::kTextBody, theme::kSecondary, kMaxLines);
}

void SettingsScreen::draw_bottom(Canvas& canvas) {
    list_.draw(
        canvas, kRowCount, selected_,
        [&](std::size_t index) {
            return List::Row{std::nullopt, kRowTexts[index].name, value_text(static_cast<Row>(index))};
        },
        {});
    draw_back_bar(canvas, "Settings", back_held_);
}

std::string SettingsScreen::hints() const {
    return "A: Change, B: Back";
}

}  // namespace tman::ui
