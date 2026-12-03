/* MAGIC/WPBI.BIN: 0x801B0000-0x801B0E90, then thirteen weapon models and the packet buffers. A thrown weapon, as
 * WPBA.BIN's spinning kind: one entry per model, each spins from the attacker to the first target, which is hit at
 * frame 17. GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* The thrown weapon: its place, the step it takes each frame, and a bob (an angle while it rises, a height after). */
typedef struct {
    short state, frame;
    SVECTOR pos; /* pos.pad: the bob */
    short vx, vy, vz;
    short bob_step;
    short rx, rx_step, rz, rz_step; /* its spin */
    short x1C;
} WpbiWeapon;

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

extern unsigned char wpbi_weapon0[], wpbi_weapon1[], wpbi_weapon2[], wpbi_weapon3[], wpbi_weapon4[], wpbi_weapon5[],
    wpbi_weapon6[], wpbi_weapon7[], wpbi_weapon8[], wpbi_weapon9[], wpbi_weapon10[], wpbi_weapon11[], wpbi_weapon12[]; /* the weapons */
extern VECTOR wpbi_ahead; /* ahead: 0, 0, -1 */
extern unsigned char wpbi_packets0[0xC000], wpbi_packets1[0xC000]; /* the packets of this frame and the last */
extern unsigned int *wpbi_packet; /* the next free packet */
extern int *wpbi_flip; /* the flip task's record */
extern int wpbi_targets; /* the targets */
extern int wpbi_target; /* the first target */
extern int wpbi_attacker; /* the attacker */
extern SVECTOR wpbi_target_pos; /* the target */
extern SVECTOR wpbi_attacker_pos; /* the attacker; .pad its facing */
extern VECTOR wpbi_attacker_ahead; /* the attacker's ahead */
extern VECTOR wpbi_dir; /* attacker to target, normalised */
extern unsigned char *wpbi_weapon; /* the weapon thrown */
extern int wpbi_kind; /* how it flies: always 0, spinning */

void wpbi_setup(int targets, int attacker);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void wpbi_flip_task(void)
{
    wpbi_packet = !D_800F8368 ? (unsigned int *)wpbi_packets0 : (unsigned int *)wpbi_packets1;
    if (D_80162080 < 2)
        *wpbi_flip = -1;
}

void wpbi_start0(int targets, int attacker)
{
    wpbi_weapon = wpbi_weapon0;
    wpbi_kind = 0;
    wpbi_setup(targets, attacker);
}

void wpbi_start1(int targets, int attacker)
{
    wpbi_weapon = wpbi_weapon1;
    wpbi_kind = 0;
    wpbi_setup(targets, attacker);
}

void wpbi_start2(int targets, int attacker)
{
    wpbi_weapon = wpbi_weapon2;
    wpbi_kind = 0;
    wpbi_setup(targets, attacker);
}

void wpbi_start3(int targets, int attacker)
{
    wpbi_weapon = wpbi_weapon3;
    wpbi_kind = 0;
    wpbi_setup(targets, attacker);
}

void wpbi_start4(int targets, int attacker)
{
    wpbi_weapon = wpbi_weapon4;
    wpbi_kind = 0;
    wpbi_setup(targets, attacker);
}

void wpbi_start5(int targets, int attacker)
{
    wpbi_weapon = wpbi_weapon5;
    wpbi_kind = 0;
    wpbi_setup(targets, attacker);
}

void wpbi_start6(int targets, int attacker)
{
    wpbi_weapon = wpbi_weapon6;
    wpbi_kind = 0;
    wpbi_setup(targets, attacker);
}

void wpbi_start7(int targets, int attacker)
{
    wpbi_weapon = wpbi_weapon7;
    wpbi_kind = 0;
    wpbi_setup(targets, attacker);
}

void wpbi_start8(int targets, int attacker)
{
    wpbi_weapon = wpbi_weapon8;
    wpbi_kind = 0;
    wpbi_setup(targets, attacker);
}

void wpbi_start9(int targets, int attacker)
{
    wpbi_weapon = wpbi_weapon9;
    wpbi_kind = 0;
    wpbi_setup(targets, attacker);
}

void wpbi_start10(int targets, int attacker)
{
    wpbi_weapon = wpbi_weapon10;
    wpbi_kind = 0;
    wpbi_setup(targets, attacker);
}

void wpbi_start11(int targets, int attacker)
{
    wpbi_weapon = wpbi_weapon11;
    wpbi_kind = 0;
    wpbi_setup(targets, attacker);
}

void wpbi_start12(int targets, int attacker)
{
    wpbi_weapon = wpbi_weapon12;
    wpbi_kind = 0;
    wpbi_setup(targets, attacker);
}

