#include "ui/screens/remote_screen.hpp"

#include <string>
#include <utility>

#include "system/network.hpp"
#include "ui/screens/install_screen.hpp"

namespace tman::ui {
namespace {

using sys::ServerState;

bool is_off(ServerState state) {
    return state == ServerState::Stopped || state == ServerState::Failed;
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
float draw_server(Canvas& canvas, float y, const char* name, u16 port, ServerState state, const std::string& error) {
    constexpr float kRight = theme::kTopWidth - theme::kMargin;
    constexpr std::size_t kMaxErrorLines = 2;

    canvas.text(name, theme::kMargin, y, theme::kTextBody, theme::kSecondary);
    canvas.text(std::to_string(port), kRight, y, theme::kTextBody, theme::kText, Align::Right);
    y += 20;
    if (state == ServerState::Failed) {
        y += canvas.text_wrapped(error, theme::kMargin, y, kRight - theme::kMargin, theme::kTextSmall, theme::kError,
                                 kMaxErrorLines);
        y += 4;
    }
    return y;
}

}  // namespace

RemoteScreen::RemoteScreen(titles::TitleList& list)
    : list_(list), servers_button_{{theme::kMargin, 190, theme::kBottomWidth - 2 * theme::kMargin, 36}, ""} {}

bool RemoteScreen::servers_off() const {
    return is_off(remote_.state()) && is_off(ftp_.state());
}

void RemoteScreen::on_show(App&) {
    // Only the first opening starts the servers.
    if (remote_.state() == ServerState::Off) {
        remote_.start();
        ftp_.start();
    }
}

void RemoteScreen::update(App& app, const Input& input) {
    remote_.update(!app.busy());
    ftp_.update();

    button_held_ = input.held(servers_button_.area);
    if (servers_button_.activated(input, true)) {
        if (servers_off()) {
            remote_.start();
            ftp_.start();
        } else {
            remote_.stop();
            ftp_.stop();
        }
    }

    if (std::optional<std::string> rejection = remote_.take_rejection()) {
        app.show(DialogContent::message("Error", std::move(*rejection)));
    }
    if (std::optional<install::InstallRequest> request = remote_.take_request()) {
        // An installation and an FTP transfer never run together. The first one wins.
        if (!ftp::Server::block_transfers()) {
            remote_.finish_request();
            app.show(DialogContent::message("Error", "An FTP transfer is running. Send the request again when it ends."));
            return;
        }
        confirm_install(app, std::move(*request), "Install from the received URL(s)?", [this](bool installed) {
            ftp::Server::unblock_transfers();
            remote_.finish_request();
            if (installed) {
                list_.refresh();
            }
        });
    }
}

void RemoteScreen::draw_top(Canvas& canvas) {
    constexpr float kTop = 60;
    constexpr float kRows = kTop + 66;

    canvas.text(state_text(remote_.state(), ftp_.state()), theme::kMargin, kTop, theme::kTextTitle, theme::kText);
    if (!servers_off() && remote_.address()) {
        canvas.text(sys::address_text(*remote_.address()), theme::kMargin, kTop + 28, theme::kTextTitle,
                    theme::kAccent);
    }

    const float next = draw_server(canvas, kRows, "Remote Install", install::RemoteServer::kPort, remote_.state(),
                                   remote_.error());
    draw_server(canvas, next, "FTP", ftp::Server::kPort, ftp_.state(), ftp_.error());
}

void RemoteScreen::draw_bottom(Canvas& canvas) {
    servers_button_.label = servers_off() ? "Start servers" : "Stop servers";
    servers_button_.draw(canvas, true, button_held_);
}

}  // namespace tman::ui
