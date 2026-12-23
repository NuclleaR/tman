#include "update/replace_3dsx.hpp"

#include <cstring>
#include <string_view>
#include <utility>

#include "system/error.hpp"
#include "system/fs.hpp"

namespace tman::update {
namespace {

// The start of a 3DSX file with the extended header, which tman's build always writes.
struct Header {
    u32 magic;
    u16 header_size;
    u16 relocation_header_size;
    u32 format_version;
    u32 flags;
    u32 code_size;
    u32 rodata_size;
    u32 data_size;
    u32 bss_size;
    u32 smdh_offset;
    u32 smdh_size;
    u32 romfs_offset;
};
static_assert(sizeof(Header) == 44);

constexpr u32 kMagic = 0x58534433;

}  // namespace

Package running_package(int argc, char** argv) {
    constexpr std::string_view kSdCard = "sdmc:";

    Package package{.homebrew = envIsHomebrew(), .path = {}};
    if (package.homebrew && argc > 0 && argv[0] != nullptr) {
        const std::string_view path = argv[0];
        if (path.starts_with(kSdCard)) {
            package.path = path.substr(kSdCard.size());
        }
    }
    return package;
}

Replace3dsx::Replace3dsx(std::string path) : path_(std::move(path)), new_path_(path_ + ".new") {}

Result Replace3dsx::open(const sys::Worker&, std::size_t, std::span<const u8> first_block, Handle& handle) {
    Header header;
    if (first_block.size() < sizeof(header)) {
        return sys::kBadData;
    }
    std::memcpy(&header, first_block.data(), sizeof(header));
    if (header.magic != kMagic || header.header_size < sizeof(header)) {
        return sys::kBadData;
    }
    // The icon is the last part of the file.
    needed_size_ = static_cast<u64>(header.smdh_offset) + header.smdh_size;
    size_ = 0;

    // Left from an interrupted update. A longer old file would keep its end.
    sys::delete_sd_file(new_path_);
    const sys::Utf16Path path(new_path_);
    return FSUSER_OpenFileDirectly(&handle, ARCHIVE_SDMC, fsMakePath(PATH_EMPTY, ""), path.get(),
                                   FS_OPEN_WRITE | FS_OPEN_CREATE, 0);
}

Result Replace3dsx::write(Handle handle, u64 offset, std::span<const u8> data, u32& bytes_written) {
    const Result result = FSFILE_Write(handle, &bytes_written, offset, data.data(), data.size(), 0);
    size_ += bytes_written;
    return R_SUCCEEDED(result) && bytes_written != data.size() ? sys::kBadData : result;
}

Result Replace3dsx::close(std::size_t, bool succeeded, Handle handle) {
    Result result = succeeded && size_ < needed_size_ ? sys::kBadData : 0;
    if (succeeded && R_SUCCEEDED(result)) {
        result = FSFILE_Flush(handle);
    }
    const Result close_result = FSFILE_Close(handle);
    if (R_SUCCEEDED(result)) {
        result = close_result;
    }
    if (succeeded && R_SUCCEEDED(result)) {
        result = sys::replace_sd_file(new_path_, path_);
    }
    if (!succeeded || R_FAILED(result)) {
        sys::delete_sd_file(new_path_);
    }
    return result;
}

std::string Replace3dsx::failure_text(std::size_t) const {
    return "Failed to update tman.";
}

}  // namespace tman::update
