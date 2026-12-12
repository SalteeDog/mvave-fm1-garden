# Bells instruments + evolving drone layer — implementation plan

## Goal
Add (1) selectable bell instruments with per-organism bell character and (2) a piece-level evolving drone texture layer, both fully internal, saved with the project, and controlled from the existing UI.

## Decisions
- **Bells:** keep the 2-op FM bell engine; add per-organism character fields and a **Bells second knob bank**.
- **Drone:** do **not** add a fifth organism. The drone is a **piece-level sustained layer** that follows the chord, not an event-emitting organism. This avoids a 5×5 interaction matrix, 5-row Matrix/Clock pages, and a new USB channel.
- **Drone routing:** internal only; it feeds the existing echo/reverb sends. It makes no USB notes and needs no note lifecycle.
- **Defaults:** bell defaults reproduce the current sound; drone level defaults to 0 so existing pieces are unchanged.
- Save format becomes **9** (bell fields + drone parameters). Identity `FM-1_7`, USB/package names unchanged.

---

## 1. Data model — `app/gen/org.h`, `app/gen/org.c`

### Bell voice enum
```c
typedef enum {
    BELL_FM = 0,      /* the current metallic FM bell */
    BELL_GLASS,       /* brighter, shorter, more inharmonic */
    BELL_WOOD,        /* lower ratio, fast woody decay */
    BELL_PLUCK,       /* short plucked strike */
    BELL_VIBES,       /* long, slow tremolo */
    N_BELLVOICE
} bell_voice_t;
```

### `org_param_t`
Append after `pan_wander`:
```c
uint8_t bell_voice;   /* bell_voice_t */
uint8_t bell_strike;  /* 0..100 attack: hard .. soft */
uint8_t bell_air;     /* 0..100 noise transient / breath */
uint8_t bell_body;    /* 0..100 FM index / partial body */
```
Defaults in `ORG_DEFAULT[ORG_BELLS]`: `BELL_FM, 40, 15, 50`; all other organisms use the same defaults (fields are inert for them).

- `org_clamped()`: clamp voice `< N_BELLVOICE`, others `0..100`.
- `project.c org_ok()`: validate the same ranges.
- `gen_bell_voice_name(int)` returns `"Bell"`, `"Glass"`, `"Wood"`, `"Pluck"`, `"Vibes"` (like `gen_ix_name`), used by UI/screen reader.

### Migrations
- Every constructor/migration (`gen_org_defaults`, `gen_org_defaults_out`, `garden_v6`, `from_v7`, new `from_v8`) must set the four bell fields to defaults when the source format has none.
- Add `V8_NPARAMS 29` (format 8 had 29 settings) and `V9_NPARAMS 33`.
- `PROJ_FORMAT` → `9`; add `org_param_v8_t` (current 11 bytes), `slot_v8_t`, `project_v8_t`, `from_v8`.
- `from_v8`: copy all 29 settings, the 11-byte organism records, seeds, matrix and pan fields; set the four bell fields to defaults and the four new drone settings to `en_param_info()->def`.
- Add `storev8` to `app/host.c` for migration tests; keep `storev6`/`storev7`.
- Bump `app.h` `PROJ_FORMAT` comment and `slot_t` comment.

---

## 2. Drone parameters — `app/dsp/amb.h`, `app/dsp/amb.c`, `app/project.c`

Add before `P_NPARAMS`:
```c
P_DRONE,      /* level */
P_DRTEXT,     /* texture: detune / partial density */
P_DRMOVE,     /* movement: slow LFO depth/rate */
P_DRTONE,     /* tone: low-pass brightness */
```
- `PARAMS[]`: `{"Drone",0,100,0}`, `{"Texture",0,100,45}`, `{"Movement",0,100,40}`, `{"Tone",0,100,50}`.
- Append the four defaults to **all eight** `PIECES[]` rows (`0,45,40,50`).
- `apply()` cases set `drone_vol`, `drone_tex`, `drone_move`, `drone_tone`.
- `P_NPARAMS` grows by four; update nothing in `global_par()` (drone is per-piece).
- `en_param_text()` uses the numeric fallback (no special text needed).
- `project_defaults()` and v3/v4/v5/v6/v7/v8 migrations pick up the new defaults through `en_param_info()`.

---

## 3. Bell render — `app/dsp/amb.c`

### State (`bell_t`, around line 871)
Extend:
```c
float trem_ph, trem_inc, trem_depth;  /* Vibes */
float namp, ndec, nhp;                /* Air noise strike, high-pass state */
```

