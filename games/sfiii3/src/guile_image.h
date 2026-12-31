// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// PNG decoding for user-local Guile visual packages.
#pragma once

#include "guile_pack.h"
#include "guile_tiles.h"

namespace cps3recomp::guile {

// Decodes one validated package PNG through SDL and converts it to the native indexed-tile representation.
bool LoadIndexedFrame(const Frame &frame, IndexedFrame &out, std::string &error);

} // namespace cps3recomp::guile
