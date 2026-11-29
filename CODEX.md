# CODEX Project Instructions — GARDEN / AMB-1

## Mission

Develop GARDEN, a generative ambient instrument firmware derived from AMB-1 for MVAVE FM-1 hardware. Work in small, reviewable increments and preserve working AMB-1 functionality.

## Before changing code

For the initial task, **do not edit source files**.

1. Inspect the repository, branches, status, build scripts, and project documentation.
2. Identify the current firmware architecture:
   - musical event generation
   - scheduling and timing
   - audio synthesis/rendering
   - coupling between generators and sound engines
   - UI, display, buttons, and encoder mappings
   - MIDI support and USB device/host roles
   - test infrastructure, emulator/simulation options
   - flash and firmware packaging assumptions
3. Verify what can be built and tested in the current environment. Do not claim a test or build succeeded unless you actually ran it and observed the result.
4. Produce a concise architecture report, proposed architecture, Phase 1 plan, files likely to change, risks, resource implications, and test/acceptance criteria.
5. Wait for the user's approval before editing source.

## Development principles

- Extend AMB-1 instead of replacing it wholesale.
- Preserve existing audio engines and functionality unless a change is justified, documented, and approved.
- Follow existing project style and conventions; avoid introducing frameworks or dependencies without a clear need.
- Keep generative logic, event scheduling, sound rendering, and destination routing separable.
- Prefer deterministic tests with fixed random seeds.
- Avoid blocking work in real-time audio/event paths.
- Avoid unnecessary heap allocations in audio and timing-critical paths.
- Consider CPU, RAM, flash, audio latency, event throughput, memory fragmentation, and long-run stability.
- Keep changes small, staged, and reviewable. Report files changed and why.
- Do not use destructive Git operations or overwrite user work without explicit approval.
- Keep a clear upstream reference and use a dedicated development branch.

## Product design

The product is an autonomous generative ambient instrument, not a conventional step sequencer and not a generic random-note generator.

Terms:
- **Organism:** an autonomous musical process
- **Event:** an abstract musical action produced by a generator
- **Environment:** shared musical context such as tempo, root, scale/harmony, density, and energy
- **Behaviour:** tendencies/rules shaping an organism's decisions
- **Memory:** retained state influencing future events
- **Influence:** an optional interaction between organisms
- **Destination:** an internal sound engine or external MIDI receiver
- **Routing:** mapping an organism to one or more destinations

## Phase 0 / first task

First, inspect and report. Do not implement.

Report these sections:
1. Repository and build baseline
2. Architecture map
3. Existing controls and mappings (verified from source; do not invent mappings)
4. Event/generator and scheduler architecture
5. Audio engine/layer architecture
6. MIDI/USB capabilities and device role
7. Tests and available simulation
8. Hardware/flash compatibility evidence and unknowns
9. Proposed Phase 1 architecture
10. Implementation stages, candidate files, risks/resources
11. Test plan and acceptance criteria
12. Questions that genuinely block safe implementation

## Phase 1 scope

Only after explicit approval, implement the smallest foundational set:

- Four independent organisms based on the existing AMB-1 musical layers, while keeping generator identity decoupled from sound source/destination.
- Initial per-organism Activity, Probability, Density, Evolution, and Motion controls, subject to verified physical control/UI capabilities.
- Shared musical context: tempo and pitch/harmonic constraints, using capabilities that can be implemented and surfaced safely.
- Event-generation abstraction decoupled from sound rendering.
- Internal routing to existing sound engines.
- Basic USB MIDI output, if the existing USB architecture and hardware support can be verified; FM-1 remains a USB device, not a USB host.
- Freeze/resume, individual reset, and safe event/note lifecycle.
- Basic visibility of selected organism and state/activity.

Do not silently expand scope into advanced memory, organism-to-organism interactions, elaborate routing, preset systems, or Phase 2/3 features.

## Safety and compatibility

- The user's FM-1 units have an older flash-chip revision. Treat this as a mandatory compatibility constraint.
- Do not modify flash identification/configuration, bootloader, firmware package format, updater, or flashing process without explicit approval and a documented reason.
- No hardware flashing in initial development.
- Preserve existing SDK/toolchain and upstream references. Do not replace SDKs in place.
- Verify hardware and firmware compatibility before preparing any installable firmware package.
- Clearly separate known facts from assumptions and unverified findings.

## Acceptance criteria

For every stage, state concrete acceptance criteria before implementation. At completion, report:
- files changed
- summary of implementation
- build/tests actually run and their outcomes
- known limitations and remaining risks
- next proposed step

Never claim completion, compatibility, or test success without evidence.
