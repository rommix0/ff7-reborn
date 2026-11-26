/* MAGIC/LUNATIC.BIN: 0x801B0000-0x801B0E10, then its texture, models, sprites and packet buffers, and the dust pools,
 * to 0x801FB1AC. The scene fades to a dark brown for 40 frames (sound 0x182, then 0 at the end); on each target two
 * flickering rings grow from the ground and dust puffs out round its feet for 19 frames; the hits at frame 35. GCC
 * 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's: a flipbook of sprites, battle_draw_sprite_set draws its frame. */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned char r, g, b, code;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

/* Every task of the file but the glow: on a target (pos at its feet, size its size + 300), a ring (size its scale),
 * the dust (the target's size, the target's pool). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short size;
    short pad0E[3];
    short target;
} LunaticTask;

/* A puff of dust in a target's pool: drifting along v, slowing. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v;
    short pad14, scale;
} LunaticPuff;

/* The glow: as a puff, its scale before. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v;
    short scale;
} LunaticGlow;

/* The scene's far colour and how far it fades. */
extern struct {
    unsigned char r, g, b, pad;
    short fade;
} D_800F5B70;

int rsin(int a);
int rcos(int a);
int rand(void);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
int battle_pan_of_targets(int mask);

#define DRAW ((BattleDraw *)0x1F800000) /* the rings' draw, on the scratchpad */

extern unsigned char lunatic_texture[];       /* the texture */
extern unsigned char lunatic_inner_ring_model[];       /* the inner ring's model */
extern unsigned char lunatic_outer_ring_model[];       /* the outer ring's */
extern unsigned char lunatic_returned[];       /* what the entry returns */
extern BattleSpriteSet lunatic_puff;      /* a puff */
extern BattleSpriteSet lunatic_glow;      /* a glow, which nothing starts */
extern unsigned char lunatic_packets0[0xC000], lunatic_packets1[0xC000]; /* the packets of the two frames */
extern POLY_FT4 *lunatic_packet;            /* the next free packet */
extern int *lunatic_flip;                 /* the flip task's record: ended by a word store */
extern unsigned int lunatic_targets;         /* the targets */
extern int lunatic_first_target;                  /* the first target */
extern int lunatic_attacker;                  /* the attacker */
extern LunaticPuff lunatic_dust[][100];   /* each target's dust */

void lunatic_begin(int targets, int attacker);

/* Picks the frame's packet buffer; ends when it's the last task running. */
void lunatic_flip_task(void)
{
    lunatic_packet = (POLY_FT4 *)(!D_800F8368 ? lunatic_packets0 : lunatic_packets1);
    if (D_80162080 < 2)
        *lunatic_flip = -1;
}

void *lunatic_start(int targets, int attacker)
{
    lunatic_begin(targets, attacker);
    return lunatic_returned;
}

/* A target's dust: moves and draws its puffs, and for 19 frames puffs out 5 more a frame round it. */
void lunatic_dust_task(void)
{
    LunaticTask *t = (LunaticTask *)&D_80162978[D_8015169C];
    LunaticPuff *p;
    LunaticPuff *pool = lunatic_dust[t->target];
    int i, j, angle, dist, base;

    for (i = 0; i < 100; i++) {
        p = &pool[i];
        if (!p->state)
            continue;
        lunatic_puff.frame = p->frame;
        battle_place_scaled(&p->pos, p->scale, -(p->scale >> 3));
        lunatic_packet = battle_draw_sprite_set(&lunatic_puff, D_801517C0->ot, 12, lunatic_packet);
        if (D_80062D98)
            continue;
        p->pos.vx += p->v.vx;
        p->pos.vy += p->v.vy;
        p->pos.vz += p->v.vz;
        p->v.vx -= p->v.vx >> 3;
        p->v.vz -= p->v.vz >> 3;
        if (p->frame >= 15)
            p->state = 0;
        p->frame++;
    }
    if (D_80062D98)
        return;
    if (t->frame >= 35)
        t->state = -1;
    if (t->frame < 19) {
        base = 0xDC0; /* a puff's scale: base x 0.875-1.56 */
        for (i = 0; i < 5; i++) {
            for (j = 0; j < 100; j++) {
                if (!pool[j].state)
                    break;
            }
            if (j >= 100)
                break;
            pool[j].state = 1;
            pool[j].frame = 0;
            angle = rand() % 4096;
            dist = (short)(t->size / 3) * 2 + rand() % 100;
            pool[j].pos.vx = t->pos.vx + (rcos(angle) * dist >> 12);
            pool[j].pos.vy = t->pos.vy;
            pool[j].pos.vz = t->pos.vz + (rsin(angle) * dist >> 12);
            dist = rand() % 90 + 90;
            pool[j].v.vx = rcos(angle) * dist >> 12;
            pool[j].v.vy = -(rand() % 10 + 20);
            pool[j].v.vz = rsin(angle) * dist >> 12;
            angle = rand() % 2816 + 0xE00;
            pool[j].scale = base * angle >> 12;
        }
    }
    t->frame++;
}

