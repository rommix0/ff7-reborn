/* MAGIC/QUEIR.BIN, Quake3: 0x801B0000-0x801B2E48, then its texture, models, sine table and sprite; packet buffers and
 * the shards after. On one target rings of rock rise round it and a boulder grows under it and sinks (the hit at
 * frame 18); on several, four rings rise, cracks flash open round their middle, the boulder grows there and bursts
 * into shards that fly up and fall, throwing out sparks (the hit at 32). Sound 0x40 on one target, 0xD4 on several.
 * GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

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
#define gte_ldv0_r(v) gte_ldv0(v)
#define gte_stlvnl_r(v) gte_stlvnl(v)
#define gte_ldv3(a, b, c)                                                                                              \
    (gte_write(0, ((unsigned int *)(a))[0]), gte_write(1, ((unsigned int *)(a))[1]),                                   \
     gte_write(2, ((unsigned int *)(b))[0]), gte_write(3, ((unsigned int *)(b))[1]),                                   \
     gte_write(4, ((unsigned int *)(c))[0]), gte_write(5, ((unsigned int *)(c))[1]))
#define gte_rtpt() gte_cmd(0x280030)
#define gte_rtps() gte_cmd(0x180001)
#define gte_nclip() gte_cmd(0x1400006)
#define gte_avsz3() gte_cmd(0x158002D)
#define gte_avsz4() gte_cmd(0x168002E)
#define gte_stopz(p) (*(int *)(p) = gte_read(24))
#define gte_stotz(p) (*(int *)(p) = gte_read(7))
#define gte_stsxy(p) (*(int *)(p) = gte_read(14))
#define gte_stsxy3(a, b, c)                                                                                            \
    (*(unsigned int *)(a) = gte_read(12), *(unsigned int *)(b) = gte_read(13), *(unsigned int *)(c) = gte_read(14))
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
#define gte_stlvnl_r(v) __asm__ volatile("swc2 $25, 0(%0)\nswc2 $26, 4(%0)\nswc2 $27, 8(%0)" : : "r"(v) : "memory")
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
} QueirTexTri;
typedef struct {
    unsigned short v[4];
    unsigned int uv0;
    unsigned short uv1, uv2, uv3, pad;
} QueirTexQuad;

/* A shard of the boulder: pos its middle (pad the frame it starts to fly), rot its turn (pad its age once flying),
 * spin the turn's step (vy how far it has risen, pad the pull taken off that a frame). */
typedef struct {
    SVECTOR pos, rot, spin;
} QueirShard;

/* The scratchpad's work while the boulder is broken into shards or drawn as them. */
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
    MATRIX camera;
    MATRIX m; /* a shard's */
    int pad68[4];
    VECTOR out; /* pos under the camera's turn */
    SVECTOR pos; /* where the boulder is */
    SVECTOR v[4];
    SVECTOR center; /* a shard's middle */
} QueirJob;
#define JOB ((QueirJob *)0x1F800000)
#define DRAW ((BattleDraw *)0x1F800000)

/* battle_draw_sprite's sprite (battle_scene.c's BattleSprite), its texture corner and size as bytes. */
typedef struct {
    short x, y;
    unsigned char u, v, w, h;
    unsigned int rgbc;
    unsigned short tpage, clut;
} BattleSprite;

/* Every task of the file sees its slot this way. The sequencers: step the next thing to start, size the boulder's
 * (and the rings') radius. A ring: step its last frame, angle and turn about y, size its radius, x14 its model,
 * height its height scale and rise that a frame. The boulder: size its radius, x14 its growth a frame. A spark: size
 * its sprite's u, x14 its scale, height its rise a frame and rise what is added to that. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short step;
    short angle, turn;
    short size;
    short x14;
    short height, rise;
    short x1A; /* 1 for the several targets' rings, never read */
} QueirTask;

int rand(void);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
long RotAverage4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                 long *p, long *flag);
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
MATRIX *battle_place_under_camera(SVECTOR *pos, int dist, MATRIX *m);
POLY_FT4 *battle_draw_sprite(BattleSprite *s, unsigned int *ot, int shift, POLY_FT4 *p);

