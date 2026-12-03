/* MAGIC/SEED.BIN: 0x801B0000-0x801B097C, then its two seed models, three textures, the spark flipbook, the draw records
 * and the two packet buffers. On each target (4 frames apart) for 15 frames two seeds a frame fly from the attacker's
 * bone 8 toward the target's hit bone; on frame 8 of its flight each bursts away and falls, bouncing on the ground,
 * spinning. The target is hit on 15, sparks burst round it from 9 to 27. Effect 0x64 plays at the attacker.
 * GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    void *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* A flipbook's head, as battle_draw_sprite_set reads it. */
typedef struct {
    unsigned char pad0[4];
    int frames;
} BattleFlipbook;

/* Every task here: a target's (pos the attacker's bone 8, to the target's hit bone), a seed (moving by vel, turned by
 * spin_x and spin_y, kind its model), a spark (drawn dist nearer the camera). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel; /* a target's: to */
    short kind;
    short dist;
    short spin_y;
    short spin_x;
    short target;
} SeedTask;

SVECTOR *RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
int rand(void);
int rsin(int a);
int rcos(int a);
int ratan2(int y, int x);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);

extern unsigned char D_800FA6D4; /* the actor acting */

extern unsigned char seed_tim0[], seed_tim1[], seed_tim2[]; /* the textures */
extern BattleFlipbook seed_spark_book;      /* the sparks */
extern BattleSpriteSet seed_sparks;     /* the sparks */
extern VECTOR seed_scale;              /* the seed's scale */
extern BattleDraw seed_draw1, seed_draw0; /* the seeds: kind 1, kind 0 */
extern unsigned char seed_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *seed_packet;               /* the next free packet */

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void seed_flip_task(void)
{
    SeedTask *t = (SeedTask *)&D_80162978[D_8015169C];

    seed_packet = seed_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A spark at pos through its flipbook. */
void seed_spark_task(void)
{
    SeedTask *t = (SeedTask *)&D_80162978[D_8015169C];
    int frames;

    battle_place_scaled(&t->pos, 0x1000, t->dist);
    seed_sparks.frame = t->frame;
    seed_packet = battle_draw_sprite_set(&seed_sparks, D_801517C0->ot, 12, seed_packet);
    if (D_80062D98)
        return;
    frames = seed_spark_book.frames;
    if (++t->frame >= frames)
        t->state = -1;
}

/* A seed: flies by vel, on frame 8 bursts off in a random direction, then falls and bounces, 30 frames. */
void seed_seed_task(void)
{
    SeedTask *t = (SeedTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    SVECTOR rot;
    int a;
    short speed;

    rot.vx = t->spin_x;
    rot.vy = t->spin_y;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &m);
    ScaleMatrix(&m, &seed_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    seed_draw1.clut = 0;
    seed_draw1.shade = 0x80;
    if (t->kind)
        seed_packet = battle_draw_part(&seed_draw1, D_801517C0->ot, 12, seed_packet);
    else
        seed_packet = battle_draw_part(&seed_draw0, D_801517C0->ot, 12, seed_packet);
    if (D_80062D98)
        return;
    if (t->frame == 8) {
        a = rand() & 0xFFF;
        speed = rand() % 6;
        t->vel.vx = rcos(a) * speed >> 8;
        t->vel.vz = rsin(a) * speed >> 8;
        t->vel.vy = -0x100;
        t->spin_x = rand() & 0xFFF;
        t->spin_y = rand() & 0xFFF;
    }
    if (t->frame >= 9) {
        t->spin_x += 0x80;
        t->vel.vy += 0x34;
    }
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    if (t->pos.vy > 0) {
        t->pos.vy = 0;
        t->vel.vy = -(t->vel.vy >> 1);
    }
    if (++t->frame == 30)
        t->state = -1;
}

/* A target's clock, 40 frames: the seeds, the hit on 15, the sparks. */
void seed_target_task(void)
{
    SeedTask *t = (SeedTask *)&D_80162978[D_8015169C];
    SeedTask *p;
    SVECTOR rot, off, step;
    MATRIX m;
    long flag;
    short i;

    if (D_80062D98)
        return;
    if (t->frame < 15) {
        rot.vy = ratan2(t->vel.vx - t->pos.vx, t->vel.vz - t->pos.vz);
        rot.vz = 0;
        rot.vx = 0;
        RotMatrixYXZ(&rot, &m);
        m.t[0] = m.t[1] = m.t[2] = 0;
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        step.vx = (t->vel.vx - t->pos.vx) / 8;
        step.vy = (t->vel.vy - t->pos.vy) / 8;
        step.vz = (t->vel.vz - t->pos.vz) / 8;
        for (i = 0; i < 2; i++) {
            p = (SeedTask *)&D_80162978[battle_task_start(seed_seed_task)];
            off.vx = rand() % 300 - 150;
            off.vy = rand() % 300 - 150;
            off.vz = rand() % 100 - 50;
            RotTransSV(&off, &off, &flag);
            p->pos.vx = t->pos.vx + off.vx;
            p->pos.vy = t->pos.vy + off.vy;
            p->pos.vz = t->pos.vz + off.vz;
            p->vel.vx = step.vx;
            p->vel.vy = step.vy;
            p->vel.vz = step.vz;
            p->spin_y = rot.vy;
            p->spin_x = -0x400;
            p->kind = rand() % 2;
        }
    }
    if (t->frame == 15)
        battle_queue_target_hit(t->target);
    if (t->frame >= 9 && t->frame < 28) {
        p = (SeedTask *)&D_80162978[battle_task_start(seed_spark_task)];
        battle_bone_position(t->target, D_801518E4[D_800FA6D4].bone[0], &p->pos);
        p->pos.vx += rand() % 800 - 400;
        p->pos.vy += rand() % 800 - 400;
        p->pos.vz += rand() % 800 - 400;
        p->kind = 0x3000;
        p->dist = -D_801518E4[D_800FA6D4].size;
    }
    if (++t->frame == 40)
        t->state = -1;
}

/* A target: its clock from the attacker's bone 8, aimed at the target's hit bone. */
void seed_target(int target, int attacker)
{
    SeedTask *t = (SeedTask *)&D_80162978[battle_task_start(seed_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[8], &t->pos);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->vel);
    t->target = target;
}

void seed_start(int targets, int attacker)
{
    battle_task_start(seed_flip_task);
    battle_queue_tim(seed_tim0, 0, 0, 0);
    battle_queue_tim(seed_tim1, 0, 0, 0);
    battle_queue_tim(seed_tim2, 0, 0, 0);
    battle_each_target(targets, attacker, 4, seed_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x64, attacker, 0x40);
}
