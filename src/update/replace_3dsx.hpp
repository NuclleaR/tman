#pragma once

#include <3ds.h>

#include <string>

#include "install/data_operation.hpp"

namespace tman::update {

// How this copy of the app was started.
struct Package {
    // A 3DSX file. Otherwise the app is an installed title.
    bool homebrew = false;
    // The 3DSX on the SD card. Empty when it came from another place, such as 3dslink.
    std::string path;
};

Package running_package(int argc, char** argv);

// Writes a downloaded 3DSX next to the old one, and replaces the old one when the new one is complete.
class Replace3dsx : public install::Destination {
public:
    explicit Replace3dsx(std::string path);

    Result open(const sys::Worker& worker, std::size_t index, std::span<const u8> first_block,
                Handle& handle) override;
    Result write(Handle handle, u64 offset, std::span<const u8> data, u32& bytes_written) override;
    Result close(std::size_t index, bool succeeded, Handle handle) override;
    std::string failure_text(std::size_t index) const override;

private:
    std::string path_;
    std::string new_path_;
    // What the header of the new file needs, and what was written.
    u64 needed_size_ = 0;
    u64 size_ = 0;
};

}  // namespace tman::update