### Instrument table
Add a small static table:
```c
typedef struct {
    int ratio;          /* index into RATIO[]; -1 = the current BTONE/loop choice */
    float idx_scale;    /* FM index (Body multiplies around this) */
    float idx_t60;      /* index decay time */
    float amp_t60;      /* amplitude decay multiplier */
    float attack;       /* base attack rate */
    float trem_hz;      /* Vibes */
    float trem_depth;
    float air_scale;
} bell_inst_t;
static const bell_inst_t BELL_INST[N_BELLVOICE] = { ... };
```
Presets:
- `BELL_FM`: exactly current behavior (`ratio=-1`, all scales 1, no trem, no air).
- `BELL_GLASS`: high ratio (4.77), fast index decay, medium-short tail, quick attack.
- `BELL_WOOD`: ratio 4.0, low index, very fast decay, hard attack.
- `BELL_PLUCK`: ratio 2.0, very short amplitude decay, hard attack.
- `BELL_VIBES`: ratio 1.0/3.0, long decay, slow tremolo (`trem_hz` ~4–6 Hz).

### `bell_voice()` (around line 1084)
Read `gen_org_param(ORG_BELLS)`:
- `voice = p->bell_voice`; select `inst`.
- `ratio`: use `inst.ratio` or the existing `BTONE*5/101 + LOOP_RAT[l]` calculation.
- `v->idx = (0.15 + 6.5*btone²) * LOOP_IDX[l] * (0.6+0.4vel) * (0.25 + 1.5*p->bell_body/100) * inst.idx_scale`.
- `v->idec` from `inst.idx_t60` (fallback to current `0.35 + 2.6*btone`).
- `v->adec` from `inst.amp_t60 * LOOP_DEC[l]`; low bells still ring longer.
- `v->att`: `0` and `arate` in `render_bells` driven by `inst.attack` and `bell_strike` (`strike` 0 = ~4 ms, 100 = ~60 ms).
- `trem_inc = inst.trem_hz / EN_SR`, `trem_depth = inst.trem_depth`.
- `namp = p->bell_air/100 * inst.air_scale * vel`; `ndec` ~ 80 ms; `nhp=0`.

### `render_bells()` (around line 2000)
- Add air transient: a short filtered noise burst per voice added to `x`; use the existing `noise` LFSR and a one-pole high-pass (`nhp`), decay with `ndec`.
- Apply tremolo: `amp *= 1 - trem_depth * (0.5f + 0.5f*cos(trem_ph))`, advance `trem_ph`.
- Keep pan, sends, envelope and note-off lifecycle unchanged.

---

## 4. Drone render — `app/dsp/amb.c`

### State
Near the pad/bell state:
```c
#define N_DRONE 4
typedef struct {
    float ph[2], inc[2], note, target;    /* two partials, slow retune */
    float amp, lp1, lp2, lfo_ph, lfo_inc;
} drone_t;
static drone_t drone[N_DRONE];
static float drone_vol, drone_tex, drone_move, drone_tone, drone_gate;
```

### Chord tracking (control rate)
Add `drone_control(uint32_t n)` called from `control()`:
- If `gen_env.chord_n == 0` or `en_playing` is false, target silence (gate fades).
- Pick four targets from `gen_env.chord[]` (repeat/octave as needed), in a low/mid register (e.g. base 48/60), and glide each `note` toward `target` (reuse the bass/`glide_k` pattern or a new drone glide rate).
- `texture` sets detune of partial 2 (`±cents` from `drone_tex`), and partial amplitude mix.
- `movement` sets `lfo_inc` (slow, ~0.02–0.3 Hz) and depth.
- `tone` computes the one-pole low-pass coefficient (`fc` ~300 Hz–8 kHz).
- `drone_gate` fades toward `(drone_vol>0 && (en_playing || en_frozen)) ? 1 : 0`.

### Render
Add `render_drone(uint32_t n)` and call it in `render_chunk()` before the effects loop:
- Two sine partials per voice, detuned per texture, sum into `mixl/mixr`.
- Apply slow LFO to amplitude/detune/pan; constant-power pan with fixed voice offsets.
- One-pole low-pass per voice using `drone_tone`.
- Feed `rsend[]` and `esend[]` (drone is mostly reverb/echo).
- Multiply by `drone_gate * drone_vol`.
- No allocations, no libm, no doubles; use `sine()` and `fastmath.h`.

### Lifecycle
- `quiet()` zeros drone amplitudes/gate.
- `play_stop`/rest fades via `en_playing`; freeze holds via `frozen`.
- No USB notes; nothing to close in `gen_route_all_off`.
- `en_init()` clears drone state and applies defaults.

---

## 5. UI — `app/ui.c`

### Bells second bank
- `ui.bells_bank` (0 = Sound, 1 = Voice).
- Add codes `K_BELL0..3` after `K_L2_0`.
- `VIEW_KNOB[V_BELLS] = {K_BELL0..3}`.
- `knob_label()` gets a `V_BELLS` case:
  - bank 0: `Level, Density, Tone, Octave`
  - bank 1: `Voice, Strike, Air, Body`
