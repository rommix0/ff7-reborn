/* MAGIC/KUSAI.BIN: 0x801B0000-0x801B0584, then its texture and sprites; the code is AYASII.BIN's byte for byte. For
 * 31 frames, 4 sprites a frame appear at random in a box over the targets' middle, each playing its 11 frames where
 * it was put; sound 0xA2 panned to the targets, the hits at frame 40. GCC 2.6.3, ASPSX 2.21 with --expand-div (its
 * divides by a variable check), -G0. */

#include "magic.h"

/* The sprite sets battle_draw_sprite_set draws (battle_scene.c's). */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned int rgbc;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);

/* The spawner: from frame 2 to 32 it puts 4 sprites a frame in the box around pos (vx and vz pos +- range - offset,
 * vy pos - [0, high) + low), at size scale x 0.5-1.5. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short offset, range, low, high, scale;
} KusaiRain;

/* A frame's 4 sprites from the ring's first. */
typedef struct {
    short state, frame;
    short pad4[10];
    short first;
} KusaiSprites;

/* A sprite's place in the ring. */
typedef struct {
    SVECTOR pos;
    short scale, padA[3];
} KusaiSprite;

extern unsigned char kusai_texture[]; /* the texture */
extern BattleSpriteSet kusai_sprite_set;
extern unsigned char kusai_packets0[0xC000], kusai_packets1[0xC000]; /* the packets of the two frames */
extern POLY_FT4 *kusai_packet; /* the next free packet */
extern int *kusai_flip; /* the packet task's record: -1 into its first word ends it */
extern int kusai_targets; /* the targets */
extern int kusai_ring_next; /* the ring's next */
extern KusaiSprite kusai_ring[222];

void kusai_begin(int targets, int attacker);

/* Points at this frame's packets; ends when it's the last task running. */
void kusai_flip_task(void)
{
    kusai_packet = (POLY_FT4 *)(!D_800F8368 ? kusai_packets0 : kusai_packets1);
    if (D_80162080 < 2)
        *kusai_flip = -1;
}

void kusai_start(int targets, int attacker)
{
    kusai_begin(targets, attacker);
}

void kusai_sprites_task(void)
{
    KusaiSprites *t = (KusaiSprites *)&D_80162978[D_8015169C];
    int i, k;

    kusai_sprite_set.frame = t->frame;
    k = t->first;
    for (i = 0; i < 4; i++) {
        battle_place_scaled(&kusai_ring[k].pos, kusai_ring[k].scale, -(kusai_ring[k].scale >> 2));
        kusai_packet = battle_draw_sprite_set(&kusai_sprite_set, D_801517C0->ot, 12, kusai_packet);
        if (++k >= 222)
            k = 0;
    }
    if (t->frame >= 11)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

void kusai_rain_task(void)
{
    KusaiRain *t;
    int i, k, size, one;

    if (D_80062D98)
        return;
    t = (KusaiRain *)&D_80162978[D_8015169C];
    if (t->frame >= 2 && t->frame <= 32) {
        k = kusai_ring_next;
        ((KusaiSprites *)&D_80162978[battle_task_start(kusai_sprites_task)])->first = k;
        for (i = 0; i < 4; i++) {
            size = rand() % 4096 + 0x800;
            kusai_ring[k].pos.vx = t->pos.vx + rand() % t->range - t->offset;
            kusai_ring[k].pos.vy = t->pos.vy - rand() % t->high + t->low;
            kusai_ring[k].pos.vz = t->pos.vz + rand() % t->range - t->offset;
            kusai_ring[k].scale = t->scale * size >> 12;
            if (++k >= 222)
                k = 0;
        }
        kusai_ring_next = k;
    }
    if (t->frame == 40) {
        for (i = 0, one = 1; i < 10; i++) {
            if (kusai_targets & one << i)
                battle_queue_target_hit(i);
        }
    }
    if (t->frame >= 48)
        t->state = -1;
    t->frame++;
}

void kusai_rain(void)
{
    BattleTask *tasks = D_80162978;
    KusaiRain *t;

    D_80162978[D_8015169C].t.state = -1;
    t = (KusaiRain *)&tasks[battle_task_start(kusai_rain_task)];
    battle_targets_middle(kusai_targets, &t->pos);
    t->pos.vy = -0x540;
    t->offset = 0x8C0;
    t->range = 0x1180;
    t->scale = 0x27D2;
    t->low = -(t->pos.vy >> 1);
    t->high = t->low * 3;
    t->low <<= 1;
}

void kusai_begin(int targets, int attacker)
{
    kusai_flip = (int *)&D_80162978[battle_task_start(kusai_flip_task)];
    battle_queue_tim(kusai_texture, 0, 0, 0);
    battle_task_start(kusai_rain);
    kusai_targets = targets;
    kusai_ring_next = 0;
    battle_sound(0x20, battle_pan_of_targets(targets), 0xA2);
}
