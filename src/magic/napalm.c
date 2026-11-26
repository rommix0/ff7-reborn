/* MAGIC/NAPALM.BIN: 0x801B0000-0x801B18F0, then its texture, models, flipbooks and draw records to 0x801D888C, and past
 * the file its packet buffers. For each target, 4 frames apart: flames puff from the attacker's bone 9 for 10 frames,
 * two burning blobs arc off at frame 5 trailing flames, a fireball flies at the target from frame 10 trailing a streak;
 * at 20 a shockwave on the ground under the target (its model morphing between two shapes, sparks thrown off, the
 * camera shaking), a rising ring and 20 splashes; the hit at frame 40. Sounds 0x82 (start) and 0x176 (impact). Shares
 * its first helpers with ENERGY.BIN. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* Every task of the file sees its slot this way. The target's task keeps the target's hit bone in vel. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short ry;   /* the fireball's heading */
    short spin; /* a splash's turn about z */
    short pad18;
    short kind; /* a flame's flipbook; a splash's frame */
    short target;
} NapalmTask;

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
int battle_task60_start(void (*fn)(void));
int rand(void);
int rsin(int a);
int rcos(int a);
int ratan2(int y, int x);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void RotMatrix(SVECTOR *r, MATRIX *m);
void RotMatrixY(int a, MATRIX *m);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);

extern short D_801590D4; /* the battle task running */
extern BattleVec D_801031E8; /* the camera's target */

extern unsigned char napalm_texture[]; /* the texture */
extern unsigned char napalm_fireball_model[]; /* the fireball */
extern SVECTOR napalm_wave_shape0[], napalm_wave_shape1[]; /* the shockwave's two shapes */
extern unsigned char napalm_shockwave_model[]; /* the shockwave: its vertex bytes, then the vertices from +4 */
extern unsigned char napalm_shockwave_model2[], napalm_shockwave_model3[]; /* the shockwave's other layers */
extern int napalm_spark_frames; /* the spark's frames */
extern BattleSpriteSet napalm_flame; /* a flame */
extern unsigned char *napalm_flame_books[2]; /* the flames' flipbooks: +4 their frames */
extern short napalm_flame_scales[2]; /* the flames' scales */
extern BattleSpriteSet napalm_spark; /* a spark of the shockwave */
extern VECTOR napalm_fireball_scale; /* the fireball's scale */
extern BattleDraw napalm_fireball_draw; /* the fireball */
extern SVECTOR napalm_fireball_rot; /* the fireball's turn */
extern BattleSpriteSet napalm_fireball_glow; /* the fireball's glow */
extern BattleSpriteSet napalm_streak; /* its streak */
extern BattleSpriteSet napalm_splash; /* a splash */
extern SVECTOR napalm_ring_rot; /* the rising ring's turn */
extern BattleDraw napalm_ring_draw; /* the rising ring */
extern short napalm_shockwave_fade; /* the shockwave's fade */
extern BattleDraw napalm_shockwave_draw; /* the shockwave */
extern unsigned char napalm_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *napalm_packet; /* the next free packet */

void napalm_begin(int targets, int attacker);
extern volatile unsigned char D_80062D98x; /* D_80062D98x (.ld): the shockwave reads the pause flag as volatile */

void napalm_start(int targets, int attacker)
{
    napalm_begin(targets, attacker);
}

