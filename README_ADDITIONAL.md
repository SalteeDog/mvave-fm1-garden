# GARDEN — AMB-1 Firmware Project

GARDEN is a provisional name for an experimental generative ambient instrument developed from the AMB-1 firmware for the MVAVE FM-1.

Its musical focus is autonomous, evolving musical organisms: coherent repetition, slow transformation, intentional silence, and controlled unpredictability. The instrument should remain playable and understandable without becoming a conventional step sequencer or an unconstrained random-note generator.

## Documentation

- [Instrument concept](docs/instrument-concept.md) — identity, philosophy, and experience
- [Feature specification](docs/feature-spec.md) — organisms, generative rules, controls, sound, and MIDI
- [Development roadmap](docs/development-roadmap.md) — staged development and acceptance criteria
- [Hardware constraints](docs/hardware-constraints.md) — known platform assumptions and safety requirements
- [CODEX instructions](CODEX.md) — project-wide coding and collaboration rules

## Core principles

1. Build on AMB-1; do not rewrite it from scratch.
2. Keep the FM-1 capable of standalone internal audio operation.
3. Add USB MIDI output for external instruments, with a computer acting as USB host/router.
4. Separate generative event logic from sound rendering and destination routing.
5. Work incrementally; inspect and report before editing.
6. Do not flash hardware during initial development.
7. Confirm compatibility with the user's older FM-1 flash revision before preparing or installing firmware.

## Status

The project specification is a design document. It does not imply that any firmware features have been implemented or verified.
