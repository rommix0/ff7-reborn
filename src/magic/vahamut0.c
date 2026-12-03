/* MAGIC/VAHAMUT0.BIN, Bahamut: read-only data (switch tables) to 0x801B0060, the code to 0x801B7A3C, then its data
 * (the summon's model file at 0x801D823C, textures, flipbooks), then bss. GCC 2.6.3, ASPSX 2.21 with --expand-div
 * (the camera script's divides carry break checks), -G0. */

#include "magic.h"

typedef struct {
    int count;
    int offsets[0];
} BattleSections;

/* A record of the file's own pool (32 bytes, 500 of them through vahamut0_pool; vahamut0_pool_add hands out the next, its
 * function called with it each frame). */
typedef struct {
    short state, frame;
    short pad4[14];
} VahaBit;

typedef struct {
    short state, frame;
} VahaTask;

/* The camera script's task: its words at pc. */
typedef struct {
    short state, frame;
    short pad4[4];
    short *pc;
    MATRIX *space;
    short actor;
} VahaCamera;

/* The eye or the point it looks at (vahamut0_eye, vahamut0_look), as the camera script drives it. */
typedef struct {
    short op; /* the word running; 9 not driven */
    short frames; /* left of it */
    int dist, step; /* word 3: from the other point; word 5: the ease, 0-0x1000 */
    short actor, bone; /* hung on, -1 none */
    SVECTOR pos;
    SVECTOR base; /* word 4: the acceleration */
    SVECTOR vel;
    short curve; /* word 5: vahamut0_ease's */
    short pad2A;
} VahaCamPoint;

/* A screen sprite as vahamut0_add_sprite packs it. */
typedef struct {
    short x, y;
    short u, v;
    short w, h;
    unsigned char r, g, b, code;
    unsigned short tpage, clut;
} VahaSprite;

/* libgpu's SPRT, its words as the code writes them, and the mode before it. */
typedef struct {
    unsigned int tag;
    unsigned int rgbc;
    unsigned int xy;
    unsigned char u, v;
    unsigned short clut;
    unsigned int wh;
    DR_MODE mode;
} VahaSprt;

/* A flipbook as battle_draw_sprite_set draws it (BATTLE.X's). */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned int rgbc;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

/* A cell of a flipbook's frame: where it sits and what of the texture it shows; w and h's low bytes its size on
 * screen, their high bytes in the texture. */
typedef struct {
    short pad0[2];
    short x, y;
    unsigned char u, pad9;
    unsigned char v, padB;
    unsigned short tpage, clut;
    unsigned short w, h;
} VahaCell;

/* A frame of a flipbook: its cells. */
typedef struct {
    short pad0;
    short count;
    VahaCell cells[0];
} VahaFrame;

/* The scratchpad vahamut0_draw_book_3d lays a cell's corners in. */
typedef struct {
    SVECTOR v[4];
    long p, flag;
} VahaCorners;

/* libgte's colour vector. */
typedef struct {
    unsigned char r, g, b, cd;
} CVECTOR;

/* A scratchpad matrix and the scale it is built with (some leave the scale unused). */
typedef struct {
    VECTOR scale;
    MATRIX m;
} VahaScaled;

/* The scratchpad the backdrop's matrix is built in. */
typedef struct {
    int pad0[2];
    VECTOR v;
    MATRIX m;
} VahaSky;

/* A flipbook's frame and its distance along a line. */
typedef struct {
    short frame, dist;
} VahaGlow;

/* The glows' colour and frames. */
typedef struct {
    CVECTOR rgb;
    unsigned char *frames[4];
} VahaGlowBook;

/* A piece thrown out: from pos along d (eased), turned by rot. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR d;
    SVECTOR rot;
} VahaPiece;

/* The two rings: their turns. */
typedef struct {
    short state, frame;
    SVECTOR rot0, rot1;
} VahaRings;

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
/* The moves clobber memory: a renderer reloads its packet pointer for each. */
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

/* A model part's polygons, after its vertices: textured triangles and quads, gouraud triangles and quads. Vertices
 * are byte offsets into the part's vertices. */
typedef struct {
    short v[3];
    unsigned char grey, pad7;
    unsigned int uv0; /* and the CLUT */
    unsigned short uv1, uv2;
} VahaFT3;

typedef struct {
    short v[4];
    unsigned int uv0;
    unsigned short uv1, uv2, uv3;
    unsigned char grey, pad13;
} VahaFT4;

typedef struct {
    short v[3], pad6;
    unsigned int rgb[3];
} VahaG3;

typedef struct {
    short v[4];
    unsigned int rgb[4];
} VahaG4;

int rsin(int a);
int rcos(int a);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
int VectorNormal(VECTOR *v0, VECTOR *v1);
MATRIX *TransposeMatrix(MATRIX *m0, MATRIX *m1);
int VectorNormalS(VECTOR *v0, SVECTOR *v1);
VECTOR *ApplyRotMatrix(SVECTOR *v0, VECTOR *v1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
MATRIX *ScaleMatrixL(MATRIX *m, VECTOR *v);
MATRIX *MulMatrix2(MATRIX *m0, MATRIX *m1);
int ratan2(int y, int x);
int SquareRoot0(int a);
void DpqColor(CVECTOR *v0, long p, CVECTOR *v1);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void AddPrim(void *ot, void *p);
long RotAverage4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                 long *p, long *flag);
void func_80044A68(void *p, int dfe, int dtd, int tpage, RECT *tw); /* SetDrawMode */

extern void *D_80163C74; /* BATTLE.X's packet pointer */
extern short D_80162084;  /* the projection's distance */
extern BattleVec D_80158D00, D_801031E8; /* the camera's eye and the point it looks at */

extern BattleSections vahamut0_model; /* the summon's model */
extern SVECTOR *vahamut0_morph_verts;      /* the scratchpad the morphed vertices are put in */
extern MATRIX vahamut0_scaled;         /* vahamut0_place_scaled's: a place, scaled */
extern MATRIX vahamut0_frame_view;         /* the effect's frame of view */
extern short vahamut0_script_vars[];        /* the camera script's variables, from 1 */
extern VahaCamPoint vahamut0_eye, vahamut0_look;  /* the eye, the point it looks at */
extern VahaCamPoint *vahamut0_cam_point, *vahamut0_cam_other; /* the one a word drives, the other */
extern VahaBit *vahamut0_pool;
extern void (*vahamut0_pool_fns[500])(VahaBit *b);
extern VahaCorners *vahamut0_corners;
extern BattleDraw vahamut0_ring0_draw, vahamut0_ring1_draw; /* the two rings */
extern VECTOR vahamut0_ring0_scale, vahamut0_ring1_scale;     /* their scales */
extern VahaScaled *vahamut0_ring_scratch;
extern VahaSprite vahamut0_sky_tile;    /* the backdrop's tile */
extern VahaSprite vahamut0_sky_glows[3]; /* three glows over it */
extern struct {
    short x, y;
} vahamut0_sky_glow_places[3];                 /* where they sit in the sky */
extern VahaSky *vahamut0_sky_scratch;
extern int vahamut0_sky_norm;
extern BattleDraw vahamut0_piece0_draw, vahamut0_piece1_draw;
extern SVECTOR vahamut0_piece0_place, vahamut0_piece1_place;
extern VahaGlow vahamut0_glow_line[5];
extern BattleSpriteSet vahamut0_glow_set;
extern VahaGlowBook vahamut0_glow_book;
extern SVECTOR vahamut0_glow_place;
extern MATRIX *vahamut0_glow_matrix;
extern int vahamut0_burst_count;
extern BattleDraw vahamut0_shard_draw;
extern VahaScaled *vahamut0_shard_scratch;
extern BattleDraw vahamut0_swell_draw;
extern SVECTOR vahamut0_swell_place;
extern BattleDraw vahamut0_wave_draw;
extern MATRIX vahamut0_wave_scale;
extern MATRIX *vahamut0_wave_scratch;
extern int vahamut0_wave_rate;
extern MATRIX D_80153E64;
extern BattleDraw vahamut0_big_draw;
extern MATRIX vahamut0_big_matrix;
extern VECTOR vahamut0_big_scale;
extern MATRIX *vahamut0_big_scratch;

void vahamut0_begin(int targets, int attacker);
void vahamut0_camera_task(void);
void vahamut0_point_under(int actor, int bone, MATRIX *m, SVECTOR *out);
void vahamut0_piece0_task(void);
void vahamut0_piece1_task(void);
void vahamut0_glow_line_task(void);
void vahamut0_shard_task(void);
void vahamut0_wave_task(void);
int vahamut0_ease(int x, int k);

/* A screen-space flash's work (D_801FCE0C points at it): its scale, its matrix onto the screen, and where its
 * centre projects. */
typedef struct {
    VECTOR scale;
    MATRIX m;
    long sxy, otz, p, flag;
    long ofx, ofy;
} VahaFlashWork;

/* A flash task: where it is, its turn (vz spun by spin each frame), and its size. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR rot;
    short pad14[4];
    short size, spin;
} VahaFlash;

long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
long RotTransPers3(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, long *sxy0, long *sxy1, long *sxy2, long *p, long *flag);
void ReadGeomOffset(long *x, long *y);
long ReadGeomScreen(void);
int rand(void);

extern BattleDraw D_801FCDBC;
extern MATRIX D_801FCDCC;
extern SVECTOR D_801FCDEC;
extern SVECTOR D_801FCDF4[3];
extern VahaFlashWork *D_801FCE0C;
extern int vahamut0_flash_spin;

/* A beam's work (D_801FCE70 points at it, in the scratchpad). */
typedef struct {
    SVECTOR rot;
    VECTOR scale;
    MATRIX m;
    MATRIX world;
    long flag;
} VahaBeamWork;

extern BattleDraw D_801FCE10, D_801FCE20, D_801FCE30;
extern MATRIX D_801FCE40;
extern SVECTOR D_801FCE60, D_801FCE68;
extern VahaBeamWork *D_801FCE70;

unsigned int *vahamut0_draw_morph(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p, unsigned char *delta, int t);

extern BattleSections D_801C167C; /* the summon's model */
extern BattleDraw D_801FCE74, D_801FCE90, D_801FCED0, D_801FCEE0, D_801FCF44, D_801FCF58;
extern SVECTOR D_801FCE84, D_801FCEA0;
extern VahaFlashWork *D_801FCE8C, *D_801FCEA8;
extern TILE vahamut0_blackout[2];
extern int vahamut0_blackout_buffer;
extern SVECTOR D_801FCEF0, D_801FCEF8;
extern MATRIX D_801FCF00, D_801FCF20;
extern VECTOR *D_801FCF40;
extern VahaBeamWork *D_801FCF54;
extern MATRIX D_801FCF68;
extern void *vahamut0_morph_a, *vahamut0_morph_b;

/* A quad of the water: its four corners and its packets for the two frames. */
typedef struct {
    SVECTOR *p[4];
    POLY_GT4 g[2];
} VahaWaterCell;

/* The water (vahamut0_water, past the pool): a disc of 33 rings of 16 points, its quads, and each ring's height, speed
 * and depth-cued colour. */
typedef struct {
    SVECTOR v[33][16];
    VahaWaterCell cell[32][16];
    int height[33];
    int speed[33];
    CVECTOR color[33];
} VahaWater;

extern VahaWater *vahamut0_water;
extern CVECTOR vahamut0_water_color;

/* The water's work (D_801FCF98 points at it, in the scratchpad). */
typedef struct {
    MATRIX m;
    VECTOR scale;
    long otz, p, flag;
} VahaWaterWork;

/* A rising streak of the pool (vahamut0_streak's record). */
typedef struct {
    short state, frame;
    short speed, pad6;
    short y, padA;
    SVECTOR rot;
} VahaRise;

POLY_FT4 *vahamut0_draw_book_3d(BattleSpriteSet *set, int unused, int depth, POLY_FT4 *p);
void vahamut0_water_build(void);
void vahamut0_water_move(void);
void vahamut0_water_push(int amp);
void vahamut0_column_ring_task(void);
void vahamut0_streak(VahaRise *b);

extern BattleSections vahamut0_models; /* the effect's own models */
extern VahaWaterWork *D_801FCF98;
extern int D_801FCF90; /* which of the quads' two packets */
extern BattleDraw D_801FCF9C, D_801FCFB4, D_801FCFC8, D_801FCFDC;
extern SVECTOR D_801FCFAC;
extern VahaFlashWork *D_801FCFC4, *D_801FCFD8;
extern MATRIX D_801FCFEC;
extern MATRIX *D_801FD00C;
extern BattleSpriteSet D_801FD010;

/* The camera sweep's work (D_801FD080 points at it, in the scratchpad). */
typedef struct {
    SVECTOR rot;
    MATRIX m;
} VahaTurn;

void vahamut0_glow(VahaFlash *b);

extern BattleDraw D_801FD01C, D_801FD02C;
extern MATRIX D_801FD03C, D_801FD05C;
extern long *D_801FD07C; /* in the scratchpad: [10] RotTrans's flag */
extern VahaTurn *D_801FD080;

