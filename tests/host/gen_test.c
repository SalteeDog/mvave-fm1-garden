/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* GARDEN generator/routing unit tests: organisms' parameters clamp, routing is independent of identity,
 * USB note lifecycle is owed and closed on reroute/stop, and internal delivery is dispatched by organism.
 * Platform- and DSP-free: route.c and org.c are tested directly. */
#include <stdio.h>
#include <string.h>
#include "org.h"
#include "route.h"

static int fails;
static int internal_on, internal_off;   /* counts the engine's delivery hooks */
static int usb_on, usb_off;
static uint8_t last_org, last_ch, last_pitch, last_vel;

/* the delivery hooks the engine would bind */
static void internal_hook(uint8_t org, uint8_t pitch, uint8_t vel)
{
    last_org = org;
    last_pitch = pitch;
    last_vel = vel;
    if (vel)
        internal_on++;
    else
        internal_off++;
}
static void internal_off_hook(uint8_t org, uint8_t pitch, uint8_t vel)
{
    (void)org;
    (void)pitch;
    (void)vel;
}
static void usb_hook(uint8_t org, uint8_t ch, uint8_t pitch, uint8_t vel)
{
    last_org = org;
    last_ch = ch;
    last_pitch = pitch;
    last_vel = vel;
    if (vel)
        usb_on++;
    else
        usb_off++;
}

#define CHECK(c, ...)                                                                                              \
    do {                                                                                                           \
        if (!(c)) {                                                                                                \
            printf("FAIL %s:%d: ", __FILE__, __LINE__);                                                            \
            printf(__VA_ARGS__);                                                                                   \
            printf("\n");                                                                                          \
            fails++;                                                                                               \
        }                                                                                                          \
    } while (0)

static void reset(void)
{
    internal_on = internal_off = usb_on = usb_off = 0;
    last_org = last_ch = last_pitch = last_vel = 0xff;
    gen_route_init();   /* clear held USB notes between blocks */
}

