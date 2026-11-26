/* MAGIC/DIA1.BIN: 0x801B0000-0x801B1F24, then its texture, two models, sprites and the packet buffers. Club1's swing,
 * close-up and throw (the same code, another model), then a burst over the first target: shards flying out and
 * bouncing, glints and sparks round it, sound 0x1DB; the hit at the burst's frame 35. GCC 2.6.3, ASPSX 2.21, -G0,
 * divides checked (--expand-div). */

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

/* The burst at the target: +0x1C how big. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short pad[8];
    short size;
} DiaBurst;

/* A shard of the burst: its speed, how fast it falls, its spins and size. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short vx, vy, vz;
    short fall;
    short rx, drx;
    short rz, drz;
    short size;
} DiaShard;

/* A frame's sprites from the ring's first. */
typedef struct {
    short state, frame;
    short pad4[12];
    short first;
} DiaSprites;

/* A sprite in the ring: where, and how big. */
typedef struct {
    short vx, vy, vz, size;
} DiaSpark;

/* A flipbook as battle_draw_sprite_set draws it, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} DiaSpriteSet;

#define DRAW ((BattleDraw *)0x1F800000)

int OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
int SquareRoot12(int a);
int SquareRoot0(int a);
int ratan2(int y, int x);
int rand(void);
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
unsigned int *battle_draw_sprite_set(void *set, unsigned int *ot, int shift, unsigned int *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);

extern BattleVec D_80158D00; /* the camera's eye */

extern unsigned char dia1_tim[]; /* the club's texture (a TIM) */
extern unsigned char dia1_thrown_model[]; /* the club */
extern unsigned char dia1_shard_model[]; /* a shard */
extern VECTOR dia1_ahead; /* ahead: 0, 0, -1 */
extern VECTOR dia1_across; /* across: 1, 0, 0 */
extern DiaSpriteSet dia1_sparks; /* the sparks */
extern DiaSpriteSet dia1_glints; /* the glints */
extern unsigned char dia1_packets0[0xC000], dia1_packets1[0xC000]; /* the packets of this frame and the last */
extern unsigned int *dia1_packet; /* the next free packet */
extern int *dia1_flip; /* the flip task's record */
extern int dia1_targets; /* the targets */
extern int dia1_target; /* the first target */
extern int dia1_attacker; /* the attacker */
extern int dia1_ring_next; /* the ring's next */
extern DiaSpark dia1_ring[200]; /* the ring of sparks and glints */
extern SVECTOR dia1_hand; /* the attacker's hand, raised; .pad the attacker's facing */
extern VECTOR dia1_hand_ahead, dia1_hand_across; /* the attacker's ahead and across */

void dia1_setup(int targets, int attacker);
void dia1_burst(int target, int attacker);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void dia1_flip_task(void)
{
    dia1_packet = !D_800F8368 ? (unsigned int *)dia1_packets0 : (unsigned int *)dia1_packets1;
    if (D_80162080 < 2)
        *dia1_flip = -1;
}

void dia1_start(int targets, int attacker)
{
    dia1_setup(targets, attacker);
}

/* The angle from a to b, and the axis to turn about (normalised) into axis. */
int dia1_angle_axis(VECTOR *a, VECTOR *b, VECTOR *axis)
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
void dia1_axis_matrix(int angle, MATRIX *m, VECTOR *axis);

#ifdef NON_MATCHING
/* Two temporaries swap: the game keeps x in t4 and 0x1000 in t5 (a dozen forms tried). */
void dia1_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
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
INCLUDE_ASM("asm/magic/dia1/nonmatchings/dia1", dia1_axis_matrix);
#endif

/* Moves p onto the plane through o with the unit normal n. */
void dia1_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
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
short dia1_plane_height(SVECTOR *a, SVECTOR *b, VECTOR *n)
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
void dia1_swing_task(void)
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
    rot.vy = dia1_hand.pad;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    dia1_axis_matrix(-angle, &tilt, &dia1_across);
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
    DRAW->model = dia1_thrown_model;
    DRAW->flags = 0;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    dia1_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, dia1_packet);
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
void dia1_closeup_task(void)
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
    DRAW->model = dia1_thrown_model;
    DRAW->flags = 0;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    dia1_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, dia1_packet);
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
void dia1_throw_task(void)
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
    DRAW->model = dia1_thrown_model;
    DRAW->flags = 0;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    if (t->frame >= 12) {
        DRAW->flags = 8;
        DRAW->shade = 0x80 - (t->frame - 12) * 16;
    }
    dia1_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, dia1_packet);
    if (t->frame >= 20)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame == 10) {
        pan = battle_pan_of(&t->pos);
        if (pan > 64)
            battle_effect_at_bone(dia1_target, 0x118);
        else
            battle_effect_at_bone(dia1_target, 0x18);
        battle_sound(0x20, pan, 0x1D8);
    }
    t->pos.vx += t->vx;
    t->pos.vz += t->vz;
    t->frame++;
    t->vx += t->vx >> 4;
    t->vz += t->vz >> 4;
}

