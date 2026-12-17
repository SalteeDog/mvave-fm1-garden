# Aspen Breeze — Sonic Variety: Master VCF, Pad Width, Chord Color (Design)

This is a design specification only. No code has been written. It specs three features that add
sonic variety within the FM-1's DSP budget:

1. **Master resonant VCF** (cutoff, resonance, LFO rate, LFO depth) on the final stereo bus.
2. **Pad detune width** (mono → wide unison) for the pad layer.
3. **Chord color and voicing** (7th/9th/11th extensions, register shift) — pure note logic.

Each feature is specified so that **all defaults reproduce today's sound exactly**, keeping existing
pieces and saved projects intact.

## Context and constraints

- The engine lives in `app/dsp/amb.c` (2878 lines), runs in the audio ISR (`en_render`), software
  float only, no libm (`base/include/fastmath.h`), block `BLK 256` @ `EN_SR 44100`.
- Already dense: 4 pad voices (2 osc + 2 SVF each), 6 FM bells, bass, 3 drums, an additive event
  engine, a drone (surf/wind/birds), a tape loop (62k samples @ 11 kHz), an Echoplex, and a full
  Dattorro plate. Headroom is reported live by `plat_cpu_pct()` on the Setup page.
- The expensive resources (voices, oscillators, delay lines, reverb) are mostly spent. The cheap
  levers are **modulation, filtering, mix/routing, and note logic**, which is what these features use.
- Rejected alternative (already discussed): more pad timbres — too similar to the existing two and
  adds voice-path complexity for little perceived variety.

## New parameters

Append after `P_EVTTONE` in the `P_*` enum (`app/dsp/amb.h:52-65`). `P_NPARAMS` goes 37 → 44.

| # | P_ | Name | lo | hi | def | Meaning |
|---|---|---|---|---|---|---|
| 38 | `P_PWIDTH` | Pad width | 0 | 100 | 0 | pad detune: 0 = mono/±2.5¢ (current) → 100 = ~±50¢ unison |
| 39 | `P_VCUT` | Cutoff | 0 | 100 | 100 | master VCF cutoff, 100 = fully open (≈ transparent) |
| 40 | `P_VRES` | Resonance | 0 | 100 | 0 | master VCF resonance |
| 41 | `P_VLFO` | Sweep | 0 | 100 | 0 | VCF LFO rate (Hz) |
| 42 | `P_VDEPTH` | Depth | 0 | 100 | 0 | VCF LFO depth (octaves) |
| 43 | `P_HARM` | Harmony | 0 | 100 | 0 | chord color: 0 = as now → 100 = 9th/11th |
| 44 | `P_VOICE` | Voicing | 0 | 100 | 50 | pad register, ±12 semitones around current |

The historical boundaries `V3_NPARAMS` (`app/project.c:135`) and `V45_NPARAMS`
(`app/project.c:15`) are fixed constants and stay correct because new params are appended at the end.

## Feature 1 — Master resonant VCF

Sonic intent: one resonant low-pass on the final stereo bus (before the soft-clip) with a periodic
LFO sweep. Re-shades pad, bells, drone, echo and reverb tail together; a slow sweep is the classic
"breathing" motion the ARC (slow darkening only) does not provide.

DSP:
- Insert after the wet mix is summed in `render_chunk` (`app/dsp/amb.c:2587-2594`): filter `l` and
  `r` just before `fm_tanhf`.
- Reuse the TPT SVF already in the code: `svf_coefs` (`amb.c:764-771`) and the update form at
  `amb.c:2373-2385` (low-pass output is `v2`). One SVF per channel; `k` from resonance.
- Coefficient update per 32 samples (same cadence as `pad_coefs`, `amb.c:823`); the LFO sine is
  evaluated there, not per sample.
- Mappings (indicative, to tune at implementation):
  `fc = clamp(300 * 2^(0.068 * vcut), 300, 16000)`;
  `k = 0.3 + 2.2 * (vres / 100)` (clamp below self-oscillation);
  LFO rate `0.02 * 2^(0.08 * vlfo)` Hz;
  effective cutoff `fc * 2^(depth * sin(2π * lfo_phase))`, `depth = 1.5 * (vdepth / 100)` octaves.
- Early-out: when `vcut == 100 && vres == 0 && vdepth == 0`, skip the filter entirely (zero cost,
  bit-identical output at default).

Cost: one TPT SVF per channel (~6 mul + 5 add each per sample) — negligible vs the plate; +4 float
state. No significant new RAM.

## Feature 2 — Pad detune width

Finding: the pad's second oscillator is dead code today. `pad_coefs` computes `inc[0]`/`inc[1]` at
±2.5¢ (`amb.c:851-852`), but `render_pad` loads `ph[1]` (`amb.c:2335`) and never advances or reads
it; both Rhodes (`amb.c:2356`) and Voices (`amb.c:2369`) use only `p0`/`inc[0]`. The struct comment
("two saws a few cents apart", `amb.c:731`) is not wired. Width is therefore both easy and genuinely
additive.

DSP:
- `pad_coefs`: replace fixed `0.99856`/`1.00144` with `2^(∓det/1200)`, `det = 2.5 + 0.50 * width`
  cents (2.5¢ → ~52¢).
- `render_pad`: advance `p1` alongside `p0`, compute the same generator for `p1`, and blend
  `x = width == 0 ? x0 : (x0 + x1) * 0.5` (or crossfade) so level stays constant through the
  mono→unison transition.
- At `width == 0` keep the single-oscillator path (zero added cost, exact current sound).

Cost: at width > 0, +1 oscillator eval per voice per sample (wavetable/polynomial — cheap);
at width = 0, nothing.