int main(void)
{
    org_param_t p;
    int i;

    /* the engine binds the hooks */
    gen_internal_note = internal_hook;
    gen_internal_note_off = internal_off_hook;
    gen_usb_deliver = usb_hook;
    gen_org_defaults();

    /* defaults: every organism active, both destinations */
    for (i = 0; i < N_ORG; i++) {
        org_param_t *q = gen_org_param((org_id_t)i);
        CHECK(q && q->activity == 100, "org %d activity default", i);
        CHECK(q && q->dest == ((i == ORG_PAD || i == ORG_BELLS) ? (DEST_LEGACY | DEST_EVENT | DEST_USB)
                                                                  : (DEST_LEGACY | DEST_USB)),
              "org %d dest default (%d)", i, q ? q->dest : -1);
    }

    /* names */
    CHECK(!strcmp(gen_org_name(ORG_PAD), "Pad"), "pad name");
    CHECK(!strcmp(gen_org_name(ORG_BELLS), "Bells"), "bells name");
    CHECK(!strcmp(gen_org_name(ORG_BASS), "Bass"), "bass name");
    CHECK(!strcmp(gen_org_name(ORG_PULSE), "Pulse"), "pulse name");

    /* clamping */
    memset(&p, 0, sizeof p);
    p.activity = 200;
    p.probability = 255;
    p.density = 255;
    p.evolution = 255;
    p.motion = 255;
    p.dest = DEST_USB;
    p.usb_ch = 200;
    p.clock_div = 99;
    p.transport = 99;
    p.pan_spread = 200;
    p.pan_wander = 200;
    p.bell_voice = 99;
    p.bell_strike = 200;
    p.bell_air = 200;
    p.bell_body = 200;
    p.event_send = 200;
    gen_org_set(ORG_PAD, &p);
    CHECK(gen_org_param(ORG_PAD)->activity == 100, "activity clamped high");
    CHECK(gen_org_param(ORG_PAD)->probability == 100, "probability clamped high");
    CHECK(gen_org_param(ORG_PAD)->dest == DEST_USB, "dest set to USB-only");
    CHECK(gen_org_param(ORG_PAD)->usb_ch == 15, "usb channel clamped (%d)", gen_org_param(ORG_PAD)->usb_ch);
    CHECK(gen_org_param(ORG_PAD)->clock_div == N_CLK - 1, "clock clamped (%d)", gen_org_param(ORG_PAD)->clock_div);
    CHECK(gen_org_param(ORG_PAD)->transport == N_TRANSPORT - 1, "transport clamped (%d)",
          gen_org_param(ORG_PAD)->transport);
    CHECK(gen_org_param(ORG_PAD)->pan_spread == 100 && gen_org_param(ORG_PAD)->pan_wander == 100,
          "pan controls clamped (%d/%d)", gen_org_param(ORG_PAD)->pan_spread, gen_org_param(ORG_PAD)->pan_wander);
    CHECK(gen_org_param(ORG_PAD)->bell_voice == N_BELLVOICE - 1 &&
          gen_org_param(ORG_PAD)->bell_strike == 100 && gen_org_param(ORG_PAD)->bell_air == 100 &&
          gen_org_param(ORG_PAD)->bell_body == 100, "bell character clamped");
    CHECK(gen_org_param(ORG_PAD)->event_send == 100, "event send clamped");
    CHECK(!strcmp(gen_bell_voice_name(BELL_VIBES), "Vibes") && !strcmp(gen_bell_voice_name(0), "Bell"),
          "bell voice names");

    /* routing to both: one note on reaches internal and USB on the organism's channel */
    reset();
    gen_org_set(ORG_PAD, &(org_param_t){100, 50, 50, 50, 50, DEST_INTERNAL | DEST_USB, 0, CLK_1X, TR_FOLLOW, 60, 45, BELL_FM, 50, 0, 50, 100});
    gen_route_note(ORG_PAD, 60, 100);
    CHECK(internal_on == 1 && usb_on == 1, "note-on to both destinations (i=%d u=%d)", internal_on, usb_on);
    CHECK(last_ch == 0, "pad channel 0 (MIDI 1)");

    /* a duplicate note-on is not re-sent on USB, but internal still sees it (its own lifecycle) */
    reset();
    gen_route_note(ORG_PAD, 60, 100);
    gen_route_note(ORG_PAD, 60, 100);
    CHECK(usb_on == 1, "duplicate USB note-on suppressed (%d)", usb_on);
    CHECK(internal_on == 2, "internal sees both (%d)", internal_on);

    /* note-off closes the owed USB note and reaches internal */
    reset();
    gen_route_note(ORG_PAD, 60, 100);
    gen_route_note(ORG_PAD, 60, 0);
    CHECK(usb_off == 1, "USB note-off delivered (%d)", usb_off);
    CHECK(internal_off == 1, "internal note-off delivered (%d)", internal_off);

    /* re-routing away from USB closes what it owed */
    reset();
    gen_route_note(ORG_BELLS, 72, 100);
    gen_route_note(ORG_BELLS, 74, 100);
    CHECK(usb_on == 2, "two bell notes on (%d)", usb_on);
    gen_set_dest(ORG_BELLS, DEST_INTERNAL);
    CHECK(usb_off == 2, "reroute closed both USB notes (%d)", usb_off);

    /* channels are per-organism, not per-note */
    reset();
    gen_set_dest(ORG_BASS, DEST_INTERNAL | DEST_USB);
    gen_route_note(ORG_BASS, 48, 80);
    CHECK(last_ch == 2, "bass channel 2 (MIDI 3)");
    reset();
    gen_set_dest(ORG_PULSE, DEST_INTERNAL | DEST_USB);
    gen_route_note(ORG_PULSE, 38, 100);
    CHECK(last_ch == 9, "pulse channel 9 (MIDI 10)");

    /* an organism routed USB-only produces no internal event */
    reset();
    gen_set_dest(ORG_BELLS, DEST_USB);
    gen_route_note(ORG_BELLS, 64, 100);
    CHECK(internal_on == 0 && usb_on == 1, "USB-only: no internal note (i=%d)", internal_on);

    /* MIDI disabled: no USB notes at all */
    reset();
    gen_set_dest(ORG_BELLS, DEST_INTERNAL | DEST_USB);
    gen_midi_enabled = 0;
    gen_route_note(ORG_BELLS, 64, 100);
    CHECK(usb_on == 0, "MIDI disabled: no USB out");
    CHECK(internal_on == 1, "internal still runs");
    gen_midi_enabled = 1;

    /* global all-off closes every organism's USB notes */
    reset();
    gen_set_dest(ORG_PAD, DEST_INTERNAL | DEST_USB);
    gen_set_dest(ORG_BELLS, DEST_INTERNAL | DEST_USB);
    gen_route_note(ORG_PAD, 60, 100);
    gen_route_note(ORG_BELLS, 72, 100);
    gen_usb_all_off();
    CHECK(usb_off == 2, "all-off closes both (%d)", usb_off);

    /* the event bus: bounded, FIFO, and each organism's last eight sounded events */
    reset();
    gen_event_init();
    for (i = 0; i < GEN_EVQ; i++)
        CHECK(gen_event_post(GEN_EV_NOTE, ORG_PAD, (uint8_t)i, 100, 0, DEST_EVENT) == 1, "post %d", i);
    CHECK(gen_event_count() == GEN_EVQ, "the bus holds 64 (%d)", gen_event_count());
    CHECK(gen_event_post(GEN_EV_NOTE, ORG_PAD, 0, 100, 0, DEST_EVENT) == 0, "the bus refuses the 65th");
    {
        gen_event_t e;
        for (i = 0; i < GEN_EVQ; i++) {
            CHECK(gen_event_pop(&e) == 1, "pop %d", i);
            CHECK(e.pitch == (uint8_t)i, "FIFO order at %d", i);
        }
        CHECK(gen_event_pop(&e) == 0, "empty after the drain");
    }
    gen_event_init();
    for (i = 0; i < 10; i++)
        gen_event_post(GEN_EV_NOTE, ORG_PAD, (uint8_t)(60 + i), 90, 0, DEST_EVENT);
    CHECK(gen_hist_last(ORG_PAD, 0) && gen_hist_last(ORG_PAD, 0)->pitch == 69, "newest history");
    CHECK(gen_hist_last(ORG_PAD, 7) && gen_hist_last(ORG_PAD, 7)->pitch == 62, "oldest of the eight");
    CHECK(!gen_hist_last(ORG_PAD, 8), "history is only eight deep");

    /* the interaction matrix: defaults keep AMB-1's four relationships, and all eight modes are reachable */
    gen_org_defaults();
    CHECK(gen_ix_weight(ORG_PAD, ORG_BASS, 1.0f) > 0.24f && gen_ix_weight(ORG_PAD, ORG_BASS, 1.0f) < 0.26f,
          "pad reinforced by bass");
    CHECK(gen_ix_weight(ORG_BELLS, ORG_PAD, 1.0f) > 0.19f && gen_ix_weight(ORG_BELLS, ORG_PAD, 1.0f) < 0.21f,
          "bells imitate the pad");
    CHECK(gen_ix_weight(ORG_BASS, ORG_BELLS, 1.0f) < -0.14f, "bass avoids the bells");
    CHECK(gen_ix_weight(ORG_PULSE, ORG_PAD, 1.0f) < -0.19f, "pulse competes with the pad");
    CHECK(gen_ix_weight(ORG_PAD, ORG_PULSE, 1.0f) == 0.0f, "an unused pair is none");
    gen_ix_at(ORG_PAD, ORG_BELLS)->mode = IX_IMITATE;
    gen_ix_at(ORG_PAD, ORG_BELLS)->strength = 100;
    CHECK(gen_ix_weight(ORG_PAD, ORG_BELLS, 0.5f) > 0.49f, "imitate at full strength");
    gen_ix_at(ORG_PAD, ORG_BELLS)->mode = IX_COMPLEMENT;
    CHECK(gen_ix_weight(ORG_PAD, ORG_BELLS, 1.0f) > 0.0f, "complement supports a little");
    gen_ix_at(ORG_PAD, ORG_BELLS)->mode = IX_SYNC;
    CHECK(gen_ix_weight(ORG_PAD, ORG_BELLS, 1.0f) == 0.0f, "sync is event-level, not a weight");
    CHECK(!strcmp(gen_ix_name(IX_RESPOND), "Respond"), "mode name");
    CHECK(!strcmp(gen_clock_name(CLK_1_8), "1/8"), "clock name");
    CHECK(!strcmp(gen_transport_name(TR_PLAYING), "Playing"), "transport name");

    /* routing: DEST_EVENT reaches the event engine, DEST_LEGACY alone does not; the channel is mutable */
    reset();
    gen_set_dest(ORG_PAD, DEST_EVENT);
    gen_route_note(ORG_PAD, 60, 100);
    CHECK(internal_on == 1 && usb_on == 0, "event-only: internal yes, USB no (i=%d u=%d)", internal_on, usb_on);
    {
        gen_event_t e;
        CHECK(gen_event_pop(&e) == 1 && e.kind == GEN_EV_NOTE && e.pitch == 60 && e.dest == DEST_EVENT,
              "the router published the event");
    }
    reset();
    gen_set_dest(ORG_PAD, DEST_LEGACY);
    gen_route_note(ORG_PAD, 60, 100);
    CHECK(internal_on == 0 && usb_on == 0, "legacy-only: no routed note (the layer plays itself)");
    gen_set_usb_ch(ORG_PAD, 5);
    CHECK(gen_usb_channel[ORG_PAD] == 5, "the USB channel changed");
    gen_set_dest(ORG_PAD, DEST_USB);
    gen_route_note(ORG_PAD, 64, 100);
    CHECK(last_ch == 5, "the note went on the new channel (%d)", last_ch);
    gen_org_defaults();
    gen_org_seed_set(ORG_PAD, 0);
    CHECK(gen_org_seed(ORG_PAD) == 0, "a seed can be cleared");
    gen_org_seed_set(ORG_PAD, 0xDEADBEEFu);
    CHECK(gen_org_seed(ORG_PAD) == 0xDEADBEEFu, "and set again");

    /* the project round-trip: store, change, load back */
    {
        org_param_t par[N_ORG];
        uint32_t seed[N_ORG];
        p = *gen_org_param(ORG_PAD);
        p.activity = 37;
        p.density = 22;
        gen_org_set(ORG_PAD, &p);
        gen_org_store(par, seed);
        p = *gen_org_param(ORG_PAD);
        p.activity = 5;
        p.density = 5;
        gen_org_set(ORG_PAD, &p);
        gen_org_load(par, seed);
        CHECK(gen_org_param(ORG_PAD)->activity == 37, "round-trip activity (%d)",
              gen_org_param(ORG_PAD)->activity);
        CHECK(gen_org_param(ORG_PAD)->density == 22, "round-trip density (%d)",
              gen_org_param(ORG_PAD)->density);
        gen_org_seed_set(ORG_PAD, 0x12345678u);
        gen_org_store(par, seed);
        gen_org_seed_set(ORG_PAD, 7u);
        gen_org_load(par, seed);
        CHECK(gen_org_seed(ORG_PAD) == 0x12345678u, "round-trip seed (%lx)",
              (unsigned long)gen_org_seed(ORG_PAD));
    }

    printf(fails ? "gen: %d FAILED\n" : "gen: ok\n", fails);
    return fails != 0;
}