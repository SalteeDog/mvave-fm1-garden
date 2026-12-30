/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The instrument on the host: the pure parts (Euclid, scales, chords, voice leading, names) and the
 * render (sound, no NaN, bounded, the loops evolve, the chord drifts, freeze holds). */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "app.h"

static int fails;
#define CHECK(c, ...)                                                                                              \
    do {                                                                                                           \
        if (!(c)) {                                                                                                \
            printf("FAIL %s:%d: ", __FILE__, __LINE__);                                                            \
            printf(__VA_ARGS__);                                                                                   \
            printf("\n");                                                                                          \
            fails++;                                                                                               \
        }                                                                                                          \
    } while (0)

static uint32_t midi_count, midi_on, midi_off;
static int midi_rec;
static uint32_t rec_pc_mask, rec_pool;
static int rec_root, rec_bad;
void en_midi_out(uint32_t st, uint32_t d1, uint32_t d2)
{
    if ((st & 0xF0u) == 0x90u && d2)
        midi_on++;
    else if ((st & 0xF0u) == 0x80u)
        midi_off++;
    midi_count++;
    if (midi_rec && (st & 0xF0u) == 0x90u && d2 && (st & 0x0Fu) != 9u) {
        int pc = (int)(((int)d1 - rec_root + 120) % 12);
        rec_pc_mask |= 1u << pc;
        if (!(rec_pool >> pc & 1u))
            rec_bad++;
    }
}

static uint32_t pat(const char *s)
{
    uint32_t m = 0;
    int i;
    for (i = 0; s[i]; i++)
        if (s[i] == 'x')
            m |= 1u << i;
    return m;
}

static int popcount(uint32_t m)
{
    int c = 0;
    while (m) {
        c += (int)(m & 1u);
        m >>= 1;
    }
    return c;
}

static int32_t buf[2 * 256];
static float peak, sum2, stereodiff, hf2, hf_last[2];
static int bad;
static void run(float secs)
{
    int blocks = (int)(secs * 44100.0f / 256.0f), b, j;
    for (b = 0; b < blocks; b++) {
        en_render(buf, 256, 2048);
        for (j = 0; j < 512; j++) {
            float x = (float)buf[j] / 8388608.0f;
            if (x != x)
                bad++;
            if (fabsf(x) > peak)
                peak = fabsf(x);
            sum2 += x * x;
            {
                int ch = j & 1;
                float d = x - hf_last[ch];
                hf2 += d * d;
                hf_last[ch] = x;
            }
            if (!(j & 1))
                stereodiff += fabsf((float)(buf[j + 1] - buf[j]) * (1.0f / 8388608.0f));
        }
    }
}

static float hf_run(float secs)
{
    int blocks = (int)(secs * 44100.0f / 256.0f);
    hf2 = 0.0f;
    hf_last[0] = hf_last[1] = 0.0f;
    run(secs);
    return sqrtf(hf2 / (float)(blocks * 512));
}

/* GARDEN Phase 2: a fresh instrument, a fixed shared seed drained, the organisms seeded, the garden
 * regrown from those streams. ALT flips the bells seed, to diverge it. */
static const uint32_t SEED[N_ORG] = {0x11111111u, 0x22222222u, 0x33333333u, 0x44444444u};
static const uint8_t SID[N_ORG] = {ORG_PAD, ORG_BELLS, ORG_BASS, ORG_PULSE};
static void replay(uint32_t alt)
{
    int o;
    en_init();
    en_play(0);                          /* stop first: no leftover tick fires during the setup renders */
    en_reseed(0xDEADBEEFu);
    for (o = 0; o < N_ORG; o++)
        gen_org_seed_set((org_id_t)SID[o], SEED[o] ^ (o == ORG_BELLS ? alt : 0u));
    run(0.01f);                          /* drain the stop and the reseed; the organisms pick up their seeds */
    en_regrow();                         /* the garden, from the fixed streams */
    run(0.01f);
    en_play(1);                          /* the transport: grid phase 0, pulse armed (deterministic) */
    run(0.01f);
}

/* a composed piece as project_compose puts it into play: the slot applied and the garden regrown from
 * its own seeds */
static slot_t comp_slot;
static int compose_apply(const user_def_t *d)
{
    int p;
    if (gen_user_piece(d, &comp_slot) != 0)
        return -1;
    en_init();
    en_play(0);
    for (p = 0; p < P_NPARAMS; p++)
        en_set(p, comp_slot.par[p]);
    en_set(P_MIDI, 1);
    en_pool(comp_slot.pool);
    gen_org_load(comp_slot.org, comp_slot.org_seed);
    gen_usb_channels_load();
    gen_ix_load(comp_slot.ix);
    en_regrow();
    run(0.02f);
    en_play(1);
    run(0.02f);
    return 0;
}

static user_def_t test_def(void)
{
    user_def_t d;
    memset(&d, 0, sizeof d);
    d.version = USER_VERSION;
    d.primary = 1;
    d.secondary = USER_NO_MOOD;
    d.speed = 50;
    d.root = 2;
    d.drone = 1;
    d.drone_dial = 4;
    d.texture = USER_TEX_WIND;
    d.pad = 1;
    d.bass = 1;
    d.bells = 1;
    d.beat = 1;
    d.silences = 0;
    d.seed = 0x51ED270Bu;
    return d;
}

