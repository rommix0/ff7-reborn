/* MAGIC/RMISSILE.BIN: 0x801B0000-0x801B178C, then its texture, models, flipbooks and draw records, and past the file
 * its packet buffers. For each target, 4 frames apart: two missiles leave the attacker (frames 0 and 5, sound 0x82 at
 * the attacker), each flying 20 frames toward the target with a trail of smoke and a spray of sparks; at frame 20 a
 * shockwave on the ground under the target throwing sparks while the camera shakes, a rising ring and 20 splashes
 * (sound 0x176 at the target); the hit at frame 50. Shares its first helpers with ENERGY.BIN and CHO_KYU.BIN. GCC
 * 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* Every task of the file sees its slot this way. A target's task: pos the attacker's hit bone, vel the target's. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short ry;   /* a missile's heading */
    short spin; /* a splash's turn about z */
    short kind; /* a flipbook frame */
    short fall; /* a missile's climb, falling off */
    short target, attacker;
} RmissileTask;

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
int battle_task60_start(void (*fn)(void));
int rsin(int a);
int rcos(int a);
int ratan2(int y, int x);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
void RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void RotMatrix(SVECTOR *r, MATRIX *m);
void RotMatrixY(long r, MATRIX *m);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
void AddPrim(void *ot, void *p);

extern short D_801590D4;    /* the battle task running */
extern BattleVec D_801031E8; /* the camera's target */

extern unsigned char rmissile_texture[];                /* the texture */
extern unsigned char rmissile_shockwave_model[], rmissile_shockwave_model2[]; /* the shockwave's models */
extern int rmissile_glow_frames;                           /* the missile's glow's frames */
extern int rmissile_spark_frames;                           /* the sparks' frames */
extern int rmissile_smoke_frames;                           /* the smoke's frames */
extern BattleSpriteSet rmissile_smoke;               /* a puff of smoke */
extern BattleSpriteSet rmissile_spark;               /* a spark of the shockwave */
extern BattleSpriteSet rmissile_splash;               /* a splash */
extern SVECTOR rmissile_ring_rot;                       /* the rising ring's turn */
extern BattleDraw rmissile_ring_draw;                    /* the rising ring */
extern short rmissile_shockwave_fade;                         /* the shockwave's fade */
extern BattleDraw rmissile_shockwave_draw;                    /* the shockwave */
extern VECTOR rmissile_missile_scale;                        /* the missile's scale */
extern BattleDraw rmissile_missile_draw;                    /* the missile */
extern BattleSpriteSet rmissile_glow;               /* the missile's glow */
extern BattleSpriteSet rmissile_trail;               /* its trail */
extern unsigned char rmissile_packets[2][0xC000];      /* the packets of this frame and the last */
extern void *rmissile_packet;                         /* the next free packet */

void rmissile_begin(int targets, int attacker);

void rmissile_start(int targets, int attacker)
{
    rmissile_begin(targets, attacker);
}

/* The middle of the targets' hit bones; nothing here calls it. */
void rmissile_targets_middle(short mask, SVECTOR *out)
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
void rmissile_tipped_vector(short base, short range, SVECTOR *out)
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
void rmissile_set_gte(SVECTOR *pos, SVECTOR *rot, short scale, int dist)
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
void rmissile_flip_task(void)
{
    RmissileTask *t = (RmissileTask *)&D_80162978[D_8015169C];

    rmissile_packet = rmissile_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A puff of smoke; nothing here starts it. */
void rmissile_smoke_task(void)
{
    RmissileTask *t = (RmissileTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2000, 0);
    rmissile_smoke.frame = t->frame;
    rmissile_packet = battle_draw_sprite_set(&rmissile_smoke, D_801517C0->ot, 12, rmissile_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= rmissile_smoke_frames)
        t->state = -1;
}

/* A spark of the shockwave (a battle task): its flipbook at pos. */
void rmissile_spark_task(void)
{
    RmissileTask *t = (RmissileTask *)&D_801621F0[D_801590D4];

    battle_place_scaled(&t->pos, 0x2800, 0);
    rmissile_spark.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&rmissile_spark, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= rmissile_spark_frames)
        t->state = -1;
}

