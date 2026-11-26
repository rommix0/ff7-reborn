/* MAGIC/ELEVATOR.BIN: 0x801B0000-0x801B1024, then its flipbook, triangles and tables to 0x801B1140, and past the file
 * its debris and packet buffers. A beam sweeps across a ring of radius 3000 round a point ahead of the scene for 45
 * frames: where it crosses the ring, grey shards burst out (falling and spinning, 15 frames each), with a flash and,
 * every other frame, a fan of shaded triangles; where it misses, a flash on the wall at x -3300. Sounds 0x227 on the
 * first crossing, 0x1E7 while it misses; rocks fly off enemy 4's bones 19 and 35. GCC 2.6.3, ASPSX 2.21, -G0, divides
 * checked (--expand-div). */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet. */
typedef struct {
    unsigned char *data;
    unsigned int rgbc;
    unsigned short frame, clut;
} BattleSpriteSet;

/* The main task and a flash: at pos, the flash drawn at scale (and pulled toward the camera by it). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short pad0C[4];
    short scale;
} ElevatorTask;

/* A shard of debris: life frames left (0 a free one), falling along vel, turning by spin. */
typedef struct {
    short life;
    short pad2;
    SVECTOR pos;
    SVECTOR vel;
    SVECTOR rot;
    SVECTOR spin;
} ElevatorShard;


/* libgte's DMPSX macros as this file has them: each operand copied to $12-$14 first, one statement per register. */
#ifdef NATIVE
unsigned int gte_read_ctrl(int reg);
#define gte_ldv3(r0, r1, r2)                                                                                           \
    (gte_write(0, ((unsigned int *)(r0))[0]), gte_write(1, ((unsigned int *)(r0))[1]),                                 \
     gte_write(2, ((unsigned int *)(r1))[0]), gte_write(3, ((unsigned int *)(r1))[1]),                                 \
     gte_write(4, ((unsigned int *)(r2))[0]), gte_write(5, ((unsigned int *)(r2))[1]))
#define gte_rtpt() gte_cmd(0x280030)
#define gte_avsz3() gte_cmd(0x158002D)
#define gte_stflg(p) (*(long *)(p) = gte_read_ctrl(31))
#define gte_stotz(p) (*(long *)(p) = gte_read(7))
#define gte_stdp(p) (*(long *)(p) = gte_read(8))
#define gte_stsxy3(r0, r1, r2)                                                                                         \
    (*(unsigned int *)(r0) = gte_read(12), *(unsigned int *)(r1) = gte_read(13), *(unsigned int *)(r2) = gte_read(14))
#else
#define gte_mv12(v) __asm__ volatile("move $12, %0" : : "r"(v) : "$12", "$15")
#define gte_mv13(v) __asm__ volatile("move $13, %0" : : "r"(v) : "$13")
#define gte_mv14(v) __asm__ volatile("move $14, %0" : : "r"(v) : "$14")
#define gte_ldv3(r0, r1, r2)                                                                                           \
    {                                                                                                                  \
        gte_mv12(r0);                                                                                                  \
        gte_mv13(r1);                                                                                                  \
        gte_mv14(r2);                                                                                                  \
        __asm__ volatile("lwc2 $0, 0($12)\nlwc2 $1, 4($12)\nlwc2 $2, 0($13)\nlwc2 $3, 4($13)\nlwc2 $4, 0($14)\n"       \
                         "lwc2 $5, 4($14)");                                                                           \
    }
#define gte_rtpt() __asm__ volatile("nop\nnop\n.word 0x4A280030")
#define gte_avsz3() __asm__ volatile("nop\nnop\n.word 0x4B58002D")
#define gte_stflg(p)                                                                                                   \
    {                                                                                                                  \
        gte_mv12(p);                                                                                                   \
        __asm__ volatile("cfc2 $13, $31\nnop\nsw $13, 0($12)" : : : "$13", "memory");                                  \
    }
#define gte_stotz(p)                                                                                                   \
    {                                                                                                                  \
        gte_mv12(p);                                                                                                   \
        __asm__ volatile("swc2 $7, 0($12)" : : : "memory");                                                            \
    }
#define gte_stdp(p)                                                                                                    \
    {                                                                                                                  \
        gte_mv12(p);                                                                                                   \
        __asm__ volatile("swc2 $8, 0($12)" : : : "memory");                                                            \
    }
