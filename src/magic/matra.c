/* MAGIC/MATRA.BIN, Matra Magic: 0x801B0000-0x801B20D4 (a switch table first), then its texture, sprites, the missile
 * model, two packet buffers, and past them the missiles, the targets and the launcher's state. The targets are taken
 * in a shuffled order, a missile a frame (each target up to 8) from the attacker's bone 0: a missile weaves out
 * sideways for 11 frames, then turns and homes on a random point round its target, leaving a trail of shaded quads,
 * and bursts there (sound 0xFA for the 1st and 4th at a target); 15 frames after the last missile is out the targets
 * are hit. Sound 0x82. GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* libgte's inline macros as this file has them: straight from pointers' registers, single GTE moves and commands;
 * the NATIVE forms run them on the PC's GTE (BRIZAG2's). */
#ifdef NATIVE
#define gte_SetRotMatrix_r(r) gte_SetRotMatrix(r)
#define gte_SetTransMatrix_r(r) gte_SetTransMatrix(r)
#define gte_ldv0_r(v) gte_ldv0(v)
#define gte_ldv3(a, b, c)                                                                                              \
    (gte_ldv0(a), gte_write(2, ((unsigned int *)(b))[0]), gte_write(3, ((unsigned int *)(b))[1]),                      \
     gte_write(4, ((unsigned int *)(c))[0]), gte_write(5, ((unsigned int *)(c))[1]))
#define gte_rtpt() gte_cmd(0x280030)
#define gte_rtps() gte_cmd(0x180001)
#define gte_avsz4() gte_cmd(0x168002E)
#define gte_dpcs() gte_cmd(0x780010)
#define gte_stotz(p) (*(int *)(p) = gte_read(7))
#define gte_stsxy(p) (*(int *)(p) = gte_read(14))
#define gte_stsxy3(a, b, c) (*(int *)(a) = gte_read(12), *(int *)(b) = gte_read(13), *(int *)(c) = gte_read(14))
#define gte_ldrgb(p) gte_write(6, *(unsigned int *)(p))
#define gte_lddp(v) gte_write(8, (v))
#define gte_strgb(p) (*(unsigned int *)(p) = gte_read(22))
#define gte_SetFarColor(r, g, b) (gte_write_ctrl(21, (r) << 4), gte_write_ctrl(22, (g) << 4), gte_write_ctrl(23, (b) << 4))
#else
#define gte_SetRotMatrix_r(r)                                                                                          \
    __asm__ volatile("lw $12, 0(%0)\nlw $13, 4(%0)\nctc2 $12, $0\nctc2 $13, $1\nlw $12, 8(%0)\nlw $13, 12(%0)\n"       \
                     "lw $14, 16(%0)\nctc2 $12, $2\nctc2 $13, $3\nctc2 $14, $4"                                         \
                     :                                                                                                 \
                     : "r"(r)                                                                                          \
                     : "$12", "$13", "$14")
#define gte_SetTransMatrix_r(r)                                                                                        \
    __asm__ volatile("lw $12, 20(%0)\nlw $13, 24(%0)\nctc2 $12, $5\nlw $14, 28(%0)\nctc2 $13, $6\nctc2 $14, $7"         \
                     :                                                                                                 \
                     : "r"(r)                                                                                          \
                     : "$12", "$13", "$14")
#define gte_ldv0_r(v) __asm__ volatile("lwc2 $0, 0(%0)\nlwc2 $1, 4(%0)" : : "r"(v))
#define gte_ldv3(a, b, c)                                                                                              \
    __asm__ volatile("lwc2 $0, 0(%0)\nlwc2 $1, 4(%0)\nlwc2 $2, 0(%1)\nlwc2 $3, 4(%1)\nlwc2 $4, 0(%2)\nlwc2 $5, 4(%2)" \
                     :                                                                                                 \
                     : "r"(a), "r"(b), "r"(c))
