/* MAGIC/DETHPER.BIN: 0x801B0000-0x801B1DE4, then its texture, models, axes and frame table, the two packet buffers and
 * the shards' records. On each target, 6 frames apart: a scythe swings round the hit bone, always turned to face the
 * camera, with a glow behind it and four slashes cut across it; at frame 33 the scythe breaks into shards (made when
 * the target's task starts) that fly apart and fade, the screen flashing in and out at 31-32; the target is hit at
 * 44. Sound 0x86. Needs MASPSXFLAGS=--expand-div (its divides carry break checks). */

#include "magic.h"

/* Runs calls on a stack at the top of the scratchpad, as the game does for its heavier per-frame work. */
#ifdef NATIVE
#define SetSpadStack(addr)
#define ResetSpadStack()
#else
#define SetSpadStack(addr)                                                                                             \
    __asm__ volatile("move $8, %0\nsw $29, 0($8)\naddiu $8, $8, -4\nmove $29, $8" : : "r"(addr) : "$8", "memory")
#define ResetSpadStack() __asm__ volatile("addiu $sp, $sp, 4\nlw $sp, 0($sp)" : : : "memory")
#endif

/* libgte's inline macros as this file has them: single GTE moves and commands from pointers' registers; the NATIVE
 * forms run them on the PC's GTE. */
#ifdef NATIVE
#define gte_ldv0_r(v) (gte_write(0, ((unsigned int *)(v))[0]), gte_write(1, ((unsigned int *)(v))[1]))
#define gte_ldv3(a, b, c)                                                                                              \
    (gte_ldv0_r(a), gte_write(2, ((unsigned int *)(b))[0]), gte_write(3, ((unsigned int *)(b))[1]),                      \
     gte_write(4, ((unsigned int *)(c))[0]), gte_write(5, ((unsigned int *)(c))[1]))
#define gte_rtpt() gte_cmd(0x280030)
#define gte_rtps() gte_cmd(0x180001)
#define gte_nclip() gte_cmd(0x1400006)
#define gte_avsz3() gte_cmd(0x158002D)
#define gte_avsz4() gte_cmd(0x168002E)
#define gte_stopz(p) (*(int *)(p) = gte_read(24))
#define gte_stotz(p) (*(int *)(p) = gte_read(7))
#define gte_stsxy(p) (*(int *)(p) = gte_read(14))
#define gte_stsxy3(a, b, c) (*(int *)(a) = gte_read(12), *(int *)(b) = gte_read(13), *(int *)(c) = gte_read(14))
#else
#define gte_ldv0_r(v) __asm__ volatile("lwc2 $0, 0(%0)\nlwc2 $1, 4(%0)" : : "r"(v))
#define gte_ldv3(a, b, c)                                                                                              \
    __asm__ volatile("lwc2 $0, 0(%0)\nlwc2 $1, 4(%0)\nlwc2 $2, 0(%1)\nlwc2 $3, 4(%1)\nlwc2 $4, 0(%2)\nlwc2 $5, 4(%2)" \
                     :                                                                                                 \
                     : "r"(a), "r"(b), "r"(c))
#define gte_rtpt() __asm__ volatile("nop\nnop\n.word 0x4A280030")
#define gte_rtps() __asm__ volatile("nop\nnop\n.word 0x4A180001")
#define gte_nclip() __asm__ volatile("nop\nnop\n.word 0x4B400006")
#define gte_avsz3() __asm__ volatile("nop\nnop\n.word 0x4B58002D")
#define gte_avsz4() __asm__ volatile("nop\nnop\n.word 0x4B68002E")
#define gte_stopz(p) __asm__ volatile("swc2 $24, 0(%0)" : : "r"(p) : "memory")
#define gte_stotz(p) __asm__ volatile("swc2 $7, 0(%0)" : : "r"(p) : "memory")
#define gte_stsxy(p) __asm__ volatile("swc2 $14, 0(%0)" : : "r"(p) : "memory")
#define gte_stsxy3(a, b, c)                                                                                            \
    __asm__ volatile("swc2 $12, 0(%0)\nswc2 $13, 0(%1)\nswc2 $14, 0(%2)" : : "r"(a), "r"(b), "r"(c) : "memory")
#endif

/* A model's textured polygons as the drawers read them: corners (byte offsets into the vertices), then the texture's
 * corners (the first with the CLUT, the second gets the page). */
