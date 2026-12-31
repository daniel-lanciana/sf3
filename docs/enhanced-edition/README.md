# SF3 enhanced edition

Goal: make a playable enhanced SF3 with Guile added, targeting macOS first and keeping the implementation platform agnostic where practical. The repository is an unofficial native port of the CPS-3 Street Fighter III games, with its own code, roadmap, and contribution requirements. The project docs at the repository root remain authoritative for implementation and contribution rules.

## Direction from the chat

- Use GitHub as the project record and keep progress notes versioned.
- Use Guile's arcade Super Street Fighter II Turbo (SSF2T) material as the source for his look, moves, and Super Combos. Improve and adapt the animation so it feels at home beside SF3 characters. The user-provided ROM and any extracted or generated character pack stay local.

`sf3comp`'s [contribution rules](../../CONTRIBUTING.md) prohibit committing ROM data and anything generated from a game, including translated code. The goal therefore needs an original runtime/import implementation in the repository and a local-only Guile data pack generated from the user's ROM. The game and runtime must be tested with the user's local data.

The linked [SSF2T overview](https://en.wikipedia.org/wiki/Super_Street_Fighter_II_Turbo) describes the arcade game as introducing Super Combos and adding animation frames to characters' basic and special moves. That supports the user's stated source preference; it does not establish that the CPS-3 project can directly use those assets or move data.

## Current state

- Source and runtime paths are mapped at an initial level; see [GUILLE_IMPLEMENTATION.md](GUILLE_IMPLEMENTATION.md).
- The workspace contains no SSF2T or SF3 ROM set, so asset extraction and playable runtime validation have not started.
- No character implementation exists yet.
