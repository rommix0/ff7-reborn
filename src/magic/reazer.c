/* MAGIC/REAZER.BIN: its read-only data (a switch table, the bolts' start frames), 0x801B0034-0x801B2090, then its
 * texture and sprite; past the file its packet buffers, the twelve bolts and the effect's state. From frame 1 to 11
 * twelve bolts leave the attacker: each shoots out sideways for 8 frames, weaving, then turns and homes on a random
 * point around the (first) target, weaving less as it speeds up; one in sixteen (one in four when the attacker hits
 * itself) forks off for 12 more frames before it lands. Each is drawn as a tube of shaded quads along its last 24
 * points, fading toward red; where it lands a flash and every third landing sound 0xFA. Once 8 have landed, the
 * target is hit 15 frames later. Sound 0x62 at the start. Needs MASPSXFLAGS=--expand-div (its divides carry break
 * checks). */

#include "magic.h"

/* libgte's inline GTE steps, each on the registers the compiler picks. */
#ifdef NATIVE
#define gte_ldv0_r(v) gte_ldv0(v)
#define gte_ldv3(a, b, c)                                                                                              \
    (gte_write(0, ((unsigned int *)(a))[0]), gte_write(1, ((unsigned int *)(a))[1]),                                   \
     gte_write(2, ((unsigned int *)(b))[0]), gte_write(3, ((unsigned int *)(b))[1]),                                   \
     gte_write(4, ((unsigned int *)(c))[0]), gte_write(5, ((unsigned int *)(c))[1]))
#define gte_rtpt() gte_cmd(0x280030)
#define gte_rtps() gte_cmd(0x180001)
#define gte_avsz4() gte_cmd(0x168002E)
#define gte_stotz(p) (*(long *)(p) = gte_read(7))
#define gte_stsxy(p) (*(unsigned int *)(p) = gte_read(14))
#define gte_stsxy3(a, b, c)                                                                                            \
    (*(unsigned int *)(a) = gte_read(12), *(unsigned int *)(b) = gte_read(13), *(unsigned int *)(c) = gte_read(14))
#else
#define gte_ldv0_r(v) __asm__ volatile("lwc2 $0, 0(%0)\nlwc2 $1, 4(%0)" : : "r"(v))
#define gte_ldv3(a, b, c)                                                                                              \
    __asm__ volatile("lwc2 $0, 0(%0)\nlwc2 $1, 4(%0)\nlwc2 $2, 0(%1)\nlwc2 $3, 4(%1)\nlwc2 $4, 0(%2)\nlwc2 $5, 4(%2)"  \
                     :                                                                                                 \
                     : "r"(a), "r"(b), "r"(c))
#define gte_rtpt() __asm__ volatile("nop\nnop\n.word 0x4A280030")
#define gte_rtps() __asm__ volatile("nop\nnop\n.word 0x4A180001")
#define gte_avsz4() __asm__ volatile("nop\nnop\n.word 0x4B68002E")
#define gte_stotz(p) __asm__ volatile("swc2 $7, 0(%0)" : : "r"(p) : "memory")
#define gte_stsxy(p) __asm__ volatile("swc2 $14, 0(%0)" : : "r"(p) : "memory")
#define gte_stsxy3(a, b, c)                                                                                            \
    __asm__ volatile("swc2 $12, 0(%0)\nswc2 $13, 0(%1)\nswc2 $14, 0(%2)" : : "r"(a), "r"(b), "r"(c) : "memory")
#endif

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* libgte's colour. */
typedef struct {
    unsigned char r, g, b, cd;
} CVECTOR;

/* libgpu's two-colour line. */
typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char r1, g1, b1, p1;
    short x1, y1;
} LINE_G2;

/* The scratchpad's work while a bolt is drawn: a segment's ends, the square round its end turned along it and
 * projected (the last segment's kept), its colour and the matrices. */
