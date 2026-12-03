/* MAGIC/WEP3.BIN: 0x801B0000-0x801B22F8, then its texture, models and sprites. Sparks gather at the attacker's bone 9
 * (frames 6-40), rocks burst up in front of it at 14 and shock rings spread from it at 20; from 64 to 94 a bolt every
 * other frame flies from the attacker to a point near the targets trailing a glow, stars bursting where it lands; a
 * glow swells at the attacker at 60, the camera shakes 66-110, the screen fades 20-60 and back from 122, the targets
 * are hit at 120. Sounds 0x1CF at 6, 0x78 at 44, 0x217 at 20, at the attacker. GCC 2.6.3, ASPSX 2.21 with
 * --expand-div, -G0. */

#include "magic.h"

/* The sprite sets battle_draw_sprite_set draws (battle_scene.c's). */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned int rgbc;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

/* One with its grey set byte by byte. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame;
    unsigned short clut;
} WepSprites;

POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void battle_queue_tim(void *tim, short page, short x, short y);
int battle_pan_of(SVECTOR *v);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
int rsin(int a);
int rcos(int a);
int rand(void);
int ratan2(int y, int x);
int SquareRoot12(int a);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);

extern struct {
    unsigned char r, g, b;
} D_800F5B70; /* the stage's fog colour */
extern struct {
    short v;
} D_800F5B74; /* the scene's fade */

/* A glow model swelling by step (and step by its own share each frame), or a star bursting where a bolt lands after
 * delay frames. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC[4];
    short scale, step;
    short pad18[2];
    short delay;
} WepGlow;

/* A bolt flying for 8 frames along vel, drawn as a trail of the places it was (trail: its wep3_trails). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short scale;
    short pad16;
    short trail;
} WepBolt;

/* A shock ring facing dir: its width grows 5 frames then shrinks, its length grows. */
typedef struct {
    short state, frame;
    VECTOR dir;
    short scale, step;
    short len, lstep;
} WepWave;

/* A rock thrown up spinning, growing until frame grow, after delay frames. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short rx, rspeed, rz, zspeed; /* each spin slows to 1 */
    short scale, step;
    short pad18[2];
    short delay, grow;
} WepRock;

/* A spark falling in towards the attacker. */
typedef struct {
    short state, frame;
    SVECTOR pos, vel;
    short scale;
} WepSpark;

/* Where a bolt lands; its trail slot. Also the main task: x1C the next trail slot. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC[8];
    short trail;
} WepStrike;

/* What the main task starts. */
typedef union {
    WepGlow glow;
    WepRock rock;
    WepSpark spark;
    WepStrike strike;
} WepTask;

/* A bolt's trail: a ring of the last cap places (head the next to write, tail the oldest, count how many). */
typedef struct {
    int head, tail, count, cap;
    int prev, prev2; /* the last two heads */
    SVECTOR *pos[10];
} WepTrail;

extern unsigned char wep3_texture[]; /* the texture */
extern unsigned char wep3_glow_model[]; /* the glow at the attacker */
extern unsigned char wep3_bolt_glow_model[]; /* the bolt's glow */
extern unsigned char wep3_rock_model[]; /* a rock */
extern VECTOR wep3_bolt_glow_length; /* the bolt glow model's length */
extern VECTOR wep3_ring_axis; /* the shock ring's */
extern BattleSpriteSet wep3_star; /* the star */
extern BattleSpriteSet wep3_trail_sprite; /* a bolt's trail */
extern BattleSpriteSet wep3_ring_sprite; /* the shock ring */
extern WepSprites wep3_spark; /* a spark */
extern unsigned char wep3_packets0[0xC000], wep3_packets1[0xC000]; /* the packets of the two frames */
extern void *wep3_packet; /* the next free packet */
extern int *wep3_flip; /* the packet task's record: -1 into its first word ends it */
extern int wep3_targets; /* the targets */
extern int wep3_attacker; /* the attacker */
extern SVECTOR wep3_targets_middle; /* the targets' middle */
extern SVECTOR wep3_attacker_pos; /* the attacker's bone 9; pad its size + 256 */
extern SVECTOR wep3_rocks_pos; /* where the rocks burst */
extern VECTOR wep3_dir; /* from the attacker to the targets, unit */
extern WepTrail wep3_trails[8];
extern SVECTOR wep3_trail_places[8][10]; /* the trails' places */

