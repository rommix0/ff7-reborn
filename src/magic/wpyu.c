/* MAGIC/WPYU.BIN: Yuffie's weapons, 15 entries (one per weapon) that set the weapon's model and how it is thrown:
 * 0x801B0000-0x801B265C, then the 15 models and the packet buffers. Each entry picks one of four throws at the first
 * target: 0 a single throw straight at it, spinning (the hit and sound 0x159 at 7); 1 a boomerang out and back, sound
 * 0x159 as it strikes at 6 (the hit at 20); 2 a throw that splits into seven copies raining from behind the target,
 * the hit and sound 0x155 at 26; 3 24 copies thrown two a frame at every target in a shuffled order, sound 0x2A0 as it
 * starts, the hits at 25. Each copy flies tip first along its path and fades out. The plane functions are left from
 * shared code: nothing here uses them. Needs MASPSXFLAGS=--expand-div (its divides carry break checks). */

#include "magic.h"

/* Every task of the file sees its slot this way: a thrown copy (pos, vel, spin and its step, life its frames) or a
 * throw (frame only). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short spin, spin_step;
    short pad18[2];
    short life;
} WpyuTask;

/* A target of the fourth throw: its bone (pad: its size, at most 1200) and how many copies it has had. */
typedef struct {
    int actor;
    SVECTOR pos;
    int thrown;
    int pad10;
} WpyuTarget;

/* The scratchpad's renderer record the copies are drawn through. */
#define DRAW ((BattleDraw *)0x1F800000)

int rsin(int a);
int rcos(int a);
int ratan2(int y, int x);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix2(MATRIX *m0, MATRIX *m1);
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
int SquareRoot0(int a);
int SquareRoot12(int a);
int battle_pan_of(SVECTOR *v);

/* the weapons' models */
extern unsigned char wpyu_model_0[], wpyu_model_1[], wpyu_model_2[], wpyu_model_3[], wpyu_model_4[], wpyu_model_5[], wpyu_model_6[],
    wpyu_model_7[], wpyu_model_8[], wpyu_model_9[], wpyu_model_10[], wpyu_model_11[], wpyu_model_12[], wpyu_model_13[], wpyu_model_14[];
extern VECTOR wpyu_tip; /* a copy's tip, along -z */
extern unsigned char wpyu_packets0[0xC000], wpyu_packets1[0xC000]; /* the packets of this frame and the last */
extern void *wpyu_packet; /* the next free packet */
extern int *wpyu_flip; /* the flipping task's record */
extern int wpyu_volley_count; /* the fourth throw's target count */
extern int wpyu_targets; /* the targets */
extern int wpyu_first_target; /* the first target */
extern int wpyu_attacker; /* the attacker */
extern SVECTOR wpyu_target_pos; /* the first target's bone */
extern SVECTOR wpyu_attacker_pos; /* the attacker's bone; pad: its facing */
extern VECTOR wpyu_attacker_ahead; /* the attacker's ahead: set, never read */
extern VECTOR wpyu_dir; /* the throw's direction */
extern void *wpyu_model; /* the weapon's model */
extern int wpyu_throw; /* the throw */
extern WpyuTarget wpyu_volley_targets[6]; /* the fourth throw's targets */
extern int wpyu_volley_order[6]; /* their order, shuffled */
extern int wpyu_volley_next; /* the one in the order next */
extern int wpyu_volley_state; /* 1 shuffle the order, 0 throw, 2 all done */
extern int wpyu_volley_share; /* the copies each target gets */

void wpyu_begin(int targets, int attacker);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void wpyu_flip_task(void)
{
    wpyu_packet = !D_800F8368 ? wpyu_packets0 : wpyu_packets1;
    if (D_80162080 < 2)
        *wpyu_flip = -1;
}

void wpyu_start_0(int targets, int attacker)
{
    wpyu_model = wpyu_model_0;
    wpyu_throw = 0;
    wpyu_begin(targets, attacker);
}

void wpyu_start_1(int targets, int attacker)
{
    wpyu_model = wpyu_model_1;
    wpyu_throw = 1;
    wpyu_begin(targets, attacker);
}

void wpyu_start_2(int targets, int attacker)
{
    wpyu_model = wpyu_model_2;
    wpyu_throw = 0;
    wpyu_begin(targets, attacker);
}

void wpyu_start_3(int targets, int attacker)
{
    wpyu_model = wpyu_model_3;
    wpyu_throw = 1;
    wpyu_begin(targets, attacker);
}

