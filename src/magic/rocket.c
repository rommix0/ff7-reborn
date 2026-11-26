/* MAGIC/ROCKET.BIN: 0x801B0000-0x801B1800, then its texture, models, flipbooks and draw records, and past the file its
 * packet buffers. Sound 0x82 at the attacker; for each target, 4 frames apart: smoke puffs off the attacker for 10
 * frames, two sparks thrown out sideways at frame 5 trailing smoke, the rocket at frame 10 flying 20 frames toward the
 * target trailing smoke; at frame 30 a shockwave on the ground under the target (its model morphing as it grows,
 * throwing sparks while the camera shakes), a rising ring and 20 splashes, the screen flashing red (sound 0x176 at
 * the target); the hit at frame 50. Shares its first helpers with ENERGY.BIN and CHO_KYU.BIN. GCC 2.6.3, ASPSX 2.21,
 * -G0, divides checked (--expand-div). */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data; /* [1] its frame count */
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* Every task of the file sees its slot this way. A target's task: pos the attacker's bone 9, vel the target's hit
 * bone. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short pad14;
    short spin; /* a splash's turn about z */
    short pad18;
    short kind; /* a puff's kind, a flipbook frame */
    short target;
} RocketTask;

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(int id, int actor, int pan); /* the file's own prototype: no narrowing */
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_ease_start(int to, int n);
int battle_task60_start(void (*fn)(void));
int rsin(int a);
int rcos(int a);
int ratan2(int y, int x);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);

extern short D_801590D4;    /* the battle task running */
extern struct {
    unsigned char r, g, b;
} D_800F5B70; /* the far colour */
extern BattleVec D_801031E8; /* the camera's target */

extern unsigned char rocket_texture[];  /* the texture */
extern SVECTOR rocket_shockwave_small[], rocket_shockwave_grown[]; /* the shockwave's vertices, small and grown */
extern unsigned char rocket_shockwave_model[];  /* the shockwave's model, its vertices morphed between the two */
extern unsigned char rocket_shockwave_model2[], rocket_shockwave_model3[]; /* its other two models */
extern int rocket_spark_frames;              /* the sparks' frames */
extern BattleSpriteSet rocket_puff;  /* a puff */
extern unsigned char *rocket_puff_flipbooks[]; /* by kind: a puff's flipbook */
extern short rocket_puff_scales[];          /* by kind: a puff's scale */
extern BattleSpriteSet rocket_spark;  /* a spark */
extern VECTOR rocket_scale;           /* the rocket's scale */
extern BattleDraw rocket_draw;       /* the rocket */
extern SVECTOR rocket_rot;          /* the rocket's turn */
extern BattleSpriteSet rocket_flame;  /* the rocket's flame */
extern BattleSpriteSet rocket_splash;  /* a splash */
extern SVECTOR rocket_ring_rot;          /* the rising ring's turn */
extern BattleDraw rocket_ring_draw;       /* the rising ring */
extern short rocket_shockwave_fade;            /* the shockwave's fade */
extern BattleDraw rocket_shockwave_draw;       /* the shockwave */
extern unsigned char rocket_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *rocket_packet;            /* the next free packet */

void rocket_begin(int targets, int attacker);
void rocket_shockwave_task(void);

void rocket_start(int targets, int attacker)
{
    rocket_begin(targets, attacker);
}

/* The middle of the targets' hit bones; nothing here calls it. */
void rocket_targets_middle(short mask, SVECTOR *out)
{
    VECTOR sum;
    SVECTOR p;
    short i, n;

    n = 0;
    sum.vx = sum.vy = sum.vz = 0;
    for (i = 0; i < 10; i++) {
        if (mask >> i & 1) {
            battle_bone_position(i, D_801518E4[i].bone[0], &p);
            n++;
            sum.vx += p.vx;
            sum.vy += p.vy;
            sum.vz += p.vz;
        }
    }
    out->vx = sum.vx / n;
    out->vy = sum.vy / n;
    out->vz = sum.vz / n;
}

/* A vector of y base +- range, tipped a little at random. */
void rocket_tipped_vector(short base, short range, SVECTOR *out)
{
    SVECTOR v, r;
    MATRIX m;

    v.vx = v.vz = 0;
    v.vy = base + (rand() % range * 2 - range);
    r.vy = 0;
    r.vx = rand() % 800 - 400;
    r.vz = rand() % 800 - 400;
    RotMatrix(&r, &m);
    ApplyMatrixSV(&m, &v, out);
}

