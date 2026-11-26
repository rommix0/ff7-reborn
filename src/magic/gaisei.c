/* MAGIC/GAISEI.BIN: 0x801B0000-0x801B334C, then its texture, ground models, flipbooks and draw records to 0x801BEEC0,
 * then (past the file) its packet buffers and state. A glow flies from the attacker to the targets' middle trailing
 * sparks and splashes (sound 0x175, the camera shaking); two rings burst there (0xFA, the screen flashing and the
 * camera bouncing); the stage is drawn from above into VRAM and a disc of ground cut from it rises under the targets,
 * carrying them, sparks thrown off it, then breaks up and falls (0x1AC), throwing the targets up to land and be hit
 * (0x149, 0x152). Needs MASPSXFLAGS=--expand-div (its divides carry break checks). */

#include "magic.h"

/* libgte's inline GTE steps, each on the registers the compiler picks (as the renderers' code has them). */
#ifdef NATIVE
unsigned int gte_read_ctrl(int reg);
#define gte_SetRotMatrix_r(r) gte_SetRotMatrix(r)
#define gte_SetTransMatrix_r(r) gte_SetTransMatrix(r)
#define gte_ldclmv_r(m) gte_ldclmv(m)
#define gte_stclmv_r(m) gte_stclmv(m)
#define gte_ldlv0_r(v) gte_ldlv0(v)
#define gte_stlvl_r(v) gte_stlvl(v)
#define gte_ldv0_r(v) gte_ldv0(v)
#define gte_ldv3(a, b, c)                                                                                              \
    (gte_write(0, ((unsigned int *)(a))[0]), gte_write(1, ((unsigned int *)(a))[1]),                                   \
     gte_write(2, ((unsigned int *)(b))[0]), gte_write(3, ((unsigned int *)(b))[1]),                                   \
     gte_write(4, ((unsigned int *)(c))[0]), gte_write(5, ((unsigned int *)(c))[1]))
#define gte_rtpt() gte_cmd(0x280030)
#define gte_rtps() gte_cmd(0x180001)
#define gte_nclip() gte_cmd(0x1400006)
#define gte_avsz3() gte_cmd(0x158002D)
#define gte_avsz4() gte_cmd(0x168002E)
#define gte_dpct() gte_cmd(0xF8002A)
#define gte_stflg(p) (*(long *)(p) = gte_read_ctrl(31))
#define gte_stopz(p) (*(long *)(p) = gte_read(24))
#define gte_stotz(p) (*(long *)(p) = gte_read(7))
#define gte_stsxy(p) (*(unsigned int *)(p) = gte_read(14))
#define gte_stsxy3(a, b, c)                                                                                            \
    (*(unsigned int *)(a) = gte_read(12), *(unsigned int *)(b) = gte_read(13), *(unsigned int *)(c) = gte_read(14))
#define gte_ldrgb3(a, b, c)                                                                                            \
    (gte_write(20, *(unsigned int *)(a)), gte_write(21, *(unsigned int *)(b)), gte_write(22, *(unsigned int *)(c)),    \
     gte_write(6, *(unsigned int *)(c)))
#define gte_lddp(v) gte_write(8, (v))
#define gte_strgb3(a, b, c)                                                                                            \
    (*(unsigned int *)(a) = gte_read(20), *(unsigned int *)(b) = gte_read(21), *(unsigned int *)(c) = gte_read(22))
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
#define gte_dpct() __asm__ volatile("nop\nnop\n.word 0x4AF8002A")
#define gte_stflg(p) __asm__ volatile("cfc2 $12, $31\nnop\nsw $12, 0(%0)" : : "r"(p) : "$12", "memory")
#define gte_stopz(p) __asm__ volatile("swc2 $24, 0(%0)" : : "r"(p) : "memory")
#define gte_stotz(p) __asm__ volatile("swc2 $7, 0(%0)" : : "r"(p) : "memory")
#define gte_stsxy(p) __asm__ volatile("swc2 $14, 0(%0)" : : "r"(p) : "memory")
#define gte_stsxy3(a, b, c)                                                                                            \
    __asm__ volatile("swc2 $12, 0(%0)\nswc2 $13, 0(%1)\nswc2 $14, 0(%2)" : : "r"(a), "r"(b), "r"(c) : "memory")
#define gte_ldrgb3(a, b, c)                                                                                            \
    __asm__ volatile("lwc2 $20, 0(%0)\nlwc2 $21, 0(%1)\nlwc2 $22, 0(%2)\nlwc2 $6, 0(%2)" : : "r"(a), "r"(b), "r"(c))
#define gte_lddp(v) __asm__ volatile("mtc2 %0, $8" : : "r"(v))
#define gte_strgb3(a, b, c)                                                                                            \
    __asm__ volatile("swc2 $20, 0(%0)\nswc2 $21, 0(%1)\nswc2 $22, 0(%2)" : : "r"(a), "r"(b), "r"(c) : "memory")
#endif

/* Every task of the file sees its slot this way. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short pad14;
    short spin; /* a turn about z */
    short pad18;
    short kind; /* a flipbook or a splash's frame */
    short actor; /* a thrown actor's */
    short attacker;
} GaiseiTask;

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* A flipbook as battle_draw_sprite_set reads it: +4 its frames. */
typedef struct {
    int x0;
    int frames;
} GaiseiBook;

/* The ground's model part: its size, then its vertices. */
typedef struct {
    short size, pad2;
    SVECTOR v[0];
} GaiseiMesh;

/* A model part's polygons, after its vertices: textured triangles and quads, gouraud triangles and quads. Vertices
 * are byte offsets into the part's vertices. */
typedef struct {
    short v[3];
    unsigned char grey, pad7;
    unsigned int uv0; /* and the CLUT */
    unsigned short uv1, uv2;
} GaiseiFT3;

typedef struct {
    short v[4];
    unsigned int uv0;
    unsigned short uv1, uv2, uv3;
    unsigned char grey, pad13;
} GaiseiFT4;

typedef struct {
    short v[3], pad6;
    unsigned int rgb[3];
} GaiseiG3;

typedef struct {
    short v[4];
    unsigned int rgb[4];
} GaiseiG4;

