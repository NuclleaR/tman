// Migrated from FBI (source/fbi/action/installurl.c), MIT, Copyright (C) 2015-2019 Steveice10.
#include "ui/screens/install_screen.hpp"

#include <array>
#include <format>
#include <memory>
#include <optional>
#include <utility>

#include "ftp/ftp_server.hpp"
#include "install/install_file.hpp"
#include "install/install_links.hpp"
#include "system/error.hpp"
#include "system/text.hpp"
#include "ui/widgets/progress_view.hpp"
#include "update/replace_3dsx.hpp"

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

install::Prompts make_prompts_for_files(App& app) {
    install::Prompts prompts = make_prompts(app);
    prompts.after_failure = [&app](const sys::Worker& worker, std::string text) {
        using Failure = install::Prompts::Failure;
        constexpr std::array<Failure, 2> kAnswers = {Failure::Continue, Failure::Retry};
        const int answer =
            app.ask(worker, DialogContent::choice("Installation failed", {"Continue", "Retry"}, std::move(text)));
        return answer == Dialog::kCancelled ? Failure::Cancel : kAnswers[answer];
    };
    return prompts;
}

InstallScreen::Job make_job(App& app, install::InstallRequest request) {
    const bool from_sd = request.source == install::RequestSource::SdFile;
    InstallScreen::Job job{
        .transfer = !from_sd              ? install::Transfer::Download
                    : request.delete_file ? install::Transfer::MoveFile
                                          : install::Transfer::CopyFile,
        .items = request.items,
        .installer = nullptr,
        .success = "Install finished.",
        .several_files = from_sd && request.items.size() > 1,
    };
    if (from_sd) {
        job.installer = std::make_unique<install::FileInstaller>(std::move(request.items), make_prompts(app));
    } else {
        job.installer = std::make_unique<install::ContentInstaller>(std::move(request.items), make_prompts(app));
    }
    return job;
}

InstallScreen::Job make_job(App& app, UpdateRequest request) {
    InstallScreen::Job job{
        .transfer = install::Transfer::Download,
        .items = {request.link},
        .installer = nullptr,
        .success = std::move(request.success),
    };
    if (request.homebrew_path.empty()) {
        job.installer = std::make_unique<install::ContentInstaller>(job.items, make_prompts(app));
    } else {
        job.installer = std::make_unique<update::Replace3dsx>(std::move(request.homebrew_path));
    }
    return job;
}

// Blocks FTP transfers until the returned function is called. Returns nothing while a transfer runs.
std::optional<std::function<void(bool installed)>> begin_install(App& app,
                                                                 std::function<void(bool installed)> on_end) {
    if (!ftp::Server::block_transfers()) {
        on_end(false);
        app.show(DialogContent::message("Error", "An FTP transfer is running. Try again when it ends."));
        return std::nullopt;
    }
    return [on_end = std::move(on_end)](bool installed) {
        ftp::Server::unblock_transfers();
        on_end(installed);
    };
}

}  // namespace

void confirm_install(App& app, install::InstallRequest request, const std::string& question,
                     std::function<void(bool installed)> on_end) {
    const auto end = begin_install(app, std::move(on_end));
    if (!end) {
        return;
    }

    std::string text = question;
    const bool from_sd = request.source == install::RequestSource::SdFile;
    const bool several = request.items.size() > 1;
    for (const std::string& item : request.items) {
        text.append("\n").append(from_sd && several ? sys::path_file(item) : item);
    }

    const std::string title = several && !from_sd ? std::format("Install {} items", request.items.size()) : "Install";
    DialogContent content = DialogContent::yes_no(title, std::move(text));
    if (from_sd) {
        content.options = {"Install", "Install and delete", "Cancel"};
    }
    app.show(std::move(content), [&app, request = std::move(request), end = *end, from_sd](int answer) mutable {
        constexpr int kInstall = 0;
        constexpr int kInstallAndDelete = 1;
        request.delete_file = from_sd && answer == kInstallAndDelete;
        if (answer != kInstall && !request.delete_file) {
            end(false);
            return;
        }
        app.push(std::make_unique<InstallScreen>(app, make_job(app, std::move(request)), [end] { end(true); }));
    });
}

void confirm_update(App& app, UpdateRequest request, std::function<void(bool installed)> on_end) {
    const auto end = begin_install(app, std::move(on_end));
    if (!end) {
        return;
    }
    DialogContent content = DialogContent::yes_no("Update", request.question);
    app.show(std::move(content), [&app, request = std::move(request), end = *end](int answer) mutable {
        if (answer != Dialog::kYes) {
            end(false);
            return;
        }
        app.push(std::make_unique<InstallScreen>(app, make_job(app, std::move(request)), [end] { end(true); }));
    });
}

InstallScreen::InstallScreen(App& app, Job job, std::function<void()> on_end)
    : success_(std::move(job.success)),
      several_files_(job.several_files),
      on_end_(std::move(on_end)),
      cancel_{{theme::kMargin, 172, theme::kBottomWidth - 2 * theme::kMargin, 36}, "Cancel"},
      installer_(std::move(job.installer)),
      operation_(job.transfer, std::move(job.items), *installer_,
                 job.several_files ? make_prompts_for_files(app) : make_prompts(app)) {}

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
    on_end_();

    // The worker already showed other errors.
    if (R_FAILED(operation_.delete_result())) {
        app.show(DialogContent::message("Error", sys::error_text("Install finished, but the CIA could not be deleted.",
                                                                 operation_.delete_result())));
    }
    if (several_files_) {
        app.show(DialogContent::message(
            result == sys::kCancelled ? "Cancelled" : "Install",
            std::format("{} of {} installed.", operation_.installed_count(), operation_.items().size())));
    } else if (R_FAILED(operation_.delete_result())) {
        return;
    } else if (R_SUCCEEDED(result)) {
        app.show(DialogContent::message("Success", success_));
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

std::string InstallScreen::hints() const {
    return cancelling_ ? "" : "B: Cancel";
}

}  // namespace tman::ui
