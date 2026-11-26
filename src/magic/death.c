/* MAGIC/DEATH.BIN, Death: 0x801B0000-0x801B3248, then its texture, model file, sprites and packet buffers to
 * 0x801D7598. A scythe appears by the target (or the attacker, facing the targets' middle, when there are several),
 * motes and sparks rise round it while the scene darkens, then it swings: a trail of quads follows its blade and the
 * targets are hit; sounds 0x1A3-0x1A5 and 0x1A8. The plane functions are left from shared code: nothing here uses
 * them. GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* libgte's colour. */
typedef struct {
    unsigned char r, g, b, cd;
} CVECTOR;

/* A flipbook as battle_draw_sprite_set draws it (BATTLE.X's). */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

/* The scythe's task: by pos, turned ry, dist back from the actor it stands by. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short ry, padE;
    short dist;
    short motes; /* the motes started a frame, up to 5 */
    short pad14[2];
    short several; /* 1 over several targets: it stands by the attacker */
} DeathScythe;

/* The swing's task: at the scythe's place and turn. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short ry;
} DeathSwing;

/* A task drawing the motes from first on, 4 of them. */
typedef struct {
    short state, frame;
    short pad4[10];
    short first;
} DeathMotes;

/* A spark: dist out from pos along ry, which turns by spin; rises by rise and drifts out by drift each frame. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short ry, spin;
    short scale; /* grows by its own 1/256 each frame */
    short dist, rise, drift;
} DeathSpark;

/* A step of the blade's trail: its edge's two ends (b.pad 1 while it's live) and the way the blade faced. */
typedef struct {
    SVECTOR a, b;
    VECTOR dir;
} DeathStep;

/* An edge of the trail between two steps. */
typedef struct {
    SVECTOR a, b;
} DeathEdge;

/* The scratchpad's work while the trail is drawn: an edge's two points projected (the last edge's kept), its
 * curve's points projected, the colours and the arc between two steps. */
typedef struct {
    int pad0;
    long p;
    long otz;
    long flag;
    SVECTOR s0, s1; /* an edge's ends turned round the middle */
    SVECTOR a, b; /* the edge's ends */
    long sxy[10]; /* screen points; the curve's 9, or an edge's 2 */
    long z[10];
    long sxy0[10]; /* the last edge's */
    long z0[10];
    long otz0;
    CVECTOR col;
    CVECTOR dq; /* col faded toward the far colour */
    CVECTOR dq0; /* the last edge's */
    int ra, rb, ra1, rb1; /* the ends' distances from the middle, at this step and the next; then their steps */
    MATRIX m;
    VECTOR v, w; /* the two steps' facings */
    VECTOR axis;
} DeathJob;

#define JOB ((DeathJob *)0x1F800000)

/* libgpu's two-colour line. */
typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char r1, g1, b1, p1;
    short x1, y1;
} LINE_G2;

extern unsigned char death_tim[]; /* the texture (a TIM) */
extern unsigned char death_model[]; /* the scythe's model file, which the entry gives back */
extern SVECTOR death_blade_tip, death_blade_heel; /* the blade's tip and heel on its bone */
extern VECTOR death_ahead; /* ahead: 0, 0, -1 */
extern BattleSpriteSet death_rise_sprites; /* the motes rising */
extern BattleSpriteSet death_spark_sprites; /* a spark */
extern BattleSpriteSet death_gather_sprites; /* the motes gathering */
extern unsigned char death_packets0[0xC000], death_packets1[0xC000]; /* the packets of this frame and the last */
extern void *death_packet; /* the next free packet */
extern int *death_flip; /* the flipping task's record */
extern unsigned int death_targets; /* the targets */
extern int death_attacker; /* the attacker */
extern SVECTOR death_place; /* the scythe's place */
extern int death_trail_head, death_trail_tail, death_trail_count; /* the trail's next step, oldest step and count */
extern DeathStep death_trail_steps[16]; /* the trail: 8 used */
extern int death_next_mote; /* the next mote */
extern SVECTOR death_motes[0x90]; /* the motes: pad their size */
extern VECTOR death_facing; /* from the scythe to the targets' middle */
extern SVECTOR death_middle; /* the targets' middle */
extern DeathEdge death_edges[]; /* the edges between two steps */
extern SVECTOR death_curve_points[9]; /* a curve's points */

/* The scene's far colour and how far it fades (the game reloads them after storing: one struct). */
extern struct {
    unsigned char r, g, b, pad;
    short fade;
} D_800F5B70;

extern short D_801517B4; /* the targets that can die, a bit each */

int OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
int SquareRoot12(int a);
int SquareRoot0(int a);
int ratan2(int y, int x);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int rsin(int a);
int rcos(int a);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *TransposeMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
void DpqColor(CVECTOR *v0, long p, CVECTOR *v1);
void func_80044A68(void *p, int dfe, int dtd, int tpage, RECT *tw); /* SetDrawMode */
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
int battle_pan_of(SVECTOR *v);
BattleHitRequest *battle_new_hit_request(int kind);
void *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, void *p);

void death_axis_matrix(int angle, MATRIX *m, VECTOR *axis);
void death_begin(int targets, int attacker);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void death_flip_task(void)
{
    death_packet = !D_800F8368 ? death_packets0 : death_packets1;
    if (D_80162080 < 2)
        *death_flip = -1;
}

/* The entry BATTLE.X calls: gives back the scythe's model file. */
void *death_start(int targets, int attacker)
{
    death_begin(targets, attacker);
    return death_model;
}

/* The angle from a to b, and the axis to turn about (normalised) into axis. */
int death_angle_axis(VECTOR *a, VECTOR *b, VECTOR *axis)
{
    int dot = (a->vx * b->vx + a->vy * b->vy + a->vz * b->vz) >> 12;
    int angle;
    VECTOR unused; /* the game's frame has room for one */

    OuterProduct12(a, b, axis);
    angle = ratan2(SquareRoot12((axis->vx * axis->vx + axis->vy * axis->vy + axis->vz * axis->vz) >> 12), dot);
    VectorNormal(axis, axis);
    return angle;
}

/* The rotation by angle about a unit axis. */
#ifdef NON_MATCHING
/* Two temporaries swap: the game keeps x in t4 and 0x1000 in t5 (as club1.c's twin). */
void death_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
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
INCLUDE_ASM("asm/magic/death/nonmatchings/death", death_axis_matrix);
#endif

/* Moves p onto the plane through o with the unit normal n. */
void death_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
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
short death_plane_height(SVECTOR *a, SVECTOR *b, VECTOR *n)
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

/* The band between the last curve and this one: 8 quads, rgb0 on this curve's side, rgb1 on the last's. */
#ifdef NON_MATCHING
/* Registers: the game keeps i and i + 1 apart (t4, t0) and the length 8 in s0; this C folds them (a dozen loop
 * forms tried). */
void death_draw_band(DeathJob *job, unsigned int rgb0, unsigned int rgb1)
{
    POLY_G4 *p = death_packet;
    int i, j, z;

    for (i = 0; i < 8; i = j) {
        j = i + 1;
        z = (job->z[i] + job->z[j] + job->z0[i] + job->z0[j]) >> 4;
        *(long *)&p->x0 = job->sxy[j];
        *(long *)&p->x1 = job->sxy[i];
        *(long *)&p->x2 = job->sxy0[j];
        *(long *)&p->x3 = job->sxy0[i];
        *(unsigned int *)&p->r0 = rgb0;
        *(unsigned int *)&p->r1 = rgb0;
        *(unsigned int *)&p->r2 = rgb1;
        *(unsigned int *)&p->r3 = rgb1;
        setlen(p, 8);
        setcode(p, 0x3A);
        addPrim(D_801517C0->ot + z, p);
        p++;
    }
    death_packet = p;
}
#else
INCLUDE_ASM("asm/magic/death/nonmatchings/death", death_draw_band);
#endif

/* The curve from a to b round the scythe: halved 3 times on the ground, at a's height; its points projected. */
void death_curve(DeathJob *job, SVECTOR *a, SVECTOR *b)
{
    int i;

    death_curve_points[0] = *a;
    death_curve_points[8] = *b;
    death_curve_points[4].vx = (death_curve_points[0].vx + death_curve_points[8].vx) >> 1;
    death_curve_points[4].vz = (death_curve_points[0].vz + death_curve_points[8].vz) >> 1;
    death_curve_points[2].vx = (death_curve_points[0].vx + death_curve_points[4].vx) >> 1;
    death_curve_points[2].vz = (death_curve_points[0].vz + death_curve_points[4].vz) >> 1;
    death_curve_points[6].vx = (death_curve_points[4].vx + death_curve_points[8].vx) >> 1;
    death_curve_points[6].vz = (death_curve_points[4].vz + death_curve_points[8].vz) >> 1;
    death_curve_points[1].vx = (death_curve_points[0].vx + death_curve_points[2].vx) >> 1;
    death_curve_points[1].vz = (death_curve_points[0].vz + death_curve_points[2].vz) >> 1;
    death_curve_points[3].vx = (death_curve_points[2].vx + death_curve_points[4].vx) >> 1;
    death_curve_points[3].vz = (death_curve_points[2].vz + death_curve_points[4].vz) >> 1;
    death_curve_points[5].vx = (death_curve_points[4].vx + death_curve_points[6].vx) >> 1;
    death_curve_points[5].vz = (death_curve_points[4].vz + death_curve_points[6].vz) >> 1;
    death_curve_points[7].vx = (death_curve_points[6].vx + death_curve_points[8].vx) >> 1;
    death_curve_points[7].vz = (death_curve_points[6].vz + death_curve_points[8].vz) >> 1;
    for (i = 0; i < 9; i++) {
        death_curve_points[i].vy = a->vy;
        job->z[i] = RotTransPers(&death_curve_points[i], &job->sxy[i], &job->p, &job->flag);
    }
}