typedef struct {
    int pad0;
    long p;
    long otz;
    long flag;
    SVECTOR v[4]; /* the square's corners */
    SVECTOR a, b; /* the segment's ends */
    long sxy[4];
    long sxy0[4]; /* the last segment's */
    long otz0;
    unsigned int col; /* a CVECTOR each */
    unsigned int dq; /* col faded toward the far colour */
    unsigned int dq0; /* the last segment's */
    MATRIX m; /* the turn from up to the segment, at its end */
    MATRIX w; /* m on the camera */
    VECTOR dir; /* the segment's direction */
    int padC0[3];
    int len; /* VectorNormal's square of its length */
    VECTOR axis;
} ReazerJob;

#define JOB ((ReazerJob *)0x1F800000)

/* A bolt (0x178 bytes, reazer_bolts[12]). Out: 8 frames sideways along out, weaving along toward; home: along to at
 * speed, weaving along out; forks: frames left flying on after a fork; then its trail is wiped from the tail. The
 * VECTORs' pads hold the weave's angle, its step and the step's slowing. */
typedef struct {
    int state; /* 0, 1 out, 2, 3 home, 4 landed, 5 its trail wiped, 6 done */
    int speed;
    int sway; /* the weave's size */
    int accel; /* added to speed each frame */
    int sway_step; /* added to sway */
    int dist; /* last frame's distance to aim */
    int forks;
    int pad1C[2];
    SVECTOR pos;
    SVECTOR aim; /* pad: the spread round the target */
    SVECTOR end; /* where it landed */
    VECTOR toward; /* at first toward aim; pad: the weave's angle */
    VECTOR out; /* sideways; pad: the angle's step */
    VECTOR to; /* toward aim when it turns; pad: what the step slows by */
    int near; /* closer than this (squared) it lands */
    int head, tail; /* of the trail */
    SVECTOR trail[24]; /* pad: 1 while it's part of the trail */
    int pad138[16];
} ReazerBolt;

/* The tasks: the run (pos the target's point, spread the bolts' spread, count those started), a bolt's task and a
 * flash. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short spread; /* a bolt's task: its bolt in pos.vx; the flash's size */
    short pad0E[3];
    short count;
} ReazerTask;

void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
int battle_pan_of(SVECTOR *v);
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
int SquareRoot0(int a);
int SquareRoot12(int a);
int ratan2(int y, int x);
int rsin(int a);
int rcos(int a);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
long RotAverage4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                 long *p, long *flag);
void DpqColor(CVECTOR *v0, int p, CVECTOR *v1);

extern unsigned short D_800D3544, D_800D3546; /* the renderer's two counters */
extern void (*D_80161EF0[100])(void); /* the effect tasks' functions */

extern unsigned char reazer_texture[]; /* the texture */
extern VECTOR reazer_up; /* up */
extern BattleSpriteSet reazer_flash; /* the flash */
extern unsigned char reazer_packets0[0xC000], reazer_packets1[0xC000]; /* the packets of this frame and the last */
extern void *reazer_packet; /* the next free packet */
extern int *reazer_flip; /* the flipping task's record */
extern int reazer_target; /* the target */
extern int reazer_attacker; /* the attacker */
extern int reazer_after_landings; /* frames since 8 bolts landed */
extern SVECTOR reazer_from; /* the attacker's point */
extern short reazer_speed; /* the bolts' first speed (x8) */
extern short reazer_landed; /* bolts landed */
extern short reazer_forks; /* forks */
extern ReazerBolt reazer_bolts[12];

void reazer_begin(int targets, int attacker);

/* Swaps the packet buffers each frame; ends when it's the last task running; nothing starts it. */
void reazer_flip_task_unused(void)
{
    reazer_packet = !D_800F8368 ? reazer_packets0 : reazer_packets1;
    if (D_80162080 < 2)
        *reazer_flip = -1;
}

void reazer_start(int targets, int attacker)
{
    reazer_begin(targets, attacker);
}

