/* MAGIC/HO_DEN.BIN: 0x801B0000-0x801B111C, then its texture, models, flipbooks and draw records to 0x801D6D84, and
 * its packet buffers (zeros in the file) to 0x801EED88. On each target, 4 frames apart: a glow at the attacker's
 * bone 9 for 36 frames, three rings turning there; at frame 20 a beam and a ball stretching to the target over 16
 * frames, flashes turning about the attacker; sparks round the target from frame 28, the hit at 35. Sounds 0x1C8
 * (start) and 0xFA (hit). GCC 2.6.3, ASPSX 2.21, -G0. Shares its target flow with ENERGY.BIN and HADO.BIN. */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* Every task of the file sees its slot this way. The main task's vel is the target's hit bone, a flash's its turn. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short spin;
    short kind; /* a flash's model */
    short dist; /* the beam's and the ball's: the distance to the target */
    short pad1A;
    short target;
} HoDenTask;

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_ease_start(int to, int n);
int SquareRoot0(int a);
void RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
void RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the far colour */

extern unsigned char ho_den_texture[]; /* the texture */
extern unsigned char ho_den_ball_model0[], ho_den_ball_model1[], ho_den_ball_model2[]; /* the ball's models */
extern int ho_den_spark_frames; /* the sparks' frames */
extern BattleSpriteSet ho_den_spark; /* a spark */
extern BattleSpriteSet ho_den_glow; /* the glow */
extern BattleDraw ho_den_ring_draw; /* the rings */
extern short ho_den_beam_fade; /* the beam's fade */
extern VECTOR ho_den_beam_scale; /* the beam's scale */
extern BattleDraw ho_den_beam_draw; /* the beam */
extern SVECTOR ho_den_beam_rot; /* the beam's turn */
extern void *ho_den_beam_models[7]; /* the beam's models, a frame each */
extern short ho_den_ball_fade; /* the ball's fade */
extern VECTOR ho_den_ball_scale; /* the ball's scale */
extern BattleDraw ho_den_ball_draw; /* the ball */
extern BattleSpriteSet ho_den_ball_glow; /* its glow */
extern SVECTOR ho_den_ball_rot; /* the ball's turn */
extern VECTOR ho_den_flash_scale; /* a flash's scale */
extern BattleDraw ho_den_flash_draw; /* a flash */
extern void *ho_den_flash_models[4]; /* the flashes' models */
extern VECTOR ho_den_ring_scale; /* a ring's scale */
extern SVECTOR ho_den_ball; /* the ball, along the flight */
extern MATRIX ho_den_flight; /* the flight's frame: turned toward the target, at the attacker */
extern unsigned char ho_den_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *ho_den_packet; /* the next free packet */

void ho_den_begin(int targets, int attacker);

