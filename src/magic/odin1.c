/* MAGIC/ODIN1.BIN, Odin (Steel Blade): read-only data to 0x801B0040, the code to 0x801B67C8, then its data (the
 * summon's model file at 0x801DD640, textures, sprites, camera scripts) to 0x801F2B1C, then bss. GCC 2.6.3, ASPSX 2.21
 * with --expand-div (its divides carry break checks), -G0. */

#include "magic.h"

/* A flipbook as battle_draw_sprite_set draws it (BATTLE.X's), its colour as bytes. */
typedef struct {
    unsigned char *data; /* the frames from +8; +4 their count */
    unsigned char r, g, b, code;
    unsigned short frame;
    unsigned short clut;
} OdinSpriteSet;

typedef struct {
    short state, frame;
} OdinTask;

/* The camera script's task: its words at pc. */
typedef struct {
    short state, frame;
    short pad4[4];
    short *pc;
    MATRIX *space; /* what the points are placed under, or none */
    short actor;   /* word 6's actor 0 */
} OdinCamera;

/* The eye or the point it looks at (odin1_eye, odin1_look), as the camera script drives it. */
typedef struct {
    short op;     /* the word running; 8 not driven */
    short frames; /* left of it */
    int dist, step; /* word 3: from the other point; word 5: the ease, 0-0x1000 */
    short actor, bone; /* hung on, -1 none */
    SVECTOR pos;
    SVECTOR base; /* word 4: the acceleration */
    SVECTOR vel;
    short curve; /* word 5's, as odin1_ease takes it */
    short pad2A;
} OdinCamPoint;

/* The camera's shake: back and forth along z by size, growing over in frames, holding, dying away over out. */
typedef struct {
    short state, frame;
    short size, in, hold, out;
} OdinShake;

/* A record of the file's own pool (20 bytes, 500 of them through odin1_pool; odin1_pool_add hands out the next, its
 * function called with it each frame), and of the rain (odin1_rain[360]): a streak or a spark. */
typedef struct {
    short state, frame; /* a spark's state is the frame its jets were on when thrown */
    SVECTOR pos;
    SVECTOR vel;
} OdinBit;

/* A streak's packet (a LINE_G2, its colours as words). */
typedef struct {
    unsigned int tag;
    unsigned int rgbc0;
    short x0, y0;
    unsigned int rgbc1;
    short x1, y1;
} OdinLine;

/* The scratchpad as a streak's drawing uses it. */
typedef struct {
    SVECTOR next;
    long pad8[8];
    long otz, p, flag;
} OdinStreakPad;

/* As the jets' aim uses it. */
typedef struct {
    SVECTOR v;
    MATRIX m;
} OdinJetAim;

/* A jet of sparks: its heading (turning a little each frame), its speed, frames to its next turn. */
typedef struct {
    SVECTOR rot;
    short speed;
    short wait;
} OdinJet;

/* A model part's polygons, after its vertices: textured triangles and quads, gouraud triangles and quads (alex.c's).
 * Vertices are byte offsets into the part's vertices. */
typedef struct {
    short v[3];
    unsigned char grey, pad7;
    unsigned int uv0; /* and the CLUT */
    unsigned short uv1, uv2;
} OdinFT3;

typedef struct {
    short v[4];
    unsigned int uv0;
    unsigned short uv1, uv2, uv3;
    unsigned char grey, pad13;
} OdinFT4;

typedef struct {
    short v[3], pad6;
    unsigned int rgb[3];
} OdinG3;

typedef struct {
    short v[4];
    unsigned int rgb[4];
} OdinG4;

/* A gouraud polygon's packet: subtracted from what's drawn (mode 0x40 set before it, 0x20 after). */
typedef struct {
    POLY_G3 poly;
    DR_MODE after, before;
} OdinG3Packet;

typedef struct {
    POLY_G4 poly;
    DR_MODE after, before;
} OdinG4Packet;

/* A flipbook frame's sprite (20 bytes): its corner's offset, texture corner, page and CLUT, size. */
typedef struct {
    short pad0[2];
    short x, y;
    unsigned char u, pad9;
    unsigned char v, padB;
    unsigned short tpage, clut;
    unsigned short w, h; /* the low byte the size on screen, the high (signed) the size in the texture */
} OdinSpriteFrame;

/* The scratchpad as the sprite drawers use it (odin1_sprite_pad, odin1_stretch_pad): the point(s) on screen, their depth, and
 * the screen's distance over it. */
typedef struct {
    unsigned short x, y;
    long otz, dp, flag, scale;
} OdinSpritePad;
typedef struct {
    unsigned short x0, y0, x1, y1;
    long otz, dp, flag, scale;
} OdinStretchPad;

/* What the sparks' starts are worked out in (the scratchpad, through odin1_aim and odin1_throw_aim). */
typedef struct {
    SVECTOR v;
    VECTOR out;
    MATRIX m;
} OdinAim;

/* A part's place, scale and screen depth (through odin1_quad_place and odin1_tri_place). */
typedef struct {
    MATRIX m;
    VECTOR scale;
    long otz, p, flag;
} OdinPlace;

/* A model or polygon at pos, turned by rot, scaled; state is a start offset added to frame for its end. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR rot;
    short scale;
    short size; /* the triangle's half length */
} OdinPart;

/* A sprite flying at d. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short dx, dy, dz;
    short pad12;
    short scale;
} OdinSprite;

/* Eases the projection's distance from from to to over frames. */
typedef struct {
    short state, frame;
    short from, to, frames;
} OdinZoom;

/* The flashes' task: state the next flash in odin1_flash_frames. */
typedef struct {
    short next, frame;
} OdinFlashes;

typedef struct {
    unsigned char r, g, b, code;
} OdinRGB;

/* The sword: at Odin's hand, then swung out along d. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short dx, dy, dz;
} OdinSword;

/* The sword's trail and place (the scratchpad, through odin1_trail). */
typedef struct {
    SVECTOR rot;
    VECTOR v; /* the scale, or a point turned */
    MATRIX m;
    long otz, p, flag;
} OdinTrail;

/* The timeline: pos the first target's hit bone. */
typedef struct {
    short state, frame;
    SVECTOR pos;
} OdinTimeline;

/* A task the timeline starts, seen as the kind it starts. */
typedef union {
    OdinPart part;
    OdinSprite sprite;
    OdinFlashes flashes;
} OdinKid;

/* The drawers' GTE steps (alex.c's), one asm statement per register move as the game's code has them. */
#undef gte_ldv0
#ifdef NATIVE
unsigned int gte_read_ctrl(int reg);
#define gte_ldv0(r0) (gte_write(0, ((unsigned int *)(r0))[0]), gte_write(1, ((unsigned int *)(r0))[1]))
#define gte_rtps() gte_cmd(0x180001)
#define gte_stflg(p) (*(long *)(p) = gte_read_ctrl(31))
#define gte_stdp(p) (*(long *)(p) = gte_read(8))
#define gte_stsxy(p) (*(unsigned int *)(p) = gte_read(14))
#define gte_stszotz(p) (*(long *)(p) = (int)gte_read(19) >> 2)
#define gte_ldv3(r0, r1, r2)                                                                                           \
    (gte_write(0, ((unsigned int *)(r0))[0]), gte_write(1, ((unsigned int *)(r0))[1]),                                 \
     gte_write(2, ((unsigned int *)(r1))[0]), gte_write(3, ((unsigned int *)(r1))[1]),                                 \
     gte_write(4, ((unsigned int *)(r2))[0]), gte_write(5, ((unsigned int *)(r2))[1]))
#define gte_rtpt() gte_cmd(0x280030)
#define gte_nclip() gte_cmd(0x1400006)
#define gte_avsz3() gte_cmd(0x158002D)
#define gte_avsz4() gte_cmd(0x168002E)
#define gte_dpcs() gte_cmd(0x780010)
#define gte_dpct() gte_cmd(0xF8002A)
#define gte_stopz(p) (*(long *)(p) = gte_read(24))
#define gte_stotz(p) (*(long *)(p) = gte_read(7))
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
#define gte_nclip() __asm__ volatile("nop\nnop\n.word 0x4B400006")
#define gte_avsz3() __asm__ volatile("nop\nnop\n.word 0x4B58002D")
#define gte_avsz4() __asm__ volatile("nop\nnop\n.word 0x4B68002E")
#define gte_dpcs() __asm__ volatile("nop\nnop\n.word 0x4A780010")
#define gte_dpct() __asm__ volatile("nop\nnop\n.word 0x4AF8002A")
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
#define gte_mv12(v) __asm__ volatile("move $12, %0" : : "r"(v) : "$12", "$13", "$14", "$15")
#define gte_ldv0(r0)                                                                                                   \
    {                                                                                                                  \
        gte_mv12(r0);                                                                                                  \
        __asm__ volatile("lwc2 $0, 0($12)\nlwc2 $1, 4($12)" : : : "memory");                                           \
    }