/* The middle of the targets' hit bones; nothing here calls it. */
void napalm_targets_middle(short mask, SVECTOR *out)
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
void napalm_tipped_vector(short base, short range, SVECTOR *out)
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
void napalm_set_gte(SVECTOR *pos, SVECTOR *rot, short scale, int dist)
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
void napalm_flip_task(void)
{
    NapalmTask *t = (NapalmTask *)&D_80162978[D_8015169C];

    napalm_packet = napalm_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A flame, its flipbook at pos; kind 0 drifts by vel. */
void napalm_flame_task(void)
{
    NapalmTask *t = (NapalmTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, napalm_flame_scales[t->kind], 0);
    napalm_flame.frame = t->frame;
    napalm_flame.data = napalm_flame_books[t->kind];
    napalm_packet = battle_draw_sprite_set(&napalm_flame, D_801517C0->ot, 12, napalm_packet);
    if (D_80062D98x)
        return;
    if (!t->kind) {
        t->pos.vx += t->vel.vx;
        t->pos.vy += t->vel.vy;
        t->pos.vz += t->vel.vz;
    }
    if (++t->frame == *(int *)(napalm_flame_books[t->kind] + 4))
        t->state = -1;
}

/* A spark of the shockwave (a battle task): its flipbook at pos, darkening. */
void napalm_spark_task(void)
{
    NapalmTask *t = (NapalmTask *)&D_801621F0[D_801590D4];

    battle_place_scaled(&t->pos, 0x1800, 0);
    napalm_spark.frame = t->frame;
    napalm_spark.r = napalm_spark.g = napalm_spark.b = 0x40 - t->frame * 4;
    D_80163C74 = battle_draw_sprite_set(&napalm_spark, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98x)
        return;
    if (++t->frame >= napalm_spark_frames)
        t->state = -1;
}

/* A burning blob falling along vel, dropping a flame each frame, 10 frames. */
void napalm_blob_task(void)
{
    NapalmTask *t = (NapalmTask *)&D_80162978[D_8015169C];
    NapalmTask *n;

    if (D_80062D98x)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    t->vel.vy += 10;
    n = (NapalmTask *)&D_80162978[battle_task_start(napalm_flame_task)];
    n->pos.vx = t->pos.vx;
    n->pos.vy = t->pos.vy;
    n->pos.vz = t->pos.vz;
    n->kind = 1;
    if (++t->frame == 10)
        t->state = -1;
}

/* The fireball flying along vel on its heading, its glow and a streak of 12 behind it, 10 frames. */
void napalm_fireball_task(void)
{
    NapalmTask *t;
    MATRIX m, w;
    SVECTOR p, d;
    short i;

    napalm_fireball_rot.vx = -0x400;
    napalm_fireball_rot.vy = -0x400;
    napalm_fireball_rot.vz = 0;
    t = (NapalmTask *)&D_80162978[D_8015169C];
    RotMatrix(&napalm_fireball_rot, &m);
    RotMatrixY(t->ry, &m);
    ScaleMatrix(&m, &napalm_fireball_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    napalm_packet = battle_draw_part(&napalm_fireball_draw, D_801517C0->ot, 12, napalm_packet);
    battle_place_scaled(&t->pos, 0x2000, 0);
    napalm_fireball_glow.frame = t->frame % 3;
    napalm_packet = battle_draw_sprite_set(&napalm_fireball_glow, D_801517C0->ot, 12, napalm_packet);
    p.vx = t->pos.vx;
    p.vy = t->pos.vy;
    p.vz = t->pos.vz;
    d.vx = -rsin(t->ry) * ((short)(t->frame % 2) * 80 + 80) >> 12;
    d.vz = -rcos(t->ry) * ((short)(t->frame % 2) * 80 + 80) >> 12;
    for (i = 0; i < 12; i++) {
        battle_place_scaled(&p, 0x2000, 0);
        napalm_streak.frame = i >> 1;
        napalm_packet = battle_draw_sprite_set(&napalm_streak, D_801517C0->ot, 12, napalm_packet);
        p.vx += d.vx;
        p.vz += d.vz;
    }
    if (D_80062D98x)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    if (++t->frame == 10)
        t->state = -1;
}

/* A splash thrown off the ground, bouncing, 30 frames. */
void napalm_splash_task(void)
{
    NapalmTask *t = (NapalmTask *)&D_80162978[D_8015169C];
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
    napalm_splash.frame = t->kind;
    napalm_splash.code = grey == 8 ? 0x2C : 0x2E;
    napalm_splash.r = napalm_splash.g = napalm_splash.b = grey << 4;
    D_80163C74 = battle_draw_sprite_set(&napalm_splash, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98x)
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
void napalm_ring_task(void)
{
    NapalmTask *t = (NapalmTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    VECTOR scale;

    RotMatrix(&napalm_ring_rot, &m);
    scale.vx = scale.vy = scale.vz = t->frame * 1500;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    napalm_ring_draw.shade = t->frame * 256;
    napalm_packet = battle_draw_part(&napalm_ring_draw, D_801517C0->ot, 12, napalm_packet);
    if (D_80062D98x)
        return;
    if (++t->frame == 15)
        t->state = -1;
}

/* The shockwave on the ground at the target: three layers turning and growing, the first morphing from one shape to
 * the other over 30 frames; sparks for 22 frames while the camera shakes; fading from frame 23, 30 frames. */
void napalm_shockwave_task(void)
{
    NapalmTask *t = (NapalmTask *)&D_80162978[D_8015169C];
    NapalmTask *n;
    MATRIX m, w;
    SVECTOR r, pad0; /* pad0, pad1 unused: the game's frame has room for them */
    VECTOR pad1, scale;
    unsigned char *model;
    SVECTOR *v, *from, *to, *f, *g, *p;
    short count;
    short i, a, d;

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
    napalm_shockwave_draw.flags = 0x28;
    napalm_shockwave_draw.model = model = napalm_shockwave_model;
    napalm_shockwave_draw.shade = napalm_shockwave_fade << 4;
    napalm_packet = battle_draw_part(&napalm_shockwave_draw, D_801517C0->ot, 12, napalm_packet);
    napalm_shockwave_draw.flags = 0x28;
    napalm_shockwave_draw.model = napalm_shockwave_model2;
    napalm_packet = battle_draw_part(&napalm_shockwave_draw, D_801517C0->ot, 12, napalm_packet);
    napalm_shockwave_draw.flags = 0xA8;
    napalm_shockwave_draw.model = napalm_shockwave_model3;
    napalm_shockwave_draw.shade = 0x1000 - napalm_shockwave_fade * 512;
    napalm_packet = battle_draw_part(&napalm_shockwave_draw, D_801517C0->ot, 12, napalm_packet);
    if (D_80062D98x)
        return;
    from = napalm_wave_shape0;
    to = napalm_wave_shape1;
    v = (SVECTOR *)(model + 4);
    count = *(short *)model / 8;
    for (i = 0; i < count; i++) {
        f = from + i;
        g = to + i;
        p = v + i;
        p->vx = f->vx + (g->vx - f->vx) * t->frame / 30;
        p->vy = f->vy + (g->vy - f->vy) * t->frame / 30;
        p->vz = f->vz + (g->vz - f->vz) * t->frame / 30;
    }
    if (t->frame < 22) {
        d = t->frame * 80;
        for (i = 0; i < 4; i++) {
            a = rand() % 4096;
            n = (NapalmTask *)&D_801621F0[battle_task60_start(napalm_spark_task)];
            n->pos.vx = t->pos.vx + (rcos(a) * d >> 12);
            n->pos.vz = t->pos.vz + (rsin(a) * d >> 12);
            n->pos.vy = -150;
            n->kind = 2;
        }
    }
    D_801031E8.y += (short)(t->frame % 2) * 16 - 8;
    if (t->frame >= 23)
        napalm_shockwave_fade--;
    if (++t->frame == 30)
        t->state = -1;
}

/* A target's run, 55 frames: flames puff at the attacker for 10 frames; two blobs at 5; the fireball at 10; the
 * shockwave, ring and splashes at 20; the hit at 40. */
void napalm_target_task(void)
{
    NapalmTask *t = (NapalmTask *)&D_80162978[D_8015169C];
    NapalmTask *n;
    MATRIX pad0; /* pad0, pad1, pad2 unused: the game's frame has room for them */
    VECTOR pad1;
    SVECTOR pad2;
    short i, a;
    int b;

    if (D_80062D98x)
        return;
    if (t->frame < 10) {
        for (i = 0; i < 4; i++) {
            n = (NapalmTask *)&D_80162978[battle_task_start(napalm_flame_task)];
            n->pos.vx = t->pos.vx;
            n->pos.vy = t->pos.vy;
            n->pos.vz = t->pos.vz;
            a = rand() % 4096;
            n->vel.vx = (unsigned int)(rcos(a) * 5) >> 8;
            n->vel.vz = (unsigned int)(rsin(a) * 5) >> 8;
            n->vel.vy = -rand() % 80;
            n->kind = 0;
        }
    }
    if (t->frame == 5) {
        a = ratan2(t->vel.vx - t->pos.vx, t->vel.vz - t->pos.vz);
        for (i = 0; i < 2; i++) {
            n = (NapalmTask *)&D_80162978[battle_task_start(napalm_blob_task)];
            n->pos.vx = t->pos.vx;
            n->pos.vy = t->pos.vy;
            b = a - 300 + i * 600;
            n->pos.vz = t->pos.vz;
            n->vel.vx = (unsigned int)(rsin(b) * 75) >> 11;
            n->vel.vz = (unsigned int)(rcos(b) * 75) >> 11;
            n->vel.vy = -rand() % 50 - 50;
        }
    }
    if (t->frame == 10) {
        n = (NapalmTask *)&D_80162978[battle_task_start(napalm_fireball_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        n->vel.vx = (t->vel.vx - t->pos.vx) / 10;
        n->vel.vy = (t->vel.vy - t->pos.vy) / 10;
        n->vel.vz = (t->vel.vz - t->pos.vz) / 10;
        n->ry = ratan2(t->vel.vx - t->pos.vx, t->vel.vz - t->pos.vz);
    }
    if (t->frame == 40)
        battle_queue_target_hit(t->target);
    if (t->frame == 20) {
        n = (NapalmTask *)&D_80162978[battle_task_start(napalm_shockwave_task)];
        n->pos.vx = t->vel.vx;
        n->pos.vy = 0;
        n->pos.vz = t->vel.vz;
        n = (NapalmTask *)&D_80162978[battle_task_start(napalm_ring_task)];
        n->pos.vx = t->vel.vx;
        n->pos.vy = -300;
        n->pos.vz = t->vel.vz;
        for (i = 0; i < 20; i++) {
            n = (NapalmTask *)&D_80162978[battle_task_start(napalm_splash_task)];
            n->pos.vx = t->vel.vx;
            n->pos.vz = t->vel.vz;
            n->pos.vy = 0;
            napalm_tipped_vector(-250, 100, &n->vel);
            n->kind = rand() % 7;
        }
        VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x176, t->target, 0x40);
    }
    if (++t->frame == 55)
        t->state = -1;
}

void napalm_target(int target, int attacker)
{
    NapalmTask *t = (NapalmTask *)&D_80162978[battle_task_start(napalm_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &t->pos);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->vel);
    t->target = target;
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x82, attacker, 0x40);
}

void napalm_begin(int targets, int attacker)
{
    battle_task_start(napalm_flip_task);
    battle_queue_tim(napalm_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, napalm_target);
}
