/* MAGIC/HADO.BIN: 0x801B0000-0x801B19FC, then its texture, models, flipbooks and draw records, and its packet
 * buffers (zeros in the file) to 0x801EF238. On each target, 4 frames apart: a glow at the attacker's bone 6, a beam
 * stretching from it to the target's hit bone and a ball riding its tip; sparks on the target from frame 7, and at
 * frame 10 a shock wave, a core and 20 splashes there, then the hit at 0x23; the camera shakes while the wave
 * spreads. Sounds 0xFA and 0x176. Needs MASPSXFLAGS=--expand-div (its divides carry break checks). */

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
    SVECTOR vel; /* a target's task: its hit bone */
    short spin; /* a turn about z */
    short kind; /* a flipbook frame */
    short length; /* the beam's and the ball's: from the attacker to the target */
    short pad1A;
    short target;
    short pad1E;
} HadoTask;

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_ease_start(int to, int n);
int battle_task60_start(void (*fn)(void));
int rsin(int a);
int rcos(int a);
int SquareRoot0(int a);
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

extern unsigned char hado_texture[]; /* the texture */
extern unsigned char hado_beam_model0[], hado_beam_model1[], hado_ball_model0[], hado_ball_model1[], hado_ball_model2[], hado_wave_model0[], hado_wave_model1[];
extern int hado_spray_frames; /* the spray's frames */
extern int hado_spark_frames; /* the sparks' frames */
extern BattleSpriteSet hado_spray; /* the spray */
extern BattleSpriteSet hado_splash; /* the splash */
extern SVECTOR hado_core_rot;
extern BattleDraw hado_core_draw; /* the core */
extern short hado_wave_fade; /* the wave's fade */
extern BattleDraw hado_wave_draw; /* the wave */
extern BattleSpriteSet hado_spark; /* a spark */
extern BattleSpriteSet hado_glow; /* the glow */
extern short hado_beam_fade; /* the beam's fade */
extern BattleDraw hado_beam_draw; /* the beam */
extern SVECTOR hado_beam_rot;
extern short hado_ball_fade; /* the ball's fade */
extern VECTOR hado_ball_scale;
extern BattleDraw hado_ball_draw; /* the ball */
extern BattleSpriteSet hado_ball_glow; /* its glow */
extern SVECTOR hado_ball_rot;
extern SVECTOR hado_ball_pos; /* the ball's place */
extern MATRIX hado_beam_frame; /* the beam's frame: turned toward the target, at the attacker */
extern unsigned char hado_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *hado_packet; /* the next free packet */

void hado_begin(int targets, int attacker);

void hado_start(int targets, int attacker)
{
    hado_begin(targets, attacker);
}

/* The middle of the targets' hit bones; nothing here calls it. */
void hado_targets_middle(short mask, SVECTOR *out)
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
void hado_tipped_vector(short base, short range, SVECTOR *out)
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
void hado_set_gte(SVECTOR *pos, SVECTOR *rot, short scale, int dist)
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
void hado_flip_task(void)
{
    HadoTask *t = (HadoTask *)&D_80162978[D_8015169C];

    hado_packet = hado_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* Spray thrown up by the wave (a battle task): its flipbook at pos. */
void hado_spray_task(void)
{
    HadoTask *t = (HadoTask *)&D_801621F0[D_801590D4];

    battle_place_scaled(&t->pos, 0x2800, 0);
    hado_spray.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&hado_spray, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= hado_spray_frames)
        t->state = -1;
}

