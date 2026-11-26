/* MAGIC/HEIST.BIN: 0x801B0000-0x801B1208, then its texture, two models (the second's vertices morphed through three
 * key shapes), and past the file the packet buffers. Four arms swing round the target (or the targets' middle) and, past
 * frame 20, those that come round square to the camera fly at it; the shape morphs twice, the targets are hit at frame
 * 20. Sound 0x53. GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* An arm swinging round the place: its turns, its reach and its scale, then how it comes at the camera. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short spin, turn, phase, roll, tilt;
    short reach;
    short scale, step; /* the morph's task: how far through it, and the step */
    short mode; /* 0 while it swings; 1-4 which way it comes at the camera */
} HeistArm;

#define DRAW ((BattleDraw *)0x1F800000)

int OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
int SquareRoot12(int a);
int ratan2(int y, int x);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int rsin(int a);
int rcos(int a);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *TransposeMatrix(MATRIX *m0, MATRIX *m1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
VECTOR *ApplyMatrix(MATRIX *m, SVECTOR *v0, VECTOR *v1);
void gteMIMefunc(SVECTOR *otp, SVECTOR *dfp, long n, long p);
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);

extern BattleVec D_80158D00, D_801031E8; /* the camera's eye and the point it looks at */

extern unsigned char heist_tim[]; /* the texture (a TIM) */
extern unsigned char heist_tip_model[]; /* the arm's tip */
extern unsigned char heist_arm_model[]; /* the arm: a size, then the vertices the morph writes */
extern SVECTOR heist_arm_verts[130]; /* its vertices */
extern SVECTOR heist_shape0[130], heist_shape1[130], heist_shape2[130]; /* the three key shapes */
extern unsigned char heist_packets0[0xC000], heist_packets1[0xC000]; /* the packets of this frame and the last */
extern unsigned int *heist_packet; /* the next free packet */
extern int *heist_flip; /* the flip task's record */
extern int heist_targets; /* the targets */
extern SVECTOR heist_morph_step[130]; /* the morph's step: the next key shape less this one */

void heist_setup(int targets, int attacker);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void heist_flip_task(void)
{
    heist_packet = !D_800F8368 ? (unsigned int *)heist_packets0 : (unsigned int *)heist_packets1;
    if (D_80162080 < 2)
        *heist_flip = -1;
}

void heist_start(int targets, int attacker)
{
    heist_setup(targets, attacker);
}

/* The angle from a to b, and the axis to turn about (normalised) into axis. */
int heist_angle_axis(VECTOR *a, VECTOR *b, VECTOR *axis)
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
void heist_axis_matrix(int angle, MATRIX *m, VECTOR *axis);

#ifdef NON_MATCHING
/* Two temporaries swap: the game keeps x in t4 and 0x1000 in t5 (a dozen forms tried). */
void heist_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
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
INCLUDE_ASM("asm/magic/heist/nonmatchings/heist", heist_axis_matrix);
#endif

/* Moves p onto the plane through o with the unit normal n. */
void heist_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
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
short heist_plane_height(SVECTOR *a, SVECTOR *b, VECTOR *n)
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

/* An arm: swings round the place, its tip reaching 3 a frame further out to 60; past frame 20 an arm that has come
 * round to face the camera (or away, or side on) turns to it and closes on it. */