void wep3_begin(int targets, int attacker);

/* Points at this frame's packets; ends when it's the last task running. */
void wep3_flip_task(void)
{
    wep3_packet = !D_800F8368 ? wep3_packets0 : wep3_packets1;
    if (D_80162080 < 2)
        *wep3_flip = -1;
}

void wep3_start(int targets, int attacker)
{
    wep3_begin(targets, attacker);
}

/* The turn from a to b: their cross product, normalised into axis, and the angle between them. */
int wep3_turn_between(VECTOR *a, VECTOR *b, VECTOR *axis)
{
    int dot = (a->vx * b->vx + a->vy * b->vy + a->vz * b->vz) >> 12;
    int angle;
    VECTOR unused;

    OuterProduct12(a, b, axis);
    angle = ratan2(SquareRoot12((axis->vx * axis->vx + axis->vy * axis->vy + axis->vz * axis->vz) >> 12), dot);
    VectorNormal(axis, axis);
    return angle;
}

void wep3_axis_matrix(int angle, MATRIX *m, VECTOR *axis);

/* Two registers, as BEAM.BIN's twin: the game has y x y in t0 and 0x1000 in t1, this C the other way round. */
#ifdef NON_MATCHING
/* The matrix turning by angle round axis. */
void wep3_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
{
    int s = rsin(angle);
    int c = rcos(angle);
    int x = axis->vx, y = axis->vy, z = axis->vz;
    int xx = x * x >> 12, yy = y * y >> 12, zz = z * z >> 12;

    m->m[0][0] = xx + ((0x1000 - xx) * c >> 12);
    m->m[0][1] = ((x * y >> 12) * (0x1000 - c) >> 12) - (z * s >> 12);
    m->m[0][2] = ((x * z >> 12) * (0x1000 - c) >> 12) + (y * s >> 12);
    m->m[1][0] = ((x * y >> 12) * (0x1000 - c) >> 12) + (z * s >> 12);
    m->m[1][1] = yy + ((0x1000 - yy) * c >> 12);
    m->m[1][2] = ((y * z >> 12) * (0x1000 - c) >> 12) - (x * s >> 12);
    m->m[2][0] = ((x * z >> 12) * (0x1000 - c) >> 12) - (y * s >> 12);
    m->m[2][1] = ((y * z >> 12) * (0x1000 - c) >> 12) + (x * s >> 12);
    m->m[2][2] = zz + ((0x1000 - zz) * c >> 12);
}
#else
INCLUDE_ASM("asm/magic/wep3/nonmatchings/wep3", wep3_axis_matrix);
#endif

/* Moves p onto the plane through o with normal n. */
void wep3_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
{
    VECTOR d;
    int dot;

    d.vx = p->vx - o->vx;
    d.vy = p->vy - o->vy;
    d.vz = p->vz - o->vz;
    dot = (n->vx * d.vx + n->vy * d.vy + n->vz * d.vz) >> 12;
    p->vx -= dot * n->vx >> 12;
    p->vy -= dot * n->vy >> 12;
    p->vz -= dot * n->vz >> 12;
}

/* How far below a, along up, the plane through b with normal n is. */
short wep3_plane_drop(SVECTOR *a, SVECTOR *b, VECTOR *n)
{
    VECTOR up;
    int da, db, d;

    up.vx = 0;
    up.vy = -0x1000;
    up.vz = 0;
    da = a->vx * n->vx + a->vy * n->vy + a->vz * n->vz;
    db = b->vx * n->vx + b->vy * n->vy + b->vz * n->vz;
    d = (up.vx * n->vx + up.vy * n->vy + up.vz * n->vz) >> 12;
    return (db - da) / d;
}

