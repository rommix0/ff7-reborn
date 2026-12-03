/* MAGIC/STING.BIN: the camera task's switch table to 0x801B0040, the code to 0x801B485C, then its texture, model and
 * morph keys, camera script and sprites to 0x801CC88C, then bss. Two parts of an enemy's attack that always lands on
 * the actors 5 and 6. The first: the stage is drawn into VRAM, a script moves the camera, the ground shakes and dust
 * puffs rise either side; a model (twice: once as it is, once mirrored with its textures upside down) morphs through
 * its keys over 28 frames shedding dust where it moves, then the two actors drop out of sight. The second: the two
 * actors climb back out of the ground in a cloud of dust. Sounds 0x14C, 0x152, 0x278. GCC 2.6.3, ASPSX 2.21 with
 * --expand-div (its divides carry break checks), -G0. */

#include "magic.h"

/* battle_draw_sprite_set's set (battle_scene.c's BattleSpriteSet). */
typedef struct {
    unsigned char *data;
    unsigned int rgbc;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

typedef struct {
    unsigned int tag;
    unsigned int code[2];
} DR_AREA;

/* The camera's shake: up and down by size, growing over in frames, holding, dying away over out. */
typedef struct {
    short state, frame;
    short size, in, hold, out;
} StingShake;

/* A dust puff, or a spot puffs rise round. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short size;
} StingPuff;

/* One of the two actors going down or coming up: the actor rides in the state, which ends at -1. */
typedef struct {
    short actor, frame;
} StingActor;

typedef struct {
    short state, frame;
} StingTask;

extern BattleVec D_80158D00, D_801031E8; /* the camera's eye and the point it looks at */
extern short D_80162084;
extern unsigned char D_800FAFDC;
extern unsigned char D_80163B3C;
extern void *D_8016209C; /* the stage's section 1 */

MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *TransposeMatrix(MATRIX *m0, MATRIX *m1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
int VectorNormal(VECTOR *v0, VECTOR *v1);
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
void battle_matrix_relative(MATRIX *a, MATRIX *b, MATRIX *out);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);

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


/* The scratchpad as the camera script uses it. */
typedef struct {
    SVECTOR a, b;
    VECTOR c;
} StingCamScratch;
#define CAM_SCRATCH ((StingCamScratch *)0x1F800000)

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
} StingCam;

/* The camera script's task. */
typedef struct {
    short state, frame;
    int pad4[2];
    short *script;
    MATRIX *m; /* the script's points are under it; none: in the world */
    short actor; /* followed when a script names actor 0 */
} StingCamTask;

/* A party member's task: the actor rides in the state, which ends at -1. */

extern unsigned char sting_tim[]; /* the texture (a TIM) */
extern int sting_model[]; /* the model's part: its vertices' size, then the vertices (sting_model_verts) */
extern SVECTOR sting_model_verts[]; /* its vertices */
extern MATRIX sting_frame; /* the effect's frame: turned by sting_frame_rot */
extern SVECTOR sting_frame_rot;
extern BattleDraw sting_stage_draw; /* the stage, drawn into the texture */
extern TILE sting_clear_tile; /* clears the texture */
extern POLY_FT4 sting_texture_quad;
extern short sting_camera_script[]; /* the camera script */
extern MATRIX sting_sprite_m; /* a sprite's */
extern BattleSpriteSet sting_puff_sprites; /* a dust puff */
extern unsigned char D_801CC54C[]; /* its flipbook: [0] its frames */
extern MATRIX sting_top_view, sting_flatten; /* the stage seen from above, flattened */
extern RECT sting_texture_rect; /* the texture in VRAM */
extern int sting_model_dust_count; /* the model's dust, in 0x100ths of a puff */
extern int sting_model_dust_side; /* the side the next puff of it is on */
extern SVECTOR sting_model_rot; /* the model's turn */
extern VECTOR sting_model_dust_scale, sting_model_scale; /* its scale for the dust and as drawn */
extern BattleDraw sting_model_draw; /* the model */
extern SVECTOR *sting_model_keys[7]; /* its morph keys */
extern SVECTOR sting_model_draw_rot; /* its turn as drawn */
extern int sting_rise_dust, sting_sink_dust, sting_dust_count, sting_dust2_count; /* other dust, in 0x100ths of a puff */
extern DR_ENV sting_draw_env;
extern DR_AREA sting_draw_area;
extern DR_OFFSET sting_draw_offset;
extern short sting_offset[2];
extern StingCam sting_eye; /* the eye */
extern StingCam sting_target; /* the target */
extern StingCam *sting_cam_cur, *sting_cam_other; /* the one a script step moves, and the other */
extern SVECTOR sting_morph_deltas[]; /* the model's morph: each vertex's way to the next key */
extern MATRIX sting_frame_view; /* the effect's frame under the camera */
extern short sting_script_vars[]; /* the camera script's variables, from 1 */

void sting_begin(int targets, int attacker);
void sting_begin2(int targets, int attacker);
unsigned int *sting_draw_stage(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p);
void sting_camera_task(void);
int sting_ease(int x, int k);
unsigned int *sting_draw_stage_flipped(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p);
unsigned int *sting_draw_part_above_ground(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p, MATRIX *m, MATRIX *cam);