/* A quad from the last edge to this one. */
void death_draw_quad(DeathJob *job, unsigned int rgb0, unsigned int rgb1)
{
    POLY_G4 *p = death_packet;
    int z = (job->otz0 + job->otz) >> 3;

    *(long *)&p->x0 = job->sxy[1];
    *(long *)&p->x1 = job->sxy[0];
    *(long *)&p->x2 = job->sxy0[1];
    *(long *)&p->x3 = job->sxy0[0];
    *(unsigned int *)&p->r0 = rgb0;
    *(unsigned int *)&p->r1 = rgb0;
    *(unsigned int *)&p->r2 = rgb1;
    *(unsigned int *)&p->r3 = rgb1;
    setlen(p, 8);
    setcode(p, 0x3A);
    addPrim(D_801517C0->ot + z, p);
    p++;
    death_packet = p;
}

/* A quad from the last edge to this one, edge n of count: faded toward the far colour the newer it is. */
void death_draw_step(DeathJob *job, int n, int count)
{
    POLY_G4 *p;
    unsigned int c0, c1;
    int z;

    DpqColor(&job->col, 0x1000 / count * n, &job->dq);
    p = death_packet;
    c0 = *(unsigned int *)&job->dq;
    c1 = *(unsigned int *)&job->dq0;
    z = (job->otz0 + job->otz) >> 3;
    *(long *)&p->x0 = job->sxy[0];
    *(long *)&p->x1 = job->sxy[1];
    *(long *)&p->x2 = job->sxy0[0];
    *(long *)&p->x3 = job->sxy0[1];
    *(unsigned int *)&p->r0 = c0;
    *(unsigned int *)&p->r1 = c0;
    *(unsigned int *)&p->r2 = c1;
    *(unsigned int *)&p->r3 = c1;
    setlen(p, 8);
    setcode(p, 0x3A);
    addPrim(D_801517C0->ot + z, p);
    p++;
    death_packet = p;
}

/* Projects an edge. */
void death_project_edge(DeathJob *job, SVECTOR *a, SVECTOR *b)
{
    job->otz = RotTransPers(a, &job->sxy[0], &job->p, &job->flag);
    RotTransPers(b, &job->sxy[1], &job->p, &job->flag);
}

/* A line from a to b. */
void death_draw_line(DeathJob *job, SVECTOR *a, SVECTOR *b, unsigned int rgb)
{
    LINE_G2 *p;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    p = death_packet;
    job->otz = RotTransPers(a, (long *)&p->x0, &job->p, &job->flag);
    RotTransPers(b, (long *)&p->x1, &job->p, &job->flag);
    *(unsigned int *)&p->r0 = rgb;
    *(unsigned int *)&p->r1 = rgb;
    setlen(p, 4);
    setcode(p, 0x52);
    addPrim(D_801517C0->ot + (job->otz >> 2), p);
    p++;
    death_packet = p;
}

/* Where v on the node matrix m is in the world. */
void death_bone_point(MATRIX *m, SVECTOR *v, SVECTOR *out)
{
    SVECTOR d;
    MATRIX t, n;

    d.vx = m->t[0] - D_800FA63C.m.t[0];
    d.vy = m->t[1] - D_800FA63C.m.t[1];
    d.vz = m->t[2] - D_800FA63C.m.t[2];
    TransposeMatrix(&D_800FA63C.m, &t);
    ApplyMatrixSV(&t, &d, &d);
    MulMatrix0(&t, m, &n);
    ApplyMatrixSV(&n, v, out);
    out->vx += d.vx;
    out->vy += d.vy;
    out->vz += d.vz;
}

/* The trail of the blade over one target: adds a step at the blade (or, add 0, drops the oldest), then draws a quad
 * between each two steps. */