#define gte_rtpt() __asm__ volatile("nop\nnop\n.word 0x4A280030")
#define gte_rtps() __asm__ volatile("nop\nnop\n.word 0x4A180001")
#define gte_avsz4() __asm__ volatile("nop\nnop\n.word 0x4B68002E")
#define gte_dpcs() __asm__ volatile("nop\nnop\n.word 0x4A780010")
#define gte_stotz(p) __asm__ volatile("swc2 $7, 0(%0)" : : "r"(p) : "memory")
#define gte_stsxy(p) __asm__ volatile("swc2 $14, 0(%0)" : : "r"(p) : "memory")
#define gte_stsxy3(a, b, c)                                                                                            \
    __asm__ volatile("swc2 $12, 0(%0)\nswc2 $13, 0(%1)\nswc2 $14, 0(%2)" : : "r"(a), "r"(b), "r"(c) : "memory")
#define gte_ldrgb(p) __asm__ volatile("lwc2 $6, 0(%0)" : : "r"(p))
#define gte_lddp(v) __asm__ volatile("mtc2 %0, $8" : : "r"(v))
#define gte_strgb(p) __asm__ volatile("swc2 $22, 0(%0)" : : "r"(p) : "memory")
#define gte_SetFarColor(r, g, b)                                                                                       \
    __asm__ volatile("sll $12, %0, 4\nsll $13, %1, 4\nsll $14, %2, 4\nctc2 $12, $21\nctc2 $13, $22\nctc2 $14, $23"     \
                     :                                                                                                 \
                     : "r"(r), "r"(g), "r"(b)                                                                          \
                     : "$12", "$13", "$14")
#endif

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* libgpu's two-colour line. */
typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char r1, g1, b1, p1;
    short x1, y1;
} LINE_G2;

/* A missile (0xD8 bytes): state 0-1 weaving out along dir, swaying along -side; 2-3 homing along aim, swaying along
 * dir; 4 the burst; 5 its trail shrinking; 6 done; -1 free. Its trail is the last 6 places it was drawn (pad set
 * while a place is in the trail), from tail to head. */
typedef struct {
    int state;
    int speed;
    int sway;      /* how far it sways */
    int accel;     /* added to speed a frame */
    int sway_step; /* added to sway a frame */
    int dist;      /* its distance to the target, squared */
    int x18;
    int pad1C[2];
    SVECTOR pos;    /* pad: the attacker's size */
    SVECTOR target; /* pad: the target's reach */
    SVECTOR end;    /* where it burst */
    VECTOR side;    /* pad: the sway's phase */
    VECTOR dir;     /* pad: added to the phase a frame */
    VECTOR aim;     /* pad: taken off that a frame */
    int near;       /* close enough to the target, squared */
    int head, tail;
    SVECTOR trail[6];
    int padA8[12];
} MatraMissile;

/* A target: its hit bone (pad: how far round it the missiles aim) and the missiles sent to it. */
typedef struct {
    int id;
    SVECTOR pos;
    int shots;
    int pad10;
} MatraTarget;

/* The tasks: a missile's (index its record, sound set for the 1st and 4th at a target), the launcher's (slot the
 * next record to try). */
typedef struct {
    short state, frame;
    short index, sound;
    short pad8[6];
    short slot;
} MatraTask;

/* The scratchpad's work while a trail is drawn: a section's 4 corners, its ends, the corners projected (the last
 * section's kept), the colours and the section's matrices. */
typedef struct {
    int pad0;
    long p;
    long otz;
    long flag;
    SVECTOR c[4];
    SVECTOR a, b;
    long sxy[4];
    long sxy0[4];
    long otz0;
    unsigned int col;
    unsigned int dq; /* col faded toward the far colour */
    unsigned int dq0; /* the last section's */
    int pad70[4];
    MATRIX m; /* along the section, at a */
    MATRIX w; /* m in the camera */
    VECTOR dir;
    int padD0[3];
    int len2; /* the section's length, squared */
    VECTOR axis;
} MatraJob;
#define JOB ((MatraJob *)0x1F800000)

