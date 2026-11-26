/* MAGIC/MINIMAM.BIN, Mini: 0x801B0000-0x801B05B8, then its texture and sprites. On each target a spawner puts 3
 * sprites a frame (frames 2-27) at random in a box round its bone 0, sized by the target's size, each playing 7
 * frames where it was put; sound 0x134 panned to the targets, the hit and sound 0xB1 at frame 28. GCC 2.6.3, ASPSX
 * 2.21 with --expand-div (its divides by a variable check), -G0. */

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
int battle_pan_of(SVECTOR *v);

/* A target's spawner: from frame 2 to 27 it puts 3 sprites a frame in the box around pos (vx and vz pos +- range -
 * offset, vy pos - [0, high) + low), at size scale x 0.5-1.5. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short offset, range, low, high, scale;
    short pad16;
    short target;
} MinimamRain;

/* A frame's 3 sprites from the ring's first. */
typedef struct {
    short state, frame;
    short pad4[10];
    short first;
} MinimamSprites;

extern unsigned char minimam_texture[]; /* the texture */
extern BattleSpriteSet minimam_sprite_set;
extern unsigned char minimam_packets0[0xC000], minimam_packets1[0xC000]; /* the packets of the two frames */
extern POLY_FT4 *minimam_packet; /* the next free packet */
extern int *minimam_flip; /* the packet task's record: -1 into its first word ends it */
extern int minimam_ring_next; /* the ring's next */
extern SVECTOR minimam_ring[444]; /* the sprites' places, pad their scale */

void minimam_begin(int targets, int attacker);

/* Points at this frame's packets; ends when it's the last task running. */
void minimam_flip_task(void)
{
    minimam_packet = (POLY_FT4 *)(!D_800F8368 ? minimam_packets0 : minimam_packets1);
    if (D_80162080 < 2)
        *minimam_flip = -1;
}

void minimam_start(int targets, int attacker)
{
    minimam_begin(targets, attacker);
}

void minimam_sprites_task(void)
{
    MinimamSprites *t = (MinimamSprites *)&D_80162978[D_8015169C];
    int i, k;

    minimam_sprite_set.frame = t->frame;
    k = t->first;
    for (i = 0; i < 3; i++) {
        battle_place_scaled(&minimam_ring[k], minimam_ring[k].pad, -(minimam_ring[k].pad >> 2));
        minimam_packet = battle_draw_sprite_set(&minimam_sprite_set, D_801517C0->ot, 12, minimam_packet);
        if (++k >= 444)
            k = 0;
    }
    if (t->frame >= 7)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

void minimam_rain_task(void)
{
    MinimamRain *t;
    int i, k, size;

    if (D_80062D98)
        return;
    t = (MinimamRain *)&D_80162978[D_8015169C];
    if (t->frame >= 2 && t->frame <= 27) {
        k = minimam_ring_next;
        ((MinimamSprites *)&D_80162978[battle_task_start(minimam_sprites_task)])->first = k;
        for (i = 0; i < 3; i++) {
            size = rand() % 4096 + 0x800;
            minimam_ring[k].vx = t->pos.vx + rand() % t->range - t->offset;
            minimam_ring[k].vy = t->pos.vy - rand() % t->high + t->low;
            minimam_ring[k].vz = t->pos.vz + rand() % t->range - t->offset;
            minimam_ring[k].pad = t->scale * size >> 12;
            if (++k >= 444)
                k = 0;
        }
        minimam_ring_next = k;
    }
    if (t->frame == 28) {
        battle_queue_target_hit(t->target);
        battle_sound(0x20, battle_pan_of(&t->pos), 0xB1);
    }
    if (t->frame >= 35)
        t->state = -1;
    t->frame++;
}

void minimam_target(int target, int attacker)
{
    MinimamRain *t = (MinimamRain *)&D_80162978[battle_task_start(minimam_rain_task)];
    int size;

    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
    size = D_801518E4[target].size + 0xE0;
    if (size > 0x4F2)
        size = 0x4F2;
    t->offset = size;
    t->range = size * 2;
    t->target = target;
    t->low = -(t->pos.vy >> 1);
    t->high = t->low * 4;
    t->scale = (size << 12) / 540;
}

void minimam_begin(int targets, int attacker)
{
    minimam_flip = (int *)&D_80162978[battle_task_start(minimam_flip_task)];
    battle_queue_tim(minimam_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 1, minimam_target);
    minimam_ring_next = 0;
    battle_sound(0x20, battle_pan_of_targets(targets), 0x134);
}
