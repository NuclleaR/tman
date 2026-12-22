// Migrated from FBI (source/core/screen.c), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <3ds.h>
#include <citro3d.h>

#include <memory>
#include <vector>

namespace tman::sys {

// Pixels of a square icon, laid out for a 64x64 GPU texture. Safe to build on any thread.
struct IconImage {
    static constexpr u16 kTextureSize = 64;

    IconImage(GPU_TEXCOLOR format, u16 size);

    // Copies pixels that are already in 8x8 GPU tiles, such as an SMDH icon.
    void copy_tiled(const u16* source);
    // Sets one pixel. (0, 0) is the top left corner.
    void set(u32 x, u32 y, u16 pixel);

    GPU_TEXCOLOR format;
    u16 size;
    std::vector<u16> texels;
};

// Owns one GPU texture. Use it only on the main thread.
// The GPU can still read a texture that was just dropped, so deletion waits for the next frame.
class Texture {
public:
    // Returns null when there is no memory.
    static std::unique_ptr<Texture> create(const IconImage& image);
    ~Texture();

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    C3D_Tex* get() const { return tex_.get(); }
    u16 size() const { return size_; }

    // Call when the GPU has finished the previous frame.
    static void delete_dropped();

private:
    Texture(std::unique_ptr<C3D_Tex> tex, u16 size) : tex_(std::move(tex)), size_(size) {}

    std::unique_ptr<C3D_Tex> tex_;
    u16 size_;
};

}  // namespace tman::sys