void sting_start(int targets, int attacker)
{
    sting_begin(targets, attacker);
}

void sting_start2(int targets, int attacker)
{
    sting_begin2(targets, attacker);
}

/* A battle_draw_part for the stage's lists: textured triangles and quads, then gouraud ones, depth-cued by shade. */
#ifdef NON_MATCHING
/* Compiled C with libgte's inline macros (splat calls it hand-written for its cfc2), 688 instructions: this C does the
 * same work and was not tried against the macros' register moves. */
unsigned int *sting_draw_stage(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p)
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
INCLUDE_ASM("asm/magic/sting/nonmatchings/sting", sting_draw_stage);
#endif


/* sting_draw_stage with each texture turned upside down: draws the reflection. */
#ifdef NON_MATCHING
/* Hand-written by splat's reading (libgte's inline macros, as sting_draw_stage): this C does the same work. */
unsigned int *sting_draw_stage_flipped(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p)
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
        t->v0 = 0xFE - t->v0;
        t->v1 = 0xFE - t->v1;
        t->v2 = 0xFE - t->v2;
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
        q->v0 = 0xFE - q->v0;
        q->v1 = 0xFE - q->v1;
        q->v2 = 0xFE - q->v2;
        q->v3 = 0xFE - q->v3;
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
INCLUDE_ASM("asm/magic/sting/nonmatchings/sting", sting_draw_stage_flipped);
#endif


/* A battle_draw_part for an actor's part that may be under the ground: its vertices are placed by m and any below the
 * ground raised to it, then drawn under cam; gouraud lists only. */
#ifdef NON_MATCHING
/* Hand-written by splat's reading (libgte's inline macros, as sting_draw_stage): this C does the same work. */
unsigned int *sting_draw_part_above_ground(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p, MATRIX *m, MATRIX *cam)
{
    VECTOR out;
    SVECTOR flat[510];
    long flag, opz, otz;
    SVECTOR *v = (SVECTOR *)((int *)d->model + 1);
    unsigned char *polys = (unsigned char *)v + *(int *)d->model;
    unsigned char *verts = (unsigned char *)flat;
    unsigned int *z;
    short *g;
    int i, n, shift = 14 - depth;

    SetRotMatrix(m);
    SetTransMatrix(m);
    for (i = 0; i < *(int *)d->model / 8; i++, v++) {
        RotTrans(v, &out, &flag);
        flat[i].vx = out.vx;
        flat[i].vy = out.vy > 0 ? 0 : out.vy;
        flat[i].vz = out.vz;
    }
    SetRotMatrix(cam);
    SetTransMatrix(cam);
    /* Past the textured lists' counts: the parts drawn here have none. */
    g = (short *)(polys + 8);
    n = g[0];
    for (g += 2, i = 0; i < n; i++, g += 10) {
        POLY_G3 *t = (POLY_G3 *)p;
        unsigned int *col = (unsigned int *)&g[4];

        gte_mtc2(0, ((unsigned int *)(verts + g[0]))[0]);
        gte_mtc2(1, ((unsigned int *)(verts + g[0]))[1]);
        gte_mtc2(2, ((unsigned int *)(verts + g[1]))[0]);
        gte_mtc2(3, ((unsigned int *)(verts + g[1]))[1]);
        gte_mtc2(4, ((unsigned int *)(verts + g[2]))[0]);
        gte_mtc2(5, ((unsigned int *)(verts + g[2]))[1]);
        gte_rtpt();
        flag = gte_cfc2(31);
        if (flag & 0x60000)
            continue;
        if (d->flags & 0x20)
            opz = 1;
        else {
            gte_nclip();
            opz = gte_mfc2(24);
        }
        if (opz <= 0)
            continue;
        gte_avsz3();
        t->tag = 0x06000000;
        otz = gte_mfc2(7);
        z = &ot[otz >> shift];
        addPrim(z, t);
        *(int *)&t->x0 = gte_mfc2(12);
        *(int *)&t->x1 = gte_mfc2(13);
        *(int *)&t->x2 = gte_mfc2(14);
        if (d->shade) {
            gte_mtc2(20, col[0]);
            gte_mtc2(21, col[1]);
            gte_mtc2(22, col[2]);
            gte_mtc2(6, col[2]);
            gte_mtc2(8, (unsigned short)d->shade);
            gte_dpct();
            *(unsigned int *)&t->r0 = gte_mfc2(20);
            *(unsigned int *)&t->r1 = gte_mfc2(21);
            *(unsigned int *)&t->r2 = gte_mfc2(22);
        } else {
            *(unsigned int *)&t->r0 = col[0];
            *(unsigned int *)&t->r1 = col[1];
            *(unsigned int *)&t->r2 = col[2];
        }
        if (d->flags & 8)
            t->code |= 2;
        p = (unsigned int *)(t + 1);
    }
    n = g[0];
    for (g += 2, i = 0; i < n; i++, g += 12) {
        POLY_G4 *q = (POLY_G4 *)p;
        unsigned int *col = (unsigned int *)&g[4];

        gte_mtc2(0, ((unsigned int *)(verts + g[0]))[0]);
        gte_mtc2(1, ((unsigned int *)(verts + g[0]))[1]);
        gte_mtc2(2, ((unsigned int *)(verts + g[1]))[0]);
        gte_mtc2(3, ((unsigned int *)(verts + g[1]))[1]);
        gte_mtc2(4, ((unsigned int *)(verts + g[2]))[0]);
        gte_mtc2(5, ((unsigned int *)(verts + g[2]))[1]);
        gte_rtpt();
        flag = gte_cfc2(31);
        if (flag & 0x60000)
            continue;
        if (d->flags & 0x20)
            opz = 1;
        else {
            gte_nclip();
            opz = gte_mfc2(24);
        }
        if (opz <= 0)
            continue;
        *(int *)&q->x0 = gte_mfc2(12);
        *(int *)&q->x1 = gte_mfc2(13);
        *(int *)&q->x2 = gte_mfc2(14);
        gte_mtc2(0, ((unsigned int *)(verts + g[3]))[0]);
        gte_mtc2(1, ((unsigned int *)(verts + g[3]))[1]);
        gte_rtps();
        *(int *)&q->x3 = gte_mfc2(14);
        gte_avsz4();
        otz = gte_mfc2(7);
        q->tag = 0x08000000;
        z = &ot[otz >> shift];
        addPrim(z, q);
        if (d->shade) {
            gte_mtc2(20, col[0]);
            gte_mtc2(21, col[1]);
            gte_mtc2(22, col[2]);
            gte_mtc2(6, col[2]);
            gte_mtc2(8, (unsigned short)d->shade);
            gte_dpct();
            *(unsigned int *)&q->r0 = gte_mfc2(20);
            *(unsigned int *)&q->r1 = gte_mfc2(21);
            *(unsigned int *)&q->r2 = gte_mfc2(22);
            gte_mtc2(6, col[3]);
            gte_mtc2(8, (unsigned short)d->shade);
            gte_dpcs();
            *(unsigned int *)&q->r3 = gte_mfc2(22);
        } else {
            *(unsigned int *)&q->r0 = col[0];
            *(unsigned int *)&q->r1 = col[1];
            *(unsigned int *)&q->r2 = col[2];
            *(unsigned int *)&q->r3 = col[3];
        }
        if (d->flags & 8)
            q->code |= 2;
        p = (unsigned int *)(q + 1);
    }
    return p;
}
#else
INCLUDE_ASM("asm/magic/sting/nonmatchings/sting", sting_draw_part_above_ground);
#endif

