/* MAGIC/W_WIND.BIN: a sprite as read-only data, then 0x801B0010-0x801B061C, then its TIM; past the file the puff
 * count, the targets and the packet buffers. A whirl at the foot of the attacker (if a target) or of the middle
 * target: for 10 frames a ring of puffs (6 for one target, else 3) is thrown out round it, each turned a step further,
 * slowing and swirling up as it goes, fading after 13 frames. The hits at frame 10. Sound 0x81. GCC 2.6.3, ASPSX 2.21,
 * -G0, divides checked (--expand-div). */

#include "magic.h"

/* battle_draw_sprite's sprite as this file lays it out: its corner, texture corner and size, colour and code. */
typedef struct {
    short x, y;
    unsigned char u, v, w, h;
    unsigned char r, g, b, code;
    unsigned short tpage, clut;
} WWindSprite;

/* The whirl's task. */
typedef struct {
    short state, frame;
    short actor;
    short pad6;
    SVECTOR pos;
} WWindMain;

/* A puff: thrown along its turn at speed, slowing; it rolls by spin and tips up. */
typedef struct {
    short state, frame;
    short pad4[2];
    SVECTOR pos;
    SVECTOR rot;
    short speed, size, spin;
} WWindPuff;

void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite(WWindSprite *s, unsigned int *ot, int shift, POLY_FT4 *p);
int battle_count_targets(int mask);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int rand(void);

extern unsigned char w_wind_tim[]; /* the TIM */
extern SVECTOR w_wind_turn; /* the next ring's turn */
extern int w_wind_puffs; /* past the file: the puffs in a ring */
extern int w_wind_targets; /* the targets */
extern unsigned char w_wind_packets[2][0x10000]; /* the packets of this frame and the last */
extern void *w_wind_packet; /* the next free packet */

void w_wind_puff_task(void);

#ifdef NON_MATCHING
/* The game loads speed with lh (sra 3) and has 8 more bytes of frame; `speed += (0 - speed) >> 3` gets both but negates. */
/* A puff: full colour for 13 frames, fading over 4. */
void w_wind_puff_task(void)
{
    WWindSprite sprite = { -64, -64, 0, 0, 0x7F, 0x7F, 0x80, 0x80, 0x80, 0x2E, 0xAC, 0x3FF0 };
    MATRIX *m = (MATRIX *)0x1F800008;
    SVECTOR *v = (SVECTOR *)0x1F800000;
    WWindPuff *t = (WWindPuff *)&D_80162978[D_8015169C];
    int f;

    f = t->frame;
    if (f < 13)
        sprite.r = sprite.g = sprite.b = 0x80;
    else if ((f -= 13) < 4)
        sprite.r = sprite.g = sprite.b = -(f << 7) / 4 + 0x80;
    else {
        t->state = -1;
        return;
    }
    battle_place_scaled(&t->pos, t->size, 0);
    w_wind_packet = battle_draw_sprite(&sprite, D_801517C0->ot, 12, w_wind_packet);
    if (D_80062D98)
        return;
    t->frame++;
    v->vx = t->speed;
    v->vy = 0;
    v->vz = 0;
    RotMatrixYXZ(&t->rot, m);
    ApplyMatrixSV(m, v, v);
    t->pos.vx += v->vx >> 4;
    t->pos.vy += v->vy >> 4;
    t->pos.vz += v->vz >> 4;
    t->speed -= t->speed >> 3;
    t->rot.vz += (-0x400 - t->rot.vz) >> 3;
    t->rot.vx += t->spin;
}
#else
INCLUDE_ASM("asm/magic/w_wind/nonmatchings/w_wind", w_wind_puff_task);
#endif

/* The whirl: a ring of puffs a frame for 10 frames, then the hits. */
void w_wind_whirl_task(void)
{
    WWindMain *t = (WWindMain *)&D_80162978[D_8015169C];
    WWindPuff *p;
    int i;

    if (D_80062D98)
        return;
    if (t->frame < 10) {
        w_wind_turn.vy = rand() & 0xFFF;
        for (i = 0; i < w_wind_puffs; i++) {
            p = (WWindPuff *)&D_80162978[battle_task_start(w_wind_puff_task)];
            p->pos = t->pos;
            p->size = rand() % 3072 + 0x400;
            p->rot = w_wind_turn;
            p->speed = (rand() % 600 + 200) << 4;
            p->spin = rand() % 100 - 50;
            w_wind_turn.vy += 0x1000 / w_wind_puffs;
        }
    } else {
        for (i = 0; i < 10; i++)
            if (w_wind_targets >> i & 1)
                battle_queue_target_hit(i);
        t->state = -1;
    }
    t->frame++;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void w_wind_flip_task(void)
{
    WWindMain *t = (WWindMain *)&D_80162978[D_8015169C];

    w_wind_packet = w_wind_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void w_wind_start(int targets, int attacker)
{
    WWindMain *t;
    int k, i, actor;

    battle_queue_tim(w_wind_tim, 0, 0, 0);
    battle_task_start(w_wind_flip_task);
    k = battle_count_targets(targets);
    w_wind_puffs = k == 1 ? 6 : 3;
    w_wind_targets = targets;
    if (targets >> attacker & 1)
        actor = attacker;
    else {
        k = (k - 1) / 2;
        for (i = 0; i < 10; i++) {
            if (targets >> i & 1) {
                if (!k) {
                    actor = i;
                    break;
                }
                k--;
            }
        }
    }
    t = (WWindMain *)&D_80162978[battle_task_start(w_wind_whirl_task)];
    t->actor = actor;
    battle_bone_position(actor, D_801518E4[actor].bone[0], &t->pos);
    t->pos.vy = 0;
    battle_sound(0x20, battle_pan_of_targets(targets), 0x81);
}
