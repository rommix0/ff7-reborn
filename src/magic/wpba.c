/* MAGIC/WPBA.BIN: 0x801B0000-0x801B158C, then fifteen weapon models and the packet buffers. A thrown weapon: one
 * entry per model, each flies from the attacker to the first target, which is hit at the end of the flight. Kind 0
 * flies point first, nose bobbing, then drops; kind 1 spins end over end. GCC 2.6.3, ASPSX 2.21, -G0, divides
 * checked (--expand-div). */

#include "magic.h"

/* The thrown weapon: its place, the step it takes each frame, and a bob (an angle while it rises, a height after). */
typedef struct {
    short state, frame;
    SVECTOR pos; /* pos.pad: the bob */
    short vx, vy, vz;
    short bob_step;
    short rx, rx_step, rz, rz_step; /* kind 1's spin */
    short x1C;
} WpbaWeapon;

#define DRAW ((BattleDraw *)0x1F800000)

int OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
int SquareRoot12(int a);
int SquareRoot0(int a);
int ratan2(int y, int x);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int rsin(int a);
int rcos(int a);
int rand(void);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix2(MATRIX *m0, MATRIX *m1);
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1);
int battle_pan_of(SVECTOR *v);

extern unsigned char wpba_weapon0[], wpba_weapon1[], wpba_weapon2[], wpba_weapon3[], wpba_weapon4[], wpba_weapon5[],
    wpba_weapon6[], wpba_weapon7[], wpba_weapon8[], wpba_weapon9[], wpba_weapon10[], wpba_weapon11[], wpba_weapon12[], wpba_weapon13[],
    wpba_weapon14[]; /* the weapons */
extern VECTOR wpba_ahead; /* ahead: 0, 0, -1 */
extern unsigned char wpba_packets0[0xC000], wpba_packets1[0xC000]; /* the packets of this frame and the last */
extern unsigned int *wpba_packet; /* the next free packet */
extern int *wpba_flip; /* the flip task's record */
extern int wpba_targets; /* the targets */
extern int wpba_target; /* the first target */
extern int wpba_attacker; /* the attacker */
extern SVECTOR wpba_target_pos; /* the target */
extern SVECTOR wpba_attacker_pos; /* the attacker; .pad its facing */
extern VECTOR wpba_attacker_ahead; /* the attacker's ahead */
extern VECTOR wpba_dir; /* attacker to target, normalised */
extern unsigned char *wpba_weapon; /* the weapon thrown */
extern int wpba_kind; /* how it flies: 0 point first, 1 spinning */
extern SVECTOR wpba_last; /* the weapon's place last frame */

void wpba_setup(int targets, int attacker);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void wpba_flip_task(void)
{
    wpba_packet = !D_800F8368 ? (unsigned int *)wpba_packets0 : (unsigned int *)wpba_packets1;
    if (D_80162080 < 2)
        *wpba_flip = -1;
}

void wpba_start0(int targets, int attacker)
{
    wpba_weapon = wpba_weapon0;
    wpba_kind = 0;
    wpba_setup(targets, attacker);
}

void wpba_start1(int targets, int attacker)
{
    wpba_weapon = wpba_weapon1;
    wpba_kind = 1;
    wpba_setup(targets, attacker);
}

void wpba_start2(int targets, int attacker)
{
    wpba_weapon = wpba_weapon2;
    wpba_kind = 0;
    wpba_setup(targets, attacker);
}

void wpba_start3(int targets, int attacker)
{
    wpba_weapon = wpba_weapon3;
    wpba_kind = 1;
    wpba_setup(targets, attacker);
}

void wpba_start4(int targets, int attacker)
{
    wpba_weapon = wpba_weapon4;
    wpba_kind = 0;
    wpba_setup(targets, attacker);
}

void wpba_start5(int targets, int attacker)
{
    wpba_weapon = wpba_weapon5;
    wpba_kind = 1;
    wpba_setup(targets, attacker);
}

void wpba_start6(int targets, int attacker)
{
    wpba_weapon = wpba_weapon6;
    wpba_kind = 1;
    wpba_setup(targets, attacker);
}

void wpba_start7(int targets, int attacker)
{
    wpba_weapon = wpba_weapon7;
    wpba_kind = 1;
    wpba_setup(targets, attacker);
}

void wpba_start8(int targets, int attacker)
{
    wpba_weapon = wpba_weapon8;
    wpba_kind = 0;
    wpba_setup(targets, attacker);
}

void wpba_start9(int targets, int attacker)
{
    wpba_weapon = wpba_weapon9;
    wpba_kind = 1;
    wpba_setup(targets, attacker);
}