typedef struct {
    unsigned short v[3], pad;
    unsigned int uv0;
    unsigned short uv1, uv2;
} DethperTexTri;
typedef struct {
    unsigned short v[4];
    unsigned int uv0;
    unsigned short uv1, uv2, uv3, pad;
} DethperTexQuad;

/* A shard: one polygon of the scythe, how far it has flown and its velocity. */
typedef struct {
    short pad[4];
    SVECTOR pos;
    SVECTOR vel;
} DethperShard;

/* The scratchpad's work while the scythe is broken into shards or drawn as them. */
typedef struct {
    int *model;
    unsigned int *ot;
    int depth; /* the ordering table's, in bits */
    void *packet;
    int tpage; /* the polygon lists' header, its high half */
    int clip;  /* nclip's result */
    int pad18;
    int otz;
    int pad20;
    int shard; /* the next */
    int pad28;
    int set; /* the target's set of shards */
    int pad30[20];
    VECTOR a, b, n;
    int padB0[2];
    SVECTOR v[4];
} DethperJob;
#define JOB ((DethperJob *)0x1F800000)
#define DRAW ((BattleDraw *)0x1F800000)

/* Every task of the file sees its slot this way. */
typedef struct {
    short state, frame;
    SVECTOR pos; /* the target's hit bone */
    short angle, spin; /* the scythe's or a slash's turn and its step */
    short dist;        /* how far out from pos it is drawn */
    short rise, scale, rise_step;
    short life;   /* a slash's frames */
    short target; /* the scythe's target; the slashes cut so far */
    short set;    /* the scythe's set of shards */
} DethperTask;

int OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
int SquareRoot12(int a);
int ratan2(int y, int x);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int rsin(int a);
int rcos(int a);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
VECTOR *ApplyMatrix(MATRIX *m, SVECTOR *v0, VECTOR *v1);
void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
int battle_pan_of(SVECTOR *v);
void battle_fade_in(int n);
void battle_fade_out(int n);

extern volatile int D_800F8368; /* which frame's buffers */
extern BattleVec D_80158D00; /* the camera's eye */

extern unsigned char dethper_tim[]; /* the texture (a TIM) */
extern int dethper_slash_model[]; /* a slash */
extern int dethper_scythe_model[]; /* the scythe */
extern int dethper_glow_model[]; /* the glow */
extern VECTOR dethper_scythe_facing, dethper_glow_facing, dethper_slash_facing; /* the way the scythe, the glow and a slash face */
extern short dethper_slash_frames[4]; /* the frames the slashes are cut on */
extern unsigned char dethper_packets0[0xC000], dethper_packets1[0xC000]; /* the packets of the two frames */
extern void *dethper_packet; /* the next free packet */
extern int *dethper_flip; /* the flip task's record: ended by a word store */
extern int dethper_next_set; /* the next set of shards */
extern DethperShard dethper_shards[][24];

void dethper_begin(int targets, int arg);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void dethper_flip_task(void)
{
    dethper_packet = !D_800F8368 ? dethper_packets0 : dethper_packets1;
    if (D_80162080 < 2)
        *dethper_flip = -1;
}

void dethper_start(int targets, int arg)
{
    dethper_begin(targets, arg);
}

/* The angle from a to b, and the axis to turn about (normalised) into axis. */
int dethper_turn_between(VECTOR *a, VECTOR *b, VECTOR *axis)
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
void dethper_axis_matrix(int angle, MATRIX *m, VECTOR *axis);

#ifdef NON_MATCHING
/* Two temporaries swap: the game keeps x in t4 and 0x1000 in t5 (as club1.c's twin). */
void dethper_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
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
INCLUDE_ASM("asm/magic/dethper/nonmatchings/dethper", dethper_axis_matrix);
#endif

/* Moves p onto the plane through o with the unit normal n; nothing here calls it. */
void dethper_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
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

/* How far up from a the plane through b with the normal n is; nothing here calls it. */
short dethper_plane_drop(SVECTOR *a, SVECTOR *b, VECTOR *n)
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