void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
void vahamut0_script_task(void);
void vahamut0_flight_task(void);
BattleHitRequest *battle_new_hit_request(int kind);
void battle_wait_flag(void);
void battle_queue_load_image(RECT *rect, void *p);
void battle_fade_in(int n);
void battle_fade_out(int n);
void battle_ease_start(int to, int n);
void battle_add_draw_mode(void *ot, unsigned short tpage);
void vahamut0_shards_task(void);
void vahamut0_morph_task(void);
void vahamut0_glare_task(void);
void vahamut0_column_task(void);

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the far colour */
extern short D_800F5B74;
extern unsigned char vahamut0_saved_flags[10]; /* the actors' flags25 as they were */

/* The summon's flight's work (D_801FD090 points at it, in the scratchpad). */
typedef struct {
    SVECTOR v;
    MATRIX m;
} VahaFlight;

extern SVECTOR vahamut0_flight_place;    /* the summon's place in the effect's frame */
extern VahaFlight *D_801FD090;

extern unsigned char D_800F8380; /* 8: the stage isn't drawn */
extern SVECTOR vahamut0_frame_turn;       /* the effect frame's turn */
extern MATRIX vahamut0_frame;        /* and the frame */
extern short vahamut0_camera_script[];       /* the camera script */
extern int vahamut0_targets;           /* the targets */
extern unsigned char D_801F064C[]; /* the glow flipbook: [4] its frame count */

BattleSections *vahamut0_start(int targets, int attacker)
{
    vahamut0_begin(targets, attacker);
    return &vahamut0_model;
}

/* battle_place_scaled in the effect's frame. */
MATRIX *vahamut0_place_scaled(SVECTOR *pos, short scale, int dist)
{
    VECTOR n;
    long flag;

    vahamut0_scaled.m[0][0] = vahamut0_scaled.m[1][1] = vahamut0_scaled.m[2][2] = scale;
    SetRotMatrix(&vahamut0_frame_view);
    SetTransMatrix(&vahamut0_frame_view);
    RotTrans(pos, (VECTOR *)vahamut0_scaled.t, &flag);
    if (dist) {
        VectorNormal((VECTOR *)vahamut0_scaled.t, &n);
        vahamut0_scaled.t[0] += dist * n.vx >> 12;
        vahamut0_scaled.t[1] += dist * n.vy >> 12;
        vahamut0_scaled.t[2] += dist * n.vz >> 12;
    }
    SetRotMatrix(&vahamut0_scaled);
    SetTransMatrix(&vahamut0_scaled);
    return &vahamut0_scaled;
}

/* The camera script's next value: negative, one of its variables. */
int vahamut0_script_value(short **pc)
{
    int v = *(*pc)++;

    if (v < 0)
        v = vahamut0_script_vars[-v];
    return v;
}

#ifdef NON_MATCHING
/* Two registers: the game keeps the running x in a0 where the folds start from the other end, this C its copy. */
/* Eases x (0-0x1000) by k: its high byte folds of a quarter sine (from the far end if k is negative), its low byte
 * how much of the last fold to mix in. */
int vahamut0_ease(int x, int k)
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
INCLUDE_ASM("asm/magic/vahamut0/nonmatchings/vahamut0", vahamut0_ease);
#endif

/* Where an actor's bone (-1: the actor) is under m. */
void vahamut0_point_under(int actor, int bone, MATRIX *m, SVECTOR *out)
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

/* Runs the summon's camera script: the eye and the point it looks at each follow their own words (bit 0x40 picks the
 * eye), each word lasting its frames; with a frame of reference both are placed under it, else taken as they are.
 * Words: 0/9 wait (9: the point is not driven), 1 place, 2 glide, 3 swing about the other point, 4 accelerate, 5 ease
 * (vahamut0_ease's curve), 6 hang on an actor's bone (the point kept where it is, as an offset from the bone in
 * the frame), 7 let go, 8 set the projection's distance. */
void vahamut0_camera_task(void)
{
    VahaCamera *t = (VahaCamera *)&D_80162978[D_8015169C];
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
        vahamut0_look.actor = vahamut0_eye.actor = -1;
        vahamut0_eye.frames = 0;
        vahamut0_look.frames = 0;
        t->frame = 1;
    }
    while (!vahamut0_eye.frames || !vahamut0_look.frames) {
        op = *t->pc++;
        if (op & 0x40) {
            vahamut0_cam_point = &vahamut0_eye;
            vahamut0_cam_other = &vahamut0_look;
        } else {
            vahamut0_cam_point = &vahamut0_look;
            vahamut0_cam_other = &vahamut0_eye;
        }
        vahamut0_cam_point->op = op & 0xFF3F;
        switch ((short)(op & 0xFF3F)) {
        case 1:
            vahamut0_cam_point->pos.vx = *t->pc++;
            vahamut0_cam_point->pos.vy = *t->pc++;
            vahamut0_cam_point->pos.vz = *t->pc++;
            break;
        case 2:
            vahamut0_cam_point->frames = vahamut0_script_value(&t->pc);
            vahamut0_cam_point->vel.vx = (*t->pc++ - vahamut0_cam_point->pos.vx) / vahamut0_cam_point->frames;
            vahamut0_cam_point->vel.vy = (*t->pc++ - vahamut0_cam_point->pos.vy) / vahamut0_cam_point->frames;
            vahamut0_cam_point->vel.vz = (*t->pc++ - vahamut0_cam_point->pos.vz) / vahamut0_cam_point->frames;
            break;
        case 3:
            d->vx = vahamut0_cam_other->pos.vx - vahamut0_cam_point->pos.vx;
            d->vy = vahamut0_cam_other->pos.vy - vahamut0_cam_point->pos.vy;
            d->vz = vahamut0_cam_other->pos.vz - vahamut0_cam_point->pos.vz;
            vahamut0_cam_point->dist = SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz);
            vahamut0_cam_point->base = vahamut0_cam_point->pos;
            vahamut0_cam_point->frames = vahamut0_script_value(&t->pc);
            d->vx = *t->pc++;
            d->vy = *t->pc++;
            d->vz = *t->pc++;
            vahamut0_cam_point->vel.vx = (d->vx - vahamut0_cam_point->pos.vx) / vahamut0_cam_point->frames;
            vahamut0_cam_point->vel.vy = (d->vy - vahamut0_cam_point->pos.vy) / vahamut0_cam_point->frames;
            vahamut0_cam_point->vel.vz = (d->vz - vahamut0_cam_point->pos.vz) / vahamut0_cam_point->frames;
            if (vahamut0_cam_other->op == 2) {
                p->vx = vahamut0_cam_other->pos.vx + vahamut0_cam_other->vel.vx * vahamut0_cam_point->frames;
                p->vy = vahamut0_cam_other->pos.vy + vahamut0_cam_other->vel.vy * vahamut0_cam_point->frames;
                p->vz = vahamut0_cam_other->pos.vz + vahamut0_cam_other->vel.vz * vahamut0_cam_point->frames;
            } else {
                p->vx = vahamut0_cam_other->pos.vx;
                p->vy = vahamut0_cam_other->pos.vy;
                p->vz = vahamut0_cam_other->pos.vz;
            }
            d->vx -= p->vx;
            d->vy -= p->vy;
            d->vz -= p->vz;
            vahamut0_cam_point->step = (SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz) - vahamut0_cam_point->dist) /
                               vahamut0_cam_point->frames;
            break;
        case 4:
            vahamut0_cam_point->frames = vahamut0_script_value(&t->pc);
            d->vx = *t->pc++ - vahamut0_cam_point->pos.vx;
            d->vy = *t->pc++ - vahamut0_cam_point->pos.vy;
            d->vz = *t->pc++ - vahamut0_cam_point->pos.vz;
            vahamut0_cam_point->base.vx = (d->vx - vahamut0_cam_point->vel.vx * vahamut0_cam_point->frames) * 2 /
                                  (vahamut0_cam_point->frames * vahamut0_cam_point->frames);
            vahamut0_cam_point->base.vy = (d->vy - vahamut0_cam_point->vel.vy * vahamut0_cam_point->frames) * 2 /
                                  (vahamut0_cam_point->frames * vahamut0_cam_point->frames);
            vahamut0_cam_point->base.vz = (d->vz - vahamut0_cam_point->vel.vz * vahamut0_cam_point->frames) * 2 /
                                  (vahamut0_cam_point->frames * vahamut0_cam_point->frames);
            break;
        case 5:
            vahamut0_cam_point->frames = vahamut0_script_value(&t->pc);
            vahamut0_cam_point->curve = *t->pc++;
            vahamut0_cam_point->dist = 0;
            vahamut0_cam_point->base.vx = vahamut0_cam_point->pos.vx;
            vahamut0_cam_point->base.vy = vahamut0_cam_point->pos.vy;
            vahamut0_cam_point->base.vz = vahamut0_cam_point->pos.vz;
            vahamut0_cam_point->step = 0x1000 / vahamut0_cam_point->frames;
            vahamut0_cam_point->vel.vx = *t->pc++ - vahamut0_cam_point->pos.vx;
            vahamut0_cam_point->vel.vy = *t->pc++ - vahamut0_cam_point->pos.vy;
            vahamut0_cam_point->vel.vz = *t->pc++ - vahamut0_cam_point->pos.vz;
            break;
        case 6:
            if (!(vahamut0_cam_point->actor = *t->pc++))
                vahamut0_cam_point->actor = t->actor;
            vahamut0_cam_point->bone = *t->pc++;
            vahamut0_point_under(vahamut0_cam_point->actor, vahamut0_cam_point->bone, t->space, d);
            vahamut0_cam_point->pos.vx -= d->vx;
            vahamut0_cam_point->pos.vy -= d->vy;
            vahamut0_cam_point->pos.vz -= d->vz;
            break;
        case 7:
            vahamut0_cam_point->actor = -1;
            break;
        case 0:
        case 9:
            vahamut0_cam_point->frames = vahamut0_script_value(&t->pc);
            break;
        case 8:
            D_80162084 = *t->pc++;
            break;
        default:
            t->state = -1;
            return;
        }
    }
    vahamut0_cam_point = &vahamut0_eye;
    vahamut0_cam_other = &vahamut0_look;
    for (i = 0; i < 2; i++) {
        switch (vahamut0_cam_point->op) {
        case 4:
            vahamut0_cam_point->vel.vx += vahamut0_cam_point->base.vx;
            vahamut0_cam_point->vel.vy += vahamut0_cam_point->base.vy;
            vahamut0_cam_point->vel.vz += vahamut0_cam_point->base.vz;
        case 2:
            vahamut0_cam_point->pos.vx += vahamut0_cam_point->vel.vx;
            vahamut0_cam_point->pos.vy += vahamut0_cam_point->vel.vy;
            vahamut0_cam_point->pos.vz += vahamut0_cam_point->vel.vz;
            break;
        case 3:
            vahamut0_cam_point->base.vx += vahamut0_cam_point->vel.vx;
            vahamut0_cam_point->base.vy += vahamut0_cam_point->vel.vy;
            vahamut0_cam_point->base.vz += vahamut0_cam_point->vel.vz;
            vahamut0_cam_point->dist += vahamut0_cam_point->step;
            v->vx = vahamut0_cam_other->pos.vx - vahamut0_cam_point->base.vx;
            v->vy = vahamut0_cam_other->pos.vy - vahamut0_cam_point->base.vy;
            v->vz = vahamut0_cam_other->pos.vz - vahamut0_cam_point->base.vz;
            VectorNormalS(v, d);
            vahamut0_cam_point->pos.vx = vahamut0_cam_other->pos.vx - (d->vx * vahamut0_cam_point->dist >> 12);
            vahamut0_cam_point->pos.vy = vahamut0_cam_other->pos.vy - (d->vy * vahamut0_cam_point->dist >> 12);
            vahamut0_cam_point->pos.vz = vahamut0_cam_other->pos.vz - (d->vz * vahamut0_cam_point->dist >> 12);
            break;
        case 5:
            s = vahamut0_cam_point->dist += vahamut0_cam_point->step;
            s = vahamut0_ease(s, vahamut0_cam_point->curve);
            vahamut0_cam_point->pos.vx = vahamut0_cam_point->base.vx + (vahamut0_cam_point->vel.vx * s >> 12);
            vahamut0_cam_point->pos.vy = vahamut0_cam_point->base.vy + (vahamut0_cam_point->vel.vy * s >> 12);
            vahamut0_cam_point->pos.vz = vahamut0_cam_point->base.vz + (vahamut0_cam_point->vel.vz * s >> 12);
            break;
        case 0:
        case 1:
            break;
        }
        vahamut0_cam_point->frames--;
        vahamut0_cam_point = &vahamut0_look;
        vahamut0_cam_other = &vahamut0_eye;
    }
