/* MAGIC/WPEA.BIN: 0x801B0000-0x801B1438, then eleven weapon models and the packet buffers. A thrown weapon: one
 * entry per model, each picks at random how it flies. Kind 0 flies point first and stops in the first target (hit at
 * frame 6); kind 1 spins about y and drops past it (hit at frame 5). GCC 2.6.3, ASPSX 2.21, -G0, divides checked
 * (--expand-div). */

#include "magic.h"

/* The thrown weapon: its place and the step it takes each frame. */
typedef struct {
    short state, frame;
    SVECTOR pos; /* pos.pad: kind 1's fall, from frame 5 */
    short vx, vy, vz;
    short pad12;
    short ry, ry_step; /* kind 1's spin */
    short pad18[2];
    short x1C;
} WpeaWeapon;

#define DRAW ((BattleDraw *)0x1F800000)

int OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
int SquareRoot12(int a);
int SquareRoot0(int a);
int ratan2(int y, int x);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int rand(void);
int rsin(int a);
int rcos(int a);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix2(MATRIX *m0, MATRIX *m1);
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1);
int battle_pan_of(SVECTOR *v);

extern unsigned char wpea_weapon0[], wpea_weapon1[], wpea_weapon2[], wpea_weapon3[], wpea_weapon4[], wpea_weapon5[],
    wpea_weapon6[], wpea_weapon7[], wpea_weapon8[], wpea_weapon9[], wpea_weapon10[]; /* the weapons */
extern VECTOR wpea_ahead; /* ahead: 0, 0, -1 */
extern unsigned char wpea_packets0[0xC000], wpea_packets1[0xC000]; /* the packets of this frame and the last */
extern unsigned int *wpea_packet; /* the next free packet */
extern int *wpea_flip; /* the flip task's record */
extern int wpea_targets; /* the targets */
extern int wpea_target; /* the first target */
extern int wpea_attacker; /* the attacker */
extern SVECTOR wpea_target_pos; /* the target */
extern SVECTOR wpea_attacker_pos; /* the attacker; .pad its facing */
extern VECTOR wpea_attacker_ahead; /* the attacker's ahead */
extern VECTOR wpea_dir; /* attacker to target, normalised */
extern unsigned char *wpea_weapon; /* the weapon thrown */
extern int wpea_kind; /* how it flies: 0 point first, 1 spinning; picked at random */

void wpea_setup(int targets, int attacker);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void wpea_flip_task(void)
{
    wpea_packet = !D_800F8368 ? (unsigned int *)wpea_packets0 : (unsigned int *)wpea_packets1;
    if (D_80162080 < 2)
        *wpea_flip = -1;
}

void wpea_start0(int targets, int attacker)
{
    wpea_weapon = wpea_weapon0;
    wpea_kind = rand() % 2;
    wpea_setup(targets, attacker);
}

void wpea_start1(int targets, int attacker)
{
    wpea_weapon = wpea_weapon1;
    wpea_kind = rand() % 2;
    wpea_setup(targets, attacker);
}

void wpea_start2(int targets, int attacker)
{
    wpea_weapon = wpea_weapon2;
    wpea_kind = rand() % 2;
    wpea_setup(targets, attacker);
}

void wpea_start3(int targets, int attacker)
{
    wpea_weapon = wpea_weapon3;
    wpea_kind = rand() % 2;
    wpea_setup(targets, attacker);
}

void wpea_start4(int targets, int attacker)
{
    wpea_weapon = wpea_weapon4;
    wpea_kind = rand() % 2;
    wpea_setup(targets, attacker);
}

void wpea_start5(int targets, int attacker)
{
    wpea_weapon = wpea_weapon5;
    wpea_kind = rand() % 2;
    wpea_setup(targets, attacker);
}

void wpea_start6(int targets, int attacker)
{
    wpea_weapon = wpea_weapon6;
    wpea_kind = rand() % 2;
    wpea_setup(targets, attacker);
}

