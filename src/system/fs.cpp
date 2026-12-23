// Migrated from FBI (source/core/fs.*), MIT, Copyright (C) 2015-2019 Steveice10.
#include "system/fs.hpp"

#include <strings.h>

#include <algorithm>
#include <array>

#include "system/text.hpp"

namespace tman::sys {
namespace {

// The folder in the parent whose name is an ID of 32 digits. Empty when there is none or more than one.
std::string only_id_folder(FS_Archive archive, const std::string& parent) {
    constexpr std::size_t kIdLength = 32;

    const Utf16Path path(parent);
    Directory directory;
    if (R_FAILED(FSUSER_OpenDirectory(directory.out(), archive, path.get()))) {
        return {};
    }
    std::string found;
    FS_DirectoryEntry entry;
    u32 count = 0;
    while (R_SUCCEEDED(FSDIR_Read(directory.get(), &count, 1, &entry)) && count > 0) {
        const std::string name = to_utf8(entry.name);
        if ((entry.attributes & FS_ATTRIBUTE_DIRECTORY) == 0 || name.size() != kIdLength) {
            continue;
        }
        if (!found.empty()) {
            return {};
        }
        found = parent + "/" + name;
    }
    return found;
}

}  // namespace

Utf16Path::Utf16Path(std::string_view path) {
    const std::string terminated(path);
    text_.resize(terminated.size());
    const ssize_t length = utf8_to_utf16(reinterpret_cast<uint16_t*>(text_.data()),
                                         reinterpret_cast<const uint8_t*>(terminated.c_str()), text_.size());
    text_.resize(length > 0 ? std::min(static_cast<std::size_t>(length), text_.size()) : 0);
}

FS_Path Utf16Path::get() const {
    return {PATH_UTF16, static_cast<u32>((text_.size() + 1) * sizeof(char16_t)), text_.c_str()};
}

FS_Path binary_path(const void* data, u32 size) {
    return {PATH_BINARY, size, data};
}

Result open_sd(Archive& archive) {
    return FSUSER_OpenArchive(archive.out(), ARCHIVE_SDMC, fsMakePath(PATH_EMPTY, ""));
}

Result delete_sd_file(std::string_view path) {
    Archive sd;
    const Result result = open_sd(sd);
    const Utf16Path fs_path(path);
    return R_FAILED(result) ? result : FSUSER_DeleteFile(sd.get(), fs_path.get());
}

Result replace_sd_file(const std::string& new_path, const std::string& path) {
    Archive sd;
    Result result = open_sd(sd);
    if (R_FAILED(result)) {
        return result;
    }

    const Utf16Path source(new_path);
    const Utf16Path target(path);
    const Utf16Path backup(path + ".old");
    const auto rename = [&](const Utf16Path& from, const Utf16Path& to) {
        return FSUSER_RenameFile(sd.get(), from.get(), sd.get(), to.get());
    };

    File existing;
    const bool replaces = R_SUCCEEDED(FSUSER_OpenFile(existing.out(), sd.get(), target.get(), FS_OPEN_READ, 0));
    existing.reset();
    if (replaces) {
        // Left from an interrupted replacement. The system does not rename over a file.
        FSUSER_DeleteFile(sd.get(), backup.get());
        if (R_FAILED(result = rename(target, backup))) {
            return result;
        }
    }

    result = rename(source, target);
    if (replaces) {
        if (R_SUCCEEDED(result)) {
            FSUSER_DeleteFile(sd.get(), backup.get());
        } else {
            rename(backup, target);
        }
    }
    return result;
}

bool is_directory(FS_Archive archive, std::string_view path) {
    const Utf16Path fs_path(path);
    Directory directory;
    return R_SUCCEEDED(FSUSER_OpenDirectory(directory.out(), archive, fs_path.get()));
}

Result ensure_directory(FS_Archive archive, std::string_view path) {
    if (is_directory(archive, path)) {
        return 0;
    }

    const Utf16Path fs_path(path);
    FSUSER_DeleteFile(archive, fs_path.get());
    return FSUSER_CreateDirectory(archive, fs_path.get(), 0);
}

std::optional<u64> file_time(FS_Archive archive, std::string_view path) {
    const Utf16Path fs_path(path);
    const FS_Path input = fs_path.get();
    u64 time = 0;
    const Result result = FSUSER_ControlArchive(archive, ARCHIVE_ACTION_GET_TIMESTAMP, const_cast<void*>(input.data),
                                                input.size, &time, sizeof(time));
    return R_SUCCEEDED(result) && time != 0 ? std::optional(time) : std::nullopt;
}

std::string console_folder(FS_Archive sd) {
    std::array<u16, 0x100> path{};
    if (R_SUCCEEDED(FSUSER_GetSdmcCtrRootPath(reinterpret_cast<u8*>(path.data()), sizeof(path) - sizeof(u16)))) {
        // Without the name of the device, such as "sdmc:", and a slash at the end.
        std::string folder = to_utf8(path);
        folder.erase(0, std::min(folder.find('/'), folder.size()));
        while (folder.ends_with('/')) {
            folder.pop_back();
        }
        if (!folder.empty() && is_directory(sd, folder)) {
            return folder;
        }
    }
    // The system did not tell it. An SD card from one console has only one folder.
    const std::string console = only_id_folder(sd, "/Nintendo 3DS");
    return console.empty() ? std::string() : only_id_folder(sd, console);
}

FS_MediaType title_destination(u64 title_id) {
    const u16 platform = static_cast<u16>(title_id >> 48);
    const u16 category = static_cast<u16>(title_id >> 32);
    const u8 variation = static_cast<u8>(title_id);

    const bool dsiware = platform == 0x0003;
    const bool system_or_dlp = (category & 0x8011) != 0;
    const bool system_application = category == 0x0000 && variation == 0x02;

    return dsiware || (platform == 0x0004 && (system_or_dlp || system_application)) ? MEDIATYPE_NAND : MEDIATYPE_SD;
}

bool is_cia_name(std::string_view name) {
    return name.size() >= 4 && strncasecmp(name.data() + name.size() - 4, ".cia", 4) == 0;
}

}  // namespace tman::sys
