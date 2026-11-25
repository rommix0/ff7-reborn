/* MAGIC/BRIZAG.BIN, Ice3: 0x801B0000-0x801B32C8, then its texture, models and tables to 0x801DAE10. On one target a
 * crystal grows in spikes, then breaks into shards that fall; on several, ice ribbons swirl over them first and the
 * crystal bursts, its shards flying out. GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* Runs calls on a stack at the top of the scratchpad, as the game does for its heavier per-frame work. */
#ifdef NATIVE
#define SetSpadStack(addr)
#define ResetSpadStack()
#else
#define SetSpadStack(addr)                                                                                             \
    __asm__ volatile("move $8, %0\nsw $29, 0($8)\naddiu $8, $8, -4\nmove $29, $8" : : "r"(addr) : "$2", "$8", "memory")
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
#define gte_nclip() gte_cmd(0x1400006)
#define gte_avsz3() gte_cmd(0x158002D)
#define gte_dpct() gte_cmd(0xF8002A)
#define gte_dpcs() gte_cmd(0x780010)
#define gte_stopz(p) (*(int *)(p) = gte_read(24))
#define gte_stotz(p) (*(int *)(p) = gte_read(7))
#define gte_stsxy3(a, b, c)                                                                                            \
    (*(unsigned int *)(a) = gte_read(12), *(unsigned int *)(b) = gte_read(13), *(unsigned int *)(c) = gte_read(14))
#define gte_ldrgb(p) gte_write(6, *(unsigned int *)(p))
#define gte_ldrgb3(a, b, c)                                                                                            \
    (gte_write(20, *(unsigned int *)(a)), gte_write(21, *(unsigned int *)(b)), gte_write(22, *(unsigned int *)(c)))
#define gte_strgb(p) (*(unsigned int *)(p) = gte_read(22))
#define gte_strgb3(a, b, c)                                                                                            \
    (*(unsigned int *)(a) = gte_read(20), *(unsigned int *)(b) = gte_read(21), *(unsigned int *)(c) = gte_read(22))
#define gte_lddp(v) gte_write(8, (v))
#define gte_SetFarColor(r, g, b)                                                                                       \
    (gte_write_ctrl(21, (r) << 4), gte_write_ctrl(22, (g) << 4), gte_write_ctrl(23, (b) << 4))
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
#define gte_nclip() __asm__ volatile("nop\nnop\n.word 0x4B400006")
#define gte_avsz3() __asm__ volatile("nop\nnop\n.word 0x4B58002D")
#define gte_dpct() __asm__ volatile("nop\nnop\n.word 0x4AF8002A")
#define gte_dpcs() __asm__ volatile("nop\nnop\n.word 0x4A780010")
#define gte_stopz(p) __asm__ volatile("swc2 $24, 0(%0)" : : "r"(p) : "memory")
#define gte_stotz(p) __asm__ volatile("swc2 $7, 0(%0)" : : "r"(p) : "memory")
#define gte_stsxy3(a, b, c)                                                                                            \
    __asm__ volatile("swc2 $12, 0(%0)\nswc2 $13, 0(%1)\nswc2 $14, 0(%2)" : : "r"(a), "r"(b), "r"(c) : "memory")
#define gte_ldrgb(p) __asm__ volatile("lwc2 $6, 0(%0)" : : "r"(p))
#define gte_ldrgb3(a, b, c)                                                                                            \
    __asm__ volatile("lwc2 $20, 0(%0)\nlwc2 $21, 0(%1)\nlwc2 $22, 0(%2)" : : "r"(a), "r"(b), "r"(c))
#define gte_strgb(p) __asm__ volatile("swc2 $22, 0(%0)" : : "r"(p) : "memory")
#define gte_strgb3(a, b, c)                                                                                            \
    __asm__ volatile("swc2 $20, 0(%0)\nswc2 $21, 0(%1)\nswc2 $22, 0(%2)" : : "r"(a), "r"(b), "r"(c) : "memory")
#define gte_lddp(v) __asm__ volatile("mtc2 %0, $8" : : "r"(v))
#define gte_SetFarColor(r, g, b)                                                                                       \
    __asm__ volatile("sll $12, %0, 4\nsll $13, %1, 4\nsll $14, %2, 4\nctc2 $12, $21\nctc2 $13, $22\nctc2 $14, $23"     \
                     :                                                                                                 \
                     : "r"(r), "r"(g), "r"(b)                                                                          \
                     : "$12", "$13", "$14")
#endif

/* libgte's colour. */
typedef struct {
    unsigned char r, g, b, cd;
} CVECTOR;

/* A crystal's task: grows spikes at its place, then the whole crystal and its break. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short pad0C[2];
    short size;
    short pad12[3];
    short burst; /* 0 its shards fall, 1 they fly out */
    short wave; /* the next wave of spikes */
} IceCrystal;

/* A spike, or the whole crystal: at pos, turned by rx, ry, pushed out along its turn by dist. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short rx, ry;
    short size;
    short pad12;
    short dist, speed; /* speed is taken off dist each frame */
    short life;
} IceSpike;

