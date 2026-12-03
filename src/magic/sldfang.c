/* MAGIC/SLDFANG.BIN: 0x801B0000-0x801B3118, then its texture, model file, sprites, tables and the effect's state to
 * 0x801D69D4. Two entries (both give back the model file): at frame 12 three fangs (a second three at 21 in the
 * second entry) swing out from the attacker's hand, each a ribbon of quads trailing the hand's path, turning round
 * it; at 27 a burst on the first target: a cloud of puffs (and in the second entry glowing streaks) flies out from it.
 * The first entry's fangs are blue on a yellow fog, the second's the other way round. Sounds 0x186 and 0x1A3. The
 * plane and line functions and the dust task are left from shared code: nothing here uses them. GCC 2.6.3, ASPSX
 * 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* libgte's colour. */
typedef struct {
    unsigned char r, g, b, cd;
} CVECTOR;

/* battle_scene.c's sprite set (battle_draw_sprite_set), its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

/* A fang's task (its fang's ring and points by fang), and the main tasks (fang: the next fang). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short angle;  /* the fang's turn round the hand */
    short padE;
    short radius; /* how far out the fang swings */
    short dist;   /* how far ahead of the hand */
    short fang;
} FangTask;

/* A glowing streak flying out and slowing. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short size;
} FangGlow;

/* A task drawing count motes from first on. */
typedef struct {
    short state, frame;
    short pad4[4];
    short count;
    short padE[3];
    short first;
} FangCloud;

/* A mote of the cloud (222 of them, used round). */
typedef struct {
    short dead; /* off the screen: the dust task stops there */
    short pad2;
    SVECTOR pos;
    SVECTOR vel;
    short pad14;
    short size;
} FangMote;

/* A fang's path: the last 24 points of the hand, oldest at tail. */
typedef struct {
    int head, tail, count;
    SVECTOR *point[24];
} FangRing;

/* A fang's outline: at step i its edge stands h out from the path and spreads w to each side. */
typedef struct {
    short h, pad2;
    short w, pad6;
} FangShape;

/* An entry's colours: the fog, the fang's, and the fangs' turn a frame and between two steps. */
typedef struct {
    CVECTOR far;
    CVECTOR col;
    int turn;
    int step;
} FangStyle;

/* The scratchpad's work while a fang is drawn. */
typedef struct {
    int pad0;
    long p;
    long otz;
    long flag;
    SVECTOR hand; /* the hand this frame */
    SVECTOR last; /* the path's last point */
    SVECTOR mid;  /* between the two */
    int pad28[2];
    SVECTOR a, b; /* an edge's ends */
    long sxy[10]; /* the edge projected */
    long z[10];
    long sxy0[10]; /* the last edge's */
    long z0[10];
    long otz0;
    CVECTOR col;
    CVECTOR dq; /* col faded toward the far colour */
    CVECTOR dq0; /* the last edge's */
    int padF0[4];
    SVECTOR rot;
    MATRIX m;
    VECTOR v; /* ahead of the hand */
} FangJob;

#define JOB ((FangJob *)0x1F800000)

/* libgpu's two-colour line. */
typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char r1, g1, b1, p1;
    short x1, y1;
} LINE_G2;

int OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
int SquareRoot12(int a);
int ratan2(int y, int x);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int rsin(int a);
int rcos(int a);
int rand(void);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix2(MATRIX *m0, MATRIX *m1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
void DpqColor(CVECTOR *v0, int p, CVECTOR *v1);
void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, void *p);
int battle_pan_of(SVECTOR *v);

extern unsigned char sldfang_tim[]; /* the texture (a TIM) */
extern unsigned char sldfang_model[]; /* the model file, which the entries give back */
extern VECTOR sldfang_ahead; /* ahead: 0, 0, 1 */
extern VECTOR sldfang_behind; /* behind: 0, 0, -1 */
extern FangShape sldfang_shape[24], sldfang_shape2[24]; /* the first three fangs' outline, the second three's */
extern BattleSpriteSet sldfang_glow_set; /* the glowing streak */
extern BattleSpriteSet sldfang_puff_set; /* a puff of the cloud */
extern unsigned char sldfang_packets0[0xC000], sldfang_packets1[0xC000]; /* the packets of this frame and the last */
extern void *sldfang_packet; /* the next free packet */
extern int *sldfang_flip; /* the flip task's record */
extern int sldfang_targets; /* the targets */
extern int sldfang_target; /* the first target */
extern int sldfang_attacker; /* the attacker */
extern int sldfang_next_mote; /* the next mote */
extern FangMote sldfang_motes[222];
extern FangRing sldfang_paths[6];
extern SVECTOR sldfang_path_points[6][24]; /* the fangs' paths' points */
extern FangStyle sldfang_styles[2]; /* the first three fangs', the second three's */

