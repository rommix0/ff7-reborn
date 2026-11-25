/* MAGIC/CHO_KYU.BIN: 0x801B0000-0x801B21F0, then its texture, models, flipbooks and draw records, and past the file its
 * packet buffers. A charge gathers at the attacker's bone 15 (a ring, a core, swirls, sparks drawn in), then a beam
 * and a ball fly at the targets' middle, the ball trailing smoke and throwing splashes and ripples off the ground
 * under it, with a flash; the targets burst from frame 0x25, are hit at 0x28, and the camera shakes from frame 21.
 * Sounds 0x18B, 0x176, 0xFA. Needs MASPSXFLAGS=--expand-div (its divides carry break checks).
 * The (unsigned) casts before >> into a short: the game's shifts are logical there; the short keeps the same bits. */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* Every task of the file sees its slot this way. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short spin; /* a turn about z */
    short kind; /* a flipbook frame or model */
    short pad18[3];
    short attacker;
} ChoKyuTask;

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void *battle_flash_view(unsigned char a, unsigned char b, unsigned char c);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_effect_at_point(SVECTOR *at, int effect, int y);
void battle_ease_start(int to, int n);
int battle_task60_start(void (*fn)(void));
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

extern unsigned char cho_kyu_texture[]; /* the texture */
extern unsigned char D_801D2430[], D_801D2A34[], D_801D3038[], D_801D3FDC[], D_801D4F80[], D_801D61A8[], D_801D684C[];
extern int D_801D6F2C; /* cho_kyu_flipbook's frames */
extern int D_801D7164; /* cho_kyu_burst's frames */
extern short cho_kyu_flash_level; /* the flash's level */
extern BattleSpriteSet cho_kyu_flipbook;
extern BattleDraw cho_kyu_ring_draw; /* the ring */
extern SVECTOR cho_kyu_ring_rot;
extern BattleSpriteSet cho_kyu_splash; /* the splash */
extern VECTOR cho_kyu_ripple_scale;
extern BattleDraw cho_kyu_ripple_draw; /* the ripple */
extern void *cho_kyu_ripple_models[4]; /* its models */
extern SVECTOR cho_kyu_core_rot;
extern BattleDraw cho_kyu_core_draw; /* the core */
extern SVECTOR cho_kyu_smoke_rot;
extern BattleDraw cho_kyu_smoke_draw; /* the smoke */
extern BattleSpriteSet cho_kyu_burst; /* the burst on a target */
extern BattleSpriteSet cho_kyu_glow; /* the glow */
extern BattleDraw cho_kyu_swirl_draw; /* the swirls */
extern SVECTOR cho_kyu_swirl_rot;
extern short cho_kyu_beam_fade; /* the beam's fade */
extern BattleDraw cho_kyu_beam_draw; /* the beam */
extern SVECTOR cho_kyu_beam_rot;
extern short cho_kyu_ball_fade; /* the ball's fade */
extern VECTOR cho_kyu_ball_scale;
extern BattleDraw cho_kyu_ball_draw; /* the ball */
extern BattleSpriteSet cho_kyu_ball_glow; /* its glow */
extern SVECTOR cho_kyu_ball_rot;
extern BattleSpriteSet cho_kyu_spark; /* a spark */
extern VECTOR cho_kyu_swirl_scale;
extern short cho_kyu_angle;
extern MATRIX cho_kyu_flight; /* the flight's frame: turned toward the targets, at the ball */
extern short cho_kyu_targets; /* the targets */
extern SVECTOR cho_kyu_middle; /* their middle */
extern unsigned char cho_kyu_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *cho_kyu_packet; /* the next free packet */

void cho_kyu_begin(int targets, int attacker);

void cho_kyu_start(int targets, int attacker)
{
    cho_kyu_begin(targets, attacker);
}

/* The middle of the targets' hit bones. */
void cho_kyu_targets_middle(short mask, SVECTOR *out)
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