/* A ribbon: a band of quads round the targets, turned by angle, count segments long. */
typedef struct {
    short state, frame;
    short y, angle, spin;
    short count, grow, max;
    short tilt, end, fade_at, fade_len;
    short radius, height, taper;
    short colors; /* into brizag_ribbon_colors: the near and far colours of both edges */
} IceRibbon;

/* A ribbon to start on a frame: frame, then the 28 bytes of its record from y on. */
typedef struct {
    short frame, pad;
    int w[7];
} IceRibbonSeed;

/* A shard: a triangle of the crystal's model, moved on its own. Falling: pos its middle (pad the frames it waits), rot
 * its turn (pad its frames down), spin the turn's step (vy how far it has dropped, pad its pull). Bursting: pos how far
 * it has flown, rot its velocity, spin the drag on it. */
typedef struct {
    SVECTOR pos, rot, spin;
} IceShard;

/* A triangle of a model: its corners (byte offsets into the vertices) and their colours. */
typedef struct {
    unsigned short v[3], pad;
    unsigned int rgb[3];
} IceTri;

/* The scratchpad's work while a model is broken into shards. */
typedef struct {
    int *model;
    unsigned int *ot;
    int depth; /* the ordering table's, in bits */
    POLY_G3 *packet;
    int x10; /* the triangle list's header, its high half */
    int x14; /* the fall's spread when shards are made; nclip's result when drawn */
    int x18; /* the fall's extra wait */
    int otz;
    int pad20;
    int shard; /* the next */
    int fade; /* the age at which a falling shard starts to darken */
    MATRIX camera;
    MATRIX m;
    VECTOR scale;
    VECTOR a, b, n;
    SVECTOR pos;
    SVECTOR v[3];
    int padCC[2];
    SVECTOR center;
} ShardJob;

/* The scratchpad's work while a ribbon is drawn: its turns, the band's three points before and after a step's turn,
 * its edges' colours and the colours reached so far. */
typedef struct {
    SVECTOR rot, tilt;
    MATRIX m; /* the ribbon's place under the camera */
    MATRIX turn; /* one step round */
    SVECTOR a0, a, b0, b, c0, c;
    CVECTOR col[4]; /* near and far of one edge, then of the other */
    CVECTOR near, near2;
    int pad98[2];
    int otz;
    int padA4;
    VECTOR out;
} RibbonJob;

/* A POLY_G4 seen as words: its colours and corners. */
typedef struct {
    unsigned int tag;
    unsigned int rgb0;
    int xy0;
    unsigned int rgb1;
    int xy1;
    unsigned int rgb2;
    int xy2;
    unsigned int rgb3;
    int xy3;
} G4Packet;

#define RIBBON ((RibbonJob *)0x1F800000)

#define JOB ((ShardJob *)0x1F800000)
#define DRAW ((BattleDraw *)0x1F800000)

extern unsigned char brizag_texture[]; /* the texture */
extern int brizag_spike_model[]; /* a spike's model */
extern int brizag_crystal_model[]; /* the crystal's */
extern unsigned int brizag_ribbon_colors[]; /* ribbon colours */
extern IceRibbonSeed brizag_ribbon_seeds[18];
extern short brizag_sine[]; /* sine, a quarter turn */
extern short brizag_spike_rx[6], brizag_spike_ry[6]; /* a wave's spikes' turns */
extern short brizag_wave_frames[6]; /* the frames of the waves */
extern short brizag_wave_lives[6]; /* their spikes' lives */
extern short brizag_wave_rx[6], brizag_wave_ry[6]; /* the waves' turns */
extern unsigned char brizag_packets0[0xC000], brizag_packets1[0xC000]; /* the packets of this frame and the last */
extern void *brizag_packet; /* the next free packet */
extern int *brizag_flip; /* the flipping task's record */
extern unsigned int brizag_targets; /* the targets */
extern SVECTOR brizag_middle; /* the middle of the targets */
extern IceShard brizag_shards[];

/* The scene's far colour and how far it fades (the game reloads them after storing: one struct). */
extern struct {
    unsigned char r, g, b, pad;
    short fade;
} D_800F5B70;

MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
VECTOR *ApplyMatrix(MATRIX *m, SVECTOR *v0, VECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
void DpqColor(CVECTOR *v0, int p, CVECTOR *v1);
void DpqColor3(CVECTOR *v0, CVECTOR *v1, CVECTOR *v2, int p, CVECTOR *v3, CVECTOR *v4, CVECTOR *v5);
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
void battle_fade_in(int n);
void battle_fade_out(int n);

void brizag_begin(int targets);
int *brizag_make_falling(ShardJob *job, unsigned char *verts, int *tris);
int *brizag_draw_falling(ShardJob *job, unsigned char *verts, int *tris, int frame);
int *brizag_make_flying(ShardJob *job, unsigned char *verts, int *tris);
int *brizag_draw_flying(ShardJob *job, unsigned char *verts, int *tris, int frame);
void brizag_ribbon_task(void);
void brizag_rot_scale_matrix(SVECTOR *r, MATRIX *m, VECTOR *s);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void brizag_flip_task(void)
{
    brizag_packet = !D_800F8368 ? brizag_packets0 : brizag_packets1;
    if (D_80162080 < 2)
        *brizag_flip = -1;
}

/* The entry BATTLE.X calls. */
void brizag_start(int targets, int attacker)
{
    brizag_begin(targets);
}

/* Makes a shard of each triangle at its middle: the higher it is, the longer it waits to fall. */
int *brizag_make_falling(ShardJob *job, unsigned char *verts, int *tris)
{
    IceTri *p = (IceTri *)(tris + 1);
    int k = job->shard;
    int n = *tris;
    int i, x, y, z, r, spread, extra;
    SVECTOR *v;

    spread = 4840000 / job->x14;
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
        brizag_shards[k].pos.vy = y;
        y += 2200;
        y = y * y / spread;
        brizag_shards[k].pos.vx = x;
        brizag_shards[k].pos.vz = z;
        brizag_shards[k].pos.pad = y;
        brizag_shards[k].rot.vx = brizag_shards[k].rot.vy = brizag_shards[k].rot.vz = brizag_shards[k].rot.pad = 0;
        r = rand();
        if (r & 0x800)
            brizag_shards[k].spin.vx = (r & 7) * 12;
        else
            brizag_shards[k].spin.vx = -((r & 7) * 12);
        brizag_shards[k].spin.vy = 0;
        if (r & 0x204080)
            brizag_shards[k].spin.vz = (r >> 3 & 7) * 12;
        else
            brizag_shards[k].spin.vz = -((r >> 3 & 7) * 12);
        brizag_shards[k].spin.pad = -((y + extra) * ((r & 3) + 2));
        k++;
    }
    job->shard = k;
    return (int *)p;
}

/* Breaks the model into falling shards, on the scratchpad's stack. */
void brizag_shatter(ShardJob *job)
{
    int *model = job->model;
    unsigned char *verts = (unsigned char *)(model + 1);
    int *tris = (int *)(verts + *model);

    job->shard = 0;
    SetSpadStack(0x1F8003FC);
    brizag_make_falling(job, verts, tris + 2);
    ResetSpadStack();
}

/* Draws the shards falling: each turns about its middle and drops once its wait is up, fading as it ages. */
#ifdef NON_MATCHING
/* Registers: the game keeps p, &p->rgb[2], the shard's age and the packet's code byte in s5, s6, s4, s3; this C
 * in s6, s3, s5, s4. */
int *brizag_draw_falling(ShardJob *job, unsigned char *verts, int *tris, int frame)
{
    int i, dq;
    int shift = 14 - job->depth;
    int k = job->shard;
    POLY_G3 *packet = job->packet;
    int n = *tris;
    int scale = job->scale.vx;
    int fade = job->fade;
    IceTri *p = (IceTri *)(tris + 1);

    for (i = 0; i < n; i++, k++, p++) {
        if (brizag_shards[k].rot.pad < fade + 7) {
            job->center = brizag_shards[k].pos;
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
            if (brizag_shards[k].pos.pad < frame) {
                job->m.t[1] += brizag_shards[k].spin.vy;
                if (!D_80062D98) {
                    brizag_shards[k].rot.vx += brizag_shards[k].spin.vx;
                    brizag_shards[k].rot.vz += brizag_shards[k].spin.vz;
                    brizag_shards[k].spin.vy += brizag_shards[k].spin.pad;
                    brizag_shards[k].rot.pad++;
                }
            }
            brizag_rot_scale_matrix(&brizag_shards[k].rot, &job->m, &job->scale);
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
            setlen(packet, 6);
            setcode(packet, 0x30);
            if (brizag_shards[k].rot.pad <= fade)
                dq = 0;
            else
                dq = (brizag_shards[k].rot.pad - fade) * 585;
            gte_nclip();
            gte_stopz(&job->x14);
            if (job->x14 > 0) {
                gte_stsxy3(&packet->x0, &packet->x1, &packet->x2);
                gte_avsz3();
                gte_stotz(&job->otz);
                gte_ldrgb3(&p->rgb[0], &p->rgb[1], &p->rgb[2]);
                gte_ldrgb(&p->rgb[2]);
                gte_lddp(dq);
                gte_dpct();
                gte_strgb3(&packet->r0, &packet->r1, &packet->r2);
                setcode(packet, 0x32);
                addPrim(job->ot + (job->otz >> shift), packet);
                packet++;
            }
        }
    }
    job->shard = k;
    job->packet = packet;
    return (int *)p;
}
#else
INCLUDE_ASM("asm/magic/brizag/nonmatchings/brizag", brizag_draw_falling);
#endif

/* Sine of a 4096-step turn, from the quarter table. */
int brizag_sin(int a)
{
    int r;

    a &= 0xFFF;
    if (a < 0x800) {
        if (a < 0x400)
            r = brizag_sine[a];
        else
            r = brizag_sine[0x800 - a];
    } else if (a < 0xC00)
        r = -brizag_sine[a - 0x800];
    else
        r = -brizag_sine[0x1000 - a];
    return r;
}