/* Sets the GTE to draw at pos turned by rot and scaled, pushed dist away from the eye; nothing here calls it. */
void rocket_set_gte(SVECTOR *pos, SVECTOR *rot, short scale, int dist)
{
    MATRIX m, r;
    VECTOR n;
    long flag;
    short i;

    for (i = 0; i < 3; i++)
        m.m[0][i] = m.m[1][i] = m.m[2][i] = 0;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(pos, (VECTOR *)m.t, &flag);
    if (dist) {
        VectorNormal((VECTOR *)m.t, &n);
        m.t[0] += dist * n.vx >> 12;
        m.t[1] += dist * n.vy >> 12;
        m.t[2] += dist * n.vz >> 12;
    }
    m.m[0][0] = m.m[1][1] = m.m[2][2] = scale;
    RotMatrixYXZ(rot, &r);
    MulMatrix(&m, &r);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void rocket_flip_task(void)
{
    RocketTask *t = (RocketTask *)&D_80162978[D_8015169C];

    rocket_packet = rocket_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A puff of smoke, once through its kind's flipbook at its kind's scale; kind 0 drifts by vel. */
void rocket_puff_task(void)
{
    RocketTask *t = (RocketTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, rocket_puff_scales[t->kind], 0);
    rocket_puff.frame = t->frame;
    rocket_puff.data = rocket_puff_flipbooks[t->kind];
    rocket_packet = battle_draw_sprite_set(&rocket_puff, D_801517C0->ot, 12, rocket_packet);
    if (D_80062D98)
        return;
    if (t->kind <= 0) {
        t->pos.vx += t->vel.vx;
        t->pos.vy += t->vel.vy;
        t->pos.vz += t->vel.vz;
    }
    if (++t->frame == ((int *)rocket_puff_flipbooks[t->kind])[1])
        t->state = -1;
}

/* A spark of the shockwave (a battle task): its flipbook at pos, darkening. */
void rocket_spark_task(void)
{
    RocketTask *t = (RocketTask *)&D_801621F0[D_801590D4];

    battle_place_scaled(&t->pos, 0x1800, 0);
    rocket_spark.frame = t->frame;
    rocket_spark.r = rocket_spark.g = rocket_spark.b = 0x40 - t->frame * 4;
    D_80163C74 = battle_draw_sprite_set(&rocket_spark, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= rocket_spark_frames)
        t->state = -1;
}

/* A spark thrown off the attacker, falling, leaving smoke; 10 frames. */
void rocket_debris_task(void)
{
    RocketTask *t = (RocketTask *)&D_80162978[D_8015169C];
    RocketTask *n;

    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    t->vel.vy += 40;
    n = (RocketTask *)&D_80162978[battle_task_start(rocket_puff_task)];
    n->pos.vx = t->pos.vx;
    n->pos.vy = t->pos.vy;
    n->pos.vz = t->pos.vz;
    n->vel.vx = t->vel.vx >> 1;
    n->vel.vy = t->vel.vy >> 1;
    n->vel.vz = t->vel.vz >> 1;
    n->kind = 1;
    if (++t->frame == 10)
        t->state = -1;
}

/* The rocket, turned along its flight, its flame and a trail of smoke; falling a little, 20 frames. */
void rocket_flight_task(void)
{
    RocketTask *t = (RocketTask *)&D_80162978[D_8015169C];
    RocketTask *n;
    MATRIX look, m, w;

    battle_look_matrix(&t->vel, &look);
    RotMatrix(&rocket_rot, &m);
    MulMatrix0(&look, &m, &m);
    ScaleMatrix(&m, &rocket_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    rocket_packet = battle_draw_part(&rocket_draw, D_801517C0->ot, 12, rocket_packet);
    battle_place_scaled(&t->pos, 0x2000, 0);
    rocket_flame.frame = t->frame % 3;
    rocket_packet = battle_draw_sprite_set(&rocket_flame, D_801517C0->ot, 12, rocket_packet);
    if (D_80062D98)
        return;
    n = (RocketTask *)&D_80162978[battle_task_start(rocket_puff_task)];
    n->pos.vx = t->pos.vx;
    n->pos.vy = t->pos.vy;
    n->pos.vz = t->pos.vz;
    n->kind = 3;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    t->vel.vy += 30;
    if (++t->frame == 20)
        t->state = -1;
}

/* A splash thrown off the ground, bouncing, 30 frames. */
void rocket_splash_task(void)
{
    RocketTask *t = (RocketTask *)&D_80162978[D_8015169C];
    MATRIX r, m;
    SVECTOR rot;
    long flag;
    short i, grey;

    for (i = 0; i < 3; i++)
        m.m[0][i] = m.m[1][i] = m.m[2][i] = 0;
    if (t->frame < 22)
        grey = 8;
    else
        grey = 30 - t->frame;
    rot.vx = rot.vy = 0;
    rot.vz = t->spin;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&t->pos, (VECTOR *)m.t, &flag);
    m.m[0][0] = m.m[1][1] = m.m[2][2] = 0x2000;
    RotMatrixYXZ(&rot, &r);
    MulMatrix(&m, &r);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    rocket_splash.frame = t->kind;
    rocket_splash.code = grey == 8 ? 0x2C : 0x2E;
    rocket_splash.r = rocket_splash.g = rocket_splash.b = grey << 4;
    D_80163C74 = battle_draw_sprite_set(&rocket_splash, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    if (t->pos.vy > 0) {
        t->pos.vy = 0;
        t->vel.vy *= -1;
    }
    t->vel.vy += 20;
    t->spin += 0x200;
    if (++t->frame == 30)
        t->state = -1;
}

/* A ring rising at the target, growing, 15 frames. */
void rocket_ring_task(void)
{
    RocketTask *t = (RocketTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    VECTOR scale;

    RotMatrix(&rocket_ring_rot, &m);
    scale.vx = scale.vy = scale.vz = t->frame * 1500;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    rocket_ring_draw.shade = t->frame * 256;
    rocket_packet = battle_draw_part(&rocket_ring_draw, D_801517C0->ot, 12, rocket_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 15)
        t->state = -1;
}

/* The shockwave on the ground at the target: three layers turning and growing, the first morphing from its small
 * shape to its grown one over 30 frames, throwing sparks for 22 frames while the camera shakes; fading from 23. */
#ifdef NON_MATCHING
/* The morph loop: the game tests the pause flag through a byte copy (andi) and keeps the vertex count in a second
 * register (a few forms of the count and the test tried). */
void rocket_shockwave_task(void)
{
    RocketTask *t = (RocketTask *)&D_80162978[D_8015169C];
    RocketTask *n;
    MATRIX m, w;
    SVECTOR r, pad0; /* pad0, pad1 unused: the game's frame has room for them */
    VECTOR pad1, scale;
    SVECTOR *from, *to, *v;
    short i, a, d;
    int count;

    r.vy = t->frame * 32;
    r.vx = r.vz = 0;
    RotMatrix(&r, &m);
    scale.vx = scale.vy = scale.vz = t->frame * 400 + 0x1000;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    rocket_shockwave_draw.flags = 0;
    rocket_shockwave_draw.model = rocket_shockwave_model;
    rocket_shockwave_draw.shade = rocket_shockwave_fade << 4;
    rocket_packet = battle_draw_part(&rocket_shockwave_draw, D_801517C0->ot, 12, rocket_packet);
    rocket_shockwave_draw.flags = 0x28;
    rocket_shockwave_draw.model = rocket_shockwave_model2;
    rocket_packet = battle_draw_part(&rocket_shockwave_draw, D_801517C0->ot, 12, rocket_packet);
    rocket_shockwave_draw.flags = 0xA8;
    rocket_shockwave_draw.model = rocket_shockwave_model3;
    rocket_shockwave_draw.shade = 0x1000 - rocket_shockwave_fade * 512;
    rocket_packet = battle_draw_part(&rocket_shockwave_draw, D_801517C0->ot, 12, rocket_packet);
    if (D_80062D98)
        return;
    from = rocket_shockwave_small;
    to = rocket_shockwave_grown;
    v = (SVECTOR *)(rocket_shockwave_model + 4);
    count = *(short *)rocket_shockwave_model / 8;
    for (i = 0; i < count; i++) {
        v[i].vx = from[i].vx + (to[i].vx - from[i].vx) * t->frame / 30;
        v[i].vy = from[i].vy + (to[i].vy - from[i].vy) * t->frame / 30;
        v[i].vz = from[i].vz + (to[i].vz - from[i].vz) * t->frame / 30;
    }
    if (t->frame < 22) {
        d = t->frame * 80;
        for (i = 0; i < 4; i++) {
            a = rand() % 4096;
            n = (RocketTask *)&D_801621F0[battle_task60_start(rocket_spark_task)];
            n->pos.vx = t->pos.vx + (rcos(a) * d >> 12);
            n->pos.vz = t->pos.vz + (rsin(a) * d >> 12);
            n->pos.vy = -150;
            n->kind = 2;
        }
    }
    D_801031E8.y += (short)(t->frame % 2) * 16 - 8;
    if (t->frame >= 23)
        rocket_shockwave_fade--;
    if (++t->frame == 30)
        t->state = -1;
}
#else
INCLUDE_ASM("asm/magic/rocket/nonmatchings/rocket", rocket_shockwave_task);
#endif

/* A target's run, 60 frames: smoke off the attacker to frame 10, two sparks at 5, the rocket at 10; the shockwave,
 * ring, splashes and a red flash at 30; the hit at 50. */
void rocket_target_task(void)
{
    RocketTask *t = (RocketTask *)&D_80162978[D_8015169C];
    RocketTask *n;
    long unused[14]; /* the game's frame has these, which nothing touches */
    short i, a, ry;
    int turn;

    if (D_80062D98)
        return;
    if (t->frame < 10) {
        for (i = 0; i < 4; i++) {
            n = (RocketTask *)&D_80162978[battle_task_start(rocket_puff_task)];
            n->pos.vx = t->pos.vx;
            n->pos.vy = t->pos.vy;
            n->pos.vz = t->pos.vz;
            a = rand() % 4096;
            n->vel.vx = (unsigned)(rcos(a) * 5) >> 8;
            n->vel.vz = (unsigned)(rsin(a) * 5) >> 8;
            n->vel.vy = -rand() % 80;
            n->kind = 0;
        }
    }
    if (t->frame == 5) {
        ry = ratan2(t->vel.vx - t->pos.vx, t->vel.vz - t->pos.vz);
        for (i = 0; i < 2; i++) {
            n = (RocketTask *)&D_80162978[battle_task_start(rocket_debris_task)];
            n->pos.vx = t->pos.vx;
            n->pos.vy = t->pos.vy;
            turn = ry - 300 + i * 600;
            n->pos.vz = t->pos.vz;
            n->vel.vx = (unsigned)(rsin(turn) * 75) >> 11;
            n->vel.vz = (unsigned)(rcos(turn) * 75) >> 11;
            n->vel.vy = -rand() % 200 - 200;
        }
    }
    if (t->frame == 10) {
        n = (RocketTask *)&D_80162978[battle_task_start(rocket_flight_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        n->vel.vx = (t->vel.vx - t->pos.vx) / 20;
        n->vel.vy = -300;
        n->vel.vz = (t->vel.vz - t->pos.vz) / 20;
    }
    if (t->frame == 50)
        battle_queue_target_hit(t->target);
    if (t->frame == 30) {
        n = (RocketTask *)&D_80162978[battle_task_start(rocket_shockwave_task)];
        n->pos.vx = t->vel.vx;
        n->pos.vy = 0;
        n->pos.vz = t->vel.vz;
        n = (RocketTask *)&D_80162978[battle_task_start(rocket_ring_task)];
        n->pos.vx = t->vel.vx;
        n->pos.vy = -300;
        n->pos.vz = t->vel.vz;
        for (i = 0; i < 20; i++) {
            n = (RocketTask *)&D_80162978[battle_task_start(rocket_splash_task)];
            n->pos.vx = t->vel.vx;
            n->pos.vz = t->vel.vz;
            n->pos.vy = 0;
            rocket_tipped_vector(-250, 100, &n->vel);
            n->kind = rand() % 7;
        }
        battle_ease_start(0x1000, 10);
        D_800F5B70.r = 0x20;
        D_800F5B70.g = 0;
        D_800F5B70.b = 0;
        battle_play_effect_at_actor(0x176, t->target, 0x40);
    }
    if (++t->frame == 60) {
        battle_ease_start(0, 10);
        t->state = -1;
    }
}

void rocket_target(int target, int attacker)
{
    RocketTask *t = (RocketTask *)&D_80162978[battle_task_start(rocket_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &t->pos);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->vel);
    t->target = target;
}

void rocket_begin(int targets, int attacker)
{
    battle_task_start(rocket_flip_task);
    battle_queue_tim(rocket_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, rocket_target);
    battle_play_effect_at_actor(0x82, attacker, 0x40);
}