void sldfang_begin(int targets, int attacker, int second);

/* Picks the frame's packet buffer; ends when it's the last task running. */
void sldfang_flip_task(void)
{
    sldfang_packet = !D_800F8368 ? sldfang_packets0 : sldfang_packets1;
    if (D_80162080 < 2)
        *sldfang_flip = -1;
}

unsigned char *sldfang_start(int targets, int attacker)
{
    sldfang_begin(targets, attacker, 0);
    return sldfang_model;
}

unsigned char *sldfang_start_second(int targets, int attacker)
{
    sldfang_begin(targets, attacker, 1);
    return sldfang_model;
}

/* The turn from a to b: their cross product, normalised into axis, and the angle between them. */
int sldfang_turn_between(VECTOR *a, VECTOR *b, VECTOR *axis)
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
void sldfang_axis_matrix(int angle, MATRIX *m, VECTOR *axis);

#ifdef NON_MATCHING
/* Register allocation only: x and the constant 0x1000 swap t4 and t5 (as brizag2.c's twin). */
void sldfang_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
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
INCLUDE_ASM("asm/magic/sldfang/nonmatchings/sldfang", sldfang_axis_matrix);
#endif

/* Moves p onto the plane through o with normal n. */
void sldfang_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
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

/* How far below a, along up, the plane through b with normal n is. */
short sldfang_plane_drop(SVECTOR *a, SVECTOR *b, VECTOR *n)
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

/* A quad from the last edge to this one, step n of count: faded toward the far colour the newer it is. */
void sldfang_draw_step(FangJob *job, int n, int count)
{
    POLY_G4 *p;
    unsigned int c0, c1;
    int z;

    DpqColor(&job->col, 0x1000 / count * n, &job->dq);
    p = sldfang_packet;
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
    sldfang_packet = p;
}

/* Projects an edge. */
void sldfang_project_edge(FangJob *job, SVECTOR *a, SVECTOR *b)
{
    job->otz = RotTransPers(a, &job->sxy[0], &job->p, &job->flag);
    RotTransPers(b, &job->sxy[1], &job->p, &job->flag);
}

/* A semi-transparent line from a to b in one colour. */
void sldfang_line(SVECTOR *a, SVECTOR *b, unsigned int rgb)
{
    LINE_G2 *l;
    long p, flag;
    int z;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    l = (LINE_G2 *)sldfang_packet;
    z = RotTransPers(a, (long *)&l->x0, &p, &flag);
    RotTransPers(b, (long *)&l->x1, &p, &flag);
    setlen(l, 4);
    *(unsigned int *)&l->r0 = rgb;
    *(unsigned int *)&l->r1 = rgb;
    l->code = 0x52;
    addPrim(D_801517C0->ot + (z >> 2), l);
    l++;
    sldfang_packet = l;
}

/* Empties the fangs' paths. */
void sldfang_clear_paths(void)
{
    int i, j;

    for (i = 0; i < 6; i++) {
        sldfang_paths[i].head = sldfang_paths[i].tail = sldfang_paths[i].count = 0;
        for (j = 23; j >= 0; j--)
            sldfang_paths[i].point[j] = 0;
    }
}

/* Adds a point to a fang's path, dropping the oldest when it's full. */
void sldfang_path_add(FangRing *r, SVECTOR *p);

#ifdef NON_MATCHING
/* Scheduling only: the game loads the count after the tail (a dozen orders and forms tried). */
void sldfang_path_add(FangRing *r, SVECTOR *p)
{
    int head = r->head;
    int tail = r->tail;
    int count = r->count;

    r->point[head] = p;
    count++;
    if (count >= 24)
        count = 24;
    head++;
    if (head >= 24)
        head = 0;
    if (head == tail) {
        count--;
        if (count < 0)
            count = 0;
        tail++;
        if (tail >= 24)
            tail = 0;
    }
    r->head = head;
    r->tail = tail;
    r->count = count;
}
#else
INCLUDE_ASM("asm/magic/sldfang/nonmatchings/sldfang", sldfang_path_add);
#endif