/* A vector of y base +- range, tipped a little at random; nothing here calls it. */
void cho_kyu_tipped_vector(short base, short range, SVECTOR *out)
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
void cho_kyu_set_gte(SVECTOR *pos, SVECTOR *rot, short scale, int dist)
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
void cho_kyu_flip_task(void)
{
    ChoKyuTask *t = (ChoKyuTask *)&D_80162978[D_8015169C];

    cho_kyu_packet = cho_kyu_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* The white flash: up over 16 frames, down from 35, 50 frames. */
void cho_kyu_flash_task(void)
{
    ChoKyuTask *t = (ChoKyuTask *)&D_80162978[D_8015169C];

    D_80163C74 = VIEW(battle_flash_view, void *(*)(int, int, int))(0, 0, cho_kyu_flash_level);
    if (D_80062D98)
        return;
    if (t->frame < 16)
        cho_kyu_flash_level += 15;
    if (t->frame >= 35)
        cho_kyu_flash_level -= 15;
    if (++t->frame == 50)
        t->state = -1;
}

/* A flipbook at pos (a battle task); nothing here starts it. */
void cho_kyu_flipbook_task(void)
{
    ChoKyuTask *t = (ChoKyuTask *)&D_801621F0[D_801590D4];

    battle_place_scaled(&t->pos, 0x2800, 0);
    cho_kyu_flipbook.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&cho_kyu_flipbook, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= D_801D6F2C)
        t->state = -1;
}

/* The ring at the attacker, growing for 20 frames. */
void cho_kyu_ring_task(void)
{
    ChoKyuTask *t = (ChoKyuTask *)&D_80162978[D_8015169C];
    MATRIX m, r;
    long flag;
    short i;

    for (i = 0; i < 3; i++)
        m.m[0][i] = m.m[1][i] = m.m[2][i] = 0;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&t->pos, (VECTOR *)m.t, &flag);
    m.m[0][0] = m.m[1][1] = m.m[2][2] = t->frame * 800 + 0x1000;
    RotMatrixYXZ(&cho_kyu_ring_rot, &r);
    MulMatrix(&m, &r);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    cho_kyu_ring_draw.shade = t->frame * 256;
    cho_kyu_packet = battle_draw_part(&cho_kyu_ring_draw, D_801517C0->ot, 12, cho_kyu_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 20)
        t->state = -1;
}

/* A splash thrown off the ground, bouncing, 20 frames. */
void cho_kyu_splash_task(void)
{
    ChoKyuTask *t = (ChoKyuTask *)&D_80162978[D_8015169C];
    MATRIX r, m;
    SVECTOR rot;
    long flag;
    short i, grey;

    for (i = 0; i < 3; i++)
        m.m[0][i] = m.m[1][i] = m.m[2][i] = 0;
    if (t->frame < 12)
        grey = 8;
    else
        grey = 20 - t->frame;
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
    cho_kyu_splash.frame = t->kind;
    cho_kyu_splash.code = grey == 8 ? 0x2C : 0x2E;
    cho_kyu_splash.r = cho_kyu_splash.g = cho_kyu_splash.b = grey << 4;
    D_80163C74 = battle_draw_sprite_set(&cho_kyu_splash, D_801517C0->ot, 12, D_80163C74);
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
    if (++t->frame == 20)
        t->state = -1;
}