/* The scratchpad as the piece renderer uses it: a triangle's corners about its middle, and its matrix. */
typedef struct {
    SVECTOR v[3];
    short pad18[4];
    SVECTOR mid;
    MATRIX m;
} GaiseiPiece;
#define PIECE ((GaiseiPiece *)0x1F800300)

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_queue_load_image(RECT *rect, void *p);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void *battle_flash_view(unsigned char a, unsigned char b, unsigned char c);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
int rsin(int a);
int rcos(int a);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *RotMatrixX(long r, MATRIX *m);
MATRIX *RotMatrixZ(long r, MATRIX *m);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
void ReadGeomOffset(long *x, long *y);
void SetGeomOffset(long x, long y);
void func_80044AC0(DR_ENV *p, DRAWENV *env);  /* SetDrawEnv */
void func_80044978(DR_OFFSET *p, RECT *r);    /* SetDrawArea */
void func_800449FC(DR_OFFSET *p, short *ofs); /* SetDrawOffset */
void SetTile(TILE *p);
void SetPolyFT4(void *p);
void AddPrim(void *ot, void *p);

extern void *D_8016209C; /* the stage's section 1 */
extern BattleVec D_801031E8; /* the point the camera looks at */

extern unsigned char gaisei_tim[];   /* the texture (a TIM) */
extern SVECTOR gaisei_ground_from[];         /* the ground's vertices as it rises, */
extern SVECTOR gaisei_ground_to[];         /* and as it ends */
extern GaiseiMesh gaisei_ground_part;        /* the ground's model part: its vertices move between the two above */
extern unsigned char gaisei_result[];   /* what the entry returns */
extern BattleDraw gaisei_view_draw;        /* the stage, drawn again from above */
extern SVECTOR gaisei_view_rot;           /* the view from above: its turn, */
extern VECTOR gaisei_view_scale;            /* its scale */
extern POLY_FT4 gaisei_view_back;          /* the quad the stage is drawn behind */
extern TILE gaisei_view_clear;              /* clears the view's rectangle */
extern BattleSpriteSet gaisei_splash;   /* a splash */
extern BattleSpriteSet gaisei_spark;   /* a spark */
extern GaiseiBook *gaisei_spark_books[2];    /* the sparks' flipbooks */
extern SVECTOR gaisei_ring_rot;           /* the first ring's turn */
extern BattleDraw gaisei_ring_draw;        /* the first ring */
extern SVECTOR gaisei_ring2_rot;           /* the second ring's turn */
extern BattleDraw gaisei_ring2_draw;        /* the second ring */
extern VECTOR gaisei_broken_scale;            /* the broken ground's scale */
extern SVECTOR gaisei_broken_rot;           /* and turn */
extern BattleDraw gaisei_broken_draw;        /* the broken ground */
extern VECTOR gaisei_ground_scale;            /* the rising ground's scale */
extern SVECTOR gaisei_ground_rot;           /* and turn */
extern BattleDraw gaisei_ground_draw;        /* the rising ground */
extern short gaisei_flash_level;             /* the flash's level */
extern RECT gaisei_view_rect;              /* where the view from above is drawn in VRAM */
extern SVECTOR gaisei_view_height;           /* its height (vy) */
extern unsigned short gaisei_pixels[2]; /* two pixels, */
extern RECT gaisei_pixels_rect;              /* and where they go */
extern DR_ENV gaisei_view_env;
extern DR_OFFSET gaisei_view_area;         /* a DR_AREA */
extern DR_OFFSET gaisei_view_offset;
extern short gaisei_view_origin[2];          /* the view's origin */
extern SVECTOR gaisei_spark_turn;           /* a spark's direction, turned */
extern SVECTOR gaisei_spark_step;           /* and as a step */
extern unsigned char gaisei_packets[2][0xC000]; /* past the file: the packets of this frame and the last */
extern void *gaisei_packet;             /* the next free packet */
extern short gaisei_targets;             /* the targets */
extern short gaisei_nearest[10];         /* each actor's nearest ground vertex */
extern VECTOR gaisei_view_place;            /* the view from above's place */
extern SVECTOR gaisei_middle;           /* the targets' middle */
extern SVECTOR gaisei_places[10];       /* each actor's place before the ground rose */
extern SVECTOR gaisei_pieces[0x70];     /* the broken ground's pieces, */
extern SVECTOR gaisei_piece_steps[0x70];     /* and their steps */

void *gaisei_draw_pieces(BattleDraw *d, unsigned int *ot, int depth, void *p, SVECTOR *verts, MATRIX *m, MATRIX *r);
void *gaisei_draw_part(BattleDraw *d, unsigned int *ot, int depth, void *p);
void gaisei_tipped_vector(short base, short range, SVECTOR *out);
void gaisei_find_nearest(void);
void gaisei_begin(int targets, int attacker);

unsigned char *gaisei_start(int targets, int attacker)
{
    gaisei_begin(targets, attacker);
    return gaisei_result;
}

/* Draws a part as broken pieces: each triangle about its middle, turned by r and moved by its piece in pieces (one per
 * triangle, in order), all under m; its textured triangles (it has no quads) and gouraud triangles, both faces. */
#ifdef NON_MATCHING
/* Registers throughout: the game spills ot, depth, tpage and the counts to the stack and keeps the piece pointer in two
 * registers; the GTE steps and the packets are as the game's. */