extern unsigned char queir_texture[]; /* the texture */
extern unsigned char queir_ring_model[]; /* a ring's model */
extern unsigned char queir_ring_model2[]; /* the other ring's */
extern int queir_boulder_model[]; /* the boulder's model */
extern short queir_sine[]; /* sine, a quarter turn */
extern BattleSprite queir_spark; /* a spark */
extern MATRIX queir_spark_matrix; /* a spark's place: its scale on the diagonal */
extern unsigned char queir_packets0[0xC000], queir_packets1[0xC000]; /* the packets of the two frames */
extern void *queir_packet; /* the next free packet */
extern int *queir_flip; /* the flip task's record: ended by a word store */
extern int queir_targets; /* the targets */
extern QueirShard queir_shards[];

void queir_begin(int targets);
MATRIX *queir_rot_matrix(SVECTOR *r, MATRIX *m);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void queir_flip_task(void)
{
    queir_packet = !D_800F8368 ? queir_packets0 : queir_packets1;
    if (D_80162080 < 2)
        *queir_flip = -1;
}

void queir_start(int targets, int attacker)
{
    queir_begin(targets);
}

/* Makes a shard of each triangle at its middle: the farther out it is (y once the middle's height is kept), the later
 * it flies and the less it is pulled up. */
unsigned short *queir_make_tris(QueirJob *job, unsigned char *verts, unsigned short *list)
{
    QueirTexTri *p = (QueirTexTri *)(list + 2);
    int n = *list;
    int k = job->shard;
    int i, x, y, z, r;
    int spread = 150416;
    SVECTOR *v;

    for (i = 0; i < n; i++) {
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
        queir_shards[k].pos.vy = y;
        y = (x * x + z * z) / spread;
        queir_shards[k].pos.vx = x;
        queir_shards[k].pos.vz = z;
        queir_shards[k].pos.pad = y;
        queir_shards[k].rot.vx = queir_shards[k].rot.vy = queir_shards[k].rot.vz = queir_shards[k].rot.pad = 0;
        r = rand();
        if (r & 0x800)
            queir_shards[k].spin.vx = (r & 7) * 16;
        else
            queir_shards[k].spin.vx = -((r & 7) * 16);
        queir_shards[k].spin.vy = 0;
        if (r & 0x204080)
            queir_shards[k].spin.vz = (r >> 3 & 7) * 16;
        else
            queir_shards[k].spin.vz = -((r >> 3 & 7) * 16);
        queir_shards[k].spin.pad = (28 - y) * ((r & 1) + 3);
        k++;
        p++;
    }
    job->shard = k;
    return (unsigned short *)p;
}

/* The same for each quad, its middle from its four corners. */
unsigned short *queir_make_quads(QueirJob *job, unsigned char *verts, unsigned short *list)
{
    QueirTexQuad *p = (QueirTexQuad *)(list + 2);
    int n = *list;
    int k = job->shard;
    int i, x, y, z, r;
    int spread = 150416;
    SVECTOR *v;

    for (i = 0; i < n; i++) {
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
        queir_shards[k].pos.vy = y;
        y = (x * x + z * z) / spread;
        queir_shards[k].pos.vx = x;
        queir_shards[k].pos.vz = z;
        queir_shards[k].pos.pad = y;
        queir_shards[k].rot.vx = queir_shards[k].rot.vy = queir_shards[k].rot.vz = queir_shards[k].rot.pad = 0;
        r = rand();
        if (r & 0x800)
            queir_shards[k].spin.vx = (r & 7) * 16;
        else
            queir_shards[k].spin.vx = -((r & 7) * 16);
        queir_shards[k].spin.vy = 0;
        if (r & 0x204080)
            queir_shards[k].spin.vz = (r >> 3 & 7) * 16;
        else
            queir_shards[k].spin.vz = -((r >> 3 & 7) * 16);
        queir_shards[k].spin.pad = (28 - y) * ((r & 1) + 3);
        k++;
        p++;
    }
    job->shard = k;
    return (unsigned short *)p;
}

/* Makes the model's shards, on the scratchpad's stack. */
void queir_shatter(QueirJob *job)
{
    int *model = job->model;
    unsigned char *verts = (unsigned char *)(model + 1);
    unsigned short *list = (unsigned short *)(verts + *model);

    job->shard = 0;
    SetSpadStack(0x1F8003FC);
    list = queir_make_tris(job, verts, list);
    queir_make_quads(job, verts, list);
    ResetSpadStack();
}

/* Draws the triangles as shards: each turns about its middle and rises once its frame is up, greying out from age 7
 * till it is gone. */
