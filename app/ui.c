/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* AMB-1 UI: the panel and the screen. Part of the unity build (after gfx.c and project.c); the host
 * simulator includes it too.
 *
 *   keys           the scale: each key adds or removes its note from the pool (the root stays)
 *   PLAY           the garden grows / rests        ARP   the next chord, now
 *   REC            FREEZE: the chord holds, the reverb rings on    OCT- / OCT+   the bells' octave
 *   ENV            the pad's colour: Rhodes / Voices (lit: Voices), kept with the piece
 *   SELECT pages (SEL + SELECT: a page menu)   ALGORITHM mode (route on Live)   PRESETS the piece
 *                  (organism on Live, Live 2 and Matrix; Root is on the Setup page)
 *   SEL            the Live pages from a sound page (except Drone); Live 2, Drone and Bells banks;
 *                  Matrix/Clock fields
 *   HOME SEQ FX SEL GLO   the pages: LAYERS, MOTION, SPACE, TONE, SETUP (EDIT steps through them)
 *   KNOB 1-4       the page's four values
 *   SAVE           saves (it also saves by itself a few seconds after a change, while resting);
 *                  held 1.5 s: the piece back to its recipe */
#include "fastmath.h"
#include "sky_bg.h"
#include "splash_logo.h"

/* the pages, one a layer (a button each); SELECT steps through them in this order. The garden's Live,
 * Live 2, Matrix, Clock and Drone have no button: SEL opens Live from a sound page other than Drone
 * (on Drone it switches the banks), and PRESETS or SELECT-held picks the organism Live, Live 2 and Matrix edit. */
enum { V_GARDEN, V_DRONE, V_PAD, V_BELLS, V_BASS, V_PULSE, V_SPACE, V_SETUP, V_LIVE, V_LIVE2, V_MATRIX, V_CLOCK, V_EVTONE,
       V_FILTER, V_CHORD, V_COMPOSE, NVIEWS };
static const char *const VIEW_NAME[NVIEWS] = {"Landscape", "Drone", "Pad", "Bells", "Bass", "Pulse", "Space",
                                               "Setup", "Layer Engine", "Layer Engine 2",
                                               "Matrix", "Clock", "Event Tones", "Filter", "Chord", "Compose"};