void wpba_start10(int targets, int attacker)
{
    wpba_weapon = wpba_weapon10;
    wpba_kind = 0;
    wpba_setup(targets, attacker);
}

void wpba_start11(int targets, int attacker)
{
    wpba_weapon = wpba_weapon11;
    wpba_kind = 1;
    wpba_setup(targets, attacker);
}

void wpba_start12(int targets, int attacker)
{
    wpba_weapon = wpba_weapon12;
    wpba_kind = 0;
    wpba_setup(targets, attacker);
}

void wpba_start13(int targets, int attacker)
{
    wpba_weapon = wpba_weapon13;
    wpba_kind = 1;
    wpba_setup(targets, attacker);
}

void wpba_start14(int targets, int attacker)
{
    wpba_weapon = wpba_weapon14;
    wpba_kind = 1;
    wpba_setup(targets, attacker);
}

/* The angle from a to b, and the axis to turn about (normalised) into axis. */
int wpba_angle_axis(VECTOR *a, VECTOR *b, VECTOR *axis)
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
void wpba_axis_matrix(int angle, MATRIX *m, VECTOR *axis);

#ifdef NON_MATCHING
/* Two temporaries swap, as in every effect file that has it. */
void wpba_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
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
INCLUDE_ASM("asm/magic/wpba/nonmatchings/wpba", wpba_axis_matrix);
#endif

/* Moves p onto the plane through o with the unit normal n. */
void wpba_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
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
short wpba_plane_height(SVECTOR *a, SVECTOR *b, VECTOR *n)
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

/* Kind 0: the weapon turned along its flight, bobbing up while the first 12 frames last, then dropping; fades from
 * frame 24, gone at 30. */
void wpba_point_task(void)
{
    WpbaWeapon *t = (WpbaWeapon *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m, turn;
    VECTOR dir, axis;
    int bob, n;

    if (t->frame < 12) {
        n = wpba_angle_axis(&wpba_attacker_ahead, &wpba_dir, &axis) / 190 + 1;
        bob = (-(rsin(t->pos.pad) * 400) >> 12) * n;
    } else
        bob = t->pos.pad;
    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy + bob;
    m.t[2] = t->pos.vz;
    dir.vx = m.t[0] - wpba_last.vx;
    dir.vy = m.t[1] - wpba_last.vy;
    dir.vz = m.t[2] - wpba_last.vz;
    VectorNormal(&dir, &dir);
    wpba_axis_matrix(wpba_angle_axis(&wpba_ahead, &dir, &axis), &turn, &axis);
    MulMatrix2(&turn, &m);
    if (!D_80062D98) {
        wpba_last.vx = m.t[0];
        wpba_last.vy = m.t[1];
        wpba_last.vz = m.t[2];
    }
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    dir.vx = 0;
    dir.vy = 0;
    dir.vz = 80;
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
    DRAW->model = wpba_weapon;
    if (t->frame >= 24) {
        DRAW->flags = 0x88;
        DRAW->shade = (t->frame - 24) * 682;
    }
    SetFarColor(0, 0, 0);
    wpba_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, wpba_packet);
    if (t->frame >= 30)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->vx;
    t->pos.vy += t->vy;
    t->pos.vz += t->vz;
    t->pos.pad += t->bob_step;
    if (t->frame == 12) {
        t->pos.pad = 0;
        t->bob_step = -(rand() % 30 + 60);
    }
    t->frame++;
}

/* Kind 1: the weapon spinning on x and z, bobbing; fades from frame 24, gone at 30. */
void wpba_spin_task(void)
{
    WpbaWeapon *t = (WpbaWeapon *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m, unused;
    VECTOR v, axis;
    int bob, n;

    n = wpba_angle_axis(&wpba_attacker_ahead, &wpba_dir, &axis) / 190 + 1;
    bob = (-(rsin(t->pos.pad) * 600) >> 12) * n;
    rot.vx = t->rx;
    rot.vy = 0;
    rot.vz = t->rz;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy + bob;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    v.vx = 0;
    v.vy = 0;
    v.vz = 80;
    ApplyMatrixLV(&m, &v, &v);
    m.t[0] += v.vx;
    m.t[1] += v.vy;
    m.t[2] += v.vz;
    SetTransMatrix(&m);
    DRAW->flags = 0x80;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    DRAW->model = wpba_weapon;
    if (t->frame >= 24) {
        DRAW->flags = 0x88;
        DRAW->shade = (t->frame - 24) * 682;
    }
    SetFarColor(0, 0, 0);
    wpba_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, wpba_packet);
    if (t->frame >= 30)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->vx;
    t->pos.vy += t->vy;
    t->pos.vz += t->vz;
    t->pos.pad += t->bob_step;
    if (t->frame == 18)
        t->pos.pad = 0;
    t->rx += t->rx_step;
    t->rz += t->rz_step;
    t->frame++;
}

