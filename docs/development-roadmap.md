# GARDEN — Development Roadmap

The roadmap is staged. Each phase requires inspection, a plan, explicit approval before source edits, and reported tests/results. Phase completion does not automatically authorize the next phase.

## Phase 0 — Baseline and architecture discovery

### Goals
- Establish a clean development branch and preserve the upstream reference.
- Build AMB-1 unchanged in the current environment if possible.
- Understand its architecture, engines, generators, event scheduling, controls, USB/MIDI, and packaging.
- Verify what can be tested without hardware.
- Investigate FM-1 older flash revision compatibility without flashing.

### Deliverables
- repository/build baseline report
- architecture map
- verified control mapping
- test/simulation report
- flash/hardware compatibility evidence and unknowns
- proposed Phase 1 architecture and file-level plan

### Acceptance criteria
- Baseline build/test results are recorded accurately, including failures.
- Existing functionality and control mappings are documented from source, not guessed.
- Risks and unknowns are clearly identified.
- No source modifications or hardware flashing occur in this initial discovery task.

## Phase 1 — Foundational organisms

### Goals
- Four independent organism processes.
- Initial Activity, Probability, Density, Evolution, and Motion controls where verified hardware/UI capacity allows.
- Shared musical context with basic tempo and pitch/harmonic constraints.
- Event generation separated from rendering.
- Internal sound destinations using existing engines.
- Basic USB MIDI output if verified feasible.
- Freeze/resume, individual reset, safe note lifecycle.
- Compact visibility of organism selection and state.

### Staging
1. Propose and approve event/organism abstraction.
2. Implement isolated generative logic and deterministic tests.
3. Connect one organism to an existing internal renderer.
4. Validate lifecycle, timing, and resource use.
5. Extend to remaining organisms.
6. Add basic USB MIDI output only after USB/device architecture is understood.
7. Add controls/state visibility in small increments.
8. Build and test; review for regressions.

### Acceptance criteria
- Four generators can operate independently and maintain separate state.
- Event-generation logic is not hardwired to a specific renderer.
- Internal audio remains functional and standalone.
- Controls behave according to documented semantics.
- Freeze/resume/reset/stop do not create stuck notes or unintended event bursts.
- Fixed-seed tests are reproducible where the implementation supports them.
- Build/tests and resource observations are reported.
- No flash/hardware install is performed.

## Phase 2 — Behaviour and memory

Possible features:
- behaviour profiles/tendencies
- memory and repetition/avoidance
- motif and phrase development
- pitch/time wandering
- density/register evolution
- mutation and controlled unpredictability
- reproducible seeds/state

Acceptance criteria will be written and approved before work begins.

## Phase 3 — Ecosystem interactions and performance features

Possible features:
- selective organism-to-organism imitation, response, avoidance, complement, reinforcement, and synchronization
- harmonic/density/activity interaction
- more advanced destination assignment/routing
- saved configurations/presets
- performance modes and expanded MIDI/clock/transport
- richer but still usable UI feedback

Acceptance criteria will be written and approved before work begins.

## Working loop for every stage

1. Inspect current state.
2. Write a narrow plan and acceptance criteria.
3. Identify affected files and risks.
4. Wait for approval.
5. Implement a small change.
6. Build and test.
7. Review changes and report.
8. Propose one next step; do not proceed automatically.
