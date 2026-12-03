/* MAGIC/TODO.BIN: 0x801B0000-0x801B058C, then its texture and sprites. On each target a spawner puts 4 sprites a
 * frame (frames 2-27) at random in a box from its bone 0 up, sized by the target's size, each playing 11 frames where
 * it was put; sound 0x134 panned to the targets, the hit at frame 12. GCC 2.6.3, ASPSX 2.21 with --expand-div (its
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

/* A target's spawner: from frame 2 to 27 it puts 4 sprites a frame in the box around pos (vx and vz pos +- range -
 * offset, vy [0, high) up from the floor), at size scale x 0.5-1.5. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short offset, range, high, pad12, scale;
    short pad16;
    short target;
} TodoRain;

/* A frame's 4 sprites from the ring's first. */
typedef struct {
    short state, frame;
    short pad4[10];
    short first;
} TodoSprites;

extern unsigned char todo_texture[]; /* the texture */
extern BattleSpriteSet todo_sprite_set;
extern unsigned char todo_packets0[0xC000], todo_packets1[0xC000]; /* the packets of the two frames */
extern POLY_FT4 *todo_packet; /* the next free packet */
extern int *todo_flip; /* the packet task's record: -1 into its first word ends it */
extern int todo_ring_next; /* the ring's next */
extern SVECTOR todo_ring[444]; /* the sprites' places, pad their scale */

void todo_begin(int targets, int attacker);

/* Points at this frame's packets; ends when it's the last task running. */
void todo_flip_task(void)
{
    todo_packet = (POLY_FT4 *)(!D_800F8368 ? todo_packets0 : todo_packets1);
    if (D_80162080 < 2)
        *todo_flip = -1;
}

void todo_start(int targets, int attacker)
{
    todo_begin(targets, attacker);
}

void todo_sprites_task(void)
{
    TodoSprites *t = (TodoSprites *)&D_80162978[D_8015169C];
    int i, k;

    todo_sprite_set.frame = t->frame;
    k = t->first;
    for (i = 0; i < 4; i++) {
        battle_place_scaled(&todo_ring[k], todo_ring[k].pad, -(todo_ring[k].pad >> 2));
        todo_packet = battle_draw_sprite_set(&todo_sprite_set, D_801517C0->ot, 12, todo_packet);
        if (++k >= 444)
            k = 0;
    }
    if (t->frame >= 11)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

void todo_rain_task(void)
{
    TodoRain *t;
    int i, k, size;

    if (D_80062D98)
        return;
    t = (TodoRain *)&D_80162978[D_8015169C];
    if (t->frame >= 2 && t->frame <= 27) {
        k = todo_ring_next;
        ((TodoSprites *)&D_80162978[battle_task_start(todo_sprites_task)])->first = k;
        for (i = 0; i < 4; i++) {
            size = rand() % 4096 + 0x800;
            todo_ring[k].vx = t->pos.vx + rand() % t->range - t->offset;
            todo_ring[k].vy = -(rand() % t->high);
            todo_ring[k].vz = t->pos.vz + rand() % t->range - t->offset;
            todo_ring[k].pad = t->scale * size >> 12;
            if (++k >= 444)
                k = 0;
        }
        todo_ring_next = k;
    }
    if (t->frame == 12)
        battle_queue_target_hit(t->target);
    if (t->frame >= 40)
        t->state = -1;
    t->frame++;
}

void todo_target(int target, int attacker)
{
    TodoRain *t = (TodoRain *)&D_80162978[battle_task_start(todo_rain_task)];
    int size;

    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
    size = D_801518E4[target].size + 0xE0;
    if (size > 0x4F2)
        size = 0x4F2;
    t->offset = size;
    t->range = size * 2;
    t->target = target;
    t->high = -(t->pos.vy << 1);
    t->scale = (size << 12) / 450;
}

void todo_begin(int targets, int attacker)
{
    todo_flip = (int *)&D_80162978[battle_task_start(todo_flip_task)];
    battle_queue_tim(todo_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 1, todo_target);
    todo_ring_next = 0;
    battle_sound(0x20, battle_pan_of_targets(targets), 0x134);
}
