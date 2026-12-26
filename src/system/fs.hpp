// Migrated from FBI (source/core/fs.*), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <3ds.h>

#include <expected>
#include <optional>
#include <string>
#include <string_view>

#include "system/handle.hpp"

namespace tman::sys {

// A UTF-8 path in the form that FS calls need. The object must outlive the call.
class Utf16Path {
public:
    explicit Utf16Path(std::string_view path);

    FS_Path get() const;

private:
    std::u16string text_;
};

FS_Path binary_path(const void* data, u32 size);

Result open_sd(Archive& archive);
Result delete_sd_file(std::string_view path);
// Puts a complete new file in the place of another one, which can be missing. The old file has a free
// temporary name for a moment and gets its name back when the new one cannot take it.
Result replace_sd_file(const std::string& new_path, const std::string& path);
Result replace_file(FS_Archive archive, const std::string& new_path, const std::string& path);

enum class PathKind { Missing, File, Folder };
std::expected<PathKind, Result> path_kind(FS_Archive archive, std::string_view path);
std::expected<u64, Result> file_size(FS_Archive archive, std::string_view path);

// A path that nothing uses: the path with the suffix, and with a number when that one is taken.
// A long name is shortened. It does not depend on the slash at the end of a folder.
std::expected<std::string, Result> free_path(FS_Archive archive, std::string_view path, std::string_view suffix);

// A path that nothing uses, for a duplicate: "a.txt" becomes "a_(copy).txt", then "a_(copy 2).txt".
// A long name is shortened. It does not depend on the slash at the end of a folder.
std::expected<std::string, Result> duplicate_path(FS_Archive archive, std::string_view path, bool is_folder);

// Gives a file or folder another path on the same card. Nothing may use the new path yet.
Result move_path(FS_Archive archive, std::string_view from, std::string_view to, bool is_folder);
// The same inside its folder, for the user. Returns kNameExists when the name is taken.
// A name that differs only in case is not taken.
Result rename_item(const std::string& path, std::string_view new_name, bool is_folder);
// Returns kNameExists when the name is taken.
Result create_folder(const std::string& path);

// Why a name is not allowed on the card. Null for a good name.
const char* name_problem(std::string_view name);

struct FreeSpace {
    u64 bytes;
    u32 cluster_size;
};
std::expected<FreeSpace, Result> sd_free_space();

bool is_directory(FS_Archive archive, std::string_view path);
Result ensure_directory(FS_Archive archive, std::string_view path);

// When a file was changed, in milliseconds. Empty when the system does not tell it.
std::optional<u64> file_time(FS_Archive archive, std::string_view path);
// This console's folder on the SD card, "/Nintendo 3DS/<id0>/<id1>". Empty when it is not known.
std::string console_folder(FS_Archive sd);

// Where the system installs a title: NAND for system and DSiWare titles, else SD.
FS_MediaType title_destination(u64 title_id);

bool is_cia_name(std::string_view name);

}  // namespace tman::sys
