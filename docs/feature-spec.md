# Aspen Breeze (GARDEN) — Feature Specification

This is a product-level specification and staged target, not a statement of implemented features. Hardware capabilities and existing Aspen Breeze mappings must be inspected before implementation.

## 1. Architecture principles

Separate these concerns as far as the existing firmware architecture permits:

1. **Organism/generator:** makes musical decisions.
2. **Event representation:** describes musical actions without assuming a single destination.
3. **Scheduler/timing:** places events in time and manages lifecycle.
4. **Environment:** shared tempo, pitch/harmonic context, and global influences.
5. **Sound renderer:** internal synthesis engines.
6. **Destination/router:** internal engine and/or external MIDI destination.
7. **Interaction/UI:** player controls and state feedback.

Avoid unnecessary complexity. The architecture should enable future development without requiring an extensive rewrite of existing Aspen Breeze code.

## 2. Initial organisms

Four initial organisms are planned, informed by the existing Aspen Breeze layers:

| Organism | Initial musical personality | Starting role |
|---|---|---|
| A — Pad | sustained, harmonic, slow breathing and change | atmosphere/texture |
| B — Bells | sparse melody, wandering, echo/repetition | melodic detail |
| C — Bass | low grounding, anchoring, occasional movement | foundation |
| D — Pulse | repetition, skips, mutation, accumulation/decay | rhythmic activity |

The generator identity must not be permanently coupled to its original internal engine. Sound/destination assignment can evolve in later stages.

## 3. Generative parameters

### Activity
Whether an organism is active, quiet, dormant, or suspended. Activity is not equivalent to volume.

### Probability
Contextual likelihood of an action. Potential targets include event occurrence, repeat, pitch choice, timing variation, mutation, density change, rest, behaviour change, or response to another organism.

### Density
How frequently or sparsely an organism acts over time. Density is distinct from loudness and should have global and per-organism forms where feasible.

### Evolution
How frequently an organism's tendencies or state change. Evolution may be slow or fast.

### Motion
The magnitude or extent of change. High evolution with low motion can mean frequent small changes; low evolution with high motion can mean infrequent larger changes.

### Musical context
Shared constraints and context may include root, scale/pitch set, chord/harmony, register limits, and tempo. Organisms should have different pitch tendencies (e.g. chord tones, scale tones, preferred intervals, nearby-note preference, occasional leaps, held tones across harmonic change) rather than identical random selection. Actual features are staged.

### Memory (later stage)
Retained information may support repetition/avoidance, motifs, phrase development, return, timing, density, and other stateful behaviour. Keep memory bounded and resource-conscious.

### Silence and dormancy
Rest is an intentional state. Suspension should have defined semantics: whether pending/current notes finish, whether state is preserved, and how the organism resumes.

## 4. Organism interactions (later stages)

Potential relationship modes include:
- imitate
- respond
- follow
- avoid
- reinforce
- complement
- compete
- synchronize
- share harmonic context
- react to activity, density, or silence

These interactions must be selective and configurable. They must not erase the autonomy of organisms or create uncontrolled event feedback.

## 5. Timing

Timing options may include periodic, slow periodic, irregular, probabilistic, drifting, sparse, and context-influenced behaviour. Not every organism must be grid-locked. Quantization should be optional where supported.

Avoid blocking calls and ensure timing/scheduling is safe for real-time operation.

## 6. Player controls and UI

The FM-1 has limited physical controls and display space. Inspect the actual hardware, firmware control mappings, and display implementation before proposing final mappings. Never invent mappings.

### Initial control priorities
- select organism
- Activity
- Probability
- Density
- Evolution
- Motion
- Freeze/resume

### Global context (as capabilities allow)
- tempo
- root
- scale/pitch set
- chord/harmony
- global density/activity
- global evolution/motion
- master level and effects (preserve existing controls where possible)
- MIDI clock/transport (only if verified and staged)

### State visibility
Show useful, compact feedback such as selected organism, active/dormant/frozen state, recent activity, density, evolution/motion, current shared harmonic context, and destination where available.

Controls should produce immediate musical feedback. Avoid requiring frequent menu navigation.

## 7. Freeze, resume, reset

Define and test semantics before implementation:
- freeze generation, with pending/current notes handled safely
- resume without unintended bursts
- reset one organism independently
- define whether reset returns parameters, state, random sequence, or all of these
- safe global stop
- note-off handling on stop, reset, freeze, destination change, or disconnect

Do not abruptly cut audio unless the design explicitly requires it and it is safe.

## 8. Sound engines and routing

Preserve the existing Aspen Breeze internal synthesis and effects initially. Generative event logic should be separated from sound rendering.

Destinations:
- internal sound engine(s)
- external MIDI instrument(s), initially routed through a computer acting as USB host/router

Later versions may support organism-to-destination assignment and more advanced routing. Do not make Phase 1 depend on a complex routing matrix.

## 9. MIDI

Initial target is USB MIDI output from FM-1 to a computer host/router, then onward to external synths or MIDI interfaces.

- FM-1 remains a USB device; do not implement USB host mode based on this requirement.
- Verify the existing USB stack and device support before implementation.
- Start with basic MIDI note events and necessary note lifecycle management.
- Add channel assignment, clock, transport, richer event types, and routing controls only when planned and verified.
- Ensure all note-offs are handled on stop, freeze/reset, routing changes, and disconnect-related transitions where feasible.
- Internal standalone audio must continue to function when USB is not connected.

## 10. State, presets, and reproducibility

A reproducible random seed/state is desirable for debugging and later user-facing recall. Preset/configuration save and load are later-stage features unless existing Aspen Breeze support makes them low-risk and approved.

### User-defined composer

A user-facing composer builds a piece from non-musical inputs (mood, speed, key, layer toggles,
drone dial/texture, silences) and a seed: `app/gen/userpiece.c` maps a `user_def_t` to a `slot_t` recipe
source, the on-device **Compose** page and the web composer both call it, and the resulting piece is
saved into one of the existing slots. The definition itself is not persisted; the piece replays
deterministically from its seed, and **Silence** is stored as a per-piece parameter (`P_SILENCE`).

## 11. Resource and reliability requirements

Consider MCU CPU, RAM, flash, scheduling, audio latency, event throughput, MIDI throughput, allocation patterns, and long-duration stability.

Prefer bounded data structures and avoid dynamic allocation in real-time paths. Generative calculations must not starve audio rendering.

## 12. Scope boundaries

Phase 1 should not include full memory/phrase systems, complex organism interactions, elaborate routing matrix, extensive preset system, or major UI redesign unless a verified technical requirement makes it necessary and the user approves.
