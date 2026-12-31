// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Appends local Guile art to the separate game-owned native video source.
#pragma once

#include "guile_tiles.h"
#include "native.h"

namespace cps3recomp::guile {

// Adds a decoded frame to a game-owned video source. `x` and `y` are the screen-space top-left after camera scroll,
// before the native picture zoom; `priority` uses the board's 0..127 object priority (lower is drawn later/front).
// Existing objects and their tile/palette ranges are preserved. Returns false without changing the source if the frame
// is malformed or the local atlas has no room.
bool AppendFrame(native::Video &video, const IndexedFrame &frame, int x, int y, uint8_t priority, uint16_t group, std::string &error);

} // namespace cps3recomp::guile
