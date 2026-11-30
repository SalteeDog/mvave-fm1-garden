# Coding Assistant Brief: Birds-Themed UI for AMB1-Based FM1 Firmware

## Objective

Redesign the on-device graphical theme of the AMB1-based firmware for
the M-VAVE FM1, adopting an **organic birds-in-flight visual identity**
while preserving the existing interface's information, controls,
behaviour, and operational reliability.

This is a visual/UI redesign, not a request to redesign the synthesis
engine. Do not change sound-generation algorithms, MIDI behaviour,
preset handling, parameter mappings, or control semantics unless a
change is strictly required for the display and is explicitly approved.

## Visual reference

Use the **birds-in-flight graphic shown earlier in this conversation**
as the primary stylistic reference: a flock of small, simple birds
moving across a pale, open sky, with a restrained, nature-inspired
palette.

The intended look is: - Minimal, calm, spacious and quietly
expressive. - Small stylised bird silhouettes or simple V-shaped bird
marks rather than detailed, realistic illustrations. - A flock that
feels like a coherent living system, not a collection of decorative
icons. - Muted sage, olive and soft green tones against a warm cream or
pale yellow background. - Dark, subdued text for legibility. - Fine,
restrained details; avoid visual clutter, gradients that reduce
contrast, glossy effects, heavy outlines, photorealism, cartoon
characters or a playful children's-app aesthetic.

Treat the bird reference as inspiration for the visual language, not as
an instruction to reproduce a particular image pixel-for-pixel. The
interface must be rendered efficiently by the FM1 hardware.

## Existing interface and information to preserve

The current AMB1 screen uses a compact layout with: - Preset name (for
example, `Garden`). - Scale/key or mode (for example, `D Dorian`). - A
top-right numeric status/level indicator. - A central generative
visualisation. - The currently active chord (for example, `Dm7`). - Four
bottom parameters: `TEMPO`, `EVOLVE`, `MOTION` and `DRIFT`, each with
its current value and a compact visual indicator.

Preserve all information currently visible in the existing firmware
screen. Inspect the source code to establish the exact fields, labels,
units, update rules and control bindings; do not assume the examples
above are the only possible values.

Keep the existing parameter controls and their meaning intact. Do not
remove, rename or repurpose information merely to make the new theme
easier to implement.

## Proposed screen composition

Retain the existing information hierarchy and broadly the same screen
regions:

1.  **Header**
    -   Preset name at the upper left, with clear visual emphasis.
    -   Key/scale/mode nearby, subordinate to the preset name.
    -   Existing numeric status/level indicator at the upper right.
    -   Keep these elements compact and readable.
2.  **Main flock visualisation**
    -   Make this the visual focus of the screen.
    -   Display a small flock of birds in the central area.
    -   The flock should have a natural, loose formation, with variation
        in bird size, orientation and spacing kept subtle.
    -   Leave enough negative space for the chord label and avoid
        collisions with the header or bottom controls.
    -   The current chord should remain clearly readable, positioned
        near the centre of the visualisation. The flock may flow around
        it, but must not obscure it.
3.  **Bottom parameter strip**
    -   Preserve the four parameter names and their current values:
        `TEMPO`, `EVOLVE`, `MOTION` and `DRIFT`.
    -   Retain the existing compact visual indicators where practical,
        reinterpreting their appearance to fit the bird theme if
        appropriate.
    -   Use consistent alignment, spacing and typography.
    -   Ensure values remain legible at the device's native display
        size.

## Meaningful animation and parameter relationships

Where the existing firmware exposes suitable state, make the flock
subtly reflect the generative system's behaviour. The animation should
communicate musical activity rather than simply run as an unrelated
screensaver.

Suggested visual mappings (adapt to the actual data available; do not
invent new synthesis behaviour):

-   **Tempo:** May influence the rate of periodic flock movement or the
    cadence of small positional changes. Avoid literal, fast
    wing-flapping.
-   **Evolve:** May influence gradual changes in flock formation,
    spacing or direction over time.
-   **Motion:** May influence the overall amount or amplitude of flock
    movement.
-   **Drift:** May influence slow individual-bird wandering relative to
    the flock.
-   **Chord:** Keep the chord name visible. If useful, the flock can
    subtly regroup or change formation when the chord changes, but do
    not imply a musical relationship that the engine does not actually
    provide.
-   **Preset:** Different presets may initialise different flock
    arrangements only if this can be done without changing preset
    semantics or adding fragile special cases.

These are visual metaphors, not requirements to alter the underlying
parameter calculations. Map existing parameter values to visual
properties only where the mapping is clear and stable.

