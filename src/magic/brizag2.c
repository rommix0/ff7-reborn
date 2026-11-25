/* MAGIC/BRIZAG2.BIN, Ice3 over several targets: 0x801B0000-0x801B5938, then its texture, models, tables and packet
 * buffers to 0x801EF65C. Ice ribbons swirl over the targets' middle while the scene darkens, a ring grows round them
 * and waves of spikes grow out; the ring breaks into shards, a burst rises and breaks, a lying crystal fades and snow
 * flies out; sounds 0xA3 and 0x1DF. The line, plane and sparkle functions are left from shared code: nothing here uses
 * them. GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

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

/* libgte's inline macros as this file has them: straight from pointers' registers, single GTE moves and commands;
 * the NATIVE forms run them on the PC's GTE. */
#ifdef NATIVE
unsigned int gte_read_ctrl(int reg);
#define gte_SetRotMatrix_r(r) gte_SetRotMatrix(r)
#define gte_SetTransMatrix_r(r) gte_SetTransMatrix(r)
#define gte_ldv0_r(v) gte_ldv0(v)
#define gte_stlvnl_r(v) gte_stlvnl(v)
#define gte_ldv3(a, b, c)                                                                                              \
    (gte_ldv0(a), gte_write(2, ((unsigned int *)(b))[0]), gte_write(3, ((unsigned int *)(b))[1]),                      \
     gte_write(4, ((unsigned int *)(c))[0]), gte_write(5, ((unsigned int *)(c))[1]))
#define gte_rtpt() gte_cmd(0x280030)
#define gte_rtps() gte_cmd(0x180001)
#define gte_nclip() gte_cmd(0x1400006)
#define gte_avsz3() gte_cmd(0x158002D)
#define gte_avsz4() gte_cmd(0x168002E)
#define gte_dpcs() gte_cmd(0x780010)
#define gte_dpct() gte_cmd(0xF8002A)
#define gte_stopz(p) (*(int *)(p) = gte_read(24))
#define gte_stotz(p) (*(int *)(p) = gte_read(7))
#define gte_stsxy(p) (*(int *)(p) = gte_read(14))
#define gte_stsxy3(a, b, c) (*(int *)(a) = gte_read(12), *(int *)(b) = gte_read(13), *(int *)(c) = gte_read(14))
#define gte_ldrgb(p) gte_write(6, *(unsigned int *)(p))
#define gte_ldrgb3(a, b, c)                                                                                            \
    (gte_write(20, *(unsigned int *)(a)), gte_write(21, *(unsigned int *)(b)), gte_write(22, *(unsigned int *)(c)),    \
     gte_write(6, *(unsigned int *)(c)))
#define gte_lddp(v) gte_write(8, (v))
#define gte_strgb(p) (*(unsigned int *)(p) = gte_read(22))
#define gte_strgb3(a, b, c)                                                                                            \
    (*(unsigned int *)(a) = gte_read(20), *(unsigned int *)(b) = gte_read(21), *(unsigned int *)(c) = gte_read(22))
#define gte_stflg(p) (*(int *)(p) = gte_read_ctrl(31))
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
#define gte_stlvnl_r(v) __asm__ volatile("swc2 $25, 0(%0)\nswc2 $26, 4(%0)\nswc2 $27, 8(%0)" : : "r"(v) : "memory")
#define gte_ldv3(a, b, c)                                                                                              \
    __asm__ volatile("lwc2 $0, 0(%0)\nlwc2 $1, 4(%0)\nlwc2 $2, 0(%1)\nlwc2 $3, 4(%1)\nlwc2 $4, 0(%2)\nlwc2 $5, 4(%2)" \
                     :                                                                                                 \
                     : "r"(a), "r"(b), "r"(c))
#define gte_rtpt() __asm__ volatile("nop\nnop\n.word 0x4A280030")
#define gte_rtps() __asm__ volatile("nop\nnop\n.word 0x4A180001")
#define gte_nclip() __asm__ volatile("nop\nnop\n.word 0x4B400006")
#define gte_avsz3() __asm__ volatile("nop\nnop\n.word 0x4B58002D")
#define gte_avsz4() __asm__ volatile("nop\nnop\n.word 0x4B68002E")
#define gte_dpcs() __asm__ volatile("nop\nnop\n.word 0x4A780010")
#define gte_dpct() __asm__ volatile("nop\nnop\n.word 0x4AF8002A")
#define gte_stopz(p) __asm__ volatile("swc2 $24, 0(%0)" : : "r"(p) : "memory")
#define gte_stotz(p) __asm__ volatile("swc2 $7, 0(%0)" : : "r"(p) : "memory")
#define gte_stsxy(p) __asm__ volatile("swc2 $14, 0(%0)" : : "r"(p) : "memory")
#define gte_stsxy3(a, b, c)                                                                                            \
    __asm__ volatile("swc2 $12, 0(%0)\nswc2 $13, 0(%1)\nswc2 $14, 0(%2)" : : "r"(a), "r"(b), "r"(c) : "memory")
#define gte_ldrgb(p) __asm__ volatile("lwc2 $6, 0(%0)" : : "r"(p))
#define gte_ldrgb3(a, b, c)                                                                                            \
    __asm__ volatile("lwc2 $20, 0(%0)\nlwc2 $21, 0(%1)\nlwc2 $22, 0(%2)\nlwc2 $6, 0(%2)" : : "r"(a), "r"(b), "r"(c))
#define gte_lddp(v) __asm__ volatile("mtc2 %0, $8" : : "r"(v))
#define gte_strgb(p) __asm__ volatile("swc2 $22, 0(%0)" : : "r"(p) : "memory")
#define gte_strgb3(a, b, c)                                                                                            \
    __asm__ volatile("swc2 $20, 0(%0)\nswc2 $21, 0(%1)\nswc2 $22, 0(%2)" : : "r"(a), "r"(b), "r"(c) : "memory")
#define gte_stflg(p) __asm__ volatile("cfc2 $12, $31\nnop\nsw $12, 0(%0)" : : "r"(p) : "$12", "memory")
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

/* A model's polygons as the drawers read them: corners (byte offsets into the vertices), then for the textured ones
 * the texture's corners (the first with the CLUT, the second gets the page) and the grey (low byte) and code bits (high);
 * for the shaded ones each corner's colour, the first's cd the code bits. */
typedef struct {
    unsigned short v[3];
    unsigned short shade;
    unsigned int uv0;
    unsigned short uv1, uv2;
} G2TexTri;
typedef struct {
    unsigned short v[4];
    unsigned int uv0;
    unsigned short uv1, uv2, uv3;
    unsigned short shade;
} G2TexQuad;
typedef struct {
    unsigned short v[3], pad;
    unsigned int c[3];
} G2Tri;
typedef struct {
    unsigned short v[4];
    unsigned int c[4];
} G2Quad;

/* libgpu's two-colour line. */
typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char r1, g1, b1, p1;
    short x1, y1;
} LINE_G2;

/* A shard: one polygon of a model, flying off on its own. */
typedef struct {
    SVECTOR pos; /* its middle */
    SVECTOR rot; /* pad: set once it's off screen */
    SVECTOR spin; /* vx and vz */
    SVECTOR move; /* from pos */
    SVECTOR vel; /* pad: the fall's pull, growing */
} G2Shard;

/* The scratchpad's work while a model is drawn or broken into shards. */
typedef struct {
    unsigned int *model; /* a part: its vertices' size, the vertices, then four polygon lists */
    unsigned int *ot;
    int depth; /* the ordering table's, in bits */
    unsigned int *packet;
    int x10;
    unsigned int tpage; /* the first list's page, in the high half */
    int opz; /* nclip's */
    int pad1C;
    int otz;
    int flag; /* the GTE's */
    unsigned int rgb;
    G2Shard *shard; /* the next */
    int pad30;
    MATRIX m; /* the model's on screen */
    MATRIX shard_m;
    int pad74[4];
    VECTOR dir; /* a shard's from the middle */
    int pad94[8];
    SVECTOR center; /* the shards fly from */
    SVECTOR v[4]; /* a polygon's corners, from the shard's middle */
    SVECTOR shard_pos;
} G2Model;

/* The effect's own task: the ribbons, the spikes, the crystal and the snow, each on its frame. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short pad0C[2];
    short size;
    short pad12[4];
    short wave; /* the next wave of spikes */
    short pad1C[2];
} G2Main;

/* A ribbon: a band of quad pairs round the targets' middle, turned by angle, count segments long, each segment turned on
 * from the last by tilt; its three edges radius out, the inner ones taper in and height up and down. */
typedef struct {
    short state, frame;
    short y, angle, spin;
    short count, grow, max; /* count grows by grow to max, then the band spins */
    short tilt, end, fade_at, fade_len;
    short radius, height, taper;
    short colors; /* into brizag2_ribbon_colors: both edges' near and far colours */
} G2Ribbon;

