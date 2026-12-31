// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Converts decoded local character frames to CPS-3's 8-bit, 16x16 tile format. No game ROM data is involved.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace cps3recomp::guile {

struct IndexedFrame {
    uint16_t width = 0, height = 0;
    uint16_t tilesWide = 0, tilesHigh = 0;
    std::array<uint16_t, 256> palette{}; // CPS-3 15-bit RGB; index zero is transparent
    std::vector<uint8_t> tiles;          // row-major tiles, 256 bytes per 16x16 tile
};

// Quantizes RGBA8 to at most 255 opaque CPS-3 colours and pads the right/bottom to whole tiles. Alpha < 128 is clear.
// Dimensions must fit the package's 2048x2048, 4-megapixel limits. `rgba` must contain `stride * height` bytes.
bool IndexFrame(const uint8_t *rgba, uint32_t width, uint32_t height, size_t stride, IndexedFrame &out, std::string &error);

} // namespace cps3recomp::guile
