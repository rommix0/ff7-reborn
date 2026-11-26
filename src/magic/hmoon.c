/* MAGIC/HMOON.BIN: 0x801B0000-0x801B11CC, then its texture, the models' sections, a sprite, a vector, and past the
 * file the packet buffers. A column of light (255 textured strips, wavy as it opens and closes) rises over the attacker
 * facing the camera while the screen fades to red; at frames 58-60 sparkles burst out round it, at 65 the targets are
 * hit. Sounds 0x128 and 0x1AA at the start. GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* The effect's tasks: the clock (size the column's height; column set once it is up), the column (size, scale) and
 * a sparkle (its speed on the ground, scale its size). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short vx, pad0E, vz, pad12;
    short size, scale;
    short pad18[2];
    short column;
} HmoonTask;

/* The column's work in the scratchpad: a strip's corners, how they wave, its grey and whether it is see-through. */
typedef struct {
    int pad0;
    long p, otz, flag;
    SVECTOR v[4];
    int amp, step, phase, grey, semi;
} HmoonWork;
#define WORK ((HmoonWork *)0x1F800000)

int OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
int SquareRoot12(int a);
int ratan2(int y, int x);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int rsin(int a);
int rcos(int a);
int rand(void);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix2(MATRIX *m0, MATRIX *m1);
long RotAverage4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                 long *p, long *flag);
void battle_queue_tim(void *tim, short page, short x, short y);
int battle_pan_of(SVECTOR *v);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);

extern BattleVec D_80158D00; /* the camera's eye */
/* BATTLE.X's screen fade: its colour and how far it fades. */
typedef struct {
    unsigned char r, g, b, pad;
    short fade;
} BattleFade;
extern BattleFade D_800F5B70;

extern unsigned char hmoon_tim[]; /* the texture (a TIM) */
extern unsigned char hmoon_sections[]; /* the models' sections, handed back to BATTLE.X */
extern BattleSpriteSet hmoon_sparkle; /* a sparkle */
extern VECTOR hmoon_facing; /* the column's facing in its model */
extern unsigned char hmoon_packets0[0xC000], hmoon_packets1[0xC000]; /* the packets of this frame and the last */
extern unsigned int *hmoon_packet; /* the next free packet */
extern int *hmoon_flip; /* the flip task's record */
extern int hmoon_targets; /* the targets */
extern int hmoon_attacker; /* the attacker */
extern VECTOR hmoon_to_camera; /* from the attacker to the camera, on the ground */
extern MATRIX hmoon_column_matrix; /* the column turned to face the camera */

void hmoon_setup(int targets, int attacker);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void hmoon_flip_task(void)
{
    hmoon_packet = !D_800F8368 ? (unsigned int *)hmoon_packets0 : (unsigned int *)hmoon_packets1;
    if (D_80162080 < 2)
        *hmoon_flip = -1;
}

void *hmoon_start(int targets, int attacker)
{
    hmoon_setup(targets, attacker);
    return hmoon_sections;
}

/* The angle from a to b, and the axis to turn about (normalised) into axis. */
int hmoon_angle_axis(VECTOR *a, VECTOR *b, VECTOR *axis)
{
    int dot = (a->vx * b->vx + a->vy * b->vy + a->vz * b->vz) >> 12;
    int angle;
    VECTOR unused;

    OuterProduct12(a, b, axis);
    angle = ratan2(SquareRoot12((axis->vx * axis->vx + axis->vy * axis->vy + axis->vz * axis->vz) >> 12), dot);
    VectorNormal(axis, axis);
    return angle;
}

/* The rotation by angle about a unit axis. */
void hmoon_axis_matrix(int angle, MATRIX *m, VECTOR *axis);