/* Makes a shard of each triangle, still, its velocity along its face's normal; gives back the list's end. */
unsigned short *dethper_make_tris(DethperJob *job, unsigned char *verts, unsigned short *list)
{
    int i;
    int k = job->shard;
    int n = *list;
    int set = job->set;
    DethperTexTri *p = (DethperTexTri *)(list + 2);
    SVECTOR *a, *b, *c;

    for (i = 0; i < n; i++) {
        b = (SVECTOR *)(verts + p->v[1]);
        c = (SVECTOR *)(verts + p->v[2]);
        a = (SVECTOR *)(verts + p->v[0]);
        job->a.vx = b->vx - c->vx;
        job->a.vy = b->vy - c->vy;
        job->a.vz = b->vz - c->vz;
        job->b.vx = a->vx - b->vx;
        job->b.vy = a->vy - b->vy;
        job->b.vz = a->vz - b->vz;
        dethper_shards[set][k].pos.vx = dethper_shards[set][k].pos.vy = dethper_shards[set][k].pos.vz = 0;
        OuterProduct12(&job->a, &job->b, &job->n);
        VectorNormal(&job->n, &job->n);
        dethper_shards[set][k].vel.vx = (unsigned)(job->n.vx * 3) >> 5;
        dethper_shards[set][k].vel.vy = (unsigned)(job->n.vy * 3) >> 5;
        dethper_shards[set][k].vel.vz = (unsigned)(job->n.vz * 3) >> 5;
        k++;
        p++;
    }
    job->shard = k;
    return (unsigned short *)p;
}

/* The same for each quad (its first three corners give the normal). */
unsigned short *dethper_make_quads(DethperJob *job, unsigned char *verts, unsigned short *list)
{
    int i;
    int k = job->shard;
    int n = *list;
    int set = job->set;
    DethperTexQuad *p = (DethperTexQuad *)(list + 2);
    SVECTOR *a, *b, *c;

    for (i = 0; i < n; i++) {
        b = (SVECTOR *)(verts + p->v[1]);
        c = (SVECTOR *)(verts + p->v[2]);
        a = (SVECTOR *)(verts + p->v[0]);
        job->a.vx = b->vx - c->vx;
        job->a.vy = b->vy - c->vy;
        job->a.vz = b->vz - c->vz;
        job->b.vx = a->vx - b->vx;
        job->b.vy = a->vy - b->vy;
        job->b.vz = a->vz - b->vz;
        dethper_shards[set][k].pos.vx = dethper_shards[set][k].pos.vy = dethper_shards[set][k].pos.vz = 0;
        OuterProduct12(&job->a, &job->b, &job->n);
        VectorNormal(&job->n, &job->n);
        dethper_shards[set][k].vel.vx = (unsigned)(job->n.vx * 3) >> 5;
        dethper_shards[set][k].vel.vy = (unsigned)(job->n.vy * 3) >> 5;
        dethper_shards[set][k].vel.vz = (unsigned)(job->n.vz * 3) >> 5;
        k++;
        p++;
    }
    job->shard = k;
    return (unsigned short *)p;
}

/* Makes the model's shards, on the scratchpad's stack. */
void dethper_make_shards(DethperJob *job)
{
    int *model = job->model;
    unsigned char *verts = (unsigned char *)(model + 1);
    unsigned short *list = (unsigned short *)(verts + *model);

    job->shard = 0;
    SetSpadStack(0x1F8003FC);
    list = dethper_make_tris(job, verts, list);
    dethper_make_quads(job, verts, list);
    ResetSpadStack();
}

/* Draws the triangles as shards, each moved by how far it has flown (which grows by its velocity), greyed out from
 * frame 4; gives back the list's end. */
