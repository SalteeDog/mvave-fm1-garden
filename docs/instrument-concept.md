# Aspen Breeze (GARDEN) — Instrument Concept

## Overview

Aspen Breeze, developed under the working name GARDEN, is an experimental generative ambient instrument developed from AMB-1 (created by Charles Vestal) for the MVAVE FM-1. It is conceived as a small ecosystem of autonomous musical processes that the player cultivates, influences, observes, pauses, and allows to evolve.

Rather than programming a fixed sequence, the player shapes behaviours and musical conditions. The instrument creates activity through probability, context, memory, movement, repetition, and intentional silence.

The result should feel organic but musically coherent: repetition is welcome, variation is gradual when desired, and surprise is shaped rather than arbitrary.

## Identity and experience

Aspen Breeze should not feel like:
- a conventional step sequencer with probability added
- a random-note generator
- a preset demo that plays itself without meaningful interaction
- a complex programming environment that demands constant parameter editing

It should feel like a musical environment whose behaviour can be shaped with a few meaningful controls.

The player may:
- establish a musical environment
- activate or quiet individual organisms
- influence their activity and tendencies
- freeze a process, let it rest, or restart it
- observe how their behaviours interact
- allow the system to evolve without constant intervention

## Musical principles

- **Autonomy:** organisms have their own processes and tendencies.
- **Coherence:** pitch, timing, and event choices are constrained by musical context and behaviour.
- **Organic repetition:** repetition, recurring patterns, and familiar material are valuable.
- **Evolution:** behaviour may change gradually over time.
- **Motion:** change can be small and local or occasionally larger.
- **Silence:** rests and dormancy are deliberate musical states.
- **Interaction:** organisms may influence each other, but should retain distinct identities.
- **Control:** player interventions should be immediate, understandable, and musically useful.
- **Continuity:** freeze, resume, reset, and routing changes should avoid unintended abruptness or stuck notes.

## Musical model

### Organisms

An organism is an autonomous musical process with its own activity, probability, density, evolution, motion, and (in later stages) memory and influence.

The initial four organisms draw their musical personalities from Aspen Breeze's existing layers. These are starting identities, not permanent sound-source assignments.

### Environment

The environment is shared context that can include:
- tempo
- root note
- scale or pitch set
- chord/harmonic context
- global density or energy
- global motion/evolution influence

### Event

An event is a generated musical action. The abstraction should not be restricted to MIDI note-on/note-off alone. It may include pitch, timing, duration, velocity, repetition, modulation, or other actions supported by the implementation.

### Behaviour and probability

Behaviour describes an organism's tendencies. Probability is contextual: it may govern whether an event occurs, repeats, mutates, moves in pitch or timing, changes density, rests, or reacts to another organism.

## Initial organisms

These descriptions are conceptual starting points. Inspect Aspen Breeze's actual engines and controls before mapping implementation.

- **A — Pad:** sustained and harmonic; breathes, slowly changes, overlaps, and rests.
- **B — Bells:** sparse melodic activity; wanders, echoes, repeats, avoids, and remembers.
- **C — Bass:** low-register grounding; anchors, releases, and occasionally moves.
- **D — Pulse:** rhythmic repetition; skips, mutates, accumulates, or decays.

## Sound and performance

The instrument must work standalone with its internal audio. USB MIDI output is an additional destination for external instruments. Initially, the computer acts as the USB host and MIDI router; FM-1 itself is not assumed to host USB peripherals.

Internal audio remains a core use case. MIDI and internal sound should be architecturally separable from the organism's generation logic.

## Player relationship

The player is not expected to compose every note. Instead, the player establishes conditions, shapes tendencies, and decides when to intervene. The instrument's musical interest should come from the balance of stable identity and changing behaviour.
