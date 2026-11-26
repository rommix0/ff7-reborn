/* MAGIC/QUEIG.BIN: 0x801B0000-0x801B3430, then its texture, models, key shapes, sine table and tables to 0x801CD54C,
 * the two 48 KB packet buffers and past the file the shards and the morph's steps. On one target, rock spikes burst
 * from the ground round it in 8 waves, then a rock rises out of the ground there, morphing between two key shapes,
 * shedding puffs of dust, and shatters, its shards falling; the hit at frame 26 of the rock. On several, 12 waves of
 * spikes and 7 flashes on the ground round their middle, a ring of dust, then the same rock, the hit at 24. Sounds
 * 0x58 (one target) or 0x58 and 0x59. GCC 2.6.3, ASPSX 2.21, -G0, MASPSXFLAGS=--expand-div. */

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

/* libgte's inline macros as the game has them: straight from the pointers' registers (_r), single moves and
 * commands; the NATIVE forms run them on the PC's GTE. */
#ifdef NATIVE
#define gte_SetRotMatrix_r(r) gte_SetRotMatrix(r)
#define gte_SetTransMatrix_r(r) gte_SetTransMatrix(r)
#define gte_ldclmv_r(m) gte_ldclmv(m)
#define gte_stclmv_r(m) gte_stclmv(m)
#define gte_ldlv0_r(v) gte_ldlv0(v)
#define gte_stlvl_r(v) gte_stlvl(v)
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
#define gte_SetRotMatrix_r(r)                                                                                          \
    __asm__ volatile("lw $12, 0(%0)\nlw $13, 4(%0)\nctc2 $12, $0\nctc2 $13, $1\nlw $12, 8(%0)\nlw $13, 12(%0)\n"       \
                     "lw $14, 16(%0)\nctc2 $12, $2\nctc2 $13, $3\nctc2 $14, $4"                                        \
                     :                                                                                                 \
                     : "r"(r)                                                                                          \
                     : "$12", "$13", "$14")
#define gte_SetTransMatrix_r(r)                                                                                        \
    __asm__ volatile("lw $12, 20(%0)\nlw $13, 24(%0)\nctc2 $12, $5\nlw $14, 28(%0)\nctc2 $13, $6\nctc2 $14, $7"        \
                     :                                                                                                 \
                     : "r"(r)                                                                                          \
                     : "$12", "$13", "$14")
#define gte_ldclmv_r(m)                                                                                                \
    __asm__ volatile("lhu $12, 0(%0)\nlhu $13, 6(%0)\nlhu $14, 12(%0)\nmtc2 $12, $9\nmtc2 $13, $10\nmtc2 $14, $11"     \
                     :                                                                                                 \
                     : "r"(m)                                                                                          \
                     : "$12", "$13", "$14")
#define gte_stclmv_r(m)                                                                                                \
    __asm__ volatile("mfc2 $12, $9\nmfc2 $13, $10\nmfc2 $14, $11\nsh $12, 0(%0)\nsh $13, 6(%0)\nsh $14, 12(%0)"        \
                     :                                                                                                 \
                     : "r"(m)                                                                                          \
                     : "$12", "$13", "$14", "memory")
#define gte_ldlv0_r(v)                                                                                                 \
    __asm__ volatile("lhu $13, 4(%0)\nlhu $12, 0(%0)\nsll $13, $13, 16\nor $12, $12, $13\n"                           \
                     "mtc2 $12, $0\nlwc2 $1, 8(%0)"                                                                    \
                     :                                                                                                 \
                     : "r"(v)                                                                                          \
                     : "$12", "$13")
#define gte_stlvl_r(v) __asm__ volatile("swc2 $9, 0(%0)\nswc2 $10, 4(%0)\nswc2 $11, 8(%0)" : : "r"(v) : "memory")
#define gte_ldv0_r(v) __asm__ volatile("lwc2 $0, 0(%0)\nlwc2 $1, 4(%0)" : : "r"(v))
#define gte_ldv3(a, b, c)                                                                                              \
    __asm__ volatile("lwc2 $0, 0(%0)\nlwc2 $1, 4(%0)\nlwc2 $2, 0(%1)\nlwc2 $3, 4(%1)\nlwc2 $4, 0(%2)\nlwc2 $5, 4(%2)"  \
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
} QueigTri;
typedef struct {
    unsigned short v[4];
    unsigned int uv0;
    unsigned short uv1, uv2, uv3, pad;
} QueigQuad;

/* A shard: a polygon of the rock, moved on its own. pos its middle (pad the frames it waits), rot its turn (pad its
 * frames down), spin the turn's step (vy how far it has dropped, pad its pull). */
typedef struct {
    SVECTOR pos, rot, spin;
} QueigShard;

/* The scratchpad's work while the rock is broken into shards or drawn as them. */
typedef struct {
    int *model;
    union {
        unsigned int *ot;
        unsigned char *verts; /* the key shape the shards are made from */
    } u;
    int depth; /* the ordering table's, in bits */
    void *packet;
    int tpage; /* the polygon lists' header, its high half */
    int x14;   /* the fall's spread when shards are made; nclip's result when drawn */
    int x18;   /* the fall's extra wait */
    int otz;
    int pad20;
    int shard; /* the next */
    int fade;  /* the age at which a falling shard starts to darken */
    MATRIX camera;
    MATRIX m;
    int pad6C[8];
    VECTOR scale;
    int pad9C[4];
    SVECTOR pos;
    SVECTOR v[4];
    SVECTOR center;
} QueigJob;
#define JOB ((QueigJob *)0x1F800000)
#define DRAW ((BattleDraw *)0x1F800000)

