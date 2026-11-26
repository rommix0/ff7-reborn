/* MAGIC/HEART1.BIN: 0x801B0000-0x801B1608, then its texture, the heart's model, the sparkles' table and the packet
 * buffers. Club1's swing, close-up and throw with a heart; then Carel's sparkles (sound 6) over the first target for
 * 30 frames before its hit. GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* What the heart's tasks share: +4 the heart's place, then how it moves. */
typedef struct {
    short state, frame;
    SVECTOR pos; /* pos.pad: the arm's length while swung */
    short vx, vy, vz; /* per frame */
    short pad12;
    short turn;
    short pad16;
    short scale;
} HeartTask;

/* A spawner's task, and a sparkle's: they share the colour fields, which a spawner hands on. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    unsigned char xC;
    unsigned char v;      /* the flipbook's row in the texture */
    unsigned short clut;
    short scale;
    short target, bone;   /* the spawner's: the next sparkle goes a few bones on */
    unsigned short tpage;
} HeartSpark;

/* battle_draw_sprite's sprite as this file lays it out in the scratchpad. */
typedef struct {
    short x, y;
    unsigned char u, v, w, h;
    unsigned int rgbc;
    unsigned short tpage, clut;
} HeartSprite;
#define SPRITE ((HeartSprite *)0x1F800000)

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
typedef struct BattleSprite BattleSprite;
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite(BattleSprite *s, unsigned int *ot, int shift, POLY_FT4 *p);
int rand(void);

extern BattleVec D_80158D00; /* the camera's eye */

extern unsigned char heart1_tim[]; /* the heart's texture (a TIM) */
extern unsigned char heart1_heart_model[]; /* the heart */
extern unsigned char heart1_sparkle_u[]; /* the flipbook's u per frame */
extern VECTOR heart1_ahead; /* ahead: 0, 0, -1 */
extern VECTOR heart1_across; /* across: 1, 0, 0 */
extern unsigned char heart1_packets0[0xC000], heart1_packets1[0xC000]; /* the packets of this frame and the last */
extern unsigned int *heart1_packet; /* the next free packet */
extern int *heart1_flip; /* the flip task's record */
extern int heart1_targets; /* the targets */
extern int heart1_target; /* the first target */
extern int heart1_attacker; /* the attacker */
extern SVECTOR heart1_hand; /* the attacker's hand, raised; .pad the attacker's facing */
extern VECTOR heart1_hand_ahead, heart1_hand_across; /* the attacker's ahead and across */

void heart1_setup(int targets, int attacker);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void heart1_flip_task(void)
{
    heart1_packet = !D_800F8368 ? (unsigned int *)heart1_packets0 : (unsigned int *)heart1_packets1;
    if (D_80162080 < 2)
        *heart1_flip = -1;
}

void heart1_start(int targets, int attacker)
{
    heart1_setup(targets, attacker);
}

/* The angle from a to b, and the axis to turn about (normalised) into axis. */
int heart1_angle_axis(VECTOR *a, VECTOR *b, VECTOR *axis)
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
void heart1_axis_matrix(int angle, MATRIX *m, VECTOR *axis);

#ifdef NON_MATCHING
/* Two temporaries swap: the game keeps x in t4 and 0x1000 in t5 (a dozen forms tried). */
void heart1_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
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
INCLUDE_ASM("asm/magic/heart1/nonmatchings/heart1", heart1_axis_matrix);
#endif

/* Moves p onto the plane through o with the unit normal n. */
void heart1_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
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
short heart1_plane_height(SVECTOR *a, SVECTOR *b, VECTOR *n)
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

/* The heart in the attacker's raised hand: swung back over 9 frames, then thrown up from frame 8 to 18. */
void heart1_swing_task(void)
{
    HeartTask *t = (HeartTask *)&D_80162978[D_8015169C];
    SVECTOR flip, rot, arm;
    MATRIX m, tilt;
    VECTOR scale;
    int angle;

    angle = 0x400;
    if (t->frame < 9)
        angle = t->frame << 7;
    rot.vx = 0;
    rot.vy = heart1_hand.pad;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    heart1_axis_matrix(-angle, &tilt, &heart1_across);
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
    DRAW->model = heart1_heart_model;
    DRAW->flags = 0;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    heart1_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, heart1_packet);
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

