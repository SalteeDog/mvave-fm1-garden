/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* GARDEN organisms: the live per-organism behaviour and routing. The generators' decision code lives with
 * the engine (dsp/amb.c), which reads these; this file owns the state and its ranges. Real-time safe. */
#include <stdint.h>
#include "org.h"

/* one shared table: the four organisms' behaviour and routing. The engine reads this; the UI writes it
 * through the engine's command queue (en_set / a routing command). Defaults: active, mid behaviour, both
 * destinations (AMB-1's own sound plus USB MIDI out). */
static const org_param_t ORG_DEFAULT[N_ORG] = {
    { 100, 100, 100, 100, 100, DEST_INTERNAL | DEST_USB },   /* pad */
    { 100, 100, 100, 100, 100, DEST_INTERNAL | DEST_USB },   /* bells */
    { 100, 100, 100, 100, 100, DEST_INTERNAL | DEST_USB },   /* bass */
    { 100, 100, 100, 100, 100, DEST_INTERNAL | DEST_USB },   /* pulse */
};
static org_state_t orgs;

void gen_org_defaults(void)
{
    int i;
    for (i = 0; i < N_ORG; i++) {
        orgs.par[i] = ORG_DEFAULT[i];
        orgs.seed[i] = 0;                    /* unseeded: stirred from time at boot until seeded */
    }
}

void gen_org_defaults_out(org_param_t *par, uint32_t *seed)      /* a recipe's garden: without the live state */
{
    int i;
    if (!par)
        return;
    for (i = 0; i < N_ORG; i++) {
        par[i] = ORG_DEFAULT[i];
        if (seed)
            seed[i] = 0;
    }
}

static void u8_clamp(uint8_t *v, uint8_t lo, uint8_t hi)
{
    if (*v < lo)
        *v = lo;
    else if (*v > hi)
        *v = hi;
}

org_param_t *gen_org_param(org_id_t org)
{
    return (org < N_ORG) ? &orgs.par[org] : 0;
}

void gen_org_set(org_id_t org, const org_param_t *p)
{
    org_param_t *d;
    org_param_t c;
    if (org >= N_ORG || !p)
        return;
    c = *p;
    u8_clamp(&c.activity, 0, 100);
    u8_clamp(&c.probability, 0, 100);
    u8_clamp(&c.density, 0, 100);
    u8_clamp(&c.evolution, 0, 100);
    u8_clamp(&c.motion, 0, 100);
    d = &orgs.par[org];
    *d = c;
}

const char *gen_org_name(org_id_t org)
{
    static const char *const N[N_ORG] = {"Pad", "Bells", "Bass", "Pulse"};
    return (org < N_ORG) ? N[org] : "";
}

uint32_t gen_org_seed(org_id_t org)
{
    return (org < N_ORG) ? orgs.seed[org] : 0;
}

void gen_org_seed_set(org_id_t org, uint32_t s)
{
    if (org < N_ORG)
        orgs.seed[org] = s ? s : 1u;    /* 0 is a bad RNG state: always nonzero */
}

void gen_org_load(const org_param_t *par, const uint32_t *seed)
{
    int i;
    if (!par)
        return;
    for (i = 0; i < N_ORG; i++) {
        org_param_t c = par[i];
        u8_clamp(&c.activity, 0, 100);
        u8_clamp(&c.probability, 0, 100);
        u8_clamp(&c.density, 0, 100);
        u8_clamp(&c.evolution, 0, 100);
        u8_clamp(&c.motion, 0, 100);
        orgs.par[i] = c;
        orgs.seed[i] = seed ? seed[i] : 0u;   /* 0: unseeded, as stored */
    }
}

void gen_org_store(org_param_t *par, uint32_t *seed)
{
    int i;
    if (!par)
        return;
    for (i = 0; i < N_ORG; i++) {
        par[i] = orgs.par[i];
        if (seed)
            seed[i] = orgs.seed[i];
    }
}