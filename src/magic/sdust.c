/* MAGIC/SDUST.BIN: 0x801B0000-0x801B35D8, then its texture, sprites, two models, a table of 256 random numbers, the
 * sprite sets, the two packet buffers and the motes' pools. Over the targets' middle, 0x10E0 up: the stage darkens
 * over 8 frames; on 8 a scatter of 24 little screen sprites twinkles for 65 frames; on 31 (sound 0x265) three clouds
 * of motes burst out and fall for 25 frames, the first kind each trailing a fan of lines; on odd frames 40-60 a burst
 * grows on the ground under them; on 54 a model sweeps up the screen; from 38 every 4th frame the next hit is queued
 * on its actor with sparks round its hit bone; the stage comes back from 72 and it ends on 80. Sound 0x128 at the
 * start. GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* libgte's single-point transform as dethper.c has it; the NATIVE forms run it on the PC's GTE. */
#ifdef NATIVE
#define gte_rtps() gte_cmd(0x180001)
#define gte_stsxy(p) (*(int *)(p) = gte_read(14))
#else
#define gte_rtps() __asm__ volatile("nop\nnop\n.word 0x4A180001")
#define gte_stsxy(p) __asm__ volatile("swc2 $14, 0(%0)" : : "r"(p) : "memory")
#endif

/* A gouraud line (libgpu's LINE_G2). */
typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char r1, g1, b1, pad;
    short x1, y1;
} SdustLine;

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    void *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* Every task of the file sees its slot this way. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short angle; /* the sweeping model's turn */
    short pad0E;
    short size;
    short grow; /* the burst's growth; the sweeping model's speed */
    short pad14[3];
    short hit; /* the clock's: the hits queued */
} SdustTask;

/* A mote of a pool: moved by vel, vel.pad its fall's pull (or, for the second kind, its turn); pos.pad the third
 * kind's turn, spin the step of a turn (for the first kind, its lines). */
typedef struct {
    short active, age;
    SVECTOR pos;
    SVECTOR vel;
    short spin;
    short scale;
} SdustMote;

/* A little screen sprite of the twinkle: kind picks its corner of the texture. */
typedef struct {
    short active, kind;
    short x, y;
    short pad8[8];
} SdustTwinkle;

/* The scratchpad as the first kind's fan of lines uses it: its points (from base, jittered), their screen places. */
typedef struct {
    int pad0[2];
    int depth; /* the ordering table's entry */
    int padC;
    SVECTOR v[24];
    SVECTOR base;
    SVECTOR jitter;
    int sxy[24];
} SdustFan;
#define FAN ((SdustFan *)0x1F800000)

/* The scratchpad as the turning motes use it. */
typedef struct {
    unsigned char pad0[0xD0];
    SVECTOR rot;
    unsigned char padD8[0x88];
    MATRIX m;
    VECTOR scale;
} SdustSpin;
#define SPIN ((SdustSpin *)0x1F800000)
#define DRAW ((BattleDraw *)0x1F800000)

MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1);
int rand(void);
int rsin(int a);
int rcos(int a);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
MATRIX *battle_place_under_camera(SVECTOR *pos, int dist, MATRIX *m);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
int battle_pan_of(SVECTOR *v);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
BattleHitRequest *battle_new_hit_request(int kind);

extern volatile int D_800F8368; /* which frame's buffers */
extern unsigned char D_800F8380; /* 7: the scene fades */
extern struct {
    unsigned char r, g, b;
} D_800F5B70; /* the stage's fog colour */
extern struct {
    short v;
} D_800F5B74; /* the scene's fade */
extern unsigned char D_801517F0[]; /* by hit: the actor */
extern unsigned short D_800D3546; /* the renderer's count of primitives drawn */

extern unsigned char sdust_tim[];   /* the texture (a TIM) */
extern unsigned char sdust_sweep_model[];   /* the sweeping model */
extern unsigned char sdust_burst_model[];   /* the burst */
extern unsigned char sdust_sections[];
extern VECTOR sdust_up;            /* up */
extern int sdust_randoms[256];          /* random numbers */
extern BattleSpriteSet sdust_sparks;   /* the sparks */
extern BattleSpriteSet sdust_mote1_set;   /* the first kind of mote */
extern BattleSpriteSet sdust_mote2_rise_set, sdust_mote2_fall_set; /* the second kind, two ways */
extern BattleSpriteSet sdust_mote3_rise_set, sdust_mote3_fall_set; /* the third kind, two ways */
extern unsigned char sdust_packets0[0x14000], sdust_packets1[0x14000]; /* the packets of the two frames */
extern void *sdust_packet;             /* the next free packet */
extern int *sdust_flip;              /* the flip task's record: ended by a word store */
extern int sdust_targets;               /* the targets */
extern SdustMote sdust_motes1[180];    /* the first kind of mote */
extern SdustMote sdust_motes2[120];    /* the second */
extern SdustMote sdust_motes3[120];    /* the third */
extern SdustTwinkle sdust_twinkles[30];  /* the twinkle */
extern int sdust_random_at;               /* the next of the random numbers */