void ho_den_start(int targets, int attacker)
{
    ho_den_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void ho_den_flip_task(void)
{
    HoDenTask *t = (HoDenTask *)&D_80162978[D_8015169C];

    ho_den_packet = ho_den_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A spark round the target, its flipbook at pos. */
void ho_den_spark_task(void)
{
    HoDenTask *t = (HoDenTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2000, 0);
    ho_den_spark.frame = t->frame;
    ho_den_packet = battle_draw_sprite_set(&ho_den_spark, D_801517C0->ot, 12, ho_den_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= ho_den_spark_frames)
        t->state = -1;
}

/* The glow at the attacker, growing, dimming from frame 28, 36 frames. */
void ho_den_glow_task(void)
{
    HoDenTask *t = (HoDenTask *)&D_80162978[D_8015169C];
    short grey;

    if (t->frame < 28)
        grey = 8;
    else
        grey = 36 - t->frame;
    VIEW(battle_place_scaled, MATRIX * (*)(SVECTOR *, short, int))(&t->pos, t->frame * 200 + 0x2000, 0);
    ho_den_glow.frame = t->frame % 2;
    ho_den_glow.r = ho_den_glow.g = ho_den_glow.b = grey << 4;
    ho_den_packet = battle_draw_sprite_set(&ho_den_glow, D_801517C0->ot, 12, ho_den_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 36)
        t->state = -1;
}

/* A ring at the attacker: two layers turning opposite ways about y, shrinking, 20 frames. */
void ho_den_ring_task(void)
{
    HoDenTask *t = (HoDenTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    SVECTOR rot;

    rot.vx = t->frame << 6;
    rot.vy = t->frame << 7;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &m);
    ho_den_ring_scale.vx = ho_den_ring_scale.vy = ho_den_ring_scale.vz = 0x2000 - t->frame * 409;
    ScaleMatrix(&m, &ho_den_ring_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    ho_den_ring_draw.shade = t->frame * 6;
    ho_den_packet = battle_draw_part(&ho_den_ring_draw, D_801517C0->ot, 12, ho_den_packet);
    rot.vx = t->frame << 6;
    rot.vy = -t->frame << 7;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &m);
    ho_den_ring_scale.vx = ho_den_ring_scale.vy = ho_den_ring_scale.vz = 0x1800 - t->frame * 307;
    ScaleMatrix(&m, &ho_den_ring_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    ho_den_packet = battle_draw_part(&ho_den_ring_draw, D_801517C0->ot, 12, ho_den_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 20)
        t->state = -1;
}

/* The beam from the attacker along the flight, stretching to the target, its model cycling, fading from frame 9,
 * 16 frames. */
void ho_den_beam_task(void)
{
    HoDenTask *t = (HoDenTask *)&D_80162978[D_8015169C];
    MATRIX m, w;

    RotMatrixYXZ(&ho_den_beam_rot, &m);
    MulMatrix0(&ho_den_flight, &m, &m);
    ho_den_beam_scale.vy = t->dist * t->frame / 10;
    ScaleMatrix(&m, &ho_den_beam_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    ho_den_beam_draw.shade = ho_den_beam_fade << 4;
    ho_den_beam_draw.model = ho_den_beam_models[t->frame % 7];
    ho_den_packet = battle_draw_part(&ho_den_beam_draw, D_801517C0->ot, 12, ho_den_packet);
    if (D_80062D98)
        return;
    if (t->frame >= 9)
        ho_den_beam_fade--;
    if (++t->frame == 16)
        t->state = -1;
}

/* The ball: three layers and a glow, flying along the flight to the target, fading from frame 9, 16 frames. */
void ho_den_ball_task(void)
{
    HoDenTask *t = (HoDenTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    long flag;

    ho_den_ball.vx = 0;
    ho_den_ball.vy = 0;
    ho_den_ball.vz = t->dist * t->frame / 10;
    ho_den_flight.t[0] = t->pos.vx;
    ho_den_flight.t[1] = t->pos.vy;
    ho_den_flight.t[2] = t->pos.vz;
    SetRotMatrix(&ho_den_flight);
    SetTransMatrix(&ho_den_flight);
    RotTransSV(&ho_den_ball, &ho_den_ball, &flag);
    RotMatrixYXZ(&ho_den_ball_rot, &m);
    MulMatrix0(&ho_den_flight, &m, &m);
    ScaleMatrix(&m, &ho_den_ball_scale);
    m.t[0] = ho_den_ball.vx;
    m.t[1] = ho_den_ball.vy;
    m.t[2] = ho_den_ball.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    ho_den_ball_draw.shade = ho_den_ball_fade << 4;
    ho_den_ball_draw.model = ho_den_ball_model0;
    ho_den_packet = battle_draw_part(&ho_den_ball_draw, D_801517C0->ot, 12, ho_den_packet);
    ho_den_ball_draw.model = ho_den_ball_model1;
    ho_den_packet = battle_draw_part(&ho_den_ball_draw, D_801517C0->ot, 12, ho_den_packet);
    ho_den_ball_draw.model = ho_den_ball_model2;
    ho_den_packet = battle_draw_part(&ho_den_ball_draw, D_801517C0->ot, 12, ho_den_packet);
    battle_place_scaled(&ho_den_ball, 0x3000, 0);
    ho_den_ball_glow.r = ho_den_ball_glow.g = ho_den_ball_glow.b = ho_den_ball_fade * 20;
    ho_den_ball_glow.frame = t->frame % 2;
    ho_den_packet = battle_draw_sprite_set(&ho_den_ball_glow, D_801517C0->ot, 12, ho_den_packet);
    if (D_80062D98)
        return;
    if (t->frame >= 9)
        ho_den_ball_fade--;
    if (++t->frame == 16)
        t->state = -1;
}

/* A flash at the attacker, turned by vel in the flight's frame, dimming, 4 frames. */
void ho_den_flash_task(void)
{
    HoDenTask *t = (HoDenTask *)&D_80162978[D_8015169C];
    MATRIX m, w;

    RotMatrix(&t->vel, &m);
    MulMatrix0(&ho_den_flight, &m, &m);
    ScaleMatrix(&m, &ho_den_flash_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    ho_den_flash_draw.shade = 0x80 - t->frame * 32;
    ho_den_flash_draw.model = ho_den_flash_models[t->kind];
    ho_den_packet = battle_draw_part(&ho_den_flash_draw, D_801517C0->ot, 12, ho_den_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 4)
        t->state = -1;
}

/* A target's run, 45 frames: the glow at once, a ring every 4 frames to 12; the beam and ball at 20, flashes to 27;
 * sparks round the target from 28 to 42; the hit at 35. */
void ho_den_target_task(void)
{
    HoDenTask *t = (HoDenTask *)&D_80162978[D_8015169C];
    HoDenTask *n;
    SVECTOR d;
    VECTOR spare; /* unused: the game's frame has room for it */
    short i;
    int len;

    if (D_80062D98)
        return;
    if (!t->frame) {
        n = (HoDenTask *)&D_80162978[battle_task_start(ho_den_glow_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
    }
    if (t->frame < 12 && !(t->frame % 4)) {
        n = (HoDenTask *)&D_80162978[battle_task_start(ho_den_ring_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
    }
    if (t->frame >= 20 && t->frame < 28) {
        n = (HoDenTask *)&D_80162978[battle_task_start(ho_den_flash_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        n->kind = rand() % 4;
        n->vel.vx = -0x400;
        n->vel.vz = 0;
        n->vel.vy = rand() % 4096;
    }
    if (t->frame == 20) {
        n = (HoDenTask *)&D_80162978[battle_task_start(ho_den_beam_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        d.vx = t->vel.vx - n->pos.vx;
        d.vy = t->vel.vy - n->pos.vy;
        d.vz = t->vel.vz - n->pos.vz;
        len = SquareRoot0(d.vx * d.vx + d.vy * d.vy + d.vz * d.vz);
        n->pad1A = 0;
        n->dist = (short)len * 0x1200 / 3000;
        n = (HoDenTask *)&D_80162978[battle_task_start(ho_den_ball_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        n->dist = len;
        n->pad1A = 0;
    }
    if (t->frame >= 28 && t->frame < 43) {
        for (i = 0; i < 2; i++) {
            n = (HoDenTask *)&D_80162978[battle_task_start(ho_den_spark_task)];
            n->pos.vx = t->vel.vx + rand() % 1200 - 600;
            n->pos.vy = t->vel.vy + rand() % 1200 - 600;
            n->pos.vz = t->vel.vz + rand() % 1200 - 600;
        }
    }
    if (t->frame == 35) {
        battle_queue_target_hit(t->target);
        VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0xFA, t->target, 0x40);
    }
    if (++t->frame == 45) {
        battle_ease_start(0, 10);
        t->state = -1;
    }
}

void ho_den_target(int target, int attacker)
{
    HoDenTask *t = (HoDenTask *)&D_80162978[battle_task_start(ho_den_target_task)];
    SVECTOR d;

    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &t->pos);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->vel);
    d.vx = t->vel.vx - t->pos.vx;
    d.vy = t->vel.vy - t->pos.vy;
    d.vz = t->vel.vz - t->pos.vz;
    battle_look_matrix(&d, &ho_den_flight);
    t->target = target;
    D_800F5B70 = D_800F5B71 = D_800F5B72 = 0;
    battle_ease_start(0x1000, 20);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x1C8, attacker, 0x40);
}

void ho_den_begin(int targets, int attacker)
{
    battle_task_start(ho_den_flip_task);
    battle_queue_tim(ho_den_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, ho_den_target);
}
