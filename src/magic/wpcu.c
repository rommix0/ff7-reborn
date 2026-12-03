/* MAGIC/WPCU.BIN: 0x801B0000-0x801B0E0C, then fifteen weapon models and the packet buffers. A thrown weapon: one
 * entry per model, each flies point first from the attacker, fast, and stops in the first target, which is hit at
 * frame 4. GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* The thrown weapon: its place and the step it takes each frame. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short vx, vy, vz;
    short pad12[5];
    short x1C;
} WpcuWeapon;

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
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1);
int battle_pan_of(SVECTOR *v);

extern unsigned char wpcu_weapon0[], wpcu_weapon1[], wpcu_weapon2[], wpcu_weapon3[], wpcu_weapon4[], wpcu_weapon5[],
    wpcu_weapon6[], wpcu_weapon7[], wpcu_weapon8[], wpcu_weapon9[], wpcu_weapon10[], wpcu_weapon11[], wpcu_weapon12[],
    wpcu_weapon13[], wpcu_weapon14[]; /* the weapons */
extern VECTOR wpcu_ahead; /* ahead: 0, 0, -1 */
extern unsigned char wpcu_packets0[0xC000], wpcu_packets1[0xC000]; /* the packets of this frame and the last */
extern unsigned int *wpcu_packet; /* the next free packet */
extern int *wpcu_flip; /* the flip task's record */
extern int wpcu_targets; /* the targets */
extern int wpcu_target; /* the first target */
extern int wpcu_attacker; /* the attacker */
extern SVECTOR wpcu_target_pos; /* the target */
extern SVECTOR wpcu_attacker_pos; /* the attacker; .pad its facing */
extern VECTOR wpcu_attacker_ahead; /* the attacker's ahead */
extern VECTOR wpcu_dir; /* attacker to target, normalised */
extern unsigned char *wpcu_weapon; /* the weapon thrown */
extern int wpcu_kind; /* how it flies: always 0 */

void wpcu_setup(int targets, int attacker);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void wpcu_flip_task(void)
{
    wpcu_packet = !D_800F8368 ? (unsigned int *)wpcu_packets0 : (unsigned int *)wpcu_packets1;
    if (D_80162080 < 2)
        *wpcu_flip = -1;
}

void wpcu_start0(int targets, int attacker)
{
    wpcu_weapon = wpcu_weapon0;
    wpcu_kind = 0;
    wpcu_setup(targets, attacker);
}

void wpcu_start1(int targets, int attacker)
{
    wpcu_weapon = wpcu_weapon1;
    wpcu_kind = 0;
    wpcu_setup(targets, attacker);
}

void wpcu_start2(int targets, int attacker)
{
    wpcu_weapon = wpcu_weapon2;
    wpcu_kind = 0;
    wpcu_setup(targets, attacker);
}

void wpcu_start3(int targets, int attacker)
{
    wpcu_weapon = wpcu_weapon3;
    wpcu_kind = 0;
    wpcu_setup(targets, attacker);
}

void wpcu_start4(int targets, int attacker)
{
    wpcu_weapon = wpcu_weapon4;
    wpcu_kind = 0;
    wpcu_setup(targets, attacker);
}

void wpcu_start5(int targets, int attacker)
{
    wpcu_weapon = wpcu_weapon5;
    wpcu_kind = 0;
    wpcu_setup(targets, attacker);
}

void wpcu_start6(int targets, int attacker)
{
    wpcu_weapon = wpcu_weapon6;
    wpcu_kind = 0;
    wpcu_setup(targets, attacker);
}

void wpcu_start7(int targets, int attacker)
{
    wpcu_weapon = wpcu_weapon7;
    wpcu_kind = 0;
    wpcu_setup(targets, attacker);
}

void wpcu_start8(int targets, int attacker)
{
    wpcu_weapon = wpcu_weapon8;
    wpcu_kind = 0;
    wpcu_setup(targets, attacker);
}

void wpcu_start9(int targets, int attacker)
{
    wpcu_weapon = wpcu_weapon9;
    wpcu_kind = 0;
    wpcu_setup(targets, attacker);
}

void wpcu_start10(int targets, int attacker)
{
    wpcu_weapon = wpcu_weapon10;
    wpcu_kind = 0;
    wpcu_setup(targets, attacker);
}

void wpcu_start11(int targets, int attacker)
{
    wpcu_weapon = wpcu_weapon11;
    wpcu_kind = 0;
    wpcu_setup(targets, attacker);
}

void wpcu_start12(int targets, int attacker)
{
    wpcu_weapon = wpcu_weapon12;
    wpcu_kind = 0;
    wpcu_setup(targets, attacker);
}