unsigned short *dethper_draw_tris(DethperJob *job, unsigned char *verts, unsigned short *list, int frame)
{
    int k = job->shard;
    int shift = 14 - job->depth;
    int n = *list;
    int set = job->set;
    int rgbc, i, x, y, z;
    DethperTexTri *p;
    POLY_FT3 *packet;

    if (frame >= 4) {
        rgbc = (frame - 4) * 0xA0A0A;
        if (rgbc > 0x808080)
            rgbc = 0x808080;
        rgbc = (0x808080 - rgbc) | 0x26000000;
    } else
        rgbc = 0x26808080;
    p = (DethperTexTri *)(list + 2);
    packet = job->packet;
    for (i = 0; i < n; i++, k++, p++) {
        job->v[0] = *(SVECTOR *)(verts + p->v[0]);
        job->v[1] = *(SVECTOR *)(verts + p->v[1]);
        job->v[2] = *(SVECTOR *)(verts + p->v[2]);
        x = dethper_shards[set][k].pos.vx;
        y = dethper_shards[set][k].pos.vy;
        z = dethper_shards[set][k].pos.vz;
        if (!D_80062D98) {
            dethper_shards[set][k].pos.vx += dethper_shards[set][k].vel.vx;
            dethper_shards[set][k].pos.vy += dethper_shards[set][k].vel.vy;
            dethper_shards[set][k].pos.vz += dethper_shards[set][k].vel.vz;
        }
        job->v[0].vx += x;
        job->v[0].vy += y;
        job->v[0].vz += z;
        job->v[1].vx += x;
        job->v[1].vy += y;
        job->v[1].vz += z;
        job->v[2].vx += x;
        job->v[2].vy += y;
        job->v[2].vz += z;
        gte_ldv3(&job->v[0], &job->v[1], &job->v[2]);
        gte_rtpt();
        setlen(packet, 7);
        setcode(packet, 0x24);
        *(int *)&packet->r0 = rgbc;
        *(int *)&packet->u1 = p->uv1 | job->tpage;
        *(int *)&packet->u0 = p->uv0;
        gte_nclip();
        *(unsigned short *)&packet->u2 = p->uv2;
        gte_stopz(&job->clip);
        gte_stsxy3(&packet->x0, &packet->x1, &packet->x2);
        gte_avsz3();
        gte_stotz(&job->otz);
        addPrim(job->ot + (job->otz >> shift), packet);
        packet++;
    }
    job->shard = k;
    job->packet = packet;
    return (unsigned short *)p;
}

/* The same for the quads. */
unsigned short *dethper_draw_quads(DethperJob *job, unsigned char *verts, unsigned short *list, int frame)
{
    int k = job->shard;
    int shift = 14 - job->depth;
    int n = *list;
    int set = job->set;
    int rgbc, i, x, y, z;
    DethperTexQuad *p;
    POLY_FT4 *packet;

    if (frame >= 4) {
        rgbc = (frame - 4) * 0xA0A0A;
        if (rgbc > 0x808080)
            rgbc = 0x808080;
        rgbc = (0x808080 - rgbc) | 0x2E000000;
    } else
        rgbc = 0x2E808080;
    p = (DethperTexQuad *)(list + 2);
    packet = job->packet;
    for (i = 0; i < n; i++, k++, p++) {
        job->v[0] = *(SVECTOR *)(verts + p->v[0]);
        job->v[1] = *(SVECTOR *)(verts + p->v[1]);
        job->v[2] = *(SVECTOR *)(verts + p->v[2]);
        job->v[3] = *(SVECTOR *)(verts + p->v[3]);
        x = dethper_shards[set][k].pos.vx;
        y = dethper_shards[set][k].pos.vy;
        z = dethper_shards[set][k].pos.vz;
        if (!D_80062D98) {
            dethper_shards[set][k].pos.vx += dethper_shards[set][k].vel.vx;
            dethper_shards[set][k].pos.vy += dethper_shards[set][k].vel.vy;
            dethper_shards[set][k].pos.vz += dethper_shards[set][k].vel.vz;
        }
        job->v[0].vx += x;
        job->v[0].vy += y;
        job->v[0].vz += z;
        job->v[1].vx += x;
        job->v[1].vy += y;
        job->v[1].vz += z;
        job->v[2].vx += x;
        job->v[2].vy += y;
        job->v[2].vz += z;
        job->v[3].vx += x;
        job->v[3].vy += y;
        job->v[3].vz += z;
        gte_ldv3(&job->v[0], &job->v[1], &job->v[2]);
        gte_rtpt();
        setlen(packet, 9);
        setcode(packet, 0x2C);
        *(int *)&packet->r0 = rgbc;
        *(int *)&packet->u1 = p->uv1 | job->tpage;
        *(int *)&packet->u0 = p->uv0;
        gte_nclip();
        *(unsigned short *)&packet->u2 = p->uv2;
        *(unsigned short *)&packet->u3 = p->uv3;
        gte_stopz(&job->clip);
        gte_stsxy3(&packet->x0, &packet->x1, &packet->x2);
        gte_ldv0_r(&job->v[3]);
        gte_rtps();
        gte_stsxy(&packet->x3);
        gte_avsz4();
        gte_stotz(&job->otz);
        addPrim(job->ot + (job->otz >> shift), packet);
        packet++;
    }
    job->shard = k;
    job->packet = packet;
    return (unsigned short *)p;
}

