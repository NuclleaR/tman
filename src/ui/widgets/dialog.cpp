#include "ui/widgets/dialog.hpp"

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

    Layout layout;
    layout.lines = canvas.wrap(content_.text, kInner, theme::kTextSmall, kMaxTextLines);

    const float title_height = theme::line_height(theme::kTextBody) + kGap;
    const float text_height =
        layout.lines.empty() ? 0 : layout.lines.size() * theme::line_height(theme::kTextSmall) + kGap;
    const std::size_t rows = side_by_side() ? 1 : content_.options.size();
    const float options_height = rows * kOptionHeight + (rows - 1) * kGap;
    const float height = 2 * kPadding + title_height + text_height + options_height;

    layout.card = {(theme::kBottomWidth - kCardWidth) / 2, (theme::kContentBottom - height) / 2, kCardWidth, height};

    const float x = layout.card.x + kPadding;
    const float y = layout.card.y + kPadding + title_height + text_height;
    for (std::size_t i = 0; i < content_.options.size(); i++) {
        if (side_by_side()) {
            const float width = (kInner - kGap) / 2;
            layout.options.push_back({x + i * (width + kGap), y, width, kOptionHeight});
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

    const u32 previous = side_by_side() ? KEY_LEFT : KEY_UP;
    const u32 next = side_by_side() ? KEY_RIGHT : KEY_DOWN;
    if (input.move(previous) && selected_ > 0) {
        selected_--;
    } else if (input.move(next) && selected_ + 1 < content_.options.size()) {
        selected_++;
    }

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
        Button{moved(layout_->options[i]), content_.options[i]}.draw(canvas, i == selected_, held_ == i);
    }
}

}  // namespace tman::ui