void wpyu_start_4(int targets, int attacker)
{
    wpyu_model = wpyu_model_4;
    wpyu_throw = 0;
    wpyu_begin(targets, attacker);
}

void wpyu_start_5(int targets, int attacker)
{
    wpyu_model = wpyu_model_5;
    wpyu_throw = 0;
    wpyu_begin(targets, attacker);
}

void wpyu_start_6(int targets, int attacker)
{
    wpyu_model = wpyu_model_6;
    wpyu_throw = 0;
    wpyu_begin(targets, attacker);
}

void wpyu_start_7(int targets, int attacker)
{
    wpyu_model = wpyu_model_7;
    wpyu_throw = 0;
    wpyu_begin(targets, attacker);
}

void wpyu_start_8(int targets, int attacker)
{
    wpyu_model = wpyu_model_8;
    wpyu_throw = 2;
    wpyu_begin(targets, attacker);
}

void wpyu_start_9(int targets, int attacker)
{
    wpyu_model = wpyu_model_9;
    wpyu_throw = 1;
    wpyu_begin(targets, attacker);
}

void wpyu_start_10(int targets, int attacker)
{
    wpyu_model = wpyu_model_10;
    wpyu_throw = 2;
    wpyu_begin(targets, attacker);
}

void wpyu_start_11(int targets, int attacker)
{
    wpyu_model = wpyu_model_11;
    wpyu_throw = 1;
    wpyu_begin(targets, attacker);
}

void wpyu_start_12(int targets, int attacker)
{
    wpyu_model = wpyu_model_12;
    wpyu_throw = 0;
    wpyu_begin(targets, attacker);
}

void wpyu_start_13(int targets, int attacker)
{
    wpyu_model = wpyu_model_13;
    wpyu_throw = 0;
    wpyu_begin(targets, attacker);
}

void wpyu_start_14(int targets, int attacker)
{
    wpyu_model = wpyu_model_14;
    wpyu_throw = 3;
    wpyu_begin(targets, attacker);
}

/* The turn from a to b: their cross product, normalised into axis, and the angle between them. */
int wpyu_turn_between(VECTOR *a, VECTOR *b, VECTOR *axis)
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
void wpyu_axis_matrix(int angle, MATRIX *m, VECTOR *axis);

#ifdef NON_MATCHING
/* Register allocation only: x and the constant 0x1000 swap t4 and t5 (as in every file sharing it). */
void wpyu_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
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
INCLUDE_ASM("asm/magic/wpyu/nonmatchings/wpyu", wpyu_axis_matrix);
#endif

/* Moves p onto the plane through o with normal n. */
void wpyu_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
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
short wpyu_plane_drop(SVECTOR *a, SVECTOR *b, VECTOR *n)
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

/* The first throw's copy: spins flat, its tip along the throw; flies on, fading from 22; 30 frames. */
void wpyu_straight_copy_task(void)
{
    WpyuTask *t = (WpyuTask *)&D_80162978[D_8015169C];
    SVECTOR r;
    MATRIX m, turn;
    VECTOR off, axis;

    r.vx = 0;
    r.vy = t->spin;
    r.vz = -0x400;
    RotMatrixYXZ(&r, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    wpyu_axis_matrix(wpyu_turn_between(&wpyu_tip, &wpyu_dir, &axis), &turn, &axis);
    MulMatrix2(&turn, &m);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    off.vx = 0;
    off.vy = 0;
    off.vz = 0;
    ApplyMatrixLV(&m, &off, &off);
    m.t[0] += off.vx;
    m.t[1] += off.vy;
    m.t[2] += off.vz;
    SetTransMatrix(&m);
    DRAW->flags = 0x80;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    DRAW->model = wpyu_model;
    if (t->frame >= 22) {
        DRAW->flags = 0x88;
        DRAW->shade = (t->frame - 22) * 512;
    }
    SetFarColor(0, 0, 0);
    wpyu_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, wpyu_packet);
    if (t->frame >= 30)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    t->spin += t->spin_step;
    t->frame++;
}

