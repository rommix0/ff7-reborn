/* MAGIC/TITAN.BIN, Titan: two jump tables, 0x801B0040-0x801B5468, then its texture, models, camera scripts and draw
 * records to 0x801D39A8, and past them the camera's points, the morph's and the shards' rooms. A camera script runs the
 * summon; the stage is drawn again into a texture (twice); Titan's body morphs up out of the ground, then breaks into
 * flung triangles, dust puffing round its feet; the slab it lifts rises, tipping the actors that stand on it, swings
 * over and is thrown down, sparks where it lands, rocks falling off it, and breaks apart; the camera shakes.
 * GCC 2.6.3, ASPSX 2.21, -G0, its divides checked (MASPSXFLAGS=--expand-div). */

#include "magic.h"

/* libgte's colour vector. */
typedef struct {
    unsigned char r, g, b, cd;
} CVECTOR;

/* libgpu's */
typedef struct {
    unsigned int tag;
    unsigned int code[2];
} DR_AREA;

/* battle_scene.c's BattleSpriteSet. */
typedef struct {
    unsigned char *data;
    unsigned int rgbc;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

/* The camera script's task. */
typedef struct {
    short state, frame;
    short pad4[4];
    short *script;
    MATRIX *m;
    short actor;
} TitanScript;

/* A camera point the script moves (0x2C bytes): the eye (titan_camera_eye) or what it looks at (titan_camera_target). */
typedef struct {
    short op; /* the move under way: 2 at a speed, 3 round the other point, 4 speeding up, 5 eased, 9 not applied */
    short frames; /* left of it */
    int t, dt; /* op 3's distance from the other point, op 5's progress (0x1000 the whole way) */
    short actor, bone; /* -1 none */
    SVECTOR pos;
    SVECTOR a; /* op 3's centre, op 4's speed-up, op 5's start */
    SVECTOR v; /* its speed, or op 5's way */
    short curve; /* op 5's, as titan_ease takes it */
    short pad2A;
} TitanCam;

/* Every other task here. The shake: state its size, x16 how much it shrinks a frame. The body: v.vx its weight on its
 * own vertices in the morph, v.vy that weight's step. A spark: v the way it faces, x16 its turn. A rock: pos moving by
 * v, falling and bouncing, turned by rot (16ths of the degrees) spinning by spin. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v;
    short scale;
    short x16;
    unsigned char rot[4];
    unsigned char spin[4];
} TitanTask;

/* A flung triangle of a model (0x24 bytes): t its time (0 still, up to 0x1000), moved by vel, turned by rot spinning
 * by spin. */
typedef struct {
    short t;
    short pad2;
    SVECTOR pos;
    SVECTOR vel;
    SVECTOR rot;
    short spin[3];
    short pad22;
} TitanShard;

/* The scratchpad as the normals use it. */
typedef struct {
    VECTOR a, b, n;
} TitanNormalPad;

/* The scratchpad as a spark uses it. */
typedef struct {
    MATRIX m, r;
    VECTOR scale;
} TitanSparkPad;
#define SPARK ((TitanSparkPad *)0x1F800000)

/* The scratchpad as the flung pieces' renderers use it: a piece's corners from its middle, its middle, its matrix,
 * and the next piece's vertices. */
typedef struct {
    SVECTOR v[4];
    SVECTOR mid;
    MATRIX w;
    SVECTOR *vp[4];
} TitanFlungPad;

int rsin(int a);
int rcos(int a);
int SquareRoot0(int a);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int VectorNormalS(VECTOR *v0, SVECTOR *v1);
void OuterProduct0(VECTOR *v0, VECTOR *v1, VECTOR *v2);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
VECTOR *ApplyRotMatrix(SVECTOR *v0, VECTOR *v1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *TransposeMatrix(MATRIX *m0, MATRIX *m1);
void LoadAverageShort12(SVECTOR *v0, SVECTOR *v1, long p0, long p1, SVECTOR *v2);
void ReadGeomOffset(long *ofx, long *ofy);
void SetGeomOffset(int x, int y);
void SetPolyFT4(void *p);
void AddPrim(void *ot, void *p);
void func_80044AC0(DR_ENV *p, DRAWENV *env);  /* SetDrawEnv */
void func_80044978(DR_AREA *p, RECT *r);      /* SetDrawArea */
void func_800449FC(DR_OFFSET *p, short *ofs); /* SetDrawOffset */
void func_8001C3C4(int targets, int standing, int lifted); /* an empty stub in the exe */

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_queue_load_image(RECT *rect, void *p);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_square_matrix(MATRIX *m);
void battle_add_draw_mode(void *ot, unsigned short tpage);
BattleHitRequest *battle_new_hit_request(int kind);

/* The renderer's GTE steps, one asm statement per register move as the game's code has them. */
#ifdef NATIVE
unsigned int gte_read_ctrl(int reg);
#define gte_ldv3(r0, r1, r2)                                                                                           \
    (gte_write(0, ((unsigned int *)(r0))[0]), gte_write(1, ((unsigned int *)(r0))[1]),                                 \
     gte_write(2, ((unsigned int *)(r1))[0]), gte_write(3, ((unsigned int *)(r1))[1]),                                 \
     gte_write(4, ((unsigned int *)(r2))[0]), gte_write(5, ((unsigned int *)(r2))[1]))
#define gte_rtpt() gte_cmd(0x280030)
#define gte_rtps() gte_cmd(0x180001)
#define gte_nclip() gte_cmd(0x1400006)
#define gte_avsz3() gte_cmd(0x158002D)
#define gte_avsz4() gte_cmd(0x168002E)
#define gte_dpcs() gte_cmd(0x780010)
#define gte_dpct() gte_cmd(0xF8002A)
#define gte_stflg(p) (*(long *)(p) = gte_read_ctrl(31))
#define gte_stopz(p) (*(long *)(p) = gte_read(24))
#define gte_stotz(p) (*(long *)(p) = gte_read(7))
#define gte_stdp(p) (*(long *)(p) = gte_read(8))
#define gte_stsxy(p) (*(unsigned int *)(p) = gte_read(14))
#define gte_stsxy3(r0, r1, r2)                                                                                         \
    (*(unsigned int *)(r0) = gte_read(12), *(unsigned int *)(r1) = gte_read(13), *(unsigned int *)(r2) = gte_read(14))
#define gte_ldrgb(p) gte_write(6, *(unsigned int *)(p))
#define gte_lddp(v) gte_write(8, (v))
#define gte_strgb(p) (*(unsigned int *)(p) = gte_read(22))
#define gte_ldrgb3(r0, r1, r2)                                                                                         \
    (gte_write(20, *(unsigned int *)(r0)), gte_write(21, *(unsigned int *)(r1)), gte_write(22, *(unsigned int *)(r2)), \
     gte_write(6, *(unsigned int *)(r2)))
#define gte_strgb3(r0, r1, r2)                                                                                         \
    (*(unsigned int *)(r0) = gte_read(20), *(unsigned int *)(r1) = gte_read(21), *(unsigned int *)(r2) = gte_read(22))
#else
#define gte_mv12(v) __asm__ volatile("move $12, %0" : : "r"(v) : "$12", "$15")
#define gte_mv13(v) __asm__ volatile("move $13, %0" : : "r"(v) : "$13")
#define gte_mv14(v) __asm__ volatile("move $14, %0" : : "r"(v) : "$14")
#define gte_ldv3(r0, r1, r2)                                                                                           \
    {                                                                                                                  \
        gte_mv12(r0);                                                                                                  \
        gte_mv13(r1);                                                                                                  \
        gte_mv14(r2);                                                                                                  \
        __asm__ volatile("lwc2 $0, 0($12)\nlwc2 $1, 4($12)\nlwc2 $2, 0($13)\nlwc2 $3, 4($13)\nlwc2 $4, 0($14)\n"       \
                         "lwc2 $5, 4($14)");                                                                           \
    }
#define gte_rtpt() __asm__ volatile("nop\nnop\n.word 0x4A280030")
#define gte_rtps() __asm__ volatile("nop\nnop\n.word 0x4A180001")
#define gte_nclip() __asm__ volatile("nop\nnop\n.word 0x4B400006")
#define gte_avsz3() __asm__ volatile("nop\nnop\n.word 0x4B58002D")
#define gte_avsz4() __asm__ volatile("nop\nnop\n.word 0x4B68002E")
#define gte_dpcs() __asm__ volatile("nop\nnop\n.word 0x4A780010")
#define gte_dpct() __asm__ volatile("nop\nnop\n.word 0x4AF8002A")
#define gte_stflg(p)                                                                                                   \
    {                                                                                                                  \
        gte_mv12(p);                                                                                                   \
        __asm__ volatile("cfc2 $13, $31\nnop\nsw $13, 0($12)" : : : "$13", "memory");                                  \
    }
#define gte_stopz(p)                                                                                                   \
    {                                                                                                                  \
        gte_mv12(p);                                                                                                   \
        __asm__ volatile("swc2 $24, 0($12)" : : : "memory");                                                           \
    }
#define gte_stotz(p)                                                                                                   \
    {                                                                                                                  \
        gte_mv12(p);                                                                                                   \
        __asm__ volatile("swc2 $7, 0($12)" : : : "memory");                                                            \
    }
#define gte_stdp(p)                                                                                                    \
    {                                                                                                                  \
        gte_mv12(p);                                                                                                   \
        __asm__ volatile("swc2 $8, 0($12)" : : : "memory");                                                            \
    }
#define gte_stsxy(p)                                                                                                   \
    {                                                                                                                  \
        gte_mv12(p);                                                                                                   \
        __asm__ volatile("swc2 $14, 0($12)" : : : "memory");                                                           \
    }
/* The moves clobber memory: alex_strip_task reloads its packet pointer for each. */
#define gte_stsxy3(r0, r1, r2)                                                                                         \
    {                                                                                                                  \
        __asm__ volatile("move $12, %0" : : "r"(r0) : "$12", "$15", "memory");                                         \
        __asm__ volatile("move $13, %0" : : "r"(r1) : "$13", "memory");                                                \
        __asm__ volatile("move $14, %0" : : "r"(r2) : "$14", "memory");                                                \
        __asm__ volatile("swc2 $12, 0($12)\nswc2 $13, 0($13)\nswc2 $14, 0($14)" : : : "memory");                       \
    }
#define gte_ldrgb(p)                                                                                                   \
    {                                                                                                                  \
        gte_mv12(p);                                                                                                   \
        __asm__ volatile("lwc2 $6, 0($12)");                                                                           \
    }
#define gte_lddp(v)                                                                                                    \
    {                                                                                                                  \
        gte_mv12(v);                                                                                                   \
        __asm__ volatile("mtc2 $12, $8");                                                                              \
    }
#define gte_strgb(p)                                                                                                   \
    {                                                                                                                  \
        gte_mv12(p);                                                                                                   \
        __asm__ volatile("swc2 $22, 0($12)" : : : "memory");                                                           \
    }
#define gte_ldrgb3(r0, r1, r2)                                                                                         \
    {                                                                                                                  \
        gte_mv12(r0);                                                                                                  \
        gte_mv13(r1);                                                                                                  \
        gte_mv14(r2);                                                                                                  \
        __asm__ volatile("lwc2 $20, 0($12)\nlwc2 $21, 0($13)\nlwc2 $22, 0($14)\nlwc2 $6, 0($14)");                     \
    }
#define gte_strgb3(r0, r1, r2)                                                                                         \
    {                                                                                                                  \
        gte_mv12(r0);                                                                                                  \
        gte_mv13(r1);                                                                                                  \
        gte_mv14(r2);                                                                                                  \
        __asm__ volatile("swc2 $20, 0($12)\nswc2 $21, 0($13)\nswc2 $22, 0($14)" : : : "memory");                       \
    }
#endif

extern BattleVec D_80158D00, D_801031E8; /* the camera's eye and the point it looks at */
extern short D_80162084; /* the projection's distance */
extern unsigned char D_800F8380; /* 8: the stage isn't drawn */
extern void *D_8016209C; /* the stage's section 1 */
extern short D_801517B4; /* the actors still standing, a bit each */

extern unsigned char titan_texture[]; /* the texture */
extern unsigned char titan_body_model[]; /* the body's model */
extern SVECTOR titan_body_verts[101]; /* its vertices */
extern SVECTOR titan_body_sunk_verts[101]; /* the body's vertices sunk in the ground */
extern int titan_slab_model; /* the slab's model: its vertices' size */
extern SVECTOR titan_slab_verts[108]; /* its vertices */
extern int titan_underside_model[]; /* the slab's underside's model: [0] its vertices' size */
extern SVECTOR titan_underside_verts[]; /* its vertices */
extern unsigned char titan_dust_frames[]; /* [0]: the dust's frames, in its flipbook */
extern unsigned char titan_spark_frames[]; /* [0]: the sparks' frames, in their flipbook */
extern unsigned char titan_model[]; /* the summon's model, for BATTLE.X */
extern SVECTOR titan_turn; /* Titan's turn: vy 0x800 facing the other way */
extern VECTOR titan_body_shard_scale; /* the body's pieces' scale */
extern short titan_camera_script0[], titan_camera_script1[]; /* the two camera scripts */
extern TitanTask *titan_shaker; /* the shake's task */
extern BattleDraw titan_stage_draw; /* the stage, drawn into the texture */
extern MATRIX titan_stage_matrix0, titan_stage_matrix1; /* the stage's place in the texture, for each way Titan faces */
extern POLY_FT4 titan_texture_quad; /* the texture's frame */
extern TILE titan_clear_tile; /* clears the texture */
extern BattleSpriteSet titan_dust; /* a puff of dust */
extern BattleDraw titan_body_draw; /* the body */
extern BattleDraw titan_body_shadow_draw; /* its shadow */
extern MATRIX titan_body_place; /* the body's place */
extern BattleSpriteSet titan_spark; /* a spark */
extern SVECTOR titan_spark_turn; /* a spark's turn */
extern SVECTOR titan_sparks_turn; /* the sparks' source's turn */
extern VECTOR titan_sparks_scale; /* its scale */
extern BattleDraw titan_rock_draw; /* a rock */
extern MATRIX titan_slab_dust_place; /* the slab's dust's place */
extern BattleDraw titan_slab_draw; /* the slab */
extern BattleDraw titan_slab_shadow_draw; /* its shadow */
extern SVECTOR titan_slab_tip; /* the slab's tip */
extern MATRIX titan_slab_place; /* the slab's shadow's place */
extern RECT titan_texture_rect; /* where the stage is drawn into */
extern SVECTOR titan_stage_view0, titan_stage_view1; /* the stage's two places in the texture */
extern unsigned short titan_clut[2]; /* a palette */
extern RECT titan_clut_rect; /* its place */
extern TitanCam titan_camera_eye, titan_camera_target; /* the camera's eye and the point it looks at */
extern TitanCam *titan_camera_point, *titan_camera_other; /* the point a script step moves, and the other */
extern DR_ENV titan_draw_env;
extern DR_AREA titan_draw_area;
extern DR_OFFSET titan_draw_offset;
extern short titan_offset[2];
extern SVECTOR titan_body_own_verts[101]; /* the body's own vertices, kept */
extern MATRIX titan_place; /* Titan's place */
extern int titan_targets; /* the targets */
extern int titan_lifted; /* the actors the slab lifts, a bit each */
extern SVECTOR titan_actor_places[10]; /* by actor: its place before */
extern short titan_script_vars[]; /* the camera script's variables, from [1] */
extern TitanShard titan_body_shards[171]; /* the body's */
extern TitanShard titan_slab_shards[204]; /* the slab's */

void titan_begin(int targets, int attacker);
int titan_ease(int x, int curve);
unsigned int *titan_draw_stage(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p);
unsigned int *titan_draw_body_flung(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p, MATRIX *m, TitanShard *s);
unsigned int *titan_draw_slab_flung(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p, MATRIX *m, TitanShard *s);

void *titan_start(int targets, int attacker)
{
    titan_begin(targets, attacker);
    return titan_model;
}

#ifdef NON_MATCHING
/* Compiled C with libgte's inline macros, 499 instructions, not tried against them: the game fetches each polygon's
 * vertices while the last is being turned; this C does the same work (as SEKIKA.BIN's renderer). */
/* battle_draw_part's older copy: the four lists with no mirroring, fog or off-screen test; textured polygons grey 0x80
 * unless flags 0x80, triangles facing away (or edge on) dropped, quads and gouraud ones only when facing away. */
unsigned int *titan_draw_stage(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p)
{
    unsigned char *verts = (unsigned char *)d->model + 4;
    unsigned char *poly = verts + *(unsigned int *)d->model;
    unsigned int tpage, g, *slot;
    long flag, opz, otz;
    short *c;
    int n, i, shift = 14 - depth;

    n = ((short *)poly)[0];
    tpage = d->tpage | (((unsigned short *)poly)[1] & 0x19F);
    poly += 4;
    for (i = 0; i < n; i++, poly += 16) {
        c = (short *)poly;
        gte_ldv3(verts + c[0], verts + c[1], verts + c[2]);
        gte_rtpt();
        gte_stflg(&flag);
        if (flag & 0x60000)
            continue;
        gte_nclip();
        gte_stopz(&opz);
        if (opz <= 0)
            continue;
        gte_avsz3();
        p[0] = 0x07000000;
        gte_stotz(&otz);
        slot = &ot[otz >> shift];
        p[0] = (p[0] & 0xFF000000) | (*slot & 0xFFFFFF);
        *slot = (*slot & 0xFF000000) | ((unsigned int)p & 0xFFFFFF);
        gte_stsxy3(&p[2], &p[4], &p[6]);
        p[3] = *(unsigned int *)(poly + 8);
        ((unsigned short *)p)[10] = *(unsigned short *)(poly + 12);
        ((unsigned short *)p)[11] = tpage;
        ((unsigned short *)p)[14] = *(unsigned short *)(poly + 14);
        if (d->flags & 0x80) {
            g = poly[6];
            p[1] = g << 16 | g << 8 | 0x24000000 | g;
        } else
            p[1] = 0x24808080;
        p += 8;
    }
    n = ((short *)poly)[0];
    poly += 4;
    for (i = 0; i < n; i++, poly += 20) {
        c = (short *)poly;
        gte_ldv3(verts + c[0], verts + c[1], verts + c[2]);
        gte_rtpt();
        gte_stflg(&flag);
        if (flag & 0x60000)
            continue;
        gte_nclip();
        gte_stopz(&opz);
        if (opz < 0)
            continue;
        gte_stsxy3(&p[2], &p[4], &p[6]);
        gte_ldv0(verts + c[3]);
        gte_rtps();
        gte_stsxy(&p[8]);
        gte_avsz4();
        gte_stotz(&otz);
        p[0] = 0x09000000;
        slot = &ot[otz >> shift];
        p[0] = (*slot & 0xFFFFFF) | 0x09000000;
        *slot = (*slot & 0xFF000000) | ((unsigned int)p & 0xFFFFFF);
        p[3] = *(unsigned int *)(poly + 8);
        ((unsigned short *)p)[10] = *(unsigned short *)(poly + 12);
        ((unsigned short *)p)[14] = *(unsigned short *)(poly + 14);
        ((unsigned short *)p)[18] = *(unsigned short *)(poly + 16);
        ((unsigned short *)p)[11] = tpage;
        if (d->flags & 0x80) {
            g = poly[18];
            p[1] = g << 16 | g << 8 | 0x2C000000 | g;
        } else
            p[1] = 0x2C808080;
        p += 10;
    }
    n = ((short *)poly)[0];
    poly += 4;
    for (i = 0; i < n; i++, poly += 20) {
        c = (short *)poly;
        gte_ldv3(verts + c[0], verts + c[1], verts + c[2]);
        gte_rtpt();
        gte_stflg(&flag);
        if (flag & 0x60000)
            continue;
        gte_nclip();
        gte_stopz(&opz);
        if (opz < 0)
            continue;
        gte_avsz3();
        p[0] = 0x06000000;
        gte_stotz(&otz);
        slot = &ot[otz >> shift];
        p[0] = (p[0] & 0xFF000000) | (*slot & 0xFFFFFF);
        *slot = (*slot & 0xFF000000) | ((unsigned int)p & 0xFFFFFF);
        gte_stsxy3(&p[2], &p[4], &p[6]);
        p[1] = *(unsigned int *)(poly + 8);
        p[3] = *(unsigned int *)(poly + 12);
        p[5] = *(unsigned int *)(poly + 16);
        p += 7;
    }
    n = ((short *)poly)[0];
    poly += 4;
    for (i = 0; i < n; i++, poly += 24) {
        c = (short *)poly;
        gte_ldv3(verts + c[0], verts + c[1], verts + c[2]);
        gte_rtpt();
        gte_stflg(&flag);
        if (flag & 0x60000)
            continue;
        gte_nclip();
        gte_stopz(&opz);
        if (opz < 0)
            continue;
        gte_stsxy3(&p[2], &p[4], &p[6]);
        gte_ldv0(verts + c[3]);
        gte_rtps();
        gte_stsxy(&p[8]);
        gte_avsz4();
        gte_stotz(&otz);
        p[0] = 0x08000000;
        slot = &ot[otz >> shift];
        p[0] = (*slot & 0xFFFFFF) | 0x08000000;
        *slot = (*slot & 0xFF000000) | ((unsigned int)p & 0xFFFFFF);
        p[1] = *(unsigned int *)(poly + 8);
        p[3] = *(unsigned int *)(poly + 12);
        p[5] = *(unsigned int *)(poly + 16);
        p[7] = *(unsigned int *)(poly + 20);
        p += 9;
    }
    return p;
}
#else
INCLUDE_ASM("asm/magic/titan/nonmatchings/titan", titan_draw_stage);
#endif


#ifdef NON_MATCHING
/* Registers: the game keeps the packet in s3 and the polygon cursor in s4, this C the other way round, and schedules
 * two loads and the order-table add differently (397 instructions each; a handful of forms tried). */
/* Draws the body's textured triangles as flung pieces: each turned about its middle by its shard's rot and moved by
 * its pos (kept above the ground, where it stops), scaled by titan_body_shard_scale, then placed by m; a shard at t 0x1000 is gone,
 * from 0x800 it is semi-transparent, faded by t. */
unsigned int *titan_draw_body_flung(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p, MATRIX *m, TitanShard *s)
{
    TitanFlungPad *pad = (TitanFlungPad *)0x1F800200;
    MATRIX *w = (MATRIX *)0x1F800228;
    SVECTOR **vp = (SVECTOR **)0x1F800248;
    unsigned char *verts = (unsigned char *)d->model + 4;
    short *poly = (short *)(verts + *(int *)d->model);
    long flag, otz;
    unsigned int c, *slot;
    int i, n, k;
    unsigned short tpage;

    n = *poly++;
    tpage = d->tpage | (*poly++ & 0x19F);
    vp[0] = (SVECTOR *)(verts + poly[0]);
    vp[1] = (SVECTOR *)(verts + poly[1]);
    vp[2] = (SVECTOR *)(verts + poly[2]);
    for (i = 0; i < n; i++, poly += 8, s++) {
        pad->mid.vx = (vp[0]->vx + vp[1]->vx + vp[2]->vx) / 3;
        pad->mid.vy = (vp[0]->vy + vp[1]->vy + vp[2]->vy) / 3;
        pad->mid.vz = (vp[0]->vz + vp[1]->vz + vp[2]->vz) / 3;
        for (k = 0; k < 3; k++) {
            pad->v[k].vx = vp[k]->vx - pad->mid.vx;
            pad->v[k].vy = vp[k]->vy - pad->mid.vy;
            pad->v[k].vz = vp[k]->vz - pad->mid.vz;
        }
        RotMatrixYXZ(&s->rot, w);
        w->t[0] = pad->mid.vx + s->pos.vx;
        w->t[1] = pad->mid.vy + s->pos.vy;
        w->t[2] = pad->mid.vz + s->pos.vz;
        if (w->t[1] > 0) {
            s->vel.vx = 0;
            s->vel.vy = 0;
            w->t[1] = 0;
        }
        ScaleMatrix(w, &titan_body_shard_scale);
        gte_CompMatrix(m, w, w);
        gte_SetRotMatrix(w);
        gte_SetTransMatrix(w);
        gte_ldv3(&pad->v[0], &pad->v[1], &pad->v[2]);
        gte_rtpt();
        vp[0] = (SVECTOR *)(verts + poly[8]);
        vp[1] = (SVECTOR *)(verts + poly[9]);
        vp[2] = (SVECTOR *)(verts + poly[10]);
        gte_stflg(&flag);
        if (flag & 0x60000 || s->t >= 0x1000)
            continue;
        gte_avsz3();
        p[0] = 0x07000000;
        gte_stotz(&otz);
        slot = &ot[otz >> (14 - depth)];
        p[0] = (p[0] & 0xFF000000) | (*slot & 0xFFFFFF);
        *slot = (*slot & 0xFF000000) | ((unsigned int)p & 0xFFFFFF);
        gte_stsxy3(&p[2], &p[4], &p[6]);
        p[3] = *(unsigned int *)(poly + 4);
        ((unsigned short *)p)[10] = poly[6];
        ((unsigned short *)p)[11] = tpage;
        ((unsigned short *)p)[14] = poly[7];
        c = poly[3] | (poly[3] << 16 | poly[3] << 8);
        if (s->t < 0x800)
            p[1] = c | 0x24000000;
        else {
            gte_ldrgb(&c);
            gte_lddp((unsigned short)s->t);
            gte_dpcs();
            gte_strgb(&p[1]);
            ((unsigned char *)p)[7] = 0x26;
        }
        p += 8;
    }
    return p;
}
#else
INCLUDE_ASM("asm/magic/titan/nonmatchings/titan", titan_draw_body_flung);
#endif


#ifdef NON_MATCHING
/* Compiled C with libgte's inline macros, 752 instructions: this C (761) does the same work; registers and spills
 * differ throughout (titan_draw_body_flung's pointer forms tried). */
/* Draws the slab's textured triangles, then its textured quads, as flung pieces: each turned about its middle by its
 * shard's rot and moved by its pos, then placed by m; a triangle at t 0x1000 is gone; from 0x800 each is
 * semi-transparent, faded by t. Only the triangles get the page. */
unsigned int *titan_draw_slab_flung(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p, MATRIX *m, TitanShard *s)
{
    TitanFlungPad *pad = (TitanFlungPad *)0x1F800200;
    MATRIX *w = (MATRIX *)0x1F800228;
    SVECTOR **vp = (SVECTOR **)0x1F800248;
    unsigned char *verts = (unsigned char *)d->model + 4;
    short *poly = (short *)(verts + *(int *)d->model);
    long flag, otz;
    unsigned int c, *slot;
    int i, n, k;
    unsigned short tpage;

    n = *poly++;
    tpage = d->tpage | (*poly++ & 0x19F);
    vp[0] = (SVECTOR *)(verts + poly[0]);
    vp[1] = (SVECTOR *)(verts + poly[1]);
    vp[2] = (SVECTOR *)(verts + poly[2]);
    for (i = 0; i < n; i++, poly += 8, s++) {
        pad->mid.vx = (vp[0]->vx + vp[1]->vx + vp[2]->vx) / 3;
        pad->mid.vy = (vp[0]->vy + vp[1]->vy + vp[2]->vy) / 3;
        pad->mid.vz = (vp[0]->vz + vp[1]->vz + vp[2]->vz) / 3;
        for (k = 0; k < 3; k++) {
            pad->v[k].vx = vp[k]->vx - pad->mid.vx;
            pad->v[k].vy = vp[k]->vy - pad->mid.vy;
            pad->v[k].vz = vp[k]->vz - pad->mid.vz;
        }
        RotMatrixYXZ(&s->rot, w);
        w->t[0] = pad->mid.vx + s->pos.vx;
        w->t[1] = pad->mid.vy + s->pos.vy;
        w->t[2] = pad->mid.vz + s->pos.vz;
        gte_CompMatrix(m, w, w);
        gte_SetRotMatrix(w);
        gte_SetTransMatrix(w);
        gte_ldv3(&pad->v[0], &pad->v[1], &pad->v[2]);
        gte_rtpt();
        vp[0] = (SVECTOR *)(verts + poly[8]);
        vp[1] = (SVECTOR *)(verts + poly[9]);
        vp[2] = (SVECTOR *)(verts + poly[10]);
        gte_stflg(&flag);
        if (flag & 0x60000 || s->t >= 0x1000)
            continue;
        gte_avsz3();
        p[0] = 0x07000000;
        gte_stotz(&otz);
        slot = &ot[otz >> (14 - depth)];
        p[0] = (p[0] & 0xFF000000) | (*slot & 0xFFFFFF);
        *slot = (*slot & 0xFF000000) | ((unsigned int)p & 0xFFFFFF);
        gte_stsxy3(&p[2], &p[4], &p[6]);
        p[3] = *(unsigned int *)(poly + 4);
        ((unsigned short *)p)[10] = poly[6];
        ((unsigned short *)p)[11] = tpage;
        ((unsigned short *)p)[14] = poly[7];
        c = poly[3] | (poly[3] << 16 | poly[3] << 8);
        if (s->t < 0x800)
            p[1] = c | 0x24000000;
        else {
            gte_ldrgb(&c);
            gte_lddp((unsigned short)s->t);
            gte_dpcs();
            gte_strgb(&p[1]);
            ((unsigned char *)p)[7] = 0x26;
        }
        p += 8;
    }
    n = *poly;
    poly += 2;
    vp[0] = (SVECTOR *)(verts + poly[0]);
    vp[1] = (SVECTOR *)(verts + poly[1]);
    vp[2] = (SVECTOR *)(verts + poly[2]);
    vp[3] = (SVECTOR *)(verts + poly[3]);
    for (i = 0; i < n; i++, poly += 10, s++) {
        pad->mid.vx = (vp[0]->vx + vp[1]->vx + vp[2]->vx + vp[3]->vx) / 4;
        pad->mid.vy = (vp[0]->vy + vp[1]->vy + vp[2]->vy + vp[3]->vy) / 4;
        pad->mid.vz = (vp[0]->vz + vp[1]->vz + vp[2]->vz + vp[3]->vz) / 4;
        for (k = 0; k < 4; k++) {
            pad->v[k].vx = vp[k]->vx - pad->mid.vx;
            pad->v[k].vy = vp[k]->vy - pad->mid.vy;
            pad->v[k].vz = vp[k]->vz - pad->mid.vz;
        }
        RotMatrixYXZ(&s->rot, w);
        w->t[0] = pad->mid.vx + s->pos.vx;
        w->t[1] = pad->mid.vy + s->pos.vy;
        w->t[2] = pad->mid.vz + s->pos.vz;
        gte_CompMatrix(m, w, w);
        gte_SetRotMatrix(w);
        gte_SetTransMatrix(w);
        gte_ldv3(&pad->v[0], &pad->v[1], &pad->v[2]);
        gte_rtpt();
        vp[0] = (SVECTOR *)(verts + poly[10]);
        vp[1] = (SVECTOR *)(verts + poly[11]);
        vp[2] = (SVECTOR *)(verts + poly[12]);
        vp[3] = (SVECTOR *)(verts + poly[13]);
        gte_stflg(&flag);
        if (flag & 0x60000)
            continue;
        gte_stsxy3(&p[2], &p[4], &p[6]);
        gte_ldv0(&pad->v[3]);
        gte_rtps();
        gte_stsxy(&p[8]);
        gte_avsz4();
        gte_stotz(&otz);
        p[0] = 0x09000000;
        slot = &ot[otz >> (14 - depth)];
        p[0] = (*slot & 0xFFFFFF) | 0x09000000;
        *slot = (*slot & 0xFF000000) | ((unsigned int)p & 0xFFFFFF);
        p[3] = *(unsigned int *)(poly + 4);
        ((unsigned short *)p)[10] = poly[6];
        ((unsigned short *)p)[14] = poly[7];
        ((unsigned short *)p)[18] = poly[8];
        c = ((unsigned char *)poly)[18];
        c = c | (c << 16 | c << 8);
        if (s->t < 0x800)
            p[1] = c | 0x2C000000;
        else {
            gte_ldrgb(&c);
            gte_lddp((unsigned short)s->t);
            gte_dpcs();
            gte_strgb(&p[1]);
            ((unsigned char *)p)[7] = 0x2E;
        }
        p += 10;
    }
    return p;
}
#else
INCLUDE_ASM("asm/magic/titan/nonmatchings/titan", titan_draw_slab_flung);
#endif

/* The camera script's next value: a number, or (negative) one of its variables. */
int titan_script_value(short **pc)
{
    int v = *(*pc)++;

    if (v < 0)
        v = titan_script_vars[-v];
    return v;
}


/* Eases x (0-0x1000) along a curve: its high byte how many times through a quarter sine (negative: from the other
 * end), its low byte how much of that to take over x itself. */
#ifdef NON_MATCHING
/* One register: the game takes 0x1000 - x from a0, this C from x's copy in s3 (as CATASTRO.BIN's and KUJATA.BIN's; a few forms tried). */
int titan_ease(int x, int curve)
{
    int x0 = x, n, i;

    if (curve > 0) {
        n = curve >> 8;
        for (i = 0; i < n; i++)
            x = rsin(x / 4);
    } else {
        curve = -curve;
        n = curve >> 8;
        x = 0x1000 - x;
        for (i = 0; i < n; i++)
            x = rsin(x / 4);
        x = 0x1000 - x;
    }
    n = (curve & 0xFF) + 1;
    return (x * n + x0 * (0x100 - n)) >> 8;
}
#else
INCLUDE_ASM("asm/magic/titan/nonmatchings/titan", titan_ease);
#endif
/* Runs the camera script: each step (a word: the op, 0x40 for the eye) sets up a move of one point, read until both
 * points have frames to go; then moves them a frame and sets the battle camera from them. */
void titan_camera_task(void)
{
    TitanScript *t = (TitanScript *)&D_80162978[D_8015169C];
    SVECTOR *d = (SVECTOR *)0x1F800000;
    SVECTOR *p = (SVECTOR *)0x1F800008;
    VECTOR *v = (VECTOR *)0x1F800010;
    long unused[64]; /* the game's frame has these 256 bytes, which nothing touches */
    long flag;
    unsigned short op;
    int i, s;

    if (D_80062D98)
        goto place;
    if (!t->frame) {
        titan_camera_target.actor = titan_camera_eye.actor = -1;
        titan_camera_eye.frames = 0;
        titan_camera_target.frames = 0;
        t->frame = 1;
    }
    while (!titan_camera_eye.frames || !titan_camera_target.frames) {
        op = *t->script++;
        if (op & 0x40) {
            titan_camera_point = &titan_camera_eye;
            titan_camera_other = &titan_camera_target;
        } else {
            titan_camera_point = &titan_camera_target;
            titan_camera_other = &titan_camera_eye;
        }
        titan_camera_point->op = op & 0xFF3F;
        switch ((short)(op & 0xFF3F)) {
        case 1:
            titan_camera_point->pos.vx = *t->script++;
            titan_camera_point->pos.vy = *t->script++;
            titan_camera_point->pos.vz = *t->script++;
            break;
        case 2:
            titan_camera_point->frames = titan_script_value(&t->script);
            titan_camera_point->v.vx = (*t->script++ - titan_camera_point->pos.vx) / titan_camera_point->frames;
            titan_camera_point->v.vy = (*t->script++ - titan_camera_point->pos.vy) / titan_camera_point->frames;
            titan_camera_point->v.vz = (*t->script++ - titan_camera_point->pos.vz) / titan_camera_point->frames;
            break;
        case 3:
            d->vx = titan_camera_other->pos.vx - titan_camera_point->pos.vx;
            d->vy = titan_camera_other->pos.vy - titan_camera_point->pos.vy;
            d->vz = titan_camera_other->pos.vz - titan_camera_point->pos.vz;
            titan_camera_point->t = SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz);
            titan_camera_point->a = titan_camera_point->pos;
            titan_camera_point->frames = titan_script_value(&t->script);
            d->vx = *t->script++;
            d->vy = *t->script++;
            d->vz = *t->script++;
            titan_camera_point->v.vx = (d->vx - titan_camera_point->pos.vx) / titan_camera_point->frames;
            titan_camera_point->v.vy = (d->vy - titan_camera_point->pos.vy) / titan_camera_point->frames;
            titan_camera_point->v.vz = (d->vz - titan_camera_point->pos.vz) / titan_camera_point->frames;
            if (titan_camera_other->op == 2) {
                p->vx = titan_camera_other->pos.vx + titan_camera_other->v.vx * titan_camera_other->frames;
                p->vy = titan_camera_other->pos.vy + titan_camera_other->v.vy * titan_camera_other->frames;
                p->vz = titan_camera_other->pos.vz + titan_camera_other->v.vz * titan_camera_other->frames;
            } else {
                p->vx = titan_camera_other->pos.vx;
                p->vy = titan_camera_other->pos.vy;
                p->vz = titan_camera_other->pos.vz;
            }
            d->vx -= p->vx;
            d->vy -= p->vy;
            d->vz -= p->vz;
            titan_camera_point->dt = (SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz) - titan_camera_point->t) /
                               titan_camera_point->frames;
            break;
        case 4:
            titan_camera_point->frames = titan_script_value(&t->script);
            d->vx = *t->script++ - titan_camera_point->pos.vx;
            d->vy = *t->script++ - titan_camera_point->pos.vy;
            d->vz = *t->script++ - titan_camera_point->pos.vz;
            titan_camera_point->a.vx = (d->vx - titan_camera_point->v.vx * titan_camera_point->frames) * 2 /
                                  (titan_camera_point->frames * titan_camera_point->frames);
            titan_camera_point->a.vy = (d->vy - titan_camera_point->v.vy * titan_camera_point->frames) * 2 /
                                  (titan_camera_point->frames * titan_camera_point->frames);
            titan_camera_point->a.vz = (d->vz - titan_camera_point->v.vz * titan_camera_point->frames) * 2 /
                                  (titan_camera_point->frames * titan_camera_point->frames);
            break;
        case 5:
            titan_camera_point->frames = titan_script_value(&t->script);
            titan_camera_point->curve = *t->script++;
            titan_camera_point->t = 0;
            titan_camera_point->a.vx = titan_camera_point->pos.vx;
            titan_camera_point->a.vy = titan_camera_point->pos.vy;
            titan_camera_point->a.vz = titan_camera_point->pos.vz;
            titan_camera_point->dt = 0x1000 / titan_camera_point->frames;
            titan_camera_point->v.vx = *t->script++ - titan_camera_point->pos.vx;
            titan_camera_point->v.vy = *t->script++ - titan_camera_point->pos.vy;
            titan_camera_point->v.vz = *t->script++ - titan_camera_point->pos.vz;
            break;
        case 6:
            if (!(titan_camera_point->actor = *t->script++))
                titan_camera_point->actor = t->actor;
            titan_camera_point->bone = *t->script++;
            break;
        case 7:
            titan_camera_point->actor = -1;
            break;
        case 0:
        case 9:
            titan_camera_point->frames = titan_script_value(&t->script);
            break;
        case 8:
            D_80162084 = *t->script++;
            break;
        default:
            t->state = -1;
            return;
        }
    }
    titan_camera_point = &titan_camera_eye;
    titan_camera_other = &titan_camera_target;
    for (i = 0; i < 2; i++) {
        switch (titan_camera_point->op) {
        case 4:
            titan_camera_point->v.vx += titan_camera_point->a.vx;
            titan_camera_point->v.vy += titan_camera_point->a.vy;
            titan_camera_point->v.vz += titan_camera_point->a.vz;
        case 2:
            titan_camera_point->pos.vx += titan_camera_point->v.vx;
            titan_camera_point->pos.vy += titan_camera_point->v.vy;
            titan_camera_point->pos.vz += titan_camera_point->v.vz;
            break;
        case 3:
            titan_camera_point->a.vx += titan_camera_point->v.vx;
            titan_camera_point->a.vy += titan_camera_point->v.vy;
            titan_camera_point->a.vz += titan_camera_point->v.vz;
            titan_camera_point->t += titan_camera_point->dt;
            v->vx = titan_camera_other->pos.vx - titan_camera_point->a.vx;
            v->vy = titan_camera_other->pos.vy - titan_camera_point->a.vy;
            v->vz = titan_camera_other->pos.vz - titan_camera_point->a.vz;
            VectorNormalS(v, d);
            titan_camera_point->pos.vx = titan_camera_other->pos.vx - (d->vx * titan_camera_point->t >> 12);
            titan_camera_point->pos.vy = titan_camera_other->pos.vy - (d->vy * titan_camera_point->t >> 12);
            titan_camera_point->pos.vz = titan_camera_other->pos.vz - (d->vz * titan_camera_point->t >> 12);
            break;
        case 5:
            s = titan_ease(titan_camera_point->t += titan_camera_point->dt, titan_camera_point->curve);
            titan_camera_point->pos.vx = titan_camera_point->a.vx + (titan_camera_point->v.vx * s >> 12);
            titan_camera_point->pos.vy = titan_camera_point->a.vy + (titan_camera_point->v.vy * s >> 12);
            titan_camera_point->pos.vz = titan_camera_point->a.vz + (titan_camera_point->v.vz * s >> 12);
            break;
        case 0:
        case 1:
            break;
        }
        titan_camera_point->frames--;
        titan_camera_point = &titan_camera_target;
        titan_camera_other = &titan_camera_eye;
    }
place:
    if (t->m) {
        if (titan_camera_eye.op != 9) {
            SetRotMatrix(t->m);
            SetTransMatrix(t->m);
            if (titan_camera_eye.actor == -1) {
                RotTrans(&titan_camera_eye.pos, v, &flag);
                D_80158D00.x = v->vx;
                D_80158D00.y = v->vy;
                D_80158D00.z = v->vz;
            } else {
                ApplyRotMatrix(&titan_camera_eye.pos, v);
                if (titan_camera_eye.bone != -1) {
                    battle_bone_position(titan_camera_eye.actor, titan_camera_eye.bone, d);
                } else {
                    d->vx = D_801518E4[titan_camera_eye.actor].node.pos.vx;
                    d->vy = D_801518E4[titan_camera_eye.actor].node.pos.vy;
                    d->vz = D_801518E4[titan_camera_eye.actor].node.pos.vz;
                }
                D_80158D00.x = v->vx + d->vx;
                D_80158D00.y = v->vy + d->vy;
                D_80158D00.z = v->vz + d->vz;
                SetRotMatrix(t->m);
                SetTransMatrix(t->m);
            }
        }
        if (titan_camera_target.op == 9)
            return;
        if (titan_camera_target.actor == -1) {
            RotTrans(&titan_camera_target.pos, v, &flag);
            D_801031E8.x = v->vx;
            D_801031E8.y = v->vy;
            D_801031E8.z = v->vz;
        } else {
            ApplyRotMatrix(&titan_camera_target.pos, v);
            if (titan_camera_target.bone != -1) {
                battle_bone_position(titan_camera_target.actor, titan_camera_target.bone, d);
            } else {
                d->vx = D_801518E4[titan_camera_target.actor].node.pos.vx;
                d->vy = D_801518E4[titan_camera_target.actor].node.pos.vy;
                d->vz = D_801518E4[titan_camera_target.actor].node.pos.vz;
            }
            D_801031E8.x = v->vx + d->vx;
            D_801031E8.y = v->vy + d->vy;
            D_801031E8.z = v->vz + d->vz;
        }
    } else {
        if (titan_camera_eye.op != 9)
            *(SVECTOR *)&D_80158D00 = titan_camera_eye.pos;
        if (titan_camera_target.op != 9)
            *(SVECTOR *)&D_801031E8 = titan_camera_target.pos;
    }
}

