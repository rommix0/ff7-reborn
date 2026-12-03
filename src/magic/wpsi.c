/* MAGIC/WPSI.BIN: 0x801B0000-0x801B2564, then fourteen weapon models and the packet buffers. A thrown weapon: one
 * entry per model, each flies from the attacker to the first target in one of three ways. Kind 0 flies point first,
 * nose bobbing, and stops in the target (hit at frame 11); kind 1 flies point first, fast (hit at frame 5); kind 2
 * flies point first trailing two ribbons that wind round its path (hit at frame 6). The plane and line functions are
 * left from shared code: nothing here uses them. GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* libgte's colour. */
typedef struct {
    unsigned char r, g, b, cd;
} CVECTOR;

/* The thrown weapon: its place, the step it takes each frame, and kind 0's bob (an angle). */
typedef struct {
    short state, frame;
    SVECTOR pos; /* pos.pad: the bob */
    short vx, vy, vz;
    short bob_step;
    short pad14[4];
    short trail; /* a ribbon's task: which ribbon */
} WpsiWeapon;

/* A ribbon's path: the last 24 points of the weapon's, oldest at tail. */
typedef struct {
    int head, tail, count;
    SVECTOR *point[24];
} WpsiRing;

/* A ribbon's look: the fog and its colour, its turn round the path (at the start, a frame, between two steps), and
 * at each step how far out it stands and how wide it spreads (each stepping), and how far behind the point. */
typedef struct {
    CVECTOR far;
    CVECTOR col;
    int angle, turn, step;
    int pad14;
    int h, h_step;
    int pad20;
    int w, w_step;
    int pad2C;
    int dist;
} WpsiStyle;

/* The scratchpad's work while a ribbon is drawn. */
typedef struct {
    int pad0;
    long p;
    long otz;
    long flag;
    SVECTOR tip; /* the weapon this frame */
    SVECTOR last; /* and last frame */
    SVECTOR mid; /* between the two */
    int pad28[2];
    SVECTOR a, b; /* an edge's ends */
    long sxy[2]; /* the edge projected */
    long sxy0[2]; /* the last edge's */
    long otz0;
    CVECTOR col;
    CVECTOR dq; /* col faded toward the far colour */
    CVECTOR dq0; /* the last edge's */
    int h, pad64;
    int w, pad6C;
    SVECTOR rot;
    MATRIX m; /* the turn onto the weapon's flight */
    MATRIX turn;
    VECTOR v; /* the weapon's ahead */
    VECTOR axis;
} WpsiJob;

#define JOB ((WpsiJob *)0x1F800000)

/* libgpu's two-colour line. */
typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char r1, g1, b1, p1;
    short x1, y1;
} LINE_G2;

#define DRAW ((BattleDraw *)0x1F800000)

int OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
int SquareRoot12(int a);
int SquareRoot0(int a);
int ratan2(int y, int x);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int rsin(int a);
int rcos(int a);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix2(MATRIX *m0, MATRIX *m1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
void DpqColor(CVECTOR *v0, int p, CVECTOR *v1);
int battle_pan_of(SVECTOR *v);

extern unsigned char wpsi_weapon0[], wpsi_weapon1[], wpsi_weapon2[], wpsi_weapon3[], wpsi_weapon4[], wpsi_weapon5[],
    wpsi_weapon6[], wpsi_weapon7[], wpsi_weapon8[], wpsi_weapon9[], wpsi_weapon10[], wpsi_weapon11[],
    wpsi_weapon12[], wpsi_weapon13[]; /* the weapons */
extern VECTOR wpsi_ahead; /* ahead: 0, 0, -1 */
extern unsigned char wpsi_packets0[0xC000], wpsi_packets1[0xC000]; /* the packets of this frame and the last */
extern void *wpsi_packet; /* the next free packet */
extern int *wpsi_flip; /* the flip task's record */
extern int wpsi_targets; /* the targets */
extern int wpsi_target; /* the first target */
extern int wpsi_attacker; /* the attacker */
extern SVECTOR wpsi_target_pos; /* the target */
extern SVECTOR wpsi_attacker_pos; /* the attacker; .pad its facing */
extern VECTOR wpsi_attacker_ahead; /* the attacker's ahead */
extern VECTOR wpsi_dir; /* attacker to target, normalised */
extern unsigned char *wpsi_weapon; /* the weapon thrown */
extern int wpsi_kind; /* how it flies: 0, 1 or 2 */
extern SVECTOR wpsi_tip; /* kind 2: the weapon this frame */
extern SVECTOR wpsi_last; /* the weapon last frame */
extern WpsiRing wpsi_ribbon_paths[2]; /* the ribbons' paths */
extern SVECTOR wpsi_ribbon_points[2][24]; /* their points */
extern WpsiStyle wpsi_ribbon_styles[2]; /* the ribbons' looks */

void wpsi_setup(int targets, int attacker);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void wpsi_flip_task(void)
{
    wpsi_packet = !D_800F8368 ? wpsi_packets0 : wpsi_packets1;
    if (D_80162080 < 2)
        *wpsi_flip = -1;
}

void wpsi_start0(int targets, int attacker)
{
    wpsi_weapon = wpsi_weapon0;
    wpsi_kind = 0;
    wpsi_setup(targets, attacker);
}

void wpsi_start1(int targets, int attacker)
{
    wpsi_weapon = wpsi_weapon1;
    wpsi_kind = 0;
    wpsi_setup(targets, attacker);
}

void wpsi_start2(int targets, int attacker)
{
    wpsi_weapon = wpsi_weapon2;
    wpsi_kind = 0;
    wpsi_setup(targets, attacker);
}

void wpsi_start3(int targets, int attacker)
{
    wpsi_weapon = wpsi_weapon3;
    wpsi_kind = 1;
    wpsi_setup(targets, attacker);
}

void wpsi_start4(int targets, int attacker)
{
    wpsi_weapon = wpsi_weapon4;
    wpsi_kind = 0;
    wpsi_setup(targets, attacker);
}

void wpsi_start5(int targets, int attacker)
{
    wpsi_weapon = wpsi_weapon5;
    wpsi_kind = 1;
    wpsi_setup(targets, attacker);
}

void wpsi_start6(int targets, int attacker)
{
    wpsi_weapon = wpsi_weapon6;
    wpsi_kind = 0;
    wpsi_setup(targets, attacker);
}

void wpsi_start7(int targets, int attacker)
{
    wpsi_weapon = wpsi_weapon7;
    wpsi_kind = 0;
    wpsi_setup(targets, attacker);
}

void wpsi_start8(int targets, int attacker)
{
    wpsi_weapon = wpsi_weapon8;
    wpsi_kind = 0;
    wpsi_setup(targets, attacker);
}

void wpsi_start9(int targets, int attacker)
{
    wpsi_weapon = wpsi_weapon9;
    wpsi_kind = 0;
    wpsi_setup(targets, attacker);
}

void wpsi_start10(int targets, int attacker)
{
    wpsi_weapon = wpsi_weapon10;
    wpsi_kind = 1;
    wpsi_setup(targets, attacker);
}

void wpsi_start11(int targets, int attacker)
{
    wpsi_weapon = wpsi_weapon11;
    wpsi_kind = 0;
    wpsi_setup(targets, attacker);
}

void wpsi_start12(int targets, int attacker)
{
    wpsi_weapon = wpsi_weapon12;
    wpsi_kind = 2;
    wpsi_setup(targets, attacker);
}

void wpsi_start13(int targets, int attacker)
{
    wpsi_weapon = wpsi_weapon13;
    wpsi_kind = 0;
    wpsi_setup(targets, attacker);
}

/* The angle from a to b, and the axis to turn about (normalised) into axis. */
int wpsi_angle_axis(VECTOR *a, VECTOR *b, VECTOR *axis)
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
void wpsi_axis_matrix(int angle, MATRIX *m, VECTOR *axis);

#ifdef NON_MATCHING
/* Two temporaries swap, as in every effect file that has it. */
void wpsi_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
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
INCLUDE_ASM("asm/magic/wpsi/nonmatchings/wpsi", wpsi_axis_matrix);
#endif

/* Moves p onto the plane through o with the unit normal n. */
void wpsi_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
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
short wpsi_plane_height(SVECTOR *a, SVECTOR *b, VECTOR *n)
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

/* A quad from the last edge to this one, step n of count: faded toward the far colour the newer it is. */
void wpsi_draw_step(WpsiJob *job, int n, int count)
{
    POLY_G4 *p;
    unsigned int c0, c1;
    int z;

    DpqColor(&job->col, 0x1000 / count * n, &job->dq);
    p = wpsi_packet;
    c0 = *(unsigned int *)&job->dq;
    c1 = *(unsigned int *)&job->dq0;
    z = (job->otz0 + job->otz) >> 3;
    if (z > 0) {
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
    }
    wpsi_packet = p;
}

/* Projects an edge. */
void wpsi_project_edge(WpsiJob *job, SVECTOR *a, SVECTOR *b)
{
    job->otz = RotTransPers(a, &job->sxy[0], &job->p, &job->flag);
    RotTransPers(b, &job->sxy[1], &job->p, &job->flag);
}

/* A semi-transparent line from a to b in one colour. */
void wpsi_line(SVECTOR *a, SVECTOR *b, unsigned int rgb)
{
    LINE_G2 *l;
    long p, flag;
    int z;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    l = (LINE_G2 *)wpsi_packet;
    z = RotTransPers(a, (long *)&l->x0, &p, &flag);
    RotTransPers(b, (long *)&l->x1, &p, &flag);
    setlen(l, 4);
    *(unsigned int *)&l->r0 = rgb;
    *(unsigned int *)&l->r1 = rgb;
    l->code = 0x52;
    addPrim(D_801517C0->ot + (z >> 2), l);
    l++;
    wpsi_packet = l;
}

/* Empties the ribbons' paths. */
void wpsi_clear_paths(void)
{
    int i, j;

    for (i = 0; i < 2; i++) {
        wpsi_ribbon_paths[i].head = wpsi_ribbon_paths[i].tail = wpsi_ribbon_paths[i].count = 0;
        for (j = 23; j >= 0; j--)
            wpsi_ribbon_paths[i].point[j] = 0;
    }
}

/* Adds a point to a ribbon's path, dropping the oldest when it's full. */
void wpsi_path_add(WpsiRing *r, SVECTOR *p);

#ifdef NON_MATCHING
/* Scheduling only, as SLDFANG.BIN's twin: the game loads the count after the tail. */
void wpsi_path_add(WpsiRing *r, SVECTOR *p)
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
INCLUDE_ASM("asm/magic/wpsi/nonmatchings/wpsi", wpsi_path_add);
#endif

/* A ribbon: adds the weapon's way since the last frame to its path (three points between), then draws it along the
 * path, winding round it; from frame 13 its tail shortens, and it ends when the path is gone or at frame 30. */
void wpsi_ribbon_task(void);

#ifdef NON_MATCHING
/* Scheduling and registers (475 instructions to 477): the game stores the colours before loading the frame, and keeps
 * k and &job->a in each other's registers (as SLDFANG.BIN's twin). */
void wpsi_ribbon_task(void)
{
    WpsiJob *job = JOB;
    WpsiWeapon *t = (WpsiWeapon *)&D_80162978[D_8015169C];
    WpsiRing *ring = &wpsi_ribbon_paths[t->trail];
    WpsiStyle *style = &wpsi_ribbon_styles[t->trail];
    SVECTOR *pts = wpsi_ribbon_points[t->trail];
    SVECTOR *p;
    int i, j, k, dist, count, angle;

    if (!D_80062D98) {
        job->tip = wpsi_tip;
        job->last = wpsi_last;
        job->mid.vx = (job->tip.vx + job->last.vx) >> 1;
        job->mid.vy = (job->tip.vy + job->last.vy) >> 1;
        job->mid.vz = (job->tip.vz + job->last.vz) >> 1;
        pts[ring->head].vx = (job->mid.vx + job->last.vx) >> 1;
        pts[ring->head].vy = (job->mid.vy + job->last.vy) >> 1;
        pts[ring->head].vz = (job->mid.vz + job->last.vz) >> 1;
        wpsi_path_add(ring, &pts[ring->head]);
        pts[ring->head] = job->mid;
        wpsi_path_add(ring, &pts[ring->head]);
        pts[ring->head].vx = (job->mid.vx + job->tip.vx) >> 1;
        pts[ring->head].vy = (job->mid.vy + job->tip.vy) >> 1;
        pts[ring->head].vz = (job->mid.vz + job->tip.vz) >> 1;
        wpsi_path_add(ring, &pts[ring->head]);
        pts[ring->head] = job->tip;
        wpsi_path_add(ring, &pts[ring->head]);
    }
    wpsi_axis_matrix(wpsi_angle_axis(&wpsi_ahead, &wpsi_dir, &job->axis), &job->m, &job->axis);
    ApplyMatrixLV(&job->m, &wpsi_ahead, &job->v);
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    SetFarColor(style->far.r, style->far.g, style->far.b);
    *(int *)&job->col = *(int *)&job->dq = *(int *)&style->col;
    angle = t->frame * style->turn + style->angle;
    job->h = style->h;
    job->w = style->w;
    k = ring->head - 1;
    count = ring->count - 1;
    dist = style->dist;
    if (k < 0)
        k = 23;
    job->a = *ring->point[k];
    job->a.vx += -dist * job->v.vx >> 12;
    job->a.vy += -dist * job->v.vy >> 12;
    job->a.vz += -dist * job->v.vz >> 12;
    wpsi_project_edge(job, &job->a, &job->a);
    for (i = 1; i <= count; i++) {
        if (k < 0)
            k = 23;
        j = k - 1;
        if (j < 0)
            j = 23;
        angle += style->step;
        job->a.vx = 0;
        job->a.vz = dist;
        job->a.vy = job->h;
        job->rot.vz = angle - job->w;
        RotMatrixYXZ(&job->rot, &job->turn);
        ApplyMatrixSV(&job->turn, &job->a, &job->b);
        ApplyMatrixSV(&job->m, &job->b, &job->b);
        job->rot.vz = angle + job->w;
        RotMatrixYXZ(&job->rot, &job->turn);
        ApplyMatrixSV(&job->turn, &job->a, &job->a);
        ApplyMatrixSV(&job->m, &job->a, &job->a);
        job->h += style->h_step;
        job->w += style->w_step;
        p = ring->point[j];
        job->a.vx += p->vx;
        job->a.vy += p->vy;
        job->a.vz += p->vz;
        k--;
        job->b.vx += p->vx;
        job->b.vy += p->vy;
        job->b.vz += p->vz;
        job->sxy0[1] = job->sxy[1];
        job->otz0 = job->otz;
        *(int *)&job->dq0 = *(int *)&job->dq;
        job->sxy0[0] = job->sxy[0];
        SetRotMatrix(&D_800FA63C.m);
        SetTransMatrix(&D_800FA63C.m);
        wpsi_project_edge(job, &job->a, &job->b);
        wpsi_draw_step(job, count - i, count);
    }
    if (t->frame >= 30)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame >= 13)
        ring->count -= 2;
    if (ring->count < 2)
        t->state = -1;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/wpsi/nonmatchings/wpsi", wpsi_ribbon_task);
#endif

/* Kind 0: the weapon turned along its flight, bobbing, flying the first 10 frames and then stuck; fades from frame
 * 22, gone at 30. */
void wpsi_bob_task(void)
{
    WpsiWeapon *t = (WpsiWeapon *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m, turn;
    VECTOR dir, axis;
    int bob, n;

    n = wpsi_angle_axis(&wpsi_attacker_ahead, &wpsi_dir, &axis) / 190 + 1;
    bob = (-(rsin(t->pos.pad) * 300) >> 12) * n;
    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy + bob;
    m.t[2] = t->pos.vz;
    dir.vx = m.t[0] - wpsi_last.vx;
    dir.vy = m.t[1] - wpsi_last.vy;
    dir.vz = m.t[2] - wpsi_last.vz;
    VectorNormal(&dir, &dir);
    wpsi_axis_matrix(wpsi_angle_axis(&wpsi_ahead, &dir, &axis), &turn, &axis);
    MulMatrix2(&turn, &m);
    if (!D_80062D98 && t->frame < 10) {
        wpsi_last.vx = m.t[0];
        wpsi_last.vy = m.t[1];
        wpsi_last.vz = m.t[2];
    }
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    dir.vx = 0;
    dir.vy = 0;
    dir.vz = 420;
    ApplyMatrixLV(&m, &dir, &dir);
    m.t[0] += dir.vx;
    m.t[1] += dir.vy;
    m.t[2] += dir.vz;
    SetTransMatrix(&m);
    DRAW->flags = 0x80;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    DRAW->model = wpsi_weapon;
    if (t->frame >= 22) {
        DRAW->flags = 0x88;
        DRAW->shade = (t->frame - 22) * 0x1000 / 8;
    }
    SetFarColor(0, 0, 0);
    wpsi_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, wpsi_packet);
    if (t->frame >= 30)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame < 10) {
        t->pos.vx += t->vx;
        t->pos.vy += t->vy;
        t->pos.vz += t->vz;
        t->pos.pad += t->bob_step;
    }
    t->frame++;
}

