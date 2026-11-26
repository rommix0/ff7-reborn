/* MAGIC/ENERGY.BIN: 0x801B0000-0x801B19FC, then its texture, models, flipbooks and draw records to 0x801D7234, and past
 * the file its packet buffers. For each target, 4 frames apart: a glow at the attacker's bone 6, a beam and a ball
 * stretching to the target over 10 frames; then a shockwave on the ground under the target (two rings turning
 * opposite ways, sparks thrown off), a rising ring, 20 splashes, smoke puffs round the target, the camera shaking; the
 * hit at frame 35, sounds 0xFA (start) and 0x164 (impact). Shares its first helpers with CHO_KYU.BIN. GCC 2.6.3,
 * ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* Every task of the file sees its slot this way. The main task's vel is the target's hit bone. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short spin; /* a turn about z */
    short kind; /* a flipbook frame */
    short dist; /* the beam's and the ball's: the distance to the target */
    short pad1A;
    short target;
} EnergyTask;

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_ease_start(int to, int n);
int battle_task60_start(void (*fn)(void));
int SquareRoot0(int a);
int rsin(int a);
int rcos(int a);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
void RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);

extern short D_801590D4; /* the battle task running */
extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the far colour */
extern BattleVec D_801031E8; /* the camera's target */

extern unsigned char energy_texture[]; /* the texture */
extern unsigned char energy_beam_models[], D_801D26C4[]; /* the beam's models */
extern unsigned char energy_ball_models[], D_801D3BCC[], D_801D4B70[]; /* the ball's */
extern unsigned char energy_shockwave_model[], energy_shockwave_model2[]; /* the shockwave's */
extern int energy_spark_frames; /* energy_spark's frames */
extern int energy_smoke_frames; /* energy_smoke's frames */
extern BattleSpriteSet energy_spark; /* a spark of the shockwave */
extern BattleSpriteSet energy_splash; /* a splash */
extern SVECTOR energy_ring_rot; /* the rising ring's turn */
extern BattleDraw energy_ring_draw; /* the rising ring */
extern short energy_shockwave_fade;   /* the shockwave's fade */
extern BattleDraw energy_shockwave_draw; /* the shockwave */
extern BattleSpriteSet energy_smoke; /* a puff of smoke */
extern BattleSpriteSet energy_glow; /* the glow at the attacker */
extern short energy_beam_fade;   /* the beam's fade */
extern BattleDraw energy_beam_draw; /* the beam */
extern SVECTOR energy_beam_rot; /* the beam's turn */
extern short energy_ball_fade;   /* the ball's fade */
extern VECTOR energy_ball_scale;  /* the ball's scale */
extern BattleDraw energy_ball_draw; /* the ball */
extern BattleSpriteSet energy_ball_glow; /* its glow */
extern SVECTOR energy_ball_rot; /* the ball's turn */
extern SVECTOR energy_ball; /* the ball, along the flight */
extern MATRIX energy_flight;  /* the flight's frame: turned toward the target, at the attacker */
extern unsigned char energy_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *energy_packet;   /* the next free packet */

void energy_begin(int targets, int attacker);

void energy_start(int targets, int attacker)
{
    energy_begin(targets, attacker);
}

/* The middle of the targets' hit bones; nothing here calls it. */
void energy_targets_middle(short mask, SVECTOR *out)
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
void energy_tipped_vector(short base, short range, SVECTOR *out)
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
void energy_set_gte(SVECTOR *pos, SVECTOR *rot, short scale, int dist)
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
void energy_flip_task(void)
{
    EnergyTask *t = (EnergyTask *)&D_80162978[D_8015169C];

    energy_packet = energy_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A spark of the shockwave (a battle task): its flipbook at pos. */
void energy_spark_task(void)
{
    EnergyTask *t = (EnergyTask *)&D_801621F0[D_801590D4];

    battle_place_scaled(&t->pos, 0x2800, 0);
    energy_spark.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&energy_spark, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= energy_spark_frames)
        t->state = -1;
}

