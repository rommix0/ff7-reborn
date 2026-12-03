/* MAGIC/CATASTRO.BIN, Catastrophe: 0x801B0000-0x801B4CD4 (a header of read-only data, then the code), then its texture,
 * models, sprites and camera script. The attacker rises (a camera script runs the whole time) and a beam from its hand
 * sweeps the ground from target to target: the stage is drawn into VRAM (0x380, 0) and laid back over the ground as a
 * 32x16 grid of quads that bulge and darken where the beam passes, while sparks, flames and lines fly up from it; a hit
 * every 9 frames for each hit of the action, sounds 0x18C, 0x182 and 0x38. GCC 2.6.3, ASPSX 2.21, -G0, its divides
 * checked (--expand-div). */

#include "magic.h"

/* battle_scene.c's */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned int rgbc;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

/* An actor's matrix (0x40 bytes a record). */
typedef struct {
    MATRIX m;
    unsigned char pad20[0x20];
} BattleActorMatrix;
extern BattleActorMatrix D_800FA6E0[];

/* libgpu's */
typedef struct {
    unsigned int tag;
    unsigned int code[2];
} DR_AREA;

extern unsigned char D_800FAFDC;
extern unsigned char D_800F8380; /* 8: the stage isn't drawn */
extern void *D_8016209C; /* the stage's section 1 */
extern unsigned char D_801517F0[]; /* by hit: the actor */

void AddPrim(void *ot, void *p);
void func_80044AC0(DR_ENV *p, DRAWENV *env);  /* SetDrawEnv */
void func_80044978(DR_AREA *p, RECT *r);      /* SetDrawArea */
void func_800449FC(DR_OFFSET *p, short *ofs); /* SetDrawOffset */
BattleHitRequest *battle_new_hit_request(int kind);

/* A task of the file: a flash, a spark, a flame, a line (from pos to v), the beam, the timelines. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v; /* a speed, or a line's far end */
    short scale;
} CatastroTask;

/* The camera script's task (catastro_camera_task). */
typedef struct {
    short state, frame;
    short pad4[4];
    short *script;
    MATRIX *m;
    short actor;
} CatastroScript;

/* A square of the ground's grid: its corners, and its quad for each of the two frames. */
typedef struct {
    SVECTOR *v[4];
    POLY_GT4 poly[2];
} CatastroCell;

/* The scratchpad as the grid's drawing uses it. */
typedef struct {
    MATRIX m;
    long pad20[3];
    long flag;
} CatastroGridPad;

/* As a line's drawing uses it. */
typedef struct {
    SVECTOR a, b;
    long pad10[8];
    long z, p, flag;
} CatastroLinePad;

/* As the flame's drawing uses it. */
typedef struct {
    MATRIX m;
    VECTOR scale;
} CatastroFlamePad;

/* A camera point the script moves (0x2C bytes): the eye (catastro_camera_eye) or what it looks at (catastro_camera_target), in the
 * script's matrix, or relative to an actor (its bone, or its place). */
typedef struct {
    short op; /* the move under way: 2 at a speed, 3 round the other point, 4 speeding up, 5 eased, 9 not applied */
    short frames; /* left of it */
    int t, dt; /* op 3's distance from the other point, op 5's progress (0x1000 the whole way) */
    short actor, bone; /* -1 none */
    SVECTOR pos;
    SVECTOR a; /* op 3's centre, op 4's speed-up, op 5's start */
    SVECTOR v; /* its speed, or op 5's way */
    short curve; /* op 5's, as catastro_ease takes it */
    short pad2A;
} CatastroCam;

/* A hit of the action: the actor and which hit. */
typedef struct {
    short actor, hit;
} CatastroHit;

extern BattleDraw catastro_flash; /* the flash */
extern BattleDraw catastro_stage; /* the stage, as drawn into VRAM */
extern MATRIX catastro_stage_view;     /* the view of the stage from above */
extern TILE catastro_clear_tile;       /* clears the stage's picture */
extern MATRIX catastro_grid_matrix;     /* where the grid lies */
extern CatastroGridPad *catastro_grid_pad;
extern int catastro_grid_buffer; /* which of the cells' quads */
extern SVECTOR catastro_grid_eye; /* the grid's place */
extern BattleSpriteSet catastro_spark, catastro_flame;
extern BattleDraw catastro_glow; /* the flame */
extern MATRIX catastro_glow_matrix;
extern CatastroFlamePad *catastro_glow_pad;
extern CatastroLinePad *catastro_line_pad;
extern int catastro_beam_started; /* the beam has started */
extern int catastro_beam_from; /* the target the beam left */
extern int catastro_beam_to; /* the target the beam goes to, -1 past the last */
extern BattleDraw catastro_beam; /* the beam */
extern MATRIX catastro_beam_offset;
extern VECTOR catastro_beam_scale; /* the beam's scale */
extern BattleSpriteSet catastro_burst_spark;
extern SVECTOR catastro_burst_last; /* where the last burst was */
extern SVECTOR *catastro_burst_pad;
extern SVECTOR *catastro_dust_pad;
extern SVECTOR catastro_hand_offset; /* the hand, from the attacker */
extern int catastro_hits_shown; /* hits shown */
extern MATRIX *catastro_hand_pad;
extern SVECTOR catastro_camera_turn; /* the camera script's turn */
extern unsigned char catastro_flame_sprites[], catastro_spark_sprites[]; /* sprites: [4] their frames */
extern unsigned char catastro_texture[]; /* the texture */
extern unsigned char D_801C6C08[];
extern short catastro_camera_script[]; /* the camera script */
extern CatastroCam catastro_camera_eye, catastro_camera_target;
extern CatastroCam *catastro_camera_point, *catastro_camera_other; /* the point a script step moves, and the other */
extern SVECTOR D_80158D00, D_801031E8; /* the battle camera's eye and target */
extern short D_80162084; /* the projection's distance */
extern DR_ENV catastro_draw_env;
extern DR_AREA catastro_draw_area;
extern DR_OFFSET catastro_draw_offset;
extern short catastro_draw_origin[2];
extern int catastro_leg_frames; /* frames left on this leg */
extern int catastro_leg_speed, catastro_next_leg_speed; /* the legs' speeds */
extern VECTOR catastro_leg_way, catastro_next_leg_way; /* the legs' ways */
extern SVECTOR catastro_beam_point; /* where the beam is */
extern CatastroTask *catastro_ground;
extern int catastro_targets; /* the targets */
extern int catastro_attacker; /* the attacker */
extern SVECTOR catastro_targets_middle; /* the targets' middle */
extern SVECTOR catastro_hand; /* the hand */
extern unsigned char catastro_packets[2][0x8000];
extern unsigned int *catastro_packet;
extern MATRIX catastro_beam_frame, catastro_beam_matrix_cam, catastro_camera_matrix;
extern int catastro_leg_second_half, catastro_leg_first_half, catastro_leg_length; /* a leg's frames, the first half's, the second's */
extern CatastroHit catastro_hits[10];
extern short catastro_script_vars[];
extern SVECTOR catastro_grid[33][17]; /* the grid's corners */
extern CatastroCell catastro_cells[32][16];