### Animation character

-   Slow, smooth and restrained.
-   Avoid abrupt jumps, frantic motion, excessive bird movement or
    distracting continuous animation.
-   Prefer deterministic, low-cost animation based on the firmware's
    existing update loop or timing facilities.
-   Avoid allocating memory repeatedly in the animation loop.
-   Avoid expensive trigonometry, large particle systems or other work
    that could affect audio performance.
-   If the display is updated in partial regions, preserve that strategy
    where possible and avoid unnecessary full-screen redraws.
-   If animation must be reduced or disabled to protect performance,
    prioritise a clean static flock over dropped audio, UI lag or
    unstable behaviour.

## Hardware and implementation constraints

Before making changes, inspect the repository and identify: - The actual
display resolution, colour depth and supported drawing primitives. - The
graphics/display library and the existing rendering architecture. -
Available fonts, bitmap formats and asset-loading mechanisms. - The main
UI update/render loop and any existing animation timing. - Memory, flash
and CPU constraints relevant to the FM1. - Existing conventions for
screen coordinates, clipping, invalidation and redraws.

Do not assume desktop-class graphics capabilities. Implement the design
using primitives and assets supported by the existing firmware
environment.

Prefer simple filled silhouettes, compact bitmap assets or other
low-cost representations. If the device supports only a limited palette,
choose colours that remain distinct within that palette. Check text and
graphic contrast on the actual display.

Do not introduce a new graphics dependency unless there is a compelling
technical reason and its compatibility with the firmware toolchain has
been established.

## Colour and typography direction

Suggested palette, subject to the actual display capabilities:

-   Background: warm ivory / pale cream.
-   Primary birds: muted olive or deep sage.
-   Secondary birds: lighter sage or subdued grey-green.
-   Accent: a restrained yellow-green for selected or active states.
-   Text: dark olive-grey or charcoal with sufficient contrast.
-   Dividers and inactive indicators: pale, low-contrast green-grey.

Use the existing font system if possible. Keep the preset name and chord
visually prominent, while parameter labels and secondary status
information remain smaller but readable. Do not sacrifice legibility for
stylistic fidelity.

## Functional requirements

-   All existing information must remain present and update correctly.
-   Existing buttons, encoders, navigation, parameter editing and preset
    selection must behave exactly as before.
-   The display must correctly handle long preset names, changing chord
    labels and boundary values.
-   No text or graphics may be clipped outside the usable display area.
-   The screen must remain understandable when animation is disabled or
    paused.
-   The UI must not interfere with audio generation, MIDI processing or
    timing.
-   No placeholder values or fabricated status information.
-   The implementation must compile using the project's established
    build process.

## Suggested implementation approach

1.  **Inspect first.** Map the current screen fields to their source
    variables and identify the existing render/update functions.
2.  **Document constraints.** Record the native display dimensions,
    palette limitations, available primitives and relevant performance
    constraints.
3.  **Separate presentation from behaviour.** Keep existing data sources
    and control handling intact. Make the redesign in the rendering
    layer wherever practical.
4.  **Build a static layout first.** Implement the header, flock, chord
    label and parameter strip without animation.
5.  **Add the flock.** Use a small number of simple bird silhouettes.
    Vary orientation and position enough to suggest a flock without
    making the screen busy.
6.  **Add restrained motion.** Use existing parameter values and timing
    facilities for subtle visual changes. Keep animation bounded and
    inexpensive.
7.  **Validate.** Build the firmware and test the screen at its actual
    resolution, including changing presets, chords and parameter values.
8.  **Report.** Summarise files changed, the visual mappings
    implemented, any assumptions, build/test results and any remaining
    limitations.

## Acceptance criteria

The work is complete when:

-   The FM1 screen has a coherent birds-in-flight visual identity
    inspired by the referenced graphic.
-   The original information hierarchy and all existing screen
    information are retained.
-   The chord and all parameter values are immediately readable.
-   The flock animation is subtle, smooth and related to available
    generative parameters.
-   Existing synthesis, MIDI, preset and control behaviour is unchanged.
-   The implementation respects the FM1's actual hardware and firmware
    constraints.
-   The project builds successfully, with any untested hardware
    behaviour clearly identified.

## Important instruction

Do not start by rewriting the UI architecture or changing the synthesis
engine. First inspect the existing implementation, then make the
smallest maintainable set of changes needed to deliver the birds-themed
screen. If a proposed visual mapping cannot be supported by data already
available in the firmware, keep that aspect decorative and do not invent
new behaviour.