void *gaisei_draw_pieces(BattleDraw *d, unsigned int *ot, int depth, void *p, SVECTOR *pieces, MATRIX *m, MATRIX *r)
{
    long flag, otz;
    unsigned int c;
    unsigned char *verts;
    union {
        short *s;
        GaiseiFT3 *ft3;
        GaiseiG3 *g3;
    } at;
    SVECTOR *v0, *v1, *v2;
    unsigned short tpage;
    int i, n;

    verts = (unsigned char *)d->model + 4;
    at.s = (short *)(verts + *(int *)d->model);
    n = *at.s++;
    tpage = d->tpage | (*at.s++ & 0x19F);
    v0 = (SVECTOR *)(verts + at.ft3->v[0]);
    v1 = (SVECTOR *)(verts + at.ft3->v[1]);
    v2 = (SVECTOR *)(verts + at.ft3->v[2]);
    for (i = 0; i < n; i++, at.ft3++) {
        PIECE->mid.vx = (v0->vx + v1->vx + v2->vx) / 3;
        PIECE->mid.vy = (v0->vy + v1->vy + v2->vy) / 3;
        PIECE->mid.vz = (v0->vz + v1->vz + v2->vz) / 3;
        PIECE->v[0].vx = v0->vx - PIECE->mid.vx;
        PIECE->v[0].vy = v0->vy - PIECE->mid.vy;
        PIECE->v[0].vz = v0->vz - PIECE->mid.vz;
        PIECE->v[1].vx = v1->vx - PIECE->mid.vx;
        PIECE->v[1].vy = v1->vy - PIECE->mid.vy;
        PIECE->v[1].vz = v1->vz - PIECE->mid.vz;
        PIECE->v[2].vx = v2->vx - PIECE->mid.vx;
        PIECE->v[2].vy = v2->vy - PIECE->mid.vy;
        PIECE->v[2].vz = v2->vz - PIECE->mid.vz;
        r->t[0] = PIECE->mid.vx + pieces->vx;
        r->t[1] = PIECE->mid.vy + pieces->vy;
        r->t[2] = PIECE->mid.vz + pieces->vz;
        pieces++;
        gte_SetRotMatrix_r(m);
        gte_ldclmv_r(r);
        gte_rtir();
        gte_stclmv_r(&PIECE->m);
        gte_ldclmv_r(&r->m[0][1]);
        gte_rtir();
        gte_stclmv_r(&PIECE->m.m[0][1]);
        gte_ldclmv_r(&r->m[0][2]);
        gte_rtir();
        gte_stclmv_r(&PIECE->m.m[0][2]);
        gte_SetTransMatrix_r(m);
        gte_ldlv0_r(r->t);
        gte_rt();
        gte_stlvl_r(PIECE->m.t);
        gte_SetRotMatrix_r(&PIECE->m);
        gte_SetTransMatrix_r(&PIECE->m);
        gte_ldv3(&PIECE->v[0], &PIECE->v[1], &PIECE->v[2]);
        gte_rtpt();
        v0 = (SVECTOR *)(verts + at.ft3[1].v[0]);
        v1 = (SVECTOR *)(verts + at.ft3[1].v[1]);
        v2 = (SVECTOR *)(verts + at.ft3[1].v[2]);
        gte_stflg(&flag);
        if (flag & 0x60000)
            continue;
        gte_avsz3();
        ((POLY_FT3 *)p)->tag = 0x07000000;
        gte_stotz(&otz);
        addPrim(ot + (otz >> (14 - depth)), p);
        gte_stsxy3(&((POLY_FT3 *)p)->x0, &((POLY_FT3 *)p)->x1, &((POLY_FT3 *)p)->x2);
        *(unsigned int *)&((POLY_FT3 *)p)->u0 = at.ft3->uv0;
        *(unsigned short *)&((POLY_FT3 *)p)->u1 = at.ft3->uv1;
        ((POLY_FT3 *)p)->tpage = tpage;
        *(unsigned short *)&((POLY_FT3 *)p)->u2 = at.ft3->uv2;
        if (d->flags & 0x80)
            c = at.ft3->grey;
        else
            c = (short)d->shade;
        *(unsigned int *)&((POLY_FT3 *)p)->r0 = c << 16 | c << 8 | 0x24000000 | c;
        if (d->flags & 8)
            ((POLY_FT3 *)p)->code |= 2;
        p = (POLY_FT3 *)p + 1;
    }

    at.s += 2;
    n = *at.s;
    at.s += 2;
    v0 = (SVECTOR *)(verts + at.g3->v[0]);
    v1 = (SVECTOR *)(verts + at.g3->v[1]);
    v2 = (SVECTOR *)(verts + at.g3->v[2]);
    for (i = 0; i < n; i++, at.g3++) {
        PIECE->mid.vx = (v0->vx + v1->vx + v2->vx) / 3;
        PIECE->mid.vy = (v0->vy + v1->vy + v2->vy) / 3;
        PIECE->mid.vz = (v0->vz + v1->vz + v2->vz) / 3;
        PIECE->v[0].vx = v0->vx - PIECE->mid.vx;
        PIECE->v[0].vy = v0->vy - PIECE->mid.vy;
        PIECE->v[0].vz = v0->vz - PIECE->mid.vz;
        PIECE->v[1].vx = v1->vx - PIECE->mid.vx;
        PIECE->v[1].vy = v1->vy - PIECE->mid.vy;
        PIECE->v[1].vz = v1->vz - PIECE->mid.vz;
        PIECE->v[2].vx = v2->vx - PIECE->mid.vx;
        PIECE->v[2].vy = v2->vy - PIECE->mid.vy;
        PIECE->v[2].vz = v2->vz - PIECE->mid.vz;
        r->t[0] = PIECE->mid.vx + pieces->vx;
        r->t[1] = PIECE->mid.vy + pieces->vy;
        r->t[2] = PIECE->mid.vz + pieces->vz;
        pieces++;
        gte_SetRotMatrix_r(m);
        gte_ldclmv_r(r);
        gte_rtir();
        gte_stclmv_r(&PIECE->m);
        gte_ldclmv_r(&r->m[0][1]);
        gte_rtir();
        gte_stclmv_r(&PIECE->m.m[0][1]);
        gte_ldclmv_r(&r->m[0][2]);
        gte_rtir();
        gte_stclmv_r(&PIECE->m.m[0][2]);
        gte_SetTransMatrix_r(m);
        gte_ldlv0_r(r->t);
        gte_rt();
        gte_stlvl_r(PIECE->m.t);
        gte_SetRotMatrix_r(&PIECE->m);
        gte_SetTransMatrix_r(&PIECE->m);
        gte_ldv3(&PIECE->v[0], &PIECE->v[1], &PIECE->v[2]);
        gte_rtpt();
        v0 = (SVECTOR *)(verts + at.g3[1].v[0]);
        v1 = (SVECTOR *)(verts + at.g3[1].v[1]);
        v2 = (SVECTOR *)(verts + at.g3[1].v[2]);
        gte_stflg(&flag);
        if (flag & 0x60000)
            continue;
        gte_avsz3();
        ((POLY_G3 *)p)->tag = 0x06000000;
        gte_stotz(&otz);
        addPrim(ot + (otz >> (14 - depth)), p);
        gte_stsxy3(&((POLY_G3 *)p)->x0, &((POLY_G3 *)p)->x1, &((POLY_G3 *)p)->x2);
        gte_ldrgb3(&at.g3->rgb[0], &at.g3->rgb[1], &at.g3->rgb[2]);
        gte_lddp(d->shade);
        gte_dpct();
        gte_strgb3(&((POLY_G3 *)p)->r0, &((POLY_G3 *)p)->r1, &((POLY_G3 *)p)->r2);
        ((POLY_G3 *)p)->code = d->flags & 8 ? 0x32 : 0x30;
        p = (POLY_G3 *)p + 1;
    }
    return p;
}

