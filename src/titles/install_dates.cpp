#include "titles/install_dates.hpp"

#include <array>
#include <format>
#include <string_view>

#include "system/fs.hpp"
#include "system/text.hpp"

namespace tman::titles {

InstallDates::InstallDates() {
    if (R_FAILED(sys::open_sd(sd_))) {
        return;
    }
    if (const std::string folder = sys::console_folder(sd_.get()); !folder.empty()) {
        titles_folder_ = folder + "/title";
    }
}

std::optional<u64> InstallDates::of(FS_MediaType media, u64 id) const {
    if (media != MEDIATYPE_SD || titles_folder_.empty()) {
        return std::nullopt;
    }

    const std::string content =
        std::format("{}/{:08x}/{:08x}/content", titles_folder_, static_cast<u32>(id >> 32), static_cast<u32>(id));
    const sys::Utf16Path path(content);
    sys::Directory directory;
    if (R_FAILED(FSUSER_OpenDirectory(directory.out(), sd_.get(), path.get()))) {
        return std::nullopt;
    }

    // The number in the name of the TMD file changes with updates of the title.
    std::array<FS_DirectoryEntry, 8> entries;
    u32 count = 0;
    while (R_SUCCEEDED(FSDIR_Read(directory.get(), &count, entries.size(), entries.data())) && count > 0) {
        for (u32 i = 0; i < count; i++) {
            const std::string name = sys::to_utf8(entries[i].name);
            if (name.ends_with(".tmd")) {
                return sys::file_time(sd_.get(), content + "/" + name);
            }
        }
    }
    return std::nullopt;
}

}  // namespace tman::titles
