// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Appends local Guile art to the separate game-owned native video source.
#include "guile_native.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace cps3recomp::guile {
namespace {

constexpr uint32_t kTileCount = native::Textures::kSize / 256;
constexpr int kTilePixels = 16;
constexpr int kTileModes[] = {1, 2, 3, 0}; // 1, 2, 4, 8 tiles in a native object

struct Segment {
    uint32_t start = 0;
    uint16_t count = 0;
    uint8_t mode = 0;
    int pixels = 0;
};

std::vector<Segment> Segments(uint32_t tiles, uint32_t pixels) {
    std::vector<Segment> out;
    uint32_t at = 0;
    while (at < tiles) {
        uint32_t count = std::min<uint32_t>(8, tiles - at);
        while (count & (count - 1)) {
            count &= count - 1;
        }
        int mode = 0;
        while (mode < 3 && (1u << mode) != count) {
            mode++;
        }
        out.push_back({at, static_cast<uint16_t>(count), static_cast<uint8_t>(kTileModes[mode]),
                       static_cast<int>(std::min<uint32_t>(count * kTilePixels, pixels - at * kTilePixels))});
        at += count;
    }
    return out;
}

void MarkObjectTiles(const native::Object &object, std::array<bool, kTileCount> &used) {
    static constexpr uint8_t count[] = {8, 1, 2, 4};
    const uint32_t x = count[object.words[2] & 3], y = count[(object.words[2] >> 2) & 3];
    const uint32_t start = (object.words[0] >> 17) & 0x7FFF;
    for (uint32_t i = 0; i < x * y; i++) {
        used[(start + i) & (kTileCount - 1)] = true;
    }
}

bool FindTiles(std::array<bool, kTileCount> &used, uint32_t count, uint32_t &start) {
    if (!count || count > kTileCount) {
        return false;
    }
    for (uint32_t at = 0; at + count <= kTileCount; at++) {
        uint32_t i = 0;
        while (i < count && !used[at + i]) {
            i++;
        }
        if (i == count) {
            std::fill(used.begin() + at, used.begin() + at + count, true);
            start = at;
            return true;
        }
        at += i;
    }
    return false;
}

} // namespace

bool AppendFrame(native::Video &video, const IndexedFrame &frame, int x, int y, uint8_t priority, uint16_t group, std::string &error) {
    error.clear();
    const uint64_t expectedTiles = static_cast<uint64_t>(frame.tilesWide) * frame.tilesHigh * 256;
    if (!frame.width || !frame.height || !frame.tilesWide || !frame.tilesHigh || frame.tilesWide != (frame.width + 15) / 16 ||
        frame.tilesHigh != (frame.height + 15) / 16 || expectedTiles != frame.tiles.size() || priority > 127) {
        error = "indexed Guile frame or sprite priority is invalid";
        return false;
    }
    const std::vector<Segment> xs = Segments(frame.tilesWide, frame.width), ys = Segments(frame.tilesHigh, frame.height);
    if (video.objects.size() + xs.size() * ys.size() > 0xFFFF) {
        error = "game-owned native video has too many objects";
        return false;
    }

    std::array<bool, kTileCount> usedTiles{};
    std::array<bool, native::Palette::kColours / 256> usedPalettes{};
    for (const native::Object &object : video.objects) {
        MarkObjectTiles(object, usedTiles);
        const uint32_t palette = object.words[0] & 0x1FF;
        const bool granularity64 = (object.words[0] & 0x200) != 0;
        if (granularity64) {
            usedPalettes[palette / 4] = true;
        } else {
            usedPalettes[palette] = true;
        }
    }
    uint32_t palette = static_cast<uint32_t>(usedPalettes.size());
    for (uint32_t candidate = 0; candidate < usedPalettes.size(); candidate++) {
        if (!usedPalettes[candidate]) {
            palette = candidate;
            break;
        }
    }
    if (palette >= usedPalettes.size()) {
        error = "game-owned native video has no free 256-colour palette bank";
        return false;
    }

    struct Planned {
        native::Object object;
        uint32_t firstTile = 0;
        uint8_t countX = 0, countY = 0;
        uint32_t tileX = 0, tileY = 0;
    };
    std::vector<Planned> plan;
    plan.reserve(xs.size() * ys.size());
    for (const Segment &sy : ys) {
        for (const Segment &sx : xs) {
            const uint32_t tileCount = static_cast<uint32_t>(sx.count) * sy.count;
            uint32_t firstTile = 0;
            if (!FindTiles(usedTiles, tileCount, firstTile)) {
                error = "game-owned native video has no contiguous tile range for this frame";
                return false;
            }
            const int drawWidth = sx.pixels, drawHeight = sy.pixels;
            const uint32_t xStep = (static_cast<uint32_t>(drawWidth) << 16) / sx.count;
            const int left = x + static_cast<int>(sx.start * kTilePixels);
            const int top = y + static_cast<int>(sy.start * kTilePixels);
            const int rawX = left - drawWidth / 2 + static_cast<int>((static_cast<uint32_t>(sx.count - 1) * xStep) >> 16);
            const int rawY = 1006 - top - drawHeight / 2;
            native::Object object;
            object.words[0] = (firstTile << 17) | palette; // 8 bits per pixel
            object.words[1] = ((static_cast<uint32_t>(rawX) & 0x3FF) << 16) | (static_cast<uint32_t>(rawY) & 0x3FF);
            object.words[2] = (static_cast<uint32_t>(drawHeight - 1) << 24) | (static_cast<uint32_t>(drawWidth - 1) << 16) |
                              (static_cast<uint32_t>(sy.mode) << 2) | sx.mode;
            object.group = group;
            object.priority = priority;
            plan.push_back({object, firstTile, static_cast<uint8_t>(sx.count), static_cast<uint8_t>(sy.count), sx.start, sy.start});
        }
    }

    for (uint32_t index = 0; index < frame.palette.size(); index++) {
        video.palette.Set(palette * 256 + index, frame.palette[index]);
    }
    std::vector<uint8_t> tiles;
    for (const Planned &made : plan) {
        const size_t count = static_cast<size_t>(made.countX) * made.countY;
        tiles.resize(count * 256);
        size_t out = 0;
        for (uint32_t tileX = 0; tileX < made.countX; tileX++) {
            for (uint32_t tileY = 0; tileY < made.countY; tileY++) {
                const size_t source = (static_cast<size_t>(made.tileY + tileY) * frame.tilesWide + made.tileX + tileX) * 256;
                std::copy_n(frame.tiles.data() + source, 256, tiles.data() + out);
                out += 256;
            }
        }
        video.textures.WriteBytes(made.firstTile * 256, tiles.data(), tiles.size());
        video.objects.push_back(made.object);
    }
    return true;
}

} // namespace cps3recomp::guile
