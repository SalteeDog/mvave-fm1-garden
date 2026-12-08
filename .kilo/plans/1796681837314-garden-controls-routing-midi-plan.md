# GARDEN: Controls, Interactions, Routing, Clock, Event Engine and Seeds

Implementation plan for the six remaining GARDEN capabilities. All major design decisions below are resolved; the defaults marked "default" are proposed for review but do not block implementation.

## Goal

Deliver, in two releases:

1. Five fully exposed per-organism controls: Activity, Probability, Density, Evolution, Motion.
2. Configurable organism-to-organism interactions: all seven named modes.
3. An advanced per-organism routing matrix.
4. Per-organism MIDI clock division and transport gating.
5. An additive event-driven internal engine.
6. Per-organism user seed control.

Do not rewrite AMB-1's pad/bells/bass/pulse engines. Preserve existing controls, projects, standalone audio and real-time behaviour.

## Decisions

1. **Additive event engine.** Keep the four legacy layers untouched; add a new polyphonic event voice engine as the internal event destination.
2. **Routing matrix.** Each organism has a destination mask with fan-out to its own legacy layer, the new event engine and USB. USB channel is configurable 1-16. No cross-routing into other legacy layers. No per-destination levels initially.
3. **Interactions are named modes per organism pair**, stored as a 4 x 4 matrix.
4. **All seven modes are in scope**: none, imitate, complement, avoid, reinforce, compete, synchronize, respond. Synchronize and respond are event-level and require the event bus.
5. **Interaction parameters**: mode + strength (0-100) for every pair; synchronize and respond also have a timing/division value. Other modes ignore timing.
6. **UI**: Live II + Matrix page. Live A keeps Activity/Probability/Density/Motion. Live B adds Evolution, Event level, Route and Seed. The Matrix page edits the selected organism's four source relationships; `B_SEL` toggles mode/strength/timing. Release 2 adds a Clock page.
7. **Seeds**: per-organism 32-bit seed, randomize/clear on Live B, exact seed saved and recalled with the piece. A seed change resets the organism's RNG, memory and tendency state.
8. **MIDI clock/transport**: per-organism clock division and transport gating, in addition to the existing global clock source/out and start/stop/continue.
9. **Clock scope**: per-organism clocking applies to the new event engine and the organisms routed to it. Legacy pad/bells/bass/pulse keep global timing.
10. **Two releases.** Release 1: format 7, event bus/engine, routing, five controls, seeds, Live II. Release 2: all seven interactions/Matrix page and per-organism clock/Clock page.
11. **Defaults**: new-feature defaults. Existing projects load with their parameters and pools, but new fields receive the new defaults and the sound may change.
12. **Default routing**: Pad and Bells route to legacy + event engine + USB; Bass and Pulse route to legacy + USB. Event-engine level defaults to 50. USB channels default to 1/2/3/10. Interactions default to the current relationships (pad reinforced by bass, bells imitate pad, bass avoids bells, pulse competes with pad); all other pairs none. Seeds default unseeded. Per-organism clock defaults to 1x, follow global.

## Verified baseline

- `app/gen/org.h`: four organism identities, `org_param_t` (activity, probability, density, evolution, motion, dest), per-organism seeds, unused `gen_event_t`.
- `app/gen/route.h` / `route.c`: `DEST_INTERNAL | DEST_USB`, fixed `gen_usb_channel[N_ORG] = {0,1,2,9}`, held-note lifecycle, delivery hooks.
- `app/dsp/amb.c`: `gen_internal_note_hook` is a no-op; the legacy engines generate and render directly. The influence matrix is fixed; `en_infl()` / `en_infl_sig()` are exposed but unused by the UI.
- `app/ui.c`: Live page exposes Activity/Probability/Density/Motion; Evolution has no control. `B_SEL` is unused. Pages are eight; four knobs; 240 x 240 RGB565.
- Seeds are stored but have no UI. `gen_org_seed_set()` exists; `en_reseed()` / `C_RESED` reseeds only the shared engine RNG; memory/tendency are not reset on seed change.
- MIDI clock/transport already exists: `en_clock()`, `en_ext`, `clock_pulse()`, `play_start()` / `play_stop()`. MIDI out is USB-only and gated by `P_MIDI`; MIDI in is USB + TRS.
- Project format is 6; formats 3/4/5 migrate.
- Current build: image 200,680 B of 581,116 B; `.data+.bss` 45,884 B of 98,304 B; pool 332,208 B of 344,064 B with an 8,192 B required spare (~3,664 B discretionary pool headroom). Audio render runs in the ISR; no allocation.