/* A sprite as battle_draw_sprite draws it (battle_scene.c's BattleSprite, its texture corner and size as bytes). */
typedef struct {
    unsigned int xy;
    unsigned char u, v, w, h;
    unsigned int rgbc;
    unsigned int tpage_clut;
} BattleSprite;

/* The waves' task, the rock's and a spike's: pos on the ground; the waves (and the flashes) started so far; the rock's
 * size, its growth a frame, how far its morph is and its step. A spike is turned by angle + spin, size high, and sunk
 * by step a frame for its first 7 frames and from frame 9. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short wave;
    short spin, angle;
    short size;
    short grow; /* a spike's: its model */
    short morph;
    short step;
    short pad1A;
    short flash;
} QueigRock;

/* A puff of dust: its texture's column u, scale, and rising by vy, which grows by pull. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC[3];
    short u;
    short scale;
    short vy, pull;
} QueigPuff;

/* The dust ring: size growing by grow. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC[3];
    short size, grow;
} QueigRing;

int rand(void);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
int VectorNormal(VECTOR *v0, VECTOR *v1);
long RotAverage4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                 long *p, long *flag);
void gteMIMefunc(SVECTOR *otp, SVECTOR *dfp, long n, long p);
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
MATRIX *battle_place_under_camera(SVECTOR *pos, int dist, MATRIX *m);
POLY_FT4 *battle_draw_sprite(BattleSprite *s, unsigned int *ot, int shift, POLY_FT4 *p);

extern unsigned char queig_texture[]; /* the texture (a TIM) */
extern int queig_rock_model[]; /* the rock's model */
extern SVECTOR queig_rock_verts[97]; /* its vertices */
extern void *queig_spike_models[4]; /* the spikes' models */
extern unsigned char queig_shape0[]; /* the first key shape */
extern unsigned char queig_shape1[]; /* the second, the shards are made from */
extern int queig_ring_model[]; /* the dust ring's model */
extern short queig_sine[]; /* sine, a quarter turn */
extern BattleSprite queig_puff; /* a puff of dust */
extern MATRIX queig_puff_matrix; /* its place */
extern short queig_wave_frames[12], queig_wave_angles[12], queig_wave_sizes[12]; /* several targets: the waves' frames, turns, sizes */
extern short queig_flash_frames[8], queig_flash_x[8], queig_flash_z[8]; /* the flashes' frames, x and z */
extern short queig_wave_one_frames[8], queig_wave_one_angles[8], queig_wave_one_sizes[8]; /* one target: the waves' frames, turns, sizes */
extern unsigned char queig_packets0[0xC000], queig_packets1[0xC000]; /* the packets of this frame and the last */
extern void *queig_packet; /* the next free packet */
extern int *queig_flip; /* the flip task's record */
extern int queig_targets; /* past the file: the targets */
extern SVECTOR queig_morph_step[97]; /* the morph's step, from the first key shape to the second */
extern QueigShard queig_shards[];

unsigned short *queig_draw_quads(QueigJob *job, unsigned char *verts, unsigned short *list, int frame);
int queig_sin(int a);
int queig_cos(int a);
void queig_rot_scale_matrix(SVECTOR *r, MATRIX *m, VECTOR *s);
void queig_begin(int targets);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void queig_flip_task(void)
{
    queig_packet = !D_800F8368 ? queig_packets0 : queig_packets1;
    if (D_80162080 < 2)
        *queig_flip = -1;
}

void queig_start(int targets, int attacker)
{
    queig_begin(targets);
}

/* Makes a shard of each triangle at its middle: the higher it is, the longer it waits to fall. */
unsigned short *queig_make_tris(QueigJob *job, unsigned char *verts, unsigned short *list)
{
    QueigTri *p = (QueigTri *)(list + 2);
    int k = job->shard;
    int n = *list;
    int i, x, y, z, r, spread, extra;
    SVECTOR *v;

    spread = 49000000 / job->x14;
    extra = job->x18;
    for (i = 0; i < n; p++, i++) {
        v = (SVECTOR *)(verts + p->v[0]);
        x = v->vx;
        y = v->vy;
        z = v->vz;
        v = (SVECTOR *)(verts + p->v[1]);
        x += v->vx;
        y += v->vy;
        z += v->vz;
        v = (SVECTOR *)(verts + p->v[2]);
        x += v->vx;
        y += v->vy;
        z += v->vz;
        x /= 3;
        y /= 3;
        z /= 3;
        queig_shards[k].pos.vy = y;
        y = y * y / spread;
        queig_shards[k].pos.vx = x;
        queig_shards[k].pos.vz = z;
        queig_shards[k].pos.pad = y;
        queig_shards[k].rot.vx = queig_shards[k].rot.vy = queig_shards[k].rot.vz = queig_shards[k].rot.pad = 0;
        r = rand();
        if (r & 0x800)
            queig_shards[k].spin.vx = (r & 7) * 16;
        else
            queig_shards[k].spin.vx = -((r & 7) * 16);
        queig_shards[k].spin.vy = 0;
        if (r & 0x204080)
            queig_shards[k].spin.vz = (r >> 3 & 7) * 16;
        else
            queig_shards[k].spin.vz = -((r >> 3 & 7) * 16);
        queig_shards[k].spin.pad = (y + extra) * ((r & 1) + 3);
        k++;
    }
    job->shard = k;
    return (unsigned short *)p;
}

