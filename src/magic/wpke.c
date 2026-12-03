/* MAGIC/WPKE.BIN: 0x801B0000-0x801B0EB8, then thirteen weapon models and the packet buffers. A thrown weapon, as
 * WPBI.BIN: one entry per model, each spins from the attacker to the first target, which is hit at frame 21.
 * GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* The thrown weapon: its place, the step it takes each frame, and a bob (an angle while it rises, a height after). */
typedef struct {
    short state, frame;
    SVECTOR pos; /* pos.pad: the bob */
    short vx, vy, vz;
    short bob_step;
    short rx, rx_step, rz, rz_step; /* its spin */
    short x1C;
} WpkeWeapon;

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

extern unsigned char wpke_weapon0[], wpke_weapon1[], wpke_weapon2[], wpke_weapon3[], wpke_weapon4[], wpke_weapon5[],
    wpke_weapon6[], wpke_weapon7[], wpke_weapon8[], wpke_weapon9[], wpke_weapon10[], wpke_weapon11[], wpke_weapon12[]; /* the weapons */
extern VECTOR wpke_ahead; /* ahead: 0, 0, -1 */
extern unsigned char wpke_packets0[0xC000], wpke_packets1[0xC000]; /* the packets of this frame and the last */
extern unsigned int *wpke_packet; /* the next free packet */
extern int *wpke_flip; /* the flip task's record */
extern int wpke_targets; /* the targets */
extern int wpke_target; /* the first target */
extern int wpke_attacker; /* the attacker */
extern SVECTOR wpke_target_pos; /* the target */
extern SVECTOR wpke_attacker_pos; /* the attacker; .pad its facing */
extern VECTOR wpke_attacker_ahead; /* the attacker's ahead */
extern VECTOR wpke_dir; /* attacker to target, normalised */
extern unsigned char *wpke_weapon; /* the weapon thrown */
extern int wpke_kind; /* how it flies: always 0, spinning */

void wpke_setup(int targets, int attacker);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void wpke_flip_task(void)
{
    wpke_packet = !D_800F8368 ? (unsigned int *)wpke_packets0 : (unsigned int *)wpke_packets1;
    if (D_80162080 < 2)
        *wpke_flip = -1;
}

void wpke_start0(int targets, int attacker)
{
    wpke_weapon = wpke_weapon0;
    wpke_kind = 0;
    wpke_setup(targets, attacker);
}

void wpke_start1(int targets, int attacker)
{
    wpke_weapon = wpke_weapon1;
    wpke_kind = 0;
    wpke_setup(targets, attacker);
}

void wpke_start2(int targets, int attacker)
{
    wpke_weapon = wpke_weapon2;
    wpke_kind = 0;
    wpke_setup(targets, attacker);
}

void wpke_start3(int targets, int attacker)
{
    wpke_weapon = wpke_weapon3;
    wpke_kind = 0;
    wpke_setup(targets, attacker);
}

void wpke_start4(int targets, int attacker)
{
    wpke_weapon = wpke_weapon4;
    wpke_kind = 0;
    wpke_setup(targets, attacker);
}

void wpke_start5(int targets, int attacker)
{
    wpke_weapon = wpke_weapon5;
    wpke_kind = 0;
    wpke_setup(targets, attacker);
}

void wpke_start6(int targets, int attacker)
{
    wpke_weapon = wpke_weapon6;
    wpke_kind = 0;
    wpke_setup(targets, attacker);
}

void wpke_start7(int targets, int attacker)
{
    wpke_weapon = wpke_weapon7;
    wpke_kind = 0;
    wpke_setup(targets, attacker);
}

void wpke_start8(int targets, int attacker)
{
    wpke_weapon = wpke_weapon8;
    wpke_kind = 0;
    wpke_setup(targets, attacker);
}

void wpke_start9(int targets, int attacker)
{
    wpke_weapon = wpke_weapon9;
    wpke_kind = 0;
    wpke_setup(targets, attacker);
}

void wpke_start10(int targets, int attacker)
{
    wpke_weapon = wpke_weapon10;
    wpke_kind = 0;
    wpke_setup(targets, attacker);
}

void wpke_start11(int targets, int attacker)
{
    wpke_weapon = wpke_weapon11;
    wpke_kind = 0;
    wpke_setup(targets, attacker);
}

void wpke_start12(int targets, int attacker)
{
    wpke_weapon = wpke_weapon12;
    wpke_kind = 0;
    wpke_setup(targets, attacker);
}

