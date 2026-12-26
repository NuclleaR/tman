// Migrated from FBI (source/core/fs.*), MIT, Copyright (C) 2015-2019 Steveice10.
#include "system/fs.hpp"

#include <strings.h>

#include <algorithm>
#include <array>
#include <format>
#include <functional>

#include "system/error.hpp"
#include "system/text.hpp"

namespace tman::sys {
namespace {

// In UTF-16 units, on FAT.
constexpr std::size_t kMaxNameLength = 255;

std::size_t utf16_length(std::string_view text) {
    const ssize_t length = utf8_to_utf16(nullptr, reinterpret_cast<const uint8_t*>(std::string(text).c_str()), 0);
    // Text that is not UTF-8 has at most one unit for each byte.
    return length >= 0 ? static_cast<std::size_t>(length) : text.size();
}

std::string_view without_slash(std::string_view path) {
    return path.size() > 1 && path.ends_with('/') ? path.substr(0, path.size() - 1) : path;
}

// False when the names are surely different for the card. Letters outside ASCII can be equal without case.
bool may_be_same_name(std::string_view a, std::string_view b) {
    const auto lower = [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; };
    return std::ranges::equal(a, b, [&](char x, char y) {
        return lower(x) == lower(y) || (static_cast<u8>(x) >= 0x80 && static_cast<u8>(y) >= 0x80);
    });
}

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

// The first path in the folder that nothing uses: the name with the ending for 1, 2 and so on.
// The name is shortened when it is too long.
std::expected<std::string, Result> first_free(FS_Archive archive, std::string_view folder, std::string_view name,
                                              const std::function<std::string(int number)>& ending) {
    constexpr int kMaxNumber = 9999;

    const std::size_t ending_length = utf16_length(ending(kMaxNumber));
    std::string start(name);
    while (!start.empty() && utf16_length(start) + ending_length > kMaxNameLength) {
        // Removes one whole character.
        while (start.size() > 1 && (start.back() & 0xC0) == 0x80) {
            start.pop_back();
        }
        start.pop_back();
    }

    for (int number = 1; number <= kMaxNumber; number++) {
        std::string candidate = std::format("{}{}{}", folder, start, ending(number));
        const std::expected<PathKind, Result> kind = path_kind(archive, candidate);
        if (!kind) {
            return std::unexpected(kind.error());
        }
        if (*kind == PathKind::Missing) {
            return candidate;
        }
    }
    return std::unexpected(kNameExists);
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
    const Result result = open_sd(sd);
    return R_FAILED(result) ? result : replace_file(sd.get(), new_path, path);
}

Result replace_file(FS_Archive archive, const std::string& new_path, const std::string& path) {
    const std::expected<PathKind, Result> existing = path_kind(archive, path);
    if (!existing) {
        return existing.error();
    }
    // The system does not rename over a file.
    if (*existing == PathKind::Missing) {
        return move_path(archive, new_path, path, false);
    }

    const std::expected<std::string, Result> old_path = free_path(archive, path, ".tman-old");
    if (!old_path) {
        return old_path.error();
    }
    Result result = move_path(archive, path, *old_path, false);
    if (R_FAILED(result)) {
        return result;
    }
    if (R_FAILED(result = move_path(archive, new_path, path, false))) {
        move_path(archive, *old_path, path, false);
        return result;
    }
    const Utf16Path old(*old_path);
    if (R_FAILED(result = FSUSER_DeleteFile(archive, old.get()))) {
        // Both files are still complete, so everything goes back.
        if (R_SUCCEEDED(move_path(archive, path, new_path, false))) {
            move_path(archive, *old_path, path, false);
        }
    }
    return result;
}

std::expected<PathKind, Result> path_kind(FS_Archive archive, std::string_view path) {
    const Utf16Path fs_path(without_slash(path));
    File file;
    const Result file_result = FSUSER_OpenFile(file.out(), archive, fs_path.get(), FS_OPEN_READ, 0);
    if (R_SUCCEEDED(file_result)) {
        return PathKind::File;
    }
    Directory directory;
    const Result folder_result = FSUSER_OpenDirectory(directory.out(), archive, fs_path.get());
    if (R_SUCCEEDED(folder_result)) {
        return PathKind::Folder;
    }
    // A file that another program writes cannot be opened, but it is there.
    if (R_SUMMARY(file_result) != RS_NOTFOUND) {
        return std::unexpected(file_result);
    }
    return R_SUMMARY(folder_result) == RS_NOTFOUND ? std::expected<PathKind, Result>(PathKind::Missing)
                                                   : std::unexpected(folder_result);
}

std::expected<u64, Result> file_size(FS_Archive archive, std::string_view path) {
    const Utf16Path fs_path(path);
    File file;
    u64 size = 0;
    Result result = FSUSER_OpenFile(file.out(), archive, fs_path.get(), FS_OPEN_READ, 0);
    if (R_SUCCEEDED(result)) {
        result = FSFILE_GetSize(file.get(), &size);
    }
    return R_SUCCEEDED(result) ? std::expected<u64, Result>(size) : std::unexpected(result);
}

std::expected<std::string, Result> free_path(FS_Archive archive, std::string_view path, std::string_view suffix) {
    return first_free(archive, parent_path(path), path_file(path), [&](int number) {
        return number == 1 ? std::string(suffix) : std::format("{}{}", suffix, number);
    });
}

std::expected<std::string, Result> duplicate_path(FS_Archive archive, std::string_view path, bool is_folder) {
    const std::string_view name = path_file(path);
    const std::size_t dot = name.rfind('.');
    // The dot of ".config" does not start an extension.
    const std::size_t stem = is_folder || dot == std::string_view::npos || dot == 0 ? name.size() : dot;
    const std::string_view extension = name.substr(stem);
    return first_free(archive, parent_path(path), name.substr(0, stem), [&](int number) {
        return number == 1 ? std::format("_(copy){}", extension) : std::format("_(copy {}){}", number, extension);
    });
}

Result move_path(FS_Archive archive, std::string_view from, std::string_view to, bool is_folder) {
    const Utf16Path source(without_slash(from));
    const Utf16Path target(without_slash(to));
    return is_folder ? FSUSER_RenameDirectory(archive, source.get(), archive, target.get())
                     : FSUSER_RenameFile(archive, source.get(), archive, target.get());
}

Result rename_item(const std::string& path, std::string_view new_name, bool is_folder) {
    Archive sd;
    Result result = open_sd(sd);
    if (R_FAILED(result)) {
        return result;
    }
    const std::string target = std::string(parent_path(path)).append(new_name);
    const std::expected<PathKind, Result> existing = path_kind(sd.get(), target);
    if (!existing) {
        return existing.error();
    }
    if (*existing == PathKind::Missing) {
        return move_path(sd.get(), path, target, is_folder);
    }
    if (!may_be_same_name(path_file(path), new_name)) {
        return kNameExists;
    }

    // The existing item is either this one or, with letters outside ASCII, maybe another one.
    // The card tells it when this one has a temporary name.
    const std::expected<std::string, Result> temporary = free_path(sd.get(), path, ".tman-old");
    if (!temporary) {
        return temporary.error();
    }
    if (R_FAILED(result = move_path(sd.get(), path, *temporary, is_folder))) {
        return result;
    }
    const std::expected<PathKind, Result> other = path_kind(sd.get(), target);
    if (!other) {
        result = other.error();
    } else if (*other != PathKind::Missing) {
        result = kNameExists;
    } else {
        result = move_path(sd.get(), *temporary, target, is_folder);
    }
    if (R_FAILED(result)) {
        move_path(sd.get(), *temporary, path, is_folder);
    }
    return result;
}

Result create_folder(const std::string& path) {
    Archive sd;
    const Result result = open_sd(sd);
    if (R_FAILED(result)) {
        return result;
    }
    const std::expected<PathKind, Result> existing = path_kind(sd.get(), path);
    if (!existing) {
        return existing.error();
    }
    const Utf16Path fs_path(without_slash(path));
    return *existing == PathKind::Missing ? FSUSER_CreateDirectory(sd.get(), fs_path.get(), 0) : kNameExists;
}

const char* name_problem(std::string_view name) {
    if (is_blank(name)) {
        return "Enter a name.";
    }
    const auto forbidden = [](char c) {
        return static_cast<u8>(c) < 0x20 || c == 0x7F || std::string_view("\\/:*?\"<>|").contains(c);
    };
    if (std::ranges::any_of(name, forbidden)) {
        return "A name cannot have any of these characters: \\ / : * ? \" < > |";
    }
    if (name.ends_with('.') || name.ends_with(' ')) {
        return "A name cannot end with a dot or a space.";
    }
    return utf16_length(name) > kMaxNameLength ? "The name is too long." : nullptr;
}

std::expected<FreeSpace, Result> sd_free_space() {
    FS_ArchiveResource resource;
    const Result result = FSUSER_GetSdmcArchiveResource(&resource);
    if (R_FAILED(result)) {
        return std::unexpected(result);
    }
    return FreeSpace{static_cast<u64>(resource.freeClusters) * resource.clusterSize, resource.clusterSize};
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
