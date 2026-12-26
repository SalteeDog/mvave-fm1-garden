// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Charles Vestal
// The web app's engine (build/app/amb.wasm) in Node: the pieces' recipes, the parameters' texts, a minute
// of a piece rendered (sound, no NaN, bounded), a piece change, the state the page draws.
import fs from "fs";
const bytes = fs.readFileSync(process.argv[2]);
const stub = new Proxy({}, { get: () => () => 0 });
const { instance } = await WebAssembly.instantiate(bytes, { env: stub, wasi_snapshot_preview1: stub });
const ex = instance.exports;
if (ex._initialize) ex._initialize();
const cstr = (p) => { const m = new Uint8Array(ex.memory.buffer); let e = p; while (m[e]) e++; return new TextDecoder().decode(m.subarray(p, e)); };
let fails = 0;
const check = (ok, what) => { if (!ok) { console.log("FAIL", what); fails++; } };
check(ex.app_npieces() === 8, "eight pieces");
check(cstr(ex.app_piece_name(2)) === "Identity", "piece 2 is Identity");
check(ex.app_piece_par(1, 18) === 56, "Nostalgia's tempo 56");
check(cstr(ex.app_param_text(6, 100)) === "5:00", "Drift's text");
check(cstr(ex.app_chord_name(2, 2, 5, 9, 0)) === "Dm7", "a chord's name: " + cstr(ex.app_chord_name(2, 2, 5, 9, 0)));
check(ex.app_nparams() === 45, "45 parameters");
check(cstr(ex.app_param_text(44, 1)) === "On", "Silence text");
check(ex.app_nmoods() === 6 && cstr(ex.app_mood_name(0)) === "Uplifted", "composer moods");
check(ex.app_compose(0, -1, 80, 2, 1, 7, 1, 1, 0, 1, 1, 1, 12345) === 0, "compose a piece");
check(ex.app_compose_par(18) === 77 && ex.app_compose_par(20) === 3 && ex.app_compose_par(44) === 1,
      `composed parameters (tempo ${ex.app_compose_par(18)}, mode ${ex.app_compose_par(20)})`);
check(ex.app_compose_pool() === 0xad5, "composed pool Lydian");
check(ex.app_compose_seed(0) !== 0, "composed organism seed");
check(ex.app_compose_bell_voice() === 0, "composed Bell voice");
check(ex.app_compose(0, -1, 80, 2, 1, 7, 1, 1, 0, 3, 1, 1, 12345) === 0 && ex.app_compose_bell_voice() === 2, "composed Wood voice");
check(ex.app_compose(1, -1, 40, 2, 0, 4, 0, 0, 0, 0, 0, 0, 1) !== 0, "empty definition refused");
ex.app_init();
for (let p = 0; p < ex.app_nparams(); p++) ex.app_set(p, ex.app_piece_par(0, p));
ex.app_pool(ex.app_piece_pool(0));
ex.app_play(1);
let peak = 0, bad = 0;
const run = (secs) => { for (let i = 0; i < secs * 44100 / 128; i++) { ex.app_render(128, 2400);
  for (const a of [ex.app_out_l(), ex.app_out_r()]) for (const v of new Float32Array(ex.memory.buffer, a, 128)) { if (v !== v) bad++; peak = Math.max(peak, Math.abs(v)); } } };
run(30);
check(!bad && peak > 0.05 && peak < 1, `a piece plays (peak ${peak.toFixed(3)})`);
const st = new Float32Array(ex.memory.buffer, ex.app_state(), ex.app_state_len());
check(st[0] === 1 && st[16] > 100, "the state: playing, the grid running");
for (let p = 0; p < ex.app_nparams(); p++) ex.app_set(p, ex.app_piece_par(2, p));   /* Identity */
ex.app_pool(ex.app_piece_pool(2));
ex.app_regrow();
peak = 0;
run(20);
check(!bad && peak > 0.02 && peak < 1, `another piece plays (peak ${peak.toFixed(3)})`);
console.log(fails ? `app: ${fails} FAILED` : "app: ok");
process.exit(fails ? 1 : 0);
