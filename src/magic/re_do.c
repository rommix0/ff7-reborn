/* MAGIC/RE_DO.BIN: 0x801B0000-0x801B1B08, then its texture, models, flipbooks and draw records, and its packet
 * buffers (zeros in the file) to 0x801ED73C. HADOHO.BIN's effect with the aim taken late: at frame 4 the attacker's
 * bone 8 is read and the flight turned toward the targets' middle, a core and a pulsing glow gather there, at 20 a
 * beam and a ball fly at the middle, the ball trailing smoke and throwing splashes and ripples off the ground, with a
 * flash; the targets burst from frame 0x25, are hit at 0x28, and the camera shakes from frame 21; 70 frames. Sounds
 * 0x174, 0x164. Needs MASPSXFLAGS=--expand-div (its divides carry break checks). The (unsigned) casts before >> into
 * a short: the game's shifts are logical there. */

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
} ReDoTask;

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void *battle_flash_view(unsigned char a, unsigned char b, unsigned char c);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_ease_start(int to, int n);
int battle_task60_start(void (*fn)(void));
int rsin(int a);
int rcos(int a);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
void RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int VectorNormalSS(SVECTOR *v0, SVECTOR *v1);
void RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);

extern short D_801590D4; /* the battle task running */
extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the far colour */
extern BattleVec D_801031E8; /* the camera's target */

extern unsigned char re_do_texture[]; /* the texture */
extern unsigned char re_do_beam_model0[], re_do_beam_model1[], re_do_ball_model0[], re_do_ball_model1[], re_do_ball_model2[];
extern int re_do_flipbook_frames; /* the flipbook's frames */
extern int re_do_burst_frames; /* the burst's frames */
extern short re_do_flash_level; /* the flash's level */
extern BattleSpriteSet re_do_flipbook; /* a flipbook */
extern BattleSpriteSet re_do_splash; /* the splash */
extern VECTOR re_do_ripple_scale; /* the ripple's scale */
extern BattleDraw re_do_ripple_draw; /* the ripple */
extern void *re_do_ripple_models[4]; /* its models */
extern SVECTOR re_do_core_rot;
extern BattleDraw re_do_core_draw; /* the core */
extern SVECTOR re_do_smoke_rot;
extern BattleDraw re_do_smoke_draw; /* the smoke */
extern BattleSpriteSet re_do_burst; /* the burst on a target */
extern BattleSpriteSet re_do_glow; /* the glow */
extern short re_do_beam_fade; /* the beam's fade */
extern BattleDraw re_do_beam_draw; /* the beam */
extern SVECTOR re_do_beam_rot;
extern short re_do_ball_fade; /* the ball's fade */
extern VECTOR re_do_ball_scale;
extern BattleDraw re_do_ball_draw; /* the ball */
extern BattleSpriteSet re_do_ball_glow; /* its glow */
extern SVECTOR re_do_ball_rot;
extern short re_do_angle; /* an angle */
extern MATRIX re_do_flight; /* the flight's frame: turned toward the targets */
extern short re_do_targets; /* the targets */
extern SVECTOR re_do_middle; /* their middle */
extern unsigned char re_do_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *re_do_packet; /* the next free packet */

void re_do_begin(int targets, int attacker);

void re_do_start(int targets, int attacker)
{
    re_do_begin(targets, attacker);
}

/* The middle of the targets' hit bones. */
void re_do_targets_middle(short mask, SVECTOR *out)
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
void re_do_tipped_vector(short base, short range, SVECTOR *out)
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
void re_do_set_gte(SVECTOR *pos, SVECTOR *rot, short scale, int dist)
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
void re_do_flip_task(void)
{
    ReDoTask *t = (ReDoTask *)&D_80162978[D_8015169C];

    re_do_packet = re_do_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* The flash, at its third level: up over 16 frames, down from 35, 50 frames. */
void re_do_flash_task(void)
{
    ReDoTask *t = (ReDoTask *)&D_80162978[D_8015169C];

    D_80163C74 = VIEW(battle_flash_view, void *(*)(int, int, int))(0, 0, re_do_flash_level);
    if (D_80062D98)
        return;
    if (t->frame < 16)
        re_do_flash_level += 15;
    if (t->frame >= 35)
        re_do_flash_level -= 15;
    if (++t->frame == 50)
        t->state = -1;
}

/* A flipbook at pos (a battle task); nothing here starts it. */
void re_do_flipbook_task(void)
{
    ReDoTask *t = (ReDoTask *)&D_801621F0[D_801590D4];

    battle_place_scaled(&t->pos, 0x2800, 0);
    re_do_flipbook.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&re_do_flipbook, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= re_do_flipbook_frames)
        t->state = -1;
}

