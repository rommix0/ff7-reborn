/* MAGIC/DIA2.BIN: 0x801B0000-0x801B15B0, then its texture, two models and the packet buffers. Club1's swing, close-up
 * and throw (the same code, another model), then a flash on the first target that spins in, swells and closes on it,
 * sound 0x54 panned to the targets; the hit at the flash's frame 20. GCC 2.6.3, ASPSX 2.21, -G0, divides checked
 * (--expand-div). */

#include "magic.h"

/* What the thrown object's tasks share (club1's): +4 its place, then how it moves. */
typedef struct {
    short state, frame;
    SVECTOR pos; /* pos.pad: the arm's length while swung */
    short vx, vy, vz; /* per frame */
    short pad12;
    short turn;
    short pad16;
    short scale;
} DiaTask;

/* The flash on the target: its turns, how far out from the target, and its size. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short rz, ry;
    short dist, step;
    short scale, dscale;
    short target;
} DiaFlash;

#define DRAW ((BattleDraw *)0x1F800000)

int OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
int SquareRoot12(int a);
int SquareRoot0(int a);
int ratan2(int y, int x);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int rsin(int a);
int rcos(int a);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix2(MATRIX *m0, MATRIX *m1);
VECTOR *ApplyMatrix(MATRIX *m, SVECTOR *v0, VECTOR *v1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_effect_at_bone(int actor, int effect);
int battle_pan_of(SVECTOR *v);

extern BattleVec D_80158D00; /* the camera's eye */

extern unsigned char dia2_tim[]; /* the club's texture (a TIM) */
extern unsigned char dia2_thrown_model[]; /* the club */
extern unsigned char dia2_flash_model[]; /* the flash */
extern VECTOR dia2_ahead; /* ahead: 0, 0, -1 */
extern VECTOR dia2_across; /* across: 1, 0, 0 */
extern unsigned char dia2_packets0[0xC000], dia2_packets1[0xC000]; /* the packets of this frame and the last */
extern unsigned int *dia2_packet; /* the next free packet */
extern int *dia2_flip; /* the flip task's record */
extern int dia2_targets; /* the targets */
extern int dia2_target; /* the first target */
extern int dia2_attacker; /* the attacker */
extern SVECTOR dia2_hand; /* the attacker's hand, raised; .pad the attacker's facing */
extern VECTOR dia2_hand_ahead, dia2_hand_across; /* the attacker's ahead and across */

void dia2_setup(int targets, int attacker);
void dia2_hit(int target, int attacker);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void dia2_flip_task(void)
{
    dia2_packet = !D_800F8368 ? (unsigned int *)dia2_packets0 : (unsigned int *)dia2_packets1;
    if (D_80162080 < 2)
        *dia2_flip = -1;
}

void dia2_start(int targets, int attacker)
{
    dia2_setup(targets, attacker);
}

/* The angle from a to b, and the axis to turn about (normalised) into axis. */
int dia2_angle_axis(VECTOR *a, VECTOR *b, VECTOR *axis)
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
void dia2_axis_matrix(int angle, MATRIX *m, VECTOR *axis);

#ifdef NON_MATCHING
/* Two temporaries swap: the game keeps x in t4 and 0x1000 in t5 (a dozen forms tried). */
void dia2_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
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
INCLUDE_ASM("asm/magic/dia2/nonmatchings/dia2", dia2_axis_matrix);
#endif

/* Moves p onto the plane through o with the unit normal n. */
void dia2_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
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
short dia2_plane_height(SVECTOR *a, SVECTOR *b, VECTOR *n)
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

/* The club in the attacker's raised hand: swung back over 9 frames, then thrown up from frame 8 to 18. */
void dia2_swing_task(void)
{
    DiaTask *t = (DiaTask *)&D_80162978[D_8015169C];
    SVECTOR flip, rot, arm;
    MATRIX m, tilt;
    VECTOR scale;
    int angle;

    angle = 0x400;
    if (t->frame < 9)
        angle = t->frame << 7;
    rot.vx = 0;
    rot.vy = dia2_hand.pad;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    dia2_axis_matrix(-angle, &tilt, &dia2_across);
    MulMatrix2(&m, &tilt);
    arm.vx = 0;
    arm.vy = t->pos.pad;
    arm.vz = 0;
    ApplyMatrixSV(&tilt, &arm, &arm);
    flip.vx = 0;
    flip.vy = 0;
    flip.vz = 0x800;
    RotMatrix(&flip, &m);
    MulMatrix2(&tilt, &m);
    m.t[0] = t->pos.vx + arm.vx;
    m.t[1] = t->pos.vy + arm.vy;
    m.t[2] = t->pos.vz + arm.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = dia2_thrown_model;
    DRAW->flags = 0;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    dia2_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, dia2_packet);
    if (t->frame >= 18)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame >= 8) {
        t->pos.vy += t->vy;
        t->vy += t->vy / 6;
    }
    t->frame++;
}