static const uint8_t VIEW_BTN[NVIEWS] = {B_HOME, 0xFF, B_ENV, B_ARP, B_LFO, B_SEQ, B_FX, B_GLO, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
/* the four knobs of each page: a parameter, or one of these; and what the knob is called there */
enum { K_LEDS = 100, K_CPU, K_NONE, K_ORGACT, K_ORGPROB, K_ORGDENS, K_ORGMOT,
       K_IX0, K_CLK0 = K_IX0 + 4, K_L2_0 = K_CLK0 + 4, K_BELL0 = K_L2_0 + 4, K_CFIELD = K_BELL0 + 4, K_COMP = K_BELL0 + 5 };
static const uint8_t VIEW_KNOB[NVIEWS][4] = {
    {P_TEMPO, P_EVOLVE, P_MOTION, P_DRIFT},
    {P_DRONE, P_DRTEXT, P_DRMOVE, P_DRTONE},
    {P_PAD, P_SWELL, P_BRIGHT, P_PADTONE},
    {K_BELL0, K_BELL0 + 1, K_BELL0 + 2, K_BELL0 + 3},
    {P_BASS, P_BASSOCT, P_GLIDE, P_FIFTH},
    {P_PULSE, P_HITS, P_SWING, P_HATS},
    {P_ECHO, P_ETIME, P_REVERB, P_SIZE},
    {P_ROOT, P_TUNE, P_MIDI, K_LEDS},
    {K_ORGACT, K_ORGPROB, K_ORGDENS, K_ORGMOT},
    {K_L2_0, K_L2_0 + 1, K_L2_0 + 2, K_L2_0 + 3},
    {K_IX0, K_IX0 + 1, K_IX0 + 2, K_IX0 + 3},
    {K_CLK0, K_CLK0 + 1, K_CLK0 + 2, K_CLK0 + 3},
    {P_EVENT, P_EVTTIM, P_EVTSHP, P_EVTTONE},
    {P_VCUT, P_VRES, P_VLFO, P_VDEPTH},
    {P_HARM, P_VOICE, K_NONE, K_NONE},
    {K_CFIELD, K_COMP, K_NONE, K_NONE},
};
static const char *const KNOB_LABEL[NVIEWS][4] = {
    {"Tempo", "Evolve", "Motion", "Drift"},
    {"Drone", "Texture", "Movement", "Tone"},
    {"Level", "Swell", "Bright", "Colour"},
    {"Level", "Density", "Tone", "Octave"},
    {"Level", "Octave", "Glide", "Fifth"},
    {"Level", "Hits", "Swing", "Hats"},
    {"Echo", "Echo time", "Reverb", "Size"},
    {"Root", "Tune", "MIDI out", "Lights"},
    {"Activity", "Probability", "Density", "Motion"},
    {"Evolution", "Event", "Route", "Seed"},
    {"Pad", "Bells", "Bass", "Pulse"},
    {"Pad", "Bells", "Bass", "Pulse"},
    {"Level", "Timbre", "Shape", "Tone"},
    {"Cutoff", "Resonance", "Sweep", "Depth"},
    {"Harmony", "Voicing", "", ""},
    {"Field", "Value", "", ""},
};
/* Live 2 has two banks: the organism's behaviour, and its place/channel/time */
static const char *const L2_ORG[4] = {"Ev Send", "Evolution", "Route", "Seed"};
static const char *const L2_SPACE[4] = {"Spread", "Wander", "USB ch", "Division"};
static const char *const BELL_SOUND[4] = {"Level", "Density", "Tone", "Octave"};
static const char *const BELL_VOICE[4] = {"Voice", "Strike", "Air", "Body"};
static const char *const DRONE_SOUND[4] = {"Sound", "Texture", "Movement", "Tone"};
static const char *knob_label(int view, int i, int bank)
{
    if (view == V_LIVE2)
        return (bank ? L2_SPACE : L2_ORG)[i];
    if (view == V_BELLS)
        return (bank ? BELL_VOICE : BELL_SOUND)[i];
    if (view == V_DRONE)
        return (bank ? DRONE_SOUND : KNOB_LABEL[V_DRONE])[i];
    if (view == V_PAD && bank) {
        static const char *const PAD_VOICE[4] = {"Width", "", "", ""};   /* the pad's voice bank */
        return PAD_VOICE[i];
    }
    return KNOB_LABEL[view][i];
}

/* the screen's colours: Skyview — the dusk sky of SkyView.jpg (app/sky_bg.h) behind a flock in warm,
 * pale ink. The background is the photograph, composed and darkened for the screen; text and the
 * layer marks are cream and the sky's own slate blues and sunset ambers, bright enough to read over
 * it. Each layer has a dark tint for the shapes at rest. */
#define K_BG RGB(18, 24, 38)             /* deep indigo: the sky at the top, and a solid under the image */
#define K_PANEL RGB(26, 34, 52)
#define K_LINE RGB(78, 92, 118)
#define K_DIM RGB(154, 168, 190)
#define K_TEXT RGB(245, 236, 220)         /* warm cream, the flock's ink */
#define K_ACC RGB(245, 170, 110)          /* the accent: the horizon's peach */
#define K_BELL RGB(238, 180, 120)
#define K_BELL_T RGB(72, 55, 40)
#define K_PAD RGB(170, 196, 230)
#define K_PAD_T RGB(45, 58, 82)
#define K_PULSE RGB(214, 202, 180)
#define K_PULSE_T RGB(58, 54, 48)
#define K_BASS RGB(230, 140, 100)
#define K_BASS_T RGB(76, 48, 36)
#define K_FROST RGB(176, 212, 236)
#define K_FROST_T RGB(40, 58, 78)
#define K_SAGE_D RGB(122, 142, 172)       /* the quieter marks: the scale's notes at rest */
#define K_DRONE RGB(150, 190, 150)
#define K_DRONE_T RGB(40, 60, 48)

static struct {
    uint8_t view;
    uint8_t sel_org;                   /* the Live/Matrix page's organism (ORG_PAD..ORG_PULSE) */
    uint8_t ix_field;                  /* the Matrix page: mode / strength / timing */
    uint8_t clock_field;               /* the Clock page: division / transport */
    uint8_t l2_bank;                   /* Live 2: 0 organism, 1 space */
    uint8_t drone_bank;                /* Drone: 0 body, 1 sound */
    uint8_t bells_bank;                /* Bells: 0 sound, 1 voice */
    uint8_t pad_bank;                  /* Pad: 0 sound, 1 voice */
    uint8_t menu_active;               /* SEL + SELECT: choosing a page */
    uint8_t menu_view;
    uint32_t btn, keys, btn_used;
    uint32_t enc_t[NE];
    uint8_t enc_run[NE];               /* detents in the current quick run, per knob (accel) */
    uint32_t down_t[NB];               /* when each button went down */
    uint32_t turn_t;                   /* the last knob turn */
    uint8_t help;                      /* a button's card is up: the button + 1 */
    uint8_t reset_done;                /* SAVE held: the piece went back to its recipe this hold */
    uint8_t dirty;                     /* the project changed since the last save */
    uint32_t act_t, saved_t;
    char msg[2][24];
    uint32_t msg_until;
    int8_t touched;                    /* the knob turned last (0..3), shown bright for a moment */
    uint32_t touch_until;
    uint32_t frame;
    uint32_t sig[3];                   /* what each band shows: redrawn when it changes */
} ui;

/* ------------------------------------------------------------- Compose --- */
/* A user-defined piece: the wizard's fields live only until Create; the slot keeps only the generated
 * piece, not the definition. */
static void itoa_u(uint32_t v, char *b);
enum { C_PRIMARY, C_SECONDARY, C_SPEED, C_ROOT, C_DRONE, C_DIAL, C_TEXTURE,
       C_PAD, C_BASS, C_BELLS, C_BEAT, C_SILENCES, C_NFIELDS };
static user_def_t compose_def;
static uint8_t compose_field;

static void compose_reset(void)
{
    uint32_t now = plat_ms();
    compose_def.version = USER_VERSION;
    compose_def.primary = 1;                 /* Calm */
    compose_def.secondary = USER_NO_MOOD;
    compose_def.speed = 40;
    compose_def.root = USER_ROOT_AUTO;
    compose_def.drone = 1;
    compose_def.drone_dial = 4;
    compose_def.texture = USER_TEX_WIND;
    compose_def.pad = 1;
    compose_def.bass = 1;
    compose_def.bells = 1;
    compose_def.beat = 0;
    compose_def.silences = 0;
    compose_def.seed = (now * 2654435761u) ^ 0x5A17C0DEu;
    if (!compose_def.seed)
        compose_def.seed = 1;
    compose_field = 0;
}

static int compose_lo(int f)
{
    if (f == C_DIAL)
        return 1;
    return 0;
}

static int compose_hi(int f)
{
    switch (f) {
    case C_PRIMARY: return USER_NMOODS - 1;
    case C_SECONDARY: return USER_NMOODS;
    case C_SPEED: return 100;
    case C_ROOT: return 12;
    case C_BELLS: return N_BELLVOICE;
    case C_DRONE: case C_PAD: case C_BASS: case C_BEAT: case C_SILENCES: return 1;
    case C_DIAL: return 10;
    case C_TEXTURE: return USER_NTEXTURES - 1;
    default: return 0;
    }
}

static int compose_value(int f)
{
    switch (f) {
    case C_PRIMARY: return compose_def.primary;
    case C_SECONDARY: return compose_def.secondary == USER_NO_MOOD ? 0 : compose_def.secondary + 1;
    case C_SPEED: return compose_def.speed;
    case C_ROOT: return compose_def.root == USER_ROOT_AUTO ? 0 : compose_def.root + 1;
    case C_DRONE: return compose_def.drone;
    case C_DIAL: return compose_def.drone_dial;
    case C_TEXTURE: return compose_def.texture;
    case C_PAD: return compose_def.pad;
    case C_BASS: return compose_def.bass;
    case C_BELLS: return compose_def.bells;
    case C_BEAT: return compose_def.beat;
    case C_SILENCES: return compose_def.silences;
    default: return 0;
    }
}

static void compose_set(int f, int v)
{
    if (v < compose_lo(f))
        v = compose_lo(f);
    if (v > compose_hi(f))
        v = compose_hi(f);
    switch (f) {
    case C_PRIMARY: compose_def.primary = (uint8_t)v; break;
    case C_SECONDARY: compose_def.secondary = v ? (uint8_t)(v - 1) : USER_NO_MOOD; break;
    case C_SPEED: compose_def.speed = (uint8_t)v; break;
    case C_ROOT: compose_def.root = v ? (uint8_t)(v - 1) : USER_ROOT_AUTO; break;
    case C_DRONE: compose_def.drone = (uint8_t)v; break;
    case C_DIAL: compose_def.drone_dial = (uint8_t)v; break;
    case C_TEXTURE: compose_def.texture = (uint8_t)v; break;
    case C_PAD: compose_def.pad = (uint8_t)v; break;
    case C_BASS: compose_def.bass = (uint8_t)v; break;
    case C_BELLS: compose_def.bells = (uint8_t)v; break;
    case C_BEAT: compose_def.beat = (uint8_t)v; break;
    case C_SILENCES: compose_def.silences = (uint8_t)v; break;
    default: break;
    }
}

static const char *compose_label(int f)
{
    static const char *const L[C_NFIELDS] = {"Mood", "Second", "Speed", "Root", "Drone", "Drone dial",
                                             "Texture", "Pad", "Bass", "Bells", "Beat", "Silence"};
    return (f >= 0 && f < C_NFIELDS) ? L[f] : "";
}

static const char *compose_text(int f, char *b)
{
    switch (f) {
    case C_PRIMARY: {
        const char *n = user_mood_name(compose_value(f));
        while ((*b++ = *n++))
            ;
        return b;
    }
    case C_SECONDARY: {
        int v = compose_value(f);
        const char *n = v ? user_mood_name(v - 1) : "None";
        while ((*b++ = *n++))
            ;
        return b;
    }
    case C_ROOT: {
        int v = compose_value(f);
        const char *n = v ? EN_NOTE_NAME[v - 1] : "Auto";
        while ((*b++ = *n++))
            ;
        return b;
    }
    case C_TEXTURE: {
        const char *n = user_texture_name(compose_value(f));
        while ((*b++ = *n++))
            ;
        return b;
    }
    case C_BELLS: {
        int v = compose_value(f);
        const char *n = v ? gen_bell_voice_name(v - 1) : "Off";
        while ((*b++ = *n++))
            ;
        return b;
    }
    case C_DRONE: case C_PAD: case C_BASS: case C_BEAT: case C_SILENCES: {
        const char *n = compose_value(f) ? "On" : "Off";
        while ((*b++ = *n++))
            ;
        return b;
    }
    default:
        itoa_u((uint32_t)compose_value(f), b);
        return b;
    }
}

static int compose_field_count(void)
{
    return compose_def.drone ? C_NFIELDS : C_NFIELDS - 1;
}

static int compose_field_at(int idx)
{
    if (!compose_def.drone && idx >= C_DIAL)
        return idx + 1;
    return idx;
}

static int compose_field_index(int f)
{
    return (!compose_def.drone && f > C_DIAL) ? f - 1 : f;
}

static int compose_layers_ok(void)
{
    return compose_def.drone || compose_def.pad || compose_def.bass || compose_def.bells || compose_def.beat;
}

/* the screen reader (announce.c; speak() below): a message went to it this frame, so speak() leaves what it
 * changed be; and the transport as last said (PLAY says its own: the engine takes it a block later) */
static uint8_t sp_said;
static struct {
    uint8_t playing;
    uint32_t play_t;                   /* when PLAY (or the start) set it: the engine catches up within ms */
} sp_tp;
static void sp_piece(void);
static void msg_text(const char *a, const char *b, char *t)   /* the message as a reader gets it: "a b" */
{
    uint32_t i, k = 0;
    for (i = 0; i < 23u && a && a[i]; i++)
        t[k++] = a[i];
    if (b && b[0])
        t[k++] = ' ';
    for (i = 0; i < 23u && b && b[i]; i++)
        t[k++] = b[i];
    while (k && t[k - 1] == '.')               /* "UPDATE MODE IN 3..": the dots are for the eye */
        k--;
    t[k] = 0;
}
/* a message for a moment in the header; flags: how a screen reader gets it (0: the caller tells it) */
static void say_as(const char *a, const char *b, uint32_t flags)
{
    uint32_t i;
    char t[48];
    for (i = 0; i < 23u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1300u;
    if (flags && ann_on()) {
        msg_text(a, b, t);
        ann_say(t, 0, flags);
        sp_said = 1;
    }
}
static void say(const char *a, const char *b) { say_as(a, b, ANN_NOW); }
/* something did not happen: a screen reader says it whole (what follows does not cut it off) */
static void warn(const char *a, const char *b) { say_as(a, b, ANN_NOW | ANN_KEEP); }
void ui_say(const char *a, const char *b) { say(a, b); }

static void itoa_u(uint32_t v, char *b)
{
    char t[12];
    int n = 0;
    do {
        t[n++] = (char)('0' + v % 10u);
        v /= 10u;
    } while (v);
    while (n)
        *b++ = t[--n];
    *b = 0;
}

static void mark_dirty(void) { ui.dirty = 1; }
int ui_dirty(void) { return ui.dirty != 0; }

static int pool_count(uint32_t p)
{
    int n = 0, i;
    for (i = 0; i < 12; i++)
        n += (int)(p >> i & 1u);
    return n;
}
static uint32_t pool_abs(void)                 /* the pool as absolute pitch classes */
{
    uint32_t p = proj.pool, r = (uint32_t)proj.par[P_ROOT];
    return ((p << r) | (p >> (12u - r))) & 0xFFFu;
}
static const char *mode_name(void)
{
    return proj.pool == EN_MODE_POOL[proj.par[P_MODE]] ? EN_MODE_NAME[proj.par[P_MODE]] : "Custom";
}

/* ------------------------------------------------------------ values --- */
static int org_sel(void) { return ui.sel_org < N_ORG ? ui.sel_org : ORG_PAD; }
static int org_page(void) { return ui.view == V_LIVE || ui.view == V_LIVE2 || ui.view == V_MATRIX; }
static int page_bank(int view) { return view == V_PAD ? ui.pad_bank : view == V_BELLS ? ui.bells_bank : view == V_DRONE ? ui.drone_bank : ui.l2_bank; }
static int view_knob(int view, int i)
{
    if (view == V_DRONE && ui.drone_bank && i == 0)
        return P_DRSOUND;
    if (view == V_PAD && ui.pad_bank && i == 0)
        return P_PWIDTH;
    return VIEW_KNOB[view][i];
}

static int ix_field(void) { return ui.ix_field % 3; }
static const char *ix_field_name(void)
{
    static const char *const N[3] = {"Mode", "Strength", "Timing"};
    return N[ix_field()];
}
static void hex4(uint32_t v, char *b)
{
    static const char *const H = "0123456789ABCDEF";
    b[0] = H[v >> 12 & 15u];
    b[1] = H[v >> 8 & 15u];
    b[2] = H[v >> 4 & 15u];
    b[3] = H[v & 15u];
    b[4] = 0;
}
/* the Route knob's order: a musical path through the eight masks, so a turn from "everything" never lands
 * on "off" by accident. L -> L+E -> all -> L+U -> E -> E+U -> U -> off -> L. */
static const dest_mask_t ROUTE_ORDER[8] = {
    DEST_LEGACY, DEST_LEGACY | DEST_EVENT, DEST_ALL, DEST_LEGACY | DEST_USB,
    DEST_EVENT, DEST_EVENT | DEST_USB, DEST_USB, 0
};
static int route_index(dest_mask_t d)
{
    int i;
    for (i = 0; i < 8; i++)
        if (ROUTE_ORDER[i] == d)
            return i;
    return 0;
}
static uint32_t seed_slot(int org, int v)
{
    uint32_t r = 0x9E3779B9u * ((uint32_t)org + 1u) + 2654435761u * (uint32_t)v;
    uint32_t base = r - r % 100u, add = (uint32_t)(v - 1);
    if (base > 0xFFFFFFFFu - add)
        base -= 100u;
    r = base + add;                              /* r % 100 == v - 1: the knob reads back its slot */
    return r ? r : 100u;
}
static const char *route_text(void)
{
    switch (gen_dest_mask((org_id_t)org_sel())) {
    case DEST_ALL: return "L+E+U";
    case DEST_LEGACY | DEST_EVENT: return "L+E";
    case DEST_LEGACY | DEST_USB: return "L+U";
    case DEST_EVENT | DEST_USB: return "E+U";
    case DEST_LEGACY: return "L";
    case DEST_EVENT: return "E";
    case DEST_USB: return "U";
    default: return "OFF";
    }
}
static const char *ix_abbr(int m)
{
    static const char *const A[N_IX] = {"-", "I", "C", "A", "R", "X", "S", "Q"};
    return ((unsigned)m < N_IX) ? A[m] : "-";
}

static int knob_get(int k)
{
    org_param_t *o;
    if (k < P_NPARAMS)
        return proj.par[k];
    if (k == K_LEDS)
        return proj.leds;
    if (k == K_CPU)
        return (int)plat_cpu_pct();
    if (k >= K_CLK0 && k < K_CLK0 + 4) {
        o = gen_org_param((org_id_t)(k - K_CLK0));
        return !o ? 0 : ui.clock_field ? o->transport : o->clock_div;
    }
    if (k >= K_IX0 && k < K_CLK0) {
        gen_pair_t *p = gen_ix_at((org_id_t)org_sel(), (org_id_t)(k - K_IX0));
        if (!p)
            return 0;
        return ix_field() == 0 ? p->mode : ix_field() == 1 ? p->strength : p->timing;
    }
    if (k >= K_L2_0 && k < K_L2_0 + 4) {
        int i = k - K_L2_0;
        uint32_t sd;
        o = gen_org_param((org_id_t)org_sel());
        if (!o)
            return 0;
        if (!ui.l2_bank)
            return i == 0 ? o->event_send : i == 1 ? o->evolution : i == 2 ? route_index(o->dest) :
                   (sd = gen_org_seed((org_id_t)org_sel())) ? 1 + (int)(sd % 100u) : 0;
        return i == 0 ? o->pan_spread : i == 1 ? o->pan_wander : i == 2 ? o->usb_ch : o->clock_div;
    }
    if (k >= K_BELL0 && k < K_BELL0 + 4) {
        int i = k - K_BELL0, p;
        org_param_t *b = gen_org_param(ORG_BELLS);
        if (!b)
            return 0;
        if (ui.bells_bank)
            return i == 0 ? b->bell_voice : i == 1 ? b->bell_strike : i == 2 ? b->bell_air : b->bell_body;
        p = i == 0 ? P_BELLS : i == 1 ? P_DENSITY : i == 2 ? P_BTONE : P_BOCT;
        return proj.par[p];
    }
    if (k == K_CFIELD)
        return compose_field_index(compose_field);
    if (k == K_COMP)
        return compose_value(compose_field);
    o = gen_org_param((org_id_t)org_sel());
    if (!o)
        return 0;
    if (k == K_ORGACT) return o->activity;
    if (k == K_ORGPROB) return o->probability;
    if (k == K_ORGDENS) return o->density;
    if (k == K_ORGMOT) return o->motion;
    return 0;
}
static void knob_range(int k, int *lo, int *hi)
{
    if (k < P_NPARAMS) {
        *lo = en_param_info(k)->lo;
        *hi = en_param_info(k)->hi;
    } else if (k >= K_CLK0 && k < K_CLK0 + 4) {
        *lo = 0;
        *hi = ui.clock_field ? N_TRANSPORT - 1 : N_CLK - 1;
    } else if (k >= K_IX0 && k < K_CLK0) {
        *lo = 0;
        *hi = ix_field() == 0 ? N_IX - 1 : ix_field() == 1 ? 100 : N_CLK - 1;
    } else if (k >= K_L2_0 && k < K_L2_0 + 4) {
        int i = k - K_L2_0;
        *lo = 0;
        if (!ui.l2_bank)
            *hi = i == 2 ? DEST_ALL : 100;
        else
            *hi = i == 2 ? 15 : i == 3 ? N_CLK - 1 : 100;
    } else if (k >= K_BELL0 && k < K_BELL0 + 4) {
        int i = k - K_BELL0, p;
        *lo = 0;
        if (ui.bells_bank)
            *hi = i == 0 ? N_BELLVOICE - 1 : 100;
        else {
            p = i == 0 ? P_BELLS : i == 1 ? P_DENSITY : i == 2 ? P_BTONE : P_BOCT;
            *lo = en_param_info(p)->lo;
            *hi = en_param_info(p)->hi;
        }
    } else if (k == K_CFIELD) {
        *lo = 0;
        *hi = compose_field_count() - 1;
    } else if (k == K_COMP) {
        *lo = compose_lo(compose_field);
        *hi = compose_hi(compose_field);
    } else {
        *lo = 0;
        *hi = k == K_LEDS ? 2 : 100;
    }
}
static const char *knob_name(int k)
{
    if (k < P_NPARAMS)
        return en_param_info(k)->name;
    if (k == K_LEDS)
        return "Lights";
    if (k == K_CPU)
        return "CPU";
    if (k == K_ORGACT)
        return "Activity";
    if (k == K_ORGPROB)
        return "Probability";
    if (k == K_ORGDENS)
        return "Density";
    if (k == K_ORGMOT)
        return "Motion";
    if (k >= K_L2_0 && k < K_L2_0 + 4)
        return knob_label(V_LIVE2, k - K_L2_0, ui.l2_bank);
    if (k >= K_BELL0 && k < K_BELL0 + 4)
        return knob_label(V_BELLS, k - K_BELL0, ui.bells_bank);
    if (k == K_CFIELD)
        return "Field";
    if (k == K_COMP)
        return compose_label(compose_field);
    if (k >= K_IX0 && k < K_CLK0)
        return gen_org_name((org_id_t)(k - K_IX0));
    if (k >= K_CLK0 && k < K_CLK0 + 4)
        return gen_org_name((org_id_t)(k - K_CLK0));
    return "";
}
static void knob_text(int k, char *b)
{
    int v = knob_get(k);
    if (k < P_NPARAMS) {
        en_param_text(k, v, b);
    } else if (k == K_LEDS) {                    /* On: the keys, and the unlit buttons glow; Keys: no glow */
        const char *n = v == 2 ? "Keys" : v ? "On" : "Off";
        while ((*b++ = *n++))
            ;
    } else if (k == K_CPU) {
        itoa_u((uint32_t)v, b);
        while (*b)
            b++;
        *b++ = '%';
        *b = 0;
    } else if (k >= K_BELL0 && k < K_BELL0 + 4) {
        int i = k - K_BELL0;
        if (!ui.bells_bank) {
            int p = i == 0 ? P_BELLS : i == 1 ? P_DENSITY : i == 2 ? P_BTONE : P_BOCT;
            en_param_text(p, v, b);
        } else if (i == 0) {
            const char *n = gen_bell_voice_name(v);
            while ((*b++ = *n++))
                ;
        } else {
            itoa_u((uint32_t)v, b);
        }
    } else if (k >= K_L2_0 && k < K_L2_0 + 4) {
        int i = k - K_L2_0;
        if (!ui.l2_bank) {
            if (i == 0 || i == 1) {
                itoa_u((uint32_t)v, b);
            } else if (i == 2) {
                const char *n = route_text();
                char *q = b;
                while ((*q++ = *n++))
                    ;
                q--;                      /* the NUL */
                *q++ = ' ';
                *q++ = 'C';
                if (gen_usb_channel[org_sel()] + 1 >= 10)
                    *q++ = (char)('0' + (gen_usb_channel[org_sel()] + 1) / 10);
                *q++ = (char)('0' + (gen_usb_channel[org_sel()] + 1) % 10);
                *q = 0;
            } else if (!v) {
                b[0] = 'O';
                b[1] = 'F';
                b[2] = 'F';
                b[3] = 0;
            } else {
                hex4(gen_org_seed((org_id_t)org_sel()), b);
            }
        } else if (i == 2) {
            itoa_u((uint32_t)gen_usb_channel[org_sel()] + 1u, b);
        } else if (i == 3) {
            const char *n = gen_clock_name(v);
            while ((*b++ = *n++))
                ;
        } else {
            itoa_u((uint32_t)v, b);
        }
    } else if (k >= K_IX0 && k < K_CLK0) {
        gen_pair_t *p = gen_ix_at((org_id_t)org_sel(), (org_id_t)(k - K_IX0));
        if (!p) {
            b[0] = 0;
        } else if (ix_field() == 0) {
            const char *n = gen_ix_name(p->mode);
            while ((*b++ = *n++))
                ;
        } else if (ix_field() == 1) {
            itoa_u((uint32_t)p->strength, b);
        } else {
            const char *n = gen_clock_name(p->timing);
            while ((*b++ = *n++))
                ;
        }
    } else if (k >= K_CLK0 && k < K_CLK0 + 4) {
        org_param_t *o = gen_org_param((org_id_t)(k - K_CLK0));
        const char *n = o ? (ui.clock_field ? gen_transport_name(o->transport) : gen_clock_name(o->clock_div)) : "";
        while ((*b++ = *n++))
            ;
    } else if (k == K_CFIELD) {
        const char *n = compose_label(compose_field);
        while ((*b++ = *n++))
            ;
    } else if (k == K_COMP) {
        compose_text(compose_field, b);
    } else {
        itoa_u((uint32_t)v, b);
    }
}

static void knob_set(int k, int v)
{
    int lo, hi;
    org_param_t *o;
    if (k == K_CPU || k == K_NONE)
        return;
    knob_range(k, &lo, &hi);
    v = v < lo ? lo : v > hi ? hi : v;
    if (v == knob_get(k))
        return;
    if (k == K_CFIELD) {                         /* K1 picks the field; not a project change yet */
        compose_field = (uint8_t)compose_field_at(v);
        return;
    }
    if (k == K_COMP) {                           /* K2 sets the field's value */
        compose_set(compose_field, v);
        return;
    }
    if (k < P_NPARAMS) {
        proj.par[k] = (int16_t)v;
        en_set(k, v);
    } else if (k >= K_BELL0 && k < K_BELL0 + 4) {
        int i = k - K_BELL0;
        if (!ui.bells_bank) {
            int p = i == 0 ? P_BELLS : i == 1 ? P_DENSITY : i == 2 ? P_BTONE : P_BOCT;
            proj.par[p] = (int16_t)v;
            en_set(p, v);
        } else {
            org_param_t c = *gen_org_param(ORG_BELLS);
            if (i == 0)
                c.bell_voice = (uint8_t)v;
            else if (i == 1)
                c.bell_strike = (uint8_t)v;
            else if (i == 2)
                c.bell_air = (uint8_t)v;
            else
                c.bell_body = (uint8_t)v;
            gen_org_set(ORG_BELLS, &c);
        }
    } else if (k >= K_L2_0 && k < K_L2_0 + 4) {
        int i = k - K_L2_0;
        org_param_t c = *gen_org_param((org_id_t)org_sel());
        if (!ui.l2_bank) {
            if (i == 0) {
                c.event_send = (uint8_t)v;
                gen_org_set((org_id_t)org_sel(), &c);
            } else if (i == 1) {
                c.evolution = (uint8_t)v;
                gen_org_set((org_id_t)org_sel(), &c);
            } else if (i == 2) {
                gen_set_dest((org_id_t)org_sel(), ROUTE_ORDER[v & 7]);
            } else if (!v) {
                gen_org_seed_set((org_id_t)org_sel(), 0);
            } else {
                gen_org_seed_set((org_id_t)org_sel(), seed_slot(org_sel(), v));
            }
        } else if (i == 0) {
            c.pan_spread = (uint8_t)v;
            gen_org_set((org_id_t)org_sel(), &c);
        } else if (i == 1) {
            c.pan_wander = (uint8_t)v;
            gen_org_set((org_id_t)org_sel(), &c);
        } else if (i == 2) {
            gen_set_usb_ch((org_id_t)org_sel(), (uint8_t)v);
        } else {
            c.clock_div = (uint8_t)v;
            gen_org_set((org_id_t)org_sel(), &c);
        }
    } else if (k == K_LEDS) {
        proj.leds = (uint8_t)v;
    } else if (k >= K_CLK0 && k < K_CLK0 + 4) {
        org_param_t c = *gen_org_param((org_id_t)(k - K_CLK0));
        if (ui.clock_field)
            c.transport = (uint8_t)v;
        else
            c.clock_div = (uint8_t)v;
        gen_org_set((org_id_t)(k - K_CLK0), &c);
    } else if (k >= K_IX0 && k < K_CLK0) {
        gen_pair_t *p = gen_ix_at((org_id_t)org_sel(), (org_id_t)(k - K_IX0));
        if (p) {
            if (ix_field() == 0)
                p->mode = (uint8_t)v;
            else if (ix_field() == 1)
                p->strength = (uint8_t)v;
            else
                p->timing = (uint8_t)v;
        }
    } else {
        o = gen_org_param((org_id_t)org_sel());
        if (o) {
            org_param_t c = *o;
            if (k == K_ORGACT)
                c.activity = (uint8_t)v;
            else if (k == K_ORGPROB)
                c.probability = (uint8_t)v;
            else if (k == K_ORGDENS)
                c.density = (uint8_t)v;
            else if (k == K_ORGMOT)
                c.motion = (uint8_t)v;
            gen_org_set((org_id_t)org_sel(), &c);
        }
    }
    mark_dirty();
}

/* knob acceleration by speed (X0X's): a few clicks are one step each however quick, so small
 * corrections stay exact; a longer quick turn speeds up to 8 a detent, so half a turn sweeps 0-100.
 * Small ranges never accelerate. */
static uint8_t accel_off;              /* the host simulator's "spin": exact steps */
static int32_t accel(int role, int32_t s, int range)
{
    uint32_t now = plat_ms(), dt = now - ui.enc_t[role], a = (uint32_t)(s < 0 ? -s : s), m;
    ui.enc_t[role] = now;
    if (!a)
        return s;
    if (a > 1)
        dt /= a;                                      /* per detent */
    ui.enc_run[role] = (uint8_t)(dt < 60u ? (ui.enc_run[role] + a > 255u ? 255u : ui.enc_run[role] + a) : a);
    if (range <= 24 || accel_off || ui.enc_run[role] < 4u)
        return s;
    m = dt < 12u ? 8u : dt < 25u ? 5u : dt < 45u ? 3u : 1u;
    if (range < 100 && m > 3u)
        m = 3u;
    return s * (int32_t)m;
}

static void turn(int role, int k, int32_t e)
{
    int lo, hi;
    if (!e || k == K_NONE || k == K_CPU)
        return;
    knob_range(k, &lo, &hi);
    knob_set(k, knob_get(k) + accel(role, e, hi - lo));
}

/* ------------------------------------------------------------- the pool --- */
static void toggle_note(int pc)                 /* a key: its note in or out of the scale */
{
    int rel = (pc - proj.par[P_ROOT] + 12) % 12;
    uint32_t p = proj.pool ^ (1u << rel);
    if (rel == 0) {
        warn("THE ROOT STAYS", "(SETUP)");
        return;
    }
    if (pool_count(p) < 3) {
        warn("3 NOTES", "AT LEAST");
        return;
    }
    proj.pool = (uint16_t)p;
    en_pool(p);
    say(p >> rel & 1u ? "ADDED" : "REMOVED", EN_NOTE_NAME[pc]);
    mark_dirty();
}

static void set_mode(int m)
{
    m = (m % EN_NMODES + EN_NMODES) % EN_NMODES;
    proj.par[P_MODE] = (int16_t)m;
    proj.pool = EN_MODE_POOL[m];
    en_set(P_MODE, m);
    en_pool(proj.pool);
    say("MODE", EN_MODE_NAME[m]);
    mark_dirty();
}

static void set_piece(int i)                    /* the piece playing kept as it is; piece i as it was left */
{
    project_piece(i);
    project_apply();
    en_seed(plat_ms());
    en_regrow();
    say_as("PIECE", piece_name(proj.piece), 0);
    sp_piece();                                  /* a screen reader: the piece with its key and tempo */
    mark_dirty();
}

static void compose_create(void)
{
    if (!compose_layers_ok()) {
        warn("NO LAYER", "AT LEAST ONE");
        return;
    }
    if (project_compose(&compose_def, proj.piece) != 0) {
        warn("COMPOSE", "NOT VALID");
        return;
    }
    mark_dirty();
    if (project_save() == 0)
        ui.dirty = 0;
    else
        warn("NOT SAVED", "FLASH ERROR");
    say_as("PIECE", piece_name(proj.piece), 0);
    sp_piece();
}

/* ------------------------------------------------------------ buttons --- */
static void set_view(int v)
{
    if (v == V_COMPOSE && ui.view != V_COMPOSE)
        compose_reset();
    ui.view = (uint8_t)v;
    ui.touched = -1;
}

/* the Live page: step the selected organism (Pad, Bells, Bass, Pulse) and say it with its state */
static void org_step(int dir)
{
    int o = (org_sel() + (dir > 0 ? 1 : N_ORG - 1)) % N_ORG;
    ui.sel_org = (uint8_t)o;
    say((char *)gen_org_name((org_id_t)o), gen_org_param((org_id_t)o)->activity ? "ACTIVE" : "DORMANT");
}

/* the routing the ALGORITHM encoder steps: everything, the legacy layer, USB, off. The Route knob on
 * Live 2 reaches every other union directly. */
static const uint8_t ROUTE_CYCLE[4] = {DEST_ALL, DEST_LEGACY, DEST_USB, 0};

static void org_route(int dir)
{
    dest_mask_t cur = gen_dest_mask((org_id_t)org_sel());
    int i = 0, k;
    for (k = 0; k < 4; k++)
        if (ROUTE_CYCLE[k] == cur)
            i = k;
    i = (i + (dir > 0 ? 1 : 3)) & 3;
    gen_set_dest((org_id_t)org_sel(), ROUTE_CYCLE[i]);
    ui.touched = -1;
    mark_dirty();
    say((char *)gen_org_name((org_id_t)org_sel()), route_text());
}

static void button(int b)
{
    int v;
    for (v = 0; v < NVIEWS; v++)                 /* a page's button: its page */
        if (VIEW_BTN[v] == b) {
            set_view(v);
            return;
        }
    switch (b) {
    case B_EDIT:
        en_next();
        say("NEXT CHORD", en_playing ? "ON THE BAR" : 0);
        break;
    case B_PLAY:
        sp_tp.playing = !en_playing;
        sp_tp.play_t = plat_ms();
        if (en_playing) {
            en_play(0);
            say("RESTING", 0);
        } else {
            en_seed(plat_ms());
            en_play(1);
            say("GROWING", 0);
        }
        break;
    case B_REC:
        say("FREEZE", en_frozen ? "OFF" : "ON");
        en_freeze(!en_frozen);                   /* the engine takes it at its next block */
        break;
    case B_OCTDN: case B_OCTUP:
        knob_set(P_BOCT, proj.par[P_BOCT] + (b == B_OCTUP ? 1 : -1));
        {
            char t[8];
            en_param_text(P_BOCT, proj.par[P_BOCT], t);
            say("BELL OCTAVE", t);
        }
        break;
    case B_SEL:
        if (ui.view == V_LIVE2) {
            ui.l2_bank ^= 1u;
            ui.touched = -1;
            say("LIVE 2", ui.l2_bank ? "SPACE" : "ORGANISM");
        } else if (ui.view == V_DRONE) {
            ui.drone_bank ^= 1u;
            ui.touched = -1;
            say("DRONE", ui.drone_bank ? "SOUND" : 0);
        } else if (ui.view == V_BELLS) {
            ui.bells_bank ^= 1u;
            ui.touched = -1;
            say("BELLS", ui.bells_bank ? "VOICE" : "SOUND");
        } else if (ui.view == V_PAD) {
            ui.pad_bank ^= 1u;
            ui.touched = -1;
            say("PAD", ui.pad_bank ? "VOICE" : "SOUND");
        } else if (ui.view == V_MATRIX) {
            ui.ix_field = (uint8_t)((ui.ix_field + 1) % 3);
            ui.touched = -1;
            say("MATRIX", ix_field_name());
        } else if (ui.view == V_CLOCK) {
            ui.clock_field ^= 1u;
            ui.touched = -1;
            say("CLOCK", ui.clock_field ? "TRANSPORT" : "DIVISION");
        } else if (ui.view == V_COMPOSE) {         /* tap SEL on the last field: Create */
            if (compose_field == C_SILENCES)
                compose_create();
            else
                say("COMPOSE", "CREATE ON SILENCE");
        } else if (ui.view != V_LIVE) {            /* SEL on the sound pages: the garden's Live pages */
            set_view(V_LIVE);
            say("LIVE", gen_org_name((org_id_t)org_sel()));
        }
        break;
    case B_SAVE:
        if (project_save() == 0) {
            ui.dirty = 0;
            say("SAVED", 0);
        } else {
            warn("NOT SAVED", "FLASH ERROR");
        }
        break;
    default: break;
    }
}

/* MIDI in (USB and the TRS jack): channel 1 notes add or remove their note from the scale; clock and
 * start / stop drive the grid */
static void midi_in(void)
{
    uint32_t pkt;
    while (plat_midi_in(&pkt, 0)) {
        uint32_t st = (pkt >> 8) & 0xFFu, n = (pkt >> 16) & 0x7Fu, v = pkt >> 24;
        if (st == 0xF8u || st == 0xFAu || st == 0xFBu || st == 0xFCu)
            en_clock(st == 0xF8u ? EN_CLK_TICK : st == 0xFAu ? EN_CLK_START : st == 0xFBu ? EN_CLK_CONTINUE : EN_CLK_STOP);
        else if (st == 0x90u && v)
            toggle_note((int)(n % 12u));
    }
}

/* HELP CARDS (X0X's): hold one button alone for HELP_HOLD and a card says what it does. A key, a
 * turn or another button puts it away; letting go after its card does nothing else. PLAY acts on
 * its press, and SEL has no job here: neither has a card. */
#define HELP_HOLD 900u
#define RESET_HOLD 1500u
static void help_tick(uint32_t btn, uint32_t keys)
{
    uint32_t now = plat_ms();
    int i;
    if (ui.help) {
        uint32_t m = 1u << (ui.help - 1);
        if (btn != m || keys || (int32_t)(ui.turn_t - ui.down_t[ui.help - 1]) > 0)
            ui.help = 0;
        return;
    }
    if (!btn || (btn & (btn - 1u)) || keys)
        return;
    for (i = 0; i < NB; i++)
        if (btn == 1u << i && i != B_PLAY && !(ui.btn_used & btn) && now - ui.down_t[i] >= HELP_HOLD &&
            (int32_t)(ui.turn_t - ui.down_t[i]) <= 0) {
            ui.help = (uint8_t)(i + 1);
            ui.btn_used |= btn;                  /* its release now does nothing */
        }
}

static void input(void)
{
    uint32_t btn = plat_buttons(), keys = plat_keys(), ch, i;
    int32_t e;
    ch = btn ^ ui.btn;
    ui.btn = btn;
    for (i = 0; i < NB; i++) {
        uint32_t m = 1u << i;
        if (!(ch & m))
            continue;
        if (btn & m) {
            ui.btn_used &= ~m;
            ui.down_t[i] = plat_ms();
            if (i == B_SAVE)
                ui.reset_done = 0;
            if (i == B_PLAY)                   /* transport on the press */
                button((int)i);
        } else if (!(ui.btn_used & m) && i != B_PLAY) {
            button((int)i);
        }
    }
    if (ui.menu_active && !(btn & (1u << B_SEL))) {   /* SEL + SELECT: open the chosen page */
        ui.menu_active = 0;
        set_view(ui.menu_view);
    }
    ch = keys ^ ui.keys;
    ui.keys = keys;
    for (i = 0; i < NKEYS; i++)
        if ((ch & keys) >> i & 1u)
            toggle_note((int)((5u + i) % 12u));  /* key 0 is F3 */
    if (btn || keys || ch)
        ui.act_t = plat_ms();
    midi_in();
    if ((e = plat_enc(EN_SELECT)) != 0) {        /* SELECT: the pages; with HOME held, the tempo (or, on
                                                   * Live, the organism) */
        if (btn >> B_HOME & 1u) {
            ui.btn_used |= 1u << B_HOME;
            if (org_page()) {
                org_step(e);
            } else {
                turn(EN_SELECT, P_TEMPO, e);
                if (ui.view == V_GARDEN) {           /* Tempo is the Landscape's first knob */
                    ui.touched = 0;
                    ui.touch_until = plat_ms() + 1200u;
                } else {
                    char t[8];
                    itoa_u((uint32_t)proj.par[P_TEMPO], t);
                    say("TEMPO", t);
                }
            }
        } else if (btn & (1u << B_SEL)) {         /* SEL + SELECT: a page menu over every page */
            if (!ui.menu_active) {
                ui.menu_active = 1;
                ui.menu_view = ui.view;
                ui.btn_used |= 1u << B_SEL;
                ui.help = 0;
            }
            ui.menu_view = (uint8_t)(((int)ui.menu_view + (e > 0 ? 1 : -1) + NVIEWS) % NVIEWS);
            say("PAGE", VIEW_NAME[ui.menu_view]);
        } else {                                  /* the pages wrap: every page is one turn from either end */
            int v = ((int)ui.view + (e > 0 ? 1 : -1) + NVIEWS) % NVIEWS;
            set_view(v);
        }
        ui.turn_t = plat_ms();
    }
    if ((e = plat_enc(EN_ALGO)) != 0) {          /* ALGORITHM: the mode; on Live, the organism's routing */
        if (ui.view == V_COMPOSE) {
            /* the composer's mood sets the mode */
        } else if (ui.view == V_LIVE)
            org_route(e);
        else
            set_mode(proj.par[P_MODE] + (e > 0 ? 1 : -1));
        ui.turn_t = plat_ms();
    }
    if ((e = plat_enc(EN_PRESET)) != 0) {        /* PRESETS: the piece; on Live, the organism */
        if (ui.view == V_COMPOSE) {
            /* the composer creates a piece rather than browsing them */
        } else if (org_page())
            org_step(e);
        else
            set_piece(proj.piece + (e > 0 ? 1 : -1));
        ui.turn_t = plat_ms();
    }
    if ((btn >> B_SAVE & 1u) && !ui.reset_done && plat_ms() - ui.down_t[B_SAVE] > RESET_HOLD) {
        ui.reset_done = 1;                     /* held: the piece back to its recipe (not saved) */
        ui.btn_used |= 1u << B_SAVE;
        ui.help = 0;
        project_piece_reset();
        project_apply();
        en_regrow();
        say("RESET", piece_name(proj.piece));
        mark_dirty();
    }
    for (i = 0; i < 4; i++)
        if ((e = plat_enc(EN_K1 + (int)i)) != 0) {
            turn(EN_K1 + (int)i, view_knob(ui.view, i), e);
            ui.touched = (int8_t)i;
            ui.touch_until = plat_ms() + 1200u;
            ui.act_t = ui.turn_t = plat_ms();
        }
    if (ui.view == V_COMPOSE && (btn >> B_SEL & 1u) && !(ui.btn_used & (1u << B_SEL)) &&
        compose_field == C_SILENCES && plat_ms() - ui.down_t[B_SEL] > 900u) {
        ui.btn_used |= 1u << B_SEL;              /* held SEL on the last field: Create */
        ui.help = 0;
        compose_create();
    }
    help_tick(btn, keys);
}

/* ------------------------------------------------------------- screen --- */
/* three bands: the header (28 px), the garden (144), the knobs (68) */
#define HDR_H 28
#define MAIN_Y 28
#define MAIN_H 144
#define KNB_Y 172
#define KNB_H 68

/* the photograph's rows for a band (app/sky_bg.h), in the panel's byte order; the flat fill is still
 * there under it so a short canvas is never left with stale pixels */
static void bg_begin(int32_t y, int32_t h)
{
    uint32_t i, n = (uint32_t)(h * SKY_BG_W);
    const uint8_t *p = SKY_BG_IDX + (uint32_t)y * SKY_BG_W;
    cv_begin(240, (uint32_t)h, K_BG);
    for (i = 0; i < n; i++)
        cv_px[i] = SKY_BG_PAL[p[i]];
}

static uint32_t hash(uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; }

/* a rectangle with rounded corners (radius r, up to 6) */
static void cv_round(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c)
{
    static const uint8_t IN[7][6] = {{0}, {1}, {1, 0}, {2, 1, 0}, {2, 1, 0, 0}, {3, 2, 1, 0, 0}, {4, 2, 1, 1, 0, 0}};
    int32_t j;
    if (r > 6)
        r = 6;
    if (r > h / 2)
        r = h / 2;
    cv_rect(x, y + r, w, h - 2 * r, c);
    for (j = 0; j < r; j++) {
        int32_t d = IN[r][j];
        cv_rect(x + d, y + j, w - 2 * d, 1, c);
        cv_rect(x + d, y + h - 1 - j, w - 2 * d, 1, c);
    }
}

/* a filled circle of radius r (0..6) centred on (cx, cy): HW[r][d] is the half width d rows from the middle */
static void cv_disc(int32_t cx, int32_t cy, int32_t r, uint16_t c)
{
    static const uint8_t HW[7][7] = {{0}, {1, 0}, {2, 1, 0}, {3, 2, 2, 0}, {4, 4, 3, 2, 0}, {5, 5, 4, 4, 3, 0},
                                     {6, 6, 5, 5, 4, 3, 0}};
    int32_t j;
    if (r <= 0) {
        cv_rect(cx, cy, 1, 1, c);
        return;
    }
    if (r > 6)
        r = 6;
    for (j = -r + 1; j < r; j++) {
        int32_t w = HW[r][j < 0 ? -j : j];
        cv_rect(cx - w, cy + j, 2 * w + 1, 1, c);
    }
}

static void text_c(int32_t cx, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    cv_text(cx - text_w(f, s) / 2, y, f, s, c);
}

/* anti-aliased drawing (X0X's): a pixel blended over the canvas, a disc, and a knob's ring */
static void px_blend(int32_t x, int32_t y, uint16_t c, uint32_t a)
{
    uint16_t *q;
    uint32_t bg;
    y += cv_oy;
    if ((uint32_t)x >= cv_w || y < cv_y0 || y >= cv_y1 || !a)
        return;
    q = &cv_px[(uint32_t)y * cv_w + (uint32_t)x];
    if (a >= 16u) {
        *q = swap16(c);
        return;
    }
    bg = swap16(*q);
    *q = swap16((uint32_t)(((((c >> 11) * a + (bg >> 11) * (16u - a)) >> 4) << 11) |
                           (((((c >> 5) & 63u) * a + ((bg >> 5) & 63u) * (16u - a)) >> 4) << 5) |
                           (((c & 31u) * a + (bg & 31u) * (16u - a)) >> 4)));
}

static void disc(float cx, float cy, float r, uint16_t c)
{
    int32_t x0 = (int32_t)fm_floorf(cx - r - 1.0f), x1 = (int32_t)(cx + r + 1.0f);
    int32_t y0 = (int32_t)fm_floorf(cy - r - 1.0f), y1 = (int32_t)(cy + r + 1.0f), x, y;
    for (y = y0; y <= y1; y++)
        for (x = x0; x <= x1; x++) {
            float dx = (float)x + 0.5f - cx, dy = (float)y + 0.5f - cy, d = fm_sqrtf(dx * dx + dy * dy);
            px_blend(x, y, c, (uint32_t)(fm_clampf(r - d + 0.5f, 0.0f, 1.0f) * 16.0f + 0.5f));
        }
}

/* a bird in flight: a shallow V of wings, a short body and a beak. s 0..2 (a mark to a lead bird),
 * flap 0 wings up or 1 wings down, dir 1 flies right and -1 left. Small enough to read on the FM-1's
 * 240 x 240 panel, and cheap: two lines and a few pixels. */
static void bird(int32_t x, int32_t y, int s, int flap, int dir, uint16_t c)
{
    int32_t w = 2 + s, lift = flap ? 1 : -1;
    cv_line(x, y, x - w, y + lift, c);
    cv_line(x, y, x + w, y + lift, c);
    if (s >= 1) {
        cv_rect(x - 1, y + 1, 3, 1, c);
        cv_rect(x + dir * 2, y + 1, 1, 1, c);
    } else {
        cv_rect(x, y + 1, 1, 1, c);
    }
    if (s >= 2) {
        cv_line(x, y + 1, x - w + 1, y + lift + 1, c);
        cv_line(x, y + 1, x + w - 1, y + lift + 1, c);
    }
}

/* atan2 in turns, 0..1 from +x going clockwise on screen (y down) */
static float turns(float y, float x)
{
    float ax = fm_fabsf(x), ay = fm_fabsf(y), a = ax < ay ? ax / (ay + 1e-9f) : ay / (ax + 1e-9f), s = a * a, r;
    r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * a + a;   /* atan on [0, 1] */
    if (ay > ax)
        r = 1.57079637f - r;
    if (x < 0.0f)
        r = FM_PI - r;
    if (y < 0.0f)
        r = FM_TWO_PI - r;
    return r * (1.0f / FM_TWO_PI);
}

/* a knob: a 270-degree track from 7:30 to 4:30, anti-aliased, round ends; the value filled from
 * the start (or from the top, for a centred value) and a round handle */
static void arc(int32_t cx, int32_t cy, int32_t r, float v, uint16_t track, uint16_t fill, uint16_t bg, int bipolar)
{
    const float th = 3.4f, a0 = 0.375f, sweep = 0.75f;
    float ro = (float)r, ri = ro - th, rm = ro - th * 0.5f, fx = (float)cx + 0.5f, fy = (float)cy + 0.5f, lo, hi;
    int32_t x, y;
    v = fm_clampf(v, 0.0f, 1.0f);
    lo = bipolar ? (v < 0.5f ? v : 0.5f) : 0.0f;
    hi = bipolar ? (v < 0.5f ? 0.5f : v) : v;
    for (y = -r - 1; y <= r + 1; y++)
        for (x = -r - 1; x <= r + 1; x++) {
            float dx = (float)x, dy = (float)y, d = fm_sqrtf(dx * dx + dy * dy), t, a;
            a = fm_clampf(ro + 0.5f - d, 0.0f, 1.0f) * fm_clampf(d - ri + 0.5f, 0.0f, 1.0f);
            if (a <= 0.0f)
                continue;
            t = turns(dy, dx) - a0;
            if (t < 0.0f)
                t += 1.0f;
            t /= sweep;
            if (t > 1.0f)
                continue;
            px_blend(cx + x, cy + y, (t >= lo && t <= hi) ? fill : track, (uint32_t)(a * 16.0f + 0.5f));
        }
    {
        float e0 = a0 * FM_TWO_PI, e1 = (a0 + sweep) * FM_TWO_PI, ev = (a0 + sweep * v) * FM_TWO_PI;
        float el = (a0 + sweep * lo) * FM_TWO_PI;
        disc(fx + fm_cosf(e0) * rm - 0.5f, fy + fm_sinf(e0) * rm - 0.5f, th * 0.5f, lo <= 0.0f && hi > 0.0f ? fill : track);
        disc(fx + fm_cosf(e1) * rm - 0.5f, fy + fm_sinf(e1) * rm - 0.5f, th * 0.5f, hi >= 1.0f ? fill : track);
        if (hi > lo)
            disc(fx + fm_cosf(el) * rm - 0.5f, fy + fm_sinf(el) * rm - 0.5f, th * 0.5f, fill);
        disc(fx + fm_cosf(ev) * rm - 0.5f, fy + fm_sinf(ev) * rm - 0.5f, th * 0.5f + 1.3f, bg);
        disc(fx + fm_cosf(ev) * rm - 0.5f, fy + fm_sinf(ev) * rm - 0.5f, th * 0.5f + 0.6f, fill);
    }
}

static void caps(char *d, const char *s, int n)  /* s in capitals, at most n - 1 characters */
{
    int i;
    for (i = 0; i < n - 1 && s[i]; i++)
        d[i] = (char)(s[i] >= 'a' && s[i] <= 'z' ? s[i] - 32 : s[i]);
    d[i] = 0;
}

static uint16_t mix(uint16_t a, uint16_t b, int t)   /* t 0..16: a -> b */
{
    int r, g, bl;
    if (t <= 0)
        return a;
    if (t >= 16)
        return b;
    r = ((a >> 11) * (16 - t) + (b >> 11) * t) / 16;
    g = (((a >> 5) & 63) * (16 - t) + ((b >> 5) & 63) * t) / 16;
    bl = ((a & 31) * (16 - t) + (b & 31) * t) / 16;
    return (uint16_t)(r << 11 | g << 5 | bl);
}
static int q16(float x) { return x <= 0.0f ? 0 : x >= 1.0f ? 16 : (int)(x * 16.0f + 0.5f); }

static void tag(int32_t *x, const char *s, uint16_t bg, uint16_t fg)
{
    int32_t w = text_w(&FONT_XS, s) + 10;
    cv_round(*x, 6, w, 16, 6, bg);
    cv_text(*x + 5, 7, &FONT_XS, s, fg);
    *x += w + 4;
}

/* the battery (plat_battery): 0 (low) .. 3 bars, 4 a USB host powers the FM-1, -1 not read yet. The
 * simulator's "battery N" (host.c) stands in for it */
#ifdef PLAT_HOST
static int8_t batt_host = -2;                  /* -2: plat_battery's */
static int batt(void) { return batt_host > -2 ? batt_host : plat_battery(); }
#else
#define batt() plat_battery()
#endif
#define K_LOW RGB(196, 84, 52)                 /* the battery at one bar or none */
#define BATT_W 20                              /* the body 18 wide and its nub */
/* lying down at the header's right, its middle on the beat light's: three bars, rust at one or none; a
 * bolt instead on USB power; nothing until it is read */
static void draw_batt(int32_t x, int b)
{
    static const int8_t BOLT[7][2] = {{10, 2}, {9, 2}, {8, 2}, {7, 5}, {9, 2}, {8, 2}, {7, 2}};
    uint16_t c = b <= 1 ? K_LOW : K_DIM;
    int i;
    cv_round(x, 9, 18, 10, 2, c);
    cv_rect(x + 1, 10, 16, 8, K_BG);
    cv_rect(x + 18, 12, 2, 4, c);
    if (b == 4) {
        for (i = 0; i < 7; i++)
            cv_rect(x + BOLT[i][0], 10 + i, BOLT[i][1], 1, K_TEXT);
        return;
    }
    for (i = 0; i < b && i < 3; i++)
        cv_rect(x + 2 + i * 5, 11, 4, 6, b <= 1 ? K_LOW : K_PAD);
}
static const char *batt_words(int b)
{
    static const char *const W[5] = {"Battery low", "Battery one third", "Battery two thirds", "Battery full",
                                     "On USB power"};
    return b >= 0 && b <= 4 ? W[b] : 0;
}

/* the header: the piece in a tag, its root and mode; on the right, the battery, the tempo with a slow
 * beat light (a play triangle while resting) and a dot while there is something unsaved. Messages take
 * its place for a moment. */
static void draw_header(void)
{
    char t[24];
    int msg = plat_ms() < ui.msg_until;
    uint32_t h = hash(hash(hash(2166136261u, proj.piece | (uint32_t)proj.par[P_ROOT] << 8 | (uint32_t)proj.pool << 12),
                           en_playing | ui.dirty << 4 | (uint32_t)msg << 5 | (uint32_t)en_ext << 6 | (uint32_t)proj.par[P_MODE] << 8),
                      (uint32_t)proj.par[P_TEMPO] | (ui.view == V_SETUP ? plat_cpu_pct() << 8 : 0u) |
                      ((uint32_t)ui.view |
                       (org_page() ? ((uint32_t)ui.sel_org << 9 |
                                      (uint32_t)gen_org_param((org_id_t)org_sel())->activity << 16 |
                                      (uint32_t)gen_dest_mask((org_id_t)org_sel()) << 21 |
                                      (uint32_t)gen_org_seed((org_id_t)org_sel()))
                                   : 0u)) |
                      (uint32_t)(batt() + 1) << 24);
    if (msg)
        h = hash(hash(h, (uint32_t)ui.msg[0][0] << 8 | ui.msg[0][1]), ui.msg_until);
    if (en_playing)
        h = hash(h, (en_bars / 4u) & 1u);
    if (h == ui.sig[0])
        return;
    ui.sig[0] = h;
    bg_begin(0, HDR_H);
    if (msg) {
        int32_t x = cv_text(10, 6, &FONT_B, ui.msg[0], K_TEXT);
        cv_text(x + 8, 6, &FONT_B, ui.msg[1], K_ACC);
    } else {
        int32_t x = 232, w;
        if (batt() >= 0) {
            x -= BATT_W;
            draw_batt(x, batt());
            x -= 6;
        }
        if (ui.dirty) {                            /* unsaved */
            cv_round(x - 5, 12, 5, 5, 2, K_DIM);
            x -= 11;
        }
        if (en_ext) {
            t[0] = 'E';
            t[1] = 'X';
            t[2] = 'T';
            t[3] = 0;
        } else {
            itoa_u((uint32_t)proj.par[P_TEMPO], t);
        }
        if (ui.view == V_SETUP) {                 /* Setup: the audio load too */
            char c[12] = "CPU ";
            itoa_u(plat_cpu_pct(), c + 4);
            x -= text_w(&FONT_XS, c);
            cv_text(x, 8, &FONT_XS, c, K_DIM);
            x -= 10;
        }
        x -= text_w(&FONT_S, t);
        cv_text(x, 6, &FONT_S, t, en_playing ? K_TEXT : K_DIM);
        x -= 16;
        if (en_playing) {                         /* a slow beat light */
            int on = ((en_bars / 4u) & 1u) == 0u;
            cv_round(x, 9, 10, 10, 5, on ? K_PAD : K_PAD_T);
        } else {
            int32_t j;                            /* resting: a play triangle */
            for (j = 0; j < 5; j++)
                cv_rect(x + 2 + j, 9 + j, 1, 11 - 2 * j, K_DIM);
        }
        if (org_page()) {                     /* the selected organism, its state and routing */
            const char *on = gen_org_name((org_id_t)org_sel());
            const char *st = gen_org_param((org_id_t)org_sel())->activity ? "active" : "dormant";
            w = text_w(&FONT_B, on) + 12;
            cv_round(4, 4, w, 20, 6, K_TEXT);
            cv_text(10, 6, &FONT_B, on, K_BG);
            cv_text(w + 4, 8, &FONT_XS, st, gen_org_param((org_id_t)org_sel())->activity ? K_ACC : K_DIM);
            w += 4 + text_w(&FONT_XS, st);
            w = cv_text(w + 4, 8, &FONT_XS, route_text(), K_DIM);
            if (ui.view == V_LIVE2 && w + 36 < x) {
                char z[8] = "S";
                if (gen_org_seed((org_id_t)org_sel())) {
                    hex4(gen_org_seed((org_id_t)org_sel()), z + 1);
                    cv_text(w + 3, 8, &FONT_XS, z, K_ACC);
                } else {
                    z[1] = '-';
                    z[2] = 0;
                    cv_text(w + 3, 8, &FONT_XS, z, K_DIM);
                }
            }
        } else {
            w = text_w(&FONT_B, piece_name(proj.piece)) + 12;   /* the piece, in a coral tag */
            cv_round(4, 4, w, 20, 6, K_TEXT);
            cv_text(10, 6, &FONT_B, piece_name(proj.piece), K_BG);
            w += 10;                         /* the root, then the mode, where they clear the right side */
            if (w + text_w(&FONT_XS, EN_NOTE_NAME[proj.par[P_ROOT]]) + 4 <= x) {
                w = cv_text(w, 8, &FONT_XS, EN_NOTE_NAME[proj.par[P_ROOT]], K_TEXT);
                if (w + 3 + text_w(&FONT_XS, mode_name()) + 4 <= x)
                    cv_text(w + 3, 8, &FONT_XS, mode_name(), K_DIM);
            }
        }
    }
    cv_blit(0, 0);
}

/* the garden: a flock around the chord, over the photograph's dusk sky. Twelve scale positions as birds
 * (C at the top, the root largest, the chord lit); the four bell loops as four loose orbits of small bird
 * marks, each with its playhead; the three pulses on the right, the five layers' levels on the left. */
#define CX 120
#define CY 78
static const int32_t LOOP_R[EN_NLOOP] = {34, 41, 48, 55};
static const int8_t LOOP_DX[EN_NLOOP] = {-1, 2, -2, 1};
static const int8_t LOOP_DY[EN_NLOOP] = {2, -2, 1, -1};

static void polar_a(int32_t cx, int32_t cy, float r, float a, int32_t *x, int32_t *y)
{
    float sx = fm_sinf(a) * r, sy = fm_cosf(a) * r;
    *x = cx + (int32_t)(sx + (sx < 0.0f ? -0.5f : 0.5f));
    *y = cy - (int32_t)(sy + (sy < 0.0f ? -0.5f : 0.5f));
}

static void polar(int32_t cx, int32_t cy, float r, int i, int n, int32_t *x, int32_t *y)
{
    polar_a(cx, cy, r, (float)i * (FM_TWO_PI / (float)n), x, y);   /* step i of n, clockwise from the top */
}

static const char *chord_now(char *nm)          /* the chord's name, as the garden shows it ("Em7") */
{
    int pcs[EN_NPAD + 1], k;
    pcs[0] = en_chord_root;
    for (k = 0; k < EN_NPAD; k++)
        pcs[k + 1] = en_chord[k] % 12;
    return en_chord_name(pcs, EN_NPAD + 1, nm);
}

static void draw_flock(float t, int regroup)
{
    uint32_t abs_pool = pool_abs(), chord = 0;
    float mot = (float)proj.par[P_MOTION] * 0.01f;
    float ev = (float)proj.par[P_EVOLVE] * 0.01f;
    float dr = (float)proj.par[P_DRIFT] * 0.01f;
    int i, l;
    for (i = 0; i < EN_NPAD; i++)
        chord |= 1u << (en_chord[i] % 12u);
    for (l = 0; l < EN_NLOOP; l++) {            /* the bell loops: four orbits of small birds */
        int len = EN_LOOP_LEN[l], s, pos = en_loop_pos[l], g = q16(en_loop_glow[l]);
        float br = 1.0f + mot * 0.8f;
        int32_t ox = CX + LOOP_DX[l] + (int32_t)(fm_sinf(t * 0.35f + (float)l) * br + 0.5f);
        int32_t oy = CY + LOOP_DY[l] + (int32_t)(fm_cosf(t * 0.31f + (float)l) * br + 0.5f);
        for (s = 0; s < len; s++) {
            int32_t x, y;
            float a = (float)s * (FM_TWO_PI / (float)len) + fm_sinf(t * 0.17f + (float)s) * (0.008f + mot * 0.02f);
            float r = (float)LOOP_R[l] + fm_sinf(t * 0.23f + (float)s * 1.7f) * (1.2f + mot * 2.2f + ev * 1.8f);
            polar_a(ox, oy, r, a, &x, &y);
            if (en_loop_note[l][s] >= 0) {
                uint16_t c = mix(K_PAD, K_TEXT, s == pos && en_playing ? 10 : 4);
                if (s == pos && en_playing)
                    c = mix(K_BELL, K_FROST, g / 2);
                bird(x, y - 1, 0, (int)(t * 0.7f + (float)s) & 1, 1, c);
            } else {
                cv_rect(x, y, 1, 1, K_SAGE_D);
            }
        }
        if (en_playing) {                        /* the playhead: a bird at the front of the loop */
            int32_t x, y;
            float a = (float)pos * (FM_TWO_PI / (float)len) + fm_sinf(t * 0.17f + (float)pos) * (0.008f + mot * 0.02f);
            float r = (float)LOOP_R[l] + fm_sinf(t * 0.23f + (float)pos * 1.7f) * (1.2f + mot * 2.2f + ev * 1.8f);
            polar_a(ox, oy, r, a, &x, &y);
            bird(x, y - 1, 1, (int)(t * 1.3f + (float)l) & 1, 1, mix(K_TEXT, K_FROST, g / 3));
        }
    }
    for (i = 0; i < 12; i++) {                  /* the scale: C at the top */
        int32_t x, y;
        int in = (int)(abs_pool >> i & 1u), ch = (int)(chord >> i & 1u);
        float a = ((float)i + fm_sinf(t * 0.21f + (float)i * 0.7f) * (0.015f + ev * 0.02f)) * (FM_TWO_PI / 12.0f);
        float r = 27.0f + (float)regroup * 0.125f + fm_sinf(t * 0.29f + (float)i) * (1.0f + mot * 2.0f) +
                  fm_cosf(t * 0.11f + (float)i * 1.9f) * dr * 2.0f;
        polar_a(CX, CY, r, a, &x, &y);
        if (i == proj.par[P_ROOT])
            bird(x, y - 2, 2, (int)(t * 0.9f + (float)i) & 1, 1, K_TEXT);   /* the root: the lead bird */
        else if (ch)
            bird(x, y - 1, 2, (int)(t * 1.1f + (float)i) & 1, 1,
                 mix(K_PAD, K_TEXT, 6 + q16(en_pad_level) * 6 / 16));
        else if (in)
            bird(x, y - 1, 1, (int)(t * 0.8f + (float)i) & 1, (i & 1) ? 1 : -1, mix(K_PAD, K_TEXT, 5));
        else
            cv_rect(x, y, 1, 1, K_SAGE_D);
    }
    {   /* the chord's name, in the middle */
        char nm[16];
        chord_now(nm);
        if (text_w(&FONT_B, nm) <= 38)
            text_c(CX, CY - 8, &FONT_B, nm, en_frozen ? K_FROST : K_TEXT);
        else
            text_c(CX, CY - 6, &FONT_XS, nm, en_frozen ? K_FROST : K_TEXT);
    }
}

static void draw_meters(void)                    /* left: the five layers as reeds with a bird at the level */
{
    static const uint16_t C[5] = {K_PAD, K_BELL, K_BASS, K_PULSE, K_DRONE};
    static const uint16_t T[5] = {K_PAD_T, K_BELL_T, K_BASS_T, K_PULSE_T, K_DRONE_T};
    float lv[5], bm = 0.0f, dm = 0.0f;
    int i;
    for (i = 0; i < EN_NLOOP; i++)
        bm = fm_maxf(bm, en_loop_glow[i]);
    for (i = 0; i < EN_NDRUM; i++)
        dm = fm_maxf(dm, en_drum_glow[i]);
    lv[0] = en_pad_level * (float)proj.par[P_PAD] * 0.01f;
    lv[1] = bm * (float)proj.par[P_BELLS] * 0.01f;
    lv[2] = en_bass_level * (float)proj.par[P_BASS] * 0.01f;
    lv[3] = dm * (float)proj.par[P_PULSE] * 0.01f;
    lv[4] = en_drone_level();
    for (i = 0; i < 5; i++) {
        int32_t x = 8 + i * 10, h = (int32_t)(fm_clampf(lv[i], 0.0f, 1.0f) * 80.0f + 0.5f);
        int32_t top = 46 + 86 - h;
        cv_rect(x, 46, 5, 86, T[i]);
        if (h > 0)
            cv_rect(x, top, 5, h, C[i]);
        bird(x + 2, top - 3, 0, 0, 1, C[i]);
    }
}

static void draw_pulse(float t)                  /* right: the three Euclidean rings */
{
    int d;
    for (d = 0; d < EN_NDRUM; d++) {
        int32_t cx = 212, cy = 52 + d * 34, s, n = EN_DRUM_N[d];
        int g = q16(en_drum_glow[d]);
        uint32_t p = en_drum_pat[d];
        for (s = 0; s < n; s++) {
            int32_t x, y;
            int cur = en_playing && s == en_drum_pos[d];
            polar(cx, cy, 13.0f, s, n, &x, &y);
            if ((p >> s & 1u) && en_pulse_rest)   /* sitting a few bars out: faded */
                bird(x, y - 1, 0, 0, 1, K_LINE);
            else if (p >> s & 1u)
                bird(x, y - 1, cur ? 1 : 0, (int)(t * 0.9f + (float)s) & 1, 1,
                     cur ? K_PULSE : mix(K_PULSE_T, K_PULSE, 10));
            else if (cur)
                cv_rect(x, y, 1, 1, K_DIM);
            else
                cv_rect(x, y, 1, 1, K_LINE);
        }
        if (g)
            cv_disc(cx, cy, 1 + g / 4, mix(K_BG, K_PULSE, g));
    }
}

/* a button's card (help_tick): its name, then what it does, in the garden's place. A line starting with a
 * space goes on from the one before (a screen reader joins them: sp_line) */
#define HELP_LINES 4
static const char *const BTN_LABEL[NB] = {"FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ",
                                          "PLAY", "REC", "OCT-", "OCT+"};
static int help_lines(int b, const char *l[HELP_LINES])
{
    int n = 0;
#define L(t) (l[n++] = (t))
    switch (b) {
    case B_HOME: L("THE LANDSCAPE"); L("TEMPO, EVOLVE, MOTION, DRIFT"); L("+ SELECT: TEMPO; SEL: LIVE"); break;
    case B_ENV: L("THE PAD"); L("LEVEL, SWELL, BRIGHT,"); L("COLOUR"); break;
    case B_ARP: L("THE BELLS"); L("LEVEL, DENSITY, TONE,"); L("OCTAVE"); break;
    case B_LFO: L("THE BASS"); L("LEVEL, OCTAVE, GLIDE, FIFTH"); break;
    case B_SEQ: L("THE PULSE"); L("LEVEL, HITS, SWING, HATS"); break;
    case B_FX: L("THE SPACE"); L("ECHO, ECHO TIME, REVERB,"); L("SIZE"); break;
    case B_GLO: L("SETUP"); L("ROOT, TUNE, MIDI OUT, LIGHTS"); break;
    case B_EDIT: L("THE NEXT CHORD,"); L("ON THE NEXT BAR"); break;
    case B_REC: L("FREEZE: THE CHORD HOLDS"); L(" AND THE REVERB RINGS ON"); L("AGAIN: THAW"); break;
    case B_OCTDN: L("THE BELLS AN OCTAVE DOWN"); L("WITH OCT+, 5 S: UPDATE MODE"); break;
    case B_OCTUP: L("THE BELLS AN OCTAVE UP"); L("WITH OCT-, 5 S: UPDATE MODE"); break;
    case B_SAVE: L("SAVES ALL EIGHT PIECES"); L("KEEP HOLDING: THE PIECE"); L(" BACK TO ITS RECIPE"); break;
    case B_SEL: L("SEL: LIVE, LIVE 2 / BELLS' BANKS"); L("DRONE: BANKS. SEL + SELECT: ANY PAGE"); L("ALGO: MODE/ROUTE. PRESETS: PIECE"); break;
    default: break;
    }
#undef L
    return n;
}

static void draw_help(void)
{
    const char *l[HELP_LINES];
    int n = help_lines(ui.help - 1, l), k;
    cv_round(16, 14, 208, 116, 6, K_PANEL);
    cv_round(16, 14, 208, 26, 6, K_TEXT);
    cv_rect(16, 34, 208, 6, K_TEXT);
    text_c(120, 18, &FONT_B, BTN_LABEL[ui.help - 1], K_BG);
    for (k = 0; k < n; k++)
        text_c(120, 56 + k * 20, &FONT_S, l[k] + (l[k][0] == ' '), K_TEXT);
}

static uint32_t flock_chord, flock_chord_t, anim_ms;
static float anim_t;
static uint32_t chord_hash(void)
{
    uint32_t h = hash(2166136261u, en_chord_root | (uint32_t)en_chord_n << 8);
    int i;
    for (i = 0; i < EN_NPAD; i++)
        h = hash(h, en_chord[i]);
    return h;
}

static void draw_matrix(void)
{
    int r, c, sel = org_sel();
    char t[12];
    bg_begin(MAIN_Y, MAIN_H);
    caps(t, gen_org_name((org_id_t)sel), sizeof t);
    cv_text(10, 6, &FONT_XS, "LISTENER", K_DIM);
    cv_text(62, 6, &FONT_XS, t, K_ACC);
    cv_text(160, 6, &FONT_XS, "EMITTERS", K_LINE);
    cv_text(10, 20, &FONT_XS, "FIELD", K_DIM);
    cv_text(50, 20, &FONT_XS, ix_field_name(), K_TEXT);
    for (r = 0; r < N_ORG; r++) {
        int32_t y = 42 + r * 23;
        if (r == sel)
            cv_round(6, y - 5, 228, 21, 5, K_PANEL);
        caps(t, gen_org_name((org_id_t)r), sizeof t);
        cv_text(10, y, &FONT_XS, t, r == sel ? K_TEXT : K_DIM);
        for (c = 0; c < N_ORG; c++) {
            const gen_pair_t *p = gen_ix_at((org_id_t)r, (org_id_t)c);
            char cell[4] = {0, 0, 0, 0};
            if (ix_field() == 0) {
                cell[0] = ix_abbr(p ? p->mode : 0)[0];
            } else if (ix_field() == 1) {
                cell[0] = p ? (char)('0' + (p->strength / 10) % 10) : '0';
                cell[1] = p ? (char)('0' + p->strength % 10) : '0';
            } else {
                const char *n = gen_clock_name(p ? p->timing : 0);
                int k = 0;
                while (n[k] && k < 3) {
                    cell[k] = n[k];
                    k++;
                }
                cell[k] = 0;
            }
            cv_text(70 + c * 40, y, &FONT_XS, cell, p && p->mode ? (r == sel ? K_ACC : K_TEXT) : K_LINE);
        }
    }
    {   /* the drone is a layer, not an event organism: show its level here, outside the 4 x 4 pairs */
        char d[12];
        int32_t y = 128;
        cv_text(10, y, &FONT_XS, "DRONE", K_DIM);
        itoa_u((uint32_t)(fm_clampf(en_drone_level(), 0.0f, 1.0f) * 100.0f + 0.5f), d);
        cv_text(70, y, &FONT_XS, d, K_DRONE);
    }
    cv_blit(0, MAIN_Y);
}

static void draw_clock(void)
{
    int o, sel = ui.touched >= 0 && ui.touched < 4 ? ui.touched : 0;
    char t[12];
    bg_begin(MAIN_Y, MAIN_H);
    cv_text(10, 6, &FONT_XS, "EVENT CLOCK", K_DIM);
    cv_text(10, 20, &FONT_XS, "DIVISION / TRANSPORT", K_DIM);
    for (o = 0; o < N_ORG; o++) {
        org_param_t *p = gen_org_param((org_id_t)o);
        int32_t y = 48 + o * 24;
        if (o == sel)
            cv_round(6, y - 5, 228, 22, 5, K_PANEL);
        caps(t, gen_org_name((org_id_t)o), sizeof t);
        cv_text(10, y, &FONT_XS, t, o == sel ? K_TEXT : K_DIM);
        cv_text(70, y, &FONT_XS, gen_clock_name(p->clock_div), ui.clock_field ? K_DIM : K_ACC);
        cv_text(130, y, &FONT_XS, gen_transport_name(p->transport), ui.clock_field ? K_ACC : K_DIM);
    }
    cv_blit(0, MAIN_Y);
}

static uint32_t compose_sig(void)
{
    uint32_t h = hash(2166136261u, 0xC0A9u ^ (uint32_t)compose_field << 8);
    int i;
    for (i = 0; i < C_NFIELDS; i++)
        h = hash(h, (uint32_t)compose_value(i));
    return h;
}

static void draw_compose(void)
{
    char t[24], u[24];
    int i;
    bg_begin(MAIN_Y, MAIN_H);
    cv_text(10, 4, &FONT_XS, "COMPOSE", K_ACC);
    itoa_u((uint32_t)(compose_field + 1u), t);
    {
        char n[16] = "FIELD ";
        int k = 6, j = 0;
        while (t[j] && k < 15)
            n[k++] = t[j++];
        n[k++] = '/';
        n[k++] = '1';
        n[k++] = '2';
        n[k] = 0;
        cv_text(232 - text_w(&FONT_XS, n), 4, &FONT_XS, n, K_DIM);
    }
    for (i = 0; i < C_NFIELDS; i++) {
        int col = i / 6, row = i % 6;
        int32_t x = 8 + col * 118, y = 22 + row * 19;
        int sel = i == compose_field;
        if (sel)
            cv_round(x - 4, y - 4, 112, 18, 4, K_PANEL);
        if (i == C_DIAL && !compose_def.drone) {
            cv_text(x, y, &FONT_XS, "Drone dial", K_LINE);
            cv_text(x + 74, y, &FONT_XS, "-", K_LINE);
            continue;
        }
        cv_text(x, y, &FONT_XS, compose_label(i), sel ? K_ACC : K_DIM);
        compose_text(i, u);
        cv_text(x + 106 - text_w(&FONT_XS, u), y, &FONT_XS, u, sel ? K_TEXT : K_DIM);
    }
    cv_blit(0, MAIN_Y);
}

static uint32_t matrix_sig(void)
{
    uint32_t h = hash(2166136261u, ui.view | (uint32_t)org_sel() << 8 | (uint32_t)ui.ix_field << 12 |
                                       (uint32_t)ui.clock_field << 14);
    int i, j;
    for (i = 0; i < N_ORG; i++)
        for (j = 0; j < N_ORG; j++) {
            const gen_pair_t *p = gen_ix_at((org_id_t)i, (org_id_t)j);
            h = hash(h, p->mode | (uint32_t)p->strength << 8 | (uint32_t)p->timing << 16);
        }
    for (i = 0; i < N_ORG; i++) {
        org_param_t *p = gen_org_param((org_id_t)i);
        h = hash(h, p->clock_div | (uint32_t)p->transport << 8);
    }
    h = hash(h, proj.par[P_DRONE] | (uint32_t)proj.par[P_DRTEXT] << 8 | (uint32_t)proj.par[P_DRMOVE] << 16 |
                (uint32_t)proj.par[P_DRTONE] << 24);
    h = hash(h, (uint32_t)(en_drone_level() * 100.0f));
    return h;
}

static void draw_main(void)
{
    uint32_t h = hash(2166136261u, pool_abs() | (uint32_t)proj.par[P_ROOT] << 12 | (uint32_t)en_frozen << 16 | proj.piece << 24 |
                                        (uint32_t)en_playing << 17 | (uint32_t)proj.par[P_MODE] << 20), i;
    uint32_t now = plat_ms(), cs = chord_hash(), dt = now - anim_ms;
    int regroup = 0;
    anim_ms = now;
    if (en_playing)                              /* the flock keeps still while the garden rests */
        anim_t += (float)dt * 0.001f * ((float)proj.par[P_TEMPO] / 72.0f);
    if (cs != flock_chord) {                     /* a new chord: the flock briefly opens out */
        flock_chord = cs;
        flock_chord_t = now;
    }
    if (now - flock_chord_t < 700u)
        regroup = (int)(((700u - (now - flock_chord_t)) * 16u) / 700u);
    if (ui.frame % 3u)                           /* the garden moves slowly: 20 frames a second is plenty */
        return;
    if (ui.help) {
        h = hash(0x48454C50u, ui.help);
        if (h != ui.sig[1]) {
            ui.sig[1] = h;
            bg_begin(MAIN_Y, MAIN_H);
            draw_help();
            cv_blit(0, MAIN_Y);
        }
        return;
    }
    if (ui.view == V_COMPOSE) {
        uint32_t ch = compose_sig();
        if (ch == ui.sig[1])
            return;
        ui.sig[1] = ch;
        draw_compose();
        return;
    }
    if (ui.view == V_MATRIX || ui.view == V_CLOCK) {
        uint32_t mh = matrix_sig();
        if (mh == ui.sig[1])
            return;
        ui.sig[1] = mh;
        if (ui.view == V_MATRIX)
            draw_matrix();
        else
            draw_clock();
        return;
    }
    for (i = 0; i < EN_NPAD; i++)
        h = hash(h, en_chord[i]);
    for (i = 0; i < EN_NLOOP; i++) {
        uint32_t s;
        h = hash(h, en_loop_pos[i] | (uint32_t)q16(en_loop_glow[i]) << 8);
        for (s = 0; s < EN_LOOP_LEN[i]; s++)
            h = hash(h, (uint32_t)(en_loop_note[i][s] >= 0));
    }
    for (i = 0; i < EN_NDRUM; i++)
        h = hash(h, en_drum_pos[i] | (uint32_t)q16(en_drum_glow[i]) << 8 | en_drum_pat[i] << 13 | (uint32_t)en_pulse_rest << 31);
    h = hash(h, (uint32_t)(en_drift * 40.0f) | (uint32_t)q16(en_pad_level) << 8 | (uint32_t)q16(en_bass_level) << 13);
    for (i = 0; i < 4; i++)
        h = hash(h, (uint32_t)proj.par[i]);
    h = hash(h, (uint32_t)proj.par[P_MOTION] | (uint32_t)proj.par[P_EVOLVE] << 8 | (uint32_t)proj.par[P_DRIFT] << 16 |
                   (uint32_t)proj.par[P_TEMPO] << 24);
    h = hash(h, (uint32_t)(anim_t * 16.0f));     /* the flock's slow drift */
    h = hash(h, (uint32_t)regroup);
    if (h == ui.sig[1])
        return;
    ui.sig[1] = h;
    bg_begin(MAIN_Y, MAIN_H);
    if (en_frozen) {                             /* the way to the next chord, top right (held: frozen) */
        cv_text(232 - text_w(&FONT_XS, "held"), 4, &FONT_XS, "held", K_FROST);
    } else {                                     /* a dotted flight path, the flock's mark on it */
        int32_t k, f = (int32_t)(en_drift * 29.0f + 0.5f);
        cv_rect(202, 10, 30, 1, K_LINE);
        for (k = 0; k < 6; k++)
            cv_rect(204 + k * 5, 8, 1, 1, K_LINE);
        bird(202 + f, 8, 0, 0, 1, K_PAD);
    }
    draw_flock(anim_t, regroup);
    draw_meters();
    draw_pulse(anim_t);
    cv_blit(0, MAIN_Y);
}

/* the knob strip (X0X's): a rule with the page's name and five page dots at its right end; under
 * it a cell a knob: its name, a ring (or pips, for a switch of a few positions), the value. The
 * knob being turned is drawn on a tint. Only redrawn when what it shows changes (the rings cost a
 * square root and an arctangent per pixel). */
static void draw_knobs(void)
{
    uint32_t h = hash(2166136261u, ui.view | (uint32_t)(uint8_t)ui.touched << 8 | (uint32_t)ui.l2_bank << 16 |
                                     (uint32_t)ui.bells_bank << 17 | (uint32_t)ui.drone_bank << 18 |
                                     (uint32_t)ui.pad_bank << 19), i;
    int now_touch = plat_ms() < ui.touch_until;
    for (i = 0; i < 4; i++) {
        int k = view_knob(ui.view, i);
        h = hash(h, (uint32_t)knob_get(k));
        if (ui.view == V_LIVE2 && !ui.l2_bank && i == 3)
            h = hash(h, gen_org_seed((org_id_t)org_sel()));
    }
    h = hash(h, (uint32_t)now_touch);
    if (h == ui.sig[2])
        return;
    ui.sig[2] = h;
    bg_begin(KNB_Y, KNB_H);
    {   /* the rule; at its right end, where you are: the page, then the dots */
        char t[40];
        int k, small;
        int32_t xd = 237 - NVIEWS * 6, xt;
        caps(t, VIEW_NAME[ui.view], sizeof t);
        small = text_w(&FONT_XS, t) > xd - 15;
        xt = xd - 5 - text_w(small ? &FONT_T : &FONT_XS, t);
        if (xt > 20)
            cv_rect(4, 5, xt - 9, 1, K_LINE);
        cv_text(xt, small ? 0 : -1, small ? &FONT_T : &FONT_XS, t, K_ACC);
        for (k = 0; k < NVIEWS; k++)
            cv_round(xd + k * 6, 3, 4, 4, 2, k == ui.view ? K_ACC : K_LINE);
    }
    for (i = 0; i < 4; i++) {
        int k = view_knob(ui.view, i), lo, hi, v, hot = now_touch && ui.touched == (int)i;
        int32_t x = (int32_t)i * 60, cx = x + 30;
        char t[16];
        uint16_t bg = hot ? K_PANEL : K_BG, fill = hot ? K_ACC : K_PAD;
        if (k == K_NONE)
            continue;
        if (i)
            cv_rect(x, 16, 1, 46, K_LINE);
        if (hot)
            cv_round(x + 3, 11, 54, 57, 6, K_PANEL);
        knob_range(k, &lo, &hi);
        v = knob_get(k);
        caps(t, knob_label(ui.view, i, page_bank(ui.view)), sizeof t);
        text_c(cx, 12, &FONT_XS, t, hot ? K_TEXT : K_DIM);
        if (k != K_CPU && hi - lo < 6) {         /* a switch: its positions as pips */
            int n = hi - lo + 1, j, pw = n > 4 ? 6 : 9, gap = 3, w0 = n * (pw + gap) - gap;
            for (j = 0; j < n; j++)
                cv_round(cx - w0 / 2 + j * (pw + gap), 33, pw, 8, 2, j == v - lo ? fill : K_LINE);
        } else if (k != K_CPU) {
            arc(cx, 37, 12, hi > lo ? (float)(v - lo) / (float)(hi - lo) : 0.0f, K_LINE, fill, bg, lo < 0);
        }
        knob_text(k, t);
        text_c(cx, 50, &FONT_B, t, hot ? K_ACC : K_TEXT);
    }
    cv_blit(0, KNB_Y);
}

static void leds(void)
{
    uint32_t b = 0, k = 0, i, ap = pool_abs();
    if (VIEW_BTN[ui.view] < NB)
        b |= 1u << VIEW_BTN[ui.view];
    if (en_playing)
        b |= 1u << B_PLAY;
    if (en_frozen)
        b |= 1u << B_REC;
    if (proj.leds)
        for (i = 0; i < NKEYS; i++)
            if (ap >> ((5u + i) % 12u) & 1u)
                k |= 1u << i;
    plat_glow(proj.leds == 1);
    plat_leds(b, k);
}

/* AUTOSAVE: a few seconds after a change, while resting and quiet, nothing touched (a flash erase
 * silences the audio for a moment: never while the garden grows; SAVE saves then) */
#define AUTOSAVE_QUIET 4000u
static void autosave(void)
{
    uint32_t now = plat_ms();
    if (!ui.dirty || en_playing || ui.btn || ui.keys || now - ui.act_t < AUTOSAVE_QUIET || en_pad_level > 0.01f)
        return;
    if (project_save() == 0) {
        ui.dirty = 0;
        ui.saved_t = now;
    }
}

/* ------------------------------------------------------ screen reader --- */
/* The screen as text for a screen reader on the computer (announce.c; fm1-reader): a page once it settles,
 * with its knobs; a knob's value as it turns; a help card as it comes up; the chord as it moves (queued: the
 * garden moves it by itself, every 20 s at the quickest); growing and resting from MIDI, and a MIDI clock
 * arriving or going; what a button did (say). WHERE (the reader asks, or it has just started listening) is
 * the whole screen in two: the page, its knobs and the header, then the garden (the chord, the scale).
 * Nothing is built while no reader listens. */
static struct {
    uint8_t view, help, ext, started;
    int16_t val[4];
    uint32_t chord;                            /* the chord's name, hashed */
} sp;
static char sp_buf[ANN_MAX + 1];
static uint32_t sp_n;
/* the chord names (en_chord_name's, after the root) in words: "m" and "M7" differ only in capitals, which
 * the words file ignores */
static const char *const CHORD_Q[][2] = {
    {"", "major"}, {"m", "minor"}, {"7", "7"}, {"M7", "major 7"}, {"m7", "minor 7"}, {"6", "6"},
    {"m6", "minor 6"}, {"add9", "add 9"}, {"madd9", "minor add 9"}, {"aug", "augmented"}, {"dim", "diminished"},
    {"dim7", "diminished 7"}, {"m7b5", "half diminished"}, {"mM7", "minor major 7"}, {"sus2", "suspended 2"},
    {"sus4", "suspended 4"}, {"7sus4", "7 suspended 4"}, {"5", "5"},
};
#define NCHORD_Q (sizeof CHORD_Q / sizeof CHORD_Q[0])

static void sp_cat(const char *s)
{
    while (*s && sp_n < ANN_MAX)
        sp_buf[sp_n++] = *s++;
    sp_buf[sp_n] = 0;
}
static void sp_int(uint32_t v)
{
    char t[12];
    itoa_u(v, t);
    sp_cat(t);
}
static int sp_same(const char *a, const char *b)
{
    while (*a && *a == *b)
        a++, b++;
    return *a == *b;
}

/* a value as it is said: Drift in minutes and seconds (the screen's "1:05", "45s"), the rest as shown */
static void sp_value(int k)
{
    char t[16];
    knob_text(k, t);
    if (k == P_DRIFT) {
        uint32_t m = 0, s = 0, i;
        for (i = 0; t[i] >= '0' && t[i] <= '9'; i++)
            s = s * 10u + (uint32_t)(t[i] - '0');
        if (t[i] == ':') {
            m = s;
            s = 0;
            for (i++; t[i] >= '0' && t[i] <= '9'; i++)
                s = s * 10u + (uint32_t)(t[i] - '0');
        }
        if (m) {
            sp_int(m);
            sp_cat(m == 1u ? " minute" : " minutes");
            if (!s)
                return;
            sp_cat(" ");
        }
        sp_int(s);
        sp_cat(s == 1u ? " second" : " seconds");
        return;
    }
    sp_cat(t);
}
static void sp_knob(int view, int i)           /* "Swell 60": the name the page gives it, then its value */
{
    sp_cat(knob_label(view, i, page_bank(view)));
    sp_cat(" ");
    sp_value(view_knob(view, i));
}

static void sp_chord_q(int root, const char *q)   /* "E minor 7" */
{
    uint32_t i;
    sp_cat(EN_NOTE_NAME[root % 12]);
    sp_cat(" ");
    for (i = 0; i < NCHORD_Q; i++)
        if (sp_same(q, CHORD_Q[i][0])) {
            sp_cat(CHORD_Q[i][1]);
            return;
        }
    sp_cat(q);
}
static void sp_chord(void)                     /* the chord in the middle of the garden */
{
    char nm[16];
    const char *q = chord_now(nm), *r = EN_NOTE_NAME[en_chord_root % 12u];
    while (*r && *q == *r)
        q++, r++;
    sp_chord_q(en_chord_root % 12u, q);
}

/* the page: its name and its knobs; all: the header too (the piece, its key, the tempo, growing or resting) */
static void sp_page(int all)
{
    int i;
    sp_n = 0;
    sp_buf[0] = 0;
    sp_cat(VIEW_NAME[ui.view]);
    sp_cat(" page");
    if (ui.view == V_COMPOSE) {
        char t[16];
        sp_cat(": ");
        sp_cat(compose_label(compose_field));
        sp_cat(" ");
        compose_text(compose_field, t);
        sp_cat(t);
        sp_cat(", field ");
        sp_int((uint32_t)compose_field + 1u);
        sp_cat(" of 12");
    } else {
        for (i = 0; i < 4; i++) {
            sp_cat(i ? ", " : ": ");
            sp_knob(ui.view, i);
        }
    }
    if (ui.view == V_LIVE2) {
        uint32_t sd = gen_org_seed((org_id_t)org_sel());
        sp_cat(ui.l2_bank ? ". Space bank" : ". Organism bank");
        if (!ui.l2_bank) {
            sp_cat(". Seed ");
            sp_cat(sd ? "on " : "off");
            if (sd)
                sp_int(sd);
            sp_cat(", route ");
            sp_cat(route_text());
            sp_cat(", channel ");
            sp_int((uint32_t)gen_usb_channel[org_sel()] + 1u);
        }
    } else if (ui.view == V_MATRIX) {
        sp_cat(". Listener ");
        sp_cat(gen_org_name((org_id_t)org_sel()));
        sp_cat(", emitters, field ");
        sp_cat(ix_field_name());
    } else if (ui.view == V_DRONE) {
        sp_cat(ui.drone_bank ? ". Sound bank" : ". Drone bank");
    } else if (ui.view == V_BELLS) {
        sp_cat(ui.bells_bank ? ". Voice bank" : ". Sound bank");
    } else if (ui.view == V_PAD) {
        sp_cat(ui.pad_bank ? ". Voice bank" : ". Pad bank");
    } else if (ui.view == V_CLOCK) {
        sp_cat(". Field ");
        sp_cat(ui.clock_field ? "transport" : "division");
    }
    if (!all)
        return;
    sp_cat(". Piece ");
    sp_cat(piece_name(proj.piece));
    sp_cat(", ");
    sp_cat(EN_NOTE_NAME[proj.par[P_ROOT]]);
    sp_cat(" ");
    sp_cat(mode_name());
    if (en_ext) {
        sp_cat(", tempo EXT");
    } else if (ui.view != V_GARDEN) {          /* (the Landscape's first knob says it) */
        sp_cat(", tempo ");
        sp_int((uint32_t)proj.par[P_TEMPO]);
    }
    sp_cat(sp_tp.playing ? ", growing" : ", resting");
    if (ui.dirty)
        sp_cat(", not saved yet");
    if (ui.view == V_SETUP) {
        sp_cat(". CPU ");
        sp_int(plat_cpu_pct());
        sp_cat("%");
    }
    if (batt_words(batt())) {
        sp_cat(". ");
        sp_cat(batt_words(batt()));
    }
}

/* the garden: the chord and how far to the next, the scale from the root up ("F and F sharp": one letter's
 * two notes joined, so they are heard as two), the pulse sitting out */
static void sp_garden(void)
{
    uint32_t ap = pool_abs();
    int i, last = -1;
    sp_n = 0;
    sp_buf[0] = 0;
    sp_cat("Chord ");
    sp_chord();
    if (en_frozen) {
        sp_cat(", frozen");
    } else {
        sp_cat(", next chord ");
        sp_int((uint32_t)(fm_clampf(en_drift, 0.0f, 1.0f) * 100.0f + 0.5f));
        sp_cat("% of the way");
    }
    sp_cat(". Scale");
    for (i = 0; i < 12; i++) {
        int pc = (proj.par[P_ROOT] + i) % 12;
        if (ap >> pc & 1u) {
            sp_cat(last < 0 ? " " : EN_NOTE_NAME[last][0] == EN_NOTE_NAME[pc][0] ? " and " : ", ");
            sp_cat(EN_NOTE_NAME[pc]);
            last = pc;
        }
    }
    if (en_pulse_rest && proj.par[P_PULSE])
        sp_cat(". Pulse resting");
}

/* a help card: its button, then its lines ("ENV button. THE PAD. LEVEL, SWELL, BRIGHT, COLOUR") */
static void sp_line(const char *s)
{
    char p = sp_n ? sp_buf[sp_n - 1] : 0;
    if (*s == ' ')                             /* it goes on from the line before */
        s++;
    else if (p != ',' && p != ':')
        sp_cat(".");
    sp_cat(" ");
    sp_cat(s);
}
static void sp_help(void)
{
    const char *l[HELP_LINES];
    int n = help_lines(ui.help - 1, l), k;
    sp_n = 0;
    sp_buf[0] = 0;
    sp_cat(BTN_LABEL[ui.help - 1]);
    sp_cat(" button");
    for (k = 0; k < n; k++)
        sp_line(l[k]);
}

static void sp_piece_text(void)                /* "PIECE Nostalgia, Bb Aeolian, tempo 56" */
{
    sp_n = 0;
    sp_buf[0] = 0;
    sp_cat("PIECE ");
    sp_cat(piece_name(proj.piece));
    sp_cat(", ");
    sp_cat(EN_NOTE_NAME[proj.par[P_ROOT]]);
    sp_cat(" ");
    sp_cat(mode_name());
    sp_cat(", tempo ");
    sp_int((uint32_t)proj.par[P_TEMPO]);
}
static void sp_piece(void)
{
    if (!ann_on())
        return;
    sp_piece_text();
    ann_say(sp_buf, 0, ANN_NOW);
    sp_said = 1;
}

static uint32_t sp_chord_sig(void)
{
    char nm[16];
    const char *s = chord_now(nm);
    uint32_t h = 2166136261u;
    while (*s)
        h = hash(h, (uint8_t)*s++);
    return h;
}
static void sp_snap(void)
{
    int i;
    for (i = 0; i < 4; i++)
        sp.val[i] = (int16_t)knob_get(view_knob(ui.view, i));
    sp.view = ui.view;
    sp.help = ui.help;
    sp.ext = en_ext;
    sp.chord = sp_chord_sig();
}

static void speak(void)
{
    uint32_t now = plat_ms(), c;
    int where = ann_where(), i, changed = -1;
    if (!ann_on()) {
        sp.started = 0;
        sp_said = 0;
        return;
    }
    if (!sp.started || where) {                       /* everything on the screen, in two */
        sp.started = 1;
        sp_snap();
        if (ui.help) {
            sp_help();
            ann_say(sp_buf, 0, ANN_NOW);
            sp_page(1);
        } else {
            sp_page(1);
            ann_say(sp_buf, 0, ANN_NOW);
            sp_garden();
        }
        ann_say(sp_buf, 0, 0);
        sp_said = 0;
        return;
    }
    if (sp_said) {                                    /* a button said what it did (and what it changed) */
        sp_said = 0;
        sp_snap();
        return;
    }
    if (en_playing != sp_tp.playing && now - sp_tp.play_t > 150u) {   /* MIDI start / stop */
        sp_tp.playing = en_playing;
        ann_say(en_playing ? "GROWING" : "RESTING", 0, 0);
    }
    if (en_ext != sp.ext) {                           /* a MIDI clock arrived, or stopped */
        sp.ext = en_ext;
        sp_n = 0;
        sp_cat("Tempo ");
        if (en_ext)
            sp_cat("EXT");
        else
            sp_int((uint32_t)proj.par[P_TEMPO]);
        ann_say(sp_buf, 0, 0);
    }
    if (ui.help != sp.help) {                         /* a help card: at once */
        sp.help = ui.help;
        if (ui.help) {
            sp_help();
            ann_say(sp_buf, 0, ANN_NOW);
            return;
        }
    }
    if (ui.view != sp.view) {                         /* a new page: said when it settles */
        sp_snap();
        sp_page(0);
        ann_later(sp_buf, ANN_NOW, 200u, now);
        return;
    }
    for (i = 0; i < 4; i++) {                         /* a knob turning */
        int v = knob_get(view_knob(ui.view, i));
        if (v != sp.val[i]) {
            sp.val[i] = (int16_t)v;
            if (changed < 0)
                changed = i;
        }
    }
    if (changed >= 0) {
        sp_n = 0;
        sp_knob(ui.view, changed);
        ann_later(sp_buf, ANN_NOW, 120u, now);
    }
    c = sp_chord_sig();
    if (c != sp.chord) {                              /* the chord moved: queued, after what is being said */
        sp.chord = c;
        sp_n = 0;
        sp_cat("Chord ");
        sp_chord();
        ann_say(sp_buf, 0, 0);
    }
}

#ifdef PLAT_HOST
/* every page, knob value, help card, chord and message as a screen reader gets them (the "speakdump"
 * command): KIND <tab> the text sent (fm1-reader/tools/audit.mjs puts it in words with web/words/ and checks it) */
static void sp_print(const char *kind, const char *t) { printf("%s\t%s\n", kind, t); }
static void speak_dump(void)
{
    static const char *const MSG[][2] = {{"UPDATE MODE IN", "3.."}, {"UPDATE MODE", "CANCELLED"},
                                         {"NEXT CHORD", "ON THE BAR"}, {"NEXT CHORD", 0}, {"RESTING", 0},
                                         {"GROWING", 0}, {"FREEZE", "ON"}, {"FREEZE", "OFF"}, {"SAVED", 0},
                                         {"MATRIX", "Mode"}, {"MATRIX", "Strength"}, {"MATRIX", "Timing"},
                                         {"CLOCK", "Division"}, {"CLOCK", "Transport"}, {"SEED OFF", 0},
                                         {"PAN", "Spread"}, {"PAN", "Wander"}};
    static const char *const WARN[][2] = {{"THE ROOT STAYS", "(SETUP)"}, {"3 NOTES", "AT LEAST"},
                                          {"NOT SAVED", "FLASH ERROR"}, {"NO LAYER", "AT LEAST ONE"},
                                          {"COMPOSE", "NOT VALID"}};
    project_t keep = proj;
    user_def_t keep_compose = compose_def;
    uint8_t keep_cfield = compose_field;
    org_param_t keep_org = *gen_org_param((org_id_t)(ui.sel_org < N_ORG ? ui.sel_org : ORG_PAD));
    uint8_t keep_view = ui.view, keep_help = ui.help, keep_dirty = ui.dirty, keep_play = sp_tp.playing;
    uint8_t keep_ext = en_ext, keep_frozen = en_frozen, keep_rest = en_pulse_rest;
    int v, i, x, lo, hi;
    char t[48];
    for (v = 0; v < NVIEWS; v++) {
        ui.view = (uint8_t)v;
        sp_page(0);
        sp_print("SCREEN", sp_buf);
        if (v == V_COMPOSE) {
            int f;
            for (f = 0; f < C_NFIELDS; f++) {
                compose_field = (uint8_t)f;
                sp_n = 0;
                sp_knob(v, 0);
                sp_print("KNOB", sp_buf);
                knob_range(K_COMP, &lo, &hi);
                for (x = lo; x <= hi; x++) {
                    compose_set(compose_field, x);
                    sp_n = 0;
                    sp_knob(v, 1);
                    sp_print("KNOB", sp_buf);
                }
            }
            compose_def = keep_compose;
            compose_field = keep_cfield;
            continue;
        }
        for (i = 0; i < 4; i++) {
            int k = view_knob(v, i);
            knob_range(k, &lo, &hi);
            for (x = lo; x <= hi; x++) {
                if (k < P_NPARAMS)
                    proj.par[k] = (int16_t)x;
                else if (k >= K_ORGACT) {
                    org_param_t o = *gen_org_param((org_id_t)org_sel());
                    if (k == K_ORGACT)
                        o.activity = (uint8_t)x;
                    else if (k == K_ORGPROB)
                        o.probability = (uint8_t)x;
                    else if (k == K_ORGDENS)
                        o.density = (uint8_t)x;
                    else if (k == K_ORGMOT)
                        o.motion = (uint8_t)x;
                    gen_org_set((org_id_t)org_sel(), &o);
                } else
                    proj.leds = (uint8_t)x;
                sp_n = 0;
                sp_knob(v, i);
                sp_print("KNOB", sp_buf);
            }
            proj = keep;
        }
    }
    compose_def = keep_compose;
    compose_field = keep_cfield;
    for (x = 0; x < 8; x++) {                         /* WHERE: growing, resting, unsaved, a clock, frozen, custom */
        ui.view = (uint8_t)(x * 3 % NVIEWS);
        sp_tp.playing = (uint8_t)(x & 1);
        ui.dirty = (uint8_t)(x >> 1 & 1);
        en_ext = (uint8_t)(x == 3);
        en_frozen = (uint8_t)(x == 5);
        en_pulse_rest = (uint8_t)(x == 2);
        proj.pool = x == 6 ? 0xFFFu : x == 7 ? 0x91u : keep.pool;
        proj.par[P_ROOT] = (int16_t)(x * 5 % 12);
        sp_page(1);
        sp_print("WHERE", sp_buf);
        sp_garden();
        sp_print("WHERE", sp_buf);
    }
    proj = keep;
    ui.dirty = keep_dirty;
    sp_tp.playing = keep_play;
    en_ext = keep_ext;
    en_frozen = keep_frozen;
    en_pulse_rest = keep_rest;
    ui.view = keep_view;
    for (i = 0; i < NB; i++) {
        const char *l[HELP_LINES];
        if (!help_lines(i, l))
            continue;
        ui.help = (uint8_t)(i + 1);
        sp_help();
        sp_print("HELP", sp_buf);
    }
    ui.help = keep_help;
    for (x = 0; x < 12; x++)
        for (i = 0; i < (int)NCHORD_Q; i++) {
            sp_n = 0;
            sp_cat("Chord ");
            sp_chord_q(x, CHORD_Q[i][0]);
            sp_print("CHORD", sp_buf);
        }
    for (i = 0; i < (int)(sizeof MSG / sizeof MSG[0]); i++) {
        msg_text(MSG[i][0], MSG[i][1], t);
        sp_print("MSG", t);
    }
    for (i = 0; i < (int)(sizeof WARN / sizeof WARN[0]); i++) {
        msg_text(WARN[i][0], WARN[i][1], t);
        sp_print("WARN", t);
    }
    for (x = 1; x <= 16; x++) {
        char o[8];
        itoa_u((uint32_t)x, o);
        msg_text("CHANNEL", o, t);
        sp_print("MSG", t);
    }
    for (x = 0; x < 12; x++) {
        msg_text("ADDED", EN_NOTE_NAME[x], t);
        sp_print("MSG", t);
        msg_text("REMOVED", EN_NOTE_NAME[x], t);
        sp_print("MSG", t);
    }
    for (x = 0; x < EN_NMODES; x++) {
        msg_text("MODE", EN_MODE_NAME[x], t);
        sp_print("MSG", t);
    }
    for (x = -2; x <= 2; x++) {
        char o[8];
        en_param_text(P_BOCT, x, o);
        msg_text("BELL OCTAVE", o, t);
        sp_print("MSG", t);
    }
    for (x = 30; x <= 120; x += 45) {
        char o[8];
        itoa_u((uint32_t)x, o);
        msg_text("TEMPO", o, t);
        sp_print("MSG", t);
    }
    for (x = 0; x < NPIECES; x++) {
        project_piece(x);
        sp_piece_text();
        sp_print("MSG", sp_buf);
        msg_text("RESET", piece_name(x), t);
        sp_print("MSG", t);
    }
    proj = keep;
    compose_def = keep_compose;
    compose_field = keep_cfield;
    gen_org_set((org_id_t)(ui.sel_org < N_ORG ? ui.sel_org : ORG_PAD), &keep_org);
    sp_print("MSG", "Tempo EXT");
    sp_print("MSG", "Tempo 72");
    for (x = 0; x <= 4; x++)                          /* the battery, at the end of WHERE's first part */
        sp_print("WHERE", batt_words(x));
}
#endif

/* the first screen at boot (APP_SPLASH): the IMBASIAN image made by tools/gen_splash_logo.py. Nothing of
 * the project is loaded yet, so it is only the image. A full-screen photo is taller than the canvas: it is
 * drawn in horizontal strips the canvas can hold. */
#define SPLASH_STRIP_H 120u
static uint32_t splash_shown_ms;                  /* when app_splash last drew the boot screen */
static uint8_t splash_shown;                      /* the boot screen has been drawn this boot */
static uint32_t splash_hold_until;                /* the boot screen stays this long, for the reader */

void app_splash(void)
{
    uint32_t y0;
    lcd_fill(0, 0, 240, 240, RGB(255, 255, 255));
    for (y0 = 0; y0 < SPLASH_LOGO_H; y0 += SPLASH_STRIP_H) {
        uint32_t h = SPLASH_LOGO_H - y0 < SPLASH_STRIP_H ? SPLASH_LOGO_H - y0 : SPLASH_STRIP_H;
        uint32_t i, n = (uint32_t)SPLASH_LOGO_W * h;
        cv_begin(SPLASH_LOGO_W, h, RGB(255, 255, 255));
        for (i = 0; i < n; i++)
            cv_px[i] = SPLASH_LOGO_PAL[SPLASH_LOGO_IDX[y0 * SPLASH_LOGO_W + i]];
        cv_blit((240 - SPLASH_LOGO_W) / 2, (240 - SPLASH_LOGO_H) / 2 + y0);
    }
    lcd_sync();
    splash_shown_ms = plat_ms();
    splash_shown = 1;
}

void ui_init(void)
{
    uint32_t now = plat_ms();
    memset(&ui, 0, sizeof ui);
    compose_reset();
    ui.touched = -1;
    /* The platform draws the splash, then calls app_init and app_ui_init. Leave the image up for three
     * seconds after it first appeared, so it can be read; the layer below (host) clears the screen between
     * the two, so redraw there. The device keeps the pixels it already has. */
    splash_hold_until = 0;
    if (splash_shown && now - splash_shown_ms < 3000u) {
        if (now - splash_shown_ms < 50u)
            app_splash();                        /* host boot's clear; on the device the image is still up */
        splash_hold_until = now + 3000u;         /* three seconds after the app has loaded */
    }
    if (!splash_hold_until)
        lcd_fill(0, 0, 240, 240, K_BG);
    if (!en_playing)
        en_play(1);                              /* it grows from the start */
    sp_tp.playing = 1;
    sp_tp.play_t = now;
}

int ui_splash_hold(void) { return splash_hold_until && (int32_t)(plat_ms() - splash_hold_until) < 0; }

void ui_frame(void)
{
    if (splash_hold_until) {
        if ((int32_t)(plat_ms() - splash_hold_until) < 0) {
            input();                             /* the controls are live; the screen stays the image */
            autosave();
            speak();
            ann_tick(plat_ms());
            ui.frame++;
            return;
        }
        splash_hold_until = 0;
        lcd_fill(0, 0, 240, 240, K_BG);
        ui.sig[0] = ui.sig[1] = ui.sig[2] = 0;   /* the first frame after the splash draws everything */
    }
    input();
    autosave();
    draw_header();
    draw_main();
    draw_knobs();
    leds();
    speak();
    ann_tick(plat_ms());
    ui.frame++;
}

void ui_input_only(void) { input(); }
