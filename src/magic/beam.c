/* MAGIC/BEAM.BIN: 0x801B0000-0x801B1630, then its texture, sprites and models. Two entries, the beam white or gold.
 * A glow swells at the attacker's bone 0, a beam (a model stretched from the attacker to the first target, turned
 * about its length to face the camera) shoots across from frame 6, stars burst at the target at 16 and sparks fly
 * from it at 18-21; sound 0x241 at the attacker, 0x1D2 at the target, the hit at frame 26. GCC 2.6.3, ASPSX 2.21 with
 * --expand-div (its divides by a variable check), -G0. */

#include "magic.h"

/* The sprite sets battle_draw_sprite_set draws (battle_scene.c's). */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned int rgbc;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

/* One with its grey set byte by byte. */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned char r, g, b, code;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BeamSprites;

POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void battle_queue_tim(void *tim, short page, short x, short y);
int battle_pan_of(SVECTOR *v);
int rsin(int a);
int rcos(int a);
int ratan2(int y, int x);
int SquareRoot0(int a);
int SquareRoot12(int a);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix2(MATRIX *m0, MATRIX *m1);

extern BattleVec D_80158D00; /* BATTLE.X's: the camera's place */

/* A sprite at pos, or a model at the attacker: its size (shrinking by step while it is the glow) and the frames to
 * wait before it shows. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short scale, step;
    short pad10[2];
    short delay;
} BeamSprite;

/* A spark flying off the target. */
typedef struct {
    short state, frame;
    SVECTOR pos, vel;
    short scale;
} BeamSpark;

extern unsigned char beam_texture[]; /* the texture */
extern unsigned char beam_ray_model[], beam_ray_gold_model[]; /* the beam, white and gold */
extern unsigned char beam_glow_model[], beam_glow_gold_model[]; /* the glow, white and gold */
extern VECTOR beam_up; /* up */
extern VECTOR beam_length; /* the beam model's length */
extern BeamSprites beam_spark; /* a spark */
extern BeamSprites beam_star; /* a star */
extern unsigned char beam_packets0[0xC000], beam_packets1[0xC000]; /* the packets of the two frames */
extern void *beam_packet; /* the next free packet */
extern int *beam_flip; /* the packet task's record: -1 into its first word ends it */
extern int beam_targets; /* the targets */
extern int beam_target; /* the first target */
extern int beam_attacker; /* the attacker */
extern SVECTOR beam_target_pos; /* the target's bone 0; pad its size + 256 */
extern SVECTOR beam_attacker_pos; /* the attacker's; pad its size + 256 */
extern VECTOR beam_dir; /* from the attacker to the target, unit */
extern int beam_gold; /* gold */

void beam_axis_matrix(int angle, MATRIX *m, VECTOR *axis);
void beam_begin(int targets, int attacker);

/* Points at this frame's packets; ends when it's the last task running. */
void beam_flip_task(void)
{
    beam_packet = !D_800F8368 ? beam_packets0 : beam_packets1;
    if (D_80162080 < 2)
        *beam_flip = -1;
}

void beam_start(int targets, int attacker)
{
    beam_gold = 0;
    beam_begin(targets, attacker);
}

void beam_start_gold(int targets, int attacker)
{
    beam_gold = 1;
    beam_begin(targets, attacker);
}

/* The turn from a to b: their cross product, normalised into axis, and the angle between them. */
int beam_turn_between(VECTOR *a, VECTOR *b, VECTOR *axis)
{
    VECTOR unused;
    int dot = (a->vx * b->vx + a->vy * b->vy + a->vz * b->vz) >> 12;
    int angle;

    OuterProduct12(a, b, axis);
    angle = ratan2(SquareRoot12((axis->vx * axis->vx + axis->vy * axis->vy + axis->vz * axis->vz) >> 12), dot);
    VectorNormal(axis, axis);
    return angle;
}