#ifdef NON_MATCHING
/* Two temporaries swap: the game keeps x in t4 and 0x1000 in t5 (a dozen forms tried). */
void hmoon_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
{
    int s = rsin(angle);
    int c = rcos(angle);
    int x = axis->vx, y = axis->vy, z = axis->vz;
    int xx = x * x >> 12, yy = y * y >> 12, zz = z * z >> 12;
    int xy, xz, yz;

    m->m[0][0] = xx + ((0x1000 - xx) * c >> 12);
    xy = (x * y >> 12) * (0x1000 - c) >> 12;
    m->m[0][1] = xy - (z * s >> 12);
    xz = (x * z >> 12) * (0x1000 - c) >> 12;
    m->m[0][2] = xz + (y * s >> 12);
    m->m[1][0] = xy + (z * s >> 12);
    m->m[1][1] = yy + ((0x1000 - yy) * c >> 12);
    yz = (y * z >> 12) * (0x1000 - c) >> 12;
    m->m[1][2] = yz - (x * s >> 12);
    m->m[2][0] = xz - (y * s >> 12);
    m->m[2][1] = yz + (x * s >> 12);
    m->m[2][2] = zz + ((0x1000 - zz) * c >> 12);
}
#else
INCLUDE_ASM("asm/magic/hmoon/nonmatchings/hmoon", hmoon_axis_matrix);
#endif

/* Moves p onto the plane through o with the unit normal n. */
void hmoon_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
{
    VECTOR d;
    int dist;

    d.vx = p->vx - o->vx;
    d.vy = p->vy - o->vy;
    d.vz = p->vz - o->vz;
    dist = (n->vx * d.vx + n->vy * d.vy + n->vz * d.vz) >> 12;
    p->vx -= dist * n->vx >> 12;
    p->vy -= dist * n->vy >> 12;
    p->vz -= dist * n->vz >> 12;
}

/* How far up from a the plane through b with the normal n is. */
short hmoon_plane_height(SVECTOR *a, SVECTOR *b, VECTOR *n)
{
    VECTOR up;
    int da, db;

    up.vx = 0;
    up.vy = -0x1000;
    up.vz = 0;
    da = a->vx * n->vx + a->vy * n->vy + a->vz * n->vz;
    db = b->vx * n->vx + b->vy * n->vy + b->vz * n->vz;
    return (db - da) / ((n->vx * up.vx + n->vy * up.vy + n->vz * up.vz) >> 12);
}

/* A sparkle flying out from the column and slowing, dimming from frame 9; 15 frames. */
void hmoon_sparkle_task(void)
{
    HmoonTask *t = (HmoonTask *)&D_80162978[D_8015169C];
    unsigned char grey;

    hmoon_sparkle.frame = t->frame;
    if (t->frame >= 9)
        grey = 0x60 - (t->frame - 9) * 16;
    else
        grey = 0x60;
    hmoon_sparkle.r = hmoon_sparkle.g = hmoon_sparkle.b = grey;
    battle_place_scaled(&t->pos, t->size, -(t->size >> 3));
    hmoon_packet = (unsigned int *)battle_draw_sprite_set(&hmoon_sparkle, D_801517C0->ot, 12, (POLY_FT4 *)hmoon_packet);
    if (t->frame >= 15)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->vx;
    t->pos.vz += t->vz;
    t->frame++;
    t->vx -= t->vx >> 3;
    t->vz -= t->vz >> 3;
}

void hmoon_draw_column(HmoonWork *w);

/* The column: 255 strips, 8 high, each a row of the texture, swayed sideways along a sine wave when the work's amp is
 * set. */
#ifdef NON_MATCHING
/* Registers: the game keeps 0x2C00FF in s7 out of the loop and so spills the left edge; this C keeps the edge in a
 * register and builds the constant each strip (uv forms, code byte forms tried). */