- `knob_get/range/text/set`:
  - bank 0 maps to `P_BELLS, P_DENSITY, P_BTONE, P_BOCT`.
  - bank 1 maps to the four `ORG_BELLS` fields; text uses `gen_bell_voice_name()` for Voice, numbers for the rest.
- `B_SEL` on `V_BELLS` toggles the bank, announces `say("BELLS", bank ? "VOICE" : "SOUND")`; do not mark the project dirty.
- Help card for `B_SEL` mentions the Bells bank.
- `draw_knobs`/`sp_knob` already use `knob_label()`; dynamic bank supported.
- `matrix_sig` is not involved; knob hash includes `ui.view`/values; include `ui.bells_bank` in the knob hash.

### Drone page
- Add `V_DRONE` after `V_CLOCK`; `NVIEWS` 12.
- `VIEW_NAME` `"Drone"`; `VIEW_BTN` `0xFF`.
- `VIEW_KNOB = {P_DRONE, P_DRTEXT, P_DRMOVE, P_DRTONE}`.
- `KNOB_LABEL = {"Drone","Texture","Movement","Tone"}`.
- Page dots/`SELECT`/`SEL+SELECT` page menu pick it up automatically.
- `sp_page` gets the page name/knobs automatically; no special case required.
- Update `tools/gen_manual_figures.py` panel note only if page count hint is printed (it isn't); manual text must say 12 dots.

### Page/docs impact
- Update `tool/docs_shots/shots.amb` to capture:
  - `screen-bells-voice.png` (Bells bank B)
  - `screen-drone.png`
- Keep existing Bells page screenshot as bank A.

---

## 6. Tests

### `tests/host/gen_test.c`
- Default bell fields and `N_BELLVOICE` names.
- Clamp: `bell_voice=99`, strike/air/body=200 → max valid.
- `gen_org_set/store/load` round-trip includes all four bell fields.
- Project round-trip at format 9; `storev8` migration: old 29 settings, old 11-byte organisms, matrix/pan preserved, bell/drone defaults applied.
- Drone parameter range checks (`P_DRONE..P_DRTONE`).

### `tests/host/amb_test.c`
- For each `BELL_*`: isolate bells, fixed seed, play, assert peak > threshold, no NaN, voices decay/`en_ev`-style lifecycle; verify a short vs long preset tail (e.g. Pluck tail < Vibes tail).
- Drone: level 0 → silent; level >0 → peak above threshold; no NaN; stop/rest fades; freeze holds; deterministic replay with a fixed seed.
- Exercise min/max of all four drone parameters.

### Host scenarios
- `tests/scenarios/bells_voice.amb`: go to Bells, `tap SEL`, set Voice/Strike/Air/Body, save/reboot, expect the fields.
- `tests/scenarios/drone.amb`: open Drone page (SELECT/pages), set level/texture/movement/tone, save/reboot, expect persistence and no stuck audio after STOP.
- `tests/scenarios/org_v8.amb`: `storev8` a format-8 project, reboot, expect format 9 and new defaults.
- `tests/scenarios/docs_shots.amb` (tool path): add the two new screenshots.

### Build checks
- `./build.sh` image/RAM/pool; `sh tests/run_tests.sh`; `git diff --check`.
- No soft-double, no 64-bit inline, pool spare 8,192 B.

---

## 7. Documentation
- `docs/MANUAL.md`:
  - Bells section: describe the SEL Voice bank and the five voices + Strike/Air/Body.
  - Add a **Drone** page section (Level/Texture/Movement/Tone; follows the chord; internal only).
  - Page count in section 4 becomes **twelve dots**.
  - Parameters table: add bell voice/strike/air/body and Drone/Texture/Movement/Tone.
- `README.md`: controls/page text if needed; mention the Bells bank and Drone page.
- `docs/MANUAL.md` screenshots: `screen-bells-voice.png`, `screen-drone.png`; update the Bells bank A caption if necessary.
- `app/words.tsv`: `Drone`, `Texture`, `Movement`, `Voice`, `Strike`, `Air`, `Body`, `Bell`, `Glass`, `Wood`, `Pluck`, `Vibes`.
- Regenerate docs screenshots/panel via `./tools/docs_shots.sh`.

## 8. Risks / constraints
- Do not add a fifth organism; it would ripple through the 4×4 matrix, 4-knob pages, USB channels and presets.
- Drone is internal-only; external MIDI routing would be a later event-engine feature.
- Preserve current bell sound exactly at `BELL_FM` defaults (regression test).
- Drone must fade on rest/stop and clear on panic; verify no stuck voices and stable long runs.
- Project format 9 must preserve formats 3–8; migration tests cover the chain.
- Keep the audio path real-time safe: bounded arrays, no allocation, `fastmath.h`, precomputed envelopes.
