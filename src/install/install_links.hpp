// Migrated from FBI (source/fbi/action/installurl.c), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <3ds.h>

#include <span>
#include <string>
#include <vector>

#include "install/data_operation.hpp"

namespace tman::install {

// The data can be only the start of the file.
bool is_cia(std::span<const u8> data);

// Installs CIA files and tickets, and stores 3DSX and SMDH files in /3ds/.
class ContentInstaller : public Destination {
public:
    ContentInstaller(std::vector<std::string> links, Prompts prompts);

    Result open(const sys::Worker& worker, std::size_t index, std::span<const u8> first_block,
                Handle& handle) override;
    Result write(Handle handle, u64 offset, std::span<const u8> data, u32& bytes_written) override;
    Result close(std::size_t index, bool succeeded, Handle handle) override;
    std::string failure_text(std::size_t index) const override;

private:
    enum class Content { Cia, Ticket, HomebrewFile };

    Result open_cia(const sys::Worker& worker, std::span<const u8> first_block, Handle& handle);
    Result open_ticket(std::span<const u8> first_block, Handle& handle);
    Result open_homebrew_file(const std::string& link, const char* extension, Handle& handle);
    Result finish(Handle handle);
    Result abort(Handle handle);

    std::vector<std::string> links_;
    Prompts prompts_;

    // The current item.
    Content content_ = Content::Cia;
    u64 title_id_ = 0;
    std::string path_;
};

}  // namespace tman::install
