#include "ui/canvas.hpp"

#include <algorithm>
#include <array>

#include "icons_t3x.h"
#include "system/error.hpp"

namespace tman::ui {
namespace {

constexpr float kDepth = 0.5f;
constexpr std::size_t kMaxGlyphs = 4096;
constexpr std::string_view kEllipsis = "…";

struct Glyph {
    std::size_t bytes;
    float width;
};

// Reads the first character of the text.
Glyph next_glyph(std::string_view text, float scale) {
    // decode_utf8 needs a terminator.
    std::array<uint8_t, 5> bytes{};
    std::copy_n(text.begin(), std::min<std::size_t>(text.size(), 4), bytes.begin());

    u32 code = 0;
    const ssize_t units = decode_utf8(&code, bytes.data());
    if (units <= 0) {
        code = 0xFFFD;
    }

    CFNT_s* font = fontGetSystemFont();
    const float font_scale = scale * 30.0f / fontGetGlyphInfo(font)->cellHeight;
    const charWidthInfo_s* info = fontGetCharWidthInfo(font, fontGlyphIndexFromCodePoint(font, code));
    return {units > 0 ? static_cast<std::size_t>(units) : 1, info->charWidth * font_scale};
}

}  // namespace

Canvas::Canvas() {
    if (!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE) || !C2D_Init(C2D_DEFAULT_MAX_OBJECTS)) {
        sys::panic("Failed to initialize graphics.");
    }
    C2D_Prepare();

    fontEnsureMapped();
    top_ = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    bottom_ = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    text_buffer_ = C2D_TextBufNew(kMaxGlyphs);
    icons_ = C2D_SpriteSheetLoadFromMem(icons_t3x, icons_t3x_size);
    if (top_ == nullptr || bottom_ == nullptr || text_buffer_ == nullptr || icons_ == nullptr) {
        sys::panic("Failed to load graphics.");
    }
}

Canvas::~Canvas() {
    // Wait for the GPU before the textures go away. After closing from the HOME Menu the app has no right to the GPU:
    // citro3d finished its work at the suspend and counts no frames, so this wait would never end.
    if (gspHasGpuRight()) {
        C3D_FrameSync();
    }
    sys::Texture::delete_dropped();

    C2D_SpriteSheetFree(icons_);
    C2D_TextBufDelete(text_buffer_);
    C2D_Fini();
    C3D_Fini();
}

void Canvas::begin_frame() {
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
    sys::Texture::delete_dropped();
    C2D_TextBufClear(text_buffer_);
}

void Canvas::end_frame() {
    C3D_FrameEnd(0);
}

void Canvas::begin(Display display) {
    C3D_RenderTarget* target = display == Display::Top ? top_ : bottom_;
    width_ = display == Display::Top ? theme::kTopWidth : theme::kBottomWidth;
    C2D_TargetClear(target, theme::kBackground);
    C2D_SceneBegin(target);
}

void Canvas::rect(const Rect& area, u32 color) {
    C2D_DrawRectSolid(area.x, area.y, kDepth, area.w, area.h, color);
}

void Canvas::rounded_rect(const Rect& area, u32 color, float radius) {
    const float r = std::min({radius, area.w / 2, area.h / 2});

    rect({area.x + r, area.y, area.w - 2 * r, area.h}, color);
    rect({area.x, area.y + r, r, area.h - 2 * r}, color);
    rect({area.right() - r, area.y + r, r, area.h - 2 * r}, color);

    for (const float x : {area.x + r, area.right() - r}) {
        for (const float y : {area.y + r, area.bottom() - r}) {
            C2D_DrawCircleSolid(x, y, kDepth, r, color);
        }
    }
}

void Canvas::icon(Icon icon, float x, float y, u32 color) {
    C2D_ImageTint tint;
    C2D_PlainImageTint(&tint, color, 1);
    C2D_DrawImageAt(C2D_SpriteSheetGetImage(icons_, static_cast<std::size_t>(icon)), x, y, kDepth, &tint);
}

void Canvas::image(const sys::Texture& texture, float x, float y, float scale) {
    const float right = static_cast<float>(texture.width()) / texture.get()->width;
    const float bottom = 1 - static_cast<float>(texture.height()) / texture.get()->height;
    const Tex3DS_SubTexture part = {texture.width(), texture.height(), 0, 1, right, bottom};
    C2D_DrawImageAt({texture.get(), &part}, x, y, kDepth, nullptr, scale, scale);
}