place:
    if (t->space) {
        if (vahamut0_eye.op != 9) {
            SetRotMatrix(t->space);
            SetTransMatrix(t->space);
            if (vahamut0_eye.actor == -1) {
                RotTrans(&vahamut0_eye.pos, v, &flag);
                D_80158D00.x = v->vx;
                D_80158D00.y = v->vy;
                D_80158D00.z = v->vz;
            } else {
                ApplyRotMatrix(&vahamut0_eye.pos, v);
                if (vahamut0_eye.bone != -1) {
                    battle_bone_position(vahamut0_eye.actor, vahamut0_eye.bone, d);
                } else {
                    d->vx = D_801518E4[vahamut0_eye.actor].node.pos.vx;
                    d->vy = D_801518E4[vahamut0_eye.actor].node.pos.vy;
                    d->vz = D_801518E4[vahamut0_eye.actor].node.pos.vz;
                }
                D_80158D00.x = v->vx + d->vx;
                D_80158D00.y = v->vy + d->vy;
                D_80158D00.z = v->vz + d->vz;
                SetRotMatrix(t->space);
                SetTransMatrix(t->space);
            }
        }
        if (vahamut0_look.op == 9)
            return;
        if (vahamut0_look.actor == -1)
            RotTrans(&vahamut0_look.pos, v, &flag);
        else {
            vahamut0_point_under(vahamut0_look.actor, vahamut0_look.bone, t->space, d);
            d->vx += vahamut0_look.pos.vx;
            d->vy += vahamut0_look.pos.vy;
            d->vz += vahamut0_look.pos.vz;
            SetRotMatrix(t->space);
            SetTransMatrix(t->space);
            RotTrans(d, v, &flag);
        }
        D_801031E8.x = v->vx;
        D_801031E8.y = v->vy;
        D_801031E8.z = v->vz;
    } else {
        if (vahamut0_eye.op != 9)
            *(SVECTOR *)&D_80158D00 = vahamut0_eye.pos;
        if (vahamut0_look.op != 9)
            *(SVECTOR *)&D_801031E8 = vahamut0_look.pos;
    }
}

void vahamut0_camera_start(short *pc, MATRIX *space, int actor)
{
    VahaCamera *t = (VahaCamera *)&D_80162978[battle_task_start(vahamut0_camera_task)];

    t->pc = pc;
    t->space = space;
    t->actor = actor;
}

/* A vertex of the morph: its rest place plus its delta scaled by t (of 0x1000), into the scratchpad. */
#define VAHA_MORPH(out, rest, delta, t)                                                                                \
    ((out)->vx = (rest)->vx + ((delta)->vx * (t) >> 12), (out)->vy = (rest)->vy + ((delta)->vy * (t) >> 12),          \
     (out)->vz = (rest)->vz + ((delta)->vz * (t) >> 12))

#ifdef NON_MATCHING
/* Compiled C with libgte's inline macros (splat calls it hand-written for its cfc2), 1062 instructions: this C does
 * the same work (alex.c's part renderer with each vertex morphed) and was not tried against the macros' moves. */
/* Draws a model part (BattleDraw) morphed: each vertex its rest place plus delta (the part's vertex layout, same byte
 * offsets) times t / 0x1000; textured triangles and quads, then gouraud triangles and quads (always one-faced), each
 * polygon into ot at its average depth >> (14 - depth). */
unsigned int *vahamut0_draw_morph(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p, unsigned char *delta, int t)
{
    long flag, opz, otz;
    unsigned int c;
    unsigned char *verts;
    union {
        short *s;
        VahaFT3 *ft3;
        VahaFT4 *ft4;
        VahaG3 *g3;
        VahaG4 *g4;
    } at;
    SVECTOR *m = vahamut0_morph_verts;
    unsigned short tpage;
    int i, n;

    verts = (unsigned char *)d->model + 4;
    at.s = (short *)(verts + *(int *)d->model);
    n = *at.s++;
    tpage = d->tpage | (*at.s++ & 0x19F);
    for (i = 0; i < n; i++, at.ft3++) {
        VAHA_MORPH(&m[0], (SVECTOR *)(verts + at.ft3->v[0]), (SVECTOR *)(delta + at.ft3->v[0]), t);
        VAHA_MORPH(&m[1], (SVECTOR *)(verts + at.ft3->v[1]), (SVECTOR *)(delta + at.ft3->v[1]), t);
        VAHA_MORPH(&m[2], (SVECTOR *)(verts + at.ft3->v[2]), (SVECTOR *)(delta + at.ft3->v[2]), t);
        gte_ldv3(&m[0], &m[1], &m[2]);
        gte_rtpt();
        gte_stflg(&flag);
        if (flag & 0x60000)
            continue;
        if (d->flags & 0x20)
            opz = 1;
        else {
            gte_nclip();
            gte_stopz(&opz);
        }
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
            c = c << 16 | c << 8 | 0x24000000 | c;
            if (d->shade) {
                gte_ldrgb(&c);
                gte_lddp(d->shade);
                gte_dpcs();
                gte_strgb(&((POLY_FT3 *)p)->r0);
                ((POLY_FT3 *)p)->code = 0x24;
            } else {
                *(unsigned int *)&((POLY_FT3 *)p)->r0 = c;
            }
        } else {
            /* the game takes the grey from whatever c last held here (the quads below take the shade) */
            *(unsigned int *)&((POLY_FT3 *)p)->r0 = c << 16 | c << 8 | 0x24000000 | c;
        }
        if (d->flags & 8)
            ((POLY_FT3 *)p)->code |= 2;
        p = (unsigned int *)((POLY_FT3 *)p + 1);
    }

    n = *at.s;
    at.s += 2;
    for (i = 0; i < n; i++, at.ft4++) {
        VAHA_MORPH(&m[0], (SVECTOR *)(verts + at.ft4->v[0]), (SVECTOR *)(delta + at.ft4->v[0]), t);
        VAHA_MORPH(&m[1], (SVECTOR *)(verts + at.ft4->v[1]), (SVECTOR *)(delta + at.ft4->v[1]), t);
        VAHA_MORPH(&m[2], (SVECTOR *)(verts + at.ft4->v[2]), (SVECTOR *)(delta + at.ft4->v[2]), t);
        gte_ldv3(&m[0], &m[1], &m[2]);
        gte_rtpt();
        gte_stflg(&flag);
        if (flag & 0x60000)
            continue;
        if (d->flags & 0x20)
            opz = 1;
        else {
            gte_nclip();
            gte_stopz(&opz);
        }
        if (opz < 0)
            continue;
        gte_stsxy3(&((POLY_FT4 *)p)->x0, &((POLY_FT4 *)p)->x1, &((POLY_FT4 *)p)->x2);
        VAHA_MORPH(&m[3], (SVECTOR *)(verts + at.ft4->v[3]), (SVECTOR *)(delta + at.ft4->v[3]), t);
        gte_ldv0(&m[3]);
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
            c = c << 16 | c << 8 | 0x2C000000 | c;
            if (d->shade) {
                gte_ldrgb(&c);
                gte_lddp(d->shade);
                gte_dpcs();
                gte_strgb(&((POLY_FT4 *)p)->r0);
                ((POLY_FT4 *)p)->code = 0x2C;
            } else {
                *(unsigned int *)&((POLY_FT4 *)p)->r0 = c;
            }
        } else {
            c = (unsigned char)d->shade;
            *(unsigned int *)&((POLY_FT4 *)p)->r0 = c << 16 | c << 8 | 0x2C000000 | c;
        }
        if (d->flags & 8)
            ((POLY_FT4 *)p)->code |= 2;
        p = (unsigned int *)((POLY_FT4 *)p + 1);
    }

    n = *at.s;
    at.s += 2;
    for (i = 0; i < n; i++, at.g3++) {
        VAHA_MORPH(&m[0], (SVECTOR *)(verts + at.g3->v[0]), (SVECTOR *)(delta + at.g3->v[0]), t);
        VAHA_MORPH(&m[1], (SVECTOR *)(verts + at.g3->v[1]), (SVECTOR *)(delta + at.g3->v[1]), t);
        VAHA_MORPH(&m[2], (SVECTOR *)(verts + at.g3->v[2]), (SVECTOR *)(delta + at.g3->v[2]), t);
        gte_ldv3(&m[0], &m[1], &m[2]);
        gte_rtpt();
        gte_stflg(&flag);
        if (flag & 0x60000)
            continue;
        gte_nclip();
        gte_stopz(&opz);
        if (opz <= 0)
            continue;
        gte_avsz3();
        ((POLY_G3 *)p)->tag = 0x06000000;
        gte_stotz(&otz);
        addPrim(ot + (otz >> (14 - depth)), p);
        gte_stsxy3(&((POLY_G3 *)p)->x0, &((POLY_G3 *)p)->x1, &((POLY_G3 *)p)->x2);
        *(unsigned int *)&((POLY_G3 *)p)->r0 = at.g3->rgb[0];
        *(unsigned int *)&((POLY_G3 *)p)->r1 = at.g3->rgb[1];
        *(unsigned int *)&((POLY_G3 *)p)->r2 = at.g3->rgb[2];
        if (d->flags & 8)
            ((POLY_G3 *)p)->code |= 2;
        p = (unsigned int *)((POLY_G3 *)p + 1);
    }

    n = *at.s;
    at.s += 2;
    for (i = 0; i < n; i++, at.g4++) {
        VAHA_MORPH(&m[0], (SVECTOR *)(verts + at.g4->v[0]), (SVECTOR *)(delta + at.g4->v[0]), t);
        VAHA_MORPH(&m[1], (SVECTOR *)(verts + at.g4->v[1]), (SVECTOR *)(delta + at.g4->v[1]), t);
        VAHA_MORPH(&m[2], (SVECTOR *)(verts + at.g4->v[2]), (SVECTOR *)(delta + at.g4->v[2]), t);
        gte_ldv3(&m[0], &m[1], &m[2]);
        gte_rtpt();
        gte_stflg(&flag);
        if (flag & 0x60000)
            continue;
        gte_nclip();
        gte_stopz(&opz);
        if (opz < 0)
            continue;
        gte_stsxy3(&((POLY_G4 *)p)->x0, &((POLY_G4 *)p)->x1, &((POLY_G4 *)p)->x2);
        VAHA_MORPH(&m[3], (SVECTOR *)(verts + at.g4->v[3]), (SVECTOR *)(delta + at.g4->v[3]), t);
        gte_ldv0(&m[3]);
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
        if (d->flags & 8)
            ((POLY_G4 *)p)->code |= 2;
        p = (unsigned int *)((POLY_G4 *)p + 1);
    }
    return p;
}
#else
INCLUDE_ASM("asm/magic/vahamut0/nonmatchings/vahamut0", vahamut0_draw_morph);
#endif

void vahamut0_pool_clear(void)
{
    int i;

    for (i = 499; i >= 0; i--)
        vahamut0_pool_fns[i] = 0;
}

VahaBit *vahamut0_pool_add(void (*fn)(VahaBit *b))
{
    int i;

    for (i = 0; i < 500; i++) {
        if (!vahamut0_pool_fns[i]) {
            vahamut0_pool_fns[i] = fn;
            vahamut0_pool[i].state = 0;
            vahamut0_pool[i].frame = 0;
            return &vahamut0_pool[i];
        }
    }
    return 0;
}

/* Runs the pool; ends once it's empty and the last task. */
void vahamut0_pool_task(void)
{
    VahaTask *t = (VahaTask *)&D_80162978[D_8015169C];
    int i, live = 0;

    for (i = 0; i < 500; i++) {
        if (!vahamut0_pool_fns[i])
            continue;
        vahamut0_pool_fns[i](&vahamut0_pool[i]);
        if (vahamut0_pool[i].state == -1)
            vahamut0_pool_fns[i] = 0;
        else
            live++;
    }
    if (!live && D_80162080 < 2)
        t->state = -1;
}

#ifdef NON_MATCHING
/* Registers: the game spills depth and keeps 0xFF000000 in a register, where this C hoists 14 - depth. */
/* Draws the flipbook's frame in 3D, under the matrix set: a textured quad a cell, at its average depth >> (14 -
 * depth); returns the next packet. */
POLY_FT4 *vahamut0_draw_book_3d(BattleSpriteSet *set, int unused, int depth, POLY_FT4 *p)
{
    VahaFrame *f = (VahaFrame *)(set->data + 8);
    VahaCell *c;
    int i, n, tw, th, u;
    unsigned int w, h;
    long otz;

    for (i = 0; i < set->frame; i++)
        f = (VahaFrame *)&f->cells[f->count];
    n = f->count;
    f++;
    c = (VahaCell *)f;
    vahamut0_corners->v[0].vz = vahamut0_corners->v[1].vz = vahamut0_corners->v[2].vz = vahamut0_corners->v[3].vz = 0;
    for (i = 0; i < n; i++, c++) {
        w = c->w;
        h = c->h;
        tw = w >> 8;
        th = h >> 8;
        w &= 0xFF;
        h &= 0xFF;
        vahamut0_corners->v[0].vx = vahamut0_corners->v[2].vx = c->x << 5;
        vahamut0_corners->v[1].vx = vahamut0_corners->v[3].vx = (w + c->x) << 5;
        vahamut0_corners->v[0].vy = vahamut0_corners->v[1].vy = c->y << 5;
        vahamut0_corners->v[2].vy = vahamut0_corners->v[3].vy = (h + c->y) << 5;
        otz = RotAverage4(&vahamut0_corners->v[0], &vahamut0_corners->v[1], &vahamut0_corners->v[2], &vahamut0_corners->v[3], (long *)&p->x0,
                          (long *)&p->x1, (long *)&p->x2, (long *)&p->x3, &vahamut0_corners->p, &vahamut0_corners->flag);
        if (vahamut0_corners->flag & 0x60000)
            goto next;
        p->tag = 0x09000000;
        *(unsigned int *)&p->r0 = set->rgbc;
        p->clut = c->clut;
        p->tpage = c->tpage;
        p->u0 = p->u2 = u = c->u;
        p->u1 = p->u3 = tw + u;
        p->v0 = p->v1 = u = c->v;
        p->v2 = p->v3 = th + u;
        addPrim(&D_801517C0->ot[otz >> (14 - depth)], p);
        p++;
    next:;
    }
    return p;
}
#else
INCLUDE_ASM("asm/magic/vahamut0/nonmatchings/vahamut0", vahamut0_draw_book_3d);
#endif

