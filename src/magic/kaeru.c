/* MAGIC/KAERU.BIN: 0x801B0000-0x801B0DDC, then its texture, sprites and packet buffers. A ring of sparkles spins open
 * round the first target, laid flat facing the camera, 20 rings; then from frame 18 sparkles rain on it, 4 a frame
 * for 36 frames, each playing its 11 frames where it fell. Sounds 0x9B panned to the targets and 0x134 at the target;
 * the hit at frame 30 of the rain. The plane functions are left from shared code: nothing here uses them.
 * GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* The rain: from frame 18 to 53 it drops 4 sparkles a frame in the box round pos (vx and vz pos +- range - offset,
 * vy up to high over the ground), at size scale x 0.5-1.5. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short offset, range, high, pad12, scale;
} KaeruRain;

/* A frame's 4 sparkles from the ring's first. */
typedef struct {
    short state, frame;
    short pad4[10];
    short first;
} KaeruSparkles;

/* The ring maker, from frame 1 to 20 one ring a frame; or a ring sparkle, turning by spin and opening by grow. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short size;
    short radius; /* the maker's */
    short angle, spin;
    short open, grow;
} KaeruRing;

POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void battle_queue_tim(void *tim, short page, short x, short y);
int battle_pan_of(SVECTOR *v);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
int SquareRoot12(int a);
int ratan2(int y, int x);
int rsin(int a);
int rcos(int a);

extern short D_80158D00, D_80158D04; /* the camera's x and z */

extern unsigned char kaeru_texture[];                       /* the texture */
extern BattleSpriteSet kaeru_rain_sprite;                       /* the rain's sparkle */
extern BattleSpriteSet kaeru_ring_sprite;                       /* the ring's */
extern VECTOR kaeru_up;                                /* up */
extern unsigned char kaeru_packets0[0xC000], kaeru_packets1[0xC000]; /* the packets of the two frames */
extern POLY_FT4 *kaeru_packet;                             /* the next free packet */
extern int *kaeru_flip; /* the flip task's record: -1 into its first word ends it */
extern int kaeru_target;  /* the first target */
extern int kaeru_rain_next;  /* the ring's next */
extern SVECTOR kaeru_rain[222]; /* the rain's sparkles; pad: the size */
extern MATRIX kaeru_ground_turn;       /* the turn from up to the camera, flat on the ground */

void kaeru_begin(int targets, int attacker);
void kaeru_setup_task(void);

/* Points at this frame's packets; ends when it's the last task running. */
void kaeru_flip_task(void)
{
    kaeru_packet = (POLY_FT4 *)(!D_800F8368 ? kaeru_packets0 : kaeru_packets1);
    if (D_80162080 < 2)
        *kaeru_flip = -1;
}

void kaeru_start(int targets, int attacker)
{
    kaeru_begin(targets, attacker);
}

/* The turn from a to b: their cross product, normalised into axis, and the angle between them. */
int kaeru_turn_between(VECTOR *a, VECTOR *b, VECTOR *axis)
{
    VECTOR unused; /* the game's frame has room for one */
    int dot = (a->vx * b->vx + a->vy * b->vy + a->vz * b->vz) >> 12;
    int angle;

    OuterProduct12(a, b, axis);
    angle = ratan2(SquareRoot12((axis->vx * axis->vx + axis->vy * axis->vy + axis->vz * axis->vz) >> 12), dot);
    VectorNormal(axis, axis);
    return angle;
}