/* Cosine, from the same table. */
int brizag_cos(int a)
{
    int r;

    a &= 0xFFF;
    if (a < 0x800) {
        if (a < 0x400)
            r = brizag_sine[0x400 - a];
        else
            r = -brizag_sine[a - 0x400];
    } else if (a < 0xC00)
        r = -brizag_sine[0xC00 - a];
    else
        r = brizag_sine[a - 0xC00];
    return r;
}

/* m = the turn r with its columns scaled by s, from the file's own sine table (RotMatrix and ScaleMatrix in one). */
void brizag_rot_scale_matrix(SVECTOR *r, MATRIX *m, VECTOR *s)
{
    int cx = brizag_cos(r->vx);
    int cy = brizag_cos(r->vy);
    int cz = brizag_cos(r->vz);
    int sx = brizag_sin(r->vx);
    int sy = brizag_sin(r->vy);
    int sz = brizag_sin(r->vz);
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

/* Draws the falling shards on the scratchpad's stack; gives back the next free packet. */
void *brizag_fall(ShardJob *job, int frame)
{
    int *model = job->model;
    unsigned char *verts = (unsigned char *)(model + 1);
    int *tris = (int *)(verts + *model);

    job->x10 = *tris & 0xFFFF0000;
    job->shard = 0;
    SetSpadStack(0x1F8003FC);
    brizag_draw_falling(job, verts, tris + 2, frame);
    ResetSpadStack();
    return job->packet;
}

/* Makes a shard of each triangle, flung out along its face's normal; the first 128 go the other way. */
int *brizag_make_flying(ShardJob *job, unsigned char *verts, int *tris)
{
    IceTri *p = (IceTri *)(tris + 1);
    int n = *tris;
    int k = job->shard;
    int i, r;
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
        OuterProduct12(&job->a, &job->b, &job->n);
        VectorNormal(&job->n, &job->n);
        brizag_shards[k].pos.vx = brizag_shards[k].pos.vy = brizag_shards[k].pos.vz = 0;
        if (i < 0x80) {
            job->n.vx = -job->n.vx;
            job->n.vy = -job->n.vy;
            job->n.vz = -job->n.vz;
        }
        r = rand() % 120 + 280;
        brizag_shards[k].rot.vx = r * job->n.vx >> 12;
        brizag_shards[k].rot.vy = r * job->n.vy >> 12;
        brizag_shards[k].rot.vz = r * job->n.vz >> 12;
        r = rand() % 12 + 9;
        brizag_shards[k].spin.vx = r * job->n.vx >> 12;
        brizag_shards[k].spin.vy = r * job->n.vy >> 12;
        brizag_shards[k].spin.vz = r * job->n.vz >> 12;
        k++;
        p++;
    }
    job->shard = k;
    return (int *)p;
}

/* Breaks the model into flying shards, on the scratchpad's stack. */
void brizag_burst(ShardJob *job)
{
    int *model = job->model;
    unsigned char *verts = (unsigned char *)(model + 1);
    int *tris = (int *)(verts + *model);

    job->shard = 0;
    SetSpadStack(0x1F8003FC);
    brizag_make_flying(job, verts, tris + 2);
    ResetSpadStack();
}

/* Draws the shards flying out, moving each by its velocity and slowing it by its drag; they darken from frame 7. */
#ifdef NON_MATCHING
/* Registers: the game gives the shards' field pointers t1-t6, p t7 and &p->rgb[2] t8; this C gives &p->rgb[2] t1,
 * so the rest shift by one. */