/* The boomerang: out for 12 frames, back for 12, spinning flat; sound 0x159 as it strikes at 6. */
void wpyu_boomerang_copy_task(void)
{
    WpyuTask *t = (WpyuTask *)&D_80162978[D_8015169C];
    SVECTOR r;
    MATRIX m, turn;
    VECTOR off, axis;

    r.vx = 0;
    r.vy = t->spin;
    r.vz = -0x400;
    RotMatrixYXZ(&r, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    wpyu_axis_matrix(wpyu_turn_between(&wpyu_tip, &wpyu_dir, &axis), &turn, &axis);
    MulMatrix2(&turn, &m);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    off.vx = 0;
    off.vy = 0;
    off.vz = 0;
    ApplyMatrixLV(&m, &off, &off);
    m.t[0] += off.vx;
    m.t[1] += off.vy;
    m.t[2] += off.vz;
    SetTransMatrix(&m);
    DRAW->flags = 0x80;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    DRAW->model = wpyu_model;
    SetFarColor(0, 0, 0);
    wpyu_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, wpyu_packet);
    if (t->frame >= 24)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame < 12) {
        t->pos.vx += t->vel.vx;
        t->pos.vy += t->vel.vy;
        t->pos.vz += t->vel.vz;
        t->spin += t->spin_step;
    } else if (t->frame < 24) {
        t->pos.vx -= t->vel.vx;
        t->pos.vy -= t->vel.vy;
        t->pos.vz -= t->vel.vz;
        t->spin += t->spin_step;
    }
    if (t->frame == 6)
        battle_sound(0x20, battle_pan_of(&wpyu_target_pos), 0x159);
    t->frame++;
}

/* The third throw's first copy: spins end over end; gone at 4. */
void wpyu_rain_lead_task(void)
{
    WpyuTask *t = (WpyuTask *)&D_80162978[D_8015169C];
    SVECTOR r;
    MATRIX m, turn;
    VECTOR off, axis;

    r.vx = t->spin;
    r.vy = 0;
    r.vz = 0;
    RotMatrixYXZ(&r, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    wpyu_axis_matrix(wpyu_turn_between(&wpyu_tip, &wpyu_dir, &axis), &turn, &axis);
    MulMatrix2(&turn, &m);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    off.vx = 0;
    off.vy = 0;
    off.vz = 0;
    ApplyMatrixLV(&m, &off, &off);
    m.t[0] += off.vx;
    m.t[1] += off.vy;
    m.t[2] += off.vz;
    SetTransMatrix(&m);
    DRAW->flags = 0x80;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    DRAW->model = wpyu_model;
    if (t->frame >= 2) {
        DRAW->flags = 0x88;
        DRAW->shade = (t->frame - 2) * 512;
    }
    SetFarColor(0, 0, 0);
    wpyu_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, wpyu_packet);
    if (t->frame >= 4)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    t->spin += t->spin_step;
    t->frame++;
}

/* A rain copy: fades in over 4 frames as it flies, then hangs, fading out over its last 4; sound 0x159 at 4. */
void wpyu_rain_copy_task(void)
{
    WpyuTask *t = (WpyuTask *)&D_80162978[D_8015169C];
    SVECTOR r;
    MATRIX m, turn;
    VECTOR off, axis;
    BattleDraw *d;

    r.vx = t->spin;
    r.vy = 0;
    r.vz = 0;
    RotMatrixYXZ(&r, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    wpyu_axis_matrix(wpyu_turn_between(&wpyu_tip, &wpyu_dir, &axis), &turn, &axis);
    MulMatrix2(&turn, &m);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    off.vx = 0;
    off.vy = 0;
    off.vz = 0;
    ApplyMatrixLV(&m, &off, &off);
    m.t[0] += off.vx;
    m.t[1] += off.vy;
    m.t[2] += off.vz;
    SetTransMatrix(&m);
    d = DRAW;
    DRAW->flags = 0x80;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    d->model = wpyu_model;
    if (t->frame < 4) {
        DRAW->flags = 0x88;
        DRAW->shade = 0x1000 - t->frame * 1024;
    } else if (t->frame >= t->life - 4) {
        DRAW->flags = 0x88;
        DRAW->shade = (t->frame - (t->life - 4)) * 1024;
    }
    SetFarColor(0, 0, 0);
    wpyu_packet = battle_draw_part(d, D_801517C0->ot, 12, wpyu_packet);
    if (t->frame >= t->life)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame < 4) {
        t->pos.vx += t->vel.vx;
        t->pos.vy += t->vel.vy;
        t->pos.vz += t->vel.vz;
        t->spin += t->spin_step;
    }
    if (t->frame == 4)
        battle_sound(0x20, battle_pan_of(&wpyu_target_pos), 0x159);
    t->frame++;
}

