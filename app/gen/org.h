/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Kieran Walsh */
/* GARDEN organisms: identity, per-organism behaviour and the abstract event an organism emits. This is the
 * decoupling layer the feature spec asks for: an organism makes a musical decision and publishes an *event*;
 * a destination (a legacy sound engine, the additive event engine, a USB MIDI receiver) turns that event into
 * its own action. The generator is here; the sound engines and MIDI are destinations (gen/route.h,
 * gen/event.h, dsp/amb.c).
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
    DEST_LEGACY   = 1u,    /* the AMB-1 layer engines (pad/bells/bass/pulse) */
    DEST_USB      = 2u,    /* USB MIDI out (plat_midi_out) */
    DEST_EVENT    = 4u,    /* the additive event engine (dsp/amb.c) */
    DEST_ALL      = DEST_LEGACY | DEST_USB | DEST_EVENT,
    DEST_INTERNAL = DEST_LEGACY | DEST_EVENT   /* compatibility: the old "internal" sound */
};

/* an abstract musical action, carried on the event bus. Not MIDI-specific: the same event drives an internal
 * voice or a USB message. Fixed size, no pointers: copying is a few words. */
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
    GEN_EV_CLOCK,    /* a grid step happened (pitch/vel unused) */
    GEN_EV_REPLY     /* an event-level reply (respond/synchronize): never answered again */
};

/* per-organism clock division for the event engine. Legacy layers keep the global grid. */
typedef enum { CLK_1X = 0, CLK_1_2, CLK_1_4, CLK_1_8, N_CLK } clock_div_t;
/* when the event engine runs for an organism: the global transport, always, or only while playing */
typedef enum { TR_FOLLOW = 0, TR_ALWAYS, TR_PLAYING, N_TRANSPORT } transport_mode_t;

/* interaction modes, per (listener, source) pair */
typedef enum {
    IX_NONE = 0,
    IX_IMITATE,      /* lean toward the source's recent pitch classes and act a little more */
    IX_COMPLEMENT,   /* fill the gaps the source leaves */
    IX_AVOID,        /* act less and stay away from the source's notes/register */
    IX_REINFORCE,    /* act more while the source is loud */
    IX_COMPETE,      /* contest the same space: act less */
    IX_SYNC,         /* event-level: align the next event to the source's timing */
    IX_RESPOND,      /* event-level: reply after a source event */
    N_IX
} ix_mode_t;

/* one pair's relationship: mode, how strongly (0..100), and a timing/division value for the event-level
 * modes (ignored by the rest). */
typedef struct {
    uint8_t mode;        /* ix_mode_t */
    uint8_t strength;    /* 0..100 */
    uint8_t timing;      /* clock_div_t: the grid synchronize/respond use */
} gen_pair_t;

/* the bell's instrument, a per-organism colour (the other organisms ignore it) */
typedef enum { BELL_FM = 0, BELL_GLASS, BELL_WOOD, BELL_PLUCK, BELL_VIBES, N_BELLVOICE } bell_voice_t;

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
    uint8_t usb_ch;      /* 0..15 (shown 1..16) */
    uint8_t clock_div;   /* clock_div_t, the event engine */
    uint8_t transport;   /* transport_mode_t, the event engine */
    uint8_t pan_spread;  /* 0..100: how wide the organism sits in the stereo field */
    uint8_t pan_wander;  /* 0..100: how far its place wanders (slowly) in the field */
    uint8_t bell_voice;  /* bell_voice_t (bells only) */
    uint8_t bell_strike; /* 0..100: bell attack, hard .. soft (bells only) */
    uint8_t bell_air;    /* 0..100: bell noise transient / breath (bells only) */
    uint8_t bell_body;   /* 0..100: bell FM index / body (bells only) */
    uint8_t event_send;  /* 0..100: this organism's contribution to the shared event layer */
} org_param_t;

typedef struct {
    org_param_t par[N_ORG];
    uint32_t seed[N_ORG];                   /* per-organism reproducible seed (0 = shared stream) */
    gen_pair_t ix[N_ORG][N_ORG];            /* [listener][source] */
} org_state_t;

/* the live behaviour and routing (org.c): the engine reads, the UI writes through the engine's commands */
void gen_org_defaults(void);                       /* the recipe defaults, seeds unset */
void gen_org_defaults_out(org_param_t *par, uint32_t *seed);   /* the defaults, into a saved record */
org_param_t *gen_org_param(org_id_t org);       /* NULL if org out of range */
void gen_org_set(org_id_t org, const org_param_t *p);   /* clamped copy in */
const char *gen_org_name(org_id_t org);         /* "Pad", "Bells", "Bass", "Pulse" */
const char *gen_bell_voice_name(int voice);     /* "Bell", "Glass", "Wood", ... */
uint32_t gen_org_seed(org_id_t org);            /* its reproducible seed (0 while unset) */
void gen_org_seed_set(org_id_t org, uint32_t s);/* 0 clears: the shared stream */
uint32_t gen_piece_seed(void);                   /* the shared seed of a user piece (all four seeds set), else 0 */
/* the whole garden, for the project (app.h): load from / store into a saved record */
void gen_org_load(const org_param_t *par, const uint32_t *seed);
void gen_org_store(org_param_t *par, uint32_t *seed);

/* the interaction matrix, live and saved */
gen_pair_t *gen_ix_at(org_id_t listener, org_id_t source);  /* NULL out of range */
void gen_ix_defaults_out(gen_pair_t ix[N_ORG][N_ORG]);
void gen_ix_load(const gen_pair_t ix[N_ORG][N_ORG]);
void gen_ix_store(gen_pair_t ix[N_ORG][N_ORG]);
const char *gen_ix_name(int mode);                        /* "None", "Imitate", ... */
const char *gen_clock_name(int d);                        /* "1x", "1/2", ... */
const char *gen_transport_name(int t);                    /* "Global", "Always", "Playing" */
/* the control-rate weight o feels from j at activity sig (0..1): positive supports, negative avoids */
float gen_ix_weight(org_id_t listener, org_id_t source, float sig);