/* The same for each quad, at the middle of its four corners. */
unsigned short *queig_make_quads(QueigJob *job, unsigned char *verts, unsigned short *list)
{
    QueigQuad *p = (QueigQuad *)(list + 2);
    int k = job->shard;
    int n = *list;
    int i, x, y, z, r, spread, extra;
    SVECTOR *v;

    spread = 10562500 / job->x14;
    extra = job->x18;
    for (i = 0; i < n; p++, i++) {
        v = (SVECTOR *)(verts + p->v[0]);
        x = v->vx;
        y = v->vy;
        z = v->vz;
        v = (SVECTOR *)(verts + p->v[1]);
        x += v->vx;
        y += v->vy;
        z += v->vz;
        v = (SVECTOR *)(verts + p->v[2]);
        x += v->vx;
        y += v->vy;
        z += v->vz;
        v = (SVECTOR *)(verts + p->v[3]);
        x += v->vx;
        y += v->vy;
        z += v->vz;
        x /= 4;
        y /= 4;
        z /= 4;
        queig_shards[k].pos.vy = y;
        y = y * y / spread;
        queig_shards[k].pos.vx = x;
        queig_shards[k].pos.vz = z;
        queig_shards[k].pos.pad = y;
        queig_shards[k].rot.vx = queig_shards[k].rot.vy = queig_shards[k].rot.vz = queig_shards[k].rot.pad = 0;
        r = rand();
        if (r & 0x800)
            queig_shards[k].spin.vx = (r & 7) * 16;
        else
            queig_shards[k].spin.vx = -((r & 7) * 16);
        queig_shards[k].spin.vy = 0;
        if (r & 0x204080)
            queig_shards[k].spin.vz = (r >> 3 & 7) * 16;
        else
            queig_shards[k].spin.vz = -((r >> 3 & 7) * 16);
        queig_shards[k].spin.pad = (y + extra) * ((r & 1) + 3);
        k++;
    }
    job->shard = k;
    return (unsigned short *)p;
}

/* Breaks the rock into falling shards, from the key shape job->u.verts, on the scratchpad's stack. */
void queig_shatter(QueigJob *job)
{
    unsigned char *verts = job->u.verts;
    unsigned short *list = (unsigned short *)((unsigned char *)(job->model + 1) + *job->model);

    job->shard = 0;
    SetSpadStack(0x1F8003FC);
    list = queig_make_tris(job, verts, list);
    queig_make_quads(job, verts, list);
    ResetSpadStack();
}

/* Draws the triangles as falling shards: each turns about its middle and drops once its wait is up, greyed out as it
 * ages and gone once fully grey; gives back the list's end. */
unsigned short *queig_draw_tris(QueigJob *job, unsigned char *verts, unsigned short *list, int frame)
{
    int i;
    int k = job->shard;
    int n = *list;
    int shift = 14 - job->depth;
    int scale = job->scale.vx;
    int fade = job->fade;
    int grey = 0;
    int base = 0x24808080;
    QueigTri *p = (QueigTri *)(list + 2);
    POLY_FT3 *packet = job->packet;

    for (i = 0; i < n; i++, k++, p++) {
        if (queig_shards[k].rot.pad >= fade) {
            grey = (queig_shards[k].rot.pad - fade) * 0xA0A0A;
            if (grey > 0x808080)
                continue;
        }
        job->center = queig_shards[k].pos;
        job->v[0] = *(SVECTOR *)(verts + p->v[0]);
        job->v[0].vx -= job->center.vx;
        job->v[0].vy -= job->center.vy;
        job->v[0].vz -= job->center.vz;
        job->v[1] = *(SVECTOR *)(verts + p->v[1]);
        job->v[1].vx -= job->center.vx;
        job->v[1].vy -= job->center.vy;
        job->v[1].vz -= job->center.vz;
        job->v[2] = *(SVECTOR *)(verts + p->v[2]);
        job->v[2].vx -= job->center.vx;
        job->v[2].vy -= job->center.vy;
        job->v[2].vz -= job->center.vz;
        job->m.t[0] = (job->center.vx * scale >> 12) + job->pos.vx;
        job->m.t[1] = (job->center.vy * scale >> 12) + job->pos.vy;
        job->m.t[2] = (job->center.vz * scale >> 12) + job->pos.vz;
        if (queig_shards[k].pos.pad < frame) {
            job->m.t[1] += queig_shards[k].spin.vy;
            if (!D_80062D98) {
                queig_shards[k].rot.vx += queig_shards[k].spin.vx;
                queig_shards[k].rot.vz += queig_shards[k].spin.vz;
                queig_shards[k].spin.vy += queig_shards[k].spin.pad;
                queig_shards[k].rot.pad++;
            }
        }
        queig_rot_scale_matrix(&queig_shards[k].rot, &job->m, &job->scale);
        gte_SetRotMatrix_r(&job->camera);
        gte_ldclmv_r(&job->m);
        gte_rtir();
        gte_stclmv_r(&job->m);
        gte_ldclmv_r(&job->m.m[0][1]);
        gte_rtir();
        gte_stclmv_r(&job->m.m[0][1]);
        gte_ldclmv_r(&job->m.m[0][2]);
        gte_rtir();
        gte_stclmv_r(&job->m.m[0][2]);
        gte_SetTransMatrix_r(&job->camera);
        gte_ldlv0_r(job->m.t);
        gte_rt();
        gte_stlvl_r(job->m.t);
        gte_SetRotMatrix_r(&job->m);
        gte_SetTransMatrix_r(&job->m);
        gte_ldv3(&job->v[0], &job->v[1], &job->v[2]);
        gte_rtpt();
        setlen(packet, 7);
        setcode(packet, 0x24);
        if (queig_shards[k].rot.pad < fade)
            *(int *)&packet->r0 = base;
        else
            *(int *)&packet->r0 = (base - grey) | 0x26000000;
        *(int *)&packet->u1 = p->uv1 | job->tpage;
        *(int *)&packet->u0 = p->uv0;
        gte_nclip();
        *(unsigned short *)&packet->u2 = p->uv2;
        gte_stopz(&job->x14);
        if (job->x14 > 0) {
            gte_stsxy3(&packet->x0, &packet->x1, &packet->x2);
            gte_avsz3();
            gte_stotz(&job->otz);
            addPrim(job->u.ot + (job->otz >> shift), packet);
            packet++;
        }
    }
    job->shard = k;
    job->packet = packet;
    return (unsigned short *)p;
}

