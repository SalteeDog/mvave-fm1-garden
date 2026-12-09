/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* GARDEN routing: destinations and independent USB note lifecycle. See route.h.
 *
 * route.c is pure and platform-free: it decides *where* an event goes, publishes it to the event bus and
 * tracks which USB notes it owes, but delivery is a hook the engine binds (gen_usb_deliver /
 * gen_internal_note). That keeps the generator unit-testable without the DSP or the platform, exactly the
 * decoupling the feature spec asks for. Real-time safe: fixed-size state, no allocation. */
#include <stdint.h>
#include "route.h"

uint8_t gen_usb_channel[N_ORG] = {0, 1, 2, 9};   /* pad 1, bells 2, bass 3, pulse 10 (0-based 9) */

volatile uint8_t gen_midi_enabled = 1;

/* delivery hooks, bound by the engine (dsp/amb.c). Each takes (org, pitch, vel) and does the actual send. */
gen_internal_note_fn gen_internal_note;
gen_internal_note_fn gen_internal_note_off;
gen_usb_deliver_fn gen_usb_deliver;

/* routing state lives in org.c (org_param_t.dest): the single source of truth. */
dest_mask_t gen_dest_mask(org_id_t org)
{
    org_param_t *p = gen_org_param(org);
    return p ? p->dest : 0;
}

int gen_legacy_on(org_id_t org)
{
    return (gen_dest_mask(org) & DEST_LEGACY) != 0;
}

void gen_set_dest(org_id_t org, dest_mask_t dest)
{
    org_param_t *p = gen_org_param(org);
    if (!p)
        return;
    p->dest = dest & DEST_ALL;
    if (!(p->dest & DEST_USB))
        gen_usb_notes_off(org);      /* a routed-away organism closes what it owed on USB */
    if (!(p->dest & DEST_EVENT) && gen_internal_note_off)
        gen_internal_note_off((uint8_t)org, 0, 0);   /* and the event engine's voices it held */
}

void gen_set_usb_ch(org_id_t org, uint8_t ch)
{
    if (org >= N_ORG)
        return;
    ch &= 15u;
    if (ch == gen_usb_channel[org])
        return;
    gen_usb_notes_off(org);          /* close on the old channel first */
    gen_usb_channel[org] = ch;
    {
        org_param_t *p = gen_org_param(org);
        if (p)
            p->usb_ch = ch;              /* the saved garden and the live channel stay one */
    }
}

void gen_usb_channels_load(void)
{
    int o;
    for (o = 0; o < N_ORG; o++) {
        org_param_t *p = gen_org_param((org_id_t)o);
        if (p)
            gen_usb_channel[o] = p->usb_ch;
    }
}

/* the USB notes turned on per organism: a small bounded set (the four pad voices, a handful of bells, one
 * bass drone, the three drum notes and their octave doubles). 8 slots each is ample for the current engines.
 * A slot is 0xFF while free. */
#define GEN_MAX_HELD 8
static uint8_t held[N_ORG][GEN_MAX_HELD];
static uint8_t held_init;                       /* 0 until gen_route_init fills the free slots */

void gen_route_init(void)
{
    int o, i;
    for (o = 0; o < N_ORG; o++)
        for (i = 0; i < GEN_MAX_HELD; i++)
            held[o][i] = 0xff;
    held_init = 1;
    gen_event_init();
}

static int gen_has_note(org_id_t org, uint8_t pitch)
{
    int i;
    for (i = 0; i < GEN_MAX_HELD; i++)
        if (held[org][i] == pitch)
            return 1;
    return 0;
}

static void gen_forget(org_id_t org, uint8_t pitch)
{
    int i;
    for (i = 0; i < GEN_MAX_HELD; i++)
        if (held[org][i] == pitch) {
            held[org][i] = 0xff;
            return;
        }
}

void gen_usb_note(org_id_t org, uint8_t pitch, uint8_t vel)
{
    uint8_t ch;
    if (!held_init)
        gen_route_init();
    if (org >= N_ORG || !gen_midi_enabled || !(gen_dest_mask(org) & DEST_USB))
        return;
    ch = gen_usb_channel[org];
    if (vel) {
        if (gen_has_note(org, pitch))
            return;                       /* already sounding on this destination */
        if (gen_usb_deliver)
            gen_usb_deliver((uint8_t)org, ch, pitch, vel);
        {
            int i;
            for (i = 0; i < GEN_MAX_HELD; i++)
                if (held[org][i] == 0xff) {
                    held[org][i] = pitch;
                    break;
                }
        }
    } else {
        if (!gen_has_note(org, pitch))
            return;                       /* nothing to close */
        if (gen_usb_deliver)
            gen_usb_deliver((uint8_t)org, ch, pitch, 0);
        gen_forget(org, pitch);
    }
}

void gen_usb_notes_off(org_id_t org)
{
    int i;
    if (!held_init)
        gen_route_init();
    if (org >= N_ORG)
        return;
    for (i = 0; i < GEN_MAX_HELD; i++)
        if (held[org][i] != 0xff) {
            uint8_t p = held[org][i];
            if (gen_usb_deliver)
                gen_usb_deliver((uint8_t)org, gen_usb_channel[org], p, 0);
            held[org][i] = 0xff;
        }
}

void gen_usb_all_off(void)
{
    int o;
    for (o = 0; o < N_ORG; o++)
        gen_usb_notes_off((org_id_t)o);
}

void gen_route_note(org_id_t org, uint8_t pitch, uint8_t vel)
{
    dest_mask_t d = gen_dest_mask(org);
    gen_event_post(GEN_EV_NOTE, (uint8_t)org, pitch, vel, 0, d);
    if (d & DEST_EVENT && gen_internal_note)
        gen_internal_note((uint8_t)org, pitch, vel);
    if (d & DEST_USB)
        gen_usb_note(org, pitch, vel);
}

void gen_route_all_off(void)
{
    gen_usb_all_off();   /* closes every organism's USB notes */
    if (gen_internal_note_off)
        gen_internal_note_off(0xFF, 0, 0);
}