#define gte_stsxy3(r0, r1, r2)                                                                                         \
    {                                                                                                                  \
        gte_mv12(r0);                                                                                                  \
        gte_mv13(r1);                                                                                                  \
        gte_mv14(r2);                                                                                                  \
        __asm__ volatile("swc2 $12, 0($12)\nswc2 $13, 0($13)\nswc2 $14, 0($14)" : : : "memory");                       \
    }
#endif

MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
int battle_pan_of(SVECTOR *v);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_weapon_rocks(int x4, int actor, MATRIX *bone, int y, int start, int count);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int SquareRoot0(int a);
int rsin(int a);
int rcos(int a);

extern SVECTOR elevator_ring_middle;        /* the ring's middle (x, z) */
extern SVECTOR elevator_shard_tri, D_801B10FC, D_801B1104; /* a shard's triangle */
extern BattleSpriteSet elevator_flash; /* the flash */
extern SVECTOR elevator_fan_tip;        /* the fan's tip */
extern SVECTOR elevator_spread;        /* a shard's spread */
extern VECTOR elevator_spread_scale;         /* its scale */
extern int elevator_sound_played;            /* set once sound 0x227 has played */
extern SVECTOR elevator_near, elevator_far; /* where the beam crosses the ring */
extern SVECTOR elevator_beam_dir;        /* the beam's direction */
extern int elevator_missed;            /* -1 while the beam misses the ring */
extern ElevatorShard elevator_shards[600];
extern unsigned char elevator_packets[2][0x10000]; /* the packets of this frame and the last */
extern void *elevator_packet;          /* the next free packet */
extern SVECTOR elevator_beam_start;        /* where the beam starts */
extern int elevator_cross_b;            /* the crossing's b: twice the start's offset from the middle along the beam */
extern int elevator_cross_c;            /* its c: the start's distance from the middle squared less the radius', 20.12 */
extern int elevator_start_dx, elevator_start_dz; /* the start's offset from the middle, x and z */

void elevator_begin(int targets, int attacker);

void elevator_start(int targets, int attacker)
{
    elevator_begin(targets, attacker);
}

/* Draws a shard (a grey triangle, darker as its life runs out) and moves it. */
void elevator_shard_draw(ElevatorShard *p);

#ifdef NON_MATCHING
/* Registers and order in the colour word: the game builds c << 16 | (c << 8 | 0x22000000) in a1 (two dozen ways of
 * writing it tried). */
void elevator_shard_draw(ElevatorShard *p)
{
    MATRIX *m = (MATRIX *)0x1F800000;
    long *otz = (long *)0x1F800020;
    long *flag = (long *)0x1F800024;
    POLY_F3 *poly;
    int c;

    RotMatrixYXZ(&p->rot, m);
    m->t[0] = p->pos.vx;
    m->t[1] = p->pos.vy;
    m->t[2] = p->pos.vz;
    gte_CompMatrix(&D_800FA63C.m, m, m);
    gte_SetRotMatrix(m);
    gte_SetTransMatrix(m);
    poly = elevator_packet;
    gte_ldv3(&elevator_shard_tri, &D_801B10FC, &D_801B1104);
    gte_rtpt();
    gte_stflg(flag);
    if (!(*flag & 0x60000)) {
        c = (p->life << 7) / 15;
        c = c | (c << 16 | (c << 8 | 0x22000000));
        gte_avsz3();
        gte_stotz(otz);
        gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
        *(unsigned int *)&poly->r0 = c;
        poly->tag = 0x04000000;
        AddPrim(&D_801517C0->ot[*otz >> 2], poly);
        elevator_packet = poly + 1;
    }
    p->pos.vx += p->vel.vx;
    p->pos.vy += p->vel.vy;
    p->pos.vz += p->vel.vz;
    p->vel.vx = p->vel.vx * 3 >> 2;
    p->vel.vy += 200;
    p->vel.vz = p->vel.vz * 3 >> 2;
    p->rot.vx += p->spin.vx;
    p->rot.vy += p->spin.vy;
    p->rot.vz += p->spin.vz;
    p->life--;
}
#else
INCLUDE_ASM("asm/magic/elevator/nonmatchings/elevator", elevator_shard_draw);
#endif

