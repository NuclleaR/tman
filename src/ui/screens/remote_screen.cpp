#include "ui/screens/remote_screen.hpp"

#include <string>
#include <utility>

#include "system/network.hpp"
#include "ui/screens/install_screen.hpp"

namespace tman::ui {
namespace {

using install::RemoteServer;

const char* state_text(RemoteServer::State state) {
    switch (state) {
        case RemoteServer::State::Listening:
            return "Ready to receive";
        case RemoteServer::State::WaitingForWifi:
            return "No Wi-Fi connection";
        case RemoteServer::State::Failed:
            return "Server failed";
        default:
            return "Servers stopped";
    }
}

}  // namespace

void RemoteScreen::on_show(App&) {
    // Only the first opening starts the server.
    if (server_.state() == RemoteServer::State::Off) {
        server_.start();
    }
}

void RemoteScreen::update(App& app, const Input&) {
    server_.update(!app.busy());

    if (std::optional<std::string> rejection = server_.take_rejection()) {
        app.show(DialogContent::message("Error", std::move(*rejection)));
    }
    if (std::optional<install::InstallRequest> request = server_.take_request()) {
        confirm_install(app, std::move(*request), "Install from the received URL(s)?", [this](bool installed) {
            server_.finish_request();
            if (installed) {
                list_.refresh();
            }
        });
    }
}

void RemoteScreen::draw_top(Canvas& canvas) {
    constexpr float kTop = 60;
    constexpr float kWidth = theme::kTopWidth - 2 * theme::kMargin;
    constexpr float kRight = theme::kTopWidth - theme::kMargin;
    constexpr std::size_t kMaxErrorLines = 5;

    const RemoteServer::State state = server_.state();
    canvas.text(state_text(state), theme::kMargin, kTop, theme::kTextTitle, theme::kText);
    if (state == RemoteServer::State::Listening && server_.address()) {
        canvas.text(sys::address_text(*server_.address()), theme::kMargin, kTop + 28, theme::kTextTitle,
                    theme::kAccent);
    }

    constexpr float kRow = kTop + 74;
    canvas.text("Remote Install", theme::kMargin, kRow, theme::kTextBody, theme::kSecondary);
    canvas.text(std::to_string(RemoteServer::kPort), kRight, kRow, theme::kTextBody, theme::kText, Align::Right);
    if (state == RemoteServer::State::Failed) {
        canvas.text_wrapped(server_.error(), theme::kMargin, kRow + 20, kWidth, theme::kTextSmall, theme::kError,
                            kMaxErrorLines);
    }
}

void RemoteScreen::draw_bottom(Canvas&) {}

}  // namespace tman::ui