/* Draws the two rings, turning one, fading both in and out. */
void vahamut0_rings_task(void)
{
    VahaRings *t = (VahaRings *)&D_80162978[D_8015169C];
    int f = t->frame;

    if (f < 110)
        vahamut0_ring0_draw.shade = vahamut0_ring1_draw.shade = 0;
    else if ((f -= 110) < 90)
        vahamut0_ring0_draw.shade = vahamut0_ring1_draw.shade = 0x1000;
    else if ((f -= 90) < 55)
        vahamut0_ring0_draw.shade = vahamut0_ring1_draw.shade = 0x1000 - (f << 12) / 55;
    else if ((f -= 55) < 295)
        vahamut0_ring0_draw.shade = vahamut0_ring1_draw.shade = 0;
    else {
        t->state = -1;
        return;
    }
    RotMatrixYXZ(&t->rot0, &vahamut0_ring_scratch->m);
    vahamut0_ring_scratch->m.t[0] = vahamut0_ring_scratch->m.t[1] = vahamut0_ring_scratch->m.t[2] = 0;
    ScaleMatrix(&vahamut0_ring_scratch->m, &vahamut0_ring0_scale);
    CompMatrix(&vahamut0_frame_view, &vahamut0_ring_scratch->m, &vahamut0_ring_scratch->m);
    SetRotMatrix(&vahamut0_ring_scratch->m);
    SetTransMatrix(&vahamut0_ring_scratch->m);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&vahamut0_ring0_draw, &D_801517C0->ot[4092], 0, D_80163C74);
    RotMatrixYXZ(&t->rot1, &vahamut0_ring_scratch->m);
    vahamut0_ring_scratch->m.t[0] = vahamut0_ring_scratch->m.t[1] = vahamut0_ring_scratch->m.t[2] = 0;
    ScaleMatrix(&vahamut0_ring_scratch->m, &vahamut0_ring1_scale);
    CompMatrix(&vahamut0_frame_view, &vahamut0_ring_scratch->m, &vahamut0_ring_scratch->m);
    SetRotMatrix(&vahamut0_ring_scratch->m);
    SetTransMatrix(&vahamut0_ring_scratch->m);
    D_80163C74 = battle_draw_part(&vahamut0_ring1_draw, &D_801517C0->ot[4091], 0, D_80163C74);
    if (!D_80062D98) {
        t->frame++;
        t->rot0.vy += 0;
        t->rot1.vy -= 4;
    }
}

void vahamut0_big_task(void)
{
    VahaTask *t = (VahaTask *)&D_80162978[D_8015169C];

    MulMatrix0(&vahamut0_frame_view, &vahamut0_big_matrix, vahamut0_big_scratch);
    ScaleMatrixL(vahamut0_big_scratch, &vahamut0_big_scale);
    SetRotMatrix(vahamut0_big_scratch);
    SetTransMatrix(&vahamut0_big_matrix);
    D_80163C74 = battle_draw_part(&vahamut0_big_draw, &D_801517C0->ot[4095], 0, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= 0x226)
        t->state = -1;
}

/* Packs s as a sprite and its draw mode into p, both onto ot; returns the next packet. */
VahaSprt *vahamut0_add_sprite(VahaSprite *s, unsigned int *ot, VahaSprt *p)
{
    p->tag = 0x04000000;
    p->rgbc = *(unsigned int *)&s->r;
    p->xy = *(unsigned int *)&s->x;
    p->u = s->u;
    p->v = s->v;
    p->clut = s->clut;
    p->wh = *(unsigned int *)&s->w;
    AddPrim(ot, p);
    func_80044A68(&p->mode, 0, 1, s->tpage, 0);
    AddPrim(ot, &p->mode);
    return p + 1;
}

/* Draws the sky behind: a tile six times, then three glows, all slid with the camera's turn. */
void vahamut0_sky_task(void)
{
    VahaTask *t = (VahaTask *)&D_80162978[D_8015169C];
    int yaw, pitch, i, x, y;

    vahamut0_sky_scratch->m.m[0][0] = 0x1000;
    vahamut0_sky_scratch->m.m[0][1] = 0;
    vahamut0_sky_scratch->m.m[0][2] = 0;
    vahamut0_sky_scratch->m.m[1][0] = 0;
    vahamut0_sky_scratch->m.m[1][1] = vahamut0_frame_view.m[1][1];
    vahamut0_sky_scratch->m.m[1][2] = -vahamut0_frame_view.m[1][2];
    vahamut0_sky_scratch->m.m[2][0] = 0;
    vahamut0_sky_scratch->m.m[2][1] = vahamut0_frame_view.m[1][2];
    vahamut0_sky_scratch->m.m[2][2] = vahamut0_frame_view.m[1][1];
    MulMatrix2(&vahamut0_frame_view, &vahamut0_sky_scratch->m);
    yaw = ratan2(vahamut0_sky_scratch->m.m[2][2], vahamut0_sky_scratch->m.m[0][2]) * 0x800 >> 12;
    vahamut0_sky_scratch->v.vx = vahamut0_frame_view.m[0][2];
    vahamut0_sky_scratch->v.vy = 0;
    vahamut0_sky_scratch->v.vz = vahamut0_frame_view.m[2][2];
    vahamut0_sky_norm = VectorNormal(&vahamut0_sky_scratch->v, &vahamut0_sky_scratch->v);
    pitch = ratan2(vahamut0_frame_view.m[1][2], SquareRoot0(vahamut0_sky_norm)) * 0x800 >> 12;
    x = yaw & 0xFF;
    y = pitch & 0xFF;
    vahamut0_sky_tile.x = -x;
    vahamut0_sky_tile.y = -y;
    D_80163C74 = vahamut0_add_sprite(&vahamut0_sky_tile, &D_801517C0->ot[4094], D_80163C74);
    vahamut0_sky_tile.x += 0x100;
    D_80163C74 = vahamut0_add_sprite(&vahamut0_sky_tile, &D_801517C0->ot[4094], D_80163C74);
    vahamut0_sky_tile.x += 0x100;
    D_80163C74 = vahamut0_add_sprite(&vahamut0_sky_tile, &D_801517C0->ot[4094], D_80163C74);
    vahamut0_sky_tile.y += 0x100;
    D_80163C74 = vahamut0_add_sprite(&vahamut0_sky_tile, &D_801517C0->ot[4094], D_80163C74);
    vahamut0_sky_tile.x -= 0x100;
    D_80163C74 = vahamut0_add_sprite(&vahamut0_sky_tile, &D_801517C0->ot[4094], D_80163C74);
    vahamut0_sky_tile.x -= 0x100;
    D_80163C74 = vahamut0_add_sprite(&vahamut0_sky_tile, &D_801517C0->ot[4094], D_80163C74);
    for (i = 0; i < 3; i++) {
        x = vahamut0_sky_glow_places[i].x - yaw;
        y = vahamut0_sky_glow_places[i].y - pitch;
        x = (x % 768 + 768) % 768 - 128;
        y = (y % 768 + 768) % 768 - 128;
        vahamut0_sky_glows[i].x = x;
        vahamut0_sky_glows[i].y = y;
        D_80163C74 = vahamut0_add_sprite(&vahamut0_sky_glows[i], &D_801517C0->ot[4093], D_80163C74);
    }
    if (D_80062D98)
        return;
    if (++t->frame >= 0x226)
        t->state = -1;
}