/* A copy of the fourth throw: tip along its flight, flies 4 frames, fades from 6; 10 frames. */
void wpyu_volley_copy_task(void)
{
    WpyuTask *t = (WpyuTask *)&D_80162978[D_8015169C];
    SVECTOR r;
    MATRIX m, turn;
    VECTOR scale, dir, axis;

    r.vx = 0;
    r.vy = 0;
    r.vz = 0x400;
    RotMatrix(&r, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    dir.vx = t->vel.vx;
    dir.vy = t->vel.vy;
    dir.vz = t->vel.vz;
    VectorNormal(&dir, &dir);
    wpyu_axis_matrix(wpyu_turn_between(&wpyu_tip, &dir, &axis), &turn, &axis);
    MulMatrix2(&turn, &m);
    scale.vx = scale.vy = scale.vz = 0xCCC;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    dir.vx = 0;
    dir.vy = 0;
    dir.vz = 0;
    ApplyMatrixLV(&m, &dir, &dir);
    m.t[0] += dir.vx;
    m.t[1] += dir.vy;
    m.t[2] += dir.vz;
    SetTransMatrix(&m);
    DRAW->flags = 0x80;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    DRAW->model = wpyu_model;
    if (t->frame >= 6) {
        DRAW->flags = 0x88;
        DRAW->shade = (t->frame - 6) * 1024;
    }
    SetFarColor(0, 0, 0);
    wpyu_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, wpyu_packet);
    if (t->frame >= 10)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame < 4) {
        t->pos.vx += t->vel.vx;
        t->pos.vy += t->vel.vy;
        t->pos.vz += t->vel.vz;
    }
    t->frame++;
}

/* The first throw: one copy from the attacker at the target, a sixth of the way a frame; the hit at 7; 31 frames. */
void wpyu_straight_task(void)
{
    BattleTask *tasks;
    WpyuTask *t, *s;
    VECTOR unused; /* the game's frame has room for one */
    int speed;

    tasks = D_80162978;
    t = (WpyuTask *)&tasks[D_8015169C];
    if (D_80062D98)
        return;
    if (!t->frame) {
        wpyu_dir.vx = wpyu_target_pos.vx - wpyu_attacker_pos.vx;
        wpyu_dir.vy = wpyu_target_pos.vy - wpyu_attacker_pos.vy;
        wpyu_dir.vz = wpyu_target_pos.vz - wpyu_attacker_pos.vz;
        speed = SquareRoot0(VectorNormal(&wpyu_dir, &wpyu_dir)) / 6;
        s = (WpyuTask *)&tasks[battle_task_start(wpyu_straight_copy_task)];
        s->pos = wpyu_attacker_pos;
        s->vel.vx = speed * wpyu_dir.vx >> 12;
        s->vel.vy = speed * wpyu_dir.vy >> 12;
        s->vel.vz = speed * wpyu_dir.vz >> 12;
        s->spin = 0;
        s->spin_step = 700;
    }
    if (t->frame == 7) {
        battle_queue_target_hit(wpyu_first_target);
        battle_sound(0x20, battle_pan_of(&wpyu_target_pos), 0x159);
    }
    if (t->frame >= 30)
        t->state = -1;
    t->frame++;
}

/* The boomerang throw: out a quarter of the way a frame; the hit at 20; 31 frames. */
void wpyu_boomerang_task(void)
{
    BattleTask *tasks;
    WpyuTask *t, *s;
    VECTOR unused; /* the game's frame has room for one */
    int speed;

    tasks = D_80162978;
    t = (WpyuTask *)&tasks[D_8015169C];
    if (D_80062D98)
        return;
    if (!t->frame) {
        wpyu_dir.vx = wpyu_target_pos.vx - wpyu_attacker_pos.vx;
        wpyu_dir.vy = wpyu_target_pos.vy - wpyu_attacker_pos.vy;
        wpyu_dir.vz = wpyu_target_pos.vz - wpyu_attacker_pos.vz;
        speed = SquareRoot0(VectorNormal(&wpyu_dir, &wpyu_dir)) / 4;
        s = (WpyuTask *)&tasks[battle_task_start(wpyu_boomerang_copy_task)];
        s->pos = wpyu_attacker_pos;
        s->vel.vx = speed * wpyu_dir.vx >> 12;
        s->vel.vy = speed * wpyu_dir.vy >> 12;
        s->vel.vz = speed * wpyu_dir.vz >> 12;
        s->spin = 0;
        s->spin_step = 700;
    }
    if (t->frame == 20) {
        battle_queue_target_hit(wpyu_first_target);
        battle_sound(0x20, battle_pan_of(&wpyu_target_pos), 0x159);
    }
    if (t->frame >= 30)
        t->state = -1;
    t->frame++;
}

