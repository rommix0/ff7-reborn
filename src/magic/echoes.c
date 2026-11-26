/* MAGIC/ECHOES.BIN, Echo Screen: 0x801B0000-0x801B0474, then its texture and sprites. On each target, for 15 frames, 7
 * sparkles a frame wobble out around its middle, each playing its flipbook once; sound 0x134 panned to the target, the
 * hit at frame 15. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* A sparkle, and the spawner on a target (state holds the target while it runs): +0xC how far out it wobbles, then its
 * size and its pull toward the camera. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short dx, dy;
    short scale, dist;
} EchoesSparkle;

/* The flip task: frame is the buffer. */
typedef struct {
    short state, frame;
} EchoesFlip;

/* The sprite sets battle_draw_sprite_set draws (battle_scene.c's). */
typedef struct {
    unsigned char *data;
    unsigned int rgbc;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

int rand(void);
int rsin(int a);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void battle_queue_tim(void *tim, short page, short x, short y);
int battle_pan_of(SVECTOR *v);

extern unsigned char echoes_tim[]; /* the texture (a TIM) */
extern unsigned char echoes_sparkle_frames[]; /* the sparkle's frame count */
extern BattleSpriteSet echoes_sparkle_sprites; /* the sparkle */
extern unsigned char echoes_packets[2][0x10000]; /* the packets of this frame and the last */
extern POLY_FT4 *echoes_packet; /* the next free packet */

void echoes_begin(int targets, int attacker);

void echoes_start(int targets, int attacker)
{
    echoes_begin(targets, attacker);
}

void echoes_sparkle_task(void)
{
    EchoesSparkle *t = (EchoesSparkle *)&D_80162978[D_8015169C];
    MATRIX *m = battle_place_scaled(&t->pos, t->scale, t->dist);

    m->t[0] += t->dx;
    m->t[1] += t->dy;
    SetTransMatrix(m);
    echoes_sparkle_sprites.frame = t->frame;
    echoes_packet = battle_draw_sprite_set(&echoes_sparkle_sprites, D_801517C0->ot, 12, echoes_packet);
    if (D_80062D98)
        return;
    t->frame++;
    if (t->frame >= echoes_sparkle_frames[0])
        t->state = -1;
}

/* Each wobble is half a sine wave, -1 to 1, picked at random. */
void echoes_sparkles_task(void)
{
    EchoesSparkle *t = (EchoesSparkle *)&D_80162978[D_8015169C];
    EchoesSparkle *c;
    int i, a, w;

    if (D_80062D98)
        return;
    if (t->frame < 15) {
        for (i = 0; i < 7; i++) {
            c = (EchoesSparkle *)&D_80162978[battle_task_start(echoes_sparkle_task)];
            c->pos = t->pos;
            a = rand() & 0x7FF;
            if (a < 0x400)
                w = rsin(a) - 0x1000;
            else
                w = 0x1000 - rsin(a);
            c->dx = t->dx * w >> 12;
            a = rand() & 0x7FF;
            if (a < 0x400)
                w = rsin(a) - 0x1000;
            else
                w = 0x1000 - rsin(a);
            c->dy = t->dy * w >> 12;
            c->scale = rand() % 4096 + 0x2000;
            c->dist = t->dist;
        }
    } else {
        battle_queue_target_hit(t->state);
        t->state = -1;
    }
    t->frame++;
}

void echoes_target(int target, int attacker)
{
    EchoesSparkle *t = (EchoesSparkle *)&D_80162978[battle_task_start(echoes_sparkles_task)];

    t->state = target;
    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
    t->dx = t->dy = (unsigned int)(D_801518E4[target].size * 3) >> 1;
    t->dist = D_801518E4[target].size * -1;
    battle_sound(0x20, battle_pan_of(&t->pos), 0x134);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void echoes_flip_task(void)
{
    EchoesFlip *t = (EchoesFlip *)&D_80162978[D_8015169C];

    echoes_packet = (POLY_FT4 *)echoes_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void echoes_begin(int targets, int attacker)
{
    battle_queue_tim(echoes_tim, 0, 0, 0);
    battle_task_start(echoes_flip_task);
    battle_each_target(targets, attacker, 0, echoes_target);
}
