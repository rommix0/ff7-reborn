/* MAGIC/LGIRL.BIN: 0x801B0000-0x801B0D28, then its texture, sprites, a trail and the packet buffers to 0x801E8FC4. Over
 * the attacker a glow swells (frames 6-56); at frame 14 an orb flies off from a fixed place in an arc, growing, with a
 * trail of 6 shrinking, darkening copies (sound 0x10D); at frame 30 a sparkle on each target (sound 0x11C), at 55 the
 * hits. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's: a flipbook of sprites, battle_draw_sprite_set draws its frame. */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned char r, g, b, code;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

/* The frame the sets share: its sprites' flags (bit 0 semi-transparent). */
typedef struct {
    unsigned char count, pad;
    struct {
        unsigned char pad0, flags, pad2[18];
    } sprites[1]; /* count of them */
} LgirlFrame;

/* A trail: a ring of the last size places (points), head the next to fill, prev the last filled, prev2 the one
 * before. */
typedef struct {
    int head, tail, count, size;
    int prev, prev2;
    SVECTOR *points[8];
} LgirlTrail;

/* Every task of the file: the glow over the attacker (pos, scale); the orb, flying from base along a fixed heading at
 * speed (base.pad), bobbing by pos.pad at phase, growing by grow, its trail; a sparkle on a target, its scale swinging
 * by grow at phase. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR base;
    short scale, grow;
    short phase, dphase;
    short trail;
} LgirlTask;

int rsin(int a);
int rcos(int a);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
MATRIX *battle_place_under_camera(SVECTOR *pos, int dist, MATRIX *m);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
int battle_pan_of(SVECTOR *v);
int battle_pan_of_targets(int mask);

extern unsigned char lgirl_texture[];      /* the texture */
extern LgirlFrame lgirl_frame;           /* the sprites the sets draw */
extern BattleSpriteSet lgirl_glow;      /* the glow */
extern BattleSpriteSet lgirl_orb;      /* the orb and its trail */
extern BattleSpriteSet lgirl_sparkle;      /* the sparkle */
extern unsigned char lgirl_packets0[0xC000], lgirl_packets1[0xC000]; /* the packets of the two frames */
extern POLY_FT4 *lgirl_packet;            /* the next free packet */
extern int *lgirl_flip;                 /* the flip task's record: ended by a word store */
extern unsigned int lgirl_targets;                  /* the targets */
extern int lgirl_attacker;                  /* the attacker */
extern SVECTOR lgirl_above;              /* 800 over the attacker's bone 0 */
extern LgirlTrail lgirl_trail[];         /* the orb's trail */
extern SVECTOR lgirl_trail_places[][8];         /* its places */

void lgirl_begin(int targets, int attacker);

/* Picks the frame's packet buffer; ends when it's the last task running. */
void lgirl_flip_task(void)
{
    lgirl_packet = (POLY_FT4 *)(!D_800F8368 ? lgirl_packets0 : lgirl_packets1);
    if (D_80162080 < 2)
        *lgirl_flip = -1;
}

int lgirl_start(int targets, int attacker)
{
    lgirl_begin(targets, attacker);
    return 0;
}

/* Adds a place to the trail, dropping the oldest once it's full. */
void lgirl_trail_add(LgirlTrail *r, SVECTOR *p)
{
    int head, tail, count, size, last;

    tail = r->tail;
    last = r->head;
    count = r->count;
    r->prev2 = r->prev;
    size = r->size;
    r->prev = last;
    head = last;
    r->points[head] = p;
    head++;
    count++;
    if (head >= size)
        head = 0;
    if (count >= size)
        count = size;
    if (head == tail) {
        if (++tail >= size)
            tail = 0;
        count--;
    }
    r->head = head;
    r->tail = tail;
    r->count = count;
    r->size = size;
}