#ifdef NON_MATCHING
/* Scheduling only: the game loads the count before storing the two colours (store forms and orders tried). */
void death_trail(int add)
{
    DeathJob *job;
    SVECTOR a, b;
    int i, j, k, count, n;

    death_bone_point(&D_801518E4[3].bones[6].m, &death_blade_tip, &a);
    job = JOB;
    death_bone_point(&D_801518E4[3].bones[6].m, &death_blade_heel, &b);
    if (add) {
        i = death_trail_head;
        j = death_trail_tail;
        k = death_trail_count;
        death_trail_steps[i].a = a;
        death_trail_steps[i].b = b;
        k++;
        death_trail_steps[i].b.pad = 1;
        if (k >= 8)
            k = 8;
        i++;
        if (i >= 8)
            i = 0;
        if (i == j) {
            death_trail_steps[i].b.pad = 0;
            k--;
            j = i + 1;
            if (k < 0)
                k = 0;
            if (j >= 8)
                j = 0;
        }
        death_trail_head = i;
        death_trail_tail = j;
        death_trail_count = k;
    } else if (death_trail_tail != death_trail_head) {
        j = death_trail_tail;
        death_trail_steps[j].b.pad = 0;
        j++;
        if (j >= 8)
            j = 0;
        death_trail_tail = j;
    }
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    SetFarColor(0x68, 0x28, 0x28);
    k = death_trail_tail;
    count = death_trail_count;
    *(int *)&job->col = *(int *)&job->dq = 0x10;
    death_project_edge(job, &death_trail_steps[k].a, &death_trail_steps[k].b);
    for (i = k, n = 1;; i++, n++) {
        if (i >= 8)
            i = 0;
        j = i + 1;
        if (j >= 8)
            j = 0;
        if (!death_trail_steps[j].b.pad)
            break;
        job->sxy0[0] = job->sxy[0];
        job->sxy0[1] = job->sxy[1];
        job->otz0 = job->otz;
        *(int *)&job->dq0 = *(int *)&job->dq;
        death_project_edge(job, &death_trail_steps[j].a, &death_trail_steps[j].b);
        death_draw_step(job, n, count);
    }
}
#else
INCLUDE_ASM("asm/magic/death/nonmatchings/death", death_trail);
#endif

/* The trail of the blade over several targets: a step is its edge laid flat round the scythe, and between two steps
 * the edge sweeps round in arcs, each drawn as a band of 8 quads along a curve. */
#ifdef NON_MATCHING
/* Far off (873 instructions to 766): the game keeps the scratchpad's base and &JOB->v in registers and spills
 * the counters; this C is a first pass. */