/* Sine of a 4096-step turn, from the quarter table. */
int queig_sin(int a)
{
    int r;

    a &= 0xFFF;
    if (a < 0x800) {
        if (a < 0x400)
            r = queig_sine[a];
        else
            r = queig_sine[0x800 - a];
    } else if (a < 0xC00)
        r = -queig_sine[a - 0x800];
    else
        r = -queig_sine[0x1000 - a];
    return r;
}

/* Cosine, from the same table. */
int queig_cos(int a)
{
    int r;

    a &= 0xFFF;
    if (a < 0x800) {
        if (a < 0x400)
            r = queig_sine[0x400 - a];
        else
            r = -queig_sine[a - 0x400];
    } else if (a < 0xC00)
        r = -queig_sine[0xC00 - a];
    else
        r = queig_sine[a - 0xC00];
    return r;
}

/* m = the turn r with its columns scaled by s, from the file's own sine table (RotMatrix and ScaleMatrix in one). */
void queig_rot_scale_matrix(SVECTOR *r, MATRIX *m, VECTOR *s)
{
    int cx = queig_cos(r->vx);
    int cy = queig_cos(r->vy);
    int cz = queig_cos(r->vz);
    int sx = queig_sin(r->vx);
    int sy = queig_sin(r->vy);
    int sz = queig_sin(r->vz);
    int m00, m10, m20, m01, m11, m21, m02, m12, m22;

    m00 = (cz * cy >> 12) * s->vx >> 12;
    m10 = ((sz * cx >> 12) - ((cz * -sy >> 12) * sx >> 12)) * s->vx >> 12;
    m20 = ((sz * sx >> 12) + ((cz * -sy >> 12) * cx >> 12)) * s->vx >> 12;
    m01 = (-sz * cy >> 12) * s->vy >> 12;
    m11 = ((cz * cx >> 12) + ((sz * -sy >> 12) * sx >> 12)) * s->vy >> 12;
    m21 = ((cz * sx >> 12) - ((sz * -sy >> 12) * cx >> 12)) * s->vy >> 12;
    m02 = sy * s->vz >> 12;
    m12 = (-cy * sx >> 12) * s->vz >> 12;
    m22 = (cy * cx >> 12) * s->vz >> 12;
    m->m[0][0] = m00;
    m->m[1][0] = m10;
    m->m[2][0] = m20;
    m->m[0][1] = m01;
    m->m[1][1] = m11;
    m->m[2][1] = m21;
    m->m[0][2] = m02;
    m->m[1][2] = m12;
    m->m[2][2] = m22;
}