/* A glow drifting along v, slowing; nothing starts it. */
void lunatic_glow_task(void)
{
    LunaticGlow *t = (LunaticGlow *)&D_80162978[D_8015169C];
    unsigned char grey;

    lunatic_glow.frame = t->frame;
    if (t->frame >= 7)
        grey = 0x60 - (t->frame - 7) * 12;
    else
        grey = 0x60;
    lunatic_glow.r = lunatic_glow.g = lunatic_glow.b = grey;
    battle_place_scaled(&t->pos, t->scale, -(t->scale >> 3));
    lunatic_packet = battle_draw_sprite_set(&lunatic_glow, D_801517C0->ot, 12, lunatic_packet);
    if (t->frame >= 15)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->v.vx;
    t->pos.vy += t->v.vy;
    t->pos.vz += t->v.vz;
    t->v.vx -= t->v.vx >> 3;
    t->v.vz -= t->v.vz >> 3;
    t->frame++;
}

/* The inner ring: 30 frames, its texture flickering between four pages. */
void lunatic_inner_ring_task(void)
{
    LunaticTask *t = (LunaticTask *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    BattleDraw *d;
    unsigned int f;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->size;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    d = DRAW;
    f = t->frame & 3;
    d->model = lunatic_inner_ring_model;
    d->flags = 0x28;
    d->shade = 0x80;
    d->clut = 0;
    d->uv = (f & 1) << 7;
    d->tpage = f >> 1 | 0x20;
    if (t->frame < 8)
        d->shade = t->frame * 16;
    else if (t->frame >= 22)
        d->shade = 0x80 - (t->frame - 22) * 16;
    lunatic_packet = (POLY_FT4 *)battle_draw_part(d, D_801517C0->ot, 12, (unsigned int *)lunatic_packet);
    if (t->frame >= 30)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

/* The outer ring: as the inner, two pages ahead. */
void lunatic_outer_ring_task(void)
{
    LunaticTask *t = (LunaticTask *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    BattleDraw *d;
    int f;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->size;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    d = DRAW;
    f = t->frame + 2;
    d->model = lunatic_outer_ring_model;
    d->flags = 0x28;
    d->shade = 0x80;
    d->clut = 0;
    d->uv = (f & 1) << 7;
    d->tpage = (f & 2) >> 1 | 0x20;
    if (t->frame < 8)
        d->shade = t->frame * 16;
    else if (t->frame >= 22)
        d->shade = 0x80 - (t->frame - 22) * 16;
    lunatic_packet = (POLY_FT4 *)battle_draw_part(d, D_801517C0->ot, 12, (unsigned int *)lunatic_packet);
    if (t->frame >= 30)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

/* A target's task: on its second frame the rings and the dust. */
void lunatic_target_task(void)
{
    LunaticTask *t;
    LunaticTask *s;
    int i;

    if (D_80062D98)
        return;
    t = (LunaticTask *)&D_80162978[D_8015169C];
    if (t->frame == 1) {
        s = (LunaticTask *)&D_80162978[battle_task_start(lunatic_inner_ring_task)];
        s->pos = t->pos;
        s->size = t->size * 0x2000 / 750;
        s = (LunaticTask *)&D_80162978[battle_task_start(lunatic_outer_ring_task)];
        s->pos = t->pos;
        s->size = t->size * 0x2000 / 350;
    }
    if (t->frame == 1) {
        s = (LunaticTask *)&D_80162978[battle_task_start(lunatic_dust_task)];
        s->pos = t->pos;
        s->size = t->size;
        s->target = t->target;
        for (i = 0; i < 100; i++)
            lunatic_dust[t->target][i].state = 0;
    }
    if (t->frame >= 40)
        t->state = -1;
    t->frame++;
}

void lunatic_main_task(void)
{
    LunaticTask *t;
    LunaticTask *s;
    int i, fade;

    if (D_80062D98)
        return;
    t = (LunaticTask *)&D_80162978[D_8015169C];
    if (!t->frame) {
        for (i = 0; i < 10; i++) {
            if ((1 << i) & lunatic_targets) {
                s = (LunaticTask *)&D_80162978[battle_task_start(lunatic_target_task)];
                battle_bone_position(i, D_801518E4[i].bone[0], &s->pos);
                s->pos.vy = 0;
                s->size = D_801518E4[i].size + 300;
                s->target = i;
            }
        }
        battle_sound(0x20, battle_pan_of_targets(lunatic_targets), 0x182);
    }
    if (t->frame < 8) {
        D_800F5B70.r = 0x48;
        D_800F5B70.g = 0x40;
        D_800F5B70.b = 0;
        fade = t->frame << 8;
    } else if (t->frame >= 32)
        fade = 0x800 - (t->frame - 32) * 256;
    else
        fade = 0x800;
    if (t->frame == 35) {
        for (i = 0; i < 10; i++) {
            if ((1 << i) & lunatic_targets)
                battle_queue_target_hit(i);
        }
    }
    if (t->frame >= 40) {
        fade = 0;
        D_800F5B70.r = D_800F5B70.g = 0;
        t->state = -1;
        battle_sound(0x20, battle_pan_of_targets(lunatic_targets), 0);
    }
    D_800F5B70.fade = fade;
    t->frame++;
}

void lunatic_begin(int targets, int attacker)
{
    int i, n;

    lunatic_flip = (int *)&D_80162978[battle_task_start(lunatic_flip_task)];
    battle_queue_tim(lunatic_texture, 0, 0, 0);
    lunatic_targets = targets;
    for (i = 0, n = 0; i < 10; i++) {
        if ((targets >> i) & 1 && ++n == 1)
            lunatic_first_target = i;
    }
    lunatic_attacker = attacker;
    battle_task_start(lunatic_main_task);
}