int main(void)
{
    int pcs[4], n, i;
    char name[16];

    /* Euclid: the classic patterns */
    CHECK(en_euclid(3, 8, 0) == pat("x..x..x."), "E(3,8) %x", en_euclid(3, 8, 0));
    CHECK(en_euclid(5, 8, 0) == pat("x.xx.xx."), "E(5,8) %x", en_euclid(5, 8, 0));
    CHECK(en_euclid(4, 16, 0) == pat("x...x...x...x..."), "E(4,16)");
    CHECK(en_euclid(0, 16, 0) == 0, "E(0,16)");
    CHECK(en_euclid(7, 7, 0) == 0x7Fu, "E(7,7)");
    for (i = 0; i <= 12; i++)
        CHECK(popcount(en_euclid(i, 12, 5)) == i, "E(%d,12) has %d hits", i, popcount(en_euclid(i, 12, 5)));
    CHECK(en_euclid(1, 7, 3) == 1u << 3, "rotation");

    /* scales and chords */
    {
        int st[12];
        CHECK(en_scale(EN_MODE_POOL[MODE_DORIAN], st) == 7 && st[2] == 3 && st[6] == 10, "Dorian steps");
        CHECK(en_scale(EN_MODE_POOL[MODE_PENT_MIN], st) == 5, "pentatonic minor has 5");
        CHECK(en_scale(0, st) == 1, "the root is always in");
    }
    n = en_chord_tones(EN_MODE_POOL[MODE_IONIAN], 0, 0, pcs);
    CHECK(n == 4 && pcs[0] == 0 && pcs[1] == 4 && pcs[2] == 7 && pcs[3] == 11, "C Ionian I = Cmaj7");
    CHECK(!strcmp(en_chord_name(pcs, n, name), "CM7"), "name %s", name);
    n = en_chord_tones(EN_MODE_POOL[MODE_DORIAN], 2, 0, pcs);
    CHECK(!strcmp(en_chord_name(pcs, n, name), "Dm7"), "D Dorian i: %s", name);
    n = en_chord_tones(EN_MODE_POOL[MODE_DORIAN], 2, 3, pcs);
    CHECK(!strcmp(en_chord_name(pcs, n, name), "G7"), "D Dorian IV: %s", name);
    n = en_chord_tones(EN_MODE_POOL[MODE_PENT_MAJ], 0, 0, pcs);
    CHECK(n == 3, "pentatonic chords have three tones (%d)", n);
    n = en_chord_tones(1u | 1u << 4 | 1u << 7 | 1u << 9, 0, 0, pcs);   /* four notes: no doubled tones */
    CHECK(n == 3 && pcs[0] != pcs[1] && pcs[1] != pcs[2] && pcs[0] != pcs[2], "4-note pool: distinct");
    n = en_chord_tones(1u | 1u << 4 | 1u << 7, 0, 1, pcs);
    CHECK(n == 3, "3-note pool: all three (%d)", n);

    /* voice leading: small moves, in range, no unisons */
    {
        int from[4] = {50, 57, 62, 66}, to[4], cm7[4] = {0, 4, 7, 11}, f7[4] = {5, 9, 0, 4}, tot = 0;
        en_voice_lead(from, cm7, 4, to, 48, 77);
        for (i = 0; i < 4; i++) {
            CHECK(to[i] >= 48 && to[i] <= 77, "range %d", to[i]);
            tot += abs(to[i] - from[i]);
        }
        CHECK(tot <= 8, "Cmaj7 from D-ish: moved %d", tot);
        memcpy(from, to, sizeof from);
        en_voice_lead(from, f7, 4, to, 48, 77);
        tot = 0;
        for (i = 0; i < 4; i++)
            tot += abs(to[i] - from[i]);
        CHECK(tot <= 6, "CM7 -> FM7 moved %d", tot);
        CHECK(to[0] != to[1] && to[1] != to[2] && to[2] != to[3] && to[0] != to[3], "no unisons");
    }

    /* texts */
    {
        char t[12];
        en_param_text(P_DRIFT, 0, t);
        CHECK(!strcmp(t, "20s"), "drift 0: %s", t);
        en_param_text(P_DRIFT, 100, t);
        CHECK(!strcmp(t, "5:00"), "drift 100: %s", t);
        en_param_text(P_ETIME, 3, t);
        CHECK(!strcmp(t, "1 bar"), "etime: %s", t);
        en_param_text(P_BOCT, 1, t);
        CHECK(!strcmp(t, "+1"), "boct: %s", t);
    }

    /* the sonic-variety params: sane ranges, neutral defaults, their texts */
    {
        char t[12];
        const int NEWP[7] = {P_PWIDTH, P_VCUT, P_VRES, P_VLFO, P_VDEPTH, P_HARM, P_VOICE};
        const int DEF[7] = {0, 100, 0, 0, 0, 0, 50};
        for (i = 0; i < 7; i++) {
            const en_param_t *pi = en_param_info(NEWP[i]);
            CHECK(pi->lo <= pi->def && pi->def <= pi->hi, "param %d in range", NEWP[i]);
            CHECK(pi->def == DEF[i], "param %d default %d (want %d)", NEWP[i], pi->def, DEF[i]);
        }
        en_param_text(P_VOICE, 50, t);
        CHECK(!strcmp(t, "0s"), "voice mid: %s", t);
        en_param_text(P_VOICE, 75, t);
        CHECK(!strcmp(t, "+6s"), "voice up: %s", t);
        en_param_text(P_VOICE, 25, t);
        CHECK(!strcmp(t, "-6s"), "voice down: %s", t);
    }

    /* the render: silent at rest, sound when growing, never NaN, bounded */
    en_init();
    run(1.0f);
    CHECK(peak == 0.0f, "silent before play (%f)", (double)peak);
    en_play(1);
    peak = sum2 = 0.0f;
    run(20.0f);
    CHECK(!bad, "NaN in the output");
    CHECK(peak > 0.05f && peak < 0.99f, "peak %f", (double)peak);
    printf("  20 s playing: peak %.3f, rms %.4f, bars %u\n", (double)peak,
           (double)sqrtf(sum2 / (20.0f * 44100.0f * 2.0f)), en_bars / 16u);
    CHECK(en_bars / 16u >= 5u, "the grid ran (%u sixteenths)", en_bars);
    CHECK(en_pad_level > 0.5f, "the pad swelled (%f)", (double)en_pad_level);

    /* the chord drifts: with Drift at its shortest, a few changes in two minutes */
    {
        int changes = 0, last = en_chord_root * 16 + en_chord[0] % 16, k;
        en_set(P_DRIFT, 0);
        for (k = 0; k < 120; k++) {
            int now;
            run(1.0f);
            now = en_chord_root * 16 + en_chord[0] % 16;
            changes += now != last;
            last = now;
        }
        CHECK(changes >= 3, "chord changes in 2 min at Drift 0: %d", changes);
        printf("  chord changes in 2 min: %d\n", changes);
    }

    /* a chord change is heard: within 2 s no sounding voice sings a note outside the new chord */
    {
        int k, i, bad_s = 0, changes = 0, last = -1;
        en_set(P_DRIFT, 0);
        for (k = 0; k < 90 * 4; k++) {
            int sig = en_chord[0] | en_chord[1] << 7 | en_chord[2] << 14 | en_chord[3] << 21;
            static int since = -1;
            run(0.25f);
            if (sig != last) {
                if (last >= 0) {
                    changes++;
                    since = 0;
                }
                last = sig;
            } else if (since >= 0 && ++since == 8) {   /* 2 s after a change */
                uint32_t pcs = 0;
                for (i = 0; i < EN_NPAD; i++)
                    pcs |= 1u << (en_chord[i] % 12);
                for (i = 0; i < EN_NPAD; i++)
                    if (en_pad_amp[i] > 0.05f && !(pcs >> (en_pad_note[i] % 12) & 1u))
                        bad_s++;
                since = -1;
            }
        }
        CHECK(changes >= 3, "chord changes in 90 s at Drift 0: %d", changes);
        CHECK(!bad_s, "%d voices still off the new chord 2 s after a change", bad_s);
    }

    /* the loops evolve: with Evolve at 100, the phrases change */
    {
        int8_t before[EN_NLOOP][EN_LOOP_MAX];
        int diff = 0, l;
        en_set(P_EVOLVE, 100);
        en_set(P_DENSITY, 80);
        memcpy(before, (const void *)en_loop_note, sizeof before);
        run(90.0f);
        for (l = 0; l < EN_NLOOP; l++)
            for (i = 0; i < EN_LOOP_MAX; i++)
                diff += before[l][i] != en_loop_note[l][i];
        CHECK(diff > 0, "the loops evolved");
        for (l = 0; l < EN_NLOOP; l++)
            for (i = EN_LOOP_LEN[l]; i < EN_LOOP_MAX; i++)
                CHECK(en_loop_note[l][i] == -1, "loop %d slot %d past its end", l, i);
    }

    /* freeze: the chord holds */
    {
        int held = en_chord[0] + 128 * en_chord[1], k;
        en_freeze(1);
        for (k = 0; k < 60; k++) {
            run(1.0f);
            CHECK(en_chord[0] + 128 * en_chord[1] == held, "the chord moved while frozen");
        }
        en_freeze(0);
    }

    /* a new key while playing (a piece, the root, the scale): within 3 s no voice still sings the old
     * chord (a voice only takes its note at its next breath otherwise, up to a minute later) */
    {
        int k, stale = 0;
        en_freeze(0);
        en_set(P_ROOT, 6);                       /* a tritone away: nothing in common to hide behind */
        en_pool(EN_MODE_POOL[MODE_LYDIAN]);
        en_regrow();
        run(3.0f);
        for (k = 0; k < EN_NPAD; k++)
            if (en_pad_amp[k] > 0.02f && en_pad_note[k] != en_chord[k]) {
                printf("  voice %d sings %d, the chord has %d (amp %.2f)\n", k, en_pad_note[k], en_chord[k],
                       (double)en_pad_amp[k]);
                stale++;
            }
        CHECK(!stale, "%d voices still in the old key after 3 s", stale);
        en_set(P_ROOT, 2);
    }

    /* a pool change: the chord's tones are in it */
    {
        uint32_t pent = EN_MODE_POOL[MODE_PENT_MIN];
        en_pool(pent);
        run(0.1f);
        for (i = 0; i < 4; i++)
            CHECK(pent >> ((en_chord[i] - 2 + 120) % 12) & 1u, "chord note %d not in the pool", en_chord[i]);
    }

    /* every setting at its extremes: still bounded */
    {
        int p;
        for (p = 0; p < P_NPARAMS; p++)
            en_set(p, en_param_info(p)->hi);
        en_set(P_MIDI, 1);
        peak = 0.0f;
        run(30.0f);
        CHECK(!bad && peak < 1.0f, "all at max: peak %f", (double)peak);
        for (p = 0; p < P_NPARAMS; p++)
            en_set(p, en_param_info(p)->lo);
        en_set(P_TEMPO, 30);
        run(10.0f);
        CHECK(!bad, "all at min: NaN");
    }

    /* Bell tone and Bell oct are heard: brighter (zero crossings) and higher with them, bells alone */
    {
        float zc[3];
        int k;
        static const int TONE[3] = {0, 100, 0}, OCT[3] = {0, 0, 2};
        for (k = 0; k < 3; k++) {
            int b2, j;
            long z = 0;
            float prev = 0.0f;
            en_init();
            en_set(P_PAD, 0);
            en_set(P_BASS, 0);
            en_set(P_PULSE, 0);
            en_set(P_ECHO, 0);
            en_set(P_REVERB, 0);
            en_set(P_DENSITY, 100);
            en_set(P_BTONE, TONE[k]);
            en_set(P_BOCT, OCT[k]);
            en_play(1);
            for (b2 = 0; b2 < 20 * 44100 / 256; b2++) {
                en_render(buf, 256, 2048);
                for (j = 0; j < 256; j++) {
                    float x = (float)buf[2 * j];
                    z += (x > 0.0f) != (prev > 0.0f);
                    prev = x;
                }
            }
            zc[k] = (float)z;
        }
        CHECK(zc[1] > 2.5f * zc[0], "Bell tone 100 not brighter: %.0f vs %.0f", (double)zc[1], (double)zc[0]);
        CHECK(zc[2] > 1.8f * zc[0], "Bell oct +2 not higher: %.0f vs %.0f", (double)zc[2], (double)zc[0]);
        en_init();
        en_play(1);
    }

    /* GARDEN Phase 2: a fixed seed replays the garden, a changed seed changes it */
    {
        const int NB = EN_NLOOP * EN_LOOP_MAX;
        int8_t sig1[EN_NLOOP * EN_LOOP_MAX];
        uint32_t d1, d2, b0;
        int k, diff;

        replay(0u);
        b0 = en_bars;
        run(30.0f);
        d1 = en_bars - b0;
        for (k = 0; k < NB; k++)
            sig1[k] = ((const int8_t *)en_loop_note)[k];
        replay(0u);                              /* the same again: exactly the same garden */
        b0 = en_bars;
        run(30.0f);
        d2 = en_bars - b0;
        CHECK(d1 == d2, "same seed: grid %u vs %u", d1, d2);
        diff = 0;
        for (k = 0; k < NB; k++) {
            int8_t now = ((const int8_t *)en_loop_note)[k];
            if (now != sig1[k]) {
                if (diff < 3)
                    printf("  loop[%d] %d vs %d\n", k, sig1[k], now);
                diff++;
            }
        }
        CHECK(!diff, "same seed: %d loop notes differ", diff);
        replay(0x5A5A5A5Au);                     /* a different bells seed: a different bells garden */
        run(30.0f);
        diff = 0;
        for (k = 0; k < NB; k++)
            diff += ((const int8_t *)en_loop_note)[k] != sig1[k];
        CHECK(diff > 0, "a changed bells seed changes the bells (%d)", diff);
        en_init();                               /* and back to the ordinary garden */
    }

    /* GARDEN Phase 3 influence: a quiet pad broadcasts far less, and the bells (which imitate the pad)
     * feel it */
    {
        org_param_t p;
        float bi, ai;
        replay(0u);
        run(6.0f);
        CHECK(en_infl_sig(ORG_PAD) > 0.1f, "the playing pad broadcasts (%f)", (double)en_infl_sig(ORG_PAD));
        bi = en_infl(ORG_BELLS);
        p = *gen_org_param(ORG_PAD);
        p.activity = 0;
        gen_org_set(ORG_PAD, &p);
        run(8.0f);                               /* the pad fades (~5 s), the bus follows */
        CHECK(en_infl_sig(ORG_PAD) < 0.30f, "the quiet pad broadcasts far less (%f)", (double)en_infl_sig(ORG_PAD));
        ai = en_infl(ORG_BELLS);
        CHECK(ai < bi, "the bells feel the quiet pad (%f -> %f)", (double)bi, (double)ai);
        p = *gen_org_param(ORG_PAD);
        p.activity = 100;
        gen_org_set(ORG_PAD, &p);
        en_init();                               /* and back to the ordinary garden */
    }

    /* routing gates the legacy layer's sound without stopping its generation (USB keeps receiving) */
    {
        uint32_t m0;
        en_init();
        en_set(P_PAD, 100);
        en_set(P_BELLS, 0);
        en_set(P_BASS, 0);
        en_set(P_PULSE, 0);
        en_set(P_ECHO, 0);
        en_set(P_REVERB, 0);
        en_set(P_EVENT, 0);
        gen_set_dest(ORG_PAD, DEST_USB);          /* the pad's legacy sound is not routed */
        en_play(1);
        run(4.0f);
        peak = 0.0f;
        run(3.0f);
        CHECK(peak < 0.01f, "legacy layer muted while still generating (%f)", (double)peak);
        m0 = midi_count;
        run(3.0f);
        CHECK(midi_count > m0, "USB still receives while the legacy layer is muted");
        gen_set_dest(ORG_PAD, DEST_LEGACY);       /* bring the layer back */
        peak = 0.0f;
        run(6.0f);
        CHECK(peak > 0.01f, "the legacy layer returns after a reroute (%f)", (double)peak);
        en_init();
        en_play(1);
    }

    /* the additive event engine: its own polyphony, its transport gate and its lifecycle */
    {
        org_param_t p;
        en_init();
        en_set(P_PAD, 0);
        en_set(P_BELLS, 0);
        en_set(P_BASS, 0);
        en_set(P_PULSE, 0);
        en_set(P_ECHO, 0);
        en_set(P_REVERB, 0);
        en_set(P_EVENT, 80);
        for (i = 0; i < N_ORG; i++)
            gen_set_dest((org_id_t)i, 0);
        en_play(0);
        run(0.2f);
        p = *gen_org_param(ORG_PAD);
        p.transport = TR_PLAYING;
        gen_org_set(ORG_PAD, &p);
        gen_set_dest(ORG_PAD, DEST_EVENT);
        gen_route_note(ORG_PAD, 60, 100);
        run(0.05f);
        CHECK(en_ev_voices() == 0, "transport playing: silent while resting (%d voices)", en_ev_voices());
        p.transport = TR_ALWAYS;
        gen_org_set(ORG_PAD, &p);
        gen_set_dest(ORG_PAD, DEST_EVENT);
        gen_route_note(ORG_PAD, 60, 100);
        run(0.05f);
        CHECK(en_ev_voices() > 0, "transport always: the voice speaks (%d)", en_ev_voices());
        gen_set_dest(ORG_PAD, 0);
        run(0.01f);
        CHECK(en_ev_voices() == 0, "rerouting away closes the event voices (%d)", en_ev_voices());
        /* the per-organism clock division: 1/8 lets one note in eight through */
        gen_set_dest(ORG_PAD, DEST_EVENT);
        p = *gen_org_param(ORG_PAD);
        p.clock_div = CLK_1_8;
        gen_org_set(ORG_PAD, &p);
        gen_set_dest(ORG_PAD, DEST_EVENT);
        for (i = 0; i < 8; i++)
            gen_route_note(ORG_PAD, (uint8_t)(48 + i), 100);
        run(0.02f);
        CHECK(en_ev_voices() == 1, "clock 1/8: one of eight notes speaks (%d)", en_ev_voices());
        gen_route_all_off();
        run(0.01f);
        CHECK(en_ev_voices() == 0, "all-off silences every event voice (%d)", en_ev_voices());
        p = *gen_org_param(ORG_PAD);
        p.clock_div = CLK_1X;
        gen_org_set(ORG_PAD, &p);
        gen_set_dest(ORG_PAD, DEST_EVENT);
        for (i = 0; i < 20; i++)
            gen_route_note(ORG_PAD, (uint8_t)(40 + i), 100);
        run(0.02f);
        CHECK(en_ev_voices() > 0 && en_ev_voices() <= 12, "the voice bank is bounded (%d)", en_ev_voices());
        gen_route_all_off();
        run(0.01f);
        gen_set_dest(ORG_PAD, DEST_EVENT);
        gen_set_dest(ORG_BELLS, DEST_EVENT);
        en_play(1);
        peak = sum2 = 0.0f;
        run(20.0f);
        CHECK(!bad, "NaN from the event engine");
        CHECK(peak > 0.005f && peak < 0.99f, "the event engine sounds alone (peak %f)", (double)peak);
        en_set(P_EVTTIM, 100);
        en_set(P_EVTSHP, 60);
        en_set(P_EVTTONE, 45);
        gen_route_note(ORG_PAD, 67, 100);
        peak = 0.0f;
        run(5.0f);
        CHECK(!bad && peak > 0.003f && peak < 0.99f, "event Timbre/Shape/Tone sounds (peak %f)", (double)peak);
        gen_set_dest(ORG_PAD, 0);
        gen_set_dest(ORG_BELLS, 0);
        run(1.0f);
        peak = 0.0f;
        run(1.0f);
        CHECK(peak < 0.01f, "no stuck event voices after a reroute (%f)", (double)peak);
        /* Event Send 0 silences the event-layer voice but the event is still published: the Matrix
         * and the event bus do not depend on it. */
        p = *gen_org_param(ORG_PAD);
        p.event_send = 0;
        gen_org_set(ORG_PAD, &p);
        gen_set_dest(ORG_PAD, DEST_EVENT);
        gen_event_init();
        gen_route_note(ORG_PAD, 64, 100);
        CHECK(gen_event_count() == 1, "Event Send 0 still publishes its event (%d)", gen_event_count());
        run(0.02f);
        CHECK(en_ev_voices() == 0, "Event Send 0 makes no event voice (%d)", en_ev_voices());
        p.event_send = 100;
        gen_org_set(ORG_PAD, &p);
        en_init();
        en_play(1);
    }

    /* event-level respond: a source event schedules a listener reply on the pair's grid */
    {
        org_param_t p;
        gen_pair_t *ix;
        int before;
        en_init();
        en_set(P_PAD, 0);
        en_set(P_BELLS, 0);
        en_set(P_BASS, 0);
        en_set(P_PULSE, 0);
        en_set(P_ECHO, 0);
        en_set(P_REVERB, 0);
        en_set(P_EVENT, 80);
        for (i = 0; i < N_ORG; i++)
            gen_set_dest((org_id_t)i, 0);
        en_play(0);
        run(0.2f);
        p = *gen_org_param(ORG_PAD);
        p.transport = TR_ALWAYS;
        gen_org_set(ORG_PAD, &p);
        gen_set_dest(ORG_PAD, DEST_EVENT | DEST_USB);
        p = *gen_org_param(ORG_BELLS);
        p.transport = TR_ALWAYS;
        gen_org_set(ORG_BELLS, &p);
        gen_set_dest(ORG_BELLS, DEST_EVENT);
        ix = gen_ix_at(ORG_PAD, ORG_BELLS);
        ix->mode = IX_RESPOND;
        ix->strength = 100;
        ix->timing = CLK_1X;
        gen_org_seed_set(ORG_PAD, 0x12345678u);   /* a fixed roll: a reply is certain at strength 100 */
        midi_on = midi_off = 0;
        gen_route_note(ORG_BELLS, 72, 100);
        run(0.02f);
        before = en_ev_voices();
        run(1.0f);                                /* past the reply's one-sixteenth delay */
        CHECK(before >= 1 && en_ev_voices() > before, "respond scheduled a reply (%d -> %d)", before, en_ev_voices());
        CHECK(midi_on > 0 && midi_off > 0, "reply MIDI out sends on/off (%u/%u)", midi_on, midi_off);
        en_init();
        en_play(1);
    }

    /* the stereo walk: seeded, slow, and silent when Drift is zero */
    {
        org_param_t p;
        int o, moved = 0;
        en_init();
        for (o = 0; o < N_ORG; o++) {
            p = *gen_org_param((org_id_t)o);
            p.pan_spread = 100;
            p.pan_wander = 100;
            gen_org_set((org_id_t)o, &p);
        }
        en_play(1);
        stereodiff = 0.0f;
        run(25.0f);
        CHECK(stereodiff > 10.0f, "the stereo field is not mono (%f)", (double)stereodiff);
        for (o = 0; o < N_ORG; o++)
            if (fabsf(en_pan((org_id_t)o)) > 0.01f)
                moved++;
        CHECK(moved == N_ORG, "the organisms walk the stereo field (%d of %d)", moved, N_ORG);
        for (o = 0; o < N_ORG; o++) {
            p = *gen_org_param((org_id_t)o);
            p.pan_wander = 0;
            gen_org_set((org_id_t)o, &p);
        }
        run(5.0f);
        moved = 0;
        for (o = 0; o < N_ORG; o++)
            if (fabsf(en_pan((org_id_t)o)) > 0.01f)
                moved++;
        CHECK(!moved, "drift 0 returns every organism to its base (%d still moving)", moved);
        /* Spread 0 must also collapse the pad's Motion wobble: the field is mono */
        en_init();
        en_set(P_PAD, 100);
        en_set(P_BELLS, 0);
        en_set(P_BASS, 0);
        en_set(P_PULSE, 0);
        en_set(P_ECHO, 0);
        en_set(P_REVERB, 0);
        en_set(P_EVENT, 0);
        en_set(P_MOTION, 100);
        p = *gen_org_param(ORG_PAD);
        p.pan_spread = 0;
        p.pan_wander = 100;
        gen_org_set(ORG_PAD, &p);
        en_play(1);
        run(6.0f);
        stereodiff = 0.0f;
        run(10.0f);
        CHECK(stereodiff < 5.0f, "Spread 0 collapses the pad's motion to mono (%f)", (double)stereodiff);
        en_init();
        en_play(1);
    }

    /* the five bell instruments all speak; the drone is silent at 0 and audible above it */
    {
        int voice;
        org_param_t bp;
        for (voice = 0; voice < N_BELLVOICE; voice++) {
            en_init();
            en_set(P_PAD, 0);
            en_set(P_BELLS, 80);
            en_set(P_BASS, 0);
            en_set(P_PULSE, 0);
            en_set(P_ECHO, 0);
            en_set(P_REVERB, 0);
            en_set(P_EVENT, 0);
            en_set(P_DRONE, 0);
            bp = *gen_org_param(ORG_BELLS);
            bp.bell_voice = (uint8_t)voice;
            gen_org_set(ORG_BELLS, &bp);
            en_play(1);
            peak = 0.0f;
            run(12.0f);
            CHECK(!bad, "NaN from bell voice %d", voice);
            CHECK(peak > 0.002f && peak < 0.99f, "bell voice %d sounds (peak %f)", voice, (double)peak);
        }
        en_init();
        en_set(P_PAD, 0);
        en_set(P_BELLS, 0);
        en_set(P_BASS, 0);
        en_set(P_PULSE, 0);
        en_set(P_ECHO, 0);
        en_set(P_REVERB, 0);
        en_set(P_EVENT, 0);
        en_set(P_DRONE, 60);
        en_set(P_DRTEXT, 60);
        en_set(P_DRMOVE, 60);
        en_set(P_DRTONE, 50);
        en_play(1);
        peak = 0.0f;
        run(15.0f);
        CHECK(!bad, "NaN from the drone");
        CHECK(peak > 0.003f && peak < 0.99f, "the drone sounds (peak %f)", (double)peak);
        for (i = 0; i < 4; i++)
            CHECK(en_drone_note(i) >= 30.0f, "drone voice %d is in a real register (%.1f)", i, (double)en_drone_note(i));
        en_play(0);
        run(2.0f);
        peak = 0.0f;
        run(2.0f);
        CHECK(peak < 0.01f, "the drone fades at rest (%f)", (double)peak);
        en_init();
        en_play(1);
    }

    /* the drone's wind texture adds noise energy, and switching back to surf is clean */
    {
        char nm[10];
        float hf_bed, hf_wind, hf_surf, hf_birds;
        int calls0;
        en_init();
        en_set(P_PAD, 0);
        en_set(P_BELLS, 0);
        en_set(P_BASS, 0);
        en_set(P_PULSE, 0);
        en_set(P_ECHO, 0);
        en_set(P_REVERB, 0);
        en_set(P_EVENT, 0);
        en_set(P_DRONE, 70);
        en_set(P_DRTEXT, 0);
        en_set(P_DRMOVE, 70);
        en_set(P_DRTONE, 55);
        en_set(P_DRIFT, 100);
        en_set(P_DRSOUND, 1);
        en_param_text(P_DRSOUND, 0, nm);
        CHECK(!strcmp(nm, "Surf"), "the drone sound's first name is Surf (%s)", nm);
        en_param_text(P_DRSOUND, 1, nm);
        CHECK(!strcmp(nm, "Wind"), "the drone sound's second name is Wind (%s)", nm);
        en_param_text(P_DRSOUND, 2, nm);
        CHECK(!strcmp(nm, "Birds"), "the drone sound's third name is Birds (%s)", nm);
        en_play(1);
        bad = 0;
        run(0.2f);
        hf_bed = hf_run(3.0f);
        en_set(P_DRTEXT, 65);
        run(0.2f);
        peak = 0.0f;
        hf_wind = hf_run(3.0f);
        CHECK(hf_wind > hf_bed * 2.0f, "the wind texture adds high-frequency energy (%f > %f)", (double)hf_wind,
              (double)(hf_bed * 2.0f));
        en_set(P_DRSOUND, 0);
        run(0.2f);
        hf_surf = hf_run(3.0f);
        CHECK(hf_surf > hf_bed * 2.0f, "the surf texture adds high-frequency energy (%f > %f)", (double)hf_surf,
              (double)(hf_bed * 2.0f));
        en_set(P_DRSOUND, 2);
        en_set(P_DRMOVE, 100);
        run(0.2f);
        calls0 = en_drone_bird_calls();
        hf_birds = hf_run(4.0f);
        CHECK(en_drone_bird_calls() > calls0, "the birds texture schedules calls (%d -> %d)", calls0,
              en_drone_bird_calls());
        CHECK(hf_birds > hf_bed * 2.0f, "the birds texture adds high-frequency energy (%f > %f)", (double)hf_birds,
              (double)(hf_bed * 2.0f));
        CHECK(!bad, "NaN from the drone textures");
        CHECK(peak < 0.99f, "the drone textures stay bounded (peak %f)", (double)peak);
        en_play(0);
        run(2.0f);
        peak = 0.0f;
        run(2.0f);
        CHECK(peak < 0.01f, "the drone fades at rest after the texture switch (%f)", (double)peak);
        en_init();
        en_play(1);
    }

    /* stop: the tails die away */
    for (i = 0; i < P_NPARAMS; i++)
        en_set(i, en_param_info(i)->def);
    en_play(0);
    run(40.0f);
    peak = 0.0f;
    run(1.0f);
    CHECK(peak < 0.01f, "quiet after stopping (%f)", (double)peak);
    CHECK(midi_count > 50u, "MIDI out (%u)", midi_count);

    /* the user-defined composer: deterministic replay (loops, pulse, chord, pads) */
    {
        user_def_t d = test_def();
        int8_t loops1[EN_NLOOP][EN_LOOP_MAX];
        uint32_t pat1[EN_NDRUM];
        uint8_t chord1[4], pad1[EN_NPAD], lpos1[EN_NLOOP], dpos1[EN_NDRUM];
        uint32_t bars1;
        int k;
        d.seed = 0x13572468u;
        CHECK(compose_apply(&d) == 0, "compose def");
        en_seed(0x1111u);                        /* pressing PLAY's clock stir must not alter a fixed seed */
        run(30.0f);
        memcpy(loops1, (const void *)en_loop_note, sizeof loops1);
        memcpy(pat1, (const void *)en_drum_pat, sizeof pat1);
        memcpy(chord1, (const void *)en_chord, sizeof chord1);
        memcpy(pad1, (const void *)en_pad_note, sizeof pad1);
        memcpy(lpos1, (const void *)en_loop_pos, sizeof lpos1);
        memcpy(dpos1, (const void *)en_drum_pos, sizeof dpos1);
        bars1 = en_bars;
        CHECK(compose_apply(&d) == 0, "compose def again");
        en_seed(0x2222u);
        run(30.0f);
        CHECK(memcmp(loops1, (const void *)en_loop_note, sizeof loops1) == 0, "composed replay: loops");
        CHECK(memcmp(pat1, (const void *)en_drum_pat, sizeof pat1) == 0, "composed replay: pulse patterns");
        CHECK(memcmp(chord1, (const void *)en_chord, sizeof chord1) == 0, "composed replay: chord");
        CHECK(memcmp(pad1, (const void *)en_pad_note, sizeof pad1) == 0, "composed replay: pad notes");
        CHECK(memcmp(lpos1, (const void *)en_loop_pos, sizeof lpos1) == 0, "composed replay: loop positions");
        CHECK(memcmp(dpos1, (const void *)en_drum_pos, sizeof dpos1) == 0, "composed replay: pulse positions");
        CHECK(bars1 == en_bars, "composed replay: bars %u vs %u", bars1, en_bars);
        CHECK(!bad, "NaN in composed replay");
        (void)k;
    }

    /* the composer: every pitched note stays in the selected mode */
    {
        user_def_t d = test_def();
        d.primary = 4;             /* Melancholy, Aeolian */
        d.root = 2;                /* D */
        d.beat = 0;                /* drums are not pitched in the scale */
        int steps[12];
        int nst, pc;
        d.seed = 0x2468ACE1u;
        CHECK(compose_apply(&d) == 0, "compose Aeolian");
        nst = en_scale(comp_slot.pool, steps);
        rec_root = d.root;
        rec_pool = comp_slot.pool;
        rec_bad = 0;
        rec_pc_mask = 0;
        midi_rec = 1;
        bad = 0;
        run(60.0f);
        midi_rec = 0;
        CHECK(!bad, "NaN in composed mode test");
        CHECK(rec_pc_mask != 0, "composed piece made pitched notes");
        CHECK(rec_bad == 0, "%d pitched notes outside the mode", rec_bad);
        CHECK(nst == 7, "Aeolian scale has 7 notes");
        (void)pc;
    }

    /* the composer: the identifying note is heard in the first minute, for every mood */
    {
        static const int IDX[6][2] = {{3, -1}, {2, 6}, {6, -1}, {5, -1}, {5, -1}, {1, -1}};
        int mood, k;
        for (mood = 0; mood < USER_NMOODS; mood++) {
            user_def_t d = test_def();
            int steps[12], nst, root, pc0, pc1;
            d.primary = (uint8_t)mood;
            d.root = 0;        /* C */
            d.beat = 0;
            d.drone = 0;
            d.pad = 1;
            d.bells = 1;
            d.bass = 1;
            d.seed = 0x77770000u + (uint32_t)mood * 37u;
            CHECK(compose_apply(&d) == 0, "compose mood %d", mood);
            nst = en_scale(comp_slot.pool, steps);
            root = d.root;
            rec_root = root;
            rec_pool = comp_slot.pool;
            rec_bad = 0;
            rec_pc_mask = 0;
            midi_rec = 1;
            run(60.0f);
            midi_rec = 0;
            pc0 = (root + steps[IDX[mood][0] % nst]) % 12;
            CHECK(rec_pc_mask >> pc0 & 1u, "mood %d identifying note %d not heard in 60 s", mood, pc0);
            if (IDX[mood][1] >= 0) {
                pc1 = (root + steps[IDX[mood][1] % nst]) % 12;
                CHECK(rec_pc_mask >> pc1 & 1u, "mood %d second identifying note %d not heard", mood, pc1);
            }
            (void)k;
        }
    }

    /* the composer: silences fade out, hold, return; spacing >= 3 min; first >= 3 min; pulse keeps running */
    {
        user_def_t d = test_def();
        float t = 0.0f, step_s = 1.0f;
        int fade_starts = 0, saw_zero = 0, saw_hold = 0, pulse_ok = 0;
        int drone_tried = 0, drone_restored = 0, mid_checked = 0;
        uint32_t fade_at[2] = {0, 0};
        float last_gain = 1.0f, drone_peak = 0.0f;
        int bars_hold0 = -1;
        d.primary = 1;
        d.pad = 1;
        d.bass = 0;
        d.bells = 0;
        d.beat = 1;
        d.drone = 0;
        d.silences = 1;
        d.seed = 0xABCD1234u;
        CHECK(compose_apply(&d) == 0, "compose silences");
        en_set(P_EVOLVE, 0);
        run(0.2f);
        t = 0.2f;
        bad = 0;
        while (t < 760.0f && (fade_starts < 2 || !pulse_ok)) {
            float g;
            run(step_s);
            t += step_s;
            g = en_silence_gain();
            if (g < 0.999f && last_gain >= 0.999f) {
                if (fade_starts < 2)
                    fade_at[fade_starts] = (uint32_t)t;
                fade_starts++;
                CHECK(t >= 180.0f || fade_starts > 1, "first silence at %.0f s (before 3 min)", (double)t);
                if (fade_starts <= 2)
                    printf("  silence fade %d at %.0f s\n", fade_starts, (double)t);
            }
            if (g <= 0.001f) {
                saw_zero = 1;
                if (bars_hold0 < 0) {
                    bars_hold0 = (int)en_bars;
                } else if (en_bars > (uint32_t)bars_hold0) {
                    pulse_ok = 1;
                    saw_hold = 1;
                }
                if (!drone_tried) {
                    drone_tried = 1;
                    peak = 0.0f;
                    run(0.2f);        /* other layers are silent in the hold */
                    t += 0.2f;
                    CHECK(peak < 0.002f, "other layers silent in the hold (peak %f)", (double)peak);
                    en_set(P_DRONE, 40);
                    en_set(P_DRTEXT, 50);
                    run(0.4f);        /* the drone gate opens */
                    t += 0.4f;
                    peak = 0.0f;
                    run(0.3f);
                    t += 0.3f;
                    drone_peak = peak;
                    g = en_silence_gain();
                    CHECK(en_silence_drone_gain() > 0.45f && en_silence_drone_gain() < 0.55f,
                          "drone gain in the hold %.3f", (double)en_silence_drone_gain());
                    CHECK(drone_peak > 0.0005f, "drone audible in the hold (peak %f)", (double)drone_peak);
                    CHECK(en_drone_level() > 0.15f && en_drone_level() < 0.25f, "drone level halved (%f)",
                          (double)en_drone_level());
                    last_gain = g;
                    continue;
                }
            } else if (bars_hold0 >= 0 && g > 0.999f) {
                bars_hold0 = -1;
                if (drone_tried && !drone_restored) {
                    drone_restored = 1;
                    CHECK(en_silence_drone_gain() > 0.99f, "drone restored after the silence %.3f",
                          (double)en_silence_drone_gain());
                }
            }
            if (g > 0.2f && g < 0.8f && !mid_checked) {
                float want = 0.5f + 0.5f * g;
                mid_checked = 1;
                CHECK(en_silence_drone_gain() > want - 0.05f && en_silence_drone_gain() < want + 0.05f,
                      "drone gain follows the fade %.3f vs %.3f", (double)en_silence_drone_gain(), (double)want);
            }
            last_gain = g;
        }
        CHECK(fade_starts >= 1, "no silence fade started");
        CHECK(saw_zero, "silence did not reach zero (last gain %.3f)", (double)last_gain);
        CHECK(saw_hold && pulse_ok, "the grid kept running through the hold");
        CHECK(fade_starts >= 2, "no second silence within the run");
        if (fade_starts >= 2) {
            CHECK(fade_at[1] - fade_at[0] >= 179u, "silences %.0f s apart (under 3 min)",
                  (double)(int32_t)(fade_at[1] - fade_at[0]));
        }
        CHECK(en_silence_gain() >= 0.0f && en_silence_gain() <= 1.0f, "silence gain in range");
        CHECK(drone_tried && drone_restored, "drone silence behavior was exercised");
        CHECK(!bad, "NaN during silences");
    }

    /* the composer: with Silences off there is no fade; a layer off is silent */
    {
        user_def_t d = test_def();
        int p;
        d.pad = 1;
        d.bass = 0;
        d.bells = 0;
        d.drone = 0;
        d.beat = 0;
        d.silences = 0;
        d.seed = 0x5555AAAAu;
        CHECK(compose_apply(&d) == 0, "compose no silences");
        run(5.0f);
        for (p = 0; p < 200; p++) {
            run(1.0f);
            if (en_silence_gain() != 1.0f) {
                CHECK(0, "silence gained with Silences off (%.3f at ~%d s)", (double)en_silence_gain(), p + 5);
                break;
            }
        }
        /* Bells off: P_BELLS is 0 and, with the other layers muted, nothing sounds */
        d = test_def();
        d.pad = 1;
        d.bass = 0;
        d.bells = 0;
        d.beat = 0;
        d.drone = 0;
        d.seed = 0x6666BBBBu;
        CHECK(compose_apply(&d) == 0, "compose bells off");
        CHECK(comp_slot.par[P_BELLS] == 0, "composer bells off -> P_BELLS 0");
        en_set(P_PAD, 0);
        en_set(P_BASS, 0);
        en_set(P_PULSE, 0);
        en_set(P_DRONE, 0);
        en_set(P_EVENT, 0);
        run(15.0f);
        peak = 0.0f;
        run(10.0f);
        CHECK(peak < 0.001f, "bells off is silent (peak %f)", (double)peak);
        en_init();
        en_play(1);
    }

    printf(fails ? "amb: %d FAILED\n" : "amb: ok\n", fails);
    return fails != 0;
}
