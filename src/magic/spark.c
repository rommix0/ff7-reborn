/* MAGIC/SPARK.BIN: 0x801B0000-0x801B228C, then its texture, models, sprites, tables and packet buffers to 0x801E3A6C.
 * Electric sparks: for 80 frames over the targets' middle, while the scene fades dark, sparks crackle round the
 * attacker's hit bone, rings swell from it on frames 37 to 56, bolts run from it to the targets and flashes burst
 * there on frames 40 to 55, flares on 42 to 60 while the targets shake; the hit at 75. Sounds 0x183, 0x176 and 0.
 * The plane helpers are left from shared code: nothing here uses them. GCC 2.6.3, ASPSX 2.21, -G0, divides checked
 * (--expand-div). */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* BATTLE.X's screen fade: its colour and how far it fades. */
typedef struct {
    unsigned char r, g, b, pad;
    short fade;
} BattleFade;

/* The effect's own task: pos the targets' middle, raised; flashes and bolts start up to sx, sy round it. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short pad0C[6];
    short sx, sy;
    short unused;
} SparkMain;

/* A spark, a ring, a flash, a flare or a bolt. */
typedef struct {
    short state, frame;
    SVECTOR pos; /* pos.pad: a bolt's speed */
    SVECTOR dir; /* a bolt's way; dir.vx a spark's turn */
    short pad14[2];
    short size; /* a bolt's length */
    short grow; /* a spark's grey */
    short step; /* a bolt's frames */
} SparkPart;

/* A target's shake: seed's low bit picks the side, count steps each frame. */
typedef struct {
    short seed;
    short pad[2];
    short count;
} SparkShake;

#define DRAW ((BattleDraw *)0x1F800000)

MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *RotMatrixZYX(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix2(MATRIX *m0, MATRIX *m1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1);
int OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int SquareRoot12(int a);
int SquareRoot0(int a);
int ratan2(int y, int x);
int rsin(int a);
int rcos(int a);
long RotAverage3(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, long *sxy0, long *sxy1, long *sxy2, long *p, long *flag);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
MATRIX *battle_place_under_camera(SVECTOR *pos, int dist, MATRIX *m);
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
int battle_pan_of(SVECTOR *v);

extern BattleFade D_800F5B70;
extern BattleVec D_80158D00; /* the camera's eye */

extern unsigned char spark_tim[]; /* the texture (a TIM) */
extern unsigned char spark_ring_model[]; /* the ring */
extern unsigned char spark_flare_model[]; /* the flare */
extern VECTOR spark_ahead; /* ahead: 0, 0, -1 */
extern VECTOR spark_up; /* up: 0, -1, 0 */
extern int spark_flare_sizes[5]; /* the flare's sizes by frame */
extern BattleSpriteSet spark_flash_sprites; /* a flash, growing */
extern BattleSpriteSet spark_flash_end_sprites; /* and dying */
extern BattleSpriteSet spark_spark_sprites; /* a spark */
extern BattleSpriteSet spark_big_spark_sprites; /* a bigger spark */
extern unsigned char spark_packets0[0xC000], spark_packets1[0xC000]; /* the packets of this frame and the last */
extern void *spark_packet; /* the next free packet */
extern int *spark_flip; /* the flip task's record */
extern int spark_targets; /* the targets */
extern int spark_attacker; /* the attacker */
extern SVECTOR spark_bone; /* the attacker's hit bone; .pad its size */
extern SVECTOR spark_target_places[10]; /* the targets' places before the shake */
extern SparkShake spark_shakes[10];

void spark_begin(int targets, int attacker);
int spark_turn_between(VECTOR *a, VECTOR *b, VECTOR *axis);
void spark_axis_matrix(int angle, MATRIX *m, VECTOR *axis);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void spark_flip_task(void)
{
    spark_packet = !D_800F8368 ? spark_packets0 : spark_packets1;
    if (D_80162080 < 2)
        *spark_flip = -1;
}

int spark_start(int targets, int attacker)
{
    spark_begin(targets, attacker);
    return 0;
}

/* The turn from a to b: their cross product, normalised into axis, and the angle between them. */
int spark_turn_between(VECTOR *a, VECTOR *b, VECTOR *axis)
{
    VECTOR unused; /* the game's frame has room for one */
    int dot = (a->vx * b->vx + a->vy * b->vy + a->vz * b->vz) >> 12;
    int angle;

    OuterProduct12(a, b, axis);
    angle = ratan2(SquareRoot12((axis->vx * axis->vx + axis->vy * axis->vy + axis->vz * axis->vz) >> 12), dot);
    VectorNormal(axis, axis);
    return angle;
}

/* The matrix turning by angle round axis. */
#ifdef NON_MATCHING
/* Register allocation only: x and the constant 0x1000 swap t4 and t5 (as brizag2.c's twin). */
void spark_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
{
    int s = rsin(angle);
    int c = rcos(angle);
    int x = axis->vx;
    int y = axis->vy;
    int z = axis->vz;
    int xx = x * x >> 12;
    int yy = y * y >> 12;
    int zz = z * z >> 12;
    m->m[0][0] = xx + ((0x1000 - xx) * c >> 12);
    m->m[0][1] = ((x * y >> 12) * (0x1000 - c) >> 12) - (z * s >> 12);
    m->m[0][2] = ((x * z >> 12) * (0x1000 - c) >> 12) + (y * s >> 12);
    m->m[1][0] = ((x * y >> 12) * (0x1000 - c) >> 12) + (z * s >> 12);
    m->m[1][1] = yy + ((0x1000 - yy) * c >> 12);
    m->m[1][2] = ((y * z >> 12) * (0x1000 - c) >> 12) - (x * s >> 12);
    m->m[2][0] = ((x * z >> 12) * (0x1000 - c) >> 12) - (y * s >> 12);
    m->m[2][1] = ((y * z >> 12) * (0x1000 - c) >> 12) + (x * s >> 12);
    m->m[2][2] = zz + ((0x1000 - zz) * c >> 12);
}
#else
INCLUDE_ASM("asm/magic/spark/nonmatchings/spark", spark_axis_matrix);
#endif

/* Moves p onto the plane through o with normal n. */
void spark_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
{
    VECTOR d;
    int dot;

    d.vx = p->vx - o->vx;
    d.vy = p->vy - o->vy;
    d.vz = p->vz - o->vz;
    dot = (n->vx * d.vx + n->vy * d.vy + n->vz * d.vz) >> 12;
    p->vx -= dot * n->vx >> 12;
    p->vy -= dot * n->vy >> 12;
    p->vz -= dot * n->vz >> 12;
}

/* How far below a, along up, the plane through b with normal n is. */
short spark_plane_drop(SVECTOR *a, SVECTOR *b, VECTOR *n)
{
    VECTOR up;
    int da, db;

    up.vx = 0;
    up.vy = -0x1000;
    up.vz = 0;
    da = a->vx * n->vx + a->vy * n->vy + a->vz * n->vz;
    db = b->vx * n->vx + b->vy * n->vy + b->vz * n->vz;
    return (db - da) / ((up.vx * n->vx + up.vy * n->vy + up.vz * n->vz) >> 12);
}

/* A flare by a target: its size from the table over 4 frames. */
void spark_flare_task(void)
{
    SparkPart *t = (SparkPart *)&D_80162978[D_8015169C];
    int s = t->size * spark_flare_sizes[t->step];

    battle_place_scaled(&t->pos, (short)(s >> 12), -(s >> 16));
    DRAW->model = spark_flare_model;
    DRAW->flags = 0x88;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    spark_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, spark_packet);
    if (t->frame >= 4)
        t->state = -1;
    if (D_80062D98)
        return;
    t->step++;
    t->frame++;
}