unsigned short *queir_draw_tris(QueirJob *job, unsigned char *verts, unsigned short *list, int frame)
{
    int grey = 0;
    int rgbc = 0x24808080;
    QueirTexTri *p = (QueirTexTri *)(list + 2);
    int i;
    int shift = 14 - job->depth;
    int k = job->shard;
    POLY_FT3 *packet = job->packet;
    int n = *list;

    for (i = 0; i < n; i++, k++, p++) {
        if (queir_shards[k].rot.pad >= 7) {
            grey = (queir_shards[k].rot.pad - 7) * 0x60606;
            if (grey > 0x808080)
                continue;
        }
        job->center = queir_shards[k].pos;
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
        job->m.t[0] = job->center.vx;
        job->m.t[2] = job->center.vz;
        if (queir_shards[k].pos.pad < frame) {
            job->m.t[1] = job->center.vy + queir_shards[k].spin.vy;
            if (!D_80062D98) {
                queir_shards[k].rot.vx += queir_shards[k].spin.vx;
                queir_shards[k].rot.vz += queir_shards[k].spin.vz;
                queir_shards[k].spin.vy -= queir_shards[k].spin.pad;
                queir_shards[k].rot.pad++;
            }
        } else
            job->m.t[1] = job->center.vy;
        queir_rot_matrix(&queir_shards[k].rot, &job->m);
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
        gte_SetRotMatrix_r(&job->camera);
        gte_ldv0_r(&job->pos);
        gte_rtv0();
        gte_stlvnl_r(&job->out);
        job->m.t[0] += job->out.vx;
        job->m.t[1] += job->out.vy;
        job->m.t[2] += job->out.vz;
        gte_SetRotMatrix_r(&job->m);
        gte_SetTransMatrix_r(&job->m);
        gte_ldv3(&job->v[0], &job->v[1], &job->v[2]);
        gte_rtpt();
        setlen(packet, 7);
        setcode(packet, 0x24);
        if (queir_shards[k].rot.pad < 7)
            *(int *)&packet->r0 = rgbc;
        else
            *(int *)&packet->r0 = (rgbc - grey) | 0x26000000;
        *(int *)&packet->u1 = p->uv1 | job->tpage;
        *(int *)&packet->u0 = p->uv0;
        gte_nclip();
        *(unsigned short *)&packet->u2 = p->uv2;
        gte_stopz(&job->clip);
        if (job->clip > 0) {
            gte_stsxy3(&packet->x0, &packet->x1, &packet->x2);
            gte_avsz3();
            gte_stotz(&job->otz);
            addPrim(job->ot + (job->otz >> shift), packet);
            packet++;
        }
    }
    job->shard = k;
    job->packet = packet;
    return (unsigned short *)p;
}

/* Sine of a 4096-step turn, from the quarter table. */
int queir_sin(int a)
{
    int r;

    a &= 0xFFF;
    if (a < 0x800) {
        if (a < 0x400)
            r = queir_sine[a];
        else
            r = queir_sine[0x800 - a];
    } else if (a < 0xC00)
        r = -queir_sine[a - 0x800];
    else
        r = -queir_sine[0x1000 - a];
    return r;
}

/* Cosine, from the same table. */
int queir_cos(int a)
{
    int r;

    a &= 0xFFF;
    if (a < 0x800) {
        if (a < 0x400)
            r = queir_sine[0x400 - a];
        else
            r = -queir_sine[a - 0x400];
    } else if (a < 0xC00)
        r = -queir_sine[0xC00 - a];
    else
        r = queir_sine[a - 0xC00];
    return r;
}

/* m = the turn r, from the file's own sine table (RotMatrix's rotation). */
MATRIX *queir_rot_matrix(SVECTOR *r, MATRIX *m)
{
    int cx = queir_cos(r->vx);
    int cy = queir_cos(r->vy);
    int cz = queir_cos(r->vz);
    int sx = queir_sin(r->vx);
    int sy = queir_sin(r->vy);
    int sz = queir_sin(r->vz);
    int m00, m10, m20, m01, m11, m21, m12, m22;

    m00 = cz * cy >> 12;
    m10 = (sz * cx >> 12) - ((cz * -sy >> 12) * sx >> 12);
    m20 = (sz * sx >> 12) + ((cz * -sy >> 12) * cx >> 12);
    m01 = -sz * cy >> 12;
    m11 = (cz * cx >> 12) + ((sz * -sy >> 12) * sx >> 12);
    m21 = (cz * sx >> 12) - ((sz * -sy >> 12) * cx >> 12);
    m12 = -cy * sx >> 12;
    m22 = cy * cx >> 12;
    m->m[0][2] = sy;
    m->m[0][0] = m00;
    m->m[1][0] = m10;
    m->m[2][0] = m20;
    m->m[0][1] = m01;
    m->m[1][1] = m11;
    m->m[2][1] = m21;
    m->m[1][2] = m12;
    m->m[2][2] = m22;
    return m;
}