/* Puts p at the trail's head, dropping the oldest once it's full. */
void wep3_trail_push(WepTrail *r, SVECTOR *p)
{
    int head = r->head, tail = r->tail, count = r->count, cap = r->cap;
    int i;

    r->prev2 = r->prev;
    r->prev = head;
    i = head;
    r->pos[i] = p;
    i++;
    count++;
    if (i >= cap)
        i = 0;
    if (count >= cap)
        count = cap;
    if (i == tail) {
        tail++;
        count--;
        if (tail >= cap)
            tail = 0;
    }
    r->head = i;
    r->tail = tail;
    r->count = count;
    r->cap = cap;
}

/* The glow at the attacker: swells to 0x7000 over 6 frames, fading out. */
void wep3_glow_task(void)
{
    WepGlow *t = (WepGlow *)&D_80162978[D_8015169C];
    BattleDraw *d = (BattleDraw *)0x1F800000; /* the scratchpad */
    long unused[18]; /* takes 72 bytes of the game's frame */

    battle_place_scaled(&t->pos, t->scale, -(t->scale >> 4));
    d->model = wep3_glow_model;
    d->flags = 0x88;
    d->uv = 0;
    d->shade = 0;
    d->tpage = 0;
    d->clut = 0;
    if (t->frame > 0)
        d->shade = (t->frame - 1) * 819;
    SetFarColor(0, 0, 0);
    wep3_packet = battle_draw_part(d, D_801517C0->ot, 12, wep3_packet);
    if (t->frame >= 6)
        t->state = -1;
    if (D_80062D98)
        return;
    t->scale += t->step;
    if (t->scale > 0x7000)
        t->scale = 0x7000;
    t->step += t->step >> 3;
    t->frame++;
}

void wep3_star_task(void)
{
    WepGlow *t = (WepGlow *)&D_80162978[D_8015169C];

    if (t->delay > 0) {
        if (!D_80062D98)
            t->delay--;
        return;
    }
    wep3_star.frame = t->frame;
    battle_place_scaled(&t->pos, t->scale, -(t->scale >> 3));
    wep3_packet = battle_draw_sprite_set(&wep3_star, D_801517C0->ot, 12, wep3_packet);
    if (t->frame >= 15)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

/* A bolt: its trail drawn oldest first, each sprite a third bigger than the last. */
void wep3_bolt_task(void)
{
    WepBolt *t = (WepBolt *)&D_80162978[D_8015169C];
    WepTrail *r = &wep3_trails[t->trail];
    SVECTOR *places = wep3_trail_places[t->trail];
    int scale = 0xC80;
    int i, k;
    VECTOR unused; /* takes 16 bytes of the game's frame */

    for (i = 0, k = r->tail; i < r->count; k++, i++) {
        if (k >= r->cap)
            k = 0;
        battle_place_scaled(r->pos[k], (short)scale, -(scale >> 4));
        wep3_packet = battle_draw_sprite_set(&wep3_trail_sprite, D_801517C0->ot, 12, wep3_packet);
        scale += scale / 3;
    }
    if (t->frame >= 11)
        t->state = -1;
    if (D_80062D98)
        return;
    places[r->head] = t->pos;
    wep3_trail_push(r, &places[r->head]);
    if (t->frame < 8) {
        t->pos.vx += t->vel.vx;
        t->pos.vy += t->vel.vy;
        t->pos.vz += t->vel.vz;
    }
    t->frame++;
}

/* A bolt's glow: the model turned to point from the attacker at the targets. */
void wep3_bolt_glow_task(void)
{
    SVECTOR unused; /* takes 8 bytes of the game's frame */
    MATRIX m;
    VECTOR scale, axis;
    WepGlow *t = (WepGlow *)&D_80162978[D_8015169C];
    BattleDraw *d = (BattleDraw *)0x1F800000;

    wep3_axis_matrix(wep3_turn_between(&wep3_bolt_glow_length, &wep3_dir, &axis), &m, &axis);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    d->model = wep3_bolt_glow_model;
    d->flags = 0xA8;
    d->uv = 0;
    d->shade = 0;
    d->tpage = 0;
    d->clut = 0;
    if (t->frame >= 4)
        d->shade = (t->frame - 4) * 682;
    SetFarColor(0, 0, 0);
    wep3_packet = battle_draw_part(d, D_801517C0->ot, 12, wep3_packet);
    if (t->frame >= 10)
        t->state = -1;
    if (D_80062D98)
        return;
    t->scale += t->step;
    t->step += t->step >> 4;
    t->frame++;
}

void wep3_ring_task(void)
{
    MATRIX m;
    VECTOR scale, dir, axis;
    WepWave *t = (WepWave *)&D_80162978[D_8015169C];

    dir = t->dir;
    wep3_axis_matrix(wep3_turn_between(&wep3_ring_axis, &dir, &axis), &m, &axis);
    m.t[0] = wep3_attacker_pos.vx;
    m.t[1] = wep3_attacker_pos.vy;
    m.t[2] = wep3_attacker_pos.vz;
    scale.vx = scale.vz = t->scale;
    scale.vy = t->len;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    wep3_packet = battle_draw_sprite_set(&wep3_ring_sprite, D_801517C0->ot, 12, wep3_packet);
    if (t->frame >= 10)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame < 5) {
        t->scale += t->step;
    } else {
        t->scale -= t->step;
        t->step += t->step >> 5;
        if (t->scale < 0)
            t->scale = 0;
    }
    t->len += t->lstep;
    t->lstep += t->lstep >> 5;
    if (t->len > 0x7000)
        t->len = 0x7000;
    t->frame++;
}