#else
INCLUDE_ASM("asm/magic/gaisei/nonmatchings/gaisei", gaisei_draw_pieces);
#endif

/* Draws a part (battle_draw_part's, the file's own copy): its textured triangles (one face) and quads, then its
 * gouraud triangles and quads (both faces), each polygon at its average depth >> (14 - depth). */
#ifdef NON_MATCHING
/* Registers: the game keeps the packet in a3 and one more saved register (s6) for the tag masks; the steps are as the
 * game's. */
void *gaisei_draw_part(BattleDraw *d, unsigned int *ot, int depth, void *p)
{
    long flag, opz, otz;
    unsigned int c;
    unsigned char *verts;
    union {
        short *s;
        GaiseiFT3 *ft3;
        GaiseiFT4 *ft4;
        GaiseiG3 *g3;
        GaiseiG4 *g4;
    } at;
    SVECTOR *v0, *v1, *v2;
    unsigned short tpage;
    int i, n;

    verts = (unsigned char *)d->model + 4;
    at.s = (short *)(verts + *(int *)d->model);
    n = *at.s++;
    tpage = d->tpage | (*at.s++ & 0x19F);
    v0 = (SVECTOR *)(verts + at.ft3->v[0]);
    v1 = (SVECTOR *)(verts + at.ft3->v[1]);
    v2 = (SVECTOR *)(verts + at.ft3->v[2]);
    for (i = 0; i < n; i++, at.ft3++) {
        gte_ldv3(v0, v1, v2);
        gte_rtpt();
        v0 = (SVECTOR *)(verts + at.ft3[1].v[0]);
        v1 = (SVECTOR *)(verts + at.ft3[1].v[1]);
        v2 = (SVECTOR *)(verts + at.ft3[1].v[2]);
        gte_stflg(&flag);
        gte_nclip();
        if (flag & 0x60000)
            continue;
        gte_stopz(&opz);
        if (opz <= 0)
            continue;
        gte_avsz3();
        ((POLY_FT3 *)p)->tag = 0x07000000;
        gte_stotz(&otz);
        addPrim(ot + (otz >> (14 - depth)), p);
        gte_stsxy3(&((POLY_FT3 *)p)->x0, &((POLY_FT3 *)p)->x1, &((POLY_FT3 *)p)->x2);
        *(unsigned int *)&((POLY_FT3 *)p)->u0 = at.ft3->uv0;
        *(unsigned short *)&((POLY_FT3 *)p)->u1 = at.ft3->uv1;
        ((POLY_FT3 *)p)->tpage = tpage;
        *(unsigned short *)&((POLY_FT3 *)p)->u2 = at.ft3->uv2;
        if (d->flags & 0x80) {
            c = at.ft3->grey;
            *(unsigned int *)&((POLY_FT3 *)p)->r0 = c << 16 | c << 8 | 0x24000000 | c;
        } else
            *(unsigned int *)&((POLY_FT3 *)p)->r0 = 0x24808080;
        p = (POLY_FT3 *)p + 1;
    }

    n = *at.s;
    at.s += 2;
    v0 = (SVECTOR *)(verts + at.ft4->v[0]);
    v1 = (SVECTOR *)(verts + at.ft4->v[1]);
    v2 = (SVECTOR *)(verts + at.ft4->v[2]);
    for (i = 0; i < n; i++, at.ft4++) {
        gte_ldv3(v0, v1, v2);
        gte_rtpt();
        v0 = (SVECTOR *)(verts + at.ft4[1].v[0]);
        v1 = (SVECTOR *)(verts + at.ft4[1].v[1]);
        v2 = (SVECTOR *)(verts + at.ft4[1].v[2]);
        gte_stflg(&flag);
        gte_nclip();
        if (flag & 0x60000)
            continue;
        gte_stopz(&opz);
        if (opz < 0)
            continue;
        gte_stsxy3(&((POLY_FT4 *)p)->x0, &((POLY_FT4 *)p)->x1, &((POLY_FT4 *)p)->x2);
        gte_ldv0_r(verts + at.ft4->v[3]);
        gte_rtps();
        gte_stsxy(&((POLY_FT4 *)p)->x3);
        gte_avsz4();
        gte_stotz(&otz);
        ((POLY_FT4 *)p)->tag = 0x09000000;
        addPrim(ot + (otz >> (14 - depth)), p);
        *(unsigned int *)&((POLY_FT4 *)p)->u0 = at.ft4->uv0;
        *(unsigned short *)&((POLY_FT4 *)p)->u1 = at.ft4->uv1;
        *(unsigned short *)&((POLY_FT4 *)p)->u2 = at.ft4->uv2;
        ((POLY_FT4 *)p)->tpage = tpage;
        *(unsigned short *)&((POLY_FT4 *)p)->u3 = at.ft4->uv3;
        if (d->flags & 0x80) {
            c = at.ft4->grey;
            *(unsigned int *)&((POLY_FT4 *)p)->r0 = c << 16 | c << 8 | 0x2C000000 | c;
        } else
            *(unsigned int *)&((POLY_FT4 *)p)->r0 = 0x2C808080;
        p = (POLY_FT4 *)p + 1;
    }

    n = *at.s;
    at.s += 2;
    v0 = (SVECTOR *)(verts + at.g3->v[0]);
    v1 = (SVECTOR *)(verts + at.g3->v[1]);
    v2 = (SVECTOR *)(verts + at.g3->v[2]);
    for (i = 0; i < n; i++, at.g3++) {
        gte_ldv3(v0, v1, v2);
        gte_rtpt();
        v0 = (SVECTOR *)(verts + at.g3[1].v[0]);
        v1 = (SVECTOR *)(verts + at.g3[1].v[1]);
        v2 = (SVECTOR *)(verts + at.g3[1].v[2]);
        gte_stflg(&flag);
        gte_nclip();
        if (flag & 0x60000)
            continue;
        gte_stopz(&opz);
        if (opz < 0)
            continue;
        gte_avsz3();
        ((POLY_G3 *)p)->tag = 0x06000000;
        gte_stotz(&otz);
        addPrim(ot + (otz >> (14 - depth)), p);
        gte_stsxy3(&((POLY_G3 *)p)->x0, &((POLY_G3 *)p)->x1, &((POLY_G3 *)p)->x2);
        *(unsigned int *)&((POLY_G3 *)p)->r0 = at.g3->rgb[0];
        *(unsigned int *)&((POLY_G3 *)p)->r1 = at.g3->rgb[1];
        *(unsigned int *)&((POLY_G3 *)p)->r2 = at.g3->rgb[2];
        p = (POLY_G3 *)p + 1;
    }

    n = *at.s;
    at.s += 2;
    v0 = (SVECTOR *)(verts + at.g4->v[0]);
    v1 = (SVECTOR *)(verts + at.g4->v[1]);
    v2 = (SVECTOR *)(verts + at.g4->v[2]);
    for (i = 0; i < n; i++, at.g4++) {
        gte_ldv3(v0, v1, v2);
        gte_rtpt();
        v0 = (SVECTOR *)(verts + at.g4[1].v[0]);
        v1 = (SVECTOR *)(verts + at.g4[1].v[1]);
        v2 = (SVECTOR *)(verts + at.g4[1].v[2]);
        gte_stflg(&flag);
        gte_nclip();
        if (flag & 0x60000)
            continue;
        gte_stopz(&opz);
        if (opz < 0)
            continue;
        gte_stsxy3(&((POLY_G4 *)p)->x0, &((POLY_G4 *)p)->x1, &((POLY_G4 *)p)->x2);
        gte_ldv0_r(verts + at.g4->v[3]);
        gte_rtps();
        gte_stsxy(&((POLY_G4 *)p)->x3);
        gte_avsz4();
        gte_stotz(&otz);
        ((POLY_G4 *)p)->tag = 0x08000000;
        addPrim(ot + (otz >> (14 - depth)), p);
        *(unsigned int *)&((POLY_G4 *)p)->r0 = at.g4->rgb[0];
        *(unsigned int *)&((POLY_G4 *)p)->r1 = at.g4->rgb[1];
        *(unsigned int *)&((POLY_G4 *)p)->r2 = at.g4->rgb[2];
        *(unsigned int *)&((POLY_G4 *)p)->r3 = at.g4->rgb[3];
        p = (POLY_G4 *)p + 1;
    }
    return p;
}

