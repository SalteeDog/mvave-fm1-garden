/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* AMB-1 in fm1-base's host simulator (host/plat_host.c, which includes app.c and so this): AMB-1's checks for
 * "expect", its command, a reboot and the screen reader's dump.
 *
 * AMB-1's checks: playing frozen view piece pool dirty sixteenths ext pad_level bass_level chordroot chordN loopnotes
 * parN battery drone drtext drmove drtone drsound dronebank birdvoices birdcalls bellvoice bellstrike bellair bellbody (fm1-base's own:
 * store_writes clocks_out midi_out peak_db_max peak_db_min). Its commands: storev3 N..storev13 N (the project as
 * older formats wrote it, the playing piece's Pad at N); battery N (the battery read as N, plat.h's plat_battery:
 * -1..4; "battery off" the simulator's own, full). */

int app_expect(const char *what, int *got)
{
    int g;
    if (!strcmp(what, "playing"))
        g = en_playing;
    else if (!strcmp(what, "frozen"))
        g = en_frozen;
    else if (!strcmp(what, "view"))
        g = ui.view;
    else if (!strcmp(what, "piece"))
        g = proj.piece;
    else if (!strcmp(what, "format"))
        g = (int)proj.format;
    else if (!strcmp(what, "splash_hold"))        /* 1 while the boot image is still held */
        g = ui_splash_hold();
    else if (!strcmp(what, "pool"))               /* the scale, relative to the root (hex ok) */
        g = proj.pool;
    else if (!strcmp(what, "battery"))
        g = batt();
    else if (!strcmp(what, "dirty"))
        g = ui.dirty;
    else if (!strcmp(what, "sixteenths"))
        g = (int)en_bars;
    else if (!strcmp(what, "ext"))
        g = en_ext;
    else if (!strcmp(what, "pad_level"))
        g = (int)(en_pad_level * 100.0f);
    else if (!strcmp(what, "bass_level"))
        g = (int)(en_bass_level * 100.0f);
    else if (!strcmp(what, "chordroot"))
        g = en_chord_root;
    else if (!strncmp(what, "chord", 5))          /* chordN: pad voice N's note */
        g = en_chord[atoi(what + 5) & 3];
    else if (!strcmp(what, "loopnotes")) {        /* the notes in all the loops */
        int l, i;
        g = 0;
        for (l = 0; l < EN_NLOOP; l++)
            for (i = 0; i < EN_LOOP_MAX; i++)
                g += en_loop_note[l][i] >= 0;
    } else if (!strncmp(what, "par", 3))          /* parN: parameter N (amb.h P_*) */
        g = proj.par[atoi(what + 3)];
    else if (!strcmp(what, "org")) {             /* the Live page's selected organism (org_id_t) */
        g = ui.sel_org;
    } else if (!strncmp(what, "orgact", 6) || !strncmp(what, "orgprob", 7) ||
               !strncmp(what, "orgdens", 7) || !strncmp(what, "orgmot", 6)) {   /* the selected organism's control */
        org_param_t *o = gen_org_param((org_id_t)ui.sel_org);
        if (o) {
            if (!strncmp(what, "orgact", 6))
                g = o->activity;
            else if (!strncmp(what, "orgprob", 7))
                g = o->probability;
            else if (!strncmp(what, "orgdens", 7))
                g = o->density;
            else
                g = o->motion;
        } else
            g = -1;
    } else if (!strcmp(what, "orgroute"))        /* the selected organism's destinations (DEST_* bits) */
        g = (int)gen_dest_mask((org_id_t)ui.sel_org);
    else if (!strcmp(what, "orgsend"))            /* its contribution to the event layer */
        g = gen_org_param((org_id_t)ui.sel_org) ? gen_org_param((org_id_t)ui.sel_org)->event_send : -1;
    else if (!strcmp(what, "orgevo"))             /* the selected organism's Evolution */
        g = gen_org_param((org_id_t)ui.sel_org) ? gen_org_param((org_id_t)ui.sel_org)->evolution : -1;
    else if (!strcmp(what, "orgch"))              /* its USB channel (0-based) */
        g = gen_usb_channel[ui.sel_org < N_ORG ? ui.sel_org : 0];
    else if (!strcmp(what, "orgclock"))           /* its clock division (clock_div_t) */
        g = gen_org_param((org_id_t)ui.sel_org) ? gen_org_param((org_id_t)ui.sel_org)->clock_div : -1;
    else if (!strcmp(what, "orgtrans"))           /* its transport mode */
        g = gen_org_param((org_id_t)ui.sel_org) ? gen_org_param((org_id_t)ui.sel_org)->transport : -1;
    else if (!strcmp(what, "orgseed"))            /* its seed (as an int; 0 unseeded) */
        g = (int)gen_org_seed((org_id_t)ui.sel_org);
    else if (!strcmp(what, "orgseeded"))          /* 1 if the organism has a seed, 0 if unseeded */
        g = gen_org_seed((org_id_t)ui.sel_org) ? 1 : 0;
    else if (!strcmp(what, "orgspan"))            /* its stereo spread */
        g = gen_org_param((org_id_t)ui.sel_org) ? gen_org_param((org_id_t)ui.sel_org)->pan_spread : -1;
    else if (!strcmp(what, "orgwander"))           /* its stereo drift */
        g = gen_org_param((org_id_t)ui.sel_org) ? gen_org_param((org_id_t)ui.sel_org)->pan_wander : -1;
    else if (!strcmp(what, "bellvoice"))
        g = gen_org_param(ORG_BELLS) ? gen_org_param(ORG_BELLS)->bell_voice : -1;
    else if (!strcmp(what, "bellstrike"))
        g = gen_org_param(ORG_BELLS) ? gen_org_param(ORG_BELLS)->bell_strike : -1;
    else if (!strcmp(what, "bellair"))
        g = gen_org_param(ORG_BELLS) ? gen_org_param(ORG_BELLS)->bell_air : -1;
    else if (!strcmp(what, "bellbody"))
        g = gen_org_param(ORG_BELLS) ? gen_org_param(ORG_BELLS)->bell_body : -1;
    else if (!strcmp(what, "drone"))
        g = proj.par[P_DRONE];
    else if (!strcmp(what, "dronelevel"))
        g = (int)(en_drone_level() * 100.0f + 0.5f);
    else if (!strcmp(what, "drtext"))
        g = proj.par[P_DRTEXT];
    else if (!strcmp(what, "drmove"))
        g = proj.par[P_DRMOVE];
    else if (!strcmp(what, "drtone"))
        g = proj.par[P_DRTONE];
    else if (!strcmp(what, "drsound"))
        g = proj.par[P_DRSOUND];
    else if (!strcmp(what, "dronebank"))
        g = ui.drone_bank;
    else if (!strcmp(what, "birdvoices"))
        g = en_drone_bird_voices();
    else if (!strcmp(what, "birdcalls"))
        g = en_drone_bird_calls();
    else if (!strncmp(what, "ixmode", 6) || !strncmp(what, "ixstr", 5) || !strncmp(what, "ixtime", 6)) {
        int at = atoi(what + (!strncmp(what, "ixmode", 6) ? 6 : !strncmp(what, "ixstr", 5) ? 5 : 6));
        int r = at / N_ORG, c = at % N_ORG;
        gen_pair_t *p = gen_ix_at((org_id_t)r, (org_id_t)c);
        g = p ? (!strncmp(what, "ixmode", 6) ? p->mode : !strncmp(what, "ixstr", 5) ? p->strength : p->timing) : -1;
    } else
        return 0;
    *got = g;
    return 1;
}

int app_host_cmd(const char *cmd, const char *a, const char *b, const char *c, const char *d)
{
    (void)b, (void)c, (void)d;
    if (!strcmp(cmd, "battery")) {               /* battery N: plat_battery as N (-1..4), "battery off" its own */
        batt_host = (int8_t)(strcmp(a, "off") ? atoi(a) : -2);
        return 1;
    }
    if (!strcmp(cmd, "storev3")) {
        static project_v3_t o;
        int i, k;
        memset(&o, 0, sizeof o);
        o.magic = PROJ_MAGIC;
        o.format = 3u;
        for (k = 0; k < V3_NPARAMS; k++)
            o.par[k] = proj.par[k];
        o.par[P_PAD] = (int16_t)atoi(a);
        o.pool = proj.pool;
        o.leds = proj.leds;
        o.piece = proj.piece;
        for (i = 0; i < NPIECES; i++) {
            for (k = 0; k < V3_NPARAMS; k++)
                o.slot[i].par[k] = proj.slot[i].par[k];
            o.slot[i].pool = proj.slot[i].pool;
        }
        o.slot[proj.piece].par[P_PAD] = o.par[P_PAD];
        plat_store_save(OBJ_PROJ, &o, sizeof o);
        return 1;
    }
    if (!strcmp(cmd, "storev4")) {               /* the project as before the GARDEN organisms, format 4 */
        static project_v4_t o;
        int i, k;
        memset(&o, 0, sizeof o);
        o.magic = PROJ_MAGIC;
        o.format = 4u;
        for (k = 0; k < V45_NPARAMS; k++)
            o.par[k] = proj.par[k];
        o.par[P_PAD] = (int16_t)atoi(a);
        o.pool = proj.pool;
        o.leds = proj.leds;
        o.piece = proj.piece;
        for (i = 0; i < NPIECES; i++) {
            for (k = 0; k < V45_NPARAMS; k++)
                o.slot[i].par[k] = proj.slot[i].par[k];
            o.slot[i].pool = proj.slot[i].pool;
        }
        o.slot[proj.piece].par[P_PAD] = o.par[P_PAD];
        plat_store_save(OBJ_PROJ, &o, sizeof o);
        return 1;
    }
    if (!strcmp(cmd, "storev5")) {               /* the project before the pieces were whole gardens, format 5 */
        static project_v5_t o;
        int i, k;
        memset(&o, 0, sizeof o);
        o.magic = PROJ_MAGIC;
        o.format = 5u;
        for (k = 0; k < V45_NPARAMS; k++)
            o.par[k] = proj.par[k];
        o.par[P_PAD] = (int16_t)atoi(a);
        o.pool = proj.pool;
        o.leds = proj.leds;
        o.piece = proj.piece;
        for (i = 0; i < NPIECES; i++) {
            for (k = 0; k < V45_NPARAMS; k++)
                o.slot[i].par[k] = proj.slot[i].par[k];
            o.slot[i].pool = proj.slot[i].pool;
        }
        o.slot[proj.piece].par[P_PAD] = o.par[P_PAD];
        for (i = 0; i < N_ORG; i++) {            /* the garden it was playing, in the old shape */
            org_param_t *g = gen_org_param((org_id_t)i);
            o.org[i].activity = g->activity;
            o.org[i].probability = g->probability;
            o.org[i].density = g->density;
            o.org[i].evolution = g->evolution;
            o.org[i].motion = g->motion;
            o.org[i].dest = (uint8_t)(((g->dest & (DEST_LEGACY | DEST_EVENT)) ? 1u : 0u) |
                                      ((g->dest & DEST_USB) ? 2u : 0u));
            o.org_seed[i] = gen_org_seed((org_id_t)i);
        }
        plat_store_save(OBJ_PROJ, &o, sizeof o);
        return 1;
    }
    if (!strcmp(cmd, "storev6")) {               /* the project before the event engine, format 6 */
        static project_v6_t o;
        int i, k;
        memset(&o, 0, sizeof o);
        o.magic = PROJ_MAGIC;
        o.format = 6u;
        for (k = 0; k < V45_NPARAMS; k++)
            o.par[k] = proj.par[k];
        o.par[P_PAD] = (int16_t)atoi(a);
        o.pool = proj.pool;
        o.leds = proj.leds;
        o.piece = proj.piece;
        for (i = 0; i < NPIECES; i++) {
            int j;
            for (k = 0; k < V45_NPARAMS; k++)
                o.slot[i].par[k] = proj.slot[i].par[k];
            o.slot[i].pool = proj.slot[i].pool;
            for (j = 0; j < N_ORG; j++) {
                org_param_t *g = &proj.slot[i].org[j];
                o.slot[i].org[j].activity = g->activity;
                o.slot[i].org[j].probability = g->probability;
                o.slot[i].org[j].density = g->density;
                o.slot[i].org[j].evolution = g->evolution;
                o.slot[i].org[j].motion = g->motion;
                o.slot[i].org[j].dest = (uint8_t)(((g->dest & (DEST_LEGACY | DEST_EVENT)) ? 1u : 0u) |
                                                  ((g->dest & DEST_USB) ? 2u : 0u));
                o.slot[i].org_seed[j] = proj.slot[i].org_seed[j];
            }
        }
        o.slot[proj.piece].par[P_PAD] = o.par[P_PAD];
        plat_store_save(OBJ_PROJ, &o, sizeof o);
        return 1;
    }
    if (!strcmp(cmd, "storev7")) {               /* the project before stereo spread/drift, format 7 */
        static project_v7_t o;
        int i, j, k;
        memset(&o, 0, sizeof o);
        o.magic = PROJ_MAGIC;
        o.format = 7u;
        for (k = 0; k < V7_NPARAMS; k++)
            o.par[k] = proj.par[k];
        o.par[P_PAD] = (int16_t)atoi(a);
        o.pool = proj.pool;
        o.leds = proj.leds;
        o.piece = proj.piece;
        for (i = 0; i < NPIECES; i++) {
            for (k = 0; k < V7_NPARAMS; k++)
                o.slot[i].par[k] = proj.slot[i].par[k];
            o.slot[i].pool = proj.slot[i].pool;
            for (j = 0; j < N_ORG; j++) {
                org_param_t *g = &proj.slot[i].org[j];
                o.slot[i].org[j].activity = g->activity;
                o.slot[i].org[j].probability = g->probability;
                o.slot[i].org[j].density = g->density;
                o.slot[i].org[j].evolution = g->evolution;
                o.slot[i].org[j].motion = g->motion;
                o.slot[i].org[j].dest = g->dest;
                o.slot[i].org[j].usb_ch = g->usb_ch;
                o.slot[i].org[j].clock_div = g->clock_div;
                o.slot[i].org[j].transport = g->transport;
                o.slot[i].org_seed[j] = proj.slot[i].org_seed[j];
            }
            memcpy(o.slot[i].ix, proj.slot[i].ix, sizeof o.slot[i].ix);
        }
        o.slot[proj.piece].par[P_PAD] = o.par[P_PAD];
        plat_store_save(OBJ_PROJ, &o, sizeof o);
        return 1;
    }
    if (!strcmp(cmd, "storev8")) {               /* the project before bell voices and the drone, format 8 */
        static project_v8_t o;
        int i, j, k;
        memset(&o, 0, sizeof o);
        o.magic = PROJ_MAGIC;
        o.format = 8u;
        for (k = 0; k < V8_NPARAMS; k++)
            o.par[k] = proj.par[k];
        o.par[P_PAD] = (int16_t)atoi(a);
        o.pool = proj.pool;
        o.leds = proj.leds;
        o.piece = proj.piece;
        for (i = 0; i < NPIECES; i++) {
            for (k = 0; k < V8_NPARAMS; k++)
                o.slot[i].par[k] = proj.slot[i].par[k];
            o.slot[i].pool = proj.slot[i].pool;
            for (j = 0; j < N_ORG; j++) {
                org_param_t *g = &proj.slot[i].org[j];
                o.slot[i].org[j].activity = g->activity;
                o.slot[i].org[j].probability = g->probability;
                o.slot[i].org[j].density = g->density;
                o.slot[i].org[j].evolution = g->evolution;
                o.slot[i].org[j].motion = g->motion;
                o.slot[i].org[j].dest = g->dest;
                o.slot[i].org[j].usb_ch = g->usb_ch;
                o.slot[i].org[j].clock_div = g->clock_div;
                o.slot[i].org[j].transport = g->transport;
                o.slot[i].org[j].pan_spread = g->pan_spread;
                o.slot[i].org[j].pan_wander = g->pan_wander;
                o.slot[i].org_seed[j] = proj.slot[i].org_seed[j];
            }
            memcpy(o.slot[i].ix, proj.slot[i].ix, sizeof o.slot[i].ix);
        }
        o.slot[proj.piece].par[P_PAD] = o.par[P_PAD];
        plat_store_save(OBJ_PROJ, &o, sizeof o);
        return 1;
    }
    if (!strcmp(cmd, "storev9")) {               /* the project before the drone's noise texture, format 9 */
        static project_v9_t o;
        int i, k;
        memset(&o, 0, sizeof o);
        o.magic = PROJ_MAGIC;
        o.format = 9u;
        for (k = 0; k < V9_NPARAMS; k++)
            o.par[k] = proj.par[k];
        o.par[P_PAD] = (int16_t)atoi(a);
        o.pool = proj.pool;
        o.leds = proj.leds;
        o.piece = proj.piece;
        for (i = 0; i < NPIECES; i++) {
            for (k = 0; k < V9_NPARAMS; k++)
                o.slot[i].par[k] = proj.slot[i].par[k];
            o.slot[i].pool = proj.slot[i].pool;
            { int j; for (j = 0; j < N_ORG; j++) memcpy(&o.slot[i].org[j], &proj.slot[i].org[j], sizeof o.slot[i].org[j]); }
            memcpy(o.slot[i].org_seed, proj.slot[i].org_seed, sizeof o.slot[i].org_seed);
            memcpy(o.slot[i].ix, proj.slot[i].ix, sizeof o.slot[i].ix);
        }
        o.slot[proj.piece].par[P_PAD] = o.par[P_PAD];
        plat_store_save(OBJ_PROJ, &o, sizeof o);
        return 1;
    }
    if (!strcmp(cmd, "storev10")) {              /* the project before Event Tones, format 10 */
        static project_v10_t o;
        int i, k;
        memset(&o, 0, sizeof o);
        o.magic = PROJ_MAGIC;
        o.format = 10u;
        for (k = 0; k < V10_NPARAMS; k++)
            o.par[k] = proj.par[k];
        o.par[P_PAD] = (int16_t)atoi(a);
        o.pool = proj.pool;
        o.leds = proj.leds;
        o.piece = proj.piece;
        for (i = 0; i < NPIECES; i++) {
            for (k = 0; k < V10_NPARAMS; k++)
                o.slot[i].par[k] = proj.slot[i].par[k];
            o.slot[i].pool = proj.slot[i].pool;
            { int j; for (j = 0; j < N_ORG; j++) memcpy(&o.slot[i].org[j], &proj.slot[i].org[j], sizeof o.slot[i].org[j]); }
            memcpy(o.slot[i].org_seed, proj.slot[i].org_seed, sizeof o.slot[i].org_seed);
            memcpy(o.slot[i].ix, proj.slot[i].ix, sizeof o.slot[i].ix);
        }
        o.slot[proj.piece].par[P_PAD] = o.par[P_PAD];
        plat_store_save(OBJ_PROJ, &o, sizeof o);
        return 1;
    }
    if (!strcmp(cmd, "storev11")) {              /* the project before Event Send, format 11 */
        static project_v11_t o;
        int i, k;
        memset(&o, 0, sizeof o);
        o.magic = PROJ_MAGIC;
        o.format = 11u;
        for (k = 0; k < V11_NPARAMS; k++)
            o.par[k] = proj.par[k];
        o.par[P_PAD] = (int16_t)atoi(a);
        o.pool = proj.pool;
        o.leds = proj.leds;
        o.piece = proj.piece;
        for (i = 0; i < NPIECES; i++) {
            for (k = 0; k < V11_NPARAMS; k++)
                o.slot[i].par[k] = proj.slot[i].par[k];
            o.slot[i].pool = proj.slot[i].pool;
            { int j; for (j = 0; j < N_ORG; j++) memcpy(&o.slot[i].org[j], &proj.slot[i].org[j], sizeof o.slot[i].org[j]); }
            memcpy(o.slot[i].org_seed, proj.slot[i].org_seed, sizeof o.slot[i].org_seed);
            memcpy(o.slot[i].ix, proj.slot[i].ix, sizeof o.slot[i].ix);
        }
        o.slot[proj.piece].par[P_PAD] = o.par[P_PAD];
        plat_store_save(OBJ_PROJ, &o, sizeof o);
        return 1;
    }
    if (!strcmp(cmd, "storev12")) {              /* the project before the sonic-variety params, format 12 */
        static project_v12_t o;
        int i, k;
        memset(&o, 0, sizeof o);
        o.magic = PROJ_MAGIC;
        o.format = 12u;
        for (k = 0; k < V12_NPARAMS; k++)
            o.par[k] = proj.par[k];
        o.par[P_PAD] = (int16_t)atoi(a);
        o.pool = proj.pool;
        o.leds = proj.leds;
        o.piece = proj.piece;
        for (i = 0; i < NPIECES; i++) {
            for (k = 0; k < V12_NPARAMS; k++)
                o.slot[i].par[k] = proj.slot[i].par[k];
            o.slot[i].pool = proj.slot[i].pool;
            { int j; for (j = 0; j < N_ORG; j++) memcpy(&o.slot[i].org[j], &proj.slot[i].org[j], sizeof o.slot[i].org[j]); }
            memcpy(o.slot[i].org_seed, proj.slot[i].org_seed, sizeof o.slot[i].org_seed);
            memcpy(o.slot[i].ix, proj.slot[i].ix, sizeof o.slot[i].ix);
        }
        o.slot[proj.piece].par[P_PAD] = o.par[P_PAD];
        plat_store_save(OBJ_PROJ, &o, sizeof o);
        return 1;
    }
    if (!strcmp(cmd, "storev13")) {              /* the project before the composer's Silence, format 13 */
        static project_v13_t o;
        int i, k;
        memset(&o, 0, sizeof o);
        o.magic = PROJ_MAGIC;
        o.format = 13u;
        for (k = 0; k < V13_NPARAMS; k++)
            o.par[k] = proj.par[k];
        o.par[P_PAD] = (int16_t)atoi(a);
        o.pool = proj.pool;
        o.leds = proj.leds;
        o.piece = proj.piece;
        for (i = 0; i < NPIECES; i++) {
            for (k = 0; k < V13_NPARAMS; k++)
                o.slot[i].par[k] = proj.slot[i].par[k];
            o.slot[i].pool = proj.slot[i].pool;
            { int j; for (j = 0; j < N_ORG; j++) memcpy(&o.slot[i].org[j], &proj.slot[i].org[j], sizeof o.slot[i].org[j]); }
            memcpy(o.slot[i].org_seed, proj.slot[i].org_seed, sizeof o.slot[i].org_seed);
            memcpy(o.slot[i].ix, proj.slot[i].ix, sizeof o.slot[i].ix);
        }
        o.slot[proj.piece].par[P_PAD] = o.par[P_PAD];
        plat_store_save(OBJ_PROJ, &o, sizeof o);
        return 1;
    }
    return 0;
}

void app_speak_dump(void) { speak_dump(); }

void app_host_reboot(void) { memset(&proj, 0, sizeof proj); }
