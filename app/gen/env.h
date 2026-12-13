/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* GARDEN environment: the shared musical context organisms read (tempo, root, scale, current chord,
 * global density/energy). A single instance kept by the engine (dsp/amb.c), refreshed at the start of each
 * audio block; organisms (and the router) read it but do not write it. Real-time safe: plain values. */
#pragma once
#include <stdint.h>
#include "org.h"

typedef struct gen_env {
    uint16_t tempo;        /* bpm */
    uint16_t pool;         /* the scale, relative to root (bit 0 = root), 12 bits */
    uint8_t root;          /* MIDI pitch class 0..11 */
    uint8_t chord_n;       /* distinct chord tones (3 or 4) */
    uint8_t playing;       /* the transport is growing */
    uint8_t frozen;        /* the chord holds; reverb rings on */
    int8_t energy;         /* -100 sparse .. +100 full (the arc * Motion) */
    uint8_t chord_root;    /* the chord's root, MIDI pitch class */
    uint8_t chord[4];      /* the chord's pitch classes (0..11), not MIDI notes */
} gen_env_t;

extern gen_env_t gen_env;   /* defined by the engine (dsp/amb.c) */