/* The angle from a to b, and the axis to turn about (normalised) into axis. */
int wpke_angle_axis(VECTOR *a, VECTOR *b, VECTOR *axis)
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
void wpke_axis_matrix(int angle, MATRIX *m, VECTOR *axis);

#ifdef NON_MATCHING
/* Two temporaries swap, as in every effect file that has it. */
void wpke_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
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
INCLUDE_ASM("asm/magic/wpke/nonmatchings/wpke", wpke_axis_matrix);
#endif

/* Moves p onto the plane through o with the unit normal n. */
void wpke_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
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
short wpke_plane_height(SVECTOR *a, SVECTOR *b, VECTOR *n)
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

/* The weapon spinning on x and z, bobbing; fades from frame 26, gone at 30. */
void wpke_spin_task(void)
{
    WpkeWeapon *t = (WpkeWeapon *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m, unused;
    VECTOR v, axis;
    int bob, n;

    n = wpke_angle_axis(&wpke_attacker_ahead, &wpke_dir, &axis) / 190 + 1;
    bob = (-(rsin(t->pos.pad) * 700) >> 12) * n;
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
    DRAW->model = wpke_weapon;
    if (t->frame >= 26) {
        DRAW->flags = 0x88;
        DRAW->shade = (t->frame - 26) * 0x1000 / 4;
    }
    SetFarColor(0, 0, 0);
    wpke_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, wpke_packet);
    if (t->frame >= 30)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->vx;
    t->pos.vy += t->vy;
    t->pos.vz += t->vz;
    t->pos.pad += t->bob_step;
    if (t->frame == 20)
        t->pos.pad = 0;
    t->rx += t->rx_step;
    t->rz += t->rz_step;
    t->frame++;
}

/* The throw: the weapon covers the distance in 20 frames, spinning at random rates; the target
 * is hit at frame 21. */
void wpke_throw(void)
{
    WpkeWeapon *t = (WpkeWeapon *)&D_80162978[D_8015169C];
    WpkeWeapon *w;
    VECTOR unused;
    int speed;

    if (D_80062D98)
        return;
    if (!t->frame) {
        wpke_dir.vx = wpke_target_pos.vx - wpke_attacker_pos.vx;
        wpke_dir.vy = wpke_target_pos.vy - wpke_attacker_pos.vy;
        wpke_dir.vz = wpke_target_pos.vz - wpke_attacker_pos.vz;
        speed = SquareRoot0(VectorNormal(&wpke_dir, &wpke_dir)) / 20;
        w = (WpkeWeapon *)&D_80162978[battle_task_start(wpke_spin_task)];
        w->pos = wpke_attacker_pos;
        w->vx = speed * wpke_dir.vx >> 12;
        w->vy = speed * wpke_dir.vy >> 12;
        w->vz = speed * wpke_dir.vz >> 12;
        w->pos.pad = w->bob_step = 0x66;
        w->rx = w->rx_step = rand() % 200 + 180;
        w->rz = w->rz_step = rand() % 150 + 160;
    }
    if (t->frame == 21) {
        battle_queue_target_hit(wpke_target);
        battle_sound(0x20, battle_pan_of(&wpke_target_pos), 0xE1);
    }
    if (t->frame >= 30)
        t->state = -1;
    t->frame++;
}

/* Runs once: finds the target, the attacker and its facing, and starts the throw. */
void wpke_begin_task(void)
{
    WpkeWeapon *t = (WpkeWeapon *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;

    t->state = -1;
    battle_bone_position(wpke_target, D_801518E4[wpke_target].bone[0], &wpke_target_pos);
    battle_bone_position(wpke_attacker, D_801518E4[wpke_attacker].bone[0], &wpke_attacker_pos);
    rot.vy = wpke_attacker_pos.pad = D_801518E4[wpke_attacker].node.rot.vy;
    rot.vx = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    ApplyMatrixLV(&m, &wpke_ahead, &wpke_attacker_ahead);
    if (!wpke_kind)
        t = (WpkeWeapon *)&D_80162978[battle_task_start(wpke_throw)];
    t->x1C = 0;
}

void wpke_setup(int targets, int attacker)
{
    int i, n;

    wpke_flip = (int *)&D_80162978[battle_task_start(wpke_flip_task)];
    wpke_targets = targets;
    for (i = 0, n = 0; i < 10; i++) {
        if ((targets >> i) & 1 && ++n == 1)
            wpke_target = i;
    }
    wpke_attacker = attacker;
    battle_task_start(wpke_begin_task);
}