void titan_camera_start(short *script, MATRIX *m, int actor)
{
    TitanScript *t = (TitanScript *)&D_80162978[battle_task_start(titan_camera_task)];

    t->script = script;
    t->m = m;
    t->actor = actor;
}

/* Shakes the camera up and down, swapping each frame, by state, shrinking. */
void titan_shake_task(void)
{
    TitanTask *t = (TitanTask *)&D_80162978[D_8015169C];
    int unused; /* the game's frame has 8 bytes nothing uses */

    if (t->state == -1)
        return;
    if (t->frame & 1) {
        D_80158D00.y += t->state;
        D_801031E8.y += t->state;
    } else {
        D_80158D00.y -= t->state;
        D_801031E8.y -= t->state;
    }
    if (D_80062D98)
        return;
    if ((t->state -= t->x16) < 0)
        t->state = 0;
    t->frame++;
}

/* Starts the shake at size, shrinking by step a frame; 0 ends it. */
void titan_shake(int size, int step)
{
    if (size) {
        if (!titan_shaker)
            titan_shaker = (TitanTask *)&D_80162978[battle_task_start(titan_shake_task)];
        titan_shaker->state = size;
        titan_shaker->x16 = step;
    } else if (titan_shaker) {
        titan_shaker->state = -1;
        titan_shaker = 0;
    }
}

