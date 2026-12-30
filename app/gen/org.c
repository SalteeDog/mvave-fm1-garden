/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Kieran Walsh */
/* GARDEN organisms: the live per-organism behaviour and routing. The generators' decision code lives with
 * the engine (dsp/amb.c), which reads these; this file owns the state and its ranges. Real-time safe. */
#include <stdint.h>
#include "org.h"

/* one shared table: the four organisms' behaviour and routing. The engine reads this; the UI writes it
 * through the engine's command queue (en_set / a routing command). Defaults: active, mid behaviour, the
 * legacy layer, the event engine and USB MIDI out for the pad and bells; the legacy layer and USB for the
 * bass and pulse. USB channels are AMB-1's own (pad 1, bells 2, bass 3, pulse 10). */
static const org_param_t ORG_DEFAULT[N_ORG] = {
    { 100, 100, 100, 100, 100, DEST_LEGACY | DEST_EVENT | DEST_USB, 0, CLK_1X, TR_FOLLOW, 100, 40, BELL_FM, 50, 0, 50, 100 },  /* pad */
    { 100, 100, 100, 100, 100, DEST_LEGACY | DEST_EVENT | DEST_USB, 1, CLK_1X, TR_FOLLOW, 85, 60, BELL_FM, 50, 0, 50, 100 },  /* bells */
    { 100, 100, 100, 100, 100, DEST_LEGACY | DEST_USB,              2, CLK_1X, TR_FOLLOW, 30, 25, BELL_FM, 50, 0, 50, 100 },  /* bass */
    { 100, 100, 100, 100, 100, DEST_LEGACY | DEST_USB,              9, CLK_1X, TR_FOLLOW, 70, 50, BELL_FM, 50, 0, 50, 100 },  /* pulse */
};
static org_state_t orgs;

/* the relationships AMB-1 had fixed: the pad is supported by the bass, the bells imitate the pad, the bass
 * avoids the bells, the pulse competes with the pad. Every other pair is none. */
static const gen_pair_t IX_DEFAULT[N_ORG][N_ORG] = {
    /* listener rows (pad, bells, bass, pulse), source columns */
    {{IX_NONE, 0, CLK_1X}, {IX_NONE, 0, CLK_1X}, {IX_REINFORCE, 25, CLK_1X}, {IX_NONE, 0, CLK_1X}},
    {{IX_IMITATE, 20, CLK_1X}, {IX_NONE, 0, CLK_1X}, {IX_NONE, 0, CLK_1X}, {IX_NONE, 0, CLK_1X}},
    {{IX_NONE, 0, CLK_1X}, {IX_AVOID, 15, CLK_1X}, {IX_NONE, 0, CLK_1X}, {IX_NONE, 0, CLK_1X}},
    {{IX_COMPETE, 20, CLK_1X}, {IX_NONE, 0, CLK_1X}, {IX_NONE, 0, CLK_1X}, {IX_NONE, 0, CLK_1X}},
};

static void ix_defaults(gen_pair_t ix[N_ORG][N_ORG])
{
    int i, j;
    if (!ix)
        return;
    for (i = 0; i < N_ORG; i++)
        for (j = 0; j < N_ORG; j++)
            ix[i][j] = IX_DEFAULT[i][j];
}

