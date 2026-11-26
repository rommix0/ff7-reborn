/* MAGIC/HEART2.BIN: 0x801B0000-0x801B20E0, then its texture, the heart's model, the hole's sprites, model and draw
 * records, and past the file the packet buffers and the hole's palettes. Club1's swing, close-up and throw with a
 * heart; at frame 90 Dejon's hole opens at the targets' middle, sized by the first target: sparks drawn in, a ring
 * turning over it, and at its frame 20 each target still standing sinks into it (the others are hit). Sound 0x4F.
 * GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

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

/* The hole's tasks (dejon's): a spark's speed and size, a sinking target's own scale and which actor it is. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short scale;
    short actor;
} HeartHole;

/* A sprite as battle_draw_sprite draws it (battle_scene.c's BattleSprite, its colour as bytes). */
typedef struct {
    unsigned int xy;
    unsigned char u, v, w, h;
    unsigned char r, g, b, code;
    unsigned int tpage_clut;
} BattleSprite;

/* battle_scene.c's BattleSpriteSet. */
typedef struct {
    unsigned char *data;
    unsigned int rgbc;
    unsigned short frame, clut;
} BattleSpriteSet;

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
int rand(void);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite(BattleSprite *s, unsigned int *ot, int shift, POLY_FT4 *p);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_load_image(RECT *rect, void *p);
void battle_actor_ready(unsigned char actor);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);

extern BattleVec D_80158D00; /* the camera's eye */
extern short D_801517B4; /* the actors still standing, a bit each */

extern unsigned char heart2_tim[]; /* the heart's texture (a TIM) */
extern unsigned char heart2_heart_model[]; /* the heart */
extern VECTOR heart2_ahead; /* ahead: 0, 0, -1 */
extern VECTOR heart2_across; /* across: 1, 0, 0 */
extern unsigned short heart2_colors[15]; /* the texture's palette, colours 1-15: cycled */
extern BattleSpriteSet heart2_hole0, heart2_hole1; /* the hole */
extern MATRIX heart2_hole_matrix; /* the hole lying on the ground: its size set each frame */
extern RECT heart2_palette_rect; /* where the hole's palette goes */
extern BattleSprite heart2_spark; /* a spark */
extern SVECTOR heart2_ring_rot; /* the ring's turn */
extern VECTOR heart2_ring_scale; /* the ring's scale */
extern BattleDraw heart2_ring_draw; /* the ring */
extern unsigned char heart2_packets0[0xC000], heart2_packets1[0xC000]; /* the packets of this frame and the last */
extern unsigned int *heart2_packet; /* the next free packet */
extern int *heart2_flip; /* the flip task's record */
extern int heart2_targets; /* the targets */
extern int heart2_target; /* the first target */
extern int heart2_attacker; /* the attacker */
extern int heart2_hole_size; /* the hole's size, by the target's */
extern int heart2_spark_spread; /* how far out the sparks start */
extern int heart2_ring_size; /* the ring's size */
extern int heart2_spark_min, heart2_spark_max; /* the sparks' smallest and largest size */
extern unsigned short heart2_palettes[15][16]; /* the hole's palette each frame of its cycle */
extern SVECTOR heart2_middle; /* the targets' middle */
extern SVECTOR heart2_hand; /* the attacker's hand, raised; .pad the attacker's facing */
extern VECTOR heart2_hand_ahead, heart2_hand_across; /* the attacker's ahead and across */

void heart2_setup(int targets, int attacker);
void heart2_open_hole(int target, int attacker);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void heart2_flip_task(void)
{
    heart2_packet = !D_800F8368 ? (unsigned int *)heart2_packets0 : (unsigned int *)heart2_packets1;
    if (D_80162080 < 2)
        *heart2_flip = -1;
}

void heart2_start(int targets, int attacker)
{
    heart2_setup(targets, attacker);
}

/* The angle from a to b, and the axis to turn about (normalised) into axis. */
int heart2_angle_axis(VECTOR *a, VECTOR *b, VECTOR *axis)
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
void heart2_axis_matrix(int angle, MATRIX *m, VECTOR *axis);

#ifdef NON_MATCHING
/* Two temporaries swap: the game keeps x in t4 and 0x1000 in t5 (a dozen forms tried). */
void heart2_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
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
INCLUDE_ASM("asm/magic/heart2/nonmatchings/heart2", heart2_axis_matrix);
#endif

