/* MAGIC/SUNA.BIN: 0x801B0000-0x801B0E04, then its model, textures, flipbooks, sprites and pools, and past the file its
 * packet buffers. KAFUN.BIN's spray as sand: one spray from the attacker's bone 8 to the targets' middle, its dots
 * sandy and fading, while a wave rolls along it; sand bursts at every target on frames 32 to 38 and the hits come at
 * 35. Sound 0x69. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* A flipbook's head, as battle_draw_sprite_set reads it. */
typedef struct {
    unsigned char pad0[4];
    int frames;
} BattleFlipbook;

/* The effect's task: the spray from the attacker's bone to the targets' middle, 50 frames. */
typedef struct {
    short state, frame;
    SVECTOR from, to;
} SunaShot;

/* The spray: dots born at pos, which moves by vel a frame, fanned out along angle. */
typedef struct {
    short state, frame;
    SVECTOR pos, vel;
    short angle, pad16, pad18;
    short spread;
} SunaSpray;

/* The wave rolling along the spray. */
typedef struct {
    short state, frame;
    SVECTOR pos, rot;
    short pad14[2];
    short length, spread;
} SunaWave;

/* Sand bursting by a target: one of four flipbooks. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC[5];
    short step;
} SunaBurst;

typedef union {
    SunaSpray spray;
    SunaWave wave;
    SunaBurst burst;
} SunaTask;

/* A dot of the spray's pool. */
typedef struct {
    short used, dist, angle, age;
} SunaDot;

POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
int rsin(int a);
int rcos(int a);
int ratan2(int y, int x);
int SquareRoot0(int a);
void RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
long RotTransPers(SVECTOR *v0, long *sxy, long *p, long *flag);

