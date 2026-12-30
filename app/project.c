/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* AMB-1 project: one flash object (OBJ_PROJ). A project of another format, or none, gives the
 * defaults. Part of the unity build, after app.h.
 *
 * The pieces (their recipes are the engine's, en_piece): each keeps its own settings as you leave it;
 * Tune and MIDI out are global. */
project_t proj;

const char *piece_name(int i) { return en_piece_name(i); }

static int global_par(int p) { return p == P_TUNE || p == P_MIDI; }

/* the parameter count before the event-engine level (format 6 and earlier) */
#define V45_NPARAMS 28

/* the factory pieces' bell instrument, so the eight recipes do not all use Bell */
static const uint8_t PIECE_BELL_VOICE[NPIECES] = {
    BELL_FM, BELL_WOOD, BELL_GLASS, BELL_GLASS, BELL_WOOD, BELL_VIBES, BELL_PLUCK, BELL_VIBES
};

static void recipe(int i, slot_t *s)                           /* a piece's recipe: settings + its garden */
{
    en_piece(i, s->par, &s->pool);
    gen_org_defaults_out(s->org, s->org_seed);
    s->org[ORG_BELLS].bell_voice = PIECE_BELL_VOICE[i];        /* its Bells Voice, not the shared default */
    gen_ix_defaults_out(s->ix);
}

/* a parameter an old format did not have yet: the piece's recipe, not the shared default */
static void from_recipe(int piece, int16_t *par, int first)
{
    int16_t r[P_NPARAMS];
    uint16_t pool;
    int p;
    en_piece(piece, r, &pool);
    for (p = first; p < P_NPARAMS; p++)
        par[p] = r[p];
}

static void take(const slot_t *s)                /* a piece's settings into play, the globals kept */
{
    int p;
    for (p = 0; p < P_NPARAMS; p++)
        if (!global_par(p))
            proj.par[p] = s->par[p];
    proj.pool = s->pool;
    gen_org_load(s->org, s->org_seed);           /* its garden, too */
    gen_usb_channels_load();
    gen_ix_load(s->ix);
}

static void keep(void)                           /* the piece playing, into its slot */
{
    int p;
    for (p = 0; p < P_NPARAMS; p++)
        proj.slot[proj.piece].par[p] = proj.par[p];
    proj.slot[proj.piece].pool = proj.pool;
    gen_org_store(proj.slot[proj.piece].org, proj.slot[proj.piece].org_seed);
    gen_ix_store(proj.slot[proj.piece].ix);
}

void project_defaults(void)
{
    int i;
    memset(&proj, 0, sizeof proj);
    proj.magic = PROJ_MAGIC;
    proj.format = PROJ_FORMAT;
    for (i = 0; i < NPIECES; i++)
        recipe(i, &proj.slot[i]);
    for (i = 0; i < P_NPARAMS; i++)
        proj.par[i] = en_param_info(i)->def;
    take(&proj.slot[0]);
    proj.leds = 1;
}

static int pool_ok(uint32_t p)                   /* the root and at least two more notes */
{
    int n = 0, i;
    for (i = 0; i < 12; i++)
        n += (int)(p >> i & 1u);
    return (p & 1u) && !(p >> 12) && n >= 3;
}

static int pars_ok(const int16_t *par)
{
    int i;
    for (i = 0; i < P_NPARAMS; i++) {
        const en_param_t *p = en_param_info(i);
        if (par[i] < p->lo || par[i] > p->hi)
            return 0;
    }
    return 1;
}

static int org_ok(const org_param_t *o)          /* in range and a known routing */
{
    if (o->activity > 100 || o->probability > 100 || o->density > 100 ||
        o->evolution > 100 || o->motion > 100)
        return 0;
    if (o->dest & (dest_mask_t)~DEST_ALL)
        return 0;
    if (o->usb_ch > 15 || o->clock_div >= N_CLK || o->transport >= N_TRANSPORT)
        return 0;
    if (o->pan_spread > 100 || o->pan_wander > 100)
        return 0;
    if (o->bell_voice >= N_BELLVOICE || o->bell_strike > 100 || o->bell_air > 100 || o->bell_body > 100 ||
        o->event_send > 100)
        return 0;
    return 1;
}

static int ix_ok(const gen_pair_t *ix)
{
    int i, j;
    for (i = 0; i < N_ORG; i++)
        for (j = 0; j < N_ORG; j++)
            if (ix[i * N_ORG + j].mode >= N_IX || ix[i * N_ORG + j].strength > 100 ||
                ix[i * N_ORG + j].timing >= N_CLK)
                return 0;
    return 1;
}

static int project_valid(void)                  /* an older format: the recipes again */
{
    int i;
    if (proj.magic != PROJ_MAGIC || !pool_ok(proj.pool) || !pars_ok(proj.par))
        return 0;
    if (proj.format != PROJ_FORMAT || proj.piece >= NPIECES)
        return 0;
    for (i = 0; i < NPIECES; i++) {
        int j;
        if (!pool_ok(proj.slot[i].pool) || !pars_ok(proj.slot[i].par))
            return 0;
        for (j = 0; j < N_ORG; j++)              /* each piece is a whole garden: its organisms valid */
            if (!org_ok(&proj.slot[i].org[j]))
                return 0;
        if (!ix_ok(&proj.slot[i].ix[0][0]))
            return 0;
    }
    return 1;
}

/* format 3 (0.9 before the layer pages): 23 settings a piece. Carried over: each piece's own, the
 * new ones from its recipe */
#define V3_NPARAMS (P_PADTONE + 1)
typedef struct {
    int16_t par[V3_NPARAMS];
    uint16_t pool;
} slot_v3_t;
typedef struct {
    uint32_t magic, format;
    int16_t par[V3_NPARAMS];
    uint16_t pool;
    uint8_t leds, piece, rsv0[2];
    slot_v3_t slot[NPIECES];
    uint8_t rsv[16];
} project_v3_t;

static void from_v3(const project_v3_t *o)
{
    slot_t r;
    int i, p;
    proj.magic = PROJ_MAGIC;
    proj.format = PROJ_FORMAT;
    proj.pool = o->pool;
    proj.leds = o->leds;
    proj.piece = o->piece < NPIECES ? o->piece : 0;
    for (i = 0; i < NPIECES; i++) {
        recipe(i, &r);
        for (p = 0; p < P_NPARAMS; p++)
            proj.slot[i].par[p] = p < V3_NPARAMS ? o->slot[i].par[p] : r.par[p];
        proj.slot[i].pool = o->slot[i].pool;
        gen_org_defaults_out(proj.slot[i].org, proj.slot[i].org_seed);
        gen_ix_defaults_out(proj.slot[i].ix);
    }
    recipe(proj.piece, &r);
    for (p = 0; p < P_NPARAMS; p++)
        proj.par[p] = p < V3_NPARAMS ? o->par[p] : r.par[p];
}

/* formats 4/5 (before the pieces were whole gardens): the same layout, its slots without the organisms;
 * 5 adds one garden for the piece playing */
typedef struct {
    int16_t par[V45_NPARAMS];
    uint16_t pool;
} slot_v45_t;
typedef struct {
    uint32_t magic, format;
    int16_t par[V45_NPARAMS];
    uint16_t pool;
    uint8_t leds, piece, rsv0[2];
    slot_v45_t slot[NPIECES];
    uint8_t rsv[16];
} project_v4_t;

typedef struct {
    uint8_t activity, probability, density, evolution, motion, dest;
} org_param_v6_t;
typedef struct {
    int16_t par[V45_NPARAMS];
    uint16_t pool;
    org_param_v6_t org[N_ORG];
    uint32_t org_seed[N_ORG];
} slot_v45_org_t;

typedef struct {
    uint32_t magic, format;
    int16_t par[V45_NPARAMS];
    uint16_t pool;
    uint8_t leds, piece, rsv0[2];
    slot_v45_t slot[NPIECES];
    uint8_t rsv[16];
    org_param_v6_t org[N_ORG];
    uint32_t org_seed[N_ORG];
} project_v5_t;

/* format 6: the pieces already whole gardens, before the event engine/interactions */
typedef struct {
    uint32_t magic, format;
    int16_t par[V45_NPARAMS];
    uint16_t pool;
    uint8_t leds, piece, rsv0[2];
    slot_v45_org_t slot[NPIECES];
    uint8_t rsv[16];
} project_v6_t;

static void slots_from_v45(const slot_v45_t *o)  /* the pieces as they were; each garden from its recipe */
{
    int i, p;
    for (i = 0; i < NPIECES; i++) {
        slot_t *s = &proj.slot[i];
        for (p = 0; p < V45_NPARAMS; p++)
            s->par[p] = o[i].par[p];
        from_recipe(i, s->par, V45_NPARAMS);
        s->pool = o[i].pool;
        gen_org_defaults_out(s->org, s->org_seed);
        gen_ix_defaults_out(s->ix);
    }
}

static void from_v4(const project_v4_t *o)
{
    int p;
    proj.magic = PROJ_MAGIC;
    proj.format = PROJ_FORMAT;
    proj.pool = o->pool;
    proj.leds = o->leds;
    proj.piece = o->piece < NPIECES ? o->piece : 0;
    for (p = 0; p < V45_NPARAMS; p++)
        proj.par[p] = o->par[p];
    from_recipe(proj.piece, proj.par, V45_NPARAMS);
    slots_from_v45(o->slot);
}

static void garden_v6(org_param_t *d, const org_param_v6_t *s, int org)
{
    org_param_t def[N_ORG];
    gen_org_defaults_out(def, 0);
    d->activity = s->activity;
    d->probability = s->probability;
    d->density = s->density;
    d->evolution = s->evolution;
    d->motion = s->motion;
    d->dest = 0;
    if (s->dest & 1u)                  /* v6 DEST_INTERNAL */
        d->dest |= DEST_LEGACY;
    if (s->dest & 2u)                  /* v6 DEST_USB */
        d->dest |= DEST_USB;
    if ((s->dest & 1u) && (org == ORG_PAD || org == ORG_BELLS))
        d->dest |= DEST_EVENT;         /* the new default routing for the melodic organisms */
    d->usb_ch = def[org].usb_ch;
    d->clock_div = def[org].clock_div;
    d->transport = def[org].transport;
    d->pan_spread = def[org].pan_spread;
    d->pan_wander = def[org].pan_wander;
    d->bell_voice = def[org].bell_voice;
    d->bell_strike = def[org].bell_strike;
    d->bell_air = def[org].bell_air;
    d->bell_body = def[org].bell_body;
}

static void slots_from_v6_orgs(const slot_v45_org_t *o)
{
    int i, p, j;
    for (i = 0; i < NPIECES; i++) {
        slot_t *s = &proj.slot[i];
        for (p = 0; p < V45_NPARAMS; p++)
            s->par[p] = o[i].par[p];
        from_recipe(i, s->par, V45_NPARAMS);
        s->pool = o[i].pool;
        for (j = 0; j < N_ORG; j++) {
            garden_v6(&s->org[j], &o[i].org[j], j);
            s->org_seed[j] = o[i].org_seed[j];
        }
        gen_ix_defaults_out(s->ix);
    }
}

static void from_v5(const project_v5_t *o)
{
    int p, j;
    org_param_t live[N_ORG];
    uint32_t live_seed[N_ORG];
    proj.magic = PROJ_MAGIC;
    proj.format = PROJ_FORMAT;
    proj.pool = o->pool;
    proj.leds = o->leds;
    proj.piece = o->piece < NPIECES ? o->piece : 0;
    for (p = 0; p < V45_NPARAMS; p++)
        proj.par[p] = o->par[p];
    from_recipe(proj.piece, proj.par, V45_NPARAMS);
    slots_from_v45(o->slot);
    for (j = 0; j < N_ORG; j++) {                /* the garden it was playing */
        garden_v6(&live[j], &o->org[j], j);
        live_seed[j] = o->org_seed[j];
    }
    gen_org_load(live, live_seed);
    gen_org_store(proj.slot[proj.piece].org, proj.slot[proj.piece].org_seed);
    gen_ix_defaults_out(proj.slot[proj.piece].ix);
}

static void from_v6(const project_v6_t *o)
{
    int p;
    proj.magic = PROJ_MAGIC;
    proj.format = PROJ_FORMAT;
    proj.pool = o->pool;
    proj.leds = o->leds;
    proj.piece = o->piece < NPIECES ? o->piece : 0;
    for (p = 0; p < V45_NPARAMS; p++)
        proj.par[p] = o->par[p];
    from_recipe(proj.piece, proj.par, V45_NPARAMS);
    slots_from_v6_orgs(o->slot);
    take(&proj.slot[proj.piece]);
}

/* format 7: the first whole-garden format, before stereo spread/drift */
#define V7_NPARAMS 29
typedef struct {
    uint8_t activity, probability, density, evolution, motion, dest;
    uint8_t usb_ch, clock_div, transport;
} org_param_v7_t;
typedef struct {
    int16_t par[V7_NPARAMS];
    uint16_t pool;
    org_param_v7_t org[N_ORG];
    uint32_t org_seed[N_ORG];
    gen_pair_t ix[N_ORG][N_ORG];
} slot_v7_t;
typedef struct {
    uint32_t magic, format;
    int16_t par[V7_NPARAMS];
    uint16_t pool;
    uint8_t leds, piece, rsv0[2];
    slot_v7_t slot[NPIECES];
    uint8_t rsv[16];
} project_v7_t;

static void from_v7(const project_v7_t *o)
{
    int i, j, p;
    org_param_t def[N_ORG];
    gen_org_defaults_out(def, 0);
    proj.magic = PROJ_MAGIC;
    proj.format = PROJ_FORMAT;
    proj.pool = o->pool;
    proj.leds = o->leds;
    proj.piece = o->piece < NPIECES ? o->piece : 0;
    for (p = 0; p < V7_NPARAMS; p++)
        proj.par[p] = o->par[p];
    from_recipe(proj.piece, proj.par, V7_NPARAMS);
    for (i = 0; i < NPIECES; i++) {
        slot_t *s = &proj.slot[i];
        for (p = 0; p < V7_NPARAMS; p++)
            s->par[p] = o->slot[i].par[p];
        from_recipe(i, s->par, V7_NPARAMS);
        s->pool = o->slot[i].pool;
        for (j = 0; j < N_ORG; j++) {
            const org_param_v7_t *v = &o->slot[i].org[j];
            s->org[j].activity = v->activity;
            s->org[j].probability = v->probability;
            s->org[j].density = v->density;
            s->org[j].evolution = v->evolution;
            s->org[j].motion = v->motion;
            s->org[j].dest = v->dest;
            s->org[j].usb_ch = v->usb_ch;
            s->org[j].clock_div = v->clock_div;
            s->org[j].transport = v->transport;
            s->org[j].pan_spread = def[j].pan_spread;
            s->org[j].pan_wander = def[j].pan_wander;
            s->org[j].bell_voice = def[j].bell_voice;
            s->org[j].bell_strike = def[j].bell_strike;
            s->org[j].bell_air = def[j].bell_air;
            s->org[j].bell_body = def[j].bell_body;
            s->org_seed[j] = o->slot[i].org_seed[j];
        }
        memcpy(s->ix, o->slot[i].ix, sizeof s->ix);
    }
    take(&proj.slot[proj.piece]);
}

/* format 8: stereo spread/wander, before the bell voices and the drone layer */
#define V8_NPARAMS 29
typedef struct {
    uint8_t activity, probability, density, evolution, motion, dest;
    uint8_t usb_ch, clock_div, transport, pan_spread, pan_wander;
} org_param_v8_t;
typedef struct {
    int16_t par[V8_NPARAMS];
    uint16_t pool;
    org_param_v8_t org[N_ORG];
    uint32_t org_seed[N_ORG];
    gen_pair_t ix[N_ORG][N_ORG];
} slot_v8_t;
typedef struct {
    uint32_t magic, format;
    int16_t par[V8_NPARAMS];
    uint16_t pool;
    uint8_t leds, piece, rsv0[2];
    slot_v8_t slot[NPIECES];
    uint8_t rsv[16];
} project_v8_t;

static void from_v8(const project_v8_t *o)
{
    int i, j, p;
    org_param_t def[N_ORG];
    gen_org_defaults_out(def, 0);
    proj.magic = PROJ_MAGIC;
    proj.format = PROJ_FORMAT;
    proj.pool = o->pool;
    proj.leds = o->leds;
    proj.piece = o->piece < NPIECES ? o->piece : 0;
    for (p = 0; p < V8_NPARAMS; p++)
        proj.par[p] = o->par[p];
    from_recipe(proj.piece, proj.par, V8_NPARAMS);
    for (i = 0; i < NPIECES; i++) {
        slot_t *s = &proj.slot[i];
        for (p = 0; p < V8_NPARAMS; p++)
            s->par[p] = o->slot[i].par[p];
        from_recipe(i, s->par, V8_NPARAMS);
        s->pool = o->slot[i].pool;
        for (j = 0; j < N_ORG; j++) {
            const org_param_v8_t *v = &o->slot[i].org[j];
            s->org[j].activity = v->activity;
            s->org[j].probability = v->probability;
            s->org[j].density = v->density;
            s->org[j].evolution = v->evolution;
            s->org[j].motion = v->motion;
            s->org[j].dest = v->dest;
            s->org[j].usb_ch = v->usb_ch;
            s->org[j].clock_div = v->clock_div;
            s->org[j].transport = v->transport;
            s->org[j].pan_spread = v->pan_spread;
            s->org[j].pan_wander = v->pan_wander;
            s->org[j].bell_voice = def[j].bell_voice;
            s->org[j].bell_strike = def[j].bell_strike;
            s->org[j].bell_air = def[j].bell_air;
            s->org[j].bell_body = def[j].bell_body;
            s->org_seed[j] = o->slot[i].org_seed[j];
        }
        memcpy(s->ix, o->slot[i].ix, sizeof s->ix);
    }
    take(&proj.slot[proj.piece]);
}

/* formats 9-11: the organism record before Event Send */
typedef struct {
    uint8_t activity, probability, density, evolution, motion, dest;
    uint8_t usb_ch, clock_div, transport, pan_spread, pan_wander;
    uint8_t bell_voice, bell_strike, bell_air, bell_body;
} org_param_v11_t;

/* format 9: before the drone's noise texture */
#define V9_NPARAMS 33
typedef struct {
    int16_t par[V9_NPARAMS];
    uint16_t pool;
    org_param_v11_t org[N_ORG];
    uint32_t org_seed[N_ORG];
    gen_pair_t ix[N_ORG][N_ORG];
} slot_v9_t;
typedef struct {
    uint32_t magic, format;
    int16_t par[V9_NPARAMS];
    uint16_t pool;
    uint8_t leds, piece, rsv0[2];
    slot_v9_t slot[NPIECES];
    uint8_t rsv[16];
} project_v9_t;

static void orgs_from_v11(slot_t *s, const org_param_v11_t *old)
{
    int j;
    for (j = 0; j < N_ORG; j++) {
        memcpy(&s->org[j], &old[j], sizeof(org_param_v11_t));
        s->org[j].event_send = 100;
    }
}

static void from_v9(const project_v9_t *o)
{
    int i, p;
    proj.magic = PROJ_MAGIC;
    proj.format = PROJ_FORMAT;
    proj.pool = o->pool;
    proj.leds = o->leds;
    proj.piece = o->piece < NPIECES ? o->piece : 0;
    for (p = 0; p < V9_NPARAMS; p++)
        proj.par[p] = o->par[p];
    from_recipe(proj.piece, proj.par, V9_NPARAMS);
    for (i = 0; i < NPIECES; i++) {
        slot_t *s = &proj.slot[i];
        for (p = 0; p < V9_NPARAMS; p++)
            s->par[p] = o->slot[i].par[p];
        from_recipe(i, s->par, V9_NPARAMS);
        s->pool = o->slot[i].pool;
        orgs_from_v11(s, o->slot[i].org);
        memcpy(s->org_seed, o->slot[i].org_seed, sizeof s->org_seed);
        memcpy(s->ix, o->slot[i].ix, sizeof s->ix);
    }
    take(&proj.slot[proj.piece]);
}

/* format 10: before the event layer's timbre, shape and tone */
#define V10_NPARAMS 34
typedef struct {
    int16_t par[V10_NPARAMS];
    uint16_t pool;
    org_param_v11_t org[N_ORG];
    uint32_t org_seed[N_ORG];
    gen_pair_t ix[N_ORG][N_ORG];
} slot_v10_t;
typedef struct {
    uint32_t magic, format;
    int16_t par[V10_NPARAMS];
    uint16_t pool;
    uint8_t leds, piece, rsv0[2];
    slot_v10_t slot[NPIECES];
    uint8_t rsv[16];
} project_v10_t;

static void from_v10(const project_v10_t *o)
{
    int i, p;
    proj.magic = PROJ_MAGIC;
    proj.format = PROJ_FORMAT;
    proj.pool = o->pool;
    proj.leds = o->leds;
    proj.piece = o->piece < NPIECES ? o->piece : 0;
    for (p = 0; p < V10_NPARAMS; p++)
        proj.par[p] = o->par[p];
    from_recipe(proj.piece, proj.par, V10_NPARAMS);
    for (i = 0; i < NPIECES; i++) {
        slot_t *s = &proj.slot[i];
        for (p = 0; p < V10_NPARAMS; p++)
            s->par[p] = o->slot[i].par[p];
        from_recipe(i, s->par, V10_NPARAMS);
        s->pool = o->slot[i].pool;
        orgs_from_v11(s, o->slot[i].org);
        memcpy(s->org_seed, o->slot[i].org_seed, sizeof s->org_seed);
        memcpy(s->ix, o->slot[i].ix, sizeof s->ix);
    }
    take(&proj.slot[proj.piece]);
}

/* format 11: before Event Send */
#define V11_NPARAMS 37
typedef struct {
    int16_t par[V11_NPARAMS];
    uint16_t pool;
    org_param_v11_t org[N_ORG];
    uint32_t org_seed[N_ORG];
    gen_pair_t ix[N_ORG][N_ORG];
} slot_v11_t;
typedef struct {
    uint32_t magic, format;
    int16_t par[V11_NPARAMS];
    uint16_t pool;
    uint8_t leds, piece, rsv0[2];
    slot_v11_t slot[NPIECES];
    uint8_t rsv[16];
} project_v11_t;

/* format 12: before the sonic-variety params (the master filter, pad width, chord colour and voicing) */
#define V12_NPARAMS 37
typedef struct {
    int16_t par[V12_NPARAMS];
    uint16_t pool;
    org_param_t org[N_ORG];
    uint32_t org_seed[N_ORG];
    gen_pair_t ix[N_ORG][N_ORG];
} slot_v12_t;
typedef struct {
    uint32_t magic, format;
    int16_t par[V12_NPARAMS];
    uint16_t pool;
    uint8_t leds, piece, rsv0[2];
    slot_v12_t slot[NPIECES];
    uint8_t rsv[16];
} project_v12_t;

static void from_v11(const project_v11_t *o)
{
    int i, p;
    proj.magic = PROJ_MAGIC;
    proj.format = PROJ_FORMAT;
    proj.pool = o->pool;
    proj.leds = o->leds;
    proj.piece = o->piece < NPIECES ? o->piece : 0;
    for (p = 0; p < V11_NPARAMS; p++)
        proj.par[p] = o->par[p];
    from_recipe(proj.piece, proj.par, V11_NPARAMS);
    for (i = 0; i < NPIECES; i++) {
        slot_t *s = &proj.slot[i];
        for (p = 0; p < V11_NPARAMS; p++)
            s->par[p] = o->slot[i].par[p];
        from_recipe(i, s->par, V11_NPARAMS);
        s->pool = o->slot[i].pool;
        orgs_from_v11(s, o->slot[i].org);
        memcpy(s->org_seed, o->slot[i].org_seed, sizeof s->org_seed);
        memcpy(s->ix, o->slot[i].ix, sizeof s->ix);
    }
    take(&proj.slot[proj.piece]);
}

static void from_v12(const project_v12_t *o)
{
    int i, p;
    proj.magic = PROJ_MAGIC;
    proj.format = PROJ_FORMAT;
    proj.pool = o->pool;
    proj.leds = o->leds;
    proj.piece = o->piece < NPIECES ? o->piece : 0;
    for (p = 0; p < V12_NPARAMS; p++)
        proj.par[p] = o->par[p];
    from_recipe(proj.piece, proj.par, V12_NPARAMS);
    for (i = 0; i < NPIECES; i++) {
        slot_t *s = &proj.slot[i];
        for (p = 0; p < V12_NPARAMS; p++)
            s->par[p] = o->slot[i].par[p];
        from_recipe(i, s->par, V12_NPARAMS);
        s->pool = o->slot[i].pool;
        memcpy(s->org, o->slot[i].org, sizeof s->org);
        memcpy(s->org_seed, o->slot[i].org_seed, sizeof s->org_seed);
        memcpy(s->ix, o->slot[i].ix, sizeof s->ix);
    }
    take(&proj.slot[proj.piece]);
}

/* format 13: before the composer's per-piece Silence parameter */
#define V13_NPARAMS 44
typedef struct {
    int16_t par[V13_NPARAMS];
    uint16_t pool;
    org_param_t org[N_ORG];
    uint32_t org_seed[N_ORG];
    gen_pair_t ix[N_ORG][N_ORG];
} slot_v13_t;
typedef struct {
    uint32_t magic, format;
    int16_t par[V13_NPARAMS];
    uint16_t pool;
    uint8_t leds, piece, rsv0[2];
    slot_v13_t slot[NPIECES];
    uint8_t rsv[16];
} project_v13_t;

static void from_v13(const project_v13_t *o)
{
    int i, p;
    proj.magic = PROJ_MAGIC;
    proj.format = PROJ_FORMAT;
    proj.pool = o->pool;
    proj.leds = o->leds;
    proj.piece = o->piece < NPIECES ? o->piece : 0;
    for (p = 0; p < V13_NPARAMS; p++)
        proj.par[p] = o->par[p];
    proj.par[P_SILENCE] = en_param_info(P_SILENCE)->def;
    for (i = 0; i < NPIECES; i++) {
        slot_t *s = &proj.slot[i];
        for (p = 0; p < V13_NPARAMS; p++)
            s->par[p] = o->slot[i].par[p];
        s->par[P_SILENCE] = en_param_info(P_SILENCE)->def;
        s->pool = o->slot[i].pool;
        memcpy(s->org, o->slot[i].org, sizeof s->org);
        memcpy(s->org_seed, o->slot[i].org_seed, sizeof s->org_seed);
        memcpy(s->ix, o->slot[i].ix, sizeof s->ix);
    }
    take(&proj.slot[proj.piece]);
}

int project_load(void)
{
    static union {
        project_t now;
        project_v3_t v3;
        project_v4_t v4;
        project_v5_t v5;
        project_v6_t v6;
        project_v7_t v7;
        project_v8_t v8;
        project_v9_t v9;
        project_v10_t v10;
        project_v11_t v11;
        project_v12_t v12;
        project_v13_t v13;
    } buf;
    int n;
    memset(&buf, 0, sizeof buf);
    n = plat_store_load(OBJ_PROJ, &buf, sizeof buf);
    if (n >= 8 && buf.now.magic == PROJ_MAGIC && buf.now.format == 3u)
        from_v3(&buf.v3);
    else if (n >= 8 && buf.now.magic == PROJ_MAGIC && buf.now.format == 4u)
        from_v4(&buf.v4);
    else if (n >= 8 && buf.now.magic == PROJ_MAGIC && buf.now.format == 5u)
        from_v5(&buf.v5);
    else if (n >= 8 && buf.now.magic == PROJ_MAGIC && buf.now.format == 6u)
        from_v6(&buf.v6);
    else if (n >= 8 && buf.now.magic == PROJ_MAGIC && buf.now.format == 7u)
        from_v7(&buf.v7);
    else if (n >= 8 && buf.now.magic == PROJ_MAGIC && buf.now.format == 8u)
        from_v8(&buf.v8);
    else if (n >= 8 && buf.now.magic == PROJ_MAGIC && buf.now.format == 9u)
        from_v9(&buf.v9);
    else if (n >= 8 && buf.now.magic == PROJ_MAGIC && buf.now.format == 10u)
        from_v10(&buf.v10);
    else if (n >= 8 && buf.now.magic == PROJ_MAGIC && buf.now.format == 11u)
        from_v11(&buf.v11);
    else if (n >= 8 && buf.now.magic == PROJ_MAGIC && buf.now.format == 12u)
        from_v12(&buf.v12);
    else if (n >= 8 && buf.now.magic == PROJ_MAGIC && buf.now.format == 13u)
        from_v13(&buf.v13);
    else
        proj = buf.now;
    if (n >= 8 && project_valid())
        return 0;
    project_defaults();
    return -1;
}

int project_save(void)
{
    keep();
    return plat_store_save(OBJ_PROJ, &proj, sizeof proj);
}

void project_piece(int i)
{
    keep();
    proj.piece = (uint8_t)((i % NPIECES + NPIECES) % NPIECES);
    take(&proj.slot[proj.piece]);
}

void project_piece_reset(void)
{
    slot_t s;
    recipe(proj.piece, &s);
    proj.slot[proj.piece] = s;          /* the recipe is the piece from now on, not just its parameters */
    take(&s);
}

int project_compose(const user_def_t *d, int slot)
{
    slot_t s;
    if (!d || gen_user_piece(d, &s) != 0)
        return -1;
    slot = ((slot % NPIECES) + NPIECES) % NPIECES;
    proj.slot[slot] = s;
    proj.piece = (uint8_t)slot;
    take(&proj.slot[slot]);
    en_reseed(gen_piece_seed());
    project_apply();
    en_regrow();
    return 0;
}

void project_apply(void)
{
    int i;
    for (i = 0; i < P_NPARAMS; i++)
        en_set(i, proj.par[i]);
    en_pool(proj.pool);
    gen_org_load(proj.slot[proj.piece].org, proj.slot[proj.piece].org_seed);
    gen_usb_channels_load();
    gen_ix_load(proj.slot[proj.piece].ix);
}