int *brizag_draw_flying(ShardJob *job, unsigned char *verts, int *tris, int frame)
{
    int shift = 14 - job->depth;
    int k = job->shard;
    int n = *tris;
    int dq, i, x, y, z;
    IceTri *p;
    POLY_G3 *packet;

    if (frame < 7)
        dq = 0;
    else
        dq = (frame - 6) << 9;
    p = (IceTri *)(tris + 1);
    packet = job->packet;
    for (i = 0; i < n; i++, k++, p++) {
        job->v[0] = *(SVECTOR *)(verts + p->v[0]);
        job->v[1] = *(SVECTOR *)(verts + p->v[1]);
        job->v[2] = *(SVECTOR *)(verts + p->v[2]);
        x = brizag_shards[k].pos.vx;
        y = brizag_shards[k].pos.vy;
        z = brizag_shards[k].pos.vz;
        if (!D_80062D98) {
            brizag_shards[k].pos.vx += brizag_shards[k].rot.vx;
            brizag_shards[k].pos.vy += brizag_shards[k].rot.vy;
            brizag_shards[k].pos.vz += brizag_shards[k].rot.vz;
            brizag_shards[k].rot.vx -= brizag_shards[k].spin.vx;
            brizag_shards[k].rot.vy -= brizag_shards[k].spin.vy;
            brizag_shards[k].rot.vz -= brizag_shards[k].spin.vz;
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
        gte_nclip();
        gte_stopz(&job->x14);
        if (job->x14 > 0) {
            gte_stsxy3(&packet->x0, &packet->x1, &packet->x2);
            gte_avsz3();
            gte_stotz(&job->otz);
            gte_ldrgb3(&p->rgb[0], &p->rgb[1], &p->rgb[2]);
            gte_ldrgb(&p->rgb[2]);
            gte_lddp(dq);
            gte_dpct();
            gte_strgb3(&packet->r0, &packet->r1, &packet->r2);
            setlen(packet, 6);
            setcode(packet, 0x32);
            addPrim(job->ot + (job->otz >> shift), packet);
            packet++;
        }
    }
    job->shard = k;
    job->packet = packet;
    return (int *)p;
}
#else
INCLUDE_ASM("asm/magic/brizag/nonmatchings/brizag", brizag_draw_flying);
#endif

/* Puts the model at pos under the camera, scaled, and draws its flying shards on the scratchpad's stack; gives
 * back the next free packet. */
void *brizag_fly(ShardJob *job, int frame)
{
    unsigned char *verts = (unsigned char *)job->model;
    int n = *(int *)verts;
    int *tris;

    verts += 4;
    tris = (int *)(verts + n);
    job->x10 = *tris & 0xFFFF0000;
    n = job->scale.vx;
    job->m.m[0][0] = job->m.m[1][1] = job->m.m[2][2] = n;
    job->shard = 0;
    job->m.m[0][1] = job->m.m[0][2] = job->m.m[1][0] = job->m.m[1][2] = job->m.m[2][0] = job->m.m[2][1] = 0;
    job->m.t[0] = job->pos.vx;
    job->m.t[1] = job->pos.vy;
    job->m.t[2] = job->pos.vz;
    CompMatrix(&job->camera, &job->m, &job->m);
    SetRotMatrix(&job->m);
    SetTransMatrix(&job->m);
    SetSpadStack(0x1F8003FC);
    brizag_draw_flying(job, verts, tris + 2, frame);
    ResetSpadStack();
    return job->packet;
}

/* The crystal on one target: whole for 11 frames, then its shards fall from frame 5 on. */
void brizag_crystal_falls_task(void)
{
    IceSpike *t = (IceSpike *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    short shade;
    int i, f;

    SetFarColor(0, 0, 0);
    if (t->frame < 11) {
        rot.vx = 0;
        rot.vy = 0;
        rot.vz = 0;
        RotMatrix(&rot, &m);
        m.t[0] = t->pos.vx;
        m.t[1] = t->pos.vy;
        m.t[2] = t->pos.vz;
        scale.vx = scale.vy = scale.vz = t->size;
        ScaleMatrix(&m, &scale);
        CompMatrix(&D_800FA63C.m, &m, &m);
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        if ((f = t->frame) < 8) {
            shade = 0x1000 - (f << 9);
            if (shade < 0)
                shade = 0;
        } else
            shade = 0;
        DRAW->shade = shade;
        DRAW->model = brizag_crystal_model;
        DRAW->flags = 0x88;
        DRAW->uv = 0;
        DRAW->tpage = 0x20;
        DRAW->clut = 0;
        brizag_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, brizag_packet);
    } else {
        JOB->model = brizag_crystal_model;
        JOB->depth = 12;
        JOB->fade = 3;
        JOB->ot = D_801517C0->ot;
        JOB->packet = brizag_packet;
        JOB->camera = D_800FA63C.m;
        JOB->scale.vx = JOB->scale.vy = JOB->scale.vz = t->size;
        JOB->pos = t->pos;
        brizag_packet = brizag_fall(JOB, t->frame - 5);
    }
    shade = 0x800;
    if (t->frame >= 23) {
        shade = 0x800 - (t->frame - 23) * 204;
        if (shade < 0)
            shade = 0;
    }
    if (t->frame >= 33) {
        shade = 0;
        t->state = -1;
    }
    D_800F5B70.fade = shade;
    if (D_80062D98)
        return;
    if (t->frame == 15)
        for (i = 0; i < 10; i++)
            if (brizag_targets & (1 << i))
                battle_queue_target_hit(i);
    t->frame++;
}

/* The crystal over several targets: whole for 2 frames, then it bursts. */
void brizag_crystal_bursts_task(void)
{
    IceSpike *t = (IceSpike *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    short shade;
    int i, f;

    SetFarColor(0, 0, 0);
    if (t->frame < 2) {
        rot.vx = 0;
        rot.vy = 0;
        rot.vz = 0;
        RotMatrix(&rot, &m);
        m.t[0] = t->pos.vx;
        m.t[1] = t->pos.vy;
        m.t[2] = t->pos.vz;
        scale.vx = scale.vy = scale.vz = t->size;
        ScaleMatrix(&m, &scale);
        CompMatrix(&D_800FA63C.m, &m, &m);
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        if ((f = t->frame) < 2) {
            shade = 0x1000 - (f << 11);
            if (shade < 0)
                shade = 0;
        } else
            shade = 0;
        DRAW->shade = shade;
        DRAW->model = brizag_crystal_model;
        DRAW->flags = 0x88;
        DRAW->uv = 0;
        DRAW->tpage = 0x20;
        DRAW->clut = 0;
        brizag_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, brizag_packet);
    } else {
        JOB->model = brizag_crystal_model;
        JOB->depth = 12;
        JOB->ot = D_801517C0->ot;
        JOB->packet = brizag_packet;
        JOB->camera = D_800FA63C.m;
        JOB->scale.vx = JOB->scale.vy = JOB->scale.vz = t->size;
        JOB->pos = t->pos;
        brizag_packet = brizag_fly(JOB, t->frame - 2);
    }
    shade = 0x800;
    if (t->frame >= 23) {
        shade = 0x800 - (t->frame - 23) * 204;
        if (shade < 0)
            shade = 0;
    }
    if (t->frame >= 34) {
        shade = 0;
        t->state = -1;
    }
    D_800F5B70.fade = shade;
    if (D_80062D98)
        return;
    if (t->frame == 8)
        for (i = 0; i < 10; i++)
            if (brizag_targets & (1 << i))
                battle_queue_target_hit(i);
    t->frame++;
}

/* A spike that holds: pushed out from the crystal's middle, slowing to a stop. */
void brizag_spike_task(void)
{
    IceSpike *t = (IceSpike *)&D_80162978[D_8015169C];
    SVECTOR rot, unused_v, out; /* unused_v and unused_m: the game's frame has room for them */
    MATRIX m, unused_m;
    VECTOR scale;

    rot.vx = t->rx;
    rot.vy = t->ry;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &m);
    out.vx = 0;
    out.vy = -t->dist;
    out.vz = 0;
    ApplyMatrix(&m, &out, (VECTOR *)m.t);
    m.t[0] += t->pos.vx;
    m.t[1] += t->pos.vy;
    m.t[2] += t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->size;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = brizag_spike_model;
    DRAW->flags = 8;
    DRAW->shade = 0x80;
    DRAW->uv = 0;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    brizag_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, brizag_packet);
    if (t->frame >= t->life)
        t->state = -1;
    if (D_80062D98)
        return;
    t->dist -= t->speed;
    if (t->dist < 0)
        t->dist = 0;
    t->frame++;
}

