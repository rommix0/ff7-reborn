/* MAGIC/HAKAI.BIN: 0x801B0000-0x801B04C4, then its texture, two flipbooks and their sprite set, and past the file
 * its packet buffers. Each target, 4 frames apart, flickers the screen for 30 frames while bursts (one of two
 * flipbooks, sized from the target's size) pop up on random bones of it for 22; then it's hit. Sound 0x186 at the
 * attacker. Needs MASPSXFLAGS=--expand-div (its divides carry break checks). */

#include "magic.h"

/* battle_scene.c's: a flipbook of sprites, battle_draw_sprite_set draws its frame. */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned int rgbc;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

/* A target's task (target, attacker) and a burst (its pos, pulled toward the camera by dist, its flipbook, scale). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC[4];
    short dist, kind, scale;
    short pad1A;
    short target, attacker;
} HakaiTask;

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void *battle_flash_view(unsigned char a, unsigned char b, unsigned char c);

extern unsigned char hakai_texture[]; /* the texture */
extern BattleSpriteSet hakai_bursts; /* the bursts */
extern int *hakai_flipbooks[2]; /* the two flipbooks: [1] their frames */
extern unsigned char hakai_packets[2][0xC000]; /* past the file: the packets of this frame and the last */
extern void *hakai_packet; /* the next free packet */

void hakai_begin(int targets, int attacker);

void hakai_start(int targets, int attacker)
{
    hakai_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void hakai_flip_task(void)
{
    HakaiTask *t = (HakaiTask *)&D_80162978[D_8015169C];

    hakai_packet = hakai_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void hakai_burst_task(void)
{
    HakaiTask *t = (HakaiTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, t->scale, t->dist);
    hakai_bursts.data = (unsigned char *)hakai_flipbooks[t->kind];
    hakai_bursts.frame = t->frame;
    hakai_packet = battle_draw_sprite_set(&hakai_bursts, D_801517C0->ot, 12, hakai_packet);
    if (D_80062D98)
        return;
    if (++t->frame == hakai_flipbooks[t->kind][1])
        t->state = -1;
}

void hakai_target_task(void)
{
    HakaiTask *t = (HakaiTask *)&D_80162978[D_8015169C];
    HakaiTask *b;
    short size;
    int odd;

    odd = t->frame % 2;
    D_80163C74 = VIEW(battle_flash_view, void *(*)(int, int, int))(0, 0, (short)(((short)odd << 5) + 0x20));
    if (D_80062D98)
        return;
    if (t->frame < 22) {
        b = (HakaiTask *)&D_80162978[battle_task_start(hakai_burst_task)];
        battle_bone_position(t->target, rand() % D_801518E4[t->target].bone_count, &b->pos);
        b->dist = -D_801518E4[t->target].size;
        size = D_801518E4[t->target].size;
        if (D_801518E4[t->target].size > 0xAAA)
            size = 0xAAA;
        b->scale = size * 6 + rand() % (size * 6);
        b->kind = rand() % 2;
    }
    if (++t->frame == 30) {
        battle_queue_target_hit(t->target);
        t->state = -1;
    }
}

void hakai_target(int target, int attacker)
{
    HakaiTask *t = (HakaiTask *)&D_80162978[battle_task_start(hakai_target_task)];

    t->target = target;
    t->attacker = attacker;
}

void hakai_begin(int targets, int attacker)
{
    battle_task_start(hakai_flip_task);
    battle_queue_tim(hakai_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, hakai_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x186, attacker, 0);
}
