// Migrated from FBI (source/fbi/action/installcias.c), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include "install/install_links.hpp"

namespace tman::install {

// Installs CIA files from the SD card. The files stay on the card.
class FileInstaller : public ContentInstaller {
public:
    using ContentInstaller::ContentInstaller;

    Result open(const sys::Worker& worker, std::size_t index, std::span<const u8> first_block,
                Handle& handle) override;
    std::string failure_text(std::size_t index) const override;
};

}  // namespace tman::install