unsigned int *catastro_draw_stage(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p);
int catastro_ease(int x, int curve);
void catastro_camera_task(void);
void catastro_grid_init(SVECTOR *eye, RECT *area);
void catastro_grid_draw(SVECTOR *eye);
void catastro_grid_bulge(SVECTOR *beam);
void catastro_begin(int targets, int attacker);

/* an actor's place, as the game reaches it */
#define POS(a) (&D_801518E4[a].node.pos)

/* libgte's DMPSX forms: arguments through $12-$14 */
#undef gte_ldv0
#ifdef NATIVE
#define gte_ldv3(a, b, c)                                                                                              \
    (gte_write(0, ((unsigned int *)(a))[0]), gte_write(1, ((unsigned int *)(a))[1]),                                   \
     gte_write(2, ((unsigned int *)(b))[0]), gte_write(3, ((unsigned int *)(b))[1]),                                   \
     gte_write(4, ((unsigned int *)(c))[0]), gte_write(5, ((unsigned int *)(c))[1]))
#define gte_ldv0(a) (gte_write(0, ((unsigned int *)(a))[0]), gte_write(1, ((unsigned int *)(a))[1]))
#define gte_rtpt() gte_cmd(0x280030)
#define gte_rtps() gte_cmd(0x180001)
#define gte_stflg(p) (*(long *)(p) = gte_read_ctrl(31))
#define gte_stsxy3(a, b, c)                                                                                            \
    (*(unsigned int *)(a) = gte_read(12), *(unsigned int *)(b) = gte_read(13), *(unsigned int *)(c) = gte_read(14))
#define gte_stsxy(a) (*(unsigned int *)(a) = gte_read(14))
#define gte_mtc2(reg, v) gte_write(reg, (v))
#define gte_mfc2(reg) ((int)gte_read(reg))
#define gte_cfc2(reg) ((int)gte_read_ctrl(reg))
#define gte_nclip() gte_cmd(0x1400006)
#define gte_avsz3() gte_cmd(0x158002D)
#define gte_avsz4() gte_cmd(0x168002E)
#define gte_dpcs() gte_cmd(0x780010)
#define gte_dpct() gte_cmd(0xF8002A)
#else
#define GTE_ARG(r, x) __asm__ volatile("move $" #r ", %0" : : "r"(x) : "$" #r, "memory")
#define gte_ldv3(a, b, c)                                                                                              \
    {                                                                                                                  \
        GTE_ARG(12, a);                                                                                                \
        GTE_ARG(13, b);                                                                                                \
        GTE_ARG(14, c);                                                                                                \
        __asm__ volatile("lwc2 $0, 0($12)\nlwc2 $1, 4($12)\nlwc2 $2, 0($13)\nlwc2 $3, 4($13)\nlwc2 $4, 0($14)\n"       \
                         "lwc2 $5, 4($14)");                                                                           \
    }
#define gte_ldv0(a)                                                                                                    \
    {                                                                                                                  \
        GTE_ARG(12, a);                                                                                                \
        __asm__ volatile("lwc2 $0, 0($12)\nlwc2 $1, 4($12)");                                                          \
    }
#define gte_rtpt() __asm__ volatile("nop\nnop\n.word 0x4A280030")
#define gte_rtps() __asm__ volatile("nop\nnop\n.word 0x4A180001")
#define gte_stflg(p)                                                                                                   \
    {                                                                                                                  \
        GTE_ARG(12, p);                                                                                                \
        __asm__ volatile("cfc2 $13, $31\nnop\nsw $13, 0($12)" : : : "$13", "memory");                                  \
    }
#define gte_stsxy3(a, b, c)                                                                                            \
    {                                                                                                                  \
        GTE_ARG(12, a);                                                                                                \
        GTE_ARG(13, b);                                                                                                \
        GTE_ARG(14, c);                                                                                                \
        __asm__ volatile("swc2 $12, 0($12)\nswc2 $13, 0($13)\nswc2 $14, 0($14)" : : : "memory");                       \
    }
#define gte_stsxy(a)                                                                                                   \
    {                                                                                                                  \
        GTE_ARG(12, a);                                                                                                \
        __asm__ volatile("swc2 $14, 0($12)" : : : "memory");                                                           \
    }
#endif

void *catastro_start(int targets, int attacker)
{
    catastro_begin(targets, attacker);
    return D_801C6C08;
}

#ifdef NON_MATCHING
/* A battle_draw_part of the stage's flat-lit lists (textured triangles and quads, then shaded ones) with libgte's
 * inline macros: written, not yet matched (antlion.c's func_801B0060, the same code). */
unsigned int *catastro_draw_stage(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p)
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
INCLUDE_ASM("asm/magic/catastro/nonmatchings/catastro", catastro_draw_stage);
#endif

/* The camera script's next value: a number, or (negative) one of its variables. */
int catastro_script_value(short **pc)
{
    int v = *(*pc)++;

    if (v < 0)
        v = catastro_script_vars[-v];
    return v;
}

/* The blend goes through x before the return: returned directly, x0 outlives x and cse makes it the copy the
 * other way's 0x1000 - x reads, where the game reads x in a0. */
/* Eases x (0-0x1000) along a curve: the high byte how many times through a quarter sine (negative: from the other
 * end), the low byte how much of that to take over x itself. */
int catastro_ease(int x, int curve)
{
    int x0 = x, n = curve >> 8, i;

    if (n > 0) {
        for (i = 0; i < n; i++)
            x = rsin(x / 4);
    } else {
        x = 0x1000 - x;
        for (i = 0; i < -n; i++)
            x = rsin(x / 4);
        x = 0x1000 - x;
    }
    n = curve & 0xFF;
    x = (x * n + x0 * (0x100 - n)) >> 8;
    return x;
}

/* Kujata's camera task, the same code. */
/* Runs the camera script: each step (a word: the op, 0x40 for the eye) sets up a move of one point, read until both
 * points have frames to go; then moves them a frame and sets the battle camera from them. */