/* Draws the stage under m into the pit's texture at r, a black frame first. */
void sting_draw_texture(MATRIX *m, RECT *r)
{
    long ox, oy;

    func_80044AC0(&sting_draw_env, &D_800FAFF4[D_800F8368 ^ 1].draw);
    AddPrim(&D_801517C0->tail[5], &sting_draw_env);
    sting_texture_quad.x1 = sting_texture_quad.x3 = r->w;
    sting_texture_quad.y2 = sting_texture_quad.y3 = r->h;
    AddPrim(&D_801517C0->tail[5], &sting_texture_quad);
    ReadGeomOffset(&ox, &oy);
    SetGeomOffset(r->w / 2, r->h / 2);
    SetRotMatrix(m);
    SetTransMatrix(m);
    sting_stage_draw.model = D_8016209C;
    D_80163C74 = sting_draw_stage(&sting_stage_draw, &D_801517C0->tail[5], 0, D_80163C74);
    SetGeomOffset(ox, oy);
    sting_clear_tile.w = r->w;
    sting_clear_tile.h = r->h;
    AddPrim(&D_801517C0->tail[5], &sting_clear_tile);
    func_80044978(&sting_draw_area, r);
    AddPrim(&D_801517C0->tail[5], &sting_draw_area);
    sting_offset[0] = r->x;
    sting_offset[1] = r->y;
    func_800449FC(&sting_draw_offset, sting_offset);
    AddPrim(&D_801517C0->tail[5], &sting_draw_offset);
}


void sting_morph_delta(int *part, SVECTOR *key, SVECTOR *out)
{
    int n = *part / 8;
    SVECTOR *v = (SVECTOR *)(part + 1);
    int i;

    for (i = 0; i < n; v++, key++, out++, i++) {
        out->vx = v->vx - key->vx;
        out->vy = v->vy - key->vy;
        out->vz = v->vz - key->vz;
    }
}

void sting_morph(int *part, SVECTOR *key, SVECTOR *delta, int t)
{
    int n = *part / 8;
    SVECTOR *v = (SVECTOR *)(part + 1);
    int i;

    t = 0x1000 - t;
    for (i = 0; i < n; v++, key++, delta++, i++) {
        v->vx = key->vx + (delta->vx * t >> 12);
        v->vy = key->vy + (delta->vy * t >> 12);
        v->vz = key->vz + (delta->vz * t >> 12);
    }
}


/* The camera script's next value: negative, one of its variables. */
int sting_script_value(short **pc)
{
    int v = *(*pc)++;

    if (v < 0)
        v = sting_script_vars[-v];
    return v;
}

/* Eases x (0-0x1000): each 0x100 of k folds it through a quarter sine (k negative: from the other end), the low byte
 * blends the last fold with x. */
#ifdef NON_MATCHING
/* Two registers: the game keeps the running x in a0 where the folds start from the other end, this C its copy. */
int sting_ease(int x, int k)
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
INCLUDE_ASM("asm/magic/sting/nonmatchings/sting", sting_ease);
#endif