/* Draws the stage from above (its matrices turn y into z), seen from pos about Titan's place, into the texture at r,
 * its frame first. */
void titan_draw_texture(SVECTOR *pos, RECT *r)
{
    MATRIX *m;
    long ox, oy;

    if (!titan_turn.vy) {
        titan_stage_matrix0.t[0] = -pos->vx - titan_place.t[0];
        titan_stage_matrix0.t[1] = -pos->vz - titan_place.t[2];
        titan_stage_matrix0.t[2] = pos->vy;
        m = &titan_stage_matrix0;
    } else {
        titan_stage_matrix1.t[0] = pos->vx - titan_place.t[0];
        titan_stage_matrix1.t[1] = pos->vz - titan_place.t[2];
        titan_stage_matrix1.t[2] = pos->vy;
        m = &titan_stage_matrix1;
    }
    func_80044AC0(&titan_draw_env, &D_800FAFF4[D_800F8368 ^ 1].draw);
    AddPrim(&D_801517C0->tail[5], &titan_draw_env);
    AddPrim(&D_801517C0->tail[5], &titan_texture_quad);
    ReadGeomOffset(&ox, &oy);
    SetGeomOffset(r->w / 2, r->h / 2);
    SetRotMatrix(m);
    SetTransMatrix(m);
    titan_stage_draw.model = D_8016209C;
    D_80163C74 = titan_draw_stage(&titan_stage_draw, &D_801517C0->tail[5], 0, D_80163C74);
    SetGeomOffset(ox, oy);
    titan_clear_tile.w = r->w;
    titan_clear_tile.h = r->h;
    AddPrim(&D_801517C0->tail[5], &titan_clear_tile);
    func_80044978(&titan_draw_area, r);
    AddPrim(&D_801517C0->tail[5], &titan_draw_area);
    titan_offset[0] = r->x;
    titan_offset[1] = r->y;
    func_800449FC(&titan_draw_offset, titan_offset);
    AddPrim(&D_801517C0->tail[5], &titan_draw_offset);
}

