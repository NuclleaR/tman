// Migrated from FBI (source/fbi/action/installcias.c), MIT, Copyright (C) 2015-2019 Steveice10.
#include "install/install_file.hpp"

#include "system/error.hpp"

namespace tman::install {

Result FileInstaller::open(const sys::Worker& worker, std::size_t index, std::span<const u8> first_block,
                           Handle& handle) {
    // Only the name says that the file is a CIA. The base class would also accept tickets and homebrew.
    return is_cia(first_block) ? ContentInstaller::open(worker, index, first_block, handle) : sys::kBadData;
}

std::string FileInstaller::failure_text(std::size_t) const {
    return "Failed to install CIA file.";
}

}  // namespace tman::install