void heist_arm_task(void)
{
    HeistArm *t = (HeistArm *)&D_80162978[D_8015169C];
    SVECTOR r, r2, s;
    MATRIX arm, m, tip;
    VECTOR scale, to, look, axis;
    int n, angle, steps;

    r.vx = t->tilt;
    r.vy = t->spin - 0x400 + t->phase;
    r.vz = 0;
    RotMatrix(&r, &arm);
    r.vz = t->roll;
    RotMatrix(&r, &tip);
    r2.vx = 0;
    r2.vy = t->turn + t->phase;
    r2.vz = 0;
    RotMatrix(&r2, &m);
    s.vx = t->reach;
    s.vy = 0;
    s.vz = 0;
    ApplyMatrix(&m, &s, (VECTOR *)arm.t);
    angle = t->frame * 3;
    n = angle;
    if (n > 60)
        n = 60;
    s.vx += n;
    ApplyMatrix(&m, &s, (VECTOR *)tip.t);
    arm.t[0] += t->pos.vx;
    arm.t[1] += t->pos.vy;
    arm.t[2] += t->pos.vz;
    tip.t[0] += t->pos.vx;
    tip.t[1] += t->pos.vy;
    tip.t[2] += t->pos.vz;
    if (!t->mode) {
        if (t->frame >= 20) {
            to.vx = t->pos.vx - arm.t[0];
            to.vy = 0;
            to.vz = t->pos.vz - arm.t[2];
            look.vx = D_801031E8.x - D_80158D00.x;
            look.vy = 0;
            look.vz = D_801031E8.z - D_80158D00.z;
            VectorNormal(&to, &to);
            VectorNormal(&look, &look);
            angle = heist_angle_axis(&look, &to, &axis);
            if (angle <= 0x80)
                t->mode = 4;
            if (angle >= 0x780 && angle <= 0x880)
                t->mode = 2;
            if (angle >= 0x380 && angle <= 0x480)
                if (axis.vy > 0)
                    t->mode = 3;
                else
                    t->mode = 1;
        }
        if (!t->mode)
            goto draw;
    }
    switch (t->mode) {
    case 2:
        steps = 16;
        r2.vx = 0x40;
        r2.vy = -0x50;
        r2.vz = 0;
        break;
    case 3:
        steps = 12;
        r2.vx = 0x20;
        r2.vy = 0x40;
        r2.vz = 0;
        break;
    case 4:
        steps = 10;
        r2.vx = -0x40;
        r2.vy = -0x60;
        r2.vz = 0;
        break;
    case 1:
        steps = 21;
        r2.vx = -0x50;
        r2.vy = 0x60;
        r2.vz = 0;
        break;
    }
    RotMatrix(&r2, &m);
    s.vx = D_80158D00.x - D_801031E8.x;
    s.vy = D_80158D00.y - D_801031E8.y;
    s.vz = D_80158D00.z - D_801031E8.z;
    ApplyMatrixSV(&D_800FA63C.m, &s, &s);
    ApplyMatrixSV(&m, &s, &s);
    TransposeMatrix(&D_800FA63C.m, &m);
    ApplyMatrixSV(&m, &s, &s);
    s.vx += D_801031E8.x;
    s.vy += D_801031E8.y;
    s.vz += D_801031E8.z;
    angle = t->frame - 20;
    arm.t[0] += (s.vx - arm.t[0]) / steps * angle;
    arm.t[1] += (s.vy - arm.t[1]) / steps * angle;
    arm.t[2] += (s.vz - arm.t[2]) / steps * angle;
    tip.t[0] += (s.vx - tip.t[0]) / steps * angle;
    tip.t[1] += (s.vy - tip.t[1]) / steps * angle;
    tip.t[2] += (s.vz - tip.t[2]) / steps * angle;
draw:
    scale.vx = scale.vy = scale.vz = t->scale;
    CompMatrix(&D_800FA63C.m, &arm, &m);
    ScaleMatrix(&m, &scale);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = heist_arm_model;
    DRAW->flags = 0x80;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    heist_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, heist_packet);
    CompMatrix(&D_800FA63C.m, &tip, &m);
    m.t[2] -= t->frame * 2;
    ScaleMatrix(&m, &scale);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = heist_tip_model;
    heist_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, heist_packet);
    if (t->frame > 40)
        t->state = -1;
    if (D_80062D98)
        return;
    t->spin -= 0x100;
    t->roll += 0x180;
    if (t->mode) {
        t->spin += 0x180;
        t->tilt += 0x40;
    }
    if (!t->mode)
        t->turn -= 0x100;
    if (t->frame < 20)
        t->scale += t->step;
    if (t->frame < 20 || t->mode)
        t->frame++;
}

/* Sets the arm's vertices to a key shape. */
void heist_set_shape(SVECTOR *shape)
{
    int i;

    for (i = 0; i < 130; i++)
        heist_arm_verts[i] = shape[i];
}

