#include "ui/screens/about_screen.hpp"

#include <array>
#include <string_view>

#include "system/version.hpp"
#include "ui/widgets/back_bar.hpp"

namespace tman::ui {
namespace {

struct Credit {
    std::string_view project;
    std::string_view author;
    std::string_view licence;
};

constexpr std::array<Credit, 3> kCredits = {{
    {"FBI", "Steveice10", "MIT"},
    {"ftpd", "Michael Theall", "GPL-3.0"},
    {"quirc", "Daniel Beer", "ISC"},
}};

}  // namespace

void AboutScreen::update(App& app, const Input& input) {
    back_held_ = input.held(kBackBar);
    if (input.button(KEY_B) || input.tapped(kBackBar)) {
        app.pop();
    }
}

void AboutScreen::draw_top(Canvas& canvas) {
    constexpr float kTop = 60;

    canvas.text("tman", theme::kMargin, kTop, theme::kTextTitle, theme::kText);
    canvas.text(sys::to_text(sys::app_version()), theme::kMargin, kTop + 30, theme::kTextBody, theme::kSecondary);
    canvas.text("github.com/NuclleaR/tman", theme::kMargin, kTop + 62, theme::kTextBody, theme::kAccent);
    canvas.text("Free software under GPL-3.0, without any warranty.", theme::kMargin, kTop + 82, theme::kTextBody,
                theme::kSecondary);
}

void AboutScreen::draw_bottom(Canvas& canvas) {
    constexpr float kRight = theme::kBottomWidth - theme::kMargin;
    constexpr float kWidth = theme::kBottomWidth - 2 * theme::kMargin;
    constexpr std::size_t kMaxLines = 4;

    float y = theme::kToolbarHeight + 10;
    canvas.text("tman contains code from", theme::kMargin, y, theme::kTextSmall, theme::kSecondary);
    y += 20;
    for (const Credit& credit : kCredits) {
        canvas.text(credit.project, theme::kMargin, y, theme::kTextBody, theme::kText);
        canvas.text(credit.author, theme::kMargin + 60, y, theme::kTextBody, theme::kSecondary);
        canvas.text(credit.licence, kRight, y, theme::kTextBody, theme::kSecondary, Align::Right);
        y += 22;
    }
    canvas.text_wrapped(
        "It also uses libctru, citro2d, citro3d, curl, Mbed TLS, zlib, Microsoft GSL and buildtools. "
        "All licences are in THIRD_PARTY.md at the project's address.",
        theme::kMargin, y + 10, kWidth, theme::kTextSmall, theme::kSecondary, kMaxLines);
    draw_back_bar(canvas, "About", back_held_);
}

std::string AboutScreen::hints() const {
    return "B: Back, START: Exit";
}

}  // namespace tman::ui
