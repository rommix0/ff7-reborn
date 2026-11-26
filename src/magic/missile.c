/* MAGIC/MISSILE.BIN: 0x801B0000-0x801B0B2C, then its model, sprites and texture. From the attacker's bone 9 a missile
 * flies to each target, 4 frames apart: 6 frames rising, then straight on, its flame behind it, a trail of smoke puffs
 * and 10 sparks a frame; the hit at frame 20 and two bursts a frame at the target over frames 21-23. Sound 0x82 at
 * the attacker. GCC 2.6.3, ASPSX 2.21 with --expand-div (its divide by a variable checks), -G0. */

#include "magic.h"

/* The sprite sets battle_draw_sprite_set draws (battle_scene.c's). */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned int rgbc;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
void RotMatrixY(int a, MATRIX *m);
SVECTOR *RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
int rsin(int a);
int rcos(int a);
int ratan2(int y, int x);

/* A target's task: the shot from the attacker's bone 9 to the target's bone 0, 40 frames. */
typedef struct {
    short state, frame;
    SVECTOR from, to;
    short pad14[4];
    short target;
} MissileShot;

/* The missile at pos, flying by vel a frame along angle; it rises by lift over its first 6 frames, at a quarter
 * speed. */
typedef struct {
    short state, frame;
    SVECTOR pos, vel;
    short angle;
    short pad16[2];
    short lift;
} Missile;

/* A burst at the target. */
typedef struct {
    short state, frame;
    SVECTOR pos;
} MissileBurst;

typedef union {
    Missile missile;
    MissileBurst burst;
} MissileTask;

extern unsigned char missile_texture[]; /* the texture */
extern int missile_flame_frames; /* the flame's frame count, in its sprite file */
extern int missile_burst_frames; /* the burst's frame count, in its sprite file */
extern BattleSpriteSet missile_burst; /* the burst */
extern VECTOR missile_scale; /* the missile's scale */
extern BattleDraw missile_draw; /* the missile */
extern BattleSpriteSet missile_flame; /* the flame */
extern BattleSpriteSet missile_smoke; /* the smoke */
extern unsigned char missile_packets[2][0xC000]; /* past the file: the packets of this frame and the last */
extern void *missile_packet; /* the next free packet */

void missile_begin(int targets, int attacker);

void missile_start(int targets, int attacker)
{
    missile_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void missile_flip_task(void)
{
    MissileShot *t = (MissileShot *)&D_80162978[D_8015169C];

    missile_packet = missile_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void missile_burst_task(void)
{
    MissileBurst *t = (MissileBurst *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2000, 0);
    missile_burst.frame = t->frame;
    missile_packet = battle_draw_sprite_set(&missile_burst, D_801517C0->ot, 12, missile_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= missile_burst_frames)
        t->state = -1;
}

void missile_task(void)
{
    Missile *t = (Missile *)&D_80162978[D_8015169C];
    MATRIX m, cm;
    SVECTOR rot, v, w, step;
    long flag, p;
    TILE_1 *tile;
    short i;
    long z;

    rot.vy = rot.vx = -0x400;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    RotMatrixY(t->angle, &m);
    ScaleMatrix(&m, &missile_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &cm);
    SetRotMatrix(&cm);
    SetTransMatrix(&cm);
    SetFarColor(0, 0, 0);
    missile_packet = battle_draw_part(&missile_draw, D_801517C0->ot, 12, missile_packet);
    rot.vy = t->angle;
    rot.vx = rot.vz = 0;
    v.vx = v.vy = 0;
    v.vz = -100;
    RotMatrixYXZ(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    RotTransSV(&v, &v, &flag);
    battle_place_scaled(&v, 0x2000, 0);
    missile_flame.frame = t->frame % missile_flame_frames;
    missile_packet = battle_draw_sprite_set(&missile_flame, D_801517C0->ot, 12, missile_packet);
    if (t->frame >= 6) {
        w.vx = v.vx;
        w.vy = v.vy;
        w.vz = v.vz;
        step.vx = -rsin(t->angle) * ((short)(t->frame % 2) * 80 + 80) >> 12;
        step.vz = -rcos(t->angle) * ((short)(t->frame % 2) * 80 + 80) >> 12;
        for (i = 0; i < 12; i++) {
            battle_place_scaled(&w, 0x2000, 0);
            missile_smoke.frame = i >> 1;
            missile_packet = battle_draw_sprite_set(&missile_smoke, D_801517C0->ot, 12, missile_packet);
            w.vx += step.vx;
            w.vz += step.vz;
        }
    }
    if (D_80062D98)
        return;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    for (i = 0; i < 10; i++) {
        w.vx = v.vx + rand() % 400 - 200;
        w.vy = v.vy + rand() % 400 - 200;
        w.vz = v.vz + rand() % 400 - 200;
        tile = missile_packet;
        SetTile1(tile);
        tile->code = 0x6A;
        z = RotTransPers(&w, (long *)&tile->x0, &p, &flag);
        if (z <= 0)
            continue;
        tile->r0 = 0x80;
        tile->g0 = 0x40;
        tile->b0 = 0x20;
        AddPrim(&D_801517C0->ot[z >> 2], tile);
        missile_packet = tile + 1;
    }
    if (t->frame < 6) {
        t->pos.vx += t->vel.vx >> 2;
        t->pos.vy += (t->vel.vy >> 2) + t->lift;
        t->pos.vz += t->vel.vz >> 2;
        t->lift -= 5;
    }
    if (t->frame >= 6) {
        t->pos.vx += t->vel.vx;
        t->pos.vy += t->vel.vy - 10;
        t->pos.vz += t->vel.vz;
    }
    if (++t->frame == 20)
        t->state = -1;
}

void missile_target_task(void)
{
    BattleTask *tasks = D_80162978;
    MissileShot *t = (MissileShot *)&tasks[D_8015169C];
    MissileTask *n;
    SVECTOR unused[7]; /* the game's frame has 56 bytes of locals nothing uses */
    short i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        n = (MissileTask *)&tasks[battle_task_start(missile_task)];
        n->missile.pos.vx = t->from.vx;
        n->missile.pos.vy = t->from.vy;
        n->missile.pos.vz = t->from.vz;
        n->missile.angle = ratan2(t->to.vx - t->from.vx, t->to.vz - t->from.vz);
        n->missile.vel.vx = (t->to.vx - t->from.vx) / 15;
        n->missile.vel.vy = (t->to.vy - t->from.vy) / 15;
        n->missile.vel.vz = (t->to.vz - t->from.vz) / 15;
        n->missile.lift = 50;
    }
    if (t->frame == 20)
        battle_queue_target_hit(t->target);
    if (t->frame >= 21 && t->frame <= 23) {
        for (i = 0; i < 2; i++) {
            n = (MissileTask *)&D_80162978[battle_task_start(missile_burst_task)];
            battle_bone_position(t->target, D_801518E4[t->target].bone[0], &n->burst.pos);
            n->burst.pos.vx += rand() % 1000 - 500;
            n->burst.pos.vy += rand() % 1000 - 500;
            n->burst.pos.vz += rand() % 1000 - 500;
        }
    }
    if (++t->frame == 40)
        t->state = -1;
}

void missile_target(int target, int attacker)
{
    MissileShot *t = (MissileShot *)&D_80162978[battle_task_start(missile_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &t->from);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    t->target = target;
}

void missile_begin(int targets, int attacker)
{
    battle_task_start(missile_flip_task);
    battle_queue_tim(missile_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, missile_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x82, attacker, 0x40);
}