/* A splash thrown off the ground, bouncing, 30 frames. */
void rmissile_splash_task(void)
{
    RmissileTask *t = (RmissileTask *)&D_80162978[D_8015169C];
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
    rmissile_splash.frame = t->kind;
    rmissile_splash.code = grey == 8 ? 0x2C : 0x2E;
    rmissile_splash.r = rmissile_splash.g = rmissile_splash.b = grey << 4;
    D_80163C74 = battle_draw_sprite_set(&rmissile_splash, D_801517C0->ot, 12, D_80163C74);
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
void rmissile_ring_task(void)
{
    RmissileTask *t = (RmissileTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    VECTOR scale;

    RotMatrix(&rmissile_ring_rot, &m);
    scale.vx = scale.vy = scale.vz = t->frame * 1500;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    rmissile_ring_draw.shade = t->frame * 256;
    rmissile_packet = battle_draw_part(&rmissile_ring_draw, D_801517C0->ot, 12, rmissile_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 15)
        t->state = -1;
}

/* The shockwave on the ground at the target: two rings turning opposite ways and growing, throwing sparks for 22
 * frames while the camera shakes; fading from frame 15, 30 frames. */
void rmissile_shockwave_task(void)
{
    RmissileTask *t = (RmissileTask *)&D_80162978[D_8015169C];
    RmissileTask *n;
    MATRIX m, w;
    SVECTOR r, pad0; /* pad0, pad1 unused: the game's frame has room for them */
    VECTOR pad1, scale;
    short i, a, d;

    r.vy = t->frame * 64;
    r.vx = r.vz = 0;
    RotMatrix(&r, &m);
    scale.vx = scale.vy = scale.vz = t->frame * 300 + 0x1000;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    rmissile_shockwave_draw.flags = 0x28;
    rmissile_shockwave_draw.model = rmissile_shockwave_model;
    rmissile_shockwave_draw.shade = rmissile_shockwave_fade << 3;
    rmissile_packet = battle_draw_part(&rmissile_shockwave_draw, D_801517C0->ot, 12, rmissile_packet);
    rmissile_shockwave_draw.flags = 0xA8;
    rmissile_shockwave_draw.model = rmissile_shockwave_model2;
    rmissile_shockwave_draw.shade = 0x1000 - rmissile_shockwave_fade * 512;
    rmissile_packet = battle_draw_part(&rmissile_shockwave_draw, D_801517C0->ot, 12, rmissile_packet);
    r.vy = -t->frame * 64;
    r.vx = r.vz = 0;
    RotMatrix(&r, &m);
    scale.vx = scale.vy = scale.vz = t->frame * 280 + 0x800;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    rmissile_shockwave_draw.flags = 0x28;
    rmissile_shockwave_draw.model = rmissile_shockwave_model;
    rmissile_shockwave_draw.shade = rmissile_shockwave_fade << 3;
    rmissile_packet = battle_draw_part(&rmissile_shockwave_draw, D_801517C0->ot, 12, rmissile_packet);
    if (D_80062D98)
        return;
    if (t->frame < 22) {
        d = t->frame * 80;
        for (i = 0; i < 6; i++) {
            a = rand() % 4096;
            n = (RmissileTask *)&D_801621F0[battle_task60_start(rmissile_spark_task)];
            n->pos.vx = t->pos.vx + (rcos(a) * d >> 12);
            n->pos.vz = t->pos.vz + (rsin(a) * d >> 12);
            n->pos.vy = -150;
            n->kind = 2;
        }
    }
    D_801031E8.y += (short)(t->frame % 2) * 16 - 8;
    if (t->frame >= 15)
        rmissile_shockwave_fade--;
    if (++t->frame == 30)
        t->state = -1;
}

/* A missile: 6 frames rising off the attacker, then flying on to the target, trailing a glow from frame 6 and
 * throwing ten sparks a frame; 20 frames. */
void rmissile_missile_task(void)
{
    RmissileTask *t = (RmissileTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    SVECTOR rot, tip, p, step;
    long flag, z, depth;
    TILE_1 *tile;
    short i;

    rot.vy = rot.vx = -0x400;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    RotMatrixY(t->ry, &m);
    ScaleMatrix(&m, &rmissile_missile_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    rmissile_packet = battle_draw_part(&rmissile_missile_draw, D_801517C0->ot, 12, rmissile_packet);
    rot.vy = t->ry;
    rot.vx = rot.vz = 0;
    tip.vx = tip.vy = 0;
    tip.vz = -100;
    RotMatrixYXZ(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    RotTransSV(&tip, &tip, &flag);
    battle_place_scaled(&tip, 0x2000, 0);
    rmissile_glow.frame = t->frame % rmissile_glow_frames;
    rmissile_packet = battle_draw_sprite_set(&rmissile_glow, D_801517C0->ot, 12, rmissile_packet);
    if (t->frame >= 6) {
        p.vx = tip.vx;
        p.vy = tip.vy;
        p.vz = tip.vz;
        step.vx = -rsin(t->ry) * ((short)(t->frame % 2) * 80 + 80) >> 12;
        step.vz = -rcos(t->ry) * ((short)(t->frame % 2) * 80 + 80) >> 12;
        for (i = 0; i < 12; i++) {
            battle_place_scaled(&p, 0x2000, 0);
            rmissile_trail.frame = i >> 1;
            rmissile_packet = battle_draw_sprite_set(&rmissile_trail, D_801517C0->ot, 12, rmissile_packet);
            p.vx += step.vx;
            p.vz += step.vz;
        }
    }
    if (D_80062D98)
        return;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    for (i = 0; i < 10; i++) {
        p.vx = tip.vx + rand() % 400 - 200;
        p.vy = tip.vy + rand() % 400 - 200;
        p.vz = tip.vz + rand() % 400 - 200;
        tile = rmissile_packet;
        SetTile1(tile);
        tile->code = 0x6A;
        z = RotTransPers(&p, (long *)&tile->x0, &depth, &flag);
        if (z > 0) {
            tile->r0 = 0x80;
            tile->g0 = 0x40;
            tile->b0 = 0x20;
            AddPrim(&D_801517C0->ot[z >> 2], tile);
            rmissile_packet = tile + 1;
        }
    }
    if (t->frame < 6) {
        t->pos.vx += t->vel.vx >> 2;
        t->pos.vy += (t->vel.vy >> 2) + t->fall;
        t->pos.vz += t->vel.vz >> 2;
        t->fall -= 5;
    }
    if (t->frame >= 6) {
        t->pos.vx += t->vel.vx;
        t->pos.vy += t->vel.vy - 10;
        t->pos.vz += t->vel.vz;
    }
    if (++t->frame == 20)
        t->state = -1;
}

/* A target's run, 60 frames: missiles at frames 0 and 5; the shockwave, ring and splashes at 20; the hit at 50. */
void rmissile_target_task(void)
{
    RmissileTask *t = (RmissileTask *)&D_80162978[D_8015169C];
    RmissileTask *n;
    long unused[14]; /* the game's frame has these, which nothing touches */
    short i;

    if (D_80062D98)
        return;
    if (t->frame < 6 && !(short)(t->frame % 5)) {
        n = (RmissileTask *)&D_80162978[battle_task_start(rmissile_missile_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy - t->frame * 30;
        n->pos.vz = t->pos.vz;
        n->ry = ratan2(t->vel.vx - t->pos.vx, t->vel.vz - t->pos.vz);
        n->vel.vx = (t->vel.vx - t->pos.vx) / 15;
        n->vel.vy = (t->vel.vy - t->pos.vy) / 15;
        n->vel.vz = (t->vel.vz - t->pos.vz) / 15;
        n->fall = 50;
        battle_play_effect_at_actor(0x82, t->attacker, 0x40);
    }
    if (t->frame == 50)
        battle_queue_target_hit(t->target);
    if (t->frame == 20) {
        n = (RmissileTask *)&D_80162978[battle_task_start(rmissile_shockwave_task)];
        n->pos.vx = t->vel.vx;
        n->pos.vy = 0;
        n->pos.vz = t->vel.vz;
        n->kind = 0;
        n = (RmissileTask *)&D_80162978[battle_task_start(rmissile_ring_task)];
        n->pos.vx = t->vel.vx;
        n->pos.vy = -300;
        n->pos.vz = t->vel.vz;
        for (i = 0; i < 20; i++) {
            n = (RmissileTask *)&D_80162978[battle_task_start(rmissile_splash_task)];
            n->pos.vx = t->vel.vx;
            n->pos.vz = t->vel.vz;
            n->pos.vy = 0;
            rmissile_tipped_vector(-250, 100, &n->vel);
            n->kind = rand() % 7;
        }
        battle_play_effect_at_actor(0x176, t->target, 0x40);
    }
    if (++t->frame == 60)
        t->state = -1;
}

void rmissile_target(int target, int attacker)
{
    RmissileTask *t = (RmissileTask *)&D_80162978[battle_task_start(rmissile_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &t->pos);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->vel);
    t->target = target;
    t->attacker = attacker;
}

void rmissile_begin(int targets, int attacker)
{
    battle_task_start(rmissile_flip_task);
    battle_queue_tim(rmissile_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, rmissile_target);
}
