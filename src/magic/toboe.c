/* MAGIC/TOBOE.BIN: 0x801B0000-0x801B089C, then its texture, ring models and packet buffers. A howl: for 10 frames a
 * ring leaves the attacker's mouth each frame and flies to the target over 20 frames, widening; at frame 20 a ring
 * grows on the target and for 8 frames 2 sparks a frame burst out of it, fading; the hit at frame 40. Sound 0x60.
 * GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

typedef struct {
    short state, frame;
} ToboeFlip;

/* A ring (pos flying along v, widening by scale) or a spark (pos drifting by v at size scale). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v;
    short scale;
} ToboePiece;

/* A target's task: from the attacker's mouth to the target's hit bone. */
typedef struct {
    short state, frame;
    SVECTOR from;
    SVECTOR to;
    short pad14[2];
    short target;
} ToboeTarget;

MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
SVECTOR *RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
BattleHitRequest *battle_new_hit_request(int kind);

extern unsigned char toboe_texture[];       /* the texture */
extern BattleSpriteSet toboe_spark;       /* the spark */
extern BattleDraw toboe_ring_draw;            /* the flying ring */
extern SVECTOR toboe_ring_tilt;               /* the flying ring's tilt */
extern BattleDraw toboe_target_ring_draw;            /* the ring on the target */
extern SVECTOR toboe_target_ring_rot;               /* its turn */
extern unsigned char toboe_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *toboe_packet;                 /* the next free packet */

void toboe_begin(int targets, int attacker);

void toboe_start(int targets, int attacker)
{
    toboe_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void toboe_flip_task(void)
{
    ToboeFlip *t = (ToboeFlip *)&D_80162978[D_8015169C];

    toboe_packet = toboe_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A spark: 12 frames drifting, fading. */
void toboe_spark_task(void)
{
    ToboePiece *t = (ToboePiece *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, t->scale, 0);
    toboe_spark.r = toboe_spark.g = toboe_spark.b = 0x80 - t->frame * 10;
    toboe_packet = battle_draw_sprite_set(&toboe_spark, D_801517C0->ot, 12, toboe_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->v.vx;
    t->pos.vy += t->v.vy;
    t->pos.vz += t->v.vz;
    if (++t->frame == 12)
        t->state = -1;
}

/* A ring: 20 frames on its way, widening. */
void toboe_ring_task(void)
{
    ToboePiece *t = (ToboePiece *)&D_80162978[D_8015169C];
    MATRIX m, out, look;
    VECTOR scale;

    battle_look_matrix(&t->v, &look);
    RotMatrixYXZ(&toboe_ring_tilt, &m);
    MulMatrix0(&look, &m, &m);
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &out);
    SetRotMatrix(&out);
    SetTransMatrix(&out);
    SetFarColor(0, 0, 0);
    toboe_packet = battle_draw_part(&toboe_ring_draw, D_801517C0->ot, 12, toboe_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->v.vx;
    t->pos.vy += t->v.vy;
    t->pos.vz += t->v.vz;
    t->scale += 400;
    if (++t->frame == 20)
        t->state = -1;
}

/* A ring growing at the target for 15 frames, brightening. */
void toboe_target_ring_task(void)
{
    ToboePiece *t = (ToboePiece *)&D_80162978[D_8015169C];
    MATRIX m, r;
    long flag;
    short i;
    int shade;

    for (i = 0; i < 3; i++)
        m.m[0][i] = m.m[1][i] = m.m[2][i] = 0;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&t->pos, (VECTOR *)m.t, &flag);
    m.m[0][0] = m.m[1][1] = m.m[2][2] = t->frame * 600 + 0x800;
    RotMatrixYXZ(&toboe_target_ring_rot, &r);
    MulMatrix(&m, &r);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    shade = t->frame << 8;
    toboe_target_ring_draw.shade = shade;
    toboe_packet = battle_draw_part(&toboe_target_ring_draw, D_801517C0->ot, 12, toboe_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 15)
        t->state = -1;
}

void toboe_target_task(void)
{
    BattleTask *tasks = D_80162978;
    ToboeTarget *t = (ToboeTarget *)&tasks[D_8015169C];
    ToboePiece *p;
    MATRIX m;
    SVECTOR unused, r, v; /* the game's frame has 8 bytes nothing uses */
    long flag;
    short i;

    if (D_80062D98)
        return;
    if (t->frame < 10) {
        p = (ToboePiece *)&tasks[battle_task_start(toboe_ring_task)];
        p->pos.vx = t->from.vx;
        p->pos.vy = t->from.vy;
        p->pos.vz = t->from.vz;
        p->v.vx = (t->to.vx - t->from.vx) / 20;
        p->v.vy = (t->to.vy - t->from.vy) / 20;
        p->v.vz = (t->to.vz - t->from.vz) / 20;
        p->scale = 0x800;
    }
    if (t->frame == 20) {
        p = (ToboePiece *)&tasks[battle_task_start(toboe_target_ring_task)];
        p->pos.vx = t->to.vx;
        p->pos.vy = t->to.vy;
        p->pos.vz = t->to.vz;
    }
    if (t->frame >= 20 && t->frame < 28) {
        for (i = 0; i < 2; i++) {
            p = (ToboePiece *)&D_80162978[battle_task_start(toboe_spark_task)];
            p->pos.vx = t->to.vx;
            p->pos.vy = t->to.vy;
            p->pos.vz = t->to.vz;
            v.vx = 0;
            v.vy = 0;
            v.vz = 0xA0;
            r.vx = rand() % 4096;
            r.vy = rand() % 4096;
            r.vz = 0;
            RotMatrixYXZ(&r, &m);
            m.t[0] = m.t[1] = m.t[2] = 0;
            SetRotMatrix(&m);
            SetTransMatrix(&m);
            RotTransSV(&v, &p->v, &flag);
            p->scale = (rand() % 4 << 10) + 0x1000;
        }
    }
    if (++t->frame == 40) {
        battle_new_hit_request(4)->actor = t->target;
        t->state = -1;
    }
}

void toboe_target(int target, int attacker)
{
    ToboeTarget *t = (ToboeTarget *)&D_80162978[battle_task_start(toboe_target_task)];
    SVECTOR unused; /* the game's frame has 8 bytes nothing uses */

    battle_bone_position(attacker, D_801518E4[attacker].bone[8], &t->from);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    t->target = target;
}

void toboe_begin(int targets, int attacker)
{
    battle_task_start(toboe_flip_task);
    battle_queue_tim(toboe_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, toboe_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x60, attacker, 0x40);
}
