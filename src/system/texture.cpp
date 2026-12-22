// Migrated from FBI (source/core/screen.c), MIT, Copyright (C) 2015-2019 Steveice10.
#include "system/texture.hpp"

#include <algorithm>
#include <bit>
#include <cstring>
#include <utility>

namespace tman::sys {
namespace {

constexpr u32 kTile = 8;
constexpr u32 kTilePixels = kTile * kTile;
constexpr u32 kTilesPerRow = IconImage::kTextureSize / kTile;

std::vector<std::unique_ptr<C3D_Tex>>& dropped() {
    static std::vector<std::unique_ptr<C3D_Tex>> textures;
    return textures;
}

// Position inside an 8x8 tile: the bits of x and y alternate.
u32 tile_offset(u32 x, u32 y) {
    return (x & 1) | (y & 1) << 1 | (x & 2) << 1 | (y & 2) << 2 | (x & 4) << 2 | (y & 4) << 3;
}

}  // namespace

IconImage::IconImage(GPU_TEXCOLOR pixel_format, u16 icon_size)
    : format(pixel_format), size(icon_size), texels(kTextureSize * kTextureSize) {}

void IconImage::copy_tiled(const u16* source) {
    const u32 row_pixels = size * kTile;
    for (u32 row = 0; row < size / kTile; row++) {
        std::copy_n(source + row * row_pixels, row_pixels, texels.begin() + row * kTilesPerRow * kTilePixels);
    }
}

void IconImage::set(u32 x, u32 y, u16 pixel) {
    const u32 tile = y / kTile * kTilesPerRow + x / kTile;
    texels[tile * kTilePixels + tile_offset(x % kTile, y % kTile)] = pixel;
}

std::unique_ptr<Texture> Texture::create(const IconImage& image) {
    auto tex = std::make_unique<C3D_Tex>();
    if (!C3D_TexInit(tex.get(), IconImage::kTextureSize, IconImage::kTextureSize, image.format)) {
        return nullptr;
    }
    C3D_TexUpload(tex.get(), image.texels.data());
    C3D_TexSetFilter(tex.get(), GPU_LINEAR, GPU_LINEAR);
    return std::unique_ptr<Texture>(new Texture(std::move(tex), image.size, image.size));
}

std::unique_ptr<Texture> Texture::create(u16 width, u16 height) {
    auto tex = std::make_unique<C3D_Tex>();
    if (!C3D_TexInit(tex.get(), std::bit_ceil(width), std::bit_ceil(height), GPU_RGB565)) {
        return nullptr;
    }
    std::memset(tex->data, 0, tex->size);
    C3D_TexFlush(tex.get());
    return std::unique_ptr<Texture>(new Texture(std::move(tex), width, height));
}

void Texture::update(const u16* pixels) {
    const u32 tiles_per_row = tex_->width / kTile;
    u16* texels = static_cast<u16*>(tex_->data);
    for (u32 y = 0; y < height_; y++) {
        for (u32 x = 0; x < width_; x++) {
            const u32 tile = y / kTile * tiles_per_row + x / kTile;
            texels[tile * kTilePixels + tile_offset(x % kTile, y % kTile)] = *pixels++;
        }
    }
    C3D_TexFlush(tex_.get());
}

Texture::~Texture() {
    dropped().push_back(std::move(tex_));
}

void Texture::delete_dropped() {
    for (const auto& tex : dropped()) {
        C3D_TexDelete(tex.get());
    }
    dropped().clear();
}

}  // namespace tman::sys
