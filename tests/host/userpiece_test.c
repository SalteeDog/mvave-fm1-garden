/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* User-defined piece generator: the mood table, determinism, constraints and slot_t mapping. */
#include <stdio.h>
#include <string.h>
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

void en_midi_out(uint32_t st, uint32_t d1, uint32_t d2) { (void)st; (void)d1; (void)d2; }

static user_def_t base_def(void)
{
    user_def_t d;
    memset(&d, 0, sizeof d);
    d.version = USER_VERSION;
    d.primary = 1;                 /* Calm */
    d.secondary = USER_NO_MOOD;
    d.speed = 40;
    d.root = 4;                    /* E */
    d.drone = 1;
    d.drone_dial = 4;
    d.texture = USER_TEX_WIND;
    d.pad = 1;
    d.bass = 1;
    d.bells = 1;
    d.beat = 0;
    d.silences = 0;
    d.seed = 12345u;
    return d;
}

int main(void)
{
    static const int MODE[6] = {MODE_LYDIAN, MODE_IONIAN, MODE_MIXOLYDIAN, MODE_DORIAN, MODE_AEOLIAN, MODE_PHRYGIAN};
    static const int BPM_LO[6] = {65, 50, 50, 50, 45, 40}, BPM_HI[6] = {80, 65, 65, 65, 60, 55};
    static const int BRIGHT[6] = {75, 50, 55, 45, 35, 25};
    static const int VOICE[6] = {75, 50, 50, 50, 35, 25};
    static const int BOCT[6] = {1, 0, 0, 0, 0, 0};
    static const int BASSOCT[6] = {0, 0, 0, 0, 0, -1};
    static const char *const NAMES[6] = {"Uplifted", "Calm", "Warm", "Reflective", "Melancholy", "Mysterious"};
    static const int TEX[3] = {1, 0, 2};
    char t[12];
    int m, p, i;
    slot_t s, s2;

    CHECK(P_NPARAMS == 45, "P_NPARAMS 45 (%d)", P_NPARAMS);
    CHECK(en_param_info(P_SILENCE)->lo == 0 && en_param_info(P_SILENCE)->hi == 1 &&
          en_param_info(P_SILENCE)->def == 0, "Silence param range/default");
    en_param_text(P_SILENCE, 0, t);
    CHECK(!strcmp(t, "Off"), "silence off text: %s", t);
    en_param_text(P_SILENCE, 1, t);
    CHECK(!strcmp(t, "On"), "silence on text: %s", t);
    for (m = 0; m < USER_NMOODS; m++)
        CHECK(!strcmp(user_mood_name(m), NAMES[m]), "mood name %d: %s", m, user_mood_name(m));
    CHECK(!strcmp(user_texture_name(0), "Wind") && !strcmp(user_texture_name(1), "Surf") &&
          !strcmp(user_texture_name(2), "Birds"), "texture names");

    for (m = 0; m < USER_NMOODS; m++) {
        user_def_t d = base_def();
        d.primary = (uint8_t)m;
        d.speed = 0;
        CHECK(gen_user_piece(&d, &s) == 0, "mood %d generates", m);
        CHECK(s.par[P_MODE] == MODE[m], "mood %d mode %d want %d", m, s.par[P_MODE], MODE[m]);
        CHECK(s.par[P_TEMPO] == BPM_LO[m], "mood %d tempo at 0: %d want %d", m, s.par[P_TEMPO], BPM_LO[m]);
        CHECK(s.par[P_BRIGHT] == BRIGHT[m], "mood %d bright %d", m, s.par[P_BRIGHT]);
        CHECK(s.par[P_VOICE] == VOICE[m] && s.par[P_BOCT] == BOCT[m] && s.par[P_BASSOCT] == BASSOCT[m],
              "mood %d register %d/%d/%d", m, s.par[P_VOICE], s.par[P_BOCT], s.par[P_BASSOCT]);
        CHECK(s.pool == EN_MODE_POOL[MODE[m]], "mood %d pool", m);
        d.speed = 100;
        CHECK(gen_user_piece(&d, &s) == 0, "mood %d slow/fast", m);
        CHECK(s.par[P_TEMPO] == BPM_HI[m], "mood %d tempo at 100: %d want %d", m, s.par[P_TEMPO], BPM_HI[m]);
        d.speed = 50;
        gen_user_piece(&d, &s);
        CHECK(s.par[P_TEMPO] >= BPM_LO[m] && s.par[P_TEMPO] <= BPM_HI[m], "mood %d mid tempo range", m);
    }

    /* two moods: primary's mode and register, mean brightness and BPM range */
    {
        user_def_t d = base_def();
        d.primary = 0;             /* Uplifted: 65-80, 75, high */
        d.secondary = 4;           /* Melancholy: 45-60, 35, low-mid */
        d.speed = 0;
        CHECK(gen_user_piece(&d, &s) == 0, "two moods generate");
        CHECK(s.par[P_MODE] == MODE_LYDIAN, "two moods: primary mode");
        CHECK(s.par[P_TEMPO] == 55, "two moods: mean low bpm %d", s.par[P_TEMPO]);
        CHECK(s.par[P_BRIGHT] == 55, "two moods: mean brightness %d", s.par[P_BRIGHT]);
        CHECK(s.par[P_VOICE] == VOICE[0] && s.par[P_BOCT] == BOCT[0], "two moods: primary register");
    }

    /* determinism */
    {
        user_def_t d = base_def();
        d.root = USER_ROOT_AUTO;
        d.seed = 0xCAFEBABEu;
        gen_user_piece(&d, &s);
        gen_user_piece(&d, &s2);
        CHECK(memcmp(&s, &s2, sizeof s) == 0, "same definition -> identical slot");
        d.seed = 0x12345678u;
        gen_user_piece(&d, &s2);
        CHECK(memcmp(&s, &s2, sizeof s) != 0, "a different seed changes the slot");
    }

    /* constraints */
    {
        user_def_t d = base_def();
        d.pad = d.bass = d.bells = d.drone = d.beat = 0;
        CHECK(gen_user_piece(&d, &s) != 0, "no layer on rejected");
        d = base_def();
        d.secondary = d.primary;
        CHECK(gen_user_piece(&d, &s) != 0, "secondary == primary rejected");
    }

    /* layers off -> 0; drone off -> 0 */
    {
        user_def_t d = base_def();
        d.pad = 0;
        gen_user_piece(&d, &s);
        CHECK(s.par[P_PAD] == 0, "pad off");
        d = base_def(); d.bass = 0;
        gen_user_piece(&d, &s);
        CHECK(s.par[P_BASS] == 0, "bass off");
        d = base_def(); d.bells = 0;
        gen_user_piece(&d, &s);
        CHECK(s.par[P_BELLS] == 0, "bells off");
        for (i = 0; i < N_BELLVOICE; i++) {
            d = base_def();
            d.bells = (uint8_t)(i + 1);
            CHECK(gen_user_piece(&d, &s) == 0, "bells voice %d generates", i);
            CHECK(s.par[P_BELLS] > 0, "bells voice %d on", i);
            CHECK(s.org[ORG_BELLS].bell_voice == i, "bells voice %d -> %d", i, s.org[ORG_BELLS].bell_voice);
        }
        d = base_def(); d.beat = 0;
        gen_user_piece(&d, &s);
        CHECK(s.par[P_PULSE] == 0, "beat off");
        d = base_def(); d.drone = 0;
        gen_user_piece(&d, &s);
        CHECK(s.par[P_DRONE] == 0, "drone off");
        d = base_def(); d.silences = 1;
        gen_user_piece(&d, &s);
        CHECK(s.par[P_SILENCE] == 1, "silence on");
    }

    /* speed scales density, evolve and drift */
    {
        user_def_t d = base_def();
        int d0, d1, e0, e1, r0, r1;
        d.speed = 0;
        gen_user_piece(&d, &s);
        d0 = s.par[P_DENSITY]; e0 = s.par[P_EVOLVE]; r0 = s.par[P_DRIFT];
        d.speed = 100;
        gen_user_piece(&d, &s);
        d1 = s.par[P_DENSITY]; e1 = s.par[P_EVOLVE]; r1 = s.par[P_DRIFT];
        CHECK(d1 > d0 && e1 > e0 && r1 < r0, "speed scales density/evolve/drift (%d/%d, %d/%d, %d/%d)",
              d0, d1, e0, e1, r0, r1);
    }

    /* root: fixed or deterministic auto in 0..11 */
    {
        user_def_t d = base_def();
        int seen = 0;
        d.root = 7;
        gen_user_piece(&d, &s);
        CHECK(s.par[P_ROOT] == 7, "fixed root");
        d.root = USER_ROOT_AUTO;
        for (i = 1; i < 40; i++) {
            d.seed = (uint32_t)i * 2654435761u + 7u;
            CHECK(gen_user_piece(&d, &s) == 0, "auto root generates");
            CHECK(s.par[P_ROOT] >= 0 && s.par[P_ROOT] < 12, "auto root in range (%d)", s.par[P_ROOT]);
            gen_user_piece(&d, &s2);
            CHECK(s.par[P_ROOT] == s2.par[P_ROOT], "auto root deterministic");
            seen |= 1 << s.par[P_ROOT];
        }
        CHECK(seen != 1, "auto root varies with the seed");
    }

    /* texture maps to the drone sound enum */
    for (i = 0; i < 3; i++) {
        user_def_t d = base_def();
        d.texture = (uint8_t)i;
        gen_user_piece(&d, &s);
        CHECK(s.par[P_DRSOUND] == TEX[i], "texture %d -> sound %d (want %d)", i, s.par[P_DRSOUND], TEX[i]);
    }

    /* drone dial */
    {
        user_def_t d = base_def();
        d.drone_dial = 1;
        gen_user_piece(&d, &s);
        CHECK(s.par[P_DRONE] == 10, "dial 1 -> drone 10 (%d)", s.par[P_DRONE]);
        d.drone_dial = 10;
        gen_user_piece(&d, &s);
        CHECK(s.par[P_DRONE] == 100, "dial 10 -> drone 100 (%d)", s.par[P_DRONE]);
    }

    /* organisms: nonzero distinct seeds, bell density follows speed, ix defaults */
    {
        user_def_t d = base_def();
        gen_pair_t ix[N_ORG][N_ORG];
        gen_ix_defaults_out(ix);
        gen_user_piece(&d, &s);
        for (p = 0; p < N_ORG; p++) {
            CHECK(s.org_seed[p] != 0, "org seed %d nonzero", p);
            for (i = p + 1; i < N_ORG; i++)
                CHECK(s.org_seed[p] != s.org_seed[i], "org seeds %d/%d distinct", p, i);
        }
        CHECK(memcmp(s.ix, ix, sizeof ix) == 0, "ix defaults");
        d.speed = 0;
        gen_user_piece(&d, &s);
        i = s.org[ORG_BELLS].density;
        d.speed = 100;
        gen_user_piece(&d, &s);
        CHECK(s.org[ORG_BELLS].density > i, "bell organism density follows speed");
    }

    printf(fails ? "userpiece: %d FAILED\n" : "userpiece: ok\n", fails);
    return fails != 0;
}
