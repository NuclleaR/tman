// Migrated from FBI (source/core/data/{cia,tmd,ticket}.*), MIT, Copyright (C) 2015-2019 Steveice10.
#include "titles/cia.hpp"

#include <array>
#include <bit>
#include <cstring>

#include "system/error.hpp"

namespace tman::titles {
namespace {

// Size of the signature block, by the last byte of the signature type.
constexpr std::array<u32, 6> kSignatureSizes = {0x240, 0x140, 0x80, 0x240, 0x140, 0x80};

constexpr u32 kContentRecords = 0x9C4;
constexpr u32 kContentRecordSize = 0x30;

template <typename T>
constexpr T align64(T size) {
    return (size + 0x3F) & ~static_cast<T>(0x3F);
}

// Reads a big-endian field at a position after the signature.
template <typename T>
std::expected<T, Result> signed_field(std::span<const u8> data, std::size_t position) {
    if (data.size() < 4 || data[3] >= kSignatureSizes.size()) {
        return std::unexpected(sys::kBadData);
    }

    const std::size_t offset = kSignatureSizes[data[3]] + position;
    if (offset + sizeof(T) > data.size()) {
        return std::unexpected(sys::kBadData);
    }

    T value;
    std::memcpy(&value, &data[offset], sizeof(T));
    return std::byteswap(value);
}

}  // namespace

std::expected<u64, Result> cia_title_id(std::span<const u8> cia) {
    std::array<u32, 4> header;
    if (cia.size() < sizeof(header)) {
        return std::unexpected(sys::kBadData);
    }
    std::memcpy(header.data(), cia.data(), sizeof(header));

    // Header, certificates and ticket come before the TMD.
    const u64 offset = align64<u64>(header[0]) + align64<u64>(header[2]) + align64<u64>(header[3]);
    if (offset >= cia.size()) {
        return std::unexpected(sys::kBadData);
    }
    return tmd_title_id(cia.subspan(static_cast<std::size_t>(offset)));
}

std::expected<u64, Result> ticket_title_id(std::span<const u8> ticket) {
    return signed_field<u64>(ticket, 0x9C);
}

std::expected<u64, Result> tmd_title_id(std::span<const u8> tmd) {
    return signed_field<u64>(tmd, 0x4C);
}

std::expected<u16, Result> tmd_content_count(std::span<const u8> tmd) {
    return signed_field<u16>(tmd, 0x9E);
}

std::expected<u32, Result> tmd_content_id(std::span<const u8> tmd, u32 number) {
    return signed_field<u32>(tmd, kContentRecords + number * kContentRecordSize);
}

std::expected<u16, Result> tmd_content_index(std::span<const u8> tmd, u32 number) {
    return signed_field<u16>(tmd, kContentRecords + number * kContentRecordSize + 4);
}

Result read_cia_smdh(Handle file, Smdh& smdh) {
    constexpr u32 kMinMetaSize = 0x3AC0;
    constexpr u32 kSmdhInMeta = 0x400;

    u32 bytes_read = 0;
    std::array<u32, 8> header;
    Result result = FSFILE_Read(file, &bytes_read, 0, header.data(), sizeof(header));
    if (R_FAILED(result)) {
        return result;
    }
    if (bytes_read != sizeof(header) || align64(header[5]) < kMinMetaSize) {
        return sys::kBadData;
    }

    const u64 content_size = header[6] | static_cast<u64>(header[7]) << 32;
    const u64 offset = align64<u64>(header[0]) + align64<u64>(header[2]) + align64<u64>(header[3]) +
                       align64<u64>(header[4]) + align64(content_size) + kSmdhInMeta;
    result = FSFILE_Read(file, &bytes_read, offset, &smdh, sizeof(smdh));
    return R_SUCCEEDED(result) && bytes_read != sizeof(smdh) ? sys::kBadData : result;
}

}  // namespace tman::titles