void catastro_camera_task(void)
{
    CatastroScript *t = (CatastroScript *)&D_80162978[D_8015169C];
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
        catastro_camera_target.actor = catastro_camera_eye.actor = -1;
        catastro_camera_eye.frames = 0;
        catastro_camera_target.frames = 0;
        t->frame = 1;
    }
    while (!catastro_camera_eye.frames || !catastro_camera_target.frames) {
        op = *t->script++;
        if (op & 0x40) {
            catastro_camera_point = &catastro_camera_eye;
            catastro_camera_other = &catastro_camera_target;
        } else {
            catastro_camera_point = &catastro_camera_target;
            catastro_camera_other = &catastro_camera_eye;
        }
        catastro_camera_point->op = op & 0xFF3F;
        switch ((short)(op & 0xFF3F)) {
        case 1:
            catastro_camera_point->pos.vx = *t->script++;
            catastro_camera_point->pos.vy = *t->script++;
            catastro_camera_point->pos.vz = *t->script++;
            break;
        case 2:
            catastro_camera_point->frames = catastro_script_value(&t->script);
            catastro_camera_point->v.vx = (*t->script++ - catastro_camera_point->pos.vx) / catastro_camera_point->frames;
            catastro_camera_point->v.vy = (*t->script++ - catastro_camera_point->pos.vy) / catastro_camera_point->frames;
            catastro_camera_point->v.vz = (*t->script++ - catastro_camera_point->pos.vz) / catastro_camera_point->frames;
            break;
        case 3:
            d->vx = catastro_camera_other->pos.vx - catastro_camera_point->pos.vx;
            d->vy = catastro_camera_other->pos.vy - catastro_camera_point->pos.vy;
            d->vz = catastro_camera_other->pos.vz - catastro_camera_point->pos.vz;
            catastro_camera_point->t = SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz);
            catastro_camera_point->a = catastro_camera_point->pos;
            catastro_camera_point->frames = catastro_script_value(&t->script);
            d->vx = *t->script++;
            d->vy = *t->script++;
            d->vz = *t->script++;
            catastro_camera_point->v.vx = (d->vx - catastro_camera_point->pos.vx) / catastro_camera_point->frames;
            catastro_camera_point->v.vy = (d->vy - catastro_camera_point->pos.vy) / catastro_camera_point->frames;
            catastro_camera_point->v.vz = (d->vz - catastro_camera_point->pos.vz) / catastro_camera_point->frames;
            if (catastro_camera_other->op == 2) {
                p->vx = catastro_camera_other->pos.vx + catastro_camera_other->v.vx * catastro_camera_other->frames;
                p->vy = catastro_camera_other->pos.vy + catastro_camera_other->v.vy * catastro_camera_other->frames;
                p->vz = catastro_camera_other->pos.vz + catastro_camera_other->v.vz * catastro_camera_other->frames;
            } else {
                p->vx = catastro_camera_other->pos.vx;
                p->vy = catastro_camera_other->pos.vy;
                p->vz = catastro_camera_other->pos.vz;
            }
            d->vx -= p->vx;
            d->vy -= p->vy;
            d->vz -= p->vz;
            catastro_camera_point->dt = (SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz) - catastro_camera_point->t) /
                               catastro_camera_point->frames;
            break;
        case 4:
            catastro_camera_point->frames = catastro_script_value(&t->script);
            d->vx = *t->script++ - catastro_camera_point->pos.vx;
            d->vy = *t->script++ - catastro_camera_point->pos.vy;
            d->vz = *t->script++ - catastro_camera_point->pos.vz;
            catastro_camera_point->a.vx = (d->vx - catastro_camera_point->v.vx * catastro_camera_point->frames) * 2 /
                                  (catastro_camera_point->frames * catastro_camera_point->frames);
            catastro_camera_point->a.vy = (d->vy - catastro_camera_point->v.vy * catastro_camera_point->frames) * 2 /
                                  (catastro_camera_point->frames * catastro_camera_point->frames);
            catastro_camera_point->a.vz = (d->vz - catastro_camera_point->v.vz * catastro_camera_point->frames) * 2 /
                                  (catastro_camera_point->frames * catastro_camera_point->frames);
            break;
        case 5:
            catastro_camera_point->frames = catastro_script_value(&t->script);
            catastro_camera_point->curve = *t->script++;
            catastro_camera_point->t = 0;
            catastro_camera_point->a.vx = catastro_camera_point->pos.vx;
            catastro_camera_point->a.vy = catastro_camera_point->pos.vy;
            catastro_camera_point->a.vz = catastro_camera_point->pos.vz;
            catastro_camera_point->dt = 0x1000 / catastro_camera_point->frames;
            catastro_camera_point->v.vx = *t->script++ - catastro_camera_point->pos.vx;
            catastro_camera_point->v.vy = *t->script++ - catastro_camera_point->pos.vy;
            catastro_camera_point->v.vz = *t->script++ - catastro_camera_point->pos.vz;
            break;
        case 6:
            if (!(catastro_camera_point->actor = *t->script++))
                catastro_camera_point->actor = t->actor;
            catastro_camera_point->bone = *t->script++;
            break;
        case 7:
            catastro_camera_point->actor = -1;
            break;
        case 0:
        case 9:
            catastro_camera_point->frames = catastro_script_value(&t->script);
            break;
        case 8:
            D_80162084 = *t->script++;
            break;
        default:
            t->state = -1;
            return;
        }
    }
    catastro_camera_point = &catastro_camera_eye;
    catastro_camera_other = &catastro_camera_target;
    for (i = 0; i < 2; i++) {
        switch (catastro_camera_point->op) {
        case 4:
            catastro_camera_point->v.vx += catastro_camera_point->a.vx;
            catastro_camera_point->v.vy += catastro_camera_point->a.vy;
            catastro_camera_point->v.vz += catastro_camera_point->a.vz;
        case 2:
            catastro_camera_point->pos.vx += catastro_camera_point->v.vx;
            catastro_camera_point->pos.vy += catastro_camera_point->v.vy;
            catastro_camera_point->pos.vz += catastro_camera_point->v.vz;
            break;
        case 3:
            catastro_camera_point->a.vx += catastro_camera_point->v.vx;
            catastro_camera_point->a.vy += catastro_camera_point->v.vy;
            catastro_camera_point->a.vz += catastro_camera_point->v.vz;
            catastro_camera_point->t += catastro_camera_point->dt;
            v->vx = catastro_camera_other->pos.vx - catastro_camera_point->a.vx;
            v->vy = catastro_camera_other->pos.vy - catastro_camera_point->a.vy;
            v->vz = catastro_camera_other->pos.vz - catastro_camera_point->a.vz;
            VectorNormalS(v, d);
            catastro_camera_point->pos.vx = catastro_camera_other->pos.vx - (d->vx * catastro_camera_point->t >> 12);
            catastro_camera_point->pos.vy = catastro_camera_other->pos.vy - (d->vy * catastro_camera_point->t >> 12);
            catastro_camera_point->pos.vz = catastro_camera_other->pos.vz - (d->vz * catastro_camera_point->t >> 12);
            break;
        case 5:
            s = catastro_ease(catastro_camera_point->t += catastro_camera_point->dt, catastro_camera_point->curve);
            catastro_camera_point->pos.vx = catastro_camera_point->a.vx + (catastro_camera_point->v.vx * s >> 12);
            catastro_camera_point->pos.vy = catastro_camera_point->a.vy + (catastro_camera_point->v.vy * s >> 12);
            catastro_camera_point->pos.vz = catastro_camera_point->a.vz + (catastro_camera_point->v.vz * s >> 12);
            break;
        case 0:
        case 1:
            break;
        }
        catastro_camera_point->frames--;
        catastro_camera_point = &catastro_camera_target;
        catastro_camera_other = &catastro_camera_eye;
    }
