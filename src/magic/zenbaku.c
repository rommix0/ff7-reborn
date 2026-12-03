/* MAGIC/ZENBAKU.BIN: 0x801B0000-0x801B08E4, then its texture and sprites; past the file its packet buffers and a ring
 * of 444 puffs. A blast over the targets: from frame 2 to 36 one or two big puffs and one or two small ones a frame
 * spring up round the targets' middle (sound 0x7C every other frame), each puff a sprite drawn for 15 (big) or 7
 * (small) frames; the hits at 0x2C. Needs MASPSXFLAGS=--expand-div (its divides carry break checks). */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* A puff: where it is (drawn as an SVECTOR) and its size. */
typedef struct {
    short x, y, z;
    short size;
} ZenbakuPuff;

/* Every task of the file sees its slot this way: the blast (pos, the puffs' spread) and a draw task (head: its puff). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short spread, range; /* the puffs fall within range of pos across, less spread */
    short rise, height; /* and within height below pos, raised by rise */
    short size;
    short pad16;
    short head;
} ZenbakuTask;

void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
int battle_pan_of(SVECTOR *v);

extern unsigned char zenbaku_texture[]; /* the texture */
extern BattleSpriteSet zenbaku_big_puff; /* the big puff */
extern BattleSpriteSet zenbaku_small_puff; /* the small puff */
extern unsigned char zenbaku_packets0[0xC000], zenbaku_packets1[0xC000]; /* the packets of this frame and the last */
extern void *zenbaku_packet; /* the next free packet */
extern int *zenbaku_flip; /* the flipping task's record */
extern int zenbaku_targets; /* the targets */
extern int zenbaku_next_puff; /* the next puff of the ring */
extern ZenbakuPuff zenbaku_puffs[444]; /* the ring of puffs */

void zenbaku_begin(int targets, int arg);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void zenbaku_flip_task(void)
{
    zenbaku_packet = !D_800F8368 ? zenbaku_packets0 : zenbaku_packets1;
    if (D_80162080 < 2)
        *zenbaku_flip = -1;
}

void zenbaku_start(int targets, int arg)
{
    zenbaku_begin(targets, arg);
}

/* Draws a big puff; 15 frames. */
void zenbaku_big_puff_task(void)
{
    ZenbakuTask *t = (ZenbakuTask *)&D_80162978[D_8015169C];
    int i, k;

    zenbaku_big_puff.frame = t->frame;
    i = t->head;
    for (k = 0; k < 1; k++) {
        battle_place_scaled((SVECTOR *)&zenbaku_puffs[i], zenbaku_puffs[i].size, -(zenbaku_puffs[i].size >> 4));
        zenbaku_packet = battle_draw_sprite_set(&zenbaku_big_puff, D_801517C0->ot, 12, zenbaku_packet);
        if (++i >= 444)
            i = 0;
    }
    if (t->frame >= 15)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

/* Draws a small puff; 7 frames. */
void zenbaku_small_puff_task(void)
{
    ZenbakuTask *t = (ZenbakuTask *)&D_80162978[D_8015169C];
    int i, k;

    zenbaku_small_puff.frame = t->frame;
    i = t->head;
    for (k = 0; k < 1; k++) {
        battle_place_scaled((SVECTOR *)&zenbaku_puffs[i], zenbaku_puffs[i].size, -(zenbaku_puffs[i].size >> 4));
        zenbaku_packet = battle_draw_sprite_set(&zenbaku_small_puff, D_801517C0->ot, 12, zenbaku_packet);
        if (++i >= 444)
            i = 0;
    }
    if (t->frame >= 7)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

/* The blast: one or two big puffs and one or two small ones a frame from 2 to 36, the hits at 0x2C; 52 frames. */
void zenbaku_blast_task(void)
{
    ZenbakuTask *t;
    int k, n, head, size, scale, bit;

    if (D_80062D98)
        return;
    t = (ZenbakuTask *)&D_80162978[D_8015169C];
    if (t->frame >= 2 && t->frame < 37) {
        head = zenbaku_next_puff;
        ((ZenbakuTask *)&D_80162978[battle_task_start(zenbaku_big_puff_task)])->head = head;
        scale = (t->size << 12) / 180;
        n = (rand() & 1) + 1;
        for (k = 0; k < n; k++) {
            size = rand() % 5120 + 0x800;
            zenbaku_puffs[head].x = t->pos.vx + rand() % t->range - t->spread;
            zenbaku_puffs[head].y = t->pos.vy - rand() % t->height + t->rise;
            zenbaku_puffs[head].z = t->pos.vz + rand() % t->range - t->spread;
            zenbaku_puffs[head].size = scale * size >> 12;
            if (++head >= 444)
                head = 0;
        }
        ((ZenbakuTask *)&D_80162978[battle_task_start(zenbaku_small_puff_task)])->head = head;
        scale = (t->size << 12) / 200;
        n = (rand() & 1) + 1;
        for (k = 0; k < n; k++) {
            size = rand() % 4352 + 0x700;
            zenbaku_puffs[head].x = t->pos.vx + rand() % t->range - t->spread;
            zenbaku_puffs[head].y = t->pos.vy - rand() % t->height + t->rise;
            zenbaku_puffs[head].z = t->pos.vz + rand() % t->range - t->spread;
            zenbaku_puffs[head].size = scale * size >> 12;
            if (++head >= 444)
                head = 0;
        }
        zenbaku_next_puff = head;
        if (!(t->frame & 1))
            battle_sound(0x20, battle_pan_of(&t->pos), 0x7C);
    }
    if (t->frame == 0x2C) {
        for (k = 0; k < 10; k++) {
            bit = 1 << k;
            if (zenbaku_targets & bit)
                battle_queue_target_hit(k);
        }
    }
    if (t->frame >= 0x34)
        t->state = -1;
    t->frame++;
}

/* Starts the blast at the targets' middle, raised; ends at once. */
void zenbaku_begin_task(void)
{
    BattleTask *tasks;
    ZenbakuTask *t;

    D_80162978[D_8015169C].t.state = -1;
    tasks = D_80162978;
    t = (ZenbakuTask *)&tasks[battle_task_start(zenbaku_blast_task)];
    battle_targets_middle(zenbaku_targets, &t->pos);
    t->pos.vy = -0x540;
    t->spread = 0x9A0;
    t->range = 0x1340;
    t->size = 0x380;
    t->height = (t->rise = -(t->pos.vy >> 1)) * 3;
    t->rise = (unsigned short)t->rise << 1;
}

void zenbaku_begin(int targets, int arg)
{
    zenbaku_flip = (int *)&D_80162978[battle_task_start(zenbaku_flip_task)];
    battle_queue_tim(zenbaku_texture, 0, 0, 0);
    battle_task_start(zenbaku_begin_task);
    zenbaku_targets = targets;
    zenbaku_next_puff = 0;
}
