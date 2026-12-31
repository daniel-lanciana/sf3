// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// PNG decoding for user-local Guile visual packages.
#include "guile_image.h"

#include <SDL3/SDL.h>

#include <cstring>
#include <fstream>
#include <iterator>
#include <vector>

namespace cps3recomp::guile {

bool LoadIndexedFrame(const Frame &frame, IndexedFrame &out, std::string &error) {
    out = {};
    error.clear();
    std::ifstream input(frame.image, std::ios::binary);
    if (!input) {
        error = "cannot open Guile frame image: " + frame.image.filename().string();
        return false;
    }
    const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    if (bytes.empty() || bytes.size() > (64u << 20)) {
        error = "Guile frame image is empty or too large: " + frame.image.filename().string();
        return false;
    }
    SDL_IOStream *stream = SDL_IOFromConstMem(bytes.data(), bytes.size());
    SDL_Surface *loaded = stream ? SDL_LoadPNG_IO(stream, true) : nullptr;
    if (!loaded) {
        error = "cannot decode Guile frame PNG " + frame.image.filename().string() + ": " + SDL_GetError();
        return false;
    }
    SDL_Surface *rgba = SDL_ConvertSurface(loaded, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(loaded);
    if (!rgba) {
        error = "cannot convert Guile frame PNG " + frame.image.filename().string() + ": " + SDL_GetError();
        return false;
    }
    if (rgba->w != frame.width || rgba->h != frame.height || rgba->w <= 0 || rgba->h <= 0 || rgba->pitch < rgba->w * 4) {
        error = "Guile frame PNG dimensions changed after package validation: " + frame.image.filename().string();
        SDL_DestroySurface(rgba);
        return false;
    }
    if (!SDL_LockSurface(rgba)) {
        error = "cannot lock Guile frame PNG pixels: " + std::string(SDL_GetError());
        SDL_DestroySurface(rgba);
        return false;
    }
    const size_t width = static_cast<size_t>(rgba->w), height = static_cast<size_t>(rgba->h), stride = width * 4;
    std::vector<uint8_t> pixels(stride * height);
    const auto *source = static_cast<const uint8_t *>(rgba->pixels);
    for (size_t y = 0; y < height; y++) {
        std::memcpy(pixels.data() + y * stride, source + y * static_cast<size_t>(rgba->pitch), stride);
    }
    SDL_UnlockSurface(rgba);
    SDL_DestroySurface(rgba);
    return IndexFrame(pixels.data(), static_cast<uint32_t>(width), static_cast<uint32_t>(height), stride, out, error);
}

} // namespace cps3recomp::guile