place:
    if (t->m) {
        if (catastro_camera_eye.op != 9) {
            SetRotMatrix(t->m);
            SetTransMatrix(t->m);
            if (catastro_camera_eye.actor == -1) {
                RotTrans(&catastro_camera_eye.pos, v, &flag);
                D_80158D00.vx = v->vx;
                D_80158D00.vy = v->vy;
                D_80158D00.vz = v->vz;
            } else {
                ApplyRotMatrix(&catastro_camera_eye.pos, v);
                if (catastro_camera_eye.bone != -1) {
                    battle_bone_position(catastro_camera_eye.actor, catastro_camera_eye.bone, d);
                } else {
                    d->vx = D_801518E4[catastro_camera_eye.actor].node.pos.vx;
                    d->vy = D_801518E4[catastro_camera_eye.actor].node.pos.vy;
                    d->vz = D_801518E4[catastro_camera_eye.actor].node.pos.vz;
                }
                D_80158D00.vx = v->vx + d->vx;
                D_80158D00.vy = v->vy + d->vy;
                D_80158D00.vz = v->vz + d->vz;
                SetRotMatrix(t->m);
                SetTransMatrix(t->m);
            }
        }
        if (catastro_camera_target.op == 9)
            return;
        if (catastro_camera_target.actor == -1) {
            RotTrans(&catastro_camera_target.pos, v, &flag);
            D_801031E8.vx = v->vx;
            D_801031E8.vy = v->vy;
            D_801031E8.vz = v->vz;
        } else {
            ApplyRotMatrix(&catastro_camera_target.pos, v);
            if (catastro_camera_target.bone != -1) {
                battle_bone_position(catastro_camera_target.actor, catastro_camera_target.bone, d);
            } else {
                d->vx = D_801518E4[catastro_camera_target.actor].node.pos.vx;
                d->vy = D_801518E4[catastro_camera_target.actor].node.pos.vy;
                d->vz = D_801518E4[catastro_camera_target.actor].node.pos.vz;
            }
            D_801031E8.vx = v->vx + d->vx;
            D_801031E8.vy = v->vy + d->vy;
            D_801031E8.vz = v->vz + d->vz;
        }
    } else {
        if (catastro_camera_eye.op != 9)
            D_80158D00 = catastro_camera_eye.pos;
        if (catastro_camera_target.op != 9)
            D_801031E8 = catastro_camera_target.pos;
    }
}

void catastro_camera_start(short *script, MATRIX *m, int actor)
{
    CatastroScript *t = (CatastroScript *)&D_80162978[battle_task_start(catastro_camera_task)];

    t->script = script;
    t->m = m;
    t->actor = actor;
}

/* Shakes the camera for 100 frames. */
void catastro_shake_task(void)
{
    CatastroTask *t = (CatastroTask *)&D_80162978[D_8015169C];

    if (D_80062D98)
        return;
    if (t->frame & 1)
        D_800FA63C.pos.vy = 100;
    else
        D_800FA63C.pos.vy = -100;
    if (++t->frame >= 100) {
        D_800FA63C.pos.vy = 0;
        t->state = -1;
    }
}

