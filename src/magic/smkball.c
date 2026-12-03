/* MAGIC/SMKBALL.BIN, Smoke Bullet: 0x801B0000-0x801B0310, then its texture, the puff's flipbook and sprite set. For 30
 * frames 7 puffs of smoke a frame burst at random over the screen, each its 12-frame flipbook drawn flat on the
 * screen's plane in front of everything; sound 0x261. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* A puff: pos.vx, pos.vy its place on the screen from the middle. */
typedef struct {
    short state, frame;
    SVECTOR pos;
} SmokeTask;

void battle_queue_tim(void *tim, short page, short x, short y);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
long ReadGeomScreen(void);
int rand(void);

extern unsigned char smkball_texture[]; /* the texture */
extern unsigned char D_801B6354[]; /* [0] the flipbook's frame count */
extern MATRIX smkball_screen_matrix; /* the screen's plane: no turn, moved to the puff */
extern BattleSpriteSet smkball_puff_set; /* the puff */
extern unsigned char smkball_packets[2][0x10000]; /* past the file: the packets of this frame and the last */
extern POLY_FT4 *smkball_packet; /* the next free packet */

void smkball_begin(int targets, int attacker);

void smkball_start(int targets, int attacker)
{
    smkball_begin(targets, attacker);
}

/* A puff, scaled up 4 at the screen's distance so it lands at its screen place, into the frame's front list. */
void smkball_puff_task(void)
{
    SmokeTask *t = (SmokeTask *)&D_80162978[D_8015169C];

    smkball_screen_matrix.t[0] = t->pos.vx * 4;
    smkball_screen_matrix.t[1] = t->pos.vy * 4;
    smkball_screen_matrix.t[2] = ReadGeomScreen() * 4;
    SetRotMatrix(&smkball_screen_matrix);
    SetTransMatrix(&smkball_screen_matrix);
    smkball_puff_set.frame = t->frame;
    smkball_packet = battle_draw_sprite_set(&smkball_puff_set, &D_801517C0->tail[5], 0, smkball_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= D_801B6354[0])
        t->state = -1;
}

/* For 30 frames, 7 puffs a frame. */
void smkball_main_task(void)
{
    SmokeTask *t = (SmokeTask *)&D_80162978[D_8015169C];
    SmokeTask *p;
    int i;

    if (D_80062D98)
        return;
    if (t->frame < 30) {
        for (i = 0; i < 7; i++) {
            p = (SmokeTask *)&D_80162978[battle_task_start(smkball_puff_task)];
            p->pos.vx = rand() % 320 - 160;
            p->pos.vy = rand() % 166 - 120;
        }
    } else
        t->state = -1;
    t->frame++;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void smkball_flip_task(void)
{
    SmokeTask *t = (SmokeTask *)&D_80162978[D_8015169C];

    smkball_packet = (POLY_FT4 *)smkball_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void smkball_begin(int targets, int attacker)
{
    battle_queue_tim(smkball_texture, 0, 0, 0);
    battle_task_start(smkball_flip_task);
    battle_task_start(smkball_main_task);
    battle_sound(0x20, 0x40, 0x261);
}
