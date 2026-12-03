/* MAGIC/TOYBOX.BIN, the toy box (four variants, an entry each): 0x801B0000-0x801B1638, then its texture, models,
 * sprites, the two packet buffers and its globals to 0x801D9A4C. Its texture is queued; variant 0 swings a model down
 * from the attacker's side onto the targets' middle and throws up 12 puffs of dust a frame for frames 14-17 (sound
 * 0xA4); variants 1-3 drop one of three spinning models on the middle while 12 sparkles a frame burst along the ground
 * for frames 6-9 (sounds 0x85, then 0xA6 as it lands). The targets are hit on frame 16. The turn, plane and axis
 * helpers are left from shared code; only the turn is used. GCC 2.6.3, ASPSX 2.21, -G0, divides checked
 * (--expand-div). */

#include "magic.h"

/* A sprite as battle_draw_sprite draws it (battle_scene.c's BattleSprite, its texture corner and size as bytes). */
typedef struct {
    unsigned int xy;
    unsigned char u, v, w, h;
    unsigned int rgbc;
    unsigned int tpage_clut;
} BattleSprite;

/* The sprite sets battle_draw_sprite_set draws (battle_scene.c's), the colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

/* A task: the swung model (spin its roll and spin_step its step for frames 10-13, turn its heading, scale grown by
 * grow for 8 frames, reach how far from pos it hangs, lift how high), a dropped model (spin its heading, scale, drop
 * its height and fall the step added for 6 frames), a burst of puffs or sparkles (spin and spin_step the spread,
 * scale a piece's, grow its speed), a puff or sparkle (scale, dx and dz its drift). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short spin, spin_step;
    short turn;
    short scale, grow;
    short reach_dx; /* the swung model's reach, a dropped model's height, a piece's drift in x */
    short lift_dz;  /* the swung model's lift, a dropped model's fall, a piece's drift in z */
} ToyboxTask;

#define DRAW ((BattleDraw *)0x1F800000)

int rand(void);
int rsin(int a);
int rcos(int a);
int ratan2(int y, int x);
int SquareRoot12(int a);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
VECTOR *ApplyMatrix(MATRIX *m, SVECTOR *v0, VECTOR *v1);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite(BattleSprite *s, unsigned int *ot, int shift, POLY_FT4 *p);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
int battle_pan_of(SVECTOR *v);

extern unsigned char toybox_tim[]; /* the texture (a TIM) */
extern unsigned char toybox_swung_model[]; /* the swung model */
extern unsigned char toybox_drop1_model[], toybox_drop2_model[], toybox_drop3_model[]; /* the dropped models */
extern VECTOR toybox_up;          /* up, the swung model's own axis */
extern BattleSprite toybox_puff;    /* a puff */
extern BattleSpriteSet toybox_sparkle; /* a sparkle */
extern unsigned char toybox_packets1[], toybox_packets2[]; /* the packets of the two frames */
extern void *toybox_packet;           /* the next free packet */
extern int *toybox_flip;            /* the flip task's record */
extern int toybox_targets;             /* the targets */
extern int toybox_attacker;             /* the attacker */
extern SVECTOR toybox_from;         /* the attacker's place */
extern void *toybox_dropped_model;           /* the dropped model */

void toybox_begin(int targets, int attacker, int kind);
void toybox_axis_matrix(int angle, MATRIX *m, VECTOR *axis);

/* Points the packets at the buffer of the frame being built; ends when it's the last task running. */
void toybox_flip_task(void)
{
    toybox_packet = !D_800F8368 ? toybox_packets1 : toybox_packets2;
    if (D_80162080 < 2)
        *toybox_flip = -1;
}

void toybox_start(int targets, int attacker)
{
    toybox_begin(targets, attacker, 0);
}

void toybox_start1(int targets, int attacker)
{
    toybox_begin(targets, attacker, 1);
}

void toybox_start2(int targets, int attacker)
{
    toybox_begin(targets, attacker, 2);
}

