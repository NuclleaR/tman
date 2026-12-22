// Migrated from FBI (source/core/stringutil.*, source/core/ui/ui.c), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <3ds.h>

#include <span>
#include <string>
#include <string_view>

namespace tman::sys {

// True for an empty string or a string of spaces.
bool is_blank(std::string_view text);

// Converts up to the first zero character.
std::string to_utf8(std::span<const u16> text);

// "game.cia" -> "game"
std::string_view file_stem(std::string_view file);

// Last part of a path or link: "/a/b.cia" -> "b.cia", "/a/b/" -> "b", "/" -> "/".
std::string_view path_file(std::string_view path);

// Folder that holds the path, with a slash at the end: "/a/b" -> "/a/".
std::string_view parent_path(std::string_view path);

// Replaces characters that FAT does not allow.
std::string escape_file_name(std::string_view name);

// 1536 -> "1.50 KiB"
std::string format_size(u64 bytes);

// 1026 -> "1026 (1.0.2)"
std::string format_version(u16 version);

// 3661 -> "01:01:01"
std::string format_duration(u32 seconds);

}  // namespace tman::sys