/* The same for the quads. */
unsigned short *queig_draw_quads(QueigJob *job, unsigned char *verts, unsigned short *list, int frame)
{
    int i;
    int k = job->shard;
    int n = *list;
    int shift = 14 - job->depth;
    int scale = job->scale.vx;
    int fade = job->fade;
    int grey = 0;
    int base = 0x2C808080;
    QueigQuad *p = (QueigQuad *)(list + 2);
    POLY_FT4 *packet = job->packet;

    for (i = 0; i < n; i++, k++, p++) {
        if (queig_shards[k].rot.pad >= fade) {
            grey = (queig_shards[k].rot.pad - fade) * 0xA0A0A;
            if (grey > 0x808080)
                continue;
        }
        job->center = queig_shards[k].pos;
        job->v[0] = *(SVECTOR *)(verts + p->v[0]);
        job->v[0].vx -= job->center.vx;
        job->v[0].vy -= job->center.vy;
        job->v[0].vz -= job->center.vz;
        job->v[1] = *(SVECTOR *)(verts + p->v[1]);
        job->v[1].vx -= job->center.vx;
        job->v[1].vy -= job->center.vy;
        job->v[1].vz -= job->center.vz;
        job->v[2] = *(SVECTOR *)(verts + p->v[2]);
        job->v[2].vx -= job->center.vx;
        job->v[2].vy -= job->center.vy;
        job->v[2].vz -= job->center.vz;
        job->v[3] = *(SVECTOR *)(verts + p->v[3]);
        job->v[3].vx -= job->center.vx;
        job->v[3].vy -= job->center.vy;
        job->v[3].vz -= job->center.vz;
        job->m.t[0] = (job->center.vx * scale >> 12) + job->pos.vx;
        job->m.t[1] = (job->center.vy * scale >> 12) + job->pos.vy;
        job->m.t[2] = (job->center.vz * scale >> 12) + job->pos.vz;
        if (queig_shards[k].pos.pad < frame) {
            job->m.t[1] += queig_shards[k].spin.vy;
            if (!D_80062D98) {
                queig_shards[k].rot.vx += queig_shards[k].spin.vx;
                queig_shards[k].rot.vz += queig_shards[k].spin.vz;
                queig_shards[k].spin.vy += queig_shards[k].spin.pad;
                queig_shards[k].rot.pad++;
            }
        }
        queig_rot_scale_matrix(&queig_shards[k].rot, &job->m, &job->scale);
        gte_SetRotMatrix_r(&job->camera);
        gte_ldclmv_r(&job->m);
        gte_rtir();
        gte_stclmv_r(&job->m);
        gte_ldclmv_r(&job->m.m[0][1]);
        gte_rtir();
        gte_stclmv_r(&job->m.m[0][1]);
        gte_ldclmv_r(&job->m.m[0][2]);
        gte_rtir();
        gte_stclmv_r(&job->m.m[0][2]);
        gte_SetTransMatrix_r(&job->camera);
        gte_ldlv0_r(job->m.t);
        gte_rt();
        gte_stlvl_r(job->m.t);
        gte_SetRotMatrix_r(&job->m);
        gte_SetTransMatrix_r(&job->m);
        gte_ldv3(&job->v[0], &job->v[1], &job->v[2]);
        gte_rtpt();
        setlen(packet, 9);
        setcode(packet, 0x2C);
        if (queig_shards[k].rot.pad < fade)
            *(int *)&packet->r0 = base;
        else
            *(int *)&packet->r0 = (base - grey) | 0x2E000000;
        *(int *)&packet->u1 = p->uv1 | job->tpage;
        *(int *)&packet->u0 = p->uv0;
        gte_nclip();
        *(unsigned short *)&packet->u2 = p->uv2;
        *(unsigned short *)&packet->u3 = p->uv3;
        gte_stopz(&job->x14);
        if (job->x14 > 0) {
            gte_stsxy3(&packet->x0, &packet->x1, &packet->x2);
            gte_ldv0_r(&job->v[3]);
            gte_rtps();
            gte_stsxy(&packet->x3);
            gte_avsz4();
            gte_stotz(&job->otz);
            addPrim(job->u.ot + (job->otz >> shift), packet);
            packet++;
        }
    }
    job->shard = k;
    job->packet = packet;
    return (unsigned short *)p;
}

/* Draws the rock as its falling shards, frame frames into their fall, on the scratchpad's stack; gives back the next
 * free packet. */
void *queig_fall(QueigJob *job, int frame)
{
    int *model = job->model;
    unsigned char *verts = (unsigned char *)(model + 1);
    unsigned short *list = (unsigned short *)(verts + *model);

    job->tpage = *(int *)list & 0xFFFF0000;
    job->shard = 0;
    SetSpadStack(0x1F8003FC);
    list = queig_draw_tris(job, verts, list, frame);
    queig_draw_quads(job, verts, list, frame);
    ResetSpadStack();
    return job->packet;
}

/* The dust ring on the ground: widening by grow, flattening over its 12 frames. */
void queig_dust_ring_task(void)
{
    SVECTOR rot, unused; /* unused: the game's frame has room for it */
    MATRIX m;
    VECTOR scale;
    QueigRing *t = (QueigRing *)&D_80162978[D_8015169C];
    int size;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    size = (t->size << 11) / 1450;
    scale.vy = 0x1000 - t->frame * 0x155;
    scale.vx = size;
    scale.vz = size;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = queig_ring_model;
    DRAW->flags = 8;
    DRAW->shade = 0x80;
    DRAW->uv = 0;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    queig_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, queig_packet);
    if (t->frame >= 12)
        t->state = -1;
    if (D_80062D98)
        return;
    t->size += t->grow;
    t->frame++;
}