#else
INCLUDE_ASM("asm/magic/gaisei/nonmatchings/gaisei", gaisei_draw_part);
#endif

/* The middle of the targets' hit bones; nothing here calls it. */
void gaisei_targets_middle(short mask, SVECTOR *out)
{
    VECTOR sum;
    SVECTOR p;
    short i, n;

    n = 0;
    sum.vx = sum.vy = sum.vz = 0;
    for (i = 0; i < 10; i++) {
        if (mask >> i & 1) {
            battle_bone_position(i, D_801518E4[i].bone[0], &p);
            n++;
            sum.vx += p.vx;
            sum.vy += p.vy;
            sum.vz += p.vz;
        }
    }
    out->vx = sum.vx / n;
    out->vy = sum.vy / n;
    out->vz = sum.vz / n;
}

/* A vector of y base +- range, tipped a little at random. */
void gaisei_tipped_vector(short base, short range, SVECTOR *out)
{
    SVECTOR v, r;
    MATRIX m;

    v.vx = v.vz = 0;
    v.vy = base + (rand() % range * 2 - range);
    r.vy = 0;
    r.vx = rand() % 800 - 400;
    r.vz = rand() % 800 - 400;
    RotMatrix(&r, &m);
    ApplyMatrixSV(&m, &v, out);
}

