// Title order migrated from FBI (source/fbi/titles.c), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <3ds.h>
#include <strings.h>

#include <memory>
#include <string>

#include "system/text.hpp"
#include "system/texture.hpp"

namespace tman::titles {

struct Title {
    u64 id = 0;
    FS_MediaType media = MEDIATYPE_SD;
    bool is_ds = false;

    u16 version = 0;
    std::string product_code;
    u64 size = 0;

    // The name for lists and the grid order. The title ID when the title has no name.
    std::string list_name;
    // Empty when the title has no metadata.
    std::string name;
    std::string description;
    std::string publisher;
    u32 region = 0;

    // Null when the title has no icon.
    std::unique_ptr<sys::Texture> icon;
};

// Titles that belong to the console's firmware. The category is in the upper half of the title ID.
// DSiWare and other titles that the user installed are not system titles.
constexpr bool is_system_title(u64 id) {
    constexpr u32 kSystem = 0x0010;
    constexpr u32 kDs = 0x8000;
    constexpr u32 kDsSystem = 0x0001;

    const u32 category = static_cast<u32>(id >> 32) & 0xFFFF;
    return (category & kSystem) != 0 || ((category & kDs) != 0 && (category & kDsSystem) != 0);
}

// Game card, SD, NAND; 3DS before DS; titles with a name first; then the name without case.
inline bool comes_before(const Title& a, const Title& b) {
    if (a.media != b.media) {
        return a.media > b.media;
    }
    if (a.is_ds != b.is_ds) {
        return !a.is_ds;
    }
    const bool a_named = !sys::is_blank(a.name);
    const bool b_named = !sys::is_blank(b.name);
    if (a_named != b_named) {
        return a_named;
    }
    return strcasecmp(a.list_name.c_str(), b.list_name.c_str()) < 0;
}

}  // namespace tman::titles
