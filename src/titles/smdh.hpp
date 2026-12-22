// Migrated from FBI (source/core/data/smdh.*), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <3ds.h>

#include <functional>
#include <string>

namespace tman::titles {

struct SmdhTitle {
    u16 short_description[0x40];
    u16 long_description[0x80];
    u16 publisher[0x40];
};

struct Smdh {
    char magic[0x04];
    u16 version;
    u16 reserved1;
    SmdhTitle titles[0x10];
    u8 ratings[0x10];
    u32 region;
    u32 match_maker_id;
    u64 match_maker_bit_id;
    u32 flags;
    u16 eula_version;
    u16 reserved;
    u32 optimal_banner_frame;
    u32 streetpass_id;
    u64 reserved2;
    u16 small_icon[0x240];
    u16 large_icon[0x900];
};
static_assert(sizeof(Smdh) == 0x36C0);

inline constexpr u16 kSmdhIconSize = 48;

bool is_valid(const Smdh& smdh);

// "Europe, Australia", "Region Free" or "Unknown".
std::string region_text(u32 region);

// Index of the system language, or of the region's default language when has_text says no.
u8 pick_language(const std::function<bool(u8 language)>& has_text);

const SmdhTitle& select_title(const Smdh& smdh);

}  // namespace tman::titles
