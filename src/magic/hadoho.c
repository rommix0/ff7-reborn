/* MAGIC/HADOHO.BIN: 0x801B0000-0x801B1B40, then its texture, models, flipbooks and draw records, and its packet
 * buffers (zeros in the file) to 0x801ED64C. CHO_KYU.BIN's effect with fewer parts: a core and a pulsing glow gather
 * at the attacker's bone 8, then a beam and a ball fly at the targets' middle, the ball trailing smoke and throwing
 * splashes and ripples off the ground under it, with a reddish flash; the targets burst from frame 0x25, are hit at
 * 0x28, and the camera shakes from frame 21. Sounds 0x174, 0x176, 0xFA. Needs MASPSXFLAGS=--expand-div (its
 * divides carry break checks). The (unsigned) casts before >> into a short: the game's shifts are logical there. */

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
} HadohoTask;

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
void RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);

extern short D_801590D4; /* the battle task running */
extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the far colour */
extern BattleVec D_801031E8; /* the camera's target */

extern unsigned char hadoho_texture[]; /* the texture */
extern unsigned char hadoho_beam_model0[], hadoho_beam_model1[], hadoho_ball_model0[], hadoho_ball_model1[], hadoho_ball_model2[];
extern int hadoho_flipbook_frames; /* the flipbook's frames */
extern int hadoho_burst_frames; /* the burst's frames */
extern short hadoho_flash_level; /* the flash's level */
extern BattleSpriteSet hadoho_flipbook; /* a flipbook */
extern BattleSpriteSet hadoho_splash; /* the splash */
extern VECTOR hadoho_ripple_scale; /* the ripple's scale */
extern BattleDraw hadoho_ripple_draw; /* the ripple */
extern void *hadoho_ripple_models[4]; /* its models */
extern SVECTOR hadoho_core_rot;
extern BattleDraw hadoho_core_draw; /* the core */
extern SVECTOR hadoho_smoke_rot;
extern BattleDraw hadoho_smoke_draw; /* the smoke */
extern BattleSpriteSet hadoho_burst; /* the burst on a target */
extern BattleSpriteSet hadoho_glow; /* the glow */
extern short hadoho_beam_fade; /* the beam's fade */
extern BattleDraw hadoho_beam_draw; /* the beam */
extern SVECTOR hadoho_beam_rot;
extern short hadoho_ball_fade; /* the ball's fade */
extern VECTOR hadoho_ball_scale;
extern BattleDraw hadoho_ball_draw; /* the ball */
extern BattleSpriteSet hadoho_ball_glow; /* its glow */
extern SVECTOR hadoho_ball_rot;
extern short hadoho_angle; /* an angle */
extern MATRIX hadoho_flight; /* the flight's frame: turned toward the targets */
extern short hadoho_targets; /* the targets */
extern SVECTOR hadoho_middle; /* their middle */
extern unsigned char hadoho_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *hadoho_packet; /* the next free packet */

void hadoho_begin(int targets, int attacker);

void hadoho_start(int targets, int attacker)
{
    hadoho_begin(targets, attacker);
}

/* The middle of the targets' hit bones. */
void hadoho_targets_middle(short mask, SVECTOR *out)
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
void hadoho_tipped_vector(short base, short range, SVECTOR *out)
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
void hadoho_set_gte(SVECTOR *pos, SVECTOR *rot, short scale, int dist)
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
void hadoho_flip_task(void)
{
    HadohoTask *t = (HadohoTask *)&D_80162978[D_8015169C];

    hadoho_packet = hadoho_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* The flash, red at full level and green at half: up over 16 frames, down from 35, 50 frames. */
void hadoho_flash_task(void)
{
    HadohoTask *t = (HadohoTask *)&D_80162978[D_8015169C];

    D_80163C74 = VIEW(battle_flash_view, void *(*)(int, int, int))(hadoho_flash_level, hadoho_flash_level >> 1, 0);
    if (D_80062D98)
        return;
    if (t->frame < 16)
        hadoho_flash_level += 15;
    if (t->frame >= 35)
        hadoho_flash_level -= 15;
    if (++t->frame == 50)
        t->state = -1;
}

/* A flipbook at pos (a battle task); nothing here starts it. */
void hadoho_flipbook_task(void)
{
    HadohoTask *t = (HadohoTask *)&D_801621F0[D_801590D4];

    battle_place_scaled(&t->pos, 0x2800, 0);
    hadoho_flipbook.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&hadoho_flipbook, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= hadoho_flipbook_frames)
        t->state = -1;
}