/* The cut to the heart spinning up close in front of the camera: rises, hangs, turns, then drops away. */
void heart1_closeup_task(void)
{
    HeartTask *t = (HeartTask *)&D_80162978[D_8015169C];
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
    DRAW->model = heart1_heart_model;
    DRAW->flags = 0;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    heart1_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, heart1_packet);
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

/* The heart flying at the target, speeding up and fading from frame 12; at frame 10 the target's hit effect. */
void heart1_throw_task(void)
{
    HeartTask *t = (HeartTask *)&D_80162978[D_8015169C];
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
    DRAW->model = heart1_heart_model;
    DRAW->flags = 0;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    if (t->frame >= 12) {
        DRAW->flags = 8;
        DRAW->shade = 0x80 - (t->frame - 12) * 16;
    }
    heart1_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, heart1_packet);
    if (t->frame >= 20)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame == 10) {
        pan = battle_pan_of(&t->pos);
        if (pan > 64)
            battle_effect_at_bone(heart1_target, 0x118);
        else
            battle_effect_at_bone(heart1_target, 0x18);
        battle_sound(0x20, pan, 0x1D8);
    }
    t->pos.vx += t->vx;
    t->pos.vz += t->vz;
    t->frame++;
    t->vx += t->vx >> 4;
    t->vz += t->vz >> 4;
}