/* The flash at the hand: grows for 3 frames, then fades in over 5. */
void catastro_flash_task(void)
{
    CatastroTask *t = (CatastroTask *)&D_80162978[D_8015169C];
    int f = t->frame;
    short scale;

    if (f < 3) {
        catastro_flash.shade = 0;
        scale = (f << 13) / 3;
    } else if ((f -= 3) < 5) {
        catastro_flash.shade = (f << 12) / 5;
        scale = 0x2000;
    } else {
        t->state = -1;
        return;
    }
    battle_place_scaled(&t->pos, scale, 0);
    D_80163C74 = battle_draw_part(&catastro_flash, &D_801517C0->tail[5], 0, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}

/* A matrix whose y axis runs from from to to; returns the distance. */
int catastro_beam_matrix(SVECTOR *from, SVECTOR *to, MATRIX *m)
{
    VECTOR side, dir = {0, -0x1000, 0, 0}, up;
    int len;

    dir.vx = to->vx - from->vx;
    dir.vy = to->vy - from->vy;
    dir.vz = to->vz - from->vz;
    len = SquareRoot0(VectorNormal(&dir, &dir));
    side.vx = dir.vy;
    side.vy = -dir.vx;
    side.vz = 0;
    VectorNormal(&side, &side);
    OuterProduct12(&side, &dir, &up);
    VectorNormal(&up, &up);
    m->m[0][0] = side.vx;
    m->m[1][0] = side.vy;
    m->m[2][0] = side.vz;
    m->m[0][1] = dir.vx;
    m->m[1][1] = dir.vy;
    m->m[2][1] = dir.vz;
    m->m[0][2] = up.vx;
    m->m[1][2] = up.vy;
    m->m[2][2] = up.vz;
    m->t[0] = from->vx;
    m->t[1] = from->vy;
    m->t[2] = from->vz;
    return len;
}

/* Draws the stage, seen from above eye, into area of VRAM (queued after the frame's, into the other frame's buffer). */
void catastro_take_picture(SVECTOR *eye, RECT *area)
{
    long ofx, ofy;

    catastro_stage_view.t[0] = -eye->vz / 4;
    catastro_stage_view.t[1] = -eye->vx / 4;
    catastro_stage_view.t[2] = eye->vy;
    func_80044AC0(&catastro_draw_env, &D_800FAFF4[D_800F8368 ^ 1].draw);
    AddPrim(&D_801517C0->tail[5], &catastro_draw_env);
    ReadGeomOffset(&ofx, &ofy);
    SetGeomOffset(area->w / 2, area->h / 2);
    SetRotMatrix(&catastro_stage_view);
    SetTransMatrix(&catastro_stage_view);
    catastro_stage.model = D_8016209C;
    catastro_stage.shade = D_800F5B74.v;
    SetFarColor(D_800F5B70, D_800F5B71, D_800F5B72);
    D_80163C74 = catastro_draw_stage(&catastro_stage, &D_801517C0->tail[5], 0, D_80163C74);
    SetGeomOffset(ofx, ofy);
    catastro_clear_tile.w = area->w;
    catastro_clear_tile.h = area->h;
    AddPrim(&D_801517C0->tail[5], &catastro_clear_tile);
    func_80044978(&catastro_draw_area, area);
    AddPrim(&D_801517C0->tail[5], &catastro_draw_area);
    catastro_draw_origin[0] = area->x;
    catastro_draw_origin[1] = area->y;
    func_800449FC(&catastro_draw_offset, catastro_draw_origin);
    AddPrim(&D_801517C0->tail[5], &catastro_draw_offset);
}

#ifdef NON_MATCHING
/* Registers and the order of the quads' stores (the game spills two loop values, this C one). */
/* Takes the stage's picture and lays the grid out flat under it: 33x17 corners 0x300 apart. */
void catastro_grid_init(SVECTOR *eye, RECT *area)
{
    CatastroCell *c;
    POLY_GT4 *p;
    int i, j, k;

    eye->vy = ReadGeomScreen() * 24;
    catastro_take_picture(eye, area);
    for (i = 0; i < 32; i++) {
        for (j = 0; j < 16; j++) {
            c = &catastro_cells[i][j];
            c->v[0] = &catastro_grid[i][j];
            c->v[1] = &catastro_grid[i][j + 1];
            c->v[2] = &catastro_grid[i + 1][j];
            c->v[3] = &catastro_grid[i + 1][j + 1];
            for (k = 0; k < 2; k++) {
                p = &c->poly[k];
                *(unsigned int *)&p->r0 = 0x3C808080;
                *(unsigned int *)&p->r1 = 0x3C808080;
                *(unsigned int *)&p->r2 = 0x3C808080;
                *(unsigned int *)&p->r3 = 0x3C808080;
                p->u0 = j * 8;
                p->v0 = i * 8;
                p->u1 = j * 8 + 8 - (j >= 15);
                p->v1 = i * 8;
                p->u2 = j * 8;
                p->v2 = i * 8 + 8 - (i >= 31);
                p->u3 = j * 8 + 8 - (j >= 15);
                p->v3 = i * 8 + 8 - (i >= 31);
                p->tpage = 0x14E;
                p->tag = 0x0C000000;
            }
        }
    }
    for (i = 0; i < 33; i++) {
        for (j = 0; j < 17; j++) {
            catastro_grid[i][j].vz = j * 0x300 - 0x1800;
            catastro_grid[i][j].vx = i * 0x300 - 0x3000;
            catastro_grid[i][j].vy = 0;
        }
    }
}
#else
INCLUDE_ASM("asm/magic/catastro/nonmatchings/catastro", catastro_grid_init);
#endif

#ifdef NON_MATCHING
/* Registers: the game keeps its masks and cell bases in s0-s2 and loads the GTE arguments through s3 (some clobber
 * of its GTE macros not found). */
/* Draws the grid at eye, into this frame's quads. */
void catastro_grid_draw(SVECTOR *eye)
{
    POLY_GT4 *p;
    int i, j;

    catastro_grid_matrix.t[0] = eye->vx;
    catastro_grid_matrix.t[1] = eye->vy;
    catastro_grid_matrix.t[2] = eye->vz;
    CompMatrix(&D_800FA63C.m, &catastro_grid_matrix, &catastro_grid_pad->m);
    SetRotMatrix(&catastro_grid_pad->m);
    SetTransMatrix(&catastro_grid_pad->m);
    for (i = 0; i < 32; i++) {
        for (j = 0; j < 16; j++) {
            gte_ldv3(catastro_cells[i][j].v[0], catastro_cells[i][j].v[1], catastro_cells[i][j].v[2]);
            gte_rtpt();
            gte_stflg(&catastro_grid_pad->flag);
            if (catastro_grid_pad->flag & 0x60000)
                continue;
            gte_stsxy3(&catastro_cells[i][j].poly[catastro_grid_buffer].x0, &catastro_cells[i][j].poly[catastro_grid_buffer].x1,
                       &catastro_cells[i][j].poly[catastro_grid_buffer].x2);
            gte_ldv0(catastro_cells[i][j].v[3]);
            gte_rtps();
            gte_stsxy(&catastro_cells[i][j].poly[catastro_grid_buffer].x3);
            p = &catastro_cells[i][j].poly[catastro_grid_buffer];
            addPrim(&D_801517C0->tail[2], p);
        }
    }
    catastro_grid_buffer ^= 1;
}
#else
INCLUDE_ASM("asm/magic/catastro/nonmatchings/catastro", catastro_grid_draw);
#endif

#ifdef NON_MATCHING
/* Registers: the game's loop values sit one t register higher (its row offset gets a3 first). */
/* Raises the grid within 2000 of the beam into a bump 2000 wide and 500 high, darkening it. */
void catastro_grid_bulge(SVECTOR *beam)
{
    int x = beam->vx, z = beam->vz - catastro_camera_matrix.t[2];
    int i0, i1, j0, j1, i, j, dx, dz, gx, gz, d, w, h, c;
    unsigned int rgb;

    i0 = (x - 2000) / 768 + 16;
    if (i0 <= 0)
        i0 = 1;
    i1 = (x + 2000) / 768 + 16;
    if (i1 > 32)
        i1 = 32;
    j0 = (z - 2000) / 768 + 8;
    if (j0 <= 0)
        j0 = 1;
    j1 = (z + 2000) / 768 + 8;
    if (j1 > 16)
        i1 = 16; /* sic: the game clamps the wrong bound */
    for (i = i0; i < i1; i++) {
        gx = i * 0x300 - 0x3000;
        dx = gx - x;
        for (j = j0; j < j1; j++) {
            gz = j * 0x300 - 0x1800;
            dz = gz - z;
            d = SquareRoot0(dx * dx + dz * dz);
            d = (d << 12) / 2000;
            w = 0x1000 - d * d / 4096;
            h = w * 125 >> 10;
            if (catastro_grid[i][j].vy < h) {
                c = (-w * 96 >> 12) + 128;
                catastro_grid[i][j].vy = h;
                rgb = c | (c << 16 | (c << 8 | 0x3C000000));
                *(unsigned int *)&catastro_cells[i - 1][j - 1].poly[1].r3 = rgb;
                *(unsigned int *)&catastro_cells[i - 1][j - 1].poly[0].r3 = rgb;
                *(unsigned int *)&catastro_cells[i - 1][j].poly[1].r2 = rgb;
                *(unsigned int *)&catastro_cells[i - 1][j].poly[0].r2 = rgb;
                *(unsigned int *)&catastro_cells[i][j - 1].poly[1].r1 = rgb;
                *(unsigned int *)&catastro_cells[i][j - 1].poly[0].r1 = rgb;
                *(unsigned int *)&catastro_cells[i][j].poly[1].r0 = rgb;
                *(unsigned int *)&catastro_cells[i][j].poly[0].r0 = rgb;
            }
        }
    }
}
#else
INCLUDE_ASM("asm/magic/catastro/nonmatchings/catastro", catastro_grid_bulge);
#endif

/* The ground: takes the stage's picture on its first frame, then draws the grid for 138 frames. */
void catastro_ground_task(void)
{
    RECT area = {0x380, 0, 0x80, 0x100};
    RECT unused; /* the game's frame has room for it */
    CatastroTask *t = (CatastroTask *)&D_80162978[D_8015169C];

    if (!t->frame) {
        catastro_grid_eye.vz = catastro_camera_matrix.t[2];
        catastro_grid_init(&catastro_grid_eye, &area);
        catastro_grid_eye.vy = 0;
    }
    catastro_grid_draw(&catastro_grid_eye);
    if (D_80062D98)
        return;
    if (++t->frame >= 138)
        t->state = -1;
}

/* A spark where the beam is. */
void catastro_spark_task(void)
{
    CatastroTask *t = (CatastroTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x5000, 0);
    catastro_spark.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&catastro_spark, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= catastro_spark_sprites[4])
        t->state = -1;
}