/* A piece flying off, eased, then on at the same speed. */
void vahamut0_piece0_task(void)
{
    VahaTask *t = (VahaTask *)&D_80162978[D_8015169C];
    MATRIX *m = vahamut0_place_scaled(&vahamut0_piece0_place, 0x2800, 0);
    int f = t->frame, e;

    if (f < 30) {
        e = vahamut0_ease((f << 12) / 30, 0x180);
        m->t[0] += -400 + (e * -500 >> 12);
        m->t[1] += -500 + (e * -700 >> 12);
    } else if ((f -= 30) < 80) {
        m->t[0] -= 900;
        m->t[1] -= 1200;
    } else {
        t->state = -1;
        return;
    }
    SetRotMatrix(m);
    SetTransMatrix(m);
    D_80163C74 = battle_draw_part(&vahamut0_piece0_draw, &D_801517C0->ot[4092], 0, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}

void vahamut0_piece1_task(void)
{
    VahaTask *t = (VahaTask *)&D_80162978[D_8015169C];
    MATRIX *m = vahamut0_place_scaled(&vahamut0_piece1_place, 0x3000, 0);
    int f = t->frame, e;

    if (f < 60) {
        e = vahamut0_ease((f << 12) / 60, 0x180);
        m->t[0] += -1200 + (e * -1250 >> 12);
        m->t[1] += -3000 + (e * -1500 >> 12);
    } else if ((f -= 60) < 44) {
        m->t[0] -= 2450;
        m->t[1] -= 4500;
    } else {
        t->state = -1;
        return;
    }
    SetRotMatrix(m);
    SetTransMatrix(m);
    D_80163C74 = battle_draw_part(&vahamut0_piece1_draw, &D_801517C0->ot[4092], 0, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}

/* Five glows strung along a line, flaring up then fading to the far colour. */
void vahamut0_glow_line_task(void)
{
    VahaTask *t = (VahaTask *)&D_80162978[D_8015169C];
    MATRIX *m;
    int f = t->frame, grow, fade, s, c, i;

    if (f < 3) {
        grow = (f << 12) / 3;
        fade = 0;
    } else if ((f -= 3) < 22) {
        grow = 0x1000;
        fade = (f << 12) / 22;
    } else {
        t->state = -1;
        return;
    }
    SetFarColor(0, 0, 0);
    DpqColor(&vahamut0_glow_book.rgb, fade, (CVECTOR *)&vahamut0_glow_set.rgbc);
    m = vahamut0_place_scaled(&vahamut0_glow_place, 0x2000, 0);
    vahamut0_glow_matrix->t[2] = m->t[2];
    s = rsin(0x280);
    c = rcos(0x280);
    for (i = 0; i < 5; i++) {
        vahamut0_glow_matrix->t[0] = m->t[0] + (-1700 + ((vahamut0_glow_line[i].dist * s >> 12) * grow >> 12));
        vahamut0_glow_matrix->t[1] = m->t[1] + (-4500 + ((vahamut0_glow_line[i].dist * c >> 12) * grow >> 12));
        SetTransMatrix(vahamut0_glow_matrix);
        vahamut0_glow_set.data = vahamut0_glow_book.frames[vahamut0_glow_line[i].frame - 1];
        D_80163C74 = battle_draw_sprite_set(&vahamut0_glow_set, &D_801517C0->tail[5], 0, D_80163C74);
    }
    if (!D_80062D98)
        t->frame++;
}

/* Starts the two pieces and the glows, then ends. */
void vahamut0_pieces_task(void)
{
    VahaTask *t = (VahaTask *)&D_80162978[D_8015169C];

    if (D_80062D98)
        return;
    if (!t->frame) {
        battle_task_start(vahamut0_piece0_task);
        vahamut0_burst_count++;
    }
    if (t->frame == 6) {
        battle_task_start(vahamut0_piece1_task);
        vahamut0_burst_count++;
    }
    if (t->frame == 23) {
        battle_task_start(vahamut0_glow_line_task);
        vahamut0_burst_count++;
    }
    if (vahamut0_burst_count >= 3)
        t->state = -1;
    t->frame++;
}

/* A piece flung out over ten frames, stretching as it goes. */
void vahamut0_shard_task(void)
{
    VahaPiece *t = (VahaPiece *)&D_80162978[D_8015169C];
    int x = (t->frame << 12) / 10;
    int k = 0x12FF - vahamut0_ease(x, 0);

    RotMatrixYXZ(&t->rot, &vahamut0_shard_scratch->m);
    vahamut0_shard_scratch->m.t[0] = t->pos.vx + (t->d.vx * k >> 12);
    vahamut0_shard_scratch->m.t[1] = t->pos.vy + (t->d.vy * k >> 12);
    vahamut0_shard_scratch->m.t[2] = t->pos.vz + (t->d.vz * k >> 12);
    vahamut0_shard_scratch->scale.vx = vahamut0_shard_scratch->scale.vz = 0x400;
    vahamut0_shard_scratch->scale.vy = (0x1000 - x) * 0x5000 >> 12;
    ScaleMatrix(&vahamut0_shard_scratch->m, &vahamut0_shard_scratch->scale);
    CompMatrix(&vahamut0_frame_view, &vahamut0_shard_scratch->m, &vahamut0_shard_scratch->m);
    SetRotMatrix(&vahamut0_shard_scratch->m);
    SetTransMatrix(&vahamut0_shard_scratch->m);
    D_80163C74 = battle_draw_part(&vahamut0_shard_draw, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= 10)
        t->state = -1;
}

#ifdef NON_MATCHING
/* The game keeps the loop's first test of n (0x800 >= 0x100), which this C's compile folds away. */
/* Throws eight pieces at random angles. */
void vahamut0_shards_task(void)
{
    VahaTask *t = (VahaTask *)&D_80162978[D_8015169C];
    VahaPiece *k;
    int n, a, r;
    SVECTOR unused; /* the game's frame has these 8 bytes, which nothing touches */

    if (D_80062D98)
        return;
    for (n = 0x800; n >= 0x100; n -= 0x100) {
        k = (VahaPiece *)&D_80162978[battle_task_start(vahamut0_shard_task)];
        k->rot.vx = 0;
        k->rot.vy = 0;
        k->rot.vz = a = rand() & 0xFFF;
        r = rand() % 600 + 1400;
        k->d.vx = r * rsin(a) >> 12;
        k->d.vy = -r * rcos(a) >> 12;
        k->d.vz = 0;
        k->pos.vx = 0;
        k->pos.vy = -10000;
        k->pos.vz = -10000;
    }
    if (++t->frame >= 35)
        t->state = -1;
}
#else
INCLUDE_ASM("asm/magic/vahamut0/nonmatchings/vahamut0", vahamut0_shards_task);
#endif

void vahamut0_swell_task(void)
{
    VahaTask *t = (VahaTask *)&D_80162978[D_8015169C];
    int f = t->frame, e;

    if (f < 10)
        vahamut0_swell_draw.shade = 0;
    else if ((f -= 10) < 35)
        vahamut0_swell_draw.shade = (f << 12) / 35;
    else {
        t->state = -1;
        return;
    }
    e = vahamut0_ease((t->frame << 12) / 45, 0);
    vahamut0_place_scaled(&vahamut0_swell_place, e * 0xA000 >> 16, 0);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&vahamut0_swell_draw, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}

void vahamut0_wave_task(void)
{
    VahaTask *t = (VahaTask *)&D_80162978[D_8015169C];
    int f = t->frame, s;

    if (f < 5) {
        f = (f << 12) / 5;
        vahamut0_wave_draw.shade = 0x1000 - f;
    } else if ((f -= 5) < 5)
        vahamut0_wave_draw.shade = 0;
    else {
        t->state = -1;
        return;
    }
    s = 0x1000 + (vahamut0_ease((t->frame << 12) / 10, -0x2FF) * -0x1000 >> 12);
    vahamut0_wave_scale.m[0][0] = vahamut0_wave_scale.m[1][1] = vahamut0_wave_scale.m[2][2] = s;
    CompMatrix(&D_80153E64, &vahamut0_wave_scale, vahamut0_wave_scratch);
    SetRotMatrix(vahamut0_wave_scratch);
    SetTransMatrix(vahamut0_wave_scratch);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&vahamut0_wave_draw, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}

/* Starts vahamut0_wave_task tasks at a rate rising over its 65 frames. */
void vahamut0_waves_task(void)
{
    VahaTask *t = (VahaTask *)&D_80162978[D_8015169C];
    int x;

    if (D_80062D98)
        return;
    x = (t->frame << 12) / 65;
    vahamut0_wave_rate += 4 + (x * 124 >> 12);
    while (vahamut0_wave_rate >= 0x100) {
        battle_task_start(vahamut0_wave_task);
        vahamut0_wave_rate -= 0x100;
    }
    if (++t->frame >= 65)
        t->state = -1;
}
void vahamut0_screen_flash_task(void)
{
    VahaTask *t = (VahaTask *)&D_80162978[D_8015169C];
    VECTOR n;
    long flag[4]; /* RotTrans uses [0]; the game's frame has room for four */
    int f = t->frame, s, e, dist;

    if (f < 75) {
        e = vahamut0_ease(f * 0x1000 / 75, 0);
        s = e * 0x400 >> 12;
    } else if ((f -= 75) < 8) {
        e = vahamut0_ease((f << 12) / 8, 0x4FF);
        s = (e * 0x1C00 >> 12) + 0x400;
    } else if ((f -= 8) < 2) {
        e = vahamut0_ease((f << 12) >> 1, 0x1FF);
        s = (e * -0x1A00 >> 12) + 0x2000;
    } else if ((f -= 2) < 5)
        s = 0x600;
    else {
        t->state = -1;
        return;
    }
    /* vahamut0_place_scaled's code with no push: its adds of nothing are still there */
    dist = 0;
    D_801FCDCC.m[0][0] = D_801FCDCC.m[1][1] = D_801FCDCC.m[2][2] = s;
    SetRotMatrix(&D_80153E64);
    SetTransMatrix(&D_80153E64);
    RotTrans(&D_801FCDEC, (VECTOR *)D_801FCDCC.t, flag);
    VectorNormal((VECTOR *)D_801FCDCC.t, &n);
    D_801FCDCC.t[0] += dist * n.vx >> 12;
    D_801FCDCC.t[1] += dist * n.vy >> 12;
    D_801FCDCC.t[2] += dist * n.vz >> 12;
    SetRotMatrix(&D_801FCDCC);
    SetTransMatrix(&D_801FCDCC);
    D_80163C74 = battle_draw_part(&D_801FCDBC, D_801517C0->tail + 5, 0, D_80163C74);
    if (D_80062D98)
        return;
    t->frame++;
}

POLY_G3 *vahamut0_flash_poly(void)
{
    POLY_G3 *p = D_80163C74;
    long z, flag;

    RotTransPers3(&D_801FCDF4[0], &D_801FCDF4[1], &D_801FCDF4[2], (long *)&p->x0, (long *)&p->x1, (long *)&p->x2, &z,
                  &flag);
    p->tag = 0x06000000;
    D_80163C74 = p + 1;
    return p;
}

void vahamut0_flash_task(void)
{
    VahaFlash *t = (VahaFlash *)&D_80162978[D_8015169C];
    POLY_G3 *p;
    int f = t->frame, k;

    if (f < 3) {
        k = f * 0x1000 / 3;
        D_801FCE0C->scale.vx = t->size * k >> 12;
    } else if ((f -= 3) < 6)
        D_801FCE0C->scale.vx = t->size;
    else if ((f -= 6) < 3) {
        k = f * 0x1000 / 3;
        D_801FCE0C->scale.vx = t->size * (0x1000 - k) >> 12;
    } else {
        t->state = -1;
        goto end;
    }
    SetRotMatrix(&D_80153E64);
    SetTransMatrix(&D_80153E64);
    D_801FCE0C->otz = RotTransPers(&t->pos, &D_801FCE0C->sxy, &D_801FCE0C->p, &D_801FCE0C->flag);
    RotMatrixYXZ(&t->rot, &D_801FCE0C->m);
    ReadGeomOffset(&D_801FCE0C->ofx, &D_801FCE0C->ofy);
    D_801FCE0C->m.t[0] = ((short *)&D_801FCE0C->sxy)[0] - D_801FCE0C->ofx;
    D_801FCE0C->m.t[1] = ((short *)&D_801FCE0C->sxy)[1] - D_801FCE0C->ofy;
    D_801FCE0C->m.t[2] = ReadGeomScreen();
    D_801FCE0C->scale.vy = D_801FCE0C->scale.vz = 0x1000;
    ScaleMatrix(&D_801FCE0C->m, &D_801FCE0C->scale);
    SetRotMatrix(&D_801FCE0C->m);
    SetTransMatrix(&D_801FCE0C->m);
    p = vahamut0_flash_poly();
    *(unsigned int *)&p->r0 = 0x32808080;
    *(unsigned int *)&p->r1 = 0x802020;
    *(unsigned int *)&p->r2 = 0x802020;
    if (D_801FCE0C->otz >> 2 > 0)
        AddPrim(D_801517C0->ot + (D_801FCE0C->otz >> 2), p);
    if (!D_80062D98) {
        t->frame++;
        t->rot.vz += t->spin;
    }
end:;
}
/* Throws flashes at a rate of 0x100 a frame (8.8 fixed point; the fraction carries nothing here) for 63 frames, each
 * turned on from the last. */
void vahamut0_flashes_task(void)
{
    VahaTask *t = (VahaTask *)&D_80162978[D_8015169C];
    VahaFlash *c;
    int a, n;

    if (D_80062D98)
        return;
    n = 0x100;
    n += n * t->frame & 0xFF;
    for (; n >= 0x100; n -= 0x100) {
        c = (VahaFlash *)&D_80162978[battle_task_start(vahamut0_flash_task)];
        c->state = t->frame;
        c->pos.vx = 0;
        c->pos.vy = 0x96;
        c->pos.vz = -0x2EE;
        c->rot.vx = c->rot.vy = 0;
        a = (rand() & 0x7FF) + 0x400;
        c->rot.vz = vahamut0_flash_spin += a;
        c->spin = rand() % 32 + 32;
        if (rand() & 0x800)
            c->spin = -c->spin;
        c->size = rand() % 0xA00 + 0x600;
    }
    if (++t->frame >= 63)
        t->state = -1;
}

void vahamut0_beam_task(void)
{
    VahaTask *t = (VahaTask *)&D_80162978[D_8015169C];
    int f = t->frame, s, e;

    if (f < 30) {
        e = f * 0x1000 / 30;
        s = 0x23B5 * e >> 12;
    } else if ((f -= 30) < 40)
        s = 0x23B5;
    else {
        t->state = -1;
        return;
    }
    D_801FCE10.shade = D_801FCE20.shade = t->frame & 1 ? 0 : 0x80;
    SetFarColor(0, 0, 0);
    if (t->frame < 15) {
        RotMatrixYXZ(&D_801FCE68, &D_801FCE70->m);
        D_801FCE70->m.t[1] = -0x32;
        D_801FCE70->m.t[2] = -0x3B6;
        D_801FCE70->m.t[0] = 0;
        D_801FCE70->scale.vx = D_801FCE70->scale.vy = 0x900;
        D_801FCE70->scale.vz = ((s * 0x1000 / 5103) << 12) / 512 * 0xC00 >> 12;
        ScaleMatrix(&D_801FCE70->m, &D_801FCE70->scale);
        CompMatrix(&D_80153E64, &D_801FCE70->m, &D_801FCE70->world);
        SetRotMatrix(&D_801FCE70->world);
        SetTransMatrix(&D_801FCE70->world);
        D_80163C74 = battle_draw_part(&D_801FCE10, D_801517C0->ot, 12, D_80163C74);
    } else {
        RotMatrixYXZ(&D_801FCE60, &D_801FCE70->m);
        D_801FCE70->m.t[2] = D_801FCE70->m.t[1] = -10000;
        D_801FCE70->m.t[0] = 0;
        D_801FCE70->scale.vx = D_801FCE70->scale.vy = 0x180;
        D_801FCE70->scale.vz = s * 0x1000 / 5103;
        ScaleMatrix(&D_801FCE70->m, &D_801FCE70->scale);
        CompMatrix(&vahamut0_frame_view, &D_801FCE70->m, &D_801FCE70->world);
        SetRotMatrix(&D_801FCE70->world);
        SetTransMatrix(&D_801FCE70->world);
        D_80163C74 = battle_draw_part(&D_801FCE10, D_801517C0->ot, 12, D_80163C74);
        if (t->frame < 30) {
            RotMatrixYXZ(&D_801FCE60, &D_801FCE70->m);
            D_801FCE40.t[2] = 0x27D - s;
            CompMatrix(&D_801FCE70->m, &D_801FCE40, &D_801FCE70->world);
            CompMatrix(&vahamut0_frame_view, &D_801FCE70->world, &D_801FCE70->world);
            SetRotMatrix(&D_801FCE70->world);
            SetTransMatrix(&D_801FCE70->world);
            D_80163C74 = battle_draw_part(&D_801FCE20, D_801517C0->ot, 12, D_80163C74);
        } else {
            f = t->frame - 30;
            e = vahamut0_ease(f * 0x1000 / 40, 0x2FF);
            RotMatrixYXZ(&D_801FCE68, &D_801FCE70->world);
            D_801FCE70->scale.vx = D_801FCE70->scale.vy = D_801FCE70->scale.vz = e * 32 >> 12;
            ScaleMatrix(&D_801FCE70->world, &D_801FCE70->scale);
            D_801FCE70->rot.vx = D_801FCE60.vx;
            D_801FCE70->rot.vy = D_801FCE60.vy;
            D_801FCE70->rot.vz = 0;
            RotMatrixYXZ(&D_801FCE70->rot, &D_801FCE70->m);
            CompMatrix(&vahamut0_frame_view, &D_801FCE70->m, &D_801FCE70->m);
            D_801FCE70->rot.vx = D_801FCE70->rot.vy = 0;
            D_801FCE70->rot.vz = -s;
            SetRotMatrix(&D_801FCE70->m);
            SetTransMatrix(&D_801FCE70->m);
            RotTrans(&D_801FCE70->rot, (VECTOR *)D_801FCE70->world.t, &D_801FCE70->flag);
            SetRotMatrix(&D_801FCE70->world);
            SetTransMatrix(&D_801FCE70->world);
            D_80163C74 = battle_draw_part(&D_801FCE30, D_801517C0->ot, 12, D_80163C74);
        }
    }
    if (D_80062D98)
        return;
    t->frame++;
}

void vahamut0_halo_task(void)
{
    VahaTask *t = (VahaTask *)&D_80162978[D_8015169C];
    int f = t->frame;

    if (f < 5)
        D_801FCE74.shade = 0;
    else if ((f -= 5) < 25)
        D_801FCE74.shade = f = f * 0x1000 / 25;
    else {
        t->state = -1;
        goto end;
    }
    f = t->frame * 0x1000 / 30;
    D_801FCE8C->scale.vx = D_801FCE8C->scale.vy = D_801FCE8C->scale.vz = f * 0x1800 >> 12;
    RotMatrixYXZ(&D_801FCE84, &D_801FCE8C->m);
    D_801FCE8C->m.t[0] = 0;
    D_801FCE8C->m.t[2] = D_801FCE8C->m.t[1] = -0xDD0;
    ScaleMatrix(&D_801FCE8C->m, &D_801FCE8C->scale);
    CompMatrix(&vahamut0_frame_view, &D_801FCE8C->m, &D_801FCE8C->m);
    SetRotMatrix(&D_801FCE8C->m);
    SetTransMatrix(&D_801FCE8C->m);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&D_801FCE74, &D_801517C0->ot[4089], 0, D_80163C74);
    if (!D_80062D98)
        t->frame++;
end:;
}

void vahamut0_halo2_task(void)
{
    VahaTask *t = (VahaTask *)&D_80162978[D_8015169C];
    int k = t->frame * 0x1000 / 40;

    D_801FCEA8->scale.vx = D_801FCEA8->scale.vy = D_801FCEA8->scale.vz = k * 0x2000 >> 12;
    RotMatrixYXZ(&D_801FCEA0, &D_801FCEA8->m);
    D_801FCEA8->m.t[0] = 0;
    D_801FCEA8->m.t[2] = D_801FCEA8->m.t[1] = -0xDD0;
    ScaleMatrix(&D_801FCEA8->m, &D_801FCEA8->scale);
    CompMatrix(&vahamut0_frame_view, &D_801FCEA8->m, &D_801FCEA8->m);
    SetRotMatrix(&D_801FCEA8->m);
    SetTransMatrix(&D_801FCEA8->m);
    SetFarColor(0, 0, 0);
    battle_add_draw_mode(&D_801517C0->ot[4090], 0x20);
    D_80163C74 = battle_draw_part(&D_801FCE90, &D_801517C0->ot[4090], 0, D_80163C74);
    battle_add_draw_mode(&D_801517C0->ot[4090], 0x40);
    if (D_80062D98)
        return;
    if (++t->frame >= 40)
        t->state = -1;
}

/* Lays one of two black screens over the frame for 70 frames. */
void vahamut0_blackout_task(void)
{
    VahaTask *t = (VahaTask *)&D_80162978[D_8015169C];

    AddPrim(&D_801517C0->ot[4095], &vahamut0_blackout[vahamut0_blackout_buffer]);
    vahamut0_blackout_buffer ^= 1;
    if (D_80062D98)
        return;
    if (++t->frame >= 70)
        t->state = -1;
}

#ifdef NON_MATCHING
/* Registers: the game keeps the blend in s1 and the scale in s2, and loads each section offset with its own lui. */
void vahamut0_morph_task(void)
{
    VahaTask *t = (VahaTask *)&D_80162978[D_8015169C];
    int f, k, x, y, blend, scale;

    if (!t->frame) {
        D_801FCED0.model = (int *)&D_801C167C + D_801C167C.offsets[1];
        D_801FCEE0.model = (int *)&D_801C167C + D_801C167C.offsets[2];
        vahamut0_morph_a = (int *)&D_801C167C + D_801C167C.offsets[4];
        vahamut0_morph_b = (int *)&D_801C167C + D_801C167C.offsets[5];
    }
    if ((f = t->frame) < 40) {
        blend = 0;
        D_801FCF20.t[2] = D_801FCF00.t[2] = 0x1000;
        k = f * 0x1000 / 40;
        x = (k * 40 >> 12) - 40;
        y = (-(k * 40) >> 12) - 0x100;
        D_801FCF00.t[0] = x;
        D_801FCF00.t[1] = y;
        D_801FCF20.t[0] = x;
        D_801FCF20.t[1] = y;
        scale = 0x1000;
    } else if ((f -= 40) < 15) {
        if (!f) {
            D_801FCF00.t[1] = D_801FCF20.t[1] = -0x128;
            D_801FCF00.t[0] = D_801FCF20.t[0] = 0;
            D_801FCF00.t[2] = D_801FCF20.t[2] = 0x1000;
        }
        k = f * 0x1000 / 15;
        scale = (k * 0x600 >> 12) + 0x1000;
        D_801FCEF0.vx = (vahamut0_ease(k, -0x2F0) * 0x800 >> 12) + 0x400;
        D_801FCEF8.vx = (vahamut0_ease(k, -0x2F0) * 0x600 >> 12) + 0x400;
        blend = vahamut0_ease(k, 0x3FF);
    } else {
        t->state = -1;
        return;
    }
    D_801FCF40->vx = D_801FCF40->vy = D_801FCF40->vz = scale;
    RotMatrixYXZ(&D_801FCEF0, &D_801FCF00);
    ScaleMatrix(&D_801FCF00, D_801FCF40);
    SetRotMatrix(&D_801FCF00);
    SetTransMatrix(&D_801FCF00);
    D_80163C74 = vahamut0_draw_morph(&D_801FCED0, &D_801517C0->ot[4095], 0, D_80163C74, vahamut0_morph_a, blend);
    D_801FCF40->vx = D_801FCF40->vy = D_801FCF40->vz = scale;
    RotMatrixYXZ(&D_801FCEF8, &D_801FCF20);
    ScaleMatrix(&D_801FCF20, D_801FCF40);
    SetRotMatrix(&D_801FCF20);
    SetTransMatrix(&D_801FCF20);
    D_80163C74 = vahamut0_draw_morph(&D_801FCEE0, &D_801517C0->ot[4095], 0, D_80163C74, vahamut0_morph_b, blend);
    if (D_80062D98)
        return;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/vahamut0/nonmatchings/vahamut0", vahamut0_morph_task);
#endif

void vahamut0_pulse_task(void)
{
    VahaTask *t = (VahaTask *)&D_80162978[D_8015169C];
    int f, k;

    if (!t->frame)
        D_801FCF44.model = (int *)&D_801C167C + D_801C167C.offsets[3];
    if ((f = t->frame) < 10) {
        if (!D_80062D98)
            t->frame++;
        return;
    }
    if ((f -= 10) < 5) {
        k = f * 0x1000 / 5;
        D_801FCF54->scale.vx = D_801FCF54->scale.vy = D_801FCF54->scale.vz = k * 0x400 >> 12;
    } else if ((f -= 5) < 5) {
        k = f * 0x1000 / 5;
        D_801FCF54->scale.vx = D_801FCF54->scale.vy = D_801FCF54->scale.vz = (0x1000 - k) * 0x400 >> 12;
    } else {
        t->state = -1;
        return;
    }
    k = t->frame * 0x1000 / 10;
    D_801FCF54->rot.vx = 0;
    D_801FCF54->rot.vy = 0;
    D_801FCF54->rot.vz = k * 0x600 >> 12;
    RotMatrixYXZ(&D_801FCF54->rot, &D_801FCF54->m);
    D_801FCF54->m.t[1] = -0x128;
    D_801FCF54->m.t[0] = 0;
    D_801FCF54->m.t[2] = 0x1000;
    ScaleMatrix(&D_801FCF54->m, &D_801FCF54->scale);
    SetRotMatrix(&D_801FCF54->m);
    SetTransMatrix(&D_801FCF54->m);
    D_80163C74 = battle_draw_part(&D_801FCF44, &D_801517C0->ot[4094], 0, D_80163C74);
    if (D_80062D98)
        return;
    t->frame++;
}

void vahamut0_shell_task(void)
{
    VahaTask *t = (VahaTask *)&D_80162978[D_8015169C];
    int f = t->frame;

    if (f < 45)
        D_801FCF68.m[0][0] = D_801FCF68.m[1][1] = D_801FCF68.m[2][2] =
            (vahamut0_ease(f * 0x1000 / 45, -0x2F0) * 0x3E0 >> 12) + 16;
    else {
        t->state = -1;
        goto end;
    }
    SetRotMatrix(&D_801FCF68);
    SetTransMatrix(&D_801FCF68);
    D_80163C74 = battle_draw_part(&D_801FCF58, &D_801517C0->ot[4094], 0, D_80163C74);
    if (!D_80062D98)
        t->frame++;
end:;
}

#ifdef NON_MATCHING
/* One register: the game computes row * 4 in s3, this C in v0. */
void vahamut0_water_build(void)
{
    int row, col, k, v, r;
    unsigned short u0, u1;
    VahaWaterCell *c;
    POLY_GT4 *g;

    vahamut0_water = (VahaWater *)(vahamut0_pool + 500);
    for (row = 0; row < 32; row++) {
        v = row * 4 + 4;
        if (v >= 0x80)
            v = 0x7F;
        for (col = 0; col < 16; col++) {
            c = &vahamut0_water->cell[row][col];
            c->p[0] = &vahamut0_water->v[row][col];
            c->p[1] = &vahamut0_water->v[row][(col + 1) % 16];
            c->p[2] = &vahamut0_water->v[row + 1][col];
            c->p[3] = &vahamut0_water->v[row + 1][(col + 1) % 16];
            if (col < 8) {
                u0 = col;
                u1 = col + 1;
            } else {
                u0 = 16 - col;
                u1 = u0 - 1;
            }
            u0 = u0 * 255 / 8;
            u1 = u1 * 255 / 8;
            for (k = 0; k < 2; k++) {
                c->g[k].tag = 0x0C000000;
                *(unsigned int *)&c->g[k].r0 = 0x3C808080;
                *(unsigned int *)&c->g[k].r1 = 0x3C808080;
                *(unsigned int *)&c->g[k].r2 = 0x3C808080;
                *(unsigned int *)&c->g[k].r3 = 0x3C808080;
                c->g[k].u0 = u0;
                c->g[k].v0 = row * 8;
                c->g[k].u1 = u1;
                c->g[k].v1 = row * 8;
                c->g[k].u2 = u0;
                c->g[k].v2 = v * 2;
                c->g[k].u3 = u1;
                c->g[k].v3 = v * 2;
                c->g[k].tpage = 0xAE;
                c->g[k].clut = 0x3FB0;
            }
        }
    }
    for (row = 0; row < 33; row++) {
        r = row < 32 ? row << 8 : 0x1FC0;
        for (col = 0; col < 16; col++) {
            vahamut0_water->v[row][col].vx = r * rsin(col << 8) >> 12;
            vahamut0_water->v[row][col].vy = 0;
            vahamut0_water->v[row][col].vz = -r * rcos(col << 8) >> 12;
        }
        vahamut0_water->height[row] = 0;
        vahamut0_water->speed[row] = 0;
    }
}
#else
INCLUDE_ASM("asm/magic/vahamut0/nonmatchings/vahamut0", vahamut0_water_build);
#endif

void vahamut0_water_move(void)
{
    int i, j, y, p;

    for (i = 0; i < 33; i++) {
        if ((vahamut0_water->height[i] += vahamut0_water->speed[i]) > 0)
            vahamut0_water->height[i] = 0;
        for (j = 0; j < 16; j++)
            vahamut0_water->v[i][j].vy = vahamut0_water->height[i] >> 10;
        vahamut0_water->speed[i] += 1500;
        vahamut0_water->speed[i] += vahamut0_ease(rsin(i * 32 + 0x400), -0x3C0) * 5000 >> 12;
        y = vahamut0_water->v[i][0].vy;
        if (-y < 500)
            p = y * 0x1000 / 500 + 0x1000;
        else
            p = 0;
        DpqColor(&vahamut0_water_color, p, &vahamut0_water->color[i]);
    }
}

void vahamut0_water_push(int amp)
{
    int i;

    for (i = 0; i < 33; i++)
        vahamut0_water->speed[i] -= rsin(i * 32 + 0x400) * amp >> 12;
}

/* The water's task: sets it up and pushes it on its first frame, moves it each frame, and draws its quads under the
 * effect's frame, growing, for 89 frames. */
void vahamut0_water_task(void)
{
    VahaTask *t = (VahaTask *)&D_80162978[D_8015169C];
    VahaWaterCell *c;
    POLY_GT4 *g;
    int row, col;

    if (!D_80062D98) {
        if (!t->frame)
            vahamut0_water_build();
        if (!t->frame)
            vahamut0_water_push(160000);
        vahamut0_water_move();
    }
    D_801FCF98->m = vahamut0_frame_view;
    D_801FCF98->scale.vx = D_801FCF98->scale.vy = D_801FCF98->scale.vz =
        (t->frame * 0x1000 / 89 * 0x2000 >> 12) + 0x1000;
    ScaleMatrix(&D_801FCF98->m, &D_801FCF98->scale);
    SetRotMatrix(&D_801FCF98->m);
    SetTransMatrix(&vahamut0_frame_view);
    for (row = 0; row < 32; row++) {
        for (col = 0; col < 16; col++) {
            c = &vahamut0_water->cell[row][col];
            g = &c->g[D_801FCF90];
            D_801FCF98->otz = RotAverage4(c->p[0], c->p[1], c->p[2], c->p[3], (long *)&g->x0, (long *)&g->x1,
                                          (long *)&g->x2, (long *)&g->x3, &D_801FCF98->p, &D_801FCF98->flag);
            if (D_801FCF98->flag & 0x60000)
                continue;
            /* the colours as words: their code bytes are the packet's code */
            *(unsigned int *)&c->g[D_801FCF90].r0 = *(unsigned int *)&c->g[D_801FCF90].r1 =
                *(unsigned int *)&vahamut0_water->color[row];
            *(unsigned int *)&c->g[D_801FCF90].r2 = *(unsigned int *)&c->g[D_801FCF90].r3 =
                *(unsigned int *)&vahamut0_water->color[row + 1];
            AddPrim(&D_801517C0->ot[D_801FCF98->otz >> 2], &c->g[D_801FCF90]);
        }
    }
    D_801FCF90 ^= 1;
    if (D_80062D98)
        return;
    if (++t->frame >= 89)
        t->state = -1;
}

#ifdef NON_MATCHING
/* One register: the game's frame * 0x1000 / 15 lands in v0, this C's in v1. */
void vahamut0_glare_task(void)
{
    VahaTask *t = (VahaTask *)&D_80162978[D_8015169C];
    int f = t->frame;

    if (f < 5)
        D_801FCF9C.shade = 0;
    else if ((f -= 5) < 10)
        D_801FCF9C.shade = f * 0x1000 / 10;
    else {
        t->state = -1;
        goto end;
    }
    f = t->frame * 0x1000 / 15;
    vahamut0_place_scaled(&D_801FCFAC, f, 0);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&D_801FCF9C, D_801517C0->tail + 5, 0, D_80163C74);
    if (!D_80062D98)
        t->frame++;
end:;
}
#else
INCLUDE_ASM("asm/magic/vahamut0/nonmatchings/vahamut0", vahamut0_glare_task);
#endif

void vahamut0_dome_task(void)
{
    MATRIX m = {{{0, 0, 0}, {0, 0, 0}, {0, 0, 0}}, {0, 0, 0}};
    VahaTask *t = (VahaTask *)&D_80162978[D_8015169C];

    if (!t->frame)
        D_801FCFB4.model = (int *)&vahamut0_models + vahamut0_models.offsets[0];
    if (t->frame < 89)
        m.m[0][0] = m.m[1][1] = m.m[2][2] = vahamut0_ease(t->frame * 0x1000 / 89, -0x280) * 0x2000 >> 12;
    else {
        t->state = -1;
        goto end;
    }
    CompMatrix(&vahamut0_frame_view, &m, &D_801FCFC4->m);
    SetRotMatrix(&D_801FCFC4->m);
    SetTransMatrix(&D_801FCFC4->m);
    D_80163C74 = battle_draw_part(&D_801FCFB4, D_801517C0->ot, 12, D_80163C74);
    D_801FCFC4->scale.vx = D_801FCFC4->scale.vy = D_801FCFC4->scale.vz = 0xF00;
    ScaleMatrix(&D_801FCFC4->m, &D_801FCFC4->scale);
    SetRotMatrix(&D_801FCFC4->m);
    D_80163C74 = battle_draw_part(&D_801FCFB4, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98)
        t->frame++;
end:;
}

void vahamut0_column_ring_task(void)
{
    VahaFlash *t = (VahaFlash *)&D_80162978[D_8015169C];
    int f;

    if (!D_801FCFC8.model)
        D_801FCFC8.model = (int *)&vahamut0_models + vahamut0_models.offsets[1];
    if ((f = t->frame) < 10)
        D_801FCFC8.shade = 0;
    else if ((f -= 10) < 5)
        D_801FCFC8.shade = f * 0x1000 / 5;
    else {
        t->state = -1;
        goto end;
    }
    RotMatrixYXZ(&t->rot, &D_801FCFD8->m);
    D_801FCFD8->m.t[0] = t->pos.vx;
    D_801FCFD8->m.t[1] = t->pos.vy;
    D_801FCFD8->m.t[2] = t->pos.vz;
    f = vahamut0_ease(t->frame * 0x1000 / 15, -0x280);
    D_801FCFD8->scale.vx = D_801FCFD8->scale.vz = t->size * f >> 12;
    D_801FCFD8->scale.vy = 0x1000;
    ScaleMatrix(&D_801FCFD8->m, &D_801FCFD8->scale);
    CompMatrix(&vahamut0_frame_view, &D_801FCFD8->m, &D_801FCFD8->m);
    SetRotMatrix(&D_801FCFD8->m);
    SetTransMatrix(&D_801FCFD8->m);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&D_801FCFC8, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98)
        t->frame++;
end:;
}

