# Guile character pipeline

Planning notes for a playable Guile addition, using user-provided arcade SSF2T material and a local-only output package. See [GUILLE_IMPLEMENTATION.md](GUILLE_IMPLEMENTATION.md) for milestones and acceptance criteria.

1. Select and validate the user's local arcade SSF2T ROM and local SF3 ROM.
2. Extract only the data needed for Guile into a local workspace.
3. Convert visual and animation data to the local character package; implement gameplay behavior in original project C++.
4. Validate package structure and render a small idle/attack pilot.
5. Integrate Guile into character select and gameplay, then test on macOS and expand cross-platform.

The user specifically wants Guile as an additional playable character. The [linked overview](https://en.wikipedia.org/wiki/Super_Street_Fighter_II_Turbo) describes SSF2T's new animation frames for basic and special moves and the introduction of Super Combos. Do not assume CPS-3 can use CPS-II assets or move data directly.