## Data model (project format 7)

Extend `org_param_t` and the saved project:

- `activity`, `probability`, `density`, `evolution`, `motion`: unchanged, 0-100.
- `dest`: `uint8_t` mask: `DEST_LEGACY`, `DEST_EVENT`, `DEST_USB`. `DEST_INTERNAL` may remain as a compatibility alias for `DEST_LEGACY | DEST_EVENT`.
- `usb_ch`: 0-15 (displayed 1-16).
- `clock_div`: enum, for example 1x, 1/2, 1/4, 1/8.
- `transport_mode`: follow global, always run, run only while playing.
- Interaction matrix per piece: `mode[N_ORG][N_ORG]` (8-bit enum), `strength[N_ORG][N_ORG]` (0-100), `timing[N_ORG][N_ORG]` (division enum; ignored by non-event modes).
- `seed[N_ORG]`: 32-bit, 0 = unseeded/shared stream.
- Global event-engine level: new `P_EVENT` parameter, 0-100, default 50.

Persistence and migration:

- `project_t` format 7 stores all of the above per piece.
- Load formats 3-6; retain existing parameters/pools; fill new fields with the new defaults.
- Validate: ranges, mode enum, destination mask, USB channel, clock division, transport mode, interaction matrix.
- `project.c` gains `from_v6` and a v6 compatibility struct; `app/host.c` gains a `storev6` test command.
- Keep the store within its existing flash budget.

## Event bus and additive event engine

- `gen_event_t` becomes the real event type: kind, organism, pitch, velocity, duration, destination mask, and a due time or delay.
- Event bus: bounded ring queue in `.bss` (suggest 64 events), audio-thread-only; UI writes go through the existing engine command queue. No allocation, no unbounded work.
- Peer history: per organism, the last 8 events with timestamp, pitch, velocity and kind, used by synchronize/respond and by the control-rate interaction modes.
- New engine: 8-12 simple polyphonic voices (sine/triangle + envelope, optional low-pass), mixed into the existing effects chain. Reuse existing wavetables where possible; keep voice state in `.bss`.
- Process events at block boundaries; one-block latency is acceptable. No sample-accurate scheduling in the first implementation.
- Bind `gen_internal_note` to the new engine. Keep the legacy engines out of the event path.
- Legacy destination gate: when `DEST_LEGACY` is clear, mute the legacy layer's sound without stopping event generation. Gate the pad/bass render stages and the bells/pulse direct triggers; continue calling the router so the event engine and USB still receive events.
- Held-note and all-notes-off lifecycle must cover the new engine as well as USB.
- Event-level modes use the bus and peer history; control-rate modes use the existing influence signals and memory.

## Interaction modes

Per pair (listener row, source column):

- **None**: no effect.
- **Imitate**: bias the listener toward the source's recent pitch classes/contour and slightly raise action probability.
- **Complement**: prefer notes/registers the source is not using; fill gaps.
- **Avoid**: reduce probability/density and avoid the source's recent notes/register.
- **Reinforce**: raise probability/density/velocity while the source is active; support it.
- **Compete**: reduce probability/density or avoid the source's register/notes; contest the space.
- **Synchronize** (event-level): align the listener's next event or phase to the source's event timing; timing/division sets the grid.
- **Respond** (event-level): schedule a listener reply after a source event; strength sets likelihood, timing/division sets the delay.

Implementation order: control-rate modes first, then event-level synchronize/respond on top of the event bus. Strength scales the effect. Defaults map the current fixed relationships; all other pairs are none.

## UI

- **Live A**: Activity, Probability, Density, Motion.
- **Live B**: Evolution, Event level, Route, Seed. `B_SEL` randomizes the selected organism's seed; hold clears it; the header shows seed status/value. Route cycles the destination mask and shows the USB channel.
- **Matrix page** (release 2): the selected organism is the listener row; the four knobs edit the four source columns; `B_SEL` toggles mode / strength / timing. Display a 4 x 4 grid with the selected row highlighted.
- **Clock page** (release 2): four knobs, one per organism; `B_SEL` toggles clock division / transport mode.
- Keep page dots, help cards and screen-reader words in sync. Verify the expanded page count fits the 240-pixel strip; adjust the rule/dot spacing if needed.
- Add words for Active/Dormant, route names, interaction modes, seed actions, clock divisions and transport modes.