/* Starts five of vahamut0_column_ring_task stacked up the column, each half the last's extra size. */
#ifdef NON_MATCHING
/* The game reloads D_80162978's address each time round the loop; this C hoists it into a saved register. */
void vahamut0_column_task(void)
{
    VahaTask *t = (VahaTask *)&D_80162978[D_8015169C];
    VahaFlash *c;
    int i, s, y;

    if (D_80062D98)
        return;
    for (i = 0, s = 0x6000, y = -5000; i < 5; i++, s >>= 1, y -= 2000) {
        c = (VahaFlash *)&D_80162978[battle_task_start(vahamut0_column_ring_task)];
        c->pos.vz = 0;
        c->pos.vx = 0;
        c->pos.vy = y;
        c->rot.vz = 0;
        c->rot.vx = 0;
        c->rot.vy = rand() & 0xFFF;
        c->size = s + 0x1000;
    }
    t->state = -1;
}
#else
INCLUDE_ASM("asm/magic/vahamut0/nonmatchings/vahamut0", vahamut0_column_task);
#endif

/* A rising streak of the pool: fades in over 10-15 frames, stretched with its age, rising at its speed. */
void vahamut0_streak(VahaRise *b)
{
    int f, z;

    if (!D_801FCFDC.model)
        D_801FCFDC.model = (int *)&vahamut0_models + vahamut0_models.offsets[2];
    if ((f = b->frame) < 10)
        D_801FCFDC.shade = 0;
    else if ((f -= 10) < 5)
        D_801FCFDC.shade = f * 0x1000 / 5;
    else {
        b->state = -1;
        goto end;
    }
    RotMatrixYXZ(&b->rot, D_801FD00C);
    D_801FD00C->t[0] = D_801FD00C->t[1] = D_801FD00C->t[2] = 0;
    CompMatrix(&vahamut0_frame_view, D_801FD00C, D_801FD00C);
    z = b->frame * 0x1000 / 15;
    D_801FCFEC.m[0][0] = D_801FCFEC.m[1][1] = 0x1000;
    D_801FCFEC.m[2][2] = z;
    D_801FCFEC.t[2] = b->y + 2000;
    CompMatrix(D_801FD00C, &D_801FCFEC, D_801FD00C);
    SetRotMatrix(D_801FD00C);
    SetTransMatrix(D_801FD00C);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&D_801FCFDC, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98) {
        b->frame++;
        b->y += b->speed;
    }