void wpea_start7(int targets, int attacker)
{
    wpea_weapon = wpea_weapon7;
    wpea_kind = rand() % 2;
    wpea_setup(targets, attacker);
}

void wpea_start8(int targets, int attacker)
{
    wpea_weapon = wpea_weapon8;
    wpea_kind = rand() % 2;
    wpea_setup(targets, attacker);
}

void wpea_start9(int targets, int attacker)
{
    wpea_weapon = wpea_weapon9;
    wpea_kind = rand() % 2;
    wpea_setup(targets, attacker);
}

void wpea_start10(int targets, int attacker)
{
    wpea_weapon = wpea_weapon10;
    wpea_kind = rand() % 2;
    wpea_setup(targets, attacker);
}

/* The angle from a to b, and the axis to turn about (normalised) into axis. */
int wpea_angle_axis(VECTOR *a, VECTOR *b, VECTOR *axis)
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
void wpea_axis_matrix(int angle, MATRIX *m, VECTOR *axis);

#ifdef NON_MATCHING
/* Two temporaries swap, as in every effect file that has it. */
void wpea_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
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
INCLUDE_ASM("asm/magic/wpea/nonmatchings/wpea", wpea_axis_matrix);
#endif

/* Moves p onto the plane through o with the unit normal n. */
void wpea_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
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
short wpea_plane_height(SVECTOR *a, SVECTOR *b, VECTOR *n)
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

/* Kind 0: the weapon turned along the throw, flying the first 6 frames and then stuck; fades from frame 22, gone at
 * 30. */
void wpea_point_task(void)
{
    WpeaWeapon *t = (WpeaWeapon *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m, turn;
    VECTOR v, axis;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    wpea_axis_matrix(wpea_angle_axis(&wpea_ahead, &wpea_dir, &axis), &turn, &axis);
    MulMatrix2(&turn, &m);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    v.vx = 0;
    v.vy = 0;
    v.vz = 380;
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
    DRAW->model = wpea_weapon;
    if (t->frame >= 22) {
        DRAW->flags = 0x88;
        DRAW->shade = (t->frame - 22) * 0x1000 / 8;
    }
    SetFarColor(0, 0, 0);
    wpea_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, wpea_packet);
    if (t->frame >= 30)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame < 6) {
        t->pos.vx += t->vx;
        t->pos.vy += t->vy;
        t->pos.vz += t->vz;
    }
    t->frame++;
}

/* Kind 1: the weapon spinning about y, turned along the throw; from frame 5 it falls faster each frame. Fades from
 * frame 6, gone at 30. */
void wpea_spin_task(void)
{
    WpeaWeapon *t = (WpeaWeapon *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m, turn;
    VECTOR v, axis;

    rot.vx = 0;
    rot.vy = t->ry;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    wpea_axis_matrix(wpea_angle_axis(&wpea_ahead, &wpea_dir, &axis), &turn, &axis);
    MulMatrix2(&turn, &m);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    v.vx = 0;
    v.vy = 0;
    v.vz = 0;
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
    DRAW->model = wpea_weapon;
    if (t->frame >= 6) {
        DRAW->flags = 0x88;
        DRAW->shade = (t->frame - 6) * 170;
    }
    SetFarColor(0, 0, 0);
    wpea_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, wpea_packet);
    if (t->frame >= 30)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->vx;
    t->pos.vy += t->vy;
    t->pos.vz += t->vz;
    if (t->frame >= 5) {
        t->pos.vy += t->pos.pad;
        t->pos.pad += t->pos.pad >> 1;
    }
    t->ry += t->ry_step;
    t->frame++;
}

