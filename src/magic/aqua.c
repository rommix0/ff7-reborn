/* MAGIC/AQUA.BIN, Aqualung: rain over the targets. A task drops two bubbles a frame for 31 frames, each growing for 6
 * frames and shrinking from the 7th; the stage dims under a blue fog meanwhile and the hit lands at frame 40. Sound
 * 0x9D panned to the targets. */

#include "magic.h"

typedef struct {
    unsigned char *data;
    unsigned int rgbc;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

extern struct {
    unsigned char r, g, b;
} D_800F5B70; /* the stage's fog colour */
extern struct {
    short v;
} D_800F5B74; /* and how far it fogs */

void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);

/* A bubble: grows by grow a frame to size, then shrinks. */
typedef struct {
    SVECTOR pos;
    short size, scale, grow, shrink;
} AquaBubble;

/* The rain: bubbles are dropped round mid, x and z within +-half, y from rise down depth. */
typedef struct {
    short state, frame;
    SVECTOR mid;
    short half, spread;
    short rise, depth;
    short size;
} AquaRain;

/* The two bubbles a frame of rain dropped, from first. */
typedef struct {
    short state, frame;
    short pad4[10];
    short first;
} AquaDrops;

extern unsigned char aqua_tim[]; /* the bubble's TIM */
extern BattleSpriteSet aqua_bubble_set; /* the bubble */
extern unsigned char aqua_packets[2][0xC000]; /* the packets of this frame and the last */
extern POLY_FT4 *aqua_packet; /* the next free packet */
extern int *aqua_flip; /* the flip task's record: its state and frame as one */
extern unsigned int aqua_targets; /* the targets */
extern int aqua_next_bubble; /* the next bubble */
extern AquaBubble aqua_bubbles[222];

void aqua_begin(int targets, int attacker);

/* Swaps the packet buffers with the frame's; ends when it's the last task running. */
void aqua_flip_task(void)
{
    aqua_packet = (POLY_FT4 *)(!D_800F8368 ? aqua_packets[0] : aqua_packets[1]);
    if (D_80162080 < 2)
        *aqua_flip = -1;
}

void aqua_start(int targets, int attacker)
{
    aqua_begin(targets, attacker);
}

void aqua_bubbles_task(void)
{
    AquaDrops *t = (AquaDrops *)&D_80162978[D_8015169C];
    int n = t->first;
    int i;

    for (i = 0; i < 2; i++) {
        battle_place_scaled(&aqua_bubbles[n].pos, aqua_bubbles[n].scale, -(aqua_bubbles[n].scale >> 2));
        aqua_packet = battle_draw_sprite_set(&aqua_bubble_set, D_801517C0->ot, 12, aqua_packet);
        if (!D_80062D98) {
            if (t->frame < 6) {
                aqua_bubbles[n].scale += aqua_bubbles[n].grow;
                if (aqua_bubbles[n].scale > 0x7000)
                    aqua_bubbles[n].scale = 0x7000;
            } else if (t->frame >= 7) {
                aqua_bubbles[n].scale -= aqua_bubbles[n].shrink;
                if (aqua_bubbles[n].scale < 0)
                    aqua_bubbles[n].scale = 0;
            } else
                aqua_bubbles[n].scale = aqua_bubbles[n].size;
        }
        if (++n >= 222)
            n = 0;
    }
    if (t->frame >= 13)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

void aqua_rain_task(void)
{
    AquaRain *r;
    int n, i, s, size;
    short fog;

    if (D_80062D98)
        return;
    r = (AquaRain *)&D_80162978[D_8015169C];
    if (r->frame >= 2 && r->frame <= 32) {
        n = aqua_next_bubble;
        ((AquaDrops *)&D_80162978[battle_task_start(aqua_bubbles_task)])->first = n;
        for (i = 0; i < 2; i++) {
            s = rand() % 4096 + 0x800;
            aqua_bubbles[n].pos.vx = r->mid.vx + rand() % r->spread - r->half;
            aqua_bubbles[n].pos.vy = r->mid.vy - rand() % r->depth + r->rise;
            aqua_bubbles[n].pos.vz = r->mid.vz + rand() % r->spread - r->half;
            size = r->size * s >> 12;
            aqua_bubbles[n].scale = 0;
            aqua_bubbles[n].size = size;
            aqua_bubbles[n].shrink = aqua_bubbles[n].grow = size / 6;
            if (++n >= 222)
                n = 0;
        }
        aqua_next_bubble = n;
    }
    if (r->frame < 8) {
        D_800F5B70.g = 0;
        D_800F5B70.r = 0;
        D_800F5B70.b = 0x30;
        fog = r->frame * 384;
    } else if (r->frame >= 40) {
        fog = 0xC00 - (r->frame - 40) * 384;
        if (fog < 0)
            fog = 0;
    } else
        fog = 0xC00;
    if (r->frame == 40) {
        for (i = 0; i < 10; i++)
            if (aqua_targets & 1 << i)
                battle_queue_target_hit(i);
    }
    if (r->frame >= 48) {
        fog = 0;
        D_800F5B70.b = 0;
        r->state = -1;
    }
    D_800F5B74.v = fog;
    r->frame++;
}

/* Starts the rain over the targets' middle, from above them, and ends. */
void aqua_rain_start_task(void)
{
    AquaRain *r;
    BattleTask *tasks = D_80162978;

    D_80162978[D_8015169C].t.state = -1;
    r = (AquaRain *)&tasks[battle_task_start(aqua_rain_task)];
    battle_targets_middle(aqua_targets, &r->mid);
    r->mid.vy = -0x600;
    r->half = 0xA00;
    r->spread = 0x1400;
    r->size = 0xBB3;
    r->rise = -(r->mid.vy >> 1);
    r->depth = r->rise * 3;
    r->rise <<= 1;
}

void aqua_begin(int targets, int attacker)
{
    aqua_flip = (int *)&D_80162978[battle_task_start(aqua_flip_task)];
    battle_queue_tim(aqua_tim, 0, 0, 0);
    battle_task_start(aqua_rain_start_task);
    aqua_targets = targets;
    aqua_next_bubble = 0;
    battle_sound(0x20, battle_pan_of_targets(targets), 0x9D);
}
