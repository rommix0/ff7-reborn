/* MAGIC/ALTEMA.BIN, Ultima: 0x801B0000-0x801B0F54, then its texture, two models, sprite and tables, and the two packet
 * buffers. Its texture is queued, then 24 sparks burst from the screen's middle (a fixed ring, then two frames of
 * random ones), a growing sphere follows, the screen washes white in bands of lines, two rings expand while the scene
 * fades out and back, and the targets are hit on frame 78. Sounds 0x136 and 0x137. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* A sprite as battle_draw_sprite draws it (battle_scene.c's BattleSprite, its texture corner and size as bytes). */
typedef struct {
    unsigned int xy;
    unsigned char u, v, w, h;
    unsigned int rgbc;
    unsigned int tpage_clut;
} BattleSprite;

/* A spark: a sprite flying from pos at vel a frame for 15 frames, its 4 frames of animation run forward or back. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short dx, dy, dz;
    short scale;
    short pad14;
    short back;
} AltemaSpark;

/* The burst: a ring of sparks on its first frame, random ones on the next two, then the sphere and the wash. */
typedef struct {
    short state, frame;
    short pad4[9];
    short next; /* the ring's next velocity */
} AltemaBurst;

/* The sphere (scale grown by step for 20 frames) and the rings: a ring's radius grows by step and it ends past end,
 * throwing (once, if copies) a copy end behind it. */
typedef struct {
    short state, frame;
    short pad4[4];
    short scale, depth;
    short radius, step;
    short end;
    short copies;
} AltemaShape;

/* The white wash: the bands' colours before and after the turn at frame 32. */
typedef struct {
    short state, frame;
    int fade_in, fade_out;
} AltemaWash;

/* What the wash's line drawers read, in the scratchpad. */
typedef struct {
    unsigned int *ot;
    int pad4;
    POLY_G4 *packet;
    int pad[12];
    int step;  /* the bands' height, in lines */
    int count; /* bands */
    int color; /* the first band's (in) or added per band (out) */
} AltemaLines;
#define LINES ((AltemaLines *)0x1F800000)
#define DRAW ((BattleDraw *)0x1F800000)

MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
POLY_FT4 *battle_draw_sprite(BattleSprite *s, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);

extern unsigned char D_800F8380; /* 7: the scene fades */
extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72;
extern struct {
    short v;
} D_800F5B74; /* the scene's fade */

extern unsigned char altema_tim[]; /* the texture (a TIM) */
extern unsigned char altema_ring_model[]; /* the ring */
extern unsigned char altema_sphere_model[]; /* the sphere */
extern BattleSprite altema_sprite;
extern MATRIX altema_spark_matrix;
extern short altema_fade;   /* the scene's fade, 0x1000 dark */
extern unsigned short altema_ring_dx[]; /* the ring of sparks' velocities */
extern unsigned short altema_ring_dy[];
extern unsigned short altema_ring_dz[];
extern unsigned char altema_packets0[0xC000], altema_packets1[0xC000]; /* the packets of the two frames */
extern void *altema_packet; /* the next free packet */
extern int *altema_flip; /* the flip task's record: ended by a word store */
extern unsigned int altema_targets;   /* the targets */

void altema_begin(int targets, int arg);

/* Picks the frame's packet buffer; ends when it's the last task running. */
void altema_flip_task(void)
{
    altema_packet = !D_800F8368 ? altema_packets0 : altema_packets1;
    if (D_80162080 < 2)
        *altema_flip = -1;
}

void altema_start(int targets, int arg)
{
    altema_begin(targets, arg);
}

void altema_spark_task(void)
{
    AltemaSpark *s = (AltemaSpark *)&D_80162978[D_8015169C];
    int cel;

    altema_sprite.u = (cel = s->back ? (15 - s->frame) >> 2 : s->frame >> 2) << 5;
    altema_spark_matrix.m[0][0] = altema_spark_matrix.m[1][1] = s->scale;
    altema_spark_matrix.t[0] = s->pos.vx;
    altema_spark_matrix.t[1] = s->pos.vy;
    altema_spark_matrix.t[2] = s->pos.vz;
    SetRotMatrix(&altema_spark_matrix);
    SetTransMatrix(&altema_spark_matrix);
    altema_packet = battle_draw_sprite(&altema_sprite, D_801517C0->ot, 12, altema_packet);
    if (D_80062D98)
        return;
    if (++s->frame >= 15)
        s->state = -1;
    s->pos.vx += s->dx;
    s->pos.vy += s->dy;
    s->pos.vz += s->dz;
}