/* The cut to the club spinning up close in front of the camera: rises, hangs, turns, then drops away. */
void dia2_closeup_task(void)
{
    DiaTask *t = (DiaTask *)&D_80162978[D_8015169C];
    SVECTOR tilt, rot, unused;
    MATRIX m, turn;
    VECTOR scale;

    tilt.vx = 0x400;
    tilt.vy = 0;
    tilt.vz = 0;
    RotMatrix(&tilt, &m);
    m.t[0] = 0;
    m.t[1] = t->pos.vy - 40;
    m.t[2] = 0x380;
    rot.vx = 0;
    rot.vy = t->turn;
    rot.vz = 0;
    RotMatrix(&rot, &turn);
    MulMatrix2(&turn, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = dia2_thrown_model;
    DRAW->flags = 0;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    dia2_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, dia2_packet);
    if (t->frame >= 48)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame < 8) {
        t->pos.vy += t->vy;
        t->vy -= t->vy >> 5;
        if (t->vy < 2)
            t->vy = 1;
    } else if (t->frame < 40) {
        t->pos.vy = (unsigned int)(rsin((t->frame - 8) << 7) * 3) >> 9;
        if (t->frame >= 22 && t->frame < 34)
            t->turn -= 0xAA;
    } else {
        t->pos.vy += t->vy;
        t->vy += t->vy >> 2;
    }
    t->frame++;
}

/* The club flying at the target, speeding up and fading from frame 12; at frame 10 the target's hit effect. */
void dia2_throw_task(void)
{
    DiaTask *t = (DiaTask *)&D_80162978[D_8015169C];
    SVECTOR rot, unused1, unused2;
    MATRIX m, unused3;
    VECTOR scale;
    int pan;

    rot.vx = 0;
    rot.vy = t->turn;
    rot.vz = 0x800;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = dia2_thrown_model;
    DRAW->flags = 0;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    if (t->frame >= 12) {
        DRAW->flags = 8;
        DRAW->shade = 0x80 - (t->frame - 12) * 16;
    }
    dia2_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, dia2_packet);
    if (t->frame >= 20)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame == 10) {
        pan = battle_pan_of(&t->pos);
        if (pan > 64)
            battle_effect_at_bone(dia2_target, 0x118);
        else
            battle_effect_at_bone(dia2_target, 0x18);
        battle_sound(0x20, pan, 0x1D8);
    }
    t->pos.vx += t->vx;
    t->pos.vz += t->vz;
    t->frame++;
    t->vx += t->vx >> 4;
    t->vz += t->vz >> 4;
}

/* The effect's timeline: the swing at frame 2, the close-up at 24, the throw at 72; done at 90. */
void dia2_timeline_task(void)
{
    DiaTask *t = (DiaTask *)&D_80162978[D_8015169C];
    DiaTask *c;
    SVECTOR unused;
    MATRIX m;
    VECTOR dir, axis;
    int n, turn;

    if (D_80062D98)
        return;
    if (t->frame == 2) {
        c = (DiaTask *)&D_80162978[battle_task_start(dia2_swing_task)];
        c->pos = dia2_hand;
        n = D_801518E4[dia2_attacker].node.pos.vy - dia2_hand.vy;
        if (n < 0)
            n = -n;
        c->vy = -300;
        c->pos.pad = n;
        c->scale = 0x2000;
        battle_sound(0x20, battle_pan_of(&dia2_hand), 0x1D5);
    }
    if (t->frame == 24) {
        c = (DiaTask *)&D_80162978[battle_task_start(dia2_closeup_task)];
        c->pos.vy = -266;
        c->vy = 33;
        c->turn = 0;
        battle_sound(0x20, 0x40, 0x1D6);
    }
    if (t->frame == 72) {
        battle_bone_position(dia2_target, D_801518E4[dia2_target].bone[0], &t->pos);
        dir.vx = t->pos.vx - D_80158D00.x;
        dir.vy = 0;
        dir.vz = t->pos.vz - D_80158D00.z;
        n = SquareRoot0(VectorNormal(&dir, &dir)) / 12;
        turn = dia2_angle_axis(&dia2_ahead, &dir, &axis);
        dia2_axis_matrix(turn, &m, &axis);
        ApplyMatrixLV(&m, &dia2_ahead, &dir);
        if (axis.vy < 0)
            turn = -turn;
        c = (DiaTask *)&D_80162978[battle_task_start(dia2_throw_task)];
        c->pos.vx = D_80158D00.x;
        c->pos.vy = t->pos.vy;
        c->pos.vz = D_80158D00.z;
        c->vx = n * dir.vx >> 12;
        c->vy = 0;
        c->vz = n * dir.vz >> 12;
        c->turn = turn;
        c->scale = 0x2666;
        battle_sound(0x20, battle_pan_of(&t->pos), 0x1D7);
    }
    if (t->frame >= 90)
        t->state = -1;
    t->frame++;
}

