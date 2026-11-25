/* MAGIC/CONF.BIN: 0x801B0000-0x801B26C0 (a switch table and a constant first), then its texture, sprite sets and
 * the packet buffers. Two entries. The first rings each target with stars: one target gets 8 stars circling its head,
 * several get 18 stars thrown up from their middle each frame 17-20 that fall and bounce (sound 0x19E); a task lifts
 * the effect actor (3) and queues the hits (frame 54, sound 0x19F). The second throws the effect actor itself at the
 * first target in hops (sounds 0x1A1, 0x19F, 0x99, 0x1A9), each landing a ring of dust and the last a hit, then it
 * tumbles away. GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* battle_scene.c's sprite set (battle_draw_sprite_set), its colour as bytes. */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned char r, g, b, code;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

int OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
int SquareRoot12(int a);
int SquareRoot0(int a);
int ratan2(int y, int x);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int rsin(int a);
int rcos(int a);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
VECTOR *ApplyMatrix(MATRIX *m, SVECTOR *v0, VECTOR *v1);
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, void *p);
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
BattleHitRequest *battle_new_hit_request(int kind);
int battle_pan_of(SVECTOR *v);

extern short D_800D3544; /* given the hop's landing height each frame */

/* What the tasks share: where, how they move, and what each makes of the rest. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel; /* vel.pad: the fall's pull for the jumper */
    short x14; /* a turn; the hit's facing */
    short x16; /* the turn's step; the effect actor's rise */
    short x18; /* a size */
    short x1A; /* the jumper's rise; which frame a puff flashes */
    short x1C; /* the jumper's stage; a puff's pull */
    short x1E; /* frames since the jumper's last landing */
} ConfTask;

extern unsigned char conf_texture[]; /* the texture */
extern unsigned char conf_camera[]; /* the camera's script */
extern VECTOR conf_ahead; /* ahead: 0, 0, -1 */
extern VECTOR conf_jump_ahead; /* ahead, turned to the attacker's facing */
extern BattleSpriteSet conf_spark_set; /* a spark of dust */
extern BattleSpriteSet conf_puff_set; /* a puff of dust */
extern BattleSpriteSet conf_circling_star_set; /* a circling star */
extern BattleSpriteSet conf_falling_star_set; /* a falling star */
extern unsigned char conf_packets0[0xC000], conf_packets1[0xC000]; /* the packets of this frame and the last */
extern void *conf_packet; /* the next free packet */
extern int *conf_flip_record; /* the flip task's record */
extern unsigned int conf_targets; /* the targets */
extern int conf_first_target; /* the first target */
extern int conf_attacker; /* the attacker */
extern SVECTOR conf_target_middle; /* the first target's middle */
extern SVECTOR conf_tumble; /* the jumper's tumble, per frame (vx, vz) */
extern int conf_jump_speed; /* the jumper's speed */
extern VECTOR conf_jump_way; /* the jumper's way */

void conf_begin(int targets, int attacker, int jump);
void conf_jump_task(void);

/* Picks the frame's packet buffer; ends when it's the last task running. */
void conf_flip_task(void)
{
    conf_packet = !D_800F8368 ? conf_packets0 : conf_packets1;
    if (D_80162080 < 2)
        *conf_flip_record = -1;
}

/* The angle from a to b, and the axis to turn about (normalised) into axis. */
int conf_angle_between(VECTOR *a, VECTOR *b, VECTOR *axis)
{
    int dot = (a->vx * b->vx + a->vy * b->vy + a->vz * b->vz) >> 12;
    int angle;
    VECTOR unused;

    OuterProduct12(a, b, axis);
    angle = ratan2(SquareRoot12((axis->vx * axis->vx + axis->vy * axis->vy + axis->vz * axis->vz) >> 12), dot);
    VectorNormal(axis, axis);
    return angle;
}

