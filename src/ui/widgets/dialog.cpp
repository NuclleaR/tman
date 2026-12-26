#include "ui/widgets/dialog.hpp"

#include <algorithm>
#include <utility>

#include "ui/transition.hpp"
#include "ui/widgets/button.hpp"

namespace tman::ui {
namespace {

constexpr float kCardWidth = 288;
constexpr float kPadding = 12;
constexpr float kGap = 8;
constexpr float kOptionHeight = 30;
constexpr std::size_t kMaxTextLines = 9;

}  // namespace

DialogContent DialogContent::message(std::string title, std::string text) {
    return {std::move(title), std::move(text), {"OK"}};
}

DialogContent DialogContent::yes_no(std::string title, std::string text) {
    return {std::move(title), std::move(text), {"Yes", "No"}};
}

DialogContent DialogContent::choice(std::string title, std::vector<std::string> options, std::string text) {
    options.push_back("Cancel");
    return {std::move(title), std::move(text), std::move(options), true};
}

Dialog::Dialog(DialogContent content) : content_(std::move(content)) {}

Dialog::Layout Dialog::make_layout(const Canvas& canvas) const {
    constexpr float kInner = kCardWidth - 2 * kPadding;

    const std::size_t count = content_.options.size();
    const std::size_t rows = content_.columns > 1 ? (count - 1) / content_.columns + 1 : side_by_side() ? 1 : count;
    const float options_height = rows * kOptionHeight + (rows - 1) * kGap;
    const float title_height = theme::line_height(theme::kTextBody) + kGap;

    // Many options leave less room for the text.
    const float room = theme::kContentBottom - 2 * kPadding - title_height - options_height - 2 * kGap;
    const std::size_t max_lines = std::min(kMaxTextLines, static_cast<std::size_t>(room / theme::line_height(theme::kTextSmall)));

    Layout layout;
    layout.lines = canvas.wrap(content_.text, kInner, theme::kTextSmall, max_lines);

    const float text_height =
        layout.lines.empty() ? 0 : layout.lines.size() * theme::line_height(theme::kTextSmall) + kGap;
    const float height = 2 * kPadding + title_height + text_height + options_height;

    layout.card = {(theme::kBottomWidth - kCardWidth) / 2, (theme::kContentBottom - height) / 2, kCardWidth, height};

    const float x = layout.card.x + kPadding;
    const float y = layout.card.y + kPadding + title_height + text_height;
    for (std::size_t i = 0; i < count; i++) {
        if (side_by_side() || (content_.columns > 1 && i + 1 < count)) {
            const std::size_t columns = side_by_side() ? 2 : content_.columns;
            const float width = (kInner - (columns - 1) * kGap) / columns;
            layout.options.push_back(
                {x + i % columns * (width + kGap), y + i / columns * (kOptionHeight + kGap), width, kOptionHeight});
        } else if (content_.columns > 1) {
            layout.options.push_back({x, y + (rows - 1) * (kOptionHeight + kGap), kInner, kOptionHeight});
        } else {
            layout.options.push_back({x, y + i * (kOptionHeight + kGap), kInner, kOptionHeight});
        }
    }
    return layout;
}

std::optional<int> Dialog::update(const Input& input) {
    if (!layout_) {
        return std::nullopt;
    }
    shown_ = approach(shown_, 1, 0.02f);

    move_selection(input);
    if (const std::optional<int> touched = update_touch(input)) {
        return touched;
    }
    if (input.button(KEY_A)) {
        return answer(selected_);
    }
    if (input.button(KEY_B)) {
        return kCancelled;
    }
    return std::nullopt;
}

void Dialog::move_selection(const Input& input) {
    const std::size_t last = content_.options.size() - 1;
    if (const std::size_t columns = content_.columns; columns > 1) {
        const std::size_t column = selected_ == last ? 0 : selected_ % columns;
        if (input.move(KEY_UP) && selected_ >= columns) {
            selected_ -= columns;
        } else if (input.move(KEY_DOWN)) {
            selected_ = std::min(selected_ + columns, last);
        } else if (input.move(KEY_LEFT) && column > 0) {
            selected_--;
        } else if (input.move(KEY_RIGHT) && selected_ != last && column + 1 < columns) {
            selected_++;
        }
        return;
    }
    if (input.move(side_by_side() ? KEY_LEFT : KEY_UP) && selected_ > 0) {
        selected_--;
    } else if (input.move(side_by_side() ? KEY_RIGHT : KEY_DOWN) && selected_ < last) {
        selected_++;
    }
}

std::optional<int> Dialog::update_touch(const Input& input) {
    held_.reset();
    if (!accepts_touch_) {
        accepts_touch_ = !input.tap && !input.hold && !input.drag_start;
        return std::nullopt;
    }

    for (std::size_t i = 0; i < layout_->options.size(); i++) {
        if (input.tapped(layout_->options[i])) {
            return answer(i);
        }
        if (input.held(layout_->options[i])) {
            held_ = i;
        }
    }
    if (input.tap && !input.tapped(layout_->card)) {
        return kCancelled;
    }
    return std::nullopt;
}

int Dialog::answer(std::size_t option) const {
    const bool cancels = content_.last_cancels && option + 1 == content_.options.size();
    return cancels ? kCancelled : static_cast<int>(option);
}

std::string Dialog::hints() const {
    return content_.options.size() == 1 ? "A: " + content_.options.front() : "B: Cancel";
}

void Dialog::draw(Canvas& canvas) {
    if (!layout_) {
        layout_ = make_layout(canvas);
    }

    // The shade gets darker while the card moves up to its place.
    constexpr float kRise = 16;
    const float offset = kRise * (1 - shown_);
    const auto moved = [&](Rect area) {
        area.y += offset;
        return area;
    };
    canvas.rect({0, 0, theme::kBottomWidth, theme::kHeight}, theme::faded(theme::kShade, shown_));
    const Rect card = moved(layout_->card);
    canvas.rounded_rect(card, theme::kSurface);

    const float x = card.x + kPadding;
    float y = card.y + kPadding;
    canvas.text_fit(content_.title, x, y, card.w - 2 * kPadding, theme::kTextBody, theme::kText);
    y += theme::line_height(theme::kTextBody) + kGap;

    for (const std::string& line : layout_->lines) {
        canvas.text(line, x, y, theme::kTextSmall, theme::kSecondary);
        y += theme::line_height(theme::kTextSmall);
    }

    for (std::size_t i = 0; i < layout_->options.size(); i++) {
        const bool compact = content_.columns > 2 && i + 1 < layout_->options.size();
        Button{moved(layout_->options[i]), content_.options[i], compact}.draw(canvas, i == selected_, held_ == i);
    }
}

}  // namespace tman::ui
