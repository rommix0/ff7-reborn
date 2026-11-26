/* MAGIC/LV4JIBAK.BIN: a switch table, 0x801B001C-0x801B1904, then its texture, sprites, the bolts and the packet
 * buffers to 0x801D1E28. From the attacker's feet a bolt of lightning zigzags along the ground to each target: a band
 * of quads lit up a segment a frame, brightening for 7 frames, while sparks crackle off its tip (sound 0xFA as it
 * lands); then sparks burst on the target and it is hit. Sound 0x116 at the start. The plane helpers are left from
 * shared code. GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* The GTE steps as the game's code has them, the registers named by the operands (brizag2.c's). */
#ifdef NATIVE
unsigned int gte_read_ctrl(int reg);
#define gte_SetRotMatrix_r(r) gte_SetRotMatrix(r)
#define gte_SetTransMatrix_r(r) gte_SetTransMatrix(r)
#define gte_ldv0_r(v) gte_ldv0(v)
#define gte_ldv3(a, b, c)                                                                                              \
    (gte_ldv0(a), gte_write(2, ((unsigned int *)(b))[0]), gte_write(3, ((unsigned int *)(b))[1]),                      \
     gte_write(4, ((unsigned int *)(c))[0]), gte_write(5, ((unsigned int *)(c))[1]))
#define gte_rtpt() gte_cmd(0x280030)
#define gte_rtps() gte_cmd(0x180001)
#define gte_avsz4() gte_cmd(0x168002E)
#define gte_stotz(p) (*(int *)(p) = gte_read(7))
#define gte_stsxy(p) (*(int *)(p) = gte_read(14))
#define gte_stsxy3(a, b, c) (*(int *)(a) = gte_read(12), *(int *)(b) = gte_read(13), *(int *)(c) = gte_read(14))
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
#define gte_stotz(p) __asm__ volatile("swc2 $7, 0(%0)" : : "r"(p) : "memory")
#define gte_stsxy(p) __asm__ volatile("swc2 $14, 0(%0)" : : "r"(p) : "memory")
#define gte_stsxy3(a, b, c)                                                                                            \
    __asm__ volatile("swc2 $12, 0(%0)\nswc2 $13, 0(%1)\nswc2 $14, 0(%2)" : : "r"(a), "r"(b), "r"(c) : "memory")
#endif

/* battle_scene.c's BattleSpriteSet. */
typedef struct {
    unsigned char *data;
    unsigned int rgbc;
    unsigned short frame, clut;
} BattleSpriteSet;

/* A point of a bolt: where it is, and the turn from straight ahead to the way it heads on (about axis by angle). */
typedef struct {
    SVECTOR pos;
    VECTOR axis;
    int angle;
} Lv4Point;

/* A bolt along the ground from the attacker to a target: count points after the first, lit from start on; dir its
 * heading, side the way it zigzags. */
typedef struct {
    int pad0;
    int count;
    int start;
    int pad0C[2];
    VECTOR dir;
    VECTOR side;
    int pad34[2];
    Lv4Point points[48];
} Lv4Bolt;

/* The scratchpad's work: while a bolt is built, its walk (at, the target, the next point, the step, the zigzag's
 * size, phase and its step, the step along dir, the side, a heading and its turn's axis); while one is drawn, a
 * point's quad (v around it, turned by m and the camera's m2, projected to sxy, its depth otz) and the last one's. */
typedef struct {
    int pad0;
    long p;
    long otz;
    long flag;
    SVECTOR v[4]; /* building: at, the target, the next point */
    int pad30[4];
    long sxy[4];
    long sxy0[4];
    int otz0; /* building: the step */
    int amp;
    int phase;
    int pad6C[3];
    int dphase;
    int pad7C;
    MATRIX m;
    MATRIX m2;
    VECTOR d; /* drawing: a spark's direction */
    VECTOR step; /* drawing: a spark's sideways */
    VECTOR side;
    VECTOR axis;
} Lv4Job;