/* Where an actor's bone (-1: the actor) is under m. */
void sting_point_under(int actor, int bone, MATRIX *m, SVECTOR *out)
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
void sting_camera_task(void)
{
    StingCamTask *t = (StingCamTask *)&D_80162978[D_8015169C];
    StingCamScratch *s = CAM_SCRATCH;
    long unused[64];
    long flag;
    unsigned short op;
    int i;

    if (D_80062D98)
        goto place;
    if (!t->frame) {
        sting_eye.actor = -1;
        sting_target.actor = -1;
        sting_eye.frames = 0;
        sting_target.frames = 0;
        t->frame = 1;
    }
    while (!sting_eye.frames || !sting_target.frames) {
        op = *t->script++;
        if (op & 0x40) {
            sting_cam_cur = &sting_eye;
            sting_cam_other = &sting_target;
        } else {
            sting_cam_cur = &sting_target;
            sting_cam_other = &sting_eye;
        }
        sting_cam_cur->op = op & 0xFF3F;
        switch (sting_cam_cur->op) {
        case 1:
            sting_cam_cur->pos.vx = *t->script++;
            sting_cam_cur->pos.vy = *t->script++;
            sting_cam_cur->pos.vz = *t->script++;
            break;
        case 2:
            sting_cam_cur->frames = sting_script_value(&t->script);
            sting_cam_cur->vel.vx = ((short)*t->script++ - sting_cam_cur->pos.vx) / sting_cam_cur->frames;
            sting_cam_cur->vel.vy = ((short)*t->script++ - sting_cam_cur->pos.vy) / sting_cam_cur->frames;
            sting_cam_cur->vel.vz = ((short)*t->script++ - sting_cam_cur->pos.vz) / sting_cam_cur->frames;
            break;
        case 3:
            s->a.vx = sting_cam_other->pos.vx - sting_cam_cur->pos.vx;
            s->a.vy = sting_cam_other->pos.vy - sting_cam_cur->pos.vy;
            s->a.vz = sting_cam_other->pos.vz - sting_cam_cur->pos.vz;
            sting_cam_cur->dist = SquareRoot0(s->a.vx * s->a.vx + s->a.vy * s->a.vy + s->a.vz * s->a.vz);
            sting_cam_cur->from = sting_cam_cur->pos;
            sting_cam_cur->frames = sting_script_value(&t->script);
            s->a.vx = *t->script++;
            s->a.vy = *t->script++;
            s->a.vz = *t->script++;
            sting_cam_cur->vel.vx = (s->a.vx - sting_cam_cur->pos.vx) / sting_cam_cur->frames;
            sting_cam_cur->vel.vy = (s->a.vy - sting_cam_cur->pos.vy) / sting_cam_cur->frames;
            sting_cam_cur->vel.vz = (s->a.vz - sting_cam_cur->pos.vz) / sting_cam_cur->frames;
            if (sting_cam_other->op == 2) {
                s->b.vx = sting_cam_other->pos.vx + sting_cam_other->vel.vx * sting_cam_cur->frames;
                s->b.vy = sting_cam_other->pos.vy + sting_cam_other->vel.vy * sting_cam_cur->frames;
                s->b.vz = sting_cam_other->pos.vz + sting_cam_other->vel.vz * sting_cam_cur->frames;
            } else {
                s->b.vx = sting_cam_other->pos.vx;
                s->b.vy = sting_cam_other->pos.vy;
                s->b.vz = sting_cam_other->pos.vz;
            }
            s->a.vx -= s->b.vx;
            s->a.vy -= s->b.vy;
            s->a.vz -= s->b.vz;
            sting_cam_cur->step = (SquareRoot0(s->a.vx * s->a.vx + s->a.vy * s->a.vy + s->a.vz * s->a.vz) -
                                sting_cam_cur->dist) /
                               sting_cam_cur->frames;
            break;
        case 4:
            sting_cam_cur->frames = sting_script_value(&t->script);
            s->a.vx = *t->script++ - sting_cam_cur->pos.vx;
            s->a.vy = *t->script++ - sting_cam_cur->pos.vy;
            s->a.vz = *t->script++ - sting_cam_cur->pos.vz;
            sting_cam_cur->from.vx = (s->a.vx - sting_cam_cur->vel.vx * sting_cam_cur->frames) * 2 /
                                  (sting_cam_cur->frames * sting_cam_cur->frames);
            sting_cam_cur->from.vy = (s->a.vy - sting_cam_cur->vel.vy * sting_cam_cur->frames) * 2 /
                                  (sting_cam_cur->frames * sting_cam_cur->frames);
            sting_cam_cur->from.vz = (s->a.vz - sting_cam_cur->vel.vz * sting_cam_cur->frames) * 2 /
                                  (sting_cam_cur->frames * sting_cam_cur->frames);
            break;
        case 5:
            sting_cam_cur->frames = sting_script_value(&t->script);
            sting_cam_cur->dist = 0;
            sting_cam_cur->from.vy = sting_cam_cur->pos.vy;
            sting_cam_cur->from.vz = sting_cam_cur->pos.vz;
            sting_cam_cur->ease = *t->script++;
            sting_cam_cur->from.vx = sting_cam_cur->pos.vx;
            sting_cam_cur->step = 0x1000 / sting_cam_cur->frames;
            sting_cam_cur->vel.vx = *t->script++ - sting_cam_cur->pos.vx;
            sting_cam_cur->vel.vy = *t->script++ - sting_cam_cur->pos.vy;
            sting_cam_cur->vel.vz = *t->script++ - sting_cam_cur->pos.vz;
            break;
        case 6:
            sting_cam_cur->actor = *t->script++;
            if (!sting_cam_cur->actor)
                sting_cam_cur->actor = t->actor;
            sting_cam_cur->bone = *t->script++;
            sting_point_under(sting_cam_cur->actor, sting_cam_cur->bone, t->m, &s->a);
            sting_cam_cur->pos.vx -= s->a.vx;
            sting_cam_cur->pos.vy -= s->a.vy;
            sting_cam_cur->pos.vz -= s->a.vz;
            break;
        case 7:
            sting_point_under(sting_cam_cur->actor, sting_cam_cur->bone, t->m, &s->a);
            sting_cam_cur->pos.vx += s->a.vx;
            sting_cam_cur->pos.vy += s->a.vy;
            sting_cam_cur->actor = -1;
            sting_cam_cur->pos.vz += s->a.vz;
            break;
        case 8:
            D_80162084 = *t->script++;
            break;
        case 0:
        case 9:
            sting_cam_cur->frames = sting_script_value(&t->script);
            break;
        default:
            t->state = -1;
            return;
        }
    }
    sting_cam_cur = &sting_eye;
    sting_cam_other = &sting_target;
    for (i = 0; i < 2; i++) {
        switch (sting_cam_cur->op) {
        case 4:
            sting_cam_cur->vel.vx += sting_cam_cur->from.vx;
            sting_cam_cur->vel.vy += sting_cam_cur->from.vy;
            sting_cam_cur->vel.vz += sting_cam_cur->from.vz;
        case 2:
            sting_cam_cur->pos.vx += sting_cam_cur->vel.vx;
            sting_cam_cur->pos.vy += sting_cam_cur->vel.vy;
            sting_cam_cur->pos.vz += sting_cam_cur->vel.vz;
            break;
        case 3:
            sting_cam_cur->from.vx += sting_cam_cur->vel.vx;
            sting_cam_cur->from.vy += sting_cam_cur->vel.vy;
            sting_cam_cur->from.vz += sting_cam_cur->vel.vz;
            sting_cam_cur->dist += sting_cam_cur->step;
            s->c.vx = sting_cam_other->pos.vx - sting_cam_cur->from.vx;
            s->c.vy = sting_cam_other->pos.vy - sting_cam_cur->from.vy;
            s->c.vz = sting_cam_other->pos.vz - sting_cam_cur->from.vz;
            VectorNormalS(&s->c, &s->a);
            sting_cam_cur->pos.vx = sting_cam_other->pos.vx - (s->a.vx * sting_cam_cur->dist >> 12);
            sting_cam_cur->pos.vy = sting_cam_other->pos.vy - (s->a.vy * sting_cam_cur->dist >> 12);
            sting_cam_cur->pos.vz = sting_cam_other->pos.vz - (s->a.vz * sting_cam_cur->dist >> 12);
            break;
        case 5: {
            int e;

            sting_cam_cur->dist += sting_cam_cur->step;
            e = sting_ease(sting_cam_cur->dist, sting_cam_cur->ease);
            sting_cam_cur->pos.vx = sting_cam_cur->from.vx + (sting_cam_cur->vel.vx * e >> 12);
            sting_cam_cur->pos.vy = sting_cam_cur->from.vy + (sting_cam_cur->vel.vy * e >> 12);
            sting_cam_cur->pos.vz = sting_cam_cur->from.vz + (sting_cam_cur->vel.vz * e >> 12);
            break;
        }
        }
        sting_cam_cur = &sting_target;
        sting_cam_other = &sting_eye;
        sting_cam_cur->frames--;
    }
place:
    if (t->m) {
        if (sting_eye.op != 9) {
            SetRotMatrix(t->m);
            SetTransMatrix(t->m);
            if (sting_eye.actor == -1)
                RotTrans(&sting_eye.pos, &s->c, &flag);
            else {
                sting_point_under(sting_eye.actor, sting_eye.bone, t->m, &s->a);
                s->a.vx += sting_eye.pos.vx;
                s->a.vy += sting_eye.pos.vy;
                s->a.vz += sting_eye.pos.vz;
                SetRotMatrix(t->m);
                SetTransMatrix(t->m);
                RotTrans(&s->a, &s->c, &flag);
            }
            D_80158D00.x = s->c.vx;
            D_80158D00.y = s->c.vy;
            D_80158D00.z = s->c.vz;
        }
        if (sting_target.op == 9)
            return;
        if (sting_target.actor == -1)
            RotTrans(&sting_target.pos, &s->c, &flag);
        else {
            sting_point_under(sting_target.actor, sting_target.bone, t->m, &s->a);
            s->a.vx += sting_target.pos.vx;
            s->a.vy += sting_target.pos.vy;
            s->a.vz += sting_target.pos.vz;
            SetRotMatrix(t->m);
            SetTransMatrix(t->m);
            RotTrans(&s->a, &s->c, &flag);
        }
        D_801031E8.x = s->c.vx;
        D_801031E8.y = s->c.vy;
        D_801031E8.z = s->c.vz;
        return;
    }
    if (sting_eye.op != 9)
        *(SVECTOR *)&D_80158D00 = sting_eye.pos;
    if (sting_target.op != 9)
        *(SVECTOR *)&D_801031E8 = sting_target.pos;
}
#else
INCLUDE_ASM("asm/magic/sting/nonmatchings/sting", sting_camera_task);
#endif