/* Draws the model as its shards, frame frames into their flight, on the scratchpad's stack; gives back the next
 * free packet. */
void *dethper_draw_shards(DethperJob *job, int frame)
{
    int *model = job->model;
    unsigned char *verts = (unsigned char *)(model + 1);
    unsigned short *list = (unsigned short *)(verts + *model);

    job->tpage = *(int *)list & 0xFFFF0000;
    job->shard = 0;
    SetSpadStack(0x1F8003FC);
    list = dethper_draw_tris(job, verts, list, frame);
    dethper_draw_quads(job, verts, list, frame);
    ResetSpadStack();
    return job->packet;
}

/* The scythe: swung round the hit bone dist out, turned to face the camera; whole, fading in, for 33 frames, then
 * flying apart as its shards till 53. The screen flashes at 31-32, the target is hit at 44. */
void dethper_scythe_task(void)
{
    DethperTask *t = (DethperTask *)&D_80162978[D_8015169C];
    SVECTOR rot, off;
    MATRIX m, turn;
    VECTOR scale, eye, dir, axis;

    rot.vx = 0;
    rot.vy = t->angle;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    off.vx = 0;
    off.vy = 0;
    off.vz = -t->dist;
    eye.vx = D_80158D00.x - t->pos.vx;
    eye.vy = 0;
    eye.vz = D_80158D00.z - t->pos.vz;
    VectorNormal(&eye, &dir);
    dethper_axis_matrix(dethper_turn_between(&dethper_scythe_facing, &dir, &axis), &turn, &axis);
    MulMatrix0(&turn, &m, &m);
    ApplyMatrix(&turn, &off, (VECTOR *)m.t);
    m.t[0] += t->pos.vx;
    m.t[1] += t->pos.vy;
    m.t[2] += t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    if (t->frame < 33) {
        DRAW->model = dethper_scythe_model;
        DRAW->flags = 8;
        DRAW->uv = 0;
        DRAW->shade = 0x80;
        DRAW->tpage = 0x20;
        DRAW->clut = 0;
        if (t->frame < 8)
            DRAW->shade -= (8 - t->frame) * 16;
        dethper_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, dethper_packet);
    } else {
        JOB->model = dethper_scythe_model;
        JOB->depth = 12;
        JOB->ot = D_801517C0->ot;
        JOB->packet = dethper_packet;
        JOB->set = t->set;
        dethper_packet = dethper_draw_shards(JOB, t->frame - 33);
    }
    if (t->frame >= 53)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame == 44)
        battle_queue_target_hit(t->target);
    if (t->frame == 31)
        battle_fade_in(1);
    if (t->frame == 32)
        battle_fade_out(4);
    t->angle += t->spin;
    t->frame++;
}

/* The glow behind the scythe, dist out from the hit bone toward the camera's side; in over 8 frames, out from 43. */
void dethper_glow_task(void)
{
    DethperTask *t = (DethperTask *)&D_80162978[D_8015169C];
    SVECTOR unused, off;
    MATRIX turn;
    VECTOR unused2, eye, dir, axis; /* the game's frame has room for the scythe's turn and scale */
    BattleDraw *d;

    off.vx = 0;
    off.vy = 0;
    off.vz = -t->dist;
    eye.vx = D_80158D00.x - t->pos.vx;
    eye.vy = 0;
    eye.vz = D_80158D00.z - t->pos.vz;
    VectorNormal(&eye, &dir);
    dethper_axis_matrix(dethper_turn_between(&dethper_glow_facing, &dir, &axis), &turn, &axis);
    ApplyMatrixSV(&turn, &off, &off);
    off.vx += t->pos.vx;
    off.vy += t->pos.vy;
    off.vz += t->pos.vz;
    battle_place_scaled(&off, t->scale, 0);
    d = DRAW;
    d->model = dethper_glow_model;
    DRAW->flags = 0x88;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    if (t->frame < 8)
        DRAW->shade = (8 - t->frame) * 512;
    else if (t->frame >= 43)
        DRAW->shade = (t->frame - 43) * 512;
    if ((short)d->shade > 0x1000)
        d->shade = 0x1000;
    SetFarColor(0, 0, 0);
    dethper_packet = battle_draw_part(d, D_801517C0->ot, 12, dethper_packet);
    if (t->frame >= 51)
        t->state = -1;
    if (D_80062D98)
        return;
    t->frame++;
}