/* The attacker's raised hand, its facing, and its ahead and across. */
void dia2_find_hand(void)
{
    SVECTOR rot;
    MATRIX m;

    battle_bone_position(dia2_attacker, D_801518E4[dia2_attacker].bone[10], &dia2_hand);
    dia2_hand.vy -= 0xE0;
    dia2_hand.pad = D_801518E4[dia2_attacker].node.rot.vy;
    rot.vx = 0;
    rot.vy = dia2_hand.pad;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    ApplyMatrixLV(&m, &dia2_ahead, &dia2_hand_ahead);
    ApplyMatrixLV(&m, &dia2_across, &dia2_hand_across);
}

/* The flash: turns on the target, swung out from it by dist; spins and grows 8 frames, closes in from frame 12 while
 * it fades; the hit at 20, done at 28. */
void dia2_flash_task(void)
{
    DiaFlash *t = (DiaFlash *)&D_80162978[D_8015169C];
    SVECTOR rot, facing, out;
    MATRIX m, turn;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = t->ry;
    rot.vz = t->rz;
    RotMatrix(&rot, &m);
    facing.vx = 0;
    facing.vy = t->ry;
    facing.vz = 0;
    RotMatrix(&facing, &turn);
    out.vx = 0;
    out.vy = 0;
    out.vz = -t->dist;
    ApplyMatrix(&turn, &out, (VECTOR *)m.t);
    m.t[0] += t->pos.vx;
    m.t[1] += t->pos.vy;
    m.t[2] += t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = dia2_flash_model;
    DRAW->flags = 0;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    if (t->frame >= 12) {
        DRAW->flags = 8;
        DRAW->shade -= (t->frame - 12) * 8;
    }
    dia2_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, dia2_packet);
    if (t->frame >= 28)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame == 20)
        battle_queue_target_hit(t->target);
    if (t->frame < 8) {
        t->rz += 0x200;
        t->scale += t->dscale;
    } else if (t->frame >= 12)
        t->dist -= t->step;
    t->frame++;
}

/* The flash on the target, facing as it faces, sized by it. */
void dia2_flash(int target, int attacker)
{
    DiaFlash *f = (DiaFlash *)&D_80162978[battle_task_start(dia2_flash_task)];
    int size;

    battle_bone_position(target, D_801518E4[target].bone[0], &f->pos);
    f->rz = 0;
    f->ry = D_801518E4[target].node.rot.vy;
    size = D_801518E4[target].size + 0xE0;
    if (size > 0x76C)
        size = 0x76C;
    f->dist = size;
    f->step = size / 16;
    f->scale = 0;
    if (size > 0x4F2)
        size = 0x4F2;
    f->dscale = (size << 12) / 2000;
    f->target = target;
}

void dia2_hit(int target, int attacker)
{
    dia2_flash(target, attacker);
    battle_sound(0x20, battle_pan_of_targets(dia2_targets), 0x54);
}

/* The flash at the first target at frame 90. */
void dia2_hit_task(void)
{
    DiaTask *t = (DiaTask *)&D_80162978[D_8015169C];

    if (D_80062D98)
        return;
    if (t->frame == 90) {
        dia2_hit(dia2_target, dia2_attacker);
        t->state = -1;
    }
    t->frame++;
}

/* Runs once: starts the timeline and the hit at the first target, and finds the attacker's hand. */
void dia2_begin_task(void);

#ifdef NON_MATCHING
/* Scheduling: the game loads the tasks' base before shifting the slot (a handful of forms tried). */
void dia2_begin_task(void)
{
    SVECTOR at;
    DiaTask *t;

    D_80162978[D_8015169C].t.state = -1;
    battle_bone_position(dia2_target, D_801518E4[dia2_target].bone[0], &at);
    t = (DiaTask *)&D_80162978[battle_task_start(dia2_timeline_task)];
    t->pos = at;
    dia2_find_hand();
    t = (DiaTask *)&D_80162978[battle_task_start(dia2_hit_task)];
    t->pos = at;
}
#else
INCLUDE_ASM("asm/magic/dia2/nonmatchings/dia2", dia2_begin_task);
#endif

void dia2_setup(int targets, int attacker)
{
    int i, n;

    dia2_flip = (int *)&D_80162978[battle_task_start(dia2_flip_task)];
    battle_queue_tim(dia2_tim, 0, 0, 0);
    dia2_targets = targets;
    for (i = 0, n = 0; i < 10; i++) {
        if ((targets >> i) & 1 && ++n == 1)
            dia2_target = i;
    }
    dia2_attacker = attacker;
    battle_task_start(dia2_begin_task);
}