void sting_camera_start(short *script, MATRIX *m, int actor)
{
    StingCamTask *t = (StingCamTask *)&D_80162978[battle_task_start(sting_camera_task)];

    t->script = script;
    t->m = m;
    t->actor = actor;
}


/* A matrix at pos under the camera, scaled, pushed push units away from the eye; set as the GTE's. */
MATRIX *sting_sprite_matrix(SVECTOR *pos, short scale, int push)
{
    VECTOR n;
    long flag;

    sting_sprite_m.m[0][0] = sting_sprite_m.m[1][1] = sting_sprite_m.m[2][2] = scale;
    SetRotMatrix(&sting_frame_view);
    SetTransMatrix(&sting_frame_view);
    RotTrans(pos, (VECTOR *)sting_sprite_m.t, &flag);
    if (push) {
        VectorNormal((VECTOR *)sting_sprite_m.t, &n);
        sting_sprite_m.t[0] += push * n.vx >> 12;
        sting_sprite_m.t[1] += push * n.vy >> 12;
        sting_sprite_m.t[2] += push * n.vz >> 12;
    }
    SetRotMatrix(&sting_sprite_m);
    SetTransMatrix(&sting_sprite_m);
    return &sting_sprite_m;
}

void sting_shake_task(void)
{
    StingShake *t = (StingShake *)&D_80162978[D_8015169C];
    int f, q, y;

    if (D_80062D98)
        return;
    f = t->frame;
    if (f < t->in) {
        q = (f << 12) / t->in;
        y = t->size * q >> 12;
    } else if ((f -= t->in) < t->hold)
        y = t->size;
    else if ((f -= t->hold) < t->out) {
        q = (f << 12) / t->out;
        y = t->size * (0x1000 - q) >> 12;
    } else {
        t->state = -1;
        D_800FA63C.pos.vy = 0;
        return;
    }
    D_800FA63C.pos.vy = t->frame & 1 ? y : -y;
    t->frame++;
}

