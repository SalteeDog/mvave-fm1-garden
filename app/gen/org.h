/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* GARDEN organisms: identity, per-organism behaviour and the abstract event an organism emits. This is the
 * decoupling layer the feature spec asks for: an organism makes a musical decision and publishes an *event*;
 * a destination (an internal sound engine, a USB MIDI receiver) turns that event into its own action. The
 * generator is here; the sound engines and MIDI are destinations (gen/route.h, dsp/amb.c).
 *
 * Everything here runs in the audio interrupt (en_render) and must stay real-time safe: no allocation, no
 * double precision, no libm — the same discipline as dsp/amb.c. */
#pragma once
#include <stdint.h>

/* the four organisms. Their personalities begin as AMB-1's four layers, but the id is an *identity*, not a
 * sound-source assignment: an organism's events may be routed to any destination (gen/route.h). */
typedef enum {
    ORG_PAD = 0,       /* sustained, harmonic, slow breathing */
    ORG_BELLS,         /* sparse melodic activity, wandering, echoing */
    ORG_BASS,          /* low-register grounding, occasional movement */
    ORG_PULSE,         /* rhythmic repetition, skips and mutation */
    N_ORG
} org_id_t;

/* a destination for an organism's events. Keep these independent of the organism id: a destination may
 * receive events from any organism, and an organism may feed more than one at once. */
typedef uint8_t dest_mask_t;
enum {
    DEST_INTERNAL = 1u,    /* the internal sound engines (dsp/amb.c) */
    DEST_USB      = 2u      /* USB MIDI out (plat_midi_out) */
};

/* an abstract musical action. Not MIDI-specific: the same event drives an internal voice or a USB message.
 * Fields are at most 32 bits each so the queue stays tiny and copying is one word at a time. */
typedef struct {
    uint8_t kind;        /* GEN_EV_* */
    uint8_t org;         /* org_id_t of the emitter */
    uint8_t pitch;       /* MIDI note, 0..127 */
    uint8_t vel;         /* 0..127 (note-on; 0 for rest/clock) */
    uint16_t dur;        /* note duration in sixteenths, 0 = until a later off / n/a */
    dest_mask_t dest;    /* where it goes (the organism's routing, filled in by the router) */
} gen_event_t;

/* event kinds */
enum {
    GEN_EV_NONE = 0,
    GEN_EV_NOTE,     /* a note: vel 0 = off, else on */
    GEN_EV_REST,     /* a deliberate silence / dormancy marker */
    GEN_EV_CLOCK     /* a grid step happened (pitch/vel unused) */
};

/* per-organism behaviour (the five generative controls of the feature spec). Each organism keeps its own
 * copy; the engine reads these where it makes its decisions. Routed, seedable state stays with the
 * organism's own generator. */
typedef struct {
    uint8_t activity;    /* 0 suspended .. 100 active (dormancy, not volume) */
    uint8_t probability; /* 0 .. 100: likelihood of an action at a decision point */
    uint8_t density;     /* 0 .. 100: how often/sparsely it acts */
    uint8_t evolution;   /* 0 .. 100: how fast its tendencies change */
    uint8_t motion;      /* 0 .. 100: magnitude of change */
    dest_mask_t dest;    /* DEST_* or their union */
} org_param_t;

typedef struct {
    org_param_t par[N_ORG];
    uint32_t seed[N_ORG];    /* per-organism reproducible seed */
} org_state_t;

/* the live behaviour and routing (org.c): the engine reads, the UI writes through the engine's commands */
void gen_org_defaults(void);                       /* the recipe defaults, seeds unset */
void gen_org_defaults_out(org_param_t *par, uint32_t *seed);   /* the defaults, into a saved record */
org_param_t *gen_org_param(org_id_t org);       /* NULL if org out of range */
void gen_org_set(org_id_t org, const org_param_t *p);   /* clamped copy in */
const char *gen_org_name(org_id_t org);         /* "Pad", "Bells", "Bass", "Pulse" */
uint32_t gen_org_seed(org_id_t org);            /* its reproducible seed (0 while unset) */
void gen_org_seed_set(org_id_t org, uint32_t s);
/* the whole set, for the project (app.h): load from / store into a saved record */
void gen_org_load(const org_param_t *par, const uint32_t *seed);
void gen_org_store(org_param_t *par, uint32_t *seed);