/* The rain: one copy off the attacker, then from 7 to 13 a copy a frame from behind a point near the target, each
 * hanging till 29; the hit and sound 0x155 at 26; 31 frames. */
void wpyu_rain_task(void)
{
    BattleTask *tasks;
    WpyuTask *t, *s;
    VECTOR unused; /* the game's frame has room for one */
    int size, speed;

    tasks = D_80162978;
    t = (WpyuTask *)&tasks[D_8015169C];
    if (D_80062D98)
        return;
    if (!t->frame) {
        wpyu_dir.vx = wpyu_target_pos.vx - wpyu_attacker_pos.vx;
        wpyu_dir.vy = wpyu_target_pos.vy - wpyu_attacker_pos.vy;
        wpyu_dir.vz = wpyu_target_pos.vz - wpyu_attacker_pos.vz;
        VectorNormal(&wpyu_dir, &wpyu_dir);
        s = (WpyuTask *)&tasks[battle_task_start(wpyu_rain_lead_task)];
        s->pos = wpyu_attacker_pos;
        s->vel.vx = (unsigned)(wpyu_dir.vx * 75) >> 10;
        s->vel.vy = (unsigned)(wpyu_dir.vy * 75) >> 10;
        s->vel.vz = (unsigned)(wpyu_dir.vz * 75) >> 10;
        s->spin = 0;
        s->spin_step = 700;
    }
    if (t->frame >= 7 && t->frame < 14) {
        s = (WpyuTask *)&tasks[battle_task_start(wpyu_rain_copy_task)];
        s->pos = wpyu_target_pos;
        size = D_801518E4[wpyu_first_target].size;
        s->pos.vx += rand() % (size * 2) - size;
        s->pos.vy += rand() % (size * 2) - size;
        s->pos.vz += rand() % (size * 2) - size;
        speed = rand() % 150 + 300;
        size = speed * wpyu_dir.vx >> 12;
        s->vel.vx = size;
        s->pos.vx -= size * 4;
        size = speed * wpyu_dir.vy >> 12;
        s->vel.vy = size;
        s->pos.vy -= size * 4;
        size = speed * wpyu_dir.vz >> 12;
        s->vel.vz = size;
        s->pos.vz -= size * 4;
        s->spin = rand() % 200 + 300;
        s->spin_step = rand() % 300 + 400;
        s->life = 29 - t->frame;
    }
    if (t->frame == 26) {
        battle_queue_target_hit(wpyu_first_target);
        battle_sound(0x20, battle_pan_of(&wpyu_target_pos), 0x155);
    }
    if (t->frame >= 30)
        t->state = -1;
    t->frame++;
}

/* The fourth throw: from frame 0, two copies a frame from the attacker at a point near one target, the targets in a
 * shuffled order, each to have 24 copies between them; reshuffles after each round; the hits at 25; 31 frames. */