/* A slash across the scythe: turned by angle, rise up and dist out from the hit bone, facing the camera; it fades in
 * over 8 frames and out over its last 8, and turns and climbs over its last 17. */
void dethper_slash_task(void)
{
    DethperTask *t = (DethperTask *)&D_80162978[D_8015169C];
    SVECTOR rot, off;
    MATRIX m, turn;
    VECTOR scale, eye, dir, axis;
    BattleDraw *d;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = t->angle;
    RotMatrix(&rot, &m);
    off.vx = 0;
    off.vy = -t->rise;
    off.vz = -t->dist;
    ApplyMatrixSV(&m, &off, &off);
    eye.vx = D_80158D00.x - t->pos.vx;
    eye.vy = 0;
    eye.vz = D_80158D00.z - t->pos.vz;
    VectorNormal(&eye, &dir);
    dethper_axis_matrix(dethper_turn_between(&dethper_slash_facing, &dir, &axis), &turn, &axis);
    MulMatrix0(&turn, &m, &m);
    ApplyMatrix(&turn, &off, (VECTOR *)m.t);
    m.t[0] += t->pos.vx;
    m.t[1] += t->pos.vy;
    m.t[2] += t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    d = DRAW;
    d->model = dethper_slash_model;
    DRAW->flags = 8;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    if (t->frame < 8)
        DRAW->shade -= (8 - t->frame) * 16;
    else if (t->frame >= t->life - 8)
        DRAW->shade -= (t->frame - (t->life - 8)) * 16;
    dethper_packet = battle_draw_part(d, D_801517C0->ot, 12, dethper_packet);
    if (t->frame >= t->life)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame >= t->life - 17) {
        t->angle += t->spin;
        t->rise += t->rise_step;
    }
    t->frame++;
}

/* Cuts the four slashes on the frames of dethper_slash_frames, each a quarter turn on from the last. */
void dethper_slashes_task(void)
{
    DethperTask *t, *p;

    if (D_80062D98)
        return;
    t = (DethperTask *)&D_80162978[D_8015169C];
    if (t->frame == dethper_slash_frames[t->target] && t->target < 4) {
        p = (DethperTask *)&D_80162978[battle_task_start(dethper_slash_task)];
        p->pos = t->pos;
        p->angle = t->target << 10;
        p->spin = 0x80;
        p->dist = t->dist;
        p->rise = (t->rise >> 1) + (t->rise >> 2);
        p->scale = t->scale;
        p->rise_step = t->rise >> 3;
        p->life = 50 - dethper_slash_frames[t->target];
        p->target = t->target;
        t->target++;
    }
    if (t->target >= 4)
        t->state = -1;
    t->frame++;
}

/* One target: the scythe, its glow and the slashes at its hit bone, sized by the target, and its shards made. */
void dethper_target(int target, int arg)
{
    DethperTask *t, *p;
    int dist;

    t = (DethperTask *)&D_80162978[battle_task_start(dethper_scythe_task)];
    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
    dist = D_801518E4[target].size + 0xE0;
    if (dist > 0x4F2)
        dist = 0x4F2;
    t->dist = dist;
    t->spin = 0x30;
    t->angle = 0;
    t->scale = 0x400;
    t->target = target;
    t->set = dethper_next_set;
    dethper_next_set++;
    p = (DethperTask *)&D_80162978[battle_task_start(dethper_glow_task)];
    p->pos = t->pos;
    p->dist = t->dist;
    p->scale = 0xBDA;
    p = (DethperTask *)&D_80162978[battle_task_start(dethper_slashes_task)];
    p->pos = t->pos;
    p->dist = t->dist;
    p->rise = 500;
    p->scale = 0x435;
    p->target = 0;
    JOB->model = dethper_scythe_model;
    JOB->set = t->set;
    dethper_make_shards(JOB);
    battle_sound(0x20, battle_pan_of(&t->pos), 0x86);
}

void dethper_begin(int targets, int arg)
{
    dethper_flip = (int *)&D_80162978[battle_task_start(dethper_flip_task)];
    battle_queue_tim(dethper_tim, 0, 0, 0);
    battle_each_target(targets, arg, 6, dethper_target);
    dethper_next_set = 0;
}
