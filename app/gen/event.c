/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* GARDEN event bus and peer history. See event.h. */
#include <stdint.h>
#include "event.h"

static gen_event_t q[GEN_EVQ];
static volatile uint32_t q_w, q_r;      /* audio thread only, but kept atomic-sized */
static uint32_t seq;

static gen_hist_t hist[N_ORG][GEN_EVHIST];
static uint8_t hist_w[N_ORG];

void gen_event_init(void)
{
    int o, i;
    q_w = q_r = 0;
    seq = 0;
    for (o = 0; o < N_ORG; o++) {
        hist_w[o] = 0;
        for (i = 0; i < GEN_EVHIST; i++) {
            hist[o][i].kind = GEN_EV_NONE;
            hist[o][i].pitch = hist[o][i].vel = hist[o][i].org = 0;
            hist[o][i].at = 0;
        }
    }
}

int gen_event_post(uint8_t kind, uint8_t org, uint8_t pitch, uint8_t vel, uint16_t dur, dest_mask_t dest)
{
    gen_event_t *e;
    if (q_w - q_r >= GEN_EVQ)
        return 0;                       /* full: dropped (never unbounded) */
    e = &q[q_w % GEN_EVQ];
    e->kind = kind;
    e->org = org;
    e->pitch = pitch;
    e->vel = vel;
    e->dur = dur;
    e->dest = dest;
    seq++;
    if (org < N_ORG && (kind == GEN_EV_NOTE || kind == GEN_EV_REPLY) && vel) {
        gen_hist_t *h = &hist[org][hist_w[org] % GEN_EVHIST];
        h->kind = kind;
        h->pitch = pitch;
        h->vel = vel;
        h->org = org;
        h->at = seq;
        hist_w[org]++;
    }
    q_w++;
    return 1;
}

int gen_event_pop(gen_event_t *out)
{
    if (q_r == q_w)
        return 0;
    if (out)
        *out = q[q_r % GEN_EVQ];
    q_r++;
    return 1;
}

int gen_event_count(void) { return (int)(q_w - q_r); }

const gen_hist_t *gen_hist_last(org_id_t org, int back)
{
    int n;
    if (org >= N_ORG || back < 0)
        return 0;
    n = (int)hist_w[org];
    if (back >= n || back >= GEN_EVHIST)
        return 0;
    return &hist[org][(hist_w[org] - 1u - (uint32_t)back) % GEN_EVHIST];
}

uint32_t gen_event_seq(void) { return seq; }