/* The scratchpad's work while a ribbon is drawn: its turn and place, its edges' points before and after a
 * segment's turn, the near and far colours and the faded ones. */
typedef struct {
    SVECTOR last, now;
} G2Edge;
typedef struct {
    SVECTOR turn, tilt;
    MATRIX m, tilt_m;
    G2Edge edge[3]; /* the outer, then the inner ones below and above */
    struct {
        CVECTOR near, far;
    } col[2]; /* the inner edges' colours, then the outer's */
    CVECTOR rgb[2];
    int pad98[2];
    int otz;
    int padA4;
    VECTOR v;
} G2RibbonWork;

/* A ribbon to start on a frame: frame, then the 28 bytes of its record from +4 on. */
typedef struct {
    short frame, pad;
    int w[7];
} G2RibbonSeed;

/* A spike: at pos, turned by rx, ry, pushed out along its turn by dist. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short rx, ry;
    short size;
    short pad12;
    short dist, speed; /* speed is taken off dist each frame */
    short life;
} G2Spike;

/* The crystal, the ring or the burst: a model at pos, scaled by size, which grows by grow. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short pad0C[2];
    short size, grow;
    short lift, lift_step; /* the burst's rise */
} G2Ring;

/* A snowflake: flies along dir at speed, turned to face it. */
typedef struct {
    short state, frame;
    short x, y, z;
    short padA;
    VECTOR dir;
    short size, speed;
} G2Flake;

/* The snow's sparkles: a ring buffer of 222. */
typedef struct {
    short x, y, z, size;
    short dx, dy, dz, rise;
} G2Sparkle;

/* A sparkle task's record: which of the ring buffer it starts at. */
typedef struct {
    short state, frame;
    short pad4[11];
    short first;
} G2Sparkles;

/* A sprite as battle_draw_sprite draws it: corner, texture, colour and code, page and CLUT. */
typedef struct {
    unsigned int xy, uvwh;
    unsigned char r, g, b, code;
    unsigned int tpage_clut;
} G2Sprite;

/* A flipbook as battle_draw_sprite_set draws it. */
typedef struct {
    unsigned char *data;
    unsigned int rgbc;
    unsigned short frame, clut;
} G2SpriteSet;

#define MODEL ((G2Model *)0x1F800000)
#define RIBBON ((G2RibbonWork *)0x1F800000)
#define DRAW ((BattleDraw *)0x1F800000)
#define FLAKE_M ((MATRIX *)0x1F800054)
#define FLAKE_SCALE ((VECTOR *)0x1F800074)
#define FLAKE_DIR ((VECTOR *)0x1F800084)
#define FLAKE_AXIS ((VECTOR *)0x1F800094)

extern unsigned char brizag2_texture[]; /* the texture */
extern unsigned int brizag2_spike_model[]; /* a spike's model */
extern unsigned int brizag2_burst_model[]; /* the burst's */
extern unsigned int brizag2_ring_model[]; /* the ring's */
extern unsigned int brizag2_crystal_model[]; /* the crystal's */
extern int brizag2_ribbon_colors[]; /* ribbon colours, four a ribbon */
extern G2RibbonSeed brizag2_ribbon_seeds[18];
extern G2Sprite brizag2_trail_sprites[];
extern int brizag2_trail_dots[30]; /* a trail's sprites: which of brizag2_trail_sprites, how far along (0x1000 all the way), size */
extern VECTOR brizag2_up; /* up */
extern G2SpriteSet brizag2_rise_sprites, brizag2_flake_sprites, brizag2_drift_sprites;
extern short brizag2_spike_rx[6], brizag2_spike_ry[6]; /* a wave's spikes' turns */
extern short brizag2_wave_frames[6]; /* the frames of the waves */
extern short brizag2_wave_lives[6]; /* their spikes' lives */
extern short brizag2_wave_rx[6], brizag2_wave_ry[6]; /* the waves' turns */
extern unsigned char brizag2_packets0[0x8800], brizag2_packets1[0x8800]; /* the packets of this frame and the last */
extern unsigned int *brizag2_packet; /* the next free packet */
extern int *brizag2_flip; /* the flipping task's record */
extern int brizag2_targets; /* the targets */
extern SVECTOR brizag2_middle; /* the middle of the targets */
extern int brizag2_unused;
extern G2Shard brizag2_burst_shards[], brizag2_ring_shards[]; /* the burst's and the ring's shards */
extern G2Sparkle brizag2_sparkles[222];
extern unsigned short D_800D3544[2]; /* counts of polygons drawn */
extern short D_80158D00, D_80158D04; /* the camera's x and z */
extern struct {
    unsigned char r, g, b; /* the scene's darkening colour */
} D_800F5B70;
extern struct {
    short v; /* how dark the scene is */
} D_800F5B74;

MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
VECTOR *ApplyMatrix(MATRIX *m, SVECTOR *v0, VECTOR *v1);
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
int SquareRoot0(int a);
int SquareRoot12(int a);
int ratan2(int y, int x);
int rsin(int a);
int rcos(int a);
int rand(void);
int RotTransPers(SVECTOR *v0, long *sxy, long *p, long *flag);
void DpqColor(CVECTOR *v0, int p, CVECTOR *v1);
void DpqColor3(CVECTOR *v0, CVECTOR *v1, CVECTOR *v2, int p, CVECTOR *v3, CVECTOR *v4, CVECTOR *v5);
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite(G2Sprite *s, unsigned int *ot, int shift, POLY_FT4 *p);
POLY_FT4 *battle_draw_sprite_set(G2SpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_fade_in(int n);
void battle_fade_out(int n);

void brizag2_begin_task(void);
void brizag2_axis_matrix(int angle, MATRIX *m, VECTOR *axis);
void brizag2_trail(SVECTOR *a, SVECTOR *b, unsigned char shade);
void brizag2_sparkles_rise_task(void);
void brizag2_begin(int targets, int arg);
unsigned short *brizag2_draw_ft3(G2Model *m, unsigned char *verts, unsigned short *p, int dp);
unsigned short *brizag2_draw_ft4(G2Model *m, unsigned char *verts, unsigned short *p, int dp);
unsigned short *brizag2_draw_g3(G2Model *m, unsigned char *verts, unsigned short *p, int dp);
unsigned short *brizag2_draw_g4(G2Model *m, unsigned char *verts, unsigned short *p, int dp);
unsigned short *brizag2_draw_shards_ft3(G2Model *m, unsigned char *verts, unsigned short *p, int dp);
unsigned short *brizag2_draw_shards_ft4(G2Model *m, unsigned char *verts, unsigned short *p, int dp);
unsigned short *brizag2_draw_shards_g3(G2Model *m, unsigned char *verts, unsigned short *p, int dp);
unsigned short *brizag2_draw_shards_g4(G2Model *m, unsigned char *verts, unsigned short *p, int dp);
void brizag2_ribbon_task(void);
void brizag2_main_task(void);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void brizag2_flip_task(void)
{
    brizag2_packet = (unsigned int *)(!D_800F8368 ? brizag2_packets0 : brizag2_packets1);
    if (D_80162080 < 2)
        *brizag2_flip = -1;
}

void brizag2_start(int targets, int arg)
{
    brizag2_begin(targets, arg);
}

/* The turn from a to b: their cross product, normalised into axis, and the angle between them. */
int brizag2_turn_between(VECTOR *a, VECTOR *b, VECTOR *axis)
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
/* Register allocation only: x and the constant 0x1000 swap t4 and t5. */
void brizag2_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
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
INCLUDE_ASM("asm/magic/brizag2/nonmatchings/brizag2", brizag2_axis_matrix);
#endif

/* Moves p onto the plane through o with normal n. */
void brizag2_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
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
short brizag2_plane_drop(SVECTOR *a, SVECTOR *b, VECTOR *n)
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

/* Draws a model's textured triangles, shaded by their grey and faded toward the far colour by dp. */
unsigned short *brizag2_draw_ft3(G2Model *m, unsigned char *verts, unsigned short *list, int dp)
{
    G2TexTri *t = (G2TexTri *)(list + 2);
    int count = list[0];
    POLY_FT3 *poly = (POLY_FT3 *)m->packet;
    int shift = 14 - m->depth;
    int i, grey;

    for (i = 0; i < count; i++, t++) {
        m->v[0] = *(SVECTOR *)(verts + t->v[0]);
        m->v[1] = *(SVECTOR *)(verts + t->v[1]);
        m->v[2] = *(SVECTOR *)(verts + t->v[2]);
        gte_ldv3(&m->v[0], &m->v[1], &m->v[2]);
        gte_rtpt();
        setlen(poly, 7);
        *(unsigned int *)&poly->u1 = t->uv1 | m->tpage;
        *(unsigned int *)&poly->u0 = t->uv0;
        gte_nclip();
        *(unsigned short *)&poly->u2 = t->uv2;
        gte_stopz(&m->opz);
        if (m->opz <= 0)
            continue;
        gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
        gte_avsz3();
        gte_stotz(&m->otz);
        grey = t->shade & 0xFF;
        m->rgb = grey << 16 | grey << 8 | grey;
        gte_ldrgb(&m->rgb);
        gte_lddp(dp);
        gte_dpcs();
        gte_strgb(&poly->r0);
        poly->code = t->shade >> 8 | 0x24;
        addPrim(m->ot + (m->otz >> shift), poly);
        poly++;
    }
    m->packet = (unsigned int *)poly;
    return (unsigned short *)t;
}

/* The same for the textured quads. */
unsigned short *brizag2_draw_ft4(G2Model *m, unsigned char *verts, unsigned short *list, int dp)
{
    G2TexQuad *t = (G2TexQuad *)(list + 2);
    int count = list[0];
    POLY_FT4 *poly = (POLY_FT4 *)m->packet;
    int shift = 14 - m->depth;
    int i, grey;

    for (i = 0; i < count; i++, t++) {
        m->v[0] = *(SVECTOR *)(verts + t->v[0]);
        m->v[1] = *(SVECTOR *)(verts + t->v[1]);
        m->v[2] = *(SVECTOR *)(verts + t->v[2]);
        m->v[3] = *(SVECTOR *)(verts + t->v[3]);
        gte_ldv3(&m->v[0], &m->v[1], &m->v[2]);
        gte_rtpt();
        setlen(poly, 9);
        *(unsigned int *)&poly->u1 = t->uv1 | m->tpage;
        *(unsigned int *)&poly->u0 = t->uv0;
        gte_nclip();
        *(unsigned short *)&poly->u2 = t->uv2;
        *(unsigned short *)&poly->u3 = t->uv3;
        gte_stopz(&m->opz);
        if (m->opz <= 0)
            continue;
        gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
        gte_ldv0_r(&m->v[3]);
        gte_rtps();
        gte_stsxy(&poly->x3);
        gte_avsz4();
        gte_stotz(&m->otz);
        grey = t->shade & 0xFF;
        m->rgb = grey << 16 | grey << 8 | grey;
        gte_ldrgb(&m->rgb);
        gte_lddp(dp);
        gte_dpcs();
        gte_strgb(&poly->r0);
        poly->code = t->shade >> 8 | 0x2C;
        addPrim(m->ot + (m->otz >> shift), poly);
        poly++;
    }
    m->packet = (unsigned int *)poly;
    return (unsigned short *)t;
}

/* The same for the shaded triangles, their corners' colours faded. */
unsigned short *brizag2_draw_g3(G2Model *m, unsigned char *verts, unsigned short *list, int dp)
{
    G2Tri *t = (G2Tri *)(list + 2);
    int count = *(int *)list;
    POLY_G3 *poly = (POLY_G3 *)m->packet;
    int shift = 14 - m->depth;
    int i;

    for (i = 0; i < count; i++, t++) {
        m->v[0] = *(SVECTOR *)(verts + t->v[0]);
        m->v[1] = *(SVECTOR *)(verts + t->v[1]);
        m->v[2] = *(SVECTOR *)(verts + t->v[2]);
        gte_ldv3(&m->v[0], &m->v[1], &m->v[2]);
        gte_rtpt();
        gte_nclip();
        gte_stopz(&m->opz);
        if (m->opz <= 0)
            continue;
        gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
        gte_avsz3();
        gte_stotz(&m->otz);
        gte_ldrgb3(&t->c[0], &t->c[1], &t->c[2]);
        gte_lddp(dp);
        gte_dpct();
        gte_strgb3(&poly->r0, &poly->r1, &poly->r2);
        setlen(poly, 6);
        poly->code = t->c[0] >> 24 | 0x30;
        addPrim(m->ot + (m->otz >> shift), poly);
        poly++;
    }
    m->packet = (unsigned int *)poly;
    return (unsigned short *)t;
}

/* The same for the shaded quads. */
unsigned short *brizag2_draw_g4(G2Model *m, unsigned char *verts, unsigned short *list, int dp)
{
    G2Quad *t = (G2Quad *)(list + 2);
    int count = list[0];
    POLY_G4 *poly = (POLY_G4 *)m->packet;
    int shift = 14 - m->depth;
    int i;

    for (i = 0; i < count; i++, t++) {
        m->v[0] = *(SVECTOR *)(verts + t->v[0]);
        m->v[1] = *(SVECTOR *)(verts + t->v[1]);
        m->v[2] = *(SVECTOR *)(verts + t->v[2]);
        m->v[3] = *(SVECTOR *)(verts + t->v[3]);
        gte_ldv3(&m->v[0], &m->v[1], &m->v[2]);
        gte_rtpt();
        gte_nclip();
        gte_stopz(&m->opz);
        if (m->opz <= 0)
            continue;
        gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
        gte_ldv0_r(&m->v[3]);
        gte_rtps();
        gte_stsxy(&poly->x3);
        gte_avsz4();
        gte_stotz(&m->otz);
        gte_ldrgb3(&t->c[0], &t->c[1], &t->c[2]);
        gte_lddp(dp);
        gte_dpct();
        gte_strgb3(&poly->r0, &poly->r1, &poly->r2);
        gte_ldrgb(&t->c[3]);
        gte_lddp(dp);
        gte_dpcs();
        gte_strgb(&poly->r3);
        setlen(poly, 8);
        poly->code = t->c[0] >> 24 | 0x38;
        addPrim(m->ot + (m->otz >> shift), poly);
        poly++;
    }
    m->packet = (unsigned int *)poly;
    return (unsigned short *)t;
}

/* Draws a model whole, its four lists on the scratchpad's stack; dp fades it to the far colour. */
unsigned int *brizag2_draw_model(G2Model *m, int dp)
{
    unsigned char *verts = (unsigned char *)(m->model + 1);
    unsigned short *p = (unsigned short *)(verts + m->model[0]);

    m->tpage = *(unsigned int *)p & 0xFFFF0000;
    SetSpadStack(0x1F8003FC);
    p = brizag2_draw_ft3(m, verts, p, dp);
    p = brizag2_draw_ft4(m, verts, p, dp);
    p = brizag2_draw_g3(m, verts, p, dp);
    brizag2_draw_g4(m, verts, p, dp);
    ResetSpadStack();
    return m->packet;
}

/* Makes a shard of each textured triangle: at its middle, spinning at random, flying out from the centre. */
unsigned short *brizag2_shatter_ft3(G2Model *m, unsigned char *verts, unsigned short *list)
{
    unsigned short *p = list + 2;
    int count = list[0];
    G2Shard *s = m->shard;
    SVECTOR *v;
    int i, x, y, z, r, speed;

    for (i = 0; i < count; i++, p += 8, s++) {
        v = (SVECTOR *)(verts + p[0]);
        x = v->vx;
        y = v->vy;
        z = v->vz;
        v = (SVECTOR *)(verts + p[1]);
        x += v->vx;
        y += v->vy;
        z += v->vz;
        v = (SVECTOR *)(verts + p[2]);
        x += v->vx;
        y += v->vy;
        z += v->vz;
        x /= 3;
        y /= 3;
        z /= 3;
        s->pos.vx = x;
        s->pos.vy = y;
        s->pos.vz = z;
        s->rot.vx = s->rot.vy = s->rot.vz = s->rot.pad = 0;
        r = rand();
        s->spin.vx = (r & 7) << 4;
        s->spin.vz = (r << 1) & 0x70;
        if (r & 0x800)
            s->spin.vx *= -1;
        if (r & 0x204080)
            s->spin.vz *= -1;
        s->move.vx = s->move.vy = s->move.vz = 0;
        m->dir.vx = x - m->center.vx;
        m->dir.vy = y - m->center.vy;
        m->dir.vz = z - m->center.vz;
        speed = VectorNormal(&m->dir, &m->dir) >> 12;
        speed += 0x84 + rand() % 160;
        s->vel.vx = speed * m->dir.vx >> 12;
        s->vel.vy = speed * m->dir.vy >> 12;
        s->vel.vz = speed * m->dir.vz >> 12;
        s->vel.pad = rand() % 100 + 0x48;
    }
    m->shard = s;
    return p;
}

/* The same for the textured quads, from the middle of their four corners. */
unsigned short *brizag2_shatter_ft4(G2Model *m, unsigned char *verts, unsigned short *list)
{
    int count = list[0];
    unsigned short *p = list + 2;
    G2Shard *s = m->shard;
    SVECTOR *v;
    int i, x, y, z, r, speed;

    for (i = 0; i < count; i++, p += 10, s++) {
        v = (SVECTOR *)(verts + p[0]);
        x = v->vx;
        y = v->vy;
        z = v->vz;
        v = (SVECTOR *)(verts + p[1]);
        x += v->vx;
        y += v->vy;
        z += v->vz;
        v = (SVECTOR *)(verts + p[2]);
        x += v->vx;
        y += v->vy;
        z += v->vz;
        v = (SVECTOR *)(verts + p[3]);
        x += v->vx;
        y += v->vy;
        z += v->vz;
        x /= 4;
        y /= 4;
        z /= 4;
        s->pos.vx = x;
        s->pos.vy = y;
        s->pos.vz = z;
        s->rot.vx = s->rot.vy = s->rot.vz = s->rot.pad = 0;
        r = rand();
        s->spin.vx = (r & 7) << 4;
        s->spin.vz = (r << 1) & 0x70;
        if (r & 0x800)
            s->spin.vx *= -1;
        if (r & 0x204080)
            s->spin.vz *= -1;
        s->move.vx = s->move.vy = s->move.vz = 0;
        m->dir.vx = x - m->center.vx;
        m->dir.vy = y - m->center.vy;
        m->dir.vz = z - m->center.vz;
        speed = VectorNormal(&m->dir, &m->dir) >> 12;
        speed += 0x84 + rand() % 160;
        s->vel.vx = speed * m->dir.vx >> 12;
        s->vel.vy = speed * m->dir.vy >> 12;
        s->vel.vz = speed * m->dir.vz >> 12;
        s->vel.pad = rand() % 100 + 0x48;
    }
    m->shard = s;
    return p;
}

/* The same for the shaded triangles. */
unsigned short *brizag2_shatter_g3(G2Model *m, unsigned char *verts, unsigned short *list)
{
    unsigned short *p = list + 2;
    int count = list[0];
    G2Shard *s = m->shard;
    SVECTOR *v;
    int i, x, y, z, r, speed;

    for (i = 0; i < count; i++, p += 10, s++) {
        v = (SVECTOR *)(verts + p[0]);
        x = v->vx;
        y = v->vy;
        z = v->vz;
        v = (SVECTOR *)(verts + p[1]);
        x += v->vx;
        y += v->vy;
        z += v->vz;
        v = (SVECTOR *)(verts + p[2]);
        x += v->vx;
        y += v->vy;
        z += v->vz;
        x /= 3;
        y /= 3;
        z /= 3;
        s->pos.vx = x;
        s->pos.vy = y;
        s->pos.vz = z;
        s->rot.vx = s->rot.vy = s->rot.vz = s->rot.pad = 0;
        r = rand();
        s->spin.vx = (r & 7) << 4;
        s->spin.vz = (r << 1) & 0x70;
        if (r & 0x800)
            s->spin.vx *= -1;
        if (r & 0x204080)
            s->spin.vz *= -1;
        s->move.vx = s->move.vy = s->move.vz = 0;
        m->dir.vx = x - m->center.vx;
        m->dir.vy = y - m->center.vy;
        m->dir.vz = z - m->center.vz;
        speed = VectorNormal(&m->dir, &m->dir) >> 12;
        speed += 0x84 + rand() % 160;
        s->vel.vx = speed * m->dir.vx >> 12;
        s->vel.vy = speed * m->dir.vy >> 12;
        s->vel.vz = speed * m->dir.vz >> 12;
        s->vel.pad = rand() % 100 + 0x48;
    }
    m->shard = s;
    return p;
}

/* The same for the shaded quads. */
unsigned short *brizag2_shatter_g4(G2Model *m, unsigned char *verts, unsigned short *list)
{
    int count = list[0];
    unsigned short *p = list + 2;
    G2Shard *s = m->shard;
    SVECTOR *v;
    int i, x, y, z, r, speed;

    for (i = 0; i < count; i++, p += 12, s++) {
        v = (SVECTOR *)(verts + p[0]);
        x = v->vx;
        y = v->vy;
        z = v->vz;
        v = (SVECTOR *)(verts + p[1]);
        x += v->vx;
        y += v->vy;
        z += v->vz;
        v = (SVECTOR *)(verts + p[2]);
        x += v->vx;
        y += v->vy;
        z += v->vz;
        v = (SVECTOR *)(verts + p[3]);
        x += v->vx;
        y += v->vy;
        z += v->vz;
        x /= 4;
        y /= 4;
        z /= 4;
        s->pos.vx = x;
        s->pos.vy = y;
        s->pos.vz = z;
        s->rot.vx = s->rot.vy = s->rot.vz = s->rot.pad = 0;
        r = rand();
        s->spin.vx = (r & 7) << 4;
        s->spin.vz = (r << 1) & 0x70;
        if (r & 0x800)
            s->spin.vx *= -1;
        if (r & 0x204080)
            s->spin.vz *= -1;
        s->move.vx = s->move.vy = s->move.vz = 0;
        m->dir.vx = x - m->center.vx;
        m->dir.vy = y - m->center.vy;
        m->dir.vz = z - m->center.vz;
        speed = VectorNormal(&m->dir, &m->dir) >> 12;
        speed += 0x84 + rand() % 160;
        s->vel.vx = speed * m->dir.vx >> 12;
        s->vel.vy = speed * m->dir.vy >> 12;
        s->vel.vz = speed * m->dir.vz >> 12;
        s->vel.pad = rand() % 100 + 0x48;
    }
    m->shard = s;
    return p;
}

/* Breaks a model into shards, its four lists on the scratchpad's stack. */
void brizag2_shatter(G2Model *m)
{
    unsigned char *verts = (unsigned char *)(m->model + 1);
    unsigned short *p = (unsigned short *)(verts + m->model[0]);

    SetSpadStack(0x1F8003FC);
    p = brizag2_shatter_ft3(m, verts, p);
    p = brizag2_shatter_ft4(m, verts, p);
    p = brizag2_shatter_g3(m, verts, p);
    brizag2_shatter_g4(m, verts, p);
    ResetSpadStack();
}

/* A shard's matrix: its place plus how far it has moved, its turn, then the model's; moves it on unless paused. */
#define SHARD_PLACE(m, s)                                                                                              \
    do {                                                                                                               \
        (m)->shard_m.t[0] = (m)->shard_pos.vx + (s)->move.vx;                                                          \
        (m)->shard_m.t[1] = (m)->shard_pos.vy + (s)->move.vy;                                                          \
        (m)->shard_m.t[2] = (m)->shard_pos.vz + (s)->move.vz;                                                          \
        if (!D_80062D98) {                                                                                             \
            (s)->rot.vx += (s)->spin.vx;                                                                               \
            (s)->rot.vz += (s)->spin.vz;                                                                               \
            (s)->move.vx += (s)->vel.vx;                                                                               \
            (s)->move.vy += (s)->vel.vy;                                                                               \
            (s)->move.vz += (s)->vel.vz;                                                                               \
            (s)->vel.vy += (s)->vel.pad;                                                                               \
            (s)->vel.pad += (s)->vel.pad >> 4;                                                                         \
        }                                                                                                              \
        RotMatrix(&(s)->rot, &(m)->shard_m);                                                                           \
        CompMatrix(&(m)->m, &(m)->shard_m, &(m)->shard_m);                                                             \
        gte_SetRotMatrix_r(&(m)->shard_m);                                                                             \
        gte_SetTransMatrix_r(&(m)->shard_m);                                                                           \
    } while (0)

/* A corner of a shard's polygon, from the shard's middle. */
#define SHARD_CORNER(m, n, at)                                                                                         \
    do {                                                                                                               \
        (m)->v[n] = *(SVECTOR *)(at);                                                                                  \
        (m)->v[n].vx -= (m)->shard_pos.vx;                                                                             \
        (m)->v[n].vy -= (m)->shard_pos.vy;                                                                             \
        (m)->v[n].vz -= (m)->shard_pos.vz;                                                                             \
    } while (0)

/* Draws the shards of a model's textured triangles, each turned and moved on its own; one off screen is dropped. */
#ifdef NON_MATCHING
/* Register allocation: the game hoists the corners' addresses out of the loop and spills them, this C the matrix's. */
unsigned short *brizag2_draw_shards_ft3(G2Model *m, unsigned char *verts, unsigned short *list, int dp)
{
    G2TexTri *t = (G2TexTri *)(list + 2);
    int count = list[0];
    G2Shard *s = m->shard;
    POLY_FT3 *poly = (POLY_FT3 *)m->packet;
    int shift = 14 - m->depth;
    int i;

    for (i = 0; i < count; i++, t++, s++) {
        if (s->rot.pad)
            continue;
        m->shard_pos = s->pos;
        SHARD_CORNER(m, 0, verts + t->v[0]);
        SHARD_CORNER(m, 1, verts + t->v[1]);
        SHARD_CORNER(m, 2, verts + t->v[2]);
        SHARD_PLACE(m, s);
        gte_ldv3(&m->v[0], &m->v[1], &m->v[2]);
        gte_rtpt();
        setlen(poly, 7);
        *(unsigned int *)&poly->r0 = 0x26686868;
        *(unsigned int *)&poly->u1 = t->uv1 | m->tpage;
        *(unsigned int *)&poly->u0 = t->uv0;
        gte_stflg(&m->flag);
        if (m->flag & 0x60000) {
            s->rot.pad = 1;
            continue;
        }
        gte_nclip();
        *(unsigned short *)&poly->u2 = t->uv2;
        gte_stopz(&m->opz);
        if (!m->opz)
            continue;
        gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
        gte_avsz3();
        gte_stotz(&m->otz);
        addPrim(m->ot + (m->otz >> shift), poly);
        poly++;
    }
    m->shard = s;
    m->packet = (unsigned int *)poly;
    return (unsigned short *)t;
}
#else
INCLUDE_ASM("asm/magic/brizag2/nonmatchings/brizag2", brizag2_draw_shards_ft3);
#endif

/* The same for the textured quads. */
#ifdef NON_MATCHING
/* As brizag2_draw_shards_ft3: which invariants leave the loop, and the registers they get. */
unsigned short *brizag2_draw_shards_ft4(G2Model *m, unsigned char *verts, unsigned short *list, int dp)
{
    G2TexQuad *t = (G2TexQuad *)(list + 2);
    int count = *(int *)list;
    G2Shard *s = m->shard;
    POLY_FT4 *poly = (POLY_FT4 *)m->packet;
    int shift = 14 - m->depth;
    int i;

    for (i = 0; i < count; i++, t++, s++) {
        if (s->rot.pad)
            continue;
        m->shard_pos = s->pos;
        SHARD_CORNER(m, 0, verts + t->v[0]);
        SHARD_CORNER(m, 1, verts + t->v[1]);
        SHARD_CORNER(m, 2, verts + t->v[2]);
        SHARD_CORNER(m, 3, verts + t->v[3]);
        SHARD_PLACE(m, s);
        gte_ldv3(&m->v[0], &m->v[1], &m->v[2]);
        gte_rtpt();
        setlen(poly, 9);
        *(unsigned int *)&poly->r0 = 0x2E686868;
        *(unsigned int *)&poly->u1 = t->uv1 | m->tpage;
        *(unsigned int *)&poly->u0 = t->uv0;
        gte_stflg(&m->flag);
        if (m->flag & 0x60000) {
            s->rot.pad = 1;
            continue;
        }
        gte_nclip();
        *(unsigned short *)&poly->u2 = t->uv2;
        *(unsigned short *)&poly->u3 = t->uv3;
        gte_stopz(&m->opz);
        if (!m->opz)
            continue;
        gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
        gte_ldv0_r(&m->v[3]);
        gte_rtps();
        gte_stsxy(&poly->x3);
        gte_avsz4();
        gte_stotz(&m->otz);
        addPrim(m->ot + (m->otz >> shift), poly);
        poly++;
    }
    m->shard = s;
    m->packet = (unsigned int *)poly;
    return (unsigned short *)t;
}
#else
INCLUDE_ASM("asm/magic/brizag2/nonmatchings/brizag2", brizag2_draw_shards_ft4);
#endif

/* The same for the shaded triangles, in their own colours. */
#ifdef NON_MATCHING
/* As brizag2_draw_shards_ft3: which invariants leave the loop, and the registers they get. */
unsigned short *brizag2_draw_shards_g3(G2Model *m, unsigned char *verts, unsigned short *list, int dp)
{
    G2Tri *t = (G2Tri *)(list + 2);
    int count = *(int *)list;
    G2Shard *s = m->shard;
    POLY_G3 *poly = (POLY_G3 *)m->packet;
    int shift = 14 - m->depth;
    int i;

    for (i = 0; i < count; i++, t++, s++) {
        if (s->rot.pad)
            continue;
        m->shard_pos = s->pos;
        SHARD_CORNER(m, 0, verts + t->v[0]);
        SHARD_CORNER(m, 1, verts + t->v[1]);
        SHARD_CORNER(m, 2, verts + t->v[2]);
        SHARD_PLACE(m, s);
        gte_ldv3(&m->v[0], &m->v[1], &m->v[2]);
        gte_rtpt();
        *(unsigned int *)&poly->r0 = t->c[0];
        *(unsigned int *)&poly->r1 = t->c[1];
        *(unsigned int *)&poly->r2 = t->c[2];
        setlen(poly, 6);
        poly->code = 0x32;
        gte_stflg(&m->flag);
        if (m->flag & 0x60000) {
            s->rot.pad = 1;
            continue;
        }
        gte_nclip();
        gte_stopz(&m->opz);
        if (!m->opz)
            continue;
        gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
        gte_avsz3();
        gte_stotz(&m->otz);
        addPrim(m->ot + (m->otz >> shift), poly);
        poly++;
    }
    m->shard = s;
    m->packet = (unsigned int *)poly;
    return (unsigned short *)t;
}
#else
INCLUDE_ASM("asm/magic/brizag2/nonmatchings/brizag2", brizag2_draw_shards_g3);
#endif

/* The same for the shaded quads. */
#ifdef NON_MATCHING
/* As brizag2_draw_shards_ft3: which invariants leave the loop, and the registers they get. */
unsigned short *brizag2_draw_shards_g4(G2Model *m, unsigned char *verts, unsigned short *list, int dp)
{
    G2Quad *t = (G2Quad *)(list + 2);
    int count = *(int *)list;
    G2Shard *s = m->shard;
    POLY_G4 *poly = (POLY_G4 *)m->packet;
    int shift = 14 - m->depth;
    int i;

    for (i = 0; i < count; i++, t++, s++) {
        if (s->rot.pad)
            continue;
        m->shard_pos = s->pos;
        SHARD_CORNER(m, 0, verts + t->v[0]);
        SHARD_CORNER(m, 1, verts + t->v[1]);
        SHARD_CORNER(m, 2, verts + t->v[2]);
        SHARD_CORNER(m, 3, verts + t->v[3]);
        SHARD_PLACE(m, s);
        gte_ldv3(&m->v[0], &m->v[1], &m->v[2]);
        gte_rtpt();
        *(unsigned int *)&poly->r0 = t->c[0];
        *(unsigned int *)&poly->r1 = t->c[1];
        *(unsigned int *)&poly->r2 = t->c[2];
        *(unsigned int *)&poly->r3 = t->c[3];
        setlen(poly, 8);
        poly->code = 0x3A;
        gte_stflg(&m->flag);
        if (m->flag & 0x60000) {
            s->rot.pad = 1;
            continue;
        }
        gte_nclip();
        gte_stopz(&m->opz);
        if (!m->opz)
            continue;
        gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
        gte_ldv0_r(&m->v[3]);
        gte_rtps();
        gte_stsxy(&poly->x3);
        gte_avsz4();
        gte_stotz(&m->otz);
        addPrim(m->ot + (m->otz >> shift), poly);
        poly++;
    }
    m->shard = s;
    m->packet = (unsigned int *)poly;
    return (unsigned short *)t;
}
#else
INCLUDE_ASM("asm/magic/brizag2/nonmatchings/brizag2", brizag2_draw_shards_g4);
#endif

/* Draws a model's shards, moving them on. */
unsigned int *brizag2_draw_shards(G2Model *m, int dp)
{
    unsigned char *verts = (unsigned char *)(m->model + 1);
    unsigned short *p = (unsigned short *)(verts + m->model[0]);

    m->tpage = *(unsigned int *)p & 0xFFFF0000;
    SetSpadStack(0x1F8003FC);
    p = brizag2_draw_shards_ft3(m, verts, p, dp);
    p = brizag2_draw_shards_ft4(m, verts, p, dp);
    p = brizag2_draw_shards_g3(m, verts, p, dp);
    brizag2_draw_shards_g4(m, verts, p, dp);
    ResetSpadStack();
    return m->packet;
}

/* A semi-transparent line from a to b in one colour. */
void brizag2_line(SVECTOR *a, SVECTOR *b, unsigned int rgb)
{
    LINE_G2 *l;
    long p, flag;
    int z;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    l = (LINE_G2 *)brizag2_packet;
    z = RotTransPers(a, (long *)&l->x0, &p, &flag);
    RotTransPers(b, (long *)&l->x1, &p, &flag);
    setlen(l, 4);
    *(unsigned int *)&l->r0 = rgb;
    *(unsigned int *)&l->r1 = rgb;
    l->code = 0x52;
    addPrim(D_801517C0->ot + (z >> 2), l);
    l++;
    brizag2_packet = (unsigned int *)l;
}

/* A trail of 10 sprites from a toward b, in shade. */
#ifdef NON_MATCHING
/* Register allocation: a, the table pointers and k sit in other registers. */
void brizag2_trail(SVECTOR *a, SVECTOR *b, unsigned char shade)
{
    SVECTOR p;
    VECTOR d;
    SVECTOR unused; /* the game's frame has room for one */
    int len, i, k;

    d.vx = b->vx - a->vx;
    d.vy = b->vy - a->vy;
    d.vz = b->vz - a->vz;
    len = SquareRoot0(VectorNormal(&d, &d));
    for (i = 0; i < 30; i += 3) {
        k = len * brizag2_trail_dots[i + 1] >> 12;
        p.vx = a->vx + (k * d.vx >> 12);
        p.vy = a->vy + (k * d.vy >> 12);
        p.vz = a->vz + (k * d.vz >> 12);
        brizag2_trail_sprites[brizag2_trail_dots[i]].r = brizag2_trail_sprites[brizag2_trail_dots[i]].g = brizag2_trail_sprites[brizag2_trail_dots[i]].b = shade;
        battle_place_scaled(&p, (short)brizag2_trail_dots[i + 2], -(brizag2_trail_dots[i + 2] >> 4));
        brizag2_packet = (unsigned int *)battle_draw_sprite(&brizag2_trail_sprites[brizag2_trail_dots[i]], D_801517C0->ot, 12,
                                                        (POLY_FT4 *)brizag2_packet);
    }
}
#else
INCLUDE_ASM("asm/magic/brizag2/nonmatchings/brizag2", brizag2_trail);
#endif

/* A trail of sprites from the middle toward the camera, swinging round and rising, fading in and out over 18 frames. */
void brizag2_trail_task(void)
{
    G2Main *t = (G2Main *)&D_80162978[D_8015169C];
    SVECTOR rot, to;
    MATRIX m;
    VECTOR d;
    int len, f;
    unsigned char shade;

    d.vx = D_80158D00 - t->pos.vx;
    d.vy = 0;
    d.vz = D_80158D04 - t->pos.vz;
    len = SquareRoot0(VectorNormal(&d, &d)) / 3 * 2;
    rot.vx = 0;
    rot.vy = -(t->frame << 2) - 0x14;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    ApplyMatrixLV(&m, &d, &d);
    to.vx = t->pos.vx + (len * d.vx >> 12);
    to.vy = t->pos.vy - (short)(t->frame * 18 - 0xE0);
    to.vz = t->pos.vz + (len * d.vz >> 12);
    f = t->frame;
    if (f < 6)
        shade = f * 21;
    else if (f >= 10)
        shade = 0x80 - ((f - 10) << 4);
    else
        shade = 0x80;
    brizag2_trail(&t->pos, &to, shade);
    if (t->frame >= 18)
        t->state = -1;
    if (D_80062D98)
        return;
    t->frame++;
}

/* A spike that holds: pushed out from the crystal's middle, slowing to a stop. */
void brizag2_spike_task(void)
{
    G2Spike *t = (G2Spike *)&D_80162978[D_8015169C];
    SVECTOR rot, unused, out; /* the game keeps two locals it never uses */
    MATRIX m, unused2;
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
    DRAW->model = brizag2_spike_model;
    DRAW->flags = 8;
    DRAW->shade = 0x80;
    DRAW->uv = 0;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    brizag2_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, brizag2_packet);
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
void brizag2_spike_fade_task(void)
{
    G2Spike *t = (G2Spike *)&D_80162978[D_8015169C];
    SVECTOR rot, unused, out; /* the game keeps two locals it never uses */
    MATRIX m, unused2;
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
    DRAW->model = brizag2_spike_model;
    DRAW->flags = 8;
    DRAW->uv = 0;
    DRAW->shade = shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    if (t->frame >= t->life)
        DRAW->shade = shade - (t->frame - t->life) * 21;
    brizag2_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, brizag2_packet);
    if (t->frame >= t->life + 6)
        t->state = -1;
    if (D_80062D98)
        return;
    t->dist -= t->speed;
    if (t->dist < 0)
        t->dist = 0;
    t->frame++;
}