void wep3_rock_task(void)
{
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    WepRock *t = (WepRock *)&D_80162978[D_8015169C];
    BattleDraw *d = (BattleDraw *)0x1F800000;

    if (t->delay > 0) {
        if (!D_80062D98)
            t->delay--;
        return;
    }
    rot.vx = t->rx;
    rot.vy = 0;
    rot.vz = t->rz;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    d->model = wep3_rock_model;
    d->flags = 8;
    d->uv = 0;
    d->shade = 0x80;
    d->tpage = 0x20;
    d->clut = 0;
    if (t->frame >= 36)
        d->shade = 0x80 - (t->frame - 36) * 16;
    wep3_packet = battle_draw_part(d, D_801517C0->ot, 12, wep3_packet);
    if (t->frame >= 44)
        t->state = -1;
    if (D_80062D98)
        return;
    t->rx += t->rspeed;
    t->rz += t->zspeed;
    if (--t->rspeed <= 0)
        t->rspeed = 1;
    if (--t->zspeed <= 0)
        t->zspeed = 1;
    if (t->frame < t->grow)
        t->scale += t->step;
    t->frame++;
}

void wep3_spark_task(void)
{
    WepSpark *t = (WepSpark *)&D_80162978[D_8015169C];
    int grey;

    if (t->frame >= 10)
        grey = -0x80 - (t->frame - 10) * 21;
    else
        grey = 0x80;
    wep3_spark.r = wep3_spark.g = wep3_spark.b = grey;
    battle_place_scaled(&t->pos, t->scale, -(t->scale >> 3));
    wep3_packet = battle_draw_sprite_set((BattleSpriteSet *)&wep3_spark, D_801517C0->ot, 12, wep3_packet);
    if (t->frame >= 16)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    t->vel.vx -= t->vel.vx >> 3;
    t->vel.vy += t->vel.vy >> 3;
    t->vel.vz -= t->vel.vz >> 3;
    t->frame++;
}

/* A bolt from the attacker to pos (with its glow every other one), stars where it lands at frame 11. */
void wep3_strike_task(void)
{
    WepStrike *t;
    WepGlow *g;
    WepBolt *b;
    int i, a, size;

    if (D_80062D98)
        return;
    t = (WepStrike *)&D_80162978[D_8015169C];
    if (!t->frame) {
        if (!(t->trail & 1)) {
            g = (WepGlow *)&D_80162978[battle_task_start(wep3_bolt_glow_task)];
            g->pos = wep3_attacker_pos;
            g->scale = g->step = 0x61D;
        }
        b = (WepBolt *)&D_80162978[battle_task_start(wep3_bolt_task)];
        b->pos = wep3_attacker_pos;
        b->vel.vx = (t->pos.vx - b->pos.vx) / 8;
        b->vel.vy = (t->pos.vy - b->pos.vy) / 8;
        b->vel.vz = (t->pos.vz - b->pos.vz) / 8;
        b->scale = 0xC80;
        b->trail = t->trail;
        wep3_trails[b->trail].head = wep3_trails[b->trail].tail = wep3_trails[b->trail].count = 0;
        wep3_trails[b->trail].cap = 6;
        wep3_trails[b->trail].prev = -1;
        wep3_trail_places[b->trail][0] = b->pos;
        wep3_trail_push(&wep3_trails[b->trail], wep3_trail_places[b->trail]);
    }
    if (t->frame == 11) {
        size = 0x30C0;
        for (i = 0; i < 3; i++) {
            g = (WepGlow *)&D_80162978[battle_task_start(wep3_star_task)];
            g->pos = t->pos;
            g->pos.vx += 600 - rand() % 1200;
            g->pos.vy += 600 - rand() % 1200;
            g->pos.vz += 600 - rand() % 1200;
            a = rand() % 2560 + 0xC00;
            g->scale = size * a >> 12;
            g->delay = rand() % 6;
        }
        t->state = -1;
    }
    if (t->frame >= 30)
        t->state = -1;
    t->frame++;
}

