// Migrated from FBI (source/fbi/action/installurl.c), MIT, Copyright (C) 2015-2019 Steveice10.
#include "install/install_links.hpp"

#include <cstring>
#include <format>
#include <utility>

#include "system/error.hpp"
#include "system/fs.hpp"
#include "system/http.hpp"
#include "system/text.hpp"
#include "titles/cia.hpp"

namespace tman::install {
namespace {

constexpr u16 kCiaMagic = 0x2020;
constexpr u16 kTicketMagic = 0x0100;
constexpr u32 k3dsxMagic = 0x58534433;
constexpr u32 kSmdhMagic = 0x48444D53;

constexpr u64 kNativeFirm = 0x0004013800000002;
constexpr u64 kNativeFirmNew3ds = 0x0004013820000002;

bool is_for_new_3ds(u64 title_id) {
    return ((title_id >> 28) & 0xF) == 2;
}

// Deleting an app before it reinstalls itself causes issues.
bool is_running_app(u64 title_id, FS_MediaType media) {
    if (envIsHomebrew()) {
        return false;
    }
    u64 current_id = 0;
    u8 current_media = MEDIATYPE_NAND;
    return R_SUCCEEDED(APT_GetAppletInfo(static_cast<NS_APPID>(envGetAptAppId()), &current_id, &current_media, nullptr,
                                         nullptr, nullptr)) &&
           title_id == current_id && media == current_media;
}

}  // namespace

bool is_cia(std::span<const u8> data) {
    u16 magic = 0;
    if (data.size() < sizeof(magic)) {
        return false;
    }
    std::memcpy(&magic, data.data(), sizeof(magic));
    return magic == kCiaMagic;
}

ContentInstaller::ContentInstaller(std::vector<std::string> links, Prompts prompts)
    : links_(std::move(links)), prompts_(std::move(prompts)) {}

Result ContentInstaller::open(const sys::Worker& worker, std::size_t index, std::span<const u8> first_block,
                              Handle& handle) {
    title_id_ = 0;
    path_.clear();

    u32 magic = 0;
    if (first_block.size() < sizeof(magic)) {
        return sys::kBadData;
    }
    std::memcpy(&magic, first_block.data(), sizeof(magic));

    if (is_cia(first_block)) {
        return open_cia(worker, first_block, handle);
    }
    if (static_cast<u16>(magic) == kTicketMagic) {
        return open_ticket(first_block, handle);
    }
    if (magic == k3dsxMagic) {
        return open_homebrew_file(links_[index], "3dsx", handle);
    }
    if (magic == kSmdhMagic) {
        return open_homebrew_file(links_[index], "smdh", handle);
    }
    return sys::kBadData;
}

Result ContentInstaller::open_cia(const sys::Worker& worker, std::span<const u8> first_block, Handle& handle) {
    content_ = Content::Cia;

    const std::expected<u64, Result> title_id = titles::cia_title_id(first_block);
    if (!title_id) {
        return title_id.error();
    }

    bool new_3ds = false;
    if (R_SUCCEEDED(APT_CheckNew3DS(&new_3ds)) && !new_3ds && is_for_new_3ds(*title_id) &&
        !prompts_.confirm(worker, "Title is intended for New 3DS systems.\nContinue?")) {
        return sys::kSkipped;
    }

    const FS_MediaType media = sys::title_destination(*title_id);
    if (!is_running_app(*title_id, media)) {
        AM_DeleteTitle(media, *title_id);
        AM_DeleteTicket(*title_id);
        if (media == MEDIATYPE_SD) {
            AM_QueryAvailableExternalTitleDatabase(nullptr);
        }
    }

    title_id_ = *title_id;
    return AM_StartCiaInstall(media, &handle);
}

Result ContentInstaller::open_ticket(std::span<const u8> first_block, Handle& handle) {
    content_ = Content::Ticket;

    const std::expected<u64, Result> title_id = titles::ticket_title_id(first_block);
    if (!title_id) {
        return title_id.error();
    }
    AM_DeleteTicket(*title_id);
    return AMNET_InstallTicketBegin(&handle);
}

Result ContentInstaller::open_homebrew_file(const std::string& link, const char* extension, Handle& handle) {
    content_ = Content::HomebrewFile;

    const std::string name(sys::file_stem(sys::path_file(link)));
    const std::string folder = std::format("/3ds/{}/", name);
    path_ = std::format("{}{}.{}", folder, name, extension);

    sys::Archive sd;
    Result result = sys::open_sd(sd);
    if (R_FAILED(result) || R_FAILED(result = sys::ensure_directory(sd.get(), "/3ds/")) ||
        R_FAILED(result = sys::ensure_directory(sd.get(), folder))) {
        return result;
    }

    const sys::Utf16Path path(path_);
    return FSUSER_OpenFileDirectly(&handle, ARCHIVE_SDMC, fsMakePath(PATH_EMPTY, ""), path.get(),
                                   FS_OPEN_WRITE | FS_OPEN_CREATE, 0);
}

Result ContentInstaller::write(Handle handle, u64 offset, std::span<const u8> data, u32& bytes_written) {
    return FSFILE_Write(handle, &bytes_written, offset, data.data(), data.size(), 0);
}

Result ContentInstaller::close(std::size_t, bool succeeded, Handle handle) {
    return succeeded ? finish(handle) : abort(handle);
}

Result ContentInstaller::finish(Handle handle) {
    switch (content_) {
        case Content::Cia: {
            const Result result = AM_FinishCiaInstall(handle);
            if (R_FAILED(result)) {
                return result;
            }
            // Most titles have no seed, so a failure is not an error.
            sys::install_seed(title_id_);
            return title_id_ == kNativeFirm || title_id_ == kNativeFirmNew3ds ? AM_InstallFirm(title_id_) : result;
        }
        case Content::Ticket:
            return AMNET_InstallTicketFinish(handle);
        default:
            return FSFILE_Close(handle);
    }
}

Result ContentInstaller::abort(Handle handle) {
    switch (content_) {
        case Content::Cia:
            return AM_CancelCIAInstall(handle);
        case Content::Ticket:
            return AMNET_InstallTicketAbort(handle);
        default: {
            const Result result = FSFILE_Close(handle);
            sys::delete_sd_file(path_);
            return result;
        }
    }
}

std::string ContentInstaller::failure_text(std::size_t index) const {
    constexpr std::size_t kMaxShown = 38;
    const std::string& link = links_[index];
    return "Failed to install from URL.\n" +
           (link.size() > kMaxShown ? link.substr(0, kMaxShown - 3) + "..." : link);
}

}  // namespace tman::install