#define JOB ((Lv4Job *)0x1F800000)

/* libgpu's two-colour line. */
typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char r1, g1, b1, p1;
    short x1, y1;
} LINE_G2;

/* Every task of the file: a target's (pos, size its size + 224, scale size / 300, its bolt, the frame the next mode
 * waits for, mode, target) and a spark (pos, its scale in size). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short size, scale;
    short bolt;
    short until;
    short mode;
    short target;
} Lv4Task;

int OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
int SquareRoot12(int a);
int SquareRoot0(int a);
int ratan2(int y, int x);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int rsin(int a);
int rcos(int a);
int rand(void);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
long RotTransPers3(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, long *sxy0, long *sxy1, long *sxy2, long *p, long *flag);
void func_80044A68(void *p, int dfe, int dtd, int tpage, RECT *tw); /* SetDrawMode */
void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, void *p);
int battle_pan_of(SVECTOR *v);
int battle_pan_of_targets(int mask);

extern unsigned char lv4jibak_texture[]; /* the texture */
extern VECTOR lv4jibak_ahead;           /* ahead: 0, 0, -1 */
extern BattleSpriteSet lv4jibak_spark;  /* a spark */
extern unsigned char lv4jibak_packets0[0xC000], lv4jibak_packets1[0xC000]; /* the packets of the two frames */
extern void *lv4jibak_packet;            /* the next free packet */
extern int *lv4jibak_flip;             /* the flip task's record: ended by a word store */
extern SVECTOR lv4jibak_feet;          /* the attacker's feet; pad set once they're found */
extern int lv4jibak_next_bolt;              /* the next bolt */
extern Lv4Bolt lv4jibak_bolts[];

void lv4jibak_axis_matrix(int angle, MATRIX *m, VECTOR *axis);
void lv4jibak_draw_bolt(Lv4Job *job, Lv4Bolt *b, unsigned int rgb);
void lv4jibak_draw_sparks(Lv4Job *job, Lv4Bolt *b);
void lv4jibak_draw_band(Lv4Job *job, Lv4Point *pt, unsigned int rgb);
void lv4jibak_project_point(Lv4Job *job, Lv4Point *pt, int w);
void lv4jibak_begin(int targets, int attacker);

/* Picks the frame's packet buffer; ends when it's the last task running. */
void lv4jibak_flip_task(void)
{
    lv4jibak_packet = !D_800F8368 ? lv4jibak_packets0 : lv4jibak_packets1;
    if (D_80162080 < 2)
        *lv4jibak_flip = -1;
}

void lv4jibak_start(int targets, int attacker)
{
    lv4jibak_begin(targets, attacker);
}

/* The turn from a to b: their cross product, normalised into axis, and the angle between them. */
int lv4jibak_turn_between(VECTOR *a, VECTOR *b, VECTOR *axis)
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
/* Register allocation only: x and the constant 0x1000 swap t4 and t5 (brizag2_axis_matrix's twin). */
void lv4jibak_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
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
INCLUDE_ASM("asm/magic/lv4jibak/nonmatchings/lv4jibak", lv4jibak_axis_matrix);
#endif

/* Moves p onto the plane through o with normal n; nothing calls it. */
void lv4jibak_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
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

/* How far below a, along up, the plane through b with normal n is; nothing calls it. */
short lv4jibak_plane_drop(SVECTOR *a, SVECTOR *b, VECTOR *n)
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