/* A ripple on the ground, rising and fading, 20 frames. */
void cho_kyu_ripple_task(void)
{
    ChoKyuTask *t = (ChoKyuTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    SVECTOR rot;

    rot.vx = rot.vy = 0;
    rot.vz = t->spin;
    RotMatrix(&rot, &m);
    ScaleMatrix(&m, &cho_kyu_ripple_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    cho_kyu_ripple_draw.shade = 0x80 - t->frame * 6;
    cho_kyu_ripple_draw.model = cho_kyu_ripple_models[t->kind];
    cho_kyu_packet = battle_draw_part(&cho_kyu_ripple_draw, D_801517C0->ot, 12, cho_kyu_packet);
    if (D_80062D98)
        return;
    t->pos.vy -= 200;
    t->spin += 0x100;
    if (++t->frame == 20)
        t->state = -1;
}

/* The core at the attacker, growing along the flight, 20 frames. */
void cho_kyu_core_task(void)
{
    ChoKyuTask *t = (ChoKyuTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    VECTOR scale;

    RotMatrixYXZ(&cho_kyu_core_rot, &m);
    MulMatrix0(&cho_kyu_flight, &m, &m);
    scale.vx = scale.vy = scale.vz = t->frame * 1500;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    cho_kyu_core_draw.shade = t->frame * 256;
    cho_kyu_packet = battle_draw_part(&cho_kyu_core_draw, D_801517C0->ot, 12, cho_kyu_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 20)
        t->state = -1;
}

/* A puff of smoke behind the ball, shrinking and fading from its frame 3 to 20. */
void cho_kyu_smoke_task(void)
{
    ChoKyuTask *t = (ChoKyuTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    VECTOR scale;

    if (t->frame >= 3) {
        RotMatrixYXZ(&cho_kyu_smoke_rot, &m);
        MulMatrix0(&cho_kyu_flight, &m, &m);
        scale.vx = scale.vy = scale.vz = 0x4000 - t->frame * 400;
        ScaleMatrix(&m, &scale);
        m.t[0] = t->pos.vx;
        m.t[1] = t->pos.vy;
        m.t[2] = t->pos.vz;
        CompMatrix(&D_800FA63C.m, &m, &w);
        SetRotMatrix(&w);
        SetTransMatrix(&w);
        cho_kyu_smoke_draw.shade = t->frame * 200;
        SetFarColor(0, 0, 0);
        cho_kyu_packet = battle_draw_part(&cho_kyu_smoke_draw, D_801517C0->ot, 12, cho_kyu_packet);
    }
    if (D_80062D98)
        return;
    if (++t->frame == 20)
        t->state = -1;
}

/* The burst on a target (a battle task): its flipbook drifting along vel. */
void cho_kyu_burst_task(void)
{
    ChoKyuTask *t = (ChoKyuTask *)&D_801621F0[D_801590D4];

    battle_place_scaled(&t->pos, 0x6000, 0);
    cho_kyu_burst.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&cho_kyu_burst, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    if (++t->frame >= D_801D7164)
        t->state = -1;
}

/* The charge at the attacker: a pulsing glow and two swirls turning opposite ways, 40 frames. */
void cho_kyu_charge_task(void)
{
    ChoKyuTask *t = (ChoKyuTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    int scale;

    scale = ((short)(rsin(t->frame * 51) >> 5) << 7) + 0x1000;
    VIEW(battle_place_scaled, MATRIX * (*)(SVECTOR *, short, int))(&t->pos, scale, 0);
    cho_kyu_glow.frame = t->frame % 2;
    cho_kyu_packet = battle_draw_sprite_set(&cho_kyu_glow, D_801517C0->ot, 12, cho_kyu_packet);
    cho_kyu_swirl_scale.vx = cho_kyu_swirl_scale.vy = cho_kyu_swirl_scale.vz = scale;
    cho_kyu_swirl_rot.vz = t->frame * 256;
    RotMatrixYXZ(&cho_kyu_swirl_rot, &m);
    MulMatrix0(&cho_kyu_flight, &m, &m);
    ScaleMatrix(&m, &cho_kyu_swirl_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    cho_kyu_swirl_draw.model = D_801D61A8;
    SetFarColor(0, 0, 0);
    cho_kyu_packet = battle_draw_part(&cho_kyu_swirl_draw, D_801517C0->ot, 12, cho_kyu_packet);
    cho_kyu_swirl_rot.vz = -t->frame * 256;
    RotMatrixYXZ(&cho_kyu_swirl_rot, &m);
    MulMatrix0(&cho_kyu_flight, &m, &m);
    ScaleMatrix(&m, &cho_kyu_swirl_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    cho_kyu_swirl_draw.model = D_801D684C;
    cho_kyu_packet = battle_draw_part(&cho_kyu_swirl_draw, D_801517C0->ot, 12, cho_kyu_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 40)
        t->state = -1;
}

/* The beam from the attacker along the flight: two layers, narrowing as it stretches, 20 frames. */
void cho_kyu_beam_task(void)
{
    ChoKyuTask *t = (ChoKyuTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    VECTOR scale;

    RotMatrixYXZ(&cho_kyu_beam_rot, &m);
    MulMatrix0(&cho_kyu_flight, &m, &m);
    scale.vx = scale.vz = 0x4000 - t->frame * 300;
    scale.vy = t->frame * 900;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    cho_kyu_beam_draw.shade = 0x1000 - cho_kyu_beam_fade * 256;
    cho_kyu_beam_draw.model = D_801D2430;
    cho_kyu_packet = battle_draw_part(&cho_kyu_beam_draw, D_801517C0->ot, 12, cho_kyu_packet);
    cho_kyu_beam_draw.model = D_801D2A34;
    cho_kyu_packet = battle_draw_part(&cho_kyu_beam_draw, D_801517C0->ot, 12, cho_kyu_packet);
    if (D_80062D98)
        return;
    if (t->frame >= 13)
        cho_kyu_beam_fade--;
    if (++t->frame == 20)
        t->state = -1;
}

/* The ball: three layers and a glow, flying along vel, shedding sparks and smoke, and splashes (and every third
 * frame a ripple) on the ground under it while it's above it; 20 frames. */
void cho_kyu_ball_task(void)
{
    ChoKyuTask *t = (ChoKyuTask *)&D_80162978[D_8015169C];
    ChoKyuTask *n;
    MATRIX m, w;
    SVECTOR v;
    long flag;

    RotMatrixYXZ(&cho_kyu_ball_rot, &m);
    MulMatrix0(&cho_kyu_flight, &m, &m);
    ScaleMatrix(&m, &cho_kyu_ball_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    cho_kyu_ball_draw.shade = cho_kyu_ball_fade << 4;
    cho_kyu_ball_draw.model = D_801D3038;
    cho_kyu_packet = battle_draw_part(&cho_kyu_ball_draw, D_801517C0->ot, 12, cho_kyu_packet);
    cho_kyu_ball_draw.model = D_801D3FDC;
    cho_kyu_packet = battle_draw_part(&cho_kyu_ball_draw, D_801517C0->ot, 12, cho_kyu_packet);
    cho_kyu_ball_draw.model = D_801D4F80;
    cho_kyu_packet = battle_draw_part(&cho_kyu_ball_draw, D_801517C0->ot, 12, cho_kyu_packet);
    battle_place_scaled(&t->pos, 0x4000, 0);
    cho_kyu_ball_glow.r = cho_kyu_ball_glow.g = cho_kyu_ball_glow.b = cho_kyu_ball_fade * 20;
    cho_kyu_ball_glow.frame = t->frame % 2;
    cho_kyu_packet = battle_draw_sprite_set(&cho_kyu_ball_glow, D_801517C0->ot, 12, cho_kyu_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    cho_kyu_flight.t[0] = t->pos.vx;
    cho_kyu_flight.t[1] = t->pos.vy;
    cho_kyu_flight.t[2] = t->pos.vz;
    SetRotMatrix(&cho_kyu_flight);
    SetTransMatrix(&cho_kyu_flight);
    cho_kyu_angle = rand() % 4096;
    v.vx = (unsigned)(rcos(cho_kyu_angle) * 75) >> 8;
    v.vy = (unsigned)(rsin(cho_kyu_angle) * 75) >> 8;
    v.vz = 0;
    RotTransSV(&v, &v, &flag);
    battle_effect_at_point(&v, 0x44, 0);
    if (!(t->frame & 1)) {
        n = (ChoKyuTask *)&D_80162978[battle_task_start(cho_kyu_smoke_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
    }
    if (t->pos.vy < 0) {
        n = (ChoKyuTask *)&D_80162978[battle_task_start(cho_kyu_splash_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vz = t->pos.vz;
        n->pos.vy = 0;
        cho_kyu_angle = rand() % 4096;
        n->vel.vx = (unsigned)(rcos(cho_kyu_angle) * 15) >> 9;
        n->vel.vz = (unsigned)(rsin(cho_kyu_angle) * 15) >> 9;
        n->vel.vy = -rand() % 300 - 50;
        n->kind = rand() % 7;
        if (!(t->frame % 3)) {
            n = (ChoKyuTask *)&D_80162978[battle_task_start(cho_kyu_ripple_task)];
            n->pos.vx = t->pos.vx + rand() % 4000 - 2000;
            n->pos.vz = t->pos.vz + rand() % 4000 - 2000;
            n->pos.vy = 0;
            n->kind = rand() % 4;
        }
    }
    if (t->frame >= 13)
        cho_kyu_ball_fade--;
    if (++t->frame == 20)
        t->state = -1;
}

/* A spark of the charge, flying in along the flight's frame, 10 frames. */
void cho_kyu_spark_task(void)
{
    ChoKyuTask *t = (ChoKyuTask *)&D_80162978[D_8015169C];
    SVECTOR v;
    long flag;

    cho_kyu_flight.t[0] = t->pos.vx;
    cho_kyu_flight.t[1] = t->pos.vy;
    cho_kyu_flight.t[2] = t->pos.vz;
    SetRotMatrix(&cho_kyu_flight);
    SetTransMatrix(&cho_kyu_flight);
    RotTransSV(&t->vel, &v, &flag);
    battle_place_scaled(&v, 0x2000, 0);
    cho_kyu_spark.frame = t->frame % 2;
    cho_kyu_packet = battle_draw_sprite_set(&cho_kyu_spark, D_801517C0->ot, 12, cho_kyu_packet);
    if (D_80062D98)
        return;
    t->vel.vx += -t->vel.vx / 4;
    t->vel.vy += -t->vel.vy / 4;
    t->vel.vz -= 200;
    if (++t->frame == 10)
        t->state = -1;
}

/* The effect's run, 70 frames. */
void cho_kyu_main_task(void)
{
    ChoKyuTask *t = (ChoKyuTask *)&D_80162978[D_8015169C];
    ChoKyuTask *n;
    SVECTOR v, r;
    MATRIX m;
    long flag;
    short i, a;

    if (D_80062D98)
        return;
    if (!t->frame) {
        n = (ChoKyuTask *)&D_80162978[battle_task_start(cho_kyu_core_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        n = (ChoKyuTask *)&D_80162978[battle_task_start(cho_kyu_charge_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        n = (ChoKyuTask *)&D_80162978[battle_task_start(cho_kyu_ring_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x18B, t->attacker, 0x40);
    }
    if (t->frame < 16) {
        for (i = 0; i < 4; i++) {
            n = (ChoKyuTask *)&D_80162978[battle_task_start(cho_kyu_spark_task)];
            n->pos.vx = t->pos.vx;
            n->pos.vy = t->pos.vy;
            n->pos.vz = t->pos.vz;
            a = rand() % 4096;
            n->vel.vx = (unsigned)(rcos(a) * 125) >> 8;
            n->vel.vy = (unsigned)(rsin(a) * 125) >> 8;
            n->vel.vz = 2000;
        }
    }
    if (t->frame == 20) {
        n = (ChoKyuTask *)&D_80162978[battle_task_start(cho_kyu_beam_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        n = (ChoKyuTask *)&D_80162978[battle_task_start(cho_kyu_ball_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        n->vel.vx = t->vel.vx;
        n->vel.vy = t->vel.vy;
        n->vel.vz = t->vel.vz;
        VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x176, t->attacker, 0x40);
    }
    if (t->frame == 20)
        battle_task_start(cho_kyu_flash_task);
    if (t->frame == 0x36)
        battle_ease_start(0, 0x10);
    if (t->frame >= 0x25 && t->frame < 0x2C) {
        for (i = 0; i < 10; i++) {
            if (cho_kyu_targets >> i & 1) {
                n = (ChoKyuTask *)&D_801621F0[battle_task60_start(cho_kyu_burst_task)];
                battle_bone_position(i, D_801518E4[i].bone[0], &n->pos);
                v.vy = 100;
                v.vz = 0;
                v.vx = 0;
                r.vx = rand() % 4096;
                r.vz = rand() % 4096;
                r.vy = 0;
                RotMatrixYXZ(&r, &m);
                m.t[0] = m.t[1] = m.t[2] = 0;
                SetRotMatrix(&m);
                SetTransMatrix(&m);
                RotTransSV(&v, &n->vel, &flag);
            }
        }
    }
    if (t->frame == 0x28) {
        for (i = 0; i < 10; i++) {
            if (cho_kyu_targets >> i & 1)
                battle_queue_target_hit(i);
        }
        VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0xFA, -1, 0x40);
    }
    if (t->frame > 20)
        D_801031E8.y += 0x10 - (short)(t->frame % 2) * 32;
    if (++t->frame == 70)
        t->state = -1;
}

void cho_kyu_begin(int targets, int attacker)
{
    ChoKyuTask *t;
    VECTOR v;
    SVECTOR d;

    battle_task_start(cho_kyu_flip_task);
    cho_kyu_targets = targets;
    t = (ChoKyuTask *)&D_80162978[battle_task_start(cho_kyu_main_task)];
    battle_bone_position(attacker, D_801518E4[attacker].bone[15], &t->pos);
    cho_kyu_targets_middle(targets, &cho_kyu_middle);
    v.vx = d.vx = cho_kyu_middle.vx - t->pos.vx;
    v.vy = d.vy = cho_kyu_middle.vy - t->pos.vy;
    v.vz = d.vz = cho_kyu_middle.vz - t->pos.vz;
    battle_look_matrix(&d, &cho_kyu_flight);
    VectorNormal(&v, &v);
    t->vel.vx = (unsigned)(v.vx * 75) >> 9;
    t->vel.vy = (unsigned)(v.vy * 75) >> 9;
    t->vel.vz = (unsigned)(v.vz * 75) >> 9;
    t->attacker = attacker;
    battle_queue_tim(cho_kyu_texture, 0, 0, 0);
    D_800F5B70 = D_800F5B71 = D_800F5B72 = 0;
    battle_ease_start(0x1000, 0x10);
}