/* A flame rising from where the beam is. */
void catastro_flame_task(void)
{
    CatastroTask *t = (CatastroTask *)&D_80162978[D_8015169C];
    MATRIX *m = battle_place_scaled(&t->pos, t->scale, 0);

    catastro_flame.frame = t->frame;
    if (m->t[2] > 0) {
        battle_add_draw_mode(&D_801517C0->ot[m->t[2] >> 4], 0x20);
        D_80163C74 = battle_draw_sprite_set(&catastro_flame, D_801517C0->ot, 12, D_80163C74);
    }
    if (D_80062D98)
        return;
    if (++t->frame >= catastro_flame_sprites[4]) {
        t->state = -1;
        return;
    }
    t->pos.vy -= t->v.vy;
}

/* The glow in the attacker's hand, growing over 10 frames. */
void catastro_glow_task(void)
{
    CatastroTask *t = (CatastroTask *)&D_80162978[D_8015169C];
    int k = t->frame * 0x1000 / 10;

    catastro_glow_pad->scale.vx = catastro_glow_pad->scale.vy = catastro_glow_pad->scale.vz = k * 0x3000 >> 12;
    catastro_glow.shade = k;
    CompMatrix(&D_800FA6E0[catastro_attacker].m, &catastro_glow_matrix, &catastro_glow_pad->m);
    ScaleMatrix(&catastro_glow_pad->m, &catastro_glow_pad->scale);
    SetRotMatrix(&catastro_glow_pad->m);
    SetTransMatrix(&catastro_glow_pad->m);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&catastro_glow, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= 10)
        t->state = -1;
}

/* A white line flying up: it grows from pos to v over 3 frames, then shrinks into v over 3. */
void catastro_line_task(void)
{
    CatastroTask *t = (CatastroTask *)&D_80162978[D_8015169C];
    LINE_F2 *p;
    int f = t->frame, k;

    if (f < 3) {
        catastro_line_pad->a.vx = t->pos.vx;
        catastro_line_pad->a.vy = t->pos.vy;
        catastro_line_pad->a.vz = t->pos.vz;
        k = (f << 12) / 3;
        catastro_line_pad->b.vx = t->pos.vx + ((t->v.vx - t->pos.vx) * k >> 12);
        catastro_line_pad->b.vy = t->pos.vy + ((t->v.vy - t->pos.vy) * k >> 12);
        catastro_line_pad->b.vz = t->pos.vz + ((t->v.vz - t->pos.vz) * k >> 12);
    } else if ((f -= 3) < 3) {
        k = 0x1000 - (f << 12) / 3;
        catastro_line_pad->a.vx = t->pos.vx + ((t->v.vx - t->pos.vx) * k >> 12);
        catastro_line_pad->a.vy = t->pos.vy + ((t->v.vy - t->pos.vy) * k >> 12);
        catastro_line_pad->a.vz = t->pos.vz + ((t->v.vz - t->pos.vz) * k >> 12);
        catastro_line_pad->b.vx = t->v.vx;
        catastro_line_pad->b.vy = t->v.vy;
        catastro_line_pad->b.vz = t->v.vz;
    } else {
        t->state = -1;
        return;
    }
    p = (LINE_F2 *)D_80163C74;
    SetRotMatrix(&catastro_beam_matrix_cam);
    SetTransMatrix(&catastro_beam_matrix_cam);
    catastro_line_pad->z = RotTransPers3(&catastro_line_pad->a, &catastro_line_pad->b, &catastro_line_pad->b, (long *)&p->x0, (long *)&p->x1,
                                  (long *)&p->x1, &catastro_line_pad->p, &catastro_line_pad->flag);
    if (!(catastro_line_pad->flag & 0x60000)) {
        p->tag = 0x03000000;
        *(unsigned int *)&p->r0 = 0x40FFFFFF;
        AddPrim(&D_801517C0->ot[catastro_line_pad->z >> 2], p);
        D_80163C74 = p + 1;
    }
    if (!D_80062D98)
        t->frame++;
}

/* Moves the beam's point pos over the ground from target to target, a leg each: the first half of a leg straight on,
 * the second easing into the way to the next target. */
int catastro_beam_walk(SVECTOR *pos)
{
    SVECTOR bone;
    int w, s, way;

    if (!catastro_beam_started) {
        while (!(catastro_targets >> catastro_beam_to & 1))
            catastro_beam_to++;
        battle_bone_position(catastro_beam_to, D_801518E4[catastro_beam_to].bone[0], &bone);
        pos->vx = (short)(bone.vx - 1000) + rand() % 2000;
        pos->vy = 0;
        pos->vz = (short)(bone.vz - 1000) + rand() % 2000;
        catastro_leg_frames = 0;
        catastro_beam_started++;
    }
    if (!catastro_leg_frames) {
        catastro_beam_from = catastro_beam_to++;
        if (catastro_targets < 1 << catastro_beam_to)
            catastro_beam_to = -1;
        else
            for (; !(catastro_targets >> catastro_beam_to & 1); catastro_beam_to++)
                ;
        battle_bone_position(catastro_beam_from, D_801518E4[catastro_beam_from].bone[0], &bone);
        catastro_leg_way.vx = bone.vx - pos->vx;
        catastro_leg_way.vy = 0;
        catastro_leg_way.vz = bone.vz - pos->vz;
        catastro_leg_speed = SquareRoot0(VectorNormal(&catastro_leg_way, &catastro_leg_way)) / catastro_leg_first_half;
        catastro_leg_frames = catastro_leg_length;
    }
    if (catastro_leg_frames > catastro_leg_second_half) {
        pos->vx += catastro_leg_way.vx * catastro_leg_speed >> 12;
        pos->vz += catastro_leg_way.vz * catastro_leg_speed >> 12;
    } else if (catastro_beam_to != -1) {
        battle_bone_position(catastro_beam_to, D_801518E4[catastro_beam_to].bone[0], &bone);
        catastro_next_leg_way.vx = bone.vx - pos->vx;
        catastro_next_leg_way.vy = 0;
        catastro_next_leg_way.vz = bone.vz - pos->vz;
        catastro_next_leg_speed = SquareRoot0(VectorNormal(&catastro_next_leg_way, &catastro_next_leg_way)) / catastro_leg_second_half;
        w = catastro_ease((catastro_leg_frames << 12) / catastro_leg_second_half, 0x130);
        way = (w * catastro_leg_way.vx + (0x1000 - w) * catastro_next_leg_way.vx) >> 12;
        s = (w * catastro_leg_speed + (0x1000 - w) * catastro_next_leg_speed) >> 12;
        pos->vx += way * s >> 12;
        pos->vz += ((w * catastro_leg_way.vz + (0x1000 - w) * catastro_next_leg_way.vz) >> 12) * s >> 12;
    } else {
        pos->vx += catastro_leg_way.vx * catastro_leg_speed >> 12;
        pos->vz += catastro_leg_way.vz * catastro_leg_speed >> 12;
        catastro_leg_frames++;
    }
    catastro_leg_frames--;
    return 0;
}