float Canvas::text_width(std::string_view text, float scale) const {
    float width = 0;
    while (!text.empty()) {
        const Glyph glyph = next_glyph(text, scale);
        width += glyph.width;
        text.remove_prefix(std::min(glyph.bytes, text.size()));
    }
    return width;
}

void Canvas::text(std::string_view text, float x, float y, float scale, u32 color, Align align) {
    if (text.empty()) {
        return;
    }
    if (align != Align::Left) {
        const float width = text_width(text, scale);
        x -= align == Align::Center ? width / 2 : width;
    }

    C2D_Text parsed;
    C2D_TextParse(&parsed, text_buffer_, std::string(text).c_str());
    // Whole pixels keep the glyphs sharp.
    C2D_DrawText(&parsed, C2D_WithColor, static_cast<int>(x + 0.5f), static_cast<int>(y + 0.5f), kDepth, scale, scale,
                 color);
}

std::string Canvas::shorten(std::string_view text, float max_width, float scale, bool always_mark) const {
    if (!always_mark && text_width(text, scale) <= max_width) {
        return std::string(text);
    }

    const float limit = max_width - text_width(kEllipsis, scale);
    float width = 0;
    std::size_t length = 0;
    while (length < text.size()) {
        const Glyph glyph = next_glyph(text.substr(length), scale);
        if (width + glyph.width > limit) {
            break;
        }
        width += glyph.width;
        length = std::min(length + glyph.bytes, text.size());
    }
    return std::string(text.substr(0, length)).append(kEllipsis);
}

void Canvas::text_fit(std::string_view source, float x, float y, float max_width, float scale, u32 color,
                      Align align) {
    std::string line(source);
    std::ranges::replace(line, '\n', ' ');
    text(shorten(line, max_width, scale, false), x, y, scale, color, align);
}

std::vector<std::string> Canvas::wrap(std::string_view text, float max_width, float scale,
                                      std::size_t max_lines) const {
    std::vector<std::string> lines;
    while (!text.empty() && lines.size() < max_lines) {
        float width = 0;
        std::size_t length = 0;
        std::size_t last_space = 0;
        bool full = false;

        while (length < text.size() && text[length] != '\n') {
            const Glyph glyph = next_glyph(text.substr(length), scale);
            if (length > 0 && width + glyph.width > max_width) {
                full = true;
                break;
            }
            if (text[length] == ' ') {
                last_space = length;
            }
            width += glyph.width;
            length = std::min(length + glyph.bytes, text.size());
        }

        // Break at a space when there is one. Text without spaces breaks anywhere.
        const bool at_space = full && text[length] != ' ' && last_space > 0;
        const std::size_t end = at_space ? last_space : length;
        const std::size_t next = end < text.size() && (text[end] == ' ' || text[end] == '\n') ? end + 1 : end;

        if (lines.size() + 1 == max_lines && next < text.size()) {
            lines.push_back(shorten(text.substr(0, end), max_width, scale, true));
        } else {
            lines.emplace_back(text.substr(0, end));
        }
        text.remove_prefix(next);
    }
    return lines;
}

float Canvas::text_wrapped(std::string_view source, float x, float y, float max_width, float scale, u32 color,
                           std::size_t max_lines, Align align) {
    const std::vector<std::string> lines = wrap(source, max_width, scale, max_lines);
    float offset = 0;
    for (const std::string& line : lines) {
        text(line, x, y + offset, scale, color, align);
        offset += theme::line_height(scale);
    }
    return offset;
}

Canvas::Clip::Clip(const Canvas& canvas, const Rect& area) {
    C2D_Flush();
    // The screens are rotated: the framebuffer runs from the bottom right corner.
    const auto limit = [](float value, float max) { return static_cast<u32>(std::clamp(value, 0.0f, max)); };
    C3D_SetScissor(GPU_SCISSOR_NORMAL, limit(theme::kHeight - area.bottom(), theme::kHeight),
                   limit(canvas.width_ - area.right(), canvas.width_), limit(theme::kHeight - area.y, theme::kHeight),
                   limit(canvas.width_ - area.x, canvas.width_));
}

Canvas::Clip::~Clip() {
    C2D_Flush();
    C3D_SetScissor(GPU_SCISSOR_DISABLE, 0, 0, 0, 0);
}

}  // namespace tman::ui