/* A spike that fades out over 6 frames once its life is up. */
void brizag_spike_fade_task(void)
{
    IceSpike *t = (IceSpike *)&D_80162978[D_8015169C];
    SVECTOR rot, unused_v, out; /* unused_v and unused_m: the game's frame has room for them */
    MATRIX m, unused_m;
    VECTOR scale;
    int shade;

    rot.vx = t->rx;
    rot.vy = t->ry;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &m);
    out.vx = 0;
    out.vy = -t->dist;
    out.vz = 0;
    ApplyMatrix(&m, &out, (VECTOR *)m.t);
    m.t[0] += t->pos.vx;
    m.t[1] += t->pos.vy;
    m.t[2] += t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->size;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = brizag_spike_model;
    DRAW->flags = 8;
    DRAW->uv = 0;
    DRAW->shade = shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    if (t->frame >= t->life)
        DRAW->shade = shade - (t->frame - t->life) * 21;
    brizag_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, brizag_packet);
    if (t->frame >= t->life + 6)
        t->state = -1;
    if (D_80062D98)
        return;
    t->dist -= t->speed;
    if (t->dist < 0)
        t->dist = 0;
    t->frame++;
}

/* Starts the waves of spikes, six each, on their frames; on 26 the whole crystal. Darkens the scene to frame 10. */
void brizag_grow_task(void)
{
    IceCrystal *t;
    IceSpike *s;
    int i, wave, size, dist;

    if (D_80062D98)
        return;
    t = (IceCrystal *)&D_80162978[D_8015169C];
    wave = t->wave;
    if (t->frame == brizag_wave_frames[wave] && wave < 6) {
        dist = t->size;
        if (dist > 1000)
            dist = 1000;
        size = (dist << 12) / 1250;
        for (i = 0; i < 6; i++) {
            if (wave < 3) {
                s = (IceSpike *)&D_80162978[battle_task_start(brizag_spike_fade_task)];
                s->dist = rand() % 2000 + 4000;
                s->life = brizag_wave_lives[wave] + (s->dist & 3);
                s->speed = s->dist / s->life;
            } else {
                s = (IceSpike *)&D_80162978[battle_task_start(brizag_spike_task)];
                s->dist = rand() % 2000 + 4000;
                s->speed = s->dist / (brizag_wave_lives[wave] + (s->dist & 3));
                s->life = 24 - brizag_wave_frames[wave];
            }
            s->pos = t->pos;
            s->rx = brizag_spike_rx[i] + brizag_wave_rx[wave];
            s->ry = brizag_spike_ry[i] + brizag_wave_ry[wave];
            s->size = size;
        }
        t->wave = ++wave;
    }
    if (t->frame == 24)
        battle_fade_in(1);
    else if (t->frame == 26) {
        battle_fade_out(4);
        s = (IceSpike *)&D_80162978[battle_task_start(t->burst ? brizag_crystal_bursts_task : brizag_crystal_falls_task)];
        s->pos = t->pos;
        s->size = (t->size << 12) / 1000;
        t->state = -1;
    }
    if (!t->burst) {
        if (t->frame < 10) {
            D_800F5B70.r = D_800F5B70.g = D_800F5B70.b = 0;
            D_800F5B70.fade = t->frame * 204;
        } else
            D_800F5B70.fade = 0x800;
    }
    t->frame++;
}

