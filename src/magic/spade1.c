/* MAGIC/SPADE1.BIN: 0x801B0000-0x801B1258, then its texture, its model and the packet buffers. CLUB1.BIN's twin: the
 * attacker raises a spade, the camera cuts to it spinning up close, then it flies from the camera's eye at the
 * first target; at frame 90 a hit effect and sound 0xE3, the hit at 91. GCC 2.6.3, ASPSX 2.21, -G0, divides checked
 * (--expand-div). */

#include "magic.h"

/* What the spade's tasks share: +4 the spade's place, then how it moves. */
typedef struct {
    short state, frame;
    SVECTOR pos; /* pos.pad: the arm's length while swung */
    short vx, vy, vz; /* per frame */
    short pad12;
    short turn;
    short pad16;
    short scale;
} SpadeTask;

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
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_effect_at_bone(int actor, int effect);
int battle_pan_of(SVECTOR *v);

extern BattleVec D_80158D00; /* the camera's eye */

extern unsigned char spade1_tim[]; /* the spade's texture (a TIM) */
extern unsigned char spade1_spade_model[]; /* the spade */
extern VECTOR spade1_ahead; /* ahead: 0, 0, -1 */
extern VECTOR spade1_across; /* across: 1, 0, 0 */
extern unsigned char spade1_packets0[0xC000], spade1_packets1[0xC000]; /* the packets of this frame and the last */
extern unsigned int *spade1_packet; /* the next free packet */
extern int *spade1_flip; /* the flip task's record */
extern int spade1_targets; /* the targets */
extern int spade1_target; /* the first target */
extern int spade1_attacker; /* the attacker */
extern SVECTOR spade1_hand; /* the attacker's hand, raised; .pad the attacker's facing */
extern VECTOR spade1_hand_ahead, spade1_hand_across; /* the attacker's ahead and across */

void spade1_setup(int targets, int attacker);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void spade1_flip_task(void)
{
    spade1_packet = !D_800F8368 ? (unsigned int *)spade1_packets0 : (unsigned int *)spade1_packets1;
    if (D_80162080 < 2)
        *spade1_flip = -1;
}

void spade1_start(int targets, int attacker)
{
    spade1_setup(targets, attacker);
}

/* The angle from a to b, and the axis to turn about (normalised) into axis. */
int spade1_angle_axis(VECTOR *a, VECTOR *b, VECTOR *axis)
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
void spade1_axis_matrix(int angle, MATRIX *m, VECTOR *axis);

#ifdef NON_MATCHING
/* Two temporaries swap: the game keeps x in t4 and 0x1000 in t5 (a dozen forms tried). */
void spade1_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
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
INCLUDE_ASM("asm/magic/spade1/nonmatchings/spade1", spade1_axis_matrix);
#endif

/* Moves p onto the plane through o with the unit normal n. */
void spade1_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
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
short spade1_plane_height(SVECTOR *a, SVECTOR *b, VECTOR *n)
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

/* The spade in the attacker's raised hand: swung back over 9 frames, then thrown up from frame 8 to 18. */
void spade1_swing_task(void)
{
    SpadeTask *t = (SpadeTask *)&D_80162978[D_8015169C];
    SVECTOR flip, rot, arm;
    MATRIX m, tilt;
    VECTOR scale;
    int angle;

    angle = 0x400;
    if (t->frame < 9)
        angle = t->frame << 7;
    rot.vx = 0;
    rot.vy = spade1_hand.pad;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    spade1_axis_matrix(-angle, &tilt, &spade1_across);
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
    DRAW->model = spade1_spade_model;
    DRAW->flags = 0;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    spade1_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, spade1_packet);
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

/* The cut to the spade spinning up close in front of the camera: rises, hangs, turns, then drops away. */
void spade1_closeup_task(void)
{
    SpadeTask *t = (SpadeTask *)&D_80162978[D_8015169C];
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
    DRAW->model = spade1_spade_model;
    DRAW->flags = 0;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    spade1_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, spade1_packet);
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

/* The spade flying at the target, speeding up and fading from frame 12; at frame 10 the target's hit effect. */
void spade1_throw_task(void)
{
    SpadeTask *t = (SpadeTask *)&D_80162978[D_8015169C];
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
    DRAW->model = spade1_spade_model;
    DRAW->flags = 0;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    if (t->frame >= 12) {
        DRAW->flags = 8;
        DRAW->shade = 0x80 - (t->frame - 12) * 16;
    }
    spade1_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, spade1_packet);
    if (t->frame >= 20)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame == 10) {
        pan = battle_pan_of(&t->pos);
        if (pan > 64)
            battle_effect_at_bone(spade1_target, 0x118);
        else
            battle_effect_at_bone(spade1_target, 0x18);
        battle_sound(0x20, pan, 0x1D8);
    }
    t->pos.vx += t->vx;
    t->pos.vz += t->vz;
    t->frame++;
    t->vx += t->vx >> 4;
    t->vz += t->vz >> 4;
}