void altema_ring_task(void)
{
    AltemaShape *t = (AltemaShape *)&D_80162978[D_8015169C];
    AltemaShape *c;
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    int shade;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0x400;
    RotMatrix(&rot, &m);
    m.t[0] = t->radius;
    m.t[1] = -30;
    m.t[2] = t->depth;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = altema_ring_model;
    DRAW->flags = 8;
    DRAW->uv = 0;
    DRAW->shade = shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    if (t->frame >= 28)
        DRAW->shade = shade - (t->frame - 28) * 10;
    altema_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, altema_packet);
    if (t->frame >= 40)
        t->state = -1;
    if (t->radius >= t->end)
        t->state = -1;
    if (t->copies && t->state != -1 && t->radius >= 0) {
        c = (AltemaShape *)&D_80162978[battle_task_start(altema_ring_task)];
        c->frame = t->frame;
        c->scale = t->scale;
        c->depth = t->depth;
        c->radius = t->radius - t->end;
        c->step = t->step;
        c->end = t->end;
        c->copies = 1;
        t->copies = 0;
    }
    if (D_80062D98)
        return;
    t->radius += t->step;
    t->frame++;
}

void altema_sphere_task(void)
{
    AltemaShape *t = (AltemaShape *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[1] = -30;
    m.t[0] = 0;
    m.t[2] = 0x200;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = altema_sphere_model;
    DRAW->flags = 0x88;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    altema_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, altema_packet);
    if (t->frame >= 32)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame < 20)
        t->scale += t->depth;
    t->frame++;
}

/* The wash coming in: count bands of the screen's width, top down, all of one colour. */
POLY_G4 *altema_wash_in(AltemaLines *l, int frame)
{
    POLY_G4 *p;
    int y0, y1, step, i, count, color;

    y0 = 0;
    y1 = 0x13F;
    step = l->step << 16;
    p = l->packet;
    count = l->count;
    color = l->color;
    for (i = 0; i < count; i++) {
        *(int *)&p->x2 = y0;
        y0 += step;
        *(int *)&p->x3 = y1;
        y1 += step;
        *(int *)&p->x0 = y0;
        *(int *)&p->x1 = y1;
        *(int *)&p->r3 = color;
        *(int *)&p->r2 = color;
        *(int *)&p->r1 = color;
        *(int *)&p->r0 = color;
        setlen(p, 8);
        setcode(p, 0x3A);
        addPrim(&l->ot[4], p);
        p++;
    }
    return p;
}

/* The wash going out: bands from y 0x5A up and down, the first skip of each way left out, each band's colour a step
 * more than the last's. */
POLY_G4 *altema_wash_out(l, skip)
AltemaLines *l;
short skip;
{
    POLY_G4 *p;
    int y0, y1, color, step, i, count, add;

    y0 = 0x5A0000;
    y1 = 0x5A013F;
    color = 0;
    p = l->packet;
    add = l->color;
    step = l->step << 16;
    count = l->count;
    for (i = 0; i < count; i++) {
        if (i < skip) {
            y0 -= step;
            y1 -= step;
            continue;
        }
        *(int *)&p->x2 = y0;
        y0 -= step;
        *(int *)&p->x3 = y1;
        y1 -= step;
        *(int *)&p->r3 = color;
        *(int *)&p->r2 = color;
        color += add;
        *(int *)&p->x0 = y0;
        *(int *)&p->x1 = y1;
        if (color > 0xFFFFFF)
            color = 0xFFFFFF;
        *(int *)&p->r1 = color;
        *(int *)&p->r0 = color;
        setlen(p, 8);
        setcode(p, 0x3A);
        addPrim(&l->ot[4], p);
        p++;
    }
    y0 = 0x5A0000;
    y1 = 0x5A013F;
    color = 0;
    add = l->color;
    for (i = 0; i < count; i++) {
        if (i < skip) {
            y0 += step;
            y1 += step;
            continue;
        }
        *(int *)&p->x0 = y0;
        y0 += step;
        *(int *)&p->x1 = y1;
        y1 += step;
        *(int *)&p->r1 = color;
        *(int *)&p->r0 = color;
        color += add;
        *(int *)&p->x2 = y0;
        *(int *)&p->x3 = y1;
        if (color > 0xFFFFFF)
            color = 0xFFFFFF;
        *(int *)&p->r3 = color;
        *(int *)&p->r2 = color;
        setlen(p, 8);
        setcode(p, 0x3A);
        addPrim(&l->ot[4], p);
        p++;
    }
    return p;
}

