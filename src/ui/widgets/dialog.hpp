#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "ui/canvas.hpp"
#include "ui/input.hpp"

namespace tman::ui {

struct DialogContent {
    std::string title;
    std::string text;
    std::vector<std::string> options;
    // The last option answers kCancelled.
    bool last_cancels = false;
    // With more than one column, the last option is below the others, which fill their rows.
    std::size_t columns = 1;

    static DialogContent message(std::string title, std::string text);
    static DialogContent yes_no(std::string title, std::string text);
    // Adds "Cancel" after the options.
    static DialogContent choice(std::string title, std::vector<std::string> options, std::string text = {});
};

// A card over the bottom screen with a text and one or more options.
class Dialog {
public:
    // Answer for B, a tap outside the card, or a dialog that was closed without an option.
    static constexpr int kCancelled = -1;
    // Options of yes_no().
    static constexpr int kYes = 0;
    static constexpr int kNo = 1;

    explicit Dialog(DialogContent content);

    // Returns the option index or kCancelled when the user answered.
    std::optional<int> update(const Input& input);
    void draw(Canvas& canvas);
    // The buttons that work, for the bar at the bottom.
    std::string hints() const;

private:
    struct Layout {
        Rect card;
        std::vector<std::string> lines;
        std::vector<Rect> options;
    };

    void move_selection(const Input& input);
    std::optional<int> update_touch(const Input& input);
    int answer(std::size_t option) const;
    bool side_by_side() const { return content_.options.size() == 2 && !content_.text.empty(); }
    Layout make_layout(const Canvas& canvas) const;

    DialogContent content_;
    // Needs text measurement, so the first draw fills it.
    std::optional<Layout> layout_;
    std::size_t selected_ = 0;
    // From 0 to 1 while the dialog appears.
    float shown_ = 0;
    std::optional<std::size_t> held_;
    // False while the stylus is still down from before the dialog appeared.
    bool accepts_touch_ = false;
};

}  // namespace tman::ui