/* Kind 1: the weapon turned along the throw, flying the first 5 frames and then stuck; fades from frame 22, gone at
 * 30. */
void wpsi_point_task(void)
{
    WpsiWeapon *t = (WpsiWeapon *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m, turn;
    VECTOR v, axis;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    wpsi_axis_matrix(wpsi_angle_axis(&wpsi_ahead, &wpsi_dir, &axis), &turn, &axis);
    MulMatrix2(&turn, &m);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    v.vx = 0;
    v.vy = 0;
    v.vz = 420;
    ApplyMatrixLV(&m, &v, &v);
    m.t[0] += v.vx;
    m.t[1] += v.vy;
    m.t[2] += v.vz;
    SetTransMatrix(&m);
    DRAW->flags = 0x80;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    DRAW->model = wpsi_weapon;
    if (t->frame >= 22) {
        DRAW->flags = 0x88;
        DRAW->shade = (t->frame - 22) * 0x1000 / 8;
    }
    SetFarColor(0, 0, 0);
    wpsi_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, wpsi_packet);
    if (t->frame >= 30)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame < 5) {
        t->pos.vx += t->vx;
        t->pos.vy += t->vy;
        t->pos.vz += t->vz;
    }
    t->frame++;
}

/* Kind 2: the weapon turned along the throw, flying on; it leads the ribbons. Fades from frame 12, gone at 30. */
void wpsi_lead_task(void)
{
    WpsiWeapon *t = (WpsiWeapon *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m, turn;
    VECTOR v, axis;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    wpsi_axis_matrix(wpsi_angle_axis(&wpsi_ahead, &wpsi_dir, &axis), &turn, &axis);
    MulMatrix2(&turn, &m);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    v.vx = 0;
    v.vy = 0;
    v.vz = 420;
    ApplyMatrixLV(&m, &v, &v);
    m.t[0] += v.vx;
    m.t[1] += v.vy;
    m.t[2] += v.vz;
    SetTransMatrix(&m);
    DRAW->flags = 0x80;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    DRAW->model = wpsi_weapon;
    if (t->frame >= 12) {
        DRAW->flags = 0x88;
        DRAW->shade = (t->frame - 12) * 227;
    }
    SetFarColor(0, 0, 0);
    wpsi_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, wpsi_packet);
    if (t->frame >= 30)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->vx;
    t->pos.vy += t->vy;
    t->pos.vz += t->vz;
    wpsi_last = wpsi_tip;
    wpsi_tip = t->pos;
    t->frame++;
}