/* The beam: for 15 frames it grows out of the hand (a glow every 5), then for 100 it runs from the hand to its point
 * on the ground, which sweeps the targets and raises the grid, throwing sparks and flames; lines fly up 5 a frame. */
void catastro_beam_task(void)
{
    CatastroTask *t = (CatastroTask *)&D_80162978[D_8015169C];
    CatastroTask *s;
    int f = t->frame, i, a, r, h;

    if (f < 15) {
        if (!D_80062D98 && !(t->frame % 5))
            battle_task_start(catastro_glow_task);
        CompMatrix(&D_800FA6E0[catastro_attacker].m, &catastro_beam_offset, &catastro_beam_matrix_cam);
        battle_square_matrix(&catastro_beam_matrix_cam);
        catastro_beam_scale.vx = f * 0xD00 / 15;
        ScaleMatrix(&catastro_beam_matrix_cam, &catastro_beam_scale);
    } else if ((f -= 15) < 100) {
        if (!D_80062D98) {
            catastro_beam_walk(&catastro_beam_point);
            catastro_grid_bulge(&catastro_beam_point);
            for (i = 0; i < 3; i++) {
                s = (CatastroTask *)&D_80162978[battle_task_start(catastro_spark_task)];
                a = i * 0x1000 / 3 + rand() % 1365;
                s->pos.vx = catastro_beam_point.vx + (rsin(a) * 1000 >> 12);
                s->pos.vy = 0;
                s->pos.vz = catastro_beam_point.vz + (rcos(a) * 1000 >> 12);
            }
            for (i = 0; i < 2; i++) {
                s = (CatastroTask *)&D_80162978[battle_task_start(catastro_flame_task)];
                a = i * 0x800 + rand() % 0x800;
                r = rand() % 700 + 500;
                s->pos.vx = catastro_beam_point.vx + (rsin(a) * r >> 12);
                s->pos.vy = 0;
                s->pos.vz = catastro_beam_point.vz + (rcos(a) * r >> 12);
                s->scale = rand() % 0x2000 + 0x4000;
                s->v.vy = rand() % 50 + 50;
            }
        }
        h = catastro_beam_matrix(&catastro_hand, &catastro_beam_point, &catastro_beam_frame);
        catastro_beam_scale.vx = 0xD00;
        catastro_beam_scale.vy = (h << 12) / 12500;
        CompMatrix(&D_800FA63C.m, &catastro_beam_frame, &catastro_beam_matrix_cam);
        battle_square_matrix(&catastro_beam_matrix_cam);
        ScaleMatrix(&catastro_beam_matrix_cam, &catastro_beam_scale);
    } else {
        t->state = -1;
        return;
    }
    SetRotMatrix(&catastro_beam_matrix_cam);
    SetTransMatrix(&catastro_beam_matrix_cam);
    D_80163C74 = battle_draw_part(&catastro_beam, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= 109)
        return;
    for (i = 0; i < 5; i++) {
        s = (CatastroTask *)&D_80162978[battle_task_start(catastro_line_task)];
        s->pos.vx = s->v.vx = rand() % 3000 - 1500;
        f = rand() % 1500 + 500; /* the line's length, in the frame's register */
        s->pos.vy = 12500 - f == 1000 ? 12500 - f : rand() % (12500 - f - 1000) + 1000;
        s->pos.vz = s->v.vz = 0;
        s->pos.vy = s->pos.vy; /* the game stores it again */
        s->v.vy = s->pos.vy + f;
    }
}

/* A spark of a burst: flies out slowing by 3/8 a frame and falls. */
void catastro_burst_spark_task(void)
{
    CatastroTask *t = (CatastroTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, t->scale, 0);
    catastro_burst_spark.frame = t->frame;
    catastro_packet = (unsigned int *)battle_draw_sprite_set(&catastro_burst_spark, D_801517C0->ot, 12, (POLY_FT4 *)catastro_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= catastro_flame_sprites[4]) {
        t->state = -1;
        return;
    }
    t->pos.vx += t->v.vx;
    t->pos.vy += t->v.vy;
    t->pos.vz += t->v.vz;
    t->v.vx = t->v.vx * 5 >> 3;
    t->v.vy = (t->v.vy * 5 >> 3) - 10;
    t->v.vz = t->v.vz * 5 >> 3;
}

/* Bursts from the hand for 35 frames, 4 sparks a frame spread along the way the hand moved. */
void catastro_burst_task(void)
{
    CatastroTask *t = (CatastroTask *)&D_80162978[D_8015169C];
    CatastroTask *s;
    SVECTOR *p;
    int i, k, r, a;

    if (D_80062D98)
        return;
    for (i = 0; i < 4; i++) {
        s = (CatastroTask *)&D_80162978[battle_task_start(catastro_burst_spark_task)];
        p = catastro_burst_pad;
        p->vx = catastro_hand.vx;
        p->vy = catastro_hand.vy;
        p->vz = catastro_hand.vz;
        if (t->frame) {
            k = (i << 12) / 4;
            p->vx = (catastro_burst_last.vx * k + p->vx * (0x1000 - k)) >> 12;
            p->vy = (catastro_burst_last.vy * k + p->vy * (0x1000 - k)) >> 12;
            p->vz = (catastro_burst_last.vz * k + p->vz * (0x1000 - k)) >> 12;
        }
        s->pos.vx = catastro_burst_pad->vx;
        s->pos.vy = catastro_burst_pad->vy;
        s->pos.vz = catastro_burst_pad->vz;
        r = rand() % 100 + 50;
        a = rand() & 0xFFF;
        s->v.vx = r * rsin(a) >> 12;
        s->v.vy = 0;
        s->v.vz = r * rcos(a) >> 12;
        s->scale = rand() % 0x800 + 0x800;
    }
    catastro_burst_last.vx = s->pos.vx;
    catastro_burst_last.vy = s->pos.vy;
    catastro_burst_last.vz = s->pos.vz;
    if (++t->frame >= 35)
        t->state = -1;
}