/* Shock rings from the attacker, more of them towards frame 13. */
void wep3_rings_task(void)
{
    WepStrike *t;
    WepWave *w;
    int i, n, a, size;

    if (D_80062D98)
        return;
    t = (WepStrike *)&D_80162978[D_8015169C];
    n = (t->frame < 13 ? t->frame >> 2 : (26 - t->frame) >> 2) + 1;
    if (n) {
        for (i = 0; i < n; i++) {
            w = (WepWave *)&D_80162978[battle_task_start(wep3_ring_task)];
            w->dir.vx = rand() % 4096 - 0x800;
            w->dir.vy = rand() % 4096 - 0x800;
            w->dir.vz = rand() % 2048;
            VectorNormal(&w->dir, &w->dir);
            size = 0x17C0; /* a variable, not a constant: the game multiplies */
            size = (rand() % 2560 + 0xA00) * size >> 12;
            w->scale = w->len = 0;
            w->lstep = w->step = size / 5;
        }
    }
    if (t->frame >= 26)
        t->state = -1;
    t->frame++;
}

void wep3_main_task(void)
{
    WepStrike *t;
    WepTask *n;
    int i, count, a, d, size, fade, bit;

    if (D_80062D98)
        return;
    t = (WepStrike *)&D_80162978[D_8015169C];
    if (t->frame < 64) {
        battle_bone_position(wep3_attacker, D_801518E4[wep3_attacker].bone[9], &wep3_attacker_pos);
        wep3_attacker_pos.pad = D_801518E4[wep3_attacker].size + 0x100;
        wep3_dir.vx = wep3_targets_middle.vx - wep3_attacker_pos.vx;
        wep3_dir.vy = wep3_targets_middle.vy - wep3_attacker_pos.vy;
        wep3_dir.vz = wep3_targets_middle.vz - wep3_attacker_pos.vz;
        VectorNormal(&wep3_dir, &wep3_dir);
    }
    if (t->frame >= 6 && t->frame <= 40) {
        if (t->frame < 20)
            count = 3;
        else if (t->frame < 30)
            count = 2;
        else
            count = 1;
        size = 0x4CC;
        for (i = 0; i < count; i++) {
            n = (WepTask *)&D_80162978[battle_task_start(wep3_spark_task)];
            a = rand() % 4096;
            d = (short)(wep3_attacker_pos.pad / 3) * 2 + rand() % 100;
            n->spark.pos.vx = wep3_attacker_pos.vx + (rcos(a) * d >> 12);
            n->spark.pos.vy = wep3_attacker_pos.vy + (200 - rand() % 400);
            n->spark.pos.vz = wep3_attacker_pos.vz + (rsin(a) * d >> 12);
            d = rand() % 90 + 90;
            n->spark.vel.vx = rcos(a) * d >> 12;
            n->spark.vel.vy = -(rand() % 20 + 26);
            n->spark.vel.vz = rsin(a) * d >> 12;
            a = rand() % 1536 + 0xD00;
            n->spark.scale = size * a >> 12;
        }
    }
    if (t->frame == 14) {
        size = 0x14CC;
        wep3_rocks_pos.vx = wep3_attacker_pos.vx + (wep3_dir.vx * 240 >> 12);
        wep3_rocks_pos.vy = wep3_attacker_pos.vy + (wep3_dir.vy * 240 >> 12);
        wep3_rocks_pos.vz = wep3_attacker_pos.vz + (wep3_dir.vz * 240 >> 12);
        for (i = 0; i < 3; i++) {
            n = (WepTask *)&D_80162978[battle_task_start(wep3_rock_task)];
            a = (rand() % 1024 + 0x200) * i;
            d = 280 - rand() % 560;
            d += i * 70;
            n->rock.pos.vx = wep3_rocks_pos.vx + (rcos(a) * d >> 12);
            n->rock.pos.vy = wep3_rocks_pos.vy + (-80 - rand() % 160);
            n->rock.pos.vz = wep3_rocks_pos.vz + (rsin(a) * d >> 12);
            a = rand() % 2304 + 0xB00;
            n->rock.rx = rand() % 4096;
            n->rock.rspeed = rand() % 128 + 64;
            n->rock.rz = n->rock.rx >> 1;
            n->rock.zspeed = rand() % 96 + 32;
            n->rock.scale = 0;
            n->rock.step = size * a >> 12;
            n->rock.delay = rand() % 6;
            n->rock.grow = rand() % 14 + 28;
            n->rock.step /= n->rock.grow;
        }
    }
    if (t->frame == 20)
        D_80162978[battle_task_start(wep3_rings_task)].s.x1C = 0;
    if (t->frame >= 64 && t->frame <= 94 && !(t->frame & 1)) {
        n = (WepTask *)&D_80162978[battle_task_start(wep3_strike_task)];
        n->strike.pos = wep3_targets_middle;
        n->strike.pos.vx += 2200 - rand() % 4400;
        n->strike.pos.vy = -(rand() % 700 + 150);
        n->strike.pos.vz += 1100 - rand() % 2200;
        n->strike.trail = t->trail;
        if (++t->trail >= 8)
            t->trail = 0;
    }
    if (t->frame == 60) {
        n = (WepTask *)&D_80162978[battle_task_start(wep3_glow_task)];
        n->glow.pos = wep3_attacker_pos;
        n->glow.scale = n->glow.step = 0xAAA;
    }
    if (t->frame >= 66 && t->frame <= 110)
        D_800FA63C.pos.vy = (t->frame & 1) * 80;
    if (t->frame == 6)
        battle_sound(0x28, battle_pan_of(&wep3_attacker_pos), 0x1CF);
    if (t->frame == 44)
        battle_sound(0x28, battle_pan_of(&wep3_attacker_pos), 0x78);
    if (t->frame == 20)
        battle_sound(0x29, battle_pan_of(&wep3_attacker_pos), 0x217);
    if (t->frame < 20) {
        D_800F5B70.r = D_800F5B70.g = D_800F5B70.b = 0;
        fade = 0;
    } else if (t->frame >= 20 && t->frame < 60) {
        fade = (t->frame - 20) * 51;
    } else if (t->frame >= 122) {
        fade = 0x800 - (t->frame - 122) * 256;
    } else {
        fade = 0x800;
    }
    if (t->frame == 120) {
        for (i = 0; i < 10; i++) {
            bit = 1 << i;
            if (wep3_targets & bit)
                battle_queue_target_hit(i);
        }
    }
    if (t->frame >= 130) {
        fade = 0;
        D_800FA63C.pos.vy = 0;
        t->state = -1;
    }
    D_800F5B74.v = fade;
    t->frame++;
}

void wep3_aim_task(void)
{
    SVECTOR unused; /* takes 8 bytes of the game's frame */

    D_80162978[D_8015169C].t.state = -1;
    D_80162978[battle_task_start(wep3_main_task)].s.x1C = 0;
    battle_targets_middle(wep3_targets, &wep3_targets_middle);
}

void wep3_begin(int targets, int attacker)
{
    wep3_flip = (int *)&D_80162978[battle_task_start(wep3_flip_task)];
    battle_queue_tim(wep3_texture, 0, 0, 0);
    battle_task_start(wep3_aim_task);
    wep3_targets = targets;
    wep3_attacker = attacker;
}
