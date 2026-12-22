// Migrated from FBI (source/fbi/action/{launchtitle,deletetitle}.c), MIT, Copyright (C) 2015-2019 Steveice10.
#include "titles/title_actions.hpp"

#include <array>

namespace tman::titles {

Result launch_title(FS_MediaType media, u64 id) {
    const Result result = APT_PrepareToDoApplicationJump(0, id, media);
    if (R_FAILED(result)) {
        return result;
    }

    const std::array<u8, 0x300> param{};
    const std::array<u8, 0x20> hmac{};
    return APT_DoApplicationJump(param.data(), param.size(), hmac.data());
}

Result delete_title(FS_MediaType media, u64 id) {
    return AM_DeleteTitle(media, id);
}

Result delete_ticket(u64 id) {
    return AM_DeleteTicket(id);
}

}  // namespace tman::titles