#define gte_rtps() __asm__ volatile("nop\nnop\n.word 0x4A180001")
#define gte_stflg(p)                                                                                                   \
    {                                                                                                                  \
        gte_mv12(p);                                                                                                   \
        __asm__ volatile("cfc2 $13, $31\nnop\nsw $13, 0($12)" : : : "$13", "memory");                                  \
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
#define gte_stszotz(p)                                                                                                 \
    {                                                                                                                  \
        gte_mv12(p);                                                                                                   \
        __asm__ volatile("mfc2 $13, $19\nnop\nsra $13, $13, 2\nsw $13, 0($12)" : : : "$13", "memory");                 \
    }
#endif

VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
int VectorNormal(VECTOR *v0, VECTOR *v1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int rsin(int a);
long RotTransPers3(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, long *sxy0, long *sxy1, long *sxy2, long *p, long *flag);
void AddPrim(void *ot, void *p);
POLY_FT4 *battle_draw_sprite_set(OdinSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_add_draw_mode(void *ot, unsigned short tpage);
long ReadGeomScreen(void);
void func_80044A68(void *p, int dfe, int dtd, int tpage, RECT *tw); /* SetDrawMode */
int SquareRoot0(int a);
int VectorNormalS(VECTOR *v0, SVECTOR *v1);
VECTOR *ApplyRotMatrix(SVECTOR *v0, VECTOR *v1);

extern BattleVec D_80158D00, D_801031E8; /* the camera's eye and the point it looks at */

extern unsigned char odin1_model[]; /* the summon's model file */
extern unsigned char odin1_spark_book[]; /* the sparks' flipbook: +4 its frames */
extern OdinSpritePad *odin1_sprite_pad;
extern OdinStretchPad *odin1_stretch_pad;
extern OdinBit *odin1_pool;        /* the pool's records */
extern MATRIX odin1_sprite_m;          /* a sprite's, set by odin1_sprite_matrix */
extern OdinStreakPad *odin1_streak_pad;
extern int odin1_rain_next;            /* the next record of the rain */
extern OdinSpriteSet odin1_jet_spark_set;  /* the sparks */
extern MATRIX odin1_jet_spark_m;         /* a spark's */
extern OdinJetAim *odin1_jet_aim;
extern int odin1_jet_heading; /* the jets' last heading */
extern OdinCamPoint odin1_eye, odin1_look;   /* the eye, the point it looks at */
extern OdinCamPoint *odin1_cam_point, *odin1_cam_other; /* the one a word drives, the other */
extern OdinJet odin1_jets[15];
extern MATRIX odin1_camera_m;  /* the camera's, set for the frame */
extern short odin1_script_vars[]; /* the camera script's variables, from 1 */
extern void (*odin1_pool_fns[500])(OdinBit *b); /* the pool's functions */
extern OdinBit odin1_rain[360];             /* the rain */

MATRIX *TransposeMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
void RotMatrixY(int a, MATRIX *m);
long RotAverage4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                 long *p, long *flag);
int rcos(int a);
void CatPrim(void *p0, void *p1);
MATRIX *battle_place_scaled(SVECTOR *pos, short scale, int dist);
void battle_matrix_relative(MATRIX *a, MATRIX *b, MATRIX *out);
BattleHitRequest *battle_new_hit_request(int kind);
void battle_ease_start(int to, int n);
void battle_queue_tim(void *tim, short page, short x, short y);

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the stage's fade colour */
extern short D_800F5B74;                                 /* and how far it fades */
extern short D_80162084; /* the projection's distance */
extern unsigned char D_800F8380;

extern unsigned char odin1_tim[]; /* the texture (a TIM) */
extern SVECTOR odin1_turn;         /* Odin's turn */
extern MATRIX odin1_place;          /* and place */
extern short odin1_script0[], odin1_script1[]; /* the two camera scripts */
extern BattleDraw odin1_sword_draw0, odin1_sword_draw1; /* the sword */
extern MATRIX odin1_sword_m;                 /* its place */
extern MATRIX odin1_sword_offset;
extern SVECTOR odin1_trail_ends[2]; /* the trail's ends on the sword */
extern int odin1_trail_buffer;        /* which of the trail's points are this frame's */
extern int odin1_trail_live;        /* set once last frame's points are there */
extern OdinTrail *odin1_trail;
extern SVECTOR odin1_hit_point;    /* the hit's place before Odin's turn */
extern SVECTOR *odin1_hit_out;
extern SVECTOR odin1_model_places[4]; /* the four models' places */
extern short odin1_model_scales[4];   /* and scales */
extern int odin1_quad_turn;        /* the last quad's turn */
extern SVECTOR odin1_trail_points[2][2]; /* the trail's points, two frames' */
extern int odin1_target;           /* the first target */

extern int odin1_blade0_part[], odin1_blade1_part[];     /* the two blades' model parts */
extern SVECTOR odin1_blade0_keys[], odin1_blade1_keys[]; /* their morph keys */
extern unsigned char odin1_sprite_book[]; /* the sprites' flipbook */
extern OdinSpriteSet odin1_spark_set;         /* a spark */
extern MATRIX odin1_spark_m;
extern OdinAim *odin1_aim;
extern OdinSpriteSet odin1_thrown_set; /* a spark thrown */
extern MATRIX odin1_thrown_m;
extern OdinAim *odin1_throw_aim;
extern BattleDraw odin1_blade0_draw, odin1_blade1_draw; /* the two blades */
extern MATRIX odin1_blade0_turn, odin1_blade1_turn;     /* and their turns */
extern TILE odin1_tint_tiles[2];                /* the screen's tint, a buffer each frame */
extern OdinRGB odin1_tint_rgb;
extern int odin1_tint_buffer;
extern BattleDraw odin1_rising_draw;
extern BattleDraw odin1_pulse_draw;
extern MATRIX odin1_pulse_m;
extern BattleDraw odin1_top_draw;
extern BattleDraw odin1_grow_draw;
extern MATRIX odin1_grow_m;
extern MATRIX *odin1_grow_out;
extern SVECTOR odin1_quad_corners[4]; /* the quad's corners */
extern OdinPlace *odin1_quad_place;
extern SVECTOR odin1_tri_corners[3]; /* the triangle's corners */
extern OdinPlace *odin1_tri_place;
extern OdinSpriteSet odin1_sprite_set;
extern short odin1_flash_frames[8];  /* the flashes' frames, -1 ends */
extern TILE odin1_flash_tiles[2];   /* the flash, a buffer each frame */
extern int odin1_flash_buffer;       /* which */
extern int odin1_flash_level;       /* the flash's brightness, 0xFFFF to 0 */
extern POLY_G4 odin1_grid[4][16];
extern SVECTOR odin1_blade0_delta[], odin1_blade1_delta[]; /* the blades' vertices less the keys' */
extern int odin1_quad_roll; /* the quads' roll */
extern int odin1_blade_morph; /* the blades' morph */

unsigned int *odin1_draw_part(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p);
int odin1_ease(int x, int curve);
void odin1_camera_task(void);
void odin1_streak(OdinBit *b);
void odin1_pool_task(void);
void odin1_shake_task(void);
void odin1_jet_spark(OdinBit *b);
void odin1_begin(int targets, int attacker);
unsigned char *odin1_start(int targets, int attacker)
{
    odin1_begin(targets, attacker);
    return odin1_model;
}

/* A morph's deltas: the part's vertices less the key's. */
void odin1_morph_delta(int *part, SVECTOR *key, SVECTOR *out)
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

/* Morphs the part's vertices from key + delta (t 0) to key (t 0x1000). */
void odin1_morph(int *part, SVECTOR *key, SVECTOR *delta, int t)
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

#ifdef NON_MATCHING
/* Registers throughout (as alex_draw_part): the game keeps the packet in a3 through the textured lists and spills
 * fewer locals (a frame of 0xB0, this C 0xB8). */
/* Draws a model part (BattleDraw, as battle_draw_part takes it) into ot, each polygon at its average depth >> (14 -
 * depth): its textured triangles and quads as alex_draw_part, then its gouraud triangles and quads subtracted from
 * what's drawn under them. */
unsigned int *odin1_draw_part(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p)
{
    long flag, opz, otz;
    short c;
    unsigned char *verts;
    union {
        short *s;
        OdinFT3 *ft3;
        OdinFT4 *ft4;
        OdinG3 *g3;
        OdinG4 *g4;
    } at;
    SVECTOR *v0, *v1, *v2;
    OdinG3Packet *g3;
    OdinG4Packet *g4;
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
            c = at.ft3->grey | at.ft3->grey << 8;
            if (d->shade) {
                gte_ldrgb(&c);
                gte_lddp(d->shade);
                gte_dpcs();
                gte_strgb(&((POLY_FT3 *)p)->r0);
                ((POLY_FT3 *)p)->code = 0x24;
            } else {
                *(int *)&((POLY_FT3 *)p)->r0 = c;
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
        gte_ldv0(verts + at.ft4->v[3]);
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
            c = at.ft4->grey << 8 | at.ft4->grey;
            if (d->shade) {
                gte_ldrgb(&c);
                gte_lddp(d->shade);
                gte_dpcs();
                gte_strgb(&((POLY_FT4 *)p)->r0);
                ((POLY_FT4 *)p)->code = 0x2C;
            } else {
                *(int *)&((POLY_FT4 *)p)->r0 = c;
            }
        } else {
            c = (unsigned char)d->shade;
            *(unsigned int *)&((POLY_FT4 *)p)->r0 = c << 16 | c << 8 | 0x2C000000 | c;
        }
        if (d->flags & 8)
            ((POLY_FT4 *)p)->code |= 2;
        p = (unsigned int *)((POLY_FT4 *)p + 1);
    }

    g3 = (OdinG3Packet *)p;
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
        gte_avsz3();
        g3->poly.tag = 0x06000000;
        gte_stotz(&otz);
        gte_stsxy3(&g3->poly.x0, &g3->poly.x1, &g3->poly.x2);
        if (d->shade) {
            gte_ldrgb3(&at.g3->rgb[0], &at.g3->rgb[1], &at.g3->rgb[2]);
            gte_lddp(d->shade);
            gte_dpct();
            gte_strgb3(&g3->poly.r0, &g3->poly.r1, &g3->poly.r2);
            g3->poly.code = 0x30;
        } else {
            *(unsigned int *)&g3->poly.r0 = at.g3->rgb[0];
            *(unsigned int *)&g3->poly.r1 = at.g3->rgb[1];
            *(unsigned int *)&g3->poly.r2 = at.g3->rgb[2];
        }
        if (d->flags & 8)
            g3->poly.code |= 2;
        func_80044A68(&g3->after, 0, 1, 0x20, 0);
        AddPrim(ot + (otz >> (14 - depth)), &g3->after);
        addPrim(ot + (otz >> (14 - depth)), &g3->poly);
        func_80044A68(&g3->before, 0, 1, 0x40, 0);
        AddPrim(ot + (otz >> (14 - depth)), &g3->before);
        g3++;
    }

    g4 = (OdinG4Packet *)g3;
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
        gte_stsxy3(&g4->poly.x0, &g4->poly.x1, &g4->poly.x2);
        gte_ldv0(verts + at.g4->v[3]);
        gte_rtps();
        gte_stsxy(&g4->poly.x3);
        gte_avsz4();
        gte_stotz(&otz);
        g4->poly.tag = 0x08000000;
        if (d->shade) {
            gte_ldrgb3(&at.g4->rgb[0], &at.g4->rgb[1], &at.g4->rgb[2]);
            gte_lddp(d->shade);
            gte_dpct();
            gte_strgb3(&g4->poly.r0, &g4->poly.r1, &g4->poly.r2);
            gte_ldrgb(&at.g4->rgb[3]);
            gte_lddp(d->shade);
            gte_dpcs();
            gte_strgb(&g4->poly.r3);
            g4->poly.code = 0x38;
        } else {
            *(unsigned int *)&g4->poly.r0 = at.g4->rgb[0];
            *(unsigned int *)&g4->poly.r1 = at.g4->rgb[1];
            *(unsigned int *)&g4->poly.r2 = at.g4->rgb[2];
            *(unsigned int *)&g4->poly.r3 = at.g4->rgb[3];
        }
        if (d->flags & 8)
            g4->poly.code |= 2;
        func_80044A68(&g4->after, 0, 1, 0x20, 0);
        AddPrim(ot + (otz >> (14 - depth)), &g4->after);
        addPrim(ot + (otz >> (14 - depth)), &g4->poly);
        func_80044A68(&g4->before, 0, 1, 0x40, 0);
        AddPrim(ot + (otz >> (14 - depth)), &g4->before);
        g4++;
    }
    return (unsigned int *)g4;
}
#else
INCLUDE_ASM("asm/magic/odin1/nonmatchings/odin1", odin1_draw_part);
#endif