/* The rotation by angle about a unit axis. */
#ifdef NON_MATCHING
/* Two temporaries swap: the game keeps x in t4 and 0x1000 in t5 (as club1.c's twin). */
void conf_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
{
    int s = rsin(angle);
    int c = rcos(angle);
    int x = axis->vx, y = axis->vy, z = axis->vz;
    int xx = x * x >> 12, yy = y * y >> 12, zz = z * z >> 12;
    int xy, xz, yz;

    m->m[0][0] = xx + ((0x1000 - xx) * c >> 12);
    xy = (x * y >> 12) * (0x1000 - c) >> 12;
    m->m[0][1] = xy - (z * s >> 12);
    xz = (x * z >> 12) * (0x1000 - c) >> 12;
    m->m[0][2] = xz + (y * s >> 12);
    m->m[1][0] = xy + (z * s >> 12);
    m->m[1][1] = yy + ((0x1000 - yy) * c >> 12);
    yz = (y * z >> 12) * (0x1000 - c) >> 12;
    m->m[1][2] = yz - (x * s >> 12);
    m->m[2][0] = xz - (y * s >> 12);
    m->m[2][1] = yz + (x * s >> 12);
    m->m[2][2] = zz + ((0x1000 - zz) * c >> 12);
}
#else
INCLUDE_ASM("asm/magic/conf/nonmatchings/conf", conf_axis_matrix);
#endif

/* Moves p onto the plane through o with the unit normal n. */
void conf_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
{
    VECTOR d;
    int dist;

    d.vx = p->vx - o->vx;
    d.vy = p->vy - o->vy;
    d.vz = p->vz - o->vz;
    dist = (n->vx * d.vx + n->vy * d.vy + n->vz * d.vz) >> 12;
    p->vx -= dist * n->vx >> 12;
    p->vy -= dist * n->vy >> 12;
    p->vz -= dist * n->vz >> 12;
}

/* How far up from a the plane through b with the normal n is. */
short conf_plane_height(SVECTOR *a, SVECTOR *b, VECTOR *n)
{
    VECTOR up;
    int da, db;

    up.vx = 0;
    up.vy = -0x1000;
    up.vz = 0;
    da = a->vx * n->vx + a->vy * n->vy + a->vz * n->vz;
    db = b->vx * n->vx + b->vy * n->vy + b->vz * n->vz;
    return (db - da) / ((n->vx * up.vx + n->vy * up.vy + n->vz * up.vz) >> 12);
}

unsigned char *conf_start(int targets, int attacker)
{
    conf_begin(targets, attacker, 0);
    return conf_camera;
}

unsigned char *conf_start_jump(int targets, int attacker)
{
    conf_begin(targets, attacker, 1);
    return conf_camera;
}

/* A spark of dust flying out from a landing. */
void conf_spark_task(void)
{
    ConfTask *t = (ConfTask *)&D_80162978[D_8015169C];

    conf_spark_set.frame = t->frame;
    battle_place_scaled(&t->pos, t->x18, -(t->x18 >> 3));
    conf_packet = battle_draw_sprite_set(&conf_spark_set, D_801517C0->ot, 12, conf_packet);
    if (t->frame >= 11)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vz += t->vel.vz;
    t->frame++;
}

/* A ring of 22 sparks at a landing. */
void conf_sparks_task(void)
{
    ConfTask *t = (ConfTask *)&D_80162978[D_8015169C];
    ConfTask *p;
    VECTOR d;
    int i, n, size;

    if (t->frame <= 0) {
        t->frame++;
        return;
    }
    size = t->vel.pad;
    for (i = 0; i < 22; i++) {
        if (D_80162080 >= 96)
            break;
        p = (ConfTask *)&D_80162978[battle_task_start(conf_spark_task)];
        p->pos = t->pos;
        p->pos.vy -= 60;
        d.vx = rand() % 4096 - 0x800;
        d.vy = 0;
        d.vz = rand() % 4096 - 0x800;
        VectorNormal(&d, &d);
        n = t->vel.vz + rand() % 448;
        p->vel.vx = (n * d.vx >> 12) / 12;
        p->vel.vy = 0;
        p->vel.vz = (n * d.vz >> 12) / 12;
        n = rand() % 2048 + 0xA00;
        p->x18 = size * n >> 12;
    }
    t->state = -1;
    t->frame++;
}

