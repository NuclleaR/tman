#pragma once

#include <array>
#include <optional>
#include <string>

#include "ftp/ftp_server.hpp"
#include "install/remote_server.hpp"
#include "system/settings.hpp"
#include "titles/title_list.hpp"
#include "ui/app.hpp"
#include "ui/widgets/button.hpp"

namespace tman::ui {

// The Remote Install tab. Its servers also work while the other tab is open, and stop with the app.
class RemoteScreen : public Screen {
public:
    // The list is loaded again after each installation. The servers read the settings when they start.
    RemoteScreen(titles::TitleList& list, const sys::SettingsStore& settings);

    // True while the servers run with other values than the saved ones.
    bool restart_needed() const;

    void on_show(App& app) override;
    void update(App& app, const Input& input) override;
    void draw_top(Canvas& canvas) override;
    void draw_bottom(Canvas& canvas) override;
    std::string hints() const override;

private:
    enum ButtonId { kSdFiles, kQrCode, kUrl, kServers, kButtonCount };

    // The settings that the servers use.
    struct ServerConfig {
        u16 remote_port;
        u16 ftp_port;
        bool ftp_enabled;

        explicit ServerConfig(const sys::Settings& settings)
            : remote_port(settings.remote_port), ftp_port(settings.ftp_port), ftp_enabled(settings.ftp_enabled) {}
        bool operator==(const ServerConfig&) const = default;
    };

    bool servers_off() const;
    void start_servers();
    void stop_servers();
    // Asks first when it stops an FTP transfer.
    void restart_servers(App& app);
    void press(App& app, ButtonId button);
    void enter_links(App& app);

    titles::TitleList& list_;
    const sys::SettingsStore& settings_;
    // From the last start of the servers.
    ServerConfig config_;
    install::RemoteServer remote_;
    ftp::Server ftp_;

    std::array<Button, kButtonCount> buttons_;
    std::size_t focused_ = kSdFiles;
    std::optional<std::size_t> held_;
};

}  // namespace tman::ui
