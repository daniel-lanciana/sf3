# ROM import requirements

## Source ROM

- Require a user-provided arcade Super Street Fighter II Turbo (SSF2T) ROM as Guile's planned source, if the approach proves technically and policy-compliant.
- Accept a local path selected by the user; never bundle the ROM in the repository.
- Validate the input format and report unsupported or ambiguous variants clearly. Do not silently accept home versions when the requested source is the arcade version.

## Local handling

- Keep the ROM, extracted source data, and conversion intermediates in a local workspace excluded from Git.
- Keep generated outputs local until their licensing and redistribution status has been reviewed.
- Document which source ROM variant and tool version produced each local output.
- The linked overview describes SSF2T's new animation frames for basic and special moves and its Super Combos; assess these as separate data needs instead of assuming they transfer as one asset bundle.

## Open questions

- Which exact arcade SSF2T revision and ROM set are in scope?
- Which Guile animation and move should be the first conversion pilot?
- Which game data formats and output formats can the SF3 engine accept?
- What local directory convention should the importer use?