void sdust_begin(int targets, int arg);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void sdust_flip_task(void)
{
    sdust_packet = !D_800F8368 ? sdust_packets0 : sdust_packets1;
    if (D_80162080 < 2)
        *sdust_flip = -1;
}

void *sdust_start(int targets, int arg)
{
    sdust_begin(targets, arg);
    return sdust_sections;
}

/* A spark: 3 frames of its flipbook. */
void sdust_spark_task(void)
{
    SdustTask *t = (SdustTask *)&D_80162978[D_8015169C];

    sdust_sparks.frame = t->frame;
    battle_place_scaled(&t->pos, t->size, -(t->size >> 4));
    sdust_packet = battle_draw_sprite_set(&sdust_sparks, D_801517C0->ot, 12, sdust_packet);
    if (t->frame >= 3)
        t->state = -1;
    if (D_80062D98)
        return;
    t->frame++;
}

/* A hit: 4 sparks a frame round pos, size out, for 4 frames. */
void sdust_hit_task(void)
{
    SdustTask *t, *p;
    int i, size, width, big;

    if (D_80062D98)
        return;
    big = 0xC80;
    t = (SdustTask *)&D_80162978[D_8015169C];
    size = t->size;
    width = size * 2;
    for (i = 0; i < 4; i++) {
        p = (SdustTask *)&D_80162978[battle_task_start(sdust_spark_task)];
        p->pos.vx = t->pos.vx + rand() % width - size;
        p->pos.vy = t->pos.vy + rand() % width - size;
        p->pos.vz = t->pos.vz + rand() % width - size;
        p->size = big * (rand() % 4096 + 0x800) >> 12;
    }
    if (t->frame >= 4)
        t->state = -1;
    t->frame++;
}