/* A burst: where, how big. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short scale;
} MatraBurst;
#define DRAW ((BattleDraw *)0x1F800000)

MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
int SquareRoot0(int a);
int SquareRoot12(int a);
int ratan2(int y, int x);
int RotTransPers(SVECTOR *v0, long *sxy, long *p, long *flag);
int rand(void);
int rsin(int a);
int rcos(int a);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, void *p);
void battle_queue_tim(void *tim, short page, short x, short y);
int battle_pan_of(SVECTOR *v);

extern unsigned char matra_tim[];  /* the texture (a TIM) */
extern unsigned char matra_head_model[];  /* the missile's head */
extern VECTOR matra_ahead;           /* ahead: 0, 0, -1 */
extern VECTOR matra_facing;           /* the same, turned as the attacker faces; nothing reads it */
extern BattleSpriteSet matra_burst_sprites;  /* a burst */
extern unsigned char matra_packets0[0x12000], matra_packets1[0x12000]; /* the packets of this frame and the last */
extern void *matra_packet;            /* the next free packet */
extern int *matra_flip;             /* the flip task's record */
extern int matra_target_count;              /* how many targets */
extern int matra_attacker;              /* the attacker */
extern int matra_hit_clock;              /* frames since every missile was out */
extern SVECTOR matra_origin;          /* the attacker's bone 0; pad its size */
extern short matra_weave;            /* how far the missiles weave out */
extern short matra_head_scale;            /* the missile's head's scale */
extern short D_801DC8B4, D_801DC8B8;
extern MatraMissile matra_missiles[28];
extern MatraTarget matra_targets[6];
extern int matra_order[6];           /* the targets' order */
extern int matra_fired;              /* the missiles out of this round */
extern int matra_round;              /* 1 a new round is due, 0 launching, 2 every target has its 8 */

void matra_begin(int targets, int attacker);
void matra_burst_task(void);
void matra_draw_section(MatraJob *job, int seg, int count, int stored);
void matra_section_corners(MatraJob *job, int w, int moved);
void matra_draw_head(MatraJob *job);
void matra_launcher_task(void);
void matra_begin_task(void);

/* Picks the frame's packet buffer; ends when it's the last task running. */
void matra_flip_task(void)
{
    matra_packet = !D_800F8368 ? matra_packets0 : matra_packets1;
    if (D_80162080 < 2)
        *matra_flip = -1;
}

void matra_start(int targets, int attacker)
{
    matra_begin(targets, attacker);
}

/* The turn from a to b: their cross product, normalised into axis, and the angle between them. */
int matra_turn_between(VECTOR *a, VECTOR *b, VECTOR *axis)
{
    VECTOR unused; /* the game's frame has room for one */
    int dot = (a->vx * b->vx + a->vy * b->vy + a->vz * b->vz) >> 12;
    int angle;

    OuterProduct12(a, b, axis);
    angle = ratan2(SquareRoot12((axis->vx * axis->vx + axis->vy * axis->vy + axis->vz * axis->vz) >> 12), dot);
    VectorNormal(axis, axis);
    return angle;
}

/* The rotation by angle about a unit axis. */
void matra_axis_matrix(int angle, MATRIX *m, VECTOR *axis);

#ifdef NON_MATCHING
/* Two temporaries swap: the game keeps x in t4 and 0x1000 in t5 (as in every copy of it so far). */
void matra_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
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
INCLUDE_ASM("asm/magic/matra/nonmatchings/matra", matra_axis_matrix);
#endif

/* Moves p onto the plane through o with normal n; nothing here calls it. */
void matra_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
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
short matra_plane_drop(SVECTOR *a, SVECTOR *b, VECTOR *n)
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

