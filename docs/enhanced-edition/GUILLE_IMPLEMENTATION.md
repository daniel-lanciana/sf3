# Guile implementation plan

## Deliverable

A playable SF3 enhanced edition with Guile as an additional selectable fighter. macOS is the first target; keep new code and data formats platform agnostic so the character can later run on the other platforms SF3comp supports. Guile's source material is the arcade version of Super Street Fighter II Turbo (SSF2T). Adapt and refine the animation to fit SF3's presentation and timing.

## Repository and current architecture

- `CONTRIBUTING.md` prohibits committing ROM content or material generated from a game. The SSF2T and SF3 ROMs and every extracted or converted Guile asset must stay in the user's local data directory.
- `cps3recomp/machine/machine.cpp` implements the CPS-3 character DMA by reading `m_rom.graphics` and decoding the game's transfer list. This is how the existing game brings character textures into the native texture store.
- `cps3recomp/video/native.h` defines the 8 MB native texture store as 16x16 indexed tiles. Existing object lists refer to tile addresses in that store.
- The SF3 character runtime expects the original game's character record, animation lists, move state, hit/hurt boxes, palettes, and character-indexed tables. The current model viewer and palette editor each have hard-coded 21-name rosters. `battle.cpp`, `computer_moves.cpp`, `fight_moves.cpp`, and related systems also use the original character IDs and data tables.
- `Game::beforeFrame` and `Game::frame` provide game hooks, but no general fighter asset or move override interface has been found. The existing local custom-palette feature changes colours for existing graphics; it does not add a fighter.
- SSF2T runs on CPS-II while SF3comp targets CPS-3, so its ROM data is not a direct replacement for SF3 character data.

These points show that Guile needs new runtime integration, not only an asset conversion. Adding a 22nd selectable fighter also reaches beyond the viewer's name list: character selection, game records, moves, AI, palettes, training, replays, saves, and online determinism all need review.

## Code integration map

| Area | Existing code | Guile work |
|---|---|---|
| Per-frame integration | `Game::beforeFrame` and `Game::frame` in `cps3recomp/runtime/game.h`; registered by `games/sfiii3/src/sfiii3.cpp` | Load/advance custom state deterministically. `Game::nativePicture` now runs after the board frame and before picture assembly when the native interface is in step. |
| Native textures/objects | `Machine::NativeCharacterWrite`, `Machine::NativeLists` in `cps3recomp/machine/machine.h`; `native::Textures`, `native::ListHead`, and `native::Object` in `cps3recomp/video/native.h` | Prototype a custom local atlas-to-tile path and append Guile objects through the new picture hook. The hook is in place; custom sprite injection and board/picture lifecycle are not yet proven. |
| Fighter roster | Separate 21-name tables in `games/sfiii3/src/battle.cpp`, `model.cpp`, `colours.cpp`; game IDs and selection state live in the SF3 ROM | Add a selectable 22nd ID and keep all existing IDs intact. Patch/override the game's fixed selection path without relying on an out-of-range stock lookup. |
| Moves and animation | `games/sfiii3/src/fight_moves.cpp`, `fight_boxes.cpp`, `fight_commands.cpp`, and `computer_moves.cpp` dispatch from stock character state and tables | Give Guile independent state, commands, hit/hurt boxes, animation timing, projectiles, and Super Combos. Do not treat an art-only overlay as playable integration. |
| Persistence/online | `Game::state`, port save/replay and rollback paths | Serialize custom fighter state; ensure rollback replays identical inputs and require matching local pack identity for both online peers. |
| Existing custom art precedent | `games/sfiii3/src/colours.cpp` reads user palette text files; launcher side-art/music also load user files | Follow the local-data convention, but add a separate fighter package loader because palette files only recolour existing game graphics. |

