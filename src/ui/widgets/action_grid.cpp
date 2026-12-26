#include "ui/widgets/action_grid.hpp"

#include <algorithm>
#include <string>
#include <vector>

namespace tman::ui {
namespace {

constexpr std::size_t kColumns = 3;
constexpr float kGap = 4;

}  // namespace

Rect ActionGrid::button_area(std::size_t index, std::size_t count) const {
    const std::size_t rows = (count + kColumns - 1) / kColumns;
    const float width = (area_.w - (kColumns - 1) * kGap) / kColumns;
    const float height = (area_.h - (rows - 1) * kGap) / rows;
    return {area_.x + index % kColumns * (width + kGap), area_.y + index / kColumns * (height + kGap), width, height};
}

void ActionGrid::focus_first(std::span<const Action> actions) {
    const auto found = std::ranges::find(actions, true, &Action::possible);
    focused_ = found != actions.end() ? found - actions.begin() : 0;
}

std::optional<std::size_t> ActionGrid::update(const Input& input, std::span<const Action> actions, bool has_focus) {
    held_.reset();
    for (std::size_t i = 0; i < actions.size(); i++) {
        const Rect area = button_area(i, actions.size());
        if (actions[i].possible && input.tapped(area)) {
            focused_ = i;
            return i;
        }
        if (actions[i].possible && input.held(area)) {
            held_ = i;
        }
    }
    if (!has_focus) {
        return std::nullopt;
    }

    if (input.move(KEY_LEFT) && focused_ % kColumns > 0) {
        focused_--;
    } else if (input.move(KEY_RIGHT) && focused_ % kColumns + 1 < kColumns && focused_ + 1 < actions.size()) {
        focused_++;
    } else if (input.move(KEY_UP) && focused_ >= kColumns) {
        focused_ -= kColumns;
    } else if (input.move(KEY_DOWN) && focused_ / kColumns < (actions.size() - 1) / kColumns) {
        focused_ = std::min(focused_ + kColumns, actions.size() - 1);
    }
    return input.button(KEY_A) && actions[focused_].possible ? std::optional(focused_) : std::nullopt;
}

void ActionGrid::draw(Canvas& canvas, std::span<const Action> actions, bool has_focus) const {
    constexpr float kBorder = 2;
    constexpr std::size_t kMaxLines = 2;

    for (std::size_t i = 0; i < actions.size(); i++) {
        const Rect area = button_area(i, actions.size());
        const bool focused = has_focus && i == focused_;
        canvas.rounded_rect(area, focused ? theme::kAccent : theme::kPressed);
        canvas.rounded_rect(focused ? area.inset(kBorder) : area.inset(1), held_ == i ? theme::kPressed : theme::kSurface,
                            theme::kRadius - (focused ? kBorder : 1));

        const std::vector<std::string> lines = canvas.wrap(actions[i].label, area.w - 8, theme::kTextSmall, kMaxLines);
        constexpr float kLine = theme::line_height(theme::kTextSmall) - 1;
        float y = area.y + (area.h - lines.size() * kLine) / 2;
        for (const std::string& line : lines) {
            canvas.text(line, area.x + area.w / 2, y, theme::kTextSmall,
                        actions[i].possible ? theme::kText : theme::kSwitchOff, Align::Center);
            y += kLine;
        }
    }
}

}  // namespace tman::ui