/* A burst where a missile struck, 11 frames. */
void matra_burst_task(void)
{
    MatraBurst *t = (MatraBurst *)&D_80162978[D_8015169C];

    matra_burst_sprites.frame = t->frame;
    battle_place_scaled(&t->pos, t->scale, -(t->scale >> 3));
    matra_packet = battle_draw_sprite_set(&matra_burst_sprites, D_801517C0->ot, 12, matra_packet);
    if (t->frame >= 11)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

/* A missile: moves by its state, adds its drawn place to its trail, draws the trail and, while flying, its head. */
void matra_missile_task(void);

#ifdef NON_MATCHING
/* Scheduling at the switch: the game keeps the state in v0 with 99 in the paused branch's delay slot, this C puts it
 * in a0 and hoists the 99 (a dozen forms of the state tried); one instruction longer. */
void matra_missile_task(void)
{
    MatraTask *t = (MatraTask *)&D_80162978[D_8015169C];
    MatraJob *job = JOB;
    MatraMissile *m = &matra_missiles[t->index];
    MatraBurst *s;
    SVECTOR step, spare1, point, spare2;
    VECTOR v, spare3;
    MATRIX turn;
    short frame = t->frame;
    short state;
    /* The game reuses its variables: add is also the trail's count; i the turn's angle, the distance, the trail's head
     * and its index; j the sway, the trail's tail and the next index; seg the tail where drawing starts. */
    int add, i, j, k, seg;

    state = D_80062D98 ? 99 : m->state;
    add = 0;
    switch (state) {
    case 0:
        m->state = 1;
        m->sway = matra_weave + (matra_weave >> 1);
        m->speed = (short)(matra_weave / 10);
    case 1:
        step.vx = m->speed * m->dir.vx >> 12;
        step.vy = m->speed * m->dir.vy >> 12;
        step.vz = m->speed * m->dir.vz >> 12;
        m->pos.vx += step.vx;
        m->pos.vy += step.vy;
        m->pos.vz += step.vz;
        j = rsin((frame + 1) * 170) * m->sway >> 12;
        point.vx = m->pos.vx + (j * -m->side.vx >> 12);
        point.vy = m->pos.vy + (j * -m->side.vy >> 12);
        point.vz = m->pos.vz + (j * -m->side.vz >> 12);
        add = 1;
        if (frame == 11)
            m->state = 2;
        break;
    case 2:
        m->state = 3;
        m->speed = 0x25B;
        m->accel = rand() % 14 + 16;
        m->sway_step = rand() % 12 + 12;
        m->x18 = 0;
        m->aim.vx = m->target.vx - m->pos.vx;
        m->aim.vy = m->target.vy - m->pos.vy;
        m->aim.vz = m->target.vz - m->pos.vz;
        m->dist = VectorNormal(&m->aim, &m->aim);
        i = matra_turn_between(&m->side, &m->aim, &v);
        matra_axis_matrix(i, &turn, &v);
        ApplyMatrixLV(&turn, &m->dir, &m->dir);
        m->sway = i * 2 + (i >> 1);
        m->side.pad = m->dir.pad = 0x1000 / (rand() % 8 + 10);
        m->aim.pad = rand() % 8 + 6;
    case 3:
        step.vx = m->speed * m->aim.vx >> 12;
        step.vy = m->speed * m->aim.vy >> 12;
        step.vz = m->speed * m->aim.vz >> 12;
        m->pos.vx += step.vx;
        m->pos.vy += step.vy;
        m->pos.vz += step.vz;
        j = rsin(m->side.pad) * m->sway >> 12;
        point.vx = m->pos.vx + (j * m->dir.vx >> 12);
        point.vy = m->pos.vy + (j * m->dir.vy >> 12);
        point.vz = m->pos.vz + (j * m->dir.vz >> 12);
        add = 1;
        m->speed += m->accel;
        m->sway += m->sway_step;
        m->side.pad += m->dir.pad;
        m->dir.pad -= m->aim.pad;
        v.vx = m->target.vx - m->pos.vx;
        v.vy = m->target.vy - m->pos.vy;
        v.vz = m->target.vz - m->pos.vz;
        i = VectorNormal(&v, &v);
        if (i < m->near || m->dist < i) {
            m->state = 4;
            m->end = point;
        }
        m->dist = i;
        break;
    case 4:
        m->state = 5;
        m->speed = frame;
        s = (MatraBurst *)&D_80162978[battle_task_start(matra_burst_task)];
        if (t->sound)
            battle_sound(0x29, battle_pan_of(&s->pos), 0xFA);
        s->pos = m->end;
        s->scale = (m->target.pad << 12) / 300;
    case 5:
        j = m->tail;
        m->trail[j++].pad = 0;
        if (j >= 6)
            j = 0;
        if (j == m->head)
            m->state = 6;
        m->tail = j;
        break;
    case 6:
        t->state = -1;
        m->state = -1;
        break;
    }
    if (add) {
        i = m->head;
        j = m->tail;
        m->trail[i] = point;
        m->trail[i++].pad = 1;
        if (i >= 6)
            i = 0;
        if (i == j) {
            m->trail[i].pad = 0;
            j = i + 1;
            if (j >= 6)
                j = 0;
        }
        m->head = i;
        m->tail = j;
    }
    seg = m->tail;
    add = 0;
    job->b = m->trail[seg];
    job->a = job->b;
    job->col = job->dq = 0x0C0C0C;
    job->a.vx -= 100;
    job->a.vy -= 100;
    job->a.vz -= 100;
    matra_section_corners(job, 12, 0);
    for (i = seg;; i++, add++) {
        if (i >= 6)
            i = 0;
        j = i + 1;
        if (j >= 6)
            j = 0;
        if (!m->trail[j].pad)
            break;
    }
    for (i = seg, seg = 1;; i++, seg++) {
        if (i >= 6)
            i = 0;
        j = i + 1;
        if (j >= 6)
            j = 0;
        if (!m->trail[j].pad)
            break;
        job->a = m->trail[i];
        job->b = m->trail[j];
        for (k = 0; k < 4; k++)
            job->sxy0[k] = job->sxy[k];
        job->otz0 = job->otz;
        job->dq0 = job->dq;
        matra_section_corners(job, 48, 0);
        matra_draw_section(job, seg, add, 0);
        if (seg == add && m->state < 4)
            matra_draw_head(JOB);
    }
    if (frame >= 55) {
        t->state = -1;
        m->state = -1;
    }
    if (!D_80062D98)
        t->frame++;
}
#else
INCLUDE_ASM("asm/magic/matra/nonmatchings/matra", matra_missile_task);
#endif

/* A section of the trail: four shaded quads between this section's corners and the last's, faded by how far along the
 * trail it is (or with the colours already worked out, if stored). */
void matra_draw_section(MatraJob *job, int seg, int count, int stored)
{
    POLY_G4 *p;
    unsigned int c0, c1;
    int k, z;

    if (stored) {
        c0 = job->dq0;
        c1 = job->dq;
    } else {
        gte_SetFarColor(0x60, 0x60, 0x60);
        k = 0x1000 / count * seg; /* the game reuses k for the fade */
        gte_ldrgb(&job->col);
        gte_lddp(k);
        gte_dpcs();
        gte_strgb(&job->dq);
        c0 = job->dq;
        c1 = job->dq0;
    }
    p = matra_packet;
    z = (job->otz0 + job->otz) >> 3;
    for (k = 0; k < 4; k++, p++) {
        *(long *)&p->x0 = job->sxy[k];
        *(long *)&p->x1 = job->sxy[(k + 1) & 3];
        *(long *)&p->x2 = job->sxy0[k];
        *(long *)&p->x3 = job->sxy0[(k + 1) & 3];
        *(unsigned int *)&p->r0 = c0;
        *(unsigned int *)&p->r1 = c0;
        *(unsigned int *)&p->r2 = c1;
        *(unsigned int *)&p->r3 = c1;
        setlen(p, 8);
        setcode(p, 0x3A);
        addPrim(D_801517C0->ot + z, p);
    }
    matra_packet = p;
}

/* A section's corners, w out round the line from a to b (or the last section moved on along it, if moved), projected. */
void matra_section_corners(MatraJob *job, int w, int moved)
{
    if (moved) {
        moved = SquareRoot0(job->len2) >> 2; /* the game reuses moved for the length */
        job->m.t[0] += moved * job->dir.vx >> 12;
        job->m.t[1] += moved * job->dir.vy >> 12;
        job->m.t[2] += moved * job->dir.vz >> 12;
    } else {
        job->dir.vx = job->b.vx - job->a.vx;
        job->dir.vy = job->b.vy - job->a.vy;
        job->dir.vz = job->b.vz - job->a.vz;
        job->len2 = VectorNormal(&job->dir, &job->dir);
        matra_axis_matrix(matra_turn_between(&matra_ahead, &job->dir, &job->axis), &job->m, &job->axis);
        job->m.t[0] = job->b.vx;
        job->m.t[1] = job->b.vy;
        job->m.t[2] = job->b.vz;
    }
    job->c[0].vx = 0;
    job->c[0].vy = -w;
    job->c[0].vz = 0;
    job->c[1].vx = w;
    job->c[1].vy = 0;
    job->c[1].vz = 0;
    job->c[2].vx = 0;
    job->c[2].vy = w;
    job->c[2].vz = 0;
    job->c[3].vx = -w;
    job->c[3].vy = 0;
    job->c[3].vz = 0;
    CompMatrix(&D_800FA63C.m, &job->m, &job->w);
    gte_SetRotMatrix_r(&job->w);
    gte_SetTransMatrix_r(&job->w);
    gte_ldv3(&job->c[0], &job->c[1], &job->c[2]);
    gte_rtpt();
    gte_stsxy3(&job->sxy[0], &job->sxy[1], &job->sxy[2]);
    gte_ldv0_r(&job->c[3]);
    gte_rtps();
    gte_stsxy(&job->sxy[3]);
    gte_avsz4();
    gte_stotz(&job->otz);
}

/* The missile's head, a quarter of the last section on from its start. */
void matra_draw_head(MatraJob *job)
{
    VECTOR scale;
    int len;

    len = SquareRoot0(job->len2) >> 2;
    job->m.t[0] += len * job->dir.vx >> 12;
    job->m.t[1] += len * job->dir.vy >> 12;
    job->m.t[2] += len * job->dir.vz >> 12;
    scale.vx = scale.vy = scale.vz = matra_head_scale;
    ScaleMatrix(&job->m, &scale);
    CompMatrix(&D_800FA63C.m, &job->m, &job->w);
    gte_SetRotMatrix_r(&job->w);
    gte_SetTransMatrix_r(&job->w);
    DRAW->model = matra_head_model;
    DRAW->flags = 0x80;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    matra_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, matra_packet);
}

