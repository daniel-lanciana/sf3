# Work log

## 2026-12-31 — Chat handoff and repository review

- Resumed the ChatGPT conversation “Enhance Street Fighter 3 (1)” in this workspace.
- The chat proposed GitHub as the project record and a user-provided SF2 ROM as the base for new characters.
- Accessed `daniel-lanciana/sf3`; its contents identify the project as SF3comp, an existing CPS-3 native port with its own roadmap and contribution rules.
- Read `AGENTS.md`, `CONTRIBUTING.md`, `docs/ROADMAP.md`, and `docs/ADDING_A_GAME.md`.
- Confirmed the repository prohibits committing ROM material and anything generated from a game, including translated game code. The proposed SF2 workflow needs a design review against these rules.
- Initial character-extension search found a fixed 21-character list in `games/sfiii3/src/model.cpp`; game character data is handled through the original game's records and memory. No general external character-import interface was identified in this pass.
- User specified arcade Super Street Fighter II Turbo (SSF2T) as the preferred source for returning SF2 characters, citing higher-quality assets, extra moves, and Super Combos. Updated the notebook to use this preference. The linked overview describes SSF2T's new animation frames and Super Combos; CPS-II-to-CPS-3 compatibility remains unverified.
- Reviewed the native texture path: `Machine::CharacterDma` consumes the selected ROM's graphics SIMM data using CPS-3 DMA commands. Existing local-file support covers soundtrack/side art, not fighter animation or move overrides. A character import would need a new data format and runtime integration, in addition to conversion and gameplay work.
- Recorded a preliminary design direction: specify one original test-character schema and required runtime hooks before considering ROM extraction or code changes. No SSF2T ROM or extracted assets were accessed.
- User clarified the actual deliverable: a playable enhanced SF3 with Guile, targeting Mac first and platform agnostic where practical; use older arcade SSF2T Guile material and refine/upscale the animation to fit SF3.
- Reframed the project notes and roadmap around the Guile deliverable and wrote `GUILLE_IMPLEMENTATION.md` with architecture findings, a local-only asset pipeline, staged implementation, and acceptance criteria.
- Current workspace contains no SSF2T or SF3 ROM files. No asset extraction or Guile implementation has been performed.
- Added `Game::nativePicture` as a presentation-only game hook, invoked between the board frame and native picture assembly when the native interface is in sync. This provides a timing point for future custom fighter objects while leaving the game/board state unchanged. It is not yet registered by SF3 or connected to Guile.
- The updated `game.h` interface passes a Clang C++20 syntax check. Full project compilation could not run: CMake and SDL3 development headers are absent from this environment. No gameplay or ROM-dependent check ran.
- Added `games/sfiii3/src/guile_pack.{h,cpp}` with a strict local `character.ini` visual-package parser (PNG frame paths, frame durations, anchors, looped animations, package/version identity, and path/range validation). The parser passes Clang C++20 syntax checking with warnings enabled. It is not yet connected to rendering; no runtime package test ran.
- Added `tools/check_guile_pack.cpp` and the `check_guile_pack` CMake target so a local character package can be validated independently. Documented the command and its limits: it checks manifest/path metadata, but does not decode PNG pixels or load them into the game. Both parser and CLI pass a Clang C++20 syntax-only check with warnings enabled. Full CMake configuration is unavailable here because CMake and SDL3 development files are missing.
- Confirmed the next rendering seam is still open: `nativePicture` runs before `native::BuildFrame`, but custom frame images need a portable decoder, tile upload/allocation, sprite object construction, and explicit frame ordering. The hook remains presentation-only and the package remains disconnected from gameplay.
- The source files are present in this workspace. The workspace `.git` metadata is read-only, so the copied workspace is not currently a writable Git checkout.
- No code changed and no tests were run. This handoff notebook is the only project work added so far.
