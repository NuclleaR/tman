// Migrated from FBI (source/core/fs.*), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <3ds.h>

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
// Puts a complete new file in the place of another one, which can be missing. The old file is
// "<path>.old" for a moment and gets its name back when the new one cannot take it.
Result replace_sd_file(const std::string& new_path, const std::string& path);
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