/* A line from a to b; nothing here calls it. */
void matra_draw_line(MatraJob *job, SVECTOR *a, SVECTOR *b, unsigned int rgb)
{
    LINE_G2 *p;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    p = matra_packet;
    job->otz = RotTransPers(a, (long *)&p->x0, &job->p, &job->flag);
    RotTransPers(b, (long *)&p->x1, &job->p, &job->flag);
    *(unsigned int *)&p->r0 = rgb;
    *(unsigned int *)&p->r1 = rgb;
    setlen(p, 4);
    setcode(p, 0x52);
    addPrim(D_801517C0->ot + (job->otz >> 2), p);
    p++;
    matra_packet = p;
}

/* The launcher: shuffles the targets each round, then a missile a frame at the next in the order; once every target
 * has 8, the hit 15 frames on, done 5 after. */
void matra_launcher_task(void)
{
    MatraTask *t = (MatraTask *)&D_80162978[D_8015169C];
    MatraTask *n;
    SVECTOR *o;
    VECTOR u, w;
    MATRIX turn;
    /* The game reuses its variables: reach is also the shuffle's count left and the count of full targets, slot the
     * swap's spare, spread the index swapped with, near the turn and the trail's index. */
    int i, slot, tg, near, reach, spread;

    if (D_80062D98)
        return;
    if (matra_round == 1) {
        switch (matra_target_count) {
        case 1:
            matra_order[0] = 0;
            break;
        case 0:
            break;
        case 2:
            i = rand() % 2;
            matra_order[0] = i;
            matra_order[1] = (i + 1) & 1;
            break;
        default:
            for (i = 0; i < matra_target_count; i++)
                matra_order[i] = i;
            for (i = 0; i < matra_target_count; i++) {
                reach = matra_target_count - i;
                if (reach < 2)
                    break;
                spread = rand() % reach + i;
                slot = matra_order[i];
                matra_order[i] = matra_order[spread];
                matra_order[spread] = slot;
            }
            break;
        }
        matra_round = 0;
        matra_fired = 0;
    }
    if (!matra_round) {
        if (matra_missiles[t->slot].state == -1) {
            slot = t->slot;
            if (++t->slot >= 28)
                t->slot = 0;
            n = (MatraTask *)&D_80162978[battle_task_start(matra_missile_task)];
            n->index = slot;
            tg = matra_order[matra_fired];
            near = matra_targets[tg].pos.pad >> 1;
            reach = matra_targets[tg].pos.pad;
            near *= near;
            spread = reach * 2;
            matra_targets[tg].shots++;
            if (matra_targets[tg].shots == 1 || matra_targets[tg].shots == 4)
                n->sound = 1;
            else
                n->sound = 0;
            matra_missiles[slot].state = 0;
            matra_missiles[slot].pos = matra_origin;
            matra_missiles[slot].target = matra_missiles[slot].end = matra_targets[tg].pos;
            matra_missiles[slot].target.vx += rand() % spread - reach;
            matra_missiles[slot].target.vy += rand() % spread - reach;
            matra_missiles[slot].target.vz += rand() % spread - reach;
            matra_missiles[slot].target.pad = reach;
            matra_missiles[slot].near = near;
            matra_missiles[slot].head = 0;
            matra_missiles[slot].tail = 0;
            near = rand() % 4096;
            o = &matra_origin;
            u.vx = matra_missiles[slot].target.vx - o->vx;
            u.vy = matra_missiles[slot].target.vy - matra_origin.vy;
            u.vz = matra_missiles[slot].target.vz - matra_origin.vz;
            w.vx = -u.vy - u.vz;
            w.vy = u.vx - u.vz;
            w.vz = u.vx + u.vy;
            VectorNormal(&u, &u);
            VectorNormal(&w, &w);
            matra_axis_matrix(near, &turn, &u);
            ApplyMatrixLV(&turn, &w, &w);
            matra_missiles[slot].side = u;
            matra_missiles[slot].dir = w;
            for (near = 0; near < 6; near++)
                matra_missiles[slot].trail[near].pad = 0;
            if (++matra_fired >= matra_target_count) {
                for (reach = 0, i = 0; i < matra_target_count; i++)
                    if (matra_targets[i].shots >= 8)
                        reach++;
                if (reach < matra_target_count)
                    matra_round = 1;
                else
                    matra_round = 2;
            }
        }
    }
    if (matra_round == 2) {
        if (matra_hit_clock == 15)
            for (i = 0; i < matra_target_count; i++)
                battle_queue_target_hit(matra_targets[i].id);
        matra_hit_clock++;
    }
    if (matra_hit_clock >= 20)
        t->state = -1;
    t->frame++;
}

