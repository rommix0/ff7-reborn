/* MAGIC/REIKI.BIN: 0x801B0000-0x801B0E34, then its texture, models, flipbooks and draw records, and past the file its
 * packet buffers. A glowing column rises at (0, -1200, 0) shaking the camera, ringed by a growing disc and a halo with
 * sprites and rings thrown out from it; a flash at frame 12, the targets are hit at 0x23. Sound 0x164. */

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
    SVECTOR mid; /* the targets' middle */
    short spin; /* a turn about z */
    short kind; /* a flipbook frame or model */
} ReikiTask;

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void *battle_flash_view(unsigned char a, unsigned char b, unsigned char c);
void battle_ease_start(int to, int n);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
int rsin(int a);
int rcos(int a);
void RotMatrix(SVECTOR *r, MATRIX *m);

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the far colour */
extern BattleVec D_801031E8; /* the camera's target */

extern unsigned char reiki_texture[]; /* the texture */
extern unsigned char reiki_column_model[]; /* the column */
extern int reiki_sprite_frames; /* the sprites' frames */
extern short reiki_flash_level; /* the flash's level */
extern BattleDraw reiki_column_draw; /* the column */
extern void *reiki_glow_models[10]; /* its glow's models */
extern BattleSpriteSet reiki_column_glow; /* the column's glow */
extern short reiki_column_fade; /* the column's fade */
extern BattleSpriteSet reiki_sprite; /* a sprite */
extern BattleDraw reiki_ring_draw; /* a ring */
extern void *reiki_ring_models[4]; /* its models */
extern BattleSpriteSet reiki_spark; /* a spark */
extern BattleDraw reiki_disc_draw; /* the disc */
extern BattleSpriteSet reiki_halo; /* the halo */
extern VECTOR reiki_column_scale; /* the column's scale */
extern VECTOR reiki_ring_scale; /* a ring's scale */
extern VECTOR reiki_disc_scale; /* the disc's and halo's scale */
extern unsigned char reiki_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *reiki_packet; /* the next free packet */
extern short reiki_targets; /* the targets */

void reiki_begin(int targets, int attacker);