void toybox_start3(int targets, int attacker)
{
    toybox_begin(targets, attacker, 3);
}

/* The turn from a to b: their cross product, normalised into axis, and the angle between them. */
int toybox_turn_between(VECTOR *a, VECTOR *b, VECTOR *axis)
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
/* Register allocation only, as in every file that has it: x and the constant 0x1000 swap t4 and t5. */
void toybox_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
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
INCLUDE_ASM("asm/magic/toybox/nonmatchings/toybox", toybox_axis_matrix);
#endif

/* Moves p onto the plane through o with normal n. */
void toybox_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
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
short toybox_plane_drop(SVECTOR *a, SVECTOR *b, VECTOR *n)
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

/* The swung model: rolls about its heading, hung reach from pos and lift above it; 26 frames. */
void toybox_swung_task(void)
{
    ToyboxTask *t = (ToyboxTask *)&D_80162978[D_8015169C];
    SVECTOR rot, r, off;
    MATRIX m, w;
    VECTOR scale;
    int i, bit;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = t->spin;
    RotMatrix(&rot, &m);
    off.vx = t->reach_dx;
    off.vz = off.vy = 0;
    r.vx = 0;
    r.vy = t->turn + 0x400;
    r.vz = 0;
    RotMatrix(&r, &w);
    MulMatrix0(&w, &m, &m);
    ApplyMatrix(&w, &off, (VECTOR *)m.t);
    m.t[0] += t->pos.vx;
    m.t[1] += t->pos.vy - t->lift_dz;
    m.t[2] += t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = toybox_swung_model;
    DRAW->flags = 0x80;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    toybox_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, toybox_packet);
    if (t->frame >= 26)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame == 16)
        for (i = 0; i < 10; i++) {
            bit = 1;
            if (toybox_targets & bit << i)
                battle_queue_target_hit(i);
        }
    if (t->frame >= 10 && t->frame < 14)
        t->spin += t->spin_step;
    if (t->frame < 8)
        t->scale += t->grow;
    t->frame++;
}

/* A dropped model: spins at its heading, falling for 6 frames; 26 frames. */
void toybox_dropped_task(void)
{
    ToyboxTask *t = (ToyboxTask *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    int i, bit;

    rot.vx = 0;
    rot.vy = t->spin;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy + t->reach_dx;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->flags = 0x180;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    DRAW->model = toybox_dropped_model;
    toybox_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, toybox_packet);
    if (t->frame >= 26)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame == 16)
        for (i = 0; i < 10; i++) {
            bit = 1;
            if (toybox_targets & bit << i)
                battle_queue_target_hit(i);
        }
    if (t->frame < 6)
        t->reach_dx += t->lift_dz;
    if (t->frame == 6)
        battle_sound(0x20, battle_pan_of(&t->pos), 0xA6);
    t->frame++;
}

/* A puff of dust, 7 frames. */
void toybox_puff_task(void)
{
    ToyboxTask *t = (ToyboxTask *)&D_80162978[D_8015169C];

    toybox_puff.u = t->frame * 32;
    battle_place_scaled(&t->pos, t->scale, 0);
    toybox_packet = battle_draw_sprite(&toybox_puff, D_801517C0->ot, 12, toybox_packet);
    if (t->frame >= 7)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->reach_dx;
    t->pos.vz += t->lift_dz;
    t->frame++;
}

/* A sparkle sliding along the ground; 11 frames. */
void toybox_sparkle_task(void)
{
    ToyboxTask *t = (ToyboxTask *)&D_80162978[D_8015169C];

    toybox_sparkle.frame = t->frame;
    battle_place_scaled(&t->pos, t->scale, 0);
    toybox_packet = battle_draw_sprite_set(&toybox_sparkle, D_801517C0->ot, 12, toybox_packet);
    if (t->frame >= 11)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->reach_dx;
    t->pos.vz += t->lift_dz;
    t->frame++;
}