/* Runs once: the targets' hit bones and reaches, the launcher, the attacker's bone and how far the missiles weave. */
void matra_begin_task(void)
{
    int i, id, r;

    D_80162978[D_8015169C].t.state = -1;
    for (i = 0; i < matra_target_count; i++) {
        id = matra_targets[i].id;
        battle_bone_position(id, D_801518E4[id].bone[0], &matra_targets[i].pos);
        r = D_801518E4[id].size + 140;
        if (r > 1266)
            r = 1266;
        matra_targets[i].pos.pad = r;
        matra_targets[i].shots = 0;
    }
    ((MatraTask *)&D_80162978[battle_task_start(matra_launcher_task)])->slot = 0;
    battle_bone_position(matra_attacker, D_801518E4[matra_attacker].bone[0], &matra_origin);
    matra_weave = (matra_origin.pad = D_801518E4[matra_attacker].size) + 500;
    if (matra_weave > 1900)
        matra_weave = 1900;
}

void matra_begin(int targets, int attacker)
{
    SVECTOR rot;
    MATRIX m;
    int i, n;

    matra_flip = (int *)&D_80162978[battle_task_start(matra_flip_task)];
    battle_queue_tim(matra_tim, 0, 0, 0);
    for (i = 0; i < 28; i++)
        matra_missiles[i].state = -1;
    for (n = 0, i = 0; i < 10; i++)
        if (targets >> i & 1)
            matra_targets[n++].id = i;
    rot.vx = 0;
    matra_head_scale = 0x400;
    rot.vy = D_801518E4[attacker].node.rot.vy;
    matra_target_count = n;
    matra_attacker = attacker;
    matra_hit_clock = 0;
    D_801DC8B4 = 0;
    D_801DC8B8 = 0;
    matra_round = 1;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    ApplyMatrixLV(&m, &matra_facing, &matra_facing);
    battle_task_start(matra_begin_task);
    battle_sound(0x28, battle_pan_of_targets(targets), 0x82);
}