void reiki_start(int targets, int attacker)
{
    reiki_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void reiki_flip_task(void)
{
    ReikiTask *t = (ReikiTask *)&D_80162978[D_8015169C];

    reiki_packet = reiki_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* The flash: up over 16 frames, down from 17, 32 frames. */
void reiki_flash_task(void)
{
    ReikiTask *t = (ReikiTask *)&D_80162978[D_8015169C];

    D_80163C74 = VIEW(battle_flash_view, void *(*)(int, int, int))(0, 0, reiki_flash_level);
    if (D_80062D98)
        return;
    if (t->frame < 16)
        reiki_flash_level += 15;
    if (t->frame > 16)
        reiki_flash_level -= 15;
    if (++t->frame == 32)
        t->state = -1;
}

/* The column: growing, its glow cycling through 10 models, fading from frame 15; shakes the camera; 30 frames. */
void reiki_column_task(void)
{
    ReikiTask *t = (ReikiTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    SVECTOR rot;

    rot.vy = rot.vx = rot.vz = 0;
    RotMatrix(&rot, &m);
    reiki_column_scale.vx = reiki_column_scale.vy = reiki_column_scale.vz = t->frame << 10;
    ScaleMatrix(&m, &reiki_column_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    reiki_column_draw.model = reiki_column_model;
    reiki_column_draw.flags = 0xA8;
    reiki_column_draw.shade = 0x1000 - reiki_column_fade * 128;
    reiki_packet = battle_draw_part(&reiki_column_draw, D_801517C0->ot, 12, reiki_packet);
    reiki_column_draw.model = reiki_glow_models[t->frame % 10];
    reiki_column_draw.flags = 0x28;
    reiki_column_draw.shade = reiki_column_fade * 8;
    reiki_packet = battle_draw_part(&reiki_column_draw, D_801517C0->ot, 12, reiki_packet);
    battle_place_scaled(&t->pos, 0x2000, 0);
    reiki_column_glow.r = reiki_column_glow.g = reiki_column_glow.b = reiki_column_fade * 8;
    reiki_packet = battle_draw_sprite_set(&reiki_column_glow, D_801517C0->ot, 12, reiki_packet);
    if (D_80062D98)
        return;
    D_801031E8.y += 0x20 - (short)(t->frame % 2) * 64;
    if (t->frame >= 15)
        reiki_column_fade--;
    if (++t->frame == 30)
        t->state = -1;
}

/* A sprite at pos, its flipbook. */
void reiki_sprite_task(void)
{
    ReikiTask *t = (ReikiTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2000, 0);
    reiki_sprite.frame = t->frame;
    reiki_packet = battle_draw_sprite_set(&reiki_sprite, D_801517C0->ot, 12, reiki_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= reiki_sprite_frames)
        t->state = -1;
}

/* A ring rising and turning, fading, 15 frames. */
void reiki_ring_task(void)
{
    ReikiTask *t = (ReikiTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    SVECTOR rot;

    rot.vx = rot.vy = 0;
    rot.vz = t->spin;
    RotMatrix(&rot, &m);
    reiki_ring_scale.vx = reiki_ring_scale.vy = reiki_ring_scale.vz = 0x1000;
    ScaleMatrix(&m, &reiki_ring_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    reiki_ring_draw.shade = 0x80 - t->frame * 8;
    reiki_ring_draw.model = reiki_ring_models[t->kind];
    reiki_packet = battle_draw_part(&reiki_ring_draw, D_801517C0->ot, 12, reiki_packet);
    if (D_80062D98)
        return;
    t->pos.vy -= 100;
    t->spin += 0x100;
    if (++t->frame == 15)
        t->state = -1;
}

/* A spark rising and fading, 15 frames. */
void reiki_spark_task(void)
{
    ReikiTask *t = (ReikiTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2000, 0);
    reiki_spark.frame = t->kind;
    reiki_spark.r = reiki_spark.g = reiki_spark.b = 0x80 - t->frame * 8;
    reiki_packet = battle_draw_sprite_set(&reiki_spark, D_801517C0->ot, 12, reiki_packet);
    if (D_80062D98)
        return;
    t->pos.vy -= 300;
    if (++t->frame == 15)
        t->state = -1;
}

/* The disc turning and growing, and the halo flat on the ground, fading; each frame throws out a spark, a ring and
 * four sprites on a circle growing with it; 20 frames. */
void reiki_disc_task(void)
{
    ReikiTask *t = (ReikiTask *)&D_80162978[D_8015169C];
    ReikiTask *n;
    SVECTOR rot;
    MATRIX w, m;
    short i, a, r;

    rot.vx = 0;
    rot.vy = t->frame << 6;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &m);
    reiki_disc_scale.vx = reiki_disc_scale.vy = reiki_disc_scale.vz = t->frame * 2000;
    ScaleMatrix(&m, &reiki_disc_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    reiki_disc_draw.shade = 0x80 - t->frame * 6;
    reiki_packet = battle_draw_part(&reiki_disc_draw, D_801517C0->ot, 12, reiki_packet);
    rot.vy = 0;
    rot.vz = 0;
    rot.vx = 0x400;
    RotMatrix(&rot, &m);
    reiki_disc_scale.vx = reiki_disc_scale.vy = reiki_disc_scale.vz = t->frame * 800;
    ScaleMatrix(&m, &reiki_disc_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = 0;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    reiki_halo.r = reiki_halo.g = reiki_halo.b = 0x80 - t->frame * 6;
    D_80163C74 = battle_draw_sprite_set(&reiki_halo, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    r = t->frame * 240;
    /* the game starts the spark once and places it twice */
    n = (ReikiTask *)&D_80162978[battle_task_start(reiki_spark_task)];
    for (i = 0; i < 2; i++) {
        a = rand() % 4096;
        n->pos.vx = rcos(a) * r >> 12;
        n->pos.vz = rsin(a) * r >> 12;
        n->pos.vy = 0;
        n->kind = rand() % 16;
    }
    n = (ReikiTask *)&D_80162978[battle_task_start(reiki_ring_task)];
    a = rand() % 4096;
    n->pos.vx = rcos(a) * r >> 12;
    n->pos.vz = rsin(a) * r >> 12;
    n->pos.vy = 0;
    n->kind = rand() % 4;
    n->spin = rand() % 4096;
    for (i = 0; i < 4; i++) {
        n = (ReikiTask *)&D_80162978[battle_task_start(reiki_sprite_task)];
        a = rand() % 4096;
        n->pos.vx = rcos(a) * r >> 12;
        n->pos.vz = rsin(a) * r >> 12;
        n->pos.vy = 0;
    }
    if (++t->frame == 20)
        t->state = -1;
}

/* The effect's run, 50 frames. */
void reiki_main_task(void)
{
    ReikiTask *t = (ReikiTask *)&D_80162978[D_8015169C];
    ReikiTask *n;
    MATRIX m; /* unused: the frame the game keeps for them */
    SVECTOR v, r;
    short i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        n = (ReikiTask *)&D_80162978[battle_task_start(reiki_column_task)];
        n->pos.vx = 0;
        n->pos.vy = -1200;
        n->pos.vz = 0;
        n = (ReikiTask *)&D_80162978[battle_task_start(reiki_disc_task)];
        n->pos.vx = 0;
        n->pos.vy = -1200;
        n->pos.vz = 0;
        D_800F5B70 = D_800F5B71 = D_800F5B72 = 0;
        battle_ease_start(0x1000, 0x10);
    }
    if (t->frame == 12)
        battle_task_start(reiki_flash_task);
    if (t->frame == 28)
        battle_ease_start(0, 0x10);
    if (t->frame == 0x23) {
        for (i = 0; i < 10; i++) {
            if (reiki_targets >> i & 1)
                battle_queue_target_hit(i);
        }
    }
    if (++t->frame == 50)
        t->state = -1;
}

void reiki_begin(int targets, int attacker)
{
    ReikiTask *t;

    battle_task_start(reiki_flip_task);
    battle_queue_tim(reiki_texture, 0, 0, 0);
    reiki_targets = targets;
    t = (ReikiTask *)&D_80162978[battle_task_start(reiki_main_task)];
    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &t->pos);
    battle_targets_middle(targets, &t->mid);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x164, attacker, 0);
}