The first code spike should prove native texture/object injection for a single dummy frame loaded from a project-created local package. It must leave the original roster/gameplay path unchanged. The new hook runs for rollback and run-ahead frames, so it must be presentation-only; gameplay animation state belongs in serialized game state. If this path cannot integrate deterministically with the renderer and save state, resolve that before writing the SSF2T converter.

## Proposed local character package

Keep a versioned package format and loader in the repo, but generate and store Guile's package outside the repo. The exact encoding is open until a converter spike proves it can preserve SSF2T animation data.

The package needs:

- Character identity and an SF3-compatible selection portrait/name.
- Indexed or lossless RGBA frame data, palettes, frame anchors, and frame durations.
- Animation sequences for idle, movement, attacks, hit reactions, throws, and supers.
- Input commands, move transitions/cancels, hit/hurt boxes, damage, stun, knockback, and super meter behavior.
- A manifest/version and validation so malformed packs fail before gameplay.

The first visual-package draft is a UTF-8 `character.ini` plus PNG frames. Its strict core looks like this (example paths name expected local files, not repository assets):

```ini
[character]
format=sf3-character
version=1
id=guile
name=Guile
portrait=portrait.png

[animation.idle]
loop=true
frame=frames/idle-000.png|3|48|112
frame=frames/idle-001.png|3|48|112

[animation.sonic_boom]
loop=false
frame=frames/sonic-boom-000.png|2|48|112
```

Each frame line is `relative_png|duration_in_game_frames|anchor_x|anchor_y`. Paths must resolve inside the package folder. Package v1 describes visual frames and their timing; original C++ implements Guile's commands, hitboxes, projectiles, and Super Combos. The parser lives in `games/sfiii3/src/guile_pack.{h,cpp}`. Runtime drawing and game integration remain to be implemented.

Validate a local package with the standalone CMake target:

```sh
cmake --build build --target check_guile_pack
./build/check_guile_pack /path/to/local/guile-pack
```

The validator checks manifest structure, supported version, identifiers, frame timing and anchors, PNG signatures and IHDR dimensions, file existence, package-root containment, and file-size limits. It does not decode image pixel streams, so successful validation does not yet guarantee that a PNG can be rendered.

`games/sfiii3/src/guile_tiles.{h,cpp}` converts decoded RGBA8 frames into row-major CPS-3 16x16, 8-bit tiles plus a per-frame 15-bit palette. Alpha below 128 maps to transparent index zero; opaque colours use a deterministic weighted median-cut palette of up to 255 entries. This utility is independent of the ROM and decoder. It does not yet reserve texture/palette ranges or add a sprite to a rendered frame.

`games/sfiii3/src/guile_image.{h,cpp}` provides `LoadIndexedFrame`, which reads a package PNG using SDL3's PNG loader, converts it to RGBA8, and calls the tile converter. The normal game target links SDL3; this decoder is not part of the standalone package validator.

`games/sfiii3/src/guile_native.{h,cpp}` appends an indexed frame to `Machine::GameVideo()`: it finds free tile and 256-colour palette ranges within that dedicated source, splits frames into native objects with power-of-two tile counts, and keeps transparency at palette index zero. The caller supplies the frame's screen-space top-left after camera scroll plus its native layer priority and group. The helper does not guess fighter positions, hide the stock fighter, or implement gameplay.

Original executable C++ owns gameplay behavior. The local package provides Guile's data and visual frames; do not transplant SSF2T executable code. For online play, all peers must use the same validated pack identity before the match starts.

## Implementation stages