/* A ring swelling from the attacker's hit bone, slowing, fading from frame 4; 8 frames. */
void spark_ring_task(void)
{
    SparkPart *t = (SparkPart *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, t->size, -(t->size >> 2));
    DRAW->model = spark_ring_model;
    DRAW->flags = 0x88;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    if (t->frame >= 4)
        DRAW->shade = (t->frame - 4) * 1024;
    SetFarColor(0, 0, 0);
    spark_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, spark_packet);
    if (t->frame >= 8)
        t->state = -1;
    if (D_80062D98)
        return;
    t->size += t->grow;
    t->frame++;
    t->grow -= t->grow / 3;
}

/* A bolt: a shaded triangle from the attacker's hit bone to its tip, which runs on at its speed, wandering; it grows
 * for half its frames, then shrinks. */
void spark_bolt_task(void)
{
    SparkPart *t = (SparkPart *)&D_80162978[D_8015169C];
    SVECTOR end;
    VECTOR from;
    MATRIX m;
    long p, flag;
    POLY_G3 *g;
    int z, n;

    end = t->pos;
    n = t->size;
    end.vx += n * t->dir.vx >> 12;
    end.vy += n * t->dir.vy >> 12;
    end.vz += n * t->dir.vz >> 12;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    g = spark_packet;
    z = RotAverage3(&spark_bone, &end, &t->pos, (long *)&g->x0, (long *)&g->x1, (long *)&g->x2, &p, &flag);
    if (z > 0) {
        *(unsigned int *)&g->r0 = 0xA0A0A0;
        *(unsigned int *)&g->r2 = *(unsigned int *)&g->r1 = 0x40404;
        setlen(g, 6);
        g->code = 0x32;
        addPrim(&D_801517C0->ot[z >> 2], g);
        g++;
    }
    spark_packet = g;
    if (t->frame >= t->step)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame < t->step >> 1)
        t->size += t->grow;
    else
        t->size -= t->grow;
    from.vx = t->pos.vx - spark_bone.vx;
    from.vy = t->pos.vy - spark_bone.vy;
    from.vz = t->pos.vz - spark_bone.vz;
    VectorNormal(&from, &from);
    n = t->pos.pad;
    t->pos.vx += n * t->dir.vx >> 12;
    t->pos.vy += n * t->dir.vy >> 12;
    t->pos.vz += n * t->dir.vz >> 12;
    spark_axis_matrix(rand() % 50 + 24, &m, &from);
    ApplyMatrixSV(&m, &t->dir, &t->dir);
    t->frame++;
}

/* A flash between the attacker's hit bone and its place: stood up along the line, turned to face the camera,
 * stretched to the length; growing 4 frames, dying 4. */
void spark_flash_task(void);

#ifdef NON_MATCHING
/* The game keeps the attacker bone's address in a register for every field; this C folds it, which reorders the
 * dot product. */