/* The effect's timeline: the swing at frame 2, the close-up at 24, the throw at 72; done at 90. */
void heart1_timeline_task(void)
{
    HeartTask *t = (HeartTask *)&D_80162978[D_8015169C];
    HeartTask *c;
    SVECTOR unused;
    MATRIX m;
    VECTOR dir, axis;
    int n, turn;

    if (D_80062D98)
        return;
    if (t->frame == 2) {
        c = (HeartTask *)&D_80162978[battle_task_start(heart1_swing_task)];
        c->pos = heart1_hand;
        n = D_801518E4[heart1_attacker].node.pos.vy - heart1_hand.vy;
        if (n < 0)
            n = -n;
        c->vy = -300;
        c->pos.pad = n;
        c->scale = 0x2000;
        battle_sound(0x20, battle_pan_of(&heart1_hand), 0x1D5);
    }
    if (t->frame == 24) {
        c = (HeartTask *)&D_80162978[battle_task_start(heart1_closeup_task)];
        c->pos.vy = -266;
        c->vy = 33;
        c->turn = 0;
        battle_sound(0x20, 0x40, 0x1D6);
    }
    if (t->frame == 72) {
        battle_bone_position(heart1_target, D_801518E4[heart1_target].bone[0], &t->pos);
        dir.vx = t->pos.vx - D_80158D00.x;
        dir.vy = 0;
        dir.vz = t->pos.vz - D_80158D00.z;
        n = SquareRoot0(VectorNormal(&dir, &dir)) / 12;
        turn = heart1_angle_axis(&heart1_ahead, &dir, &axis);
        heart1_axis_matrix(turn, &m, &axis);
        ApplyMatrixLV(&m, &heart1_ahead, &dir);
        if (axis.vy < 0)
            turn = -turn;
        c = (HeartTask *)&D_80162978[battle_task_start(heart1_throw_task)];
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
void heart1_find_hand(void)
{
    SVECTOR rot;
    MATRIX m;

    battle_bone_position(heart1_attacker, D_801518E4[heart1_attacker].bone[10], &heart1_hand);
    heart1_hand.vy -= 0xE0;
    heart1_hand.pad = D_801518E4[heart1_attacker].node.rot.vy;
    rot.vx = 0;
    rot.vy = heart1_hand.pad;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    ApplyMatrixLV(&m, &heart1_ahead, &heart1_hand_ahead);
    ApplyMatrixLV(&m, &heart1_across, &heart1_hand_across);
}

void heart1_sparkle_task(void)
{
    HeartSpark *s = (HeartSpark *)&D_80162978[D_8015169C];
    int frame;

    battle_place_scaled(&s->pos, s->scale, -500);
    SPRITE->x = SPRITE->y = -16;
    SPRITE->u = heart1_sparkle_u[s->frame];
    SPRITE->v = s->v;
    SPRITE->h = SPRITE->w = 31;
    SPRITE->tpage = s->tpage;
    SPRITE->clut = s->clut;
    SPRITE->rgbc = 0x2E808080;
    heart1_packet = (unsigned int *)battle_draw_sprite((BattleSprite *)SPRITE, D_801517C0->ot, 12, (POLY_FT4 *)heart1_packet);
    if (D_80062D98)
        return;
    frame = ++s->frame;
    if (s->v == 0x80 ? frame >= 8 : frame >= 9)
        s->state = -1;
}

void heart1_spawner_task(void)
{
    HeartSpark *t = (HeartSpark *)&D_80162978[D_8015169C];
    HeartSpark *s;
    int i;

    if (D_80062D98)
        return;
    for (i = 0; i < 2; i++) {
        t->bone = (t->bone + (rand() & 3) + 1) % D_801518E4[t->target].bone_count;
        s = (HeartSpark *)&D_80162978[battle_task_start(heart1_sparkle_task)];
        battle_bone_position(t->target, t->bone, &s->pos);
        s->pos.vx += rand() % 500 - 250;
        s->pos.vy += rand() % 500 - 250;
        s->pos.vz += rand() % 500 - 250;
        s->v = t->v;
        s->clut = t->clut;
        s->scale = (rand() & 0xFFF) + 0x1000;
        s->tpage = t->tpage;
    }
    if (++t->frame >= 30) {
        battle_queue_target_hit(t->target);
        t->state = -1;
    }
}

void heart1_sparkles(int target, int arg)
{
    HeartSpark *t = (HeartSpark *)&D_80162978[battle_task_start(heart1_spawner_task)];

    t->clut = 0x7807;
    t->target = target;
    t->bone = 0;
    t->v = 0;
    t->tpage = 0x3A;
}


void heart1_hit(int target, int attacker)
{
    heart1_sparkles(target, attacker);
    battle_sound(0x20, battle_pan_of_targets(heart1_targets), 6);
}

/* Hits the first target at frame 90. */
void heart1_hit_task(void)
{
    HeartTask *t = (HeartTask *)&D_80162978[D_8015169C];

    if (D_80062D98)
        return;
    if (t->frame == 90) {
        heart1_hit(heart1_target, heart1_attacker);
        t->state = -1;
    }
    t->frame++;
}

/* Runs once: starts the timeline and the hit at the first target, and finds the attacker's hand. */
void heart1_begin_task(void)
{
    SVECTOR at;
    BattleTask *tasks;
    HeartTask *t;

    D_80162978[D_8015169C].t.state = -1;
    battle_bone_position(heart1_target, D_801518E4[heart1_target].bone[0], &at);
    tasks = D_80162978;
    t = (HeartTask *)&tasks[battle_task_start(heart1_timeline_task)];
    t->pos = at;
    heart1_find_hand();
    t = (HeartTask *)&D_80162978[battle_task_start(heart1_hit_task)];
    t->pos = at;
}

void heart1_setup(int targets, int attacker)
{
    int i, n;

    heart1_flip = (int *)&D_80162978[battle_task_start(heart1_flip_task)];
    battle_queue_tim(heart1_tim, 0, 0, 0);
    heart1_targets = targets;
    for (i = 0, n = 0; i < 10; i++) {
        if ((targets >> i) & 1 && ++n == 1)
            heart1_target = i;
    }
    heart1_attacker = attacker;
    battle_task_start(heart1_begin_task);
}
