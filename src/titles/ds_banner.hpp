// Migrated from FBI (source/core/data/bnr.*, source/fbi/task/listtitles.c), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <3ds.h>

#include <string>

#include "system/texture.hpp"

namespace tman::titles {

struct DsBanner {
    u8 version;
    bool animated;
    u16 crc16[4];
    u8 reserved[0x16];
    u8 main_icon_bitmap[0x200];
    u16 main_icon_palette[0x10];
    u16 titles[16][0x80];
    u8 animated_frame_bitmaps[8][0x200];
    u16 animated_frame_palettes[8][0x10];
    u16 animation_sequence[0x40];
};
static_assert(sizeof(DsBanner) == 0x23C0);

inline constexpr u16 kDsIconSize = 32;

// A DS title is one text. Its lines are the name, an optional description and the publisher.
struct DsText {
    // All lines except the last one, as FBI shows it in lists.
    std::string list_name;
    std::string name;
    std::string description;
    std::string publisher;
};

DsText read_text(const DsBanner& banner);
sys::IconImage read_icon(const DsBanner& banner);

}  // namespace tman::titles
