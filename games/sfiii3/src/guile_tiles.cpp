// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Converts decoded local character frames to CPS-3's 8-bit, 16x16 tile format. No game ROM data is involved.
#include "guile_tiles.h"

#include <algorithm>
#include <limits>
#include <numeric>
#include <utility>

namespace cps3recomp::guile {
namespace {

constexpr uint32_t kDimensionMax = 2048, kPixelMax = 4u << 20, kColours = 1u << 15;

uint16_t Rgb15(const uint8_t *rgba) {
    return static_cast<uint16_t>((rgba[0] >> 3) | ((rgba[1] >> 3) << 5) | ((rgba[2] >> 3) << 10));
}

int Component(uint16_t colour, int channel) {
    return (colour >> (channel * 5)) & 31;
}

struct Bin {
    uint16_t colour = 0;
    uint32_t count = 0;
};

struct Box {
    std::vector<Bin> bins;
    int channel = 0, range = 0;
    uint64_t weight = 0;
};

void Measure(Box &box) {
    box.channel = 0;
    box.range = 0;
    box.weight = 0;
    for (const Bin &bin : box.bins) {
        box.weight += bin.count;
    }
    for (int channel = 0; channel < 3; channel++) {
        int low = 31, high = 0;
        for (const Bin &bin : box.bins) {
            low = std::min(low, Component(bin.colour, channel));
            high = std::max(high, Component(bin.colour, channel));
        }
        if (high - low > box.range) {
            box.channel = channel;
            box.range = high - low;
        }
    }
}

uint16_t Average(const Box &box) {
    uint64_t sum[3] = {}, count = 0;
    for (const Bin &bin : box.bins) {
        count += bin.count;
        for (int channel = 0; channel < 3; channel++) {
            sum[channel] += static_cast<uint64_t>(Component(bin.colour, channel)) * bin.count;
        }
    }
    if (!count) {
        return 0;
    }
    const uint16_t r = static_cast<uint16_t>((sum[0] + count / 2) / count);
    const uint16_t g = static_cast<uint16_t>((sum[1] + count / 2) / count);
    const uint16_t b = static_cast<uint16_t>((sum[2] + count / 2) / count);
    return static_cast<uint16_t>(r | (g << 5) | (b << 10));
}

std::vector<uint16_t> Palette(const std::vector<uint32_t> &histogram) {
    std::vector<Bin> bins;
    bins.reserve(kColours);
    for (uint32_t colour = 0; colour < kColours; colour++) {
        if (histogram[colour]) {
            bins.push_back({static_cast<uint16_t>(colour), histogram[colour]});
        }
    }
    if (bins.size() <= 255) {
        std::vector<uint16_t> result;
        result.reserve(bins.size());
        for (const Bin &bin : bins) {
            result.push_back(bin.colour);
        }
        return result;
    }

    Box first;
    first.bins = std::move(bins);
    Measure(first);
    std::vector<Box> boxes;
    boxes.push_back(std::move(first));
    while (boxes.size() < 255) {
        size_t selected = boxes.size();
        uint64_t best = 0;
        for (size_t i = 0; i < boxes.size(); i++) {
            const Box &box = boxes[i];
            if (box.bins.size() < 2 || box.range == 0) {
                continue;
            }
            const uint64_t score = static_cast<uint64_t>(box.range) * box.weight;
            if (score > best) {
                best = score;
                selected = i;
            }
        }
        if (selected == boxes.size()) {
            break;
        }
        Box left = std::move(boxes[selected]);
        std::sort(left.bins.begin(), left.bins.end(), [&](const Bin &a, const Bin &b) {
            const int ca = Component(a.colour, left.channel), cb = Component(b.colour, left.channel);
            return ca != cb ? ca < cb : a.colour < b.colour;
        });
        const uint64_t half = (left.weight + 1) / 2;
        uint64_t accumulated = 0;
        size_t split = 0;
        while (split + 1 < left.bins.size() && accumulated + left.bins[split].count < half) {
            accumulated += left.bins[split].count;
            split++;
        }
        split = std::min(split, left.bins.size() - 2);
        Box right;
        right.bins.assign(std::make_move_iterator(left.bins.begin() + static_cast<std::ptrdiff_t>(split + 1)),
                          std::make_move_iterator(left.bins.end()));
        left.bins.erase(left.bins.begin() + static_cast<std::ptrdiff_t>(split + 1), left.bins.end());
        Measure(left);
        Measure(right);
        boxes[selected] = std::move(left);
        boxes.push_back(std::move(right));
    }
    std::vector<uint16_t> result;
    result.reserve(boxes.size());
    for (const Box &box : boxes) {
        result.push_back(Average(box));
    }
    return result;
}

} // namespace

bool IndexFrame(const uint8_t *rgba, uint32_t width, uint32_t height, size_t stride, IndexedFrame &out, std::string &error) {
    out = {};
    error.clear();
    if (!rgba || !width || !height || width > kDimensionMax || height > kDimensionMax || static_cast<uint64_t>(width) * height > kPixelMax ||
        stride < static_cast<size_t>(width) * 4 || (stride && height > std::numeric_limits<size_t>::max() / stride)) {
        error = "RGBA frame dimensions or stride are invalid";
        return false;
    }
    const uint32_t tilesWide = (width + 15) / 16, tilesHigh = (height + 15) / 16;
    const uint64_t tiles = static_cast<uint64_t>(tilesWide) * tilesHigh;
    if (tiles * 256 > std::numeric_limits<size_t>::max()) {
        error = "RGBA frame tile buffer is too large";
        return false;
    }
    std::vector<uint32_t> histogram(kColours, 0);
    for (uint32_t y = 0; y < height; y++) {
        const uint8_t *row = rgba + static_cast<size_t>(y) * stride;
        for (uint32_t x = 0; x < width; x++) {
            const uint8_t *pixel = row + static_cast<size_t>(x) * 4;
            if (pixel[3] >= 128) {
                histogram[Rgb15(pixel)]++;
            }
        }
    }
    const std::vector<uint16_t> colours = Palette(histogram);
    std::array<uint16_t, 256> palette{};
    std::array<uint8_t, kColours> indices{};
    for (size_t i = 0; i < colours.size(); i++) {
        palette[i + 1] = colours[i];
    }
    if (colours.size() > 0) {
        for (uint32_t colour = 0; colour < kColours; colour++) {
            if (!histogram[colour]) {
                continue;
            }
            uint32_t bestDistance = std::numeric_limits<uint32_t>::max();
            uint8_t bestIndex = 1;
            for (size_t i = 0; i < colours.size(); i++) {
                const int dr = Component(static_cast<uint16_t>(colour), 0) - Component(colours[i], 0);
                const int dg = Component(static_cast<uint16_t>(colour), 1) - Component(colours[i], 1);
                const int db = Component(static_cast<uint16_t>(colour), 2) - Component(colours[i], 2);
                const uint32_t distance = static_cast<uint32_t>(dr * dr * 2 + dg * dg * 4 + db * db);
                if (distance < bestDistance) {
                    bestDistance = distance;
                    bestIndex = static_cast<uint8_t>(i + 1);
                }
            }
            indices[colour] = bestIndex;
        }
    }

    IndexedFrame made;
    made.width = static_cast<uint16_t>(width);
    made.height = static_cast<uint16_t>(height);
    made.tilesWide = static_cast<uint16_t>(tilesWide);
    made.tilesHigh = static_cast<uint16_t>(tilesHigh);
    made.palette = palette;
    made.tiles.assign(static_cast<size_t>(tiles) * 256, 0);
    for (uint32_t y = 0; y < height; y++) {
        const uint8_t *row = rgba + static_cast<size_t>(y) * stride;
        for (uint32_t x = 0; x < width; x++) {
            const uint8_t *pixel = row + static_cast<size_t>(x) * 4;
            if (pixel[3] < 128) {
                continue;
            }
            const uint32_t tileX = x / 16, tileY = y / 16;
            const size_t tile = static_cast<size_t>(tileY * tilesWide + tileX);
            const size_t at = tile * 256 + static_cast<size_t>(y & 15) * 16 + (x & 15);
            made.tiles[at] = indices[Rgb15(pixel)];
        }
    }
    out = std::move(made);
    return true;
}

} // namespace cps3recomp::guile
