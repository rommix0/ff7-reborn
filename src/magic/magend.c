/* MAGIC/MAGEND.BIN: 0x801B0000-0x801B04B4, then its texture, sprite set and the two packet buffers. Its texture is
 * queued; for each target (4 frames apart) a drop a frame for 56 frames is thrown up from near the attacker's bone 0
 * at a random angle, falling until it reaches the ground; at frame 56 the hit lands and every drop ends. No sound.
 * GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet. */
typedef struct {
    unsigned char *data;
    unsigned int rgbc;
    unsigned short frame, clut;
} BattleSpriteSet;

/* Every task of the file sees its slot this way: a drop's place and speed, a target task's target and attacker. */
typedef struct {
    short state, frame;
    SVECTOR pos, vel;
    short pad14[4];
    short target, attacker;
} MagendTask;

int rand(void);
SVECTOR *RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, void *p);
void battle_queue_tim(void *tim, short page, short x, short y);

extern unsigned char magend_tim[];  /* the texture (a TIM) */
extern short magend_hit;            /* set at the hit: every drop ends */
extern BattleSpriteSet magend_drop_sprites;  /* a drop */
extern SVECTOR magend_drop_speed;          /* a drop's speed before its turn */
extern unsigned char magend_packets[2][0x8000]; /* the packets of this frame and the last */
extern void *magend_packet;            /* the next free packet */

void magend_begin(int targets, int attacker);

void magend_start(int targets, int attacker)
{
    magend_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void magend_flip_task(void)
{
    MagendTask *t = (MagendTask *)&D_80162978[D_8015169C];

    magend_packet = magend_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A drop: falls faster each frame; ends on the ground or at the hit. */
void magend_drop_task(void)
{
    MagendTask *t = (MagendTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x200, 0);
    magend_packet = battle_draw_sprite_set(&magend_drop_sprites, D_801517C0->ot, 12, magend_packet);
    if (D_80062D98)
        return;
    t->vel.vy += 3;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    if (t->pos.vy > 0 || magend_hit == 1)
        t->state = -1;
    t->frame++;
}

/* A target's task: a drop a frame from the attacker for 56 frames, then the hit. */
void magend_target_task(void)
{
    MagendTask *t = (MagendTask *)&D_80162978[D_8015169C];
    MagendTask *d;
    SVECTOR rot;
    MATRIX m;
    long flag;

    if (D_80062D98)
        return;
    if (t->frame < 56) {
        d = (MagendTask *)&D_80162978[battle_task_start(magend_drop_task)];
        battle_bone_position(t->attacker, D_801518E4[t->attacker].bone[0], &d->pos);
        d->pos.vx += rand() % 200 - 100;
        d->pos.vy += rand() % 200 - 100;
        d->pos.vz += rand() % 200 - 100;
        rot.vx = rand() % 500 + 350;
        rot.vy = rand() % 500 - 250;
        rot.vz = 0;
        RotMatrixYXZ(&rot, &m);
        m.t[0] = m.t[1] = m.t[2] = 0;
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        RotTransSV(&magend_drop_speed, &d->vel, &flag);
    }
    if (++t->frame == 56) {
        battle_queue_target_hit(t->target);
        magend_hit = 1;
        t->state = -1;
    }
}

void magend_target(int target, int attacker)
{
    MagendTask *t = (MagendTask *)&D_80162978[battle_task_start(magend_target_task)];

    t->target = target;
    t->attacker = attacker;
}

void magend_begin(int targets, int attacker)
{
    battle_task_start(magend_flip_task);
    battle_queue_tim(magend_tim, 0, 0, 0);
    battle_each_target(targets, attacker, 4, magend_target);
}