void sting_shake(int size, int in, int hold, int out)
{
    StingShake *t = (StingShake *)&D_80162978[battle_task_start(sting_shake_task)];

    t->size = size;
    t->in = in;
    t->hold = hold;
    t->out = out;
}

/* A dust puff's frame at pos, size big, pushed toward the eye. */
void sting_draw_puff(SVECTOR *pos, int frame, int size)
{
    sting_sprite_matrix(pos, size, -1000);
    sting_puff_sprites.frame = frame;
    D_80163C74 = battle_draw_sprite_set(&sting_puff_sprites, D_801517C0->ot, 12, D_80163C74);
}

/* A dust puff: its flipbook once through. */
void sting_puff_task(void)
{
    StingPuff *t = (StingPuff *)&D_80162978[D_8015169C];

    sting_draw_puff(&t->pos, t->frame, t->size);
    if (D_80062D98)
        return;
    if (++t->frame >= D_801CC54C[0])
        t->state = -1;
}

/* Draws the stage, flattened and seen from above, into the texture. */
void sting_render_texture(void)
{
    MATRIX m;

    CompMatrix(&sting_top_view, &sting_flatten, &m);
    sting_draw_texture(&m, &sting_texture_rect);
}

/* The model's dust: three puffs a frame, each at a vertex the morph is raising (the first from a random one on),
 * on alternate sides. */
void sting_model_dust(void)
{
    MATRIX m;
    VECTOR v;
    long flag;
    StingPuff *n;
    int first, k, i;
    SVECTOR *verts = sting_model_verts;

    RotMatrix(&sting_model_rot, &m);
    ScaleMatrix(&m, &sting_model_dust_scale);
    m.t[0] = 1000;
    m.t[1] = 0;
    m.t[2] = 0;
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    for (sting_model_dust_count += 0x300; sting_model_dust_count >= 0x100; sting_model_dust_count -= 0x100) {
        first = rand() % 341;
        for (k = 0; k < 341; k++) {
            i = first + k;
            i %= 341;
            if (sting_morph_deltas[i].vy > 0) {
                n = (StingPuff *)&D_80162978[battle_task_start(sting_puff_task)];
                RotTrans(&verts[i], &v, &flag);
                n->pos.vx = v.vx;
                n->pos.vy = v.vy;
                n->pos.vz = v.vz;
                if (sting_model_dust_side)
                    n->pos.vx = -n->pos.vx;
                sting_model_dust_side ^= 1;
                n->size = rand() % 2048 + 0x1800;
                break;
            }
        }
    }
}

/* The model: morphs a key every 4 frames for 28 frames, brightening and shedding dust, then holds 45; drawn twice,
 * mirrored either side, the second with its textures upside down. */
