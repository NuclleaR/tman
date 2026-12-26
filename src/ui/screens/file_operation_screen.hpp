#pragma once

#include <functional>
#include <string>

#include "files/file_operation.hpp"
#include "ui/app.hpp"
#include "ui/widgets/button.hpp"

namespace tman::ui {

// The name of a single item, or "3 items".
std::string items_text(const std::vector<std::string>& paths);

// Shows a running copy, move or deletion, asks its questions, and closes itself at the end.
class FileOperationScreen : public Screen {
public:
    // on_end is called before the result is shown.
    FileOperationScreen(App& app, files::FileOperation::Request request,
                        std::function<void(const files::FileOperation& operation)> on_end);

    void on_show(App& app) override;
    void update(App& app, const Input& input) override;
    void draw_top(Canvas& canvas) override;
    void draw_bottom(Canvas& canvas) override;
    std::string hints() const override;

private:
    void finish(App& app, Result result);

    std::function<void(const files::FileOperation& operation)> on_end_;
    bool ended_ = false;
    bool cancelling_ = false;
    Button cancel_;
    bool cancel_held_ = false;

    files::FileOperation operation_;
};

}  // namespace tman::ui