/* Draws frame set->frame of a flipbook at pos, its size by the distance and scale (0x1000 whole), into ot at its
 * depth >> (14 - depth). */
POLY_FT4 *odin1_draw_sprite(SVECTOR *pos, int scale, OdinSpriteSet *set, unsigned int *ot, int depth, POLY_FT4 *p)
{
    unsigned char *f;
    OdinSpriteFrame *s;
    int i, n, x, y;
    unsigned char u;
    short w, h;
    POLY_FT4 *q;
    long unused[4]; /* the game's frame has these 16 bytes, which nothing touches */

    gte_ldv0(pos);
    gte_rtps();
    gte_stsxy(&odin1_sprite_pad->x);
    gte_stdp(&odin1_sprite_pad->dp);
    gte_stflg(&odin1_sprite_pad->flag);
    gte_stszotz(&odin1_sprite_pad->otz);
    if (odin1_sprite_pad->flag & 0x60000)
        return p;
    odin1_sprite_pad->scale = (ReadGeomScreen() << 10) / odin1_sprite_pad->otz;
    q = p;
    f = set->data + 8;
    for (i = 0; i < set->frame; i++)
        f += ((short *)f)[1] * 20 + 4;
    n = ((short *)f)[1];
    f += 4;
    for (i = 0; i < n; i++, q++, f += sizeof(OdinSpriteFrame)) {
        s = (OdinSpriteFrame *)f;
        q->tag = 0x09000000;
        *(unsigned int *)&q->r0 = *(unsigned int *)&set->r;
        q->clut = s->clut;
        q->tpage = s->tpage;
        x = odin1_sprite_pad->x + ((s->x * odin1_sprite_pad->scale >> 9) * scale >> 12);
        w = s->w;
        h = s->h;
        q->x0 = q->x2 = x;
        q->x1 = q->x3 = x + (((w & 0xFF) * odin1_sprite_pad->scale >> 9) * scale >> 12);
        y = odin1_sprite_pad->y + ((s->y * odin1_sprite_pad->scale >> 9) * scale >> 12);
        q->y0 = q->y1 = y;
        q->y2 = q->y3 = y + (((h & 0xFF) * odin1_sprite_pad->scale >> 9) * scale >> 12);
        u = s->u;
        q->u0 = q->u2 = u;
        q->u1 = q->u3 = u + (w >> 8);
        u = s->v;
        q->v0 = q->v1 = u;
        q->v2 = q->v3 = u + (h >> 8);
        addPrim(ot + (odin1_sprite_pad->otz >> (14 - depth)), q);
    }
    return q;
}

/* As odin1_draw_sprite, the sprite stretched from p0 (its left side) to p1 (its right). */
POLY_FT4 *odin1_draw_stretched_sprite(SVECTOR *p0, SVECTOR *p1, int scale, OdinSpriteSet *set, unsigned int *ot, int depth,
                        POLY_FT4 *p)
{
    unsigned char *f;
    OdinSpriteFrame *s;
    int i, n, y;
    unsigned char u;
    short w, h;
    POLY_FT4 *q;
    long unused[4]; /* the game's frame has these 16 bytes, which nothing touches */

    gte_ldv0(p0);
    gte_rtps();
    gte_stsxy(&odin1_stretch_pad->x0);
    gte_stdp(&odin1_stretch_pad->dp);
    gte_stflg(&odin1_stretch_pad->flag);
    gte_stszotz(&odin1_stretch_pad->otz);
    if (odin1_stretch_pad->flag & 0x60000)
        return p;
    gte_ldv0(p1);
    gte_rtps();
    gte_stsxy(&odin1_stretch_pad->x1);
    gte_stdp(&odin1_stretch_pad->dp);
    gte_stflg(&odin1_stretch_pad->flag);
    gte_stszotz(&odin1_stretch_pad->otz);
    if (odin1_stretch_pad->flag & 0x60000)
        return p;
    odin1_stretch_pad->scale = (ReadGeomScreen() << 10) / odin1_stretch_pad->otz;
    q = p;
    f = set->data + 8;
    for (i = 0; i < set->frame; i++)
        f += ((short *)f)[1] * 20 + 4;
    n = ((short *)f)[1];
    f += 4;
    for (i = 0; i < n; i++, q++, f += sizeof(OdinSpriteFrame)) {
        s = (OdinSpriteFrame *)f;
        q->tag = 0x09000000;
        *(unsigned int *)&q->r0 = *(unsigned int *)&set->r;
        q->clut = s->clut;
        q->tpage = s->tpage;
        w = s->w;
        h = s->h;
        q->x0 = q->x2 = odin1_stretch_pad->x0 + ((s->x * odin1_stretch_pad->scale >> 9) * scale >> 12);
        q->x1 = q->x3 = odin1_stretch_pad->x1 + (((s->x + (w & 0xFF)) * odin1_stretch_pad->scale >> 9) * scale >> 12);
        q->y0 = y = odin1_stretch_pad->y0 + ((s->y * odin1_stretch_pad->scale >> 9) * scale >> 12);
        q->y2 = y += (((h & 0xFF) * odin1_stretch_pad->scale >> 9) * scale >> 12);
        q->y1 = y = odin1_stretch_pad->y1 + ((s->y * odin1_stretch_pad->scale >> 9) * scale >> 12);
        q->y3 = y += (((h & 0xFF) * odin1_stretch_pad->scale >> 9) * scale >> 12);
        u = s->u;
        q->u0 = q->u2 = u;
        q->u1 = q->u3 = u + (w >> 8);
        u = s->v;
        q->v0 = q->v1 = u;
        q->v2 = q->v3 = u + (h >> 8);
        addPrim(ot + (odin1_stretch_pad->otz >> (14 - depth)), q);
    }
    return q;
}

/* The script's next word: below zero, one of the variables. */
int odin1_script_word(short **pc)
{
    int v = *(*pc)++;

    if (v < 0)
        v = odin1_script_vars[-v];
    return v;
}

#ifdef NON_MATCHING
/* One register: the game keeps x in a0 for 0x1000 - x, this C its copy in s3 (as catastro_ease). */
/* Eases x (0-0x1000) along a curve: the high byte how many times through a quarter sine (negative: from the other
 * end), the low byte how much of that to take over x itself. */
int odin1_ease(int x, int curve)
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
    return (x * n + x0 * (0x100 - n)) >> 8;
}
#else
INCLUDE_ASM("asm/magic/odin1/nonmatchings/odin1", odin1_ease);
#endif

/* Runs the summon's camera script (alex_camera_task's, word 5 easing along odin1_ease's curve): the eye and the
 * point it looks at each follow their own words (bit 0x40 picks the eye), each word lasting its frames; with a frame
 * of reference both are placed under it, else taken as they are. Words: 0/8 wait, 1 place, 2 glide, 3 swing about the
 * other point, 4 accelerate, 5 ease, 6 hang on an actor's bone, 7 let go. Holds still while the battle is paused. */