/* The same for the quads. */
unsigned short *queir_draw_quads(QueirJob *job, unsigned char *verts, unsigned short *list, int frame)
{
    int grey = 0;
    int rgbc = 0x2C808080;
    QueirTexQuad *p = (QueirTexQuad *)(list + 2);
    int i;
    int shift = 14 - job->depth;
    int k = job->shard;
    POLY_FT4 *packet = job->packet;
    int n = *list;

    for (i = 0; i < n; i++, k++, p++) {
        if (queir_shards[k].rot.pad >= 7) {
            grey = (queir_shards[k].rot.pad - 7) * 0x60606;
            if (grey > 0x808080)
                continue;
        }
        job->center = queir_shards[k].pos;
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
        job->m.t[0] = job->center.vx;
        job->m.t[2] = job->center.vz;
        if (queir_shards[k].pos.pad < frame) {
            job->m.t[1] = job->center.vy + queir_shards[k].spin.vy;
            if (!D_80062D98) {
                queir_shards[k].rot.vx += queir_shards[k].spin.vx;
                queir_shards[k].rot.vz += queir_shards[k].spin.vz;
                queir_shards[k].spin.vy -= queir_shards[k].spin.pad;
                queir_shards[k].rot.pad++;
            }
        } else
            job->m.t[1] = job->center.vy;
        queir_rot_matrix(&queir_shards[k].rot, &job->m);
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
        gte_SetRotMatrix_r(&job->camera);
        gte_ldv0_r(&job->pos);
        gte_rtv0();
        gte_stlvnl_r(&job->out);
        job->m.t[0] += job->out.vx;
        job->m.t[1] += job->out.vy;
        job->m.t[2] += job->out.vz;
        gte_SetRotMatrix_r(&job->m);
        gte_SetTransMatrix_r(&job->m);
        gte_ldv3(&job->v[0], &job->v[1], &job->v[2]);
        gte_rtpt();
        setlen(packet, 9);
        setcode(packet, 0x2C);
        if (queir_shards[k].rot.pad < 7)
            *(int *)&packet->r0 = rgbc;
        else
            *(int *)&packet->r0 = (rgbc - grey) | 0x2E000000;
        *(int *)&packet->u1 = p->uv1 | job->tpage;
        *(int *)&packet->u0 = p->uv0;
        gte_nclip();
        *(unsigned short *)&packet->u2 = p->uv2;
        *(unsigned short *)&packet->u3 = p->uv3;
        gte_stopz(&job->clip);
        if (job->clip > 0) {
            gte_stsxy3(&packet->x0, &packet->x1, &packet->x2);
            gte_ldv0_r(&job->v[3]);
            gte_rtps();
            gte_stsxy(&packet->x3);
            gte_avsz4();
            gte_stotz(&job->otz);
            addPrim(job->ot + (job->otz >> shift), packet);
            packet++;
        }
    }
    job->shard = k;
    job->packet = packet;
    return (unsigned short *)p;
}

/* Draws the model as its shards, frame frames into their flight, on the scratchpad's stack; gives back the next
 * free packet. */
void *queir_draw_shards(QueirJob *job, int frame)
{
    int *model = job->model;
    unsigned char *verts = (unsigned char *)(model + 1);
    unsigned short *list = (unsigned short *)(verts + *model);

    job->tpage = *(int *)list & 0xFFFF0000;
    job->shard = 0;
    SetSpadStack(0x1F8003FC);
    list = queir_draw_tris(job, verts, list, frame);
    queir_draw_quads(job, verts, list, frame);
    ResetSpadStack();
    return job->packet;
}