/* A spark: 11 frames of its flipbook. */
void lv4jibak_spark_task(void)
{
    Lv4Task *t = (Lv4Task *)&D_80162978[D_8015169C];

    lv4jibak_spark.frame = t->frame;
    battle_place_scaled(&t->pos, t->size, -(t->size >> 3));
    lv4jibak_packet = battle_draw_sprite_set(&lv4jibak_spark, D_801517C0->ot, 12, lv4jibak_packet);
    if (t->frame >= 11)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

/* A target's task: the bolt brightens for 7 frames, lights a point a frame from frame 11 throwing sparks off its tip,
 * then sparks burst on the target, it is hit and the task ends. */
void lv4jibak_target_task(void)
{
    Lv4Task *t = (Lv4Task *)&D_80162978[D_8015169C];
    Lv4Bolt *b = &lv4jibak_bolts[t->bolt];
    Lv4Job *job = JOB;
    Lv4Task *s;
    unsigned int rgb;
    int i, grow, size, range;

    switch (t->mode) {
    case 0:
        b->start = 0;
        rgb = t->frame * 0x060606;
        if (t->frame >= 7)
            t->mode = 1;
        break;
    case 1:
        rgb = 0x303030;
        b->start = 0;
        if (t->frame >= 11)
            t->mode = 2;
        break;
    case 2:
        rgb = 0x303030;
        b->start = t->frame - 11;
        if (b->count == b->start) {
            t->mode = 3;
            t->until = t->frame + 4;
            battle_sound(0x20, battle_pan_of(&t->pos), 0xFA);
        }
        break;
    case 3:
        if (!D_80062D98) {
            size = t->size;
            range = size * 2;
            for (i = 0; i < 2; i++) {
                s = (Lv4Task *)&D_80162978[battle_task_start(lv4jibak_spark_task)];
                s->pos = t->pos;
                s->pos.vx += rand() % range - size;
                s->pos.vy += rand() % range - size;
                s->pos.vz += rand() % range - size;
                grow = rand() % 4096 + 0x800;
                s->size = t->scale * grow >> 12;
            }
        }
        if (t->frame >= t->until) {
            t->mode = 4;
            t->until += 5;
        }
        break;
    case 4:
        if (t->frame >= t->until)
            t->mode = 5;
        break;
    case 5:
        if (D_80062D98)
            break;
        battle_queue_target_hit(t->target);
        t->mode = 6;
        t->until += 8;
        break;
    case 6:
        if (t->frame >= t->until)
            t->state = -1;
        break;
    }
    if (b->count != b->start) {
        lv4jibak_draw_bolt(job, b, rgb);
        if (t->mode == 2)
            lv4jibak_draw_sparks(job, b);
    }
    if (!D_80062D98)
        t->frame++;
}

/* 40 sparks off the bolt's tip: gouraud triangles thrown out at random. */
void lv4jibak_draw_sparks(Lv4Job *job, Lv4Bolt *b)
{
    POLY_G3 *p;
    int i, n, len;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    p = lv4jibak_packet;
    n = b->start;
    for (i = 0; i < 40; i++) {
        job->d.vx = rand() % 4096 - 0x800;
        job->d.vy = -(rand() % 2048);
        job->d.vz = rand() % 4096 - 0x800;
        job->step.vx = -job->d.vy - job->d.vz;
        job->step.vy = job->d.vx - job->d.vz;
        job->step.vz = job->d.vx + job->d.vy;
        VectorNormal(&job->d, &job->d);
        VectorNormal(&job->step, &job->step);
        len = rand() % 180 + 400;
        job->v[0] = b->points[n].pos;
        job->v[0].vx += len * job->d.vx >> 12;
        job->v[0].vy += len * job->d.vy >> 12;
        job->v[0].vz += len * job->d.vz >> 12;
        job->v[1] = b->points[n].pos;
        job->v[1].vx += (len >> 3) * job->step.vx >> 12;
        job->v[1].vy += (len >> 3) * job->step.vy >> 12;
        job->v[1].vz += (len >> 3) * job->step.vz >> 12;
        job->otz = RotTransPers3(&job->v[0], &job->v[1], &b->points[n].pos, (long *)&p->x0, (long *)&p->x1,
                                 (long *)&p->x2, &job->p, &job->flag);
        *(unsigned int *)&p->r0 = 0x02030A;
        *(unsigned int *)&p->r1 = job->d.vx & 0x1F1F3F;
        *(unsigned int *)&p->r2 = 0x0E0E24;
        setlen(p, 6);
        setcode(p, 0x32);
        addPrim(D_801517C0->ot + (job->otz >> 2), p);
        p++;
    }
    lv4jibak_packet = p;
}

/* Draws the lit part of a bolt: a band between each two points. */
void lv4jibak_draw_bolt(Lv4Job *job, Lv4Bolt *b, unsigned int rgb)
{
    int i, k;

    lv4jibak_project_point(job, &b->points[b->start], 26);
    for (i = b->start; i < b->count; i++) {
        for (k = 0; k < 4; k++)
            job->sxy0[k] = job->sxy[k];
        job->otz0 = job->otz;
        lv4jibak_project_point(job, &b->points[i + 1], 26);
        lv4jibak_draw_band(job, &b->points[i + 1], rgb);
    }
}

/* The band between the last point's quad and this one's: four translucent quads, additive. */
void lv4jibak_draw_band(Lv4Job *job, Lv4Point *pt, unsigned int rgb)
{
    unsigned char *p;
    POLY_F4 *q;
    int z, k;

    z = (job->otz0 + job->otz) >> 3;
    if (z < 0)
        return;
    p = lv4jibak_packet;
    func_80044A68(p, 0, 1, 0x20, 0);
    addPrim(D_801517C0->ot + z, p);
    p += sizeof(DR_MODE);
    q = (POLY_F4 *)p;
    for (k = 0; k < 4; k++) {
        *(long *)&q->x0 = job->sxy[k];
        *(long *)&q->x1 = job->sxy[(k + 1) & 3];
        *(long *)&q->x2 = job->sxy0[k];
        *(long *)&q->x3 = job->sxy0[(k + 1) & 3];
        *(unsigned int *)&q->r0 = rgb;
        setlen(q, 5);
        setcode(q, 0x2A);
        addPrim(D_801517C0->ot + z, q);
        q++;
    }
    p = (unsigned char *)q;
    func_80044A68(p, 0, 1, 0x40, 0);
    addPrim(D_801517C0->ot + z, p);
    p += sizeof(DR_MODE);
    lv4jibak_packet = p;
}

/* A point's quad, w out from it across its heading: turned and projected into sxy, its depth into otz. */
void lv4jibak_project_point(Lv4Job *job, Lv4Point *pt, int w)
{
    lv4jibak_axis_matrix(pt->angle, &job->m, &pt->axis);
    job->m.t[0] = pt->pos.vx;
    job->m.t[1] = pt->pos.vy;
    job->m.t[2] = pt->pos.vz;
    job->v[0].vx = 0;
    job->v[0].vy = -w;
    job->v[0].vz = 0;
    job->v[1].vx = w;
    job->v[1].vy = 0;
    job->v[1].vz = 0;
    job->v[2].vx = 0;
    job->v[2].vy = w;
    job->v[2].vz = 0;
    job->v[3].vx = -w;
    job->v[3].vy = 0;
    job->v[3].vz = 0;
    CompMatrix(&D_800FA63C.m, &job->m, &job->m2);
    gte_SetRotMatrix_r(&job->m2);
    gte_SetTransMatrix_r(&job->m2);
    gte_ldv3(&job->v[0], &job->v[1], &job->v[2]);
    gte_rtpt();
    gte_stsxy3(&job->sxy[0], &job->sxy[1], &job->sxy[2]);
    gte_ldv0_r(&job->v[3]);
    gte_rtps();
    gte_stsxy(&job->sxy[3]);
    gte_avsz4();
    gte_stotz(&job->otz);
}

/* A line from a to b; nothing calls it. */
void lv4jibak_draw_line(Lv4Job *job, SVECTOR *a, SVECTOR *b, unsigned int rgb)
{
    LINE_G2 *p;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    p = lv4jibak_packet;
    job->otz = RotTransPers(a, (long *)&p->x0, &job->p, &job->flag);
    RotTransPers(b, (long *)&p->x1, &job->p, &job->flag);
    *(unsigned int *)&p->r0 = rgb;
    *(unsigned int *)&p->r1 = rgb;
    setlen(p, 4);
    setcode(p, 0x52);
    addPrim(D_801517C0->ot + (job->otz >> 2), p);
    p++;
    lv4jibak_packet = p;
}

/* A target's bolt: from the attacker's feet toward the target, a point every step (up to 32), swinging side to side
 * by a sine; each point's heading from the one before. */
void lv4jibak_target(int target, int attacker)
{
    Lv4Task *t = (Lv4Task *)&D_80162978[battle_task_start(lv4jibak_target_task)];
    Lv4Bolt *b;
    Lv4Job *job = JOB;
    int size, n, r, len, dist, count; /* the game reuses len for a point's swing and size to count the points */

    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
    size = D_801518E4[target].size + 224;
    if (size >= 1267)
        size = 1266;
    t->size = size;
    t->until = 0;
    t->mode = 0;
    t->target = target;
    t->bolt = lv4jibak_next_bolt;
    n = lv4jibak_next_bolt++;
    t->scale = (size << 12) / 300;
    b = &lv4jibak_bolts[n];
    if (!lv4jibak_feet.pad) {
        battle_bone_position(attacker, D_801518E4[attacker].bone[0], &lv4jibak_feet);
        lv4jibak_feet.vy = 0;
        lv4jibak_feet.pad = 1;
    }
    r = rand();
    b->dir.vx = t->pos.vx - lv4jibak_feet.vx;
    b->dir.vy = 0;
    b->dir.vz = t->pos.vz - lv4jibak_feet.vz;
    if (r & 1) {
        b->side.vx = -b->dir.vz;
        b->side.vz = b->dir.vx;
    } else {
        b->side.vx = b->dir.vz;
        b->side.vz = -b->dir.vx;
    }
    b->side.vy = 0;
    len = VectorNormal(&b->dir, &b->dir);
    VectorNormal(&b->side, &b->side);
    dist = SquareRoot0(len);
    job->otz0 = r % 140 + 200;
    size /= 3;
    job->amp = size + r % size;
    job->phase = job->dphase = 0x1000 / (r % 12 + 16);
    job->v[0] = lv4jibak_feet;
    job->v[1] = t->pos;
    job->step.vx = b->dir.vx * job->otz0 >> 12;
    job->step.vy = 0;
    job->step.vz = b->dir.vz * job->otz0 >> 12;
    job->side = b->side;
    count = dist / job->otz0 + 1;
    if (count > 32)
        count = 32;
    b->count = count++;
    b->points[0].pos = job->v[0];
    for (size = 1; size < count; size++) {
        job->v[0].vx += job->step.vx;
        job->v[0].vz += job->step.vz;
        len = rsin(job->phase) * job->amp >> 12;
        job->v[2].vx = job->v[0].vx + (len * job->side.vx >> 12);
        job->v[2].vy = 0;
        job->v[2].vz = job->v[0].vz + (len * job->side.vz >> 12);
        b->points[size].pos = job->v[2];
        job->d.vx = job->v[2].vx - b->points[size - 1].pos.vx;
        job->d.vy = 0;
        job->d.vz = job->v[2].vz - b->points[size - 1].pos.vz;
        VectorNormal(&job->d, &job->d);
        b->points[size].angle = lv4jibak_turn_between(&lv4jibak_ahead, &job->d, &job->axis);
        b->points[size].axis = job->axis;
        job->phase += job->dphase;
    }
    b->points[0].axis = b->points[1].axis;
    b->points[0].angle = b->points[1].angle;
}

void lv4jibak_begin(int targets, int attacker)
{
    lv4jibak_flip = (int *)&D_80162978[battle_task_start(lv4jibak_flip_task)];
    battle_queue_tim(lv4jibak_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 1, lv4jibak_target);
    lv4jibak_feet.pad = 0;
    lv4jibak_next_bolt = 0;
    battle_sound(0x20, battle_pan_of_targets(targets), 0x116);
}