/* Dust where the attacker lands, 2 puffs a frame for 4 frames. */
void catastro_dust_task(void)
{
    CatastroTask *t = (CatastroTask *)&D_80162978[D_8015169C];
    int i;
    short scale;

    if (D_80062D98)
        return;
    for (i = 0; i < 2; i++) {
        catastro_dust_pad->vx = (short)(D_801518E4[catastro_attacker].node.pos.vx - 500) + rand() % 1000;
        catastro_dust_pad->vy = D_801518E4[catastro_attacker].node.pos.vy + 100;
        catastro_dust_pad->vz = (short)(D_801518E4[catastro_attacker].node.pos.vz - 500) + rand() % 1000;
        scale = rand() % 0x800 + 0x1000;
        battle_start_sprite(catastro_dust_pad, scale, scale);
    }
    if (++t->frame >= 4)
        t->state = -1;
}

/* The attacker's leap: 10000 up over 10 frames from frame 54 (dust as it leaves), held there (its flagsC 2 set from
 * frame 132 to 197), then down over 10 frames from 198, dust as it lands. */
void catastro_leap_task(void)
{
    CatastroTask *t = (CatastroTask *)&D_80162978[D_8015169C];
    int f;

    if (D_80062D98)
        return;
    f = t->frame + 1;
    if (f < 54) {
    } else if ((f -= 54) < 10) {
        if (!f)
            battle_task_start(catastro_dust_task);
        D_801518E4[catastro_attacker].node.pos.vy = f * f * 100 - f * 2000;
    } else if ((f -= 10) < 19) {
    } else if ((f -= 19) < 115) {
        if (f == 49)
            D_80151200[catastro_attacker].flagsC |= 2;
        else if (f == 114)
            D_80151200[catastro_attacker].flagsC &= ~2;
    } else if ((f -= 115) < 10) {
        D_801518E4[catastro_attacker].node.pos.vy = f * f * 100 - 10000;
    } else {
        battle_task_start(catastro_dust_task);
        D_801518E4[catastro_attacker].node.pos.vy = 0;
        t->state = -1;
        return;
    }
    t->frame++;
}

/* Fades the screen out and back in at the end. */
void catastro_fade_task(void)
{
    CatastroTask *t = (CatastroTask *)&D_80162978[D_8015169C];

    if (D_80062D98)
        return;
    if (!t->frame)
        battle_fade_in(4);
    if (t->frame == 4)
        D_800F5B74.v = 0;
    if (t->frame == 5) {
        battle_fade_out(5);
        t->state = -1;
    }
    t->frame++;
}

/* The effect's timeline; keeps the hand's place in catastro_hand. */
void catastro_main_task(void)
{
    CatastroTask *t = (CatastroTask *)&D_80162978[D_8015169C];
    BattleHitRequest *hit;
    int f;

    battle_matrix_relative(&D_800FA63C.m, &D_800FA6E0[catastro_attacker].m, catastro_hand_pad);
    ApplyMatrixSV(catastro_hand_pad, &catastro_hand_offset, &catastro_hand);
    catastro_hand.vx += catastro_hand_pad->t[0];
    catastro_hand.vy += catastro_hand_pad->t[1];
    catastro_hand.vz += catastro_hand_pad->t[2];
    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 54) {
        if (!f) {
            D_800F5B70 = 0x40;
            D_800F5B71 = 0x10;
            D_800F5B72 = 0;
            battle_ease_start(0x500, 10);
        }
        if (f == 30) {
            battle_task_start(catastro_burst_task);
            battle_sound(0x20, battle_pan_of(POS(catastro_attacker)), 0x18C);
        }
    } else if ((f -= 54) < 10) {
    } else if ((f -= 10) < 19) {
        if (!f)
            catastro_ground = (CatastroTask *)&D_80162978[battle_task_start(catastro_ground_task)];
    } else if ((f -= 19) < 115) {
        if (!f) {
            battle_task_start(catastro_beam_task);
            ((CatastroTask *)&D_80162978[battle_task_start(catastro_flash_task)])->pos = catastro_hand;
            battle_sound(0x20, battle_pan_of(&catastro_hand), 0x182);
        }
        if (f == 15)
            battle_task_start(catastro_shake_task);
        if (f >= 15 && (f -= 15) % 9 == 4 && catastro_hits_shown < 10) {
            hit = battle_new_hit_request(10);
            hit->actor = catastro_hits[catastro_hits_shown].actor;
            hit->x10 = catastro_hits[catastro_hits_shown].hit;
            catastro_hits_shown++;
        }
    } else if ((f -= 115) < 10) {
        if (!f)
            battle_task_start(catastro_fade_task);
    } else if ((f -= 10) < 10) {
        if (!f)
            battle_sound(0x20, battle_pan_of(POS(catastro_attacker)), 0x38);
    } else {
        D_800F8380 = 0;
        t->state = -1;
    }
    t->frame++;
}

void catastro_flip_task(void)
{
    CatastroTask *t = (CatastroTask *)&D_80162978[D_8015169C];

    catastro_packet = (unsigned int *)catastro_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2) {
        t->state = -1;
        D_800FAFDC = 0;
    }
}

/* Lists the action's hits by actor. */
void catastro_list_hits(void)
{
    int n = 0, actor, i;

    for (actor = 0; actor < 10; actor++) {
        for (i = 0; i < 10; i++) {
            if (D_801517F0[i] == actor) {
                catastro_hits[n].actor = actor;
                catastro_hits[n].hit = i;
                n++;
            }
        }
    }
}

void catastro_begin(int targets, int attacker)
{
    int n;

    battle_queue_tim(catastro_texture, 0, 0, 0);
    battle_task_start(catastro_flip_task);
    catastro_targets = targets;
    catastro_attacker = attacker;
    battle_targets_middle(targets, &catastro_targets_middle);
    if (catastro_targets_middle.vz < D_801518E4[attacker].node.pos.vz)
        catastro_camera_turn.vy = 0x800;
    RotMatrixYXZ(&catastro_camera_turn, &catastro_camera_matrix);
    catastro_camera_matrix.t[0] = 0;
    catastro_camera_matrix.t[1] = 0;
    catastro_camera_matrix.t[2] = catastro_targets_middle.vz;
    n = 90 / battle_count_targets(targets);
    catastro_leg_length = n;
    catastro_leg_first_half = n / 2;
    catastro_leg_second_half = n - n / 2;
    catastro_list_hits();
    ((CatastroTask *)&D_80162978[battle_task_start(catastro_main_task)])->pos = catastro_targets_middle;
    battle_task_start(catastro_leap_task);
    catastro_camera_start(catastro_camera_script, &catastro_camera_matrix, attacker);
    D_800FAFDC = 1;
    D_800F8380 |= 8;
}