/* A fang of the first three: adds the hand's way since the last frame to its path (one point between for its first
 * 10 frames, three later), then draws its outline along the path, turning round it; its tail shortens from frame 16,
 * gone at 24. */
void sldfang_fang_task(void);

#ifdef NON_MATCHING
/* Scheduling and registers (475 instructions to 477): the game loads the facing with lh and the fang's angle late. */
void sldfang_fang_task(void)
{
    FangJob *job = JOB;
    FangTask *t = (FangTask *)&D_80162978[D_8015169C];
    FangRing *ring = &sldfang_paths[t->fang];
    SVECTOR *pts = sldfang_path_points[t->fang];
    SVECTOR *p;
    int i, j, k, count, radius, dist, angle, step;

    if (!D_80062D98) {
        battle_bone_position(sldfang_attacker, D_801518E4[sldfang_attacker].bone[10], &job->hand);
        job->hand.vy = -380;
        k = ring->head - 1;
        if (k < 0)
            k = 23;
        job->last = pts[k];
        if (t->frame < 10) {
            pts[ring->head].vx = (job->hand.vx + job->last.vx) >> 1;
            pts[ring->head].vy = -380;
            pts[ring->head].vz = (job->hand.vz + job->last.vz) >> 1;
            sldfang_path_add(ring, &pts[ring->head]);
        } else {
            job->mid.vy = -380;
            job->mid.vx = (job->hand.vx + job->last.vx) >> 1;
            job->mid.vz = (job->hand.vz + job->last.vz) >> 1;
            pts[ring->head].vx = (job->mid.vx + job->last.vx) >> 1;
            pts[ring->head].vy = -380;
            pts[ring->head].vz = (job->mid.vz + job->last.vz) >> 1;
            sldfang_path_add(ring, &pts[ring->head]);
            pts[ring->head] = job->mid;
            sldfang_path_add(ring, &pts[ring->head]);
            pts[ring->head].vx = (job->mid.vx + job->hand.vx) >> 1;
            pts[ring->head].vy = -380;
            pts[ring->head].vz = (job->mid.vz + job->hand.vz) >> 1;
            sldfang_path_add(ring, &pts[ring->head]);
        }
        pts[ring->head] = job->hand;
        sldfang_path_add(ring, &pts[ring->head]);
    }
    angle = t->angle + t->frame * sldfang_styles[0].turn;
    step = sldfang_styles[0].step;
    job->rot.vx = 0;
    job->rot.vz = 0;
    job->rot.vy = D_801518E4[sldfang_attacker].node.rot.vy;
    RotMatrixYXZ(&job->rot, &job->m);
    ApplyMatrixLV(&job->m, &sldfang_ahead, &job->v);
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    SetFarColor(sldfang_styles[0].far.r, sldfang_styles[0].far.g, sldfang_styles[0].far.b);
    *(int *)&job->col = *(int *)&job->dq = *(int *)&sldfang_styles[0].col;
    k = ring->head - 1;
    count = ring->count - 1;
    radius = t->radius;
    dist = t->dist;
    if (k < 0)
        k = 23;
    job->a = *ring->point[k];
    job->a.vx += dist * job->v.vx >> 12;
    job->a.vy += dist * job->v.vy >> 12;
    job->a.vz += dist * job->v.vz >> 12;
    sldfang_project_edge(job, &job->a, &job->a);
    for (i = 1; i <= count; i++) {
        if (k < 0)
            k = 23;
        j = k - 1;
        if (j < 0)
            j = 23;
        angle += step;
        job->a.vx = 0;
        job->a.vz = dist;
        job->a.vy = -(sldfang_shape[i].h + radius);
        job->rot.vz = angle - sldfang_shape[i - 1].w;
        RotMatrixYXZ(&job->rot, &job->m);
        ApplyMatrixSV(&job->m, &job->a, &job->b);
        job->rot.vz = angle + sldfang_shape[i - 1].w;
        RotMatrixYXZ(&job->rot, &job->m);
        ApplyMatrixSV(&job->m, &job->a, &job->a);
        p = ring->point[j];
        job->a.vx += p->vx;
        job->a.vy += p->vy;
        job->a.vz += p->vz;
        k--;
        job->b.vx += p->vx;
        job->b.vy += p->vy;
        job->b.vz += p->vz;
        job->sxy0[0] = job->sxy[0];
        job->sxy0[1] = job->sxy[1];
        job->otz0 = job->otz;
        *(int *)&job->dq0 = *(int *)&job->dq;
        SetRotMatrix(&D_800FA63C.m);
        SetTransMatrix(&D_800FA63C.m);
        sldfang_project_edge(job, &job->a, &job->b);
        sldfang_draw_step(job, count - i, count);
    }
    if (t->frame >= 24)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame >= 16)
        ring->count -= 2;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/sldfang/nonmatchings/sldfang", sldfang_fang_task);
