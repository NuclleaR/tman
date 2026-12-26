#include "ui/screens/file_actions_screen.hpp"

#include <utility>

#include "ui/widgets/back_bar.hpp"

namespace tman::ui {

FileActionsScreen::FileActionsScreen(std::string heading, std::vector<Option> options,
                                     std::function<void(Canvas&)> draw_details,
                                     std::function<void(std::size_t action)> on_choose)
    : heading_(std::move(heading)),
      options_(std::move(options)),
      draw_details_(std::move(draw_details)),
      on_choose_(std::move(on_choose)),
      list_({0, theme::kToolbarHeight, theme::kBottomWidth, theme::kContentHeight}) {}

void FileActionsScreen::update(App& app, const Input& input) {
    back_held_ = input.held(kBackBar);
    if (input.button(KEY_B) || input.tapped(kBackBar)) {
        app.pop();
        return;
    }

    const List::Event event = list_.update(input, options_.size(), selected_);
    selected_ = event.select.value_or(selected_);
    if (event.activate) {
        app.pop();
        on_choose_(options_[selected_].action);
    }
}

void FileActionsScreen::draw_bottom(Canvas& canvas) {
    list_.draw(
        canvas, options_.size(), selected_,
        [&](std::size_t index) { return List::Row{std::nullopt, options_[index].label}; }, {});
    draw_back_bar(canvas, heading_, back_held_);
}

}  // namespace tman::ui
