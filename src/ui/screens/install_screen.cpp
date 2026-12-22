// Migrated from FBI (source/fbi/action/installurl.c), MIT, Copyright (C) 2015-2019 Steveice10.
#include "ui/screens/install_screen.hpp"

#include <format>
#include <memory>
#include <utility>

#include "ftp/ftp_server.hpp"
#include "install/install_file.hpp"
#include "install/install_links.hpp"
#include "system/error.hpp"
#include "system/fs.hpp"
#include "ui/widgets/progress_view.hpp"

namespace tman::ui {
namespace {

install::Prompts make_prompts(App& app) {
    return {
        .show_error = [&app](const sys::Worker& worker,
                             std::string text) { app.ask(worker, DialogContent::message("Error", std::move(text))); },
        .confirm =
            [&app](const sys::Worker& worker, std::string text) {
                return app.ask(worker, DialogContent::yes_no("Confirmation", std::move(text))) == Dialog::kYes;
            },
    };
}

std::unique_ptr<install::Destination> make_installer(App& app, const install::InstallRequest& request) {
    if (request.source == install::RequestSource::SdFile) {
        return std::make_unique<install::FileInstaller>(request.items, make_prompts(app));
    }
    return std::make_unique<install::ContentInstaller>(request.items, make_prompts(app));
}

install::Transfer transfer_of(const install::InstallRequest& request) {
    return request.source == install::RequestSource::SdFile ? install::Transfer::CopyFile
                                                            : install::Transfer::Download;
}

}  // namespace

void confirm_install(App& app, install::InstallRequest request, const std::string& question,
                     std::function<void(bool installed)> on_end) {
    if (!ftp::Server::block_transfers()) {
        on_end(false);
        app.show(DialogContent::message("Error", "An FTP transfer is running. Try again when it ends."));
        return;
    }
    const auto end = [on_end = std::move(on_end)](bool installed) {
        ftp::Server::unblock_transfers();
        on_end(installed);
    };

    std::string text = question;
    for (const std::string& link : request.items) {
        text.append("\n").append(link);
    }

    const std::string title = request.items.size() == 1 ? "Install" : std::format("Install {} items", request.items.size());
    DialogContent content = DialogContent::yes_no(title, std::move(text));
    const bool from_sd = request.source == install::RequestSource::SdFile;
    if (from_sd) {
        content.options = {"Install", "Install and delete", "Cancel"};
    }
    app.show(std::move(content), [&app, request = std::move(request), end, from_sd](int answer) mutable {
        constexpr int kInstall = 0;
        constexpr int kInstallAndDelete = 1;
        request.delete_file = from_sd && answer == kInstallAndDelete;
        if (answer != kInstall && !request.delete_file) {
            end(false);
            return;
        }
        app.push(std::make_unique<InstallScreen>(app, request, [end] { end(true); }));
    });
}

InstallScreen::InstallScreen(App& app, install::InstallRequest request, std::function<void()> on_end)
    : file_to_delete_(request.delete_file ? request.items.front() : std::string()),
      on_end_(std::move(on_end)),
      cancel_{{theme::kMargin, 188, theme::kBottomWidth - 2 * theme::kMargin, 36}, "Cancel"},
      installer_(make_installer(app, request)),
      operation_(transfer_of(request), request.items, *installer_, make_prompts(app)) {}

void InstallScreen::on_show(App& app) {
    const Result result = operation_.start();
    if (R_FAILED(result)) {
        app.show(DialogContent::message("Error", sys::error_text("Failed to initiate installation.", result)));
        finish(app, sys::kSkipped);
    }
}

void InstallScreen::update(App& app, const Input& input) {
    if (ended_) {
        return;
    }
    if (!operation_.running()) {
        finish(app, operation_.result());
        return;
    }

    cancel_held_ = input.held(cancel_.area);
    if (!cancelling_ && (input.button(KEY_B) || cancel_.activated(input, false))) {
        cancelling_ = true;
        operation_.cancel();
    }
}

void InstallScreen::finish(App& app, Result result) {
    ended_ = true;
    app.pop();

    // Only a complete installation deletes the file. The worker has closed it by now.
    const bool delete_file = R_SUCCEEDED(result) && !file_to_delete_.empty();
    const Result delete_result = delete_file ? sys::delete_sd_file(file_to_delete_) : 0;
    on_end_();

    // The worker already showed other errors.
    if (R_FAILED(delete_result)) {
        app.show(DialogContent::message(
            "Error", sys::error_text("Install finished, but the CIA could not be deleted.", delete_result)));
    } else if (R_SUCCEEDED(result)) {
        app.show(DialogContent::message("Success", "Install finished."));
    } else if (result == sys::kCancelled) {
        app.show(DialogContent::message("Cancelled", "Installation cancelled."));
    }
}

void InstallScreen::draw_top(Canvas& canvas) {
    constexpr float kTop = 60;
    constexpr std::size_t kMaxLines = 9;

    const install::Progress progress = operation_.progress();
    canvas.text("Installing", theme::kMargin, kTop, theme::kTextTitle, theme::kText);
    canvas.text_wrapped(operation_.items()[progress.index], theme::kMargin, kTop + 30,
                        theme::kTopWidth - 2 * theme::kMargin, theme::kTextSmall, theme::kSecondary, kMaxLines);
}

void InstallScreen::draw_bottom(Canvas& canvas) {
    const install::Progress progress = operation_.progress();
    const std::string heading =
        cancelling_ ? "Cancelling…" : std::format("Item {} of {}", progress.index + 1, progress.count);
    canvas.text(heading, theme::kMargin, 48, theme::kTextBody, theme::kText);
    draw_progress(canvas, {theme::kMargin, 82, theme::kBottomWidth - 2 * theme::kMargin, 60}, progress);
    cancel_.draw(canvas, false, cancel_held_);
}

}  // namespace tman::ui