/* Runs the shards; ends once none is left and it's one of the last two tasks. */
void elevator_shards_task(void)
{
    ElevatorTask *t = (ElevatorTask *)&D_80162978[D_8015169C];
    int i, n;

    n = 0;
    for (i = 0; i < 600; i++) {
        if (elevator_shards[i].life) {
            elevator_shard_draw(&elevator_shards[i]);
            n++;
        }
    }
    if (!n && D_80162080 < 3)
        t->state = -1;
}

/* A free shard, given 15 frames of life; 0 with all 600 in use. */
ElevatorShard *elevator_new_shard(void)
{
    int i;

    for (i = 0; i < 600; i++) {
        if (!elevator_shards[i].life) {
            elevator_shards[i].life = 15;
            return &elevator_shards[i];
        }
    }
#ifdef NATIVE
    return 0; /* the game falls off the end here, its v0 then 0 */
#endif
}

/* A flash at pos, 4 frames of its flipbook. */
void elevator_flash_task(void)
{
    ElevatorTask *t = (ElevatorTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, t->scale, -(t->scale << 5) >> 12);
    elevator_flash.frame = (t->frame + 4) | 0x8000;
    elevator_packet = battle_draw_sprite_set(&elevator_flash, D_801517C0->ot, 12, elevator_packet);
    t->pos.vy = t->pos.vy; /* the game rewrites it unchanged */
    if (++t->frame >= 4)
        t->state = -1;
}

/* A fan of 8 shaded triangles at pos, facing away from the ring's middle, their ends at random lengths. */
void elevator_fan(SVECTOR *pos)
{
    SVECTOR d;
    MATRIX m;
    SVECTOR ends[8], *e;
    long dp, flag, otz;
    POLY_G3 *p;
    int i, r;

    d.vx = pos->vx - elevator_ring_middle.vx;
    d.vy = 0;
    d.vz = pos->vz - elevator_ring_middle.vz;
    battle_look_matrix(&d, &m);
    m.t[0] = pos->vx;
    m.t[1] = pos->vy;
    m.t[2] = pos->vz;
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    for (i = 0; i < 8; i++) {
        r = rand() % 500 + 1000;
        ends[i].vx = rsin(i << 9) * r >> 12;
        ends[i].vy = rcos(i << 9) * r >> 11;
        ends[i].vz = 0;
    }
    e = ends;
    p = elevator_packet;
    for (i = 0; i < 8; i++) {
        p->tag = 0x06000000;
        gte_ldv3(&e[i], &e[(i + 1) & 7], &elevator_fan_tip);
        gte_rtpt();
        gte_stsxy3(&p->x0, &p->x1, &p->x2);
        gte_stdp(&dp);
        gte_stflg(&flag);
        gte_avsz3();
        gte_stotz(&otz);
        *(unsigned int *)&p->r0 = 0x32000000;
        *(unsigned int *)&p->r1 = 0x30000000;
        *(unsigned int *)&p->r2 = 0x30808080;
        AddPrim(&D_801517C0->ot[otz >> 2], p);
        p++;
    }
    elevator_packet = p;
}

/* 20 shards burst out at at, thrown along dir spread at random, and a flash. */
void elevator_burst(SVECTOR *at, SVECTOR *dir)
{
    ElevatorShard *p;
    ElevatorTask *t;
    SVECTOR v; /* unused: the game's frame has room for it */
    MATRIX m;
    int i;

    for (i = 0; i < 20; i++) {
        p = elevator_new_shard();
        p->pos.vx = at->vx;
        p->pos.vy = at->vy;
        p->pos.vz = at->vz;
        elevator_spread.vy = rand() % 1792 - 896;
        elevator_spread.vx = rand() % 1792 - 896;
        RotMatrixYXZ(&elevator_spread, &m);
        ScaleMatrix(&m, &elevator_spread_scale);
        ApplyMatrixSV(&m, dir, &p->vel);
        p->rot.vx = p->rot.vy = p->rot.vz = 0;
        p->spin.vx = (rand() & 0x3FF) - 0x200;
        p->spin.vy = (rand() & 0x3FF) - 0x200;
        p->spin.vz = (rand() & 0x3FF) - 0x200;
    }
    t = (ElevatorTask *)&D_80162978[battle_task_start(elevator_flash_task)];
    t->pos = *at;
    t->scale = 0x1000;
}