/* A splash thrown off the ground, bouncing, 30 frames. */
void energy_splash_task(void)
{
    EnergyTask *t = (EnergyTask *)&D_80162978[D_8015169C];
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
    energy_splash.frame = t->kind;
    energy_splash.code = grey == 8 ? 0x2C : 0x2E;
    energy_splash.r = energy_splash.g = energy_splash.b = grey << 4;
    D_80163C74 = battle_draw_sprite_set(&energy_splash, D_801517C0->ot, 12, D_80163C74);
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
void energy_ring_task(void)
{
    EnergyTask *t = (EnergyTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    VECTOR scale;

    RotMatrix(&energy_ring_rot, &m);
    scale.vx = scale.vy = scale.vz = t->frame * 1500;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    energy_ring_draw.shade = t->frame * 256;
    energy_packet = battle_draw_part(&energy_ring_draw, D_801517C0->ot, 12, energy_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 15)
        t->state = -1;
}

/* The shockwave on the ground at the target: two rings turning opposite ways and growing, throwing sparks for 22
 * frames while the camera shakes; fading from frame 15, 30 frames. */
void energy_shockwave_task(void)
{
    EnergyTask *t = (EnergyTask *)&D_80162978[D_8015169C];
    EnergyTask *n;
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
    SetFarColor(0, 0, 0);
    energy_shockwave_draw.flags = 0x28;
    energy_shockwave_draw.model = energy_shockwave_model;
    energy_shockwave_draw.shade = energy_shockwave_fade << 3;
    energy_packet = battle_draw_part(&energy_shockwave_draw, D_801517C0->ot, 12, energy_packet);
    energy_shockwave_draw.flags = 0xA8;
    energy_shockwave_draw.model = energy_shockwave_model2;
    energy_shockwave_draw.shade = 0x1000 - energy_shockwave_fade * 512;
    energy_packet = battle_draw_part(&energy_shockwave_draw, D_801517C0->ot, 12, energy_packet);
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
    energy_shockwave_draw.flags = 0x28;
    energy_shockwave_draw.model = energy_shockwave_model;
    energy_shockwave_draw.shade = energy_shockwave_fade << 3;
    energy_packet = battle_draw_part(&energy_shockwave_draw, D_801517C0->ot, 12, energy_packet);
    if (D_80062D98)
        return;
    if (t->frame < 22) {
        d = t->frame * 80;
        for (i = 0; i < 6; i++) {
            a = rand() % 4096;
            n = (EnergyTask *)&D_801621F0[battle_task60_start(energy_spark_task)];
            n->pos.vx = t->pos.vx + (rcos(a) * d >> 12);
            n->pos.vz = t->pos.vz + (rsin(a) * d >> 12);
            n->pos.vy = -150;
            n->kind = 2;
        }
    }
    D_801031E8.y += (short)(t->frame % 2) * 16 - 8;
    if (t->frame >= 15)
        energy_shockwave_fade--;
    if (++t->frame == 30)
        t->state = -1;
}

/* A puff of smoke round the target, its flipbook at pos. */
void energy_smoke_task(void)
{
    EnergyTask *t = (EnergyTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2000, 0);
    energy_smoke.frame = t->frame;
    energy_packet = battle_draw_sprite_set(&energy_smoke, D_801517C0->ot, 12, energy_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= energy_smoke_frames)
        t->state = -1;
}

/* The glow at the attacker, shrinking, fading from frame 6, 10 frames. */
void energy_glow_task(void)
{
    EnergyTask *t = (EnergyTask *)&D_80162978[D_8015169C];
    short grey;

    if (t->frame < 6)
        grey = 4;
    else
        grey = 10 - t->frame;
    VIEW(battle_place_scaled, MATRIX * (*)(SVECTOR *, short, int))(&t->pos, 0x3000 - t->frame * 600, 0);
    energy_glow.frame = t->frame % 2;
    energy_glow.r = energy_glow.g = energy_glow.b = grey << 5;
    energy_packet = battle_draw_sprite_set(&energy_glow, D_801517C0->ot, 12, energy_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 10)
        t->state = -1;
}

/* The beam from the attacker along the flight: two layers, narrowing as it stretches to the target, 10 frames. */
void energy_beam_task(void)
{
    EnergyTask *t = (EnergyTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    VECTOR scale;

    RotMatrixYXZ(&energy_beam_rot, &m);
    MulMatrix0(&energy_flight, &m, &m);
    scale.vx = scale.vz = 0x2000 - t->frame * 512;
    scale.vy = t->dist * t->frame / 6;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    energy_beam_draw.shade = 0x1000 - energy_beam_fade * 256;
    energy_beam_draw.model = energy_beam_models;
    energy_packet = battle_draw_part(&energy_beam_draw, D_801517C0->ot, 12, energy_packet);
    energy_beam_draw.model = D_801D26C4;
    energy_packet = battle_draw_part(&energy_beam_draw, D_801517C0->ot, 12, energy_packet);
    if (D_80062D98)
        return;
    if (t->frame >= 7)
        energy_beam_fade -= 2;
    if (++t->frame == 10)
        t->state = -1;
}

/* The ball: three layers and a glow, flying along the flight to the target, fading from frame 3, 10 frames. */
void energy_ball_task(void)
{
    EnergyTask *t = (EnergyTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    long flag;

    energy_ball.vx = 0;
    energy_ball.vy = 0;
    energy_ball.vz = t->dist * t->frame / 6;
    energy_flight.t[0] = t->pos.vx;
    energy_flight.t[1] = t->pos.vy;
    energy_flight.t[2] = t->pos.vz;
    SetRotMatrix(&energy_flight);
    SetTransMatrix(&energy_flight);
    RotTransSV(&energy_ball, &energy_ball, &flag);
    RotMatrixYXZ(&energy_ball_rot, &m);
    MulMatrix0(&energy_flight, &m, &m);
    ScaleMatrix(&m, &energy_ball_scale);
    m.t[0] = energy_ball.vx;
    m.t[1] = energy_ball.vy;
    m.t[2] = energy_ball.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    energy_ball_draw.shade = energy_ball_fade << 4;
    energy_ball_draw.model = energy_ball_models;
    energy_packet = battle_draw_part(&energy_ball_draw, D_801517C0->ot, 12, energy_packet);
    energy_ball_draw.model = D_801D3BCC;
    energy_packet = battle_draw_part(&energy_ball_draw, D_801517C0->ot, 12, energy_packet);
    energy_ball_draw.model = D_801D4B70;
    energy_packet = battle_draw_part(&energy_ball_draw, D_801517C0->ot, 12, energy_packet);
    battle_place_scaled(&energy_ball, 0x3000, 0);
    energy_ball_glow.r = energy_ball_glow.g = energy_ball_glow.b = energy_ball_fade * 20;
    energy_ball_glow.frame = t->frame % 2;
    energy_packet = battle_draw_sprite_set(&energy_ball_glow, D_801517C0->ot, 12, energy_packet);
    if (D_80062D98)
        return;
    if (t->frame >= 3)
        energy_ball_fade--;
    if (++t->frame == 10)
        t->state = -1;
}

/* A target's run, 45 frames: the glow, beam and ball at once; smoke round the target from frame 7 to 13; the
 * shockwave, ring and splashes at 10; the hit at 35. */
void energy_target_task(void)
{
    EnergyTask *t = (EnergyTask *)&D_80162978[D_8015169C];
    EnergyTask *n;
    SVECTOR d;
    VECTOR v; /* unused: the game's frame has room for it */
    short i;
    int len;

    if (D_80062D98)
        return;
    if (!t->frame) {
        n = (EnergyTask *)&D_80162978[battle_task_start(energy_glow_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        if (!t->frame) {
            n = (EnergyTask *)&D_80162978[battle_task_start(energy_beam_task)];
            n->pos.vx = t->pos.vx;
            n->pos.vy = t->pos.vy;
            n->pos.vz = t->pos.vz;
            d.vx = t->vel.vx - n->pos.vx;
            d.vy = t->vel.vy - n->pos.vy;
            d.vz = t->vel.vz - n->pos.vz;
            len = SquareRoot0(d.vx * d.vx + d.vy * d.vy + d.vz * d.vz);
            n->pad1A = 0;
            n->dist = (short)len * 0x1200 / 3000;
            n = (EnergyTask *)&D_80162978[battle_task_start(energy_ball_task)];
            n->pos.vx = t->pos.vx;
            n->pos.vy = t->pos.vy;
            n->pos.vz = t->pos.vz;
            n->dist = len;
            n->pad1A = 0;
        }
    }
    if (t->frame >= 7 && t->frame < 14) {
        for (i = 0; i < 2; i++) {
            n = (EnergyTask *)&D_80162978[battle_task_start(energy_smoke_task)];
            n->pos.vx = t->vel.vx + rand() % 1200 - 600;
            n->pos.vy = t->vel.vy + rand() % 1200 - 600;
            n->pos.vz = t->vel.vz + rand() % 1200 - 600;
        }
    }
    if (t->frame == 10) {
        n = (EnergyTask *)&D_80162978[battle_task_start(energy_shockwave_task)];
        n->pos.vx = t->vel.vx;
        n->pos.vy = 0;
        n->pos.vz = t->vel.vz;
        n->kind = 0;
        n = (EnergyTask *)&D_80162978[battle_task_start(energy_ring_task)];
        n->pos.vx = t->vel.vx;
        n->pos.vy = -300;
        n->pos.vz = t->vel.vz;
        for (i = 0; i < 20; i++) {
            n = (EnergyTask *)&D_80162978[battle_task_start(energy_splash_task)];
            n->pos.vx = t->vel.vx;
            n->pos.vz = t->vel.vz;
            n->pos.vy = 0;
            energy_tipped_vector(-250, 100, &n->vel);
            n->kind = rand() % 7;
        }
        VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x164, t->target, 0x40);
    }
    if (t->frame == 35)
        battle_queue_target_hit(t->target);
    if (++t->frame == 45) {
        t->state = -1;
        battle_ease_start(0, 10);
    }
}

void energy_target(int target, int attacker)
{
    EnergyTask *t = (EnergyTask *)&D_80162978[battle_task_start(energy_target_task)];
    SVECTOR d;

    battle_bone_position(attacker, D_801518E4[attacker].bone[6], &t->pos);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->vel);
    d.vx = t->vel.vx - t->pos.vx;
    d.vy = t->vel.vy - t->pos.vy;
    d.vz = t->vel.vz - t->pos.vz;
    battle_look_matrix(&d, &energy_flight);
    t->target = target;
    D_800F5B70 = D_800F5B71 = D_800F5B72 = 0;
    battle_ease_start(0xC00, 10);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0xFA, attacker, 0x40);
}

void energy_begin(int targets, int attacker)
{
    battle_task_start(energy_flip_task);
    battle_queue_tim(energy_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, energy_target);
}
