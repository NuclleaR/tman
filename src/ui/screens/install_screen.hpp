// Migrated from FBI (source/fbi/action/installurl.c), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <functional>
#include <string>

#include "install/data_operation.hpp"
#include "install/install_links.hpp"
#include "install/install_request.hpp"
#include "ui/app.hpp"
#include "ui/widgets/button.hpp"

namespace tman::ui {

// Asks whether to install the links, and then installs them on a screen above the tabs.
// on_end gets false when the user declined.
void confirm_install(App& app, install::InstallRequest request, const std::string& question,
                     std::function<void(bool installed)> on_end);

// Shows a running installation and closes itself at the end.
class InstallScreen : public Screen {
public:
    InstallScreen(App& app, install::InstallRequest request, std::function<void()> on_end);

    void on_show(App& app) override;
    void update(App& app, const Input& input) override;
    void draw_top(Canvas& canvas) override;
    void draw_bottom(Canvas& canvas) override;

private:
    void finish(App& app, Result result);

    std::function<void()> on_end_;
    bool ended_ = false;
    bool cancelling_ = false;
    Button cancel_;
    bool cancel_held_ = false;

    install::ContentInstaller installer_;
    // After the installer, which it uses.
    install::DataOperation operation_;
};

}  // namespace tman::ui
