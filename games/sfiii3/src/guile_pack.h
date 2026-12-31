// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Guile's local visual package. The package contains user-local animation frames produced from the user's own source
// material; no generated frame or ROM data belongs in the repository.
#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace cps3recomp::guile {

struct Frame {
    std::filesystem::path image;
    uint16_t duration = 1;
    int16_t anchorX = 0, anchorY = 0;
    uint16_t width = 0, height = 0;
};

struct Animation {
    std::string id;
    bool loop = false;
    std::vector<Frame> frames;
};

struct Pack {
    std::string id, name;
    std::filesystem::path folder, portrait;
    std::vector<Animation> animations;
};

// Reads and validates a local `character.ini` package. Paths must stay inside the package folder. `error` is cleared
// on success and otherwise contains a user-readable reason; `pack` is cleared on failure.
bool LoadPack(const std::filesystem::path &folder, Pack &pack, std::string &error);

} // namespace cps3recomp::guile
