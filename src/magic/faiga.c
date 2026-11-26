/* MAGIC/FAIGA.BIN, Fire3: a switch table, 0x801B0030-0x801B0FC0, then its texture, models and flipbooks. Its texture
 * is queued; a flash grows on the target's hit bone (or over the targets' middle, high up), shrinking as the stage
 * blinks dark and back; from frame 3 to 36 embers fly from it, three a frame, growing; on frame 8 three rings of flame
 * turn round it, each fading in then out; the stage fogs red meanwhile and the hit lands at frame 29. Sound 0x8E panned
 * to the targets. GCC 2.6.3, ASPSX 2.21, -G0, its divides checked (--expand-div). */

#include "magic.h"

/* A flipbook as battle_draw_sprite_set draws it (battle_scene.c's BattleSpriteSet). */
typedef struct {
    unsigned char *data;
    unsigned int rgbc;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

/* A ring of flame round pos, turning by spin a frame (tilted by tilt), growing by grow a frame. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short turn, tilt, spin;
    short scale, grow;
} FaigaRing;

/* The flash: pulled toward the camera by dist, shrinking by shrink a frame; scale2 its size again from frame 4. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC[2];
    short dist;
    short scale, shrink, scale2;
} FaigaFlash;

/* The burst's run (the fog, the rings, the hit) and the embers' (thrown within radius, base growing by grow a frame);
 * an ember itself (size). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC[3];
    short size, base, grow;
} FaigaBurst;

#define DRAW ((BattleDraw *)0x1F800000) /* the scratchpad */

extern struct {
    unsigned char r, g, b;
} D_800F5B70; /* the stage's fog colour */
extern struct {
    short v;
} D_800F5B74; /* and how far it fogs */

void RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
void battle_fade_in(int n);
void battle_fade_out(int n);

extern unsigned char faiga_tim[]; /* the texture (a TIM) */
extern unsigned char faiga_ring1_model[]; /* the first ring's model */
extern unsigned char faiga_ring_model[]; /* the other two's */
extern BattleSpriteSet faiga_flash; /* the flash */
extern BattleSpriteSet faiga_ember; /* an ember */
extern unsigned char faiga_packets0[0xC000]; /* the packets of one frame */
extern unsigned char faiga_packets1[0xC000]; /* and the other's */
extern void *faiga_packet;           /* the next free packet */
extern int *faiga_flip; /* the flip task's record: its state and frame as one */
extern unsigned int faiga_targets;             /* the targets */

void faiga_begin(int targets, int attacker);

/* Swaps the packet buffers with the frame's; ends when it's the last task running. */
void faiga_flip_task(void)
{
    faiga_packet = !D_800F8368 ? faiga_packets0 : faiga_packets1;
    if (D_80162080 < 2)
        *faiga_flip = -1;
}

void faiga_start(int targets, int attacker)
{
    faiga_begin(targets, attacker);
}

/* The first ring: fades in over 13 frames, out from frame 20; 29 frames. */
void faiga_ring1_task(void)
{
    FaigaRing *t = (FaigaRing *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    BattleDraw *d;

    rot.vx = 0;
    rot.vy = t->turn + t->tilt;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    d = DRAW;
    d->model = faiga_ring1_model;
    DRAW->flags = 8;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    if (t->frame < 13)
        DRAW->shade -= (13 - t->frame) * 9;
    else if (t->frame >= 20)
        DRAW->shade -= (t->frame - 20) * 14;
    faiga_packet = battle_draw_part(d, D_801517C0->ot, 12, faiga_packet);
    if (t->frame >= 29)
        t->state = -1;
    if (D_80062D98)
        return;
    if ((t->scale += t->grow) < 0)
        t->scale = 0x7000;
    t->turn += t->spin;
    t->frame++;
}

/* The second ring: out from frame 22; 35 frames. */
void faiga_ring2_task(void)
{
    FaigaRing *t = (FaigaRing *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    BattleDraw *d;

    rot.vx = 0;
    rot.vy = t->turn + t->tilt;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    d = DRAW;
    d->model = faiga_ring_model;
    DRAW->flags = 8;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    if (t->frame < 13)
        DRAW->shade -= (13 - t->frame) * 9;
    else if (t->frame >= 22)
        DRAW->shade -= (t->frame - 22) * 9;
    faiga_packet = battle_draw_part(d, D_801517C0->ot, 12, faiga_packet);
    if (t->frame >= 35)
        t->state = -1;
    if (D_80062D98)
        return;
    if ((t->scale += t->grow) < 0)
        t->scale = 0x7000;
    t->turn += t->spin;
    t->frame++;
}

/* The third ring: out from frame 23; 36 frames. */
void faiga_ring3_task(void)
{
    FaigaRing *t = (FaigaRing *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    BattleDraw *d;

    rot.vx = 0;
    rot.vy = t->turn + t->tilt;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    d = DRAW;
    d->model = faiga_ring_model;
    DRAW->flags = 8;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    if (t->frame < 13)
        DRAW->shade -= (13 - t->frame) * 9;
    else if (t->frame >= 23)
        DRAW->shade -= (t->frame - 23) * 9;
    faiga_packet = battle_draw_part(d, D_801517C0->ot, 12, faiga_packet);
    if (t->frame >= 36)
        t->state = -1;
    if (D_80062D98)
        return;
    if ((t->scale += t->grow) < 0)
        t->scale = 0x7000;
    t->turn += t->spin;
    t->frame++;
}

/* The burst: the rings on frame 8, the fog, the hit on frame 29; 46 frames. */
void faiga_burst_task(void)
{
    FaigaBurst *t;
    FaigaRing *r;
    int s;
    short fog;
    int i;

    if (D_80062D98)
        return;
    t = (FaigaBurst *)&D_80162978[D_8015169C];
    if (t->frame == 8) {
        s = t->size << 12;
        r = (FaigaRing *)&D_80162978[battle_task_start(faiga_ring1_task)];
        r->turn = 0;
        r->tilt = 0;
        r->spin = -0x14;
        r->pos = t->pos;
        r->scale = s / 750 >> 1;
        r->grow = s / 24000;
        r = (FaigaRing *)&D_80162978[battle_task_start(faiga_ring2_task)];
        r->turn = 0;
        r->tilt = -0x400;
        r->spin = -0x22;
        r->pos = t->pos;
        r->scale = s / 620 >> 1;
        r->grow = s / 19840;
        r = (FaigaRing *)&D_80162978[battle_task_start(faiga_ring3_task)];
        r->turn = 0;
        r->tilt = -0x400;
        r->spin = -0x1A;
        r->pos = t->pos;
        r->scale = s / 600 >> 1;
        r->grow = s / 19200;
    }
    if (t->frame < 8) {
        D_800F5B70.r = 0x20;
        D_800F5B70.b = 0;
        D_800F5B70.g = 0;
        fog = t->frame * 448;
    } else if (t->frame >= 38) {
        fog = 0xE00 - (t->frame - 38) * 597;
        if (fog < 0)
            fog = 0;
    } else
        fog = 0xE00;
    if (t->frame == 29) {
        for (i = 0; i < 10; i++)
            if (faiga_targets & 1 << i)
                battle_queue_target_hit(i);
    }
    if (t->frame >= 46) {
        fog = 0;
        D_800F5B70.r = 0;
        t->state = -1;
    }
    D_800F5B74.v = fog;
    t->frame++;
}

/* The flash: the stage blinks dark on frames 2 to 7; 12 frames. */
void faiga_flash_task(void)
{
    FaigaFlash *t = (FaigaFlash *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, t->scale, -t->dist);
    faiga_packet = battle_draw_sprite_set(&faiga_flash, D_801517C0->ot, 12, faiga_packet);
    if (t->frame >= 12)
        t->state = -1;
    if (D_80062D98)
        return;
    switch (t->frame) {
    case 2:
    case 6:
        battle_fade_in(1);
        break;
    case 3:
        battle_fade_out(2);
        break;
    case 4:
        t->scale = t->scale2;
        goto next;
    case 7:
        battle_fade_out(4);
        break;
    case 0:
    case 1:
    case 5:
    case 8:
    case 9:
    case 10:
    case 11:
        break;
    default:
        goto next;
    }
    t->scale -= t->shrink;
next:
    t->frame++;
}

/* An ember: 7 frames of its flipbook. */
void faiga_ember_task(void)
{
    FaigaBurst *t = (FaigaBurst *)&D_80162978[D_8015169C];

    faiga_ember.frame = t->frame;
    battle_place_scaled(&t->pos, t->size, -(t->size >> 2));
    faiga_packet = battle_draw_sprite_set(&faiga_ember, D_801517C0->ot, 12, faiga_packet);
    if (t->frame >= 7)
        t->state = -1;
    if (D_80062D98)
        return;
    t->frame++;
}

/* Throws three embers a frame from frame 3 to 36 within 1.5 x size of pos; 46 frames. */
void faiga_embers_task(void)
{
    FaigaBurst *t = (FaigaBurst *)&D_80162978[D_8015169C];
    FaigaBurst *e;
    int half, spread, unit, i, jitter;

    if (D_80062D98)
        return;
    if (t->frame >= 3 && t->frame < 37) {
        half = t->size;
        unit = (half << 12) / 650;
        half += half >> 1;
        spread = half * 2;
        for (i = 0; i < 3; i++) {
            e = (FaigaBurst *)&D_80162978[battle_task_start(faiga_ember_task)];
            e->pos = t->pos;
            e->pos.vx += rand() % spread - half;
            e->pos.vy += rand() % spread - half;
            e->pos.vz += rand() % spread - half;
            e->size = (t->base + (jitter = rand() % 4096 + 0x800)) * unit >> 12;
        }
        t->base += t->grow;
    }
    if (t->frame >= 46)
        t->state = -1;
    t->frame++;
}

/* Puts the flash, the burst and the embers on the one target's hit bone, or high over the targets' middle; ends. */
void faiga_setup_task(void)
{
    FaigaFlash *f;
    FaigaBurst *b;
    int i, n, first, size;

    for (n = i = 0; i < 10; i++)
        if (faiga_targets & 1 << i)
            if (++n == 1)
                first = i;
    f = (FaigaFlash *)&D_80162978[D_8015169C];
    f->state = -1;
    f = (FaigaFlash *)&D_80162978[battle_task_start(faiga_flash_task)];
    if (n == 1) {
        battle_bone_position(first, D_801518E4[first].bone[0], &f->pos);
        size = D_801518E4[first].size + 0x100;
        if (size > 0x76C)
            size = 0x76C;
    } else {
        battle_targets_middle(faiga_targets, &f->pos);
        size = 0x600;
        f->pos.vy = -0x500;
    }
    f->scale = 0x5555;
    f->shrink = 0xAAA;
    f->dist = size >> 1;
    f->scale2 = f->scale;
    b = (FaigaBurst *)&D_80162978[battle_task_start(faiga_burst_task)];
    b->pos = f->pos;
    b->size = size;
    b = (FaigaBurst *)&D_80162978[battle_task_start(faiga_embers_task)];
    b->pos = f->pos;
    b->size = size;
    b->base = 0;
    b->grow = 0x80;
}

void faiga_begin(int targets, int attacker)
{
    faiga_flip = (int *)&D_80162978[battle_task_start(faiga_flip_task)];
    battle_queue_tim(faiga_tim, 0, 0, 0);
    battle_task_start(faiga_setup_task);
    faiga_targets = targets;
    battle_sound(0x20, battle_pan_of_targets(targets), 0x8E);
}
