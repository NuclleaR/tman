#pragma once

#include <3ds.h>
#include <citro2d.h>

#include <string>
#include <string_view>
#include <vector>

#include "system/texture.hpp"
#include "ui/theme.hpp"

namespace tman::ui {

struct Rect {
    float x = 0;
    float y = 0;
    float w = 0;
    float h = 0;

    bool contains(float px, float py) const { return px >= x && px < x + w && py >= y && py < y + h; }
    float right() const { return x + w; }
    float bottom() const { return y + h; }
    Rect inset(float by) const { return {x + by, y + by, w - 2 * by, h - 2 * by}; }
};

// Same order as gfx/icons.t3s.
enum class Icon {
    WifiOff,
    Wifi0,
    Wifi1,
    Wifi2,
    Wifi3,
    Battery0,
    Battery1,
    Battery2,
    Battery3,
    Battery4,
    Battery5,
    BatteryCharging,
    TitlePlaceholder,
    Folder,
    Cia,
    Gear,
    File,
    Menu,
    Check,
};

enum class Display { Top, Bottom };
enum class Align { Left, Center, Right };

// All drawing goes through this class, on the main thread.
class Canvas {
public:
    Canvas();
    ~Canvas();

    Canvas(const Canvas&) = delete;
    Canvas& operator=(const Canvas&) = delete;

    void begin_frame();
    void end_frame();
    // Clears a screen and directs drawing to it.
    void begin(Display display);

    void rect(const Rect& area, u32 color);
    void rounded_rect(const Rect& area, u32 color, float radius = theme::kRadius);
    void icon(Icon icon, float x, float y, u32 color);
    void image(const sys::Texture& texture, float x, float y, float scale = 1);

    float text_width(std::string_view text, float scale) const;
    // One line. x is the left edge, centre or right edge, y is the top.
    void text(std::string_view text, float x, float y, float scale, u32 color, Align align = Align::Left);
    // One line, shortened with "…" when it is wider than max_width.
    void text_fit(std::string_view text, float x, float y, float max_width, float scale, u32 color,
                  Align align = Align::Left);
    std::vector<std::string> wrap(std::string_view text, float max_width, float scale, std::size_t max_lines) const;
    // Several lines. Returns the height used.
    float text_wrapped(std::string_view text, float x, float y, float max_width, float scale, u32 color,
                       std::size_t max_lines, Align align = Align::Left);

    // Limits drawing to an area until the object is destroyed.
    class Clip {
    public:
        Clip(const Canvas& canvas, const Rect& area);
        ~Clip();

        Clip(const Clip&) = delete;
        Clip& operator=(const Clip&) = delete;
    };

private:
    std::string shorten(std::string_view text, float max_width, float scale, bool always_mark) const;

    C3D_RenderTarget* top_ = nullptr;
    C3D_RenderTarget* bottom_ = nullptr;
    C2D_TextBuf text_buffer_ = nullptr;
    C2D_SpriteSheet icons_ = nullptr;
    float width_ = theme::kTopWidth;
};

}  // namespace tman::ui