void wpcu_start13(int targets, int attacker)
{
    wpcu_weapon = wpcu_weapon13;
    wpcu_kind = 0;
    wpcu_setup(targets, attacker);
}

void wpcu_start14(int targets, int attacker)
{
    wpcu_weapon = wpcu_weapon14;
    wpcu_kind = 0;
    wpcu_setup(targets, attacker);
}

/* The angle from a to b, and the axis to turn about (normalised) into axis. */
int wpcu_angle_axis(VECTOR *a, VECTOR *b, VECTOR *axis)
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
void wpcu_axis_matrix(int angle, MATRIX *m, VECTOR *axis);

#ifdef NON_MATCHING
/* Two temporaries swap, as in every effect file that has it. */
void wpcu_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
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
INCLUDE_ASM("asm/magic/wpcu/nonmatchings/wpcu", wpcu_axis_matrix);
#endif

/* Moves p onto the plane through o with the unit normal n. */
void wpcu_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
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
short wpcu_plane_height(SVECTOR *a, SVECTOR *b, VECTOR *n)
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

/* The weapon turned along the throw, flying the first 4 frames and then stuck; fades from frame 22, gone at 30. */
void wpcu_point_task(void)
{
    WpcuWeapon *t = (WpcuWeapon *)&D_80162978[D_8015169C];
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
    wpcu_axis_matrix(wpcu_angle_axis(&wpcu_ahead, &wpcu_dir, &axis), &turn, &axis);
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
    DRAW->model = wpcu_weapon;
    if (t->frame >= 22) {
        DRAW->flags = 0x88;
        DRAW->shade = (t->frame - 22) * 0x1000 / 8;
    }
    SetFarColor(0, 0, 0);
    wpcu_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, wpcu_packet);
    if (t->frame >= 30)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame < 4) {
        t->pos.vx += t->vx;
        t->pos.vy += t->vy;
        t->pos.vz += t->vz;
    }
    t->frame++;
}

/* The throw: the weapon covers the distance in 4 frames; the target is hit at frame 4. */
void wpcu_throw(void)
{
    WpcuWeapon *t = (WpcuWeapon *)&D_80162978[D_8015169C];
    WpcuWeapon *w;
    VECTOR unused;
    int speed;

    if (D_80062D98)
        return;
    if (!t->frame) {
        wpcu_dir.vx = wpcu_target_pos.vx - wpcu_attacker_pos.vx;
        wpcu_dir.vy = wpcu_target_pos.vy - wpcu_attacker_pos.vy;
        wpcu_dir.vz = wpcu_target_pos.vz - wpcu_attacker_pos.vz;
        speed = SquareRoot0(VectorNormal(&wpcu_dir, &wpcu_dir)) / 4;
        w = (WpcuWeapon *)&D_80162978[battle_task_start(wpcu_point_task)];
        w->pos = wpcu_attacker_pos;
        w->vx = speed * wpcu_dir.vx >> 12;
        w->vy = speed * wpcu_dir.vy >> 12;
        w->vz = speed * wpcu_dir.vz >> 12;
    }
    if (t->frame == 4) {
        battle_queue_target_hit(wpcu_target);
        battle_sound(0x20, battle_pan_of(&wpcu_target_pos), 0x12);
    }
    if (t->frame >= 30)
        t->state = -1;
    t->frame++;
}

/* Runs once: finds the target, the attacker and its facing, and starts the throw. */
void wpcu_begin_task(void)
{
    WpcuWeapon *t = (WpcuWeapon *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;

    t->state = -1;
    battle_bone_position(wpcu_target, D_801518E4[wpcu_target].bone[0], &wpcu_target_pos);
    battle_bone_position(wpcu_attacker, D_801518E4[wpcu_attacker].bone[0], &wpcu_attacker_pos);
    rot.vy = wpcu_attacker_pos.pad = D_801518E4[wpcu_attacker].node.rot.vy;
    rot.vx = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    ApplyMatrixLV(&m, &wpcu_ahead, &wpcu_attacker_ahead);
    if (!wpcu_kind)
        t = (WpcuWeapon *)&D_80162978[battle_task_start(wpcu_throw)];
    t->x1C = 0;
}

void wpcu_setup(int targets, int attacker)
{
    int i, n;

    wpcu_flip = (int *)&D_80162978[battle_task_start(wpcu_flip_task)];
    wpcu_targets = targets;
    for (i = 0, n = 0; i < 10; i++) {
        if ((targets >> i) & 1 && ++n == 1)
            wpcu_target = i;
    }
    wpcu_attacker = attacker;
    battle_task_start(wpcu_begin_task);
}