void odin1_camera_task(void)
{
    OdinCamera *t = (OdinCamera *)&D_80162978[D_8015169C];
    SVECTOR *d = (SVECTOR *)0x1F800000;
    SVECTOR *p = (SVECTOR *)0x1F800008;
    VECTOR *v = (VECTOR *)0x1F800010;
    long unused[64]; /* the game's frame has these 256 bytes, which nothing touches */
    long flag;
    unsigned short op;
    int i, k;
    OdinCamPoint *c;

    if (D_80062D98)
        goto place;
    if (!t->frame) {
        odin1_look.actor = odin1_eye.actor = -1;
        odin1_eye.frames = 0;
        odin1_look.frames = 0;
        t->frame = 1;
    }
    while (!odin1_eye.frames || !odin1_look.frames) {
        op = *t->pc++;
        if (op & 0x40) {
            odin1_cam_point = &odin1_eye;
            odin1_cam_other = &odin1_look;
        } else {
            odin1_cam_point = &odin1_look;
            odin1_cam_other = &odin1_eye;
        }
        odin1_cam_point->op = op & 0xFF3F;
        switch ((short)(op & 0xFF3F)) {
        case 1:
            odin1_cam_point->pos.vx = *t->pc++;
            odin1_cam_point->pos.vy = *t->pc++;
            odin1_cam_point->pos.vz = *t->pc++;
            break;
        case 2:
            odin1_cam_point->frames = odin1_script_word(&t->pc);
            odin1_cam_point->vel.vx = (*t->pc++ - odin1_cam_point->pos.vx) / odin1_cam_point->frames;
            odin1_cam_point->vel.vy = (*t->pc++ - odin1_cam_point->pos.vy) / odin1_cam_point->frames;
            odin1_cam_point->vel.vz = (*t->pc++ - odin1_cam_point->pos.vz) / odin1_cam_point->frames;
            break;
        case 3:
            d->vx = odin1_cam_other->pos.vx - odin1_cam_point->pos.vx;
            d->vy = odin1_cam_other->pos.vy - odin1_cam_point->pos.vy;
            d->vz = odin1_cam_other->pos.vz - odin1_cam_point->pos.vz;
            odin1_cam_point->dist = SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz);
            odin1_cam_point->base = odin1_cam_point->pos;
            odin1_cam_point->frames = odin1_script_word(&t->pc);
            d->vx = *t->pc++;
            d->vy = *t->pc++;
            d->vz = *t->pc++;
            odin1_cam_point->vel.vx = (d->vx - odin1_cam_point->pos.vx) / odin1_cam_point->frames;
            odin1_cam_point->vel.vy = (d->vy - odin1_cam_point->pos.vy) / odin1_cam_point->frames;
            odin1_cam_point->vel.vz = (d->vz - odin1_cam_point->pos.vz) / odin1_cam_point->frames;
            if (odin1_cam_other->op == 2) {
                p->vx = odin1_cam_other->pos.vx + odin1_cam_other->vel.vx * odin1_cam_other->frames;
                p->vy = odin1_cam_other->pos.vy + odin1_cam_other->vel.vy * odin1_cam_other->frames;
                p->vz = odin1_cam_other->pos.vz + odin1_cam_other->vel.vz * odin1_cam_other->frames;
            } else {
                p->vx = odin1_cam_other->pos.vx;
                p->vy = odin1_cam_other->pos.vy;
                p->vz = odin1_cam_other->pos.vz;
            }
            d->vx -= p->vx;
            d->vy -= p->vy;
            d->vz -= p->vz;
            odin1_cam_point->step = (SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz) - odin1_cam_point->dist) /
                               odin1_cam_point->frames;
            break;
        case 4:
            odin1_cam_point->frames = odin1_script_word(&t->pc);
            d->vx = *t->pc++ - odin1_cam_point->pos.vx;
            d->vy = *t->pc++ - odin1_cam_point->pos.vy;
            d->vz = *t->pc++ - odin1_cam_point->pos.vz;
            odin1_cam_point->base.vx = (d->vx - odin1_cam_point->vel.vx * odin1_cam_point->frames) * 2 /
                                  (odin1_cam_point->frames * odin1_cam_point->frames);
            odin1_cam_point->base.vy = (d->vy - odin1_cam_point->vel.vy * odin1_cam_point->frames) * 2 /
                                  (odin1_cam_point->frames * odin1_cam_point->frames);
            odin1_cam_point->base.vz = (d->vz - odin1_cam_point->vel.vz * odin1_cam_point->frames) * 2 /
                                  (odin1_cam_point->frames * odin1_cam_point->frames);
            break;
        case 5:
            odin1_cam_point->frames = odin1_script_word(&t->pc);
            odin1_cam_point->curve = *t->pc++;
            odin1_cam_point->dist = 0;
            odin1_cam_point->base.vx = odin1_cam_point->pos.vx;
            odin1_cam_point->base.vy = odin1_cam_point->pos.vy;
            odin1_cam_point->base.vz = odin1_cam_point->pos.vz;
            odin1_cam_point->step = 0x1000 / odin1_cam_point->frames;
            odin1_cam_point->vel.vx = *t->pc++ - odin1_cam_point->pos.vx;
            odin1_cam_point->vel.vy = *t->pc++ - odin1_cam_point->pos.vy;
            odin1_cam_point->vel.vz = *t->pc++ - odin1_cam_point->pos.vz;
            break;
        case 6:
            if (!(odin1_cam_point->actor = *t->pc++))
                odin1_cam_point->actor = t->actor;
            odin1_cam_point->bone = *t->pc++;
            break;
        case 7:
            odin1_cam_point->actor = -1;
            break;
        case 0:
        case 8:
            odin1_cam_point->frames = odin1_script_word(&t->pc);
            break;
        default:
            t->state = -1;
            return;
        }
    }
    odin1_cam_point = &odin1_eye;
    odin1_cam_other = &odin1_look;
    for (i = 0; i < 2; i++) {
        switch (odin1_cam_point->op) {
        case 4:
            odin1_cam_point->vel.vx += odin1_cam_point->base.vx;
            odin1_cam_point->vel.vy += odin1_cam_point->base.vy;
            odin1_cam_point->vel.vz += odin1_cam_point->base.vz;
        case 2:
            odin1_cam_point->pos.vx += odin1_cam_point->vel.vx;
            odin1_cam_point->pos.vy += odin1_cam_point->vel.vy;
            odin1_cam_point->pos.vz += odin1_cam_point->vel.vz;
            break;
        case 3:
            odin1_cam_point->base.vx += odin1_cam_point->vel.vx;
            odin1_cam_point->base.vy += odin1_cam_point->vel.vy;
            odin1_cam_point->base.vz += odin1_cam_point->vel.vz;
            odin1_cam_point->dist += odin1_cam_point->step;
            v->vx = odin1_cam_other->pos.vx - odin1_cam_point->base.vx;
            v->vy = odin1_cam_other->pos.vy - odin1_cam_point->base.vy;
            v->vz = odin1_cam_other->pos.vz - odin1_cam_point->base.vz;
            VectorNormalS(v, d);
            odin1_cam_point->pos.vx = odin1_cam_other->pos.vx - (d->vx * odin1_cam_point->dist >> 12);
            odin1_cam_point->pos.vy = odin1_cam_other->pos.vy - (d->vy * odin1_cam_point->dist >> 12);
            odin1_cam_point->pos.vz = odin1_cam_other->pos.vz - (d->vz * odin1_cam_point->dist >> 12);
            break;
        case 5:
            k = odin1_ease(odin1_cam_point->dist += odin1_cam_point->step, odin1_cam_point->curve);
            odin1_cam_point->pos.vx = odin1_cam_point->base.vx + (odin1_cam_point->vel.vx * k >> 12);
            odin1_cam_point->pos.vy = odin1_cam_point->base.vy + (odin1_cam_point->vel.vy * k >> 12);
            odin1_cam_point->pos.vz = odin1_cam_point->base.vz + (odin1_cam_point->vel.vz * k >> 12);
            break;
        case 0:
        case 1:
            break;
        }
        c = odin1_cam_point;
        odin1_cam_point = &odin1_look;
        odin1_cam_other = &odin1_eye;
        c->frames--;
    }
place:
    i = 0; /* a dead store as the game has it: it keeps GCC from sending the pause test above straight to the end */
    if (D_80062D98)
        return;
    if (t->space) {
        if (odin1_eye.op != 8) {
            SetRotMatrix(t->space);
            SetTransMatrix(t->space);
            if (odin1_eye.actor == -1) {
                RotTrans(&odin1_eye.pos, v, &flag);
                D_80158D00.x = v->vx;
                D_80158D00.y = v->vy;
                D_80158D00.z = v->vz;
            } else {
                ApplyRotMatrix(&odin1_eye.pos, v);
                if (odin1_eye.bone != -1) {
                    battle_bone_position(odin1_eye.actor, odin1_eye.bone, d);
                } else {
                    d->vx = D_801518E4[odin1_eye.actor].node.pos.vx;
                    d->vy = D_801518E4[odin1_eye.actor].node.pos.vy;
                    d->vz = D_801518E4[odin1_eye.actor].node.pos.vz;
                }
                D_80158D00.x = v->vx + d->vx;
                D_80158D00.y = v->vy + d->vy;
                D_80158D00.z = v->vz + d->vz;
                SetRotMatrix(t->space);
                SetTransMatrix(t->space);
            }
        }
        if (odin1_look.op == 8)
            return;
        if (odin1_look.actor == -1) {
            RotTrans(&odin1_look.pos, v, &flag);
            D_801031E8.x = v->vx;
            D_801031E8.y = v->vy;
            D_801031E8.z = v->vz;
        } else {
            ApplyRotMatrix(&odin1_look.pos, v);
            if (odin1_look.bone != -1) {
                battle_bone_position(odin1_look.actor, odin1_look.bone, d);
            } else {
                d->vx = D_801518E4[odin1_look.actor].node.pos.vx;
                d->vy = D_801518E4[odin1_look.actor].node.pos.vy;
                d->vz = D_801518E4[odin1_look.actor].node.pos.vz;
            }
            D_801031E8.x = v->vx + d->vx;
            D_801031E8.y = v->vy + d->vy;
            D_801031E8.z = v->vz + d->vz;
        }
    } else {
        if (odin1_eye.op != 8)
            *(SVECTOR *)&D_80158D00 = odin1_eye.pos;
        if (odin1_look.op != 8)
            *(SVECTOR *)&D_801031E8 = odin1_look.pos;
    }
}

void odin1_camera_start(short *pc, MATRIX *space, int actor)
{
    OdinCamera *t = (OdinCamera *)&D_80162978[battle_task_start(odin1_camera_task)];

    t->pc = pc;
    t->space = space;
    t->actor = actor;
}

void odin1_pool_clear(void)
{
    int i;

    for (i = 0; i < 500; i++)
        odin1_pool_fns[i] = 0;
}

OdinBit *odin1_pool_add(void (*fn)(OdinBit *b))
{
    int i;

    for (i = 0; i < 500; i++) {
        if (!odin1_pool_fns[i]) {
            odin1_pool_fns[i] = fn;
            odin1_pool[i].state = 0;
            odin1_pool[i].frame = 0;
            return &odin1_pool[i];
        }
    }
    return 0;
}

/* Runs the pool; ends once it's empty and the last task. */
void odin1_pool_task(void)
{
    OdinTask *t = (OdinTask *)&D_80162978[D_8015169C];
    int i, live = 0;

    for (i = 0; i < 500; i++) {
        if (!odin1_pool_fns[i])
            continue;
        odin1_pool_fns[i](&odin1_pool[i]);
        if (odin1_pool[i].state == -1)
            odin1_pool_fns[i] = 0;
        else
            live++;
    }
    if (!live && D_80162080 < 2)
        t->state = -1;
}

/* A matrix at pos under the camera, scaled, pushed push units away from the eye; set as the GTE's. */
MATRIX *odin1_sprite_matrix(SVECTOR *pos, short scale, int push)
{
    VECTOR n;
    long flag;

    odin1_sprite_m.m[0][0] = odin1_sprite_m.m[1][1] = odin1_sprite_m.m[2][2] = scale;
    SetRotMatrix(&odin1_camera_m);
    SetTransMatrix(&odin1_camera_m);
    RotTrans(pos, (VECTOR *)odin1_sprite_m.t, &flag);
    if (push) {
        VectorNormal((VECTOR *)odin1_sprite_m.t, &n);
        odin1_sprite_m.t[0] += push * n.vx >> 12;
        odin1_sprite_m.t[1] += push * n.vy >> 12;
        odin1_sprite_m.t[2] += push * n.vz >> 12;
    }
    SetRotMatrix(&odin1_sprite_m);
    SetTransMatrix(&odin1_sprite_m);
    return &odin1_sprite_m;
}

/* A streak of the rain: a line from pos to where it falls next, grey at that end; gone at the ground. */
void odin1_streak(OdinBit *b)
{
    OdinLine *p;

    odin1_streak_pad->next.vx = b->pos.vx + b->vel.vx;
    odin1_streak_pad->next.vy = b->pos.vy + b->vel.vy;
    odin1_streak_pad->next.vz = b->pos.vz + b->vel.vz;
    if (odin1_streak_pad->next.vy > 0) {
        b->state = -1;
        return;
    }
    SetRotMatrix(&odin1_camera_m);
    SetTransMatrix(&odin1_camera_m);
    p = D_80163C74;
    odin1_streak_pad->otz = RotTransPers3(&b->pos, &odin1_streak_pad->next, &odin1_streak_pad->next, (long *)&p->x0, (long *)&p->x1,
                                    (long *)&p->x1, &odin1_streak_pad->p, &odin1_streak_pad->flag);
    if (!(odin1_streak_pad->flag & 0x60000)) {
        p->tag = 0x04000000;
        p->rgbc0 = 0x52000000;
        p->rgbc1 = 0x808080;
        AddPrim(&D_801517C0->ot[odin1_streak_pad->otz >> 2], p);
        D_80163C74 = p + 1;
    }
    if (D_80062D98)
        return;
    b->pos.vy = odin1_streak_pad->next.vy;
    b->pos.vx = odin1_streak_pad->next.vx;
    b->pos.vz = odin1_streak_pad->next.vz;
}

