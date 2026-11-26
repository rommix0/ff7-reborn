/* MAGIC/DAISENP.BIN, a whirlwind: 0x801B0000-0x801B0ED8, then its texture, two sprite sets and the packet buffers.
 * A whirlwind stands at the targets' middle (or, the second entry, sets off from one side of it and crosses to the
 * other, weaving) for 60 frames: each frame dust rises round it (4 or 5 grains, each pulled to the wind's foot for 11
 * frames) and 3 sprites spiral up it; the stage fades meanwhile and the targets are hit at frame 55. Sound 0x16A
 * panned to the targets. GCC 2.6.3, ASPSX 2.21 with --expand-div (its divides by a variable check), -G0. */

#include "magic.h"

typedef struct {
    unsigned char *data;
    unsigned int rgbc;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the stage's fade colour */
extern short D_800F5B74; /* and how far it fades */

void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int SquareRoot0(int a);
int rsin(int a);
int rand(void);

/* The wind: where it stands, the dust's spread round it (a square range wide, centred), its sprites' size, and, crossing,
 * how far it weaves (angle stepping by weave) and how far it goes a frame. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short angle, weave;
    short spread, range;
    short size;
    short pad16;
    short step;
} DaisenpWind;

/* A sprite circling the wind's axis at radius (growing by grow, itself growing), rising by rise, turning by spin. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short angle, spin;
    short scale, radius;
    short rise, grow;
} DaisenpSwirl;

/* A frame's dust: its first grain in the ring. */
typedef struct {
    short state, frame;
    short pad4[10];
    short first;
} DaisenpDust;

extern unsigned char daisenp_tim[]; /* the texture */
extern BattleSpriteSet daisenp_swirl_set; /* the swirling sprite */
extern BattleSpriteSet daisenp_dust_set; /* a grain of dust */
extern unsigned char daisenp_packets0[0xC000], daisenp_packets1[0xC000]; /* the packets of the two frames */
extern void *daisenp_packet; /* the next free packet */
extern int *daisenp_flip; /* the packet task's record: -1 into its first word ends it */
extern int daisenp_crossing; /* crossing */
extern int daisenp_targets; /* the targets */
extern int daisenp_next_grain; /* the next grain */
extern SVECTOR daisenp_grains[311]; /* the dust, a ring; pad its scale */
extern SVECTOR daisenp_foot; /* the wind's foot */
extern SVECTOR daisenp_line; /* crossing, the line it weaves about */
extern VECTOR daisenp_dir; /* the way it crosses, unit */
extern VECTOR daisenp_side; /* square to that */
extern VECTOR daisenp_step; /* a frame's step along it */

void daisenp_wind_task(void);
void daisenp_wind_start_task(void);
void daisenp_begin(int targets, int attacker);

/* Points at this frame's packets; ends when it's the last task running. */
void daisenp_flip_task(void)
{
    daisenp_packet = !D_800F8368 ? daisenp_packets0 : daisenp_packets1;
    if (D_80162080 < 2)
        *daisenp_flip = -1;
}

void daisenp_start(int targets, int attacker)
{
    daisenp_crossing = 0;
    daisenp_begin(targets, attacker);
}

void daisenp_start_crossing(int targets, int attacker)
{
    daisenp_crossing = 1;
    daisenp_begin(targets, attacker);
}

void daisenp_swirl_task(void)
{
    DaisenpSwirl *t = (DaisenpSwirl *)&D_80162978[D_8015169C];
    SVECTOR rot, v;
    MATRIX m;

    daisenp_swirl_set.frame = t->frame;
    rot.vx = 0;
    rot.vy = t->angle;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    v.vx = t->radius;
    v.vy = 0;
    v.vz = 0;
    ApplyMatrixSV(&m, &v, &v);
    v.vx += t->pos.vx;
    v.vy += t->pos.vy;
    v.vz += t->pos.vz;
    battle_place_scaled(&v, t->scale, -(t->scale >> 2));
    daisenp_packet = battle_draw_sprite_set(&daisenp_swirl_set, D_801517C0->ot, 12, daisenp_packet);
    if (t->frame >= 11)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vy += t->rise;
    t->angle -= t->spin;
    t->scale += t->scale >> 8;
    t->radius += t->grow;
    t->grow += t->grow >> 4;
    t->frame++;
}

/* Draws 4 grains from first, each drawn a step a frame to the wind's foot. */
void daisenp_dust_task(void)
{
    DaisenpDust *t = (DaisenpDust *)&D_80162978[D_8015169C];
    VECTOR d;
    int i, n, s;

    daisenp_dust_set.frame = t->frame;
    n = t->first;
    for (i = 0; i < 4; i++) {
        if (!D_80062D98) {
            d.vx = daisenp_foot.vx - daisenp_grains[n].vx;
            d.vy = daisenp_foot.vy - daisenp_grains[n].vy;
            d.vz = daisenp_foot.vz - daisenp_grains[n].vz;
            s = SquareRoot0(VectorNormal(&d, &d)) >> 5;
            daisenp_grains[n].vx += s * d.vx >> 12;
            daisenp_grains[n].vy += s * d.vy >> 12;
            daisenp_grains[n].vz += s * d.vz >> 12;
        }
        battle_place_scaled(&daisenp_grains[n], daisenp_grains[n].pad, -(daisenp_grains[n].pad >> 2));
        daisenp_packet = battle_draw_sprite_set(&daisenp_dust_set, D_801517C0->ot, 12, daisenp_packet);
        if (++n >= 311)
            n = 0;
    }
    if (t->frame >= 11)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

#ifdef NON_MATCHING
/* Register allocation and a load: the game keeps 1 << i and the weave line's address in saved registers and loads
 * the grain index whole, this C narrows it to a halfword (one instruction short). */
void daisenp_wind_task(void)
{
    DaisenpWind *t;
    DaisenpSwirl *s;
    int r, i, n, count, fade;

    if (D_80062D98)
        return;
    t = (DaisenpWind *)&D_80162978[D_8015169C];
    if (t->frame >= 2 && t->frame < 45) {
        n = daisenp_next_grain;
        count = 4;
        ((DaisenpDust *)&D_80162978[battle_task_start(daisenp_dust_task)])->first = n;
        if (daisenp_crossing)
            count = 5;
        for (i = 0; i < count; i++) {
            r = rand() % 4096 + 0x800;
            daisenp_grains[n].vx = t->pos.vx + rand() % t->range - t->spread;
            daisenp_grains[n].vy = 0;
            daisenp_grains[n].vz = t->pos.vz + rand() % t->range - t->spread;
            daisenp_grains[n].pad = t->size * r >> 12;
            if (++n >= 311)
                n = 0;
        }
        daisenp_next_grain = n;
    }
    if (t->frame >= 5 && t->frame < 50) {
        for (i = 0; i < 3; i++) {
            r = rand() % 2560 + 0xC00;
            s = (DaisenpSwirl *)&D_80162978[battle_task_start(daisenp_swirl_task)];
            s->pos = t->pos;
            s->angle = ((i + daisenp_next_grain) & 0xFFF) << 6;
            s->spin = rand() % 28 + 32;
            s->scale = t->size * r >> 12;
            if (daisenp_crossing) {
                s->radius = rand() % 110 + 32;
                s->rise = -(rand() % 220 + 400);
                s->grow = rand() % 80 + 100;
            } else {
                s->radius = rand() % 180 + 48;
                s->rise = -(rand() % 260 + 500);
                s->grow = rand() % 100 + 120;
            }
        }
    }
    if (t->frame < 8) {
        D_800F5B70 = D_800F5B71 = D_800F5B72 = 0;
        fade = t->frame << 8;
    } else if (t->frame >= 48)
        fade = 0x800 - (t->frame - 48) * 170;
    else
        fade = 0x800;
    if (t->frame == 55) {
        for (i = 0; i < 10; i++) {
            if ((1 << i) & daisenp_targets)

                battle_queue_target_hit(i);
        }
    }
    if (t->frame >= 60) {
        fade = 0;
        t->state = -1;
    }
    D_800F5B74 = fade;
    if (daisenp_crossing) {
        daisenp_line.vy = 0;
        daisenp_line.vx += daisenp_step.vx;
        daisenp_line.vz += daisenp_step.vz;
        r = (t->step << 3) * rsin(t->angle) >> 12;
        t->angle += t->weave;
        t->pos.vy = 0;
        t->pos.vx = (r * daisenp_side.vx >> 12) + daisenp_line.vx;
        t->pos.vz = (r * daisenp_side.vz >> 12) + daisenp_line.vz;
    }
    daisenp_foot = t->pos;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/daisenp/nonmatchings/daisenp", daisenp_wind_task);
#endif

/* Starts the wind at the targets' middle, or, crossing, from a random side of it to the other. */
#ifdef NON_MATCHING
/* One instruction's order: the game loads the task slots' base before shifting the new slot's index, this C after
 * (a variable divisor, as the game's, is what kept the divides from turning into multiplies). */

void daisenp_wind_start_task(void)
{
    DaisenpWind *t;
    SVECTOR a, b;
    int side;
    int step;

    D_80162978[D_8015169C].t.state = -1;
    t = (DaisenpWind *)&D_80162978[battle_task_start(daisenp_wind_task)];
    battle_targets_middle(daisenp_targets, &t->pos);
    t->pos.vy = 0;
    if (daisenp_crossing) {
        t->angle = rand() % 4096;
        side = 4032; /* a variable: the game divides by it */

        t->weave = rand() % 96 + 72;
        t->spread = 0xD80;
        t->range = 0x1B00;
        t->size = 0x2507;
        a.vx = (rand() % side - 2016) * 3;
        a.vz = (rand() % side - 2016) * 3;
        b.vx = t->pos.vx - a.vx;
        b.vy = 0;
        b.vz = t->pos.vz - a.vz;
        a.vx = t->pos.vx + a.vx;
        a.vy = 0;
        a.vz = t->pos.vz + a.vz;
        t->pos = daisenp_line = a;
        daisenp_dir.vx = b.vx - a.vx;
        daisenp_dir.vy = 0;
        daisenp_dir.vz = b.vz - a.vz;
        step = SquareRoot0(VectorNormal(&daisenp_dir, &daisenp_dir)) / 60;
        daisenp_side.vx = -daisenp_dir.vz;
        daisenp_side.vy = 0;
        daisenp_side.vz = daisenp_dir.vx;
        daisenp_step.vx = step * daisenp_dir.vx >> 12;
        daisenp_step.vy = 0;
        daisenp_step.vz = step * daisenp_dir.vz >> 12;
        t->step = step;
    } else {
        t->spread = 0x900;
        t->range = 0x1200;
        t->size = 0x1EA0;
    }
    daisenp_foot = t->pos;
}
#else
INCLUDE_ASM("asm/magic/daisenp/nonmatchings/daisenp", daisenp_wind_start_task);
#endif

void daisenp_begin(int targets, int attacker)
{
    daisenp_flip = (int *)&D_80162978[battle_task_start(daisenp_flip_task)];
    battle_queue_tim(daisenp_tim, 0, 0, 0);
    battle_task_start(daisenp_wind_start_task);
    daisenp_targets = targets;
    daisenp_next_grain = 0;
    battle_sound(0x20, battle_pan_of_targets(targets), 0x16A);
}
