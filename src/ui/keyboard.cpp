// Migrated from FBI (source/core/ui/kbd.*), MIT, Copyright (C) 2015-2019 Steveice10.
#include "ui/keyboard.hpp"

#include <3ds.h>

#include <algorithm>

namespace tman::ui {

std::optional<std::string> enter_text(App& app, const char* hint, std::size_t max_size) {
    constexpr int kButtons = 2;
    constexpr std::size_t kMaxLength = 65000;

    SwkbdState keyboard;
    swkbdInit(&keyboard, SWKBD_TYPE_NORMAL, kButtons, static_cast<int>(std::min(max_size, kMaxLength)));
    swkbdSetHintText(&keyboard, hint);
    swkbdSetFeatures(&keyboard, SWKBD_MULTILINE);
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

}  // namespace tman::ui
