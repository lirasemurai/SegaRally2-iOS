#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace a15 {
constexpr int height(int requested) { return requested == 720 ? 720 : 1080; }

// Keep the selected height even when the drawable, GPU load or thermal state changes.
inline uint32_t width(float aspect, int requested) {
    return uint32_t(std::lround(aspect * height(requested)));
}

// The first BGRA text texel uses R/G for the glyph slot and A for validity.
// Its spare blue byte marks an empty foreground. Include one pixel on each
// side: sharp_pixels interpolates neighbours and xBR only blends the centre
// and its four neighbours, even though its edge detector looks farther away.
inline void mark_empty(const uint32_t* front, uint32_t* cells) {
    constexpr int W = 496, H = 384;
    for (int y = 0; y < H; y += 8) {
        for (int x = 0; x < W; x += 8) {
            uint32_t bits = 0;
            const int left = std::max(0, x - 1), right = std::min(W, x + 9);
            for (int row = std::max(0, y - 1); row < std::min(H, y + 9) && !bits; ++row)
                for (int col = left; col < right; ++col)
                    bits |= front[row * W + col];
            uint32_t& tag = cells[4 * ((y / 8) * (W / 8) + x / 8)];
            tag = (tag & ~255u) | (bits ? 0u : 255u);
        }
    }
}
}
