/* MAGIC/TBREATH.BIN: 0x801B0000-0x801B1934, then its texture (reused as a packet buffer once it is sent), models,
 * flipbooks and draw records, and past the file its other packet buffer. The stage's far colour goes black; for 8
 * frames puffs and glowing pillars rise at random round the field; at 20 a breath of fire wells up in the middle
 * (sound 0x164): a swelling sphere of flames turning through 8 models, its glow, sparks thrown up, and a spinning
 * disc spreading over the ground throwing sparks, rings and sprites, while the camera shakes; a white flash at 32, the
 * colour eases back at 48, every target is hit at 60. Sound 0x173 at the start. Needs MASPSXFLAGS=--expand-div. */

#include "magic.h"

/* A flipbook: +4 its frames. */
typedef struct {
    unsigned char pad0[4];
    int frames;
} TBreathFlipbook;

/* battle_draw_sprite_set's flipbook, the packet's colour and code, the frame. */
typedef struct {
    TBreathFlipbook *book;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} TBreathSprites;

/* A task's record. A flame (a battle task): pos, v its turn, kind its flipbook. A pillar, a puff: pos (a puff's
 * kind its flipbook). A ring: pos, spin, kind its model. A spark: pos, kind its frame. The sphere, the disc: pos.
 * The main task: pos the attacker's bone 9, v the targets' middle. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v;
    short spin, kind;
} TBreathTask;

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the stage's far colour */
extern short D_801590D4; /* the battle task running (D_801621F0) */
extern BattleVec D_801031E8; /* the point the camera looks at */
extern unsigned char tbreath_texture[];  /* the texture */
extern unsigned char tbreath_disc_model[], tbreath_halo_model[], tbreath_shell_model[], D_801D6498[], D_801D673C[]; /* models */
extern int tbreath_sprite_frames;              /* the sprite's frames */
extern void *tbreath_packet_buffers[2];         /* the packet buffers: one past the file, one the texture's */
extern TBreathSprites tbreath_flame;   /* a flame */
extern TBreathFlipbook *tbreath_flame_books[2]; /* its flipbooks */
extern short tbreath_flash_level;            /* the flash's level */
extern BattleDraw tbreath_pillar_draw;       /* a pillar */
extern TBreathSprites tbreath_pillar_glow;   /* a pillar's glow */
extern TBreathSprites tbreath_puff;   /* a puff */
extern TBreathFlipbook *tbreath_puff_books[2]; /* its flipbooks */
extern short tbreath_puff_frames[28];        /* its frame at each of its 28 */
extern BattleDraw tbreath_sphere_draw;       /* the sphere */
extern void *tbreath_sphere_models[8];         /* its flames' models */
extern TBreathSprites tbreath_sphere_glow;   /* its glow */
extern short tbreath_flame_turns[12];        /* the flames' turns, by frame */
extern short tbreath_sphere_level;            /* the sphere's level */
extern TBreathSprites tbreath_sprite;   /* a sprite thrown off the disc */
extern BattleDraw tbreath_ring_draw;       /* a ring */
extern void *tbreath_ring_models[4];         /* its models */
extern TBreathSprites tbreath_spark;   /* a spark */
extern BattleDraw tbreath_disc_draw;       /* the disc */
extern SVECTOR tbreath_disc_rot;          /* its turn */
extern int tbreath_pillar_level;              /* a pillar's level */
extern VECTOR tbreath_pillar_scale;           /* a pillar's scale */
extern VECTOR tbreath_sphere_scale;           /* the sphere's */
extern VECTOR tbreath_ring_scale;           /* a ring's */
extern VECTOR tbreath_disc_scale;           /* the disc's */
extern void *tbreath_packet;            /* the next free packet */
extern short tbreath_targets;            /* the targets */

int rand(void);
int rsin(int a);
int rcos(int a);
void battle_ease_start(int to, int n);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
int battle_task60_start(void (*fn)(void));
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(TBreathSprites *set, unsigned int *ot, int shift, void *p);
void *battle_flash_view(unsigned char a, unsigned char b, unsigned char c);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);

void tbreath_begin(int targets, int attacker);

void tbreath_start(int targets, int attacker)
{
    tbreath_begin(targets, attacker);
}

