/* MAGIC/ROLLFIRE.BIN: 0x801B0000-0x801B093C, then its texture, flipbook and a few words. Flames roll out from four
 * points in front of the attacker (bone 2) for 58 frames, two flames a frame from each, from a pool of 200 like
 * flame.c's; every target is hit at frame 50; sound 0x88 at the start, sound 0 at frame 78. GCC 2.6.3, ASPSX
 * 2.21, -G0, its divide checked (--expand-div). */

#include "magic.h"

/* A flipbook as battle_draw_sprite_set draws it (battle_scene.c's BattleSpriteSet). */
typedef struct {
    unsigned char *data;
    unsigned int rgbc;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

/* A flame of the pool: at pos + dir x sin(speed x frame / 20), risen by rise, which grows by climb, which grows by
 * pull; life frames of the flipbook. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR dir;
    short rise, climb, pull;
    short speed;
    short pad1C;
    short life;
} RollfireFlame;

typedef struct {
    short state, frame;
} RollfireTask;

/* The scratchpad as the main task uses it: a source's point and its throw, the GTE's output, the matrix. */
typedef struct {
    SVECTOR from;
    SVECTOR dir;
    VECTOR out;
    MATRIX m;
    long flag;
} RollfirePad;

VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
VECTOR *ApplyRotMatrix(SVECTOR *v0, VECTOR *v1);
int rsin(int a);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_matrix_relative(MATRIX *a, MATRIX *b, MATRIX *out);

extern unsigned char rollfire_tim[]; /* the texture (a TIM) */
extern BattleSpriteSet rollfire_sprites; /* the flame */
extern SVECTOR *rollfire_point;        /* the scratchpad: a flame's point */
extern SVECTOR rollfire_sources[4];      /* the four sources, in front of bone 2 */
extern RollfirePad *rollfire_scratch;
extern unsigned char rollfire_packets[2][0x10000]; /* past the file: the packets of this frame and the last */
extern POLY_FT4 *rollfire_packet;                  /* the next free packet */
extern int rollfire_targets;                        /* the targets */
extern int rollfire_attacker;                        /* the attacker */
extern RollfireFlame rollfire_pool[200];

void rollfire_begin(int targets, int attacker);

void rollfire_start(int targets, int attacker)
{
    rollfire_begin(targets, attacker);
}

/* Draws a flame and moves it on; it ends after its life. Below the ground it flickers back up. */
void rollfire_flame_draw(RollfireFlame *p)
{
    int s = rsin(p->speed * p->frame / 20);

    if ((rollfire_point->vy = p->pos.vy + (p->dir.vy * s >> 12) + p->rise) > 0)
        rollfire_point->vy = -rand() % 100;
    rollfire_point->vx = p->pos.vx + (p->dir.vx * s >> 12);
    rollfire_point->vz = p->pos.vz + (p->dir.vz * s >> 12);
    rollfire_sprites.frame = p->frame * 10 / p->life;
    battle_place_scaled(rollfire_point, 0x1800, -0x180);
    rollfire_packet = battle_draw_sprite_set(&rollfire_sprites, D_801517C0->ot, 12, rollfire_packet);
    if (D_80062D98)
        return;
    if (++p->frame >= p->life) {
        p->state = -1;
        return;
    }
    p->rise += p->climb;
    p->climb += p->pull;
}

/* Runs the pool; ends once it's empty and only the flip task and one other are left. */
void rollfire_pool_task(void)
{
    BattleTask *t = &D_80162978[D_8015169C];
    int i, n;

    n = 0;
    for (i = 0; i < 200; i++) {
        if (rollfire_pool[i].state != -1) {
            rollfire_flame_draw(&rollfire_pool[i]);
            n++;
        }
    }
    if (!n && D_80162080 < 3)
        t->t.state = -1;
}

void rollfire_pool_clear(void)
{
    int i;

    for (i = 199; i >= 0; i--)
        rollfire_pool[i].state = -1;
}

/* A free flame of the pool, or 0. */
RollfireFlame *rollfire_pool_take(void)
{
    int i;

    for (i = 0; i < 200; i++) {
        if (rollfire_pool[i].state == -1) {
            rollfire_pool[i].state = 0;
            rollfire_pool[i].frame = 0;
            return &rollfire_pool[i];
        }
    }
    return 0;
}

/* Starts count flames round from, thrown along dir, further as the frame swings a sine. */
void rollfire_flames(SVECTOR *from, SVECTOR *dir, int frame, int count)
{
    RollfireFlame *p;
    int i, s, reach, jitter;

    for (i = 0; i < count; i++) {
        p = rollfire_pool_take();
        p->life = rand() % 15 + 10;
        p->pos.vx = (short)(from->vx - 50) + rand() % 100;
        p->pos.vy = (short)(from->vy - 50) + rand() % 100;
        p->pos.vz = (short)(from->vz - 50) + rand() % 100;
        s = rsin((frame << 12) / 6);
        reach = (s << 10 >> 12) + (jitter = rand() % 1024 + 0xE00);
        p->dir.vx = dir->vx * reach >> 12;
        p->dir.vy = dir->vy * reach >> 12;
        p->dir.vz = dir->vz * reach >> 12;
        p->rise = 0;
        p->climb = 0x4B;
        p->pull = -(rand() % 5 + 5);
        p->speed = rand() % 128 + 0x400;
    }
}

/* 58 frames of flames from the four sources, thrown forward of bone 2; the hits at frame 50. */
void rollfire_main_task(void)
{
    RollfireTask *t = (RollfireTask *)&D_80162978[D_8015169C];
    int i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        rollfire_pool_clear();
        battle_task_start(rollfire_pool_task);
        if (!t->frame)
            battle_sound(0x20, 0x40, 0x88);
    }
    if (t->frame >= 0 && t->frame < 58) {
        battle_matrix_relative(&D_800FA63C.m, &D_801518E4[rollfire_attacker].bones[2].m, &rollfire_scratch->m);
        SetRotMatrix(&rollfire_scratch->m);
        SetTransMatrix(&rollfire_scratch->m);
        for (i = 0; i < 4; i++) {
            RotTrans(&rollfire_sources[i], &rollfire_scratch->out, &rollfire_scratch->flag);
            rollfire_scratch->from.vx = rollfire_scratch->out.vx;
            rollfire_scratch->from.vy = rollfire_scratch->out.vy;
            rollfire_scratch->from.vz = rollfire_scratch->out.vz;
            rollfire_scratch->dir.vx = rollfire_sources[i].vx << 3;
            rollfire_scratch->dir.vy = rollfire_sources[i].vy << 3;
            rollfire_scratch->dir.vz = 0x960;
            ApplyRotMatrix(&rollfire_scratch->dir, &rollfire_scratch->out);
            rollfire_scratch->dir.vx = rollfire_scratch->out.vx;
            rollfire_scratch->dir.vy = rollfire_scratch->out.vy;
            rollfire_scratch->dir.vz = rollfire_scratch->out.vz;
            rollfire_flames(&rollfire_scratch->from, &rollfire_scratch->dir, t->frame, 2);
        }
    }
    if (t->frame == 50)
        for (i = 0; i < 10; i++)
            if (rollfire_targets >> i & 1)
                battle_queue_target_hit(i);
    if (t->frame == 78) {
        battle_sound(0x20, 0x40, 0);
        t->state = -1;
    }
    t->frame++;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void rollfire_flip_task(void)
{
    RollfireTask *t = (RollfireTask *)&D_80162978[D_8015169C];

    rollfire_packet = (POLY_FT4 *)rollfire_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void rollfire_begin(int targets, int attacker)
{
    battle_queue_tim(rollfire_tim, 0, 0, 0);
    rollfire_targets = targets;
    rollfire_attacker = attacker;
    battle_task_start(rollfire_flip_task);
    battle_task_start(rollfire_main_task);
}