/* Two registers: the game has y x y in t0 and 0x1000 in t1, this C the other way round. */
#ifdef NON_MATCHING
/* The matrix turning by angle round axis. */
void beam_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
{
    int s = rsin(angle);
    int c = rcos(angle);
    int x = axis->vx, y = axis->vy, z = axis->vz;
    int xx = x * x >> 12, yy = y * y >> 12, zz = z * z >> 12;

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
INCLUDE_ASM("asm/magic/beam/nonmatchings/beam", beam_axis_matrix);
#endif

/* Moves p onto the plane through o with normal n. */
void beam_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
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
short beam_plane_drop(SVECTOR *a, SVECTOR *b, VECTOR *n)
{
    VECTOR up;
    int da, db, d;

    up.vx = 0;
    up.vy = -0x1000;
    up.vz = 0;
    da = a->vx * n->vx + a->vy * n->vy + a->vz * n->vz;
    db = b->vx * n->vx + b->vy * n->vy + b->vz * n->vz;
    d = (up.vx * n->vx + up.vy * n->vy + up.vz * n->vz) >> 12;
    return (db - da) / d;
}

void beam_spark_task(void)
{
    BeamSpark *t = (BeamSpark *)&D_80162978[D_8015169C];
    int grey;

    if (t->frame >= 10)
        grey = -0x80 - (t->frame - 10) * 21;
    else
        grey = 0x80;
    beam_spark.r = beam_spark.g = beam_spark.b = grey;
    battle_place_scaled(&t->pos, t->scale, -(t->scale >> 3));
    beam_packet = battle_draw_sprite_set((BattleSpriteSet *)&beam_spark, D_801517C0->ot, 12, beam_packet);
    if (t->frame >= 16)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    t->vel.vx -= t->vel.vx >> 3;
    t->vel.vy += t->vel.vy >> 3;
    t->vel.vz -= t->vel.vz >> 3;
    t->frame++;
}

void beam_star_task(void)
{
    BeamSprite *t = (BeamSprite *)&D_80162978[D_8015169C];

    if (t->delay > 0) {
        if (!D_80062D98)
            t->delay--;
        return;
    }
    if (beam_gold) {
        beam_star.r = 0x80;
        beam_star.g = 0x70;
        beam_star.b = 0x20;
    } else {
        beam_star.r = 0x80;
        beam_star.g = 0x80;
        beam_star.b = 0x80;
    }
    beam_star.frame = t->frame;
    battle_place_scaled(&t->pos, t->scale, -(t->scale >> 3));
    beam_packet = battle_draw_sprite_set((BattleSpriteSet *)&beam_star, D_801517C0->ot, 12, beam_packet);
    if (t->frame >= 15)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

/* The beam: the model's length along the attacker-target line, the model turned about it to face the camera. */
void beam_ray_task(void)
{
    SVECTOR rot, p;
    MATRIX m, turn;
    VECTOR scale, flat, dir, c, e;
    BeamSprite *t;
    BattleDraw *d = (BattleDraw *)0x1F800000; /* the scratchpad */
    int angle, len;

    flat.vx = beam_target_pos.vx - beam_attacker_pos.vx;
    flat.vy = 0;
    flat.vz = beam_target_pos.vz - beam_attacker_pos.vz;
    t = (BeamSprite *)&D_80162978[D_8015169C];
    VectorNormal(&flat, &flat);
    beam_axis_matrix(beam_turn_between(&beam_length, &flat, &dir), &turn, &dir);
    dir.vx = beam_target_pos.vx - beam_attacker_pos.vx;
    dir.vy = beam_target_pos.vy - beam_attacker_pos.vy;
    dir.vz = beam_target_pos.vz - beam_attacker_pos.vz;
    len = VectorNormal(&dir, &dir);
    beam_axis_matrix(beam_turn_between(&flat, &dir, &c), &m, &c);
    MulMatrix2(&m, &turn);
    e.vx = beam_target_pos.vx - beam_attacker_pos.vx;
    e.vy = beam_target_pos.vy - beam_attacker_pos.vy;
    e.vz = beam_target_pos.vz - beam_attacker_pos.vz;
    c.vx = D_80158D00.x - beam_attacker_pos.vx;
    c.vy = D_80158D00.y - beam_attacker_pos.vy;
    c.vz = D_80158D00.z - beam_attacker_pos.vz;
    angle = (e.vx * c.vx + e.vy * c.vy + e.vz * c.vz) >> 12;
    p = beam_attacker_pos;
    p.vx += angle * dir.vx >> 12;
    p.vy += angle * dir.vy >> 12;
    p.vz += angle * dir.vz >> 12;
    c.vx = D_80158D00.x - p.vx;
    c.vy = D_80158D00.y - p.vy;
    c.vz = D_80158D00.z - p.vz;
    VectorNormal(&c, &c);
    angle = beam_turn_between(&beam_up, &c, &e);
    OuterProduct12(&dir, &c, &e);
    if (e.vy > 0)
        angle = -angle;
    rot.vx = angle;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = beam_attacker_pos.vx;
    m.t[1] = beam_attacker_pos.vy;
    m.t[2] = beam_attacker_pos.vz;
    MulMatrix2(&turn, &m);
    angle = (SquareRoot0(len) << 12) / 1525;
    if (t->frame < 3)
        angle = angle / 3 * t->frame;
    scale.vx = angle;
    scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    d->model = beam_gold ? beam_ray_gold_model : beam_ray_model;
    d->flags = 0x88;
    d->uv = 0;
    d->shade = 0;
    d->tpage = 0;
    d->clut = 0;
    if (t->frame >= 4)
        d->shade = (t->frame - 4) * 682;
    SetFarColor(0, 0, 0);
    beam_packet = battle_draw_part(d, D_801517C0->ot, 12, beam_packet);
    if (t->frame >= 10)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

/* The glow at the attacker: shrinks for 6 frames, fades in and out. */
void beam_glow_task(void)
{
    BeamSprite *t = (BeamSprite *)&D_80162978[D_8015169C];
    BattleDraw *d = (BattleDraw *)0x1F800000;
    long unused[18]; /* takes 72 bytes of the game's frame */

    battle_place_scaled(&beam_attacker_pos, t->scale, -(t->scale >> 3));
    d->model = beam_gold ? beam_glow_gold_model : beam_glow_model;
    d->flags = 0x88;
    d->uv = 0;
    d->shade = 0;
    d->tpage = 0;
    d->clut = 0;
    if (t->frame < 6)
        d->shade = 0x1000 - t->frame * 682;
    else if (t->frame >= 10)
        d->shade = (t->frame - 10) * 682;
    SetFarColor(0, 0, 0);
    beam_packet = battle_draw_part(d, D_801517C0->ot, 12, beam_packet);
    if (t->frame >= 16)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame < 6) {
        t->scale -= t->step;
        t->step -= t->step / 9;
    }
    t->frame++;
}

void beam_main_task(void)
{
    BattleTask *t;
    BeamSprite *n;
    BeamSpark *k;
    int i, a, r, size;

    battle_bone_position(beam_attacker, D_801518E4[beam_attacker].bone[0], &beam_attacker_pos);
    beam_attacker_pos.pad = D_801518E4[beam_attacker].size + 0x100;
    beam_dir.vx = beam_target_pos.vx - beam_attacker_pos.vx;
    beam_dir.vy = beam_target_pos.vy - beam_attacker_pos.vy;
    beam_dir.vz = beam_target_pos.vz - beam_attacker_pos.vz;
    VectorNormal(&beam_dir, &beam_dir);
    if (D_80062D98)
        return;
    t = &D_80162978[D_8015169C];
    if (t->t.x2 == 1) {
        n = (BeamSprite *)&D_80162978[battle_task_start(beam_glow_task)];
        n->scale = 0x6000;
        n->step = 0x1333;
    }
    if (t->t.x2 == 6) {
        n = (BeamSprite *)&D_80162978[battle_task_start(beam_ray_task)];
        n->scale = 0x666;
    }
    if (t->t.x2 == 16) {
        size = 0x2440;
        for (i = 0; i < 3; i++) {
            n = (BeamSprite *)&D_80162978[battle_task_start(beam_star_task)];
            n->pos = beam_target_pos;
            n->pos.vx += 400 - rand() % 800;
            n->pos.vy += 400 - rand() % 800;
            n->pos.vz += 400 - rand() % 800;
            a = rand() % 2560 + 0xC00;
            n->scale = size * a >> 12;
            n->delay = rand() % 6;
        }
    }
    if (t->t.x2 >= 18 && t->t.x2 <= 21) {
        size = 0x666;
        for (i = 0; i < 10; i++) {
            k = (BeamSpark *)&D_80162978[battle_task_start(beam_spark_task)];
            a = rand() % 4096;
            r = (beam_target_pos.pad >> 1) + rand() % 100;
            k->pos.vx = beam_target_pos.vx + (rcos(a) * r >> 12);
            k->pos.vy = beam_target_pos.vy + (rand() % 180 + 30);
            k->pos.vz = beam_target_pos.vz + (rsin(a) * r >> 12);
            r = rand() % 180 + 50;
            k->vel.vx = rcos(a) * r >> 12;
            k->vel.vy = -(rand() % 60 + 20);
            k->vel.vz = rsin(a) * r >> 12;
            a = rand() % 2560 + 0x800;
            k->scale = size * a >> 12;
        }
    }
    if (t->t.x2 == 7)
        battle_sound(0x20, battle_pan_of(&beam_attacker_pos), 0x241);
    if (t->t.x2 == 16)
        battle_sound(0x21, battle_pan_of(&beam_target_pos), 0x1D2, 0x1D2);
    if (t->t.x2 == 26)
        battle_queue_target_hit(beam_target);
    if (t->t.x2 >= 40)
        t->t.state = -1;
    t->t.x2++;
}

void beam_aim_task(void)
{
    SVECTOR unused; /* takes 8 bytes of the game's frame */

    D_80162978[D_8015169C].t.state = -1;
    D_80162978[battle_task_start(beam_main_task)].s.x14 = 0;
    battle_bone_position(beam_target, D_801518E4[beam_target].bone[0], &beam_target_pos);
    beam_target_pos.pad = D_801518E4[beam_target].size + 0x100;
}

void beam_begin(int targets, int attacker)
{
    int i, n;

    beam_flip = (int *)&D_80162978[battle_task_start(beam_flip_task)];
    battle_queue_tim(beam_texture, 0, 0, 0);
    battle_task_start(beam_aim_task);
    beam_targets = targets;
    for (i = 0, n = 0; i < 10; i++) {
        if (targets >> i & 1 && ++n == 1)
            beam_target = i;
    }
    beam_attacker = attacker;
}
