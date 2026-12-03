/* MAGIC/TAN.BIN: 0x801B0000-0x801B06C8, then its sprites, textures and flipbook, and past the file its packet buffers.
 * A shot from the attacker's bone 8 to each target, 4 frames apart: for its first 3 frames it fires two orbs a frame
 * that fly 12 frames to the target, shrinking; sparkles burst at the target on frames 11 to 19 and the hit comes at
 * 12. Sound 0x66. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* A flipbook: +4 its frames. */
typedef struct {
    unsigned char pad0[4];
    int frames;
} TanFlipbook;

/* battle_draw_sprite_set's flipbook, the packet's colour and code, the frame. */
typedef struct {
    TanFlipbook *book;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} TanSprites;

/* A task's record. A target's: pos the attacker's bone, v a 12th of the way to the target, 40 frames. An orb: pos, v
 * its velocity, kind its size. A sparkle: pos. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v;
    short kind, pad16;
    short target;
} TanTask;

extern unsigned char D_800FA6D4; /* the attacker */
extern unsigned char tan_texture[];  /* the textures */
extern unsigned char tan_texture2[];
extern int tan_sparkle_frames;              /* the sparkle's frames */
extern TanSprites tan_sparkle;       /* a sparkle */
extern TanSprites tan_orb;       /* an orb */
extern short tan_orb_scales[6];         /* an orb's scale by its size */
extern unsigned char tan_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *tan_packet;            /* the next free packet */

int rand(void);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(TanSprites *set, unsigned int *ot, int shift, void *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void tan_flip_task(void)
{
    TanTask *t = (TanTask *)&D_80162978[D_8015169C];

    tan_packet = tan_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void tan_sparkle_task(void)
{
    TanTask *t = (TanTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x1C00, 0);
    tan_sparkle.frame = t->frame;
    tan_packet = battle_draw_sprite_set(&tan_sparkle, D_801517C0->ot, 12, tan_packet);
    if (D_80062D98)
        return;
    if (++t->frame == tan_sparkle_frames)
        t->state = -1;
}

void tan_orb_task(void)
{
    TanTask *t = (TanTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, tan_orb_scales[t->kind], 0);
    tan_packet = battle_draw_sprite_set(&tan_orb, D_801517C0->ot, 12, tan_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->v.vx;
    t->pos.vy += t->v.vy;
    t->pos.vz += t->v.vz;
    if (++t->frame == 12)
        t->state = -1;
}

void tan_target_task(void)
{
    TanTask *t = (TanTask *)&D_80162978[D_8015169C];
    TanTask *s;
    short i;

    if (D_80062D98)
        return;
    if (t->frame < 3) {
        for (i = 0; i < 2; i++) {
            s = (TanTask *)&D_80162978[battle_task_start(tan_orb_task)];
            s->pos.vx = t->pos.vx - i * (t->v.vx / 2);
            s->pos.vy = t->pos.vy - i * (t->v.vy / 2);
            s->pos.vz = t->pos.vz - i * (t->v.vz / 2);
            s->v.vx = t->v.vx;
            s->v.vy = t->v.vy;
            s->v.vz = t->v.vz;
            s->kind = i + t->frame * 2;
        }
    }
    if (t->frame == 12)
        battle_queue_target_hit(t->target);
    if (t->frame >= 11 && t->frame <= 19) {
        s = (TanTask *)&D_80162978[battle_task_start(tan_sparkle_task)];
        battle_bone_position(t->target, D_801518E4[D_800FA6D4].bone[0], &s->pos);
        s->pos.vx += rand() % 800 - 400;
        s->pos.vy += rand() % 800 - 400;
        s->pos.vz += rand() % 800 - 400;
    }
    if (++t->frame == 40)
        t->state = -1;
}

void tan_target(int target, int attacker)
{
    TanTask *t = (TanTask *)&D_80162978[battle_task_start(tan_target_task)];
    SVECTOR to;

    battle_bone_position(attacker, D_801518E4[attacker].bone[8], &t->pos);
    battle_bone_position(target, D_801518E4[target].bone[0], &to);
    t->v.vx = (to.vx - t->pos.vx) / 12;
    t->v.vy = (to.vy - t->pos.vy) / 12;
    t->v.vz = (to.vz - t->pos.vz) / 12;
    t->target = target;
}

void tan_start(int targets, int attacker)
{
    battle_task_start(tan_flip_task);
    battle_queue_tim(tan_texture, 0, 0, 0);
    battle_queue_tim(tan_texture2, 0, 0, 0);
    battle_each_target(targets, attacker, 4, tan_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x66, attacker, 0x40);
}
