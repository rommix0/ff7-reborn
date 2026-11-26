/* MAGIC/MAGIKAL.BIN: 0x801B0000-0x801B0734, then its texture, a sprite set and the packet buffers. HEATBU's run with
 * the screen fading to black instead of red: flames fly from the attacker's bone 8 to random points round the
 * targets' middle, one a frame over frames 2-32; the targets are hit at 45, the fade lifts from 47. Sound 0x9C.
 * GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* BATTLE.X's screen fade: its colour and how far it fades. */
typedef struct {
    unsigned char r, g, b, pad;
    short fade;
} BattleFade;

/* The clock at the targets' middle: the box the flames are aimed into (x and z from -half to half, y from rise up
 * to rise - height) and their size. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short half, spread, rise, height;
    short scale;
} MagikalClock;

/* A flame: its speed (vel.vy halved each frame from 16), its size and how much it grows a frame to frame 10. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short scale, grow;
} MagikalFlame;

int rand(void);
void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);

extern BattleFade D_800F5B70;

extern unsigned char magikal_tim[]; /* the texture (a TIM) */
extern BattleSpriteSet magikal_flame; /* a flame */
extern unsigned char magikal_packets0[0xC000], magikal_packets1[0xC000]; /* the packets of this frame and the last */
extern POLY_FT4 *magikal_packet; /* the next free packet */
extern int *magikal_flip; /* the flip task's record */
extern int magikal_targets; /* the targets */
extern int magikal_attacker; /* the attacker */
extern SVECTOR magikal_origin; /* the attacker's bone 8, where the flames start */

void magikal_setup(int targets, int attacker);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void magikal_flip_task(void)
{
    magikal_packet = !D_800F8368 ? (POLY_FT4 *)magikal_packets0 : (POLY_FT4 *)magikal_packets1;
    if (D_80162080 < 2)
        *magikal_flip = -1;
}

void magikal_start(int targets, int attacker)
{
    magikal_setup(targets, attacker);
}

/* A flame: flies 17 frames across and rises (or drops) from frame 7, slowing from 16; dims from 10; 18 frames. */
void magikal_flame_task(void)
{
    MagikalFlame *t = (MagikalFlame *)&D_80162978[D_8015169C];
    unsigned char grey;

    if (t->frame >= 10)
        grey = 0x80 - (t->frame - 10) * 16;
    else
        grey = 0x80;
    magikal_flame.r = magikal_flame.g = magikal_flame.b = grey;
    battle_place_scaled(&t->pos, t->scale, -(t->scale >> 2));
    magikal_packet = battle_draw_sprite_set(&magikal_flame, D_801517C0->ot, 12, magikal_packet);
    if (t->frame >= 18)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame < 17) {
        t->pos.vx += t->vel.vx;
        t->pos.vz += t->vel.vz;
    }
    if (t->frame >= 7) {
        t->pos.vy += t->vel.vy;
        if (t->frame >= 16)
            t->vel.vy >>= 1;
    }
    if (t->frame < 11)
        t->scale += t->grow;
    t->frame++;
}

void magikal_clock_task(void);

/* The clock: a flame a frame over frames 2-32, the screen black over 8 frames and back from 47, the hit at 45; done
 * at 55. */
#ifdef NON_MATCHING
/* HEATBU's clock's operand order (the game multiplies scale by the random size, mult v1, v0) and one register copy
 * in the fade's clamp (a short fade matches the clamp but takes 8 more bytes of frame). */
void magikal_clock_task(void)
{
    MagikalClock *t;
    MagikalFlame *s;
    int i, x, y, z, bit;
    int fade;

    if (D_80062D98)
        return;
    t = (MagikalClock *)&D_80162978[D_8015169C];
    if (t->frame >= 2 && t->frame < 33) {
        for (i = 0; i < 1; i++) {
            s = (MagikalFlame *)&D_80162978[battle_task_start(magikal_flame_task)];
            s->pos = magikal_origin;
            x = t->pos.vx + rand() % t->spread - t->half;
            y = t->pos.vy - rand() % t->height + t->rise;
            z = t->pos.vz + rand() % t->spread - t->half;
            s->vel.vx = (x - magikal_origin.vx) / 17;
            s->vel.vy = (y - magikal_origin.vy) / 9;
            s->vel.vz = (z - magikal_origin.vz) / 17;
            if (s->vel.vy > 0)
                s->vel.vy = -s->vel.vy;
            s->scale = 0;
            s->grow = ((rand() % 4096 + 0x800) * t->scale >> 12) / 11;
        }
    }
    if (t->frame < 8) {
        D_800F5B70.r = D_800F5B70.g = D_800F5B70.b = 0;
        fade = t->frame << 8;
    } else if (t->frame >= 47) {
        fade = 0x800 - ((t->frame - 47) << 8);
        if ((short)fade < 0)
            fade = 0;
    } else
        fade = 0x800;
    if (t->frame == 45) {
        for (i = 0; i < 10; i++) {
            bit = 1 << i;
            if (magikal_targets & bit)
                battle_queue_target_hit(i);
        }
    }
    if (t->frame >= 55) {
        fade = 0;
        t->state = -1;
    }
    D_800F5B70.fade = fade;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/magikal/nonmatchings/magikal", magikal_clock_task);
#endif

/* Runs once: where the flames start, and the clock 0x600 up over the targets' middle. */
void magikal_begin_task(void)
{
    BattleTask *tasks;
    MagikalClock *t;

    D_80162978[D_8015169C].t.state = -1;
    battle_bone_position(magikal_attacker, D_801518E4[magikal_attacker].bone[8], &magikal_origin);
    tasks = D_80162978;
    t = (MagikalClock *)&tasks[battle_task_start(magikal_clock_task)];
    battle_targets_middle(magikal_targets, &t->pos);
    t->pos.vy = -0x600;
    t->half = 0x800;
    t->spread = 0x1000;
    t->scale = 0xA3D;
    t->rise = -(t->pos.vy >> 1);
    t->height = t->rise * 3;
    t->rise <<= 1;
}

void magikal_setup(int targets, int attacker)
{
    magikal_flip = (int *)&D_80162978[battle_task_start(magikal_flip_task)];
    battle_queue_tim(magikal_tim, 0, 0, 0);
    battle_task_start(magikal_begin_task);
    magikal_targets = targets;
    magikal_attacker = attacker;
    battle_sound(0x20, battle_pan_of_targets(targets), 0x9C);
}