/* The matrix turning by angle round axis. */
#ifdef NON_MATCHING
/* Register allocation only: x and the constant 0x1000 swap t4 and t5, as in every file that has it. */
void kaeru_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
{
    int s = rsin(angle);
    int c = rcos(angle);
    int x = axis->vx;
    int y = axis->vy;
    int z = axis->vz;
    int xx = x * x >> 12;
    int yy = y * y >> 12;
    int zz = z * z >> 12;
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
void kaeru_axis_matrix(int angle, MATRIX *m, VECTOR *axis);
INCLUDE_ASM("asm/magic/kaeru/nonmatchings/kaeru", kaeru_axis_matrix);
#endif

/* Moves p onto the plane through o with normal n. */
void kaeru_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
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
short kaeru_plane_drop(SVECTOR *a, SVECTOR *b, VECTOR *n)
{
    VECTOR up;
    int da, db;

    up.vx = 0;
    up.vy = -0x1000;
    up.vz = 0;
    da = a->vx * n->vx + a->vy * n->vy + a->vz * n->vz;
    db = b->vx * n->vx + b->vy * n->vy + b->vz * n->vz;
    return (db - da) / ((up.vx * n->vx + up.vy * n->vy + up.vz * n->vz) >> 12);
}

void kaeru_sparkles_task(void)
{
    KaeruSparkles *t = (KaeruSparkles *)&D_80162978[D_8015169C];
    int i, k;

    kaeru_rain_sprite.frame = t->frame;
    k = t->first;
    for (i = 0; i < 4; i++) {
        battle_place_scaled(&kaeru_rain[k], kaeru_rain[k].pad, -(kaeru_rain[k].pad >> 2));
        kaeru_packet = battle_draw_sprite_set(&kaeru_rain_sprite, D_801517C0->ot, 12, kaeru_packet);
        if (++k >= 222)
            k = 0;
    }
    if (t->frame >= 11)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

void kaeru_rain_task(void)
{
    KaeruRain *t;
    int i, k, size;

    if (D_80062D98)
        return;
    t = (KaeruRain *)&D_80162978[D_8015169C];
    if (t->frame >= 18 && t->frame < 54) {
        k = kaeru_rain_next;
        ((KaeruSparkles *)&D_80162978[battle_task_start(kaeru_sparkles_task)])->first = k;
        for (i = 0; i < 4; i++) {
            size = rand() % 4096 + 0x800;
            kaeru_rain[k].vx = t->pos.vx + rand() % t->range - t->offset;
            kaeru_rain[k].vy = -(rand() % t->high);
            kaeru_rain[k].vz = t->pos.vz + rand() % t->range - t->offset;
            kaeru_rain[k].pad = t->scale * size >> 12;
            if (++k >= 222)
                k = 0;
        }
        kaeru_rain_next = k;
    }
    if (t->frame == 17)
        battle_sound(0x20, battle_pan_of(&t->pos), 0x134);
    if (t->frame == 30)
        battle_queue_target_hit(kaeru_target);
    if (t->frame >= 60)
        t->state = -1;
    t->frame++;
}

void kaeru_ring_task(void)
{
    KaeruRing *t = (KaeruRing *)&D_80162978[D_8015169C];
    SVECTOR rot, v;
    MATRIX m;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = t->angle;
    v.vx = 0;
    v.vy = -t->open;
    v.vz = 0;
    RotMatrix(&rot, &m);
    ApplyMatrixSV(&m, &v, &v);
    ApplyMatrixSV(&kaeru_ground_turn, &v, &v);
    v.vx += t->pos.vx;
    v.vy += t->pos.vy;
    v.vz += t->pos.vz;
    if (t->frame >= 8)
        kaeru_ring_sprite.r = kaeru_ring_sprite.g = kaeru_ring_sprite.b = 0x80 - (t->frame - 8) * 32;
    battle_place_scaled(&v, t->size, -(t->size >> 2));
    kaeru_packet = battle_draw_sprite_set(&kaeru_ring_sprite, D_801517C0->ot, 12, kaeru_packet);
    if (t->frame >= 12)
        t->state = -1;
    if (!D_80062D98) {
        t->angle += t->spin;
        t->open += t->grow;
        t->frame++;
    }
}

void kaeru_rings_task(void)
{
    BattleTask *tasks = D_80162978;
    KaeruRing *t = (KaeruRing *)&tasks[D_8015169C];
    KaeruRing *r;
    VECTOR d, n, axis;

    d.vx = D_80158D00 - t->pos.vx;
    d.vy = 0;
    d.vz = D_80158D04 - t->pos.vz;
    VectorNormal(&d, &n);
    kaeru_axis_matrix(kaeru_turn_between(&kaeru_up, &n, &axis), &kaeru_ground_turn, &axis);
    if (D_80062D98)
        return;
    if (t->frame >= 1 && t->frame < 21) {
        r = (KaeruRing *)&tasks[battle_task_start(kaeru_ring_task)];
        r->pos = t->pos;
        r->size = t->size;
        r->angle = (7 - (t->frame & 7)) << 9;
        r->spin = 0x60;
        r->open = r->grow = t->radius >> 2;
    }
    if (t->frame >= 21)
        t->state = -1;
    t->frame++;
}

/* Starts the rain and the rings at the first target, sized by it. */
#ifdef NON_MATCHING
/* Register allocation only: the game keeps the task in s3, the size in s1 and its sign in s2; this C rotates them. */
void kaeru_setup_task(void)
{
    BattleTask *tasks = D_80162978;
    KaeruRain *r;
    KaeruRing *c;
    int size;

    D_80162978[D_8015169C].t.state = -1;
    r = (KaeruRain *)&tasks[battle_task_start(kaeru_rain_task)];
    battle_bone_position(kaeru_target, D_801518E4[kaeru_target].bone[0], &r->pos);
    size = D_801518E4[kaeru_target].size + 0xE0;
    if (size > 0x4F2)
        size = 0x4F2;
    r->offset = size;
    r->range = size * 2;
    r->high = -(r->pos.vy << 1);
    r->scale = (size << 12) / 450;
    c = (KaeruRing *)&tasks[battle_task_start(kaeru_rings_task)];
    c->pos = r->pos;
    c->radius = size;
    c->size = (size << 12) / 1500;
}
#else
INCLUDE_ASM("asm/magic/kaeru/nonmatchings/kaeru", kaeru_setup_task);
#endif

void kaeru_begin(int targets, int attacker)
{
    int i, n;

    kaeru_flip = (int *)&D_80162978[battle_task_start(kaeru_flip_task)];
    battle_queue_tim(kaeru_texture, 0, 0, 0);
    for (i = 0, n = 0; i < 10; i++) {
        if (targets >> i & 1) {
            if (++n == 1)
                kaeru_target = i;
        }
    }
    battle_task_start(kaeru_setup_task);
    kaeru_rain_next = 0;
    battle_sound(0x20, battle_pan_of_targets(targets), 0x9B);
}
