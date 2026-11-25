/* MAGIC/CHIKASUI.BIN: 0x801B0000-0x801B07D4, then its texture, sprite and packet buffers. A spray of drops wells up
 * at the attacker for 60 frames, fewer each frame, each thrown up and out and falling back, then fading over 16
 * frames from the top of its arc; each target is hit at frame 60. Sound 0x10B. */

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
} ChikasuiDrop;

/* A target's task. */
typedef struct {
    short state, frame;
    short pad4[4];
    SVECTOR pos; /* its hit bone; nothing reads it */
    short pad14[2];
    short target;
} ChikasuiTarget;

typedef struct {
    short state, frame;
} ChikasuiFlip;

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
int rsin(int a);
int rcos(int a);

extern unsigned char chikasui_texture[];         /* the texture */
extern BattleSpriteSet chikasui_drop_sprite;         /* the drop's sprite */
extern SVECTOR chikasui_source;                 /* the attacker's bone the drops well up from */
extern unsigned char chikasui_packets[2][0xC000]; /* the packets of this frame and the last */
extern POLY_FT4 *chikasui_packet;               /* the next free packet */
extern ChikasuiDrop chikasui_drops[300];

void chikasui_begin(int targets, int attacker);

void chikasui_start(int targets, int attacker)
{
    chikasui_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void chikasui_flip_task(void)
{
    ChikasuiFlip *t = (ChikasuiFlip *)&D_80162978[D_8015169C];

    chikasui_packet = (POLY_FT4 *)chikasui_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

ChikasuiDrop *chikasui_new_drop(void)
{
    short i;

    for (i = 0; i < 300; i++) {
        if (!chikasui_drops[i].active) {
            chikasui_drops[i].active = 1;
            chikasui_drops[i].frame = 0;
            return &chikasui_drops[i];
        }
    }
    return 0;
}

void chikasui_drops_task(void)
{
    ChikasuiFlip *t = (ChikasuiFlip *)&D_80162978[D_8015169C];
    ChikasuiDrop *d;
    short i, live;
    short a, r;

    for (i = 0; i < 300; i++) {
        if (chikasui_drops[i].active == 1) {
            chikasui_drop_sprite.r = chikasui_drop_sprite.g = chikasui_drop_sprite.b = 0x80 - chikasui_drops[i].frame * 8;
            battle_place_scaled(&chikasui_drops[i].pos, chikasui_drops[i].scale, 0);
            chikasui_packet = battle_draw_sprite_set(&chikasui_drop_sprite, D_801517C0->ot, 12, chikasui_packet);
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
            d = chikasui_new_drop();
            if (!d)
                continue;
            a = rand() % 4096;
            r = rand() % 200;
            d->pos.vx = chikasui_source.vx + (rcos(a) * r >> 12);
            d->pos.vz = chikasui_source.vz + (rsin(a) * r >> 12);
            d->pos.vy = chikasui_source.vy;
            a = rand() % 4096;
            r = rand() % 100;
            d->vx = rcos(a) * r >> 12;
            d->vz = rsin(a) * r >> 12;
            d->vy = (rsin(t->frame << 10) * 20 >> 12) - 350 + t->frame * 2;
            d->scale = (rand() % 4 << 9) + 0x800;
        }
    }
    for (i = 0, live = 0, d = chikasui_drops; i < 300; d++, i++) {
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

void chikasui_target_task(void)
{
    ChikasuiTarget *t = (ChikasuiTarget *)&D_80162978[D_8015169C];

    if (D_80062D98)
        return;
    if (!t->frame)
        battle_task_start(chikasui_drops_task);
    if (t->frame == 60)
        battle_queue_target_hit(t->target);
    if (++t->frame == 70)
        t->state = -1;
}

void chikasui_target(int target, int attacker)
{
    ChikasuiTarget *t = (ChikasuiTarget *)&D_80162978[battle_task_start(chikasui_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &chikasui_source);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
    t->target = target;
}

void chikasui_begin(int targets, int attacker)
{
    short i;

    battle_task_start(chikasui_flip_task);
    battle_queue_tim(chikasui_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, chikasui_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x10B, attacker, 0x40);
    for (i = 0; i < 300; i++)
        chikasui_drops[i].active = 0;
}