/* Moves p onto the plane through o with the unit normal n. */
void heart2_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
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
short heart2_plane_height(SVECTOR *a, SVECTOR *b, VECTOR *n)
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
void heart2_swing_task(void)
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
    rot.vy = heart2_hand.pad;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    heart2_axis_matrix(-angle, &tilt, &heart2_across);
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
    DRAW->model = heart2_heart_model;
    DRAW->flags = 0;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    heart2_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, heart2_packet);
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
void heart2_closeup_task(void)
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
    DRAW->model = heart2_heart_model;
    DRAW->flags = 0;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    heart2_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, heart2_packet);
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
void heart2_throw_task(void)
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
    DRAW->model = heart2_heart_model;
    DRAW->flags = 0;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    if (t->frame >= 12) {
        DRAW->flags = 8;
        DRAW->shade = 0x80 - (t->frame - 12) * 16;
    }
    heart2_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, heart2_packet);
    if (t->frame >= 20)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame == 10) {
        pan = battle_pan_of(&t->pos);
        if (pan > 64)
            battle_effect_at_bone(heart2_target, 0x118);
        else
            battle_effect_at_bone(heart2_target, 0x18);
        battle_sound(0x20, pan, 0x1D8);
    }
    t->pos.vx += t->vx;
    t->pos.vz += t->vz;
    t->frame++;
    t->vx += t->vx >> 4;
    t->vz += t->vz >> 4;
}

