// Migrated from FBI (source/core/ui/kbd.*), MIT, Copyright (C) 2015-2019 Steveice10.
#include "ui/keyboard.hpp"

#include <3ds.h>

#include <algorithm>

namespace tman::ui {
namespace {

constexpr int kButtons = 2;

// max_size is in bytes, with the terminator.
std::optional<std::string> open_keyboard(App& app, SwkbdState& keyboard, const char* hint, std::size_t max_size) {
    swkbdSetHintText(&keyboard, hint);
    swkbdSetValidation(&keyboard, SWKBD_NOTEMPTY_NOTBLANK, 0, 0);

    std::string text(max_size, '\0');
    const SwkbdButton button = swkbdInputText(&keyboard, text.data(), text.size());
    if (button == SWKBD_BUTTON_CONFIRM) {
        text.resize(std::min(text.find('\0'), text.size()));
        return text;
    }

    const SwkbdResult result = swkbdGetResult(&keyboard);
    if (button == SWKBD_BUTTON_NONE && (result == SWKBD_OUTOFMEM || result == SWKBD_INVALID_INPUT)) {
        app.show(DialogContent::message("Error", "Failed to open the keyboard."));
    }
    return std::nullopt;
}

}  // namespace

std::optional<std::string> enter_text(App& app, const char* hint, std::size_t max_size) {
    constexpr std::size_t kMaxLength = 65000;

    SwkbdState keyboard;
    swkbdInit(&keyboard, SWKBD_TYPE_NORMAL, kButtons, static_cast<int>(std::min(max_size, kMaxLength)));
    swkbdSetFeatures(&keyboard, SWKBD_MULTILINE);
    return open_keyboard(app, keyboard, hint, max_size);
}

std::optional<std::string> enter_name(App& app, const char* hint, const std::string& initial) {
    // In UTF-16 units, on FAT. One unit has at most three bytes in UTF-8.
    constexpr std::size_t kMaxLength = 255;

    SwkbdState keyboard;
    swkbdInit(&keyboard, SWKBD_TYPE_NORMAL, kButtons, kMaxLength);
    // The keyboard keeps the pointer until it opens.
    swkbdSetInitialText(&keyboard, initial.c_str());
    return open_keyboard(app, keyboard, hint, kMaxLength * 3 + 1);
}

std::optional<std::string> enter_number(App& app, const char* hint, std::size_t max_digits,
                                        const std::string& initial) {
    SwkbdState keyboard;
    swkbdInit(&keyboard, SWKBD_TYPE_NUMPAD, kButtons, static_cast<int>(max_digits));
    // The keyboard keeps the pointer until it opens.
    swkbdSetInitialText(&keyboard, initial.c_str());
    return open_keyboard(app, keyboard, hint, max_digits + 1);
}

}  // namespace tman::ui
