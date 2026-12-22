// Migrated from FBI (source/fbi/action/installurl.c), MIT, Copyright (C) 2015-2019 Steveice10.
#include "ui/screens/install_screen.hpp"

#include <format>
#include <memory>
#include <utility>

#include "system/error.hpp"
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

}  // namespace

void confirm_install(App& app, install::InstallRequest request, const std::string& question,
                     std::function<void(bool installed)> on_end) {
    std::string text = question;
    for (const std::string& link : request.items) {
        text.append("\n").append(link);
    }

    const std::string title = request.items.size() == 1 ? "Install" : std::format("Install {} items", request.items.size());
    app.show(DialogContent::yes_no(title, std::move(text)),
             [&app, request = std::move(request), on_end = std::move(on_end)](int answer) {
                 if (answer != Dialog::kYes) {
                     on_end(false);
                     return;
                 }
                 app.push(std::make_unique<InstallScreen>(app, request, [on_end] { on_end(true); }));
             });
}

InstallScreen::InstallScreen(App& app, install::InstallRequest request, std::function<void()> on_end)
    : on_end_(std::move(on_end)),
      cancel_{{theme::kMargin, 188, theme::kBottomWidth - 2 * theme::kMargin, 36}, "Cancel"},
      installer_(request.items, make_prompts(app)),
      operation_(install::Transfer::Download, request.items, installer_, make_prompts(app)) {}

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
    if (R_SUCCEEDED(result)) {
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