/* A ribbon: count segments of two quads each, swept round by the tilt from a band of height x radius, its edges
 * shaded from their near colours to their far ones along it; it fades in over 6 frames and out from fade_at. */
#ifdef NON_MATCHING
/* The loop's registers: the game keeps &q[1].xy0 and &q[1].xy1 in registers of their own and spills four of the
 * points' pointers; this C does neither (10 instructions short). */
void brizag_ribbon_task(void)
{
    RibbonJob *r = RIBBON;
    G4Packet *q = brizag_packet;
    IceRibbon *t = (IceRibbon *)&D_80162978[D_8015169C];
    int j, n, half, dq;

    r->rot.vx = 0;
    r->rot.vy = t->angle;
    r->rot.vz = 0;
    RotMatrix(&r->rot, &r->m);
    r->m.t[0] = brizag_middle.vx;
    r->m.t[1] = t->y;
    r->m.t[2] = brizag_middle.vz;
    CompMatrix(&D_800FA63C.m, &r->m, &r->m);
    r->tilt.vx = 0;
    r->tilt.vy = t->tilt;
    r->tilt.vz = 0;
    RotMatrix(&r->tilt, &r->turn);
    r->a.vx = t->radius;
    r->a.vy = 0;
    r->a.vz = 0;
    r->b.vx = t->radius - t->taper - t->taper;
    r->b.vy = -t->height;
    r->b.vz = 0;
    r->c.vx = t->radius - t->taper;
    r->c.vy = t->height;
    r->c.vz = 0;
    *(unsigned int *)&r->col[0] = brizag_ribbon_colors[t->colors];
    *(unsigned int *)&r->col[1] = brizag_ribbon_colors[t->colors + 1];
    *(unsigned int *)&r->col[2] = brizag_ribbon_colors[t->colors + 2];
    *(unsigned int *)&r->col[3] = brizag_ribbon_colors[t->colors + 3];
    if (t->frame >= t->fade_at) {
        dq = 0x1000 / t->fade_len * (t->frame - t->fade_at);
        SetFarColor(0, 0, 0);
        DpqColor3(&r->col[0], &r->col[1], &r->col[2], dq, &r->col[0], &r->col[1], &r->col[2]);
        DpqColor(&r->col[3], dq, &r->col[3]);
    } else if (t->frame < 6) {
        dq = 0x1000 - t->frame * 682;
        SetFarColor(0, 0, 0);
        DpqColor3(&r->col[0], &r->col[1], &r->col[2], dq, &r->col[0], &r->col[1], &r->col[2]);
        DpqColor(&r->col[3], dq, &r->col[3]);
    }
    r->near = r->col[0];
    r->near2 = r->col[2];
    n = t->count;
    half = n / 2;
    gte_SetTransMatrix_r(&r->m);
    for (j = 0; j < n; j++) {
        r->a0 = r->a;
        gte_SetRotMatrix_r(&r->turn);
        gte_ldv0_r(&r->a0);
        gte_rtv0();
        r->b0 = r->b;
        gte_stlvnl_r(&r->out);
        gte_ldv0_r(&r->b0);
        gte_rtv0();
        r->a.vx = r->out.vx;
        r->a.vy = r->out.vy;
        r->a.vz = r->out.vz;
        r->c0 = r->c;
        gte_stlvnl_r(&r->out);
        gte_ldv0_r(&r->c0);
        gte_rtv0();
        r->b.vx = r->out.vx;
        r->b.vy = r->out.vy;
        r->b.vz = r->out.vz;
        gte_stlvnl_r(&r->out);
        r->c.vx = r->out.vx;
        r->c.vy = r->out.vy;
        r->c.vz = r->out.vz;
        gte_SetRotMatrix_r(&r->m);
        gte_ldv3(&r->a0, &r->a, &r->c);
        gte_rtpt();
        dq = ((j < half ? j + 1 : n - j) << 12) / half;
        gte_stsxy3(&q[1].xy0, &q[1].xy1, &q[1].xy3);
        gte_ldv3(&r->b0, &r->b, &r->c0);
        gte_rtpt();
        setlen(&q[0], 8);
        setlen(&q[1], 8);
        ((unsigned char *)&q[0])[7] = 0x38;
        ((unsigned char *)&q[1])[7] = 0x38;
        q[0].xy2 = q[1].xy0;
        q[0].xy3 = q[1].xy1;
        gte_stsxy3(&q[0].xy0, &q[0].xy1, &q[1].xy2);
        gte_avsz3();
        gte_stotz(&r->otz);
        gte_SetFarColor(r->col[1].r, r->col[1].g, r->col[1].b);
        gte_ldrgb(&r->col[0]);
        gte_lddp(dq);
        gte_dpcs();
        q[0].rgb0 = *(unsigned int *)&r->near | 0x3A000000;
        q[0].rgb2 = *(unsigned int *)&r->near2;
        q[1].rgb0 = *(unsigned int *)&r->near2 | 0x3A000000;
        q[1].rgb2 = *(unsigned int *)&r->near;
        gte_strgb(&r->near);
        gte_SetFarColor(r->col[3].r, r->col[3].g, r->col[3].b);
        gte_ldrgb(&r->col[2]);
        gte_dpcs();
        q[0].rgb1 = *(unsigned int *)&r->near;
        q[1].rgb3 = *(unsigned int *)&r->near;
        gte_strgb(&r->near2);
        q[0].rgb3 = *(unsigned int *)&r->near2;
        q[1].rgb1 = *(unsigned int *)&r->near2;
        addPrim(&D_801517C0->ot[r->otz >> 2], &q[0]);
        addPrim(&D_801517C0->ot[r->otz >> 2], &q[1]);
        q += 2;
    }
    brizag_packet = q;
    if (t->frame >= t->end)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->count >= t->max)
        t->angle += t->spin;
    t->count += t->grow;
    t->count = t->count < 2 ? 2 : t->count > t->max ? t->max : t->count;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/brizag/nonmatchings/brizag", brizag_ribbon_task);