/* Shows the stage's texture in the screen's corner, counting frames; nothing starts it. */
void titan_texture_view_task(void)
{
    POLY_FT4 *p = D_80163C74;
    TitanTask *t = (TitanTask *)&D_80162978[D_8015169C];

    SetPolyFT4(p);
    p->r0 = 0x80;
    p->g0 = 0x80;
    p->b0 = 0x80;
    p->x0 = 0;
    p->y0 = 0;
    p->x1 = 0x60;
    p->y1 = 0;
    p->x2 = 0;
    p->y2 = 0x80;
    p->x3 = 0x60;
    p->y3 = 0x80;
    p->u0 = 0;
    p->v0 = 0;
    p->u1 = 0xC0;
    p->v1 = 0;
    p->u2 = 0;
    p->v2 = 0xFF;
    p->u3 = 0xC0;
    p->v3 = 0xFF;
    p->tpage = 0x10C;
    AddPrim(&D_801517C0->tail[5], p);
    D_80163C74 = p + 1;
    t->frame++;
}

/* A puff of dust, scaled by scale, playing its flipbook once. */
void titan_dust_task(void)
{
    TitanTask *t = (TitanTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, t->scale, -128);
    titan_dust.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&titan_dust, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= titan_dust_frames[0])
        t->state = -1;
}