void altema_wash_task(void)
{
    AltemaWash *t = (AltemaWash *)&D_80162978[D_8015169C];
    AltemaShape *c;
    int i;

    if (t->frame < 32) {
        LINES->step = 6;
        LINES->count = 30;
        LINES->ot = D_801517C0->ot;
        LINES->packet = altema_packet;
        LINES->color = t->fade_in;
        altema_packet = altema_wash_in(LINES, t->frame);
    } else {
        LINES->step = 3;
        LINES->count = 30;
        LINES->ot = D_801517C0->ot;
        LINES->packet = altema_packet;
        LINES->color = t->fade_out;
        altema_packet = altema_wash_out(LINES, t->frame - 32);
    }
    if (t->frame == 32) {
        c = (AltemaShape *)&D_80162978[battle_task_start(altema_ring_task)];
        c->scale = 0xB6;
        c->depth = 0x200;
        c->step = 10;
        c->radius = 0;
        c->end = 0x107;
        c->copies = 1;
        c = (AltemaShape *)&D_80162978[battle_task_start(altema_ring_task)];
        c->scale = 0xDA;
        c->depth = 0x228;
        c->step = 4;
        c->end = 0x13B;
        c->radius = 0;
        c->copies = 1;
        D_800F5B70 = D_800F5B71 = D_800F5B72 = 0;
        altema_fade = 0x1000;
        D_800F8380 |= 7;
    }
    if (t->frame >= 74) {
        if (t->frame == 75)
            D_800F8380 &= ~7;
        altema_fade = 0x1000 - (t->frame - 74) * 409;
        if (altema_fade < 0)
            altema_fade = 0;
    }
    if (t->frame >= 84) {
        altema_fade = 0;
        t->state = -1;
    }
    D_800F5B74.v = altema_fade;
    if (D_80062D98)
        return;
    if (t->frame == 78)
        for (i = 0; i < 10; i++)
            if (altema_targets & (1 << i))
                battle_queue_target_hit(i);
    if (t->frame < 32) {
        t->fade_in += 0x80808;
        if (t->fade_in > 0xFFFFFF)
            t->fade_in = 0xFFFFFF;
    } else {
        t->fade_out -= 0x20202;
        if (t->fade_out < 0x10101)
            t->fade_out = 0x10101;
    }
    t->frame++;
}

void altema_burst_task(void)
{
    int i, n;
    AltemaBurst *t;
    AltemaSpark *s;
    AltemaShape *c;
    AltemaWash *w;

    if (D_80062D98)
        return;
    t = (AltemaBurst *)&D_80162978[D_8015169C];
    if (t->frame <= 0) {
        n = t->next;
        for (i = 0; i < 24; i++, n++) {
            s = (AltemaSpark *)&D_80162978[battle_task_start(altema_spark_task)];
            s->pos.vy = -30;
            s->pos.vx = 0;
            s->pos.vz = 0x1000;
            s->dx = altema_ring_dx[n] * 2;
            s->dy = altema_ring_dy[n] * 2;
            s->dz = altema_ring_dz[n] * 4;
            s->scale = rand() % 0x1000 + 0x800;
            s->back = (s->scale >> 3) & 1;
        }
        t->next = n;
    } else if (t->frame < 3) {
        for (i = 0; i < 24; i++) {
            s = (AltemaSpark *)&D_80162978[battle_task_start(altema_spark_task)];
            s->pos.vy = -30;
            s->pos.vx = 0;
            s->pos.vz = 0x1000;
            s->dx = (rand() % 128 - 64) * 2;
            s->dy = (rand() % 128 - 64) * 2;
            s->dz = ((s->dx & 0xF) + 10) * 4;
            s->scale = rand() % 0x1000 + 0x800;
            s->back = (s->scale >> 3) & 1;
        }
    }
    if (t->frame >= 2) {
        s = (AltemaSpark *)&D_80162978[battle_task_start(altema_sphere_task)];
        c = (AltemaShape *)s;
        c->scale = 0;
        c->depth = 0x12;
        c->copies = 0;
        w = (AltemaWash *)&D_80162978[battle_task_start(altema_wash_task)];
        w->fade_in = 0;
        w->fade_out = 0x242424;
        t->state = -1;
    }
    t->frame++;
}

void altema_begin_task(void)
{
    D_80162978[D_8015169C].t.state = -1;
    battle_task_start(altema_burst_task);
}

void altema_begin(int targets, int arg)
{
    altema_flip = (int *)&D_80162978[battle_task_start(altema_flip_task)];
    battle_queue_tim(altema_tim, 0, 0, 0);
    battle_task_start(altema_begin_task);
    altema_targets = targets;
    battle_sound(0x21, 0x40, 0x136, 0x137);
}