#endif

/* Over several targets: starts the ribbons on their frames, the crystal on 20; darkens the scene to frame 10. */
void brizag_storm_task(void)
{
    IceCrystal *t;
    IceCrystal *c;
    int *w;
    int i;

    if (D_80062D98)
        return;
    t = (IceCrystal *)&D_80162978[D_8015169C];
    if (t->frame < 4)
        for (i = 0; i < 18; i++)
            if (t->frame == brizag_ribbon_seeds[i].frame) {
                w = (int *)&D_80162978[battle_task_start(brizag_ribbon_task)];
                w[1] = ((int *)&brizag_ribbon_seeds[i])[1];
                w[2] = ((int *)&brizag_ribbon_seeds[i])[2];
                w[3] = ((int *)&brizag_ribbon_seeds[i])[3];
                w[4] = ((int *)&brizag_ribbon_seeds[i])[4];
                w[5] = ((int *)&brizag_ribbon_seeds[i])[5];
                w[6] = ((int *)&brizag_ribbon_seeds[i])[6];
                w[7] = ((int *)&brizag_ribbon_seeds[i])[7];
            }
    if (t->frame == 20) {
        c = (IceCrystal *)&D_80162978[battle_task_start(brizag_grow_task)];
        c->pos = t->pos;
        c->size = t->size;
        c->burst = 1;
        c->wave = 0;
        battle_sound(0x28, battle_pan_of_targets(brizag_targets), 0x79);
    }
    if (t->frame < 10) {
        D_800F5B70.r = D_800F5B70.g = D_800F5B70.b = 0;
        D_800F5B70.fade = t->frame * 204;
    } else
        D_800F5B70.fade = 0x800;
    if (t->frame >= 50)
        t->state = -1;
    t->frame++;
}

/* Runs once: one target gets the crystal at its bone and its shards made to fall; several get the ribbons and
 * the crystal over their middle, its shards made to fly. */
void brizag_begin_task(void)
{
    BattleTask *tasks;
    IceCrystal *t;
    int i, n, first;

    for (i = 0, n = 0; i < 10; i++)
        if (brizag_targets & (1 << i))
            if (++n == 1)
                first = i;
    D_80162978[D_8015169C].t.state = -1;
    tasks = D_80162978;
    JOB->model = brizag_crystal_model;
    JOB->x14 = 10;
    JOB->x18 = 12;
    if (n == 1) {
        t = (IceCrystal *)&tasks[battle_task_start(brizag_grow_task)];
        battle_bone_position(first, D_801518E4[first].bone[0], &t->pos);
        t->size = D_801518E4[first].size + 0x100;
        if (t->size > 0x66C)
            t->size = 0x66C;
        t->wave = 0;
        t->burst = 0;
        brizag_shatter(JOB);
        battle_sound(0x20, battle_pan_of_targets(brizag_targets), 0x79);
    } else {
        t = (IceCrystal *)&tasks[battle_task_start(brizag_storm_task)];
        battle_targets_middle(brizag_targets, &t->pos);
        t->pos.vy = -0x500;
        t->size = 0x700;
        brizag_middle = t->pos;
        brizag_burst(JOB);
        battle_sound(0x29, battle_pan_of_targets(brizag_targets), 0xA3);
    }
}

/* Starts the packet flipping, queues the texture and starts the effect's first task. */
void brizag_begin(int targets)
{
    brizag_flip = (int *)&D_80162978[battle_task_start(brizag_flip_task)];
    battle_queue_tim(brizag_texture, 0, 0, 0);
    battle_task_start(brizag_begin_task);
    brizag_targets = targets;
}