void hmoon_draw_column(HmoonWork *w)
{
    POLY_FT4 *p = (POLY_FT4 *)hmoon_packet;
    int phase = w->phase;
    int grey = w->grey;
    int rgb, x0, x1, sway, i, uv0, uv1;

    w->v[2].vx = w->v[1].vy = w->v[0].vy = w->v[0].vx = -0x400;
    w->v[0].vz = 0;
    w->v[1].vx = 0x400;
    w->v[1].vz = 0;
    w->v[2].vy = -0x3F8;
    w->v[2].vz = 0;
    w->v[3].vx = 0x400;
    w->v[3].vy = -0x3F8;
    w->v[3].vz = 0;
    rgb = grey << 16 | grey << 8 | grey;
    x0 = w->v[0].vx;
    x1 = w->v[1].vx;
    sway = 0;
    if (w->amp) {
        sway = rsin(phase) * w->amp >> 12;
        phase += w->step;
    }
    w->v[0].vx += sway;
    w->v[1].vx += sway;
    for (i = 0; i < 255; i++) {
        sway = 0;
        if (w->amp) {
            sway = rsin(phase) * w->amp >> 12;
            phase += w->step;
        }
        w->v[2].vx = x0 + sway;
        w->v[3].vx = x1 + sway;
        w->otz = RotAverage4(&w->v[0], &w->v[1], &w->v[2], &w->v[3], (long *)&p->x0, (long *)&p->x1, (long *)&p->x2,
                             (long *)&p->x3, &w->p, &w->flag);
        w->v[0].vx = w->v[2].vx;
        w->v[1].vx = w->v[3].vx;
        w->v[0].vy = w->v[2].vy;
        w->v[1].vy = w->v[3].vy;
        w->v[2].vy += 8;
        w->v[3].vy += 8;
        uv0 = 0x78080000 + i * 256;
        uv1 = 0x2C00FF + i * 256;
        *(unsigned int *)&p->u0 = uv0;
        *(unsigned int *)&p->u1 = uv1;
        *(unsigned int *)&p->u2 = uv0 + 0x100;
        *(unsigned int *)&p->u3 = uv1 + 0x100;
        setlen(p, 9);
        *(unsigned int *)&p->r0 = rgb;
        if (w->semi)
            p->code = 0x2E;
        else
            p->code = 0x2C;
        addPrim(&D_801517C0->ot[w->otz >> 2], p);
        p++;
    }
    hmoon_packet = (unsigned int *)p;
}
#else
INCLUDE_ASM("asm/magic/hmoon/nonmatchings/hmoon", hmoon_draw_column);
#endif

/* The column over the attacker, facing the camera: opens over 13 frames swaying, closes swaying from 49, brightens
 * over 8 and dims from 57; 65 frames. */
void hmoon_column_task(void)
{
    HmoonTask *t = (HmoonTask *)&D_80162978[D_8015169C];
    SVECTOR r, unused;
    MATRIX m;
    VECTOR scale;
    HmoonWork *w = WORK;

    r.vx = 0;
    r.vy = 0;
    r.vz = 0;
    RotMatrix(&r, &m);
    MulMatrix2(&hmoon_column_matrix, &m);
    m.t[0] = t->pos.vx - (t->size * hmoon_to_camera.vx >> 12);
    m.t[1] = t->pos.vy - (t->size * hmoon_to_camera.vy >> 12);
    m.t[2] = t->pos.vz - (t->size * hmoon_to_camera.vz >> 12);
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    w->step = 0x20;
    w->phase = t->frame << 7;
    if (t->frame < 13) {
        w->amp = rcos(t->frame * 85) * 2048 >> 12;
        w->semi = 1;
    } else if (t->frame >= 49) {
        w->amp = rsin((t->frame - 49) << 6) * 2048 >> 12;
        w->semi = 1;
    } else {
        w->amp = 0;
        w->semi = 0;
    }
    if (t->frame < 8)
        w->grey = t->frame * 12;
    else if (t->frame >= 57)
        w->grey = 0x60 - (t->frame - 57) * 12;
    else
        w->grey = 0x60;
    hmoon_draw_column(w);
    if (t->frame > 64)
        t->state = -1;
    if (D_80062D98)
        return;
    t->frame++;
}

/* The clock: turns the column to the camera each frame; the column at frame 2, 16 sparkles a frame at 58-60, the
 * screen fading to red over 8 frames and back from 62, the hit at 65; done at 70. */
