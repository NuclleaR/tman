#pragma once

#include <array>
#include <optional>

#include "ftp/ftp_server.hpp"
#include "install/remote_server.hpp"
#include "titles/title_list.hpp"
#include "ui/app.hpp"
#include "ui/widgets/button.hpp"

namespace tman::ui {

// The Remote Install tab. Its servers also work while the other tab is open, and stop with the app.
class RemoteScreen : public Screen {
public:
    // The list is loaded again after each installation.
    explicit RemoteScreen(titles::TitleList& list);

    void on_show(App& app) override;
    void update(App& app, const Input& input) override;
    void draw_top(Canvas& canvas) override;
    void draw_bottom(Canvas& canvas) override;

private:
    enum ButtonId { kSdFiles, kQrCode, kUrl, kServers, kButtonCount };

    bool servers_off() const;
    void press(App& app, ButtonId button);
    void enter_links(App& app);

    titles::TitleList& list_;
    install::RemoteServer remote_;
    ftp::Server ftp_;

    std::array<Button, kButtonCount> buttons_;
    std::size_t focused_ = kSdFiles;
    std::optional<std::size_t> held_;
};

}  // namespace tman::ui