/* The ring: whole while it grows, then from frame 36 its shards fly; ends on 50. */
void brizag2_ring_task(void)
{
    G2Ring *t;
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    t = (G2Ring *)&D_80162978[D_8015169C];
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->size;
    ScaleMatrix(&m, &scale);
    MODEL->model = brizag2_ring_model;
    MODEL->depth = 12;
    MODEL->x10 = 0;
    MODEL->ot = D_801517C0->ot;
    MODEL->packet = brizag2_packet;
    SetFarColor(0, 0, 0);
    if (t->frame < 36) {
        CompMatrix(&D_800FA63C.m, &m, &m);
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        brizag2_packet = brizag2_draw_model(MODEL, 0);
    } else {
        CompMatrix(&D_800FA63C.m, &m, &MODEL->m);
        MODEL->shard = brizag2_ring_shards;
        brizag2_packet = brizag2_draw_shards(MODEL, 0);
    }
    if (t->frame >= 50)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame < 18)
        t->size += t->grow;
    t->frame++;
}

/* The burst: whole for 2 frames as it rises, then its shards fly; ends on 16. */
void brizag2_burst_task(void)
{
    G2Ring *t;
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    t = (G2Ring *)&D_80162978[D_8015169C];
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy + t->lift;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->size;
    ScaleMatrix(&m, &scale);
    MODEL->model = brizag2_burst_model;
    MODEL->depth = 12;
    MODEL->x10 = 0;
    MODEL->ot = D_801517C0->ot;
    MODEL->packet = brizag2_packet;
    SetFarColor(0, 0, 0);
    if (t->frame < 2) {
        CompMatrix(&D_800FA63C.m, &m, &m);
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        brizag2_packet = brizag2_draw_model(MODEL, 0);
    } else {
        CompMatrix(&D_800FA63C.m, &m, &MODEL->m);
        MODEL->shard = brizag2_burst_shards;
        brizag2_packet = brizag2_draw_shards(MODEL, 0);
    }
    if (t->frame >= 16)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame < 2)
        t->lift += t->lift_step;
    t->frame++;
}