/* A spark thrown up off the boulder: 8 frames, rising and slowing, fading from 4. */
void queir_spark_task(void)
{
    QueirTask *t = (QueirTask *)&D_80162978[D_8015169C];

    queir_spark.u = t->size;
    queir_spark_matrix.m[0][0] = t->x14;
    queir_spark_matrix.m[1][1] = t->x14;
    battle_place_under_camera(&t->pos, -(t->x14 >> 4), &queir_spark_matrix);
    SetRotMatrix(&queir_spark_matrix);
    SetTransMatrix(&queir_spark_matrix);
    if (t->frame >= 4)
        queir_spark.rgbc = 0x2E808080 - (t->frame - 4) * 0x202020;
    queir_packet = battle_draw_sprite(&queir_spark, D_801517C0->ot, 12, queir_packet);
    if (D_80062D98)
        return;
    t->pos.vy += t->height;
    t->height += t->rise;
    if (++t->frame >= 8)
        t->state = -1;
}

/* The boulder over several targets: grows till 24, whole till 32, then flies apart as its shards till 74, throwing 4
 * sparks a frame till 24; the hit at 32. */
void queir_burst_task(void)
{
    QueirTask *t = (QueirTask *)&D_80162978[D_8015169C];
    QueirTask *n;
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    int i, j, first, bit;

    if (t->frame < 32) {
        rot.vx = rot.vy = rot.vz = 0;
        RotMatrix(&rot, &m);
        m.t[0] = t->pos.vx;
        m.t[1] = t->pos.vy;
        m.t[2] = t->pos.vz;
        i = (t->size << 12) / 1900;
        i = i < 0 ? 0 : i > 0x1000 ? 0x1000 : i;
        if (t->frame < 24 && !D_80062D98)
            t->size += t->x14;
        scale.vx = scale.vy = scale.vz = i;
        ScaleMatrix(&m, &scale);
        CompMatrix(&D_800FA63C.m, &m, &m);
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        DRAW->model = queir_boulder_model;
        DRAW->flags = 0;
        DRAW->uv = 0;
        DRAW->shade = 0x80;
        DRAW->tpage = 0;
        DRAW->clut = 0;
        queir_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, queir_packet);
    } else {
        JOB->model = queir_boulder_model;
        JOB->depth = 12;
        JOB->ot = D_801517C0->ot;
        JOB->packet = queir_packet;
        JOB->camera = D_800FA63C.m;
        JOB->pos = t->pos;
        queir_packet = queir_draw_shards(JOB, t->frame - 28);
    }
    if (t->frame >= 74)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame == 32) {
        for (i = 0; i < 10; i++) {
            bit = 1 << i;
            if (queir_targets & bit)
                battle_queue_target_hit(i);
        }
    }
    if (++t->frame >= 24)
        return;
    first = rand() % 4;
    for (j = 0; j < 4; j++) {
        n = (QueirTask *)&D_80162978[battle_task_start(queir_spark_task)];
        i = t->size;
        n->pos.vx = t->pos.vx + rand() % (i * 2) - i;
        n->pos.vy = t->pos.vy - rand() % (t->size >> 3);
        n->pos.vz = t->pos.vz + rand() % (i * 2) - i;
        n->size = ((first + j) & 3) << 5;
        n->x14 = rand() % 4 * 1365 + 0x800;
        n->height = n->size - 0x180 + (t->frame << 1);
        n->rise = rand() % 12 + 12 + t->frame;
        n->size += 0x80;
    }
}

/* The boulder on one target: grows over 6 frames, holds, sinks from 18 (the hit), 24 in all. */
void queir_boulder_task(void)
{
    QueirTask *t = (QueirTask *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    int i, bit;

    rot.vx = rot.vy = rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    i = (t->size << 12) / 1900;
    i = i < 0 ? 0 : i > 0x1000 ? 0x1000 : i;
    scale.vx = scale.vy = scale.vz = i;
    ScaleMatrix(&m, &scale);
    if (!D_80062D98) {
        if (t->frame < 6)
            t->size += t->x14;
        else if (t->frame >= 18)
            t->size -= t->x14;
    }
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = queir_boulder_model;
    DRAW->flags = 0;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    queir_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, queir_packet);
    if (t->frame >= 24)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame == 18) {
        for (i = 0; i < 10; i++) {
            bit = 1 << i;
            if (queir_targets & bit)
                battle_queue_target_hit(i);
        }
    }
    t->frame++;
}