/* Five puffs of dust at random 500-2000 round Titan's feet. */
void titan_dust_ring(void)
{
    VECTOR *out = (VECTOR *)0x1F800300;
    long *flag = (long *)0x1F800310;
    SVECTOR *in = (SVECTOR *)0x1F800314;
    TitanTask *n;
    int i, r, a;

    SetRotMatrix(&titan_place);
    SetTransMatrix(&titan_place);
    in->vy = 0;
    for (i = 0; i < 5; i++) {
        n = (TitanTask *)&D_80162978[battle_task_start(titan_dust_task)];
        r = rand() % 1500 + 500;
        a = rand() & 0xFFF;
        in->vx = r * rsin(a) >> 12;
        in->vz = r * rcos(a) >> 12;
        RotTrans(in, out, flag);
        n->pos.vx = out->vx;
        n->pos.vy = out->vy;
        n->pos.vz = out->vz;
        n->scale = rand() % 0x5000 + 0x3000;
    }
}

/* Titan's body: for 15 frames it morphs up out of the ground (over its first 10), then for 60 it is flung triangles,
 * thrown apart from its first ones on, its shadow under it; dust puffs round its feet for 41 frames from 15. */
void titan_body_task(void)
{
    TitanTask *t = (TitanTask *)&D_80162978[D_8015169C];
    MATRIX *m = (MATRIX *)0x1F800000;
    SVECTOR *a, *b, *o;
    int f, i;

    if (!t->frame) {
        for (i = 0; i < 101; i++)
            titan_body_own_verts[i] = titan_body_verts[i];
        t->v.vx = 0x1000;
        t->v.vy = 0x500;
    }
    CompMatrix(&titan_place, &titan_body_place, m);
    CompMatrix(&D_800FA63C.m, m, m);
    if ((f = t->frame) < 15) {
        SetRotMatrix(m);
        SetTransMatrix(m);
        D_80163C74 = battle_draw_part(&titan_body_draw, D_801517C0->ot, 12, D_80163C74);
    } else if ((f -= 15) < 60) {
        SetFarColor(0, 0, 0);
        D_80163C74 = titan_draw_body_flung(&titan_body_draw, D_801517C0->ot, 12, D_80163C74, m, titan_body_shards);
        SetRotMatrix(m);
        SetTransMatrix(m);
        D_80163C74 = battle_draw_part(&titan_body_shadow_draw, &D_801517C0->ot[4095], 0, D_80163C74);
        battle_add_draw_mode(&D_801517C0->ot[4095], 0x40);
    } else {
        t->state = -1;
        return;
    }
    if (D_80062D98)
        return;
    if ((f = t->frame) < 10) {
        t->v.vx -= t->v.vy;
        t->v.vy -= 0x94;
        for (i = 0, o = titan_body_verts, b = titan_body_sunk_verts, a = titan_body_own_verts; i < 101; o++, b++, a++, i++)
            LoadAverageShort12(a, b, t->v.vx, 0x1000 - t->v.vx, o);
    } else if ((f -= 10) < 5) {
    } else {
        f -= 5;
        if (f < 41)
            titan_dust_ring();
        if (f < 4)
            for (; f < 171; f += 4)
                titan_body_shards[f].t = 99;
        for (i = 0; i < 171; i++) {
            if (!titan_body_shards[i].t)
                continue;
            titan_body_shards[i].pos.vx += titan_body_shards[i].vel.vx;
            titan_body_shards[i].pos.vy += titan_body_shards[i].vel.vy;
            titan_body_shards[i].pos.vz += titan_body_shards[i].vel.vz;
            titan_body_shards[i].vel.vy += 50;
            titan_body_shards[i].rot.vx += titan_body_shards[i].spin[0];
            titan_body_shards[i].rot.vy += titan_body_shards[i].spin[1];
            titan_body_shards[i].rot.vz += titan_body_shards[i].spin[2];
            if (titan_body_shards[i].t < 0x1000)
                titan_body_shards[i].t += 99;
        }
    }
    t->frame++;
}