/* Kind 0's throw: the weapon covers the distance in 10 frames; the target is hit at frame 11. */
void wpsi_throw_bob(void)
{
    WpsiWeapon *t = (WpsiWeapon *)&D_80162978[D_8015169C];
    WpsiWeapon *w;
    VECTOR unused;
    int speed;

    if (D_80062D98)
        return;
    if (!t->frame) {
        wpsi_dir.vx = wpsi_target_pos.vx - wpsi_attacker_pos.vx;
        wpsi_dir.vy = wpsi_target_pos.vy - wpsi_attacker_pos.vy;
        wpsi_dir.vz = wpsi_target_pos.vz - wpsi_attacker_pos.vz;
        speed = SquareRoot0(VectorNormal(&wpsi_dir, &wpsi_dir)) / 10;
        w = (WpsiWeapon *)&D_80162978[battle_task_start(wpsi_bob_task)];
        w->pos = wpsi_attacker_pos;
        w->vx = speed * wpsi_dir.vx >> 12;
        w->vy = speed * wpsi_dir.vy >> 12;
        w->vz = speed * wpsi_dir.vz >> 12;
        w->pos.pad = w->bob_step = 0xCC;
        wpsi_last.vx = w->pos.vx - w->vx;
        wpsi_last.vy = w->pos.vy - w->vy;
        wpsi_last.vz = w->pos.vz - w->vz;
    }
    if (t->frame == 11) {
        battle_queue_target_hit(wpsi_target);
        battle_sound(0x20, battle_pan_of(&wpsi_target_pos), 0x156);
    }
    if (t->frame >= 30)
        t->state = -1;
    t->frame++;
}

