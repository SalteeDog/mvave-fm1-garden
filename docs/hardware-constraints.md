# Aspen Breeze (GARDEN) — Hardware and Development Constraints

## Target

- Hardware: MVAVE FM-1
- Firmware foundation: Aspen Breeze
- MCU/toolchain/SDK details: verify from repository and build configuration rather than relying solely on prior notes.
- The user's FM-1 units have an older flash-chip revision. This is a mandatory compatibility consideration.

## Development environment notes

Previously observed environment details (reconfirm before relying on them):
- WSL Ubuntu on Windows, x86_64
- home directory: `/home/kieran`
- JieLi compiler located under `~/.jieli/toolchain`, reported as clang 4.0.1
- existing SDK checkout at `~/fw-AC79_AIoT_SDK`, branch `release/AC79NN_SDK_V1.0.3`
- AMB-1 project previously located at `~/FM-1/sloop-fm1`

These are notes from an earlier environment inspection, not a guarantee of current paths or state.

## Flash revision safety

- Do not assume firmware built against a different SDK/flash configuration is compatible.
- Do not change flash identification, configuration, bootloader, firmware packaging, updater, or install procedure without explicit user approval and documented rationale.
- Do not flash during Phase 0 or initial development.
- Preserve the original SDK/toolchain and references; side-by-side installations are preferable to replacing existing installations.
- Before any future hardware install, gather compatibility evidence for the older flash revision, review package contents and process, and obtain explicit approval.
- Never describe firmware as safe/compatible without evidence.

## Standalone and USB assumptions

- Internal audio must remain usable standalone, without a computer.
- USB MIDI output is intended to connect FM-1 to a computer acting as USB host/router.
- Do not assume FM-1 can host USB peripherals or synths directly.
- Verify existing USB device functionality, stack, descriptors, and supported interfaces before implementing MIDI.
- External MIDI must not be a prerequisite for internal audio operation.

## Real-time/resource constraints

Review all changes for:
- CPU headroom and audio processing deadlines
- RAM and bounded state
- flash use and configuration storage
- event scheduling and timing resolution
- MIDI event throughput
- latency
- memory fragmentation
- long-duration stability
- safe lifecycle handling for notes/events

Avoid blocking operations and unnecessary dynamic allocation in audio/timing-critical paths. Use bounded queues/data structures where practical and consistent with the project.

## Control/UI constraints

The physical controls and display are limited. Inspect hardware and source mappings first. Design controls around clear musical priorities, compact feedback, and immediate interaction. Do not invent button/encoder mappings or commit to a UI scheme before verified inspection.

## Validation

Prefer build/tests and simulations that do not require hardware. Clearly distinguish:
- static/source inspection
- build results
- unit/integration tests
- simulator/emulator results
- physical-hardware tests

Do not claim physical validation if none was performed.