/* The effect's timeline: the swing at frame 2, the close-up at 24, the throw at 72; done at 90. */
void spade1_timeline_task(void)
{
    SpadeTask *t = (SpadeTask *)&D_80162978[D_8015169C];
    SpadeTask *c;
    SVECTOR unused;
    MATRIX m;
    VECTOR dir, axis;
    int n, turn;

    if (D_80062D98)
        return;
    if (t->frame == 2) {
        c = (SpadeTask *)&D_80162978[battle_task_start(spade1_swing_task)];
        c->pos = spade1_hand;
        n = D_801518E4[spade1_attacker].node.pos.vy - spade1_hand.vy;
        if (n < 0)
            n = -n;
        c->vy = -300;
        c->pos.pad = n;
        c->scale = 0x2000;
        battle_sound(0x20, battle_pan_of(&spade1_hand), 0x1D5);
    }
    if (t->frame == 24) {
        c = (SpadeTask *)&D_80162978[battle_task_start(spade1_closeup_task)];
        c->pos.vy = -266;
        c->vy = 33;
        c->turn = 0;
        battle_sound(0x20, 0x40, 0x1D6);
    }
    if (t->frame == 72) {
        battle_bone_position(spade1_target, D_801518E4[spade1_target].bone[0], &t->pos);
        dir.vx = t->pos.vx - D_80158D00.x;
        dir.vy = 0;
        dir.vz = t->pos.vz - D_80158D00.z;
        n = SquareRoot0(VectorNormal(&dir, &dir)) / 12;
        turn = spade1_angle_axis(&spade1_ahead, &dir, &axis);
        spade1_axis_matrix(turn, &m, &axis);
        ApplyMatrixLV(&m, &spade1_ahead, &dir);
        if (axis.vy < 0)
            turn = -turn;
        c = (SpadeTask *)&D_80162978[battle_task_start(spade1_throw_task)];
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
void spade1_find_hand(void)
{
    SVECTOR rot;
    MATRIX m;

    battle_bone_position(spade1_attacker, D_801518E4[spade1_attacker].bone[10], &spade1_hand);
    spade1_hand.vy -= 0xE0;
    spade1_hand.pad = D_801518E4[spade1_attacker].node.rot.vy;
    rot.vx = 0;
    rot.vy = spade1_hand.pad;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    ApplyMatrixLV(&m, &spade1_ahead, &spade1_hand_ahead);
    ApplyMatrixLV(&m, &spade1_across, &spade1_hand_across);
}

/* At frame 90 the target's hit effect, mirrored by the attacker's facing, and its sound; the hit lands at 91. */
void spade1_hit_task(void)
{
    SpadeTask *t = (SpadeTask *)&D_80162978[D_8015169C];

    if (D_80062D98)
        return;
    if (t->frame == 90) {
        if (spade1_hand.pad >= 0x400 && spade1_hand.pad < 0xC00)
            battle_effect_at_bone(spade1_target, 0x115);
        else
            battle_effect_at_bone(spade1_target, 0x15);
        battle_sound(0x20, battle_pan_of(&t->pos), 0xE3);
    }
    if (t->frame == 91)
        battle_queue_target_hit(spade1_target);
    if (t->frame >= 96)
        t->state = -1;
    t->frame++;
}

/* Runs once: starts the timeline and the hit at the first target, and finds the attacker's hand. */
void spade1_begin_task(void);

#ifdef NON_MATCHING
/* Scheduling: the game loads the tasks' base before shifting the slot (a handful of forms tried). */
void spade1_begin_task(void)
{
    SVECTOR at;
    SpadeTask *t;

    D_80162978[D_8015169C].t.state = -1;
    battle_bone_position(spade1_target, D_801518E4[spade1_target].bone[0], &at);
    t = (SpadeTask *)&D_80162978[battle_task_start(spade1_timeline_task)];
    t->pos = at;
    spade1_find_hand();
    t = (SpadeTask *)&D_80162978[battle_task_start(spade1_hit_task)];
    t->pos = at;
}
#else
INCLUDE_ASM("asm/magic/spade1/nonmatchings/spade1", spade1_begin_task);
#endif

void spade1_setup(int targets, int attacker)
{
    int i, n;

    spade1_flip = (int *)&D_80162978[battle_task_start(spade1_flip_task)];
    battle_queue_tim(spade1_tim, 0, 0, 0);
    spade1_targets = targets;
    for (i = 0, n = 0; i < 10; i++) {
        if ((targets >> i) & 1 && ++n == 1)
            spade1_target = i;
    }
    spade1_attacker = attacker;
    battle_task_start(spade1_begin_task);
}