void spark_flash_task(void)
{
    SparkPart *t = (SparkPart *)&D_80162978[D_8015169C];
    SVECTOR *from = &spark_bone;
    SVECTOR rot, at;
    MATRIX m, turn;
    VECTOR scale, flat, to, eye, d;
    int len, angle;

    flat.vx = t->pos.vx - from->vx;
    flat.vy = 0;
    flat.vz = t->pos.vz - from->vz;
    len = VectorNormal(&flat, &flat);
    spark_axis_matrix(spark_turn_between(&spark_ahead, &flat, &to), &turn, &to);
    to.vx = t->pos.vx - from->vx;
    to.vy = t->pos.vy - from->vy;
    to.vz = t->pos.vz - from->vz;
    VectorNormal(&to, &to);
    spark_axis_matrix(spark_turn_between(&flat, &to, &eye), &m, &eye);
    MulMatrix2(&m, &turn);
    d.vx = t->pos.vx - from->vx;
    eye.vx = D_80158D00.x - from->vx;
    d.vy = t->pos.vy - from->vy;
    eye.vy = D_80158D00.y - from->vy;
    d.vz = t->pos.vz - from->vz;
    eye.vz = D_80158D00.z - from->vz;
    angle = (d.vx * eye.vx + d.vy * eye.vy + d.vz * eye.vz) >> 12;
    at = *from;
    at.vx += angle * to.vx >> 12;
    eye.vx = D_80158D00.x - at.vx;
    at.vy += angle * to.vy >> 12;
    eye.vy = D_80158D00.y - at.vy;
    at.vz += angle * to.vz >> 12;
    eye.vz = D_80158D00.z - at.vz;
    VectorNormal(&eye, &eye);
    angle = spark_turn_between(&spark_up, &eye, &d);
    OuterProduct12(&to, &eye, &d);
    if (d.vy > 0)
        angle = -angle;
    rot.vx = 0x400;
    rot.vy = 0;
    rot.vz = angle;
    RotMatrixZYX(&rot, &m);
    m.t[0] = from->vx;
    m.t[1] = from->vy;
    m.t[2] = from->vz;
    MulMatrix2(&turn, &m);
    len = SquareRoot0(len) * 2;
    scale.vy = len + len / 3;
    scale.vx = scale.vz = t->size;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    if (t->frame < 4) {
        spark_flash_sprites.frame = t->frame;
        spark_packet = battle_draw_sprite_set(&spark_flash_sprites, D_801517C0->ot, 12, spark_packet);
    } else {
        spark_flash_end_sprites.frame = t->frame - 4;
        spark_packet = battle_draw_sprite_set(&spark_flash_end_sprites, D_801517C0->ot, 12, spark_packet);
    }
    if (t->frame >= 8)
        t->state = -1;
    if (D_80062D98)
        return;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/spark/nonmatchings/spark", spark_flash_task);
#endif

/* A spark at the attacker's hit bone, 3 frames, maybe turned over. */
void spark_spark_task(void)
{
    SparkPart *t = (SparkPart *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    spark_spark_sprites.frame = t->frame;
    spark_spark_sprites.r = spark_spark_sprites.g = spark_spark_sprites.b = t->grow;
    rot.vx = 0;
    rot.vy = t->dir.vx;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    scale.vx = scale.vy = scale.vz = t->size;
    ScaleMatrix(&m, &scale);
    battle_place_under_camera(&t->pos, -(t->size >> 1), &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    spark_packet = battle_draw_sprite_set(&spark_spark_sprites, D_801517C0->ot, 12, spark_packet);
    if (t->frame >= 3)
        t->state = -1;
    if (D_80062D98)
        return;
    t->frame++;
}

/* A bigger spark round the attacker's hit bone, 7 frames. */
void spark_big_spark_task(void)
{
    SparkPart *t = (SparkPart *)&D_80162978[D_8015169C];

    spark_big_spark_sprites.frame = t->frame;
    spark_big_spark_sprites.r = spark_big_spark_sprites.g = spark_big_spark_sprites.b = t->grow;
    battle_place_scaled(&t->pos, t->size, -(t->size >> 2));
    spark_packet = battle_draw_sprite_set(&spark_big_spark_sprites, D_801517C0->ot, 12, spark_packet);
    if (t->frame >= 7)
        t->state = -1;
    if (D_80062D98)
        return;
    t->frame++;
}

/* count sparks round the attacker's hit bone, within its size, and half as many bigger ones a little further out;
 * all sized by it. */
void spark_sparks(SparkMain *unused, int count)
{
    SparkPart *n;
    int i, size, range, small, big;

    battle_bone_position(spark_attacker, D_801518E4[spark_attacker].bone[0], &spark_bone);
    spark_bone.pad = D_801518E4[spark_attacker].size;
    size = spark_bone.pad;
    small = (size << 12) / 430;
    big = (size << 12) / 350;
    range = size * 2;
    for (i = 0; i < count; i++) {
        n = (SparkPart *)&D_80162978[battle_task_start(spark_spark_task)];
        n->pos = spark_bone;
        n->pos.vx += rand() % range - size;
        n->pos.vy += rand() % range - size;
        n->pos.vz += rand() % range - size;
        n->dir.vx = rand() % 2 * 0x800;
        n->size = small * (rand() % 3584 + 0x500) >> 12;
        n->grow = rand() % 64 + 0x50;
    }
    size += 0x90;
    range = size * 2;
    for (i = 0; i < count >> 1; i++) {
        n = (SparkPart *)&D_80162978[battle_task_start(spark_big_spark_task)];
        n->pos = spark_bone;
        n->pos.vx += rand() % range - size;
        n->pos.vy += rand() % range - size;
        n->pos.vz += rand() % range - size;
        n->size = big * (rand() % 3072 + 0x500) >> 12;
        n->grow = rand() % 80 + 0x40;
    }
}

/* The effect's timeline, 80 frames. */
void spark_main_task(void);

#ifdef NON_MATCHING
/* Register allocation: the game keeps the spread and its doubles in other saved registers and multiplies the
 * flashes' size by 0x1800 in a register. */
void spark_main_task(void)
{
    SparkMain *t;
    SparkPart *n;
    VECTOR to, axis;
    MATRIX m;
    int i, x, y, d, fade;

    if (D_80062D98)
        return;
    t = (SparkMain *)&D_80162978[D_8015169C];
    if (t->frame < 16) {
        if (t->frame % 3 == 1)
            spark_sparks(t, 1);
    } else if (t->frame < 25) {
        if (t->frame & 1)
            spark_sparks(t, 1);
    } else if (t->frame < 38)
        spark_sparks(t, 1);
    else if (t->frame < 63)
        spark_sparks(t, 2);
    else if (t->frame < 65)
        spark_sparks(t, 1);
    else if (t->frame < 80) {
        if (t->frame & 1)
            spark_sparks(t, 1);
    } else if (t->frame % 3 == 1)
        spark_sparks(t, 1);
    if (t->frame == 6)
        battle_sound(0x28, battle_pan_of(&spark_bone), 0x183);
    else if (t->frame == 38)
        battle_sound(0x29, 0x40, 0x176);
    else if (t->frame == 65)
        battle_sound(0x28, battle_pan_of(&spark_bone), 0);
    if (t->frame >= 37 && t->frame < 57 && t->frame + 1 == (i = (t->frame + 1) / 4) * 4) {
        n = (SparkPart *)&D_80162978[battle_task_start(spark_ring_task)];
        n->pos = spark_bone;
        n->size = 0;
        n->grow = (spark_bone.pad << 12) / 900;
    }
    if (t->frame >= 40 && t->frame < 56) {
        x = t->sx;
        y = t->sy;
        n = (SparkPart *)&D_80162978[battle_task_start(spark_flash_task)];
        n->pos = t->pos;
        n->pos.vx += rand() % (x * 2) - x;
        n->pos.vy += rand() % (y * 2) - y;
        x = x / 3 * 2;
        n->pos.vz += rand() % (x * 2) - x;
        n->size = (rand() % 4608 + 0xE00) * 0x1800 >> 12;
    }
    if (t->frame >= 40 && t->frame < 56) {
        x = t->sx;
        y = t->sy;
        n = (SparkPart *)&D_80162978[battle_task_start(spark_bolt_task)];
        n->pos = t->pos;
        n->pos.vx += rand() % (x * 2) - x;
        n->pos.vy += rand() % (y * 2) - y;
        x = x / 3 * 2;
        n->pos.vz += rand() % (x * 2) - x;
        n->pos.pad = rand() % 32 + 16;
        to.vx = n->pos.vx - spark_bone.vx;
        to.vy = n->pos.vy - spark_bone.vy;
        to.vz = n->pos.vz - spark_bone.vz;
        x = SquareRoot0(VectorNormal(&to, &to)) / 3;
        n->pos.vx += x * to.vx >> 12;
        n->pos.vy += x * to.vy >> 12;
        n->pos.vz += x * to.vz >> 12;
        n->size = 8;
        n->grow = (rand() % 420 + 240) * 2;
        to.vx = -n->pos.vy - n->pos.vz;
        to.vy = n->pos.vx - n->pos.vz;
        to.vz = n->pos.vx + n->pos.vy;
        VectorNormal(&to, &to);
        /* The game turns about an axis it never sets. */
        spark_axis_matrix(rand() % 4096, &m, &axis);
        ApplyMatrixLV(&m, &to, &to);
        n->dir.vx = to.vx;
        n->dir.vy = to.vy;
        n->dir.vz = to.vz;
        n->step = rand() % 8 + 10;
        n->grow /= n->step;
    }
    if (t->frame >= 42 && t->frame < 61) {
        x = t->sx;
        y = t->sy;
        for (i = 0; i < 2; i++) {
            n = (SparkPart *)&D_80162978[battle_task_start(spark_flare_task)];
            n->pos = t->pos;
            n->pos.vx += rand() % (x * 2) - x;
            n->pos.vy += rand() % (y * 2) - y;
            n->pos.vz += rand() % (x * 2) - x;
            n->step = 0;
            n->size = 0x1CCC * (rand() % 4096 + 0x200) >> 12;
        }
        for (i = 0; i < 10; i++) {
            if (spark_targets & 1 << i) {
                d = 32;
                if (!(spark_shakes[i].count & 1))
                    d = -d;
                if (spark_shakes[i].seed & 1)
                    d = -d;
                D_801518E4[i].node.pos.vx = spark_target_places[i].vx + d;
                spark_shakes[i].count++;
            }
        }
    }
    if (t->frame < 8) {
        D_800F5B70.r = D_800F5B70.g = D_800F5B70.b = 0;
        fade = t->frame * 320;
    } else if (t->frame < 72)
        fade = 0xA00;
    else
        fade = 0xA00 - (t->frame - 72) * 320;
    if (t->frame == 75) {
        for (i = 0; i < 10; i++) {
            if (spark_targets & 1 << i)
                battle_queue_target_hit(i);
        }
    }
    if (t->frame >= 80) {
        for (i = 0; i < 10; i++) {
            if (spark_targets & 1 << i)
                D_801518E4[i].node.pos = spark_target_places[i];
        }
        fade = 0;
        t->state = -1;
    }
    D_800F5B70.fade = fade;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/spark/nonmatchings/spark", spark_main_task);
#endif

/* Runs once: notes the attacker's hit bone and size and where the targets stand, and starts the timeline over their
 * middle. */
void spark_begin_task(void)
{
    BattleTask *tasks;
    SparkMain *t;
    int i, bit;

    D_80162978[D_8015169C].t.state = -1;
    battle_bone_position(spark_attacker, D_801518E4[spark_attacker].bone[0], &spark_bone);
    spark_bone.pad = D_801518E4[spark_attacker].size;
    tasks = D_80162978;
    t = (SparkMain *)&tasks[battle_task_start(spark_main_task)];
    battle_targets_middle(spark_targets, &t->pos);
    t->pos.vy = -0x360;
    t->sx = 0xD80;
    t->sy = 0x5A0;
    t->unused = 0;
    for (i = 0; i < 10; i++) {
        bit = 1 << i;
        if (spark_targets & bit) {
            spark_target_places[i] = D_801518E4[i].node.pos;
            spark_shakes[i].seed = rand();
            spark_shakes[i].count = 0;
        }
    }
}

void spark_begin(int targets, int attacker)
{
    spark_flip = (int *)&D_80162978[battle_task_start(spark_flip_task)];
    battle_queue_tim(spark_tim, 0, 0, 0);
    battle_task_start(spark_begin_task);
    spark_targets = targets;
    spark_attacker = attacker;
}
