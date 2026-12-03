/* MAGIC/TEARS.BIN: 0x801B0000-0x801B0450, then one sprite, and past the file its packet buffers. Tears on each
 * target: for 30 frames three drops a frame appear high above it, scattered within 1000 of its bone, and fall,
 * fading in over their first 5 frames and flickering through 8 frames of the texture, until they reach the ground;
 * then the hit. Sound 0x11E panned to the targets. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* A task's record. A slot runs while its state isn't -1, so these keep a value there: a target's task its target, a
 * drop its phase in the flicker. A target's: pos its bone. A drop: pos, v.vy its fall, size its scale. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v;
    short size;
} TearsTask;

/* A sprite as battle_draw_sprite draws it (battle_scene.c's BattleSprite), its texture corner and colour by the
 * byte. */
typedef struct {
    unsigned int xy;
    unsigned char u, v, w, h;
    union {
        struct {
            unsigned char r, g, b, code;
        } c;
        unsigned int word;
    } rgbc;
    unsigned int tpage_clut;
} TearsSprite;

extern TearsSprite tears_drop;               /* a drop */
extern unsigned char tears_packets[2][0x10000]; /* the packets of this frame and the last */
extern void *tears_packet;                     /* the next free packet */

int rand(void);
int rsin(int a);
int rcos(int a);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite(TearsSprite *s, unsigned int *ot, int shift, void *p);

void tears_begin(int targets, int attacker);

void tears_start(int targets, int attacker)
{
    tears_begin(targets, attacker);
}

/* A drop: falls until it reaches the ground. */
void tears_drop_task(void)
{
    TearsTask *t = (TearsTask *)&D_80162978[D_8015169C];

    if (t->frame < 5)
        tears_drop.rgbc.c.r = tears_drop.rgbc.c.g = tears_drop.rgbc.c.b = t->frame * 128 / 5;
    else
        tears_drop.rgbc.word = 0x2E808080;
    battle_place_scaled(&t->pos, t->size, 0);
    tears_drop.u = (t->frame + t->state & 7) * 32;
    tears_packet = battle_draw_sprite(&tears_drop, D_801517C0->ot, 12, tears_packet);
    if (D_80062D98)
        return;
    t->pos.vy += t->v.vy;
    t->frame++;
    t->v.vy += 0; /* no gravity, though the game stores it back */
    if (t->pos.vy > 0)
        t->state = -1;
}

/* A target's: three drops a frame for 30 frames, then the hit. */
void tears_target_task(void)
{
    TearsTask *t = (TearsTask *)&D_80162978[D_8015169C];
    TearsTask *n;
    int i, a, d;

    if (D_80062D98)
        return;
    if (t->frame < 30) {
        for (i = 0; i < 3; i++) {
            n = (TearsTask *)&D_80162978[battle_task_start(tears_drop_task)];
            a = rand() & 0xFFF;
            d = rand() % 1000;
            n->pos.vx = t->pos.vx + (rsin(a) * d >> 12);
            n->pos.vy = rand() % 100 - 2100;
            n->pos.vz = t->pos.vz + (rcos(a) * d >> 12);
            n->v.vy = 100;
            n->size = 0x1000;
            n->state = rand() & 7;
        }
    } else {
        battle_queue_target_hit(t->state);
        t->state = -1;
    }
    t->frame++;
}

void tears_target(int target, int attacker)
{
    TearsTask *t = (TearsTask *)&D_80162978[battle_task_start(tears_target_task)];

    t->state = target;
    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void tears_flip_task(void)
{
    TearsTask *t = (TearsTask *)&D_80162978[D_8015169C];

    tears_packet = tears_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void tears_begin(int targets, int attacker)
{
    battle_task_start(tears_flip_task);
    battle_each_target(targets, attacker, 0, tears_target);
    battle_sound(0x20, battle_pan_of_targets(targets), 0x11E);
}
