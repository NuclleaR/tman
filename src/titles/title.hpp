// Title order migrated from FBI (source/fbi/titles.c), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <3ds.h>
#include <strings.h>

#include <memory>
#include <optional>
#include <string>

#include "system/settings.hpp"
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
    // Only its order matters: a later date is larger. Read only for a list in this order.
    std::optional<u64> installed_at;
    // A part of the firmware that has nothing to show.
    bool hidden = false;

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

// Updates, DLC and system data have a flag against execution. Applets and modules of the firmware are programs,
// but not applications. The console can crash when one of these is launched.
constexpr bool is_launchable(u64 id) {
    constexpr u32 kCannotExecute = 0x0008;
    constexpr u32 kFirmwarePart = 0x0020;

    const u32 category = static_cast<u32>(id >> 32) & 0xFFFF;
    return (category & (kCannotExecute | kFirmwarePart)) == 0;
}

constexpr bool is_update(u64 id) {
    return static_cast<u32>(id >> 32) == 0x0004000E;
}

// Whether a title is the update or DLC of a game. They have the unique ID of the game, and an update also has its
// variation. In DLC the variation is an index, so one game can have several DLC titles.
constexpr bool is_part_of_game(u64 id, u64 game) {
    constexpr u32 kGame = 0x00040000;
    constexpr u32 kDlc = 0x0004008C;
    constexpr u32 kVariationBits = 8;

    // A demo can have the unique ID of the full game, so only the game itself owns the parts.
    if (static_cast<u32>(game >> 32) != kGame) {
        return false;
    }
    const u32 category = static_cast<u32>(id >> 32);
    const u32 low = static_cast<u32>(id);
    const u32 game_low = static_cast<u32>(game);
    return (is_update(id) && low == game_low) ||
           (category == kDlc && low >> kVariationBits == game_low >> kVariationBits);
}

// Game card, SD, NAND; 3DS before DS; titles with a name first; then the name without case.
inline bool comes_before_by_name(const Title& a, const Title& b) {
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

// Largest or newest first. Equal titles, and those without a date, keep the order by name.
inline bool comes_before(const Title& a, const Title& b, sys::TitleOrder order) {
    if (order == sys::TitleOrder::Size && a.size != b.size) {
        return a.size > b.size;
    }
    if (order == sys::TitleOrder::Date && a.installed_at != b.installed_at) {
        return a.installed_at > b.installed_at;
    }
    return comes_before_by_name(a, b);
}

}  // namespace tman::titles