/* A crack flashing open on the ground: a quad shrinking to nothing over 3 frames. */
void queir_crack_task(void)
{
    QueirTask *t = (QueirTask *)&D_80162978[D_8015169C];
    POLY_FT4 *p;
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    SVECTOR v0, v1, v2, v3;
    long z, pz, flag;
    int s;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    s = 0x1000;
    if (t->frame > 0)
        s = 0x1000 - ((t->frame - 1) << 11);
    scale.vx = s;
    scale.vy = s;
    scale.vz = s;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    v0.vx = -0xA00;
    v0.vy = 0;
    v0.vz = 0xA00;
    v1.vx = 0xA00;
    v1.vy = 0;
    v1.vz = 0xA00;
    v2.vx = -0xA00;
    v2.vy = 0;
    v2.vz = -0xA00;
    v3.vx = 0xA00;
    v3.vy = 0;
    v3.vz = -0xA00;
    p = queir_packet;
    z = RotAverage4(&v0, &v1, &v2, &v3, (long *)&p->x0, (long *)&p->x1, (long *)&p->x2, (long *)&p->x3, &pz, &flag);
    setlen(p, 9);
    setcode(p, 0x2C);
    p->tpage = 0x2D;
    p->clut = 0x7888;
    *(unsigned short *)&p->u0 = 0x8000;
    *(unsigned short *)&p->u1 = 0x8080;
    *(unsigned short *)&p->u2 = 0xFF00;
    *(int *)&p->r0 = 0x2E808080;
    *(unsigned short *)&p->u3 = 0xFF80;
    addPrim(&D_801517C0->ot[z >> 2], p);
    queir_packet = p + 1;
    if (t->frame >= 3)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

/* A ring of rock rising round the middle, turning, fading out over its last 8 frames. */
void queir_ring_task(void)
{
    QueirTask *t = (QueirTask *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    BattleDraw *d;
    int f, shade;

    rot.vx = 0;
    rot.vy = t->angle + t->turn;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = f = (t->size << 12) / 2500;
    scale.vy = t->height;
    scale.vz = f;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    d = (BattleDraw *)0x1F800000;
    d->model = t->x14 ? queir_ring_model2 : queir_ring_model;
    d->flags = 8;
    d->uv = 0;
    d->shade = shade = 0x80;
    d->tpage = 0x20;
    d->clut = 0;
    if (t->frame > t->step) {
        f = (t->frame - t->step) << 4;
        if (f > 0x80)
            f = 0x80;
        d->shade = shade - f;
    }
    queir_packet = battle_draw_part(d, D_801517C0->ot, 12, queir_packet);
    if (t->frame >= t->step + 8)
        t->state = -1;
    if (D_80062D98)
        return;
    t->angle -= 0x20;
    t->height += t->rise;
    if (t->height > 0x1000)
        t->height = 0x1000;
    t->frame++;
}

/* The several targets' sequence: four rings, three cracks round the middle, then the boulder. */
void queir_many_task(void)
{
    QueirTask *t;
    QueirTask *n;

    if (D_80062D98)
        return;
    t = (QueirTask *)&D_80162978[D_8015169C];
    switch (t->step) {
    case 0:
        if (t->frame <= 0)
            break;
        t->step++;
        n = (QueirTask *)&D_80162978[battle_task_start(queir_ring_task)];
        n->step = 23;
        n->pos = t->pos;
        n->angle = 0;
        n->turn = 0x100;
        n->size = t->size * 2;
        n->rise = 0xBA;
        n->x14 = 0;
        n->height = 0;
        n->x1A = 1;
        break;
    case 1:
        if (t->frame < 5)
            break;
        t->step++;
        n = (QueirTask *)&D_80162978[battle_task_start(queir_ring_task)];
        n->step = 25;
        n->pos = t->pos;
        n->angle = 0;
        n->turn = 0x900;
        n->size = t->size * 2;
        n->rise = 0xC3;
        n->x14 = 0;
        n->height = 0;
        n->x1A = 1;
        break;
    case 2:
        if (t->frame < 10)
            break;
        t->step++;
        n = (QueirTask *)&D_80162978[battle_task_start(queir_ring_task)];
        n->step = 26;
        n->pos = t->pos;
        n->angle = 0;
        n->turn = 0x100;
        n->size = t->size;
        n->rise = 0x111;
        n->x14 = 0;
        n->height = 0;
        n->x1A = 1;
        break;
    case 3:
        if (t->frame < 14)
            break;
        t->step++;
        n = (QueirTask *)&D_80162978[battle_task_start(queir_ring_task)];
        n->step = 27;
        n->pos = t->pos;
        n->angle = 0;
        n->turn = 0x900;
        n->size = t->size;
        n->rise = 0x13B;
        n->x14 = 0;
        n->height = 0;
        n->x1A = 1;
        break;
    case 4:
        if (t->frame < 20)
            break;
        t->step++;
        n = (QueirTask *)&D_80162978[battle_task_start(queir_crack_task)];
        n->pos.vx = t->pos.vx + t->size;
        n->pos.vy = 0;
        n->pos.vz = t->pos.vz + t->size - (t->size >> 2);
        break;
    case 5:
        if (t->frame < 26)
            break;
        t->step++;
        n = (QueirTask *)&D_80162978[battle_task_start(queir_crack_task)];
        n->pos.vx = t->pos.vx - t->size - (t->size >> 2);
        n->pos.vy = 0;
        n->pos.vz = t->pos.vz + t->size - (t->size >> 3);
        break;
    case 6:
        if (t->frame < 30)
            break;
        t->step++;
        n = (QueirTask *)&D_80162978[battle_task_start(queir_crack_task)];
        n->pos.vx = t->pos.vx + (t->size >> 1);
        n->pos.vy = 0;
        n->pos.vz = t->pos.vz - t->size - (t->size >> 3);
        break;
    case 7:
        t->step++;
        n = (QueirTask *)&D_80162978[battle_task_start(queir_burst_task)];
        n->pos = t->pos;
        n->size = 0;
        n->x14 = (t->size + 0x380) / 24;
        /* fallthrough */
    default:
        t->state = -1;
    }
    t->frame++;
}

/* The one target's sequence: two rings, then the boulder. */
void queir_one_task(void)
{
    QueirTask *t;
    QueirTask *n;

    if (D_80062D98)
        return;
    t = (QueirTask *)&D_80162978[D_8015169C];
    switch (t->step) {
    case 0:
        if (t->frame <= 0)
            break;
        t->step++;
        n = (QueirTask *)&D_80162978[battle_task_start(queir_ring_task)];
        n->step = 23;
        n->pos = t->pos;
        n->angle = 0;
        n->turn = 0x100;
        n->size = t->size;
        n->x14 = 0;
        n->height = 0;
        n->rise = 0xBA;
        n->x1A = 0;
        break;
    case 1:
        if (t->frame < 5)
            break;
        t->step++;
        n = (QueirTask *)&D_80162978[battle_task_start(queir_ring_task)];
        n->step = 26;
        n->pos = t->pos;
        n->angle = 0;
        n->turn = 0x900;
        n->size = t->size;
        n->x14 = 0;
        n->height = 0;
        n->rise = 0xC3;
        n->x1A = 0;
        break;
    case 2:
        if (t->frame < 18)
            break;
        t->step++;
        n = (QueirTask *)&D_80162978[battle_task_start(queir_boulder_task)];
        n->pos = t->pos;
        n->size = 0;
        n->x14 = t->size / 6;
        break;
    default:
        t->state = -1;
    }
    t->frame++;
}

/* Runs once: one target gets the rings and the boulder at its bone; several get them at their middle, the boulder's
 * shards made. */
void queir_begin_task(void)
{
    BattleTask *tasks;
    QueirTask *t;
    int i, n, first, bit;

    for (i = 0, n = 0; i < 10; i++) {
        bit = 1 << i;
        if (queir_targets & bit)
            if (++n == 1)
                first = i;
    }
    D_80162978[D_8015169C].t.state = -1;
    tasks = D_80162978;
    if (n == 1) {
        t = (QueirTask *)&tasks[battle_task_start(queir_one_task)];
        t->step = 0;
        battle_bone_position(first, D_801518E4[first].bone[0], &t->pos);
        t->pos.vy = 0;
        t->size = D_801518E4[first].size + 224;
        if (t->size > 1900)
            t->size = 1900;
        battle_sound(0x20, battle_pan_of_targets(queir_targets), 0x40);
    } else {
        t = (QueirTask *)&tasks[battle_task_start(queir_many_task)];
        t->step = 0;
        battle_targets_middle(queir_targets, &t->pos);
        t->size = 0x460;
        JOB->model = queir_boulder_model;
        queir_shatter(JOB);
        battle_sound(0x20, battle_pan_of_targets(queir_targets), 0xD4);
    }
}

void queir_begin(int targets)
{
    queir_flip = (int *)&D_80162978[battle_task_start(queir_flip_task)];
    battle_queue_tim(queir_texture, 0, 0, 0);
    battle_task_start(queir_begin_task);
    queir_targets = targets;
}