/* A puff of dust: flies out and bounces, flashing every fourth frame. */
void conf_puff_task(void)
{
    ConfTask *t = (ConfTask *)&D_80162978[D_8015169C];
    unsigned char c;

    battle_place_scaled(&t->pos, t->x18, -(t->x18 >> 3));
    if (t->frame < 6)
        c = t->frame * 17;
    else if (t->frame >= 12)
        c = 0x68 - (t->frame - 12) * 13;
    else
        c = 0x68;
    if ((short)(t->frame % 4) == t->x1A)
        c <<= 1;
    conf_puff_set.r = conf_puff_set.g = conf_puff_set.b = c;
    conf_packet = battle_draw_sprite_set(&conf_puff_set, D_801517C0->ot, 12, conf_packet);
    if (t->frame >= 20)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    t->vel.vy += t->x1C;
    t->x1C -= t->x1C >> 4;
    t->x14 += t->x16;
    if (t->pos.vy >= 0) {
        t->vel.vy = -(rand() % 300 + 40);
        t->x1C += rand() % 50;
    }
    t->frame++;
}

/* A burst of 24 puffs at a landing. */
void conf_puffs_task(void)
{
    ConfTask *t = (ConfTask *)&D_80162978[D_8015169C];
    ConfTask *p;
    VECTOR d;
    int i, n, size;

    if (t->frame <= 0) {
        t->frame++;
        return;
    }
    size = t->vel.pad;
    for (i = 0; i < 24; i++) {
        if (D_80162080 >= 96)
            break;
        p = (ConfTask *)&D_80162978[battle_task_start(conf_puff_task)];
        p->pos = t->pos;
        d.vx = rand() % 4096 - 0x800;
        d.vy = 0;
        d.vz = rand() % 4096 - 0x800;
        VectorNormal(&d, &d);
        n = t->vel.vz + rand() % 672 + 0xE0;
        p->vel.vx = (n * d.vx >> 12) / 10;
        p->vel.vy = -(rand() % 380 + 60);
        p->vel.vz = (n * d.vz >> 12) / 10;
        n = rand() % 3072 + 0xA00;
        p->x18 = size * n >> 12;
        p->x1A = rand() % 4;
        p->x1C = rand() % 72 + 28;
    }
    t->state = -1;
    t->frame++;
}

/* The stars' task: lifts the effect actor and drops it again, queues the hits. */
void conf_stars_task(void)
{
    ConfTask *t = (ConfTask *)&D_80162978[D_8015169C];
    BattleHitRequest *h;
    int i;

    if (t->frame == 1) {
        h = battle_new_hit_request(1);
        *(SVECTOR *)&h->x4 = t->pos;
        h->x10 = t->vel.vx;
        battle_sound(0x20, battle_pan_of(&t->pos), 0x19F);
    } else if (t->frame == 42)
        battle_new_hit_request(2);
    if (t->frame >= 1 && t->frame < 17)
        D_801518E4[3].node.pos.vy += t->x16;
    if (t->frame >= 42 && t->frame < 58)
        D_801518E4[3].node.pos.vy -= t->x16;
    if (t->frame == 54)
        for (i = 0; i < 10; i++)
            if ((1 << i) & conf_targets)
                battle_queue_target_hit(i);
    if (t->frame >= 60)
        t->state = -1;
    t->frame++;
}

