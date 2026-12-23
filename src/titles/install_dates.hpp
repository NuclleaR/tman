#pragma once

#include <3ds.h>

#include <optional>
#include <string>

#include "system/handle.hpp"

namespace tman::titles {

// When titles on the SD card were installed. The system keeps no date, so this is the date of a title's content files.
class InstallDates {
public:
    InstallDates();

    // Empty for titles in other places, and when the date cannot be read. A later date is a larger number.
    std::optional<u64> of(FS_MediaType media, u64 id) const;

private:
    sys::Archive sd_;
    // The titles of this console. Empty when it is not known.
    std::string titles_folder_;
};

}  // namespace tman::titles