/* A spark facing along v, turned by x16, playing its flipbook once. */
void titan_spark_task(void)
{
    TitanTask *t = (TitanTask *)&D_80162978[D_8015169C];

    battle_look_matrix(&t->v, &SPARK->m);
    titan_spark_turn.vx = t->x16;
    RotMatrixYXZ(&titan_spark_turn, &SPARK->r);
    MulMatrix(&SPARK->m, &SPARK->r);
    SPARK->m.t[0] = t->pos.vx;
    SPARK->m.t[1] = t->pos.vy;
    SPARK->m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &SPARK->m, &SPARK->m);
    battle_square_matrix(&SPARK->m);
    SPARK->scale.vx = SPARK->scale.vy = SPARK->scale.vz = t->scale;
    ScaleMatrix(&SPARK->m, &SPARK->scale);
    SetRotMatrix(&SPARK->m);
    SetTransMatrix(&SPARK->m);
    titan_spark.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&titan_spark, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= titan_spark_frames[0])
        t->state = -1;
}

/* For 6 frames 10 sparks a frame off the slab's underside where it lands at pos, flying outward. */
void titan_sparks_task(void)
{
    TitanTask *t = (TitanTask *)&D_80162978[D_8015169C];
    VECTOR *out;
    SVECTOR *in, *verts, *v;
    TitanTask *n;
    long flag;
    int count, i;

    if (D_80062D98)
        return;
    out = (VECTOR *)0x1F800020;
    in = (SVECTOR *)0x1F800030;
    verts = titan_underside_verts;
    count = titan_underside_model[0] / 8;
    RotMatrixYXZ(&titan_sparks_turn, (MATRIX *)0x1F800000);
    ((MATRIX *)0x1F800000)->t[0] = t->pos.vx;
    ((MATRIX *)0x1F800000)->t[1] = t->pos.vy;
    ((MATRIX *)0x1F800000)->t[2] = t->pos.vz;
    CompMatrix(&titan_place, (MATRIX *)0x1F800000, (MATRIX *)0x1F800000);
    ScaleMatrix((MATRIX *)0x1F800000, &titan_sparks_scale);
    SetRotMatrix((MATRIX *)0x1F800000);
    SetTransMatrix((MATRIX *)0x1F800000);
    for (i = 0; i < 10; i++) {
        n = (TitanTask *)&D_80162978[battle_task_start(titan_spark_task)];
        v = &verts[rand() % count];
        in->vx = v->vx + (short)(rand() % 600 - 300);
        in->vy = 0;
        in->vz = v->vz + (short)(rand() % 600 - 300);
        if (!titan_turn.vy) {
            n->v.vx = in->vx;
            n->v.vy = 0;
            n->v.vz = -in->vz;
        } else {
            n->v.vx = -in->vx;
            n->v.vy = 0;
            n->v.vz = in->vz;
        }
        RotTrans(in, out, &flag);
        n->pos.vx = out->vx;
        n->pos.vy = out->vy;
        n->pos.vz = out->vz;
        n->scale = rand() % 0x2800 + 0x2800;
        n->x16 = -(rand() % 512 + 512);
    }
    if (++t->frame >= 6)
        t->state = -1;
}

