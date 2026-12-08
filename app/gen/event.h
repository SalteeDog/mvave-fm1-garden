/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* GARDEN event bus and peer history. A bounded, audio-thread-only ring of the events organisms emit, plus
 * each organism's short memory of what it last sounded (used by the interaction modes and synchronize/
 * respond). Platform- and DSP-free, real-time safe: fixed arrays, no allocation.
 *
 * The engine (dsp/amb.c) drains the bus at a block boundary and turns the events routed to DEST_EVENT into
 * additive voices; it also reads peer history to schedule event-level replies. */
#pragma once
#include <stdint.h>
#include "org.h"

#define GEN_EVQ 64            /* the bus: 64 events, fixed */
#define GEN_EVHIST 8          /* each organism's last 8 sounded events */

typedef struct {
    uint8_t kind;             /* GEN_EV_* */
    uint8_t pitch;
    uint8_t vel;
    uint8_t org;
    uint32_t at;              /* the bus sequence number it arrived at */
} gen_hist_t;

void gen_event_init(void);
/* publish an event: returns 0 if the bus was full (the event is dropped, never unbounded) */
int gen_event_post(uint8_t kind, uint8_t org, uint8_t pitch, uint8_t vel, uint16_t dur, dest_mask_t dest);
/* the engine's read: 1 = got one, 0 = empty */
int gen_event_pop(gen_event_t *out);
int gen_event_count(void);

/* a sounded event, remembered per organism. back 0 is the newest; NULL when there is nothing that old. */
const gen_hist_t *gen_hist_last(org_id_t org, int back);
uint32_t gen_event_seq(void);