/* A splash thrown off the ground, bouncing, 20 frames. */
void re_do_splash_task(void)
{
    ReDoTask *t = (ReDoTask *)&D_80162978[D_8015169C];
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
    re_do_splash.frame = t->kind;
    re_do_splash.code = grey == 8 ? 0x2C : 0x2E;
    re_do_splash.r = re_do_splash.g = re_do_splash.b = grey << 4;
    D_80163C74 = battle_draw_sprite_set(&re_do_splash, D_801517C0->ot, 12, D_80163C74);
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
void re_do_ripple_task(void)
{
    ReDoTask *t = (ReDoTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    SVECTOR rot;

    rot.vx = rot.vy = 0;
    rot.vz = t->spin;
    RotMatrix(&rot, &m);
    ScaleMatrix(&m, &re_do_ripple_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    re_do_ripple_draw.shade = 0x80 - t->frame * 6;
    re_do_ripple_draw.model = re_do_ripple_models[t->kind];
    re_do_packet = battle_draw_part(&re_do_ripple_draw, D_801517C0->ot, 12, re_do_packet);
    if (D_80062D98)
        return;
    t->pos.vy -= 200;
    t->spin += 0x100;
    if (++t->frame == 20)
        t->state = -1;
}

/* The core at the attacker, growing along the flight, 20 frames. */
void re_do_core_task(void)
{
    ReDoTask *t = (ReDoTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    VECTOR scale;

    RotMatrixYXZ(&re_do_core_rot, &m);
    MulMatrix0(&re_do_flight, &m, &m);
    scale.vx = scale.vy = scale.vz = t->frame * 1500;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    re_do_core_draw.shade = t->frame * 256;
    re_do_packet = battle_draw_part(&re_do_core_draw, D_801517C0->ot, 12, re_do_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 20)
        t->state = -1;
}

/* A puff of smoke behind the ball, shrinking and fading from its frame 3 to 20. */
void re_do_smoke_task(void)
{
    ReDoTask *t = (ReDoTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    VECTOR scale;

    if (t->frame >= 3) {
        RotMatrixYXZ(&re_do_smoke_rot, &m);
        MulMatrix0(&re_do_flight, &m, &m);
        scale.vx = scale.vy = scale.vz = 0x4000 - t->frame * 400;
        ScaleMatrix(&m, &scale);
        m.t[0] = t->pos.vx;
        m.t[1] = t->pos.vy;
        m.t[2] = t->pos.vz;
        CompMatrix(&D_800FA63C.m, &m, &w);
        SetRotMatrix(&w);
        SetTransMatrix(&w);
        SetFarColor(0, 0, 0);
        re_do_smoke_draw.shade = t->frame * 200;
        re_do_packet = battle_draw_part(&re_do_smoke_draw, D_801517C0->ot, 12, re_do_packet);
    }
    if (D_80062D98)
        return;
    if (++t->frame == 20)
        t->state = -1;
}

/* The burst on a target (a battle task): its flipbook drifting along vel. */
void re_do_burst_task(void)
{
    ReDoTask *t = (ReDoTask *)&D_801621F0[D_801590D4];

    battle_place_scaled(&t->pos, 0x4000, 0);
    re_do_burst.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&re_do_burst, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    if (++t->frame >= re_do_burst_frames)
        t->state = -1;
}

/* The glow at the attacker, pulsing, pulled 500 toward the camera, 40 frames. */
void re_do_glow_task(void)
{
    ReDoTask *t = (ReDoTask *)&D_80162978[D_8015169C];
    int scale;

    scale = ((short)(rsin(t->frame * 51) >> 5) << 7) + 0x1000;
    VIEW(battle_place_scaled, MATRIX * (*)(SVECTOR *, short, int))(&t->pos, scale, -500);
    re_do_glow.frame = t->frame % 2;
    re_do_packet = battle_draw_sprite_set(&re_do_glow, D_801517C0->ot, 12, re_do_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 40)
        t->state = -1;
}

/* The beam from the attacker along the flight: two layers, narrowing as it stretches, 20 frames. */
void re_do_beam_task(void)
{
    ReDoTask *t = (ReDoTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    VECTOR scale;

    RotMatrixYXZ(&re_do_beam_rot, &m);
    MulMatrix0(&re_do_flight, &m, &m);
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
    re_do_beam_draw.shade = 0x1000 - re_do_beam_fade * 256;
    re_do_beam_draw.model = re_do_beam_model0;
    re_do_packet = battle_draw_part(&re_do_beam_draw, D_801517C0->ot, 12, re_do_packet);
    re_do_beam_draw.model = re_do_beam_model1;
    re_do_packet = battle_draw_part(&re_do_beam_draw, D_801517C0->ot, 12, re_do_packet);
    if (D_80062D98)
        return;
    if (t->frame >= 13)
        re_do_beam_fade--;
    if (++t->frame == 20)
        t->state = -1;
}

/* The ball: three layers and a glow, flying along vel, shedding smoke, and splashes (and every third frame a ripple)
 * on the ground under it while it's above it; 20 frames. */
void re_do_ball_task(void)
{
    ReDoTask *t = (ReDoTask *)&D_80162978[D_8015169C];
    ReDoTask *n;
    MATRIX m, w;

    RotMatrixYXZ(&re_do_ball_rot, &m);
    MulMatrix0(&re_do_flight, &m, &m);
    ScaleMatrix(&m, &re_do_ball_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    re_do_ball_draw.shade = re_do_ball_fade << 4;
    re_do_ball_draw.model = re_do_ball_model0;
    re_do_packet = battle_draw_part(&re_do_ball_draw, D_801517C0->ot, 12, re_do_packet);
    re_do_ball_draw.model = re_do_ball_model1;
    re_do_packet = battle_draw_part(&re_do_ball_draw, D_801517C0->ot, 12, re_do_packet);
    re_do_ball_draw.model = re_do_ball_model2;
    re_do_packet = battle_draw_part(&re_do_ball_draw, D_801517C0->ot, 12, re_do_packet);
    battle_place_scaled(&t->pos, 0x4000, 0);
    re_do_ball_glow.r = re_do_ball_glow.g = re_do_ball_glow.b = re_do_ball_fade * 20;
    re_do_ball_glow.frame = t->frame % 2;
    re_do_packet = battle_draw_sprite_set(&re_do_ball_glow, D_801517C0->ot, 12, re_do_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    if (!(t->frame & 1)) {
        n = (ReDoTask *)&D_80162978[battle_task_start(re_do_smoke_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
    }
    if (t->pos.vy < 0) {
        n = (ReDoTask *)&D_80162978[battle_task_start(re_do_splash_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vz = t->pos.vz;
        n->pos.vy = 0;
        re_do_angle = rand() % 4096;
        n->vel.vx = (unsigned)(rcos(re_do_angle) * 15) >> 9;
        n->vel.vz = (unsigned)(rsin(re_do_angle) * 15) >> 9;
        n->vel.vy = -rand() % 300 - 50;
        n->kind = rand() % 7;
        if (!(t->frame % 3)) {
            n = (ReDoTask *)&D_80162978[battle_task_start(re_do_ripple_task)];
            n->pos.vx = t->pos.vx + rand() % 4000 - 2000;
            n->pos.vz = t->pos.vz + rand() % 4000 - 2000;
            n->pos.vy = 0;
            n->kind = rand() % 4;
        }
    }
    if (t->frame >= 13)
        re_do_ball_fade--;
    if (++t->frame == 20)
        t->state = -1;
}

/* The effect's run, 70 frames. */
void re_do_main_task(void)
{
    ReDoTask *t = (ReDoTask *)&D_80162978[D_8015169C];
    ReDoTask *n;
    SVECTOR v, r;
    MATRIX m;
    long flag;
    short i;

    if (D_80062D98)
        return;
    if (t->frame == 4) {
        battle_bone_position(t->attacker, D_801518E4[t->attacker].bone[8], &t->pos);
        v.vx = re_do_middle.vx - t->pos.vx;
        v.vy = re_do_middle.vy - t->pos.vy;
        v.vz = re_do_middle.vz - t->pos.vz;
        battle_look_matrix(&v, &re_do_flight);
        VectorNormalSS(&v, &v);
        t->vel.vx = v.vx * 75 >> 9;
        t->vel.vy = v.vy * 75 >> 9;
        t->vel.vz = v.vz * 75 >> 9;
        n = (ReDoTask *)&D_80162978[battle_task_start(re_do_core_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        n = (ReDoTask *)&D_80162978[battle_task_start(re_do_glow_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x174, t->attacker, 0x40);
    }
    if (t->frame == 20) {
        n = (ReDoTask *)&D_80162978[battle_task_start(re_do_beam_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        n = (ReDoTask *)&D_80162978[battle_task_start(re_do_ball_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        n->vel.vx = t->vel.vx;
        n->vel.vy = t->vel.vy;
        n->vel.vz = t->vel.vz;
        VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x164, t->attacker, 0x40);
    }
    if (t->frame == 20)
        battle_task_start(re_do_flash_task);
    if (t->frame == 0x36)
        battle_ease_start(0, 0x10);
    if (t->frame >= 0x25 && t->frame < 0x2C) {
        for (i = 0; i < 10; i++) {
            if (re_do_targets >> i & 1) {
                n = (ReDoTask *)&D_801621F0[battle_task60_start(re_do_burst_task)];
                battle_bone_position(i, D_801518E4[i].bone[0], &n->pos);
                v.vy = 80;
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
            if (re_do_targets >> i & 1)
                battle_queue_target_hit(i);
        }
    }
    if (t->frame > 20)
        D_801031E8.y += 0x10 - (short)(t->frame % 2) * 32;
    if (++t->frame == 70)
        t->state = -1;
}

void re_do_begin(int targets, int attacker)
{
    VECTOR v; /* unused: the frame the game keeps for them */
    SVECTOR d;

    battle_task_start(re_do_flip_task);
    re_do_targets = targets;
    ((ReDoTask *)&D_80162978[battle_task_start(re_do_main_task)])->attacker = attacker;
    re_do_targets_middle(targets, &re_do_middle);
    battle_queue_tim(re_do_texture, 0, 0, 0);
    D_800F5B70 = D_800F5B71 = D_800F5B72 = 0;
    battle_ease_start(0x1000, 0x10);
}
