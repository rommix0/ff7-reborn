/* MAGIC/ANTLION.BIN: a sand pit opens under the party. The stage is drawn into VRAM (0x380, 0) and mapped onto a
 * funnel of 17 rings of 16 points that deepens, holds and closes (30, 60, 30 frames), with a swirl drawn over it; sand
 * grains fly up from it. The party sinks with the sand under them and their shadows follow; the targets are hit at
 * frame 15 of their slide, turned down the pit and faded out. A script moves the camera's eye and target meanwhile.
 * Sound 0x105 (and 0x17F, 0x27E). */

#include "magic.h"

typedef struct {
    unsigned char *data;
    unsigned int rgbc;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

/* An actor's weapon (0x40 bytes, D_800FA6D8): its animation's place, and a skeleton like the body's with one part. */
typedef struct {
    int anim_pos;
    void *parts[1];
    BattleNode bones[1];
    short x3C; /* the animation's argument; the bones, indexed up to it */
    unsigned char part_flags[1];
    unsigned char pad3F;
} BattleWeapon;
extern BattleWeapon D_800FA6D8[10];

typedef struct {
    unsigned char r, g, b, cd;
} CVECTOR;

typedef struct {
    unsigned int tag;
    unsigned int code[2];
} DR_AREA;

extern BattleVec D_80158D00, D_801031E8; /* the camera's eye and the point it looks at */
extern short D_80162084;
extern unsigned char D_800FAFDC;
extern void *D_8016209C; /* the stage's section 1 */

MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *TransposeMatrix(MATRIX *m0, MATRIX *m1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
long RotAverage4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                 long *p, long *flag);
void DpqColor(CVECTOR *v0, long p, CVECTOR *v1);
int VectorNormalS(VECTOR *v0, SVECTOR *v1);
int SquareRoot0(int a);
int rsin(int a);
int rcos(int a);
void ReadGeomOffset(long *x, long *y);
void SetGeomOffset(int x, int y);
void func_80044AC0(DR_ENV *dr, DRAWENV *env);     /* SetDrawEnv */
void func_80044978(DR_AREA *p, RECT *r);          /* SetDrawArea */
void func_800449FC(DR_OFFSET *p, short *ofs);     /* SetDrawOffset */
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_add_draw_mode(void *ot, unsigned short tpage);

/* Single GTE moves and commands for the drawer's C; the NATIVE forms run them on the PC's GTE. */
#ifdef NATIVE
unsigned int gte_read_ctrl(int reg);
#define gte_mtc2(reg, v) gte_write(reg, (v))
#define gte_mfc2(reg) ((int)gte_read(reg))
#define gte_cfc2(reg) ((int)gte_read_ctrl(reg))
#define gte_rtpt() gte_cmd(0x280030)
#define gte_rtps() gte_cmd(0x180001)
#define gte_nclip() gte_cmd(0x1400006)
#define gte_avsz3() gte_cmd(0x158002D)
#define gte_avsz4() gte_cmd(0x168002E)
#define gte_dpcs() gte_cmd(0x780010)
#define gte_dpct() gte_cmd(0xF8002A)
#else
#define gte_mtc2(reg, v) __asm__ volatile("mtc2 %z0, $" #reg : : "rJ"(v))
#define gte_mfc2(reg)                                                                                                  \
    ({                                                                                                                 \
        int _v;                                                                                                        \
        __asm__ volatile("mfc2 %0, $" #reg "\nnop" : "=r"(_v));                                                        \
        _v;                                                                                                            \
    })
#define gte_cfc2(reg)                                                                                                  \
    ({                                                                                                                 \
        int _v;                                                                                                        \
        __asm__ volatile("cfc2 %0, $" #reg "\nnop" : "=r"(_v));                                                        \
        _v;                                                                                                            \
    })
#define gte_rtpt() __asm__ volatile("nop\nnop\n.word 0x4A280030")
#define gte_rtps() __asm__ volatile("nop\nnop\n.word 0x4A180001")
#define gte_nclip() __asm__ volatile("nop\nnop\n.word 0x4B400006")
#define gte_avsz3() __asm__ volatile("nop\nnop\n.word 0x4B58002D")
#define gte_avsz4() __asm__ volatile("nop\nnop\n.word 0x4B68002E")
#define gte_dpcs() __asm__ volatile("nop\nnop\n.word 0x4A780010")
#define gte_dpct() __asm__ volatile("nop\nnop\n.word 0x4AF8002A")
#endif

/* A cell of the pit between two rings and two spokes: its corners, its sand (by frame) and its swirl (4 in turn). */
typedef struct {
    SVECTOR *v[4];
    POLY_GT4 sand[2];
    POLY_GT4 swirl[4];
} AntlionCell;

/* The pit, built over the TIM once it's loaded: 17 rings of 16 points from the middle out, the cells, and each
 * ring's colour. */
typedef struct {
    SVECTOR v[17][16];
    AntlionCell cells[16][16];
    unsigned int rgb[17];
} AntlionPit;

/* The scratchpad as the pit's drawers use it. */
typedef struct {
    int pad[6];
    long otz, p, flag;
    MATRIX m;
    VECTOR scale;
    CVECTOR c;
} AntlionDraw;

/* The scratchpad as a shadow uses it. */
typedef struct {
    SVECTOR rot;
    VECTOR scale;
    MATRIX m;
} AntlionShadow;

/* The scratchpad as a sinking target uses it. */
typedef struct {
    SVECTOR v;
    SVECTOR out;
    MATRIX m;
} AntlionSink;

/* The scratchpad as a grain uses it. */
typedef struct {
    SVECTOR v;
    MATRIX m;
    long otz, p, flag;
} AntlionGrain;

/* The scratchpad as the camera script uses it. */
typedef struct {
    SVECTOR a, b;
    VECTOR c;
} AntlionCamScratch;
#define CAM_SCRATCH ((AntlionCamScratch *)0x1F800000)

/* The eye or the target as the camera script moves it (0x2C bytes). */
typedef struct {
    short op;     /* the move running: 2 a line, 3 round the other point, 4 accelerating, 5 eased, 9 none */
    short frames; /* left */
    int dist;     /* from the other point */
    int step;
    short actor; /* followed, -1 none */
    short bone;
    SVECTOR pos; /* from the actor's point while one is followed */
    SVECTOR from; /* where a move started; 4: its acceleration */
    SVECTOR vel; /* a step; 5: the whole move */
    short ease;
} AntlionCam;

/* The camera script's task. */
typedef struct {
    short state, frame;
    int pad4[2];
    short *script;
    MATRIX *m; /* the script's points are under it; none: in the world */
    short actor; /* followed when a script names actor 0 */
} AntlionCamTask;

/* A party member's task: the actor rides in the state, which ends at -1. */
typedef struct {
    short actor, frame;
    SVECTOR pos;
    SVECTOR rot;
    short flags; /* the actor's flags25 as they were */
} AntlionSinker;

/* A grain of sand flying up. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short pad;
    short rise; /* shrinks by an eighth a frame */
} AntlionGrainTask;

typedef struct {
    short state, frame;
} AntlionTask;

extern unsigned char antlion_tim[]; /* the TIM: the pit is built over it once loaded */
extern SVECTOR antlion_pit_rot; /* the pit's turn */
extern MATRIX antlion_pit_matrix;  /* the pit's matrix: 2000 in front of the party */
extern BattleDraw antlion_stage_draw; /* the stage, drawn into the pit's texture */
extern TILE antlion_clear_tile; /* clears the texture */
extern POLY_FT4 antlion_texture_quad;
extern short antlion_camera_script[]; /* the camera script */
extern AntlionPit *antlion_pit;
extern MATRIX antlion_top_view;
extern MATRIX antlion_flatten;
extern RECT antlion_texture_rect; /* the pit's texture in VRAM */
extern int antlion_sand_buffer; /* which sand packets */
extern AntlionDraw *antlion_sand_scratch;
extern int antlion_swirl_buffer; /* which swirl packets */
extern AntlionDraw *antlion_swirl_scratch;
extern SVECTOR antlion_swirl_rot0, antlion_swirl_rot1; /* the two swirls' turns */
extern BattleDraw antlion_shadow_draw; /* a shadow */
extern AntlionShadow *antlion_shadow_scratch;
extern SVECTOR antlion_sink_rot; /* a sinking target's turn down the pit */
extern AntlionSink *antlion_sink_scratch;
extern CVECTOR antlion_grain_rgb; /* a grain's colour */
extern AntlionGrain *antlion_grain_scratch;
extern int antlion_grain_count;
extern DR_ENV antlion_draw_env;
extern DR_AREA antlion_draw_area;
extern DR_OFFSET antlion_draw_offset;
extern short antlion_offset[2];
extern AntlionCam antlion_eye; /* the eye */
extern AntlionCam antlion_target; /* the target */
extern AntlionCam *antlion_cam_cur, *antlion_cam_other; /* the one a script step moves, and the other */
extern MATRIX antlion_pit_view; /* the pit under the camera */
extern short antlion_targets; /* the targets */
extern int antlion_pit_size; /* the pit's size, 0x1000 open */
extern short antlion_script_vars[]; /* the script's variables, from 1 */

unsigned int *antlion_draw_stage(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p);
void antlion_begin(int targets, int attacker);
void antlion_camera_task(void);
int antlion_ease(int x, int k);
void antlion_render_texture(void);
void antlion_pit_build(void);
void antlion_pit_shape(int depth, int outer, int inner);
void antlion_pit_task(void);
int antlion_pit_depth(SVECTOR *pos);
void antlion_victim_task(void);
void antlion_grain_task(void);
void antlion_grains_task(void);
void antlion_member(int actor, int arg);

void antlion_start(int targets, int attacker)
{
    antlion_begin(targets, attacker);
}

/* A battle_draw_part for the stage's lists: textured triangles and quads, then gouraud ones, depth-cued by shade. */
#ifdef NON_MATCHING
/* Compiled C with libgte's inline macros (splat calls it hand-written for its cfc2), 688 instructions: this C does the
 * same work and was not tried against the macros' register moves. */
unsigned int *antlion_draw_stage(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p)
{
    unsigned char *verts = (unsigned char *)d->model + 4;
    unsigned char *polys = verts + *(int *)d->model;
    unsigned int tpage, c, rgb = 0, *z;
    int n, shift = 14 - depth;
    short *v;

    tpage = d->tpage | (((unsigned short *)polys)[1] & 0x19F);
    n = ((short *)polys)[0];
    for (v = (short *)(polys + 4); n > 0; n--, v += 8) {
        POLY_FT3 *t = (POLY_FT3 *)p;

        gte_mtc2(0, ((unsigned int *)(verts + v[0]))[0]);
        gte_mtc2(1, ((unsigned int *)(verts + v[0]))[1]);
        gte_mtc2(2, ((unsigned int *)(verts + v[1]))[0]);
        gte_mtc2(3, ((unsigned int *)(verts + v[1]))[1]);
        gte_mtc2(4, ((unsigned int *)(verts + v[2]))[0]);
        gte_mtc2(5, ((unsigned int *)(verts + v[2]))[1]);
        gte_rtpt();
        if (gte_cfc2(31) & 0x60000)
            continue;
        if (!(d->flags & 0x20)) {
            gte_nclip();
            if (gte_mfc2(24) <= 0)
                continue;
        }
        gte_avsz3();
        t->tag = 0x07000000;
        z = &ot[gte_mfc2(7) >> shift];
        addPrim(z, t);
        *(int *)&t->x0 = gte_mfc2(12);
        *(int *)&t->x1 = gte_mfc2(13);
        *(int *)&t->x2 = gte_mfc2(14);
        *(unsigned int *)&t->u0 = *(unsigned int *)&v[4];
        *(unsigned short *)&t->u1 = v[6];
        t->tpage = tpage;
        *(unsigned short *)&t->u2 = v[7];
        if (d->flags & 0x80) {
            c = ((unsigned char *)v)[6];
            rgb = c << 16 | c << 8 | 0x24000000 | c;
            if (d->shade) {
                gte_mtc2(6, rgb);
                gte_mtc2(8, (unsigned short)d->shade);
                gte_dpcs();
                *(unsigned int *)&t->r0 = gte_mfc2(22);
                t->code = 0x24;
            } else
                *(unsigned int *)&t->r0 = rgb;
        } else /* the game's grey here is whatever the last triangle left (always 0x80 set in this file) */
            *(unsigned int *)&t->r0 = rgb << 16 | rgb << 8 | 0x24000000 | rgb;
        if (d->flags & 8)
            t->code |= 2;
        p = (unsigned int *)(t + 1);
    }
    n = *(short *)v;
    for (v += 2; n > 0; n--, v += 10) {
        POLY_FT4 *q = (POLY_FT4 *)p;

        gte_mtc2(0, ((unsigned int *)(verts + v[0]))[0]);
        gte_mtc2(1, ((unsigned int *)(verts + v[0]))[1]);
        gte_mtc2(2, ((unsigned int *)(verts + v[1]))[0]);
        gte_mtc2(3, ((unsigned int *)(verts + v[1]))[1]);
        gte_mtc2(4, ((unsigned int *)(verts + v[2]))[0]);
        gte_mtc2(5, ((unsigned int *)(verts + v[2]))[1]);
        gte_rtpt();
        if (gte_cfc2(31) & 0x60000)
            continue;
        if (!(d->flags & 0x20)) {
            gte_nclip();
            if (gte_mfc2(24) < 0)
                continue;
        }
        *(int *)&q->x0 = gte_mfc2(12);
        *(int *)&q->x1 = gte_mfc2(13);
        *(int *)&q->x2 = gte_mfc2(14);
        gte_mtc2(0, ((unsigned int *)(verts + v[3]))[0]);
        gte_mtc2(1, ((unsigned int *)(verts + v[3]))[1]);
        gte_rtps();
        *(int *)&q->x3 = gte_mfc2(14);
        gte_avsz4();
        q->tag = 0x09000000;
        z = &ot[gte_mfc2(7) >> shift];
        addPrim(z, q);
        *(unsigned int *)&q->u0 = *(unsigned int *)&v[4];
        *(unsigned short *)&q->u1 = v[6];
        *(unsigned short *)&q->u2 = v[7];
        q->tpage = tpage;
        *(unsigned short *)&q->u3 = v[8];
        if (d->flags & 0x80) {
            c = ((unsigned char *)v)[0x12];
            rgb = c << 16 | c << 8 | 0x2C000000 | c;
            if (d->shade) {
                gte_mtc2(6, rgb);
                gte_mtc2(8, (unsigned short)d->shade);
                gte_dpcs();
                *(unsigned int *)&q->r0 = gte_mfc2(22);
                q->code = 0x2C;
            } else
                *(unsigned int *)&q->r0 = rgb;
        } else {
            rgb = d->shade & 0xFF;
            *(unsigned int *)&q->r0 = rgb << 16 | rgb << 8 | 0x2C000000 | rgb;
        }
        if (d->flags & 8)
            q->code |= 2;
        p = (unsigned int *)(q + 1);
    }
    n = *(short *)v;
    for (v += 2; n > 0; n--, v += 10) {
        POLY_G3 *g = (POLY_G3 *)p;
        unsigned int *col = (unsigned int *)&v[4];

        gte_mtc2(0, ((unsigned int *)(verts + v[0]))[0]);
        gte_mtc2(1, ((unsigned int *)(verts + v[0]))[1]);
        gte_mtc2(2, ((unsigned int *)(verts + v[1]))[0]);
        gte_mtc2(3, ((unsigned int *)(verts + v[1]))[1]);
        gte_mtc2(4, ((unsigned int *)(verts + v[2]))[0]);
        gte_mtc2(5, ((unsigned int *)(verts + v[2]))[1]);
        gte_rtpt();
        if (gte_cfc2(31) & 0x60000)
            continue;
        if (!(d->flags & 0x20)) {
            gte_nclip();
            if (gte_mfc2(24) < 0)
                continue;
        }
        gte_avsz3();
        g->tag = 0x06000000;
        z = &ot[gte_mfc2(7) >> shift];
        addPrim(z, g);
        *(int *)&g->x0 = gte_mfc2(12);
        *(int *)&g->x1 = gte_mfc2(13);
        *(int *)&g->x2 = gte_mfc2(14);
        if (d->shade) {
            gte_mtc2(20, col[0]);
            gte_mtc2(21, col[1]);
            gte_mtc2(22, col[2]);
            gte_mtc2(6, col[2]);
            gte_mtc2(8, (unsigned short)d->shade);
            gte_dpct();
            *(unsigned int *)&g->r0 = gte_mfc2(20);
            *(unsigned int *)&g->r1 = gte_mfc2(21);
            *(unsigned int *)&g->r2 = gte_mfc2(22);
        } else {
            *(unsigned int *)&g->r0 = col[0];
            *(unsigned int *)&g->r1 = col[1];
            *(unsigned int *)&g->r2 = col[2];
        }
        if (d->flags & 8)
            g->code |= 2;
        p = (unsigned int *)(g + 1);
    }
    n = *(short *)v;
    for (v += 2; n > 0; n--, v += 12) {
        POLY_G4 *g = (POLY_G4 *)p;
        unsigned int *col = (unsigned int *)&v[4];

        gte_mtc2(0, ((unsigned int *)(verts + v[0]))[0]);
        gte_mtc2(1, ((unsigned int *)(verts + v[0]))[1]);
        gte_mtc2(2, ((unsigned int *)(verts + v[1]))[0]);
        gte_mtc2(3, ((unsigned int *)(verts + v[1]))[1]);
        gte_mtc2(4, ((unsigned int *)(verts + v[2]))[0]);
        gte_mtc2(5, ((unsigned int *)(verts + v[2]))[1]);
        gte_rtpt();
        if (gte_cfc2(31) & 0x60000)
            continue;
        if (!(d->flags & 0x20)) {
            gte_nclip();
            if (gte_mfc2(24) < 0)
                continue;
        }
        *(int *)&g->x0 = gte_mfc2(12);
        *(int *)&g->x1 = gte_mfc2(13);
        *(int *)&g->x2 = gte_mfc2(14);
        gte_mtc2(0, ((unsigned int *)(verts + v[3]))[0]);
        gte_mtc2(1, ((unsigned int *)(verts + v[3]))[1]);
        gte_rtps();
        *(int *)&g->x3 = gte_mfc2(14);
        gte_avsz4();
        g->tag = 0x08000000;
        z = &ot[gte_mfc2(7) >> shift];
        addPrim(z, g);
        if (d->shade) {
            gte_mtc2(20, col[0]);
            gte_mtc2(21, col[1]);
            gte_mtc2(22, col[2]);
            gte_mtc2(6, col[2]);
            gte_mtc2(8, (unsigned short)d->shade);
            gte_dpct();
            *(unsigned int *)&g->r0 = gte_mfc2(20);
            *(unsigned int *)&g->r1 = gte_mfc2(21);
            *(unsigned int *)&g->r2 = gte_mfc2(22);
            gte_mtc2(6, col[3]);
            gte_mtc2(8, (unsigned short)d->shade);
            gte_dpcs();
            *(unsigned int *)&g->r3 = gte_mfc2(22);
        } else {
            *(unsigned int *)&g->r0 = col[0];
            *(unsigned int *)&g->r1 = col[1];
            *(unsigned int *)&g->r2 = col[2];
            *(unsigned int *)&g->r3 = col[3];
        }
        if (d->flags & 8)
            g->code |= 2;
        p = (unsigned int *)(g + 1);
    }
    return p;
}
#else
INCLUDE_ASM("asm/magic/antlion/nonmatchings/antlion", antlion_draw_stage);
#endif

/* Draws the stage under m into the pit's texture at r, a black frame first. */
void antlion_draw_texture(MATRIX *m, RECT *r)
{
    long ox, oy;

    func_80044AC0(&antlion_draw_env, &D_800FAFF4[D_800F8368 ^ 1].draw);
    AddPrim(&D_801517C0->tail[5], &antlion_draw_env);
    antlion_texture_quad.x1 = antlion_texture_quad.x3 = r->w;
    antlion_texture_quad.y2 = antlion_texture_quad.y3 = r->h;
    AddPrim(&D_801517C0->tail[5], &antlion_texture_quad);
    ReadGeomOffset(&ox, &oy);
    SetGeomOffset(r->w / 2, r->h / 2);
    SetRotMatrix(m);
    SetTransMatrix(m);
    antlion_stage_draw.model = D_8016209C;
    D_80163C74 = antlion_draw_stage(&antlion_stage_draw, &D_801517C0->tail[5], 0, D_80163C74);
    SetGeomOffset(ox, oy);
    antlion_clear_tile.w = r->w;
    antlion_clear_tile.h = r->h;
    AddPrim(&D_801517C0->tail[5], &antlion_clear_tile);
    func_80044978(&antlion_draw_area, r);
    AddPrim(&D_801517C0->tail[5], &antlion_draw_area);
    antlion_offset[0] = r->x;
    antlion_offset[1] = r->y;
    func_800449FC(&antlion_draw_offset, antlion_offset);
    AddPrim(&D_801517C0->tail[5], &antlion_draw_offset);
}

/* The camera script's next value: negative, one of its variables. */
int antlion_script_value(short **pc)
{
    int v = *(*pc)++;

    if (v < 0)
        v = antlion_script_vars[-v];
    return v;
}

/* Eases x (0-0x1000): each 0x100 of k folds it through a quarter sine (k negative: from the other end), the low byte
 * blends the last fold with x. */
#ifdef NON_MATCHING
/* Two registers: the game keeps the running x in a0 where the folds start from the other end, this C its copy. */
int antlion_ease(int x, int k)
{
    int x0 = x, n, i;

    if (k > 0) {
        n = k >> 8;
        for (i = 0; i < n; i++)
            x = rsin(x / 4);
    } else if (k < 0) {
        k = -k;
        n = k >> 8;
        x = 0x1000 - x;
        for (i = 0; i < n; i++)
            x = rsin(x / 4);
        x = 0x1000 - x;
    } else
        return x;
    n = (k & 0xFF) + 1;
    return (x * n + x0 * (0x100 - n)) >> 8;
}
#else
INCLUDE_ASM("asm/magic/antlion/nonmatchings/antlion", antlion_ease);
#endif

/* Where an actor's bone (-1: the actor) is under m. */
void antlion_point_under(int actor, int bone, MATRIX *m, SVECTOR *out)
{
    MATRIX t;

    if (bone != -1)
        battle_bone_position(actor, bone, out);
    else {
        out->vx = D_801518E4[actor].node.pos.vx;
        out->vy = D_801518E4[actor].node.pos.vy;
        out->vz = D_801518E4[actor].node.pos.vz;
    }
    out->vx -= m->t[0];
    out->vy -= m->t[1];
    out->vz -= m->t[2];
    TransposeMatrix(m, &t);
    ApplyMatrixSV(&t, out, out);
}

/* Runs the camera script: each step moves the eye or the target (op 0x40) for some frames; then both are placed. */
#ifdef NON_MATCHING
/* 1001 instructions and two switches: this C does the same work, not tried against the game's yet. */
void antlion_camera_task(void)
{
    AntlionCamTask *t = (AntlionCamTask *)&D_80162978[D_8015169C];
    AntlionCamScratch *s = CAM_SCRATCH;
    long unused[64];
    long flag;
    unsigned short op;
    int i;

    if (D_80062D98)
        goto place;
    if (!t->frame) {
        antlion_eye.actor = -1;
        antlion_target.actor = -1;
        antlion_eye.frames = 0;
        antlion_target.frames = 0;
        t->frame = 1;
    }
    while (!antlion_eye.frames || !antlion_target.frames) {
        op = *t->script++;
        if (op & 0x40) {
            antlion_cam_cur = &antlion_eye;
            antlion_cam_other = &antlion_target;
        } else {
            antlion_cam_cur = &antlion_target;
            antlion_cam_other = &antlion_eye;
        }
        antlion_cam_cur->op = op & 0xFF3F;
        switch (antlion_cam_cur->op) {
        case 1:
            antlion_cam_cur->pos.vx = *t->script++;
            antlion_cam_cur->pos.vy = *t->script++;
            antlion_cam_cur->pos.vz = *t->script++;
            break;
        case 2:
            antlion_cam_cur->frames = antlion_script_value(&t->script);
            antlion_cam_cur->vel.vx = ((short)*t->script++ - antlion_cam_cur->pos.vx) / antlion_cam_cur->frames;
            antlion_cam_cur->vel.vy = ((short)*t->script++ - antlion_cam_cur->pos.vy) / antlion_cam_cur->frames;
            antlion_cam_cur->vel.vz = ((short)*t->script++ - antlion_cam_cur->pos.vz) / antlion_cam_cur->frames;
            break;
        case 3:
            s->a.vx = antlion_cam_other->pos.vx - antlion_cam_cur->pos.vx;
            s->a.vy = antlion_cam_other->pos.vy - antlion_cam_cur->pos.vy;
            s->a.vz = antlion_cam_other->pos.vz - antlion_cam_cur->pos.vz;
            antlion_cam_cur->dist = SquareRoot0(s->a.vx * s->a.vx + s->a.vy * s->a.vy + s->a.vz * s->a.vz);
            antlion_cam_cur->from = antlion_cam_cur->pos;
            antlion_cam_cur->frames = antlion_script_value(&t->script);
            s->a.vx = *t->script++;
            s->a.vy = *t->script++;
            s->a.vz = *t->script++;
            antlion_cam_cur->vel.vx = (s->a.vx - antlion_cam_cur->pos.vx) / antlion_cam_cur->frames;
            antlion_cam_cur->vel.vy = (s->a.vy - antlion_cam_cur->pos.vy) / antlion_cam_cur->frames;
            antlion_cam_cur->vel.vz = (s->a.vz - antlion_cam_cur->pos.vz) / antlion_cam_cur->frames;
            if (antlion_cam_other->op == 2) {
                s->b.vx = antlion_cam_other->pos.vx + antlion_cam_other->vel.vx * antlion_cam_cur->frames;
                s->b.vy = antlion_cam_other->pos.vy + antlion_cam_other->vel.vy * antlion_cam_cur->frames;
                s->b.vz = antlion_cam_other->pos.vz + antlion_cam_other->vel.vz * antlion_cam_cur->frames;
            } else {
                s->b.vx = antlion_cam_other->pos.vx;
                s->b.vy = antlion_cam_other->pos.vy;
                s->b.vz = antlion_cam_other->pos.vz;
            }
            s->a.vx -= s->b.vx;
            s->a.vy -= s->b.vy;
            s->a.vz -= s->b.vz;
            antlion_cam_cur->step = (SquareRoot0(s->a.vx * s->a.vx + s->a.vy * s->a.vy + s->a.vz * s->a.vz) -
                                antlion_cam_cur->dist) /
                               antlion_cam_cur->frames;
            break;
        case 4:
            antlion_cam_cur->frames = antlion_script_value(&t->script);
            s->a.vx = *t->script++ - antlion_cam_cur->pos.vx;
            s->a.vy = *t->script++ - antlion_cam_cur->pos.vy;
            s->a.vz = *t->script++ - antlion_cam_cur->pos.vz;
            antlion_cam_cur->from.vx = (s->a.vx - antlion_cam_cur->vel.vx * antlion_cam_cur->frames) * 2 /
                                  (antlion_cam_cur->frames * antlion_cam_cur->frames);
            antlion_cam_cur->from.vy = (s->a.vy - antlion_cam_cur->vel.vy * antlion_cam_cur->frames) * 2 /
                                  (antlion_cam_cur->frames * antlion_cam_cur->frames);
            antlion_cam_cur->from.vz = (s->a.vz - antlion_cam_cur->vel.vz * antlion_cam_cur->frames) * 2 /
                                  (antlion_cam_cur->frames * antlion_cam_cur->frames);
            break;
        case 5:
            antlion_cam_cur->frames = antlion_script_value(&t->script);
            antlion_cam_cur->dist = 0;
            antlion_cam_cur->from.vy = antlion_cam_cur->pos.vy;
            antlion_cam_cur->from.vz = antlion_cam_cur->pos.vz;
            antlion_cam_cur->ease = *t->script++;
            antlion_cam_cur->from.vx = antlion_cam_cur->pos.vx;
            antlion_cam_cur->step = 0x1000 / antlion_cam_cur->frames;
            antlion_cam_cur->vel.vx = *t->script++ - antlion_cam_cur->pos.vx;
            antlion_cam_cur->vel.vy = *t->script++ - antlion_cam_cur->pos.vy;
            antlion_cam_cur->vel.vz = *t->script++ - antlion_cam_cur->pos.vz;
            break;
        case 6:
            antlion_cam_cur->actor = *t->script++;
            if (!antlion_cam_cur->actor)
                antlion_cam_cur->actor = t->actor;
            antlion_cam_cur->bone = *t->script++;
            antlion_point_under(antlion_cam_cur->actor, antlion_cam_cur->bone, t->m, &s->a);
            antlion_cam_cur->pos.vx -= s->a.vx;
            antlion_cam_cur->pos.vy -= s->a.vy;
            antlion_cam_cur->pos.vz -= s->a.vz;
            break;
        case 7:
            antlion_point_under(antlion_cam_cur->actor, antlion_cam_cur->bone, t->m, &s->a);
            antlion_cam_cur->pos.vx += s->a.vx;
            antlion_cam_cur->pos.vy += s->a.vy;
            antlion_cam_cur->actor = -1;
            antlion_cam_cur->pos.vz += s->a.vz;
            break;
        case 8:
            D_80162084 = *t->script++;
            break;
        case 0:
        case 9:
            antlion_cam_cur->frames = antlion_script_value(&t->script);
            break;
        default:
            t->state = -1;
            return;
        }
    }
    antlion_cam_cur = &antlion_eye;
    antlion_cam_other = &antlion_target;
    for (i = 0; i < 2; i++) {
        switch (antlion_cam_cur->op) {
        case 4:
            antlion_cam_cur->vel.vx += antlion_cam_cur->from.vx;
            antlion_cam_cur->vel.vy += antlion_cam_cur->from.vy;
            antlion_cam_cur->vel.vz += antlion_cam_cur->from.vz;
        case 2:
            antlion_cam_cur->pos.vx += antlion_cam_cur->vel.vx;
            antlion_cam_cur->pos.vy += antlion_cam_cur->vel.vy;
            antlion_cam_cur->pos.vz += antlion_cam_cur->vel.vz;
            break;
        case 3:
            antlion_cam_cur->from.vx += antlion_cam_cur->vel.vx;
            antlion_cam_cur->from.vy += antlion_cam_cur->vel.vy;
            antlion_cam_cur->from.vz += antlion_cam_cur->vel.vz;
            antlion_cam_cur->dist += antlion_cam_cur->step;
            s->c.vx = antlion_cam_other->pos.vx - antlion_cam_cur->from.vx;
            s->c.vy = antlion_cam_other->pos.vy - antlion_cam_cur->from.vy;
            s->c.vz = antlion_cam_other->pos.vz - antlion_cam_cur->from.vz;
            VectorNormalS(&s->c, &s->a);
            antlion_cam_cur->pos.vx = antlion_cam_other->pos.vx - (s->a.vx * antlion_cam_cur->dist >> 12);
            antlion_cam_cur->pos.vy = antlion_cam_other->pos.vy - (s->a.vy * antlion_cam_cur->dist >> 12);
            antlion_cam_cur->pos.vz = antlion_cam_other->pos.vz - (s->a.vz * antlion_cam_cur->dist >> 12);
            break;
        case 5: {
            int e;

            antlion_cam_cur->dist += antlion_cam_cur->step;
            e = antlion_ease(antlion_cam_cur->dist, antlion_cam_cur->ease);
            antlion_cam_cur->pos.vx = antlion_cam_cur->from.vx + (antlion_cam_cur->vel.vx * e >> 12);
            antlion_cam_cur->pos.vy = antlion_cam_cur->from.vy + (antlion_cam_cur->vel.vy * e >> 12);
            antlion_cam_cur->pos.vz = antlion_cam_cur->from.vz + (antlion_cam_cur->vel.vz * e >> 12);
            break;
        }
        }
        antlion_cam_cur = &antlion_target;
        antlion_cam_other = &antlion_eye;
        antlion_cam_cur->frames--;
    }
place:
    if (t->m) {
        if (antlion_eye.op != 9) {
            SetRotMatrix(t->m);
            SetTransMatrix(t->m);
            if (antlion_eye.actor == -1)
                RotTrans(&antlion_eye.pos, &s->c, &flag);
            else {
                antlion_point_under(antlion_eye.actor, antlion_eye.bone, t->m, &s->a);
                s->a.vx += antlion_eye.pos.vx;
                s->a.vy += antlion_eye.pos.vy;
                s->a.vz += antlion_eye.pos.vz;
                SetRotMatrix(t->m);
                SetTransMatrix(t->m);
                RotTrans(&s->a, &s->c, &flag);
            }
            D_80158D00.x = s->c.vx;
            D_80158D00.y = s->c.vy;
            D_80158D00.z = s->c.vz;
        }
        if (antlion_target.op == 9)
            return;
        if (antlion_target.actor == -1)
            RotTrans(&antlion_target.pos, &s->c, &flag);
        else {
            antlion_point_under(antlion_target.actor, antlion_target.bone, t->m, &s->a);
            s->a.vx += antlion_target.pos.vx;
            s->a.vy += antlion_target.pos.vy;
            s->a.vz += antlion_target.pos.vz;
            SetRotMatrix(t->m);
            SetTransMatrix(t->m);
            RotTrans(&s->a, &s->c, &flag);
        }
        D_801031E8.x = s->c.vx;
        D_801031E8.y = s->c.vy;
        D_801031E8.z = s->c.vz;
        return;
    }
    if (antlion_eye.op != 9)
        *(SVECTOR *)&D_80158D00 = antlion_eye.pos;
    if (antlion_target.op != 9)
        *(SVECTOR *)&D_801031E8 = antlion_target.pos;
}
#else
INCLUDE_ASM("asm/magic/antlion/nonmatchings/antlion", antlion_camera_task);
#endif

void antlion_camera_start(short *script, MATRIX *m, int actor)
{
    AntlionCamTask *t = (AntlionCamTask *)&D_80162978[battle_task_start(antlion_camera_task)];

    t->script = script;
    t->m = m;
    t->actor = actor;
}

/* Draws the stage, flattened and seen from straight above the pit, into the pit's texture. */
#ifdef NON_MATCHING
/* The game stores the matrix's two scales through their own addresses, this C through one base register. */
void antlion_render_texture(void)
{
    MATRIX m;

    antlion_flatten.m[2][2] = antlion_flatten.m[0][0] = antlion_pit_matrix.m[0][0];
    if (antlion_pit_rot.vy)
        antlion_flatten.t[2] = antlion_pit_matrix.t[2];
    else
        antlion_flatten.t[2] = -antlion_pit_matrix.t[2];
    CompMatrix(&antlion_top_view, &antlion_flatten, &m);
    antlion_draw_texture(&m, &antlion_texture_rect);
}
#else
INCLUDE_ASM("asm/magic/antlion/nonmatchings/antlion", antlion_render_texture);
#endif

/* Builds the pit flat: its cells' corners and packets, the swirl's texture coordinates, its points and colours. */
#ifdef NON_MATCHING
/* The first loop's induction variables: the game recomputes seg+1 and the angles each pass, GCC strength-reduces them. */
void antlion_pit_build(void)
{
    AntlionCell *c;
    int ring, seg, k, r, r2;

    for (ring = 0, r = 0; ring < 16; ring++, r += 4) {
        r2 = r + 4;
        if (r2 >= 64)
            r2 = 63;
        for (seg = 0; seg < 16; seg++) {
            c = &antlion_pit->cells[ring][seg];
            c->v[0] = &antlion_pit->v[ring][seg];
            c->v[1] = &antlion_pit->v[ring][(seg + 1) % 16];
            c->v[2] = &antlion_pit->v[ring + 1][seg];
            c->v[3] = &antlion_pit->v[ring + 1][(seg + 1) % 16];
            for (k = 0; k < 2; k++) {
                c->sand[k].tag = 0x0C000000;
                c->sand[k].tpage = 0x12E;
            }
            for (k = 0; k < 4; k++) {
                c->swirl[k].tag = 0x0C000000;
                c->swirl[k].u0 = (r * rsin(seg << 8) >> 11) - 0x80;
                c->swirl[k].v0 = (r * rcos(seg << 8) >> 11) - 0x80;
                c->swirl[k].u1 = (r * rsin((seg + 1) << 8) >> 11) - 0x80;
                c->swirl[k].v1 = (r * rcos((seg + 1) << 8) >> 11) - 0x80;
                c->swirl[k].u2 = (r2 * rsin(seg << 8) >> 11) - 0x80;
                c->swirl[k].v2 = (r2 * rcos(seg << 8) >> 11) - 0x80;
                c->swirl[k].u3 = (r2 * rsin((seg + 1) << 8) >> 11) - 0x80;
                c->swirl[k].tpage = 0xAC;
                c->swirl[k].clut = 0x3FF0;
                c->swirl[k].v3 = (r2 * rcos((seg + 1) << 8) >> 11) - 0x80;
            }
        }
    }
    for (ring = 0; ring < 17; ring++) {
        r = ring < 16 ? ring << 8 : 0xFC0;
        for (seg = 0; seg < 16; seg++) {
            antlion_pit->v[ring][seg].vy = 0;
            antlion_pit->v[ring][seg].vx = r * rsin(seg << 8) >> 12;
            antlion_pit->v[ring][seg].vz = -r * rcos(seg << 8) >> 12;
        }
        antlion_pit->rgb[ring] = 0x3C808080;
    }
    antlion_pit_size = 0;
}
#else
INCLUDE_ASM("asm/magic/antlion/nonmatchings/antlion", antlion_pit_build);
#endif

/* Gives the pit its depth (eased by ring) and its rings their grey, from outer at the rim to inner at the bottom. */
#ifdef NON_MATCHING
/* Loop invariants: the game keeps 0x1000 in a register and subtracts inner - outer each pass, this C the reverse. */
void antlion_pit_shape(int depth, int outer, int inner)
{
    int ring, seg, e, y, c, fade = (depth << 12) / 1000;

    for (ring = 0; ring < 16; ring++) {
        e = antlion_ease((ring << 12) / 15, -0x3FF);
        y = depth * (0x1000 - e) >> 12;
        for (seg = 0; seg < 16; seg++)
            antlion_pit->v[ring][seg].vy = y;
        c = outer + ((inner - outer) * (fade * e >> 12) >> 12);
        antlion_pit->rgb[ring] = c | (c << 8 | 0x3C000000) | c << 16;
    }
}
#else
INCLUDE_ASM("asm/magic/antlion/nonmatchings/antlion", antlion_pit_shape);
#endif

/* Draws the pit's sand under m, sized by antlion_pit_size. */
void antlion_pit_draw_sand(MATRIX *m)
{
    AntlionCell *c;
    POLY_GT4 *p;
    int ring, seg, r, r2;

    antlion_sand_scratch->scale.vx = antlion_sand_scratch->scale.vy = antlion_sand_scratch->scale.vz = antlion_pit_size;
    antlion_sand_scratch->m = *m;
    ScaleMatrix(&antlion_sand_scratch->m, &antlion_sand_scratch->scale);
    SetRotMatrix(&antlion_sand_scratch->m);
    SetTransMatrix(&antlion_sand_scratch->m);
    for (ring = 0; ring < 16; ring++) {
        r = ring * 4;
        r2 = r + 4;
        if (r2 >= 64)
            r2 = 63;
        for (seg = 0; seg < 16; seg++) {
            c = &antlion_pit->cells[ring][seg];
            p = &c->sand[antlion_sand_buffer];
            antlion_sand_scratch->otz = RotAverage4(c->v[0], c->v[1], c->v[2], c->v[3], (long *)&p->x0, (long *)&p->x1,
                                          (long *)&p->x2, (long *)&p->x3, &antlion_sand_scratch->p, &antlion_sand_scratch->flag);
            if (antlion_sand_scratch->flag & 0x60000)
                continue;
            c->sand[antlion_sand_buffer].u0 = ((r * rsin(seg << 8) >> 12) * antlion_pit_size >> 12) + 0x40;
            c->sand[antlion_sand_buffer].v0 = ((r * rcos(seg << 8) >> 11) * antlion_pit_size >> 12) - 0x80;
            c->sand[antlion_sand_buffer].u1 = ((r * rsin((seg + 1) << 8) >> 12) * antlion_pit_size >> 12) + 0x40;
            c->sand[antlion_sand_buffer].v1 = ((r * rcos((seg + 1) << 8) >> 11) * antlion_pit_size >> 12) - 0x80;
            c->sand[antlion_sand_buffer].u2 = ((r2 * rsin(seg << 8) >> 12) * antlion_pit_size >> 12) + 0x40;
            c->sand[antlion_sand_buffer].v2 = ((r2 * rcos(seg << 8) >> 11) * antlion_pit_size >> 12) - 0x80;
            c->sand[antlion_sand_buffer].u3 = ((r2 * rsin((seg + 1) << 8) >> 12) * antlion_pit_size >> 12) + 0x40;
            c->sand[antlion_sand_buffer].v3 = ((r2 * rcos((seg + 1) << 8) >> 11) * antlion_pit_size >> 12) - 0x80;
            *(unsigned int *)&c->sand[antlion_sand_buffer].r0 = *(unsigned int *)&c->sand[antlion_sand_buffer].r1 = antlion_pit->rgb[ring];
            *(unsigned int *)&c->sand[antlion_sand_buffer].r2 = *(unsigned int *)&c->sand[antlion_sand_buffer].r3 =
                antlion_pit->rgb[ring + 1];
            AddPrim(&D_801517C0->tail[2], &c->sand[antlion_sand_buffer]);
        }
    }
    antlion_sand_buffer ^= 1;
}

/* Grows the pit (30 frames), keeps it (60) and closes it (30), then ends. */
#ifdef NON_MATCHING
/* Register choice and the tail GCC shares between the opening and closing branches. */
void antlion_pit_task(void)
{
    AntlionTask *t = (AntlionTask *)&D_80162978[D_8015169C];
    int frame = t->frame, f, e;

    if (!frame) {
        antlion_render_texture();
        antlion_pit_build();
        t->frame++;
        return;
    }
    if ((f = frame) < 30) {
        antlion_pit_size = (f << 12) / 30;
        e = antlion_ease(antlion_pit_size, 0x3FF);
        antlion_pit_shape(e * 1000 >> 12, (-(e * 80) >> 12) + 0x80, 0x80);
    } else if ((f -= 30) < 60)
        antlion_pit_size = 0x1000;
    else if ((f = frame - 90) < 30) {
        antlion_pit_size = ((30 - f) << 12) / 30;
        e = antlion_ease(antlion_pit_size, 0);
        antlion_pit_shape(e * 1000 >> 12, (-(e * 80) >> 12) + 0x80, 0x80);
    } else {
        t->state = -1;
        return;
    }
    if (!D_80062D98)
        t->frame++;
}
#else
INCLUDE_ASM("asm/magic/antlion/nonmatchings/antlion", antlion_pit_task);
#endif

/* Draws the sand for 120 frames. */
void antlion_sand_task(void)
{
    AntlionTask *t = (AntlionTask *)&D_80162978[D_8015169C];

    if (t->frame < 120)
        antlion_pit_draw_sand(&antlion_pit_view);
    else {
        t->state = -1;
        return;
    }
    if (!D_80062D98)
        t->frame++;
}

/* Draws the swirl under m over the sand, its rings' greys faded by fog. */
void antlion_pit_draw_swirl(MATRIX *m, int fog)
{
    AntlionCell *c;
    POLY_GT4 *p;
    int ring, seg;

    antlion_swirl_scratch->scale.vx = antlion_swirl_scratch->scale.vy = antlion_swirl_scratch->scale.vz = antlion_pit_size;
    antlion_swirl_scratch->m = *m;
    ScaleMatrix(&antlion_swirl_scratch->m, &antlion_swirl_scratch->scale);
    SetRotMatrix(&antlion_swirl_scratch->m);
    SetTransMatrix(&antlion_swirl_scratch->m);
    battle_add_draw_mode(&D_801517C0->tail[2], 0x40);
    for (ring = 0; ring < 16; ring++) {
        for (seg = 0; seg < 16; seg++) {
            c = &antlion_pit->cells[ring][seg];
            p = &c->swirl[antlion_swirl_buffer];
            antlion_swirl_scratch->otz = RotAverage4(c->v[0], c->v[1], c->v[2], c->v[3], (long *)&p->x0, (long *)&p->x1,
                                          (long *)&p->x2, (long *)&p->x3, &antlion_swirl_scratch->p, &antlion_swirl_scratch->flag);
            if (antlion_swirl_scratch->flag & 0x60000)
                continue;
            SetFarColor(0, 0, 0);
            DpqColor((CVECTOR *)&antlion_pit->rgb[ring], fog, &antlion_swirl_scratch->c);
            antlion_swirl_scratch->c.cd = 0x3E;
            *(unsigned int *)&c->swirl[antlion_swirl_buffer].r0 = *(unsigned int *)&c->swirl[antlion_swirl_buffer].r1 =
                *(unsigned int *)&antlion_swirl_scratch->c;
            DpqColor((CVECTOR *)&antlion_pit->rgb[ring + 1], fog, &antlion_swirl_scratch->c);
            *(unsigned int *)&c->swirl[antlion_swirl_buffer].r2 = *(unsigned int *)&c->swirl[antlion_swirl_buffer].r3 =
                *(unsigned int *)&antlion_swirl_scratch->c;
            AddPrim(&D_801517C0->tail[2], &c->swirl[antlion_swirl_buffer]);
        }
    }
    antlion_swirl_buffer = (antlion_swirl_buffer + 1) & 3;
}

/* The swirl: two layers turning, fading in (30 frames), staying (60) and fading out (30). */
void antlion_swirl_task(void)
{
    AntlionTask *t = (AntlionTask *)&D_80162978[D_8015169C];
    long unused[2];
    MATRIX m;
    int f = t->frame, fog;

    if (f < 30)
        fog = 0x1000 - (f << 12) / 30;
    else if ((f -= 30) < 60)
        fog = 0;
    else if ((f -= 60) < 30)
        fog = (f << 12) / 30;
    else {
        t->state = -1;
        return;
    }
    RotMatrix(&antlion_swirl_rot0, &m);
    m.t[0] = m.t[1] = m.t[2] = 0;
    CompMatrix(&antlion_pit_view, &m, &m);
    antlion_pit_draw_swirl(&m, ((fog - 0x1000) << 11 >> 12) + 0x1000);
    antlion_swirl_rot0.vy += 0x100;
    RotMatrix(&antlion_swirl_rot1, &m);
    m.t[0] = m.t[1] = m.t[2] = 0;
    CompMatrix(&antlion_pit_view, &m, &m);
    antlion_pit_draw_swirl(&m, ((fog - 0x1000) << 11 >> 12) + 0x1000);
    antlion_swirl_rot1.vy += 0x80;
    if (!D_80062D98)
        t->frame++;
}

/* The pit's depth at pos (0 outside it or while it's shut). */
#ifdef NON_MATCHING
/* Register allocation of the ring, its fraction and the first depth. */
int antlion_pit_depth(SVECTOR *pos)
{
    int r, ring, a, frac;

    if (antlion_pit_size) {
        r = ((SquareRoot0(pos->vx * pos->vx + (pos->vz - antlion_pit_matrix.t[2]) * (pos->vz - antlion_pit_matrix.t[2])) / 64) << 12) /
            antlion_pit_size;
        ring = r / 4;
        if (ring < 16) {
            frac = (r - ring * 4) << 12;
            a = antlion_pit->v[ring][0].vy;
            return a + ((antlion_pit->v[ring + 1][0].vy - a) * (frac / 4) >> 12);
        }
    }
    return 0;
}
#else
INCLUDE_ASM("asm/magic/antlion/nonmatchings/antlion", antlion_pit_depth);
#endif

/* Keeps a party member on the sand and draws its shadow there. */
void antlion_ride(BattleModel *m, AntlionSinker *t)
{
    m->node.pos.vy = t->pos.vy + antlion_pit_depth(&m->node.pos);
    if (t->flags & 0x10)
        return;
    antlion_shadow_scratch->rot.vx = antlion_shadow_scratch->rot.vy = antlion_shadow_scratch->rot.vz = 0;
    RotMatrixYXZ(&antlion_shadow_scratch->rot, &antlion_shadow_scratch->m);
    if (m->shadow_z == -1) {
        antlion_shadow_scratch->m.t[0] = antlion_shadow_scratch->m.t[1] = -t->pos.vy;
        antlion_shadow_scratch->m.t[2] = 0;
    } else {
        antlion_shadow_scratch->m.t[0] = m->bones[0].pos.vx;
        antlion_shadow_scratch->m.t[1] = -t->pos.vy;
        antlion_shadow_scratch->m.t[2] = m->bones[0].pos.vz + m->shadow_z;
    }
    antlion_shadow_scratch->scale.vx = m->shadow_w;
    antlion_shadow_scratch->scale.vy = 0;
    antlion_shadow_scratch->scale.vz = m->shadow_l;
    ScaleMatrix(&antlion_shadow_scratch->m, &antlion_shadow_scratch->scale);
    CompMatrix(&m->node.m, &antlion_shadow_scratch->m, &antlion_shadow_scratch->m);
    SetRotMatrix(&antlion_shadow_scratch->m);
    SetTransMatrix(&antlion_shadow_scratch->m);
    battle_add_draw_mode(&D_801517C0->ot[4095], 0x20);
    D_80163C74 = battle_draw_part(&antlion_shadow_draw, &D_801517C0->ot[4095], 0, D_80163C74);
    battle_add_draw_mode(&D_801517C0->ot[4095], 0x40);
}

/* A party member not targeted: rides the sand for 120 frames, its own shadow off meanwhile. */
void antlion_bystander_task(void)
{
    AntlionSinker *t = (AntlionSinker *)&D_80162978[D_8015169C];
    BattleModel *m = &D_801518E4[t->actor];
    int f;

    if (D_80062D98)
        return;
    f = t->frame;
    if (!f) {
        t->pos = m->node.pos;
        t->flags = m->flags25;
        m->flags25 |= 0x10;
    } else if (f < 120) {
        antlion_ride(m, t);
        if (f == 119) {
            m->node.pos.vy = t->pos.vy;
            m->flags25 = (m->flags25 & 0xEB) | (t->flags & 0x14);
        }
    } else {
        t->actor = -1;
        return;
    }
    t->frame++;
}

/* A target: rides the sand, is hit at frame 15 and turned down into the pit for 60 frames, then fades out; put back
 * where it was and hidden at frame 90. */
#ifdef NON_MATCHING
/* Register allocation: the game's task, frame and weapon pointers sit one s-register over from this C's. */
void antlion_victim_task(void)
{
    AntlionSinker *t = (AntlionSinker *)&D_80162978[D_8015169C];
    BattleModel *m = &D_801518E4[t->actor];
    BattleWeapon *w = &D_800FA6D8[t->actor];
    int frame, f, e, i;

    if (D_80062D98)
        return;
    f = frame = t->frame;
    if (!frame) {
        t->pos = m->node.pos;
        t->rot = m->node.rot;
        t->flags = m->flags25;
        m->flags25 |= 0x10;
    } else if (frame < 90) {
        antlion_ride(m, t);
        if (f >= 15) {
            f -= 15;
            if (f < 60) {
                if (!f)
                    battle_queue_target_hit(t->actor);
                f = (f << 12) / 60;
                e = antlion_ease(f, -0x2FF);
                antlion_sink_rot.vy += f << 8 >> 12;
                RotMatrix(&antlion_sink_rot, &antlion_sink_scratch->m);
                antlion_sink_scratch->v.vx = t->pos.vx * (0x1000 - e) >> 12;
                antlion_sink_scratch->v.vy = 0;
                antlion_sink_scratch->v.vz = (t->pos.vz - antlion_pit_matrix.t[2]) * (0x1000 - e) >> 12;
                ApplyMatrixSV(&antlion_sink_scratch->m, &antlion_sink_scratch->v, &antlion_sink_scratch->out);
                m->node.pos.vx = antlion_sink_scratch->out.vx;
                m->node.rot.vy += 0x100;
                m->node.pos.vz = antlion_sink_scratch->out.vz + antlion_pit_matrix.t[2];
            } else if ((f = frame - 75) < 15) {
                f = (f << 12) / 15;
                m->far[2] = m->far[1] = m->far[0] = 0;
                m->x14 = f;
                for (i = 0; i < m->bone_count; i++)
                    m->part_flags[i] |= 8;
                for (i = 0; i < w->x3C; i++)
                    w->part_flags[i] |= 8;
                m->node.rot.vy += 0x100;
            }
        }
    } else {
        m->node.pos = t->pos;
        m->node.rot = t->rot;
        m->flags25 |= 2;
        t->actor = -1;
        return;
    }
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/antlion/nonmatchings/antlion", antlion_victim_task);
#endif

/* A grain of sand: a dot rising and drifting round the pit, fading from frame 10, 15 frames. */
#ifdef NON_MATCHING
/* Block order: the game puts the fading branch before the end, this C after; and the dot's corner stores. */
void antlion_grain_task(void)
{
    AntlionGrainTask *t = (AntlionGrainTask *)&D_80162978[D_8015169C];
    POLY_F4 *p = D_80163C74;
    int f = t->frame;
    unsigned short x, y;

    if (f < 10)
        *(unsigned int *)&p->r0 = *(unsigned int *)&antlion_grain_rgb;
    else if ((f -= 10) >= 5) {
        t->state = -1;
        return;
    } else {
        DpqColor(&antlion_grain_rgb, (f << 12) / 5, (CVECTOR *)&p->r0);
        p->code = 0x2A;
    }
    SetRotMatrix(&antlion_pit_view);
    SetTransMatrix(&antlion_pit_view);
    antlion_grain_scratch->otz = RotTransPers(&t->pos, (long *)&p->x0, &antlion_grain_scratch->p, &antlion_grain_scratch->flag);
    if (!(antlion_grain_scratch->flag & 0x60000)) {
        p->tag = 0x05000000;
        x = p->x0;
        y = p->y0;
        p->y2 = p->y3 = y + 2;
        p->x2 = x;
        p->x1 = p->x3 = x + 2;
        p->y1 = y;
        AddPrim(&D_801517C0->ot[antlion_grain_scratch->otz >> 2], p);
        D_80163C74 = p + 1;
    }
    if (D_80062D98)
        return;
    t->frame++;
    antlion_grain_scratch->v.vx = 0;
    antlion_grain_scratch->v.vy = 0x80;
    antlion_grain_scratch->v.vz = 0;
    RotMatrix(&antlion_grain_scratch->v, &antlion_grain_scratch->m);
    antlion_grain_scratch->v.vx = t->pos.vx;
    antlion_grain_scratch->v.vy = t->pos.vy + t->rise;
    antlion_grain_scratch->v.vz = t->pos.vz;
    ApplyMatrixSV(&antlion_grain_scratch->m, &antlion_grain_scratch->v, &t->pos);
    t->rise = t->rise * 7 >> 3;
}
#else
INCLUDE_ASM("asm/magic/antlion/nonmatchings/antlion", antlion_grain_task);
#endif

/* Throws grains of sand up from the pit while it's open, more as it opens and fewer as it closes. */
#ifdef NON_MATCHING
/* Register choice: the game's rate is in v0 in both ramps so the shift by 8 is shared, this C's is not. */
void antlion_grains_task(void)
{
    AntlionTask *t = (AntlionTask *)&D_80162978[D_8015169C];
    AntlionGrainTask *g;
    int f, n, a, r;

    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 30)
        n = (f << 12) / 30 * 0x300 >> 12;
    else if ((f -= 30) < 60)
        n = 0x300;
    else if ((f -= 60) < 30)
        n = (0x1000 - (f << 12) / 30) * 0x300 >> 12;
    else {
        t->state = -1;
        return;
    }
    antlion_grain_count += n;
    while (n >= 0x100) {
        n -= 0x100;
        g = (AntlionGrainTask *)&D_80162978[battle_task_start(antlion_grain_task)];
        a = rand() & 0xFFF;
        r = (antlion_pit_size << 12 >> 12) * (rand() & 0xFFF) >> 12;
        g->pos.vx = rsin(a) * r >> 12;
        g->pos.vz = rcos(a) * r >> 12;
        g->pos.vy = antlion_pit_depth(&g->pos);
        g->rise = -(rand() % 100 + 200);
    }
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/antlion/nonmatchings/antlion", antlion_grains_task);
#endif

/* For each party member shown and standing: a target's task or a bystander's. */
#ifdef NON_MATCHING
/* The new task's address: the game builds it in v1 after the call, this C folds it into the store. */
void antlion_member(int actor, int arg)
{
    unsigned char flags = D_801518E4[actor].flags25;
    BattleTask *b = D_80162978;

    if (!(flags & 0x80) || flags & 4 || flags & 2)
        return;
    b += battle_task_start(antlion_targets >> actor & 1 ? antlion_victim_task : antlion_bystander_task);
    b->s.state = actor;
}
#else
INCLUDE_ASM("asm/magic/antlion/nonmatchings/antlion", antlion_member);
#endif

/* The effect's frames: the pit, the swirl, the sand and the party at 5; at 125 it ends. */
void antlion_main_task(void)
{
    AntlionTask *t = (AntlionTask *)&D_80162978[D_8015169C];
    int f;

    CompMatrix(&D_800FA63C.m, &antlion_pit_matrix, &antlion_pit_view);
    if (D_80062D98)
        return;
    f = t->frame;
    if (f >= 5) {
        if ((f -= 5) < 30) {
            if (!f) {
                battle_task_start(antlion_pit_task);
                battle_task_start(antlion_swirl_task);
                battle_task_start(antlion_sand_task);
                battle_each_target(7, 0, 0, antlion_member);
                battle_task_start(antlion_grains_task);
                battle_sound(0x22, 0x40, 0x105, 0x17F, 0x27E);
            }
        } else if ((f -= 30) >= 60 && (f -= 60) >= 30) {
            D_800FAFDC = 0;
            t->state = -1;
            battle_sound(0x22, 0x40, 0, 0, 0);
        }
    }
    t->frame++;
}

#ifdef NON_MATCHING
/* Register allocation: the game keeps the targets in s0 and the pit's matrix in s1, this C the reverse. */
void antlion_begin(int targets, int attacker)
{
    SVECTOR unused;

    battle_queue_tim(antlion_tim, 0, 0, 0);
    antlion_targets = targets;
    antlion_pit_matrix.t[2] = -2000;
    RotMatrixYXZ(&antlion_pit_rot, &antlion_pit_matrix);
    rand();
    antlion_camera_start(antlion_camera_script, &antlion_pit_matrix, attacker);
    battle_task_start(antlion_main_task);
    D_800FAFDC = 1;
}
#else
INCLUDE_ASM("asm/magic/antlion/nonmatchings/antlion", antlion_begin);
#endif