/* Sets the GTE to draw at pos turned by rot and scaled, pushed dist away from the eye; nothing here calls it. */
void gaisei_set_gte(SVECTOR *pos, SVECTOR *rot, short scale, int dist)
{
    MATRIX m, r;
    VECTOR n;
    long flag;
    short i;

    for (i = 0; i < 3; i++)
        m.m[0][i] = m.m[1][i] = m.m[2][i] = 0;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(pos, (VECTOR *)m.t, &flag);
    if (dist) {
        VectorNormal((VECTOR *)m.t, &n);
        m.t[0] += dist * n.vx >> 12;
        m.t[1] += dist * n.vy >> 12;
        m.t[2] += dist * n.vz >> 12;
    }
    m.m[0][0] = m.m[1][1] = m.m[2][2] = scale;
    RotMatrixYXZ(rot, &r);
    MulMatrix(&m, &r);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void gaisei_flip_task(void)
{
    GaiseiTask *t = (GaiseiTask *)&D_80162978[D_8015169C];

    gaisei_packet = gaisei_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* Draws the stage again, seen from view->vy above the targets, into the rectangle r of the frame not shown: the
 * ground's texture. */
void gaisei_draw_view(SVECTOR *view, RECT *r)
{
    MATRIX m;
    long ofx, ofy;

    RotMatrix(&gaisei_view_rot, &m);
    ScaleMatrix(&m, &gaisei_view_scale);
    m.t[0] = gaisei_view_place.vx;
    m.t[1] = gaisei_view_place.vz;
    m.t[2] = view->vy;
    func_80044AC0(&gaisei_view_env, &D_800FAFF4[D_800F8368 ^ 1].draw);
    AddPrim(&D_801517C0->tail[5], &gaisei_view_env);
    AddPrim(&D_801517C0->tail[5], &gaisei_view_back);
    ReadGeomOffset(&ofx, &ofy);
    SetGeomOffset(r->w / 2, r->h / 2);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    gaisei_view_draw.model = D_8016209C;
    D_80163C74 = gaisei_draw_part(&gaisei_view_draw, &D_801517C0->tail[5], 0, D_80163C74);
    SetGeomOffset(ofx, ofy);
    SetTile(&gaisei_view_clear);
    AddPrim(&D_801517C0->tail[5], &gaisei_view_clear);
    func_80044978(&gaisei_view_area, r);
    AddPrim(&D_801517C0->tail[5], &gaisei_view_area);
    gaisei_view_origin[0] = r->x;
    gaisei_view_origin[1] = r->y;
    func_800449FC(&gaisei_view_offset, gaisei_view_origin);
    AddPrim(&D_801517C0->tail[5], &gaisei_view_offset);
}

/* A quad over the screen; nothing here calls it. */
void gaisei_view_quad(void)
{
    POLY_FT4 *p = D_80163C74;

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
    p->tpage = 0x10D;
    AddPrim(&D_801517C0->tail[5], p);
    D_80163C74 = p + 1;
}

/* A splash thrown off the ground, bouncing, 30 frames, fading over the last 8. */
void gaisei_splash_task(void)
{
    GaiseiTask *t = (GaiseiTask *)&D_80162978[D_8015169C];
    MATRIX r, m;
    SVECTOR rot;
    long flag;
    short i, grey;

    for (i = 0; i < 3; i++)
        m.m[0][i] = m.m[1][i] = m.m[2][i] = 0;
    if (t->frame < 22)
        grey = 8;
    else
        grey = 30 - t->frame;
    rot.vx = rot.vy = 0;
    rot.vz = t->spin;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&t->pos, (VECTOR *)m.t, &flag);
    m.m[0][0] = m.m[1][1] = m.m[2][2] = 0x800;
    RotMatrixYXZ(&rot, &r);
    MulMatrix(&m, &r);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    gaisei_splash.frame = t->kind;
    gaisei_splash.code = grey == 8 ? 0x2C : 0x2E;
    gaisei_splash.r = gaisei_splash.g = gaisei_splash.b = grey << 4;
    D_80163C74 = battle_draw_sprite_set(&gaisei_splash, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    if (t->pos.vy > 0) {
        t->pos.vy = 0;
        t->vel.vy *= -1;
    }
    t->vel.vy += 20;
    t->spin += 0x200;
    if (++t->frame == 30)
        t->state = -1;
}

/* A spark: a flipbook drifting to a stop. */
void gaisei_spark_task(void)
{
    GaiseiTask *t = (GaiseiTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2000, 0);
    gaisei_spark.data = (unsigned char *)gaisei_spark_books[t->kind];
    gaisei_spark.frame = t->frame;
    gaisei_packet = battle_draw_sprite_set(&gaisei_spark, D_801517C0->ot, 12, gaisei_packet);
    if (D_80062D98)
        return;
    t->vel.vx -= t->vel.vx / 16;
    t->vel.vy -= t->vel.vy / 16;
    t->vel.vz -= t->vel.vz / 16;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    if (++t->frame >= gaisei_spark_books[t->kind]->frames)
        t->state = -1;
}

/* The glow flying at the targets for 10 frames: two sparks and a splash a frame. */
void gaisei_glow_task(void)
{
    GaiseiTask *t = (GaiseiTask *)&D_80162978[D_8015169C];
    GaiseiTask *c;
    short a;

    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    c = (GaiseiTask *)&D_80162978[battle_task_start(gaisei_spark_task)];
    c->pos.vx = t->pos.vx;
    c->pos.vy = t->pos.vy;
    c->pos.vz = t->pos.vz;
    c->vel.vx = 0;
    c->vel.vy = 0;
    c->vel.vz = 0;
    c->kind = 0;
    c = (GaiseiTask *)&D_80162978[battle_task_start(gaisei_spark_task)];
    c->pos.vx = t->pos.vx;
    c->pos.vy = t->pos.vy;
    c->pos.vz = t->pos.vz;
    c->vel.vx = 0;
    c->vel.vy = -50;
    c->vel.vz = 0;
    c->kind = 1;
    c = (GaiseiTask *)&D_80162978[battle_task_start(gaisei_splash_task)];
    c->pos.vx = t->pos.vx;
    c->pos.vz = t->pos.vz;
    c->pos.vy = 0;
    a = rand() % 4096;
    c->vel.vx = (unsigned)(rcos(a) * 25) >> 10;
    c->vel.vz = (unsigned)(rsin(a) * 25) >> 10;
    c->vel.vy = -rand() % 200 - 100;
    c->kind = rand() % 3;
    if (++t->frame == 10)
        t->state = -1;
}

/* The first ring at the targets' middle: grows and fades for 15 frames. */
void gaisei_ring_task(void)
{
    GaiseiTask *t = (GaiseiTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    VECTOR scale;

    RotMatrix(&gaisei_ring_rot, &m);
    scale.vx = scale.vy = scale.vz = t->frame * 1000;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    gaisei_ring_draw.shade = t->frame * 256;
    gaisei_packet = battle_draw_part(&gaisei_ring_draw, D_801517C0->ot, 12, gaisei_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 15)
        t->state = -1;
}

/* The second ring: shrinks from 0x4000 and fades for 15 frames. */
void gaisei_ring2_task(void)
{
    GaiseiTask *t = (GaiseiTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    VECTOR scale;

    RotMatrix(&gaisei_ring2_rot, &m);
    scale.vx = scale.vy = scale.vz = 0x4000 - t->frame * 1000;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    gaisei_ring2_draw.shade = t->frame * 256;
    gaisei_packet = battle_draw_part(&gaisei_ring2_draw, D_801517C0->ot, 12, gaisei_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 15)
        t->state = -1;
}

/* An actor thrown up off the broken ground: falls back to its place, then (a target) is hit. */
void gaisei_thrown_task(void)
{
    GaiseiTask *t = (GaiseiTask *)&D_80162978[D_8015169C];

    if (D_80062D98)
        return;
    D_801518E4[t->actor].node.pos.vy += t->vel.vy;
    t->vel.vy += 10;
    if (gaisei_places[t->actor].vy > D_801518E4[t->actor].node.pos.vy)
        return;
    D_801518E4[t->actor].node.pos.vy = gaisei_places[t->actor].vy;
    if (gaisei_targets >> t->actor & 1) {
        battle_queue_target_hit(t->actor);
        battle_play_effect_at_actor(0x149, t->actor, 0x40);
    }
    t->state = -1;
}

/* Keeps each actor's place and finds the ground's vertex nearest it (in x and z, about the targets' middle). */
#ifdef NON_MATCHING
/* Loop invariants: the game hoists gaisei_places's and the actors' places' addresses into s0 and t9 (adding the index
 * to them, 0x168 in one offset); GCC here builds them in the loop. */
void gaisei_find_nearest(void)
{
    GaiseiMesh *mesh = &gaisei_ground_part;
    SVECTOR *verts = mesh->v;
    SVECTOR *k, *at;
    VECTOR p, d, sq;
    unsigned int best, dist;
    short i, j, n, nearest;

    n = mesh->size / 8;
    for (i = 0; i < 10; i++) {
        k = &gaisei_places[i];
        at = &D_801518E4[i].node.pos;
        k->vx = at->vx;
        k->vy = at->vy;
        k->vz = at->vz;
        p.vx = at->vx;
        p.vy = at->vy;
        p.vz = at->vz;
        best = -1;
        nearest = 0;
        p.vx -= gaisei_middle.vx;
        p.vy = 0;
        p.vz -= gaisei_middle.vz;
        for (j = 0; j < n; j++) {
            d.vx = verts[j].vx;
            d.vy = verts[j].vy;
            d.vz = verts[j].vz;
            d.vx -= p.vx;
            d.vz -= p.vz;
            sq.vx = d.vx * d.vx;
            sq.vz = d.vz * d.vz;
            dist = sq.vx + sq.vz;
            if (dist < best) {
                best = dist;
                nearest = j;
            }
        }
        gaisei_nearest[i] = nearest;
    }
}
#else
INCLUDE_ASM("asm/magic/gaisei/nonmatchings/gaisei", gaisei_find_nearest);
#endif

/* Starts the broken ground's pieces at the middle, each with a step up, tipped at random. */
void gaisei_pieces_start(void)
{
    short i;

    for (i = 0; i < 0x70; i++) {
        gaisei_pieces[i].vx = gaisei_pieces[i].vy = gaisei_pieces[i].vz = 0;
        gaisei_tipped_vector(-300, 100, &gaisei_piece_steps[i]);
    }
}

/* Moves the pieces a step, falling and bouncing off the ground. */
void gaisei_pieces_step(void)
{
    short i;

    for (i = 0; i < 0x70; i++) {
        gaisei_pieces[i].vx += gaisei_piece_steps[i].vx;
        gaisei_pieces[i].vy += gaisei_piece_steps[i].vy;
        gaisei_pieces[i].vz += gaisei_piece_steps[i].vz;
        gaisei_piece_steps[i].vy += 20;
        if (gaisei_pieces[i].vy > 0) {
            gaisei_pieces[i].vy = 0;
            gaisei_piece_steps[i].vy = -gaisei_piece_steps[i].vy;
        }
    }
}

/* The ground broken, flat and turned over at the middle, 30 frames: eight sparks a frame for 8, fading from 23. */
void gaisei_broken_task(void)
{
    GaiseiTask *t = (GaiseiTask *)&D_80162978[D_8015169C];
    GaiseiTask *c;
    MATRIX m, unused, w; /* the game's frame has a matrix it never uses */
    short i;

    RotMatrix(&gaisei_broken_rot, &m);
    ScaleMatrix(&m, &gaisei_broken_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    if (t->frame >= 23) {
        gaisei_broken_draw.shade = (30 - t->frame) * 12;
        gaisei_broken_draw.flags = 8;
    }
    gaisei_packet = battle_draw_part(&gaisei_broken_draw, D_801517C0->ot, 12, gaisei_packet);
    if (D_80062D98)
        return;
    if (t->frame < 8) {
        for (i = 0; i < 8; i++) {
            c = (GaiseiTask *)&D_80162978[battle_task_start(gaisei_spark_task)];
            gaisei_spark_step.vx = 0;
            gaisei_spark_step.vy = -1000;
            gaisei_spark_step.vz = 0;
            gaisei_spark_turn.vx = rand() % 1024;
            gaisei_spark_turn.vy = rand() % 4096;
            gaisei_spark_turn.vz = 0;
            RotMatrixYXZ(&gaisei_spark_turn, &m);
            ApplyMatrixSV(&m, &gaisei_spark_step, &gaisei_spark_step);
            c->pos.vx = t->pos.vx;
            c->pos.vy = t->pos.vy;
            c->pos.vz = t->pos.vz;
            c->pos.vx += gaisei_spark_step.vx;
            c->pos.vy += gaisei_spark_step.vy;
            c->pos.vz += gaisei_spark_step.vz;
            c->vel.vx = gaisei_spark_step.vx / 2;
            c->vel.vy = gaisei_spark_step.vy / 2;
            c->vel.vz = gaisei_spark_step.vz / 2;
            c->kind = 1;
        }
    }
    if (++t->frame == 30)
        t->state = -1;
}

/* The ground cut from the view above rising at the middle for 30 frames, carrying the actors on its nearest vertices
 * and throwing three sparks a frame; then it breaks up (its pieces turned and falling, fading over 20), throwing the
 * actors up and leaving the broken ground. */
void gaisei_ground_task(void)
{
    GaiseiTask *t = (GaiseiTask *)&D_80162978[D_8015169C];
    GaiseiTask *c;
    MATRIX m, r, w;
    short i, n;

    RotMatrix(&gaisei_ground_rot, &m);
    ScaleMatrix(&m, &gaisei_ground_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    if (t->frame < 30) {
        SetRotMatrix(&w);
        SetTransMatrix(&w);
        gaisei_packet = battle_draw_part(&gaisei_ground_draw, D_801517C0->ot, 12, gaisei_packet);
    } else {
        gaisei_ground_draw.flags = 0x28;
        gaisei_ground_draw.shade = (50 - t->frame) * 16;
        RotMatrixYXZ(&gaisei_ground_rot, &r);
        RotMatrixX((t->frame - 30) * 400, &r);
        RotMatrixZ((t->frame - 30) * 200, &r);
        gaisei_packet = gaisei_draw_pieces(&gaisei_ground_draw, D_801517C0->ot, 12, gaisei_packet, gaisei_pieces, &w, &r);
    }
#ifdef NATIVE
    if (D_80062D98)
        return;
#else
    {
        /* The game reads it as volatile here; a modern compiler won't take the redeclaration. */
        extern volatile unsigned char D_80062D98;

        if (D_80062D98)
            return;
    }
#endif
    if (t->frame < 30) {
        SVECTOR *from = gaisei_ground_from, *to = gaisei_ground_to, *verts = gaisei_ground_part.v;
        SVECTOR *a, *b, *v;

        n = gaisei_ground_part.size / 8;
        for (i = 0; i < n; i++) {
            a = &from[i];
            b = &to[i];
            v = &verts[i];
            v->vx = a->vx + (b->vx - a->vx) * t->frame / 30;
            v->vy = a->vy + (b->vy - a->vy) * t->frame / 30;
            v->vz = a->vz + (b->vz - a->vz) * t->frame / 30;
        }
        for (i = 0; i < 3; i++) {
            c = (GaiseiTask *)&D_80162978[battle_task_start(gaisei_spark_task)];
            v = &verts[rand() % n];
            c->pos.vx = v->vx + gaisei_middle.vx;
            c->pos.vy = v->vy + gaisei_middle.vy - 400;
            c->pos.vz = v->vz + gaisei_middle.vz;
            c->kind = 1;
            c->vel.vy = -200;
        }
        for (i = 0; i < 10; i++) {
            v = &verts[gaisei_nearest[i]];
            D_801518E4[i].node.pos.vy = v->vy;
        }
    } else
        gaisei_pieces_step();
    if (t->frame == 30) {
        for (i = 0; i < 10; i++) {
            c = (GaiseiTask *)&D_80162978[battle_task_start(gaisei_thrown_task)];
            c->actor = i;
            c->vel.vy = -40;
        }
        battle_play_effect_at_actor(0x152, -1, 0x40);
        c = (GaiseiTask *)&D_80162978[battle_task_start(gaisei_broken_task)];
        c->pos.vx = t->pos.vx;
        c->pos.vy = t->pos.vy;
        c->pos.vz = t->pos.vz;
    }
    if (++t->frame == 50)
        t->state = -1;
}

/* The screen's flash, dying away; the camera's target bouncing up and down; 40 frames. */
void gaisei_flash_task(void)
{
    GaiseiTask *t = (GaiseiTask *)&D_80162978[D_8015169C];

    if (gaisei_flash_level > 0)
        D_80163C74 = VIEW(battle_flash_view, void *(*)(int, int, int))(gaisei_flash_level, gaisei_flash_level, gaisei_flash_level);
    if (D_80062D98)
        return;
    if (gaisei_flash_level > 0)
        gaisei_flash_level -= 0x40;
    D_801031E8.y += 0x20 - t->frame % 2 * 64;
    if (++t->frame == 40)
        t->state = -1;
}

/* Shakes the camera's target, dying away over 6 frames. */
void gaisei_shake_task(void)
{
    GaiseiTask *t = (GaiseiTask *)&D_80162978[D_8015169C];
    int left, step;

    if (D_80062D98)
        return;
    left = 6 - t->frame;
    step = (1 - t->frame % 2 * 2) * 10;
    D_801031E8.y += left * step;
    if (++t->frame == 6)
        t->state = -1;
}

/* The attacker's: the glow at 32, the rings and the flash at 42, the view from above at 56, the ground at 57. */
void gaisei_attacker_task(void)
{
    GaiseiTask *t = (GaiseiTask *)&D_80162978[D_8015169C];
    GaiseiTask *c;
    MATRIX unused; /* the game's frame has 32 bytes it never uses */

    if (D_80062D98)
        return;
    if (t->frame == 32) {
        c = (GaiseiTask *)&D_80162978[battle_task_start(gaisei_glow_task)];
        c->pos.vx = t->pos.vx;
        c->pos.vy = t->pos.vy;
        c->pos.vz = t->pos.vz;
        c->vel.vx = (gaisei_middle.vx - t->pos.vx) / 10;
        c->vel.vy = (gaisei_middle.vy - t->pos.vy) / 10;
        c->vel.vz = (gaisei_middle.vz - t->pos.vz) / 10;
        battle_play_effect_at_actor(0x175, t->attacker, 0x40);
        battle_task_start(gaisei_shake_task);
    }
    if (t->frame == 42) {
        c = (GaiseiTask *)&D_80162978[battle_task_start(gaisei_ring_task)];
        c->pos.vx = gaisei_middle.vx;
        c->pos.vy = gaisei_middle.vy;
        c->pos.vz = gaisei_middle.vz;
        c = (GaiseiTask *)&D_80162978[battle_task_start(gaisei_ring2_task)];
        c->pos.vx = gaisei_middle.vx;
        c->pos.vy = gaisei_middle.vy;
        c->pos.vz = gaisei_middle.vz;
        battle_task_start(gaisei_flash_task);
        battle_play_effect_at_actor(0xFA, -1, 0x40);
    }
    if (t->frame == 56)
        gaisei_draw_view(&gaisei_view_height, &gaisei_view_rect);
    if (t->frame == 57) {
        c = (GaiseiTask *)&D_80162978[battle_task_start(gaisei_ground_task)];
        c->pos.vx = gaisei_middle.vx;
        c->pos.vy = gaisei_middle.vy;
        c->pos.vz = gaisei_middle.vz;
        battle_play_effect_at_actor(0x1AC, -1, 0x40);
    }
    if (++t->frame == 112)
        t->state = -1;
}

void gaisei_begin(int targets, int attacker)
{
    GaiseiTask *t;

    battle_task_start(gaisei_flip_task);
    gaisei_targets = targets;
    battle_queue_tim(gaisei_tim, 0, 0, 0);
    battle_queue_load_image(&gaisei_pixels_rect, gaisei_pixels);
    t = (GaiseiTask *)&D_80162978[battle_task_start(gaisei_attacker_task)];
    t->attacker = attacker;
    battle_bone_position(attacker, D_801518E4[attacker].bone[0], &t->pos);
    battle_targets_middle(targets, &gaisei_middle);
    gaisei_middle.vx = 0;
    gaisei_view_place.vx = 0;
    gaisei_view_place.vy = gaisei_middle.vy;
    gaisei_view_place.vz = gaisei_middle.vz;
    gaisei_find_nearest();
    gaisei_pieces_start();
}