#endif

/* A fang of the second three: as sldfang_fang_task, three points between from frame 2, at most 16 steps drawn, its tail
 * shortening from frame 7, gone at 16. */
void sldfang_fang2_task(void);

#ifdef NON_MATCHING
/* As sldfang_fang_task: 479 instructions to 481, the facing's load and the angle's. */
void sldfang_fang2_task(void)
{
    FangJob *job = JOB;
    FangTask *t = (FangTask *)&D_80162978[D_8015169C];
    FangRing *ring = &sldfang_paths[t->fang];
    SVECTOR *pts = sldfang_path_points[t->fang];
    SVECTOR *p;
    int i, j, k, count, radius, dist, angle, step;

    if (!D_80062D98) {
        battle_bone_position(sldfang_attacker, D_801518E4[sldfang_attacker].bone[10], &job->hand);
        job->hand.vy = -380;
        k = ring->head - 1;
        if (k < 0)
            k = 23;
        job->last = pts[k];
        if (t->frame < 2) {
            pts[ring->head].vx = (job->hand.vx + job->last.vx) >> 1;
            pts[ring->head].vy = -380;
            pts[ring->head].vz = (job->hand.vz + job->last.vz) >> 1;
            sldfang_path_add(ring, &pts[ring->head]);
        } else {
            job->mid.vy = -380;
            job->mid.vx = (job->hand.vx + job->last.vx) >> 1;
            job->mid.vz = (job->hand.vz + job->last.vz) >> 1;
            pts[ring->head].vx = (job->mid.vx + job->last.vx) >> 1;
            pts[ring->head].vy = -380;
            pts[ring->head].vz = (job->mid.vz + job->last.vz) >> 1;
            sldfang_path_add(ring, &pts[ring->head]);
            pts[ring->head] = job->mid;
            sldfang_path_add(ring, &pts[ring->head]);
            pts[ring->head].vx = (job->mid.vx + job->hand.vx) >> 1;
            pts[ring->head].vy = -380;
            pts[ring->head].vz = (job->mid.vz + job->hand.vz) >> 1;
            sldfang_path_add(ring, &pts[ring->head]);
        }
        pts[ring->head] = job->hand;
        sldfang_path_add(ring, &pts[ring->head]);
    }
    angle = t->angle + t->frame * sldfang_styles[1].turn;
    step = sldfang_styles[1].step;
    job->rot.vx = 0;
    job->rot.vz = 0;
    job->rot.vy = D_801518E4[sldfang_attacker].node.rot.vy;
    RotMatrixYXZ(&job->rot, &job->m);
    ApplyMatrixLV(&job->m, &sldfang_ahead, &job->v);
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    SetFarColor(sldfang_styles[1].far.r, sldfang_styles[1].far.g, sldfang_styles[1].far.b);
    *(int *)&job->col = *(int *)&job->dq = *(int *)&sldfang_styles[1].col;
    count = ring->count - 1;
    radius = t->radius;
    dist = t->dist;
    if (count > 15)
        count = 15;
    k = ring->head - 1;
    if (k < 0)
        k = 23;
    job->a = *ring->point[k];
    job->a.vx += dist * job->v.vx >> 12;
    job->a.vy += dist * job->v.vy >> 12;
    job->a.vz += dist * job->v.vz >> 12;
    sldfang_project_edge(job, &job->a, &job->a);
    for (i = 1; i <= count; i++) {
        if (k < 0)
            k = 23;
        j = k - 1;
        if (j < 0)
            j = 23;
        angle += step;
        job->a.vx = 0;
        job->a.vz = dist;
        job->a.vy = -(sldfang_shape2[i].h + radius);
        job->rot.vz = angle - sldfang_shape2[i - 1].w;
        RotMatrixYXZ(&job->rot, &job->m);
        ApplyMatrixSV(&job->m, &job->a, &job->b);
        job->rot.vz = angle + sldfang_shape2[i - 1].w;
        RotMatrixYXZ(&job->rot, &job->m);
        ApplyMatrixSV(&job->m, &job->a, &job->a);
        p = ring->point[j];
        job->a.vx += p->vx;
        job->a.vy += p->vy;
        job->a.vz += p->vz;
        k--;
        job->b.vx += p->vx;
        job->b.vy += p->vy;
        job->b.vz += p->vz;
        job->sxy0[0] = job->sxy[0];
        job->sxy0[1] = job->sxy[1];
        job->otz0 = job->otz;
        *(int *)&job->dq0 = *(int *)&job->dq;
        SetRotMatrix(&D_800FA63C.m);
        SetTransMatrix(&D_800FA63C.m);
        sldfang_project_edge(job, &job->a, &job->b);
        sldfang_draw_step(job, count - i, count);
    }
    if (t->frame >= 16)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame >= 7)
        ring->count -= 2;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/sldfang/nonmatchings/sldfang", sldfang_fang2_task);
