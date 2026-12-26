#pragma once

#include <cstddef>
#include <functional>
#include <string>
#include <vector>

#include "ui/app.hpp"
#include "ui/widgets/list.hpp"

namespace tman::ui {

// The actions that are possible now, as a list above the Files tab.
class FileActionsScreen : public Screen {
public:
    struct Option {
        std::string label;
        // For on_choose.
        std::size_t action;
    };

    // draw_details fills the top screen. on_choose is called when the screen closes with a choice.
    FileActionsScreen(std::string heading, std::vector<Option> options, std::function<void(Canvas&)> draw_details,
                      std::function<void(std::size_t action)> on_choose);

    void update(App& app, const Input& input) override;
    void draw_top(Canvas& canvas) override { draw_details_(canvas); }
    void draw_bottom(Canvas& canvas) override;
    std::string hints() const override { return "B: Back"; }

private:
    std::string heading_;
    std::vector<Option> options_;
    std::function<void(Canvas&)> draw_details_;
    std::function<void(std::size_t action)> on_choose_;
    List list_;
    std::size_t selected_ = 0;
    bool back_held_ = false;
};

}  // namespace tman::ui
