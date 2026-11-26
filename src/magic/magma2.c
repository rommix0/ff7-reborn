/* MAGIC/MAGMA2.BIN: 0x801B0000-0x801B080C, then its texture, sprite, the packet buffers and the drops. MAGMA once for
 * all the targets: drops well up at the attacker's bone 8 for 60 frames, fewer each frame, bigger than MAGMA's, each
 * thrown up and out and falling back, then fading over 16 frames from the top of its arc; the screen flashes up over
 * 16 frames (and down from 65) and the camera shakes harder for 80 frames, every target hit at 60. Sound 0x165.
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
} Magma2Drop;

/* The run's task. */
typedef struct {
    short state, frame;
} Magma2Flip;

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
int rsin(int a);
int rcos(int a);
void *battle_flash_view(int r, int g, int b); /* battle_scene.c says unsigned char: this file passes a short unmasked */

extern unsigned char magma2_texture[];         /* the texture */
extern BattleSpriteSet magma2_drop_sprite;         /* the drop's sprite */
extern short magma2_flash;                   /* the flash's level */
extern short magma2_targets;                   /* the targets */
extern SVECTOR magma2_source;                 /* the attacker's bone the drops well up from */
extern unsigned char magma2_packets[2][0xC000]; /* the packets of this frame and the last */
extern POLY_FT4 *magma2_packet;               /* the next free packet */
extern Magma2Drop magma2_drops[300];
extern void *D_80163C74;                   /* BATTLE.X's next free packet */
extern BattleVec D_801031E8; /* BATTLE.X's: the camera's target */

void magma2_begin(int targets, int attacker);

void magma2_start(int targets, int attacker)
{
    magma2_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void magma2_flip_task(void)
{
    Magma2Flip *t = (Magma2Flip *)&D_80162978[D_8015169C];

    magma2_packet = (POLY_FT4 *)magma2_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

Magma2Drop *magma2_new_drop(void)
{
    short i;

    for (i = 0; i < 300; i++) {
        if (!magma2_drops[i].active) {
            magma2_drops[i].active = 1;
            magma2_drops[i].frame = 0;
            return &magma2_drops[i];
        }
    }
    return 0;
}

void magma2_drops_task(void)
{
    Magma2Flip *t = (Magma2Flip *)&D_80162978[D_8015169C];
    Magma2Drop *d;
    short i, live;
    short a, r, was;

    for (i = 0; i < 300; i++) {
        if (magma2_drops[i].active == 1) {
            magma2_drop_sprite.r = magma2_drop_sprite.g = magma2_drop_sprite.b = 0x80 - magma2_drops[i].frame * 8;
            battle_place_scaled(&magma2_drops[i].pos, magma2_drops[i].scale, 0);
            magma2_packet = battle_draw_sprite_set(&magma2_drop_sprite, D_801517C0->ot, 12, magma2_packet);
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
            d = magma2_new_drop();
            if (!d)
                continue;
            /* The game places the drop by the last drop's turn and speed (none yet for the first). */
            d->pos.vx = magma2_source.vx + (rcos(a) * r >> 12);
            d->pos.vz = magma2_source.vz + (rsin(a) * r >> 12);
            d->pos.vy = magma2_source.vy;
            a = rand() % 4096;
            r = rand() % 200;
            d->vx = rcos(a) * r >> 12;
            d->vz = rsin(a) * r >> 12;
            d->vy = (rsin(t->frame << 10) * 20 >> 12) - 350 + t->frame * 2;
            d->scale = (rand() % 4 << 9) + (0x1800 - t->frame * 30);
        }
    }
    for (i = 0, live = 0, d = magma2_drops; i < 300; d++, i++) {
        if (d->active == 1) {
            d->pos.vx += d->vx;
            d->pos.vy += d->vy;
            d->pos.vz += d->vz;
            was = d->vy;
            d->vy += 20;
            if (!d->frame) {
                if (was < 0 && d->vy >= 0)
                    d->frame = 1;
            } else if (++d->frame == 16)
                d->active = 0;
            live++;
        }
    }
    if (++t->frame > 60 && !live)
        t->state = -1;
}

/* The run: the spray at once, the flash up over 16 frames and down from 65, the camera shaking, every target hit at
 * 60; 80 frames. */
void magma2_run_task(void)
{
    Magma2Flip *t = (Magma2Flip *)&D_80162978[D_8015169C];
    short i;

    D_80163C74 = battle_flash_view(magma2_flash, 0, 0);
    if (D_80062D98)
        return;
    if (!t->frame)
        battle_task_start(magma2_drops_task);
    if (t->frame < 16)
        magma2_flash += 8;
    if (t->frame > 64)
        magma2_flash -= 8;
    if (t->frame == 60) {
        for (i = 0; i < 10; i++)
            if (magma2_targets >> i & 1)
                battle_queue_target_hit(i);
    }
    D_801031E8.y += 64 - (short)(t->frame % 2) * 128;
    if (++t->frame == 80)
        t->state = -1;
}

void magma2_begin(int targets, int attacker)
{
    short i;

    magma2_targets = targets;
    battle_task_start(magma2_flip_task);
    battle_queue_tim(magma2_texture, 0, 0, 0);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x165, attacker, 0x40);
    for (i = 0; i < 300; i++)
        magma2_drops[i].active = 0;
    battle_bone_position(attacker, D_801518E4[attacker].bone[8], &magma2_source);
    battle_task_start(magma2_run_task);
}
