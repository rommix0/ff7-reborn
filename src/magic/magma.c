/* MAGIC/MAGMA.BIN: 0x801B0000-0x801B08A0, then its texture, sprite, the packet buffers and the drops. CHIKASUI's spray
 * with its drops shrinking as the spray goes on: drops well up at the attacker for 60 frames, fewer each frame, each
 * thrown up and out and falling back, then fading over 16 frames from the top of its arc; on each target the screen
 * flashes up over 16 frames (and down from 65) and the camera shakes for 80 frames, the hit at 60. Sound 0x165.
 * GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* A drop: from its frame 1 (the top of its arc) it fades over 16 frames. */
typedef struct {
    short active, frame, scale, pad6;
    SVECTOR pos;
    short vx, vy, vz, pad16;
} MagmaDrop;

/* A target's task. */
typedef struct {
    short state, frame;
    short pad4[4];
    SVECTOR pos; /* its hit bone; nothing reads it */
    short pad14[2];
    short target;
} MagmaTarget;

typedef struct {
    short state, frame;
} MagmaFlip;

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
int rsin(int a);
int rcos(int a);
void *battle_flash_view(int r, int g, int b); /* battle_scene.c says unsigned char: this file passes a short unmasked */

extern unsigned char magma_texture[];         /* the texture */
extern BattleSpriteSet magma_drop_sprite;         /* the drop's sprite */
extern short magma_flash;                   /* the flash's level */
extern SVECTOR magma_source;                 /* the attacker's bone the drops well up from */
extern unsigned char magma_packets[2][0xC000]; /* the packets of this frame and the last */
extern POLY_FT4 *magma_packet;               /* the next free packet */
extern MagmaDrop magma_drops[300];
extern void *D_80163C74;                   /* BATTLE.X's next free packet */
extern BattleVec D_801031E8; /* BATTLE.X's: the camera's target */

void magma_begin(int targets, int attacker);

void magma_start(int targets, int attacker)
{
    magma_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void magma_flip_task(void)
{
    MagmaFlip *t = (MagmaFlip *)&D_80162978[D_8015169C];

    magma_packet = (POLY_FT4 *)magma_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

MagmaDrop *magma_new_drop(void)
{
    short i;

    for (i = 0; i < 300; i++) {
        if (!magma_drops[i].active) {
            magma_drops[i].active = 1;
            magma_drops[i].frame = 0;
            return &magma_drops[i];
        }
    }
    return 0;
}

void magma_drops_task(void)
{
    MagmaFlip *t = (MagmaFlip *)&D_80162978[D_8015169C];
    MagmaDrop *d;
    short i, live;
    short a, r;

    for (i = 0; i < 300; i++) {
        if (magma_drops[i].active == 1) {
            magma_drop_sprite.r = magma_drop_sprite.g = magma_drop_sprite.b = 0x80 - magma_drops[i].frame * 8;
            battle_place_scaled(&magma_drops[i].pos, magma_drops[i].scale, 0);
            magma_packet = battle_draw_sprite_set(&magma_drop_sprite, D_801517C0->ot, 12, magma_packet);
        }
    }
#ifdef NATIVE
    if (D_80062D98)
        return;
#else
    {
        /* The game reads it as volatile here; a modern compiler won't take the redeclaration. */
        extern volatile unsigned char D_80062D98;

        if (D_80062D98)
            return;
    }
#endif
    if (t->frame < 60) {
        for (i = 0; i < (60 - t->frame) / 5 + 1; i++) {
            d = magma_new_drop();
            if (!d)
                continue;
            a = rand() % 4096;
            r = rand() % 200;
            d->pos.vx = magma_source.vx + (rcos(a) * r >> 12);
            d->pos.vz = magma_source.vz + (rsin(a) * r >> 12);
            d->pos.vy = magma_source.vy;
            a = rand() % 4096;
            r = rand() % 100;
            d->vx = rcos(a) * r >> 12;
            d->vz = rsin(a) * r >> 12;
            d->vy = (rsin(t->frame << 10) * 20 >> 12) - 350 + t->frame * 2;
            d->scale = (rand() % 4 << 9) + (0xC00 - t->frame * 30);
        }
    }
    for (i = 0, live = 0, d = magma_drops; i < 300; d++, i++) {
        if (d->active == 1) {
            d->pos.vx += d->vx;
            d->pos.vy += d->vy;
            d->pos.vz += d->vz;
            r = d->vy;
            d->vy += 20;
            if (!d->frame) {
                if (r < 0 && d->vy >= 0)
                    d->frame = 1;
            } else if (++d->frame == 16)
                d->active = 0;
            live++;
        }
    }
    if (++t->frame > 60 && !live)
        t->state = -1;
}

/* A target's task: the spray at once, the flash up over 16 frames and down from 65, the camera shaking, the hit at
 * 60; 80 frames. */
void magma_target_task(void)
{
    MagmaTarget *t = (MagmaTarget *)&D_80162978[D_8015169C];

    D_80163C74 = battle_flash_view(magma_flash, 0, 0);
    if (D_80062D98)
        return;
    if (!t->frame)
        battle_task_start(magma_drops_task);
    if (t->frame < 16)
        magma_flash += 4;
    if (t->frame > 64)
        magma_flash -= 4;
    if (t->frame == 60)
        battle_queue_target_hit(t->target);
    D_801031E8.y += 32 - (short)(t->frame % 2) * 64;
    if (++t->frame == 80)
        t->state = -1;
}

void magma_target(int target, int attacker)
{
    MagmaTarget *t = (MagmaTarget *)&D_80162978[battle_task_start(magma_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &magma_source);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
    t->target = target;
}

void magma_begin(int targets, int attacker)
{
    short i;

    battle_task_start(magma_flip_task);
    battle_queue_tim(magma_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, magma_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x165, attacker, 0x40);
    for (i = 0; i < 300; i++)
        magma_drops[i].active = 0;
}