/* The turn from a to b: their cross product, normalised into axis, and the angle between them. */
int reazer_turn_between(VECTOR *a, VECTOR *b, VECTOR *axis)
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
/* Register allocation only: x and the constant 0x1000 swap t4 and t5 (as in every file that has it). */
void reazer_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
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
void reazer_axis_matrix(int angle, MATRIX *m, VECTOR *axis);
INCLUDE_ASM("asm/magic/reazer/nonmatchings/reazer", reazer_axis_matrix);
#endif

/* Moves p onto the plane through o with normal n; nothing here calls it. */
void reazer_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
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

/* How far below a, along up, the plane through b with normal n is; nothing here calls it. */
short reazer_plane_drop(SVECTOR *a, SVECTOR *b, VECTOR *n)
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

/* The flash where a bolt lands: its flipbook, 18 frames. */
void reazer_flash_task(void)
{
    ReazerTask *t = (ReazerTask *)&D_80162978[D_8015169C];

    reazer_flash.frame = t->frame;
    battle_place_scaled(&t->pos, t->spread, -(t->spread >> 3));
    reazer_packet = battle_draw_sprite_set(&reazer_flash, D_801517C0->ot, 12, reazer_packet);
    if (t->frame >= 17)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

void reazer_draw_tube(ReazerJob *job, int i, int n, int last);
void reazer_project_square(ReazerJob *job, int size, int on);

/* A bolt's task: moves it (see ReazerBolt), adds its point to the trail and draws the trail. */
#ifdef NON_MATCHING
/* Far off: 702 instructions vs 680, the switch and the trail loops laid out differently; the logic is the game's. */
void reazer_bolt_task(void)
{
    ReazerTask *t = (ReazerTask *)&D_80162978[D_8015169C];
    ReazerBolt *b = &reazer_bolts[t->pos.vx];
    SVECTOR v, p;
    VECTOR d, axis;
    MATRIX m;
    short frame = t->frame;
    int moved, dist, angle, k, i, j, n, r;

    moved = 0;
    switch (D_80062D98 ? 99 : b->state) {
    case 0:
        b->state = 1;
        b->speed = reazer_speed / 8;
        b->sway = reazer_speed + (reazer_speed >> 1);
    case 1:
        v.vx = b->speed * b->out.vx >> 12;
        v.vy = b->speed * b->out.vy >> 12;
        v.vz = b->speed * b->out.vz >> 12;
        b->pos.vx += v.vx;
        b->pos.vy += v.vy;
        b->pos.vz += v.vz;
        r = rsin((frame + 1) << 8) * b->sway >> 12;
        p.vx = b->pos.vx + (r * -b->toward.vx >> 12);
        p.vy = b->pos.vy + (r * -b->toward.vy >> 12);
        p.vz = b->pos.vz + (r * -b->toward.vz >> 12);
        moved = 1;
        if (frame == 7)
            b->state = 2;
        break;
    case 2:
        b->state = 3;
        b->speed = 0x1FB;
        b->accel = rand() % 14 + 12;
        b->sway_step = rand() % 8 + 8;
        b->forks = 0;
        b->to.vx = b->aim.vx - b->pos.vx;
        b->to.vy = b->aim.vy - b->pos.vy;
        b->to.vz = b->aim.vz - b->pos.vz;
        b->dist = VectorNormal(&b->to, &b->to);
        angle = reazer_turn_between(&b->toward, &b->to, &axis);
        reazer_axis_matrix(angle, &m, &axis);
        ApplyMatrixLV(&m, &b->out, &b->out);
        b->sway = angle * 2 + (angle >> 1) + rand() % 64;
        b->toward.pad = b->out.pad = 0x1000 / (rand() % 8 + 10);
        b->to.pad = rand() % 8 + 4;
    case 3:
        v.vx = b->speed * b->to.vx >> 12;
        v.vy = b->speed * b->to.vy >> 12;
        v.vz = b->speed * b->to.vz >> 12;
        b->pos.vx += v.vx;
        b->pos.vy += v.vy;
        b->pos.vz += v.vz;
        r = rsin(b->toward.pad) * b->sway >> 12;
        p.vx = b->pos.vx + (r * b->out.vx >> 12);
        p.vy = b->pos.vy + (r * b->out.vy >> 12);
        p.vz = b->pos.vz + (r * b->out.vz >> 12);
        moved = 1;
        b->speed += b->accel;
        b->sway += b->sway_step;
        b->toward.pad += b->out.pad;
        b->out.pad -= b->to.pad;
        if (b->forks) {
            if (++b->forks >= 12)
                b->state = 4;
            break;
        }
        d.vx = b->aim.vx - b->pos.vx;
        d.vy = b->aim.vy - b->pos.vy;
        d.vz = b->aim.vz - b->pos.vz;
        dist = VectorNormal(&d, &d);
        if (dist < b->near || b->dist < dist) {
            reazer_landed++;
            if (reazer_forks < 4) {
                if (reazer_target == reazer_attacker) {
                    r = rand() % 4;
                    reazer_forks = 0;
                } else
                    r = rand() % 16;
                if (r == 2) {
                    b->forks = 1;
                    reazer_forks++;
                    b->accel <<= 1;
                    break;
                }
            }
            b->state = 4;
            b->end = p;
        }
        b->dist = dist;
        break;
    case 4:
        b->state = 5;
        b->speed = frame;
        if (!b->forks) {
            ReazerTask *f = (ReazerTask *)&D_80162978[battle_task_start(reazer_flash_task)];

            f->pos = b->end;
            f->spread = (b->aim.pad << 12) / 300;
            if (reazer_landed % 3 == 1)
                battle_sound(0x29, battle_pan_of(&f->pos), 0xFA);
        }
    case 5:
        i = b->tail;
        b->trail[i].pad = 0;
        if (++i >= 24)
            i = 0;
        if (i == b->head)
            b->state = 6;
        b->tail = i;
        break;
    case 6:
        t->state = -1;
        break;
    }
    if (moved) {
        j = b->head;
        i = b->tail;
        b->trail[j] = p;
        b->trail[j].pad = 1;
        if (++j >= 24)
            j = 0;
        if (j == i) {
            b->trail[j].pad = 0;
            if (++i >= 24)
                i = 0;
        }
        b->head = j;
        b->tail = i;
    }
    i = b->tail;
    n = 0;
    JOB->b = b->trail[i];
    JOB->a = JOB->b;
    JOB->col = JOB->dq = 16;
    JOB->a.vx -= 100;
    JOB->a.vz -= 100;
    JOB->a.vy -= 100;
    reazer_project_square(JOB, 12, 0);
    for (j = i;; j++, n++) {
        if (j >= 24)
            j = 0;
        k = j + 1;
        if (k >= 24)
            k = 0;
        if (!b->trail[k].pad)
            break;
    }
    for (j = i, r = 1;; j++, r++) {
        if (j >= 24)
            j = 0;
        k = j + 1;
        if (k >= 24)
            k = 0;
        if (!b->trail[k].pad)
            break;
        JOB->a = b->trail[j];
        JOB->b = b->trail[k];
        for (i = 0; i < 4; i++)
            JOB->sxy0[i] = JOB->sxy[i];
        JOB->otz0 = JOB->otz;
        JOB->dq0 = JOB->dq;
        reazer_project_square(JOB, 0x30, 0);
        reazer_draw_tube(JOB, r, n, 0);
        if (r == n) {
            for (i = 0; i < 4; i++)
                JOB->sxy0[i] = JOB->sxy[i];
            JOB->otz0 = JOB->otz;
            reazer_project_square(JOB, 0x1A, 1);
            reazer_draw_tube(JOB, r, n, 1);
        }
    }
    if (!D_80062D98)
        t->frame++;
}
#else
void reazer_bolt_task(void);
INCLUDE_ASM("asm/magic/reazer/nonmatchings/reazer", reazer_bolt_task);
#endif

/* Draws the tube between the last square and this one: four semi-transparent shaded quads, from the last colour to
 * this one (the i-th of n segments fading toward red), or the cap at the tip. */
void reazer_draw_tube(ReazerJob *job, int i, int n, int last)
{
    POLY_G4 *p;
    unsigned int c0, c1;
    int k, k1, z;

    if (last) {
        c0 = job->dq0;
        c1 = job->dq;
    } else {
        SetFarColor(0x68, 0x28, 0x28);
        DpqColor((CVECTOR *)&job->col, 0x1000 / n * i, (CVECTOR *)&job->dq);
        c0 = job->dq;
        c1 = job->dq0;
    }
    z = (job->otz0 + job->otz) >> 3;
    p = reazer_packet;
    for (k = 0; k < 4; k++) {
        k1 = (k + 1) & 3;
        *(long *)&p->x0 = job->sxy[k];
        *(long *)&p->x1 = job->sxy[k1];
        *(long *)&p->x2 = job->sxy0[k];
        *(long *)&p->x3 = job->sxy0[k1];
        *(unsigned int *)&p->r0 = c0;
        *(unsigned int *)&p->r1 = c0;
        *(unsigned int *)&p->r2 = c1;
        *(unsigned int *)&p->r3 = c1;
        setlen(p, 8);
        setcode(p, 0x3A);
        addPrim(D_801517C0->ot + z, p);
        p++;
    }
    reazer_packet = p;
}

/* Projects the square of half-size size round the segment's end b, turned from up to the segment; with on, round a
 * point a quarter of its length on past b instead. */
#ifdef NON_MATCHING
/* Scheduling only: the game keeps the step in a1 and adds x first; tried temps and operand orders. */
void reazer_project_square(ReazerJob *job, int size, int on)
{
    int s;

    if (on) {
        s = SquareRoot0(job->len) >> 2;
        job->m.t[0] += s * job->dir.vx >> 12;
        job->m.t[1] += s * job->dir.vy >> 12;
        job->m.t[2] += s * job->dir.vz >> 12;
    } else {
        job->dir.vx = job->b.vx - job->a.vx;
        job->dir.vy = job->b.vy - job->a.vy;
        job->dir.vz = job->b.vz - job->a.vz;
        job->len = VectorNormal(&job->dir, &job->dir);
        reazer_axis_matrix(reazer_turn_between(&reazer_up, &job->dir, &job->axis), &job->m, &job->axis);
        job->m.t[0] = job->b.vx;
        job->m.t[1] = job->b.vy;
        job->m.t[2] = job->b.vz;
    }
    job->v[0].vx = 0;
    job->v[0].vy = -size;
    job->v[0].vz = 0;
    job->v[1].vx = size;
    job->v[1].vy = 0;
    job->v[1].vz = 0;
    job->v[2].vx = 0;
    job->v[2].vy = size;
    job->v[2].vz = 0;
    job->v[3].vx = -size;
    job->v[3].vy = 0;
    job->v[3].vz = 0;
    CompMatrix(&D_800FA63C.m, &job->m, &job->w);
    SetRotMatrix(&job->w);
    SetTransMatrix(&job->w);
    gte_ldv3(&job->v[0], &job->v[1], &job->v[2]);
    gte_rtpt();
    gte_stsxy3(&job->sxy[0], &job->sxy[1], &job->sxy[2]);
    gte_ldv0_r(&job->v[3]);
    gte_rtps();
    gte_stsxy(&job->sxy[3]);
    gte_avsz4();
    gte_stotz(&job->otz);
}
#else
void reazer_project_square(ReazerJob *job, int size, int on);
INCLUDE_ASM("asm/magic/reazer/nonmatchings/reazer", reazer_project_square);
#endif

/* A grey quad of half-size size across the segment a-b at a; nothing here calls it. */
void reazer_draw_quad(ReazerJob *job, int size)
{
    POLY_G4 *p;

    job->dir.vx = job->b.vx - job->a.vx;
    job->dir.vy = job->b.vy - job->a.vy;
    job->dir.vz = job->b.vz - job->a.vz;
    VectorNormal(&job->dir, &job->dir);
    reazer_axis_matrix(reazer_turn_between(&reazer_up, &job->dir, &job->axis), &job->m, &job->axis);
    job->v[0].vx = 0;
    job->v[0].vy = -size;
    job->v[0].vz = 0;
    job->v[1].vx = size;
    job->v[1].vy = 0;
    job->v[1].vz = 0;
    job->v[2].vx = -size;
    job->v[2].vy = 0;
    job->v[2].vz = 0;
    job->v[3].vx = 0;
    job->v[3].vy = size;
    job->v[3].vz = 0;
    ApplyMatrixSV(&job->m, &job->v[0], &job->v[0]);
    ApplyMatrixSV(&job->m, &job->v[1], &job->v[1]);
    ApplyMatrixSV(&job->m, &job->v[2], &job->v[2]);
    ApplyMatrixSV(&job->m, &job->v[3], &job->v[3]);
    job->v[0].vx += job->a.vx;
    job->v[0].vy += job->a.vy;
    job->v[0].vz += job->a.vz;
    job->v[1].vx += job->a.vx;
    job->v[1].vy += job->a.vy;
    job->v[1].vz += job->a.vz;
    job->v[2].vx += job->a.vx;
    job->v[2].vy += job->a.vy;
    job->v[2].vz += job->a.vz;
    job->v[3].vx += job->a.vx;
    job->v[3].vy += job->a.vy;
    job->v[3].vz += job->a.vz;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    p = reazer_packet;
    job->otz = RotAverage4(&job->v[0], &job->v[1], &job->v[2], &job->v[3], (long *)&p->x0, (long *)&p->x1,
                           (long *)&p->x2, (long *)&p->x3, &job->p, &job->flag);
    setlen(p, 8);
    *(unsigned int *)&p->r0 = 0x686868;
    *(unsigned int *)&p->r1 = 0x686868;
    *(unsigned int *)&p->r2 = 0x686868;
    *(unsigned int *)&p->r3 = 0x686868;
    setcode(p, 0x3A);
    addPrim(D_801517C0->ot + (job->otz >> 2), p);
    p++;
    reazer_packet = p;
}

/* A line from a to b; nothing here calls it. */
void reazer_draw_line(ReazerJob *job, SVECTOR *a, SVECTOR *b, unsigned int rgb)
{
    LINE_G2 *p;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    p = reazer_packet;
    job->otz = RotTransPers(a, (long *)&p->x0, &job->p, &job->flag);
    RotTransPers(b, (long *)&p->x1, &job->p, &job->flag);
    *(unsigned int *)&p->r0 = rgb;
    *(unsigned int *)&p->r1 = rgb;
    setlen(p, 4);
    setcode(p, 0x52);
    addPrim(D_801517C0->ot + (job->otz >> 2), p);
    p++;
    reazer_packet = p;
}

/* The run: starts the bolts on their frames, each from the attacker's point toward a random point round the
 * target's, first shooting out sideways in a random direction; the hit 15 frames after the 8th lands; done 5 later. */
#ifdef NON_MATCHING
/* The game keeps the loop index and its pointer on the stack and computes near inside the if (343 vs 285). */
void reazer_run_task(void)
{
    VECTOR d, e;
    MATRIX unused; /* the game's frame has room for one */
    short starts[12] = { 1, 1, 1, 2, 3, 3, 5, 6, 8, 9, 10, 11 };
    MATRIX m;
    ReazerTask *t = (ReazerTask *)&D_80162978[D_8015169C];
    ReazerBolt *b;
    int k, j, i, r, near, angle;

    if (D_80062D98)
        return;
    if (t->count < 12) {
        r = t->spread;
        for (k = 0; k < 12; k++) {
            if (t->frame == starts[k]) {
                near = (r >> 1) * (r >> 1);
                t->count = (i = t->count) + 1;
                ((ReazerTask *)&D_80162978[battle_task_start(reazer_bolt_task)])->pos.vx = i;
                b = &reazer_bolts[i];
                b->state = 0;
                b->pos = reazer_from;
                b->aim = b->end = t->pos;
                b->aim.vx += rand() % (r * 2) - r;
                b->aim.vy += rand() % (r * 2) - r;
                b->aim.vz += rand() % (r * 2) - r;
                b->aim.pad = r;
                b->near = near;
                b->head = 0;
                b->tail = 0;
                angle = rand() % 4096;
                d.vx = b->aim.vx - reazer_from.vx;
                d.vy = b->aim.vy - reazer_from.vy;
                d.vz = b->aim.vz - reazer_from.vz;
                e.vx = -d.vy - d.vz;
                e.vy = d.vx - d.vz;
                e.vz = d.vx + d.vy;
                VectorNormal(&d, &d);
                VectorNormal(&e, &e);
                reazer_axis_matrix(angle, &m, &d);
                ApplyMatrixLV(&m, &e, &e);
                b->toward = d;
                b->out = e;
                for (j = 23; j >= 0; j--)
                    b->trail[j].pad = 0;
            }
        }
    }
    if (reazer_landed >= 8) {
        if (reazer_after_landings == 15)
            battle_queue_target_hit(reazer_target);
        reazer_after_landings++;
    }
    if (reazer_after_landings >= 20)
        t->state = -1;
    t->frame++;
}
#else
void reazer_run_task(void);
INCLUDE_ASM("asm/magic/reazer/nonmatchings/reazer", reazer_run_task);
#endif

/* Starts the run at the target's hit bone; ends at once. */
void reazer_begin_task(void)
{
    BattleTask *tasks = D_80162978;
    ReazerTask *t;
    int r;

    D_80162978[D_8015169C].t.state = -1;
    t = (ReazerTask *)&tasks[battle_task_start(reazer_run_task)];
    battle_bone_position(reazer_target, D_801518E4[reazer_target].bone[0], &t->pos);
    r = D_801518E4[reazer_target].size + 0xAA;
    if (r > 0x4F2)
        r = 0x4F2;
    t->spread = r;
    t->count = 0;
    battle_bone_position(reazer_attacker, D_801518E4[reazer_attacker].bone[0], &reazer_from);
    reazer_speed = D_801518E4[reazer_attacker].size + 300;
    if (reazer_speed > 0x76C)
        reazer_speed = 0x76C;
}

/* Swaps the packet buffers each frame and ends when it's the last task running; also folds which task slots are
 * taken into the renderer's second counter. */
void reazer_flip_task(void)
{
    int i;

    reazer_packet = !D_800F8368 ? reazer_packets0 : reazer_packets1;
    if (D_80162080 < 2)
        *reazer_flip = -1;
    D_800D3544 = D_80162080;
    for (i = 0; i < 100; i++) {
        if (D_80161EF0[i])
            D_800D3546 = D_800D3546 << 8 | i;
    }
}

void reazer_begin(int targets, int attacker)
{
    int i, n;

    reazer_flip = (int *)&D_80162978[battle_task_start(reazer_flip_task)];
    battle_queue_tim(reazer_texture, 0, 0, 0);
    for (i = 0, n = 0; i < 10; i++) {
        if (targets >> i & 1 && ++n == 1)
            reazer_target = i;
    }
    reazer_attacker = attacker;
    reazer_after_landings = 0;
    reazer_landed = 0;
    reazer_forks = 0;
    battle_task_start(reazer_begin_task);
    battle_sound(0x28, battle_pan_of_targets(targets), 0x62);
}