/* The middle of the targets' hit bones; nothing here calls it. */
void tbreath_targets_middle(short mask, SVECTOR *out)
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
void tbreath_tipped_vector(short base, short range, SVECTOR *out)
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
void tbreath_set_gte(SVECTOR *pos, SVECTOR *rot, short scale, int dist)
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
void tbreath_flip_task(void)
{
    TBreathTask *t = (TBreathTask *)&D_80162978[D_8015169C];

    tbreath_packet = tbreath_packet_buffers[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A flame thrown up from the sphere (a battle task): a flipbook turned by v, until its book ends. */
void tbreath_flame_task(void)
{
    TBreathTask *s = (TBreathTask *)&D_801621F0[D_801590D4];
    MATRIX m, scale;
    SVECTOR unused; /* the game's frame has room for it */
    long flag;
    short i;

    for (i = 0; i < 3; i++)
        scale.m[0][i] = scale.m[1][i] = scale.m[2][i] = 0;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&s->pos, (VECTOR *)scale.t, &flag);
    scale.m[0][0] = scale.m[1][1] = scale.m[2][2] = 0x3000;
    RotMatrixYXZ(&s->v, &m);
    MulMatrix(&scale, &m);
    SetRotMatrix(&scale);
    SetTransMatrix(&scale);
    tbreath_flame.frame = s->frame;
    tbreath_flame.book = tbreath_flame_books[s->kind];
    D_80163C74 = battle_draw_sprite_set(&tbreath_flame, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++s->frame == tbreath_flame_books[s->kind]->frames)
        s->state = -1;
}

/* The white flash: up over 16 frames, down from 17, 32 frames. */
void tbreath_flash_task(void)
{
    TBreathTask *t = (TBreathTask *)&D_80162978[D_8015169C];

    D_80163C74 = VIEW(battle_flash_view, void *(*)(int, int, int))(0, 0, tbreath_flash_level);
    if (D_80062D98)
        return;
    if (t->frame < 16)
        tbreath_flash_level += 15;
    if (t->frame >= 17)
        tbreath_flash_level -= 15;
    if (++t->frame == 32)
        t->state = -1;
}

/* A pillar: two models turning and growing, dimming from frame 20, and a glow pulsing every other frame; 28
 * frames. */
void tbreath_pillar_task(void)
{
    TBreathTask *t = (TBreathTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    SVECTOR rot;

    tbreath_pillar_level = t->frame >= 20 ? 28 - t->frame : 8;
    rot.vx = rot.vz = 0;
    rot.vy = t->frame << 6;
    RotMatrixYXZ(&rot, &m);
    tbreath_pillar_scale.vx = tbreath_pillar_scale.vy = tbreath_pillar_scale.vz = t->frame * 600;
    ScaleMatrix(&m, &tbreath_pillar_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    tbreath_pillar_draw.shade = tbreath_pillar_level * 16;
    tbreath_pillar_draw.model = D_801D6498;
    tbreath_packet = battle_draw_part(&tbreath_pillar_draw, D_801517C0->ot, 12, tbreath_packet);
    tbreath_pillar_draw.model = D_801D673C;
    tbreath_packet = battle_draw_part(&tbreath_pillar_draw, D_801517C0->ot, 12, tbreath_packet);
    battle_place_scaled(&t->pos, (short)(t->frame % 2 * 1024 + 0x1000), 0);
    tbreath_packet = battle_draw_sprite_set(&tbreath_pillar_glow, D_801517C0->ot, 12, tbreath_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 28)
        t->state = -1;
}

/* A puff (a battle task): one of two flipbooks through a frame list, 28 frames. */
void tbreath_puff_task(void)
{
    TBreathTask *s = (TBreathTask *)&D_801621F0[D_801590D4];

    battle_place_scaled(&s->pos, 0x2000, 0);
    tbreath_puff.frame = tbreath_puff_frames[s->frame];
    tbreath_puff.book = tbreath_puff_books[s->kind];
    D_80163C74 = battle_draw_sprite_set(&tbreath_puff, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++s->frame == 28)
        s->state = -1;
}

/* The sphere: a shell and its flames swelling, dimming from frame 15, a glow; flames thrown up for 12 frames; the
 * camera shakes; 30 frames. */
void tbreath_sphere_task(void)
{
    TBreathTask *t = (TBreathTask *)&D_80162978[D_8015169C];
    TBreathTask *s;
    MATRIX m, w;
    SVECTOR rot;

    rot.vy = rot.vx = rot.vz = 0;
    RotMatrix(&rot, &m);
    tbreath_sphere_scale.vx = tbreath_sphere_scale.vy = tbreath_sphere_scale.vz = t->frame << 10;
    ScaleMatrix(&m, &tbreath_sphere_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    tbreath_sphere_draw.model = tbreath_shell_model;
    tbreath_sphere_draw.flags = 0xA8;
    tbreath_sphere_draw.shade = 0x1000 - tbreath_sphere_level * 128;
    tbreath_packet = battle_draw_part(&tbreath_sphere_draw, D_801517C0->ot, 12, tbreath_packet);
    tbreath_sphere_draw.model = tbreath_sphere_models[t->frame % 8];
    tbreath_sphere_draw.flags = 0x28;
    tbreath_sphere_draw.shade = tbreath_sphere_level * 8;
    tbreath_packet = battle_draw_part(&tbreath_sphere_draw, D_801517C0->ot, 12, tbreath_packet);
    battle_place_scaled(&t->pos, 0x2000, 0);
    tbreath_sphere_glow.r = tbreath_sphere_glow.g = tbreath_sphere_glow.b = tbreath_sphere_level * 8;
    tbreath_packet = battle_draw_sprite_set(&tbreath_sphere_glow, D_801517C0->ot, 12, tbreath_packet);
    if (D_80062D98)
        return;
    if (t->frame < 12) {
        s = (TBreathTask *)&D_801621F0[battle_task60_start(tbreath_flame_task)];
        s->pos.vx = t->pos.vx;
        s->pos.vy = t->pos.vy;
        s->pos.vz = t->pos.vz;
        s->v.vx = s->v.vy = 0;
        s->v.vz = tbreath_flame_turns[t->frame] * 340 + rand() % 200 - 100;
        s->kind = rand() % 2;
    }
    D_801031E8.y += 32 - t->frame % 2 * 64; /* the camera shakes */
    if (t->frame >= 15)
        tbreath_sphere_level--;
    if (++t->frame == 30)
        t->state = -1;
}

void tbreath_sprite_task(void)
{
    TBreathTask *t = (TBreathTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x3000, 0);
    tbreath_sprite.frame = t->frame;
    tbreath_packet = battle_draw_sprite_set(&tbreath_sprite, D_801517C0->ot, 12, tbreath_packet);
    if (D_80062D98)
        return;
    if (++t->frame == tbreath_sprite_frames)
        t->state = -1;
}

/* A ring rising, spinning and fading, 15 frames. */
void tbreath_ring_task(void)
{
    TBreathTask *t = (TBreathTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    SVECTOR rot;

    rot.vx = rot.vy = 0;
    rot.vz = t->spin;
    RotMatrix(&rot, &m);
    tbreath_ring_scale.vx = tbreath_ring_scale.vy = tbreath_ring_scale.vz = 0x1000;
    ScaleMatrix(&m, &tbreath_ring_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    tbreath_ring_draw.shade = 0x80 - t->frame * 8;
    tbreath_ring_draw.model = tbreath_ring_models[t->kind];
    tbreath_packet = battle_draw_part(&tbreath_ring_draw, D_801517C0->ot, 12, tbreath_packet);
    if (D_80062D98)
        return;
    t->pos.vy -= 400;
    t->spin += 0x100;
    if (++t->frame == 15)
        t->state = -1;
}

/* A spark rising and fading, 15 frames. */
void tbreath_spark_task(void)
{
    TBreathTask *t = (TBreathTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2000, 0);
    tbreath_spark.frame = t->kind;
    tbreath_spark.r = tbreath_spark.g = tbreath_spark.b = 0x80 - t->frame * 8;
    tbreath_packet = battle_draw_sprite_set(&tbreath_spark, D_801517C0->ot, 12, tbreath_packet);
    if (D_80062D98)
        return;
    t->pos.vy -= 300;
    if (++t->frame == 15)
        t->state = -1;
}

/* The disc turning and growing, and its halo flat on the ground, fading; each frame it moves a spark (started once,
 * placed twice) and throws three sprites, every other frame a ring, on a circle growing with it; 20 frames. */
void tbreath_disc_task(void)
{
    TBreathTask *t = (TBreathTask *)&D_80162978[D_8015169C];
    TBreathTask *n;
    MATRIX w, m;
    short i, a, r;

    tbreath_disc_rot.vx = 0;
    tbreath_disc_rot.vy = t->frame << 6;
    tbreath_disc_rot.vz = 0;
    RotMatrixYXZ(&tbreath_disc_rot, &m);
    tbreath_disc_scale.vx = tbreath_disc_scale.vy = tbreath_disc_scale.vz = t->frame * 2000;
    ScaleMatrix(&m, &tbreath_disc_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    tbreath_disc_draw.shade = 0x80 - t->frame * 6;
    tbreath_disc_draw.model = tbreath_disc_model;
    tbreath_packet = battle_draw_part(&tbreath_disc_draw, D_801517C0->ot, 12, tbreath_packet);
    RotMatrix(&tbreath_disc_rot, &m);
    tbreath_disc_scale.vx = tbreath_disc_scale.vy = tbreath_disc_scale.vz = t->frame * 800;
    ScaleMatrix(&m, &tbreath_disc_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = 0;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    tbreath_disc_draw.shade = 0x80 - t->frame * 6;
    tbreath_disc_draw.model = tbreath_halo_model;
    tbreath_packet = battle_draw_part(&tbreath_disc_draw, D_801517C0->ot, 12, tbreath_packet);
    if (D_80062D98)
        return;
    r = t->frame * 240;
    n = (TBreathTask *)&D_80162978[battle_task_start(tbreath_spark_task)];
    for (i = 0; i < 2; i++) {
        a = rand() % 4096;
        n->pos.vx = rcos(a) * r >> 12;
        n->pos.vz = rsin(a) * r >> 12;
        n->pos.vy = 0;
        n->kind = rand() % 7;
    }
    if (!(t->frame % 2)) {
        n = (TBreathTask *)&D_80162978[battle_task_start(tbreath_ring_task)];
        a = rand() % 4096;
        n->pos.vx = rcos(a) * r >> 12;
        n->pos.vz = rsin(a) * r >> 12;
        n->pos.vy = 0;
        n->kind = rand() % 4;
        n->spin = rand() % 4096;
    }
    for (i = 0; i < 3; i++) {
        n = (TBreathTask *)&D_80162978[battle_task_start(tbreath_sprite_task)];
        a = rand() % 4096;
        n->pos.vx = rcos(a) * r >> 12;
        n->pos.vz = rsin(a) * r >> 12;
        n->pos.vy = 0;
    }
    if (++t->frame == 20)
        t->state = -1;
}

/* Puffs and pillars at random for 8 frames; the sphere and the disc at 20 (sound 0x164); the flash at 32; the
 * colour eases back at 48; the hits at 60; 70 frames. */
void tbreath_main_task(void)
{
    TBreathTask *t = (TBreathTask *)&D_80162978[D_8015169C];
    TBreathTask *s, *n;
    MATRIX unused_m; /* the game's frame has room for these */
    VECTOR unused_v;
    short i;

    if (D_80062D98)
        return;
    if (t->frame >= 0 && t->frame < 8) {
        s = (TBreathTask *)&D_801621F0[battle_task60_start(tbreath_puff_task)];
        s->pos.vx = rand() % 6000 - 3000;
        s->pos.vy = 0;
        s->pos.vz = rand() % 6000 - 3000;
        s->kind = rand() % 2;
        n = (TBreathTask *)&D_80162978[battle_task_start(tbreath_pillar_task)];
        n->pos.vx = s->pos.vx;
        n->pos.vy = 0;
        n->pos.vz = s->pos.vz;
    }
    if (t->frame == 20) {
        s = (TBreathTask *)&D_80162978[battle_task_start(tbreath_sphere_task)];
        s->pos.vx = 0;
        s->pos.vy = -1200;
        s->pos.vz = 0;
        s = (TBreathTask *)&D_80162978[battle_task_start(tbreath_disc_task)];
        s->pos.vx = 0;
        s->pos.vy = -1200;
        s->pos.vz = 0;
        VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x164, -1, 0x40);
    }
    if (t->frame == 32)
        battle_task_start(tbreath_flash_task);
    if (t->frame == 48)
        battle_ease_start(0, 16);
    if (t->frame == 60) {
        for (i = 0; i < 10; i++) {
            if (tbreath_targets >> i & 1)
                battle_queue_target_hit(i);
        }
    }
    if (++t->frame == 70)
        t->state = -1;
}

void tbreath_begin(int targets, int attacker)
{
    TBreathTask *t;

    battle_task_start(tbreath_flip_task);
    battle_queue_tim(tbreath_texture, 0, 0, 0);
    tbreath_targets = targets;
    t = (TBreathTask *)&D_80162978[battle_task_start(tbreath_main_task)];
    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &t->pos);
    battle_targets_middle(targets, &t->v);
    D_800F5B70 = D_800F5B71 = D_800F5B72 = 0;
    battle_ease_start(0x1000, 16);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x173, -1, 0x40);
}