/* The dust: 12 puffs a frame for frames 14-17, spin +- spin_step out from pos; ends after 26. */
void toybox_dust_task(void)
{
    ToyboxTask *t = (ToyboxTask *)&D_80162978[D_8015169C];
    ToyboxTask *p;
    VECTOR dir;
    int i, r, speed;

    if (D_80062D98)
        return;
    if (t->frame >= 14 && t->frame < 18) {
        for (i = 0; i < 12; i++) {
            p = (ToyboxTask *)&D_80162978[battle_task_start(toybox_puff_task)];
            dir.vx = rand() % 4096 - 0x800;
            dir.vy = 0;
            dir.vz = rand() % 4096 - 0x800;
            VectorNormal(&dir, &dir);
            r = t->spin - t->spin_step + rand() % (t->spin_step * 2);
            p->pos.vx = t->pos.vx + (r * dir.vx >> 12);
            p->pos.vy = t->pos.vy;
            p->pos.vz = t->pos.vz + (r * dir.vz >> 12);
            p->scale = t->scale;
            speed = t->grow + rand() % 32;
            p->reach_dx = speed * dir.vx >> 12;
            p->lift_dz = speed * dir.vz >> 12;
        }
    }
    if (t->frame >= 26)
        t->state = -1;
    t->frame++;
}

/* The sparkles: 12 a frame for frames 6-9, spin_step to spin + 100 out from pos; ends after 26. */
void toybox_sparkles_task(void)
{
    ToyboxTask *t = (ToyboxTask *)&D_80162978[D_8015169C];
    ToyboxTask *p;
    VECTOR dir;
    int i, r, speed;

    if (D_80062D98)
        return;
    if (t->frame >= 6 && t->frame < 10) {
        for (i = 0; i < 12; i++) {
            p = (ToyboxTask *)&D_80162978[battle_task_start(toybox_sparkle_task)];
            dir.vx = rand() % 4096 - 0x800;
            dir.vy = 0;
            dir.vz = rand() % 4096 - 0x800;
            VectorNormal(&dir, &dir);
            r = t->spin_step + rand() % (t->spin - t->spin_step + 100);
            p->pos.vx = t->pos.vx + (r * dir.vx >> 12);
            p->pos.vy = t->pos.vy;
            p->pos.vz = t->pos.vz + (r * dir.vz >> 12);
            p->scale = t->scale;
            speed = t->grow + rand() % 32;
            p->reach_dx = speed * dir.vx >> 12;
            p->lift_dz = speed * dir.vz >> 12;
        }
    }
    if (t->frame >= 26)
        t->state = -1;
    t->frame++;
}

/* Variant 0: the swung model heads from the attacker's side to the targets' middle, and the dust. */
void toybox_swing_setup_task(void)
{
    SVECTOR mid;
    VECTOR dir, axis;
    BattleTask *tasks;
    ToyboxTask *p;
    int a;

    D_80162978[D_8015169C].rocks.state = -1;
    battle_targets_middle(toybox_targets, &mid);
    mid.vy = 0;
    battle_bone_position(toybox_attacker, D_801518E4[toybox_attacker].bone[0], &toybox_from);
    dir.vy = 0;
    dir.vx = toybox_from.vx - mid.vx;
    dir.vz = toybox_from.vz - mid.vz;
    VectorNormal(&dir, &dir);
    a = toybox_turn_between(&toybox_up, &dir, &axis);
    tasks = D_80162978;
    if (axis.vy < 0)
        a = -a;
    p = (ToyboxTask *)&tasks[battle_task_start(toybox_swung_task)];
    p->pos = mid;
    p->spin = 0;
    p->spin_step = -0x100;
    p->turn = a;
    p->scale = 0;
    p->grow = 0x49B;
    p->reach_dx = 0x7C9;
    p->lift_dz = 0x5A0;
    p = (ToyboxTask *)&tasks[battle_task_start(toybox_dust_task)];
    p->pos = mid;
    p->spin = 0x279;
    p->spin_step = 0x13C;
    p->scale = 0x39DF;
    p->grow = 0x74;
    battle_sound(0x20, battle_pan_of_targets(toybox_targets), 0xA4);
}