/* A puff of dust: rises, slowing, and fades from frame 4; 8 frames. */
void queig_puff_task(void)
{
    QueigPuff *t = (QueigPuff *)&D_80162978[D_8015169C];

    queig_puff.u = t->u;
    queig_puff_matrix.m[0][0] = t->scale;
    queig_puff_matrix.m[1][1] = t->scale;
    battle_place_under_camera(&t->pos, -(t->scale >> 4), &queig_puff_matrix);
    SetRotMatrix(&queig_puff_matrix);
    SetTransMatrix(&queig_puff_matrix);
    if (t->frame >= 4)
        queig_puff.rgbc = 0x2E808080 - (t->frame - 4) * 0x202020;
    queig_packet = battle_draw_sprite(&queig_puff, D_801517C0->ot, 12, queig_packet);
    if (D_80062D98)
        return;
    t->pos.vy += t->vy;
    t->vy += t->pull;
    if (++t->frame >= 8)
        t->state = -1;
}

/* Sets the rock's vertices to a key shape. */
void queig_set_shape(SVECTOR *shape)
{
    int i;

    for (i = 0; i < 97; i++)
        queig_rock_verts[i] = shape[i];
}

/* The step from one key shape to the next. */
void queig_shape_step(SVECTOR *from, SVECTOR *to, SVECTOR *step)
{
    int i;

    for (i = 0; i < 97; i++) {
        step[i].vx = to[i].vx - from[i].vx;
        step[i].vy = to[i].vy - from[i].vy;
        step[i].vz = to[i].vz - from[i].vz;
    }
}

/* The rock over several targets: rises out of the ground over frames 12-15, shedding 4 puffs a frame while it grows
 * (12 frames), morphs over frames 15-19, then shatters at 26; the hit at 26, gone at 45. */
void queig_rock_task(void)
{
    QueigRock *t = (QueigRock *)&D_80162978[D_8015169C];
    QueigPuff *p;
    int s, sy, r, bit, two; /* s: the scale, then the hits' index, then half the rock's size; sy: the height scale,
                             * then the puffs' count */

    s = (t->size << 12) / 1450;
    if (t->frame < 12)
        sy = 16;
    else if (t->frame < 16)
        sy = s - s / 4 * (16 - t->frame);
    else
        sy = s;
    if (t->frame < 26) {
        SVECTOR rot;
        MATRIX m;
        VECTOR scale;

        rot.vx = rot.vy = rot.vz = 0;
        RotMatrix(&rot, &m);
        m.t[0] = t->pos.vx;
        m.t[1] = t->pos.vy;
        m.t[2] = t->pos.vz;
        scale.vx = s;
        scale.vy = sy;
        scale.vz = s;
        ScaleMatrix(&m, &scale);
        CompMatrix(&D_800FA63C.m, &m, &m);
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        DRAW->model = queig_rock_model;
        DRAW->flags = 0;
        DRAW->uv = 0;
        DRAW->shade = 0x80;
        DRAW->tpage = 0;
        DRAW->clut = 0;
        queig_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, queig_packet);
    } else {
        JOB->model = queig_rock_model;
        JOB->depth = 12;
        JOB->fade = 3;
        JOB->u.ot = D_801517C0->ot;
        JOB->packet = queig_packet;
        JOB->camera = D_800FA63C.m;
        JOB->scale.vx = JOB->scale.vy = JOB->scale.vz = s;
        JOB->pos = t->pos;
        queig_packet = queig_fall(JOB, t->frame - 26);
    }
    if (t->frame >= 45)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame == 26)
        for (s = 0; s < 10; s++) {
            bit = 1 << s;
            if (queig_targets & bit)
                battle_queue_target_hit(s);
        }
    if (t->frame < 12) {
        t->size += t->grow;
        r = rand() % 4;
        s = t->size >> 1;
        two = s * 2;
        for (sy = 0; sy < 4; sy++) {
            p = (QueigPuff *)&D_80162978[battle_task_start(queig_puff_task)];
            p->pos.vx = t->pos.vx + rand() % two - s;
            p->pos.vy = t->pos.vy - rand() % (s >> 3);
            p->pos.vz = t->pos.vz + rand() % two - s;
            p->u = (r + sy & 3) << 5;
            p->scale = rand() % 4 * 0x555 + 0x800;
            p->vy = p->u - 0x180 + (t->frame << 1);
            p->pull = rand() % 12 + 12 + t->frame;
            p->u += 0x80;
        }
    } else if (t->frame >= 15 && t->frame < 20) {
        queig_set_shape((SVECTOR *)queig_shape0);
        gteMIMefunc(queig_rock_verts, queig_morph_step, 97, t->morph);
        t->morph += t->step;
        if (t->morph > 0x1000)
            t->morph = 0x1000;
    }
    t->frame++;
}