/* The model sweeping up the screen, turned by angle, faster each frame; 20 frames. */
void sdust_sweep_task(void)
{
    SdustTask *t = (SdustTask *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale, dir;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = t->angle;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = 0x200;
    ApplyMatrixLV(&m, &sdust_up, &dir);
    scale.vx = scale.vy = scale.vz = t->size;
    ScaleMatrix(&m, &scale);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = sdust_sweep_model;
    DRAW->flags = 0x80;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    sdust_packet = battle_draw_part(DRAW, &D_801517C0->ot[4094], 0, sdust_packet);
    if (t->frame >= 20)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->grow * dir.vx >> 12;
    t->pos.vy += t->grow * dir.vy >> 12;
    t->grow += t->grow >> 4;
    t->frame++;
}

/* A twinkle's sprite, 32 square at xy on the screen, in rgb; kind picks its corner of the texture. */
void sdust_twinkle_sprite(short *xy, int kind, int rgb)
{
    POLY_FT4 *p = sdust_packet;

    p->x0 = p->x2 = xy[0];
    p->y1 = p->y0 = xy[1];
    p->x1 = p->x3 = p->x0 + 32;
    p->y2 = p->y3 = p->y0 + 32;
    if (kind) {
        *(int *)&p->u0 = 0x78C80000;
        *(int *)&p->u1 = 0x2D001F;
        *(int *)&p->u2 = 0x1F00;
        *(int *)&p->u3 = 0x1F;
    } else {
        *(int *)&p->u0 = 0x78C80020;
        *(int *)&p->u1 = 0x2D003F;
        *(int *)&p->u2 = 0x1F20;
        *(int *)&p->u3 = 0x3F;
    }
    *(int *)&p->r0 = rgb | 0x2C000000;
    setlen(p, 9);
    addPrim(&D_801517C0->ot[4095], p);
    p++;
    sdust_packet = p;
}

/* The twinkle: 24 sprites strewn over the screen on the first frame, fading in over 8 frames and out from 57; 65
 * frames. */
void sdust_twinkle_task(void)
{
    SdustTask *t = (SdustTask *)&D_80162978[D_8015169C];
    int grey, i, k;

    if (t->frame < 8)
        grey = t->frame << 4;
    else if (t->frame < 57)
        grey = 0x80;
    else
        grey = 0x80 - ((t->frame - 57) << 4);
    i = grey << 16 | grey << 8 | grey; /* the colour, then a free sprite: one register in the game's */
    for (k = 0; k < 30; k++) {
        if (sdust_twinkles[k].active)
            sdust_twinkle_sprite(&sdust_twinkles[k].x, sdust_twinkles[k].kind, i);
    }
    if (D_80062D98)
        return;
    if (t->frame >= 65)
        t->state = -1;
    if (!t->frame) {
        for (k = 0; k < 24; k++) {
            for (i = 0; i < 30; i++)
                if (!sdust_twinkles[i].active)
                    break;
            if (i >= 30)
                break;
            sdust_twinkles[i].active = 1;
            sdust_twinkles[i].kind = sdust_random_at = (sdust_random_at + 1) & 0xFF;
            sdust_twinkles[i].x = rand() % 300;
            sdust_twinkles[i].y = rand() % 150;
        }
    }
    t->frame++;
}

/* The burst on the ground: grows, darkening from frame 4; 12 frames. */
void sdust_burst_task(void)
{
    SdustTask *t = (SdustTask *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->size;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = sdust_burst_model;
    DRAW->flags = 0x88;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    if (t->frame >= 4)
        DRAW->shade = (t->frame - 4) * 512;
    SetFarColor(0, 0, 0);
    sdust_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, sdust_packet);
    if (t->frame >= 12)
        t->state = -1;
    if (D_80062D98)
        return;
    t->size += t->grow;
    t->frame++;
}

/* A fan of lines from pos, 2n+1 points each a random 70-170 off it (alternately one way and the other) through the
 * camera, grey fading to black; the GTE gets the camera's matrix straight from its record. */
void sdust_fan(SdustFan *fan, SVECTOR *pos, int n, int grey);

#ifdef NON_MATCHING
/* Hand-written (splat flags it): the camera goes into the GTE through t8/t4-t6, not libgte's macros; C does the same. */
void sdust_fan(SdustFan *fan, SVECTOR *pos, int n, int grey)
{
    SdustLine *p;
    int i, k, r, rgb;

    gte_SetRotMatrix(&D_800FA63C.m);
    gte_SetTransMatrix(&D_800FA63C.m);
    fan->base = *pos;
    fan->v[0] = fan->base;
    k = 1;
    for (i = 0; i < n; i++) {
        sdust_random_at = (sdust_random_at + 1) & 0xFF;
        r = sdust_randoms[sdust_random_at] % 200;
        fan->jitter.vx = r - 100 > 0 ? r - 30 : r - 170;
        sdust_random_at = (sdust_random_at + 1) & 0xFF;
        r = sdust_randoms[sdust_random_at] % 200;
        fan->jitter.vy = r - 100 > 0 ? r - 30 : r - 170;
        sdust_random_at = (sdust_random_at + 1) & 0xFF;
        r = sdust_randoms[sdust_random_at] % 200;
        fan->jitter.vz = r - 100 > 0 ? r - 30 : r - 170;
        gte_ldv0(&fan->v[k - 1]);
        gte_rtps();
        fan->v[k].vx = fan->base.vx + fan->jitter.vx;
        fan->v[k].vy = fan->base.vy + fan->jitter.vy;
        fan->v[k].vz = fan->base.vz + fan->jitter.vz;
        gte_stsxy(&fan->sxy[k - 1]);
        k++;
        gte_ldv0(&fan->v[k - 1]);
        gte_rtps();
        fan->v[k].vx = fan->base.vx - fan->jitter.vx;
        fan->v[k].vy = fan->base.vy - fan->jitter.vy;
        fan->v[k].vz = fan->base.vz - fan->jitter.vz;
        gte_stsxy(&fan->sxy[k - 1]);
        k++;
    }
    gte_ldv0(&fan->v[k - 1]);
    gte_rtps();
    gte_stsxy(&fan->sxy[k - 1]);
    p = sdust_packet;
    rgb = (grey & 0xFF) << 16 | (grey & 0xFF) << 8 | (grey & 0xFF) | 0x52000000;
    for (k = 1; k <= n * 2; k++) {
        *(int *)&p->x0 = fan->sxy[0];
        *(int *)&p->r0 = rgb;
        *(int *)&p->r1 = 0;
        setlen(p, 4);
        *(int *)&p->x1 = fan->sxy[k];
        addPrim(&D_801517C0->ot[fan->depth], p);
        D_800D3546++;
        p++;
    }
    sdust_packet = p;
}
#else
INCLUDE_ASM("asm/magic/sdust/nonmatchings/sdust", sdust_fan);
#endif

/* The first kind of mote: up to 8 a frame for 25 frames (fewer as it goes) thrown out of a ring round pos, falling
 * and fading, each with its fan of lines; 55 frames. */
void sdust_mote1_task(void)
{
    SdustTask *t = (SdustTask *)&D_80162978[D_8015169C];
    SdustFan *fan = FAN;
    int i, k, n, a, r, big; /* a: the angle, then the size (one register in the game's) */

    for (i = 0; i < 180; i++) {
        if (!sdust_motes1[i].active)
            continue;
        sdust_mote1_set.r = sdust_mote1_set.g = sdust_mote1_set.b = 0x80 - ((unsigned char)sdust_motes1[i].age << 2);
        fan->depth = battle_place_scaled(&sdust_motes1[i].pos, sdust_motes1[i].scale, -(sdust_motes1[i].scale >> 3))->t[2] >> 4;
        sdust_packet = battle_draw_sprite_set(&sdust_mote1_set, D_801517C0->ot, 12, sdust_packet);
        sdust_fan(fan, &sdust_motes1[i].pos, sdust_motes1[i].spin, sdust_mote1_set.r);
        if (D_80062D98)
            continue;
        sdust_motes1[i].pos.vx += sdust_motes1[i].vel.vx;
        sdust_motes1[i].pos.vy += sdust_motes1[i].vel.vy;
        sdust_motes1[i].pos.vz += sdust_motes1[i].vel.vz;
        sdust_motes1[i].vel.vy += sdust_motes1[i].vel.pad;
        if (sdust_motes1[i].vel.vy < 0)
            sdust_motes1[i].vel.vy = 0;
        else
            sdust_motes1[i].vel.pad -= 1;
        if (sdust_motes1[i].pos.vy > 0 || sdust_motes1[i].age >= 31)
            sdust_motes1[i].active = 0;
        sdust_motes1[i].age++;
    }
    if (D_80062D98)
        return;
    if (t->frame >= 55)
        t->state = -1;
    if (t->frame < 25) {
        n = 8 - (t->frame >> 1);
        if (n < 4)
            n = 4;
        big = 0xF33;
        for (k = 0; k < n; k++) {
            for (i = 0; i < 180; i++)
                if (!sdust_motes1[i].active)
                    break;
            if (i >= 180)
                break;
            sdust_motes1[i].active = 1;
            sdust_motes1[i].age = 0;
            a = rand() % 4096;
            r = rand() % 180 + 80;
            sdust_motes1[i].pos.vx = t->pos.vx + (rcos(a) * r >> 12);
            sdust_motes1[i].pos.vy = t->pos.vy;
            sdust_motes1[i].pos.vz = t->pos.vz + (rsin(a) * r >> 12);
            r = rand() % 80 + 50;
            sdust_motes1[i].vel.vx = rcos(a) * r >> 12;
            sdust_motes1[i].vel.vy = rand() % 110 + 220;
            sdust_motes1[i].vel.vz = rsin(a) * r >> 12;
            sdust_motes1[i].vel.pad = -(rand() % 4 + 4);
            sdust_motes1[i].spin = rand() % 5 + 3;
            a = rand() % 4096 - (t->frame * 10 - 0x500) * 2; /* this shape: the game's adds the constant last */
            sdust_motes1[i].scale = big * a >> 12;
        }
    }
    t->frame++;
}

/* The second kind of mote, turning as it flies: up to 6 a frame for 25 frames thrown up out of a ring round pos,
 * fading from 16; 55 frames. */
void sdust_mote2_rise_task(void)
{
    SdustTask *t = (SdustTask *)&D_80162978[D_8015169C];
    SdustSpin *w = SPIN;
    int i, k, n, a, r, big; /* a: the angle, then the size (one register in the game's) */

    SPIN->rot.vx = 0;
    SPIN->rot.vy = 0;
    SPIN->rot.vz = 0;
    for (i = 0; i < 120; i++) {
        if (!sdust_motes2[i].active)
            continue;
        if (sdust_motes2[i].age >= 16)
            sdust_mote2_rise_set.r = sdust_mote2_rise_set.g = sdust_mote2_rise_set.b = 0x80 - ((sdust_motes2[i].age - 16) << 3);
        else
            sdust_mote2_rise_set.r = sdust_mote2_rise_set.g = sdust_mote2_rise_set.b = 0x80;
        w->rot.vz = sdust_motes2[i].vel.pad;
        RotMatrix(&w->rot, &w->m);
        w->scale.vx = w->scale.vy = w->scale.vz = sdust_motes2[i].scale;
        ScaleMatrix(&w->m, &w->scale);
        battle_place_under_camera(&sdust_motes2[i].pos, -(sdust_motes2[i].scale >> 3), &w->m);
        SetRotMatrix(&w->m);
        SetTransMatrix(&w->m);
        sdust_packet = battle_draw_sprite_set(&sdust_mote2_rise_set, D_801517C0->ot, 12, sdust_packet);
        if (D_80062D98)
            continue;
        sdust_motes2[i].pos.vx += sdust_motes2[i].vel.vx;
        sdust_motes2[i].pos.vy += sdust_motes2[i].vel.vy;
        sdust_motes2[i].pos.vz += sdust_motes2[i].vel.vz;
        sdust_motes2[i].vel.pad += sdust_motes2[i].spin;
        if (sdust_motes2[i].pos.vy > 0 || sdust_motes2[i].age >= 31)
            sdust_motes2[i].active = 0;
        sdust_motes2[i].age++;
    }
    if (D_80062D98)
        return;
    if (t->frame >= 55)
        t->state = -1;
    if (t->frame < 25) {
        n = 6 - (t->frame >> 1);
        if (n < 3)
            n = 3;
        big = 0x10E0;
        for (k = 0; k < n; k++) {
            for (i = 0; i < 120; i++)
                if (!sdust_motes2[i].active)
                    break;
            if (i >= 120)
                break;
            sdust_motes2[i].active = 1;
            sdust_motes2[i].age = 0;
            a = rand() % 4096;
            r = rand() % 180 + 80;
            sdust_motes2[i].pos.vx = t->pos.vx + (rcos(a) * r >> 12);
            sdust_motes2[i].pos.vy = t->pos.vy + r;
            sdust_motes2[i].pos.vz = t->pos.vz + (rsin(a) * r >> 12);
            r = rand() % 110 + 90;
            sdust_motes2[i].vel.vx = rcos(a) * r >> 12;
            sdust_motes2[i].vel.vy = rand() % 170 + 130;
            sdust_motes2[i].vel.vz = rsin(a) * r >> 12;
            sdust_motes2[i].vel.pad = sdust_random_at = (sdust_random_at + 1) & 0xFF;
            sdust_motes2[i].spin = rand() % 220 + 150;
            if (sdust_motes2[i].vel.pad & 1)
                sdust_motes2[i].spin = -sdust_motes2[i].spin;
            a = rand() % 5120 - (t->frame * 2 - 0x400) * 2; /* this shape: the game's adds the constant last */
            sdust_motes2[i].scale = big * a >> 12;
        }
    }
    t->frame++;
}

/* The second kind again, falling: up to 6 a frame for 25 frames, fading from 16; 55 frames. */
void sdust_mote2_fall_task(void)
{
    SdustTask *t = (SdustTask *)&D_80162978[D_8015169C];
    SdustSpin *w = SPIN;
    int i, k, n, a, r, big; /* a: the angle, then the size (one register in the game's) */

    SPIN->rot.vx = 0;
    SPIN->rot.vy = 0;
    SPIN->rot.vz = 0;
    for (i = 0; i < 120; i++) {
        if (!sdust_motes2[i].active)
            continue;
        if (sdust_motes2[i].age >= 16)
            sdust_mote2_fall_set.r = sdust_mote2_fall_set.g = sdust_mote2_fall_set.b = 0x80 - ((sdust_motes2[i].age - 16) << 3);
        else
            sdust_mote2_fall_set.r = sdust_mote2_fall_set.g = sdust_mote2_fall_set.b = 0x80;
        w->rot.vz = sdust_motes2[i].pos.pad;
        RotMatrix(&w->rot, &w->m);
        w->scale.vx = w->scale.vy = w->scale.vz = sdust_motes2[i].scale;
        ScaleMatrix(&w->m, &w->scale);
        battle_place_under_camera(&sdust_motes2[i].pos, -(sdust_motes2[i].scale >> 3), &w->m);
        SetRotMatrix(&w->m);
        SetTransMatrix(&w->m);
        sdust_packet = battle_draw_sprite_set(&sdust_mote2_fall_set, D_801517C0->ot, 12, sdust_packet);
        if (D_80062D98)
            continue;
        sdust_motes2[i].pos.vx += sdust_motes2[i].vel.vx;
        sdust_motes2[i].pos.vy += sdust_motes2[i].vel.vy;
        sdust_motes2[i].pos.vz += sdust_motes2[i].vel.vz;
        sdust_motes2[i].vel.vy += sdust_motes2[i].vel.pad;
        sdust_motes2[i].pos.pad += sdust_motes2[i].spin;
        if (sdust_motes2[i].vel.vy < 0)
            sdust_motes2[i].vel.vy = 0;
        else
            sdust_motes2[i].vel.pad -= 1;
        if (sdust_motes2[i].pos.vy > 0 || sdust_motes2[i].age >= 31)
            sdust_motes2[i].active = 0;
        sdust_motes2[i].age++;
    }
    if (D_80062D98)
        return;
    if (t->frame >= 55)
        t->state = -1;
    if (t->frame < 25) {
        n = 6 - (t->frame >> 1);
        if (n < 3)
            n = 3;
        big = 0x10E0;
        for (k = 0; k < n; k++) {
            for (i = 0; i < 120; i++)
                if (!sdust_motes2[i].active)
                    break;
            if (i >= 120)
                break;
            sdust_motes2[i].active = 1;
            sdust_motes2[i].age = 0;
            a = rand() % 4096;
            r = rand() % 180 + 80;
            sdust_motes2[i].pos.vx = t->pos.vx + (rcos(a) * r >> 12);
            sdust_motes2[i].pos.vy = t->pos.vy + r;
            sdust_motes2[i].pos.vz = t->pos.vz + (rsin(a) * r >> 12);
            sdust_motes2[i].pos.pad = sdust_random_at = (sdust_random_at + 1) & 0xFF;
            r = rand() % 85 + 50;
            sdust_motes2[i].vel.vx = rcos(a) * r >> 12;
            sdust_motes2[i].vel.vy = rand() % 130 + 200;
            sdust_motes2[i].vel.vz = rsin(a) * r >> 12;
            sdust_motes2[i].vel.pad = -(rand() % 4 + 4);
            sdust_motes2[i].spin = rand() % 220 + 150;
            if (sdust_motes2[i].pos.pad & 1)
                sdust_motes2[i].spin = -sdust_motes2[i].spin;
            a = rand() % 5120 - (t->frame * 2 - 0x400) * 2; /* this shape: the game's adds the constant last */
            sdust_motes2[i].scale = big * a >> 12;
        }
    }
    t->frame++;
}

/* The third kind of mote, rising and fading: up to 6 a frame for 25 frames; 55 frames. */
void sdust_mote3_rise_task(void)
{
    SdustTask *t = (SdustTask *)&D_80162978[D_8015169C];
    int i, k, n, a, r, big; /* a: the angle, then the size (one register in the game's) */

    for (i = 0; i < 120; i++) {
        if (!sdust_motes3[i].active)
            continue;
        sdust_mote3_rise_set.r = sdust_mote3_rise_set.g = sdust_mote3_rise_set.b = 0x80 - ((unsigned char)sdust_motes3[i].age << 2);
        battle_place_scaled(&sdust_motes3[i].pos, sdust_motes3[i].scale, -(sdust_motes3[i].scale >> 3));
        sdust_packet = battle_draw_sprite_set(&sdust_mote3_rise_set, D_801517C0->ot, 12, sdust_packet);
        if (D_80062D98)
            continue;
        sdust_motes3[i].pos.vx += sdust_motes3[i].vel.vx;
        sdust_motes3[i].pos.vy += sdust_motes3[i].vel.vy;
        sdust_motes3[i].pos.vz += sdust_motes3[i].vel.vz;
        if (sdust_motes3[i].pos.vy > 0 || sdust_motes3[i].age >= 31)
            sdust_motes3[i].active = 0;
        sdust_motes3[i].age++;
    }
    if (D_80062D98)
        return;
    if (t->frame >= 55)
        t->state = -1;
    if (t->frame < 25) {
        n = 6 - (t->frame >> 1);
        if (n < 3)
            n = 3;
        big = 0x1400;
        for (k = 0; k < n; k++) {
            for (i = 0; i < 120; i++)
                if (!sdust_motes3[i].active)
                    break;
            if (i >= 120)
                break;
            sdust_motes3[i].active = 1;
            sdust_motes3[i].age = 0;
            a = rand() % 4096;
            r = rand() % 180 + 80;
            sdust_motes3[i].pos.vx = t->pos.vx + (rcos(a) * r >> 12);
            sdust_motes3[i].pos.vy = t->pos.vy + r;
            sdust_motes3[i].pos.vz = t->pos.vz + (rsin(a) * r >> 12);
            r = rand() % 110 + 90;
            sdust_motes3[i].vel.vx = rcos(a) * r >> 12;
            sdust_motes3[i].vel.vy = rand() % 180 + 120;
            sdust_motes3[i].vel.vz = rsin(a) * r >> 12;
            a = rand() % 4608 + 0xA00;
            sdust_motes3[i].scale = big * a >> 12;
        }
    }
    t->frame++;
}

/* The third kind again, falling: up to 6 a frame for 25 frames; 55 frames. */
void sdust_mote3_fall_task(void)
{
    SdustTask *t = (SdustTask *)&D_80162978[D_8015169C];
    int i, k, n, a, r, big; /* a: the angle, then the size (one register in the game's) */

    for (i = 0; i < 120; i++) {
        if (!sdust_motes3[i].active)
            continue;
        sdust_mote3_fall_set.r = sdust_mote3_fall_set.g = sdust_mote3_fall_set.b = 0x80 - ((unsigned char)sdust_motes3[i].age << 2);
        battle_place_scaled(&sdust_motes3[i].pos, sdust_motes3[i].scale, -(sdust_motes3[i].scale >> 3));
        sdust_packet = battle_draw_sprite_set(&sdust_mote3_fall_set, D_801517C0->ot, 12, sdust_packet);
        if (D_80062D98)
            continue;
        sdust_motes3[i].pos.vx += sdust_motes3[i].vel.vx;
        sdust_motes3[i].pos.vy += sdust_motes3[i].vel.vy;
        sdust_motes3[i].pos.vz += sdust_motes3[i].vel.vz;
        sdust_motes3[i].vel.vy += sdust_motes3[i].vel.pad;
        if (sdust_motes3[i].vel.vy < 0)
            sdust_motes3[i].vel.vy = 0;
        else
            sdust_motes3[i].vel.pad -= 1;
        if (sdust_motes3[i].pos.vy > 0 || sdust_motes3[i].age >= 31)
            sdust_motes3[i].active = 0;
        sdust_motes3[i].age++;
    }
    if (D_80062D98)
        return;
    if (t->frame >= 55)
        t->state = -1;
    if (t->frame < 25) {
        n = 6 - (t->frame >> 1);
        if (n < 3)
            n = 3;
        big = 0x1400;
        for (k = 0; k < n; k++) {
            for (i = 0; i < 120; i++)
                if (!sdust_motes3[i].active)
                    break;
            if (i >= 120)
                break;
            sdust_motes3[i].active = 1;
            sdust_motes3[i].age = 0;
            a = rand() % 4096;
            r = rand() % 180 + 80;
            sdust_motes3[i].pos.vx = t->pos.vx + (rcos(a) * r >> 12);
            sdust_motes3[i].pos.vy = t->pos.vy + r;
            sdust_motes3[i].pos.vz = t->pos.vz + (rsin(a) * r >> 12);
            r = rand() % 90 + 50;
            sdust_motes3[i].vel.vx = rcos(a) * r >> 12;
            sdust_motes3[i].vel.vy = rand() % 130 + 200;
            sdust_motes3[i].vel.vz = rsin(a) * r >> 12;
            sdust_motes3[i].vel.pad = -(rand() % 4 + 4);
            a = rand() % 4096 + 0x800;
            sdust_motes3[i].scale = big * a >> 12;
        }
    }
    t->frame++;
}

/* 70 full-width bands down the screen from y, dy high, brightening by step to 0xE0 grey (those below line 170 are
 * skipped): nothing calls it. */
void sdust_bands_unused(int step, int y, int dy)
{
    POLY_G4 *p = sdust_packet;
    int rgb = 0;
    int i, top, right;

    top = y << 16;
    right = top + 319;
    dy <<= 16;
    for (i = 0; i < 70; i++) {
        *(int *)&p->x0 = top;
        top += dy;
        *(int *)&p->x1 = right;
        right += dy;
        if ((top & 0xFFFF0000) > 0xAA0000) {
            rgb += step;
            continue;
        }
        *(int *)&p->r1 = rgb;
        *(int *)&p->r0 = rgb;
        rgb += step;
        *(int *)&p->x2 = top;
        *(int *)&p->x3 = right;
        if (rgb > 0xE0E0E0)
            rgb = 0xE0E0E0;
        setlen(p, 8);
        *(int *)&p->r3 = rgb;
        *(int *)&p->r2 = rgb;
        setcode(p, 0x38);
        addPrim(&D_801517C0->ot[4095], p);
        p++;
    }
    sdust_packet = p;
}

/* The screen in grey, as 42 bands 4 high: nothing calls it. */
void sdust_grey_unused(int grey)
{
    POLY_G4 *p = sdust_packet;
    int top = 0, right = 319, dy = 0x40000;
    int rgb = grey << 16 | grey << 8 | grey;
    int i;

    for (i = 0; i < 42; i++) {
        *(int *)&p->x0 = top;
        top += dy;
        *(int *)&p->x1 = right;
        right += dy;
        *(int *)&p->x2 = top;
        *(int *)&p->x3 = right;
        *(int *)&p->r3 = rgb;
        *(int *)&p->r2 = rgb;
        *(int *)&p->r1 = rgb;
        *(int *)&p->r0 = rgb;
        setlen(p, 8);
        setcode(p, 0x38);
        addPrim(&D_801517C0->ot[4095], p);
        p++;
    }
    sdust_packet = p;
}

/* The effect's clock, 80 frames: the dark over 8 frames, the twinkle on 8, the motes on 31, the bursts on odd
 * frames 40-60, the sweep on 54, a hit every 4th frame from 38 while there are any, the light back from 72. */
void sdust_main_task(void)
{
    BattleTask *tasks = D_80162978;
    SdustTask *t = (SdustTask *)&tasks[D_8015169C];
    SdustTask *p;
    int fade, size, width, k; /* k: the burst's growth, then the hit's actor (one register in the game's) */
    BattleHitRequest *r;

    if (D_80062D98)
        return;
    if (t->frame == 31) {
        p = (SdustTask *)&tasks[battle_task_start(sdust_mote1_task)];
        p->pos = t->pos;
        battle_sound(0x29, battle_pan_of(&t->pos), 0x265);
    }
    if (t->frame == 31) {
        p = (SdustTask *)&tasks[battle_task_start(sdust_mote2_fall_task)];
        p->pos = t->pos;
    }
    if (t->frame == 31) {
        p = (SdustTask *)&tasks[battle_task_start(sdust_mote3_fall_task)];
        p->pos = t->pos;
    }
    if (t->frame == 8)
        ((SdustTask *)&D_80162978[battle_task_start(sdust_twinkle_task)])->pos = t->pos;
    if (t->frame == 54) {
        p = (SdustTask *)&D_80162978[battle_task_start(sdust_sweep_task)];
        p->pos.vx = 0xAA;
        p->pos.vy = -0x50;
        p->angle = -0x4D2;
        p->size = 0x28F;
        p->grow = 0x10;
    }
    if (t->frame >= 40 && t->frame < 61 && t->frame & 1) {
        size = t->size;
        width = size * 2;
        p = (SdustTask *)&D_80162978[battle_task_start(sdust_burst_task)];
        p->pos.vx = t->pos.vx + rand() % width - size;
        p->pos.vy = 0;
        p->pos.vz = t->pos.vz + rand() % width - size;
        size = 0x1174;
        k = rand() % 2560 + 0x800;
        p->size = 0;
        p->grow = (k * size >> 12) / 6;
    }
    if (t->frame < 8) {
        D_800F5B70.r = D_800F5B70.g = D_800F5B70.b = 0;
        fade = t->frame << 9;
    } else if (t->frame >= 72) {
        D_800F8380 &= 0xF8;
        fade = 0x1000 - ((t->frame - 72) << 9);
    } else {
        D_800F8380 |= 7;
        fade = 0x1000;
    }
    if (t->frame >= 38 && !(t->frame % 4)) {
        k = D_801517F0[t->hit];
        if (k != 0xFF) {
            r = battle_new_hit_request(10);
            r->actor = k;
            r->x10 = t->hit;
            t->hit++;
            p = (SdustTask *)&D_80162978[battle_task_start(sdust_hit_task)];
            battle_bone_position(k, D_801518E4[k].bone[0], &p->pos);
            p->size = D_801518E4[k].size;
        }
    }
    if (t->frame >= 80) {
        fade = 0;
        D_800F5B70.r = D_800F5B70.g = D_800F5B70.b = 0;
        t->state = -1;
        battle_sound(0x28, battle_pan_of(&t->pos), 0);
    }
    D_800F5B74.v = fade;
    t->frame++;
}

/* Starts the clock over the targets' middle, high up, empties the pools and picks where in the random numbers to
 * start; then ends. */
void sdust_begin_task(void)
{
    BattleTask *tasks;
    SdustTask *t;
    int i, j;

    D_80162978[D_8015169C].t.state = -1;
    tasks = D_80162978;
    t = (SdustTask *)&tasks[battle_task_start(sdust_main_task)];
    battle_targets_middle(sdust_targets, &t->pos);
    t->pos.vy = -0x10E0;
    t->size = 0x900;
    t->hit = 0;
    /* by byte offset: the game's loops keep no count */
    for (i = 179 * sizeof(SdustMote); i >= 0; i -= sizeof(SdustMote))
        ((SdustMote *)((char *)sdust_motes1 + i))->active = 0;
    for (j = 119 * sizeof(SdustMote); j >= 0; j -= sizeof(SdustMote))
        ((SdustMote *)((char *)sdust_motes2 + j))->active = 0;
    for (j = 119 * sizeof(SdustMote); j >= 0; j -= sizeof(SdustMote))
        ((SdustMote *)((char *)sdust_motes3 + j))->active = 0;
    for (j = 29 * sizeof(SdustTwinkle); j >= 0; j -= sizeof(SdustTwinkle))
        ((SdustTwinkle *)((char *)sdust_twinkles + j))->active = 0;
    sdust_random_at = rand() % 256;
    battle_sound(0x28, battle_pan_of(&t->pos), 0x128);
}

void sdust_begin(int targets, int arg)
{
    sdust_flip = (int *)&D_80162978[battle_task_start(sdust_flip_task)];
    battle_queue_tim(sdust_tim, 0, 0, 0);
    battle_task_start(sdust_begin_task);
    sdust_targets = targets;
}