/* The angle from a to b, and the axis to turn about (normalised) into axis. */
int wpbi_angle_axis(VECTOR *a, VECTOR *b, VECTOR *axis)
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
void wpbi_axis_matrix(int angle, MATRIX *m, VECTOR *axis);

#ifdef NON_MATCHING
/* Two temporaries swap, as in every effect file that has it. */
void wpbi_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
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
INCLUDE_ASM("asm/magic/wpbi/nonmatchings/wpbi", wpbi_axis_matrix);
#endif

/* Moves p onto the plane through o with the unit normal n. */
void wpbi_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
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
short wpbi_plane_height(SVECTOR *a, SVECTOR *b, VECTOR *n)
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

/* The weapon spinning on x and z, bobbing; fades from frame 22, gone at 30. */
void wpbi_spin_task(void)
{
    WpbiWeapon *t = (WpbiWeapon *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m, unused;
    VECTOR v, axis;
    int bob, n;

    n = wpbi_angle_axis(&wpbi_attacker_ahead, &wpbi_dir, &axis) / 190 + 1;
    bob = (-(rsin(t->pos.pad) * 500) >> 12) * n;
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
    DRAW->model = wpbi_weapon;
    if (t->frame >= 22) {
        DRAW->flags = 0x88;
        DRAW->shade = (t->frame - 22) * 0x1000 / 8;
    }
    SetFarColor(0, 0, 0);
    wpbi_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, wpbi_packet);
    if (t->frame >= 30)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->vx;
    t->pos.vy += t->vy;
    t->pos.vz += t->vz;
    t->pos.pad += t->bob_step;
    if (t->frame == 16)
        t->pos.pad = 0;
    t->rx += t->rx_step;
    t->rz += t->rz_step;
    t->frame++;
}

/* The throw: the weapon covers the distance in 16 frames, spinning at random rates; the target
 * is hit at frame 17. */
void wpbi_throw(void)
{
    WpbiWeapon *t = (WpbiWeapon *)&D_80162978[D_8015169C];
    WpbiWeapon *w;
    VECTOR unused;
    int speed;

    if (D_80062D98)
        return;
    if (!t->frame) {
        wpbi_dir.vx = wpbi_target_pos.vx - wpbi_attacker_pos.vx;
        wpbi_dir.vy = wpbi_target_pos.vy - wpbi_attacker_pos.vy;
        wpbi_dir.vz = wpbi_target_pos.vz - wpbi_attacker_pos.vz;
        speed = SquareRoot0(VectorNormal(&wpbi_dir, &wpbi_dir)) / 16;
        w = (WpbiWeapon *)&D_80162978[battle_task_start(wpbi_spin_task)];
        w->pos = wpbi_attacker_pos;
        w->vx = speed * wpbi_dir.vx >> 12;
        w->vy = speed * wpbi_dir.vy >> 12;
        w->vz = speed * wpbi_dir.vz >> 12;
        w->pos.pad = w->bob_step = 0x80;
        w->rx = w->rx_step = rand() % 200 + 180;
        w->rz = w->rz_step = rand() % 150 + 160;
    }
    if (t->frame == 17) {
        battle_queue_target_hit(wpbi_target);
        battle_sound(0x20, battle_pan_of(&wpbi_target_pos), 0x112);
    }
    if (t->frame >= 30)
        t->state = -1;
    t->frame++;
}

/* Runs once: finds the target, the attacker and its facing, and starts the throw. */
void wpbi_begin_task(void)
{
    WpbiWeapon *t = (WpbiWeapon *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;

    t->state = -1;
    battle_bone_position(wpbi_target, D_801518E4[wpbi_target].bone[0], &wpbi_target_pos);
    battle_bone_position(wpbi_attacker, D_801518E4[wpbi_attacker].bone[0], &wpbi_attacker_pos);
    rot.vy = wpbi_attacker_pos.pad = D_801518E4[wpbi_attacker].node.rot.vy;
    rot.vx = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    ApplyMatrixLV(&m, &wpbi_ahead, &wpbi_attacker_ahead);
    if (!wpbi_kind)
        t = (WpbiWeapon *)&D_80162978[battle_task_start(wpbi_throw)];
    t->x1C = 0;
}

void wpbi_setup(int targets, int attacker)
{
    int i, n;

    wpbi_flip = (int *)&D_80162978[battle_task_start(wpbi_flip_task)];
    wpbi_targets = targets;
    for (i = 0, n = 0; i < 10; i++) {
        if ((targets >> i) & 1 && ++n == 1)
            wpbi_target = i;
    }
    wpbi_attacker = attacker;
    battle_task_start(wpbi_begin_task);
}