## Release 1 — foundation and visible controls

1. Extend `app/gen/org.h` / `org.c` with routing mask bits, USB channel, clock fields, interaction fields and seed reset semantics; update defaults/clamping/load/store.
2. Add `app/gen/event.h` / `event.c` (or an equivalent `dsp` unit) for the event queue, peer history, voice allocator and mix; bind it from `amb.c`.
3. Extend `app/gen/route.h` / `route.c` for fan-out, mutable USB channels, legacy gate, event push and lifecycle.
4. Extend `app/dsp/amb.c` / `amb.h`: `P_EVENT`, event-engine render, legacy gate, seed reset command, per-organism routing/seed commands.
5. Extend `app/app.h` / `project.c`: format 7, v6 migration, validation, defaults.
6. Extend `app/ui.c`: Live A unchanged; Live B with Evolution/Event level/Route/Seed; page dots/help/screen reader. Matrix/Clock pages may be stubbed or deferred to release 2.
7. Extend `app/host.c` and `tests/`: routing, seed, event queue, event engine, project migration, Live B controls.
8. Build host and firmware; check flash, RAM, pool headroom, register access and audio load.

## Release 2 — interactions and per-organism clock

1. Replace the fixed influence matrix with the saved 4 x 4 mode/strength/timing matrix; implement all seven modes.
2. Add event-level synchronize/respond using peer history and the event queue.
3. Add the Matrix page and its help/screen-reader content.
4. Add per-organism clock division and transport gating for the event engine; add the Clock page.
5. Add determinism tests: same seed + same actions replay the same decisions; event ordering is stable.
6. Full regression, firmware build, memory/audio checks and documentation updates.

## Validation

- Unit tests: parameter clamping, routing masks, legacy gate, USB channel/lifecycle, seed round-trip/reset, event queue bounds, peer history, voice allocation/stealing, all seven interaction modes, clock division/transport modes.
- Project tests: format 7 round-trip; formats 3-6 migration; defaults; invalid records rejected.
- Host scenarios: Live A/B, Matrix page, Clock page, seed randomize/clear, routing, event engine, interactions, screen-reader dumps, screenshots.
- Build: host and firmware; flash, `.data+.bss`, pool headroom (>= 8,192 B), RAM code, register checks, no soft-double.
- Audio: CPU/peak/under-run, long-run stability, no stuck USB or event-engine notes on reroute/stop/MIDI-off/seed change.
- Compatibility: load formats 3-6; document that new defaults may change the sound of older projects.

## Risks

- **Legacy gate**: muting `DEST_LEGACY` while keeping generation for the event engine needs careful separation of generation from legacy rendering; test stuck notes and fades.
- **Pool pressure**: only ~3,664 B discretionary pool headroom; keep event/voice state in `.bss` and reuse buffers.
- **Audio-thread safety**: event queue and peer history must be bounded and allocation-free; UI updates must use the command queue.
- **Interaction scope**: all seven modes, including timing-sensitive synchronize/respond, are a large engine/UI/test effort; stage control-rate modes before event-level modes.
- **UI capacity**: four knobs, a small screen and up to 11 pages; matrix editing and seed/clock controls need careful help/screen-reader design.
- **Defaults**: new-feature defaults change the out-of-box sound and older projects may sound different after migration; document this.
- **Clock**: per-organism clocking applies only to the event engine; do not accidentally alter legacy timing. MIDI out remains USB-only.

## Out of scope

- Cross-routing into the legacy pad/bells/bass/pulse engines.
- Per-destination level/velocity scaling.
- MIDI DIN out, USB host, Bluetooth.
- Full MIDI transport expansion (song position, quantized start/stop, clock routing).
- Exact numeric seed entry.
- Sample-accurate event scheduling.

## Open items

No blocking questions. The default event-engine level (50), default routing (Pad/Bells to the event engine), and interaction defaults above are proposed for review and can be tuned without changing the architecture.