/* The effect's timeline: the swing at frame 2, the close-up at 24, the throw at 72; done at 90. */
void heart2_timeline_task(void)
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
        c = (HeartTask *)&D_80162978[battle_task_start(heart2_swing_task)];
        c->pos = heart2_hand;
        n = D_801518E4[heart2_attacker].node.pos.vy - heart2_hand.vy;
        if (n < 0)
            n = -n;
        c->vy = -300;
        c->pos.pad = n;
        c->scale = 0x2000;
        battle_sound(0x20, battle_pan_of(&heart2_hand), 0x1D5);
    }
    if (t->frame == 24) {
        c = (HeartTask *)&D_80162978[battle_task_start(heart2_closeup_task)];
        c->pos.vy = -266;
        c->vy = 33;
        c->turn = 0;
        battle_sound(0x20, 0x40, 0x1D6);
    }
    if (t->frame == 72) {
        battle_bone_position(heart2_target, D_801518E4[heart2_target].bone[0], &t->pos);
        dir.vx = t->pos.vx - D_80158D00.x;
        dir.vy = 0;
        dir.vz = t->pos.vz - D_80158D00.z;
        n = SquareRoot0(VectorNormal(&dir, &dir)) / 12;
        turn = heart2_angle_axis(&heart2_ahead, &dir, &axis);
        heart2_axis_matrix(turn, &m, &axis);
        ApplyMatrixLV(&m, &heart2_ahead, &dir);
        if (axis.vy < 0)
            turn = -turn;
        c = (HeartTask *)&D_80162978[battle_task_start(heart2_throw_task)];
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
void heart2_find_hand(void)
{
    SVECTOR rot;
    MATRIX m;

    battle_bone_position(heart2_attacker, D_801518E4[heart2_attacker].bone[10], &heart2_hand);
    heart2_hand.vy -= 0xE0;
    heart2_hand.pad = D_801518E4[heart2_attacker].node.rot.vy;
    rot.vx = 0;
    rot.vy = heart2_hand.pad;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    ApplyMatrixLV(&m, &heart2_ahead, &heart2_hand_ahead);
    ApplyMatrixLV(&m, &heart2_across, &heart2_hand_across);
}

/* The hole: opens over 20 frames, holds 40, closes over 10, its palette cycling. The kill branch jumps to the end
 * (goto, not return) so it stays where it is written: the game's block order. */
void heart2_hole_task(void)
{
    HeartHole *t = (HeartHole *)&D_80162978[D_8015169C];
    MATRIX m;
    int n, open;

    n = t->frame;
    if (n < 20)
        open = n * heart2_hole_size / 20;
    else if ((n -= 20) < 40)
        open = heart2_hole_size;
    else if ((n -= 40) < 10)
        open = -heart2_hole_size * n / 10 + heart2_hole_size;
    else {
        t->state = -1;
        goto end;
    }
    heart2_hole_matrix.m[0][0] = heart2_hole_matrix.m[2][1] = open;
    heart2_hole_matrix.m[1][2] = -open;
    heart2_hole_matrix.t[0] = t->pos.vx;
    heart2_hole_matrix.t[1] = 0;
    heart2_hole_matrix.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &heart2_hole_matrix, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    heart2_packet = (unsigned int *)battle_draw_sprite_set(&heart2_hole1, D_801517C0->ot, 12, (POLY_FT4 *)heart2_packet);
    heart2_packet = (unsigned int *)battle_draw_sprite_set(&heart2_hole0, D_801517C0->ot, 12, (POLY_FT4 *)heart2_packet);
    battle_queue_load_image(&heart2_palette_rect, heart2_palettes[(short)(t->frame % 15)]);
    if (!D_80062D98)
        t->frame++;
end:;
}

/* A spark drawn in to the hole, bobbing, 32 frames. */
void heart2_spark_task(void)
{
    HeartHole *t = (HeartHole *)&D_80162978[D_8015169C];
    SVECTOR p;
    int n, grey;

    n = t->frame;
    if (n < 2) {
        grey = n << 6;
        goto set;
    }
    if ((n -= 2) < 30) {
        grey = 0x80;
    set:
        heart2_spark.r = heart2_spark.g = heart2_spark.b = grey;
    } else {
        t->state = -1;
        return;
    }
    p.vx = t->pos.vx;
    p.vy = t->pos.vy - (rsin(t->frame << 6) * 1000 >> 12);
    p.vz = t->pos.vz;
    battle_place_scaled(&p, t->scale, 0);
    heart2_packet = (unsigned int *)battle_draw_sprite(&heart2_spark, D_801517C0->ot, 12, (POLY_FT4 *)heart2_packet);
    if (D_80062D98)
        return;
    t->frame++;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
}

/* The ring turning over the hole: grows over 20 frames, holds 30, fades over 10. */
void heart2_ring_task(void)
{
    HeartHole *t = (HeartHole *)&D_80162978[D_8015169C];
    MATRIX m, out;
    int n;

    n = t->frame;
    if (n < 20) {
        heart2_ring_draw.shade = 0x80;
        heart2_ring_scale.vx = heart2_ring_scale.vz = n * heart2_ring_size / 20;
    } else if ((n -= 20) < 30) {
        heart2_ring_draw.shade = 0x80;
        heart2_ring_scale.vx = heart2_ring_scale.vz = heart2_ring_size;
    } else if ((n -= 30) < 10) {
        heart2_ring_scale.vx = heart2_ring_scale.vz = heart2_ring_size;
        heart2_ring_draw.shade = -(n << 7) / 10 + 0x80;
    } else {
        t->state = -1;
        goto end;
    }
    heart2_ring_rot.vy = t->frame * 32;
    RotMatrixYXZ(&heart2_ring_rot, &m);
    ScaleMatrix(&m, &heart2_ring_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = 0;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &out);
    SetRotMatrix(&out);
    SetTransMatrix(&out);
    heart2_packet = battle_draw_part(&heart2_ring_draw, D_801517C0->ot, 12, heart2_packet);
    if (!D_80062D98)
        t->frame++;
end:;
}

/* A target sinking into the hole and shrinking for 30 frames; then it is put at the hole's middle at its own scale
 * (hidden by its state) and its turn handed back. */
void heart2_sink_task(void)
{
    HeartHole *t = (HeartHole *)&D_80162978[D_8015169C];

    if (D_80062D98)
        return;
    if (t->frame >= 30) {
        D_801518E4[t->actor].node.pos = t->pos;
        D_801518E4[t->actor].scale = t->scale;
        battle_actor_ready(t->actor);
        t->state = -1;
        return;
    }
    D_801518E4[t->actor].scale = t->scale + -t->scale * t->frame / 30;
    D_801518E4[t->actor].node.pos.vx += t->vel.vx;
    D_801518E4[t->actor].node.pos.vy += t->vel.vy;
    D_801518E4[t->actor].node.pos.vz += t->vel.vz;
    t->frame++;
}

/* The hole's clock, 30 frames: the hole, 3 sparks a frame, the ring at 2; at 20 the targets still standing sink, the
 * others are hit. */
void heart2_hole_clock_task(void)
{
    HeartHole *t = (HeartHole *)&D_80162978[D_8015169C];
    HeartHole *p;
    int i, bit;

    if (D_80062D98)
        return;
    if (!t->frame) {
        p = (HeartHole *)&D_80162978[battle_task_start(heart2_hole_task)];
        p->pos = heart2_middle;
    }
    if (t->frame >= 0 && t->frame < 30) {
        for (i = 0; i < 3; i++) {
            p = (HeartHole *)&D_80162978[battle_task_start(heart2_spark_task)];
            p->pos.vx = heart2_middle.vx + rand() % (heart2_spark_spread * 2) - heart2_spark_spread;
            p->pos.vy = -rand() % heart2_spark_spread;
            p->pos.vz = heart2_middle.vz + rand() % (heart2_spark_spread * 2) - heart2_spark_spread;
            p->vel.vx = (heart2_middle.vx - p->pos.vx) / 32;
            p->vel.vy = -p->pos.vy / 32;
            p->vel.vz = (heart2_middle.vz - p->pos.vz) / 32;
            p->scale = heart2_spark_min + rand() % (heart2_spark_max - heart2_spark_min);
        }
    }
    if (t->frame == 2) {
        p = (HeartHole *)&D_80162978[battle_task_start(heart2_ring_task)];
        p->pos = heart2_middle;
        p->pos.vy = 0;
    }
    if (t->frame == 20) {
        for (i = 0; i < 10; i++) {
            bit = 1 << i;
            if (heart2_targets & bit) {
                if (D_801517B4 >> i & 1) {
                    p = (HeartHole *)&D_80162978[battle_task_start(heart2_sink_task)];
                    p->pos = D_801518E4[i].node.pos;
                    p->scale = D_801518E4[i].scale;
                    p->actor = i;
                    p->vel.vx = (heart2_middle.vx - p->pos.vx) / 30;
                    p->vel.vy = (heart2_middle.vy - p->pos.vy) / 30;
                    p->vel.vz = (heart2_middle.vz - p->pos.vz) / 30;
                } else
                    battle_queue_target_hit(i);
            }
        }
    }
    if (t->frame == 30)
        t->state = -1;
    t->frame++;
}

/* The hole at the targets' middle: its palette's cycle built, then its clock and sound 0x4F. */
void heart2_open_hole(int target, int attacker)
{
    int i, j;
    unsigned short c, *color;

    battle_targets_middle(heart2_targets, &heart2_middle);
    color = heart2_colors;
    for (i = 0; i < 15; i++) {
        c = *color++;
        heart2_palettes[i][0] = 0;
        for (j = 0; j < 15; j++)
            heart2_palettes[j][(j + i) % 15 + 1] = c;
    }
    battle_task_start(heart2_hole_clock_task);
    battle_sound(0x20, battle_pan_of_targets(heart2_targets), 0x4F);
}

/* At frame 90 sizes the hole by the first target and opens it. */
void heart2_hit_task(void)
{
    HeartTask *t = (HeartTask *)&D_80162978[D_8015169C];
    int size;

    if (D_80062D98)
        return;
    if (t->frame == 90) {
        size = D_801518E4[heart2_target].size + 0xE0;
        if (size > 0x76C)
            size = 0x76C;
        heart2_hole_size = (size << 12) / 560;
        heart2_spark_spread = size * 5000 / 1295;
        heart2_ring_size = heart2_hole_size * 0x3000 / 0x2500;
        heart2_spark_min = heart2_hole_size * 0x500 / 0x2500;
        heart2_spark_max = heart2_hole_size * 0x1200 / 0x2500;
        heart2_open_hole(heart2_target, heart2_attacker);
        t->state = -1;
    }
    t->frame++;
}

/* Runs once: starts the timeline and the hole's opener at the first target, and finds the attacker's hand. */
void heart2_begin_task(void)
{
    SVECTOR at;
    BattleTask *tasks;
    HeartTask *t;

    D_80162978[D_8015169C].t.state = -1;
    battle_bone_position(heart2_target, D_801518E4[heart2_target].bone[0], &at);
    tasks = D_80162978;
    t = (HeartTask *)&tasks[battle_task_start(heart2_timeline_task)];
    t->pos = at;
    heart2_find_hand();
    t = (HeartTask *)&D_80162978[battle_task_start(heart2_hit_task)];
    t->pos = at;
}

void heart2_setup(int targets, int attacker)
{
    int i, n;

    heart2_flip = (int *)&D_80162978[battle_task_start(heart2_flip_task)];
    battle_queue_tim(heart2_tim, 0, 0, 0);
    heart2_targets = targets;
    for (i = 0, n = 0; i < 10; i++) {
        if ((targets >> i) & 1 && ++n == 1)
            heart2_target = i;
    }
    heart2_attacker = attacker;
    battle_task_start(heart2_begin_task);
}