/* Kind 0's throw: the weapon covers the distance in 12 frames; the target is hit at
 * frame 13. */
void wpba_throw_point(void)
{
    WpbaWeapon *t = (WpbaWeapon *)&D_80162978[D_8015169C];
    WpbaWeapon *w;
    VECTOR unused;
    int speed;

    if (D_80062D98)
        return;
    if (!t->frame) {
        wpba_dir.vx = wpba_target_pos.vx - wpba_attacker_pos.vx;
        wpba_dir.vy = wpba_target_pos.vy - wpba_attacker_pos.vy;
        wpba_dir.vz = wpba_target_pos.vz - wpba_attacker_pos.vz;
        speed = SquareRoot0(VectorNormal(&wpba_dir, &wpba_dir)) / 12;
        w = (WpbaWeapon *)&D_80162978[battle_task_start(wpba_point_task)];
        w->pos = wpba_attacker_pos;
        w->vx = speed * wpba_dir.vx >> 12;
        w->vy = speed * wpba_dir.vy >> 12;
        w->vz = speed * wpba_dir.vz >> 12;
        w->pos.pad = w->bob_step = 0xAA;
        wpba_last.vx = w->pos.vx - w->vx;
        wpba_last.vy = w->pos.vy - w->vy;
        wpba_last.vz = w->pos.vz - w->vz;
    }
    if (t->frame == 13) {
        battle_queue_target_hit(wpba_target);
        battle_sound(0x20, battle_pan_of(&wpba_target_pos), 0x1E4);
    }
    if (t->frame >= 30)
        t->state = -1;
    t->frame++;
}

/* Kind 1's throw: over 18 frames, spinning at random rates; the target is hit at frame 18. */
void wpba_throw_spin(void)
{
    WpbaWeapon *t = (WpbaWeapon *)&D_80162978[D_8015169C];
    WpbaWeapon *w;
    VECTOR unused;
    int speed;

    if (D_80062D98)
        return;
    if (!t->frame) {
        wpba_dir.vx = wpba_target_pos.vx - wpba_attacker_pos.vx;
        wpba_dir.vy = wpba_target_pos.vy - wpba_attacker_pos.vy;
        wpba_dir.vz = wpba_target_pos.vz - wpba_attacker_pos.vz;
        speed = SquareRoot0(VectorNormal(&wpba_dir, &wpba_dir)) / 18;
        w = (WpbaWeapon *)&D_80162978[battle_task_start(wpba_spin_task)];
        w->pos = wpba_attacker_pos;
        w->vx = speed * wpba_dir.vx >> 12;
        w->vy = speed * wpba_dir.vy >> 12;
        w->vz = speed * wpba_dir.vz >> 12;
        w->pos.pad = w->bob_step = 0x71;
        w->rx = w->rx_step = rand() % 200 + 180;
        w->rz = w->rz_step = rand() % 150 + 160;
    }
    if (t->frame == 18) {
        battle_queue_target_hit(wpba_target);
        battle_sound(0x20, battle_pan_of(&wpba_target_pos), 0x1E4);
    }
    if (t->frame >= 30)
        t->state = -1;
    t->frame++;
}

/* Runs once: finds the target, the attacker and its facing, and starts the throw of the weapon's kind. */
void wpba_begin_task(void)
{
    WpbaWeapon *t = (WpbaWeapon *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;

    t->state = -1;
    battle_bone_position(wpba_target, D_801518E4[wpba_target].bone[0], &wpba_target_pos);
    battle_bone_position(wpba_attacker, D_801518E4[wpba_attacker].bone[0], &wpba_attacker_pos);
    rot.vy = wpba_attacker_pos.pad = D_801518E4[wpba_attacker].node.rot.vy;
    rot.vx = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    ApplyMatrixLV(&m, &wpba_ahead, &wpba_attacker_ahead);
    switch (wpba_kind) {
    case 0:
        t = (WpbaWeapon *)&D_80162978[battle_task_start(wpba_throw_point)];
        break;
    case 1:
        t = (WpbaWeapon *)&D_80162978[battle_task_start(wpba_throw_spin)];
        break;
    }
    t->x1C = 0;
}

void wpba_setup(int targets, int attacker)
{
    int i, n;

    wpba_flip = (int *)&D_80162978[battle_task_start(wpba_flip_task)];
    wpba_targets = targets;
    for (i = 0, n = 0; i < 10; i++) {
        if ((targets >> i) & 1 && ++n == 1)
            wpba_target = i;
    }
    wpba_attacker = attacker;
    battle_task_start(wpba_begin_task);
}