void wpyu_volley_task(void)
{
    WpyuTask *t = (WpyuTask *)&D_80162978[D_8015169C];
    WpyuTask *s;
    SVECTOR p;
    int i, n, k, j, size, bit;

    if (D_80062D98)
        return;
    if (!t->frame) {
        n = 0;
        for (i = 0; i < 10; i++) {
            bit = 1 << i;
            if (wpyu_targets & bit) {
                wpyu_volley_targets[n].actor = i;
                battle_bone_position(i, D_801518E4[i].bone[0], &wpyu_volley_targets[n].pos);
                j = D_801518E4[i].size;
                if (j > 1200)
                    j = 1200;
                wpyu_volley_targets[n].pos.pad = j;
                wpyu_volley_targets[n].thrown = 0;
                n++;
            }
        }
        wpyu_volley_count = n;
        wpyu_volley_state = 1;
        wpyu_volley_share = 24 / n;
        battle_sound(0x20, 0x40, 0x2A0);
    }
    if (wpyu_volley_state == 1) {
        switch (wpyu_volley_count) {
        case 0:
            break;
        case 1:
            wpyu_volley_order[0] = 0;
            break;
        case 2:
            i = rand() % 2;
            wpyu_volley_order[0] = i;
            wpyu_volley_order[1] = (i + 1) & 1;
            break;
        default:
            for (i = 0; i < wpyu_volley_count; i++)
                wpyu_volley_order[i] = i;
            for (i = 0; i < wpyu_volley_count; i++) {
                n = wpyu_volley_count - i;
                if (n < 2)
                    break;
                j = rand() % n + i;
                n = wpyu_volley_order[i];
                wpyu_volley_order[i] = wpyu_volley_order[j];
                wpyu_volley_order[j] = n;
            }
            break;
        }
        wpyu_volley_state = 0;
        wpyu_volley_next = 0;
    }
    i = 0;
    if (!wpyu_volley_state) {
        n = wpyu_volley_order[wpyu_volley_next];
        size = wpyu_volley_targets[n].pos.pad;
        while (i < 2) {
            wpyu_volley_targets[n].thrown++;
            if (wpyu_volley_targets[n].thrown > wpyu_volley_share)
                break;
            p = wpyu_volley_targets[n].pos;
            p.vx += rand() % (size * 2) - size;
            p.vy += rand() % (size * 2) - size;
            p.vz += rand() % (size * 2) - size;
            wpyu_dir.vx = p.vx - wpyu_attacker_pos.vx;
            wpyu_dir.vy = p.vy - wpyu_attacker_pos.vy;
            wpyu_dir.vz = p.vz - wpyu_attacker_pos.vz;
            k = SquareRoot0(VectorNormal(&wpyu_dir, &wpyu_dir)) / 4;
            i++;
            s = (WpyuTask *)&D_80162978[battle_task_start(wpyu_volley_copy_task)];
            s->pos = wpyu_attacker_pos;
            s->vel.vx = k * wpyu_dir.vx >> 12;
            s->vel.vy = k * wpyu_dir.vy >> 12;
            s->vel.vz = k * wpyu_dir.vz >> 12;
            s->life = 30 - t->frame;
        }
        if (++wpyu_volley_next >= wpyu_volley_count) {
            n = 0;
            for (i = 0; i < wpyu_volley_count; i++) {
                if (wpyu_volley_targets[i].thrown >= wpyu_volley_share)
                    n++;
            }
            if (n < wpyu_volley_count)
                wpyu_volley_state = 1;
            else
                wpyu_volley_state = 2;
        }
    }
    if (t->frame == 25) {
        for (i = 0; i < 10; i++) {
            k = 1;
            if (wpyu_targets & k << i)
                battle_queue_target_hit(i);
        }
    }
    if (t->frame >= 30)
        t->state = -1;
    t->frame++;
}

/* Takes the first target's and the attacker's bones and the attacker's ahead, then starts the weapon's throw; ends at
 * once. */
void wpyu_begin_task(void)
{
    BattleTask *tasks;
    WpyuTask *t;
    SVECTOR r;
    MATRIX m;

    tasks = D_80162978;
    t = (WpyuTask *)&tasks[D_8015169C];
    t->state = -1;
    battle_bone_position(wpyu_first_target, D_801518E4[wpyu_first_target].bone[0], &wpyu_target_pos);
    battle_bone_position(wpyu_attacker, D_801518E4[wpyu_attacker].bone[0], &wpyu_attacker_pos);
    r.vy = wpyu_attacker_pos.pad = D_801518E4[wpyu_attacker].node.rot.vy;
    r.vx = 0;
    r.vz = 0;
    RotMatrix(&r, &m);
    ApplyMatrixLV(&m, &wpyu_tip, &wpyu_attacker_ahead);
    switch (wpyu_throw) {
    case 0:
        t = (WpyuTask *)&tasks[battle_task_start(wpyu_straight_task)];
        break;
    case 1:
        t = (WpyuTask *)&tasks[battle_task_start(wpyu_boomerang_task)];
        break;
    case 2:
        t = (WpyuTask *)&tasks[battle_task_start(wpyu_rain_task)];
        break;
    case 3:
        t = (WpyuTask *)&tasks[battle_task_start(wpyu_volley_task)];
        break;
    }
    t->life = 0;
}

/* Starts the flipping task and the throw, noting the targets, the first of them and the attacker. */
void wpyu_begin(int targets, int attacker)
{
    int i, n;

    wpyu_flip = (int *)&D_80162978[battle_task_start(wpyu_flip_task)];
    wpyu_targets = targets;
    for (i = 0, n = 0; i < 10; i++) {
        if (targets >> i & 1 && ++n == 1)
            wpyu_first_target = i;
    }
    wpyu_attacker = attacker;
    battle_task_start(wpyu_begin_task);
}
