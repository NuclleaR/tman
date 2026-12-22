// Migrated from FBI (source/core/data/bnr.*, source/fbi/task/listtitles.c), MIT, Copyright (C) 2015-2019 Steveice10.
#include "titles/ds_banner.hpp"

#include <algorithm>
#include <iterator>

#include "system/text.hpp"
#include "titles/smdh.hpp"

namespace tman::titles {

DsText read_text(const DsBanner& banner) {
    const u8 language = pick_language([&](u8 index) {
        return index < std::size(banner.titles) && !sys::is_blank(sys::to_utf8(banner.titles[index]));
    });
    const std::string title = sys::to_utf8(banner.titles[language]);

    DsText text;
    std::string* const parts[] = {&text.name, &text.description, &text.publisher};

    std::size_t part = 0;
    std::size_t start = 0;
    std::size_t end = 0;
    while (part < std::size(parts) && (end = title.find('\n', start)) != std::string::npos) {
        *parts[part++] = title.substr(start, end - start);
        start = end + 1;
    }
    if (part < std::size(parts)) {
        *parts[part] = title.substr(start);
    }

    text.list_name = start == 0 ? title : title.substr(0, start - 1);
    std::ranges::replace(text.list_name, '\n', ' ');
    return text;
}

sys::IconImage read_icon(const DsBanner& banner) {
    sys::IconImage image(GPU_RGBA5551, kDsIconSize);
    for (u32 y = 0; y < kDsIconSize; y++) {
        for (u32 x = 0; x < kDsIconSize; x++) {
            // 4x4 tiles of 8x8 pixels, two pixels in one byte.
            const u32 position = (((y >> 3) * 4 + (x >> 3)) * 8 + (y & 7)) * 4 + ((x & 7) >> 1);
            const u32 shift = (x & 1) * 4;
            const u16 color = banner.main_icon_palette[(banner.main_icon_bitmap[position] >> shift) & 0xF];

            const u16 r = color & 0x1F;
            const u16 g = (color >> 5) & 0x1F;
            const u16 b = (color >> 10) & 0x1F;
            image.set(x, y, static_cast<u16>(r << 11 | g << 6 | b << 1 | 1));
        }
    }
    return image;
}

}  // namespace tman::titles