/* A rock off the slab: falls and bounces, spinning; fades out over its frames 10-14. */
void titan_rock_task(void)
{
    MATRIX *m = (MATRIX *)0x1F800008;
    VECTOR *scale = (VECTOR *)0x1F800028;
    TitanTask *t = (TitanTask *)&D_80162978[D_8015169C];
    SVECTOR *rot = (SVECTOR *)0x1F800000;
    int f;

    if (!D_80062D98) {
        t->rot[0] += t->spin[0];
        t->rot[1] += t->spin[1];
        t->rot[2] += t->spin[2];
        t->pos.vx += t->v.vx;
        if ((t->pos.vy += t->v.vy) > 0) {
            t->pos.vy = -t->pos.vy;
            t->v.vy = -t->v.vy >> 2;
        }
        t->v.vy += 20;
    }
    if ((f = t->frame) < 10) {
        titan_rock_draw.flags = 0x80;
        titan_rock_draw.shade = 0;
    } else if ((f -= 10) < 5) {
        titan_rock_draw.flags = 0x88;
        titan_rock_draw.shade = (f << 11) / 5 + 0x800;
    } else {
        t->state = -1;
        return;
    }
    rot->vx = t->rot[0] << 4;
    rot->vy = t->rot[1] << 4;
    rot->vz = t->rot[2] << 4;
    RotMatrixYXZ(rot, m);
    scale->vx = scale->vy = scale->vz = t->scale;
    ScaleMatrix(m, scale);
    m->t[0] = t->pos.vx;
    m->t[1] = t->pos.vy;
    m->t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, m, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&titan_rock_draw, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}

/* Tips the lifted actors with the slab: those it has reached (y x 100 from 5000 in front of Titan) turn by rot about
 * that edge; all lean by rot. */
void titan_lift_actors(SVECTOR *rot, int y)
{
    MATRIX *inv = (MATRIX *)0x1F800300;
    MATRIX *r = (MATRIX *)0x1F800320;
    SVECTOR *v = (SVECTOR *)0x1F800340;
    int i;

    TransposeMatrix(&titan_place, inv);
    RotMatrixYXZ(rot, r);
    for (i = 4; i < 10; i++) {
        if (!(titan_lifted >> i & 1))
            continue;
        v->vx = titan_actor_places[i].vx - titan_place.t[0];
        v->vy = titan_actor_places[i].vy - titan_place.t[1];
        v->vz = titan_actor_places[i].vz - titan_place.t[2];
        ApplyMatrixSV(inv, v, v);
        v->vz += y * 100 - 5000;
        if (v->vz < 0) {
            ApplyMatrixSV(r, v, v);
            v->vz += 5000;
            ApplyMatrixSV(&titan_place, v, v);
            D_801518E4[i].node.pos.vx = v->vx + titan_place.t[0];
            D_801518E4[i].node.pos.vy = v->vy + titan_place.t[1];
            D_801518E4[i].node.pos.vz = v->vz + titan_place.t[2];
        }
        D_801518E4[i].node.rot.vx = rot->vx;
    }
}

/* 30 puffs of dust off the slab's underside at pos; then it ends. */
void titan_slab_dust_task(void)
{
    VECTOR *out = (VECTOR *)0x1F800020;
    long *flag = (long *)0x1F800030;
    int *model = titan_underside_model;
    TitanTask *t = (TitanTask *)&D_80162978[D_8015169C];
    TitanTask *n;
    SVECTOR *verts;
    int count, i;

    count = model[0] / 8;
    verts = (SVECTOR *)(model + 1);
    titan_slab_dust_place.t[0] = t->pos.vx;
    titan_slab_dust_place.t[1] = t->pos.vy;
    titan_slab_dust_place.t[2] = t->pos.vz;
    CompMatrix(&titan_place, &titan_slab_dust_place, (MATRIX *)0x1F800000);
    SetRotMatrix((MATRIX *)0x1F800000);
    SetTransMatrix((MATRIX *)0x1F800000);
    for (i = 0; i < 30; i++) {
        n = (TitanTask *)&D_80162978[battle_task_start(titan_dust_task)];
        RotTrans(&verts[rand() % count], out, flag);
        n->pos.vx = out->vx;
        n->pos.vy = out->vy;
        n->pos.vz = out->vz;
        n->scale = rand() % 4096 + 0x2000;
    }
    t->state = -1;
}

/* The slab: lifted out of the ground over 10 frames (dust puffing), held 20, swung up and over for 35 tipping the
 * actors on it, thrown down (sparks where it lands); at 65 it breaks, its triangles flung and fading over 15 frames.
 * Its shadow under it all along; rocks fall off it for 64 frames. */
void titan_slab_task(void)
{
    MATRIX *out = (MATRIX *)0x1F800020;
    VECTOR *v = (VECTOR *)0x1F800040;
    long *flag = (long *)0x1F800050;
    TitanTask *t = (TitanTask *)&D_80162978[D_8015169C];
    MATRIX *m = (MATRIX *)0x1F800000;
    TitanTask *n;
    SVECTOR *verts;
    int f, i;

    if ((f = t->frame) < 10) {
        if (!f) {
            n = (TitanTask *)&D_80162978[battle_task_start(titan_slab_dust_task)];
            n->pos = t->pos;
        }
        titan_slab_tip.vx = -((f + 1) * 176 / 10);
        titan_lift_actors(&titan_slab_tip, 0);
        titan_slab_tip.vx = -(f * 176 / 10);
    } else if ((f -= 10) < 20) {
        titan_slab_tip.vx = -176;
        titan_lift_actors(&titan_slab_tip, 0);
    } else if ((f -= 20) < 35) {
        titan_slab_tip.vx = -((f + 1) * (f + 1) * 3 / 2 + 176);
        titan_lift_actors(&titan_slab_tip, f);
        titan_slab_tip.vx = -(f * f * 3 / 2 + 176);
    } else if (!(f -= 35)) {
        n = (TitanTask *)&D_80162978[battle_task_start(titan_sparks_task)];
        n->pos = t->pos;
    }
    RotMatrix(&titan_slab_tip, m);
    titan_slab_place.t[0] = m->t[0] = t->pos.vx;
    titan_slab_place.t[1] = m->t[1] = t->pos.vy;
    titan_slab_place.t[2] = m->t[2] = t->pos.vz;
    CompMatrix(&titan_place, m, m);
    CompMatrix(&D_800FA63C.m, m, out);
    if ((f = t->frame) < 65) {
        SetRotMatrix(out);
        SetTransMatrix(out);
        D_80163C74 = battle_draw_part(&titan_slab_draw, &D_801517C0->ot[16], 12, D_80163C74);
        titan_slab_shadow_draw.shade = 0;
    } else if ((f -= 65) < 15) {
        SetFarColor(0, 0, 0);
        D_80163C74 = titan_draw_slab_flung(&titan_slab_draw, D_801517C0->ot, 12, D_80163C74, out, titan_slab_shards);
        titan_slab_shadow_draw.shade = (f << 12) / 15;
    } else
        t->state = -1;
    CompMatrix(&titan_place, &titan_slab_place, out);
    CompMatrix(&D_800FA63C.m, out, out);
    SetRotMatrix(out);
    SetTransMatrix(out);
    D_80163C74 = battle_draw_part(&titan_slab_shadow_draw, &D_801517C0->ot[4095], 0, D_80163C74);
    battle_add_draw_mode(&D_801517C0->ot[4095], 0x40);
    if (D_80062D98)
        return;
    if ((f = t->frame) < 64) {
        SetRotMatrix(m);
        SetTransMatrix(m);
        verts = titan_slab_verts;
        for (i = 0; i < 2; i++) {
            n = (TitanTask *)&D_80162978[battle_task_start(titan_rock_task)];
            RotTrans(&verts[rand() % 108], v, flag);
            n->pos.vx = v->vx;
            n->pos.vy = v->vy;
            n->pos.vz = v->vz;
            n->v.vx = 0;
            n->v.vy = 0;
            n->v.vz = 0;
            n->rot[0] = rand();
            n->rot[1] = rand();
            n->rot[2] = rand();
            n->spin[0] = rand() & 0xF;
            n->spin[1] = rand() & 0xF;
            n->spin[2] = rand() & 0xF;
            n->scale = rand() % 3072 + 0x400;
        }
    } else if ((f -= 64) < 15) {
        for (i = 0; i < 204; i++) {
            titan_slab_shards[i].pos.vx += titan_slab_shards[i].vel.vx;
            titan_slab_shards[i].pos.vy += titan_slab_shards[i].vel.vy;
            titan_slab_shards[i].pos.vz += titan_slab_shards[i].vel.vz;
            titan_slab_shards[i].vel.vx = titan_slab_shards[i].vel.vx * 15 >> 4;
            titan_slab_shards[i].vel.vy = titan_slab_shards[i].vel.vy * 15 >> 4;
            titan_slab_shards[i].vel.vz = titan_slab_shards[i].vel.vz * 15 >> 4;
            titan_slab_shards[i].rot.vx += titan_slab_shards[i].spin[0];
            titan_slab_shards[i].rot.vy += titan_slab_shards[i].spin[1];
            titan_slab_shards[i].rot.vz += titan_slab_shards[i].spin[2];
            titan_slab_shards[i].t += 0x111;
        }
    }
    t->frame++;
}