void death_sweep_trail(int add)
{
    SVECTOR a, b;
    int c; /* the angle between two steps, then a colour */
    int i, j, k, count, n, steps, step, last;

    death_bone_point(&D_801518E4[3].bones[6].m, &death_blade_tip, &a);
    JOB->v.vy = 0;
    JOB->v.vx = a.vx - death_place.vx;
    JOB->v.vz = a.vz - death_place.vz;
    VectorNormal(&JOB->v, &JOB->v);
    a.vx = death_place.vx + (JOB->v.vx * 300 >> 12);
    b.vy = a.vy = death_place.vy - 700;
    a.vz = death_place.vz + (JOB->v.vz * 300 >> 12);
    b.vx = death_place.vx + (JOB->v.vx * 4400 >> 12);
    b.vz = death_place.vz + (JOB->v.vz * 4400 >> 12);
    if (add) {
        if (!D_80062D98) {
            i = death_trail_head;
            j = death_trail_tail;
            k = death_trail_count;
            death_trail_steps[i].a = a;
            death_trail_steps[i].b = b;
            death_trail_steps[i].b.pad = 1;
            death_trail_steps[i].dir = JOB->v;
            k++;
            if (k >= 8)
                k = 8;
            i++;
            if (i >= 8)
                i = 0;
            if (i == j) {
                death_trail_steps[i].b.pad = 0;
                k--;
                j = i + 1;
                if (k < 0)
                    k = 0;
                if (j >= 8)
                    j = 0;
            }
            death_trail_head = i;
            death_trail_tail = j;
            death_trail_count = k;
        }
    } else if (death_trail_tail != death_trail_head) {
        j = death_trail_tail;
        death_trail_steps[j].b.pad = 0;
        j++;
        if (j >= 8)
            j = 0;
        death_trail_tail = j;
    }
    *(int *)&JOB->col = *(int *)&JOB->dq = 0x10;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    death_curve(JOB, &death_trail_steps[death_trail_tail].a, &death_trail_steps[death_trail_tail].b);
    count = death_trail_count;
    for (i = death_trail_tail, k = 1;; i++, k++) {
        if (i >= 8)
            i = 0;
        j = i + 1;
        if (j >= 8)
            j = 0;
        if (!death_trail_steps[j].b.pad)
            break;
        death_edges[0].a = death_trail_steps[i].a;
        JOB->a = death_edges[0].a;
        death_edges[0].b = death_trail_steps[i].b;
        JOB->b = death_edges[0].b;
        n = 1;
        JOB->v.vy = 0;
        JOB->v.vx = JOB->a.vx - death_place.vx;
        JOB->v.vz = JOB->a.vz - death_place.vz;
        JOB->ra = VectorNormal(&JOB->v, &JOB->v);
        JOB->ra = SquareRoot0(JOB->ra);
        JOB->v.vy = 0;
        JOB->v.vx = JOB->b.vx - death_place.vx;
        JOB->v.vz = JOB->b.vz - death_place.vz;
        JOB->rb = VectorNormal(&JOB->v, &JOB->v);
        JOB->rb = SquareRoot0(JOB->rb);
        JOB->v.vy = 0;
        JOB->v.vx = death_trail_steps[j].a.vx - death_place.vx;
        JOB->v.vz = death_trail_steps[j].a.vz - death_place.vz;
        JOB->ra1 = VectorNormal(&JOB->v, &JOB->v);
        JOB->ra1 = SquareRoot0(JOB->ra1);
        JOB->v.vy = 0;
        JOB->v.vx = death_trail_steps[j].b.vx - death_place.vx;
        JOB->v.vz = death_trail_steps[j].b.vz - death_place.vz;
        JOB->rb1 = VectorNormal(&JOB->v, &JOB->v);
        JOB->rb1 = SquareRoot0(JOB->rb1);
        JOB->v = death_trail_steps[i].dir;
        JOB->w = death_trail_steps[j].dir;
        c = death_angle_axis(&JOB->v, &JOB->w, &JOB->axis);
        steps = c >> 7;
        if (steps < 2)
            steps = 0;
        else {
            JOB->ra1 = JOB->ra = (JOB->ra - JOB->ra1) / steps;
            JOB->rb1 = JOB->rb = (JOB->rb - JOB->rb1) / steps;
            JOB->a.vx -= death_place.vx;
            JOB->a.vz -= death_place.vz;
            JOB->b.vx -= death_place.vx;
            JOB->b.vz -= death_place.vz;
            JOB->s0.vy = JOB->s1.vy = JOB->a.vy;
            for (step = 1; step < steps; step++) {
                int ax = JOB->ra * JOB->v.vx >> 12;
                int az = JOB->ra * JOB->v.vz >> 12;
                int bx = JOB->rb * JOB->v.vx >> 12;
                int bz = JOB->rb * JOB->v.vz >> 12;

                JOB->ra += JOB->ra1;
                JOB->rb += JOB->rb1;
                JOB->s0.vx = JOB->a.vx - ax;
                JOB->s0.vz = JOB->a.vz - az;
                JOB->s1.vx = JOB->b.vx - bx;
                JOB->s1.vz = JOB->b.vz - bz;
                death_axis_matrix(step << 7, &JOB->m, &JOB->axis);
                ApplyMatrixSV(&JOB->m, &JOB->s0, &JOB->s0);
                ApplyMatrixSV(&JOB->m, &JOB->s1, &JOB->s1);
                death_edges[step].a.vx = JOB->s0.vx + death_place.vx;
                death_edges[step].a.vz = JOB->s0.vz + death_place.vz;
                n++;
                death_edges[step].b.vx = JOB->s1.vx + death_place.vx;
                death_edges[step].b.vz = JOB->s1.vz + death_place.vz;
                death_edges[step].b.vy = death_edges[step].a.vy = JOB->s0.vy;
            }
            steps--;
        }
        steps += 2;
        death_edges[n].a = death_trail_steps[j].a;
        death_edges[n].b = death_trail_steps[j].b;
        step = 0x1000 / count;
        death_trail_steps[i].a.vx += JOB->v.vx * 800 >> 12;
        death_trail_steps[i].a.vz += JOB->v.vz * 800 >> 12;
        death_trail_steps[i].b.vx += JOB->v.vx * 1600 >> 12;
        death_trail_steps[i].b.vz += JOB->v.vz * 1600 >> 12;
        *(int *)&JOB->dq0 = *(int *)&JOB->dq;
        SetFarColor(0x78, 0x1A, 0x1A);
        DpqColor(&JOB->col, step * k, &JOB->dq);
        SetRotMatrix(&D_800FA63C.m);
        SetTransMatrix(&D_800FA63C.m);
        n = 0x1000 / steps;
        c = *(int *)&JOB->dq0;
        for (step = 1; step < steps; step++) {
            for (j = 0; j < 9; j++) {
                JOB->sxy0[j] = JOB->sxy[j];
                JOB->z0[j] = JOB->z[j];
            }
            death_curve(JOB, &death_edges[step].a, &death_edges[step].b);
            last = c;
            SetFarColor(JOB->dq.r, JOB->dq.g, JOB->dq.b);
            DpqColor(&JOB->dq0, n * step, (CVECTOR *)&c);
            death_draw_band(JOB, c, last);
        }
    }
}
#else
INCLUDE_ASM("asm/magic/death/nonmatchings/death", death_sweep_trail);
#endif