void lgirl_glow_task(void)
{
    LgirlTask *t = (LgirlTask *)&D_80162978[D_8015169C];
    unsigned char grey;
    int semi, i, n;

    if (t->frame < 8) {
        lgirl_glow.code = 0x2E;
        semi = 1;
        grey = t->frame * 16;
    } else if (t->frame >= 42) {
        lgirl_glow.code = 0x2E;
        semi = 1;
        grey = 0x80 - (t->frame - 42) * 16;
    } else {
        lgirl_glow.code = 0x2C;
        semi = 0;
        grey = 0x80;
    }
    lgirl_glow.r = lgirl_glow.g = lgirl_glow.b = grey;
    n = lgirl_frame.count;
    for (i = 0; i < n; i++)
        lgirl_frame.sprites[i].flags = (lgirl_frame.sprites[i].flags & 0xFE) | semi;
    battle_place_scaled(&t->pos, t->scale, -(t->scale >> 3));
    lgirl_packet = battle_draw_sprite_set(&lgirl_glow, D_801517C0->ot, 12, lgirl_packet);
    if (t->frame >= 50)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

void lgirl_orb_task(void)
{
    LgirlTask *t = (LgirlTask *)&D_80162978[D_8015169C];
    LgirlTrail *r = &lgirl_trail[t->trail];
    SVECTOR *places = lgirl_trail_places[t->trail];
    SVECTOR rot;
    MATRIX cam, m;
    VECTOR scale;
    SVECTOR *p;
    unsigned char grey;
    int n, i, k, s, count; /* n: first the sprites' semi-transparency bit, then the trail's length */

    if (!D_80062D98) {
        places[r->head] = t->pos;
        lgirl_trail_add(r, &places[r->head]);
    }
    if (t->frame < 6) {
        lgirl_orb.code = 0x2E;
        n = 1;
        grey = t->frame * 21;
    } else if (t->frame >= 14) {
        lgirl_orb.code = 0x2E;
        n = 1;
        grey = 0x80 - (t->frame - 14) * 21;
    } else {
        lgirl_orb.code = 0x2C;
        n = 0;
        grey = 0x80;
    }
    lgirl_orb.r = lgirl_orb.g = lgirl_orb.b = grey;
    count = lgirl_frame.count;
    for (i = 0; i < count; i++)
        lgirl_frame.sprites[i].flags = (lgirl_frame.sprites[i].flags & 0xFE) | n;
    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &cam);
    battle_place_under_camera(&lgirl_above, 0, &cam);
    m = cam;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz - (t->scale >> 3);
    CompMatrix(&cam, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    lgirl_packet = battle_draw_sprite_set(&lgirl_orb, D_801517C0->ot, 12, lgirl_packet);
    if (r->count >= 2) {
        n = r->count - 1;
        i = r->prev2;
        s = t->scale;
        for (k = 1; k <= n; k++) {
            if (i < 0)
                i = r->size - 1;
            p = r->points[i];
            m = cam;
            s = s / 3 * 2;
            scale.vx = scale.vy = scale.vz = s;
            ScaleMatrix(&m, &scale);
            m.t[0] = p->vx;
            m.t[1] = p->vy;
            m.t[2] = p->vz;
            CompMatrix(&cam, &m, &m);
            SetRotMatrix(&m);
            SetTransMatrix(&m);
            i--;
            grey = grey / 3 * 2;
            lgirl_orb.r = lgirl_orb.g = lgirl_orb.b = grey;
            lgirl_packet = battle_draw_sprite_set(&lgirl_orb, D_801517C0->ot, 12, lgirl_packet);
        }
    }
    if (t->frame >= 20)
        t->state = -1;
    if (D_80062D98)
        return;
    t->base.vx -= t->base.pad * rsin(1300) >> 12;
    t->base.vy += t->base.pad * rcos(1300) >> 12;
    t->base.pad += t->base.pad >> 4;
    t->pos.vx = t->base.vx;
    t->pos.vy = t->base.vy + (t->pos.pad * rsin(t->phase) >> 12);
    t->pos.pad += t->pos.pad >> 4;
    t->scale += t->grow;
    t->phase += t->dphase;
    t->dphase -= t->dphase >> 4;
    t->frame++;
}

void lgirl_sparkle_task(void)
{
    LgirlTask *t = (LgirlTask *)&D_80162978[D_8015169C];
    unsigned char grey;

    if (t->frame >= 6)
        grey = 0x80 - (t->frame - 6) * 21;
    else
        grey = 0x80;
    lgirl_sparkle.r = lgirl_sparkle.g = lgirl_sparkle.b = grey;
    battle_place_scaled(&t->pos, t->scale, -(t->scale >> 3));
    lgirl_packet = battle_draw_sprite_set(&lgirl_sparkle, D_801517C0->ot, 12, lgirl_packet);
    if (t->frame >= 12)
        t->state = -1;
    if (D_80062D98)
        return;
    t->scale = t->grow * rsin(t->phase) >> 12;
    t->phase += t->dphase;
    t->dphase -= t->dphase / 6;
    t->frame++;
}

void lgirl_main_task(void)
{
    LgirlTask *t;
    LgirlTask *s;
    int i;

    if (D_80062D98)
        return;
    t = (LgirlTask *)&D_80162978[D_8015169C];
    if (t->frame == 6) {
        s = (LgirlTask *)&D_80162978[battle_task_start(lgirl_glow_task)];
        s->pos = lgirl_above;
        s->scale = 0xC00;
    }
    if (t->frame == 14) {
        s = (LgirlTask *)&D_80162978[battle_task_start(lgirl_orb_task)];
        s->pos.vx = 230;
        s->pos.vy = -270;
        s->pos.vz = -600;
        s->pos.pad = 200;
        s->base = s->pos;
        s->base.pad = 60;
        s->scale = s->grow = 0x199;
        s->phase = 0x800;
        s->dphase = 500;
        s->trail = 0;
        lgirl_trail[0].head = lgirl_trail[0].tail = lgirl_trail[0].count = 0;
        lgirl_trail[0].prev = -1;
        lgirl_trail[0].size = 6;
        battle_sound(0x20, battle_pan_of(&lgirl_above), 0x10D);
    }
    if (t->frame == 30) {
        for (i = 0; i < 10; i++) {
            if ((1 << i) & lgirl_targets) {
                s = (LgirlTask *)&D_80162978[battle_task_start(lgirl_sparkle_task)];
                battle_bone_position(i, D_801518E4[i].bone[0], &s->pos);
                s->scale = 0;
                s->grow = 0x4B00;
                s->phase = s->dphase = 350;
            }
        }
        battle_sound(0x20, battle_pan_of_targets(lgirl_targets), 0x11C);
    }
    if (t->frame == 55) {
        for (i = 0; i < 10; i++) {
            if ((1 << i) & lgirl_targets)
                battle_queue_target_hit(i);
        }
    }
    if (t->frame >= 60)
        t->state = -1;
    t->frame++;
}

void lgirl_begin_task(void)
{
    D_80162978[D_8015169C].t.state = -1;
    battle_bone_position(lgirl_attacker, D_801518E4[lgirl_attacker].bone[0], &lgirl_above);
    lgirl_above.vy -= 800;
    battle_task_start(lgirl_main_task);
}

void lgirl_begin(int targets, int attacker)
{
    lgirl_flip = (int *)&D_80162978[battle_task_start(lgirl_flip_task)];
    battle_queue_tim(lgirl_texture, 0, 0, 0);
    battle_task_start(lgirl_begin_task);
    lgirl_targets = targets;
    lgirl_attacker = attacker;
}