/* The crystal: lying, growing, fading into the fog from frame 4; ends on 12. */
void brizag2_crystal_task(void)
{
    G2Ring *t;
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    rot.vx = -0x400;
    t = (G2Ring *)&D_80162978[D_8015169C];
    rot.vy = 0;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->size;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = brizag2_crystal_model;
    DRAW->flags = 0x88;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    if (t->frame >= 4)
        DRAW->shade = (t->frame - 4) * 512;
    SetFarColor(0, 0, 0);
    brizag2_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, brizag2_packet);
    if (t->frame >= 12)
        t->state = -1;
    if (D_80062D98)
        return;
    t->size += t->grow;
    t->frame++;
}

/* Eight sparkles of the ring buffer, rising and slowing; ends on frame 7. Nothing starts it. */
#ifdef NON_MATCHING
/* One register: the slowed rise is built in v0 in the game, in a0 here. */
void brizag2_sparkles_rise_task(void)
{
    G2Sparkles *t = (G2Sparkles *)&D_80162978[D_8015169C];
    int i, k;
    int rise;

    brizag2_rise_sprites.frame = t->frame;
    k = t->first;
    for (i = 0; i < 8; i++) {
        battle_place_scaled((SVECTOR *)&brizag2_sparkles[k], brizag2_sparkles[k].size, -(brizag2_sparkles[k].size >> 3));
        brizag2_packet = (unsigned int *)battle_draw_sprite_set(&brizag2_rise_sprites, D_801517C0->ot, 12, (POLY_FT4 *)brizag2_packet);
        if (!D_80062D98) {
            rise = brizag2_sparkles[k].rise;
            brizag2_sparkles[k].y += rise;
            brizag2_sparkles[k].rise = rise - (rise >> 4);
        }
        if (++k >= 222)
            k = 0;
    }
    if (t->frame >= 7)
        t->state = -1;
    if (D_80062D98)
        return;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/brizag2/nonmatchings/brizag2", brizag2_sparkles_rise_task);
#endif

/* A snowflake, turned to face along its way, flying on; ends on frame 7. */
void brizag2_flake_task(void)
{
    G2Flake *t = (G2Flake *)&D_80162978[D_8015169C];
    int speed;

    *FLAKE_DIR = t->dir;
    brizag2_axis_matrix(brizag2_turn_between(&brizag2_up, FLAKE_DIR, FLAKE_AXIS), FLAKE_M, FLAKE_AXIS);
    FLAKE_M->t[0] = t->x;
    FLAKE_M->t[1] = t->y;
    FLAKE_M->t[2] = t->z;
    FLAKE_SCALE->vx = FLAKE_SCALE->vy = FLAKE_SCALE->vz = t->size;
    ScaleMatrix(FLAKE_M, FLAKE_SCALE);
    CompMatrix(&D_800FA63C.m, FLAKE_M, FLAKE_M);
    SetRotMatrix(FLAKE_M);
    SetTransMatrix(FLAKE_M);
    brizag2_flake_sprites.frame = t->frame;
    brizag2_packet = (unsigned int *)battle_draw_sprite_set(&brizag2_flake_sprites, D_801517C0->ot, 12, (POLY_FT4 *)brizag2_packet);
    if (t->frame >= 7)
        t->state = -1;
    if (D_80062D98)
        return;
    speed = t->speed;
    t->x += speed * FLAKE_DIR->vx >> 12;
    t->y += speed * FLAKE_DIR->vy >> 12;
    t->z += speed * FLAKE_DIR->vz >> 12;
    t->frame++;
}

/* Twenty sparkles of the ring buffer, drifting; ends on frame 13. Nothing starts it. */
void brizag2_sparkles_drift_task(void)
{
    G2Sparkles *t = (G2Sparkles *)&D_80162978[D_8015169C];
    int i, k;

    brizag2_drift_sprites.frame = t->frame >> 1;
    k = t->first;
    for (i = 0; i < 20; i++) {
        battle_place_scaled((SVECTOR *)&brizag2_sparkles[k], brizag2_sparkles[k].size, -(brizag2_sparkles[k].size >> 4));
        brizag2_packet = (unsigned int *)battle_draw_sprite_set(&brizag2_drift_sprites, D_801517C0->ot, 12, (POLY_FT4 *)brizag2_packet);
        if (!D_80062D98) {
            brizag2_sparkles[k].x += brizag2_sparkles[k].dx;
            brizag2_sparkles[k].y += brizag2_sparkles[k].dy;
            brizag2_sparkles[k].z += brizag2_sparkles[k].dz;
            brizag2_sparkles[k].dx += brizag2_sparkles[k].dx >> 3;
            brizag2_sparkles[k].dy -= brizag2_sparkles[k].dy >> 4;
            brizag2_sparkles[k].dz += brizag2_sparkles[k].dz >> 3;
        }
        if (++k >= 222)
            k = 0;
    }
    if (t->frame >= 13)
        t->state = -1;
    if (D_80062D98)
        return;
    t->frame++;
}

/* Starts the waves of spikes, six each, on their frames; brightens the scene back on 24, ends on 26. */
void brizag2_spikes_task(void)
{
    G2Main *t;
    G2Spike *s;
    int i, wave, size, scale;

    if (D_80062D98)
        return;
    t = (G2Main *)&D_80162978[D_8015169C];
    wave = t->wave;
    if (t->frame == brizag2_wave_frames[wave] && wave < 6) {
        size = t->size;
        if (size > 1000)
            size = 1000;
        scale = (size << 12) / 1250;
        for (i = 0; i < 6; i++) {
            if (wave < 3) {
                s = (G2Spike *)&D_80162978[battle_task_start(brizag2_spike_fade_task)];
                s->dist = rand() % 2000 + 4000;
                s->life = brizag2_wave_lives[wave] + (s->dist & 3);
                s->speed = s->dist / s->life;
            } else {
                s = (G2Spike *)&D_80162978[battle_task_start(brizag2_spike_task)];
                s->dist = rand() % 2000 + 4000;
                s->speed = s->dist / (brizag2_wave_lives[wave] + (s->dist & 3));
                s->life = 24 - brizag2_wave_frames[wave];
            }
            s->pos = t->pos;
            s->rx = brizag2_spike_rx[i] + brizag2_wave_rx[wave];
            s->ry = brizag2_spike_ry[i] + brizag2_wave_ry[wave];
            s->size = scale;
        }
        t->wave = ++wave;
    }
    if (t->frame == 24)
        battle_fade_in(1);
    else if (t->frame == 26) {
        battle_fade_out(4);
        t->state = -1;
    }
    t->frame++;
}

/* Bursts eight snowflakes a frame on frames 1 to 9 out of the middle, within size; ends on 16. */
void brizag2_snow_task(void)
{
    G2Ring *t = (G2Ring *)&D_80162978[D_8015169C];
    G2Flake *f;
    VECTOR v;
    int i, half, quarter, d, size;

    if (D_80062D98)
        return;
    if (t->frame >= 1 && t->frame <= 9) {
        size = 0x2BC0;
        half = (short)(t->size >> 1);
        quarter = half >> 1;
        for (i = 0; i < 8; i++) {
            f = (G2Flake *)&D_80162978[battle_task_start(brizag2_flake_task)];
            v.vx = rand() % 0x1000 - 0x800;
            v.vy = -(rand() % 0x800);
            v.vz = rand() % 0x1000 - 0x800;
            VectorNormal(&v, &v);
            d = half + rand() % quarter;
            f->x = t->pos.vx + (d * v.vx >> 12);
            f->y = d * v.vy >> 12;
            f->z = t->pos.vz + (d * v.vz >> 12);
            f->dir = v;
            f->size = size * (rand() % 0x1100 + 0xA00) >> 12;
            f->speed = rand() % 210 + 0x82;
        }
    }
    if (t->frame >= 16)
        t->state = -1;
    t->frame++;
}

#ifdef NON_MATCHING
/* The same work as the game's, which wasn't tried against it: 564 instructions of GTE code. */
void brizag2_ribbon_task(void)
{
    G2Ribbon *t = (G2Ribbon *)&D_80162978[D_8015169C];
    POLY_G4 *a = (POLY_G4 *)brizag2_packet, *b;
    int i, count, half, dq, f;

    RIBBON->turn.vx = 0;
    RIBBON->turn.vy = t->angle;
    RIBBON->turn.vz = 0;
    RotMatrix(&RIBBON->turn, &RIBBON->m);
    RIBBON->m.t[0] = brizag2_middle.vx;
    RIBBON->m.t[1] = t->y;
    RIBBON->m.t[2] = brizag2_middle.vz;
    CompMatrix(&D_800FA63C.m, &RIBBON->m, &RIBBON->m);
    RIBBON->tilt.vx = 0;
    RIBBON->tilt.vy = t->tilt;
    RIBBON->tilt.vz = 0;
    RotMatrix(&RIBBON->tilt, &RIBBON->tilt_m);
    RIBBON->edge[0].now.vx = t->radius;
    RIBBON->edge[0].now.vy = 0;
    RIBBON->edge[0].now.vz = 0;
    RIBBON->edge[1].now.vx = t->radius - t->taper - t->taper;
    RIBBON->edge[1].now.vy = -t->height;
    RIBBON->edge[1].now.vz = 0;
    RIBBON->edge[2].now.vx = t->radius - t->taper;
    RIBBON->edge[2].now.vy = t->height;
    RIBBON->edge[2].now.vz = 0;
    *(int *)&RIBBON->col[0].near = brizag2_ribbon_colors[t->colors];
    *(int *)&RIBBON->col[0].far = brizag2_ribbon_colors[t->colors + 1];
    *(int *)&RIBBON->col[1].near = brizag2_ribbon_colors[t->colors + 2];
    *(int *)&RIBBON->col[1].far = brizag2_ribbon_colors[t->colors + 3];
    /* fades in over its first 6 frames and out from fade_at */
    if (t->frame >= t->fade_at || t->frame < 6) {
        if (t->frame >= t->fade_at)
            dq = 0x1000 / t->fade_len * (t->frame - t->fade_at);
        else
            dq = 0x1000 - t->frame * 682;
        SetFarColor(0, 0, 0);
        DpqColor3(&RIBBON->col[0].near, &RIBBON->col[0].far, &RIBBON->col[1].near, dq, &RIBBON->col[0].near, &RIBBON->col[0].far,
                  &RIBBON->col[1].near);
        DpqColor(&RIBBON->col[1].far, dq, &RIBBON->col[1].far);
    }
    RIBBON->rgb[0] = RIBBON->col[0].near;
    RIBBON->rgb[1] = RIBBON->col[1].near;
    count = t->count;
    half = count / 2;
    gte_SetTransMatrix_r(&RIBBON->m);
    /* each segment turns its edges on by the tilt: two quads, from the middle edge to the outer and the outer to the
     * inner, their colours toward the far ones in the ribbon's middle */
    for (i = 0; i < count; i++) {
        b = a + 1;
        RIBBON->edge[0].last = RIBBON->edge[0].now;
        gte_SetRotMatrix_r(&RIBBON->tilt_m);
        gte_ldv0_r(&RIBBON->edge[0].last);
        gte_rtv0();
        RIBBON->edge[1].last = RIBBON->edge[1].now;
        gte_stlvnl_r(&RIBBON->v);
        gte_ldv0_r(&RIBBON->edge[1].last);
        gte_rtv0();
        RIBBON->edge[0].now.vx = RIBBON->v.vx;
        RIBBON->edge[0].now.vy = RIBBON->v.vy;
        RIBBON->edge[0].now.vz = RIBBON->v.vz;
        RIBBON->edge[2].last = RIBBON->edge[2].now;
        gte_stlvnl_r(&RIBBON->v);
        gte_ldv0_r(&RIBBON->edge[2].last);
        gte_rtv0();
        RIBBON->edge[1].now.vx = RIBBON->v.vx;
        RIBBON->edge[1].now.vy = RIBBON->v.vy;
        RIBBON->edge[1].now.vz = RIBBON->v.vz;
        gte_stlvnl_r(&RIBBON->v);
        RIBBON->edge[2].now.vx = RIBBON->v.vx;
        RIBBON->edge[2].now.vy = RIBBON->v.vy;
        RIBBON->edge[2].now.vz = RIBBON->v.vz;
        gte_SetRotMatrix_r(&RIBBON->m);
        gte_ldv3(&RIBBON->edge[0].last, &RIBBON->edge[0].now, &RIBBON->edge[2].now);
        gte_rtpt();
        f = i < half ? i + 1 : count - i;
        dq = (f << 12) / half;
        gte_stsxy3(&b->x0, &b->x1, &b->x3);
        gte_ldv3(&RIBBON->edge[1].last, &RIBBON->edge[1].now, &RIBBON->edge[2].last);
        gte_rtpt();
        setlen(a, 8);
        setlen(b, 8);
        a->code = 0x38;
        b->code = 0x38;
        *(int *)&a->x2 = *(int *)&b->x0;
        *(int *)&a->x3 = *(int *)&b->x1;
        gte_stsxy3(&a->x0, &a->x1, &b->x2);
        gte_avsz3();
        gte_stotz(&RIBBON->otz);
        gte_SetFarColor(RIBBON->col[0].far.r, RIBBON->col[0].far.g, RIBBON->col[0].far.b);
        gte_ldrgb(&RIBBON->col[0].near);
        gte_lddp(dq);
        gte_dpcs();
        *(unsigned int *)&a->r0 = *(unsigned int *)&RIBBON->rgb[0] | 0x3A000000;
        *(unsigned int *)&a->r2 = *(unsigned int *)&RIBBON->rgb[1];
        *(unsigned int *)&b->r0 = *(unsigned int *)&RIBBON->rgb[1] | 0x3A000000;
        *(unsigned int *)&b->r2 = *(unsigned int *)&RIBBON->rgb[0];
        gte_strgb(&RIBBON->rgb[0]);
        gte_SetFarColor(RIBBON->col[1].far.r, RIBBON->col[1].far.g, RIBBON->col[1].far.b);
        gte_ldrgb(&RIBBON->col[1].near);
        gte_dpcs();
        *(unsigned int *)&a->r1 = *(unsigned int *)&RIBBON->rgb[0];
        *(unsigned int *)&b->r3 = *(unsigned int *)&RIBBON->rgb[0];
        gte_strgb(&RIBBON->rgb[1]);
        *(unsigned int *)&a->r3 = *(unsigned int *)&RIBBON->rgb[1];
        *(unsigned int *)&b->r1 = *(unsigned int *)&RIBBON->rgb[1];
        addPrim(D_801517C0->ot + (RIBBON->otz >> 2), a);
        D_800D3544[0] += 2;
        D_800D3544[1] += 2;
        addPrim(D_801517C0->ot + (RIBBON->otz >> 2), b);
        a += 2;
    }
    brizag2_packet = (unsigned int *)a;
    if (t->frame >= t->end)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->count >= t->max)
        t->angle += t->spin;
    t->count += t->grow;
    if (t->count < 2)
        t->count = 2;
    else if (t->count > t->max)
        t->count = t->max;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/brizag2/nonmatchings/brizag2", brizag2_ribbon_task);
#endif

/* The effect: the ribbons on their frames to 4, the ring on 18, the spikes on 20, the sprite trail and the shards'
 * making on 28, the burst on 52, the snow on 53, the crystal on 54; the targets are hit on 62. The scene darkens to
 * frame 10 and brightens back from 60. */
#ifdef NON_MATCHING
/* The seeds' copy: the game keeps the table's address in a register, two copies strength-reduced; this C indexes it. */
void brizag2_main_task(void)
{
    G2Main *t, *c;
    G2Ring *r;
    int *w;
    int i, dark;

    if (D_80062D98)
        return;
    t = (G2Main *)&D_80162978[D_8015169C];
    if (t->frame < 4)
        for (i = 0; i < 18; i++)
            if (t->frame == brizag2_ribbon_seeds[i].frame) {
                w = (int *)&D_80162978[battle_task_start(brizag2_ribbon_task)];
                w[1] = brizag2_ribbon_seeds[i].w[0];
                w[2] = brizag2_ribbon_seeds[i].w[1];
                w[3] = brizag2_ribbon_seeds[i].w[2];
                w[4] = brizag2_ribbon_seeds[i].w[3];
                w[5] = brizag2_ribbon_seeds[i].w[4];
                w[6] = brizag2_ribbon_seeds[i].w[5];
                w[7] = brizag2_ribbon_seeds[i].w[6];
            }
    if (t->frame == 20) {
        c = (G2Main *)&D_80162978[battle_task_start(brizag2_spikes_task)];
        c->pos = t->pos;
        c->wave = 0;
        c->size = t->size;
    }
    if (t->frame == 18) {
        r = (G2Ring *)&D_80162978[battle_task_start(brizag2_ring_task)];
        r->pos = t->pos;
        r->pos.vy = 0;
        r->size = 0;
        r->grow = (t->size << 12) / 9900;
        battle_sound(0x28, battle_pan_of_targets(brizag2_targets), 0x1DF);
    }
    if (t->frame == 28) {
        ((G2Main *)D_80162978)[battle_task_start(brizag2_trail_task)].pos = t->pos;
        MODEL->model = brizag2_burst_model;
        MODEL->shard = brizag2_burst_shards;
        MODEL->center.vx = 0;
        MODEL->center.vy = 900;
        MODEL->center.vz = 0;
        brizag2_shatter(MODEL);
        MODEL->model = brizag2_ring_model;
        MODEL->shard = brizag2_ring_shards;
        MODEL->center.vx = 0;
        MODEL->center.vy = 300;
        MODEL->center.vz = 0;
        brizag2_shatter(MODEL);
    }
    if (t->frame == 52) {
        r = (G2Ring *)&D_80162978[battle_task_start(brizag2_burst_task)];
        r->pos = t->pos;
        r->pos.vy -= 350;
        r->size = (t->size << 12) / 1100;
        r->lift = -6000;
        r->lift_step = 3000;
    }
    if (t->frame == 54) {
        r = (G2Ring *)&D_80162978[battle_task_start(brizag2_crystal_task)];
        r->pos = t->pos;
        r->pos.vy = 0;
        r->size = 0;
        r->grow = (t->size << 12) / 3600;
    }
    if (t->frame == 53) {
        r = (G2Ring *)&D_80162978[battle_task_start(brizag2_snow_task)];
        r->pos = t->pos;
        r->size = t->size;
    }
    if (t->frame < 10) {
        D_800F5B70.b = D_800F5B70.g = D_800F5B70.r = 0;
        dark = t->frame * 204;
    } else if (t->frame < 60)
        dark = 0x800;
    else
        dark = 0x800 - (t->frame - 60) * 204;
    if (t->frame == 62)
        for (i = 0; i < 10; i++)
            if (brizag2_targets & (1 << i))
                battle_queue_target_hit(i);
    if (t->frame >= 70) {
        dark = 0;
        t->state = -1;
    }
    D_800F5B74.v = dark;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/brizag2/nonmatchings/brizag2", brizag2_main_task);
#endif

/* Runs once: the effect's task over the targets' middle. */
#ifdef NON_MATCHING
/* Order only: the game loads the task array's address before shifting the slot, this C after. */
void brizag2_begin_task(void)
{
    G2Main *t;

    D_80162978[D_8015169C].t.state = -1;
    t = (G2Main *)&D_80162978[battle_task_start(brizag2_main_task)];
    battle_targets_middle(brizag2_targets, &t->pos);
    t->pos.vy = -0x600;
    t->size = 0x900;
    brizag2_middle = t->pos;
    battle_sound(0x29, battle_pan_of_targets(brizag2_targets), 0xA3);
}
#else
INCLUDE_ASM("asm/magic/brizag2/nonmatchings/brizag2", brizag2_begin_task);
#endif

void brizag2_begin(int targets, int arg)
{
    brizag2_flip = (int *)&D_80162978[battle_task_start(brizag2_flip_task)];
    battle_queue_tim(brizag2_texture, 0, 0, 0);
    battle_task_start(brizag2_begin_task);
    brizag2_targets = targets;
    brizag2_unused = 0;
}
