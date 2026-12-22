// Migrated from FBI (source/core/stringutil.*, source/core/ui/ui.c), MIT, Copyright (C) 2015-2019 Steveice10.
#include "system/text.hpp"

#include <algorithm>
#include <format>

namespace tman::sys {

bool is_blank(std::string_view text) {
    return text.find_first_not_of(' ') == std::string_view::npos;
}

std::string to_utf8(std::span<const u16> text) {
    // The system call needs a terminator, and fields that are full do not have one.
    std::u16string terminated(text.begin(), std::ranges::find(text, u16{0}));

    std::string result(terminated.size() * 3, '\0');
    const ssize_t length = utf16_to_utf8(reinterpret_cast<uint8_t*>(result.data()),
                                         reinterpret_cast<const uint16_t*>(terminated.c_str()), result.size());
    result.resize(length > 0 ? std::min(static_cast<std::size_t>(length), result.size()) : 0);
    return result;
}

std::string_view file_stem(std::string_view file) {
    return file.substr(0, file.rfind('.'));
}

std::string_view path_file(std::string_view path) {
    if (path.ends_with('/')) {
        path.remove_suffix(1);
    }
    if (path.empty()) {
        return "/";
    }
    const std::size_t slash = path.rfind('/');
    return slash == std::string_view::npos ? path : path.substr(slash + 1);
}

std::string_view parent_path(std::string_view path) {
    const std::string_view trimmed = path.ends_with('/') ? path.substr(0, path.size() - 1) : path;
    const std::size_t slash = trimmed.rfind('/');
    return slash == std::string_view::npos ? std::string_view("/") : path.substr(0, slash + 1);
}

std::string escape_file_name(std::string_view name) {
    std::string result(name);
    std::ranges::replace_if(
        result, [](char c) { return std::string_view("<>:\"/\\|?*").contains(c); }, '_');
    return result;
}

std::string format_size(u64 bytes) {
    static constexpr const char* kUnits[] = {"B", "KiB", "MiB", "GiB"};

    double value = static_cast<double>(bytes);
    std::size_t unit = 0;
    while (value >= 1024 && unit + 1 < std::size(kUnits)) {
        value /= 1024;
        unit++;
    }
    return std::format("{:.2f} {}", value, kUnits[unit]);
}

std::string format_version(u16 version) {
    return std::format("{} ({}.{}.{})", version, (version >> 10) & 0x3F, (version >> 4) & 0x3F, version & 0xF);
}

std::string format_duration(u32 seconds) {
    return std::format("{:02}:{:02}:{:02}", seconds / 3600, seconds / 60 % 60, seconds % 60);
}

}  // namespace tman::sys