/* A splash thrown off the ground, bouncing, 30 frames. */
void hado_splash_task(void)
{
    HadoTask *t = (HadoTask *)&D_80162978[D_8015169C];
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
    hado_splash.frame = t->kind;
    hado_splash.code = grey == 8 ? 0x2C : 0x2E;
    hado_splash.r = hado_splash.g = hado_splash.b = grey << 4;
    D_80163C74 = battle_draw_sprite_set(&hado_splash, D_801517C0->ot, 12, D_80163C74);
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

/* The core on the target, growing and brightening, 15 frames. */
void hado_core_task(void)
{
    HadoTask *t = (HadoTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    VECTOR scale;

    RotMatrix(&hado_core_rot, &m);
    scale.vx = scale.vy = scale.vz = t->frame * 1500;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    hado_core_draw.shade = t->frame * 256;
    hado_packet = battle_draw_part(&hado_core_draw, D_801517C0->ot, 12, hado_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 15)
        t->state = -1;
}

/* The shock wave on the ground under the target: two rings turning opposite ways and a second layer, spreading and
 * fading; spray thrown up for 22 frames, the camera shaking; 30 frames. */
void hado_wave_task(void)
{
    HadoTask *t = (HadoTask *)&D_80162978[D_8015169C];
    HadoTask *n;
    MATRIX m, w;
    SVECTOR rot, spare1; /* spare1, spare2 unused: the game's frame has room for them */
    VECTOR spare2, scale;
    short i, a, r;

    rot.vy = t->frame * 64;
    rot.vx = rot.vz = 0;
    RotMatrix(&rot, &m);
    scale.vx = scale.vy = scale.vz = t->frame * 300 + 0x1000;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    hado_wave_draw.flags = 0x28;
    hado_wave_draw.model = hado_wave_model0;
    hado_wave_draw.shade = hado_wave_fade << 3;
    hado_packet = battle_draw_part(&hado_wave_draw, D_801517C0->ot, 12, hado_packet);
    hado_wave_draw.flags = 0xA8;
    hado_wave_draw.model = hado_wave_model1;
    hado_wave_draw.shade = 0x1000 - hado_wave_fade * 512;
    hado_packet = battle_draw_part(&hado_wave_draw, D_801517C0->ot, 12, hado_packet);
    rot.vy = -t->frame * 64;
    rot.vx = rot.vz = 0;
    RotMatrix(&rot, &m);
    scale.vx = scale.vy = scale.vz = t->frame * 280 + 0x800;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    hado_wave_draw.flags = 0x28;
    hado_wave_draw.model = hado_wave_model0;
    hado_wave_draw.shade = hado_wave_fade << 3;
    hado_packet = battle_draw_part(&hado_wave_draw, D_801517C0->ot, 12, hado_packet);
    if (D_80062D98)
        return;
    if (t->frame < 22) {
        r = t->frame * 80;
        for (i = 0; i < 6; i++) {
            a = rand() % 4096;
            n = (HadoTask *)&D_801621F0[battle_task60_start(hado_spray_task)];
            n->pos.vx = t->pos.vx + (rcos(a) * r >> 12);
            n->pos.vz = t->pos.vz + (rsin(a) * r >> 12);
            n->pos.vy = -150;
            n->kind = 2;
        }
    }
    D_801031E8.y += (short)(t->frame % 2) * 16 - 8;
    if (t->frame >= 15)
        hado_wave_fade--;
    if (++t->frame == 30)
        t->state = -1;
}

/* A spark on the target, its flipbook at pos. */
void hado_spark_task(void)
{
    HadoTask *t = (HadoTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2000, 0);
    hado_spark.frame = t->frame;
    hado_packet = battle_draw_sprite_set(&hado_spark, D_801517C0->ot, 12, hado_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= hado_spark_frames)
        t->state = -1;
}

/* The glow at the attacker, shrinking, dimming from frame 6, 10 frames. */
void hado_glow_task(void)
{
    HadoTask *t = (HadoTask *)&D_80162978[D_8015169C];
    short grey;

    if (t->frame < 6)
        grey = 4;
    else
        grey = 10 - t->frame;
    VIEW(battle_place_scaled, MATRIX * (*)(SVECTOR *, short, int))(&t->pos, 0x3000 - t->frame * 600, 0);
    hado_glow.frame = t->frame % 2;
    hado_glow.r = hado_glow.g = hado_glow.b = grey << 5;
    hado_packet = battle_draw_sprite_set(&hado_glow, D_801517C0->ot, 12, hado_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 10)
        t->state = -1;
}

/* The beam from the attacker along the beam's frame: two layers, narrowing as it stretches to the target, 10 frames. */
void hado_beam_task(void)
{
    HadoTask *t = (HadoTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    VECTOR scale;

    RotMatrixYXZ(&hado_beam_rot, &m);
    MulMatrix0(&hado_beam_frame, &m, &m);
    scale.vx = scale.vz = 0x2000 - t->frame * 512;
    scale.vy = t->length * t->frame / 6;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    hado_beam_draw.shade = 0x1000 - hado_beam_fade * 256;
    hado_beam_draw.model = hado_beam_model0;
    hado_packet = battle_draw_part(&hado_beam_draw, D_801517C0->ot, 12, hado_packet);
    hado_beam_draw.model = hado_beam_model1;
    hado_packet = battle_draw_part(&hado_beam_draw, D_801517C0->ot, 12, hado_packet);
    if (D_80062D98)
        return;
    if (t->frame >= 7)
        hado_beam_fade -= 2;
    if (++t->frame == 10)
        t->state = -1;
}

/* The ball at the beam's tip: three layers and a glow, fading from frame 3, 10 frames. */
void hado_ball_task(void)
{
    HadoTask *t = (HadoTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    long flag;

    hado_ball_pos.vx = 0;
    hado_ball_pos.vy = 0;
    hado_ball_pos.vz = t->length * t->frame / 6;
    hado_beam_frame.t[0] = t->pos.vx;
    hado_beam_frame.t[1] = t->pos.vy;
    hado_beam_frame.t[2] = t->pos.vz;
    SetRotMatrix(&hado_beam_frame);
    SetTransMatrix(&hado_beam_frame);
    RotTransSV(&hado_ball_pos, &hado_ball_pos, &flag);
    RotMatrixYXZ(&hado_ball_rot, &m);
    MulMatrix0(&hado_beam_frame, &m, &m);
    ScaleMatrix(&m, &hado_ball_scale);
    m.t[0] = hado_ball_pos.vx;
    m.t[1] = hado_ball_pos.vy;
    m.t[2] = hado_ball_pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    hado_ball_draw.shade = hado_ball_fade << 4;
    hado_ball_draw.model = hado_ball_model0;
    hado_packet = battle_draw_part(&hado_ball_draw, D_801517C0->ot, 12, hado_packet);
    hado_ball_draw.model = hado_ball_model1;
    hado_packet = battle_draw_part(&hado_ball_draw, D_801517C0->ot, 12, hado_packet);
    hado_ball_draw.model = hado_ball_model2;
    hado_packet = battle_draw_part(&hado_ball_draw, D_801517C0->ot, 12, hado_packet);
    battle_place_scaled(&hado_ball_pos, 0x3000, 0);
    hado_ball_glow.r = hado_ball_glow.g = hado_ball_glow.b = hado_ball_fade * 20;
    hado_ball_glow.frame = t->frame % 2;
    hado_packet = battle_draw_sprite_set(&hado_ball_glow, D_801517C0->ot, 12, hado_packet);
    if (D_80062D98)
        return;
    if (t->frame >= 3)
        hado_ball_fade--;
    if (++t->frame == 10)
        t->state = -1;
}

/* A target's run, 45 frames. */
void hado_target_task(void)
{
    HadoTask *t = (HadoTask *)&D_80162978[D_8015169C];
    HadoTask *n;
    SVECTOR d;
    VECTOR spare; /* unused: the game's frame has room for it */
    short i, length;

    if (D_80062D98)
        return;
    if (!t->frame) {
        n = (HadoTask *)&D_80162978[battle_task_start(hado_glow_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
    }
    if (!t->frame) {
        n = (HadoTask *)&D_80162978[battle_task_start(hado_beam_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        d.vx = t->vel.vx - n->pos.vx;
        d.vy = t->vel.vy - n->pos.vy;
        d.vz = t->vel.vz - n->pos.vz;
        length = SquareRoot0(d.vx * d.vx + d.vy * d.vy + d.vz * d.vz);
        n->length = length * 4608 / 3000;
        n->pad1A = 0;
        n = (HadoTask *)&D_80162978[battle_task_start(hado_ball_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        n->length = length;
        n->pad1A = 0;
    }
    if (t->frame >= 7 && t->frame < 14) {
        for (i = 0; i < 2; i++) {
            n = (HadoTask *)&D_80162978[battle_task_start(hado_spark_task)];
            n->pos.vx = t->vel.vx + rand() % 1200 - 600;
            n->pos.vy = t->vel.vy + rand() % 1200 - 600;
            n->pos.vz = t->vel.vz + rand() % 1200 - 600;
        }
    }
    if (t->frame == 10) {
        n = (HadoTask *)&D_80162978[battle_task_start(hado_wave_task)];
        n->pos.vx = t->vel.vx;
        n->pos.vy = 0;
        n->pos.vz = t->vel.vz;
        n->kind = 0;
        n = (HadoTask *)&D_80162978[battle_task_start(hado_core_task)];
        n->pos.vx = t->vel.vx;
        n->pos.vy = -300;
        n->pos.vz = t->vel.vz;
        for (i = 0; i < 20; i++) {
            n = (HadoTask *)&D_80162978[battle_task_start(hado_splash_task)];
            n->pos.vx = t->vel.vx;
            n->pos.vz = t->vel.vz;
            n->pos.vy = 0;
            hado_tipped_vector(-250, 100, &n->vel);
            n->kind = rand() % 7;
        }
        VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x176, t->target, 0x40);
    }
    if (t->frame == 0x23)
        battle_queue_target_hit(t->target);
    if (++t->frame == 0x2D) {
        t->state = -1;
        battle_ease_start(0, 10);
    }
}

void hado_target(int target, int attacker)
{
    HadoTask *t = (HadoTask *)&D_80162978[battle_task_start(hado_target_task)];
    SVECTOR d;

    battle_bone_position(attacker, D_801518E4[attacker].bone[6], &t->pos);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->vel);
    d.vx = t->vel.vx - t->pos.vx;
    d.vy = t->vel.vy - t->pos.vy;
    d.vz = t->vel.vz - t->pos.vz;
    battle_look_matrix(&d, &hado_beam_frame);
    t->target = target;
    D_800F5B70 = D_800F5B71 = D_800F5B72 = 0;
    battle_ease_start(0xC00, 10);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0xFA, attacker, 0x40);
}

void hado_begin(int targets, int attacker)
{
    battle_task_start(hado_flip_task);
    battle_queue_tim(hado_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, hado_target);
}
