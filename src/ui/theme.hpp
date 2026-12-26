// Colours and sizes from contracts/ui.md of specs/001-titles-remote-install and
// specs/002-settings-updates-releases.
#pragma once

#include <citro2d.h>

namespace tman::ui::theme {

inline constexpr u32 kBackground = C2D_Color32(0x16, 0x18, 0x1D, 0xFF);
inline constexpr u32 kSurface = C2D_Color32(0x22, 0x25, 0x2C, 0xFF);
inline constexpr u32 kPressed = C2D_Color32(0x2D, 0x31, 0x3A, 0xFF);
inline constexpr u32 kSwitchOff = C2D_Color32(0x4A, 0x50, 0x5C, 0xFF);
inline constexpr u32 kText = C2D_Color32(0xEC, 0xEE, 0xF2, 0xFF);
inline constexpr u32 kSecondary = C2D_Color32(0x95, 0x9C, 0xA8, 0xFF);
inline constexpr u32 kAccent = C2D_Color32(0x5B, 0x9D, 0xFF, 0xFF);
inline constexpr u32 kError = C2D_Color32(0xFF, 0x6B, 0x6B, 0xFF);
inline constexpr u32 kSuccess = C2D_Color32(0x5F, 0xD0, 0x8A, 0xFF);
inline constexpr u32 kShade = C2D_Color32(0x00, 0x00, 0x00, 0xA0);

inline constexpr float kTopWidth = 400;
inline constexpr float kBottomWidth = 320;
inline constexpr float kHeight = 240;

inline constexpr float kRadius = 6;
inline constexpr float kMargin = 16;
inline constexpr float kHeaderHeight = 28;
inline constexpr float kToolbarHeight = 28;
inline constexpr float kHintBarHeight = 20;
// The bottom screen between the toolbar and the hint bar.
inline constexpr float kContentBottom = kHeight - kHintBarHeight;
inline constexpr float kContentHeight = kContentBottom - kToolbarHeight;

// Text scale of the system font. One line is 30 px high at scale 1.
inline constexpr float kTextTiny = 0.4f;
inline constexpr float kTextSmall = 0.45f;
inline constexpr float kTextBody = 0.5f;
inline constexpr float kTextTitle = 0.65f;

// The colour with a part of its opacity.
constexpr u32 faded(u32 color, float part) {
    return (color & 0x00FFFFFF) | static_cast<u32>((color >> 24) * part) << 24;
}

constexpr float line_height(float scale) {
    return 30 * scale;
}

}  // namespace tman::ui::theme
