/* MAGIC/ONSEN.BIN: 0x801B0000-0x801B084C, then its texture, sprite and packet buffers. chikasui's spray of drops
 * welling up at the attacker for 60 frames, with the view flashed white over the first 16 frames and back from frame
 * 55; each target is hit at frame 60. Sound 0x10B. */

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
} OnsenDrop;

/* A target's task. */
typedef struct {
    short state, frame;
    short pad4[4];
    SVECTOR pos; /* its hit bone; nothing reads it */
    short pad14[2];
    short target;
} OnsenTarget;

typedef struct {
    short state, frame;
} OnsenFlip;

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void *battle_flash_view(int r, int g, int b); /* battle_scene.c says unsigned char: this file passes shorts unmasked */
int rsin(int a);
int rcos(int a);

extern void *D_80163C74;
extern unsigned char onsen_texture[];              /* the texture */
extern BattleSpriteSet onsen_drop_sprite;              /* the drop's sprite */
extern short onsen_flash;                        /* the flash's level */
extern SVECTOR onsen_source;                      /* the attacker's bone the drops well up from */
extern unsigned char onsen_packets[2][0xC000];     /* the packets of this frame and the last */
extern POLY_FT4 *onsen_packet;                    /* the next free packet */
extern OnsenDrop onsen_drops[300];

void onsen_begin(int targets, int attacker);

void onsen_start(int targets, int attacker)
{
    onsen_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void onsen_flip_task(void)
{
    OnsenFlip *t = (OnsenFlip *)&D_80162978[D_8015169C];

    onsen_packet = (POLY_FT4 *)onsen_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

OnsenDrop *onsen_new_drop(void)
{
    short i;

    for (i = 0; i < 300; i++) {
        if (!onsen_drops[i].active) {
            onsen_drops[i].active = 1;
            onsen_drops[i].frame = 0;
            return &onsen_drops[i];
        }
    }
    return 0;
}

void onsen_drops_task(void)
{
    OnsenFlip *t = (OnsenFlip *)&D_80162978[D_8015169C];
    OnsenDrop *d;
    short i, live;
    short a, r;

    for (i = 0; i < 300; i++) {
        if (onsen_drops[i].active == 1) {
            onsen_drop_sprite.r = onsen_drop_sprite.g = onsen_drop_sprite.b = 0x80 - onsen_drops[i].frame * 8;
            battle_place_scaled(&onsen_drops[i].pos, onsen_drops[i].scale, 0);
            onsen_packet = battle_draw_sprite_set(&onsen_drop_sprite, D_801517C0->ot, 12, onsen_packet);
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
            d = onsen_new_drop();
            if (!d)
                continue;
            a = rand() % 4096;
            r = rand() % 200;
            d->pos.vx = onsen_source.vx + (rcos(a) * r >> 12);
            d->pos.vz = onsen_source.vz + (rsin(a) * r >> 12);
            d->pos.vy = onsen_source.vy;
            a = rand() % 4096;
            r = rand() % 100;
            d->vx = rcos(a) * r >> 12;
            d->vz = rsin(a) * r >> 12;
            d->vy = (rsin(t->frame << 10) * 20 >> 12) - 350 + t->frame * 2;
            d->scale = (rand() % 4 << 9) + 0x800;
        }
    }
    for (i = 0, live = 0, d = onsen_drops; i < 300; d++, i++) {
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

void onsen_target_task(void)
{
    OnsenTarget *t = (OnsenTarget *)&D_80162978[D_8015169C];

    D_80163C74 = battle_flash_view(onsen_flash, onsen_flash, onsen_flash);
    if (D_80062D98)
        return;
    if (!t->frame)
        battle_task_start(onsen_drops_task);
    if (t->frame < 16)
        onsen_flash += 4;
    if (t->frame >= 55)
        onsen_flash -= 4;
    if (t->frame == 60)
        battle_queue_target_hit(t->target);
    if (++t->frame == 70)
        t->state = -1;
}

void onsen_target(int target, int attacker)
{
    OnsenTarget *t = (OnsenTarget *)&D_80162978[battle_task_start(onsen_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &onsen_source);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
    t->target = target;
}

void onsen_begin(int targets, int attacker)
{
    short i;

    battle_task_start(onsen_flip_task);
    battle_queue_tim(onsen_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, onsen_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x10B, attacker, 0x40);
    for (i = 0; i < 300; i++)
        onsen_drops[i].active = 0;
}
