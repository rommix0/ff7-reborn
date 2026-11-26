/* MAGIC/LASER2.BIN: a constant, 0x801B0010-0x801B0EE0, then its texture, sprites, the lines and the packet buffers to
 * 0x801CD780. Built as ITO.BIN: from the attacker to each target, 4 frames apart, 10 beams fly out in a fan and leave
 * fading bands behind them, a ring flashes at the attacker and sparks burst on the target from frame 11 to 14; the hit
 * at frame 10. Sound 0x6C. GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* A flipbook as battle_draw_sprite_set draws it (BATTLE.X's). */
typedef struct {
    unsigned char *data; /* the frames from +8; +4 their count */
    unsigned int rgbc;
    unsigned short frame, clut;
} BattleSpriteSet;

/* A band a beam leaves: 8 frames, 40 high from a to b. */
typedef struct {
    short active, frame;
    SVECTOR a, b;
} Laser2Line;

typedef struct {
    short state, frame;
} Laser2Task;

/* The ring at the attacker, turned to face the target. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR rot;
} Laser2Ring;

/* A beam: flies at d for 10 frames, swinging out to amp, then turns about pos at spin, its radius shrinking; it
 * draws from pos at radius r and angle. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short dx, dy, dz;
    short pad12;
    short angle, spin;
    short r, amp;
} Laser2Beam;

/* A task the target's task starts, seen as the kind it starts. */
typedef union {
    Laser2Ring ring;
    Laser2Beam beam;
} Laser2Kid;

/* A target's task: from the attacker's bone to the target's. */
typedef struct {
    short state, frame;
    SVECTOR from;
    SVECTOR to;
    short pad14[4];
    short target;
} Laser2Target;

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(int id, int actor, int pan); /* the game passes ints */
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, void *p);
void RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
long RotAverage4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                 long *p, long *flag);
int ratan2(int y, int x);
int rsin(int a);
int rcos(int a);
int rand(void);

extern unsigned char D_800FA6D4; /* the attacker */

extern unsigned char laser2_texture[]; /* the texture */
extern int laser2_ring_frames;              /* the ring's flipbook's frame count */
extern int laser2_spark_frames;              /* the spark's */
extern short laser2_side;            /* 1, or -1 when a target stands nearer than the attacker */
extern BattleSpriteSet laser2_ring_sprite;  /* the ring */
extern BattleSpriteSet laser2_spark_sprite;  /* the spark */
extern Laser2Line laser2_lines[500];
extern unsigned char laser2_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *laser2_packet;                     /* the next free packet */

void laser2_begin(int targets, int attacker);

