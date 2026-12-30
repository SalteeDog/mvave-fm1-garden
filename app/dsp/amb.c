/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The instrument (amb.h). One compilation unit, -O2. */
#include "amb.h"
#include "fastmath.h"

#if defined EN_HOST || defined PLAT_HOST
#define EN_POOL
#else
#define EN_POOL __attribute__((section(".pool")))
#endif
#define BARRIER() __asm__ volatile("" ::: "memory")

const char *const EN_NOTE_NAME[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
const char *const EN_MODE_NAME[EN_NMODES] = {"Ionian", "Dorian", "Phrygian", "Lydian", "Mixolyd.", "Aeolian",
                                             "Pent maj", "Pent min"};
#define B(a, b, c, d, e, f, g) (1u << (a) | 1u << (b) | 1u << (c) | 1u << (d) | 1u << (e) | 1u << (f) | 1u << (g))
const uint16_t EN_MODE_POOL[EN_NMODES] = {
    B(0, 2, 4, 5, 7, 9, 11), B(0, 2, 3, 5, 7, 9, 10), B(0, 1, 3, 5, 7, 8, 10), B(0, 2, 4, 6, 7, 9, 11),
    B(0, 2, 4, 5, 7, 9, 10), B(0, 2, 3, 5, 7, 8, 10), B(0, 2, 4, 7, 9, 9, 9),  B(0, 3, 5, 7, 10, 10, 10)};
#undef B
const uint8_t EN_LOOP_LEN[EN_NLOOP] = {13, 17, 23, 29};
const uint8_t EN_DRUM_N[EN_NDRUM] = {16, 12, 7};

static const en_param_t PARAMS[P_NPARAMS] = {
    {"Pad", 0, 100, 60},      {"Bells", 0, 100, 65},    {"Bass", 0, 100, 45},     {"Pulse", 0, 100, 40},
    {"Density", 0, 100, 40},  {"Evolve", 0, 100, 35},   {"Drift", 0, 100, 25},    {"Hits", 0, 100, 35},
    {"Echo", 0, 100, 45},     {"Echo time", 0, 5, 3},   {"Reverb", 0, 100, 65},   {"Size", 0, 100, 80},
    {"Bright", 0, 100, 40},   {"Swell", 0, 100, 60},    {"Bell tone", 0, 100, 50}, {"Motion", 0, 100, 50},
    {"Tune", -50, 50, 0},     {"MIDI out", 0, 1, 1},    {"Tempo", 30, 120, 72},   {"Root", 0, 11, 2},
    {"Mode", 0, EN_NMODES - 1, 1}, {"Bell oct", -2, 2, 0}, {"Pad tone", 0, 1, 0},
    {"Bass oct", -1, 1, 0},   {"Glide", 0, 100, 20},    {"Fifth", 0, 100, 35},
    {"Swing", 0, 100, 0},     {"Hats", 0, 100, 50},     {"Event", 0, 100, 50},
    {"Drone", 0, 100, 0},     {"Texture", 0, 100, 45},  {"Movement", 0, 100, 40}, {"Tone", 0, 100, 50},
    {"Sound", 0, 2, 0},      {"Timbre", 0, 100, 0},     {"Shape", 0, 100, 0},     {"ETone", 0, 100, 100},
    {"Width", 0, 100, 0},    {"Cutoff", 0, 100, 100},   {"Resonance", 0, 100, 0}, {"Sweep", 0, 100, 0},
    {"Depth", 0, 100, 0},    {"Harmony", 0, 100, 0},    {"Voicing", 0, 100, 50},
    {"Silence", 0, 1, 0},
};
const en_param_t *en_param_info(int i) { return (i >= 0 && i < P_NPARAMS) ? &PARAMS[i] : &PARAMS[0]; }

/* the pieces: eight recipes for the whole garden (the FM-1's PRESETS, the web app's cards). Tune and
 * MIDI out are taken from here by neither: they belong to the player, not the piece */
/*                     Pad Bel Bas Pul  Den Evo Dri Hit  Ech ET Rev Siz  Bri Swe Ton Mot  Tun MI Tem Rt Md Oc  PT  BO Gli Fif  Swi Hat
 * (PT: the pad's colour, 0 Rhodes, 1 Voices; BO: the bass's octave) */
static const struct {
    const char *name;
    int8_t v[P_NPARAMS];
} PIECES[EN_NPIECES] = {
    {"Immortality",  {60, 70, 45, 35, 45, 35, 25, 30, 40, 3, 75, 82, 55, 68, 65, 50, 0, 1, 72, 2, 1, 0, 0, 0, 20, 35, 0, 45, 50, 0, 45, 40, 50, 0, 0, 0, 100, 0, 100, 0, 0, 0, 0, 50, 0}},
    {"Nostalgia",    {65, 35, 50, 0, 25, 30, 45, 0, 65, 4, 88, 96, 25, 82, 30, 35, 0, 1, 56, 10, 5, -1, 0, -1, 45, 25, 0, 50, 35, 28, 55, 30, 25, 1, 20, 60, 45, 0, 100, 0, 0, 0, 0, 50, 0}},
    {"Identity",     {85, 45, 35, 55, 55, 60, 30, 45, 35, 2, 60, 70, 60, 65, 40, 65, 0, 1, 84, 5, 3, 0, 1, 0, 30, 40, 20, 65, 70, 0, 45, 40, 50, 0, 55, 30, 70, 0, 100, 0, 0, 0, 0, 50, 0}},
    {"Mirror",       {45, 80, 35, 25, 65, 55, 30, 20, 75, 2, 80, 90, 70, 50, 85, 60, 0, 1, 100, 7, 4, 1, 0, 0, 15, 50, 0, 55, 65, 0, 45, 40, 50, 0, 80, 20, 85, 0, 100, 0, 0, 0, 0, 50, 0}},
    {"Stalker",      {40, 25, 60, 45, 30, 25, 60, 30, 55, 4, 75, 85, 15, 75, 20, 45, 0, 1, 64, 6, 2, -2, 0, -1, 55, 10, 15, 45, 45, 40, 65, 45, 20, 1, 30, 70, 25, 0, 100, 0, 0, 0, 0, 50, 0}},
    {"Coast",        {55, 55, 35, 0, 20, 25, 50, 0, 80, 5, 85, 95, 45, 85, 60, 30, 0, 1, 68, 9, 6, -1, 0, 0, 35, 20, 0, 50, 25, 45, 70, 35, 40, 0, 10, 50, 70, 0, 100, 0, 0, 0, 0, 50, 0}},
    {"Slowness",     {70, 30, 40, 0, 15, 20, 70, 0, 70, 5, 90, 98, 30, 90, 50, 25, 0, 1, 44, 3, 7, -1, 1, -1, 60, 15, 0, 50, 20, 35, 40, 20, 30, 2, 0, 80, 40, 0, 100, 0, 0, 0, 0, 50, 0}},
    {"50 Miles",     {55, 75, 45, 60, 65, 55, 20, 60, 35, 1, 65, 75, 75, 55, 75, 65, 0, 1, 112, 4, 0, 1, 0, 0, 10, 45, 25, 75, 80, 0, 45, 40, 50, 0, 70, 15, 95, 0, 100, 0, 0, 0, 0, 50, 0}},
};

const char *en_piece_name(int i) { return PIECES[(unsigned)i < EN_NPIECES ? i : 0].name; }
void en_piece(int i, int16_t *par, uint16_t *pool)
{
    int p;
    i = (unsigned)i < EN_NPIECES ? i : 0;
    for (p = 0; p < P_NPARAMS; p++)
        par[p] = PIECES[i].v[p];
    *pool = EN_MODE_POOL[PIECES[i].v[P_MODE]];
}

static const char *const ETIME_NAME[6] = {"1/4.", "1/2", "1/2.", "1 bar", "2 bars", "4 bars"};
static const float ETIME_BEATS[6] = {1.5f, 2.0f, 3.0f, 4.0f, 8.0f, 16.0f};

static int voice_shift(int v) { return (v - 50) * 24 / 100; }   /* Voicing: ±12 semitones about the middle */
static char *itoa_s(int v, char *b)
{
    char t[8];
    int n = 0, neg = v < 0;
    if (neg)
        v = -v;
    do {
        t[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v && n < 6);
    if (neg)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
    return b;
}

static float drift_secs(int v) { return 20.0f * fm_exp2f((float)v * 0.039069f); }   /* 20 s .. 5 min */

void en_param_text(int i, int v, char *b)
{
    static const char *const ONOFF[2] = {"Off", "On"};
    const char *s = 0;
    if (i == P_ETIME)
        s = ETIME_NAME[(unsigned)v < 6u ? v : 0];
    else if (i == P_MIDI)
        s = ONOFF[v ? 1 : 0];
    else if (i == P_PADTONE)
        s = v ? "Voices" : "Rhodes";
    else if (i == P_DRSOUND) {
        static const char *const n[3] = {"Surf", "Wind", "Birds"};
        s = n[(unsigned)v < 3u ? (unsigned)v : 0u];
    }
    else if (i == P_SILENCE)
        s = ONOFF[v ? 1 : 0];
    else if (i == P_MODE)
        s = EN_MODE_NAME[(unsigned)v < EN_NMODES ? v : 0];
    else if (i == P_ROOT)
        s = EN_NOTE_NAME[(unsigned)v < 12u ? v : 0];
    if (s) {
        int k = 0;
        while (s[k] && k < 9) {
            b[k] = s[k];
            k++;
        }
        b[k] = 0;
        return;
    }
    if (i == P_DRIFT) {
        int sec = (int)(drift_secs(v) + 0.5f);
        if (sec < 60) {
            b = itoa_s(sec, b);
            *b++ = 's';
            *b = 0;
        } else {
            b = itoa_s(sec / 60, b);
            *b++ = ':';
            *b++ = (char)('0' + sec % 60 / 10);
            *b++ = (char)('0' + sec % 10);
            *b = 0;
        }
        return;
    }
    if (i == P_SWING) {                          /* as a swing percentage: 50% (straight) .. 75% */
        b = itoa_s(50 + v / 4, b);
        *b++ = '%';
        *b = 0;
        return;
    }
    if (i == P_VOICE) {                          /* the register: from the middle, in semitones */
        int st = voice_shift(v);
        if (st > 0)
            *b++ = '+';
        else if (st < 0)
            *b++ = '-';
        b = itoa_s(st < 0 ? -st : st, b);
        *b++ = 's';
        *b = 0;
        return;
    }
    if ((i == P_TUNE || i == P_BOCT || i == P_BASSOCT) && v > 0)
        *b++ = '+';
    itoa_s(v, b);
}

/* ------------------------------------------------------- the pure parts --- */
uint32_t en_euclid(int k, int n, int rot)
{
    /* Bjorklund's algorithm (as Toussaint's "The Euclidean Algorithm Generates Traditional Musical
     * Rhythms"): k groups "x" and n - k groups ".", the remainders folded onto the heads until at most
     * one remains. Groups are bit strings, LSB first: (bits, length). */
    uint32_t gb[32], m = 0;
    uint8_t gl[32];
    int ng, heads, tails, i, pos = 0;
    if (n <= 0 || n > 32 || k <= 0)
        return 0;
    if (k > n)
        k = n;
    for (i = 0; i < n; i++) {
        gb[i] = i < k ? 1u : 0u;
        gl[i] = 1;
    }
    ng = n;
    heads = k;
    tails = n - k;
    while (tails > 1 && heads > 0) {
        int pairs = heads < tails ? heads : tails;
        for (i = 0; i < pairs; i++) {           /* a tail onto each head */
            gb[i] |= gb[ng - pairs + i] << gl[i];
            gl[i] = (uint8_t)(gl[i] + gl[ng - pairs + i]);
        }
        if (heads > tails) {                    /* the unpaired heads become the new tails */
            tails = heads - pairs;
            heads = pairs;
        } else {
            tails -= pairs;
            heads = pairs;
        }
        ng = heads + tails;
    }
    for (i = 0; i < ng; i++) {
        uint32_t j;
        for (j = 0; j < gl[i]; j++)
            if (gb[i] >> j & 1u)
                m |= 1u << (((pos + (int)j + rot) % n + n) % n);
        pos += gl[i];
    }
    return m;
}

int en_scale(uint32_t pool, int *steps)
{
    int i, m = 0;
    pool |= 1u;
    for (i = 0; i < 12; i++)
        if (pool >> i & 1u)
            steps[m++] = i;
    return m;
}

static int16_t par[P_NPARAMS];
int en_chord_tones(uint32_t pool, int root, int deg, int *pcs)
{
    static const uint8_t OFF[7] = {0, 2, 4, 6, 1, 3, 5};   /* stacked thirds, then what's left */
    int st[12], m = en_scale(pool, st), want, n = 0, i, j, harm = par[P_HARM];
    want = m >= 6 ? 4 : 3;
    if (harm > 0 && want < 4)
        want = 4;                            /* Harmony prefers a fourth colour over a doubled root */
    deg = ((deg % m) + m) % m;
    for (i = 0; i < 7 && n < want; i++) {
        int o = OFF[i];
        if (i == 3) {                        /* the colour tone: the 7th, or the 9th, or the 11th */
            if (harm >= 67)
                o = OFF[5];
            else if (harm >= 33)
                o = OFF[4];
        }
        {
            int pc = (root + st[(deg + o) % m]) % 12, dup = 0;
            for (j = 0; j < n; j++)
                dup |= pcs[j] == pc;
            if (!dup)
                pcs[n++] = pc;
        }
    }
    return n;
}

static int nearest(int from, int pc, int lo, int hi)    /* the note of class pc nearest from, in lo..hi */
{
    int n = from + ((pc - from) % 12 + 12) % 12;          /* at or above */
    if (n - from > 6)
        n -= 12;
    while (n < lo)
        n += 12;
    while (n > hi)
        n -= 12;
    return n;
}

void en_voice_lead(const int *from, const int *pcs, int nt, int *to, int lo, int hi)
{
    static const uint8_t PERM[24][4] = {
        {0, 1, 2, 3}, {0, 1, 3, 2}, {0, 2, 1, 3}, {0, 2, 3, 1}, {0, 3, 1, 2}, {0, 3, 2, 1},
        {1, 0, 2, 3}, {1, 0, 3, 2}, {1, 2, 0, 3}, {1, 2, 3, 0}, {1, 3, 0, 2}, {1, 3, 2, 0},
        {2, 0, 1, 3}, {2, 0, 3, 1}, {2, 1, 0, 3}, {2, 1, 3, 0}, {2, 3, 0, 1}, {2, 3, 1, 0},
        {3, 0, 1, 2}, {3, 0, 2, 1}, {3, 1, 0, 2}, {3, 1, 2, 0}, {3, 2, 0, 1}, {3, 2, 1, 0}};
    int t[4], p, v, best = 1 << 30;
    for (v = 0; v < 4; v++)
        t[v] = pcs[v < nt ? v : 0];                        /* three tones: the root doubled */
    for (p = 0; p < 24; p++) {
        int c = 0, n[4], a, b;
        for (v = 0; v < 4; v++) {
            n[v] = nearest(from[v], t[PERM[p][v]], lo, hi);
            c += n[v] > from[v] ? n[v] - from[v] : from[v] - n[v];
        }
        for (a = 0; a < 4; a++)                            /* no two voices on one note */
            for (b = a + 1; b < 4; b++)
                if (n[a] == n[b])
                    c += 40;
        if (c < best) {
            best = c;
            for (v = 0; v < 4; v++)
                to[v] = n[v];
        }
    }
}

const char *en_chord_name(const int *pcs, int n, char *buf)
{
    uint32_t iv = 0;
    int i, k = 0, third, fifth;
    const char *q = "", *r = EN_NOTE_NAME[pcs[0] % 12];
    for (i = 1; i < n; i++)
        iv |= 1u << ((pcs[i] - pcs[0] + 12) % 12);
    third = iv >> 4 & 1u ? 4 : iv >> 3 & 1u ? 3 : 0;
    fifth = iv >> 7 & 1u ? 7 : iv >> 6 & 1u ? 6 : iv >> 8 & 1u ? 8 : 0;
    if (third == 4) {
        q = fifth == 8 ? "aug" : iv >> 11 & 1u ? "M7" : iv >> 10 & 1u ? "7" : iv >> 9 & 1u ? "6"
            : iv >> 2 & 1u ? "add9" : "";
    } else if (third == 3) {
        if (fifth == 6)
            q = iv >> 10 & 1u ? "m7b5" : iv >> 9 & 1u ? "dim7" : "dim";
        else
            q = iv >> 10 & 1u ? "m7" : iv >> 11 & 1u ? "mM7" : iv >> 9 & 1u ? "m6" : iv >> 2 & 1u ? "madd9" : "m";
    } else {
        q = iv >> 5 & 1u ? (iv >> 10 & 1u ? "7sus4" : "sus4") : iv >> 2 & 1u ? "sus2" : "5";
    }
    while (*r)
        buf[k++] = *r++;
    while (*q)
        buf[k++] = *q++;
    buf[k] = 0;
    return buf;
}

/* ------------------------------------------------------------ commands --- */
enum { C_SET, C_POOL, C_PLAY, C_NEXT, C_FREEZE, C_SEED, C_RESED, C_PANIC, C_CLOCK, C_REGROW };
#define QN 64u
static uint32_t q[QN];
static volatile uint32_t q_w, q_r;
static void post(uint32_t c, int a, int b)
{
    uint32_t w = q_w;
    if (w - q_r >= QN)
        return;                                   /* full: dropped (never, at the UI's rate) */
    q[w % QN] = c << 24 | ((uint32_t)a & 0xFFu) << 16 | ((uint32_t)b & 0xFFFFu);
    BARRIER();
    q_w = w + 1;
}
void en_set(int p, int v) { post(C_SET, p, v); }
void en_pool(uint32_t pool) { post(C_POOL, 0, (int)(pool & 0xFFFu)); }
void en_play(int on) { post(C_PLAY, on, 0); }
void en_next(void) { post(C_NEXT, 0, 0); }
void en_freeze(int on) { post(C_FREEZE, on, 0); }
void en_seed(uint32_t s) { post(C_SEED, 0, (int)(s & 0xFFFFu)); }
void en_reseed(uint32_t s) { post(C_RESED, (int)(s >> 16), (int)(s & 0xFFFFu)); }
void en_panic(void) { post(C_PANIC, 0, 0); }
void en_clock(int msg) { post(C_CLOCK, msg, 0); }
void en_regrow(void) { post(C_REGROW, 0, 0); }

/* -------------------------------------------------------------- state --- */
volatile uint8_t en_playing, en_frozen, en_ext;
volatile uint8_t en_chord[EN_NPAD], en_chord_root, en_chord_n;
volatile float en_drift, en_pad_level, en_bass_level;
volatile uint8_t en_loop_pos[EN_NLOOP];
volatile int8_t en_loop_note[EN_NLOOP][EN_LOOP_MAX];
volatile float en_loop_glow[EN_NLOOP];
volatile uint8_t en_drum_pos[EN_NDRUM];
volatile uint32_t en_drum_pat[EN_NDRUM];
volatile float en_drum_glow[EN_NDRUM];
volatile uint32_t en_bars;
volatile float en_arc;
volatile uint8_t en_pulse_rest;
volatile uint8_t en_pad_note[EN_NPAD];
volatile float en_pad_amp[EN_NPAD];

static uint32_t pool = 0xAADu;                  /* Ionian until told */
static int nsteps, steps[12];                   /* the scale */
static int deg;                                 /* the chord's scale degree */
static int chord_pcs[4], chord_nt;
static float tunefac = 1.0f;
static uint32_t rng = 0x9E3779B9u;

static uint32_t rnd(void)                       /* Marsaglia's xorshift (Xorshift RNGs, 2003): shifts 13, 17, 5 */
{
    uint32_t x = rng;
    x = x ^ (x << 13);
    x = x ^ (x >> 17);
    rng = x ^ (x << 5);
    return rng;
}
static float frand(void) { return (float)(rnd() >> 8) * (1.0f / 16777216.0f); }

/* GARDEN Phase 2: each organism may draw from its own reproducible stream. A seed of 0 is "unseeded": the
 * organism draws from the shared rng (exactly as AMB-1 always did), so the default garden is unchanged. */
static uint32_t org_rng[N_ORG], org_seen[N_ORG];
static void org_seed_reset(org_id_t og);         /* forward: defined with the memory/tendency state */

static void org_streams(void)                   /* pick up a changed seed (called from gen_render_sync) */
{
    int o;
    for (o = 0; o < N_ORG; o++) {
        uint32_t s = gen_org_seed((org_id_t)o);
        if (org_seen[o] != s) {
            org_seen[o] = s;
            org_rng[o] = s;                     /* 0: unseeded (falls back to rnd) */
            org_seed_reset((org_id_t)o);        /* a new seed: fresh memory and disposition */
        }
    }
}
static uint32_t org_rnd(org_id_t og)
{
    uint32_t x;
    if (og >= N_ORG || !org_rng[og])
        return rnd();
    x = org_rng[og];
    x = x ^ (x << 13);
    x = x ^ (x >> 17);
    org_rng[og] = x ^ (x << 5);
    return org_rng[og];
}
static float org_frand(org_id_t og) { return (float)(org_rnd(og) >> 8) * (1.0f / 16777216.0f); }
static int org_irand(org_id_t og, int n) { return n > 0 ? (int)((org_rnd(og) >> 8) % (uint32_t)n) : 0; }

/* GARDEN Phase 2 memory: each organism remembers a short history of what it last sounded — a fixed,
 * bounded budget (8 notes a ring, 32 bytes + four pointers in all). A phrase can then echo itself, or a
 * note be avoided: the spec's motifs, phrase development and return. Pushed and read only from the
 * organism's own decisions, so a fixed seed replays it exactly. */
#define EN_MEM 8
static uint8_t mem_note[N_ORG][EN_MEM];
static uint8_t mem_w[N_ORG];
static int8_t pulse_last_dir;                  /* the pulse: its last turn, remembered (avoid a repeat) */

static void mem_clear(org_id_t og) { if (og < N_ORG) mem_w[og] = 0; }
static void mem_push(org_id_t og, uint8_t note)
{
    if (og >= N_ORG)
        return;
    mem_note[og][mem_w[og] % EN_MEM] = note;
    mem_w[og]++;
}
static int mem_recent(org_id_t og, uint8_t note, int n)   /* among the n last remembered (n <= EN_MEM) */
{
    int i, w = (int)mem_w[og];
    for (i = 1; i <= n && i <= EN_MEM; i++)
        if (mem_note[og][(w - i + EN_MEM) % EN_MEM] == note)
            return 1;
    return 0;
}
static uint8_t mem_pick(org_id_t og)            /* a remembered note, 0 if the memory is empty */
{
    int n = (int)mem_w[og];
    uint8_t x;
    if (!n)
        return 0;
    n = n < EN_MEM ? n : EN_MEM;
    x = mem_note[og][(org_rnd(og) >> 8) % n];
    return x;                                    /* 0 is the chord's root, a real bell note too */
}

/* GARDEN Phase 2 tendencies: each organism's slow disposition toward action (0 shy .. 1 bold; 0.5 the
 * middle, where nothing changes). It drifts to a new target every few minutes, drawn from its own stream,
 * and weighs on its Probability and Density decisions. Fixed state, no allocation, deterministic. */
static float tend[N_ORG], tend_tgt[N_ORG];
static uint32_t tend_left[N_ORG];
static float tend_effect(org_id_t og) { return 0.6f + 0.8f * tend[og < N_ORG ? og : 0]; }  /* 0.5 -> 1.0 */

/* GARDEN Phase 3 interactions: one organism's recent activity reaches its peers through the saved 4 x 4
 * mode/strength/timing matrix (org.c). infl_in[o] is the smoothed pull its peers have on it: positive
 * supports/imitation, negative avoidance/competition. Fixed state, deterministic.
 * (infl_publish, en_infl and en_infl_sig are defined below, after the engines, once their levels exist.) */
static float infl_sig[N_ORG];
static float infl_in[N_ORG];

static void pan_seed_reset(org_id_t og);         /* forward: the stereo place's own slow stream */

static void org_seed_reset(org_id_t og)
{
    if (og >= N_ORG)
        return;
    mem_clear(og);
    pan_seed_reset(og);
    tend[og] = tend_tgt[og] = 0.5f;
    tend_left[og] = 1;
    if (og == ORG_PULSE)
        pulse_last_dir = 0;
}

static void tend_step(uint32_t n)               /* once a chunk (control): the tendencies' slow lean */
{
    int o;
    for (o = 0; o < N_ORG; o++) {
        if (tend_left[o] <= n) {
            tend_tgt[o] = 0.2f + 0.6f * org_frand((org_id_t)o);
            tend_left[o] = (uint32_t)((120.0f + 240.0f * org_frand((org_id_t)o)) * EN_SR);
        } else
            tend_left[o] -= n;
        tend[o] += (tend_tgt[o] - tend[o]) * (float)n * (1.0f / (90.0f * EN_SR));  /* a slow lean */
    }
}

static void midi(uint32_t st, uint32_t d1, uint32_t d2)
{
    if (par[P_MIDI])
        en_midi_out(st, d1, d2);
}

/* --------------------------------------------------------- GARDEN routing --- */
static float arcm;                             /* forward: the slow arc, -1 sparse .. +1 full (times Motion) */
static float arc, arc_tgt;                     /* forward: the arc itself, and where it is going */
static uint32_t arc_left;                      /* forward: samples until the arc turns */

/* The environment, refreshed each block; organisms read it, the router and UI read it. */
gen_env_t gen_env;

/* The legacy layer's gate: 1 while DEST_LEGACY is routed, slewed to 0 when it is not, so a reroute mutes
 * the layer without a click and without stopping its generation (the event engine and USB still receive). */
static float legacy_gain[N_ORG];

/* an organism's five controls as 0..1 factors (100 = the full, unchanged behaviour, the default). */
static float getf(uint8_t v) { return v > 0 ? (float)v * 0.01f : 0.0f; }
static int org_on(org_id_t o) { org_param_t *p = gen_org_param(o); return p ? p->activity != 0 : 1; }
static float org_prob(org_id_t o)      { org_param_t *p = gen_org_param(o); return p ? getf(p->probability) * tend_effect(o) * (1.0f + infl_in[o]) : 1.0f; }
static float org_density(org_id_t o)   { org_param_t *p = gen_org_param(o); return p ? getf(p->density) * tend_effect(o) * (1.0f + infl_in[o]) : 1.0f; }
static float org_evolution(org_id_t o) { org_param_t *p = gen_org_param(o); return p ? getf(p->evolution) : 1.0f; }
static float org_motion(org_id_t o)    { org_param_t *p = gen_org_param(o); return p ? getf(p->motion) : 1.0f; }

/* USB delivery: the router's note events reach the wire as the engine always sent them (gated by P_MIDI). */
static void gen_usb_deliver_hook(uint8_t org, uint8_t ch, uint8_t pitch, uint8_t vel)
{
    org_param_t *p = gen_org_param((org_id_t)(org < N_ORG ? org : 0));
    if (p && p->activity == 0 && vel)
        return;                        /* a dormant organism sends nothing new; its offs still close */
    if (!par[P_MIDI])
        return;
    en_midi_out(vel ? 0x90u | ch : 0x80u | ch, pitch, vel);
}

/* internal delivery: the legacy engines are continuous (the pad breathes, the bass drones) or triggered
 * directly (bells, drums) by the generators themselves; the event engine is the additive destination, a
 * small polyphonic voice bank fed by the same routed events. DEST_EVENT is the event engine; DEST_LEGACY is
 * the layer's own sound, gated in the renders below. */
static int ev_note(uint8_t org, uint8_t pitch, uint8_t vel);
static void reply_midi_all_off(uint8_t org);
static void reply_midi_reset(void);
static void ev_all_off(uint8_t org);

static void gen_internal_note_hook(uint8_t org, uint8_t pitch, uint8_t vel)
{
    ev_note(org, pitch, vel);
}

static void gen_internal_off_hook(uint8_t org, uint8_t pitch, uint8_t vel)
{
    (void)pitch;
    (void)vel;
    ev_all_off(org);
}

static void gen_render_sync(void)
{
    org_streams();
    gen_env.tempo = (uint16_t)par[P_TEMPO];
    gen_env.pool = (uint16_t)pool;
    gen_env.root = (uint8_t)par[P_ROOT];
    gen_env.chord_n = (uint8_t)chord_nt;
    gen_env.playing = en_playing;
    gen_env.frozen = en_frozen;
    gen_env.energy = (int8_t)(arcm * 100.0f);
    gen_env.chord_root = (uint8_t)chord_pcs[0];
    gen_env.chord[0] = (uint8_t)chord_pcs[0];
    gen_env.chord[1] = (uint8_t)chord_pcs[1 % chord_nt];
    gen_env.chord[2] = (uint8_t)chord_pcs[2 % chord_nt];
    gen_env.chord[3] = (uint8_t)chord_pcs[3 % chord_nt];
}

static float mtof(float n) { return 440.0f * tunefac * fm_exp2f((n - 69.0f) * (1.0f / 12.0f)); }

/* a sine table: 1024 points a turn, plus one */
#define SN 1024
static float sint[SN + 1];
static inline float sine(float ph)              /* ph in turns, any value >= 0 */
{
    float x = (ph - (float)(int)ph) * (float)SN;
    int i = (int)x;
    float f = x - (float)i;
    return sint[i] + (sint[i + 1] - sint[i]) * f;
}

/* ------------------------------------------------------ the event engine --- */
/* An additive destination: a small polyphonic sine bank, its voices fed by the routed events. The legacy
 * layers are untouched; this is the new sound an organism reaches when DEST_EVENT is set. Fixed state, no
 * allocation. A note-off only closes a voice that has sounded for a moment, so a drum's immediate on/off
 * still speaks; the others ring out on their envelopes. */
#define EV_NVOICE 12
typedef struct {
    float ph, inc, amp, dec, att, pan, lp, att_rate;
    uint32_t life;                    /* samples since it started */
    uint8_t on, org, note;
} ev_voice_t;
static ev_voice_t evv[EV_NVOICE];
static float event_vol = 0.5f, event_timbre, event_shape, event_tone = 1.0f, event_lp_a = 1.0f;
static uint8_t ev_div[N_ORG];

static float ev_t60(int org)
{
    switch (org) {
    case ORG_PAD: return 3.0f;
    case ORG_BELLS: return 2.0f;
    case ORG_BASS: return 2.5f;
    default: return 0.45f;
    }
}

static void ev_off(uint8_t org, uint8_t pitch)
{
    int i;
    for (i = 0; i < EV_NVOICE; i++)
        if (evv[i].on && evv[i].org == org && evv[i].note == pitch && evv[i].life > 2205u)
            evv[i].on = 0;             /* a delayed off: let a struck drum's immediate off through */
}

static int ev_note(uint8_t org, uint8_t pitch, uint8_t vel)
{
    org_param_t *p;
    ev_voice_t *v = 0;
    int i, best = 0;
    float lo = 2.0f;
    if (org >= N_ORG)
        return 0;
    p = gen_org_param((org_id_t)org);
    if (!p)
        return 0;
    if (!vel) {
        ev_off(org, pitch);            /* an off closes a voice even as the routing changes */
        return 0;
    }
    if (!(p->dest & DEST_EVENT) || !p->activity || !p->event_send)
        return 0;                      /* Event Send: this organism's event-layer output only */
    if (!en_playing && p->transport != TR_ALWAYS)
        return 0;                      /* follow the global transport, or always run */
    if (p->clock_div) {                /* the per-organism clock division: 1/2, 1/4, 1/8 */
        uint8_t d = (uint8_t)(1u << p->clock_div);
        if (ev_div[org]++ % d)
            return 0;
    }
    for (i = 0; i < EV_NVOICE; i++) {  /* a free voice, or the quietest */
        if (!evv[i].on) {
            best = i;
            lo = -1.0f;
            break;
        }
        if (evv[i].amp < lo) {
            lo = evv[i].amp;
            best = i;
        }
    }
    v = &evv[best];
    v->on = 1;
    v->org = org;
    v->note = pitch;
    v->ph = 0.0f;
    v->inc = mtof((float)pitch) * (1.0f / EN_SR);
    v->pan = ((float)((pitch * 37u) % 101u) * 0.02f - 1.0f) * 0.6f;   /* a place per voice, not all centre */
    v->amp = (float)vel * (1.0f / 127.0f) * 0.5f * ((float)p->event_send * 0.01f);
    v->att = 0.0f;
    v->life = 0;
    v->lp = 0.0f;
    v->att_rate = 0.0025f * (1.0f - 0.9f * event_shape);
    v->dec = fm_expf(-6.9f / (ev_t60(org) * (1.0f + 2.0f * event_shape) * EN_SR));
    return 1;
}

static void ev_all_off(uint8_t org)
{
    int i;
    for (i = 0; i < EV_NVOICE; i++)
        if (evv[i].on && (org == 0xffu || evv[i].org == org))
            evv[i].on = 0;
    reply_midi_all_off(org);
}


/* ------------------------------------------------- slow random motion --- */
#define NMOD 9                                  /* 0..5 the pads', 6..8 the echo's */
#define NMOD_PAD 6
static struct {
    float v, tgt, rate;
    uint32_t left;                              /* samples until a new target */
} mod[NMOD];

static void mods_step(uint32_t n)
{
    int i;
    for (i = 0; i < NMOD; i++) {
        if (mod[i].left <= n) {
            float secs = 7.0f + 33.0f * frand();
            mod[i].tgt = frand() * 2.0f - 1.0f;
            mod[i].left = (uint32_t)(secs * EN_SR);
            mod[i].rate = (float)n / (secs * EN_SR * 0.5f);
        } else {
            mod[i].left -= n;
        }
        mod[i].v += (mod[i].tgt - mod[i].v) * fm_minf(mod[i].rate, 1.0f);
    }
}
/* -------------------------------------------------------- the stereo place --- */
/* Each organism has its own slow, seeded walk across the stereo field, separate from its musical RNG so
 * panning never perturbs a piece's notes. Spread sets how wide its base place is; Drift sets how far and
 * how often it wanders, and Evolution how quickly the destination changes. Constant-power panning keeps
 * the loudness steady as a voice crosses the middle. */
static struct {
    float v, tgt, rate;                         /* v -1..1: where, this chunk; the slow approach */
    uint32_t left;
} pans[N_ORG];
static uint32_t pan_rng[N_ORG];

static uint32_t pan_rand(org_id_t og)
{
    uint32_t x = pan_rng[og];
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return pan_rng[og] = x;
}

static float pan_frand(org_id_t og) { return (float)(pan_rand(og) >> 8) * (1.0f / 16777216.0f); }

static void pan_seed_reset(org_id_t og)
{
    uint32_t s = gen_org_seed(og);
    pan_rng[og] = s ? s ^ 0x9E3779B9u : 0xA5A5F00Du ^ (uint32_t)og * 2654435761u;
    if (!pan_rng[og])
        pan_rng[og] = 1u;
    pans[og].tgt = 0.0f;
    pans[og].left = 0;                          /* a new seed: a new walk, from where it was (no click) */
}

static void pan_step(uint32_t n)
{
    int o;
    for (o = 0; o < N_ORG; o++) {
        org_param_t *p = gen_org_param((org_id_t)o);
        if (!p || !p->pan_wander) {
            pans[o].v += (0.0f - pans[o].v) * fm_minf((float)n / (0.5f * EN_SR), 1.0f);
            continue;
        }
        if (pans[o].left <= n) {
            float secs = 6.0f + 42.0f * (1.0f - 0.01f * (float)p->evolution) + 8.0f * pan_frand((org_id_t)o);
            pans[o].tgt = pan_frand((org_id_t)o) * 2.0f - 1.0f;
            pans[o].left = (uint32_t)(secs * EN_SR);
            pans[o].rate = (float)n / (secs * EN_SR * 0.35f);
        } else {
            pans[o].left -= n;
        }
        pans[o].v += (pans[o].tgt - pans[o].v) * fm_minf(pans[o].rate, 1.0f);
    }
}

static float pan_base(org_id_t og, float base)  /* the base place, scaled by Spread */
{
    org_param_t *p = gen_org_param(og);
    return p ? base * 0.01f * (float)p->pan_spread : 0.0f;
}

static float pan_wander(org_id_t og)            /* Spread x Wander x the slow walk */
{
    org_param_t *p = gen_org_param(og);
    return p ? pans[og].v * 0.0001f * (float)p->pan_spread * (float)p->pan_wander : 0.0f;
}

static void pan_gains(float pn, float *gl, float *gr)   /* constant power, centred at unity */
{
    float a = (fm_clampf(pn, -1.0f, 1.0f) + 1.0f) * (FM_PI / 4.0f);
    *gl = fm_cosf(a) * 1.41421356f;
    *gr = fm_sinf(a) * 1.41421356f;
}

static float motion;                            /* 0..1: Motion */

/* ---------------------------------------------------------------- pad --- */
/* Breathing voices, as the sung tape loops of Music for Airports' "2/1": each voice swells in, hangs
 * and fades on its own cycle (unequal lengths, set by Swell), taking its note of the chord as it
 * starts, so the chord forms and dissolves rather than sitting there. The timbre: two saws a few
 * cents apart through two formant band-passes, a vowel that Bright moves from "oo" through "ah" to
 * "eh", with a little of the first formant's low-pass for body. */
typedef struct {
    float ph[2], inc[2];
    float note, target;                         /* MIDI: the note of this breath, the next one's */
    float t, rate, peak, amp;                   /* t 0..1 through the breath, per 32 samples */
    float ic[4];                                /* the two filters' states */
    float c1[4], c2[4];                         /* their coefficients: a1, a2, a3, k */
    float vib, pan;
    float hf;                                   /* a handoff's fade: 1 normal */
    uint8_t midi_note, hand;                    /* hand: 1 fading out of the old key, 2 into the new */
    uint8_t voices;                             /* this breath's colour: 0 Rhodes, 1 Voices */
} pad_t;
static pad_t pad[EN_NPAD];
static float pad_gate, pad_gain, pad_vol, bright, swell;
static const float PAD_PAN[EN_NPAD] = {-0.55f, -0.18f, 0.18f, 0.55f};
static const float BREATH[EN_NPAD] = {1.0f, 1.21f, 1.43f, 1.67f};    /* unequal cycles, as 2/1's 12..20 s loops */
static const float START_T[EN_NPAD] = {0.0f, 0.9f, 0.82f, 0.95f};    /* the first breaths overlap */
static const float VOWEL[4][2] = {{320.0f, 800.0f}, {480.0f, 900.0f}, {730.0f, 1090.0f}, {530.0f, 1840.0f}};
/* (arcm is forward-declared above, before gen_render_sync) */

static float breath(float t)                    /* rise, hang, fall, a short rest */
{
    if (t < 0.4f)
        return 0.5f - 0.5f * fm_cosf(FM_PI * t * 2.5f);
    if (t < 0.55f)
        return 1.0f;
    if (t < 0.9f)
        return 0.5f + 0.5f * fm_cosf(FM_PI * (t - 0.55f) * (1.0f / 0.35f));
    return 0.0f;
}

static void svf_coefs(float *c, float f, float k)
{
    float g = fm_tanf(FM_PI * fm_clampf(f, 40.0f, 16000.0f) * (1.0f / EN_SR));
    c[0] = 1.0f / (1.0f + g * (g + k));
    c[1] = g * c[0];
    c[2] = g * c[1];
    c[3] = k;
}

static void midi(uint32_t st, uint32_t d1, uint32_t d2);
static void pad_breathe(pad_t *v, int i)        /* a new breath: its length, its strength, its note */
{
    float secs = (4.0f + 0.12f * swell) * BREATH[i] * (0.85f + 0.3f * org_frand(ORG_PAD));
    float ret = mem_recent(ORG_PAD, (uint8_t)((int)v->target % 12), 6) ? 0.08f : 0.0f;
    mem_push(ORG_PAD, (uint8_t)((int)v->target % 12));   /* a tone it has sung, remembered */
    v->rate = 32.0f / (secs * EN_SR);
    v->peak = org_on(ORG_PAD) ? fm_minf(0.6f + 0.4f * org_frand(ORG_PAD) + ret, 1.0f) : 0.0f;  /* a return swells */
    if (en_playing && v->midi_note)
        gen_route_note(ORG_PAD, v->midi_note, 0);
    v->note = v->target;
    v->voices = (uint8_t)(par[P_PADTONE] != 0);
    v->midi_note = (uint8_t)v->target;
    if (en_playing && v->peak > 0.0f)
        gen_route_note(ORG_PAD, v->midi_note, (uint8_t)(50 + 40.0f * v->peak));
}

/* a new key (piece, root, scale): the voices still singing the old one fade out in about a second and
 * breathe again on the new chord; a voice at rest just takes its new note. Chord drift doesn't do
 * this: there the old notes are meant to hang over */
#define HAND_STEP (32.0f / (1.0f * EN_SR))
static void pad_handoff(void)
{
    int i;
    for (i = 0; i < EN_NPAD; i++) {
        pad_t *v = &pad[i];
        if (v->amp > 0.002f && ((float)v->midi_note != v->target || v->voices != (par[P_PADTONE] != 0)))
            v->hand = 1;
        else if (!v->hand)
            v->note = v->target;
    }
}

/* a chord change: a voice singing a note the new chord doesn't have fades out in about a second and
 * breathes in on its new note; a voice on a shared note holds it to the end of its breath */
static void pad_leave(void)
{
    int i, k;
    for (i = 0; i < EN_NPAD; i++) {
        pad_t *v = &pad[i];
        int pc = v->midi_note % 12, shared = 0;
        for (k = 0; k < chord_nt; k++)
            shared |= chord_pcs[k] == pc;
        if (v->amp > 0.002f && !shared && !v->hand)
            v->hand = 1;
        else if (v->amp <= 0.002f && !v->hand)
            v->note = v->target;
    }
}

static void pad_coefs(pad_t *v, int i)          /* every 32 samples: the breath, pitch, the vowel */
{
    float f, vw, f1, f2;
    int a;
    if (v->hand == 1) {                         /* out of the old key */
        v->hf -= HAND_STEP;
        if (v->hf <= 0.0f) {
            v->hf = 0.0f;
            v->hand = 2;
            v->t = 0.15f;                       /* a breath already rising, on the new chord */
            pad_breathe(v, i);
        }
    } else if (v->hand == 2) {                  /* into the new */
        v->hf += HAND_STEP * 0.6f;
        if (v->hf >= 1.0f) {
            v->hf = 1.0f;
            v->hand = 0;
        }
    }
    v->t += v->rate;
    if (v->t >= 1.0f) {
        v->t -= 1.0f;
        pad_breathe(v, i);
    }
    v->vib += (4.6f + 0.4f * (float)i) * 32.0f / EN_SR;
    if (v->vib >= 1.0f)
        v->vib -= 1.0f;
    f = mtof(v->note + 0.08f * motion * org_motion(ORG_PAD) * mod[i].v);    /* a slow drift, as tape */
    {
        float det = 2.5f + 0.5f * (float)par[P_PWIDTH], e = det * (1.0f / 1200.0f);   /* ±2.5 .. ±52.5 cents */
        v->inc[0] = f * fm_exp2f(-e) * (1.0f / EN_SR);
        v->inc[1] = f * fm_exp2f(e) * (1.0f / EN_SR);
    }
    vw = fm_clampf((float)bright * 0.01f + 0.25f * arcm + 0.2f * motion * mod[(i + 2) % NMOD_PAD].v, 0.0f, 1.0f) * 2.999f;
    a = (int)vw;
    vw -= (float)a;
    f1 = VOWEL[a][0] + (VOWEL[a + 1][0] - VOWEL[a][0]) * vw;
    f2 = VOWEL[a][1] + (VOWEL[a + 1][1] - VOWEL[a][1]) * vw;
    svf_coefs(v->c1, f1 * (1.0f + 0.03f * (float)i), 0.45f);
    svf_coefs(v->c2, f2 * (1.0f - 0.02f * (float)i), 0.3f);
}

static inline float blep_saw(float t, float dt)
{
    float y = 2.0f * t - 1.0f;
    if (t < dt) {
        float x = t / dt;
        y -= x + x - x * x - 1.0f;
    } else if (t > 1.0f - dt) {
        float x = (t - 1.0f) / dt;
        y -= x * x + x + x + 1.0f;
    }
    return y;
}

/* ------------------------------------------------------------------ bass --- */
static struct {
    float ph, inc, note, target, amp;
    uint8_t midi_note, rest;                    /* rest: sitting this chord out */
} bass;
static float bass_vol, glide_k = 1.0f / (0.25f * EN_SR);      /* glide_k: 1 / the glide's time in samples */

/* ----------------------------------------------------------------- bells --- */
#define NBELL 6
typedef struct {
    float cph, mph, cinc, minc, amp, adec, idx, idec, att, gl, gr;
    float arate, trem_ph, trem_inc, trem_depth;   /* instrument attack and Vibes tremolo */
    float namp, ndec, nlp;                        /* Air: the strike's filtered noise */
    int32_t wait;
    uint8_t on, note, loop;
} bell_t;
static bell_t bell[NBELL];
static float bell_vol, btone;
typedef struct {
    int ratio;              /* RATIO index; -1 keeps the BTONE/loop choice */
    float idx_scale, idx_t60, amp_scale, attack_scale, trem_hz, trem_depth;
} bell_inst_t;
static const bell_inst_t BELL_INST[N_BELLVOICE] = {
    {-1, 1.00f, 0.00f, 1.00f, 1.00f, 0.0f, 0.00f},   /* Bell: the current sound */
    { 4, 1.30f, 0.22f, 0.55f, 0.55f, 0.0f, 0.00f},   /* Glass */
    { 2, 0.55f, 0.18f, 0.35f, 1.20f, 0.0f, 0.00f},   /* Wood */
    { 1, 0.40f, 0.10f, 0.20f, 1.40f, 0.0f, 0.00f},   /* Pluck */
    { 0, 0.75f, 0.55f, 1.60f, 0.80f, 5.0f, 0.18f},   /* Vibes */
};
static int8_t loop_note[EN_NLOOP][EN_LOOP_MAX];
static uint8_t loop_vel[EN_NLOOP][EN_LOOP_MAX], loop_pos[EN_NLOOP];
static const uint8_t LOOP_BASE[EN_NLOOP] = {72, 67, 79, 62};     /* each loop's register */
static const float LOOP_PAN[EN_NLOOP] = {-0.6f, 0.35f, 0.7f, -0.25f};
static const float RATIO[5] = {1.0f, 2.0f, 3.0f, 3.5f, 4.77f};

/* ---------------------------------------------------------------- drone --- */
/* A sustained chord layer, not an organism: four voices, two partials each, slowly retuned to the pad's
 * chord. Texture detunes the second partial; Movement is a very slow amplitude/detune/pan LFO; Tone is a
 * one-pole low-pass. It feeds the same echo and reverb sends as the layers, and fades with the transport. */
#define N_DRONE 4
typedef struct {
    float ph[2], inc[2];
    float note, target;
    float lp, gl, gr, a0, a1, lfo_amp;
} drone_t;
static drone_t drone[N_DRONE];
enum { DRONE_SURF, DRONE_TREES, DRONE_BIRDS };
static float drone_vol, drone_tex, drone_move, drone_tone, drone_gate;
static float drone_lfo_ph, drone_lfo_inc, drone_alpha;
static uint8_t drone_sound, drone_sound_cur;
static float drone_tex_fade = 1.0f;
static float tree_hp[2], tree_lp[2], tree_hp_a, tree_lp_a, tree_amp;
static float leaf_gust = 1.0f, leaf_gust_tgt = 1.0f, leaf_env, leaf_peak, leaf_dec, leaf_att_inc;
static float leaf_gl = 1.0f, leaf_gr = 1.0f;
static uint32_t leaf_gust_left, leaf_wait, leaf_att_left, leaf_rng = 0x9E3779B9u;
static float bird_hp[2], bird_lp[2], bird_hp_a, bird_lp_a, bird_wind_amp, bird_level;
typedef struct {
    float ph, inc, inc_step, env, env_inc, dec, amp, gl, gr;
    uint32_t slope_left, att_left;
    uint8_t on;
} bird_t;
enum { N_BIRD = 2 };
static bird_t bird[N_BIRD];
static uint32_t bird_next, bird_wait, bird_calls, bird_rng = 0x6D2B79F5u;
static const float DRONE_PAN[N_DRONE] = {-0.5f, -0.15f, 0.15f, 0.5f};
/* the surf: two decorrelated pink-noise streams under the bed, swelled slowly by Movement */
static uint32_t surf_rng[2] = {0x1A2B3C4Du, 0x5E6F7A8Bu};
static float surf_pink[2][3], surf_hp[2], surf_lp[2];
static float surf_ph, surf_inc, surf_amp, surf_hp_a, surf_lp_a;

/* ----------------------------------------------------------------- pulse --- */
typedef struct {
    float ph, inc, inc_end, amp, adec, idx, x1, x2, att, mph[4], pend;
    int32_t wait;                               /* swing: samples until a hit that waits (pend: its velocity) */
    uint8_t on, note;
} drum_t;
static drum_t drum[EN_NDRUM];
static uint8_t drum_pos[EN_NDRUM];
static uint32_t drum_pat[EN_NDRUM];
static float pulse_vol, swing, hat_f = 0.9f, hat_open = 0.42f;
static float step_len, pulse_left;               /* a sixteenth, in samples; to the next MIDI clock pulse */
static uint32_t noise = 22222u;
static const uint8_t DRUM_KMAX[EN_NDRUM] = {5, 7, 3};
static const uint8_t DRUM_GM[EN_NDRUM] = {36, 42, 46};          /* kick, closed hat, open hat */
/* the hats' metal: four square waves at the 808's inharmonic ratios (Hz / EN_SR) */
static const float HAT_INC[4] = {304.4f / EN_SR, 369.6f / EN_SR, 522.7f / EN_SR, 800.0f / EN_SR};

/* ------------------------------------------------------------------ space --- */
static float echo_send, rev_send, echo_len, echo_len_t, echo_fb = 0.55f;
static float rev_in_gain = 1.0f;                /* falls to 0 while frozen */

/* -------------------------------------------------------------- harmony --- */
static void scale_set(void)
{
    nsteps = en_scale(pool, steps);
}

static int bell_note(int l, int off)            /* a loop slot's note, from the chord's degree */
{
    int d = deg + off, oct = d / nsteps, s = steps[d % nsteps], base, root = par[P_ROOT], n;
    base = LOOP_BASE[l] - ((LOOP_BASE[l] - root) % 12 + 12) % 12;   /* the root at or below the register */
    n = base + s + 12 * oct + 12 * par[P_BOCT];
    while (n > 103)
        n -= 12;
    while (n < 36)
        n += 12;
    return n;
}

static void pad_retarget(void)                  /* the chord's tones to the four voices */
{
    int from[4], to[4], i;
    chord_nt = en_chord_tones(pool, par[P_ROOT], deg, chord_pcs);
    for (i = 0; i < EN_NPAD; i++)
        from[i] = (int)(pad[i].target + 0.5f);
en_voice_lead(from, chord_pcs, chord_nt, to, 48 + voice_shift(par[P_VOICE]),
              77 + voice_shift(par[P_VOICE]));               /* Voicing: ±12 semitones, the window moved */
    for (i = 0; i < EN_NPAD; i++) {             /* each voice takes its note at its next breath */
        pad[i].target = (float)to[i];
        en_chord[i] = (uint8_t)to[i];
    }
    en_chord_root = (uint8_t)chord_pcs[0];
    en_chord_n = (uint8_t)chord_nt;
}

static void bass_to(int pc)
{
    int n = 36 + pc % 12 + 12 * par[P_BASSOCT];     /* C2..B2, an octave down or up */
    mem_push(ORG_BASS, (uint8_t)(n % 12));          /* a root it has sung, remembered */
    bass.target = (float)n;
    if (en_playing && bass.midi_note != n) {
        gen_route_note(ORG_BASS, bass.midi_note, 0);
        gen_route_note(ORG_BASS, (uint8_t)n, 80);
    }
    bass.midi_note = (uint8_t)n;
}

static float drift_left, drift_total, evolve;   /* evolve: Evolve, 0..1 */
static uint8_t change_pending, fifth_done;

static void drift_reset(void)
{
    drift_total = drift_secs(par[P_DRIFT]) * (0.7f + 0.6f * frand()) * EN_SR;
    drift_left = drift_total;
    fifth_done = 0;
}

static void chord_change(void)                  /* to another degree: the near, strong moves first */
{
    static const float W7[7] = {4.0f, 2.0f, 1.0f, 3.0f, 3.0f, 3.0f, 0.4f};
    float w[12], sum = 0.0f, r;
    int i;
    for (i = 0; i < nsteps; i++) {
        w[i] = i == deg ? 0.0f : nsteps == 7 ? W7[i] : i == 0 ? 3.0f : 1.5f;
        sum += w[i];
    }
    r = frand() * sum;
    for (i = 0; i < nsteps; i++) {
        r -= w[i];
        if (r <= 0.0f && w[i] > 0.0f)
            break;
    }
    if (i >= nsteps)
        i = deg == 0 ? (nsteps > 1 ? 1 : 0) : 0;
    deg = i;
    pad_retarget();
    pad_leave();
    bass_to(chord_pcs[0]);
    /* Evolve: the bass sometimes sits a chord out, more often when the arc is sparse */
    bass.rest = org_frand(ORG_BASS) < (evolve * 0.3f + 0.25f * fm_maxf(-arcm, 0.0f)) * org_evolution(ORG_BASS) * org_prob(ORG_BASS);
    if (!bass.rest && chord_nt >= 3 && mem_recent(ORG_BASS, (uint8_t)(chord_pcs[0] % 12), 4) &&
        org_frand(ORG_BASS) < 0.3f * org_evolution(ORG_BASS))
        bass_to(chord_pcs[2]);                  /* a root it remembers: it leans to the fifth instead */
    drift_reset();
}

/* ------------------------------------------------------------- the loops --- */
static int rand_offset(void)                    /* scale steps above the chord's degree (the bells) */
{
    if (org_frand(ORG_BELLS) < 0.72f) {          /* a chord tone, sometimes an octave up */
        int o = 2 * org_irand(ORG_BELLS, chord_nt);
        return o + (org_frand(ORG_BELLS) < 0.3f ? nsteps : 0);
    }
    return 1 + 2 * org_irand(ORG_BELLS, 3);      /* a passing note: the 2nd, 4th or 6th */
}

static int loop_count(int l)
{
    int i, c = 0;
    for (i = 0; i < EN_LOOP_LEN[l]; i++)
        c += loop_note[l][i] >= 0;
    return c;
}

static int loop_target(void)                    /* 0..5 notes: Density, swelled and thinned by the arc */
{
    float d = (float)par[P_DENSITY] * org_density(ORG_BELLS) * 0.05f * (1.0f + 0.8f * arcm);
    return (int)(fm_clampf(d, 0.0f, 5.0f) + org_frand(ORG_BELLS));
}
static uint8_t loop_rest[EN_NLOOP];             /* this pass: silent (Evolve) */

static void loop_add(int l)
{
    int len = EN_LOOP_LEN[l], i, s;
    for (i = 0; i < 8; i++) {
        s = org_irand(ORG_BELLS, len);
        if (loop_note[l][s] < 0) {
            loop_note[l][s] = (int8_t)rand_offset();
            loop_vel[l][s] = (uint8_t)(50 + org_irand(ORG_BELLS, 50));
            return;
        }
    }
}

static int loop_pick(int l)                     /* a random sounding slot, -1 none */
{
    int len = EN_LOOP_LEN[l], i, s = org_irand(ORG_BELLS, len);
    for (i = 0; i < len; i++, s = (s + 1) % len)
        if (loop_note[l][s] >= 0)
            return s;
    return -1;
}

static void loop_publish(int l)
{
    int i;
    for (i = 0; i < EN_LOOP_MAX; i++)
        en_loop_note[l][i] = i < EN_LOOP_LEN[l] ? loop_note[l][i] : -1;
}

/* A user-composed piece is marked by all four organism seeds being set. Its home chord is chosen from
 * the seed so the mode's identifying note is a chord tone, and the first bell loop carries that note. */
static int user_seeded(void)
{
    int o;
    for (o = 0; o < N_ORG; o++)
        if (!gen_org_seed((org_id_t)o))
            return 0;
    return 1;
}

static int mode_ident_index(void)               /* the mode's identifying scale degree (0..6), -1 none */
{
    if (pool != EN_MODE_POOL[par[P_MODE]])
        return -1;
    switch (par[P_MODE]) {
    case MODE_IONIAN: return 2;                 /* major 3rd (and 7th: see home_degree) */
    case MODE_DORIAN: return 5;                 /* natural 6th */
    case MODE_PHRYGIAN: return 1;               /* flat 2nd */
    case MODE_LYDIAN: return 3;                 /* sharp 4th */
    case MODE_MIXOLYDIAN: return 6;             /* flat 7th */
    case MODE_AEOLIAN: return 5;                /* flat 6th */
    default: return -1;
    }
}

static int home_degree(void)
{
    int idx, d, n = 0, valid[7], off;
    uint32_t s;
    if (!user_seeded() || nsteps != 7)
        return 0;
    idx = mode_ident_index();
    if (idx < 0)
        return 0;
    s = gen_piece_seed();
    if (par[P_MODE] == MODE_IONIAN) {           /* both the 3rd and the 7th in the chord */
        valid[0] = 0;
        valid[1] = 2;
        return valid[s & 1u];
    }
    for (d = 0; d < 7; d++) {
        off = (idx - d + 7) % 7;
        if (off == 0 || off == 2 || off == 4 || off == 6)
            valid[n++] = d;
    }
    return n ? valid[s % (uint32_t)n] : 0;
}

static void loop_regrow(int l)
{
    int i, n = loop_target();
    for (i = 0; i < EN_LOOP_MAX; i++)
        loop_note[l][i] = -1;
    for (i = 0; i < n; i++)
        loop_add(l);
    if (l == 0 && user_seeded() && par[P_BELLS] > 0) {
        int idx = mode_ident_index();
        if (idx >= 0) {
            int off = (idx - deg + nsteps * 2) % nsteps, len = EN_LOOP_LEN[0], s, slot = -1;
            for (s = 0; s < len; s++)
                if (loop_note[0][s] == off) {
                    slot = s;
                    break;
                }
            if (slot < 0 && n < 5)
                for (s = 0; s < len; s++)
                    if (loop_note[0][s] < 0) {
                        slot = s;
                        break;
                    }
            if (slot < 0)
                slot = 0;
            loop_note[0][slot] = (int8_t)off;
            if (loop_vel[0][slot] < 40)
                loop_vel[0][slot] = 64;
        }
    }
    loop_publish(l);
}

static void loop_pass(int l)                    /* the end of a pass: grow, prune, evolve */
{
    int c = loop_count(l), t = loop_target(), s;
    for (; c < t; c++)                          /* Density: to its count by the end of a pass */
        loop_add(l);
    for (; c > t && (s = loop_pick(l)) >= 0; c--)
        loop_note[l][s] = -1;
    loop_rest[l] = org_frand(ORG_BELLS) < (evolve * 0.15f + 0.15f * fm_maxf(-arcm, 0.0f)) * org_evolution(ORG_BELLS) * org_prob(ORG_BELLS);
    if (org_frand(ORG_BELLS) < evolve * 0.7f * org_evolution(ORG_BELLS) && (s = loop_pick(l)) >= 0) {
        if (org_frand(ORG_BELLS) < 0.5f) {
            if (org_frand(ORG_BELLS) < 0.4f * org_evolution(ORG_BELLS))
                loop_note[l][s] = (int8_t)mem_pick(ORG_BELLS);  /* an echo: a phrase it has rung */
            else
                loop_note[l][s] = (int8_t)rand_offset();       /* another note */
        } else {
            int d = org_irand(ORG_BELLS, EN_LOOP_LEN[l]);                       /* the same note, elsewhere */
            if (loop_note[l][d] < 0) {
                loop_note[l][d] = loop_note[l][s];
                loop_vel[l][d] = loop_vel[l][s];
                loop_note[l][s] = -1;
            }
        }
    }
    loop_publish(l);
}

/* each loop its own bell: index, decay and ratio a little apart, so the four can be told apart */
static const float LOOP_IDX[EN_NLOOP] = {1.0f, 0.55f, 1.5f, 0.8f}, LOOP_DEC[EN_NLOOP] = {1.0f, 1.35f, 0.75f, 1.6f};
static const int8_t LOOP_RAT[EN_NLOOP] = {0, 0, 1, -1};

static void bell_voice(int l, int n, float vel, int32_t wait)
{
    int i, best = 0, ri;
    float lo = 9.0f, t60, body, strike;
    const bell_inst_t *inst;
    org_param_t *p;
    bell_t *v;
    for (i = 0; i < NBELL; i++) {               /* a free voice, or the quietest */
        float a = bell[i].on ? bell[i].amp : -1.0f;
        if (a < lo) {
            lo = a;
            best = i;
        }
    }
    v = &bell[best];
    p = gen_org_param(ORG_BELLS);
    inst = &BELL_INST[p ? p->bell_voice : BELL_FM];
    body = (p ? (float)p->bell_body : 50.0f) * 0.01f;
    strike = (p ? (float)p->bell_strike : 50.0f) * 0.01f;
    if (v->on)
        gen_route_note(ORG_BELLS, v->note, 0);
    v->on = 1;
    v->note = (uint8_t)n;
    v->loop = (uint8_t)l;
    v->cph = v->mph = 0.0f;
    v->cinc = mtof((float)n) * (1.0f / EN_SR);
    ri = inst->ratio >= 0 ? inst->ratio : par[P_BTONE] * 5 / 101 + LOOP_RAT[l];
    v->minc = v->cinc * RATIO[ri < 0 ? 0 : ri > 4 ? 4 : ri];
    v->amp = vel;
    t60 = 4.2f - (float)(n - 60) * 0.06f;       /* the low bells ring longer */
    t60 = fm_clampf(t60, 1.6f, 5.0f) * LOOP_DEC[l] * inst->amp_scale;
    v->adec = fm_expf(-6.9f / (t60 * EN_SR));
    /* Bell tone: 0 a round, nearly pure tone; 100 a long metallic clang (index in radians, as turns) */
    v->idx = (0.15f + 6.5f * btone * btone) * LOOP_IDX[l] * (0.6f + 0.4f * vel) *
             (0.4f + 1.2f * body) * inst->idx_scale * (1.0f / FM_TWO_PI);
    v->idec = fm_expf(-6.9f / ((inst->idx_t60 > 0.0f ? inst->idx_t60 : 0.35f + 2.6f * btone) * EN_SR));
    v->arate = (0.0004f + 0.0056f * fm_minf(btone * 2.0f, 1.0f)) * inst->attack_scale *
               (1.6f - 1.2f * strike);
    v->trem_ph = 0.0f;
    v->trem_inc = inst->trem_hz * (1.0f / EN_SR);
    v->trem_depth = inst->trem_depth;
    v->namp = (p ? (float)p->bell_air * 0.01f : 0.0f) * vel * 0.18f;
    v->ndec = fm_expf(-6.9f / (0.09f * EN_SR));
    v->nlp = 0.0f;
    v->att = 0.0f;
    v->wait = wait;
    en_loop_glow[l] = 1.0f;
    gen_route_note(ORG_BELLS, (uint8_t)n, (uint8_t)(vel * 110.0f));
}

static void bell_ring(int l, int slot)
{
    int n = bell_note(l, loop_note[l][slot]);
    float vel = (float)loop_vel[l][slot] * 0.01f;
    int32_t wait = org_irand(ORG_BELLS, 2600);                 /* a human hand: up to 60 ms late */
    mem_push(ORG_BELLS, (uint8_t)((uint8_t)loop_note[l][slot] & 0x7F));   /* remember the phrase it rang */
    bell_voice(l, n, vel, wait);
    if (n + 12 <= 103 && org_frand(ORG_BELLS) < (0.08f + 0.12f * fm_maxf(arcm, 0.0f)) * org_prob(ORG_BELLS))
        bell_voice(l, n + 12, vel * 0.4f, wait + 300 + org_irand(ORG_BELLS, 2000));   /* now and then, its octave */
}

/* ---------------------------------------------------------------- pulse --- */
static const uint8_t DRUM_ROT[EN_NDRUM] = {0, 2, 3};
static int drum_k[EN_NDRUM], drum_kb[EN_NDRUM], drum_rot[EN_NDRUM], pulse_rest;   /* rest: bars left */

static void drum_publish(int d)
{
    drum_pat[d] = en_euclid(drum_k[d], EN_DRUM_N[d], drum_rot[d]);
    en_drum_pat[d] = drum_pat[d];
}

static void drums_pattern(void)                 /* Hits: the patterns' home */
{
    int d;
    for (d = 0; d < EN_NDRUM; d++) {
        int hits = (int)((float)par[P_HITS] * org_density(ORG_PULSE));
        drum_kb[d] = drum_k[d] = (hits * DRUM_KMAX[d] + 50) / 100;
        drum_rot[d] = DRUM_ROT[d];
        drum_publish(d);
    }
}

static void drums_evolve(void)                  /* a bar: a pattern turns, or gains or loses a hit */
{
    int d = org_irand(ORG_PULSE, EN_NDRUM), n = EN_DRUM_N[d];
    if (!drum_kb[d])
        return;
    if (org_frand(ORG_PULSE) < 0.5f) {
        int dir = org_frand(ORG_PULSE) < 0.5f ? 1 : n - 1;
        if (dir == pulse_last_dir)              /* it remembers its last turn: no repeat */
            dir = dir == 1 ? n - 1 : 1;
        pulse_last_dir = (int8_t)dir;
        drum_rot[d] = (drum_rot[d] + dir) % n;
    } else {
        int k = drum_k[d] + (org_frand(ORG_PULSE) < 0.5f ? 1 : -1);
        if (k >= drum_kb[d] - 1 && k <= drum_kb[d] + 1 && k >= 1 && k <= n)
            drum_k[d] = k;
    }
    drum_publish(d);
}

static void drum_fire(int d, float vel)
{
    drum_t *v = &drum[d];
    v->on = 1;
    v->amp = vel;
    v->att = 0.0f;
    switch (d) {
    case 0: {                                   /* thump: the chord's root, low, falling into place */
        float f = mtof((float)(36 + chord_pcs[0]));
        v->note = DRUM_GM[0];
        v->inc = f * 2.2f * (1.0f / EN_SR);
        v->inc_end = f * (1.0f / EN_SR);
        v->adec = fm_expf(-6.9f / (0.45f * EN_SR));
        break;
    }
    case 1:                                     /* closed hat: short; it chokes the open one */
        v->note = DRUM_GM[1];
        v->adec = fm_expf(-6.9f / (0.06f * EN_SR));
        drum[2].adec = fm_expf(-6.9f / (0.02f * EN_SR));
        break;
    default:                                    /* open hat: a long, soft "tss" */
        v->note = DRUM_GM[2];
        v->adec = fm_expf(-6.9f / (hat_open * EN_SR));
        break;
    }
    en_drum_glow[d] = 1.0f;
    gen_route_note(ORG_PULSE, v->note, (uint8_t)(vel * 100.0f));
    gen_route_note(ORG_PULSE, v->note, 0);
}

static void drum_hit(int d, float vel, int off)  /* off: an off sixteenth, which Swing delays */
{
    int32_t w = off ? (int32_t)(swing * step_len) : 0;
    if (w > 0) {
        drum[d].wait = w;
        drum[d].pend = vel;
    } else {
        drum_fire(d, vel);
    }
}

static int32_t drums_wait(void)                 /* samples to the next hit that waits; 0: none */
{
    int32_t m = 0;
    int d;
    for (d = 0; d < EN_NDRUM; d++)
        if (drum[d].wait > 0 && (!m || drum[d].wait < m))
            m = drum[d].wait;
    return m;
}

static void drums_wait_step(int32_t k)          /* k samples went by: hits whose wait is over */
{
    int d;
    for (d = 0; d < EN_NDRUM; d++)
        if (drum[d].wait > 0 && (drum[d].wait -= k) <= 0) {
            drum[d].wait = 0;
            drum_fire(d, drum[d].pend);
        }
}

/* the grid: one call a sixteenth (MIDI clock: 6 ticks) */
static uint32_t sixteenth;
static void tick(void)
{
    int d, l;
    const float pa = fm_clampf(1.0f + 1.3f * arcm, 0.3f, 1.15f);   /* the arc: the pulse fades (never out) */
    if ((sixteenth & 15u) == 0u) {              /* a bar: Evolve's rests and turns */
        if (pulse_rest > 0)
            pulse_rest--;
        else if (org_frand(ORG_PULSE) < evolve * 0.015f * org_evolution(ORG_PULSE) * org_prob(ORG_PULSE))
            pulse_rest = 2 + org_irand(ORG_PULSE, 3);           /* a short breath: 2 to 4 bars */
        en_pulse_rest = (uint8_t)(pulse_rest > 0);
        if (org_frand(ORG_PULSE) < evolve * 0.25f * org_evolution(ORG_PULSE))
            drums_evolve();
    }
    for (d = 0; d < EN_NDRUM; d++) {
        if (drum_pat[d] >> drum_pos[d] & 1u && !pulse_rest && org_on(ORG_PULSE))
            drum_hit(d, ((drum_pos[d] == 0 ? 0.95f : 0.6f) + 0.25f * org_frand(ORG_PULSE)) * pa, (int)(sixteenth & 1u));
        en_drum_pos[d] = drum_pos[d];
        if (++drum_pos[d] >= EN_DRUM_N[d])
            drum_pos[d] = 0;
    }
    if ((sixteenth & 3u) == 0u) {               /* the loops step in quarter notes */
        for (l = 0; l < EN_NLOOP; l++) {
            int s = loop_pos[l];
            if (loop_note[l][s] >= 0 && !loop_rest[l] && org_on(ORG_BELLS))
                bell_ring(l, s);
            en_loop_pos[l] = (uint8_t)s;
            if (++loop_pos[l] >= EN_LOOP_LEN[l]) {
                loop_pos[l] = 0;
                loop_pass(l);
            }
        }
    }
    if ((sixteenth & 15u) == 0u && change_pending && !en_frozen) {   /* chords move on the bar */
        change_pending = 0;
        chord_change();
    }
    sixteenth++;
    en_bars = sixteenth;
}

/* ------------------------------------------------- reverb: Dattorro's plate --- */
/* J. Dattorro, "Effect Design, Part 1", JAES 1997 (as in FoMni): a predelay, four input diffusers,
 * then a figure-eight tank of two halves, each a modulated allpass, a delay, a damping lowpass, an
 * allpass and a delay, feeding the other half. Stereo out from seven taps a side. The paper's lengths
 * are for 29761 Hz; DS() scales them to 44.1 kHz. */
#define DS(n) (((n) * 14818 + 5000) / 10000)          /* 44100 / 29761 */
#define PRE_N 1323                                   /* 30 ms */
#define EXC DS(16)
enum { L_PRE, L_IN1, L_IN2, L_IN3, L_IN4, L_APL, L_D1L, L_AP2L, L_D2L, L_APR, L_D1R, L_AP2R, L_D2R, L_N };
static const int DL_LEN[L_N] = {PRE_N, DS(142), DS(107), DS(379), DS(277), DS(672) + EXC + 2, DS(4453), DS(1800),
                                DS(3720), DS(908) + EXC + 2, DS(4217), DS(2656), DS(3163)};
#define DL_TOTAL (PRE_N + DS(142) + DS(107) + DS(379) + DS(277) + DS(672) + DS(4453) + DS(1800) + DS(3720) + DS(908) + \
                  DS(4217) + DS(2656) + DS(3163) + 2 * (EXC + 2))
static float pl_buf[DL_TOTAL] EN_POOL;
typedef struct {
    float *b;
    int n, i;
} dl_t;
static dl_t dl[L_N];
static float pl_bw, pl_damp_l, pl_damp_r, pl_decay = 0.5f, pl_decay_t = 0.5f, pl_dd2 = 0.5f, lfo_s, lfo_c = 1.0f;

static inline float tap(const dl_t *d, int k)
{
    int j = d->i - k;
    return d->b[j < 0 ? j + d->n : j];
}
static inline void push(dl_t *d, float x)
{
    d->b[d->i] = x;
    if (++d->i >= d->n)
        d->i = 0;
}
static inline float allpass(dl_t *d, int len, float x, float g)
{
    float z = tap(d, len), v = x - g * z;
    push(d, fm_flush(v));
    return z + g * v;
}
static inline float allpass_mod(dl_t *d, float len, float x, float g)
{
    int k = (int)len;
    float f = len - (float)k, z = tap(d, k) + (tap(d, k + 1) - tap(d, k)) * f, v = x - g * z;
    push(d, fm_flush(v));
    return z + g * v;
}

static inline void reverb(float in, float *ol, float *or_)
{
    float x, a, b, fb_l = tap(&dl[L_D2R], DS(3163)), fb_r = tap(&dl[L_D2L], DS(3720));
    push(&dl[L_PRE], in);
    x = tap(&dl[L_PRE], PRE_N);
    pl_bw += 0.6f * (x - pl_bw);
    x = allpass(&dl[L_IN1], DS(142), pl_bw, 0.75f);
    x = allpass(&dl[L_IN2], DS(107), x, 0.75f);
    x = allpass(&dl[L_IN3], DS(379), x, 0.625f);
    x = allpass(&dl[L_IN4], DS(277), x, 0.625f);
    {
        float s = lfo_s + 0.0001f * lfo_c, c = lfo_c - 0.0001f * s;
        lfo_s = s;
        lfo_c = c;
    }
    a = allpass_mod(&dl[L_APL], (float)DS(672) + (float)EXC * lfo_s, x + pl_decay * fb_l, -0.7f);
    push(&dl[L_D1L], a);
    b = tap(&dl[L_D1L], DS(4453));
    pl_damp_l += 0.45f * (b - pl_damp_l);
    b = allpass(&dl[L_AP2L], DS(1800), pl_damp_l * pl_decay, pl_dd2);
    push(&dl[L_D2L], b);
    a = allpass_mod(&dl[L_APR], (float)DS(908) + (float)EXC * lfo_c, x + pl_decay * fb_r, -0.7f);
    push(&dl[L_D1R], a);
    b = tap(&dl[L_D1R], DS(4217));
    pl_damp_r += 0.45f * (b - pl_damp_r);
    b = allpass(&dl[L_AP2R], DS(2656), pl_damp_r * pl_decay, pl_dd2);
    push(&dl[L_D2R], b);
    *ol = 0.6f * (tap(&dl[L_D1R], DS(266)) + tap(&dl[L_D1R], DS(2974)) - tap(&dl[L_AP2R], DS(1913)) +
                  tap(&dl[L_D2R], DS(1996)) - tap(&dl[L_D1L], DS(1990)) - tap(&dl[L_AP2L], DS(187)) -
                  tap(&dl[L_D2L], DS(1066)));
    *or_ = 0.6f * (tap(&dl[L_D1L], DS(353)) + tap(&dl[L_D1L], DS(3627)) - tap(&dl[L_AP2L], DS(1228)) +
                   tap(&dl[L_D2L], DS(2673)) - tap(&dl[L_D1R], DS(2111)) - tap(&dl[L_AP2R], DS(335)) -
                   tap(&dl[L_D2R], DS(121)));
}

static void plate_init(void)
{
    float *p = pl_buf;
    int k, i;
    for (k = 0; k < L_N; k++) {
        dl[k].b = p;
        dl[k].n = DL_LEN[k];
        dl[k].i = 0;
        p += DL_LEN[k];
    }
    for (i = 0; i < DL_TOTAL; i++)
        pl_buf[i] = 0.0f;
    pl_bw = pl_damp_l = pl_damp_r = 0.0f;
    lfo_s = 0.0f;
    lfo_c = 1.0f;
}

/* ------------------------------------------------- echo: tape and Echoplex --- */
/* After Discreet Music's chain: an Echoplex (a short, smearing echo, ~160 ms, fed back) and a tape loop
 * (long: up to ~5.6 s, synced to the tempo), each repeat a little darker and thinner, with a little
 * wow. The tape runs at a quarter rate (11 kHz, 16-bit, mono): it loses its highs anyway. Two heads:
 * the first plays the loop's length, the second a part of it (3/4 at first). With Motion the echo
 * evolves: each head wanders across the field, the feedback leans now on one head, now on the other
 * (the repeats fall in changing patterns, left and right), and now and then the second head slides to
 * another part of the loop, as a head moved by hand (the repeats bend a little in pitch on the way).
 * The Echoplex has a second tap, for the right. */
#define TAPE_N 62000                             /* 5.6 s at 11.025 kHz */
#define TAPE_SR 11025.0f
static int16_t tape[TAPE_N] EN_POOL;
static int tape_w, tape_ph;
static float tape_acc, tape_lp, tape_hp, tape_p1, tape_p2, tape_c1, tape_c2;
static const float HEAD2[5] = {0.75f, 0.6667f, 0.625f, 0.5f, 0.375f};   /* the second head's parts */
static float head2 = 0.75f, head2_t = 0.75f, head2_v;   /* its place (of the loop), target, speed */
static float fb_lean;                            /* 0..1: how much of the feedback is the second head's */
static float hg[4] = {1.0f, 0.0f, 0.0f, 1.0f};   /* the heads' pan gains: 1 left, 1 right, 2 left, 2 right */
static uint32_t head_left;                       /* samples until the second head may move */
#define PLEX_N 7100                              /* 160 ms at 44.1 kHz */
#define PLEX_TAP 2700                            /* the right's tap: ~100 ms */
static int16_t plex[PLEX_N];
static int plex_w;
static float plex_lp, plex_lp2;

static inline float tape_read(float d)           /* d quarter-rate samples ago */
{
    int k = (int)d, i0, i1;
    float f = d - (float)k, a, c;
    i0 = tape_w - k;
    i1 = i0 - 1;
    if (i0 < 0)
        i0 += TAPE_N;
    if (i1 < 0)
        i1 += TAPE_N;
    a = (float)tape[i0];
    c = (float)tape[i1];
    return (a + (c - a) * f) * (1.0f / 12000.0f);
}
static inline int16_t s16(float x)
{
    x *= 12000.0f;
    return (int16_t)(x > 32767.0f ? 32767.0f : x < -32767.0f ? -32767.0f : x);
}

static void echo_time(void)
{
    int i = par[P_ETIME];
    float beat, t;
    if (par[P_TEMPO] <= 0)
        return;                                  /* not yet (en_init applies in order) */
    beat = 60.0f / (float)par[P_TEMPO];
    t = ETIME_BEATS[i] * beat;
    while (t * TAPE_SR > (float)(TAPE_N - 8) && i > 0)
        t = ETIME_BEATS[--i] * beat;             /* too long for the tape: the next shorter */
    if (t * TAPE_SR > (float)(TAPE_N - 8))
        t = (float)(TAPE_N - 8) / TAPE_SR;
    echo_len_t = t * TAPE_SR;
    if (echo_len <= 0.0f)
        echo_len = echo_len_t;
}

/* once a chunk: where the heads sit in the field, how the feedback leans, the second head's slide */
static void heads_step(uint32_t n)
{
    float p, want, vmax;
    int i;
    for (i = 0; i < 2; i++) {
        p = fm_clampf((i ? 0.7f : -0.7f) + 0.9f * motion * mod[6 + i].v, -1.0f, 1.0f);
        p = (p + 1.0f) * (FM_PI / 4.0f);
        hg[2 * i] = fm_cosf(p);
        hg[2 * i + 1] = fm_sinf(p);
    }
    fb_lean = 0.25f * motion * (1.0f + mod[8].v);
    if (head_left <= n) {
        head_left = (uint32_t)((20.0f + 40.0f * frand()) * EN_SR);
        if (en_playing && !en_frozen && frand() < motion)
            head2_t = HEAD2[(int)(frand() * 4.999f)];
    } else {
        head_left -= n;
    }
    /* its speed (a part of the loop per tape sample): at most a bend of ~14 cents, easing in and out */
    vmax = 0.008f / fm_maxf(echo_len, 100.0f);
    want = fm_clampf((head2_t - head2) * (1.0f / (2.0f * TAPE_SR)), -vmax, vmax);
    head2_v += (want - head2_v) * fm_minf((float)n * (1.0f / EN_SR), 1.0f);
}

/* one sample of both: the input (a mono send) to the tape's heads (el, er) and the Echoplex (xl, xr) */
static inline void echoes(float in, float *el, float *er, float *xl, float *xr)
{
    float y = (float)plex[plex_w] * (1.0f / 12000.0f);         /* the Echoplex: 160 ms, fed back, darker */
    int t = plex_w - PLEX_TAP;
    plex_lp += 0.35f * (y - plex_lp);
    plex_lp2 += 0.35f * ((float)plex[t < 0 ? t + PLEX_N : t] * (1.0f / 12000.0f) - plex_lp2);
    plex[plex_w] = s16(in + 0.55f * plex_lp);
    if (++plex_w >= PLEX_N)
        plex_w = 0;
    *xl = plex_lp;
    *xr = plex_lp2;
    tape_acc += in + 0.3f * plex_lp;
    if (++tape_ph >= 4) {                        /* the tape, a quarter of the time */
        float d, h1, h2, fb;
        tape_ph = 0;
        echo_len += (echo_len_t - echo_len) * 0.001f;
        head2 += head2_v;
        d = echo_len * (1.0f + 0.003f * motion * mod[5].v);   /* wow */
        if (d > (float)(TAPE_N - 4))
            d = (float)(TAPE_N - 4);
        h1 = tape_read(d);
        h2 = tape_read(d * head2);
        tape_lp += 0.55f * (h1 + fb_lean * (h2 - h1) - tape_lp);   /* each time round: darker, thinner */
        tape_hp += 0.03f * (tape_lp - tape_hp);
        fb = tape_lp - tape_hp;
        if (++tape_w >= TAPE_N)
            tape_w = 0;
        tape[tape_w] = s16(tape_acc * 0.25f + echo_fb * fb);
        tape_acc = 0.0f;
        tape_p1 = tape_c1;
        tape_p2 = tape_c2;
        tape_c1 = h1;
        tape_c2 = h2;
    }
    {   /* between the tape's samples: a line from the last to the next; then to the field */
        float f = (float)tape_ph * 0.25f;
        float h1 = tape_p1 + (tape_c1 - tape_p1) * f, h2 = tape_p2 + (tape_c2 - tape_p2) * f;
        *el = hg[0] * h1 + hg[2] * h2;
        *er = hg[1] * h1 + hg[3] * h2;
    }
}

/* ------------------------------------------------------------ parameters --- */
static int pulse;
static uint32_t ext_age;
static float vc_cut = 1.0f, vc_res, vc_lfo, vc_depth;     /* the master filter: 0..1 */
static float vc_c[4];                                     /* its SVF coefficients (a1, a2, a3, k) */
static float vc_s0[2], vc_s1[2];                          /* the two channels' states */
static float vc_ph;                                       /* the sweep LFO, in turns */

/* ------------------------------------------------------------ silences --- */
/* A slow master fade at the very output: every layer (the pulse too) fades together and returns in
 * phase, because the engine keeps running under the output gain. */
enum { SIL_IDLE, SIL_OUT, SIL_HOLD, SIL_IN };
#define SIL_FADE   ((uint32_t)(10.0f * EN_SR))
#define SIL_HOLD_S ((uint32_t)(10.0f * EN_SR))
#define SIL_CYCLE  (2u * SIL_FADE + SIL_HOLD_S)
static float sil_gain = 1.0f, sil_drone_gain = 1.0f;
static uint8_t sil_phase;
static uint32_t sil_left, sil_wait;
static uint8_t sil_armed;

static void sil_reset(void)
{
    sil_gain = 1.0f;
    sil_drone_gain = 1.0f;
    sil_phase = SIL_IDLE;
    sil_left = 0;
    sil_wait = 0;
    sil_armed = 0;
}

static uint32_t sil_random_gap(void)                    /* 3..6 minutes */
{
    uint32_t span = (uint32_t)(180.0f * EN_SR);
    return (uint32_t)(180.0f * EN_SR) + (uint32_t)((float)(rnd() >> 8) * ((float)span * (1.0f / 16777216.0f)));
}

static void silence_control(uint32_t n)
{
    if (!par[P_SILENCE]) {
        if (sil_phase != SIL_IDLE || sil_gain != 1.0f || sil_drone_gain != 1.0f || sil_armed)
            sil_reset();
        return;
    }
    if (!sil_armed) {
        sil_armed = 1;
        sil_wait = sil_random_gap();
        sil_phase = SIL_IDLE;
        sil_gain = 1.0f;
        sil_drone_gain = 1.0f;
        sil_left = 0;
    }
    if (sil_phase == SIL_IDLE) {
        if (sil_wait > n) {
            sil_wait -= n;
            return;
        }
        sil_wait = 0;
        sil_phase = SIL_OUT;
        sil_left = SIL_FADE;
        sil_gain = 1.0f;
        sil_drone_gain = 1.0f;
    }
    switch (sil_phase) {
    case SIL_OUT:
        if (sil_left <= n) {
            sil_left = SIL_HOLD_S;
            sil_gain = 0.0f;
            sil_drone_gain = 0.5f;
            sil_phase = SIL_HOLD;
        } else {
            sil_left -= n;
            sil_gain = (float)sil_left * (1.0f / (float)SIL_FADE);
            sil_drone_gain = 0.5f + 0.5f * sil_gain;
        }
        break;
    case SIL_HOLD:
        if (sil_left <= n) {
            sil_left = SIL_FADE;
            sil_phase = SIL_IN;
        } else {
            sil_left -= n;
        }
        break;
    case SIL_IN:
        if (sil_left <= n) {
            uint32_t gap = sil_random_gap();
            sil_left = 0;
            sil_gain = 1.0f;
            sil_drone_gain = 1.0f;
            sil_phase = SIL_IDLE;
            sil_wait = gap > SIL_CYCLE ? gap - SIL_CYCLE : SIL_FADE;
        } else {
            sil_left -= n;
            sil_gain = 1.0f - (float)sil_left * (1.0f / (float)SIL_FADE);
            sil_drone_gain = 0.5f + 0.5f * sil_gain;
        }
        break;
    default:
        break;
    }
}

static void tempo_set(void) { step_len = EN_SR * 60.0f / ((float)par[P_TEMPO] * 4.0f); }

static void apply(int p, int v)
{
    const en_param_t *pi = &PARAMS[p];
    if (v < pi->lo)
        v = pi->lo;
    if (v > pi->hi)
        v = pi->hi;
    par[p] = (int16_t)v;
    switch (p) {
    case P_PAD: pad_vol = (float)(v * v) * 0.0001f; break;
    case P_BELLS: bell_vol = (float)(v * v) * 0.0001f; break;
    case P_BASS: bass_vol = (float)(v * v) * 0.0001f; break;
    case P_PULSE: pulse_vol = (float)(v * v) * 0.0001f; break;
    case P_HITS: drums_pattern(); break;
    case P_BASSOCT:
        if (nsteps)
            bass_to(bass.midi_note % 12);
        break;
    case P_GLIDE: glide_k = 1.0f / ((0.02f + 0.012f * (float)v) * EN_SR); break;   /* 20 ms .. 1.2 s */
    case P_SWING: swing = (float)v * 0.005f; break;      /* the off sixteenths up to half a step late */
    case P_HATS:
        hat_f = 0.55f + 0.0070f * (float)v;               /* the high-pass: ~4 kHz dark .. ~10 kHz bright */
        hat_open = 0.6f - 0.0035f * (float)v;             /* the open hat: long and soft .. short and crisp */
        break;
    case P_DRIFT:
        if (drift_total > 0.0f) {                /* keep the progress, at the new pace */
            float frac = drift_left / drift_total;
            drift_total = drift_secs(v) * EN_SR;
            drift_left = frac * drift_total;
        }
        break;
    case P_ECHO: echo_send = (float)(v * v) * 0.0001f; break;
    case P_ETIME: echo_time(); break;
    case P_REVERB: rev_send = (float)(v * v) * 0.0001f; break;
    case P_SIZE:
        pl_decay_t = 0.6f + 0.375f * (float)v * 0.01f;     /* to 0.975: a long hall */
        echo_fb = 0.5f + 0.32f * (float)v * 0.01f;
        break;
    case P_BRIGHT: bright = (float)v; break;
    case P_SWELL: swell = (float)v; break;
    case P_EVOLVE: evolve = (float)v * 0.01f; break;
    case P_BTONE: btone = (float)v * 0.01f; break;
    case P_PADTONE: pad_handoff(); break;        /* the voices cross over as they did for a new key */
    case P_MOTION: motion = (float)v * 0.01f; break;
    case P_EVENT: event_vol = (float)v * 0.008f; break;
    case P_EVTTIM: event_timbre = (float)v * 0.01f; break;
    case P_EVTSHP: event_shape = (float)v * 0.01f; break;
    case P_EVTTONE:
        event_tone = (float)v * 0.01f;
        event_lp_a = event_tone >= 0.99f ? 1.0f :
                     1.0f - fm_expf(-FM_TWO_PI * (300.0f * fm_exp2f(4.5f * event_tone)) * (1.0f / EN_SR));
        break;
    case P_VCUT: vc_cut = (float)v * 0.01f; break;
    case P_VRES: vc_res = (float)v * 0.01f; break;
    case P_VLFO: vc_lfo = (float)v * 0.01f; break;
    case P_VDEPTH: vc_depth = (float)v * 0.01f; break;
    case P_HARM:                                 /* a new colour on the chord, the old notes fading */
        if (nsteps) {
            pad_retarget();
            pad_leave();
        }
        break;
    case P_VOICE:                                /* the register: a smooth crossfade to the new octave */
        pad_retarget();
        pad_handoff();
        break;
    case P_DRONE: drone_vol = (float)v * 0.01f; break;
    case P_DRTEXT: drone_tex = (float)v * 0.01f; break;
    case P_DRMOVE: drone_move = (float)v * 0.01f; break;
    case P_DRTONE: drone_tone = (float)v * 0.01f; break;
    case P_DRSOUND: drone_sound = (uint8_t)v; break;
    case P_SILENCE: if (!v) sil_reset(); break;
    case P_BOCT:                                 /* let it be heard now: a bell from the first loop */
        if (en_playing && nsteps) {
            int l, k;
            for (l = 0; l < EN_NLOOP; l++)
                for (k = 0; k < EN_LOOP_LEN[l]; k++)
                    if (loop_note[l][k] >= 0) {
                        bell_ring(l, k);
                        return;
                    }
        }
        break;
    case P_TUNE: tunefac = fm_exp2f((float)v * (1.0f / 1200.0f)); break;
    case P_TEMPO:
        tempo_set();
        echo_time();
        break;
    case P_ROOT:
        if (nsteps) {
            pad_retarget();
            pad_handoff();
            bass_to(chord_pcs[0]);
        }
        break;
    case P_MIDI:
        gen_midi_enabled = (uint8_t)(v != 0);
        if (!v) {
            en_midi_out(0xB0, 123, 0);
            gen_usb_all_off();
        }
        break;
    default: break;
    }
}

static void pool_set(uint32_t p)
{
    pool = (p | 1u) & 0xFFFu;
    scale_set();
    if (deg >= nsteps)
        deg = 0;
    pad_retarget();
    pad_handoff();
    bass_to(chord_pcs[0]);
}

static void regrow(void)                        /* a new piece: fresh loops, home chord, patterns home */
{
    int l, seeded = user_seeded();
    org_streams();                             /* pick up the piece's seeds before growing its phrases */
    if (seeded)
        rng = gen_piece_seed();                /* a composed piece's shared stream replays from its seeds */
    for (l = 0; l < N_ORG; l++)
        mem_clear((org_id_t)l);                /* a new piece: nothing remembered, a new key's phrases */
    pulse_last_dir = 0;
    if (seeded) {
        deg = home_degree();
        pad_retarget();
    }
    for (l = 0; l < EN_NLOOP; l++) {
        loop_regrow(l);
        loop_rest[l] = 0;
    }
    if (!seeded) {
        deg = 0;
        pad_retarget();
    }
    pad_handoff();
    bass_to(chord_pcs[0]);
    bass.rest = 0;
    pulse_rest = 0;
    en_pulse_rest = 0;
    drums_pattern();
    drift_reset();
    change_pending = 0;
    sil_reset();
}

static void notes_off(void)
{
    int i;
    for (i = 0; i < 4; i++)
        en_midi_out(0xB0 | (uint32_t)i, 123, 0);
    en_midi_out(0xB9, 123, 0);
    gen_usb_all_off();                    /* the router's owed note-offs, consistently */
    ev_all_off(0xffu);                    /* and the event engine's voices */
}

static void quiet(void)
{
    int i;
    for (i = 0; i < NBELL; i++)
        bell[i].on = 0;
    for (i = 0; i < EN_NDRUM; i++)
        drum[i].on = 0, drum[i].wait = 0;
    for (i = 0; i < EN_NPAD; i++)
        pad[i].amp = 0.0f;
    bass.amp = 0.0f;
    drone_gate = 0.0f;
    leaf_env = 0.0f;
    leaf_att_left = 0;
    leaf_wait = 0;
    for (i = 0; i < N_BIRD; i++)
        bird[i].on = 0;
    ev_all_off(0xffu);                   /* the event engine, too */
    sil_reset();
    notes_off();
}

void en_init(void)
{
    int i, o;
    gen_usb_deliver = gen_usb_deliver_hook;
    gen_internal_note = gen_internal_note_hook;
    gen_internal_note_off = gen_internal_off_hook;
    gen_route_init();
    gen_org_defaults();
    gen_usb_channels_load();
    for (i = 0; i < NBELL; i++)
        bell[i].on = 0;
    for (i = 0; i < EV_NVOICE; i++)
        evv[i].on = 0;
    reply_midi_reset();
    for (i = 0; i < N_DRONE; i++) {
        drone[i].ph[0] = drone[i].ph[1] = 0.0f;
        drone[i].inc[0] = drone[i].inc[1] = 0.0f;
        drone[i].note = drone[i].target = 0.0f;
        drone[i].lp = 0.0f;
        drone[i].gl = drone[i].gr = 1.0f;
        drone[i].a0 = 1.0f;
        drone[i].a1 = 0.0f;
        drone[i].lfo_amp = 1.0f;
    }
    drone_gate = 0.0f;
    drone_lfo_ph = 0.0f;
    surf_ph = 0.0f;
    surf_hp[0] = surf_hp[1] = surf_lp[0] = surf_lp[1] = 0.0f;
    surf_pink[0][0] = surf_pink[0][1] = surf_pink[0][2] = 0.0f;
    surf_pink[1][0] = surf_pink[1][1] = surf_pink[1][2] = 0.0f;
    drone_sound = DRONE_SURF;
    drone_sound_cur = DRONE_SURF;
    drone_tex_fade = 1.0f;
    tree_hp[0] = tree_hp[1] = tree_lp[0] = tree_lp[1] = 0.0f;
    leaf_gust = leaf_gust_tgt = 1.0f;
    leaf_gust_left = leaf_wait = 0;
    leaf_env = leaf_peak = leaf_dec = leaf_att_inc = 0.0f;
    leaf_att_left = 0;
    leaf_gl = leaf_gr = 1.0f;
    leaf_rng = 0x9E3779B9u;
    bird_hp[0] = bird_hp[1] = bird_lp[0] = bird_lp[1] = 0.0f;
    for (i = 0; i < N_BIRD; i++)
        bird[i].on = 0;
    bird_next = 0;
    bird_wait = (uint32_t)(0.35f * EN_SR);
    bird_calls = 0;
    bird_rng = 0x6D2B79F5u;
    for (i = 0; i < N_ORG; i++) {
        ev_div[i] = 0;
        legacy_gain[i] = 1.0f;
    }
    for (o = 0; o < N_ORG; o++) {
        org_seen[o] = 0xFFFFFFFFu;
        org_rng[o] = 0;
        mem_clear((org_id_t)o);                /* a fresh garden remembers nothing */
        tend[o] = tend_tgt[o] = 0.5f;         /* its disposition in the middle: nothing changed */
        tend_left[o] = 1;
        infl_sig[o] = infl_in[o] = 0.0f;      /* the influence bus: nothing measured, nothing felt */
    }
    pulse_last_dir = 0;
    for (i = 0; i <= SN; i++)
        sint[i] = fm_sinf((float)i * (FM_TWO_PI / (float)SN));
    plate_init();
    for (i = 0; i < TAPE_N; i++)
        tape[i] = 0;
    for (i = 0; i < PLEX_N; i++)
        plex[i] = 0;
    tape_w = plex_w = tape_ph = 0;
    head2 = head2_t = 0.75f;
    head2_v = 0.0f;
    echo_len = 0.0f;
    q_r = q_w = 0;
    for (i = 0; i < NMOD; i++) {
        mod[i].v = mod[i].tgt = 0.0f;
        mod[i].left = 0;
    }
    for (i = 0; i < EN_NPAD; i++) {
        pad[i].note = pad[i].target = (float)(50 + 7 * i);
        pad[i].pan = PAD_PAN[i];
        pad[i].amp = 0.0f;
        pad[i].ph[0] = 0.0f;
        pad[i].ph[1] = 0.37f;
        pad[i].vib = 0.3f * (float)i;
        pad[i].midi_note = 0;
        pad[i].hf = 1.0f;
        pad[i].hand = 0;
    }
    arcm = 0.0f;
    arc = arc_tgt = 0.0f;                 /* the slow arc and the echo heads arm at the first control() */
    arc_left = 0;
    head_left = 0;
    pad_gain = 0.0f;
    sil_reset();
    for (i = 0; i < P_NPARAMS; i++)
        apply(i, PARAMS[i].def);
    pool_set(EN_MODE_POOL[par[P_MODE]]);
    for (i = 0; i < EN_NPAD; i++)
        pad[i].note = pad[i].target;
    bass.note = bass.target;
    for (i = 0; i < EN_NLOOP; i++) {
        loop_pos[i] = 0;
        loop_regrow(i);
    }
    drums_pattern();
    drift_reset();
    pl_decay = pl_decay_t;
}

/* ------------------------------------------------------------ transport --- */
static void clock_pulse(void)
{
    if (pulse == 0)
        tick();
    if (!en_ext)
        midi(0xF8, 0, 0);
    if (++pulse >= 6)
        pulse = 0;
}

static void play_start(int from_top)
{
    int i;
    if (from_top) {
        pulse = 0;
        sixteenth = 0;
        for (i = 0; i < EN_NDRUM; i++)
            drum_pos[i] = 0;
        for (i = 0; i < EN_NLOOP; i++)
            loop_pos[i] = 0;
    }
    pulse_left = 0.0f;
    en_playing = 1;
    pad_gate = 1.0f;
    for (i = 0; i < EN_NPAD; i++)               /* from silence: the breaths start over, overlapping */
        if (pad[i].amp < 1e-4f) {
            pad[i].t = START_T[i];
            pad[i].midi_note = 0;
            pad_breathe(&pad[i], i);
        }
    if (bass.amp < 1e-4f)
        bass.note = bass.target;
    gen_route_note(ORG_BASS, bass.midi_note, 80);
    if (!en_ext)
        midi(from_top ? 0xFA : 0xFB, 0, 0);
}

static void play_stop(void)
{
    int d;
    for (d = 0; d < EN_NDRUM; d++)
        drum[d].wait = 0;                        /* a swung hit still waiting stays unplayed */
    en_playing = 0;
    pad_gate = 0.0f;
    if (!en_ext)
        midi(0xFC, 0, 0);
    sil_reset();
    notes_off();
}

static void drain(void)
{
    while (q_r != q_w) {
        uint32_t c = q[q_r % QN];
        int a = (int)(c >> 16 & 0xFFu), b = (int)(int16_t)(c & 0xFFFFu);
        BARRIER();
        q_r++;
        switch (c >> 24) {
        case C_SET:
            if (a < P_NPARAMS)
                apply(a, b);
            break;
        case C_POOL: pool_set((uint32_t)b & 0xFFFu); break;
        case C_PLAY:
            if (a && !en_playing)
                play_start(1);
            else if (!a && en_playing)
                play_stop();
            break;
        case C_NEXT:
            if (en_playing)
                change_pending = 1;
            else
                chord_change();
            break;
        case C_FREEZE: en_frozen = (uint8_t)(a != 0); break;
        case C_SEED:
            if (!user_seeded()) {               /* a composed piece replays from its stored seeds */
                rng ^= (uint32_t)(b & 0xFFFF) * 2654435761u;
                if (!rng)
                    rng = 1u;
            }
            break;
        case C_RESED:                           /* a fixed, reproducible state: the whole stream */
            rng = (uint32_t)(a & 0xFFFF) << 16 | (uint32_t)b;
            if (!rng)
                rng = 1u;
            break;
        case C_CLOCK:
            en_ext = 1;
            ext_age = 0;
            if (a == EN_CLK_TICK) {
                if (en_playing)
                    clock_pulse();
            } else if (a == EN_CLK_START) {
                play_start(1);
            } else if (a == EN_CLK_CONTINUE) {
                if (!en_playing)
                    play_start(0);
            } else if (en_playing) {
                play_stop();
            }
            break;
        case C_PANIC: quiet(); break;
        case C_REGROW: regrow(); break;
        }
    }
}

/* --------------------------------------------------------------- render --- */
#define BLK 256
static float mixl[BLK], mixr[BLK], rsend[BLK], esend[BLK];
static float dmixl[BLK], dmixr[BLK], drsend[BLK], desend[BLK];   /* the drone, kept apart for silences */

static void render_events(uint32_t n)
{
    int i;
    const float g = event_vol * 0.5f;
    for (i = 0; i < EV_NVOICE; i++) {
        ev_voice_t *v = &evv[i];
        uint32_t j;
        float ph = v->ph, amp = v->amp, att = v->att, lp = v->lp, gl, gr;
        if (!v->on)
            continue;
        pan_gains(pan_base((org_id_t)v->org, v->pan) + pan_wander((org_id_t)v->org), &gl, &gr);
        for (j = 0; j < n; j++) {
            float x;
            float p2 = 0.35f * event_timbre, p3 = 0.20f * event_timbre * event_timbre;
            float p4 = 0.10f * event_timbre * event_timbre, norm = 1.0f / (1.0f + p2 + p3 + p4);
            x = (sine(ph) + p2 * sine(ph * 2.0f) + p3 * sine(ph * 3.0f) + p4 * sine(ph * 4.0f)) * norm *
                amp * att * g;
            if (event_tone < 0.99f) {
                lp += (x - lp) * event_lp_a;
                x = lp;
            }
            mixl[j] += x * gl;
            mixr[j] += x * gr;
            rsend[j] += x * 0.45f;
            esend[j] += x * 0.1f;
            ph += v->inc;
            if (ph >= 1.0f)
                ph -= 1.0f;
            amp *= v->dec;
            att += (1.0f - att) * v->att_rate;  /* Shape: ~10 ms strike to a slow swell */
        }
        v->ph = ph;
        v->amp = amp;
        v->att = att;
        v->lp = lp;
        v->life += n;
        if (amp < 0.0005f)
            v->on = 0;
    }
}

static uint32_t leaf_rand(void)
{
    leaf_rng = leaf_rng * 1664525u + 1013904223u;
    return leaf_rng;
}

static float leaf_frand(void) { return (float)(leaf_rand() >> 8) * (1.0f / 16777216.0f); }

static uint32_t bird_rand(void)
{
    bird_rng = bird_rng * 1664525u + 1013904223u;
    return bird_rng;
}

static float bird_frand(void) { return (float)(bird_rand() >> 8) * (1.0f / 16777216.0f); }

static void bird_call(void)
{
    static const int STEP[6] = {-7, -2, 0, 2, 5, 7};
    bird_t *v;
    int ci, note0, note1, k;
    float f0, f1, dur, p;
    if (!gen_env.chord_n)
        return;
    ci = (int)(bird_frand() * (float)gen_env.chord_n);
    note0 = 84 + gen_env.chord[ci] + (bird_frand() < 0.5f ? 0 : 12);
    k = (int)(bird_frand() * 6.0f);
    if (k > 5)
        k = 5;
    note1 = note0 + STEP[k];
    if (note1 < 84)
        note1 += 12;
    if (note1 > 108)
        note1 -= 12;
    f0 = mtof((float)note0);
    f1 = mtof((float)note1);
    dur = 0.09f + 0.16f * bird_frand();
    p = 1.6f * bird_frand() - 0.8f;
    v = &bird[bird_next];
    bird_next = (bird_next + 1u) % N_BIRD;
    v->ph = 0.0f;
    v->inc = f0 * (1.0f / EN_SR);
    v->inc_step = ((f1 - f0) * (1.0f / EN_SR)) / (dur * EN_SR);
    v->slope_left = (uint32_t)(dur * EN_SR);
    v->env = 0.0f;
    v->att_left = (uint32_t)(0.006f * EN_SR);
    v->env_inc = 1.0f / (float)v->att_left;
    v->dec = fm_expf(-6.9f / (dur * EN_SR));
    v->amp = 0.8f + 0.2f * bird_frand();
    v->on = 1;
    bird_calls++;
    pan_gains(p, &v->gl, &v->gr);
}

static void drone_texture_reset(void)
{
    int i;
    tree_hp[0] = tree_hp[1] = tree_lp[0] = tree_lp[1] = 0.0f;
    surf_hp[0] = surf_hp[1] = surf_lp[0] = surf_lp[1] = 0.0f;
    bird_hp[0] = bird_hp[1] = bird_lp[0] = bird_lp[1] = 0.0f;
    leaf_env = leaf_peak = leaf_att_inc = 0.0f;
    leaf_att_left = 0;
    leaf_gust = 1.0f;
    leaf_gust_tgt = 1.0f;
    leaf_gust_left = 0;
    leaf_wait = 0;
    leaf_gl = leaf_gr = 1.0f;
    for (i = 0; i < N_BIRD; i++)
        bird[i].on = 0;
    bird_next = 0;
    bird_wait = (uint32_t)(0.35f * EN_SR);
}

static void drone_texture_step(uint32_t n)
{
    float d = (float)n / (0.03f * EN_SR);
    if (drone_sound != drone_sound_cur) {
        drone_tex_fade -= d;
        if (drone_tex_fade <= 0.0f) {
            drone_tex_fade = 0.0f;
            drone_sound_cur = drone_sound;
            drone_texture_reset();
        }
    } else if (drone_tex_fade < 1.0f) {
        drone_tex_fade += d;
        if (drone_tex_fade > 1.0f)
            drone_tex_fade = 1.0f;
    }
    if (drone_sound_cur != DRONE_TREES && drone_sound_cur != DRONE_BIRDS)
        return;
    if (leaf_gust_left <= n) {
        leaf_gust_tgt = 0.50f + 0.50f * leaf_frand();
        leaf_gust_left = (uint32_t)((0.40f + 1.40f * leaf_frand()) * EN_SR);
    } else {
        leaf_gust_left -= n;
    }
    leaf_gust += (leaf_gust_tgt - leaf_gust) * fm_minf((float)n / (0.50f * EN_SR), 1.0f);
    if (drone_sound_cur == DRONE_TREES) {
        if (leaf_wait <= n) {
            float iv = 0.12f + 0.55f * (1.0f - drone_move);
            float p = leaf_frand() - 0.5f;
            leaf_wait = (uint32_t)((iv + 0.25f * leaf_frand()) * EN_SR);
            leaf_peak = 0.20f + 0.45f * leaf_frand();
            leaf_env = 0.0f;
            leaf_att_left = (uint32_t)(0.010f * EN_SR);
            leaf_att_inc = leaf_peak / (float)leaf_att_left;
            leaf_dec = fm_expf(-6.9f / ((0.025f + 0.055f * leaf_frand()) * EN_SR));
            pan_gains(p, &leaf_gl, &leaf_gr);
        } else {
            leaf_wait -= n;
        }
    } else {
        if (bird_wait <= n) {
            bird_call();
            bird_wait = (uint32_t)((0.50f + 2.00f * (1.0f - 0.5f * drone_move) + 1.00f * bird_frand()) * EN_SR);
        } else {
            bird_wait -= n;
        }
    }
}

static void drone_control(uint32_t n)
{
    float tgt = (drone_vol > 0.0f && (en_playing || en_frozen)) ? 1.0f : 0.0f;
    int i;
    drone_gate += (tgt - drone_gate) * fm_minf((float)n / (0.06f * EN_SR), 1.0f);
    drone_texture_step(n);
    if (!gen_env.chord_n) {
        drone_lfo_ph += (float)n * drone_lfo_inc;
        drone_lfo_ph -= (float)(int)drone_lfo_ph;
        return;
    }
    drone_lfo_inc = (0.015f + 0.0025f * drone_move) * (1.0f / EN_SR);
    drone_alpha = 1.0f - fm_expf(-FM_TWO_PI * (300.0f * fm_exp2f(4.5f * drone_tone)) * (1.0f / EN_SR));
    surf_inc = (0.045f + 0.045f * drone_move) * (1.0f / EN_SR);
    surf_amp = 0.22f * drone_tex * drone_tex;
    surf_hp_a = 1.0f - fm_expf(-FM_TWO_PI * 260.0f * (1.0f / EN_SR));
    surf_lp_a = drone_alpha;
    tree_hp_a = 1.0f - fm_expf(-FM_TWO_PI * 700.0f * (1.0f / EN_SR));
    tree_lp_a = 1.0f - fm_expf(-FM_TWO_PI *
                                fm_clampf(1200.0f * fm_exp2f(4.0f * drone_tone), 1200.0f, 12000.0f) *
                                (1.0f / EN_SR));
    tree_amp = 0.24f * drone_tex * drone_tex;
    bird_hp_a = 1.0f - fm_expf(-FM_TWO_PI * 400.0f * (1.0f / EN_SR));
    bird_lp_a = 1.0f - fm_expf(-FM_TWO_PI *
                               fm_clampf(1500.0f * fm_exp2f(3.0f * drone_tone), 1200.0f, 8000.0f) *
                               (1.0f / EN_SR));
    bird_wind_amp = 0.14f * drone_tex * drone_tex;
    bird_level = 0.24f * drone_tex;
    for (i = 0; i < N_DRONE; i++) {
        int ci = i % gen_env.chord_n;
        int target = 36 + gen_env.chord[ci] + (i >= gen_env.chord_n ? 12 : 0);   /* chord[] is pitch classes */
        float lfo = sine(drone_lfo_ph + 0.25f * (float)i);
        float det, pn, a1 = 0.15f + 0.40f * drone_tex;
        drone[i].target = (float)target;
        if (drone[i].note < 1.0f)
            drone[i].note = (float)target;
        else
            drone[i].note += ((float)target - drone[i].note) * fm_minf((float)n / (2.5f * EN_SR), 1.0f);
        drone[i].inc[0] = mtof(drone[i].note) * (1.0f / EN_SR);
        det = (drone_tex - 0.5f) * 0.012f + 0.20f * drone_move * 0.01f * lfo * (i & 1 ? -1.0f : 1.0f);
        drone[i].inc[1] = drone[i].inc[0] * 2.0f * (1.0f + det);   /* an octave above: audible on the speaker */
        drone[i].a0 = 1.0f - a1;
        drone[i].a1 = a1;
        drone[i].lfo_amp = 0.85f + 0.15f * lfo;
        pn = DRONE_PAN[i] + 0.25f * drone_move * lfo * (i & 1 ? -1.0f : 1.0f);
        pan_gains(pn, &drone[i].gl, &drone[i].gr);
    }
    drone_lfo_ph += (float)n * drone_lfo_inc;
    drone_lfo_ph -= (float)(int)drone_lfo_ph;
}

static float surf_pink_at(int i)
{
    uint32_t r = (surf_rng[i] = surf_rng[i] * 1664525u + 1013904223u);
    float w = (float)(int32_t)r * (1.0f / 2147483648.0f), *p = surf_pink[i];
    p[0] = 0.99765f * p[0] + w * 0.0990460f;
    p[1] = 0.96300f * p[1] + w * 0.2965164f;
    p[2] = 0.57000f * p[2] + w * 1.0526913f;
    return p[0] + p[1] + p[2] + w * 0.1848f;
}

static void render_drone(uint32_t n)
{
    int i;
    const float g = drone_vol * drone_gate * 0.16f;
    if (g < 1e-6f)
        return;
    if (drone_tex_fade > 1e-6f && drone_tex > 0.0f) {
        const float base = drone_vol * drone_gate * drone_tex_fade;
        const int trees = drone_sound_cur == DRONE_TREES;
        const int birds = drone_sound_cur == DRONE_BIRDS;
        float *hp, *lp;
        float hp_a, lp_a, amp;
        uint32_t j;
        if (trees) {
            hp = tree_hp, lp = tree_lp, hp_a = tree_hp_a, lp_a = tree_lp_a, amp = tree_amp;
        } else if (birds) {
            hp = bird_hp, lp = bird_lp, hp_a = bird_hp_a, lp_a = bird_lp_a, amp = bird_wind_amp;
        } else {
            hp = surf_hp, lp = surf_lp, hp_a = surf_hp_a, lp_a = surf_lp_a, amp = surf_amp;
        }
        for (j = 0; j < n; j++) {
            float swell, leaf = 0.0f, shape0, shape1;
            surf_ph += surf_inc;
            if (surf_ph >= 1.0f)
                surf_ph -= 1.0f;
            swell = 0.5f + 0.5f * sine(surf_ph);
            if (trees) {
                swell = (0.45f + 0.55f * swell) * leaf_gust;
                leaf = leaf_env;
                if (leaf_att_left) {
                    leaf_env += leaf_att_inc;
                    if (--leaf_att_left == 0)
                        leaf_env = leaf_peak;
                } else {
                    leaf_env *= leaf_dec;
                    if (leaf_env < 1e-5f)
                        leaf_env = 0.0f;
                }
                shape0 = swell + 0.8f * leaf * leaf_gl;
                shape1 = swell + 0.8f * leaf * leaf_gr;
            } else if (birds) {
                shape0 = shape1 = (0.45f + 0.55f * swell) * leaf_gust;
            } else {
                swell = 0.25f + 0.75f * swell * swell;      /* peaks: a wave breaking, then drawing back */
                shape0 = shape1 = swell;
            }
            for (i = 0; i < 2; i++) {
                float w = surf_pink_at(i);
                hp[i] += (w - hp[i]) * hp_a;
                w -= hp[i];
                lp[i] += (w - lp[i]) * lp_a;
                w = lp[i] * amp * base * (i == 0 ? shape0 : shape1);
                if (i == 0)
                    dmixl[j] += w;
                else
                    dmixr[j] += w;
                drsend[j] += w * 0.35f;
            }
        }
    }
    if (drone_sound_cur == DRONE_BIRDS && drone_tex > 0.0f && drone_tex_fade > 1e-6f) {
        const float bbase = drone_vol * drone_gate * drone_tex_fade * bird_level;
        int b;
        for (b = 0; b < N_BIRD; b++) {
            bird_t *v = &bird[b];
            uint32_t j;
            if (!v->on)
                continue;
            for (j = 0; j < n; j++) {
                float x = sine(v->ph) * v->env * v->amp * bbase;
                dmixl[j] += x * v->gl;
                dmixr[j] += x * v->gr;
                drsend[j] += x * 0.35f;
                desend[j] += x * 0.15f;
                v->ph += v->inc;
                if (v->ph >= 1.0f)
                    v->ph -= 1.0f;
                if (v->slope_left) {
                    v->inc += v->inc_step;
                    v->slope_left--;
                }
                if (v->att_left) {
                    v->env += v->env_inc;
                    if (--v->att_left == 0)
                        v->env = 1.0f;
                } else {
                    v->env *= v->dec;
                    if (v->env < 1e-4f) {
                        v->on = 0;
                        break;
                    }
                }
            }
        }
    }
    for (i = 0; i < N_DRONE; i++) {
        drone_t *v = &drone[i];
        float ph0 = v->ph[0], ph1 = v->ph[1], lp = v->lp;
        uint32_t j;
        for (j = 0; j < n; j++) {
            float x = (sine(ph0) * v->a0 + sine(ph1) * v->a1) * v->lfo_amp;
            lp += (x - lp) * drone_alpha;
            x = lp * g;
            dmixl[j] += x * v->gl;
            dmixr[j] += x * v->gr;
            drsend[j] += x * 0.55f;
            desend[j] += x * 0.20f;
            ph0 += v->inc[0];
            ph1 += v->inc[1];
            if (ph0 >= 1.0f) ph0 -= 1.0f;
            if (ph1 >= 1.0f) ph1 -= 1.0f;
        }
        v->ph[0] = ph0;
        v->ph[1] = ph1;
        v->lp = lp;
    }
}

/* the pad's bus: a 12 dB low-pass, darker than it sounds on paper (Brian Eno darkened everything: the
 * Synthi's filter below half, then tape). No chorus: a modulated delay against pure tones beats (on
 * the FM-1's speaker above all), and that read as pulsing. The width comes from the voices' places,
 * the echo's two heads and the plate. */
static float padl[BLK], padr[BLK];
static float plp[4];

static void pad_bus(uint32_t n)
{
    const float fc = fm_clampf(700.0f * fm_exp2f(bright * 0.03f + 0.6f * arcm), 300.0f, 9000.0f);
    const float c = 1.0f - fm_expf(-FM_TWO_PI * fc * (1.0f / EN_SR));
    uint32_t j;
    for (j = 0; j < n; j++) {
        float l, r;
        plp[0] += c * (padl[j] - plp[0]);
        plp[1] += c * (plp[0] - plp[1]);
        plp[2] += c * (padr[j] - plp[2]);
        plp[3] += c * (plp[2] - plp[3]);
        l = plp[1];
        r = plp[3];
        mixl[j] += l * 0.8f;
        mixr[j] += r * 0.8f;
        rsend[j] += (l + r) * 0.6f;
        esend[j] += (l + r) * 0.2f;
    }
    for (j = 0; j < 4; j++)
        plp[j] = fm_flush(plp[j]);
}

static void render_pad(uint32_t n)
{
    int i;
    float lvl = 0.0f;
    uint32_t j0;
    for (j0 = 0; j0 < n; j0++)
        padl[j0] = padr[j0] = 0.0f;
    const float g = pad_vol * 0.5f * legacy_gain[ORG_PAD];
    const float sp = 0.01f * (float)gen_org_param(ORG_PAD)->pan_spread;
    const float pgate = pad_gate && org_on(ORG_PAD) ? pad_gate : 0.0f;   /* dormant: the pad fades out */
    pad_gain += (pgate - pad_gain) * fm_minf((float)n / ((pgate > 0.0f ? 2.0f : 5.0f) * EN_SR), 1.0f);
    for (i = 0; i < EN_NPAD; i++) {
        pad_t *v = &pad[i];
        float p0 = v->ph[0], p1 = v->ph[1], amp = v->amp, s0 = v->ic[0], s1 = v->ic[1], s2 = v->ic[2], s3 = v->ic[3],
              w = 0.0f, gl, gr, pn, tgt = 0.0f, idx = 0.0f;
        uint32_t j;
        if (amp < 1e-5f && pad_gain < 1e-4f) {
            v->amp = 0.0f;
            continue;
        }
        pn = fm_clampf(pan_base(ORG_PAD, v->pan) + pan_wander(ORG_PAD) +
                           sp * 0.35f * motion * mod[(i + 3) % NMOD_PAD].v, -1.0f, 1.0f);
        gl = fm_cosf((pn + 1.0f) * (FM_PI / 4.0f)) * g;
        gr = fm_sinf((pn + 1.0f) * (FM_PI / 4.0f)) * g;
        for (j = 0; j < n; j++) {
            float x, v1, v2, v3, b1, l1, b2;
            if (!(j & 31u)) {
                float br;
                pad_coefs(v, i);
                br = breath(v->t);
                tgt = br * v->peak * pad_gain * v->hf;
                w = (float)par[P_PWIDTH];        /* the unison width: the twin's detune, its gains */
                /* the Rhodes blooms: more overtones as the breath swells (index in turns) */
                idx = (0.04f + 0.1f * bright * 0.01f + 0.1f * br) * (1.0f + 0.4f * arcm);
            }
            if (!v->voices) {                    /* FM, the modulator at the carrier's pitch: a Rhodes */
                float m = sine(p0) * idx;
                x = (sine(p0 + m + 1.0f) + 0.12f * sine(2.0f * p0)) * 1.2f;   /* one carrier: no beating */
                p0 += v->inc[0];
                if (p0 >= 1.0f)
                    p0 -= 1.0f;
                if (w > 0.0f) {                  /* its detuned twin: a Rhodes, wider */
                    float mm = sine(p1) * idx;
                    x = (x + (sine(p1 + mm + 1.0f) + 0.12f * sine(2.0f * p1)) * 1.2f) * 0.5f;
                    p1 += v->inc[1];
                    if (p1 >= 1.0f)
                        p1 -= 1.0f;
                }
                amp += (tgt - amp) * 0.01f;
                x *= amp;
                padl[j] += x * gl;
                padr[j] += x * gr;
                continue;
            }
            /* as Discreet Music's Synthi: a mellow triangle (a sine's neighbour), a little saw in it */
            x = (p0 < 0.5f ? 4.0f * p0 - 1.0f : 3.0f - 4.0f * p0) * 1.4f + 0.45f * blep_saw(p0, v->inc[0]) + 0.6f * sine(p0);
            p0 += v->inc[0];
            if (p0 >= 1.0f)
                p0 -= 1.0f;
            if (w > 0.0f) {                      /* its detuned twin: the two excitors share one vowel */
                float e1 = (p1 < 0.5f ? 4.0f * p1 - 1.0f : 3.0f - 4.0f * p1) * 1.4f +
                           0.45f * blep_saw(p1, v->inc[1]) + 0.6f * sine(p1);
                x = (x + e1) * 0.5f;
                p1 += v->inc[1];
                if (p1 >= 1.0f)
                    p1 -= 1.0f;
            }
            v3 = x - s1;                         /* the first formant: TPT SVF (Zavalishin), bp and lp */
            v1 = v->c1[0] * s0 + v->c1[1] * v3;
            v2 = s1 + v->c1[1] * s0 + v->c1[2] * v3;
            s0 = 2.0f * v1 - s0;
            s1 = 2.0f * v2 - s1;
            b1 = v1 * v->c1[3];
            l1 = v2;
            v3 = x - s3;                         /* the second */
            v1 = v->c2[0] * s2 + v->c2[1] * v3;
            v2 = s3 + v->c2[1] * s2 + v->c2[2] * v3;
            s2 = 2.0f * v1 - s2;
            s3 = 2.0f * v2 - s3;
            b2 = v1 * v->c2[3];
            amp += (tgt - amp) * 0.01f;
            x = (b1 + 0.5f * b2 + 0.45f * l1) * amp;
            padl[j] += x * gl;                   /* to the pad's bus: smoothed and chorused below */
            padr[j] += x * gr;
        }
        v->ic[0] = fm_flush(s0);
        v->ic[1] = fm_flush(s1);
        v->ic[2] = fm_flush(s2);
        v->ic[3] = fm_flush(s3);
        v->amp = amp;
        v->ph[0] = p0;
        v->ph[1] = p1;
        en_pad_note[i] = (uint8_t)v->note;
        en_pad_amp[i] = amp;
        lvl = fm_maxf(lvl, amp);
    }
    en_pad_level = lvl;
    pad_bus(n);
}

static void render_bass(uint32_t n)
{
    uint32_t j;
    const float g = bass_vol * 0.42f * legacy_gain[ORG_BASS], tgt = en_playing && !bass.rest && org_on(ORG_BASS) ? 1.0f : 0.0f,
                rate = tgt > 0.0f ? 1.0f / (2.5f * EN_SR) : 1.0f / (4.0f * EN_SR);
    float ph = bass.ph, amp = bass.amp, inc, gl, gr;
    pan_gains(pan_wander(ORG_BASS), &gl, &gr);
    if (amp < 1e-5f && !en_playing) {
        bass.amp = 0.0f;
        en_bass_level = 0.0f;
        return;
    }
    bass.note += (bass.target - bass.note) * fm_minf((float)n * glide_k, 1.0f);   /* Glide */
    inc = mtof(bass.note) * (1.0f / EN_SR);
    for (j = 0; j < n; j++) {
        float x = sine(ph) * 0.75f + sine(ph * 0.5f + 0.25f) * 0.45f + sine(ph * 2.0f) * 0.12f;
        ph += inc;
        if (ph >= 2.0f)                          /* two turns: the sub-octave's period */
            ph -= 2.0f;
        amp += (tgt - amp) * rate;
        x *= amp * g;
        mixl[j] += x * gl;
        mixr[j] += x * gr;
        rsend[j] += x * 0.08f;
    }
    bass.ph = ph;
    bass.amp = amp;
    en_bass_level = amp;
}

static void render_bells(uint32_t n)
{
    int i;
    const float g = bell_vol * 0.62f * legacy_gain[ORG_BELLS];
    for (i = 0; i < NBELL; i++) {
        bell_t *v = &bell[i];
        float cph = v->cph, mph = v->mph, amp = v->amp, idx = v->idx, att = v->att, pn;
        float tph = v->trem_ph, namp = v->namp, nlp = v->nlp;
        uint32_t j = 0;
        if (!v->on)
            continue;
        if (v->wait > 0) {
            if ((uint32_t)v->wait >= n) {
                v->wait -= (int32_t)n;
                continue;
            }
            j = (uint32_t)v->wait;
            v->wait = 0;
        }
        pn = fm_clampf(pan_base(ORG_BELLS, LOOP_PAN[v->loop]) + pan_wander(ORG_BELLS), -1.0f, 1.0f);
        v->gl = fm_cosf((pn + 1.0f) * (FM_PI / 4.0f));
        v->gr = fm_sinf((pn + 1.0f) * (FM_PI / 4.0f));
        for (; j < n; j++) {
            float m = sine(mph) * idx, x, nz;
            float p = cph + m + 4.0f;            /* + 4 turns: positive for the table */
            x = sine(p) * amp * att;
            if (namp > 0.00001f) {                /* Air: a short, filtered strike */
                noise = noise * 1664525u + 1013904223u;
                nz = (float)(int32_t)noise * (1.0f / 2147483648.0f);
                nlp += (nz - nlp) * 0.35f;
                x += (nz - nlp) * namp;
                namp *= v->ndec;
            }
            x *= (1.0f - v->trem_depth * (0.5f + 0.5f * sine(tph))) * g;
            mixl[j] += x * v->gl;
            mixr[j] += x * v->gr;
            rsend[j] += x * 0.7f;
            esend[j] += x * 0.85f;
            cph += v->cinc;
            mph += v->minc;
            if (cph >= 1.0f)
                cph -= 1.0f;
            if (mph >= 1.0f)
                mph -= 1.0f;
            amp *= v->adec;
            idx *= v->idec;
            att += (1.0f - att) * v->arate;      /* the strike: ~4 ms, or soft as a slowed piano */
            tph += v->trem_inc;
            if (tph >= 1.0f)
                tph -= 1.0f;
        }
        v->trem_ph = tph;
        v->namp = namp;
        v->nlp = nlp;
        v->cph = cph;
        v->mph = mph;
        v->amp = amp;
        v->idx = idx;
        v->att = att;
        if (amp < 0.0008f) {
            v->on = 0;
            gen_route_note(ORG_BELLS, v->note, 0);
        }
    }
}

/* a hat: the metal and noise, high-passed (Chamberlin SVF, ~4 to 10 kHz by Hats); no pitch, little echo */
static void render_hat(drum_t *v, uint32_t n, float g, float pl, float pr)
{
    uint32_t j;
    int k;
    float x1, x2, amp, att;
    if (!v->on)
        return;
    x1 = v->x1, x2 = v->x2, amp = v->amp, att = v->att;
    for (j = 0; j < n; j++) {
        float in = 0.0f, hp, x;
        for (k = 0; k < 4; k++) {
            v->mph[k] += HAT_INC[k];
            if (v->mph[k] >= 1.0f)
                v->mph[k] -= 1.0f;
            in += v->mph[k] < 0.5f ? 0.25f : -0.25f;
        }
        noise = noise * 1664525u + 1013904223u;
        in = 0.5f * in + 0.6f * (float)(int32_t)noise * (1.0f / 2147483648.0f);
        hp = in - x2 - 0.8f * x1;
        x1 += hat_f * hp;
        x2 += hat_f * x1;
        x = hp * amp * att * g;
        mixl[j] += x * pl;
        mixr[j] += x * pr;
        rsend[j] += x * 0.2f;
        esend[j] += x * 0.08f;
        amp *= v->adec;
        att += (1.0f - att) * 0.3f;
    }
    v->x1 = fm_flush(x1);
    v->x2 = fm_flush(x2);
    v->amp = amp;
    v->att = att;
    v->on = amp > 0.0005f;
}

static void render_drums(uint32_t n)
{
    uint32_t j;
    const float g = pulse_vol * 1.1f * legacy_gain[ORG_PULSE];
    drum_t *v;
    v = &drum[0];                                /* thump: a sine falling to its note */
    if (v->on) {
        float ph = v->ph, inc = v->inc, amp = v->amp, att = v->att, gl, gr;
        pan_gains(pan_wander(ORG_PULSE), &gl, &gr);
        for (j = 0; j < n; j++) {
            float x = sine(ph) * amp * att * g;
            mixl[j] += x * gl;
            mixr[j] += x * gr;
            rsend[j] += x * 0.1f;
            ph += inc;
            if (ph >= 1.0f)
                ph -= 1.0f;
            inc += (v->inc_end - inc) * 0.0012f;
            amp *= v->adec;
            att += (1.0f - att) * 0.02f;
        }
        v->ph = ph;
        v->inc = inc;
        v->amp = amp;
        v->att = att;
        v->on = amp > 0.0005f;
    }
    {
        float gl, gr;
        pan_gains(pan_base(ORG_PULSE, 0.35f) + pan_wander(ORG_PULSE), &gl, &gr);
        render_hat(&drum[1], n, g * 0.2f, gl, gr);    /* closed: a little right */
        pan_gains(pan_base(ORG_PULSE, -0.35f) + pan_wander(ORG_PULSE), &gl, &gr);
        render_hat(&drum[2], n, g * 0.14f, gl, gr);   /* open: a little left */
    }
}

static void render_chunk(int32_t *out, uint32_t n, float gain)
{
    uint32_t j;
    const float rg = rev_send * rev_in_gain * (1.0f - 0.25f * arcm), eg = echo_send;
    const int vcf_on = vc_cut < 0.9999f || vc_res > 0.001f || vc_depth > 0.001f;   /* off at its defaults */
    for (j = 0; j < n; j++)
        mixl[j] = mixr[j] = rsend[j] = esend[j] = 0.0f;
    for (j = 0; j < n; j++)
        dmixl[j] = dmixr[j] = drsend[j] = desend[j] = 0.0f;
    render_pad(n);
    render_bass(n);
    render_bells(n);
    render_drums(n);
    render_events(n);
    render_drone(n);
    for (j = 0; j < n; j++) {
        float wl, wr, l, r, el, er, xl, xr;
        const float og = sil_gain, dg = sil_drone_gain;
        const float wg = par[P_DRONE] > 0 ? 1.0f : og;   /* with a drone on, its wet tail stays too */
        float es = esend[j] * og + desend[j] * dg;
        float rs = rsend[j] * og + drsend[j] * dg;
        echoes(es * eg, &el, &er, &xl, &xr);
        reverb((rs * rg + (el + er + xl + xr) * 0.35f * rev_send) * 0.8f, &wl, &wr);
        l = (mixl[j] * og + dmixl[j] * dg + (0.75f * el + 0.3f * xl + 1.3f * wl) * wg) * 0.36f * gain;
        r = (mixr[j] * og + dmixr[j] * dg + (0.75f * er + 0.3f * xr + 1.3f * wr) * wg) * 0.36f * gain;
        if (vcf_on) {
            if (!(j & 31u)) {                    /* every 32 samples: the cutoff, resonance, the sweep */
                float f = 300.0f * fm_exp2f(6.8f * vc_cut);
                float k = 0.3f + 2.2f * vc_res;
                vc_ph += (0.03f * fm_exp2f(5.0f * vc_lfo)) * (32.0f / EN_SR);
                if (vc_ph >= 1.0f)
                    vc_ph -= 1.0f;
                f *= fm_exp2f(1.5f * vc_depth * sine(vc_ph));            /* ±1.5 octaves */
                svf_coefs(vc_c, f, k);    /* low-pass only: c[3] (k) is kept for the pad formants, unused here */
            }
            {   /* a resonant low-pass a channel: the whole instrument through one voice */
                float v1 = vc_c[0] * vc_s0[0] + vc_c[1] * (l - vc_s1[0]);
                float v2 = vc_s1[0] + vc_c[1] * vc_s0[0] + vc_c[2] * (l - vc_s1[0]);
                vc_s0[0] = 2.0f * v1 - vc_s0[0];
                vc_s1[0] = 2.0f * v2 - vc_s1[0];
                l = v2;
                v1 = vc_c[0] * vc_s0[1] + vc_c[1] * (r - vc_s1[1]);
                v2 = vc_s1[1] + vc_c[1] * vc_s0[1] + vc_c[2] * (r - vc_s1[1]);
                vc_s0[1] = 2.0f * v1 - vc_s0[1];
                vc_s1[1] = 2.0f * v2 - vc_s1[1];
                r = v2;
            }
        }
        out[2 * j] = (int32_t)(fm_tanhf(l) * 8300000.0f);
        out[2 * j + 1] = (int32_t)(fm_tanhf(r) * 8300000.0f);
    }
}

/* the arc: a slow tide, minutes long, between sparse (-1) and full (+1); Motion sets how far it goes */
/* (arc, arc_tgt and arc_left are forward-declared above, before en_init) */

static float org_act_frac(org_id_t og) { org_param_t *p = gen_org_param(og); return p ? getf(p->activity) : 1.0f; }

static void infl_publish(void)                   /* once a chunk: measure, and each peer's smooth input */
{
    float b = 0.0f, d = 0.0f, evlev[N_ORG] = {0.0f, 0.0f, 0.0f, 0.0f};
    int o, j;
    for (o = 0; o < NBELL; o++)
        if (bell[o].amp > b)
            b = bell[o].amp;
    for (o = 0; o < EN_NDRUM; o++)
        if (drum[o].amp > d)
            d = drum[o].amp;
    for (o = 0; o < EV_NVOICE; o++) {             /* an event-engine voice broadcasts too, for event-only routes */
        ev_voice_t *v = &evv[o];
        if (v->on && v->org < N_ORG) {
            float a = v->amp * v->att;
            if (a > evlev[v->org])
                evlev[v->org] = a;
        }
    }
    infl_sig[ORG_PAD] = fm_maxf(0.5f * org_act_frac(ORG_PAD) + 0.5f * en_pad_level, evlev[ORG_PAD] * 2.0f);
    infl_sig[ORG_BELLS] = fm_maxf(b, evlev[ORG_BELLS] * 2.0f);
    infl_sig[ORG_BASS] = fm_maxf(bass.amp, evlev[ORG_BASS] * 2.0f);
    infl_sig[ORG_PULSE] = fm_maxf(d, evlev[ORG_PULSE] * 2.0f);
    for (o = 0; o < N_ORG; o++) {
        float x = 0.0f;
        for (j = 0; j < N_ORG; j++)
            x += gen_ix_weight((org_id_t)o, (org_id_t)j, infl_sig[j]);
        infl_in[o] += (x - infl_in[o]) * 0.05f;
    }
}

float en_silence_gain(void) { return sil_gain; }
float en_silence_drone_gain(void) { return sil_drone_gain; }
float en_infl(org_id_t og) { return (og < N_ORG) ? infl_in[og] : 0.0f; }
float en_infl_sig(org_id_t og) { return (og < N_ORG) ? infl_sig[og] : 0.0f; }
float en_pan(org_id_t og) { return (og < N_ORG) ? pans[og].v : 0.0f; }
float en_drone_level(void) { return drone_vol * drone_gate * sil_drone_gain; }
float en_drone_note(int i) { return (i >= 0 && i < N_DRONE) ? drone[i].note : 0.0f; }
int en_drone_bird_voices(void)
{
    int i, n = 0;
    for (i = 0; i < N_BIRD; i++)
        n += bird[i].on ? 1 : 0;
    return n;
}
int en_drone_bird_calls(void) { return (int)bird_calls; }
int en_ev_voices(void)
{
    int i, n = 0;
    for (i = 0; i < EV_NVOICE; i++)
        n += evv[i].on != 0;
    return n;
}

static void control(uint32_t n)                 /* once a chunk: the slow things */
{
    int i;
    tend_step(n);
    pan_step(n);
    drone_control(n);
    silence_control(n);
    infl_publish();
    for (i = 0; i < N_ORG; i++) {               /* the legacy gate: a quick, click-free fade */
        float tgt = gen_legacy_on((org_id_t)i) ? 1.0f : 0.0f;
        legacy_gain[i] += (tgt - legacy_gain[i]) * fm_minf((float)n * (1.0f / (0.02f * EN_SR)), 1.0f);
    }
    mods_step(n);
    heads_step(n);
    if (arc_left <= n) {
        float r = frand() * 2.0f - 1.0f;
        arc_tgt = r * (0.6f + 0.4f * frand()) + (r > 0.0f ? 0.25f : -0.25f);   /* away from the middle */
        arc_left = (uint32_t)((50.0f + 100.0f * frand()) * EN_SR);
    } else {
        arc_left -= n;
    }
    if (en_playing)
        arc += (fm_clampf(arc_tgt, -1.0f, 1.0f) - arc) * (float)n * (1.0f / (35.0f * EN_SR));
    arcm = arc * motion;
    en_arc = arcm;
    pl_decay += ((en_frozen ? 0.9995f : pl_decay_t) - pl_decay) * 0.002f;
    pl_dd2 = fm_clampf(pl_decay + 0.15f, 0.25f, 0.5f);
    rev_in_gain += ((en_frozen ? 0.0f : 1.0f) - rev_in_gain) * 0.01f;
    if (en_playing && !en_frozen && !change_pending) {
        drift_left -= (float)n;
        if (!fifth_done && drift_left < 0.5f * drift_total) {
            fifth_done = 1;                      /* halfway: the bass may lean on the fifth */
            if (org_frand(ORG_BASS) < (float)par[P_FIFTH] * 0.01f * org_prob(ORG_BASS) && chord_nt >= 3)
                bass_to(chord_pcs[2]);
        }
        if (drift_left <= 0.0f)
            change_pending = 1;
    }
    en_drift = drift_total > 0.0f ? 1.0f - fm_clampf(drift_left / drift_total, 0.0f, 1.0f) : 0.0f;
    for (i = 0; i < EN_NLOOP; i++)
        en_loop_glow[i] *= 0.985f;
    for (i = 0; i < EN_NDRUM; i++)
        en_drum_glow[i] *= 0.95f;
}

/* ------------------------------------------------- event-level interactions --- */
/* Synchronize and respond: two listeners that asked for an event-level relationship reply to a source's
 * event, on a short grid set by the pair's timing. Fixed queue, audio thread only. Replies are GEN_EV_REPLY
 * and are never answered again, so a pair cannot ping-pong. */
#define EV_REPLY_N 8
typedef struct {
    uint32_t left;
    uint8_t on, org, pitch, vel;
} ev_reply_t;
static ev_reply_t reply[EV_REPLY_N];
/* replies sent to USB: their note-offs are timed separately from the internal decay */
#define EV_MIDI_OFF 8
typedef struct {
    uint32_t left;
    uint8_t on, org, ch, pitch;
} ev_midi_off_t;
static ev_midi_off_t midi_off[EV_MIDI_OFF];

static void reply_midi_reset(void)
{
    int i;
    for (i = 0; i < EV_MIDI_OFF; i++)
        midi_off[i].on = 0;
}

static void reply_midi_all_off(uint8_t org)
{
    int i;
    for (i = 0; i < EV_MIDI_OFF; i++)
        if (midi_off[i].on && (org == 0xffu || midi_off[i].org == org)) {
            midi(0x80u | midi_off[i].ch, midi_off[i].pitch, 0);
            midi_off[i].on = 0;
        }
}

static uint32_t ev_delay(int timing)
{
    uint32_t m = timing == CLK_1_8 ? 8u : timing == CLK_1_4 ? 4u : timing == CLK_1_2 ? 2u : 1u;
    return (uint32_t)(step_len * (float)m);
}

static uint8_t ev_reply_pitch(uint8_t listener, uint8_t source, uint8_t sync)
{
    int n = gen_env.chord_n ? gen_env.chord_n : 1;
    int pc, base;
    if (sync)
        return source;                 /* synchronize: land on the source's own note */
    pc = gen_env.chord[org_irand((org_id_t)listener, n) % n] % 12;
    base = listener == ORG_PAD ? 48 : listener == ORG_BELLS ? 60 : listener == ORG_BASS ? 36 : 48;
    return (uint8_t)(base + pc);
}

static void ev_reply_push(uint8_t org, uint8_t pitch, uint8_t vel, uint32_t left)
{
    int i, best = -1;
    for (i = 0; i < EV_REPLY_N; i++)
        if (!reply[i].on) {
            best = i;
            break;
        }
        else if (best < 0 || reply[i].left < reply[best].left)
            best = i;
    reply[best].on = 1;
    reply[best].org = org;
    reply[best].pitch = pitch;
    reply[best].vel = vel;
    reply[best].left = left ? left : 1u;
}

static void ix_on_event(const gen_event_t *e)
{
    int l;
    if (e->kind != GEN_EV_NOTE || !e->vel)
        return;
    for (l = 0; l < N_ORG; l++) {
        const gen_pair_t *p;
        float chance;
        if (l == e->org)
            continue;
        p = gen_ix_at((org_id_t)l, (org_id_t)e->org);
        if (!p || !p->strength)
            continue;
        chance = (float)p->strength * 0.01f;
        if (p->mode == IX_RESPOND) {
            if (org_frand((org_id_t)l) < chance)
                ev_reply_push((uint8_t)l, ev_reply_pitch((uint8_t)l, e->pitch, 0),
                              (uint8_t)(70 + 40 * org_frand((org_id_t)l)), ev_delay(p->timing));
        } else if (p->mode == IX_SYNC) {
            if (org_frand((org_id_t)l) < chance * 0.6f)
                ev_reply_push((uint8_t)l, ev_reply_pitch((uint8_t)l, e->pitch, 1),
                              (uint8_t)(40 + 35 * org_frand((org_id_t)l)), ev_delay(p->timing));
        }
    }
}

static void event_bus(void)
{
    gen_event_t e;
    while (gen_event_pop(&e))
        ix_on_event(&e);
}

static void reply_midi_off_step(uint32_t n)
{
    int i;
    for (i = 0; i < EV_MIDI_OFF; i++)
        if (midi_off[i].on && (midi_off[i].left <= n || (midi_off[i].left -= n) == 0)) {
            midi(0x80u | midi_off[i].ch, midi_off[i].pitch, 0);
            midi_off[i].on = 0;
        }
}

static void reply_midi_on(uint8_t org, uint8_t pitch, uint8_t vel)
{
    org_param_t *p = gen_org_param((org_id_t)org);
    int i, best = 0;
    if (!p || !(p->dest & DEST_EVENT) || !(p->dest & DEST_USB) || !p->event_send)
        return;
    midi(0x90u | gen_usb_channel[org], pitch, vel);
    for (i = 0; i < EV_MIDI_OFF; i++)
        if (!midi_off[i].on) {
            best = i;
            break;
        }
    midi_off[best].on = 1;
    midi_off[best].org = org;
    midi_off[best].ch = gen_usb_channel[org];
    midi_off[best].pitch = pitch;
    midi_off[best].left = (uint32_t)(0.45f * EN_SR);
}

static void reply_step(uint32_t n)
{
    reply_midi_off_step(n);
    int i;
    for (i = 0; i < EV_REPLY_N; i++)
        if (reply[i].on && (reply[i].left <= n || (reply[i].left -= n) == 0)) {
            uint8_t org = reply[i].org;
            reply[i].on = 0;
            if (ev_note(org, reply[i].pitch, reply[i].vel))
                reply_midi_on(org, reply[i].pitch, reply[i].vel);
            gen_event_post(GEN_EV_REPLY, org, reply[i].pitch, reply[i].vel, 0, DEST_EVENT);
        }
}

void en_render(int32_t *out, uint32_t n, uint32_t gain_q12)
{
    const float gain = (float)gain_q12 * (1.0f / 4096.0f) * 2.0f;
    drain();
    gen_render_sync();
    if (en_ext && ++ext_age > 100u)
        en_ext = 0;
    while (n) {
        uint32_t k = n > BLK ? BLK : n;
        int timed = en_playing && !en_ext;
        if (timed) {
            if (pulse_left <= 0.0f) {
                clock_pulse();
                pulse_left += step_len * (1.0f / 6.0f);
            }
            if ((float)k > pulse_left)
                k = (uint32_t)pulse_left + 1u;
        }
        if (k > n)
            k = n;
        {
            int32_t w = drums_wait();            /* a swung hit lands on its sample */
            if (w > 0 && (uint32_t)w < k)
                k = (uint32_t)w;
        }
        if (timed)
            pulse_left -= (float)k;
        control(k);
        event_bus();
        reply_step(k);
        render_chunk(out, k, gain);
        drums_wait_step((int32_t)k);
        out += 2 * k;
        n -= k;
    }
}