/* The rain: a few streaks a frame for 110 frames, more and more over 15, a downpour for 120. */
void odin1_rain_task(void)
{
    OdinTask *t = (OdinTask *)&D_80162978[D_8015169C];
    OdinBit *b;
    int i, f, n;

    if (!D_80062D98) {
        if (!t->frame)
            for (i = 0; i < 360; i++)
                odin1_rain[i].state = -1;
        f = t->frame;
        n = 0x80;
        if (f >= 110) {
            if ((f -= 110) < 15)
                n = ((f << 12) / 15 * 0xE80 >> 12) + 0x80;
            else if ((f -= 15) < 120)
                n = 0xF00;
            else {
                t->state = -1;
                return;
            }
        }
        for (n += (n * t->frame) & 0xFF; n >= 0x100;) {
            b = &odin1_rain[odin1_rain_next];
            odin1_rain_next = (odin1_rain_next + 1) % 360;
            b->state = 0;
            b->frame = 0;
            n -= 0x100;
            b->pos.vx = rand() % 9000 - 4500;
            b->pos.vy = rand() % 500 - 5000;
            b->pos.vz = rand() % 5000;
            b->vel.vy = 500;
            b->vel.vz = -50;
            b->vel.vx = 0;
        }
        t->frame++;
    }
    for (i = 0; i < 360; i++)
        if (odin1_rain[i].state != -1)
            odin1_streak(&odin1_rain[i]);
}

void odin1_shake_task(void)
{
    OdinShake *t = (OdinShake *)&D_80162978[D_8015169C];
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
        D_800FA63C.pos.vz = 0;
        return;
    }
    D_800FA63C.pos.vz = t->frame & 1 ? y : -y;
    t->frame++;
}

void odin1_shake_start(int size, int in, int hold, int out)
{
    OdinShake *t = (OdinShake *)&D_80162978[battle_task_start(odin1_shake_task)];

    t->size = size;
    t->in = in;
    t->hold = hold;
    t->out = out;
}

/* A spark: the flipbook over 45 frames (fading from the jets' 80th frame on), flying at vel and slowing. */
void odin1_jet_spark(OdinBit *b)
{
    long flag;
    int f, c;

    SetRotMatrix(&odin1_camera_m);
    SetTransMatrix(&odin1_camera_m);
    RotTrans(&b->pos, (VECTOR *)odin1_jet_spark_m.t, &flag);
    if (odin1_jet_spark_m.t[2] > 0)
        battle_add_draw_mode(&D_801517C0->ot[odin1_jet_spark_m.t[2] >> 4], 0x20);
    SetRotMatrix(&odin1_jet_spark_m);
    SetTransMatrix(&odin1_jet_spark_m);
    f = b->frame + b->state;
    if (f >= 80) {
        f -= 80;
        c = (-((f << 12) / 15 << 5) >> 12) + 0x20;
        odin1_jet_spark_set.r = odin1_jet_spark_set.g = odin1_jet_spark_set.b = c;
    } else
        *(unsigned int *)&odin1_jet_spark_set.r = 0x2E202020;
    odin1_jet_spark_set.frame = b->frame * odin1_spark_book[4] / 45;
    D_80163C74 = battle_draw_sprite_set(&odin1_jet_spark_set, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++b->frame >= 45 || b->frame + b->state >= 95) {
        b->state = -1;
        return;
    }
    b->pos.vx += b->vel.vx;
    b->pos.vy += b->vel.vy;
    b->pos.vz += b->vel.vz;
    b->vel.vx = b->vel.vx * 255 >> 8;
    b->vel.vy = b->vel.vy * 255 >> 8;
    b->vel.vz = b->vel.vz * 65 >> 6;
}

/* Fifteen jets of sparks for 80 frames, five of them a frame in turn, each turning to a new heading every 3-4 of its
 * turns. */
void odin1_jets_task(void)
{
    OdinTask *t = (OdinTask *)&D_80162978[D_8015169C];
    OdinBit *b;
    int i, k;

    if (D_80062D98)
        return;
    if (!t->frame) {
        for (i = 0; i < 15; i++)
            odin1_jets[i].wait = 0;
        odin1_pool_clear();
        battle_task_start(odin1_pool_task);
    }
    if (t->frame < 80) {
        k = (short)(t->frame % 3) * 5;
        for (i = k; i < k + 5; i++) {
            b = odin1_pool_add(odin1_jet_spark);
            b->state = t->frame;
            b->pos.vx = rand() % 200 - 100;
            b->pos.vy = rand() % 200 - 2100;
            b->pos.vz = rand() % 200 - 3100;
            if (--odin1_jets[i].wait == -1) {
                odin1_jets[i].rot.vx = odin1_jet_heading = 0x400 + odin1_jet_heading + (rand() & 0x7FF);
                odin1_jets[i].rot.vy = 0x400;
                odin1_jets[i].rot.vz = rand() % 128 + 0x180;
                odin1_jets[i].speed = rand() % 50 + 100;
                odin1_jets[i].wait = rand() % 2 + 3;
            }
            RotMatrixYXZ(&odin1_jets[i].rot, &odin1_jet_aim->m);
            odin1_jet_aim->v.vx = 0;
            odin1_jet_aim->v.vy = odin1_jets[i].speed;
            odin1_jet_aim->v.vz = 0;
            ApplyMatrixSV(&odin1_jet_aim->m, &odin1_jet_aim->v, &b->vel);
            odin1_jets[i].rot.vx += 0x100;
        }
    } else
        t->state = -1;
    t->frame++;
}

/* A spark: drawn at its place under the camera, rising and drawn in its own depth's draw mode. */
void odin1_spark(OdinBit *b)
{
    long flag;

    SetRotMatrix(&odin1_camera_m);
    SetTransMatrix(&odin1_camera_m);
    RotTrans(&b->pos, (VECTOR *)odin1_spark_m.t, &flag);
    if (odin1_spark_m.t[2] > 0)
        battle_add_draw_mode(&D_801517C0->ot[odin1_spark_m.t[2] >> 4], 0x20);
    SetRotMatrix(&odin1_spark_m);
    SetTransMatrix(&odin1_spark_m);
    odin1_spark_set.frame = b->frame;
    D_80163C74 = battle_draw_sprite_set(&odin1_spark_set, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++b->frame >= odin1_spark_book[4]) {
        b->state = -1;
        return;
    }
    b->pos.vx += 0; /* the game stores x back */
    b->pos.vy -= 20;
    b->pos.vz -= 40;
}

/* 30 frames: three sparks a frame at random bones of the summon, in the camera's space. */
void odin1_sparks_task(void)
{
    OdinTask *t = (OdinTask *)&D_80162978[D_8015169C];
    OdinBit *b;
    int i, r;

    if (D_80062D98)
        return;
    TransposeMatrix(&odin1_camera_m, &odin1_aim->m);
    SetRotMatrix(&odin1_aim->m);
    SetTransMatrix(&odin1_aim->m);
    for (i = 0; i < 3; i++) {
        b = odin1_pool_add(odin1_spark);
        r = rand() % D_801518E4[3].bone_count;
        odin1_aim->v.vx = D_801518E4[3].bones[r].m.t[0] - odin1_camera_m.t[0];
        odin1_aim->v.vy = D_801518E4[3].bones[r].m.t[1] - odin1_camera_m.t[1];
        odin1_aim->v.vz = D_801518E4[3].bones[r].m.t[2] - odin1_camera_m.t[2];
        ApplyRotMatrix(&odin1_aim->v, &odin1_aim->out);
        b->pos.vx = odin1_aim->out.vx + rand() % 400 - 1200;
        b->pos.vy = odin1_aim->out.vy + (rand() % 400 - 200);
        b->pos.vz = odin1_aim->out.vz + rand() % 400 + 300;
    }
    if (++t->frame >= 30)
        t->state = -1;
}

/* A spark thrown: flies at d, slowing (and falling slower) each frame. */
void odin1_thrown_spark(OdinBit *b)
{
    long flag;

    SetRotMatrix(&odin1_camera_m);
    SetTransMatrix(&odin1_camera_m);
    RotTrans(&b->pos, (VECTOR *)odin1_thrown_m.t, &flag);
    if (odin1_thrown_m.t[2] > 0)
        battle_add_draw_mode(&D_801517C0->ot[odin1_thrown_m.t[2] >> 4], 0x20);
    SetRotMatrix(&odin1_thrown_m);
    SetTransMatrix(&odin1_thrown_m);
    odin1_thrown_set.frame = b->frame;
    D_80163C74 = battle_draw_sprite_set(&odin1_thrown_set, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++b->frame >= odin1_spark_book[4]) {
        b->state = -1;
        return;
    }
    b->pos.vx += b->vel.vx;
    b->pos.vy += b->vel.vy;
    b->pos.vz += b->vel.vz;
    b->vel.vx = b->vel.vx * 15 >> 4;
    b->vel.vy = b->vel.vy * 33 >> 5;
    b->vel.vz = b->vel.vz * 15 >> 4;
}

/* 5 frames: five sparks a frame thrown out from a ring about the origin. */
void odin1_thrown_sparks_task(void)
{
    OdinTask *t = (OdinTask *)&D_80162978[D_8015169C];
    OdinBit *b;
    int i, r;

    if (D_80062D98)
        return;
    for (i = 0; i < 5; i++) {
        b = odin1_pool_add(odin1_thrown_spark);
        odin1_throw_aim->v.vx = rand() % 256 + 256;
        odin1_throw_aim->v.vy = rand() % 1024 - 512;
        odin1_throw_aim->v.vz = 0;
        r = rand() % 200 + 300;
        b->pos.vx = r * rsin(odin1_throw_aim->v.vy) >> 12;
        b->pos.vy = 0;
        b->pos.vz = r * rcos(odin1_throw_aim->v.vy) >> 12;
        RotMatrixYXZ(&odin1_throw_aim->v, &odin1_throw_aim->m);
        odin1_throw_aim->v.vx = 0;
        odin1_throw_aim->v.vy = 0;
        odin1_throw_aim->v.vz = rand() % 100 + 200;
        ApplyMatrixSV(&odin1_throw_aim->m, &odin1_throw_aim->v, &b->vel);
    }
    if (++t->frame >= 5)
        t->state = -1;
}