Caveat: detuned unison beats, which the pad-bus comment (`amb.c:2294-2296`) deliberately avoided on
the internal speaker. Depth 0 is the safe default; the knob lets the player choose.

## Feature 3 — Chord color and voicing register

Sonic intent: change harmonic color (triads → 7th/9th/11th) and pad register (low → high) with zero
DSP — pure note logic.

`P_HARM` (extensions) — modify `en_chord_tones` (`amb.c:198-212`). The `OFF[7]` table already
encodes root/3rd/5th/7th/9th/11th/13th as scale-step offsets; `want` caps how many are taken
(`m >= 6 ? 4 : 3`), so 6+ note scales already give 7th chords. `P_HARM` biases the 4th slot toward
the 9th/11th instead of always the 7th, and promotes 3-tone chords (pentatonic, root-doubled) to
4-tone color chords when the pool allows. Hard limit: the pad has 4 voices (`EN_NPAD=4`,
`chord_pcs[4]`, `en_chord[4]`) — extensions re-voice the existing 4 voices rather than adding a 5th.
Because bells, bass, drone and birds all read `chord_pcs`/`gen_env.chord` (`amb.c:513-521`), this one
change re-harmonizes every layer. Bells already add passing notes (`rand_offset`, `amb.c:1052-1058`);
no bell change needed.

`P_VOICE` (register) — modify `pad_retarget` (`amb.c:984-997`), which calls
`en_voice_lead(from, chord_pcs, chord_nt, to, 48, 77)`. Map `P_VOICE` (0..100, def 50) to a
±12-semitone shift of the `48..77` window, clamped to a sane range (≈36..89). Pad-scoped:
`en_voice_lead`'s output feeds `en_chord[]` (the on-screen display, `amb.c:993`), while
`gen_env.chord` stays pitch-class-based (`amb.c:518-521`), so drone/bells keep their own registers
(bells: `P_BOCT`; bass: `P_BASSOCT`).

Trigger on change: in `en_set`, `P_HARM` → `pad_retarget()` + `pad_leave()`; `P_VOICE` →
`pad_retarget()` then `pad_handoff()`, the same ~1 s crossfade `P_PADTONE` uses (`amb.c:1624`) — a
voice otherwise keeps its old octave until its next breath (up to ~20 s), a muddy transition.
`P_BOCT` (`amb.c:1639`) differs: it just rings a bell for audible feedback.
Cost: zero DSP.

## Cross-cutting plumbing

- `PARAMS[]` table (`amb.c:30-36`): 7 new rows with the ranges/defaults above.
- `en_param_text` (`amb.c:90-141`): number display is automatic; add signed semitones for
  `P_VOICE` (reuse the `+` handling used for `P_TUNE`/`P_BOCT`).
- `en_set` switch (`amb.c:1590-1654`): 7 new cases storing into static floats; `P_HARM`/`P_VOICE` also
  trigger re-voicing per Feature 3.
- New static state: VCF coefficient/state/LFO-phase floats; `pad_width` float.

### Project format (compatibility-critical)

Bump `PROJ_FORMAT` 12 → 13 (`app/app.h:24`). Add `project_v12_t` (current 37-param layout) and
`from_v12()` that copies the old 37 params and fills the 7 new with `en_param_info(p)->def`, then add
the `format == 12` branch to `project_load` (`app/project.c:601-620`). Mirrors the existing
`from_v3..from_v11` pattern. Without this, an old v12 record's bytes would be mis-read as the
44-param struct and `project_valid()` would reset the user's saved state.

### Web app

- `app_nparams()` (`web/app/amb_api.c:86`) returns `P_NPARAMS`, so the web param array auto-grows.
- `par(p)` / `cur().par[p]` (`web/app/index.html:198,346`) must default a missing index (old
  localStorage) instead of returning `undefined`.
- New controls in the right panel for the 7 params. The `colour` select is `P_PADTONE` — untouched.

## UI (recommended)

- **New "Filter" page** (`V_FILTER`, `VIEW_BTN = 0xFF`), reached via the existing SEL+SELECT page
  menu (`app/ui.c:835`), 4 knobs: Cutoff, Resonance, Sweep, Depth. No physical button consumed.
- **New "Chord" page** (`V_CHORD`, `0xFF`): Harmony, Voicing, + 2 spare (`K_NONE`); a future
  "spread" param can fill one.
- **Pad width**: second bank on the Pad page (`ui.pad_bank`, toggled by SEL like Bells/Drone,
  `app/ui.c:708-720`), bank 1 = Width + 3 spare. Note: consumes SEL on Pad (currently opens Live) —
  the same trade Bells already makes. If that is undesirable, Width can sit on the Filter page
  instead (accepted: muddier semantics).

## Tests and docs

- `tests/run_tests.sh` (host simulator): assert the new `en_param_info` rows have `lo <= def <= hi`;
  sweep `P_VOICE` and keep voiced notes in range; default state produces the current chord/register.
- `docs/MANUAL.md`: pad/chord/filter pages, the parameter table (line 530), new page screenshots via
  `tools/docs_shots.sh`; add any new reader-spoken terms to `app/words.allow`.

## Implementation order

1. Enum + `PARAMS[]` rows + `en_param_text` (P_NPARAMS 37 → 44; build breaks until driven).
2. `en_set` cases + static state.
3. Feature 3 (pure note logic — smallest, self-contained).
4. Feature 2 (pad width — wires the dead second oscillator).
5. Feature 1 (master VCF — the only per-sample addition; verify CPU on the Setup page).
6. Project format migration (`PROJ_FORMAT` 13 + `from_v12`).
7. UI pages/banks.
8. Web app controls.
9. Tests, manual updates, `words.allow`.