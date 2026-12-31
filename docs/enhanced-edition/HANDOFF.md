# Handoff: SF3 enhancement exploration

## Active deliverable

Build a playable enhanced SF3 with Guile added as a new character, targeting macOS first and retaining cross-platform support. Use Guile's older arcade SSF2T material and adapt/refine it to feel like SF3 animation. The current implementation plan is [GUILLE_IMPLEMENTATION.md](GUILLE_IMPLEMENTATION.md).

## Conversation context

The user wants to continue the ChatGPT conversation “Enhance Street Fighter 3 (1)” here. In that conversation, they asked how to store progress and where to keep files. The agreed direction was to keep project notes in Git. They first specified a user-provided SF2 ROM as the basis for new characters, so the ROM itself would not be included in the repository. They have now specified the arcade version of Super Street Fighter II Turbo (SSF2T) as the preferred source for returning SF2 characters, citing higher-quality assets, extra moves, and Super Combos.

## Repository found

The authorized `daniel-lanciana/sf3` repository contains SF3comp, an existing native port of the CPS-3 Street Fighter III games. Its existing docs and game architecture are the source of truth for this repo. The relevant entry points are:

- [Main roadmap](../../ROADMAP.md)
- [Contribution rules](../../CONTRIBUTING.md)
- [Adding a game](../../docs/ADDING_A_GAME.md)
- [3rd Strike progress notes](../../games/sfiii3/PROGRESS.md)

The contribution rules say not to commit ROM data or anything generated from a game, including translated C++ and block databases. Therefore, requiring a user-provided SSF2T ROM does not by itself make extracted or generated character material eligible for Git. Do not start an importer or add game-derived assets/code until a design is shown to fit the repository rules.

The linked [SSF2T overview](https://en.wikipedia.org/wiki/Super_Street_Fighter_II_Turbo) says the arcade game introduced Super Combos and added animation frames for basic and special moves. This confirms those broad features, but not that CPS-II data can be loaded or adapted directly by the CPS-3 port.

## Initial technical assessment

- `cps3recomp/machine/machine.cpp`'s `CharacterDma` reads `m_rom.graphics` and decodes the CPS-3 transfer commands into the board's character RAM. `games/sfiii3/NATIVE.md` describes the texture store as filled from those game-requested transfers.
- The current native fighter texture path is therefore tied to the game ROM's CPS-3 graphics and DMA lists. The repo has user-file support for items such as custom soundtrack and side art, but the inspected paths do not provide a fighter animation or move-data override.
- Character IDs, names, animation tables, move handling and character-select behavior are built around the existing game data. The model viewer has a fixed 21-name list in `games/sfiii3/src/model.cpp`.
- SSF2T is an arcade CPS-II game; SF3comp emulates CPS-3. Its graphics, animation and gameplay data are not demonstrated to be drop-in compatible. The ROM would be an input source for a substantial conversion/runtime feature, not a file the current game can simply load.
- A local-only path may be possible in principle, but it would need a defined custom character format, conversion or authoring tools, runtime loading, texture/animation integration, move and Super Combo behavior, and character-select integration. The repository rules still bar game-derived files from commits. No SSF2T ROM or extracted data has been accessed.

This is a repository and code-path review, not a proof that a local-only importer is feasible. A useful next design artifact is a small, original schema for one test character and a list of the minimum runtime hooks it needs, with no game-derived assets in the repo.

## Work completed here

- Read the repo agent instructions, contribution rules, main roadmap, and game-addition guide.
- Added this notebook under `docs/enhanced-edition/` to preserve the conversation and track the idea separately from SF3comp's main roadmap.
- Initial architecture search found a fixed 21-character roster in the model viewer and character IDs stored in the game's own fighter records. Existing notes describe the game creating character data by reading and changing what is in its own character memory. No general external character-import extension point was identified in this first pass.
- Updated the source preference from generic SF2 to arcade SSF2T in the project notes. Recorded open questions for the exact arcade ROM revision and intended returning characters.
- Reviewed `CharacterDma`, the native texture notes, the local soundtrack/side-art support, and the fixed model-viewer roster. No fighter asset override path was found; direct CPS-II-to-CPS-3 compatibility is unverified.
- No implementation changes or tests have been made.

## Continue from here

1. Use the user's local SSF2T arcade ROM and SF3 ROM to prove one Guile idle/attack animation can be converted into a local package.
2. Implement the package loader/rendering interface and playable Guile integration described in `GUILLE_IMPLEMENTATION.md`.
3. Keep all ROMs and generated character data local, and verify Mac gameplay before expanding to other platforms.

## Workspace note

The writable Git checkout for this task is `/private/tmp/sf3-source`; the current Codex workspace mirror has read-only `.git` metadata. Current docs in `docs/enhanced-edition/` are uncommitted in that checkout.
