// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Validate a local Guile visual package without loading a game ROM or launching the renderer.
#include "../games/sfiii3/src/guile_pack.h"

#include <cstdio>

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "usage: check_guile_pack PACKAGE_FOLDER\n");
        return 2;
    }
    cps3recomp::guile::Pack pack;
    std::string error;
    if (!cps3recomp::guile::LoadPack(argv[1], pack, error)) {
        fprintf(stderr, "Guile package: %s\n", error.c_str());
        return 1;
    }
    size_t frames = 0;
    for (const cps3recomp::guile::Animation &animation : pack.animations) {
        frames += animation.frames.size();
    }
    printf("Guile package %s (%s): %zu animations, %zu frames\n", pack.id.c_str(), pack.name.c_str(), pack.animations.size(), frames);
    return 0;
}
