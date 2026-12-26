// Link rules migrated from FBI (source/fbi/action/installurl.c), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace tman::install {

inline constexpr std::size_t kMaxLinks = 128;

enum class RequestSource { Network, QrCode, Typed, SdFile };

struct InstallRequest {
    RequestSource source;
    // Links, or paths for SdFile.
    std::vector<std::string> items;
    // Only for SdFile: deletes each CIA after its successful installation.
    bool delete_file = false;
};

// One link per line. A link without http:// or https:// gets http://.
std::vector<std::string> split_links(std::string_view text);

}  // namespace tman::install