#endif

/* A glowing streak, stood up and turned to the attacker's facing, stretched twice as tall; 7 frames. */
void sldfang_glow_task(void)
{
    FangGlow *t = (FangGlow *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m, turn;
    VECTOR scale;
    MATRIX unused; /* the game's frame has room for one */

    sldfang_glow_set.frame = t->frame;
    rot.vx = 0x400;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    rot.vx = 0;
    rot.vy = D_801518E4[sldfang_attacker].node.rot.vy;
    rot.vz = 0;
    RotMatrix(&rot, &turn);
    MulMatrix2(&turn, &m);
    scale.vx = scale.vz = t->size;
    scale.vy = scale.vx * 2;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    sldfang_packet = battle_draw_sprite_set(&sldfang_glow_set, D_801517C0->ot, 12, sldfang_packet);
    if (t->frame >= 7)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vz += t->vel.vz;
    t->frame++;
    t->vel.vx -= t->vel.vx >> 4;
    t->vel.vz -= t->vel.vz >> 4;
}

/* Draws count motes of the cloud as puffs, moving and slowing each; 11 frames. */
void sldfang_cloud_task(void)
{
    FangCloud *t = (FangCloud *)&D_80162978[D_8015169C];
    SVECTOR unused1; /* the game's frame has room for these */
    MATRIX unused2;
    VECTOR unused3;
    int i, k;

    sldfang_puff_set.frame = t->frame / 4;
    k = t->first;
    for (i = 0; i < t->count; i++) {
        battle_place_scaled(&sldfang_motes[k].pos, sldfang_motes[k].size, -(sldfang_motes[k].size >> 3));
        sldfang_packet = battle_draw_sprite_set(&sldfang_puff_set, D_801517C0->ot, 12, sldfang_packet);
        if (D_80062D98)
            continue;
        sldfang_motes[k].pos.vx += sldfang_motes[k].vel.vx;
        sldfang_motes[k].pos.vy += sldfang_motes[k].vel.vy;
        sldfang_motes[k].pos.vz += sldfang_motes[k].vel.vz;
        sldfang_motes[k].vel.vx -= sldfang_motes[k].vel.vx >> 4;
        sldfang_motes[k].vel.vy -= sldfang_motes[k].vel.vy >> 4;
        sldfang_motes[k].vel.vz -= sldfang_motes[k].vel.vz >> 4;
        if (++k >= 222)
            k = 0;
    }
    if (t->frame >= 11)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

/* Draws up to 18 motes from first on as grey dots, stopping at one gone off the screen; 5 frames. */
void sldfang_dust_task(void)
{
    FangCloud *t = (FangCloud *)&D_80162978[D_8015169C];
    TILE_1 *q;
    long p, flag;
    int i, k, otz;

    q = sldfang_packet;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    k = t->first;
    for (i = 0; i < 18; i++) {
        if (sldfang_motes[k].dead)
            continue;
        otz = RotTransPers(&sldfang_motes[k].pos, (long *)&q->x0, &p, &flag);
        if (flag & 0x60000) {
            sldfang_motes[k].dead = 1;
            continue;
        }
        *(unsigned int *)&q->r0 = 0x686868;
        setlen(q, 2);
        q->code = 0x6A;
        addPrim(D_801517C0->ot + (otz >> 2), q);
        q++;
        if (D_80062D98)
            continue;
        sldfang_motes[k].pos.vx += sldfang_motes[k].vel.vx;
        sldfang_motes[k].pos.vy += sldfang_motes[k].vel.vy;
        sldfang_motes[k].pos.vz += sldfang_motes[k].vel.vz;
        if (++k >= 222)
            k = 0;
    }
    sldfang_packet = q;
    if (t->frame >= 5)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

/* The first entry's burst: for 3 frames 8 motes a frame fly out from pos, away from the attacker; 7 frames. */
void sldfang_burst_task(void)
{
    FangTask *t;
    FangCloud *c;
    SVECTOR rot;
    MATRIX m;
    VECTOR d, unused;
    int i, k, r, size;

    if (D_80062D98)
        return;
    t = (FangTask *)&D_80162978[D_8015169C];
    if (t->frame >= 0 && t->frame < 3) {
        k = sldfang_next_mote;
        c = (FangCloud *)&D_80162978[battle_task_start(sldfang_cloud_task)];
        size = 0xDDD;
        c->count = 8;
        c->first = k;
        rot.vx = 0;
        rot.vy = D_801518E4[sldfang_attacker].node.rot.vy;
        rot.vz = 0;
        RotMatrix(&rot, &m);
        for (i = 0; i < 8; i++) {
            d.vx = rand() % 4096 - 0x800;
            d.vy = rand() % 4096 - 0x800;
            d.vz = -(rand() % 2048 + 0x800);
            VectorNormal(&d, &d);
            ApplyMatrixLV(&m, &d, &d);
            sldfang_motes[k].dead = 0;
            r = rand() % 260;
            sldfang_motes[k].pos.vx = t->pos.vx + (r * d.vx >> 12);
            sldfang_motes[k].pos.vy = t->pos.vy + (r * d.vy >> 12);
            sldfang_motes[k].pos.vz = t->pos.vz + (r * d.vz >> 12);
            r = rand() % 120 + 0x122;
            sldfang_motes[k].vel.vx = r * d.vx >> 12;
            sldfang_motes[k].vel.vy = r * d.vy >> 12;
            sldfang_motes[k].vel.vz = r * d.vz >> 12;
            r = rand() % 3072 + 0xC00;
            sldfang_motes[k].size = size * r >> 12;
            if (++k >= 222)
                k = 0;
        }
        sldfang_next_mote = k;
    }
    if (t->frame >= 6)
        t->state = -1;
    t->frame++;
}

/* The second entry's burst: frames 1-4, 4 glowing streaks a frame from round pos; frames 0-2, 11 motes a frame as
 * sldfang_burst_task's; 14 frames. */
void sldfang_burst2_task(void)
{
    FangTask *t;
    FangGlow *g;
    FangCloud *c;
    SVECTOR rot;
    MATRIX m;
    VECTOR dir, off;
    int i, k, r, spread, size;

    if (D_80062D98)
        return;
    t = (FangTask *)&D_80162978[D_8015169C];
    if (t->frame >= 1 && t->frame < 5) {
        size = 0x2333;
        rot.vx = 0;
        rot.vy = D_801518E4[sldfang_attacker].node.rot.vy;
        rot.vz = 0;
        RotMatrix(&rot, &m);
        spread = 0x600;
        ApplyMatrixLV(&m, &sldfang_behind, &dir);
        for (i = 0; i < 4; i++) {
            g = (FangGlow *)&D_80162978[battle_task_start(sldfang_glow_task)];
            off.vx = rand() % 4096 - 0x800;
            off.vy = 0;
            off.vz = rand() % 2048;
            VectorNormal(&off, &off);
            ApplyMatrixLV(&m, &off, &off);
            r = (spread >> 1) + rand() % spread;
            g->pos.vx = t->pos.vx + (r * off.vx >> 12);
            g->pos.vy = -80;
            g->pos.vz = t->pos.vz + (r * off.vz >> 12);
            r = rand() % 160 + 100;
            g->vel.vx = r * dir.vx >> 12;
            g->vel.vy = 0;
            g->vel.vz = r * dir.vz >> 12;
            r = rand() % 3072 + 0xA00;
            g->size = size * r >> 12;
        }
    }
    if (t->frame >= 0 && t->frame < 3) {
        k = sldfang_next_mote;
        c = (FangCloud *)&D_80162978[battle_task_start(sldfang_cloud_task)];
        size = 0xDDD;
        c->count = 11;
        c->first = k;
        rot.vx = 0;
        rot.vy = D_801518E4[sldfang_attacker].node.rot.vy;
        rot.vz = 0;
        RotMatrix(&rot, &m);
        for (i = 0; i < 11; i++) {
            dir.vx = rand() % 4096 - 0x800;
            dir.vy = rand() % 4096 - 0x800;
            dir.vz = -(rand() % 2048 + 0x800);
            VectorNormal(&dir, &dir);
            ApplyMatrixLV(&m, &dir, &dir);
            sldfang_motes[k].dead = 0;
            r = rand() % 260;
            sldfang_motes[k].pos.vx = t->pos.vx + (r * dir.vx >> 12);
            sldfang_motes[k].pos.vy = t->pos.vy + (r * dir.vy >> 12);
            sldfang_motes[k].pos.vz = t->pos.vz + (r * dir.vz >> 12);
            r = rand() % 120 + 0x122;
            sldfang_motes[k].vel.vx = r * dir.vx >> 12;
            sldfang_motes[k].vel.vy = r * dir.vy >> 12;
            sldfang_motes[k].vel.vz = r * dir.vz >> 12;
            r = rand() % 3072 + 0xC00;
            sldfang_motes[k].size = size * r >> 12;
            if (++k >= 222)
                k = 0;
        }
        sldfang_next_mote = k;
    }
    if (t->frame >= 14)
        t->state = -1;
    t->frame++;
}

/* The first entry: three fangs at frame 12, the burst on the first target at 27. */
void sldfang_main_task(void)
{
    FangTask *t;
    FangTask *f;
    SVECTOR v;
    int i, n;

    if (D_80062D98)
        return;
    t = (FangTask *)&D_80162978[D_8015169C];
    if (t->frame == 12) {
        n = t->fang;
        for (i = 0; i < 3; i++) {
            f = (FangTask *)&D_80162978[battle_task_start(sldfang_fang_task)];
            f->fang = n;
            f->angle = i * 0x550;
            f->radius = 0x78;
            f->dist = -600;
            battle_bone_position(sldfang_attacker, D_801518E4[sldfang_attacker].bone[10], sldfang_path_points[n]);
            sldfang_path_points[n][0].vy = -380;
            sldfang_path_add(&sldfang_paths[n], sldfang_path_points[n]);
            n++;
        }
        t->fang = n;
        battle_sound(0x20, 0x40, 0x186);
    }
    if (t->frame == 27) {
        battle_bone_position(sldfang_attacker, D_801518E4[sldfang_attacker].bone[0], &v);
        f = (FangTask *)&D_80162978[battle_task_start(sldfang_burst_task)];
        f->pos.vx = t->pos.vx;
        f->pos.vy = v.vy;
        f->pos.vz = t->pos.vz;
        t->state = -1;
        battle_sound(0x20, battle_pan_of(&f->pos), 0x1A3);
    }
    t->frame++;
}

/* The second entry: three fangs at frame 12, three wider at 21, the burst on the first target at 27, sized by the
 * attacker. */
void sldfang_main2_task(void)
{
    FangTask *t;
    FangTask *f;
    SVECTOR v;
    int i, n;

    if (D_80062D98)
        return;
    t = (FangTask *)&D_80162978[D_8015169C];
    if (t->frame == 12) {
        n = t->fang;
        for (i = 0; i < 3; i++) {
            f = (FangTask *)&D_80162978[battle_task_start(sldfang_fang_task)];
            f->fang = n;
            f->angle = i * 0x550;
            f->radius = 0x78;
            f->dist = -600;
            battle_bone_position(sldfang_attacker, D_801518E4[sldfang_attacker].bone[10], sldfang_path_points[n]);
            sldfang_path_points[n][0].vy = -380;
            sldfang_path_add(&sldfang_paths[n], sldfang_path_points[n]);
            n++;
        }
        t->fang = n;
        battle_sound(0x20, 0x40, 0x186);
    }
    if (t->frame == 21) {
        n = t->fang;
        for (i = 0; i < 3; i++) {
            f = (FangTask *)&D_80162978[battle_task_start(sldfang_fang2_task)];
            f->fang = n;
            f->angle = 1000 + i * 0x550;
            f->radius = 300;
            f->dist = -800;
            battle_bone_position(sldfang_attacker, D_801518E4[sldfang_attacker].bone[10], sldfang_path_points[n]);
            sldfang_path_points[n][0].vy = -380;
            sldfang_path_add(&sldfang_paths[n], sldfang_path_points[n]);
            n++;
        }
        t->fang = n;
    }
    if (t->frame == 27) {
        battle_bone_position(sldfang_attacker, D_801518E4[sldfang_attacker].bone[0], &v);
        f = (FangTask *)&D_80162978[battle_task_start(sldfang_burst2_task)];
        f->pos.vx = t->pos.vx;
        f->pos.vy = v.vy;
        f->pos.vz = t->pos.vz;
        i = D_801518E4[sldfang_attacker].size + 0x100;
        if (i > 0x76C)
            i = 0x76C;
        f->angle = i;
        t->state = -1;
        battle_sound(0x20, battle_pan_of(&f->pos), 0x1A3);
    }
    t->frame++;
}

/* Runs once: the first entry's colours, its main task at the first target, and empty paths. */
void sldfang_begin_task(void);

#ifdef NON_MATCHING
/* Registers: the game keeps the tasks' base in s1 from before the slot's end and 8 in v1 (as club1.c's begin). */
void sldfang_begin_task(void)
{
    FangTask *t;

    D_80162978[D_8015169C].t.state = -1;
    t = (FangTask *)&D_80162978[battle_task_start(sldfang_main_task)];
    battle_bone_position(sldfang_target, D_801518E4[sldfang_target].bone[0], &t->pos);
    t->fang = 0;
    sldfang_styles[0].far.r = 0x20;
    sldfang_styles[0].far.g = 0x20;
    sldfang_styles[0].far.b = 0x88;
    sldfang_styles[0].turn = -0x30;
    sldfang_styles[0].step = 0x40;
    sldfang_styles[1].far.r = 0x28;
    sldfang_styles[1].far.g = 0x28;
    sldfang_styles[1].far.b = 0xA0;
    sldfang_styles[1].turn = -0x90;
    sldfang_styles[0].col.r = 0;
    sldfang_styles[0].col.g = 0;
    sldfang_styles[0].col.b = 8;
    sldfang_styles[1].col.r = 0;
    sldfang_styles[1].col.g = 0;
    sldfang_styles[1].col.b = 8;
    sldfang_styles[1].step = 0x52;
    sldfang_clear_paths();
}
#else
INCLUDE_ASM("asm/magic/sldfang/nonmatchings/sldfang", sldfang_begin_task);
#endif

/* Runs once: the second entry's colours (the first's, red and blue swapped), its main task, and empty paths. */
void sldfang_begin2_task(void);

#ifdef NON_MATCHING
/* As sldfang_begin_task. */
void sldfang_begin2_task(void)
{
    FangTask *t;

    D_80162978[D_8015169C].t.state = -1;
    t = (FangTask *)&D_80162978[battle_task_start(sldfang_main2_task)];
    battle_bone_position(sldfang_target, D_801518E4[sldfang_target].bone[0], &t->pos);
    t->fang = 0;
    sldfang_styles[0].far.r = 0x88;
    sldfang_styles[0].far.g = 0x88;
    sldfang_styles[0].far.b = 0x20;
    sldfang_styles[0].turn = -0x30;
    sldfang_styles[0].step = 0x40;
    sldfang_styles[1].far.r = 0xA0;
    sldfang_styles[1].far.g = 0xA0;
    sldfang_styles[1].far.b = 0x28;
    sldfang_styles[1].turn = -0x90;
    sldfang_styles[0].col.r = 8;
    sldfang_styles[0].col.g = 0;
    sldfang_styles[0].col.b = 0;
    sldfang_styles[1].col.r = 8;
    sldfang_styles[1].col.g = 0;
    sldfang_styles[1].col.b = 0;
    sldfang_styles[1].step = 0x52;
    sldfang_clear_paths();
}
#else
INCLUDE_ASM("asm/magic/sldfang/nonmatchings/sldfang", sldfang_begin2_task);
#endif

void sldfang_begin(int targets, int attacker, int second)
{
    int i, n;

    sldfang_flip = (int *)&D_80162978[battle_task_start(sldfang_flip_task)];
    battle_queue_tim(sldfang_tim, 0, 0, 0);
    sldfang_targets = targets;
    for (i = 0, n = 0; i < 10; i++) {
        if ((targets >> i) & 1 && ++n == 1)
            sldfang_target = i;
    }
    sldfang_attacker = attacker;
    battle_task_start(second ? sldfang_begin2_task : sldfang_begin_task);
    sldfang_next_mote = 0;
}
