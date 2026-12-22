// Link rules migrated from FBI (source/fbi/action/installurl.c), MIT, Copyright (C) 2015-2019 Steveice10.
#include "install/install_request.hpp"

#include <algorithm>

#include "system/http.hpp"

namespace tman::install {

std::vector<std::string> split_links(std::string_view text) {
    text = text.substr(0, text.find('\0'));

    std::vector<std::string> links;
    while (!text.empty() && links.size() < kMaxLinks) {
        const std::size_t end = std::min(text.find('\n'), text.size());
        const std::string_view line = text.substr(0, end);
        text.remove_prefix(std::min(end + 1, text.size()));
        if (line.empty()) {
            continue;
        }

        const bool complete = line.starts_with("http://") || line.starts_with("https://");
        std::string link = complete ? "" : "http://";
        link.append(line);
        link.resize(std::min(link.size(), sys::kMaxUrlLength));
        links.push_back(std::move(link));
    }
    return links;
}

}  // namespace tman::install