/* The summon's timeline: the stage into the texture; Titan rises (a shake, sounds 0x149-0x14B); the first hit
 * request where it stands (0x14C-0x14E); a shake; the stage again; the slab; the second hit request (0x14F-0x151);
 * the lifted actors put back with a big shake (0x152-0x154); the targets hit; then it ends. */
void titan_timeline_task(void)
{
    TitanTask *t = (TitanTask *)&D_80162978[D_8015169C];
    TitanTask *n;
    BattleHitRequest *h;
    int f, i;

    if (D_80062D98)
        return;
    if ((f = t->frame) < 4) {
        if (f == 3)
            titan_draw_texture(&titan_stage_view0, &titan_texture_rect);
    } else if ((f -= 4) < 15) {
        if (!f) {
            battle_task_start(titan_body_task);
            titan_shake(10, 0);
            battle_sound(0x22, 0x40, 0x149, 0x14A, 0x14B);
        }
        if (f == 10)
            titan_shake(0, 0);
    } else if ((f -= 15) < 25) {
        if (!f) {
            h = battle_new_hit_request(1);
            h->x4 = titan_place.t[0];
            h->x6 = 0;
            h->x8 = titan_place.t[2];
            h->x10 = titan_turn.vy ^ 0x800;
            battle_sound(0x22, 0x40, 0x14C, 0x14D, 0x14E);
        }
    } else if ((f -= 25) < 20) {
    } else if ((f -= 20) < 15) {
        if (f == 10)
            titan_shake(10, 0);
    } else if ((f -= 15) < 10) {
    } else if ((f -= 10) < 10) {
        if (f == 9)
            titan_draw_texture(&titan_stage_view1, &titan_texture_rect);
    } else if ((f -= 10) < 30) {
        if (!f) {
            n = (TitanTask *)&D_80162978[battle_task_start(titan_slab_task)];
            n->pos.vx = 0;
            n->pos.vy = 0;
            n->pos.vz = 5000;
        }
        if (f == 10)
            titan_shake(0, 0);
    } else if ((f -= 30) < 5) {
    } else if ((f -= 5) < 15) {
        if (!f) {
            battle_new_hit_request(2);
            battle_sound(0x22, 0x40, 0x14F, 0x150, 0x151);
        }
    } else if ((f -= 15) < 10) {
    } else if ((f -= 10) < 5) {
    } else if ((f -= 5) < 15) {
        if (!f) {
            for (i = 0; i < 10; i++) {
                if (titan_lifted >> i & 1) {
                    D_801518E4[i].node.pos = titan_actor_places[i];
                    D_801518E4[i].node.rot.vx = 0;
                }
            }
            titan_shake(100, 6);
            battle_sound(0x22, 0x40, 0x152, 0x153, 0x154);
        }
    } else if ((f -= 20) < 20) { /* 20: the game's, so the hits come 5 frames after the window above ends */
        if (!f)
            for (i = 0; i < 10; i++)
                if (titan_targets >> i & 1)
                    battle_queue_target_hit(i);
    } else {
        titan_shake(0, 0);
        D_800F8380 = 0;
        t->state = -1;
    }
    t->frame++;
}

/* The body's triangles' steps for when it is flung: out along each one's normal (on the sunk vertices), spinning at
 * random. */
#ifdef NON_MATCHING
/* Scheduling: the game adds 4 to the model's address after rounding its vertices' size, this C right after the load. */
void titan_body_shards_init(void)
{
    TitanNormalPad *pad = (TitanNormalPad *)0x1F800000;
    int *model = (int *)titan_body_model;
    int size = *model++;
    unsigned char *verts = (unsigned char *)titan_body_sunk_verts;
    short *p = (short *)((unsigned char *)model + size / 4 * 4);
    TitanShard *s = titan_body_shards;
    SVECTOR *v0, *v1, *v2;
    int n, i;

    n = *p;
    p += 2;
    for (i = 0; i < n; p += 8, i++, s++) {
        s->pos.vx = s->pos.vy = s->pos.vz = 0;
        v0 = (SVECTOR *)(verts + p[0]);
        v1 = (SVECTOR *)(verts + p[1]);
        v2 = (SVECTOR *)(verts + p[2]);
        pad->a.vx = v1->vx - v0->vx;
        pad->a.vy = v1->vy - v0->vy;
        pad->a.vz = v1->vz - v0->vz;
        pad->b.vx = v2->vx - v1->vx;
        pad->b.vy = v2->vy - v1->vy;
        pad->b.vz = v2->vz - v1->vz;
        OuterProduct0(&pad->a, &pad->b, &pad->n);
        while (pad->n.vx < -0x4000 || pad->n.vx > 0x4000 || pad->n.vy < -0x4000 || pad->n.vy > 0x4000 ||
               pad->n.vz < -0x4000 || pad->n.vz > 0x4000) {
            pad->n.vx >>= 1;
            pad->n.vy >>= 1;
            pad->n.vz >>= 1;
        }
        VectorNormal(&pad->n, &pad->n);
        /* unsigned as the game shifts it: the same low 16 bits */
        s->vel.vx = (unsigned)(-pad->n.vx * 25) >> 9;
        s->vel.vy = (unsigned)(-pad->n.vy * 25) >> 9;
        s->vel.vz = (unsigned)(-pad->n.vz * 25) >> 9;
        s->t = 0;
        s->rot.vx = s->rot.vy = s->rot.vz = 0;
        s->spin[0] = rand() & 0xFF;
        s->spin[1] = rand() & 0xFF;
        s->spin[2] = rand() & 0xFF;
    }
}
#else
INCLUDE_ASM("asm/magic/titan/nonmatchings/titan", titan_body_shards_init);
#endif

/* The slab's triangles' and quads' steps for when it breaks: out by their first vertex, up 10-199, spinning. */
void titan_slab_shards_init(void)
{
    unsigned char *verts = (unsigned char *)titan_slab_verts;
    short *p = (short *)(verts + titan_slab_model);
    TitanShard *s = titan_slab_shards;
    SVECTOR *v;
    int n, i;

    n = *p;
    p += 2;
    for (i = 0; i < n; p += 8, i++, s++) {
        v = (SVECTOR *)(verts + p[0]);
        s->pos.vx = s->pos.vy = s->pos.vz = 0;
        s->vel.vx = v->vx >> 5;
        s->vel.vy = rand() % 190 + 10;
        s->vel.vz = v->vz >> 5;
        s->rot.vx = s->rot.vy = s->rot.vz = 0;
        s->spin[0] = rand() & 0xFF;
        s->spin[1] = rand() & 0xFF;
        s->spin[2] = rand() & 0xFF;
        s->t = 0;
    }
    n = *p;
    p += 2;
    for (i = 0; i < n; p += 10, i++, s++) {
        v = (SVECTOR *)(verts + p[0]);
        s->pos.vx = s->pos.vy = s->pos.vz = 0;
        s->vel.vx = v->vx >> 4;
        s->vel.vy = rand() % 190 + 10;
        s->vel.vz = v->vz >> 4;
        s->rot.vx = s->rot.vy = s->rot.vz = 0;
        s->spin[0] = rand() & 0xFF;
        s->spin[1] = rand() & 0xFF;
        s->spin[2] = rand() & 0xFF;
        s->t = 0;
    }
}

void titan_begin(int targets, int attacker)
{
    SVECTOR mid;
    long unused[16]; /* the game's frame has these 64 bytes, which nothing touches */
    int i, j;

    battle_queue_tim(titan_texture, 0, 0, 0);
    battle_queue_load_image(&titan_clut_rect, titan_clut);
    titan_place.t[1] = 0;
    titan_place.t[0] = 0;
    titan_targets = targets;
    battle_targets_middle(targets, &mid);
    if (mid.vz < D_801518E4[attacker].node.pos.vz) {
        titan_place.t[2] = mid.vz + 3000;
        titan_turn.vy = 0x800;
    } else
        titan_place.t[2] = mid.vz - 3000;
    RotMatrixYXZ(&titan_turn, &titan_place);
    titan_body_shards_init();
    titan_slab_shards_init();
    battle_task_start(titan_timeline_task);
    titan_lifted = D_801517B4;
    for (i = 4; i < 10; i++) {
        titan_actor_places[i] = D_801518E4[i].node.pos;
        if (D_801517B4 >> i & 1)
            continue;
        for (j = 4; j < 10; j++)
            if (i != j && D_801517B4 >> j & 1 && D_801518E4[i].node.pos.vx == D_801518E4[j].node.pos.vx &&
                D_801518E4[i].node.pos.vz == D_801518E4[j].node.pos.vz)
                titan_lifted |= 1 << i;
    }
    if (rand() & 0x100)
        titan_camera_start(titan_camera_script0, &titan_place, attacker);
    else
        titan_camera_start(titan_camera_script1, &titan_place, attacker);
    D_800F8380 |= 8;
    func_8001C3C4(titan_targets, D_801517B4, titan_lifted);
}
