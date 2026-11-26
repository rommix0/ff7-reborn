/* MAGIC/KAFUN.BIN: an identity matrix as read-only data, then 0x801B0020-0x801B101C, then its texture, sprites, model
 * and pools, and past the file its packet buffers. AWA.BIN's spray as pollen: from the attacker's hit bone (bone 9 from
 * the second entry) a spray of yellow dots runs to each target, 4 frames apart, while a wave rolls along it and a haze
 * drifts over the screen; drops burst round the target on frames 33 to 43 and the hit comes at 40. Sound 0x69.
 * GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* A target's task: the spray from the attacker's bone to the target's bone 0, 50 frames. */
typedef struct {
    short state, frame;
    SVECTOR from, to;
    short pad14[4];
    short target;
} KafunShot;

/* The spray: dots born at pos, which moves by vel a frame, fanned out along angle. */
typedef struct {
    short state, frame;
    SVECTOR pos, vel;
    short angle, pad16, pad18;
    short spread;
} KafunSpray;

/* The wave rolling along the spray. */
typedef struct {
    short state, frame;
    SVECTOR pos, rot;
    short pad14[2];
    short length, spread;
} KafunWave;

/* The haze: a sprite drifting down and right across the screen, brightening then dimming. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC[4];
    short drift, level, size;
} KafunHaze;

/* A drop bursting by the target. */
typedef struct {
    short state, frame;
    SVECTOR pos;
} KafunDrop;

typedef union {
    KafunSpray spray;
    KafunWave wave;
    KafunHaze haze;
    KafunDrop drop;
} KafunTask;

/* A dot of the spray's pool. */
typedef struct {
    short used, dist, angle, age;
} KafunDot;

POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
int rsin(int a);
int rcos(int a);
int ratan2(int y, int x);
int SquareRoot0(int a);
void RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
long RotTransPers(SVECTOR *v0, long *sxy, long *p, long *flag);

extern unsigned char kafun_texture[];          /* the texture */
extern int kafun_drop_frames;                      /* the drop's flipbook's frames */
extern short kafun_from_bone;                    /* the attacker's bone the spray starts from: 0 */
extern BattleSpriteSet kafun_drop;          /* the drop */
extern BattleSpriteSet kafun_haze;          /* the haze */
extern short kafun_wave_shade;                    /* the wave's shade, /16 */
extern VECTOR kafun_wave_scale;                   /* its scale */
extern BattleDraw kafun_wave_draw;               /* the wave */
extern KafunDot kafun_dots[200];
extern unsigned char kafun_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *kafun_packet;                    /* the next free packet */

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void kafun_flip_task(void)
{
    KafunShot *t = (KafunShot *)&D_80162978[D_8015169C];

    kafun_packet = kafun_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void kafun_drop_task(void)
{
    KafunDrop *t = (KafunDrop *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x1800, 0);
    kafun_drop.frame = t->frame;
    kafun_packet = battle_draw_sprite_set(&kafun_drop, D_801517C0->ot, 12, kafun_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= kafun_drop_frames)
        t->state = -1;
}

void kafun_haze_task(void)
{
    VECTOR scale;
    MATRIX m = { { { 0x1000, 0, 0 }, { 0, 0x1000, 0 }, { 0, 0, 0x1000 } }, { 0, 0, 0 } };
    KafunHaze *t = (KafunHaze *)&D_80162978[D_8015169C];

    scale.vx = scale.vy = scale.vz = t->size;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    kafun_haze.r = kafun_haze.g = kafun_haze.b = t->level * 12;
    kafun_packet = battle_draw_sprite_set(&kafun_haze, D_801517C0->ot, 12, kafun_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->drift;
    t->pos.vy += t->drift;
    if (t->frame < 8)
        t->level++;
    if (t->frame >= 38)
        t->level--;
    if (++t->frame == 45)
        t->state = -1;
}

/* A free dot of the pool, marked used, its age 0; 0 if none. */
KafunDot *kafun_new_dot(void)
{
    short i;

    for (i = 0; i < 200; i++) {
        if (!kafun_dots[i].used) {
            kafun_dots[i].used = 1;
            kafun_dots[i].age = 0;
            return &kafun_dots[i];
        }
    }
    return 0;
}

/* Draws the spray's dots: each a point out along its angle, spreading with age, carried along by vel; yellow, fading
 * over its last 8 frames. */
void kafun_draw_dots(KafunSpray *t)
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
        if (!kafun_dots[i].used)
            continue;
        v.vx = rcos(kafun_dots[i].angle) * kafun_dots[i].dist * kafun_dots[i].age / 20 * (t->spread + 0x100) >> 20;
        v.vy = rsin(kafun_dots[i].angle) * kafun_dots[i].dist * kafun_dots[i].age / 20 * (t->spread + 0x100) >> 20;
        v.vz = 0;
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        RotTransSV(&v, &v, &flag);
        v.vx += t->pos.vx + t->vel.vx * kafun_dots[i].age;
        v.vy += t->pos.vy + t->vel.vy * kafun_dots[i].age;
        v.vz += t->pos.vz + t->vel.vz * kafun_dots[i].age;
        SetRotMatrix(&D_800FA63C.m);
        SetTransMatrix(&D_800FA63C.m);
        p = kafun_packet;
        SetTile1(p);
        p->code = 0x6A;
        z = RotTransPers(&v, (long *)&p->x0, &pz, &flag);
        if (kafun_dots[i].age > 16)
            shade = 25 - kafun_dots[i].age;
        else
            shade = 8;
        p->r0 = shade * 13;
        p->g0 = shade * 13;
        p->b0 = 0;
        AddPrim(&D_801517C0->ot[z >> 2], p);
        kafun_packet = p + 1;
    }
}