/* Kind 0's throw: the weapon covers the distance in 6 frames; the target is hit at frame 6. */
void wpea_throw_point(void)
{
    WpeaWeapon *t = (WpeaWeapon *)&D_80162978[D_8015169C];
    WpeaWeapon *w;
    VECTOR unused;
    int speed;

    if (D_80062D98)
        return;
    if (!t->frame) {
        wpea_dir.vx = wpea_target_pos.vx - wpea_attacker_pos.vx;
        wpea_dir.vy = wpea_target_pos.vy - wpea_attacker_pos.vy;
        wpea_dir.vz = wpea_target_pos.vz - wpea_attacker_pos.vz;
        speed = SquareRoot0(VectorNormal(&wpea_dir, &wpea_dir)) / 6;
        w = (WpeaWeapon *)&D_80162978[battle_task_start(wpea_point_task)];
        w->pos = wpea_attacker_pos;
        w->vx = speed * wpea_dir.vx >> 12;
        w->vy = speed * wpea_dir.vy >> 12;
        w->vz = speed * wpea_dir.vz >> 12;
    }
    if (t->frame == 6) {
        battle_queue_target_hit(wpea_target);
        battle_sound(0x20, battle_pan_of(&wpea_target_pos), 0x32);
    }
    if (t->frame >= 30)
        t->state = -1;
    t->frame++;
}

/* Kind 1's throw: over 5 frames, then falling; the target is hit at frame 5. */
void wpea_throw_spin(void)
{
    WpeaWeapon *t = (WpeaWeapon *)&D_80162978[D_8015169C];
    WpeaWeapon *w;
    VECTOR unused;
    int speed;

    if (D_80062D98)
        return;
    if (!t->frame) {
        wpea_dir.vx = wpea_target_pos.vx - wpea_attacker_pos.vx;
        wpea_dir.vy = wpea_target_pos.vy - wpea_attacker_pos.vy;
        wpea_dir.vz = wpea_target_pos.vz - wpea_attacker_pos.vz;
        speed = SquareRoot0(VectorNormal(&wpea_dir, &wpea_dir)) / 5;
        w = (WpeaWeapon *)&D_80162978[battle_task_start(wpea_spin_task)];
        w->pos = wpea_attacker_pos;
        w->pos.pad = -12;
        w->vx = speed * wpea_dir.vx >> 12;
        w->vy = speed * wpea_dir.vy >> 12;
        w->vz = speed * wpea_dir.vz >> 12;
        w->ry = 0;
        w->ry_step = 800;
    }
    if (t->frame == 5) {
        battle_queue_target_hit(wpea_target);
        battle_sound(0x20, battle_pan_of(&wpea_target_pos), 0x32);
    }
    if (t->frame >= 30)
        t->state = -1;
    t->frame++;
}

/* Runs once: finds the target, the attacker and its facing, and starts the throw of the weapon's kind. */
void wpea_begin_task(void)
{
    WpeaWeapon *t = (WpeaWeapon *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;

    t->state = -1;
    battle_bone_position(wpea_target, D_801518E4[wpea_target].bone[0], &wpea_target_pos);
    battle_bone_position(wpea_attacker, D_801518E4[wpea_attacker].bone[0], &wpea_attacker_pos);
    rot.vy = wpea_attacker_pos.pad = D_801518E4[wpea_attacker].node.rot.vy;
    rot.vx = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    ApplyMatrixLV(&m, &wpea_ahead, &wpea_attacker_ahead);
    switch (wpea_kind) {
    case 0:
        t = (WpeaWeapon *)&D_80162978[battle_task_start(wpea_throw_point)];
        break;
    case 1:
        t = (WpeaWeapon *)&D_80162978[battle_task_start(wpea_throw_spin)];
        break;
    }
    t->x1C = 0;
}

void wpea_setup(int targets, int attacker)
{
    int i, n;

    wpea_flip = (int *)&D_80162978[battle_task_start(wpea_flip_task)];
    wpea_targets = targets;
    for (i = 0, n = 0; i < 10; i++) {
        if ((targets >> i) & 1 && ++n == 1)
            wpea_target = i;
    }
    wpea_attacker = attacker;
    battle_task_start(wpea_begin_task);
}
