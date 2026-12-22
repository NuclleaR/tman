// Migrated from FBI (source/core/data/{cia,tmd,ticket}.*), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <3ds.h>

#include <expected>
#include <span>

#include "titles/smdh.hpp"

namespace tman::titles {

// The data can be only the start of the file, as long as it contains the field.
std::expected<u64, Result> cia_title_id(std::span<const u8> cia);
std::expected<u64, Result> ticket_title_id(std::span<const u8> ticket);

std::expected<u64, Result> tmd_title_id(std::span<const u8> tmd);
std::expected<u16, Result> tmd_content_count(std::span<const u8> tmd);
std::expected<u32, Result> tmd_content_id(std::span<const u8> tmd, u32 number);
std::expected<u16, Result> tmd_content_index(std::span<const u8> tmd, u32 number);

// Reads the metadata at the end of an open CIA file.
Result read_cia_smdh(Handle file, Smdh& smdh);

}  // namespace tman::titles