/* The swing over one target: the blade's trail from frame 24 to 39, the hit on 40. */
void death_swing_task(void)
{
    DeathSwing *t = (DeathSwing *)&D_80162978[D_8015169C];
    MATRIX unused; /* the game's frame has room for them */
    VECTOR unused2;
    BattleHitRequest *r;
    int i, n;

    if (t->frame == 1) {
        r = battle_new_hit_request(1);
        *(SVECTOR *)&r->x4 = t->pos;
        r->x10 = (t->ry + 0x800) & 0xFFF;
        battle_sound(0x29, battle_pan_of(&t->pos), 0x1A4);
    } else if (t->frame == 55)
        battle_new_hit_request(2);
    if (t->frame >= 24 && t->frame < 40) {
        if (t->frame < 31)
            death_trail(1);
        else
            death_trail(0);
    } else if (t->frame == 1) {
        death_trail_head = 0;
        death_trail_tail = 0;
        death_trail_count = 0;
        for (i = 15; i >= 0; i--)
            death_trail_steps[i].b.pad = 0;
    }
    if (t->frame == 24)
        battle_sound(0x29, battle_pan_of(&t->pos), 0x1A3);
    if (t->frame == 40) {
        n = 0;
        for (i = 0; i < 10; i++)
            if (death_targets & (1 << i)) {
                battle_queue_target_hit(i);
                if (D_801517B4 >> i & 1)
                    n++;
            }
        if (n)
            battle_sound(0x29, battle_pan_of(&t->pos), 0x1A8);
    }
    if (t->frame >= 65)
        t->state = -1;
    t->frame++;
}

/* The swing over several targets: the trail from frame 25 to 43, the hits on 40. */
void death_sweep_task(void)
{
    DeathSwing *t = (DeathSwing *)&D_80162978[D_8015169C];
    MATRIX unused; /* the game's frame has room for them */
    VECTOR unused2;
    BattleHitRequest *r;
    int i;

    if (t->frame == 1) {
        r = battle_new_hit_request(1);
        *(SVECTOR *)&r->x4 = t->pos;
        r->x10 = t->ry;
        battle_sound(0x29, battle_pan_of(&t->pos), 0x1A4);
    } else if (t->frame == 55)
        battle_new_hit_request(2);
    if (t->frame >= 25 && t->frame < 44) {
        if (t->frame < 31)
            death_sweep_trail(1);
        else
            death_sweep_trail(0);
    } else if (t->frame == 1) {
        death_trail_head = 0;
        death_trail_tail = 0;
        death_trail_count = 0;
        for (i = 15; i >= 0; i--)
            death_trail_steps[i].b.pad = 0;
    }
    if (t->frame == 24)
        battle_sound(0x29, battle_pan_of(&t->pos), 0x1A3);
    if (t->frame == 40) {
        for (i = 0; i < 10; i++)
            if (death_targets & (1 << i))
                battle_queue_target_hit(i);
        battle_sound(0x29, battle_pan_of(&t->pos), 0x1A8);
    }
    if (t->frame >= 65)
        t->state = -1;
    t->frame++;
}

