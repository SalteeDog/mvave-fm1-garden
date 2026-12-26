/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* User-defined ambient pieces: a small non-musical definition (moods, speed, key, layers, texture,
 * silences, seed) becomes a complete slot_t through gen_user_piece(). Pure and host-testable: no
 * allocation, no libm, fixed tables. The generator is a recipe source, not a ninth piece. */
#pragma once
#include <stdint.h>

struct slot_tag;

typedef struct {
    uint8_t version;       /* 1 */
    uint8_t primary;       /* mood 0..5 */
    uint8_t secondary;     /* mood 0..5, or 0xFF = none */
    uint8_t speed;         /* 0..100 */
    uint8_t root;          /* 0..11, or 0xFF = auto */
    uint8_t drone;         /* 0/1 */
    uint8_t drone_dial;    /* 1..10 */
    uint8_t texture;       /* 0 wind(trees), 1 surf, 2 birds */
    uint8_t pad, bass, beat;          /* 0/1 */
    uint8_t bells;         /* 0 off, 1..5: Bell, Glass, Wood, Pluck, Vibes */
    uint8_t silences;      /* 0/1 */
    uint32_t seed;
} user_def_t;

#define USER_VERSION 1u
#define USER_NMOODS 6
#define USER_NO_MOOD 0xFFu
#define USER_ROOT_AUTO 0xFFu
enum { USER_TEX_WIND = 0, USER_TEX_SURF, USER_TEX_BIRDS, USER_NTEXTURES };

const char *user_mood_name(int mood);
const char *user_texture_name(int texture);
int user_def_ok(const user_def_t *d);
/* fills par[], pool, org[], org_seed[], ix[]; 0 on success, non-zero if the definition is invalid */
int gen_user_piece(const user_def_t *d, struct slot_tag *s);
