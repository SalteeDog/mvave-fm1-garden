/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* GARDEN routing: an event's destinations, and the independent note lifecycle that keeps USB MIDI correct.
 *
 * Two jobs, kept deliberately thin:
 *
 *   1. gen_dest_mask(org) — which destinations an organism's events go to, from its routing (gen_set_dest);
 *      the engine uses this when it turns a decision into an event.
 *
 *   2. gen_route_note(...) — publish the event to the bus, and send a note to its destinations, with the USB
 *      side tracking what it has turned on per organism so a stop/freeze/reset/disconnect can close them
 *      without relying on the internal voice state.
 *
 * Channel assignment is a routing decision, not an identity: each organism's USB channel is its own and may
 * be changed (gen_set_usb_ch). The defaults match AMB-1 (pad 1, bells 2, bass 3, pulse 10).
 *
 * route.c is platform- and DSP-free: delivery is via hooks the engine binds (gen_usb_deliver,
 * gen_internal_note), so the generator and router unit-test without the DSP or the hardware. Real-time safe:
 * fixed-size, no allocation. */
#pragma once
#include <stdint.h>
#include "org.h"
#include "event.h"

/* USB MIDI channels per organism (0-based). Pad 0, bells 1, bass 2 (channels 1-3), pulse 9 (channel 10). */
extern uint8_t gen_usb_channel[N_ORG];

/* where an organism's events go (its routing; the five controls are separate, in org.h). */
dest_mask_t gen_dest_mask(org_id_t org);
int gen_legacy_on(org_id_t org);          /* its legacy layer is routed (DEST_LEGACY) */

/* clear the held-note table; idempotent (also run lazily on first note). */
void gen_route_init(void);

/* set an organism's destinations from the main loop (through the engine's command queue). */
void gen_set_dest(org_id_t org, dest_mask_t dest);
void gen_set_usb_ch(org_id_t org, uint8_t ch);   /* 0..15; closes the old channel's notes */
void gen_usb_channels_load(void);                /* sync the live channels from the saved garden */

/* route a note to an organism's destinations (legacy/event/USB). vel 0 = off. */
void gen_route_note(org_id_t org, uint8_t pitch, uint8_t vel);

/* close any USB notes still held, per organism or all; and/or the internal engines. */
void gen_usb_note(org_id_t org, uint8_t pitch, uint8_t vel);
void gen_usb_notes_off(org_id_t org);
void gen_usb_all_off(void);
void gen_route_all_off(void);

/* MIDI out is enabled (P_MIDI), mirrored from the engine. */
extern volatile uint8_t gen_midi_enabled;

/* delivery hooks, bound by the engine (dsp/amb.c). Signature: (org, pitch, vel). */
typedef void (*gen_internal_note_fn)(uint8_t org, uint8_t pitch, uint8_t vel);
extern gen_internal_note_fn gen_internal_note;    /* on/off to an internal engine */
extern gen_internal_note_fn gen_internal_note_off; /* close all for one org (0xFF: every org) */
/* the USB deliver hook: (org, channel, pitch, vel), channel 0..15. */
typedef void (*gen_usb_deliver_fn)(uint8_t org, uint8_t ch, uint8_t pitch, uint8_t vel);
extern gen_usb_deliver_fn gen_usb_deliver;