/* Variants 1-3: a dropped model at the targets' middle, and the sparkles. */
void toybox_drop1_setup_task(void)
{
    SVECTOR mid;
    BattleTask *tasks;
    ToyboxTask *p;

    D_80162978[D_8015169C].rocks.state = -1;
    battle_targets_middle(toybox_targets, &mid);
    mid.vy = 0;
    tasks = D_80162978;
    p = (ToyboxTask *)&tasks[battle_task_start(toybox_dropped_task)];
    p->pos = mid;
    p->spin = rand() % 4096;
    p->scale = 0x19E7;
    p->reach_dx = -0xDAC;
    p->lift_dz = 0x247;
    toybox_dropped_model = toybox_drop1_model;
    p = (ToyboxTask *)&tasks[battle_task_start(toybox_sparkles_task)];
    p->pos = mid;
    p->spin = 0xA28;
    p->spin_step = 0x6A4;
    p->scale = 0x39DF;
    p->grow = 0xD3;
    battle_sound(0x20, battle_pan_of_targets(toybox_targets), 0x85);
}

void toybox_drop2_setup_task(void)
{
    SVECTOR mid;
    BattleTask *tasks;
    ToyboxTask *p;

    D_80162978[D_8015169C].rocks.state = -1;
    battle_targets_middle(toybox_targets, &mid);
    mid.vy = 0;
    tasks = D_80162978;
    p = (ToyboxTask *)&tasks[battle_task_start(toybox_dropped_task)];
    p->pos = mid;
    p->spin = rand() % 4096;
    p->scale = 0x1124;
    p->reach_dx = -0xDAC;
    p->lift_dz = 0x247;
    toybox_dropped_model = toybox_drop2_model;
    p = (ToyboxTask *)&tasks[battle_task_start(toybox_sparkles_task)];
    p->pos = mid;
    p->spin = 0x8FC;
    p->spin_step = 0x578;
    p->scale = 0x39DF;
    p->grow = 0xD3;
    battle_sound(0x20, battle_pan_of_targets(toybox_targets), 0x85);
}

void toybox_drop3_setup_task(void)
{
    SVECTOR mid;
    BattleTask *tasks;
    ToyboxTask *p;

    D_80162978[D_8015169C].rocks.state = -1;
    battle_targets_middle(toybox_targets, &mid);
    mid.vy = 0;
    tasks = D_80162978;
    p = (ToyboxTask *)&tasks[battle_task_start(toybox_dropped_task)];
    p->pos = mid;
    p->spin = rand() % 4096;
    p->scale = 0x1200;
    p->reach_dx = -0xDAC;
    p->lift_dz = 0x247;
    toybox_dropped_model = toybox_drop3_model;
    p = (ToyboxTask *)&tasks[battle_task_start(toybox_sparkles_task)];
    p->pos = mid;
    p->spin = 0x578;
    p->spin_step = 0x384;
    p->scale = 0x2924;
    p->grow = 0x96;
    battle_sound(0x20, battle_pan_of_targets(toybox_targets), 0x85);
}

void toybox_begin(int targets, int attacker, int kind)
{
    toybox_flip = (int *)&D_80162978[battle_task_start(toybox_flip_task)];
    battle_queue_tim(toybox_tim, 0, 0, 0);
    toybox_targets = targets;
    toybox_attacker = attacker;
    switch (kind) {
    case 0:
        battle_task_start(toybox_swing_setup_task);
        break;
    case 1:
        battle_task_start(toybox_drop1_setup_task);
        break;
    case 2:
        battle_task_start(toybox_drop2_setup_task);
        break;
    case 3:
        battle_task_start(toybox_drop3_setup_task);
        break;
    }
}
