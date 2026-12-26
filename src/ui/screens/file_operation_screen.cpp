#include "ui/screens/file_operation_screen.hpp"

#include <algorithm>
#include <format>
#include <utility>
#include <vector>

#include "files/protection.hpp"
#include "system/error.hpp"
#include "system/text.hpp"
#include "ui/widgets/progress_view.hpp"

namespace tman::ui {
namespace {

using files::Conflict;
using files::ConflictAnswer;
using files::FileOperation;
using files::Totals;

std::string counted(u32 count, const char* one, const char* many) {
    return std::format("{} {}", count, count == 1 ? one : many);
}

std::string totals_text(const Totals& totals) {
    std::string text;
    if (totals.files > 0) {
        text += counted(totals.files, "file", "files") + ", ";
    }
    if (totals.folders > 0) {
        text += counted(totals.folders, "folder", "folders") + ", ";
    }
    if (totals.hidden > 0) {
        text += std::format("{} of them hidden, ", totals.hidden);
    }
    return text + sys::format_size(totals.bytes);
}

bool confirm_delete(App& app, const sys::Worker& worker, const std::vector<std::string>& sources,
                    const Totals& totals) {
    std::string text = items_text(sources) + "\n";
    const std::string loss = files::loss_text(sources);
    if (!loss.empty()) {
        text += loss + "\n";
    }
    text += totals_text(totals);
    const char* title = loss.empty() ? "Delete" : "Warning";
    return app.ask(worker, DialogContent::choice(title, {"Delete"}, std::move(text))) != Dialog::kCancelled;
}

std::string conflict_text(const Conflict& conflict) {
    if (conflict.same_item) {
        return conflict.name + " is already in this folder.";
    }
    if (!conflict.same_kind()) {
        return std::format("{} cannot replace a {}.", conflict.name, conflict.existing_is_folder ? "folder" : "file");
    }
    if (conflict.source_is_folder) {
        return std::format("The folder {} already exists.", conflict.name);
    }
    return std::format("{} already exists.\nNew: {}\nExisting: {}", conflict.name, sys::format_size(conflict.source_size),
                       sys::format_size(conflict.existing_size));
}

ConflictAnswer resolve(App& app, const sys::Worker& worker, const Conflict& conflict) {
    std::vector<std::string> options = {"Duplicate"};
    std::vector<ConflictAnswer> answers = {ConflictAnswer::Duplicate};
    if (conflict.can_proceed()) {
        options.push_back(conflict.source_is_folder ? "Merge" : "Override");
        answers.push_back(ConflictAnswer::Proceed);
    }
    options.push_back("Skip");
    answers.push_back(ConflictAnswer::Skip);

    const std::size_t columns = options.size();
    if (conflict.more_items && conflict.same_kind()) {
        for (std::size_t i = 0; i < columns; i++) {
            options.push_back(options[i] + " all");
            answers.push_back(answers[i] == ConflictAnswer::Duplicate ? ConflictAnswer::DuplicateAll
                              : answers[i] == ConflictAnswer::Proceed ? ConflictAnswer::ProceedAll
                                                                      : ConflictAnswer::SkipAll);
        }
    }
    DialogContent content = DialogContent::choice("Same name", std::move(options), conflict_text(conflict));
    content.columns = columns;
    const int answer = app.ask(worker, std::move(content));
    return answer == Dialog::kCancelled ? ConflictAnswer::Cancel : answers[answer];
}

files::OperationPrompts make_prompts(App& app, const std::vector<std::string>& sources) {
    return {
        .confirm_delete = [&app, sources](const sys::Worker& worker,
                                          const Totals& totals) { return confirm_delete(app, worker, sources, totals); },
        .resolve = [&app](const sys::Worker& worker,
                          const Conflict& conflict) { return resolve(app, worker, conflict); },
    };
}

const char* heading(FileOperation::Kind kind) {
    switch (kind) {
        case FileOperation::Kind::Copy:
            return "Copying";
        case FileOperation::Kind::Move:
            return "Moving";
        default:
            return "Deleting";
    }
}

}  // namespace

std::string items_text(const std::vector<std::string>& paths) {
    return paths.size() == 1 ? std::string(sys::path_file(paths.front())) : std::format("{} items", paths.size());
}

FileOperationScreen::FileOperationScreen(App& app, FileOperation::Request request,
                                         std::function<void(const FileOperation& operation)> on_end)
    : on_end_(std::move(on_end)),
      cancel_{{theme::kMargin, 172, theme::kBottomWidth - 2 * theme::kMargin, 36}, "Cancel"},
      operation_(request, make_prompts(app, request.sources)) {}

void FileOperationScreen::on_show(App& app) {
    const Result result = operation_.start();
    if (R_FAILED(result)) {
        finish(app, result);
    }
}

void FileOperationScreen::update(App& app, const Input& input) {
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

void FileOperationScreen::finish(App& app, Result result) {
    ended_ = true;
    app.pop();
    on_end_(operation_);

    if (R_SUCCEEDED(result) || operation_.declined()) {
        return;
    }
    const FileOperation::Progress progress = operation_.progress();
    const u32 done = progress.scanning ? 0 : progress.done;
    const std::string finished = done == 1 ? "1 item was finished." : std::format("{} items were finished.", done);
    if (result == sys::kCancelled) {
        app.show(DialogContent::message("Cancelled", finished));
        return;
    }
    std::string text = operation_.failure();
    if (text.empty()) {
        text = "The operation failed.\n" + sys::describe(result);
    }
    // Without a number when the operation did not start.
    app.show(DialogContent::message("Error", progress.scanning ? text : text + "\n" + finished));
}

void FileOperationScreen::draw_top(Canvas& canvas) {
    constexpr float kTop = 60;
    constexpr std::size_t kMaxLines = 9;

    canvas.text(heading(operation_.request().kind), theme::kMargin, kTop, theme::kTextTitle, theme::kText);
    canvas.text_wrapped(operation_.progress().path, theme::kMargin, kTop + 30, theme::kTopWidth - 2 * theme::kMargin,
                        theme::kTextSmall, theme::kSecondary, kMaxLines);
}

void FileOperationScreen::draw_bottom(Canvas& canvas) {
    constexpr float kBarTop = 82;
    constexpr float kWidth = theme::kBottomWidth - 2 * theme::kMargin;

    const FileOperation::Progress progress = operation_.progress();
    std::string text;
    if (cancelling_) {
        text = "Cancelling…";
    } else if (progress.scanning) {
        text = std::format("Counting… {}", progress.done);
    } else {
        text = std::format("Item {} of {}", std::min(progress.done + 1, progress.total), progress.total);
    }
    canvas.text(text, theme::kMargin, 48, theme::kTextBody, theme::kText);

    if (!progress.scanning) {
        // Only a copy has bytes, and not when all its files are empty.
        const bool by_size = progress.bytes_total > 0;
        const double fraction = by_size ? static_cast<double>(progress.bytes_done) / progress.bytes_total
                                : progress.total > 0 ? static_cast<double>(progress.done) / progress.total
                                                     : 0;
        draw_progress_bar(canvas, theme::kMargin, kBarTop, kWidth, std::min(fraction, 1.0));
        if (by_size) {
            const float y = kBarTop + kProgressBarHeight + 10;
            canvas.text(std::format("{} / {}", sys::format_size(progress.bytes_done), sys::format_size(progress.bytes_total)),
                        theme::kMargin, y, theme::kTextSmall, theme::kText);
            canvas.text(std::format("{}%", static_cast<int>(std::min(fraction, 1.0) * 100)), theme::kMargin + kWidth, y,
                        theme::kTextSmall, theme::kText, Align::Right);
        }
    }
    cancel_.draw(canvas, false, cancel_held_);
}

std::string FileOperationScreen::hints() const {
    return cancelling_ ? "" : "B: Cancel";
}

}  // namespace tman::ui
