# Aspen Breeze (GARDEN) — Development Roadmap

The roadmap is staged. Each phase requires inspection, a plan, explicit approval before source edits, and reported tests/results. Phase completion does not automatically authorize the next phase.

## Phase 0 — Baseline and architecture discovery

### Goals
- Establish a clean development branch and preserve the upstream reference.
- Build Aspen Breeze unchanged in the current environment if possible.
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

## Phase 4 — User-defined piece library (proposed, deferred)

Possible feature:
- Let players create, name, duplicate, reorder and delete additional pieces beyond the eight factory
  recipes, while keeping the factory pieces available.

Constraints and design questions to settle before implementation:
- The project store object is fixed at 8,192 B; the current format-10 slot is about 194 B, so the
  practical ceiling is roughly 40 pieces. A project-format bump is required, and formats 3-10 must
  freeze their eight-slot layouts while new empty slots are appended.
- The UI needs a Piece Manager or an extended PRESETS gesture for create/duplicate/rename/delete/reorder;
  naming and destructive actions need confirmation and screen-reader speech.
- Decide whether user pieces are copies of factory recipes or blank starts, how reset-to-recipe works,
  and how the eight factory slots are protected.
- Project validation must reject corrupt slot counts and names; migration must never lose a saved
  piece.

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

## Implementation status (2026-12)

Release 1 and release 2 of the controls/routing/clock plan are implemented on `generative-instrument`:

- **Project format 12** saves each piece's five organism controls, Event Send, destination mask, USB channel,
  clock division, transport mode, 32-bit seed, stereo spread/wander, bell character, drone and Event Tones
  settings, and the 4 x 4 interaction matrix. Formats 3-11 migrate; the old parameters and pools are kept,
  and a format-11 piece gains Event Send at its default of 100.
- **Routing** is a destination mask: the legacy layer (`DEST_LEGACY`), the additive event engine
  (`DEST_EVENT`) and USB (`DEST_USB`). `DEST_INTERNAL` remains an alias for legacy + event. USB channels
  are 1-16 and saved per organism.
- **Event engine**: a 12-voice additive sine bank fed by the routed events, with its own level
  (`P_EVENT`, default 50). The legacy pad/bells/bass/pulse render paths are unchanged and fade out when
  their `DEST_LEGACY` bit is cleared; generation continues so the event engine and USB still receive.
- **UI**: Layer Engine keeps Activity/Probability/Density/Motion; Layer Engine 2 adds Ev Send, Evolution, Route and
  Seed; the Matrix page edits the selected listener's four source relationships (mode/strength/timing);
  the Clock page sets each organism's event-engine division and transport.
- **Interactions**: all seven modes are present. Imitate/complement/avoid/reinforce/compete act at control
  rate through the interaction weights; synchronize/respond schedule listener replies on the event bus.
- **Event Tones**: the shared event layer has Level, Timbre, Shape and Tone; defaults preserve the
  original sine voice. A dedicated Event Tones page edits it, while each organism's **Ev Send** sets
  its contribution without affecting generation or Matrix relationships.
- **Bells and drone**: the bells have five saved instruments (Bell, Glass, Wood, Pluck, Vibes), the factory
  pieces each choose one, and a SEL second bank gives Strike, Air and Body; a piece-level Drone page adds an optional evolving low bed
  that follows the chord, feeds the echo and reverb, and has a SEL second bank with a Surf/Wind/Birds noise
  texture, saved as `P_DRSOUND`.
- **Seeds**: a per-organism seed is saved with the piece; changing it resets that organism's RNG, note
  memory and tendency. Zero means the shared stream.
- **Stereo space**: every organism has a saved Spread and Wander. Spread sets how wide its base place is;
  Wander sets how far its own seeded, slow walk crosses the field, and Evolution sets how quickly the
  destination changes. The walk uses a separate RNG, so panning never changes a piece's notes. Pads, bells,
  bass, pulse and the event-engine voices all move; Layer Engine 2's Space bank edits the selected organism's
  Spread, Wander, USB channel and event-clock division.
- **Pieces**: eight factory recipes are saved in the project. Additional user-defined pieces are
  deferred to Phase 4; the flash store has room for roughly 40 format-12 slots.
- **Controls pass**: SELECT wraps at both ends, so every page is one turn away; SEL jumps to Layer Engine from the
  sound pages other than Drone; SEL + SELECT opens a page menu for any page; SEL switches Layer Engine 2's
  Organism/Space banks (Space carries Spread, Wander, USB channel and event-clock division) and the
  Drone's two banks; the Matrix grid shows the field
  being edited; the Route knob steps a musical order so a turn away from "everything" never lands on
  "off"; and the pan movement field is called Wander so it does not collide with the Landscape's chord Drift.

**Compatibility note:** the new defaults add the event engine to the pad and bells and stereo movement,
and change the out-of-box sound. Projects from formats 3-9 keep their parameters and pools, but gain the new
routing, clock, seed, interaction and drone-sound defaults, so they may sound different after migration.
Per-organism clock division and transport apply only to the event engine; the legacy layers keep the global
transport.

## Sonic variety (0.9.11)

- **Master filter**: a resonant low-pass across the final mix (the Filter page: Cutoff, Resonance, Sweep,
  Depth), off at its defaults so the sound passes untouched.
- **Pad Width**: the Pad page's SEL Voice bank spreads the four voices' detune from a single narrow voice
  to a wide unison, for Rhodes and Voices alike.
- **Chord colour and register**: the Chord page's **Harmony** leans the fourth voice toward the 7th, the 9th
  or the 11th, and **Voicing** moves the pad up to ±12 semitones about its usual place.
- **Project format 13**: formats 3–12 migrate, the new parameters at their defaults, so a saved piece sounds
  as it did.

## Follow-ups

- **Remove the redundant Clock transport mode.** `Global` (`TR_FOLLOW`) and `Playing` (`TR_PLAYING`)
  both reduce to the single `en_playing` gate in `ev_note()` (`app/dsp/amb.c:578-585`); only `Always`
  is distinct, so one of the two is redundant. Collapse the enum to two modes, choose the clearer label,
  map the removed saved value to the survivor during project migration, and update validation, the
  Clock UI/help/screen-reader words, `docs/MANUAL.md`, and the transport tests
  (`tests/host/amb_test.c:425-436`).