void kafun_spray_task(void)
{
    KafunSpray *t = (KafunSpray *)&D_80162978[D_8015169C];
    KafunDot *d;
    short i, n;

    kafun_draw_dots(t);
    if (D_80062D98)
        return;
    t->spread += 8;
    if (t->frame >= 1 && t->frame <= 24) {
        for (i = 0; i < 8; i++) {
            d = kafun_new_dot();
            if (!d)
                continue;
            d->dist = rand() % 512;
            d->angle = rand() & 0xFFF;
        }
    }
    for (i = 0, n = 0; i < 200; i++) {
        if (!kafun_dots[i].used)
            continue;
        kafun_dots[i].angle -= 0x80;
        if (++kafun_dots[i].age == 25)
            kafun_dots[i].used = 0;
        n++;
    }
    if (++t->frame >= 26 && !n)
        t->state = -1;
}

void kafun_wave_task(void)
{
    KafunWave *t = (KafunWave *)&D_80162978[D_8015169C];
    MATRIX m, cm;

    t->rot.vx = -t->frame << 7;
    RotMatrixYXZ(&t->rot, &m);
    kafun_wave_scale.vy = t->length;
    kafun_wave_scale.vx = kafun_wave_scale.vz = (t->spread + 0x100) * 26;
    ScaleMatrix(&m, &kafun_wave_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &cm);
    SetRotMatrix(&cm);
    SetTransMatrix(&cm);
    kafun_wave_draw.shade = kafun_wave_shade << 4;
    kafun_packet = battle_draw_part(&kafun_wave_draw, D_801517C0->ot, 12, kafun_packet);
    if (D_80062D98)
        return;
    t->spread += 8;
    if (t->frame < 8)
        kafun_wave_shade++;
    if (t->frame >= 38)
        kafun_wave_shade--;
    if (++t->frame == 45)
        t->state = -1;
}

void kafun_target_task(void)
{
    KafunShot *t = (KafunShot *)&D_80162978[D_8015169C];
    KafunTask *n;
    SVECTOR v;
    short angle, i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        angle = ratan2(t->to.vx - t->from.vx, t->to.vz - t->from.vz);
        n = (KafunTask *)&D_80162978[battle_task_start(kafun_spray_task)];
        n->spray.pos.vx = t->from.vx;
        n->spray.pos.vy = t->from.vy;
        n->spray.pos.vz = t->from.vz;
        n->spray.vel.vx = (t->to.vx - t->from.vx) / 20;
        n->spray.vel.vy = 0;
        n->spray.vel.vz = (t->to.vz - t->from.vz) / 20;
        n->spray.spread = 0;
        n->spray.angle = angle;
        n = (KafunTask *)&D_80162978[battle_task_start(kafun_wave_task)];
        n->wave.pos.vx = t->from.vx;
        n->wave.pos.vy = t->from.vy;
        n->wave.pos.vz = t->from.vz;
        n->wave.rot.vz = 0x400;
        n->wave.rot.vy = angle - 0x400;
        v.vx = t->to.vx - t->from.vx;
        v.vz = t->to.vz - t->from.vz;
        n->wave.length = (short)SquareRoot0(v.vx * v.vx + v.vz * v.vz) * 5376 / 2800;
        n->wave.spread = 0;
        if (!t->frame) {
            n = (KafunTask *)&D_80162978[battle_task_start(kafun_haze_task)];
            n->haze.pos.vx = 0;
            n->haze.pos.vy = -100;
            n->haze.pos.vz = 2000;
            n->haze.size = 0xF00;
            n->haze.drift = 6;
            n->haze.level = 0;
        }
    }
    if (t->frame == 40)
        battle_queue_target_hit(t->target);
    if (t->frame >= 33 && t->frame <= 43) {
        for (i = 0; i < 2; i++) {
            n = (KafunTask *)&D_80162978[battle_task_start(kafun_drop_task)];
            n->drop.pos.vx = t->to.vx + rand() % 1400 - 700;
            n->drop.pos.vy = t->to.vy + rand() % 1400 - 700;
            n->drop.pos.vz = t->to.vz + rand() % 1400 - 700;
        }
    }
    if (++t->frame == 50)
        t->state = -1;
}

void kafun_target(int target, int attacker)
{
    KafunShot *t = (KafunShot *)&D_80162978[battle_task_start(kafun_target_task)];
    short i;

    battle_bone_position(attacker, D_801518E4[attacker].bone[kafun_from_bone], &t->from);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    t->target = target;
    for (i = 0; i < 200; i++)
        kafun_dots[i].used = 0;
}

void kafun_start(int targets, int attacker)
{
    battle_task_start(kafun_flip_task);
    battle_queue_tim(kafun_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, kafun_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x69, attacker, 0x40);
}

/* The same from the attacker's bone 9: set after, as the targets' tasks start from the each-target task later. */
void kafun_start2(int targets, int attacker)
{
    battle_task_start(kafun_flip_task);
    battle_queue_tim(kafun_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, kafun_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x69, attacker, 0x40);
    kafun_from_bone = 9;
}