/* 4 motes rising away from the scythe, faster the farther they are. */
void death_motes_rise_task(void)
{
    DeathMotes *t = (DeathMotes *)&D_80162978[D_8015169C];
    VECTOR v;
    MATRIX *m;
    DR_MODE *p;
    int i, n, s;

    death_rise_sprites.frame = t->frame;
    n = t->first;
    for (i = 0; i < 4; i++) {
        if (!D_80062D98) {
            v.vx = death_motes[n].vx - death_place.vx;
            v.vy = death_motes[n].vy - death_place.vy;
            v.vz = death_motes[n].vz - death_place.vz;
            s = SquareRoot0(VectorNormal(&v, &v)) >> 5;
            death_motes[n].vx += s * v.vx >> 12;
            death_motes[n].vy += s * v.vy >> 12;
            death_motes[n].vz += s * v.vz >> 12;
        }
        m = battle_place_scaled(&death_motes[n], death_motes[n].pad, 0);
        if (m->t[2] > 0) {
            p = death_packet;
            func_80044A68(p, 0, 1, 0x20, 0);
            addPrim(D_801517C0->ot + (m->t[2] >> 4), p);
            p++;
            death_packet = p;
        }
        death_packet = battle_draw_sprite_set(&death_rise_sprites, D_801517C0->ot, 12, death_packet);
        if (++n >= 0x90)
            n = 0;
    }
    if (t->frame >= 11)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

/* A spark rising and turning round the scythe, fading. */
void death_spark_task(void)
{
    DeathSpark *t = (DeathSpark *)&D_80162978[D_8015169C];
    SVECTOR rot, v;
    MATRIX m;
    MATRIX *w;
    DR_MODE *p;

    death_spark_sprites.frame = t->frame;
    death_spark_sprites.r = death_spark_sprites.g = death_spark_sprites.b = 0x30 - t->frame * 4;
    rot.vx = 0;
    rot.vy = t->ry;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    v.vx = t->dist;
    v.vy = 0;
    v.vz = 0;
    ApplyMatrixSV(&m, &v, &v);
    v.vx += t->pos.vx;
    v.vy += t->pos.vy;
    v.vz += t->pos.vz;
    w = battle_place_scaled(&v, t->scale, 0);
    if (w->t[2] > 0) {
        p = death_packet;
        func_80044A68(p, 0, 1, 0x20, 0);
        addPrim(D_801517C0->ot + (w->t[2] >> 4), p);
        p++;
        death_packet = p;
    }
    death_packet = battle_draw_sprite_set(&death_spark_sprites, D_801517C0->ot, 12, death_packet);
    if (t->frame >= 11)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vy += t->rise;
    t->ry -= t->spin;
    t->scale += t->scale >> 8;
    t->dist += t->drift;
    t->frame++;
}

/* 4 motes drawn in toward the scythe, faster the farther they are. */
void death_motes_gather_task(void)
{
    DeathMotes *t = (DeathMotes *)&D_80162978[D_8015169C];
    VECTOR v;
    MATRIX *m;
    DR_MODE *p;
    int i, n, s;

    death_gather_sprites.frame = t->frame;
    n = t->first;
    for (i = 0; i < 4; i++) {
        if (!D_80062D98) {
            v.vx = death_place.vx - death_motes[n].vx;
            v.vy = death_place.vy - death_motes[n].vy;
            v.vz = death_place.vz - death_motes[n].vz;
            s = SquareRoot0(VectorNormal(&v, &v)) >> 6;
            death_motes[n].vx += s * v.vx >> 12;
            death_motes[n].vy += s * v.vy >> 12;
            death_motes[n].vz += s * v.vz >> 12;
        }
        m = battle_place_scaled(&death_motes[n], death_motes[n].pad, 0);
        if (m->t[2] > 0) {
            p = death_packet;
            func_80044A68(p, 0, 1, 0x20, 0);
            addPrim(D_801517C0->ot + (m->t[2] >> 4), p);
            p++;
            death_packet = p;
        }
        death_packet = battle_draw_sprite_set(&death_gather_sprites, D_801517C0->ot, 12, death_packet);
        if (++n >= 0x90)
            n = 0;
    }
    if (t->frame >= 11)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

/* The scythe: motes gather (frames 1-16), sparks rise (6-26), motes rise (21-95) while the scene darkens; the
 * swing starts on frame 30. */
void death_scythe_task(void)
{
    DeathScythe *t;
    DeathSpark *s;
    int i, n, a;
    int size;
    short fade;

    if (D_80062D98)
        return;
    t = (DeathScythe *)&D_80162978[D_8015169C];
    if (t->frame == 30) {
        s = (DeathSpark *)&D_80162978[battle_task_start(t->several ? death_sweep_task : death_swing_task)];
        s->pos = t->pos;
        s->ry = t->ry;
    }
    if (t->frame >= 1 && t->frame < 17) {
        size = 4778;
        n = death_next_mote;
        ((DeathMotes *)&D_80162978[battle_task_start(death_motes_gather_task)])->first = n;
        for (i = 0; i < 4; i++) {
            a = rand() % 4096 + 0x800;
            death_motes[n].vx = t->pos.vx + rand() % 1800 - 900;
            death_motes[n].vy = t->pos.vy - 2650;
            death_motes[n].vz = t->pos.vz + rand() % 1800 - 900;
            death_motes[n].pad = size * a >> 12;
            if (++n >= 0x90)
                n = 0;
        }
        death_next_mote = n;
    }
    if (t->frame >= 6 && t->frame < 27) {
        size = 4778;
        for (i = 0; i < 5; i++) {
            a = rand() % 2048 + 0x700;
            s = (DeathSpark *)&D_80162978[battle_task_start(death_spark_task)];
            s->pos = t->pos;
            s->pos.vy -= 2550;
            s->ry = ((i + death_next_mote) & 0xFFF) * 64;
            s->spin = rand() % 28 + 32;
            s->scale = size * a >> 12;
            s->dist = rand() % 30 + 28;
            s->rise = rand() % 60 + 220;
            s->drift = rand() % 15 + 20;
        }
    }
    if (t->frame >= 21 && t->frame < 96) {
        size = 4778;
        n = death_next_mote;
        ((DeathMotes *)&D_80162978[battle_task_start(death_motes_rise_task)])->first = n;
        if (++t->motes >= 5)
            t->motes = 5;
        for (i = 0; i < t->motes; i++) {
            a = rand() % 3072 + 0x700;
            death_motes[n].vx = t->pos.vx + rand() % 1100 - 550;
            death_motes[n].vy = t->pos.vy;
            death_motes[n].vz = t->pos.vz + rand() % 1100 - 550;
            death_motes[n].pad = size * a >> 12;
            if (++n >= 0x90)
                n = 0;
        }
        death_next_mote = n;
    }
    if (t->frame < 10) {
        D_800F5B70.r = D_800F5B70.g = D_800F5B70.b = 0;
        fade = t->frame * 204;
    } else if (t->frame >= 95) {
        fade = 0x800 - (t->frame - 95) * 256;
        if (fade < 0)
            fade = 0;
    } else
        fade = 0x800;
    if (t->frame >= 103) {
        fade = 0;
        t->state = -1;
    }
    D_800F5B70.fade = fade;
    t->frame++;
}

/* Starts the scythe by the one target, facing it, or by the attacker, facing the targets' middle. */
void death_place_task(void)
{
    DeathScythe *t;
    SVECTOR rot, v;
    MATRIX m;
    VECTOR axis;
    int i, n, first, d, a;
    short ry;

    i = 0;
    n = 0;
    for (; i < 10; i++)
        if (death_targets & (1 << i))
            if (++n == 1)
                first = i;
    t = (DeathScythe *)&D_80162978[D_8015169C];
    t->state = -1;
    if (n == 1 && D_801518E4[death_attacker].kind != 0x14) {
        t = (DeathScythe *)&D_80162978[battle_task_start(death_scythe_task)];
        battle_bone_position(first, D_801518E4[first].bone[10], &t->pos);
        d = D_801518E4[first].size + 224;
        if (d > 1900)
            d = 1900;
        ry = D_801518E4[first].node.rot.vy;
        t->dist = d;
        t->motes = 0;
        t->several = 0;
        t->ry = ry;
    } else {
        t = (DeathScythe *)&D_80162978[battle_task_start(death_scythe_task)];
        battle_bone_position(death_attacker, D_801518E4[death_attacker].bone[10], &t->pos);
        d = D_801518E4[death_attacker].size + 448;
        if (d > 1900)
            d = 1900;
        t->dist = d;
        t->motes = 0;
        t->several = 1;
        battle_targets_middle(death_targets, &death_middle);
        death_facing.vx = death_middle.vx - t->pos.vx;
        death_facing.vy = 0;
        death_facing.vz = death_middle.vz - t->pos.vz;
        VectorNormal(&death_facing, &death_facing);
        a = death_angle_axis(&death_ahead, &death_facing, &axis);
        t->ry = a;
        if (axis.vy < 0)
            t->ry = -a;
    }
    rot.vx = 0;
    rot.vy = t->ry;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    v.vx = 0;
    v.vy = 0;
    v.vz = -d;
    ApplyMatrixSV(&m, &v, &v);
    t->pos.vx += v.vx;
    t->pos.vy += 300 + v.vy;
    t->pos.vz += v.vz;
    if (t->pos.vy > 0)
        t->pos.vy = 0;
    death_place = t->pos;
    battle_sound(0x28, battle_pan_of(&t->pos), 0x1A5);
}

void death_begin(int targets, int attacker)
{
    death_flip = (int *)&D_80162978[battle_task_start(death_flip_task)];
    battle_queue_tim(death_tim, 0, 0, 0);
    battle_task_start(death_place_task);
    death_targets = targets;
    death_attacker = attacker;
    death_next_mote = 0;
}