void sting_model_task(void);

#ifdef NON_MATCHING
/* Register allocation: the game keeps the frame in s0 and the key in s2, this C in a0 and s0 (a handful of forms
 * tried). */
void sting_model_task(void)
{
    StingTask *t = (StingTask *)&D_80162978[D_8015169C];
    MATRIX m;
    int f, k, phase, w;

    if (!D_80062D98) {
        f = t->frame;
        if (f < 28) {
            w = (f << 12) / 28;
            k = f / 4;
            phase = f - k * 4;
            if (!phase)
                sting_morph_delta(sting_model, sting_model_keys[k], sting_morph_deltas);
            sting_morph(sting_model, sting_model_keys[k], sting_morph_deltas, ((phase + 1) << 12) / 4);
            sting_model_draw.shade = 0x1000 - w;
            sting_model_dust();
        } else if ((f -= 28) >= 45) {
            t->state = -1;
            return;
        } else
            sting_model_draw.shade = 0;
        t->frame++;
    }
    SetFarColor(0x80, 0x80, 0x80);
    sting_model_draw_rot.vy = 0x80;
    RotMatrixYXZ(&sting_model_draw_rot, &m);
    ScaleMatrix(&m, &sting_model_scale);
    m.t[0] = -1000;
    m.t[1] = 0;
    m.t[2] = 0;
    CompMatrix(&sting_frame_view, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    sting_model_draw.flags |= 1;
    D_80163C74 = battle_draw_part(&sting_model_draw, D_801517C0->ot, 12, D_80163C74);
    sting_model_draw_rot.vy = -0x80;
    RotMatrixYXZ(&sting_model_draw_rot, &m);
    ScaleMatrix(&m, &sting_model_scale);
    m.t[0] = 1000;
    m.t[1] = 0;
    m.t[2] = 0;
    CompMatrix(&sting_frame_view, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    sting_model_draw.flags &= ~1;
    D_80163C74 = sting_draw_stage_flipped(&sting_model_draw, D_801517C0->ot, 12, D_80163C74);
}
#else
INCLUDE_ASM("asm/magic/sting/nonmatchings/sting", sting_model_task);
#endif

/* Draws an actor's parts with sting_draw_part_above_ground. */
unsigned int *sting_draw_actor(int actor, unsigned int *ot, int depth, unsigned int *p)
{
    BattleModel *a = &D_801518E4[actor];
    BattleDraw d;
    MATRIX m;
    int i;

    for (i = 0; i < a->bone_count; i++) {
        if (!a->parts[i])
            continue;
        battle_matrix_relative(&D_800FA63C.m, &a->bones[i].m, &m);
        d.model = a->parts[i];
        d.flags = 0x80;
        d.uv = 0;
        d.shade = 0;
        d.tpage = 0x20;
        d.clut = a->x16;
        p = sting_draw_part_above_ground(&d, ot, depth, p, &m, &D_800FA63C.m);
    }
    return p;
}

/* A puff round pos for each 0x100 of dust; what's left over. */
int sting_puffs_round(SVECTOR *pos, int dust)
{
    StingPuff *n;
    int a, r;

    while (dust >= 0x100) {
        a = rand() & 0xFFF;
        r = rand() % 500 + 300;
        n = (StingPuff *)&D_80162978[battle_task_start(sting_puff_task)];
        n->pos.vx = pos->vx + (rsin(a) * r >> 12);
        n->pos.vy = 0;
        n->pos.vz = pos->vz + (rcos(a) * r >> 12);
        n->size = rand() % 2048 + 0x1800;
        dust -= 0x100;
    }
    return dust;
}

/* An actor climbing out of the ground over 15 frames from 5000 below, in a cloud of dust. */
void sting_rise_task(void)
{
    StingActor *t = (StingActor *)&D_80162978[D_8015169C];

    if (!D_80062D98) {
        if (!t->frame) {
            D_801518E4[t->actor].node.pos.vy = 5000;
            t->frame++;
            return;
        }
        if (t->frame < 15) {
            D_801518E4[t->actor].node.pos.vy -= 333;
            if (t->frame == 14) {
                D_801518E4[t->actor].flags25 &= ~4;
                D_801518E4[t->actor].node.pos.vy = 0;
            }
            sting_rise_dust += 0x100;
            sting_rise_dust = sting_puffs_round(&D_801518E4[t->actor].node.pos, sting_rise_dust);
        } else
            t->actor = -1;
        t->frame++;
    }
    /* The game draws one more time once it has ended, as actor -1. */
    D_80163C74 = sting_draw_actor(t->actor, D_801517C0->ot, 12, D_80163C74);
}

/* An actor sinking into the ground over 30 frames in a cloud of dust, then hidden. */
void sting_sink_task(void)
{
    StingActor *t = (StingActor *)&D_80162978[D_8015169C];

    if (!D_80062D98) {
        if (!t->frame) {
            D_801518E4[t->actor].flags25 |= 4;
            t->frame++;
            return;
        }
        if (t->frame < 30) {
            D_801518E4[t->actor].node.pos.vy += 166;
            sting_sink_dust += 0x100;
            sting_sink_dust = sting_puffs_round(&D_801518E4[t->actor].node.pos, sting_sink_dust);
        } else
            t->actor = -1;
        t->frame++;
    }
    D_80163C74 = sting_draw_actor(t->actor, D_801517C0->ot, 12, D_80163C74);
}

void sting_rise(int actor, int arg)
{
    ((StingActor *)&D_80162978[battle_task_start(sting_rise_task)])->actor = actor;
}

void sting_sink(int actor, int arg)
{
    ((StingActor *)&D_80162978[battle_task_start(sting_sink_task)])->actor = actor;
}

/* Two puffs a frame round pos for 10 frames. */
void sting_dust_task(void)
{
    StingPuff *t = (StingPuff *)&D_80162978[D_8015169C];
    StingPuff *n;
    int a, r;

    if (D_80062D98)
        return;
    for (sting_dust_count += 0x200; sting_dust_count >= 0x100; sting_dust_count -= 0x100) {
        a = rand() & 0xFFF;
        r = rand() % 500 + 500;
        n = (StingPuff *)&D_80162978[battle_task_start(sting_puff_task)];
        n->pos.vx = t->pos.vx + (rsin(a) * r >> 12);
        n->pos.vy = 0;
        n->pos.vz = t->pos.vz + (rcos(a) * r >> 12);
        n->size = rand() % 4096 + 0x1800;
    }
    if (++t->frame >= 10)
        t->state = -1;
}

/* A puff a frame round pos for 40 frames. */
void sting_dust2_task(void)
{
    StingPuff *t = (StingPuff *)&D_80162978[D_8015169C];
    StingPuff *n;
    int a, r;

    if (D_80062D98)
        return;
    for (sting_dust2_count += 0x100; sting_dust2_count >= 0x100; sting_dust2_count -= 0x100) {
        a = rand() & 0xFFF;
        r = rand() % 500 + 500;
        n = (StingPuff *)&D_80162978[battle_task_start(sting_puff_task)];
        n->pos.vx = t->pos.vx + (rsin(a) * r >> 12);
        n->pos.vy = 0;
        n->pos.vz = t->pos.vz + (rcos(a) * r >> 12);
        n->size = rand() % 4096 + 0x1800;
    }
    if (++t->frame >= 40)
        t->state = -1;
}

/* The first part's timeline: the texture at frame 0, the shake and dust either side at 1, the model at 11, the
 * actors 5 and 6 sink at 39; done at 84. */
void sting_main_task(void)
{
    StingTask *t;
    StingPuff *n;
    int f;

    t = (StingTask *)&D_80162978[D_8015169C];
    CompMatrix(&D_800FA63C.m, &sting_frame, &sting_frame_view);
    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 1) {
        if (!f)
            sting_render_texture();
    } else if ((f -= 1) < 10) {
        if (!f) {
            sting_shake(50, 0, 10, 0);
            n = (StingPuff *)&D_80162978[battle_task_start(sting_dust_task)];
            n->pos.vx = 2500;
            n->pos.vz = -3500;
            n = (StingPuff *)&D_80162978[battle_task_start(sting_dust_task)];
            n->pos.vx = -2500;
            n->pos.vz = -3500;
            battle_sound(0x20, 0x40, 0x14C);
        }
    } else if ((f -= 10) < 28) {
        if (!f) {
            battle_task_start(sting_model_task);
            sting_shake(20, 0, 28, 15);
        }
    } else if ((f -= 28) < 15) {
        if (!f) {
            battle_each_target(0x60, 0, 0, sting_rise);
            battle_sound(0x20, 0x40, 0x152);
        }
    } else if ((f -= 15) >= 30) {
        t->state = -1;
        D_800FAFDC = 0;
        D_80163B3C = 1;
        return;
    }
    t->frame++;
}

/* The second part's timeline: at frame 0 the shake, dust either side and the actors 5 and 6 climb out; done at 46. */
void sting_main2_task(void)
{
    StingTask *t;
    StingPuff *n;

    t = (StingTask *)&D_80162978[D_8015169C];
    CompMatrix(&D_800FA63C.m, &sting_frame, &sting_frame_view);
    if (D_80062D98)
        return;
    if (!t->frame) {
        sting_shake(20, 0, 30, 10);
        n = (StingPuff *)&D_80162978[battle_task_start(sting_dust2_task)];
        n->pos.vx = 2500;
        n->pos.vz = -3500;
        n = (StingPuff *)&D_80162978[battle_task_start(sting_dust2_task)];
        n->pos.vx = -2500;
        n->pos.vz = -3500;
        battle_each_target(0x60, 0, 0, sting_sink);
        battle_sound(0x20, 0x40, 0x278);
    }
    if (t->frame >= 46)
        t->state = -1;
    else
        t->frame++;
}

void sting_begin(int targets, int attacker)
{
    battle_queue_tim(sting_tim, 0, 0, 0);
    RotMatrixYXZ(&sting_frame_rot, &sting_frame);
    rand();
    sting_camera_start(sting_camera_script, &sting_frame, attacker);
    battle_task_start(sting_main_task);
    D_800FAFDC = 1;
}

void sting_begin2(int targets, int attacker)
{
    battle_queue_tim(sting_tim, 0, 0, 0);
    RotMatrixYXZ(&sting_frame_rot, &sting_frame);
    battle_task_start(sting_main2_task);
}