/* Kind 1's throw: the weapon covers the distance in 5 frames; the target is hit at frame 5. */
void wpsi_throw_point(void)
{
    WpsiWeapon *t = (WpsiWeapon *)&D_80162978[D_8015169C];
    WpsiWeapon *w;
    VECTOR unused;
    int speed;

    if (D_80062D98)
        return;
    if (!t->frame) {
        wpsi_dir.vx = wpsi_target_pos.vx - wpsi_attacker_pos.vx;
        wpsi_dir.vy = wpsi_target_pos.vy - wpsi_attacker_pos.vy;
        wpsi_dir.vz = wpsi_target_pos.vz - wpsi_attacker_pos.vz;
        speed = SquareRoot0(VectorNormal(&wpsi_dir, &wpsi_dir)) / 5;
        w = (WpsiWeapon *)&D_80162978[battle_task_start(wpsi_point_task)];
        w->pos = wpsi_attacker_pos;
        w->vx = speed * wpsi_dir.vx >> 12;
        w->vy = speed * wpsi_dir.vy >> 12;
        w->vz = speed * wpsi_dir.vz >> 12;
    }
    if (t->frame == 5) {
        battle_queue_target_hit(wpsi_target);
        battle_sound(0x20, battle_pan_of(&wpsi_target_pos), 0x156);
    }
    if (t->frame >= 30)
        t->state = -1;
    t->frame++;
}

