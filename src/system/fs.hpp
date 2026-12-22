// Migrated from FBI (source/core/fs.*), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <3ds.h>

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
bool is_directory(FS_Archive archive, std::string_view path);
Result ensure_directory(FS_Archive archive, std::string_view path);

// Where the system installs a title: NAND for system and DSiWare titles, else SD.
FS_MediaType title_destination(u64 title_id);

bool is_cia_name(std::string_view name);

}  // namespace tman::sys