1. **Local data proof:** with a user-provided SSF2T arcade ROM, identify Guile's graphics/animation data and write a local-only converter that emits a small pack containing one idle animation and one attack. No extracted output is committed.
2. **Runtime proof:** load that pack cross-platform and draw its frames through an original runtime interface without depending on SF3's existing character DMA data.
3. **Playable pilot:** add Guile as a real extra character slot, implement input and move state, hit/hurt boxes, collision, one special move, and one Super Combo. Keep the rest of the roster unchanged.
4. **Full Guile:** convert/adapt the full move and animation set, including jump, crouch, normals, specials, supers, hit/throw/knockdown states, win poses, and select/versus portraits. Refine/upscale frames to fit SF3 line weight, palette, timing, and motion.
5. **Whole-game integration:** include Guile in character select, CPU behavior, training and frame data, team/mode options, colours, replays, save states, and side art. Confirm deterministic behavior and content identity for online play.
6. **Verification:** build and play on macOS with the user's local SF3 and SSF2T data; then build and test on the other supported platforms. Verify Guile can be selected and completed through a full match, including special moves and Super Combos.

## Acceptance criteria

- Guile is selectable as an additional fighter; existing characters remain selectable and behave as before.
- A full match can be played as Guile against the CPU and a second local player.
- Guile's normals, special moves, and Super Combos execute with correct input, collision, hit reactions, meter use, and round transitions.
- Converted/upscaled animation has consistent timing, anchors, palettes, and visual quality alongside SF3 fighters.
- Training, frame data, replay, and save/load behavior work with Guile.
- The macOS build runs with local ROMs and a locally generated Guile pack. No ROM or game-derived Guile data is in Git.
- Shared code compiles on the project's other supported platforms; platform-specific file handling stays behind existing portable interfaces.

## Needed local inputs

No arcade SSF2T or SF3 ROM set is present in the current workspace. The converter and playable character cannot be completed or verified without user-provided local source data. The SF3comp project also requires a local SF3 ROM set to run the base game.

## Current code change

`Game::nativePicture` is called after the emulated board frame and before native picture construction. The runtime exposes a separate per-machine `Machine::GameVideo()` for local presentation visuals, so custom pixels cannot be taken back into the emulated board's character or colour RAM. CPU and GPU native frame paths add that video through the existing guest-video compositor for ordinary SF3 frames. The source is suppressed when an alternate stage board is composed because the current frame supports only one guest source and the stage already occupies it. No game currently registers this callback, and no Guile frame is shown yet.

`games/sfiii3/src/guile_pack.{h,cpp}` now define and parse a strict local visual-package manifest. The `check_guile_pack` CMake target validates a local package without launching the game. The loader bounds manifest/line/animation/frame sizes, checks each PNG path resolves to a regular file inside the package folder, validates identifiers, durations, and anchors, and reads PNG IHDR dimensions into frame metadata. It is not yet called by the game and does not decode pixel streams or draw images. Clang C++20 syntax checking passes; no runtime package test was run.

`games/sfiii3/src/guile_tiles.{h,cpp}` supplies a deterministic RGBA-to-CPS-3 indexed-tile conversion with alpha transparency and weighted median-cut quantization. It is not yet called by a decoder or renderer. The native frame builder supports one guest video source (already used by optional stage composition), so rendering Guile beside all existing layers needs a multi-source frame path or an equally safe compositor extension; the custom art cannot assume an unused region of SF3's texture RAM.

`games/sfiii3/src/guile_image.{h,cpp}` decodes validated package frames with SDL3 into the indexed tile format. Its translation unit is included in the game's normal source glob, but the missing local SDL3 development files prevent compiling that decoder in this environment. It still needs to be called by the per-machine Guile presentation callback.

`games/sfiii3/src/guile_native.{h,cpp}` now places indexed frames into the dedicated native video source. It allocates free local tiles and a palette bank, builds column-major object tile data from the converter's row-major frames, and emits object records with supplied placement, priority, and group. Syntax checks pass. No character callback calls it yet; the selected Guile's game-memory position, stock-object filtering, animation clock, and move state remain to be implemented.

`guile::FindAnimation` and `guile::FrameAt` resolve animation IDs and select a frame from accumulated in-game durations. Looping animations wrap; non-looping ones hold their final frame. This makes package playback deterministic from a game-frame tick without storing extra timing state.