/* The step from one key shape to the next. */
void heist_shape_step(SVECTOR *from, SVECTOR *to, SVECTOR *step)
{
    int i;

    for (i = 0; i < 130; i++) {
        step[i].vx = to[i].vx - from[i].vx;
        step[i].vy = to[i].vy - from[i].vy;
        step[i].vz = to[i].vz - from[i].vz;
    }
}

/* The morph: the first shape to the second from frame 1 (6 frames), to the third from 7 (5 frames); the targets are hit
 * at 20. */
void heist_morph_task(void)
{
    HeistArm *t;
    int i, bit;

    if (D_80062D98)
        return;
    t = (HeistArm *)&D_80162978[D_8015169C];
    if (t->frame < 7) {
        if (t->frame == 1) {
            t->scale = 0;
            t->step = 0x2AA;
            heist_shape_step(heist_shape0, heist_shape1, heist_morph_step);
        }
        heist_set_shape(heist_shape0);
    } else {
        if (t->frame == 7) {
            t->scale = 0;
            t->step = 0x333;
            heist_shape_step(heist_shape1, heist_shape2, heist_morph_step);
        }
        heist_set_shape(heist_shape1);
    }
    gteMIMefunc(heist_arm_verts, heist_morph_step, 130, t->scale);
    if (t->frame == 20) {
        for (i = 0; i < 10; i++) {
            bit = 1 << i;
            if (heist_targets & bit)
                battle_queue_target_hit(i);
        }
        t->state = -1;
    }
    t->scale += t->step;
    if (t->scale > 0x1000)
        t->scale = 0x1000;
    t->frame++;
}

/* Runs once: the morph, and four arms a quarter turn apart round the target (one target) or the targets' middle. */
void heist_begin_task(void)
{
    BattleTask *tasks;
    HeistArm *t, *a;
    int i, n, target, bit;

    for (i = 0, n = 0; i < 10; i++) {
        bit = 1 << i;
        if (heist_targets & bit && ++n == 1)
            target = i;
    }
    D_80162978[D_8015169C].t.state = -1;
    battle_task_start(heist_morph_task);
    tasks = D_80162978;
    t = (HeistArm *)&tasks[battle_task_start(heist_arm_task)];
    if (n == 1) {
        battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
        t->reach = D_801518E4[target].size + 0xE0;
        if (t->reach > 0x76C)
            t->reach = 0x76C;
    } else {
        battle_targets_middle(heist_targets, &t->pos);
        t->pos.vy = -0x380;
        t->reach = 0x540;
    }
    t->spin = t->turn = t->roll = t->tilt = 0;
    t->phase = 0;
    t->scale = 0x400;
    t->step = 0x100;
    t->mode = 0;
    a = (HeistArm *)&D_80162978[battle_task_start(heist_arm_task)];
    a->pos = t->pos;
    a->spin = a->turn = a->roll = a->tilt = 0;
    a->phase = 0x400;
    a->reach = t->reach;
    a->scale = t->scale;
    a->step = t->step;
    a->mode = 0;
    a = (HeistArm *)&D_80162978[battle_task_start(heist_arm_task)];
    a->pos = t->pos;
    a->spin = a->turn = a->roll = a->tilt = 0;
    a->phase = 0x800;
    a->reach = t->reach;
    a->scale = t->scale;
    a->step = t->step;
    a->mode = 0;
    a = (HeistArm *)&D_80162978[battle_task_start(heist_arm_task)];
    a->pos = t->pos;
    a->spin = a->turn = a->roll = a->tilt = 0;
    a->phase = 0xC00;
    a->reach = t->reach;
    a->scale = t->scale;
    a->step = t->step;
    a->mode = 0;
    heist_set_shape(heist_shape0);
}

void heist_setup(int targets, int attacker)
{
    heist_flip = (int *)&D_80162978[battle_task_start(heist_flip_task)];
    battle_queue_tim(heist_tim, 0, 0, 0);
    battle_task_start(heist_begin_task);
    heist_targets = targets;
    battle_sound(0x20, battle_pan_of_targets(targets), 0x53);
}