void gen_org_defaults(void)
{
    int i;
    for (i = 0; i < N_ORG; i++) {
        orgs.par[i] = ORG_DEFAULT[i];
        orgs.seed[i] = 0;                    /* unseeded: stirred from time at boot until seeded */
    }
    ix_defaults(orgs.ix);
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

static org_param_t org_clamped(const org_param_t *p)
{
    org_param_t c = *p;
    u8_clamp(&c.activity, 0, 100);
    u8_clamp(&c.probability, 0, 100);
    u8_clamp(&c.density, 0, 100);
    u8_clamp(&c.evolution, 0, 100);
    u8_clamp(&c.motion, 0, 100);
    c.dest &= DEST_ALL;
    u8_clamp(&c.usb_ch, 0, 15);
    u8_clamp(&c.clock_div, 0, N_CLK - 1);
    u8_clamp(&c.transport, 0, N_TRANSPORT - 1);
    u8_clamp(&c.pan_spread, 0, 100);
    u8_clamp(&c.pan_wander, 0, 100);
    u8_clamp(&c.bell_voice, 0, N_BELLVOICE - 1);
    u8_clamp(&c.bell_strike, 0, 100);
    u8_clamp(&c.bell_air, 0, 100);
    u8_clamp(&c.bell_body, 0, 100);
    u8_clamp(&c.event_send, 0, 100);
    return c;
}

org_param_t *gen_org_param(org_id_t org)
{
    return (org < N_ORG) ? &orgs.par[org] : 0;
}

void gen_org_set(org_id_t org, const org_param_t *p)
{
    if (org >= N_ORG || !p)
        return;
    orgs.par[org] = org_clamped(p);
}

const char *gen_org_name(org_id_t org)
{
    static const char *const N[N_ORG] = {"Pad", "Bells", "Bass", "Pulse"};
    return (org < N_ORG) ? N[org] : "";
}

const char *gen_bell_voice_name(int voice)
{
    static const char *const N[N_BELLVOICE] = {"Bell", "Glass", "Wood", "Pluck", "Vibes"};
    return ((unsigned)voice < N_BELLVOICE) ? N[voice] : "";
}

uint32_t gen_org_seed(org_id_t org)
{
    return (org < N_ORG) ? orgs.seed[org] : 0;
}

void gen_org_seed_set(org_id_t org, uint32_t s)
{
    if (org < N_ORG)
        orgs.seed[org] = s;             /* 0: unseeded, the shared stream (the engine falls back safely) */
}

uint32_t gen_piece_seed(void)
{
    static const uint32_t M[N_ORG] = {1u, 2654435761u, 2246822519u, 3266489917u};
    int o;
    uint32_t s = 0;
    for (o = 0; o < N_ORG; o++) {
        if (!orgs.seed[o])
            return 0;
        s ^= orgs.seed[o] * M[o];
    }
    return s ? s : 1u;
}

void gen_org_load(const org_param_t *par, const uint32_t *seed)
{
    int i;
    if (!par)
        return;
    for (i = 0; i < N_ORG; i++) {
        orgs.par[i] = org_clamped(&par[i]);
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

static gen_pair_t pair_clamped(const gen_pair_t *p)
{
    gen_pair_t c = *p;
    u8_clamp(&c.mode, 0, N_IX - 1);
    u8_clamp(&c.strength, 0, 100);
    u8_clamp(&c.timing, 0, N_CLK - 1);
    return c;
}

gen_pair_t *gen_ix_at(org_id_t listener, org_id_t source)
{
    return (listener < N_ORG && source < N_ORG) ? &orgs.ix[listener][source] : 0;
}

void gen_ix_defaults_out(gen_pair_t ix[N_ORG][N_ORG]) { ix_defaults(ix); }

void gen_ix_load(const gen_pair_t ix[N_ORG][N_ORG])
{
    int i, j;
    if (!ix)
        return;
    for (i = 0; i < N_ORG; i++)
        for (j = 0; j < N_ORG; j++)
            orgs.ix[i][j] = pair_clamped(&ix[i][j]);
}

void gen_ix_store(gen_pair_t ix[N_ORG][N_ORG])
{
    int i, j;
    if (!ix)
        return;
    for (i = 0; i < N_ORG; i++)
        for (j = 0; j < N_ORG; j++)
            ix[i][j] = orgs.ix[i][j];
}

const char *gen_ix_name(int mode)
{
    static const char *const N[N_IX] = {"None", "Imitate", "Compl.", "Avoid", "Reinf.", "Compete", "Sync", "Respond"};
    return ((unsigned)mode < N_IX) ? N[mode] : "";
}

const char *gen_clock_name(int d)
{
    static const char *const N[N_CLK] = {"1x", "1/2", "1/4", "1/8"};
    return ((unsigned)d < N_CLK) ? N[d] : "";
}

const char *gen_transport_name(int t)
{
    static const char *const N[N_TRANSPORT] = {"Global", "Always", "Playing"};
    return ((unsigned)t < N_TRANSPORT) ? N[t] : "";
}

/* A pair's signed pull on the listener's probability/density, scaled by the source's activity. The scale
 * keeps the old fixed relationships exact: a +25 reinforce is +0.25 * sig, a -20 compete -0.20 * sig. The
 * event-level modes are timed in amb.c, not weighted here. */
float gen_ix_weight(org_id_t listener, org_id_t source, float sig)
{
    const gen_pair_t *p;
    if (listener >= N_ORG || source >= N_ORG || sig <= 0.0f)
        return 0.0f;
    p = &orgs.ix[listener][source];
    switch (p->mode) {
    case IX_IMITATE: return (float)p->strength * 0.01f * sig;
    case IX_COMPLEMENT: return (float)p->strength * 0.004f * sig;
    case IX_AVOID: return -(float)p->strength * 0.01f * sig;
    case IX_REINFORCE: return (float)p->strength * 0.01f * sig;
    case IX_COMPETE: return -(float)p->strength * 0.01f * sig;
    default: return 0.0f;
    }
}