/* The effect's timeline: the swing at frame 2, the close-up at 24, the throw at 72; done at 90. */
void dia1_timeline_task(void)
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
        c = (DiaTask *)&D_80162978[battle_task_start(dia1_swing_task)];
        c->pos = dia1_hand;
        n = D_801518E4[dia1_attacker].node.pos.vy - dia1_hand.vy;
        if (n < 0)
            n = -n;
        c->vy = -300;
        c->pos.pad = n;
        c->scale = 0x2000;
        battle_sound(0x20, battle_pan_of(&dia1_hand), 0x1D5);
    }
    if (t->frame == 24) {
        c = (DiaTask *)&D_80162978[battle_task_start(dia1_closeup_task)];
        c->pos.vy = -266;
        c->vy = 33;
        c->turn = 0;
        battle_sound(0x20, 0x40, 0x1D6);
    }
    if (t->frame == 72) {
        battle_bone_position(dia1_target, D_801518E4[dia1_target].bone[0], &t->pos);
        dir.vx = t->pos.vx - D_80158D00.x;
        dir.vy = 0;
        dir.vz = t->pos.vz - D_80158D00.z;
        n = SquareRoot0(VectorNormal(&dir, &dir)) / 12;
        turn = dia1_angle_axis(&dia1_ahead, &dir, &axis);
        dia1_axis_matrix(turn, &m, &axis);
        ApplyMatrixLV(&m, &dia1_ahead, &dir);
        if (axis.vy < 0)
            turn = -turn;
        c = (DiaTask *)&D_80162978[battle_task_start(dia1_throw_task)];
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
void dia1_find_hand(void)
{
    SVECTOR rot;
    MATRIX m;

    battle_bone_position(dia1_attacker, D_801518E4[dia1_attacker].bone[10], &dia1_hand);
    dia1_hand.vy -= 0xE0;
    dia1_hand.pad = D_801518E4[dia1_attacker].node.rot.vy;
    rot.vx = 0;
    rot.vy = dia1_hand.pad;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    ApplyMatrixLV(&m, &dia1_ahead, &dia1_hand_ahead);
    ApplyMatrixLV(&m, &dia1_across, &dia1_hand_across);
}

/* A frame's 4 sparks from the ring's first: 2 frames of their flipbook where they were put. */
void dia1_sparks_task(void)
{
    DiaSprites *t = (DiaSprites *)&D_80162978[D_8015169C];
    int i, k;

    dia1_sparks.frame = t->frame;
    k = t->first;
    for (i = 0; i < 4; i++) {
        battle_place_scaled((SVECTOR *)&dia1_ring[k], dia1_ring[k].size, -(dia1_ring[k].size >> 3));
        dia1_packet = battle_draw_sprite_set(&dia1_sparks, D_801517C0->ot, 12, dia1_packet);
        if (++k >= 200)
            k = 0;
    }
    if (t->frame >= 2)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

/* A frame's 2 glints from the ring's first: 7 frames of their flipbook. */
void dia1_glints_task(void)
{
    DiaSprites *t = (DiaSprites *)&D_80162978[D_8015169C];
    int i, k;

    dia1_glints.frame = t->frame;
    k = t->first;
    for (i = 0; i < 2; i++) {
        battle_place_scaled((SVECTOR *)&dia1_ring[k], dia1_ring[k].size, -(dia1_ring[k].size >> 3));
        dia1_packet = battle_draw_sprite_set(&dia1_glints, D_801517C0->ot, 12, dia1_packet);
        if (++k >= 200)
            k = 0;
    }
    if (t->frame >= 7)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

/* A shard: flies up and falls, bouncing lower each time it lands, fading from frame 24; done at 30. */
void dia1_shard_task(void)
{
    DiaShard *t = (DiaShard *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    rot.vx = t->rx;
    rot.vy = 0;
    rot.vz = t->rz;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->size;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = dia1_shard_model;
    DRAW->flags = 0;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    if (t->frame >= 24) {
        DRAW->flags = 8;
        DRAW->shade = 0x80 - (t->frame - 24) * 21;
    }
    dia1_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, dia1_packet);
    if (t->frame >= 30)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->vx;
    t->pos.vz += t->vz;
    if (t->pos.vy < 0) {
        t->pos.vy += t->vy;
        t->vy += t->fall;
        t->fall -= t->fall >> 4;
    } else {
        t->vx = t->vx / 3 * 2;
        t->vz = t->vz / 3 * 2;
        t->vy = -((t->vy >> 2) + rand() % 45);
        t->fall = (t->fall >> 3) + rand() % 25;
        t->pos.vy += t->vy;
    }
    t->rx += t->drx;
    t->rz += t->drz;
    t->frame++;
}

/* The burst at the target: 6 shards a frame from 4 to 10, 2 glints a frame from 1 to 13 and 4 sparks a frame from 8 to
 * 19 around it, the hit at 35; done at 40. */
void dia1_burst_task(void)
{
    DiaBurst *t;
    DiaShard *c;
    VECTOR dir;
    int i, k, n, range, half, drop, scale;

    if (D_80062D98)
        return;
    t = (DiaBurst *)&D_80162978[D_8015169C];
    if (t->frame >= 4 && t->frame < 11) {
        /* half: the speed, k: the spin */
        for (i = 0; i < 6; i++) {
            c = (DiaShard *)&D_80162978[battle_task_start(dia1_shard_task)];
            c->pos = t->pos;
            dir.vx = rand() % 4096 - 0x800;
            dir.vy = 0;
            dir.vz = rand() % 4096 - 0x800;
            VectorNormal(&dir, &dir);
            half = rand() % 80 + 60;
            c->vx = half * dir.vx >> 12;
            c->vy = -(rand() % 60 + 165);
            c->vz = half * dir.vz >> 12;
            c->fall = rand() % 22 + 26;
            k = rand() % 6 - 3;
            if (!k)
                k = 3;
            n = (rand() % 72 + 84) * k;
            c->drx = n;
            c->rx = n * 2;
            c->rz = c->drz = (rand() % 67 + 46) * k;
            c->size = 0x492;
        }
    }
    if (t->frame >= 1 && t->frame < 14) {
        k = dia1_ring_next;
        ((DiaSprites *)&D_80162978[battle_task_start(dia1_glints_task)])->first = k;
        half = 0x100;
        range = 0x200;
        scale = 0x1400;
        for (i = 0; i < 2; i++) {
            dia1_ring[k].vx = t->pos.vx + (rand() % range - half);
            dia1_ring[k].vy = t->pos.vy + (rand() % range - half);
            dia1_ring[k].vz = t->pos.vz + (rand() % range - half);
            dia1_ring[k].size = scale * (rand() % 4096 + 0xA00) >> 12;
            if (++k >= 200)
                k = 0;
        }
        dia1_ring_next = k;
    }
    if (t->frame >= 8 && t->frame < 20) {
        k = dia1_ring_next;
        ((DiaSprites *)&D_80162978[battle_task_start(dia1_sparks_task)])->first = k;
        scale = 0x1400;
        half = t->size;
        range = half * 2;
        drop = -t->pos.vy;
        for (i = 0; i < 4; i++) {
            dia1_ring[k].vx = t->pos.vx + (rand() % range - half);
            dia1_ring[k].vy = t->pos.vy + rand() % drop;
            dia1_ring[k].vz = t->pos.vz + (rand() % range - half);
            dia1_ring[k].size = scale * (rand() % 3584 + 0x800) >> 12;
            if (++k >= 200)
                k = 0;
        }
        dia1_ring_next = k;
    }
    if (t->frame == 35)
        battle_queue_target_hit(dia1_target);
    if (t->frame >= 40)
        t->state = -1;
    t->frame++;
}

/* Starts the burst 0x200 above the target's head bone, sized by the target. */
void dia1_burst(int target, int attacker)
{
    DiaBurst *b = (DiaBurst *)&D_80162978[battle_task_start(dia1_burst_task)];
    SVECTOR top;
    int size;

    battle_bone_position(target, D_801518E4[target].bone[0], &b->pos);
    battle_bone_position(target, D_801518E4[target].bone[10], &top);
    b->pos.vy = top.vy - 0x200;
    size = D_801518E4[target].size + 0x300;
    if (size > 0x76C)
        size = 0x76C;
    b->size = size;
    dia1_ring_next = 0;
    battle_sound(0x20, battle_pan_of(&b->pos), 0x1DB);
}

/* The burst at the first target at frame 90. */
void dia1_hit_task(void)
{
    DiaTask *t = (DiaTask *)&D_80162978[D_8015169C];

    if (D_80062D98)
        return;
    if (t->frame == 90) {
        dia1_burst(dia1_target, dia1_attacker);
        t->state = -1;
    }
    t->frame++;
}

/* Runs once: starts the timeline and the hit at the first target, and finds the attacker's hand. */
void dia1_begin_task(void);

#ifdef NON_MATCHING
/* Scheduling: the game loads the tasks' base before shifting the slot (a handful of forms tried). */
void dia1_begin_task(void)
{
    SVECTOR at;
    DiaTask *t;

    D_80162978[D_8015169C].t.state = -1;
    battle_bone_position(dia1_target, D_801518E4[dia1_target].bone[0], &at);
    t = (DiaTask *)&D_80162978[battle_task_start(dia1_timeline_task)];
    t->pos = at;
    dia1_find_hand();
    t = (DiaTask *)&D_80162978[battle_task_start(dia1_hit_task)];
    t->pos = at;
}
#else
INCLUDE_ASM("asm/magic/dia1/nonmatchings/dia1", dia1_begin_task);
#endif

void dia1_setup(int targets, int attacker)
{
    int i, n;

    dia1_flip = (int *)&D_80162978[battle_task_start(dia1_flip_task)];
    battle_queue_tim(dia1_tim, 0, 0, 0);
    dia1_targets = targets;
    for (i = 0, n = 0; i < 10; i++) {
        if ((targets >> i) & 1 && ++n == 1)
            dia1_target = i;
    }
    dia1_attacker = attacker;
    battle_task_start(dia1_begin_task);
}
