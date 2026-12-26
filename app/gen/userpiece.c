/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* User-defined ambient pieces: the definition -> slot_t mapping. Real-time safe and deterministic: no
 * allocation, no libm, and every derived value comes from the definition and seed. */
#include "userpiece.h"
#include "../app.h"

enum { REG_HIGH, REG_MID, REG_LOWMID, REG_LOW };
static const struct {
    const char *name;
    uint8_t mode, lo, hi, bright, reg;
} MOOD[USER_NMOODS] = {
    {"Uplifted",   MODE_LYDIAN,     65, 80, 75, REG_HIGH},
    {"Calm",       MODE_IONIAN,     50, 65, 50, REG_MID},
    {"Warm",       MODE_MIXOLYDIAN, 50, 65, 55, REG_MID},
    {"Reflective", MODE_DORIAN,     50, 65, 45, REG_MID},
    {"Melancholy", MODE_AEOLIAN,    45, 60, 35, REG_LOWMID},
    {"Mysterious", MODE_PHRYGIAN,   40, 55, 25, REG_LOW},
};
static const struct {
    int8_t voice, boct, bassoct;
} REG[4] = {
    {75,  1,  0},   /* high */
    {50,  0,  0},   /* mid */
    {35,  0,  0},   /* low-mid */
    {25,  0, -1},   /* low */
};
static const uint8_t TEX_SOUND[USER_NTEXTURES] = {1, 0, 2};   /* wind->trees(1), surf(0), birds(2) */

const char *user_mood_name(int mood)
{
    return ((unsigned)mood < USER_NMOODS) ? MOOD[mood].name : "";
}

const char *user_texture_name(int texture)
{
    static const char *const N[USER_NTEXTURES] = {"Wind", "Surf", "Birds"};
    return ((unsigned)texture < USER_NTEXTURES) ? N[texture] : "";
}

static int mood_ok(int m) { return (unsigned)m < USER_NMOODS; }
int user_def_ok(const user_def_t *d)
{
    if (!d)
        return 0;
    if (!mood_ok(d->primary))
        return 0;
    if (d->secondary != USER_NO_MOOD && (!mood_ok(d->secondary) || d->secondary == d->primary))
        return 0;
    if (!(d->drone || d->pad || d->bass || d->bells || d->beat))
        return 0;
    return 1;
}

static uint32_t xorshift32(uint32_t x)
{
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return x;
}

static int auto_root(uint32_t seed)
{
    uint32_t x = seed ? seed : 0x9E3779B9u;
    x = xorshift32(x ^ 0x9E3779B9u);
    return (int)(x % 12u);
}

static int16_t clamp16(int v, int lo, int hi)
{
    if (v < lo)
        v = lo;
    if (v > hi)
        v = hi;
    return (int16_t)v;
}

int gen_user_piece(const user_def_t *d, struct slot_tag *sp)
{
    slot_t *s = sp;
    int16_t base[P_NPARAMS];
    uint16_t base_pool;
    int p, m2, lo, hi, bright, bpm, reg, root, mode, speed;
    uint32_t x;

    if (!s || !user_def_ok(d))
        return -1;
    {
        unsigned char *z = (unsigned char *)s;
        unsigned i;
        for (i = 0; i < (unsigned)sizeof *s; i++)
            z[i] = 0;
    }

    m2 = d->secondary == USER_NO_MOOD ? d->primary : d->secondary;
    mode = MOOD[d->primary].mode;
    lo = (MOOD[d->primary].lo + MOOD[m2].lo + 1) / 2;
    hi = (MOOD[d->primary].hi + MOOD[m2].hi + 1) / 2;
    bright = (MOOD[d->primary].bright + MOOD[m2].bright) / 2;
    reg = MOOD[d->primary].reg;
    speed = d->speed > 100 ? 100 : d->speed;

    en_piece(0, base, &base_pool);
    for (p = 0; p < P_NPARAMS; p++)
        s->par[p] = base[p];
    s->pool = EN_MODE_POOL[mode];

    bpm = lo + speed * (hi - lo) / 100;
    bpm = bpm < 30 ? 30 : bpm > 120 ? 120 : bpm;
    s->par[P_MODE] = (int16_t)mode;
    s->par[P_BRIGHT] = (int16_t)bright;
    s->par[P_TEMPO] = (int16_t)bpm;
    s->par[P_VOICE] = REG[reg].voice;
    s->par[P_BOCT] = REG[reg].boct;
    s->par[P_BASSOCT] = REG[reg].bassoct;

    s->par[P_DENSITY] = clamp16(base[P_DENSITY] * (40 + speed) / 100, 0, 100);
    s->par[P_EVOLVE] = clamp16(base[P_EVOLVE] * (40 + speed) / 100, 0, 100);
    s->par[P_DRIFT] = clamp16(base[P_DRIFT] * (160 - speed) / 100, 0, 100);

    if (!d->pad)
        s->par[P_PAD] = 0;
    if (!d->bells)
        s->par[P_BELLS] = 0;
    if (!d->bass)
        s->par[P_BASS] = 0;
    if (!d->beat)
        s->par[P_PULSE] = 0;

    root = d->root == USER_ROOT_AUTO ? auto_root(d->seed) : (int)d->root;
    s->par[P_ROOT] = clamp16(root, 0, 11);

    s->par[P_DRSOUND] = TEX_SOUND[d->texture < USER_NTEXTURES ? d->texture : USER_TEX_WIND];
    if (d->drone) {
        int dial = d->drone_dial < 1 ? 1 : d->drone_dial > 10 ? 10 : d->drone_dial;
        s->par[P_DRONE] = (int16_t)(dial * 10);
        s->par[P_DRTEXT] = clamp16(20 + dial * 4, 0, 100);
        s->par[P_DRTONE] = clamp16(30 + dial * 4, 0, 100);
    } else {
        s->par[P_DRONE] = 0;
    }
    s->par[P_SILENCE] = d->silences ? 1 : 0;

    gen_org_defaults_out(s->org, s->org_seed);
    if (d->bells) {
        int bv = (int)d->bells - 1;
        if (bv >= N_BELLVOICE)
            bv = N_BELLVOICE - 1;
        s->org[ORG_BELLS].bell_voice = (uint8_t)bv;
    }
    s->org[ORG_PAD].density = (uint8_t)clamp16(50 + speed * 5 / 10, 0, 100);
    s->org[ORG_BELLS].density = (uint8_t)clamp16(30 + speed * 7 / 10, 0, 100);
    s->org[ORG_BASS].density = (uint8_t)clamp16(50 + speed * 5 / 10, 0, 100);
    s->org[ORG_PULSE].density = (uint8_t)clamp16(30 + speed * 7 / 10, 0, 100);
    for (p = 0; p < N_ORG; p++) {
        x = xorshift32((d->seed ? d->seed : 0x9E3779B9u) ^ (0x9E3779B9u * (uint32_t)(p + 1)));
        x = xorshift32(x);
        if (!x)
            x = 0xA5A5A5A5u + (uint32_t)p;
        s->org_seed[p] = x;
    }
    gen_ix_defaults_out(s->ix);
    return 0;
}