/* The rock on one target: the same with 3 puffs a frame; the shatter and the hit at 24, gone at 43. */
void queig_rock_one_task(void)
{
    QueigRock *t = (QueigRock *)&D_80162978[D_8015169C];
    QueigPuff *p;
    int s, sy, r, bit; /* s: the scale, then the hits' index, then s the rock's size; sy: the height scale, then
                        * the puffs' count */

    s = (t->size << 12) / 1450;
    if (t->frame < 12)
        sy = 16;
    else if (t->frame < 16)
        sy = s - s / 4 * (16 - t->frame);
    else
        sy = s;
    if (t->frame < 24) {
        SVECTOR rot;
        MATRIX m;
        VECTOR scale;

        rot.vx = rot.vy = rot.vz = 0;
        RotMatrix(&rot, &m);
        m.t[0] = t->pos.vx;
        m.t[1] = t->pos.vy;
        m.t[2] = t->pos.vz;
        scale.vx = s;
        scale.vy = sy;
        scale.vz = s;
        ScaleMatrix(&m, &scale);
        CompMatrix(&D_800FA63C.m, &m, &m);
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        DRAW->model = queig_rock_model;
        DRAW->flags = 0;
        DRAW->uv = 0;
        DRAW->shade = 0x80;
        DRAW->tpage = 0;
        DRAW->clut = 0;
        queig_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, queig_packet);
    } else {
        JOB->model = queig_rock_model;
        JOB->depth = 12;
        JOB->fade = 3;
        JOB->u.ot = D_801517C0->ot;
        JOB->packet = queig_packet;
        JOB->camera = D_800FA63C.m;
        JOB->scale.vx = JOB->scale.vy = JOB->scale.vz = s;
        JOB->pos = t->pos;
        queig_packet = queig_fall(JOB, t->frame - 24);
    }
    if (t->frame >= 43)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame == 24)
        for (s = 0; s < 10; s++) {
            bit = 1 << s;
            if (queig_targets & bit)
                battle_queue_target_hit(s);
        }
    if (t->frame < 12) {
        t->size += t->grow;
        r = rand() % 4;
        for (sy = 0; sy < 3; sy++) {
            p = (QueigPuff *)&D_80162978[battle_task_start(queig_puff_task)];
            s = (short)(t->size >> 1);
            p->pos.vx = t->pos.vx + rand() % (s * 2) - s;
            p->pos.vy = t->pos.vy - rand() % (s >> 3);
            p->pos.vz = t->pos.vz + rand() % (s * 2) - s;
            p->u = (r + sy & 3) << 5;
            p->scale = rand() % 4 * 0x555 + 0x400;
            p->vy = p->u - 0x180 + (t->frame << 1);
            p->pull = rand() % 12 + 12 + t->frame;
            p->u += 0x80;
        }
    } else if (t->frame >= 15 && t->frame < 20) {
        queig_set_shape((SVECTOR *)queig_shape0);
        gteMIMefunc(queig_rock_verts, queig_morph_step, 97, t->morph);
        t->morph += t->step;
        if (t->morph > 0x1000)
            t->morph = 0x1000;
    }
    t->frame++;
}

/* A flash on the ground: a white square, one frame. */
void queig_flash_task(void)
{
    SVECTOR rot;
    MATRIX m;
    VECTOR unused; /* the game's frame has room for it */
    SVECTOR v[4];
    long interp, flag;
    POLY_FT4 *packet;
    int otz;
    QueigRock *t = (QueigRock *)&D_80162978[D_8015169C];

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    v[0].vx = -0xA00;
    v[0].vy = 0;
    v[0].vz = 0xA00;
    v[1].vx = 0xA00;
    v[1].vy = 0;
    v[1].vz = 0xA00;
    v[2].vx = -0xA00;
    v[2].vy = 0;
    v[2].vz = -0xA00;
    v[3].vx = 0xA00;
    v[3].vy = 0;
    v[3].vz = -0xA00;
    packet = queig_packet;
    otz = RotAverage4(&v[0], &v[1], &v[2], &v[3], (long *)&packet->x0, (long *)&packet->x1, (long *)&packet->x2,
                      (long *)&packet->x3, &interp, &flag);
    setlen(packet, 9);
    setcode(packet, 0x2C);
    packet->tpage = 0x2D;
    packet->clut = 0x7A88;
    *(unsigned short *)&packet->u0 = 0x8000;
    *(unsigned short *)&packet->u1 = 0x8080;
    *(unsigned short *)&packet->u2 = 0xFF00;
    *(int *)&packet->r0 = 0x2E808080;
    *(unsigned short *)&packet->u3 = 0xFF80;
    addPrim(D_801517C0->ot + (otz >> 2), packet);
    packet++;
    queig_packet = packet;
    t->state = -1;
}

/* A spike: rises over 7 frames, holds, sinks back from frame 9; 16 frames, turning. */
void queig_spike_task(void)
{
    SVECTOR rot, unused; /* unused: the game's frame has room for it */
    MATRIX m;
    VECTOR scale;
    QueigRock *t = (QueigRock *)&D_80162978[D_8015169C];
    int sx;

    rot.vx = 0;
    rot.vy = t->spin + t->angle;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    if (t->frame < 7)
        sx = t->size - t->step * (7 - t->frame);
    else if (t->frame < 9)
        sx = t->size;
    else
        sx = t->size - t->step * (t->frame - 9);
    scale.vx = sx;
    scale.vy = 0x1000;
    scale.vz = t->size;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = queig_spike_models[t->grow];
    DRAW->flags = 8;
    DRAW->shade = 0x80;
    DRAW->uv = 0;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    queig_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, queig_packet);
    if (t->frame >= 16)
        t->state = -1;
    if (D_80062D98)
        return;
    t->spin -= 0x40;
    t->frame++;
}

/* Several targets: 12 waves of spikes round their middle and 7 flashes on the ground, then the rock and the dust ring
 * at frame 12. */