void laser2_start(int targets, int attacker)
{
    laser2_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void laser2_flip_task(void)
{
    Laser2Task *t = (Laser2Task *)&D_80162978[D_8015169C];

    laser2_packet = laser2_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void laser2_ring_task(void)
{
    MATRIX m;
    VECTOR scale = {0x1800, 0x1800, 0x1800};
    Laser2Ring *t = (Laser2Ring *)&D_80162978[D_8015169C];

    RotMatrixYXZ(&t->rot, &m);
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    laser2_ring_sprite.frame = t->frame % laser2_ring_frames;
    laser2_packet = battle_draw_sprite_set(&laser2_ring_sprite, D_801517C0->ot, 12, laser2_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 8)
        t->state = -1;
}

void laser2_spark_task(void)
{
    Laser2Ring *t = (Laser2Ring *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2000, 0);
    laser2_spark_sprite.frame = t->frame;
    laser2_packet = battle_draw_sprite_set(&laser2_spark_sprite, D_801517C0->ot, 12, laser2_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= laser2_spark_frames)
        t->state = -1;
}

Laser2Line *laser2_new_line(void)
{
    short i;

    for (i = 0; i < 500; i++) {
        if (!laser2_lines[i].active) {
            laser2_lines[i].active = 1;
            laser2_lines[i].frame = 0;
            return &laser2_lines[i];
        }
    }
    return 0;
}

/* Draws each band as a gouraud quad, its green and blue fading with its age. */
void laser2_draw_lines(void)
{
    SVECTOR v0, v1, v2, v3;
    long z, flag;
    POLY_G4 *p;
    Laser2Line *l;
    unsigned int shade;
    int otz;
    short i;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    for (i = 0; i < 500; i++) {
        if (!laser2_lines[i].active)
            continue;
        l = &laser2_lines[i];
        v0.vx = l->a.vx;
        v0.vy = l->a.vy + 20;
        v0.vz = l->a.vz;
        v2.vx = l->a.vx;
        v2.vy = l->a.vy - 20;
        v2.vz = l->a.vz;
        v1.vx = l->b.vx;
        v1.vy = l->b.vy + 20;
        v1.vz = l->b.vz;
        v3.vx = l->b.vx;
        v3.vy = l->b.vy - 20;
        v3.vz = l->b.vz;
        p = laser2_packet;
        otz = RotAverage4(&v0, &v1, &v2, &v3, (long *)&p->x0, (long *)&p->x1, (long *)&p->x2, (long *)&p->x3, &z,
                          &flag);
        if (otz > 0) {
            p->code = 0x3A;
            p->tag = 0x08000000;
            shade = 0x80 - laser2_lines[i].frame * 16;
            p->r0 = p->r1 = p->r2 = p->r3 = 0;
            p->g0 = p->g1 = p->g2 = p->g3 = shade << 16 >> 17; /* its low half, halved */
            p->b0 = p->b1 = p->b2 = p->b3 = shade;
            AddPrim(&D_801517C0->ot[otz >> 2], p);
            laser2_packet = p + 1;
        }
    }
}

void laser2_lines_task(void)
{
    Laser2Task *t = (Laser2Task *)&D_80162978[D_8015169C];
    short i;

    laser2_draw_lines();
    if (D_80062D98)
        return;
    for (i = 0; i < 500; i++) {
        if (laser2_lines[i].active && ++laser2_lines[i].frame == 8)
            laser2_lines[i].active = 0;
    }
    if (++t->frame == 30)
        t->state = -1;
}

void laser2_beam_point(Laser2Beam *t, SVECTOR *out)
{
    out->vx = t->pos.vx + (rcos(t->angle) * t->r >> 12);
    out->vy = t->pos.vy;
    out->vz = t->pos.vz + (rsin(t->angle) * t->r >> 12);
}

void laser2_beam_task(void)
{
    Laser2Beam *t = (Laser2Beam *)&D_80162978[D_8015169C];
    Laser2Line *line;
    SVECTOR unused[2]; /* the game's frame has room for it; nothing touches it */

    if (D_80062D98)
        return;
    line = laser2_new_line();
    if (line)
        laser2_beam_point(t, &line->a);
    if (t->frame < 10) {
        t->pos.vx += t->dx;
        t->pos.vy += t->dy;
        t->pos.vz += t->dz;
        t->r = rsin(t->frame * 200) * t->amp >> 12;
    } else {
        t->angle += t->spin;
        t->r -= t->r / 16;
    }
    if (line)
        laser2_beam_point(t, &line->b);
    if (++t->frame == 16)
        t->state = -1;
}

void laser2_target_task(void)
{
    Laser2Target *t = (Laser2Target *)&D_80162978[D_8015169C];
    Laser2Kid *k;
    SVECTOR v, top;
    MATRIX m;
    long flag;
    short i, y;

    if (D_80062D98)
        return;
    if (!t->frame) {
        k = (Laser2Kid *)&D_80162978[battle_task_start(laser2_ring_task)];
        k->ring.rot.vx = k->ring.rot.vz = 0;
        k->ring.rot.vy = ratan2(t->to.vx - t->from.vx, t->to.vz - t->from.vz);
        v.vx = v.vy = 0;
        v.vz = 400;
        RotMatrixYXZ(&k->ring.rot, &m);
        m.t[0] = m.t[1] = m.t[2] = 0;
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        RotTransSV(&v, &v, &flag);
        k->ring.pos.vx = t->from.vx + v.vx;
        k->ring.pos.vy = t->from.vy + v.vy;
        k->ring.pos.vz = t->from.vz + v.vz;
        k->ring.rot.vy -= 0x400;
        battle_bone_position(t->target, D_801518E4[t->target].bone[10], &top);
        y = top.vy - 200;
        for (i = 0; i < 10; i++) {
            k = (Laser2Kid *)&D_80162978[battle_task_start(laser2_beam_task)];
            k->beam.pos.vx = t->from.vx + v.vx;
            k->beam.pos.vy = t->from.vy + v.vy;
            k->beam.pos.vz = t->from.vz + v.vz;
            k->beam.dx = (t->to.vx - k->beam.pos.vx) / 10;
            k->beam.dy = ((short)(y / 10) * i - k->beam.pos.vy) / 10;
            k->beam.dz = (t->to.vz - k->beam.pos.vz) / 10;
            if (!(i & 1)) {
                k->beam.angle = rand() % 512 - 256;
                k->beam.spin = laser2_side * 384;
            } else {
                k->beam.angle = rand() % 512 + 0x700;
                k->beam.spin = -(laser2_side * 384);
            }
            k->beam.r = 0;
            k->beam.amp = (rsin(i * 204) * 900 >> 12) + 300;
        }
    }
    if (t->frame == 10)
        battle_queue_target_hit(t->target);
    if (t->frame >= 11 && t->frame <= 14) {
        k = (Laser2Kid *)&D_80162978[battle_task_start(laser2_spark_task)];
        battle_bone_position(t->target, D_801518E4[D_800FA6D4].bone[0], &k->ring.pos);
        k->ring.pos.vx += rand() % 1000 - 500;
        k->ring.pos.vy += rand() % 1000 - 500;
        k->ring.pos.vz += rand() % 1000 - 500;
    }
    if (++t->frame == 30)
        t->state = -1;
}

void laser2_target(int target, int attacker)
{
    Laser2Target *t = (Laser2Target *)&D_80162978[battle_task_start(laser2_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[8], &t->from);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    t->target = target;
    if (t->from.vz > t->to.vz)
        laser2_side = -1;
    battle_task_start(laser2_lines_task);
}

void laser2_begin(int targets, int attacker)
{
    short i;

    battle_task_start(laser2_flip_task);
    battle_queue_tim(laser2_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, laser2_target);
    battle_play_effect_at_actor(0x6C, attacker, 0x40);
    for (i = 0; i < 500; i++)
        laser2_lines[i].active = 0;
}