end:;
}

/* Throws streaks into the pool for 30 frames, 10 a frame dwindling to 2 (8.8 fixed point). */
void vahamut0_streaks_task(void)
{
    VahaTask *t = (VahaTask *)&D_80162978[D_8015169C];
    VahaRise *b;
    int n;

    if (D_80062D98)
        return;
    n = (-(t->frame * 0x1000 / 30 * 0x800) >> 12) + 0xA00;
    n += n * t->frame & 0xFF;
    while (n >= 0x100) {
        n -= 0x100;
        b = (VahaRise *)vahamut0_pool_add((void (*)(VahaBit *))vahamut0_streak);
        b->rot.vx = -rand() & 0x3FF;
        b->rot.vy = rand() & 0xFFF;
        b->rot.vz = 0;
        b->y = 0;
        b->speed = rand() % 200 + 800;
    }
    if (++t->frame >= 30)
        t->state = -1;
}

/* A glow of the pool: its flipbook's frame b->frame, at its place and size, till the flipbook ends. */
void vahamut0_glow(VahaFlash *b)
{
    vahamut0_place_scaled(&b->pos, b->size, 0);
    D_801FD010.frame = b->frame;
    D_80163C74 = vahamut0_draw_book_3d(&D_801FD010, (int)D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    b->frame++;
    if (b->frame >= D_801F064C[4])
        b->state = -1;
}

/* Throws glows into the pool for 30 frames on a widening ring, 10 a frame dwindling to 2 (8.8 fixed point). */
void vahamut0_glow_ring_task(void)
{
    VahaTask *t = (VahaTask *)&D_80162978[D_8015169C];
    VahaFlash *b;
    int k, n, r, a;

    if (D_80062D98)
        return;
    k = t->frame * 0x1000 / 30;
    n = (-(k * 0x800) >> 12) + 0xA00;
    n += n * t->frame & 0xFF;
    r = k * 10000 >> 12;
    while (n >= 0x100) {
        n -= 0x100;
        b = (VahaFlash *)vahamut0_pool_add((void (*)(VahaBit *))vahamut0_glow);
        a = rand() & 0xFFF;
        b->pos.vx = r * rsin(a) >> 12;
        b->pos.vy = 0;
        b->pos.vz = r * rcos(a) >> 12;
        b->size = rand() % 0x600 + 0x1000;
    }
    if (++t->frame >= 30)
        t->state = -1;
}

void vahamut0_orb_task(void)
{
    VahaFlash *t = (VahaFlash *)&D_80162978[D_8015169C];
    int f;

    if (!D_801FD01C.model) {
        D_801FD01C.model = (int *)&vahamut0_models + vahamut0_models.offsets[3];
        t->pos.vx = t->pos.vy = t->pos.vz = 0;
    }
    if ((f = t->frame) < 0)
        D_801FD03C.m[0][0] = 0x7000;
    else if (f < 15)
        D_801FD03C.m[0][0] = (-(f * 0x1000 / 15 * 0x7000) >> 12) + 0x7000;
    else {
        t->state = -1;
        goto end;
    }
    SetRotMatrix(&vahamut0_frame_view);
    SetTransMatrix(&vahamut0_frame_view);
    RotTrans(&t->pos, (VECTOR *)D_801FD03C.t, &D_801FD07C[10]);
    SetRotMatrix(&D_801FD03C);
    SetTransMatrix(&D_801FD03C);
    D_80163C74 = battle_draw_part(&D_801FD01C, D_801517C0->ot, 12, D_80163C74);
    SetRotMatrix(&D_801FD05C);
    D_80163C74 = battle_draw_part(&D_801FD02C, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98)
        t->frame++;
end:;
}

/* Turns the effect's frame of view by frame f of the camera's sweep: four 45-frame legs, eased. */
void vahamut0_camera_sweep(int f)
{
    int e;

    if (f < 45) {
        e = vahamut0_ease(f * 0x1000 / 45, -0x1FF);
        D_801FD080->rot.vx = 0;
        D_801FD080->rot.vy = e * 0x400 >> 12;
        D_801FD080->rot.vz = 0;
    } else if ((f -= 45) < 45) {
        e = vahamut0_ease(f * 0x1000 / 45, 0x2FF);
        D_801FD080->rot.vy = (e * 0x400 >> 12) + 0x400;
        D_801FD080->rot.vx = 0;
        D_801FD080->rot.vz = e * 0x200 >> 12;
    } else if ((f -= 45) < 45) {
        e = vahamut0_ease(f * 0x1000 / 45, -0x3FF);
        D_801FD080->rot.vx = e * 0x600 >> 12;
        D_801FD080->rot.vy = (e * 0x400 >> 12) + 0x800;
        D_801FD080->rot.vz = (-(e * 0x300) >> 12) + 0x200;
    } else {
        f -= 45;
        e = vahamut0_ease(f * 0x1000 / 45, 0x2FF);
        D_801FD080->rot.vx = (-(e * 0x600) >> 12) + 0x600;
        D_801FD080->rot.vy = (e * 0x400 >> 12) + 0xC00;
        D_801FD080->rot.vz = (e * 0x100 >> 12) - 0x100;
    }
    D_801FD080->rot.vz = 0;
    D_801FD080->rot.vx = 0;
    RotMatrixYXZ(&D_801FD080->rot, &D_801FD080->m);
    D_801FD080->m.t[0] = D_801FD080->m.t[1] = D_801FD080->m.t[2] = 0;
    CompMatrix(&D_801FD080->m, &vahamut0_frame_view, &vahamut0_frame_view);
}

/* The effect's script: sets the effect's frame of view each frame, and by the frame starts the scene's tasks, its
 * sounds, fades and texture loads, and in the end hits the targets. */
void vahamut0_script_task(void)
{
    VahaTask *t = (VahaTask *)&D_80162978[D_8015169C];
    VahaFlash *c;
    BattleHitRequest *h;
    int f, i;

    CompMatrix(&D_800FA63C.m, &vahamut0_frame, &vahamut0_frame_view);
    if (D_80062D98)
        return;
    if ((f = t->frame) < 5)
        ;
    else if ((f -= 5) < 30) {
        if (!f) {
            h = battle_new_hit_request(7);
            h->x10 = 7;
            h->dest = &vahamut0_models;
        }
        if (f == 28) {
            battle_wait_flag();
            battle_queue_load_image((RECT *)((int *)&vahamut0_models + vahamut0_models.offsets[0]),
                                    (int *)&vahamut0_models + vahamut0_models.offsets[0] + 2);
            battle_queue_load_image((RECT *)((int *)&vahamut0_models + vahamut0_models.offsets[1]),
                                    (int *)&vahamut0_models + vahamut0_models.offsets[1] + 2);
            battle_queue_load_image((RECT *)((int *)&vahamut0_models + vahamut0_models.offsets[2]),
                                    (int *)&vahamut0_models + vahamut0_models.offsets[2] + 2);
        }
        if (!f)
            battle_fade_in(25);
        if (f == 29) {
            D_800F8380 |= 7;
            for (i = 4; i < 10; i++) {
                vahamut0_saved_flags[i] = D_801518E4[i].flags25;
                D_801518E4[i].flags25 |= 2;
            }
        }
        if (!f)
            battle_sound(0x22, 0x40, 0x2A2, 0x2A3, 0x2A4);
    } else if ((f -= 30) < 20) {
        if (f == 5)
            battle_fade_out(15);
        if (!f) {
            c = (VahaFlash *)&D_80162978[battle_task_start(vahamut0_rings_task)];
            c->pos.vx = c->pos.vy = c->pos.vz = 0;
            c->rot.vx = c->rot.vy = c->rot.vz = 0;
            battle_task_start(vahamut0_big_task);
            battle_task_start(vahamut0_sky_task);
        }
    } else if ((f -= 20) < 180)
        vahamut0_camera_sweep(f);
    else if ((f -= 180) < 30) {
        if (!f)
            battle_task_start(vahamut0_pieces_task);
        if (f == 5)
            battle_sound(0x22, 0x40, 0x2A5, 0x2A6, 0x2A7);
    } else if ((f -= 30) < 15)
        ;
    else if ((f -= 15) < 10)
        ;
    else if ((f -= 10) < 15)
        ;
    else if ((f -= 15) < 20)
        ;
    else if ((f -= 20) < 20)
        ;
    else if ((f -= 20) < 20)
        ;
    else if ((f -= 20) < 30)
        ;
    else if ((f -= 30) < 30) {
        if (!f) {
            battle_task_start(vahamut0_shards_task);
            battle_task_start(vahamut0_swell_task);
        }
    } else if ((f -= 30) < 15)
        ;
    else if ((f -= 15) < 90) {
        if (!f) {
            battle_task_start(vahamut0_waves_task);
            battle_task_start(vahamut0_screen_flash_task);
            battle_task_start(vahamut0_flashes_task);
        }
        if (f == 75)
            battle_task_start(vahamut0_beam_task);
        if (!f)
            battle_sound(0x22, 0x40, 0x2A8, 0x2A9, 0x2AA);
    } else if ((f -= 90) < 55) {
        if (f == 15) {
            battle_task_start(vahamut0_halo_task);
            battle_task_start(vahamut0_halo2_task);
        }
        if (f == 35) {
            h = battle_new_hit_request(7);
            h->x10 = 8;
            h->dest = &D_801C167C;
        }
        if (f == 46)
            battle_fade_in(6);
        if (f == 52) {
            battle_wait_flag();
            battle_queue_tim((int *)&D_801C167C + D_801C167C.offsets[0], 0, 0, 0);
        }
    } else if ((f -= 55) < 70) {
        if (!f) {
            h = battle_new_hit_request(7);
            h->x10 = 9;
            h->dest = &vahamut0_models;
            battle_fade_out(6);
            battle_task_start(vahamut0_morph_task);
            battle_task_start(vahamut0_blackout_task);
            battle_task_start(vahamut0_pulse_task);
        }
        if (f == 25)
            battle_task_start(vahamut0_shell_task);
        if (f == 55) {
            battle_wait_flag();
            battle_queue_tim((int *)&vahamut0_models + vahamut0_models.offsets[0], 0, 0, 0);
        }
        if (f == 57) {
            h = battle_new_hit_request(7);
            h->x10 = 10;
            h->dest = &vahamut0_models;
        }
        if (f == 10)
            battle_sound(0x22, 0x40, 0x2AB, 0x2AC, 0x2AD);
    } else if ((f -= 70) < 10) {
        if (!f) {
            D_800F5B70 = D_800F5B71 = D_800F5B72 = 0;
            D_800F5B74 = 0;
            D_800F8380 &= 0xF8;
            battle_ease_start(0x1000, 10);
            for (i = 4; i < 10; i++)
                D_801518E4[i].flags25 = vahamut0_saved_flags[i];
        }
        if (!f) {
            battle_wait_flag();
            battle_queue_tim((int *)&vahamut0_models + vahamut0_models.offsets[4], 0, 0, 0);
        }
        if (f == 9)
            D_800F8380 |= 7;
    } else if ((f -= 10) < 90) {
        if (!f) {
            vahamut0_pool = (VahaBit *)((int *)&vahamut0_models + vahamut0_models.offsets[4]);
            vahamut0_pool_clear();
            battle_task_start(vahamut0_orb_task);
            battle_task_start(vahamut0_glow_ring_task);
            battle_task_start(vahamut0_pool_task);
        }
        if (f == 1) {
            battle_task_start(vahamut0_glare_task);
            battle_task_start(vahamut0_dome_task);
            battle_task_start(vahamut0_water_task);
            battle_task_start(vahamut0_column_task);
            battle_task_start(vahamut0_streaks_task);
        }
        if (f == 60)
            battle_fade_in(15);
        if (!f)
            battle_sound(0x22, 0x40, 0x2AE, 0x2AF, 0x2B0);
    } else {
        battle_fade_out(15);
        D_800F5B74 = 0;
        D_800F8380 &= 0xF8;
        for (i = 0; i < 10; i++)
            if (vahamut0_targets >> i & 1)
                battle_queue_target_hit(i);
        D_800F8380 = 0;
        t->state = -1;
    }
    t->frame++;
}

/* Moves the summon (actor 3) along its flight in the effect's frame: rising and turning in, swooping round, its
 * glow pulsing, then gone; requests its model's hits on the way. */
void vahamut0_flight_task(void)
{
    VahaTask *t = (VahaTask *)&D_80162978[D_8015169C];
    BattleModel *m = &D_801518E4[3];
    BattleHitRequest *h;
    int f, g, k;

    if (D_80062D98)
        return;
    if ((f = t->frame) < 264)
        ;
    else if ((f -= 264) < 25) {
        if (!f) {
            h = battle_new_hit_request(1);
            ApplyMatrixSV(&vahamut0_frame, &vahamut0_flight_place, &D_801FD090->v);
            h->x4 = D_801FD090->v.vx + vahamut0_frame.t[0];
            h->x6 = D_801FD090->v.vy + vahamut0_frame.t[1];
            h->x8 = D_801FD090->v.vz + vahamut0_frame.t[2];
            h->x10 = vahamut0_frame_turn.vy;
            D_801518E4[3].scale = 16;
        }
        D_801FD090->v.vy = 0x1000;
        D_801FD090->v.vx = D_801FD090->v.vz = 0;
        if (f >= 2) {
            RotMatrixYXZ(&D_801FD090->v, &D_801FD090->m);
            D_801FD090->v.vx = 40;
            D_801FD090->v.vy = -200;
            D_801FD090->v.vz = -360;
            ApplyMatrixSV(&D_801FD090->m, &D_801FD090->v, &D_801FD090->v);
            vahamut0_flight_place.vx += D_801FD090->v.vx;
            vahamut0_flight_place.vy += D_801FD090->v.vy;
            vahamut0_flight_place.vz += D_801FD090->v.vz;
        }
        k = f * 0x1000 / 25;
        D_801518E4[3].scale = (k * 0x1F0 >> 12) + 16;
    } else if ((f -= 25) < 55) {
        g = f;
        if (!f)
            D_801518E4[3].scale = 0x200;
        if (f < 15)
            vahamut0_ease(f * 0x1000 / 15, -0x1FF);
        else if ((f -= 15) < 20) {
            k = f * 0x1000 / 20;
            D_801518E4[3].node.rot.vy = vahamut0_frame_turn.vy + (-(k * 0x800) >> 12);
        }
        else {
            f -= 20;
            vahamut0_ease(f * 0x1000 / 20, 0x1FF);
            D_801518E4[3].node.rot.vy = vahamut0_frame_turn.vy - 0x800;
        }
        D_801FD090->v.vz = 0;
        D_801FD090->v.vx = 0;
        D_801FD090->v.vy = m->node.rot.vy - vahamut0_frame_turn.vy;
        RotMatrixYXZ(&D_801FD090->v, &D_801FD090->m);
        D_801FD090->v.vx = 40;
        D_801FD090->v.vy = -200;
        D_801FD090->v.vz = -360;
        ApplyMatrixSV(&D_801FD090->m, &D_801FD090->v, &D_801FD090->v);
        k = 0x1000 - vahamut0_ease(g * 0x1000 / 55, 0x2C0);
        vahamut0_flight_place.vx += D_801FD090->v.vx * k >> 12;
        vahamut0_flight_place.vy += D_801FD090->v.vy * k >> 12;
        vahamut0_flight_place.vz += D_801FD090->v.vz * k >> 12;
    } else if ((f -= 55) < 50) {
        if (!f) {
            vahamut0_flight_place.vy = -0x2616;
            vahamut0_flight_place.vz = -0x2904;
            vahamut0_flight_place.vx = 0;
            D_801518E4[3].scale = 0x1000;
        }
    } else if ((f -= 50) < 120) {
        if (!f) {
            D_801518E4[3].far[2] = D_801518E4[3].far[1] = D_801518E4[3].far[0] = 0xFF;
            D_801518E4[3].scale = 0x200;
        }
        D_801518E4[3].x14 = (rsin((f << 12) / 8) + 0x1000) / 2 * 0x400 >> 12;
        if (f == 45)
            D_801518E4[3].scale = 0x1000;
    } else if ((f -= 120) < 15) {
        if (!f)
            D_801518E4[3].x14 = 0;
    } else if ((f -= 15) < 35) {
        if (!f) {
            vahamut0_flight_place.vy = -0x2742;
            vahamut0_flight_place.vz = -0x299A;
            D_801518E4[3].node.rot.vx = 0x180;
            vahamut0_flight_place.vx = 0;
            D_801518E4[3].scale = 0x200;
        }
        if (f == 34) {
            battle_new_hit_request(2);
            t->state = -1;
        }
    }
    ApplyMatrixSV(&vahamut0_frame, &vahamut0_flight_place, &D_801FD090->v);
    m->node.pos.vx = D_801FD090->v.vx + vahamut0_frame.t[0];
    m->node.pos.vy = D_801FD090->v.vy + vahamut0_frame.t[1];
    m->node.pos.vz = D_801FD090->v.vz + vahamut0_frame.t[2];
    t->frame++;
}

/* The effect's start (vahamut0_start calls it with the targets and the attacker): faces the effect's frame away from
 * the attacker towards the targets, starts the two scene tasks and the camera script, and hides the stage. */
void vahamut0_begin(int targets, int attacker)
{
    SVECTOR mid;

    battle_queue_tim(&vahamut0_models, 0, 0, 0);
    vahamut0_targets = targets;
    battle_targets_middle(targets, &mid);
    if (mid.vz < D_801518E4[attacker].node.pos.vz)
        vahamut0_frame_turn.vy = 0x800;
    RotMatrixYXZ(&vahamut0_frame_turn, &vahamut0_frame);
    vahamut0_frame.t[2] = mid.vz;
    battle_task_start(vahamut0_script_task);
    battle_task_start(vahamut0_flight_task);
    rand();
    vahamut0_camera_start(vahamut0_camera_script, &vahamut0_frame, attacker);
    D_800F8380 |= 8;
}