void hmoon_clock_task(void)
{
    HmoonTask *t = (HmoonTask *)&D_80162978[D_8015169C];
    HmoonTask *s;
    VECTOR ground, eye, axis;
    MATRIX m;
    int i, fade, angle, speed, bit, big;

    ground.vx = D_80158D00.x - t->pos.vx;
    ground.vy = 0;
    ground.vz = D_80158D00.z - t->pos.vz;
    VectorNormal(&ground, &hmoon_to_camera);
    hmoon_axis_matrix(hmoon_angle_axis(&hmoon_facing, &hmoon_to_camera, &axis), &hmoon_column_matrix, &axis);
    eye.vx = D_80158D00.x - t->pos.vx;
    eye.vy = D_80158D00.y - t->pos.vy;
    eye.vz = D_80158D00.z - t->pos.vz;
    VectorNormal(&eye, &eye);
    hmoon_axis_matrix(hmoon_angle_axis(&hmoon_to_camera, &eye, &axis), &m, &axis);
    MulMatrix2(&m, &hmoon_column_matrix);
    if (D_80062D98)
        return;
    if (t->frame == 2) {
        t->column = 1;
        s = (HmoonTask *)&D_80162978[battle_task_start(hmoon_column_task)];
        s->pos = D_801518E4[hmoon_attacker].node.pos;
        s->pos.vy -= 0x960;
        s->size = t->size;
        s->scale = 0xC80;
    }
    if (t->frame >= 58 && t->frame < 61) {
        big = 0xC80;
        for (i = 0; i < 16; i++) {
            s = (HmoonTask *)&D_80162978[battle_task_start(hmoon_sparkle_task)];
            s->pos = D_801518E4[hmoon_attacker].node.pos;
            angle = rand() % 4096;
            speed = rand() % 80 + 200;
            s->pos.vx += rsin(angle) * speed >> 12;
            s->pos.vz += rcos(angle) * speed >> 12;
            speed = rand() % 50 + 80;
            s->vx = rsin(angle) * speed >> 12;
            s->vz = rcos(angle) * speed >> 12;
            speed = rand() % 1536 + 0xA00;
            s->size = big * speed >> 12;
        }
    }
    if (t->frame < 8) {
        D_800F5B70.r = 0x40;
        D_800F5B70.g = D_800F5B70.b = 0;
        fade = t->frame << 8;
    } else if (t->frame >= 62)
        fade = 0x800 - ((t->frame - 62) << 8);
    else
        fade = 0x800;
    if (t->frame == 65) {
        for (i = 0; i < 10; i++) {
            bit = 1 << i;
            if (hmoon_targets & bit)
                battle_queue_target_hit(i);
        }
    }
    if (t->frame >= 70) {
        fade = 0;
        D_800F5B70.r = 0;
        t->state = -1;
        battle_sound(0x28, battle_pan_of(&t->pos), 0);
    }
    D_800F5B70.fade = fade;
    t->frame++;
}

/* Runs once: the clock at the attacker's feet, the column's height by its size; its two sounds. */
void hmoon_begin_task(void)
{
    BattleTask *tasks;
    HmoonTask *t;
    int size;

    D_80162978[D_8015169C].t.state = -1;
    tasks = D_80162978;
    t = (HmoonTask *)&tasks[battle_task_start(hmoon_clock_task)];
    battle_bone_position(hmoon_attacker, D_801518E4[hmoon_attacker].bone[0], &t->pos);
    size = D_801518E4[hmoon_attacker].size + 0x180;
    if (size > 0x76C)
        size = 0x76C;
    t->size = size;
    t->column = 0;
    battle_sound(0x28, battle_pan_of(&t->pos), 0x128);
    battle_sound(0x29, battle_pan_of(&t->pos), 0x1AA);
}

void hmoon_setup(int targets, int attacker)
{
    hmoon_flip = (int *)&D_80162978[battle_task_start(hmoon_flip_task)];
    battle_queue_tim(hmoon_tim, 0, 0, 0);
    battle_task_start(hmoon_begin_task);
    hmoon_targets = targets;
    hmoon_attacker = attacker;
}