/* How many frames a fall from y at speed v, pulled by g (which fades), takes to pass floor going down; 99 at most. */
int conf_fall_frames(int y, int v, int g, int floor)
{
    int n;

    y += v;
    v += g;
    for (n = 0; n < 99; n++) {
        y += v;
        v += g;
        g -= g >> 4;
        if (y >= floor && v > 0)
            break;
    }
    return n;
}

/* The jumper (the effect actor): one stage after another, then shown at its place, turning, throwing dust. */
#ifdef NON_MATCHING
/* Two registers: the game divides into v1 (this C v0) and works n % 24 into n's own register (a dozen forms tried). */
void conf_jump_task(void)
{
    ConfTask *t = (ConfTask *)&D_80162978[D_8015169C];
    ConfTask *p;
    BattleHitRequest *h;
    VECTOR d;
    MATRIX unused; /* the game's frame has 40 bytes no code uses */
    SVECTOR unused2;
    int len, n, speed;

    switch (t->x1C) {
    case 0:
        h = battle_new_hit_request(1);
        *(SVECTOR *)&h->x4 = t->pos;
        h->x10 = t->x14;
        t->x1C = 1;
        battle_sound(0x20, battle_pan_of(&t->pos), 0x1A1);
        break;
    case 1:
        t->pos.vy += t->x1A;
        if (t->frame > 16) {
            t->vel.vx = conf_jump_speed * conf_jump_way.vx >> 12;
            t->vel.vy = -300;
            t->vel.vz = conf_jump_speed * conf_jump_way.vz >> 12;
            t->vel.pad = 0x44;
            conf_jump_speed += 20;
            t->x1C = 2;
            battle_sound(0x20, battle_pan_of(&t->pos), 0x19F);
        }
        break;
    case 2:
        if (t->pos.vy < 0) {
            t->pos.vx += t->vel.vx;
            t->pos.vy += t->vel.vy;
            t->pos.vz += t->vel.vz;
            t->vel.vy += t->vel.pad;
            t->vel.pad -= t->vel.pad >> 4;
            if (t->pos.vy > 0)
                t->pos.vy = 0;
            break;
        }
        if (conf_first_target == conf_attacker)
            battle_bone_position(conf_first_target, D_801518E4[conf_first_target].bone[10], &conf_target_middle);
        n = conf_fall_frames(0, -380, 96, 0) * (conf_jump_speed << 1);
        n *= n;
        d.vx = conf_target_middle.vx - t->pos.vx;
        d.vy = 0;
        d.vz = conf_target_middle.vz - t->pos.vz;
        len = VectorNormal(&d, &d);
        conf_jump_way = d;
        if (n < len) {
            t->vel.vx = conf_jump_speed * d.vx >> 12;
            t->vel.vy = -380;
            t->vel.vz = conf_jump_speed * d.vz >> 12;
            t->vel.pad = 96;
            conf_jump_speed += 20;
            t->pos.vy += t->vel.vy;
            t->vel.vy += t->vel.pad;
            battle_sound(0x20, battle_pan_of(&t->pos), 0x99);
            break;
        }
        n = conf_fall_frames(0, -1800, 220, conf_target_middle.vy);
        if (!n)
            n = 1;
        speed = SquareRoot0(len) / n;
        t->vel.vx = speed * d.vx >> 12;
        t->vel.vy = -1800;
        t->vel.vz = speed * d.vz >> 12;
        t->vel.pad = 220;
        t->pos.vy += t->vel.vy;
        t->x1C = 3;
        t->vel.vy += t->vel.pad;
        battle_sound(0x20, battle_pan_of(&t->pos), 0x1A9);
        break;
    case 3:
        if (t->pos.vy < conf_target_middle.vy || t->vel.vy < 0) {
            t->pos.vx += t->vel.vx;
            t->pos.vy += t->vel.vy;
            t->pos.vz += t->vel.vz;
            t->vel.vy += t->vel.pad;
            t->vel.pad -= t->vel.pad >> 4;
            if (conf_target_middle.vy < t->pos.vy)
                t->pos.vy = conf_target_middle.vy;
            break;
        }
        conf_tumble.vx = rand() % 66 + 0x84;
        len = conf_jump_way.vx * conf_jump_ahead.vx + (conf_jump_way.vy + conf_jump_ahead.vy) + conf_jump_way.vz * conf_jump_ahead.vz;
        if (len < 0)
            conf_tumble.vx = -conf_tumble.vx;
        n = rand();
        conf_tumble.vz = (n = n % 24 + 48) * (rand() % 2 - 1);
        len = rand() % 80 + 160;
        t->vel.vx = len * conf_jump_way.vx >> 12;
        t->vel.vy = -(rand() % 120 + 400);
        t->vel.vz = len * conf_jump_way.vz >> 12;
        t->vel.pad = rand() % 40 + 70;
        t->x1C = 4;
        t->x1E = 0;
        t->pos.vy += t->vel.vy;
        t->vel.vy += t->vel.pad;
        break;
    case 4:
        if (t->x1E < 20) {
            t->pos.vx += t->vel.vx;
            t->pos.vy += t->vel.vy;
            t->pos.vz += t->vel.vz;
            t->vel.vy += t->vel.pad;
            t->vel.pad -= t->vel.pad >> 4;
            if (t->pos.vy >= -159)
                t->pos.vy = -160;
        } else
            t->x1C = 5;
        if (t->x1E == 4) {
            battle_new_hit_request(2);
            battle_queue_target_hit(conf_first_target);
        }
        if (t->pos.vy >= -160) {
            t->vel.vy = -(rand() % 50 + 250);
            t->vel.pad = rand() % 30 + 50;
            t->pos.vy += t->vel.vy;
            t->vel.vy += t->vel.pad;
        }
        t->x1E++;
        break;
    case 5:
        t->x1C = 6;
        t->state = -1;
        break;
    case 6:
        break;
    }
    D_801518E4[3].node.pos = t->pos;
    if (t->x1E < 20) {
        D_801518E4[3].node.rot.vx += conf_tumble.vx;
        D_801518E4[3].node.rot.vz += conf_tumble.vz;
    }
    if (t->pos.vy >= 0) {
        p = (ConfTask *)&D_80162978[battle_task_start(conf_sparks_task)];
        p->pos = t->pos;
        p->vel.vz = t->x18;
        p->vel.pad = 0x1555;
    }
    if (!t->x1E) {
        p = (ConfTask *)&D_80162978[battle_task_start(conf_puffs_task)];
        p->pos = t->pos;
        p->vel.vz = t->x18;
        p->vel.pad = 0xAAA;
    }
    D_800D3544 = conf_target_middle.vy;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/conf/nonmatchings/conf", conf_jump_task);
#endif

/* A star circling the target's head. */
void conf_circling_star_task(void)
{
    ConfTask *t = (ConfTask *)&D_80162978[D_8015169C];
    SVECTOR r, v;
    MATRIX m;
    VECTOR scale;
    unsigned char c;

    r.vx = 0;
    r.vy = t->vel.vx;
    r.vz = 0;
    RotMatrix(&r, &m);
    v.vx = 0;
    v.vy = 0;
    v.vz = t->x14;
    ApplyMatrix(&m, &v, (VECTOR *)m.t);
    m.t[0] += t->pos.vx;
    m.t[1] += t->pos.vy;
    m.t[2] += t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->vel.vz;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    if (t->frame < 8)
        c = t->frame * 13;
    else if (t->frame >= 21)
        c = 0x68 - (t->frame - 21) * 13;
    else
        c = 0x68;
    conf_circling_star_set.r = conf_circling_star_set.g = conf_circling_star_set.b = c;
    conf_packet = battle_draw_sprite_set(&conf_circling_star_set, D_801517C0->ot, 12, conf_packet);
    if (t->frame >= 29)
        t->state = -1;
    if (D_80062D98)
        return;
    t->vel.vx += t->vel.vy;
    t->frame++;
}

/* A star thrown up from the targets' middle: falls and bounces, turning. */
void conf_falling_star_task(void)
{
    ConfTask *t = (ConfTask *)&D_80162978[D_8015169C];
    SVECTOR r, unused;
    MATRIX m;
    VECTOR scale;
    unsigned char c;

    r.vx = 0;
    r.vy = t->x14;
    r.vz = 0;
    RotMatrix(&r, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->x18;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    if (t->frame < 6)
        c = t->frame * 17;
    else if (t->frame >= 21)
        c = 0x68 - (t->frame - 21) * 13;
    else
        c = 0x68;
    conf_falling_star_set.r = conf_falling_star_set.g = conf_falling_star_set.b = c;
    conf_packet = battle_draw_sprite_set(&conf_falling_star_set, D_801517C0->ot, 12, conf_packet);
    if (t->frame >= 29)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    t->vel.vy += t->x1C;
    t->x1C -= t->x1C >> 4;
    t->x14 += t->x16;
    if (t->pos.vy >= 0) {
        t->vel.vy = -(rand() % 80 + 250);
        t->x1C += rand() % 50;
        t->x16 = rand() % 48 + 16;
        if (t->x14 < 0)
            t->x16 = -t->x16;
    }
    t->frame++;
}

/* One target: 8 stars round its head on frame 17. */
void conf_one_target_task(void)
{
    ConfTask *t = (ConfTask *)&D_80162978[D_8015169C];
    ConfTask *p;
    int i, size;

    if (t->frame == 17) {
        size = 0xAAA;
        for (i = 0; i < 8; i++) {
            p = (ConfTask *)&D_80162978[battle_task_start(conf_circling_star_task)];
            p->pos = t->pos;
            p->vel.vx = i << 9;
            p->vel.vy = 0x55;
            p->vel.vz = size;
            p->x14 = t->vel.vz;
        }
        battle_sound(0x20, battle_pan_of(&t->pos), 0x19E);
    }
    if (t->frame >= 60)
        t->state = -1;
    t->frame++;
}

/* Several targets: 18 stars thrown up from their middle each frame 17-20, each turned the way it's thrown. */
void conf_targets_task(void)
{
    static const VECTOR ahead = { 0, 0, 0x1000 };
    ConfTask *t = (ConfTask *)&D_80162978[D_8015169C];
    ConfTask *p;
    VECTOR d, up, axis;
    int i, n, size;

    up = ahead;
    if (t->frame >= 17 && t->frame < 21) {
        size = 0xAAA;
        for (i = 0; i < 18; i++) {
            p = (ConfTask *)&D_80162978[battle_task_start(conf_falling_star_task)];
            p->pos = t->pos;
            d.vx = rand() % 4096 - 0x800;
            d.vy = 0;
            d.vz = rand() % 4096 - 0x800;
            VectorNormal(&d, &d);
            p->x14 = conf_angle_between(&up, &d, &axis);
            if (axis.vy < 0)
                p->x14 = -p->x14;
            p->x16 = 0;
            n = t->vel.vz + rand() % 448;
            p->vel.vx = p->pos.vx + (n * d.vx >> 12);
            p->vel.vy = 0;
            p->vel.vz = p->pos.vz + (n * d.vz >> 12);
            p->vel.vx = (p->vel.vx - p->pos.vx) / 16;
            p->vel.vy = -(rand() % 60 + 250);
            p->vel.vz = (p->vel.vz - p->pos.vz) / 16;
            p->x18 = size;
            p->x1C = -p->pos.vy / 24;
        }
    }
    if (t->frame == 17)
        battle_sound(0x20, battle_pan_of(&t->pos), 0x19E);
    if (t->frame >= 60)
        t->state = -1;
    t->frame++;
}

/* The stars' start: one target or their middle, then the stars' task and the lift. */
void conf_stars_begin_task(void)
{
    BattleTask *tasks;
    ConfTask *t, *p;
    SVECTOR head;
    int i, count, first, size;

    i = 0;
    count = 0;
    for (; i < 10; i++)
        if ((1 << i) & conf_targets && ++count == 1)
            first = i;
    D_80162978[D_8015169C].t.state = -1;
    tasks = D_80162978;
    t = (ConfTask *)&tasks[battle_task_start(conf_stars_task)];
    if (count == 1) {
        battle_bone_position(first, D_801518E4[first].bone[0], &t->pos);
        size = 0x460;
        battle_bone_position(first, D_801518E4[first].bone[10], &head);
        t->pos.vy = head.vy - 0x1C0;
        p = (ConfTask *)&D_80162978[battle_task_start(conf_one_target_task)];
    } else {
        battle_targets_middle(conf_targets, &t->pos);
        size = 0xA80;
        t->pos.vy = -0x620;
        p = (ConfTask *)&D_80162978[battle_task_start(conf_targets_task)];
    }
    p->pos = t->pos;
    p->vel.vz = size;
    t->pos.vy -= 0x2A0;
    t->vel.vx = (D_801518E4[conf_attacker].node.rot.vy + 0x800) & 0xFFF;
    t->x16 = 0x2A;
}

/* The jumper's start: from over the attacker, aimed at the first target (or ahead, at itself). */
void conf_jump_begin_task(void)
{
    BattleTask *tasks;
    ConfTask *t;
    SVECTOR head, r;
    MATRIX m;
    SVECTOR unused; /* the game's frame has 8 bytes no code uses */
    int i, count;

    i = 0;
    count = 0;
    for (; i < 10; i++)
        if ((1 << i) & conf_targets && ++count == 1)
            conf_first_target = i;
    D_80162978[D_8015169C].t.state = -1;
    tasks = D_80162978;
    t = (ConfTask *)&tasks[battle_task_start(conf_jump_task)];
    battle_bone_position(conf_attacker, D_801518E4[conf_attacker].bone[0], &t->pos);
    battle_bone_position(conf_attacker, D_801518E4[conf_attacker].bone[10], &head);
    t->pos.vy = head.vy - 0x460;
    t->x14 = D_801518E4[conf_attacker].node.rot.vy;
    t->x18 = 0x460;
    t->x1A = 0x2A;
    t->x1C = 0;
    t->x1E = 99;
    battle_bone_position(conf_first_target, D_801518E4[conf_first_target].bone[10], &conf_target_middle);
    if (conf_target_middle.vy >= 0)
        conf_target_middle.vy = -100;
    if (conf_attacker != conf_first_target) {
        conf_jump_way.vx = conf_target_middle.vx - t->pos.vx;
        conf_jump_way.vy = 0;
        conf_jump_way.vz = conf_target_middle.vz - t->pos.vz;
        VectorNormal(&conf_jump_way, &conf_jump_way);
    } else {
        r.vx = 0;
        r.vy = t->x14;
        r.vz = 0;
        RotMatrix(&r, &m);
        ApplyMatrixLV(&m, &conf_ahead, &conf_jump_way);
    }
    r.vx = 0;
    r.vy = t->x14;
    conf_jump_speed = 90;
    r.vz = 0;
    RotMatrix(&r, &m);
    ApplyMatrixLV(&m, &conf_jump_ahead, &conf_jump_ahead);
}

void conf_begin(int targets, int attacker, int jump)
{
    conf_flip_record = (int *)&D_80162978[battle_task_start(conf_flip_task)];
    battle_queue_tim(conf_texture, 0, 0, 0);
    battle_task_start(jump ? conf_jump_begin_task : conf_stars_begin_task);
    conf_targets = targets;
    conf_attacker = attacker;
}