void queig_waves_task(void)
{
    QueigRock *t;
    QueigRock *s; /* a spike, a flash, then the rock */
    QueigRing *d;

    if (D_80062D98)
        return;
    t = (QueigRock *)&D_80162978[D_8015169C];
    if (t->wave < 12) {
        if (t->wave < 0)
            t->state = -1;
        else if (t->frame >= queig_wave_frames[t->wave]) {
            s = (QueigRock *)&D_80162978[battle_task_start(queig_spike_task)];
            s->wave = 0;
            s->pos = t->pos;
            s->spin = 0;
            s->angle = queig_wave_angles[t->wave];
            s->size = (t->size * queig_wave_sizes[t->wave] >> 12 << 12) / 2500;
            s->grow = t->wave & 3;
            s->step = s->size / 7;
            t->wave++;
        }
    } else
        t->state = -1;
    if (t->flash < 7)
        if (t->flash >= 0)
            if (t->frame >= queig_flash_frames[t->flash]) {
                s = (QueigRock *)&D_80162978[battle_task_start(queig_flash_task)];
                s->pos.vx = t->pos.vx + queig_flash_x[t->flash];
                s->pos.vy = 0;
                s->pos.vz = t->pos.vz + queig_flash_z[t->flash];
                t->flash++;
            }
    if (t->frame == 12) {
        s = (QueigRock *)&D_80162978[battle_task_start(queig_rock_task)];
        s->pos = t->pos;
        s->size = 0;
        s->grow = t->size / 12;
        s->morph = 0;
        s->step = 0x400;
        queig_shape_step((SVECTOR *)queig_shape0, (SVECTOR *)queig_shape1, queig_morph_step);
        d = (QueigRing *)&D_80162978[battle_task_start(queig_dust_ring_task)];
        d->pos = t->pos;
        d->size = s->grow;
        d->grow = s->grow + (s->grow >> 1);
    }
    t->frame++;
}

/* One target: 8 waves of spikes round it, then the rock at frame 8. */
void queig_waves_one_task(void)
{
    QueigRock *t;
    QueigRock *s; /* a spike, then the rock */

    if (D_80062D98)
        return;
    t = (QueigRock *)&D_80162978[D_8015169C];
    if (t->wave < 8) {
        if (t->wave < 0)
            t->state = -1;
        else if (t->frame >= queig_wave_one_frames[t->wave]) {
            s = (QueigRock *)&D_80162978[battle_task_start(queig_spike_task)];
            s->wave = 0;
            s->pos = t->pos;
            s->spin = 0;
            s->angle = queig_wave_one_angles[t->wave];
            s->size = (t->size * queig_wave_one_sizes[t->wave] >> 12 << 12) / 2500;
            s->grow = t->wave & 3;
            s->step = s->size / 7;
            t->wave++;
        }
    } else
        t->state = -1;
    if (t->frame == 8) {
        s = (QueigRock *)&D_80162978[battle_task_start(queig_rock_one_task)];
        s->pos = t->pos;
        s->size = 0;
        s->grow = t->size / 12;
        s->morph = 0;
        s->step = 0x400;
        queig_shape_step((SVECTOR *)queig_shape0, (SVECTOR *)queig_shape1, queig_morph_step);
    }
    t->frame++;
}

/* Runs once: one target gets the waves at its feet, sized by it; several, the waves round their middle. Either way
 * the rock's shards are made, from its second key shape, and it is set to its first. */
void queig_begin_task(void)
{
    BattleTask *tasks;
    QueigRock *t;
    QueigJob *job;
    int i, n, first, bit;

    for (i = 0, n = 0; i < 10; i++) {
        bit = 1 << i;
        if (queig_targets & bit)
            if (++n == 1)
                first = i;
    }
    D_80162978[D_8015169C].t.state = -1;
    tasks = D_80162978;
    job = JOB;
    job->model = queig_rock_model;
    job->u.verts = queig_shape1;
    if (n == 1) {
        t = (QueigRock *)&tasks[battle_task_start(queig_waves_one_task)];
        t->wave = 0;
        battle_bone_position(first, D_801518E4[first].bone[0], &t->pos);
        t->pos.vy = 0;
        t->size = D_801518E4[first].size + 0x200;
        if (t->size > 0x76C)
            t->size = 0x76C;
        job->x14 = 11;
        job->x18 = 8;
        battle_sound(0x20, battle_pan_of_targets(queig_targets), 0x58);
    } else {
        t = (QueigRock *)&tasks[battle_task_start(queig_waves_task)];
        t->flash = 0;
        t->wave = 0;
        battle_targets_middle(queig_targets, &t->pos);
        t->size = 0x800;
        job->x14 = 11;
        job->x18 = 16;
        battle_sound(0x21, battle_pan_of_targets(queig_targets), 0x58, 0x59);
    }
    queig_shatter(job);
    queig_set_shape((SVECTOR *)queig_shape0);
}

/* Starts the packet flipping, queues the texture and starts the effect's first task. */
void queig_begin(int targets)
{
    queig_flip = (int *)&D_80162978[battle_task_start(queig_flip_task)];
    battle_queue_tim(queig_texture, 0, 0, 0);
    battle_task_start(queig_begin_task);
    queig_targets = targets;
}