void odin1_blades_task(void);

#ifdef NON_MATCHING
/* The game loads the pause flag after spilling the task pointer (this C before) and keeps x's sign in a1. */
/* The two blades turning opposite ways, morphing, over the screen's tint: 20 frames, then 5 fading, 10 more. */
void odin1_blades_task(void)
{
    OdinTask *t = (OdinTask *)&D_80162978[D_8015169C];
    int i, j, f, x;

    if (!D_80062D98 && !t->frame) {
        for (i = 0; i < 4; i++) {
            for (j = 0; j < 16; j++) {
                odin1_grid[i][j].tag = 0x08000000;
                *(int *)&odin1_grid[i][j].r0 = 0x3AFFC040;
                *(int *)&odin1_grid[i][j].r1 = 0;
                *(int *)&odin1_grid[i][j].r2 = 0x3AFFC040;
                *(int *)&odin1_grid[i][j].r3 = 0;
                if (j > 0)
                    CatPrim(&odin1_grid[i][j - 1], &odin1_grid[i][j]);
            }
        }
    }
    f = t->frame;
    if (f < 20) {
        odin1_blade0_draw.shade = odin1_blade1_draw.shade = 0xC00;
        odin1_blade1_turn.t[0] += 5;
    } else if ((f -= 20) < 15) {
        x = f * 0x1000;
        if (f < 5)
            odin1_blade0_draw.shade = odin1_blade1_draw.shade = 0xC00 + (-0xC00 * (x / 5) >> 12);
        else
            odin1_blade0_draw.shade = odin1_blade1_draw.shade = 0;
        if (!D_80062D98) {
            RotMatrixY(8, &odin1_blade0_turn);
            RotMatrixY(-8, &odin1_blade1_turn);
            *(int *)&odin1_tint_rgb = 0xFF8000;
            odin1_morph(odin1_blade0_part, odin1_blade0_keys, odin1_blade0_delta, odin1_blade_morph);
            odin1_morph(odin1_blade1_part, odin1_blade1_keys, odin1_blade1_delta, odin1_blade_morph);
        }
    } else {
        t->state = -1;
        return;
    }
    SetFarColor(0, 0, 0);
    CompMatrix(&odin1_camera_m, &odin1_blade0_turn, (MATRIX *)0x1F800000);
    SetRotMatrix((MATRIX *)0x1F800000);
    SetTransMatrix((MATRIX *)0x1F800000);
    D_80163C74 = battle_draw_part(&odin1_blade0_draw, D_801517C0->ot, 12, D_80163C74);
    CompMatrix(&odin1_camera_m, &odin1_blade1_turn, (MATRIX *)0x1F800000);
    SetRotMatrix((MATRIX *)0x1F800000);
    SetTransMatrix((MATRIX *)0x1F800000);
    D_80163C74 = battle_draw_part(&odin1_blade1_draw, D_801517C0->ot, 12, D_80163C74);
    odin1_tint_rgb.code = 0x60;
    *(int *)&odin1_tint_tiles[odin1_tint_buffer].r0 = *(int *)&odin1_tint_rgb;
    AddPrim(&D_801517C0->ot[4095], &odin1_tint_tiles[odin1_tint_buffer]);
    odin1_tint_buffer ^= 1;
    if (!D_80062D98)
        t->frame++;
}
#else
INCLUDE_ASM("asm/magic/odin1/nonmatchings/odin1", odin1_blades_task);
#endif

/* A model rising and turning, growing: fades in over 5 frames, out over the next 5. */
void odin1_rising_task(void)
{
    OdinPart *t = (OdinPart *)&D_80162978[D_8015169C];
    VECTOR *scale = (VECTOR *)0x1F800020;
    MATRIX *m = (MATRIX *)0x1F800000;
    int f = t->frame;
    int s;

    if (f < 5)
        odin1_rising_draw.shade = 0x1000 + (-0x1000 * f) / 5;
    else if ((f -= 5) < 0)
        odin1_rising_draw.shade = 0;
    else if (f < 5)
        odin1_rising_draw.shade = f * 0x1000 / 5;
    else {
        t->state = -1;
        goto end;
    }
    s = t->scale * (t->frame * 0x800 / 10 + 0x1000) >> 12;
    scale->vx = scale->vy = scale->vz = s;
    RotMatrix(&t->rot, m);
    m->t[0] = t->pos.vx;
    m->t[1] = t->pos.vy;
    m->t[2] = t->pos.vz;
    ScaleMatrix(m, scale);
    CompMatrix(&odin1_camera_m, m, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&odin1_rising_draw, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98) {
        t->frame++;
        t->rot.vy += 0x80;
        t->pos.vy -= 50;
    }
end:;
}

