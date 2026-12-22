// Migrated from FBI (source/fbi/action/installurl.c), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <functional>
#include <memory>
#include <string>

#include "install/data_operation.hpp"
#include "install/install_request.hpp"
#include "ui/app.hpp"
#include "ui/widgets/button.hpp"

namespace tman::ui {

// Asks whether to install the items, and then installs them on a screen above the others.
// For a file on the SD card, the user can also choose to delete it after the installation.
// An installation and an FTP transfer never run together, so it refuses while a transfer runs.
// on_end gets false when nothing was started.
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

    // The file to delete after a successful installation, or empty.
    std::string file_to_delete_;
    std::function<void()> on_end_;
    bool ended_ = false;
    bool cancelling_ = false;
    Button cancel_;
    bool cancel_held_ = false;

    std::unique_ptr<install::Destination> installer_;
    // After the installer, which it uses.
    install::DataOperation operation_;
};

}  // namespace tman::ui