/* Where the beam from elevator_beam_start along dir (1.0 = 0x1000) crosses the ring: near and far; -1 if it misses. */
int elevator_ring_cross(SVECTOR *dir, SVECTOR *near, SVECTOR *far)
{
    int d, k;

    elevator_cross_b = (dir->vx * elevator_start_dx + dir->vz * elevator_start_dz) * 2 >> 12;
    d = elevator_cross_b * elevator_cross_b - (elevator_cross_c << 14);
    if (d < 0)
        return -1;
    d = SquareRoot0(d);
    k = (-elevator_cross_b - d) / 2;
    near->vx = elevator_beam_start.vx + (dir->vx * k >> 12);
    near->vy = elevator_beam_start.vy + (dir->vy * k >> 12);
    near->vz = elevator_beam_start.vz + (dir->vz * k >> 12);
    k = (-elevator_cross_b + d) / 2;
    far->vx = elevator_beam_start.vx + (dir->vx * k >> 12);
    far->vy = elevator_beam_start.vy + (dir->vy * k >> 12);
    far->vz = elevator_beam_start.vz + (dir->vz * k >> 12);
    return 0;
}

/* The sweep, 45 frames: the beam turns from -0x300 to 0x200, wavering up and down. */
void elevator_sweep_task(void)
{
    ElevatorTask *t = (ElevatorTask *)&D_80162978[D_8015169C];
    ElevatorTask *n;
    int a, k;

    if (t->frame < 45) {
        a = t->frame * 0x500 / 45 - 0x300;
        elevator_beam_dir.vx = rsin(a);
        elevator_beam_dir.vy = rand() % 512 - 256;
        elevator_beam_dir.vz = rcos(a);
        elevator_missed = elevator_ring_cross(&elevator_beam_dir, &elevator_near, &elevator_far);
        if (!elevator_missed) {
            elevator_burst(&elevator_near, &elevator_beam_dir);
            elevator_burst(&elevator_far, &elevator_beam_dir);
            if (!(t->frame & 1)) {
                elevator_fan(&elevator_near);
                elevator_fan(&elevator_far);
            }
            if (!elevator_sound_played) {
                battle_sound(0x29, battle_pan_of(&elevator_near), 0x227);
                elevator_sound_played = 1;
            }
        } else {
            k = ((-3300 - elevator_beam_start.vx) << 12) / elevator_beam_dir.vx;
            elevator_near.vz = elevator_beam_start.vz + (elevator_beam_dir.vz * k >> 12);
            if (elevator_near.vz >= -3499 && elevator_near.vz < 700) {
                elevator_near.vx = -3300;
                elevator_near.vy = elevator_beam_start.vy + (elevator_beam_dir.vy * k >> 12);
                n = (ElevatorTask *)&D_80162978[battle_task_start(elevator_flash_task)];
                n->pos = elevator_near;
                n->scale = 0x4000;
            }
            if (!elevator_sound_played)
                battle_sound(0x28, battle_pan_of(&elevator_near), 0x1E7);
        }
    }
    if (++t->frame >= 45)
        t->state = -1;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void elevator_flip_task(void)
{
    ElevatorTask *t = (ElevatorTask *)&D_80162978[D_8015169C];

    elevator_packet = elevator_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void elevator_begin(int targets, int attacker)
{
    int dx, dz, i;

    elevator_beam_start.vx = 0;
    elevator_beam_start.vy = -1000;
    elevator_beam_start.vz = -4500;
    elevator_start_dx = dx = elevator_beam_start.vx - elevator_ring_middle.vx;
    elevator_start_dz = dz = elevator_beam_start.vz - elevator_ring_middle.vz;
    elevator_cross_c = (dx * dx + dz * dz - 3000 * 3000) >> 12;
    for (i = 0; i < 600; i++)
        elevator_shards[i].life = 0;
    battle_task_start(elevator_flip_task);
    battle_task_start(elevator_sweep_task);
    battle_task_start(elevator_shards_task);
    battle_weapon_rocks(0, 0, &D_801518E4[4].bones[19].m, 1500, 0, 45);
    battle_weapon_rocks(0, 0, &D_801518E4[4].bones[35].m, 1500, 0, 45);
}
