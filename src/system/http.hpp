// Migrated from FBI (source/core/http.*), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <3ds.h>

#include <functional>
#include <span>
#include <string>

namespace tman::sys {

inline constexpr std::size_t kMaxUrlLength = 1023;

// Called on the thread that downloads. They must not throw.
struct DownloadCallbacks {
    // Gets blocks of the requested size. The last one can be shorter.
    std::function<Result(std::span<const u8> block)> on_data;
    // Optional. A failed result stops the download.
    std::function<Result()> check_running;
    // Optional. The total is 0 while it is not known.
    std::function<void(u64 total, u64 done)> on_progress;
};

Result download(const std::string& url, u32 block_size, const DownloadCallbacks& callbacks);

// Follows redirects and returns the last address, without its content.
// check_running is optional. A failed result stops the request, when the system service is not used.
Result find_redirect_target(const std::string& url, std::string& target, const std::function<Result()>& check_running);

// Adds the title's seed from /fbi/seed, or from Nintendo's server when there is no file.
Result install_seed(u64 title_id);

}  // namespace tman::sys