/* A model pulsing in size: dark 5 frames, brightening over 10. */
void odin1_pulse_task(void)
{
    OdinTask *t = (OdinTask *)&D_80162978[D_8015169C];
    MATRIX *m = (MATRIX *)0x1F800000;
    int f = t->frame;
    int a;

    if (f < 5)
        odin1_pulse_draw.shade = 0;
    else if ((f -= 5) < 10)
        odin1_pulse_draw.shade = f * 0x1000 / 10;
    else {
        t->state = -1;
        return;
    }
a = t->frame * 0x1000 / 15;    a = rsin(a / 4);    odin1_pulse_m.m[0][0] = odin1_pulse_m.m[1][1] = odin1_pulse_m.m[2][2] = a * 3;
    CompMatrix(&odin1_camera_m, &odin1_pulse_m, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    D_80163C74 = battle_draw_part(&odin1_pulse_draw, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}

/* A model at pos on the screen's top list: grows over 5 frames, then fades in over 5. */
void odin1_top_model_task(void)
{
    OdinPart *t = (OdinPart *)&D_80162978[D_8015169C];
    int f = t->frame;
    int s;

    if (f < 5) {
        odin1_top_draw.shade = 0;
        s = f * 0x4000 / 5;
    } else if ((f -= 5) < 5) {
        odin1_top_draw.shade = f * 0x1000 / 5;
        s = 0x4000;
    } else {
        t->state = -1;
        return;
    }
    battle_place_scaled(&t->pos, s, 0);
    D_80163C74 = battle_draw_part(&odin1_top_draw, D_801517C0->tail + 5, 0, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}

/* A model growing to 3/4 over 15 frames, held 110, shrinking over 60. */
void odin1_grow_task(void)
{
    OdinTask *t = (OdinTask *)&D_80162978[D_8015169C];
    int f = t->frame;
    int x, s;

    if (f < 15) {
        x = f * 0x1000 / 15;
        s = x * 0xC00 >> 12;
    } else if ((f -= 15) < 110)
        s = 0xC00;
    else if ((f -= 110) < 60) {
        x = f * 0x1000 / 60;
        s = (0x1000 - x) * 0xC00 >> 12;
    } else {
        t->state = -1;
        return;
    }
    odin1_grow_m.m[0][0] = odin1_grow_m.m[1][1] = odin1_grow_m.m[2][2] = s;
    CompMatrix(&odin1_camera_m, &odin1_grow_m, odin1_grow_out);
    SetRotMatrix(odin1_grow_out);
    SetTransMatrix(odin1_grow_out);
    SetFarColor(0, 0, 0);
    D_80163C74 = odin1_draw_part(&odin1_grow_draw, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}

/* A quad, black to a grey that fades in over 5 frames and out over 5. */
void odin1_quad_task(void)
{
    OdinPart *t = (OdinPart *)&D_80162978[D_8015169C];
    POLY_G4 *p = D_80163C74;
    int f = t->frame;
    unsigned char c;

    if (f < 5) {
        f = f * 0x1000 / 5;
        c = f * 255 >> 12;
    } else if ((f -= 5) < 5) {
        f = f * 0x1000 / 5;
        c = 255 + (-255 * f >> 12);
    } else
        goto end;
    p->r2 = p->r3 = c;
    p->g2 = p->g3 = c;
    p->b2 = p->b3 = c;
    t->rot.vz = odin1_quad_roll;
    RotMatrixYXZ(&t->rot, &odin1_quad_place->m);
    odin1_quad_place->m.t[0] = t->pos.vx;
    odin1_quad_place->m.t[1] = t->pos.vy;
    odin1_quad_place->m.t[2] = t->pos.vz;
    odin1_quad_place->scale.vx = odin1_quad_place->scale.vy = odin1_quad_place->scale.vz = t->scale;
    ScaleMatrix(&odin1_quad_place->m, &odin1_quad_place->scale);
    CompMatrix(&odin1_camera_m, &odin1_quad_place->m, &odin1_quad_place->m);
    SetRotMatrix(&odin1_quad_place->m);
    SetTransMatrix(&odin1_quad_place->m);
    odin1_quad_place->otz = RotAverage4(&odin1_quad_corners[0], &odin1_quad_corners[1], &odin1_quad_corners[2], &odin1_quad_corners[3], (long *)&p->x0,
                                  (long *)&p->x1, (long *)&p->x2, (long *)&p->x3, &odin1_quad_place->p, &odin1_quad_place->flag);
    if (!(odin1_quad_place->flag & 0x60000)) {
        *(int *)&p->r0 = *(int *)&p->r1 = 0x3A000000;
        p->tag = 0x08000000;
        AddPrim(D_801517C0->tail + 5, p);
        D_80163C74 = p + 1;
    }
    if (D_80062D98)
        return;
    if (++t->frame + t->state < 15)
        return;
end:
    t->state = -1;
}

/* A triangle, its tip a grey that fades in over 5 frames and out over 5. */
void odin1_tri_task(void)
{
    OdinPart *t = (OdinPart *)&D_80162978[D_8015169C];
    POLY_G3 *p = D_80163C74;
    int f = t->frame;
    int c;

    if (f < 5) {
        f = f * 0x1000 / 5;
        c = f * 255 >> 12;
    } else if ((f -= 5) < 5) {
        f = f * 0x1000 / 5;
        c = -1 + (-255 * f >> 12); /* 255 as a byte: the game's constant */
    } else
        goto end;
    p->r0 = c;
    p->g0 = c;
    p->b0 = c;
    RotMatrixYXZ(&t->rot, &odin1_tri_place->m);
    odin1_tri_place->m.t[0] = t->pos.vx;
    odin1_tri_place->m.t[1] = t->pos.vy;
    odin1_tri_place->m.t[2] = t->pos.vz;
    odin1_tri_place->scale.vx = odin1_tri_place->scale.vy = odin1_tri_place->scale.vz = t->scale;
    ScaleMatrix(&odin1_tri_place->m, &odin1_tri_place->scale);
    CompMatrix(&odin1_camera_m, &odin1_tri_place->m, &odin1_tri_place->m);
    SetRotMatrix(&odin1_tri_place->m);
    SetTransMatrix(&odin1_tri_place->m);
    odin1_tri_corners[1].vz = -t->size;
    odin1_tri_corners[2].vz = t->size;
    odin1_tri_place->otz = RotTransPers3(&odin1_tri_corners[0], &odin1_tri_corners[1], &odin1_tri_corners[2], (long *)&p->x0, (long *)&p->x1,
                                    (long *)&p->x2, &odin1_tri_place->p, &odin1_tri_place->flag);
    if (!(odin1_tri_place->flag & 0x60000)) {
        p->code = 0x32;
        *(int *)&p->r2 = *(int *)&p->r1 = 0x32000000;
        p->tag = 0x06000000;
        AddPrim(D_801517C0->tail + 5, p);
        D_80163C74 = p + 1;
    }
    if (D_80062D98)
        return;
    if (++t->frame + t->state < 25)
        return;
end:
    t->state = -1;
}

/* A sprite flying at d, slowing and rising. */
void odin1_sprite_task(void)
{
    OdinSprite *t = (OdinSprite *)&D_80162978[D_8015169C];

    odin1_sprite_matrix(&t->pos, t->scale, -(t->scale * 16) >> 9);
    odin1_sprite_set.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&odin1_sprite_set, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= odin1_sprite_book[4]) {
        t->state = -1;
        return;
    }
    t->pos.vx += t->dx;
    t->pos.vy += t->dy;
    t->pos.vz += t->dz;
    t->dx = t->dx * 7 >> 3;
    t->dy -= 15;
    t->dz = t->dz * 7 >> 3;
}

/* White flashes on the frames in odin1_flash_frames, each dying over two frames. */
void odin1_flashes_task(void)
{
    OdinFlashes *t = (OdinFlashes *)&D_80162978[D_8015169C];

    if (odin1_flash_frames[t->next] == -1) {
        if (!odin1_flash_level) {
            t->next = -1;
            return;
        }
    } else {
        if (t->frame == odin1_flash_frames[t->next]) {
            odin1_flash_level = 0xFFFF;
            t->next++;
        }
        if (!odin1_flash_level)
            goto step;
    }
    odin1_flash_tiles[odin1_flash_buffer].r0 = odin1_flash_tiles[odin1_flash_buffer].g0 = odin1_flash_tiles[odin1_flash_buffer].b0 = odin1_flash_level >> 8;
    AddPrim(D_801517C0->tail + 5, &odin1_flash_tiles[odin1_flash_buffer]);
    odin1_flash_buffer ^= 1;
    odin1_flash_level -= 0x8000;
    if (odin1_flash_level < 0)
        odin1_flash_level = 0;
step:
    if (!D_80062D98)
        t->frame++;
}

/* The stage's colour: a dark blue fading from full to a full white over 15 frames, white 10, back over 40. */
void odin1_stage_fade_task(void)
{
    OdinTask *t = (OdinTask *)&D_80162978[D_8015169C];
    int v;

    if (D_80062D98)
        return;
    v = t->frame;
    if (v < 15) {
        v = v * 0x1000 / 15;
        v = 0xFF0 + (-0x1FF0 * v >> 12);
    }
    else if ((v -= 15) < 10)
        v = -0x1000;
    else if ((v -= 10) < 40) {
        v = v * 0x1000 / 40;
        v = -0x1000 + (0x1000 * v >> 12);
    }
    else {
        D_800F5B74 = 0;
        t->state = -1;
        return;
    }
    if (v > 0) {
        D_800F5B70 = 0x10;
        D_800F5B71 = 0x10;
        D_800F5B72 = 0;
        D_800F5B74 = v;
    } else {
        D_800F5B70 = 0xFF;
        D_800F5B71 = 0xFF;
        D_800F5B72 = 0xFF;
        D_800F5B74 = -v;
    }
    if (!D_80062D98)
        t->frame++;
}

void odin1_zoom_task(void);

#ifdef NON_MATCHING
/* One slot: the game allocates its 8-byte frame before loading the pause flag, this C in the branch's delay slot. */
/* Eases the projection's distance. */
void odin1_zoom_task(void)
{
    OdinZoom *t = (OdinZoom *)&D_80162978[D_8015169C];
    int x;

    x = t->frame * 0x1000 / t->frames;
    D_80162084 = t->from + ((t->to - t->from) * x >> 12);
    if (D_80062D98)
        return;
    t->frame++;
    if (t->frame >= t->frames)
        t->state = -1;
}
#else
INCLUDE_ASM("asm/magic/odin1/nonmatchings/odin1", odin1_zoom_task);
#endif

void odin1_zoom_start(int from, int to, int frames)
{
    OdinZoom *t = (OdinZoom *)&D_80162978[battle_task_start(odin1_zoom_task)];

    t->from = from;
    t->to = to;
    t->frames = frames;
}

/* The sword: held at Odin's hand 162 frames, swung out and grown over 18, flung over 35 while it shrinks, gone 45, then
 * dropped from above for 35; a trail follows it from its second part on. */
void odin1_sword_task(void)
{
    OdinSword *t = (OdinSword *)&D_80162978[D_8015169C];
    MATRIX *hand = &D_801518E4[3].bones[8].m;
    MATRIX *m;
    POLY_G4 *p;
    int f, e;

    f = t->frame;
    if (f < 162)
        m = hand;
    else if ((f -= 162) < 18) {
        if (!f) {
            battle_matrix_relative(&odin1_camera_m, hand, &odin1_sword_m);
            t->pos.vx = odin1_sword_m.t[0];
            t->pos.vy = odin1_sword_m.t[1];
            t->pos.vz = odin1_sword_m.t[2];
            odin1_trail->rot.vx = 0x7CB;
            odin1_trail->rot.vy = 0;
            odin1_trail->rot.vz = 0;
            RotMatrixYXZ(&odin1_trail->rot, &odin1_sword_m);
            t->dx = 0;
            /* unsigned: the game shifts these logically (same low 16 bits) */
            t->dy = rcos(0x7CB) * 1875U >> 8;
            t->dz = rsin(0x7CB) * 1875U >> 8;
        }
        if (!D_80062D98) {
            e = odin1_ease(f * 0x1000 / 18, -0x380);
            odin1_sword_m.t[0] = t->pos.vx + (t->dx * e >> 12);
            odin1_sword_m.t[1] = t->pos.vy + (t->dy * e >> 12);
            odin1_sword_m.t[2] = t->pos.vz + (t->dz * e >> 12);
        }
        CompMatrix(&odin1_camera_m, &odin1_sword_m, &odin1_trail->m);
        e = odin1_ease(f * 0x1000 / 18, -0x280);
        odin1_trail->v.vx = odin1_trail->v.vy = odin1_trail->v.vz = (e * 0x2000 >> 12) + 0x1000;
        ScaleMatrix(&odin1_trail->m, &odin1_trail->v);
        odin1_trail_live = 0;
        m = &odin1_trail->m;
    } else if ((f -= 18) < 35) {
        if (!f) {
            odin1_trail->rot.vx = 0x540;
            odin1_trail->rot.vy = 0;
            odin1_trail->rot.vz = 0;
            RotMatrixYXZ(&odin1_trail->rot, &odin1_sword_m);
            t->dx = 0;
            t->dy = rcos(0x540) * 875U >> 9;
            t->dz = rsin(0x540) * 875U >> 9;
            t->dx = t->pos.vx = 0;
            t->pos.vy = -20000 - t->dy;
            t->pos.vz = -t->dz;
            odin1_trail_live = 0;
            t->dy = t->dy * 35 / 20;
            t->dz = t->dz * 35 / 20;
        }
        if (!D_80062D98) {
            e = odin1_ease(f * 0x1000 / 35, 0x1FF);
            odin1_sword_m.t[0] = t->pos.vx + (t->dx * e >> 12);
            odin1_sword_m.t[1] = t->pos.vy + (t->dy * e >> 12);
            odin1_sword_m.t[2] = t->pos.vz + (t->dz * e >> 12);
        }
        CompMatrix(&odin1_camera_m, &odin1_sword_m, &odin1_trail->m);
        e = odin1_ease(f * 0x1000 / 35, 0x4FF);
        odin1_trail->v.vx = odin1_trail->v.vy = odin1_trail->v.vz = 0xF000 + (-0xEE00 * e >> 12);
        ScaleMatrix(&odin1_trail->m, &odin1_trail->v);
        odin1_sword_offset.t[1] = 2681 - (odin1_trail->v.vy * 2681 >> 12);
        CompMatrix(&odin1_trail->m, &odin1_sword_offset, &odin1_trail->m);
        m = &odin1_trail->m;
    } else if ((f -= 35) < 45) {
        if (!D_80062D98)
            t->frame++;
        return;
    } else if ((f -= 45) < 35) {
        if (!f) {
            odin1_sword_m.t[0] = 0;
            odin1_sword_m.t[1] = -17700;
            odin1_sword_m.t[2] = 0xD48;
            odin1_trail->rot.vx = 0;
            odin1_trail->rot.vy = 0;
            odin1_trail->rot.vz = 0;
            RotMatrixYXZ(&odin1_trail->rot, &odin1_sword_m);
            odin1_trail_live = 0;
        }
        if (f < 5 && !D_80062D98)
            odin1_sword_m.t[1] += 3000;
        CompMatrix(&odin1_camera_m, &odin1_sword_m, &odin1_trail->m);
        m = &odin1_trail->m;
    } else {
        t->state = -1;
        return;
    }
    SetRotMatrix(m);
    SetTransMatrix(m);
    D_80163C74 = battle_draw_part(&odin1_sword_draw0, D_801517C0->ot, 12, D_80163C74);
    D_80163C74 = battle_draw_part(&odin1_sword_draw1, D_801517C0->ot - 16, 12, D_80163C74);
    battle_matrix_relative(&odin1_camera_m, m, &odin1_trail->m);
    SetRotMatrix(&odin1_trail->m);
    SetTransMatrix(&odin1_trail->m);
    RotTrans(&odin1_trail_ends[0], &odin1_trail->v, &odin1_trail->flag);
    odin1_trail_points[odin1_trail_buffer][0].vx = odin1_trail->v.vx;
    odin1_trail_points[odin1_trail_buffer][0].vy = odin1_trail->v.vy;
    odin1_trail_points[odin1_trail_buffer][0].vz = odin1_trail->v.vz;
    RotTrans(&odin1_trail_ends[1], &odin1_trail->v, &odin1_trail->flag);
    odin1_trail_points[odin1_trail_buffer][1].vx = odin1_trail->v.vx;
    odin1_trail_points[odin1_trail_buffer][1].vy = odin1_trail->v.vy;
    odin1_trail_points[odin1_trail_buffer][1].vz = odin1_trail->v.vz;
    odin1_trail_buffer ^= 1;
    if (odin1_trail_live) {
        SetRotMatrix(&odin1_camera_m);
        SetTransMatrix(&odin1_camera_m);
        p = D_80163C74;
        odin1_trail->otz = RotAverage4(&odin1_trail_points[odin1_trail_buffer][0], &odin1_trail_points[odin1_trail_buffer][1],
                                      &odin1_trail_points[odin1_trail_buffer ^ 1][0], &odin1_trail_points[odin1_trail_buffer ^ 1][1], (long *)&p->x0,
                                      (long *)&p->x1, (long *)&p->x2, (long *)&p->x3, &odin1_trail->p, &odin1_trail->flag);
        if (!(odin1_trail->flag & 0x60000)) {
            p->tag = 0x08000000;
            *(int *)&p->r0 = *(int *)&p->r1 = 0x3A000000;
            *(int *)&p->r2 = *(int *)&p->r3 = 0x3A400080;
            AddPrim(&D_801517C0->ot[odin1_trail->otz >> 2], p);
            D_80163C74 = p + 1;
        }
    }
    odin1_trail_live = 1;
    if (!D_80062D98)
        t->frame++;
}

/* Odin's charge: the first hit at once and his colour unfaded, then he rides forward 30 frames as he fades in; 150
 * on, hidden 35, shown again, and the last hit 24 frames later. */
void odin1_charge_task(void)
{
    OdinTask *t = (OdinTask *)&D_80162978[D_8015169C];
    BattleModel *odin = &D_801518E4[3];
    BattleHitRequest *h;
    int f, e;

    if (D_80062D98)
        return;
    f = t->frame;
    if (!f) {
        h = battle_new_hit_request(1);
        ApplyMatrixSV(&odin1_place, &odin1_hit_point, odin1_hit_out);
        h->x4 = odin1_place.t[0] + odin1_hit_out->vx;
        h->x6 = odin1_place.t[1] + odin1_hit_out->vy;
        h->x8 = odin1_place.t[2] + odin1_hit_out->vz;
        h->x10 = odin1_turn.vy + 0x800;
        D_801518E4[3].far[0] = D_801518E4[3].far[1] = D_801518E4[3].far[2] = 0;
    }
    if (f < 30) {
        odin1_hit_point.vy += 33;
        odin1_hit_point.vz += 100;
        e = (f + 1) * 0x1000 / 30;
        D_801518E4[3].x14 = 0x1000 + (-0x1000 * e >> 12);
    } else if ((f -= 30) < 150)
        ;
    else if ((f -= 150) < 35) {
        if (!f)
            D_801518E4[3].flags25 |= 2;
    } else if ((f -= 35) < 40) {
        if (!f)
            D_801518E4[3].flags25 &= ~2;
        if (f == 24) {
            battle_new_hit_request(2);
            t->state = -1;
        }
    }
    ApplyMatrixSV(&odin1_place, &odin1_hit_point, odin1_hit_out);
    odin->node.pos.vx = odin1_place.t[0] + odin1_hit_out->vx;
    odin->node.pos.vy = odin1_place.t[1] + odin1_hit_out->vy;
    odin->node.pos.vz = odin1_place.t[2] + odin1_hit_out->vz;
    t->frame++;
}

/* The summon's timeline. */
void odin1_timeline_task(void)
{
    OdinTimeline *t = (OdinTimeline *)&D_80162978[D_8015169C];
    OdinKid *k;
    BattleHitRequest *h;
    int f, i, a, r;

    CompMatrix(&D_800FA63C.m, &odin1_place, &odin1_camera_m);
    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 5)
        ;
    else if ((f -= 5) < 65) {
        if (!f) {
            battle_task_start(odin1_grow_task);
            battle_task_start(odin1_rain_task);
            k = (OdinKid *)&D_80162978[battle_task_start(odin1_flashes_task)];
            k->flashes.next = 0;
        }
        if (f == 15) {
            battle_task_start(odin1_jets_task);
            battle_ease_start(0xFF0, 110);
            D_800F5B70 = 0x10;
            D_800F5B71 = 0x10;
            D_800F5B72 = 0;
        }
        if (!f)
            battle_sound(0x22, 0x40, 0x253, 0x254, 0x255);
    } else if ((f -= 65) < 15)
        ;
    else if ((f -= 15) < 15) {
        if (f == 14)
            battle_task_start(odin1_charge_task);
    } else if ((f -= 15) < 15) {
        if (!f) {
            battle_task_start(odin1_sword_task);
            battle_task_start(odin1_sparks_task);
        }
    } else if ((f -= 15) < 15)
        ;
    else if ((f -= 15) < 60) {
        if (!f) {
            battle_task_start(odin1_thrown_sparks_task);
            battle_sound(0x21, 0x40, 0x256, 0x257);
        }
    } else if ((f -= 60) < 15) {
        if (!f)
            battle_sound(0x22, 0x40, 0x258, 0x259, 0x25A);
    } else if ((f -= 15) < 25)
        ;
    else if ((f -= 25) < 20)
        ;
    else if ((f -= 20) < 12) {
        if (f == 11)
            odin1_zoom_start(0x80, 0x80, 18);
    } else if ((f -= 12) < 18) {
        if (!f) {
            h = battle_new_hit_request(7);
            h->x10 = 2;
            h->dest = odin1_tim;
        }
        if (f == 17) {
            battle_queue_tim(odin1_tim, 0, 0, 0);
            D_80162084 = 0x200;
        }
    } else if ((f -= 18) < 20) {
        if (!f) {
            battle_task_start(odin1_blades_task);
            odin1_blade_morph = 0;
        }
    } else if ((f -= 20) < 15) {
        odin1_blade_morph = f * 0x1000 / 15;
        odin1_blade_morph = rsin(rsin(rsin(rsin(odin1_blade_morph / 4) / 4) / 4) / 4);
        odin1_quad_roll = 0x400 + (-0x100 * odin1_blade_morph >> 12);
        k = (OdinKid *)&D_80162978[battle_task_start(odin1_quad_task)];
        k->part.state = f;
        k->part.pos.vx = 0;
        k->part.pos.vy = -22000;
        k->part.pos.vz = 0;
        k->part.rot.vx = 0;
        k->part.rot.vy = odin1_quad_turn += 0x400 + (rand() & 0x7FF);
        k->part.rot.vz = 0x380;
        k->part.scale = 0x1000;
        k->part.size = rand() % 200 + 100;
        if (!f)
            battle_sound(0x22, 0x40, 0x25B, 0x25C, 0x25D);
    } else if ((f -= 15) < 25) {
        if (!f)
            battle_task_start(odin1_stage_fade_task);
        k = (OdinKid *)&D_80162978[battle_task_start(odin1_tri_task)];
        k->part.pos.vy = -9000;
        k->part.state = f;
        k->part.pos.vx = 0;
        k->part.pos.vz = 0xD48;
        k->part.rot.vx = 0;
        k->part.rot.vy = odin1_quad_turn += 0x400 + (rand() & 0x7FF);
        k->part.rot.vz = (rand() & 0x7F) + 0x280;
        k->part.scale = 0x4000;
        k->part.size = rand() % 200 + 100;
        if (f == 24)
            odin1_zoom_start(0x100, 0x100, 15);
    } else if ((f -= 25) < 15) {
        if (f == 14)
            D_80162084 = 0x200;
    } else if ((f -= 15) < 10) {
        if (!f) {
            for (i = 0; i < 4; i++) {
                k = (OdinKid *)&D_80162978[battle_task_start(odin1_rising_task)];
                k->part.pos = odin1_model_places[i];
                k->part.rot.vx = 0;
                k->part.rot.vy = rand() & 0xFFF;
                k->part.rot.vz = 0;
                k->part.scale = odin1_model_scales[i];
            }
        }
    } else if ((f -= 10) < 30) {
        if (!f) {
            battle_task_start(odin1_pulse_task);
            ((OdinPart *)&D_80162978[battle_task_start(odin1_top_model_task)])->pos = t->pos;
            for (i = 0; i < 20; i++) {
                k = (OdinKid *)&D_80162978[battle_task_start(odin1_sprite_task)];
                k->sprite.pos.vx = 0;
                k->sprite.pos.vy = 0;
                k->sprite.pos.vz = 0xD48;
                a = i * 0x1000 / 20 + rand() % 204;
                r = rand() % 200 + 200;
                k->sprite.dx = rsin(a) * r >> 12;
                k->sprite.dy = 0;
                k->sprite.dz = rcos(a) * r >> 12;
                k->sprite.scale = 0x4000;
            }
            odin1_shake_start(200, 0, 0, 10);
            battle_queue_target_hit(odin1_target);
        }
        if (!f)
            battle_sound(0x22, 0x40, 0x25E, 0x25F, 0x260);
    } else {
        D_800F8380 = 0;
        t->state = -1;
    }
    t->frame++;
}

/* The entry: the first target, Odin set before it facing it, the timeline and one of two camera scripts. */
void odin1_begin(int targets, int attacker)
{
    SVECTOR pos;
    int i;

    battle_queue_tim(odin1_tim, 0, 0, 0);
    for (i = 0; i < 10; i++) {
        if (targets >> i & 1) {
            odin1_target = i;
            break;
        }
    }
    battle_bone_position(odin1_target, D_801518E4[odin1_target].bone[0], &pos);
    if (pos.vz > D_801518E4[attacker].node.pos.vz)
        odin1_place.t[2] = pos.vz - 0xD48;
    else {
        odin1_turn.vy = 0x800;
        odin1_place.t[2] = pos.vz + 0xD48;
    }
    odin1_place.t[0] = pos.vx;
    RotMatrixYXZ(&odin1_turn, &odin1_place);
    odin1_morph_delta(odin1_blade0_part, odin1_blade0_keys, odin1_blade0_delta);
    odin1_morph_delta(odin1_blade1_part, odin1_blade1_keys, odin1_blade1_delta);
    ((OdinTimeline *)&D_80162978[battle_task_start(odin1_timeline_task)])->pos = pos;
    if (rand() & 0x100)
        odin1_camera_start(odin1_script0, &odin1_place, attacker);
    else
        odin1_camera_start(odin1_script1, &odin1_place, attacker);
    D_800F8380 |= 8;
}
