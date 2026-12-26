// Migrated from FBI (source/fbi/action/installurl.c), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "install/data_operation.hpp"
#include "install/install_request.hpp"
#include "ui/app.hpp"
#include "ui/widgets/button.hpp"

namespace tman::ui {

// Asks whether to install the items, and then installs them on a screen above the others.
// For files on the SD card, the user can also choose to delete them after the installation.
// An installation and an FTP transfer never run together, so it refuses while a transfer runs.
// on_end gets false when nothing was started.
void confirm_install(App& app, install::InstallRequest request, const std::string& question,
                     std::function<void(bool installed)> on_end);

// A new version of tman itself.
struct UpdateRequest {
    std::string link;
    // The 3DSX to replace. Empty for a CIA.
    std::string homebrew_path;
    std::string question;
    std::string success;
};

// The same for an update of tman.
void confirm_update(App& app, UpdateRequest request, std::function<void(bool installed)> on_end);

// Shows a running installation and closes itself at the end.
class InstallScreen : public Screen {
public:
    struct Job {
        install::Transfer transfer;
        std::vector<std::string> items;
        std::unique_ptr<install::Destination> installer;
        std::string success;
        // The end tells how many of the files were installed, and a failure asks whether to continue.
        bool several_files = false;
    };

    InstallScreen(App& app, Job job, std::function<void()> on_end);

    void on_show(App& app) override;
    void update(App& app, const Input& input) override;
    void draw_top(Canvas& canvas) override;
    void draw_bottom(Canvas& canvas) override;
    std::string hints() const override;

private:
    void finish(App& app, Result result);

    std::string success_;
    bool several_files_;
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