/* A splash thrown off the ground, bouncing, 20 frames. */
void hadoho_splash_task(void)
{
    HadohoTask *t = (HadohoTask *)&D_80162978[D_8015169C];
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
    hadoho_splash.frame = t->kind;
    hadoho_splash.code = grey == 8 ? 0x2C : 0x2E;
    hadoho_splash.r = hadoho_splash.g = hadoho_splash.b = grey << 4;
    D_80163C74 = battle_draw_sprite_set(&hadoho_splash, D_801517C0->ot, 12, D_80163C74);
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
void hadoho_ripple_task(void)
{
    HadohoTask *t = (HadohoTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    SVECTOR rot;

    rot.vx = rot.vy = 0;
    rot.vz = t->spin;
    RotMatrix(&rot, &m);
    ScaleMatrix(&m, &hadoho_ripple_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    hadoho_ripple_draw.shade = 0x80 - t->frame * 6;
    hadoho_ripple_draw.model = hadoho_ripple_models[t->kind];
    hadoho_packet = battle_draw_part(&hadoho_ripple_draw, D_801517C0->ot, 12, hadoho_packet);
    if (D_80062D98)
        return;
    t->pos.vy -= 200;
    t->spin += 0x100;
    if (++t->frame == 20)
        t->state = -1;
}

/* The core at the attacker, growing along the flight, 20 frames. */
void hadoho_core_task(void)
{
    HadohoTask *t = (HadohoTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    VECTOR scale;

    RotMatrixYXZ(&hadoho_core_rot, &m);
    MulMatrix0(&hadoho_flight, &m, &m);
    scale.vx = scale.vy = scale.vz = t->frame * 1500;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    hadoho_core_draw.shade = t->frame * 256;
    hadoho_packet = battle_draw_part(&hadoho_core_draw, D_801517C0->ot, 12, hadoho_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 20)
        t->state = -1;
}

/* A puff of smoke behind the ball, shrinking and fading from its frame 3 to 20. */
void hadoho_smoke_task(void)
{
    HadohoTask *t = (HadohoTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    VECTOR scale;

    if (t->frame >= 3) {
        RotMatrixYXZ(&hadoho_smoke_rot, &m);
        MulMatrix0(&hadoho_flight, &m, &m);
        scale.vx = scale.vy = scale.vz = 0x4000 - t->frame * 400;
        ScaleMatrix(&m, &scale);
        m.t[0] = t->pos.vx;
        m.t[1] = t->pos.vy;
        m.t[2] = t->pos.vz;
        CompMatrix(&D_800FA63C.m, &m, &w);
        SetRotMatrix(&w);
        SetTransMatrix(&w);
        SetFarColor(0, 0, 0);
        hadoho_smoke_draw.shade = t->frame * 200;
        hadoho_packet = battle_draw_part(&hadoho_smoke_draw, D_801517C0->ot, 12, hadoho_packet);
    }
    if (D_80062D98)
        return;
    if (++t->frame == 20)
        t->state = -1;
}

/* The burst on a target (a battle task): its flipbook drifting along vel. */
void hadoho_burst_task(void)
{
    HadohoTask *t = (HadohoTask *)&D_801621F0[D_801590D4];

    battle_place_scaled(&t->pos, 0x4000, 0);
    hadoho_burst.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&hadoho_burst, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    if (++t->frame >= hadoho_burst_frames)
        t->state = -1;
}

/* The glow at the attacker, pulsing, 40 frames. */
void hadoho_glow_task(void)
{
    HadohoTask *t = (HadohoTask *)&D_80162978[D_8015169C];
    int scale;

    scale = ((short)(rsin(t->frame * 51) >> 5) << 7) + 0x1000;
    VIEW(battle_place_scaled, MATRIX * (*)(SVECTOR *, short, int))(&t->pos, scale, 0);
    hadoho_glow.frame = t->frame % 2;
    hadoho_packet = battle_draw_sprite_set(&hadoho_glow, D_801517C0->ot, 12, hadoho_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 40)
        t->state = -1;
}

/* The beam from the attacker along the flight: two layers, narrowing as it stretches, 20 frames. */
void hadoho_beam_task(void)
{
    HadohoTask *t = (HadohoTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    VECTOR scale;

    RotMatrixYXZ(&hadoho_beam_rot, &m);
    MulMatrix0(&hadoho_flight, &m, &m);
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
    hadoho_beam_draw.shade = 0x1000 - hadoho_beam_fade * 256;
    hadoho_beam_draw.model = hadoho_beam_model0;
    hadoho_packet = battle_draw_part(&hadoho_beam_draw, D_801517C0->ot, 12, hadoho_packet);
    hadoho_beam_draw.model = hadoho_beam_model1;
    hadoho_packet = battle_draw_part(&hadoho_beam_draw, D_801517C0->ot, 12, hadoho_packet);
    if (D_80062D98)
        return;
    if (t->frame >= 13)
        hadoho_beam_fade--;
    if (++t->frame == 20)
        t->state = -1;
}

/* The ball: three layers and a glow, flying along vel, shedding smoke, and splashes (and every third frame a ripple)
 * on the ground under it while it's above it; 20 frames. */
void hadoho_ball_task(void)
{
    HadohoTask *t = (HadohoTask *)&D_80162978[D_8015169C];
    HadohoTask *n;
    MATRIX m, w;

    RotMatrixYXZ(&hadoho_ball_rot, &m);
    MulMatrix0(&hadoho_flight, &m, &m);
    ScaleMatrix(&m, &hadoho_ball_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    hadoho_ball_draw.shade = hadoho_ball_fade << 4;
    hadoho_ball_draw.model = hadoho_ball_model0;
    hadoho_packet = battle_draw_part(&hadoho_ball_draw, D_801517C0->ot, 12, hadoho_packet);
    hadoho_ball_draw.model = hadoho_ball_model1;
    hadoho_packet = battle_draw_part(&hadoho_ball_draw, D_801517C0->ot, 12, hadoho_packet);
    hadoho_ball_draw.model = hadoho_ball_model2;
    hadoho_packet = battle_draw_part(&hadoho_ball_draw, D_801517C0->ot, 12, hadoho_packet);
    battle_place_scaled(&t->pos, 0x4000, 0);
    hadoho_ball_glow.r = hadoho_ball_glow.g = hadoho_ball_glow.b = hadoho_ball_fade * 20;
    hadoho_ball_glow.frame = t->frame % 2;
    hadoho_packet = battle_draw_sprite_set(&hadoho_ball_glow, D_801517C0->ot, 12, hadoho_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    if (!(t->frame & 1)) {
        n = (HadohoTask *)&D_80162978[battle_task_start(hadoho_smoke_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
    }
    if (t->pos.vy < 0) {
        n = (HadohoTask *)&D_80162978[battle_task_start(hadoho_splash_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vz = t->pos.vz;
        n->pos.vy = 0;
        hadoho_angle = rand() % 4096;
        n->vel.vx = (unsigned)(rcos(hadoho_angle) * 15) >> 9;
        n->vel.vz = (unsigned)(rsin(hadoho_angle) * 15) >> 9;
        n->vel.vy = -rand() % 300 - 50;
        n->kind = rand() % 7;
        if (!(t->frame % 3)) {
            n = (HadohoTask *)&D_80162978[battle_task_start(hadoho_ripple_task)];
            n->pos.vx = t->pos.vx + rand() % 4000 - 2000;
            n->pos.vz = t->pos.vz + rand() % 4000 - 2000;
            n->pos.vy = 0;
            n->kind = rand() % 4;
        }
    }
    if (t->frame >= 13)
        hadoho_ball_fade--;
    if (++t->frame == 20)
        t->state = -1;
}

/* The effect's run, 75 frames. */
void hadoho_main_task(void)
{
    HadohoTask *t = (HadohoTask *)&D_80162978[D_8015169C];
    HadohoTask *n;
    SVECTOR v, r;
    MATRIX m;
    long flag;
    short i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        n = (HadohoTask *)&D_80162978[battle_task_start(hadoho_core_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        n = (HadohoTask *)&D_80162978[battle_task_start(hadoho_glow_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x174, t->attacker, 0x40);
    }
    if (t->frame == 20) {
        n = (HadohoTask *)&D_80162978[battle_task_start(hadoho_beam_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        n = (HadohoTask *)&D_80162978[battle_task_start(hadoho_ball_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        n->vel.vx = t->vel.vx;
        n->vel.vy = t->vel.vy;
        n->vel.vz = t->vel.vz;
        VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x176, t->attacker, 0x40);
    }
    if (t->frame == 20)
        battle_task_start(hadoho_flash_task);
    if (t->frame == 0x36)
        battle_ease_start(0, 0x10);
    if (t->frame >= 0x25 && t->frame < 0x2C) {
        for (i = 0; i < 10; i++) {
            if (hadoho_targets >> i & 1) {
                n = (HadohoTask *)&D_801621F0[battle_task60_start(hadoho_burst_task)];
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
            if (hadoho_targets >> i & 1)
                battle_queue_target_hit(i);
        }
        VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0xFA, -1, 0x40);
    }
    if (t->frame > 20)
        D_801031E8.y += 0x10 - (short)(t->frame % 2) * 32;
    if (++t->frame == 75)
        t->state = -1;
}

void hadoho_begin(int targets, int attacker)
{
    HadohoTask *t;
    VECTOR v;
    SVECTOR d;

    battle_task_start(hadoho_flip_task);
    hadoho_targets = targets;
    t = (HadohoTask *)&D_80162978[battle_task_start(hadoho_main_task)];
    battle_bone_position(attacker, D_801518E4[attacker].bone[8], &t->pos);
    hadoho_targets_middle(targets, &hadoho_middle);
    v.vx = d.vx = hadoho_middle.vx - t->pos.vx;
    v.vy = d.vy = hadoho_middle.vy - t->pos.vy;
    v.vz = d.vz = hadoho_middle.vz - t->pos.vz;
    battle_look_matrix(&d, &hadoho_flight);
    VectorNormal(&v, &v);
    t->vel.vx = (unsigned)(v.vx * 75) >> 9;
    t->vel.vy = (unsigned)(v.vy * 75) >> 9;
    t->vel.vz = (unsigned)(v.vz * 75) >> 9;
    t->attacker = attacker;
    battle_queue_tim(hadoho_texture, 0, 0, 0);
    D_800F5B70 = D_800F5B71 = D_800F5B72 = 0;
    battle_ease_start(0x1000, 0x10);
}
