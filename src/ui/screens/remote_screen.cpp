#include "ui/screens/remote_screen.hpp"

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "system/http.hpp"
#include "system/network.hpp"
#include "ui/keyboard.hpp"
#include "ui/screens/install_screen.hpp"
#include "ui/screens/qr_screen.hpp"
#include "ui/screens/sd_screen.hpp"

namespace tman::ui {
namespace {

using sys::ServerState;

bool is_off(ServerState state) {
    return state == ServerState::Stopped || state == ServerState::Failed || state == ServerState::Disabled;
}

const char* state_text(ServerState remote, ServerState ftp) {
    const auto any = [&](ServerState state) { return remote == state || ftp == state; };
    if (any(ServerState::WaitingForWifi)) {
        return "No Wi-Fi connection";
    }
    if (any(ServerState::Listening)) {
        return "Ready to receive";
    }
    return any(ServerState::Failed) ? "Servers failed" : "Servers stopped";
}

// Returns the position below the row.
float draw_server(Canvas& canvas, float y, const char* name, const std::string& port, ServerState state,
                  const std::string& error) {
    constexpr float kRight = theme::kTopWidth - theme::kMargin;
    constexpr std::size_t kMaxErrorLines = 2;

    canvas.text(name, theme::kMargin, y, theme::kTextBody, theme::kSecondary);
    canvas.text(port, kRight, y, theme::kTextBody, theme::kText, Align::Right);
    y += 20;
    if (state == ServerState::Failed) {
        y += canvas.text_wrapped(error, theme::kMargin, y, kRight - theme::kMargin, theme::kTextSmall, theme::kError,
                                 kMaxErrorLines);
        y += 4;
    }
    return y;
}

Rect button_area(float y) {
    return {theme::kMargin, y, theme::kBottomWidth - 2 * theme::kMargin, 36};
}

}  // namespace

RemoteScreen::RemoteScreen(titles::TitleList& list, const sys::SettingsStore& settings)
    : list_(list),
      settings_(settings),
      config_(settings.get()),
      buttons_{{{button_area(36), "SD files"},
                {button_area(78), "Scan QR code"},
                {button_area(120), "Enter URL"},
                {button_area(176), ""}}} {
    if (settings.get().start_servers_with_app) {
        start_servers();
    }
}

bool RemoteScreen::servers_off() const {
    return is_off(remote_.state()) && is_off(ftp_.state());
}

bool RemoteScreen::restart_needed() const {
    return remote_.state() != ServerState::Off && !servers_off() && config_ != ServerConfig(settings_.get());
}

void RemoteScreen::start_servers() {
    config_ = ServerConfig(settings_.get());
    remote_.start(config_.remote_port);
    if (config_.ftp_enabled) {
        ftp_.start(config_.ftp_port);
    } else {
        ftp_.disable();
    }
}

void RemoteScreen::stop_servers() {
    remote_.stop();
    ftp_.stop();
}

void RemoteScreen::restart_servers(App& app) {
    // Both stop first, because one server can take the port of the other.
    if (ftp::Server::block_transfers()) {
        stop_servers();
        start_servers();
        ftp::Server::unblock_transfers();
        return;
    }
    app.show(DialogContent::yes_no("Restart servers",
                                   "An FTP transfer is running. Restarting the servers will stop it. Restart anyway?"),
             [this](int answer) {
                 if (answer == Dialog::kYes) {
                     stop_servers();
                     start_servers();
                 }
             });
}

void RemoteScreen::on_show(App&) {
    // Only the first opening starts the servers.
    if (remote_.state() == ServerState::Off) {
        start_servers();
    }
}

void RemoteScreen::update(App& app, const Input& input) {
    remote_.update(!app.busy());
    ftp_.update();

    if (input.move(KEY_UP) && focused_ > 0) {
        focused_--;
    } else if (input.move(KEY_DOWN) && focused_ + 1 < buttons_.size()) {
        focused_++;
    }

    held_.reset();
    std::optional<std::size_t> pressed;
    for (std::size_t i = 0; i < buttons_.size(); i++) {
        if (input.held(buttons_[i].area)) {
            held_ = i;
        }
        if (buttons_[i].activated(input, i == focused_)) {
            pressed = i;
        }
    }
    if (pressed) {
        focused_ = *pressed;
        press(app, static_cast<ButtonId>(*pressed));
    }

    if (std::optional<std::string> rejection = remote_.take_rejection()) {
        app.show(DialogContent::message("Error", std::move(*rejection)));
    }
    if (std::optional<install::InstallRequest> request = remote_.take_request()) {
        confirm_install(app, std::move(*request), "Install from the received URL(s)?", [this](bool installed) {
            remote_.finish_request();
            if (installed) {
                list_.refresh();
            }
        });
    }
}

void RemoteScreen::press(App& app, ButtonId button) {
    if (button == kSdFiles) {
        app.push(std::make_unique<SdScreen>(list_));
    } else if (button == kQrCode) {
        app.push(std::make_unique<QrScreen>(list_));
    } else if (button == kUrl) {
        enter_links(app);
    } else if (servers_off()) {
        start_servers();
    } else if (restart_needed()) {
        restart_servers(app);
    } else {
        stop_servers();
    }
}

void RemoteScreen::enter_links(App& app) {
    const std::optional<std::string> text =
        enter_text(app, "Enter URL(s)", install::kMaxLinks * (sys::kMaxUrlLength + 1));
    if (!text) {
        return;
    }
    std::vector<std::string> links = install::split_links(*text);
    if (links.empty()) {
        return;
    }
    confirm_install(app, {install::RequestSource::Typed, std::move(links)}, "Install from the entered URL(s)?",
                    [this](bool installed) {
                        if (installed) {
                            list_.refresh();
                        }
                    });
}

void RemoteScreen::draw_top(Canvas& canvas) {
    constexpr float kTop = 60;
    constexpr float kRows = kTop + 66;

    canvas.text(state_text(remote_.state(), ftp_.state()), theme::kMargin, kTop, theme::kTextTitle, theme::kText);
    if (!servers_off() && remote_.address()) {
        canvas.text(sys::address_text(*remote_.address()), theme::kMargin, kTop + 28, theme::kTextTitle,
                    theme::kAccent);
    }

    // Stopped servers will use the saved settings. A failed one shows the port that failed.
    const bool failed = remote_.state() == ServerState::Failed || ftp_.state() == ServerState::Failed;
    const ServerConfig config = servers_off() && !failed ? ServerConfig(settings_.get()) : config_;
    const float next = draw_server(canvas, kRows, "Remote Install", std::to_string(config.remote_port),
                                   remote_.state(), remote_.error());
    draw_server(canvas, next, "FTP", config.ftp_enabled ? std::to_string(config.ftp_port) : "Off", ftp_.state(),
                ftp_.error());
}

void RemoteScreen::draw_bottom(Canvas& canvas) {
    buttons_[kServers].label = servers_off()      ? "Start servers"
                               : restart_needed() ? "Restart servers"
                                                  : "Stop servers";
    for (std::size_t i = 0; i < buttons_.size(); i++) {
        buttons_[i].draw(canvas, i == focused_, held_ == i);
    }
}

std::string RemoteScreen::hints() const {
    return "A: Select, SELECT: Settings, START: Exit";
}

}  // namespace tman::ui