extern unsigned char suna_texture[];         /* the textures */
extern unsigned char suna_texture2[];
extern BattleSpriteSet suna_burst;         /* the burst */
extern BattleFlipbook *suna_burst_books[4];      /* its flipbooks */
extern short suna_wave_shade;                   /* the wave's shade, /16 */
extern VECTOR suna_wave_scale;                  /* its scale */
extern BattleDraw suna_wave_draw;              /* the wave */
extern SunaDot suna_dots[200];
extern short suna_targets;                   /* the targets */
extern unsigned char suna_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *suna_packet;                   /* the next free packet */

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void suna_flip_task(void)
{
    SunaShot *t = (SunaShot *)&D_80162978[D_8015169C];

    suna_packet = suna_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void suna_burst_task(void)
{
    SunaBurst *b = (SunaBurst *)&D_80162978[D_8015169C];

    battle_place_scaled(&b->pos, 0x1000, 0);
    suna_burst.frame = b->frame;
    suna_burst.data = (unsigned char *)suna_burst_books[b->step];
    suna_packet = battle_draw_sprite_set(&suna_burst, D_801517C0->ot, 12, suna_packet);
    if (D_80062D98)
        return;
    if (++b->frame >= suna_burst_books[b->step]->frames)
        b->state = -1;
}

/* A free dot of the pool, marked used, its age 0; 0 if none. */
SunaDot *suna_new_dot(void)
{
    short i;

    for (i = 0; i < 200; i++) {
        if (!suna_dots[i].used) {
            suna_dots[i].used = 1;
            suna_dots[i].age = 0;
            return &suna_dots[i];
        }
    }
    return 0;
}

/* Draws the spray's dots: each a point out along its angle, spreading with age, carried along by vel; fading over its
 * last 8 frames. */
void suna_draw_dots(SunaSpray *t)
{
    SVECTOR rot, v;
    MATRIX m;
    long flag, pz;
    TILE_1 *p;
    short i, shade;
    long z;

    rot.vx = rot.vz = 0;
    rot.vy = t->angle;
    RotMatrixYXZ(&rot, &m);
    m.t[0] = m.t[1] = m.t[2] = 0;
    for (i = 0; i < 200; i++) {
        if (!suna_dots[i].used)
            continue;
        v.vx = rcos(suna_dots[i].angle) * suna_dots[i].dist * suna_dots[i].age / 20 * (t->spread + 0x100) >> 20;
        v.vy = rsin(suna_dots[i].angle) * suna_dots[i].dist * suna_dots[i].age / 20 * (t->spread + 0x100) >> 20;
        v.vz = 0;
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        RotTransSV(&v, &v, &flag);
        v.vx += t->pos.vx + t->vel.vx * suna_dots[i].age;
        v.vy += t->pos.vy + t->vel.vy * suna_dots[i].age;
        v.vz += t->pos.vz + t->vel.vz * suna_dots[i].age;
        SetRotMatrix(&D_800FA63C.m);
        SetTransMatrix(&D_800FA63C.m);
        p = suna_packet;
        SetTile1(p);
        p->code = 0x6A;
        z = RotTransPers(&v, (long *)&p->x0, &pz, &flag);
        shade = suna_dots[i].age > 16 ? 25 - suna_dots[i].age : 8;
        p->r0 = shade * 16;
        p->g0 = shade * 16;
        p->b0 = 0;
        AddPrim(&D_801517C0->ot[z >> 2], p);
        suna_packet = p + 1;
    }
}

void suna_spray_task(void)
{
    SunaSpray *t = (SunaSpray *)&D_80162978[D_8015169C];
    SunaDot *d;
    short i, n;

    suna_draw_dots(t);
    if (D_80062D98)
        return;
    t->spread += 8;
    if (t->frame >= 1 && t->frame <= 39) {
        for (i = 0; i < 8; i++) {
            d = suna_new_dot();
            if (!d)
                continue;
            d->dist = rand() % 512;
            d->angle = rand() & 0xFFF;
        }
    }
    for (i = 0, n = 0; i < 200; i++) {
        if (!suna_dots[i].used)
            continue;
        suna_dots[i].angle -= 0x80;
        if (++suna_dots[i].age == 25)
            suna_dots[i].used = 0;
        n++;
    }
    if (++t->frame >= 41 && !n)
        t->state = -1;
}

void suna_wave_task(void)
{
    SunaWave *t = (SunaWave *)&D_80162978[D_8015169C];
    MATRIX m, cm;

    t->rot.vx = -t->frame << 7;
    RotMatrixYXZ(&t->rot, &m);
    suna_wave_scale.vy = t->length;
    suna_wave_scale.vx = suna_wave_scale.vz = (t->spread + 0x100) * 26;
    ScaleMatrix(&m, &suna_wave_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &cm);
    SetRotMatrix(&cm);
    SetTransMatrix(&cm);
    suna_wave_draw.shade = suna_wave_shade << 4;
    suna_packet = battle_draw_part(&suna_wave_draw, D_801517C0->ot, 12, suna_packet);
    if (D_80062D98)
        return;
    t->spread += 8;
    if (t->frame < 8)
        suna_wave_shade++;
    if (t->frame >= 46)
        suna_wave_shade--;
    if (++t->frame == 53)
        t->state = -1;
}

void suna_shot_task(void)
{
    SunaShot *t = (SunaShot *)&D_80162978[D_8015169C];
    SunaTask *n;
    SVECTOR v;
    short angle, i, j;

    if (D_80062D98)
        return;
    if (!t->frame) {
        angle = ratan2(t->to.vx - t->from.vx, t->to.vz - t->from.vz);
        n = (SunaTask *)&D_80162978[battle_task_start(suna_spray_task)];
        n->spray.pos.vx = t->from.vx;
        n->spray.pos.vy = t->from.vy;
        n->spray.pos.vz = t->from.vz;
        n->spray.vel.vx = (t->to.vx - t->from.vx) / 20;
        n->spray.vel.vy = 0;
        n->spray.vel.vz = (t->to.vz - t->from.vz) / 20;
        n->spray.spread = 0;
        n->spray.angle = angle;
        n = (SunaTask *)&D_80162978[battle_task_start(suna_wave_task)];
        n->wave.pos.vx = t->from.vx;
        n->wave.pos.vy = t->from.vy;
        n->wave.pos.vz = t->from.vz;
        n->wave.rot.vz = 0x400;
        n->wave.rot.vy = angle - 0x400;
        v.vx = t->to.vx - t->from.vx;
        v.vz = t->to.vz - t->from.vz;
        n->wave.length = (short)SquareRoot0(v.vx * v.vx + v.vz * v.vz) * 5376 / 2800;
        n->wave.spread = 0;
    }
    if (t->frame == 35) {
        for (i = 0; i < 10; i++) {
            if (suna_targets >> i & 1)
                battle_queue_target_hit(i);
        }
    }
    if (t->frame >= 32 && t->frame <= 38) {
        for (i = 0; i < 10; i++) {
            if (!(suna_targets >> i & 1))
                continue;
            for (j = 0; j < 2; j++) {
                n = (SunaTask *)&D_80162978[battle_task_start(suna_burst_task)];
                battle_bone_position(i, D_801518E4[i].bone[0], &n->burst.pos);
                n->burst.pos.vx += rand() % 1000 - 500;
                n->burst.pos.vy += rand() % 1000 - 500;
                n->burst.pos.vz += rand() % 1000 - 500;
                n->burst.step = rand() & 3;
            }
        }
    }
    if (++t->frame == 50)
        t->state = -1;
}

void suna_unused(void) {
}

void suna_start(int targets, int attacker)
{
    SunaShot *t;
    short i;

    battle_task_start(suna_flip_task);
    battle_queue_tim(suna_texture, 0, 0, 0);
    battle_queue_tim(suna_texture2, 0, 0, 0);
    for (i = 0; i < 200; i++)
        suna_dots[i].used = 0;
    suna_targets = targets;
    t = (SunaShot *)&D_80162978[battle_task_start(suna_shot_task)];
    battle_bone_position(attacker, D_801518E4[attacker].bone[8], &t->from);
    battle_targets_middle(targets, &t->to);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x69, attacker, 0x40);
}