/* Kind 2's throw: the weapon covers the distance in 7/3 frames a step, with its two ribbons half a turn apart; the
 * target is hit at frame 6. */
void wpsi_throw_ribbons(void);

#ifdef NON_MATCHING
/* Registers (240 instructions to 245): the game keeps the 1 of the second ribbon in a saved register (with the speed
 * before it) and so has none left for the tasks' base, which it reloads after each start. */
void wpsi_throw_ribbons(void)
{
    WpsiWeapon *t = (WpsiWeapon *)&D_80162978[D_8015169C];
    WpsiWeapon *w;
    VECTOR unused;
    int speed;

    if (D_80062D98)
        return;
    if (!t->frame) {
        wpsi_dir.vx = wpsi_target_pos.vx - wpsi_attacker_pos.vx;
        wpsi_dir.vy = wpsi_target_pos.vy - wpsi_attacker_pos.vy;
        wpsi_dir.vz = wpsi_target_pos.vz - wpsi_attacker_pos.vz;
        speed = SquareRoot0(VectorNormal(&wpsi_dir, &wpsi_dir)) * 3 / 7;
        w = (WpsiWeapon *)&D_80162978[battle_task_start(wpsi_lead_task)];
        w->pos = wpsi_attacker_pos;
        w->vx = speed * wpsi_dir.vx >> 12;
        w->vy = speed * wpsi_dir.vy >> 12;
        w->vz = speed * wpsi_dir.vz >> 12;
        wpsi_tip = w->pos;
        wpsi_last.vx = w->pos.vx - w->vx;
        wpsi_last.vy = w->pos.vy - w->vy;
        wpsi_last.vz = w->pos.vz - w->vz;
        w = (WpsiWeapon *)&D_80162978[battle_task_start(wpsi_ribbon_task)];
        w->trail = 0;
        wpsi_ribbon_styles[0].far.r = 0x80;
        wpsi_ribbon_styles[0].far.g = 0x80;
        wpsi_ribbon_styles[0].far.b = 0x80;
        wpsi_ribbon_styles[0].col.r = 4;
        wpsi_ribbon_styles[0].col.g = 4;
        wpsi_ribbon_styles[0].col.b = 4;
        wpsi_ribbon_styles[0].angle = 0;
        wpsi_ribbon_styles[0].turn = -300;
        wpsi_ribbon_styles[0].step = 0x60;
        wpsi_ribbon_styles[0].h = 0;
        wpsi_ribbon_styles[0].h_step = -32;
        wpsi_ribbon_styles[0].w = 8;
        wpsi_ribbon_styles[0].w_step = 8;
        wpsi_ribbon_styles[0].dist = -400;
        w = (WpsiWeapon *)&D_80162978[battle_task_start(wpsi_ribbon_task)];
        w->trail = 1;
        wpsi_ribbon_styles[1].far.r = 0x80;
        wpsi_ribbon_styles[1].far.g = 0x80;
        wpsi_ribbon_styles[1].far.b = 0x80;
        wpsi_ribbon_styles[1].col.r = 4;
        wpsi_ribbon_styles[1].col.g = 4;
        wpsi_ribbon_styles[1].col.b = 4;
        wpsi_ribbon_styles[1].angle = 0x800;
        wpsi_ribbon_styles[1].turn = -300;
        wpsi_ribbon_styles[1].step = 0x60;
        wpsi_ribbon_styles[1].h = 0;
        wpsi_ribbon_styles[1].h_step = -32;
        wpsi_ribbon_styles[1].w = 8;
        wpsi_ribbon_styles[1].w_step = 8;
        wpsi_ribbon_styles[1].dist = -400;
    }
    if (t->frame == 6) {
        battle_queue_target_hit(wpsi_target);
        battle_sound(0x20, battle_pan_of(&wpsi_target_pos), 0x156);
    }
    if (t->frame >= 30)
        t->state = -1;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/wpsi/nonmatchings/wpsi", wpsi_throw_ribbons);
#endif

/* Runs once: finds the target, the attacker and its facing, starts the throw of the weapon's kind and empties the
 * ribbons' paths. */
void wpsi_begin_task(void)
{
    WpsiWeapon *t = (WpsiWeapon *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;

    t->state = -1;
    battle_bone_position(wpsi_target, D_801518E4[wpsi_target].bone[0], &wpsi_target_pos);
    battle_bone_position(wpsi_attacker, D_801518E4[wpsi_attacker].bone[0], &wpsi_attacker_pos);
    rot.vy = wpsi_attacker_pos.pad = D_801518E4[wpsi_attacker].node.rot.vy;
    rot.vx = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    ApplyMatrixLV(&m, &wpsi_ahead, &wpsi_attacker_ahead);
    switch (wpsi_kind) {
    case 0:
        t = (WpsiWeapon *)&D_80162978[battle_task_start(wpsi_throw_bob)];
        break;
    case 1:
        t = (WpsiWeapon *)&D_80162978[battle_task_start(wpsi_throw_point)];
        break;
    case 2:
        t = (WpsiWeapon *)&D_80162978[battle_task_start(wpsi_throw_ribbons)];
        break;
    }
    t->trail = 0;
    wpsi_clear_paths();
}

void wpsi_setup(int targets, int attacker)
{
    int i, n;

    wpsi_flip = (int *)&D_80162978[battle_task_start(wpsi_flip_task)];
    wpsi_targets = targets;
    for (i = 0, n = 0; i < 10; i++) {
        if ((targets >> i) & 1 && ++n == 1)
            wpsi_target = i;
    }
    wpsi_attacker = attacker;
    battle_task_start(wpsi_begin_task);
}
