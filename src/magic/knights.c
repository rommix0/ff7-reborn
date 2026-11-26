/* MAGIC/KNIGHTS.BIN, the summon Knights of the Round: switch tables to 0x801B0050, the code, then its data from
 * 0x801BEB4C to 0x801ED128, then bss. GCC 2.6.3, ASPSX 2.21 with --expand-div (its divides carry break checks), -G0. */

#include "magic.h"

typedef struct {
    unsigned int tag;
    unsigned int code[2];
} DR_AREA;

/* What battle_draw_shards draws (battle_scene.c's). */
typedef struct {
    unsigned char *data;
    unsigned int flags;
    unsigned short uv, rgb, tpage, clut;
    void *offsets;
} BattleShards;

/* A cell of the pit between two rings and two spokes: its corners and its packets (by frame). */
typedef struct {
    SVECTOR *v[4];
    POLY_GT4 q[2];
} KnightsCell;

/* The pit: 17 rings of 32 points from the middle out, the cells, and each ring's colour. */
typedef struct {
    SVECTOR v[17][32];
    KnightsCell cells[16][32];
    unsigned int rgb[17];
} KnightsPit;

/* A shard drawer's scratch: the triangle about its middle. */
typedef struct {
    SVECTOR v[4];
    SVECTOR mid;
} KnightsShardScratch;

/* A clipped quad drawer's scratch: the corners and where they land on screen. */
typedef struct {
    SVECTOR v[4];
    DVECTOR sxy[4];
} KnightsQuadScratch;

/* A model part's polygons, after its vertices: textured triangles and quads, gouraud triangles and quads. Vertices
 * are byte offsets into the part's vertices. */
typedef struct {
    short v[3];
    unsigned char grey, pad7;
    unsigned int uv0; /* and the CLUT */
    unsigned short uv1, uv2;
} KnightsFT3;

typedef struct {
    short v[4];
    unsigned int uv0;
    unsigned short uv1, uv2, uv3;
    unsigned char grey, pad13;
} KnightsFT4;

typedef struct {
    short v[3], pad6;
    unsigned int rgb[3];
} KnightsG3;

typedef struct {
    short v[4];
    unsigned int rgb[4];
} KnightsG4;

/* The eye or the point it looks at as the camera script moves it (0x2C bytes). */
typedef struct {
    short op;     /* the move running: 2 a line, 3 round the other point, 4 accelerating, 5 eased, 6/7 eased and
                   * bowed sideways, 11 none */
    short frames; /* left */
    int dist;     /* from the other point; 5-7: the ease's progress */
    int step;
    short actor; /* a knight followed, -1 none */
    short bone;
    SVECTOR pos;  /* from the knight's point while one is followed */
    SVECTOR from; /* where a move started; 4: its acceleration */
    SVECTOR vel;  /* a step; 5-7: the whole move */
    short ease;
    short swing; /* 6/7: how far the move bows out sideways */
} KnightsCam;

/* The scratchpad as the camera script uses it: b overlaps a's z, as in the game. */
#define CAM_A ((SVECTOR *)0x1F800004)
#define CAM_B ((SVECTOR *)0x1F800008)
#define CAM_C ((VECTOR *)0x1F800010)

/* The camera script's task (always slot 99, so it runs after every other task). */
typedef struct {
    short state, frame;
    int pad4[2];
    short *script;
    MATRIX *m; /* the script's points are under it; none: in the world */
    short actor; /* set, never read */
} KnightsCamTask;

/* The scratchpad as the pit's drawers use it. */
typedef struct {
    SVECTOR a, b, c;
    long otz, p, flag;
} KnightsPitScratch;

typedef struct {
    short state, frame;
} KnightsTask;

/* The camera's shake: up and down by size, growing over in frames, holding, dying away over out. */
typedef struct {
    short state, frame;
    short size, in, hold, out;
} KnightsShake;

/* The drawers' GTE steps (alex.c's), one asm statement per register move as the game's code has them; the moves
 * clobber memory, as the game reloads its scratch pointers after each. */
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
#define gte_mv12(v) __asm__ volatile("move $12, %0" : : "r"(v) : "$12", "$15", "memory")
#define gte_mv13(v) __asm__ volatile("move $13, %0" : : "r"(v) : "$13", "memory")
#define gte_mv14(v) __asm__ volatile("move $14, %0" : : "r"(v) : "$14", "memory")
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
#define gte_stsxy(p)                                                                                                   \
    {                                                                                                                  \
        gte_mv12(p);                                                                                                   \
        __asm__ volatile("swc2 $14, 0($12)" : : : "memory");                                                           \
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
#endif

extern void (*D_80161EF0[100])(void); /* the effect tasks' functions */
extern void *D_8016209C; /* the stage's section 1 */
extern short D_80162084;
extern BattleVec D_80158D00, D_801031E8; /* the camera's eye and the point it looks at */

MATRIX *TransposeMatrix(MATRIX *m0, MATRIX *m1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int VectorNormalS(VECTOR *v0, SVECTOR *v1);
int SquareRoot0(int a);
long RotAverage4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                 long *p, long *flag);
long RotTransPers3(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, long *sxy0, long *sxy1, long *sxy2, long *p, long *flag);
int rsin(int a);
int rcos(int a);
void ReadGeomOffset(long *x, long *y);
void SetGeomOffset(int x, int y);
void func_80044AC0(DR_ENV *dr, DRAWENV *env);     /* SetDrawEnv */
void func_80044978(DR_AREA *p, RECT *r);          /* SetDrawArea */
void func_800449FC(DR_OFFSET *p, short *ofs);     /* SetDrawOffset */

extern SVECTOR knights_pit_rot;  /* the pit's turn */
extern MATRIX knights_pit_matrix;   /* the pit's matrix */
extern MATRIX knights_sprite_m;   /* a sprite's matrix */
extern BattleDraw knights_stage_draw; /* the stage, drawn into the pit's texture */
extern TILE knights_clear_tile;     /* clears the texture */
extern POLY_FT4 knights_texture_quad;
extern SVECTOR *knights_lowered_scratch; /* scratch: a reflected quad's corners */
extern KnightsShardScratch *knights_shard_scratch;
extern KnightsQuadScratch *knights_clip_scratch;
extern KnightsPit *knights_pit;
extern int knights_pit_buffer; /* which of the cells' two packets */
extern KnightsPitScratch *knights_pit_scratch;
extern MATRIX knights_top_view;   /* the pit seen from straight above */
extern MATRIX knights_flatten;   /* flattens the stage */
extern RECT knights_texture_rect;     /* the pit's texture in VRAM */
extern DR_ENV knights_draw_env;
extern DR_AREA knights_draw_area;
extern DR_OFFSET knights_draw_offset;
extern short knights_offset[2];
extern KnightsCam knights_eye; /* the eye */
extern KnightsCam knights_target; /* the point it looks at */
extern KnightsCam *knights_cam_cur, *knights_cam_other; /* the one a script step moves, and the other */
extern MATRIX knights_camera;   /* the camera */
extern short knights_script_vars[];  /* the camera script's variables */

/* libgte's colour vector. */
typedef struct {
    unsigned char r, g, b, cd;
} CVECTOR;

/* A skeleton as the summon's file has it: the bones after the first, each on its parent. */
typedef struct {
    short parent, length;
    int part; /* from the skeleton, 0 none; the top bit a flag */
} KnightsJoint;
typedef struct {
    short count;
    short pad2;
    KnightsJoint bones[1];
} KnightsSkeleton;

/* A body the file poses itself (a knight; 0xBD4 bytes, knights_bodies[]): a skeleton of up to 50 bones, their lengths and
 * parts, an animation. */
typedef struct {
    unsigned short flags; /* 1: placed in the screen's frame, not the summon's */
    short pad2[0x11];
    SVECTOR aim; /* look 0: its turn; look 1: the point it faces (from pos); look 2: the way it faces, negated */
    SVECTOR pos;
    short pad34[2];
    SVECTOR seen; /* its place in the camera's frame */
    BattleNode bones[50];
    SVECTOR rot;
    short lengths[50];
    void *parts[50];
    unsigned char *anim;
    int anim_pos; /* -1 once the animation ended */
    short count;  /* bones */
    short scale;
    short look; /* how aim turns it */
    short shade;
    int xBAC;
    short bone; /* the one effects come from */
    short padBB2;
    MATRIX m;
} KnightsBody;

/* A spark (a square of state texels from u, v), a mote or a glint: flying at d. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short dx, dy, dz;
    short pad12[6];
    unsigned char u, v;
} KnightsSpark;

/* A task that runs a body. */
typedef struct {
    short state, frame;
    SVECTOR v; /* where it is placed */
    short padC[4];
    KnightsBody *body;
} KnightsBodyTask;

/* A target lifted off the floor and rocked; restored at the end. */
typedef struct {
    short actor, frame;
    SVECTOR pos; /* the actor's, to restore */
    short phase, speed;
    short rise; /* over the floor */
    short pad12[5];
    unsigned short flags; /* the actor's flags25, to restore */
} KnightsLift;

/* A blade on a bone: its two ends and its trail's colour. */
typedef struct {
    SVECTOR base, tip;
    CVECTOR color;
} KnightsBlade;

/* A blade's trail: a band from where its ends were last frame to where they are, for frames. */
typedef struct {
    short state, frame;
    SVECTOR base, tip; /* last frame's, on the screen's frame */
    KnightsBlade *blade;
    KnightsBody *body;
    short frames;
} KnightsTrail;

/* A ring shape's look: its model, frames and the eases of its scale, shade and spin. */
typedef struct {
    void *model;
    short frames;
    short scale0, scale1, scale_ease;
    short xC;
    short shade_ease;
    short spin, spin_ease;
    SVECTOR rot;
} KnightsShape;

typedef struct {
    short state, frame;
    SVECTOR pos;
    KnightsShape *shape;
} KnightsRing;

/* A thing at pos turned by rot. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR rot;
} KnightsSpin;

/* The scratchpad as most parts use it. */
typedef struct {
    SVECTOR v;
    VECTOR scale;
    MATRIX m, m2;
} KnightsScratch;

typedef struct {
    SVECTOR v;
    MATRIX m;
} KnightsAim;

/* libgpu's three-point gouraud line. */
typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char r1, g1, b1, p1;
    short x1, y1;
    unsigned char r2, g2, b2, p2;
    short x2, y2;
    unsigned int pad;
} LINE_G3;

/* A flipbook as battle_draw_sprite_set draws it (BATTLE.X's). */
typedef struct {
    unsigned char *data;
    unsigned int rgbc;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1);
MATRIX *MulMatrix2(MATRIX *m0, MATRIX *m1);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
void DpqColor(CVECTOR *v0, long p, CVECTOR *v1);
void AddPrim(void *ot, void *p);
int battle_anim_step(BattleNode *bone, int pos, short count, unsigned char *anim);
void battle_matrix_position(MATRIX *src, SVECTOR *out);
void battle_add_draw_mode(void *ot, unsigned short tpage);
void battle_look_at(MATRIX *m, SVECTOR *eye, SVECTOR *at, VECTOR *up);
void battle_wait_flag(void);
BattleHitRequest *battle_new_hit_request(int kind);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_fade_in(int n);
void battle_fade_out(int n);

extern unsigned char D_801517F0[]; /* by hit: the actor */

MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_matrix_relative(MATRIX *a, MATRIX *b, MATRIX *out);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);

extern int knights_next_body; /* the next body */
extern int knights_next_hit; /* the next hit */
extern BattleSpriteSet knights_mote_set; /* the motes */
extern BattleDraw knights_ring_draw; /* the rings */
extern BattleDraw knights_part_draw; /* the bodies' parts */
extern unsigned char knights_mote_book[]; /* the motes' flipbook: +4 its frames */
extern short knights_body_bones[]; /* by body: the bone its effects come from */
extern int knights_body_xBAC[]; /* by body */
extern struct {
    SVECTOR at, eye;
} knights_body_cameras[]; /* by body: the camera */
extern VECTOR D_800E7D10; /* up */
extern short knights_targets; /* the targets, a bit each */
extern KnightsScratch *knights_lift_work, *knights_body_work, *knights_ring_work, *knights_swing_work, *knights_flare_work, *knights_halo_work; /* the scratchpad */
extern BattleSpriteSet knights_glint_set; /* the glints */
extern unsigned char knights_glint_book[]; /* the glints' flipbook: +4 its frames */
extern BattleDraw knights_flare_draw; /* the flare */
extern BattleSpriteSet knights_halo_set; /* the halo's glints */
extern KnightsAim *knights_rise_work, *knights_raise_work; /* the scratchpad */
extern struct {
    SVECTOR v, d, rot;
    MATRIX m;
} *knights_hand_work; /* the scratchpad */
extern SVECTOR knights_flare_places[]; /* the flares' places */
extern KnightsBody knights_bodies[2]; /* the knights' bodies */
extern struct {
    long otz, p, flag;
} *knights_spark_work; /* the scratchpad */
extern SVECTOR knights_wisp_points[3]; /* a wisp's points */
extern struct {
    MATRIX m;
    long otz, p, flag;
} *knights_wisp_work; /* the scratchpad */
extern BattleDraw knights_floor_draw; /* the floor */
extern MATRIX knights_floor_stretch; /* the floor's stretch */
extern struct {
    SVECTOR v;
    MATRIX m, m2;
} *knights_floor_work; /* the scratchpad */
extern MATRIX knights_screen_frame; /* the screen's frame */
extern struct {
    long otz, p, flag;
    SVECTOR base, tip; /* the blade's ends this frame */
    SVECTOR q0, q1; /* a step of the band */
    SVECTOR mid;
    SVECTOR last0, last1; /* the step before */
    VECTOR v;
    int pad54[4];
    MATRIX m;
    CVECTOR c;
} *knights_trail_work; /* the scratchpad */
extern BattleDraw knights_shadow_draw; /* a lifted target's shadow */
extern short knights_stacked; /* the targets that rock with another's lift, a bit each */
extern unsigned char knights_stacked_with[10]; /* by actor: the target it stands with, whose lift it rocks with */
extern int knights_spark_count; /* sparks thrown, in 256ths (counted, never read) */
extern int knights_swing_radius, knights_swing_angle; /* a swing: its radius and angle */
extern int knights_raise_radius, knights_raise_angle; /* another */
extern KnightsLift *knights_lifts[]; /* by actor: its lift */
extern SVECTOR knights_hit_points[10]; /* each target's hit point */
extern KnightsShape knights_ring1_shape, knights_ring2_shape;
extern KnightsBlade knights_swing_blade, knights_rise_blade1, knights_rise_blade2, knights_raise_blade1, knights_raise_blade2;
/* Scratch for a scaled draw. */
typedef struct {
    VECTOR scale;
    MATRIX m;
} KnightsScale;

/* A shard: flies from pos along move, tumbling, and shrinks away over 30 frames. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR move;
    union {
        unsigned char b[4]; /* in 16ths of the angle unit */
        int all;
    } rot;
    unsigned char spin[4];
    short size;
} KnightsFlyingShard;

/* A glass layer's settings. */
typedef struct {
    CVECTOR rgb;
    SVECTOR rot;
    SVECTOR spin;
    VECTOR scale;
    short in, hold, out; /* frames of fading in, held, fading out */
    short speed; /* scroll a frame */
    short z, count, kind, scroll;
} KnightsGlass;

typedef struct {
    short state, frame;
    KnightsGlass *glass;
} KnightsGlassTask;

/* A streak: falls from dist out at angle toward the middle and thins out over 10 frames. */
typedef struct {
    short state, frame;
    short pad4[4];
    short dist, xE;
    short angle;
} KnightsStreak;

extern int knights_swing2_radius, knights_swing2_angle; /* the knight's swing: radius and angle */
extern KnightsAim *knights_swing2_scratch, *knights_glide_scratch;
extern KnightsScratch *knights_orbit_scratch, *knights_dive_scratch, *knights_rubble_scratch, *knights_slam_scratch, *knights_arc_scratch, *knights_charge_scratch, *knights_streak_scratch;
/* flashes' settings (knights_ring's) */
extern KnightsShape knights_swing2_flash, knights_rise2_flash, knights_glide_flash, knights_glide_flash2, knights_point_flash, knights_arc_flash, knights_fall_flash1;
extern KnightsShape knights_fall_flash2, knights_fall_flash3, knights_charge_flash, knights_charge_flash2, knights_last_flash;
/* trails' settings (knights_trail's) */
extern KnightsBlade knights_swing2_trail, knights_rise2_trail, knights_glide_trail, knights_orbit_trail, knights_orbit_trail2, knights_dive_trail, knights_dive_trail2;
extern KnightsBlade knights_slam_trail, knights_slam_trail2, knights_arc_trail, knights_arc_trail2, knights_fall_trail, knights_charge_trail, knights_last_trail;
extern SVECTOR knights_burst_pos, knights_orbit_turn, knights_dive_turn, knights_rubbles_from, knights_rubbles_away, knights_slam_turn, knights_arc_turn;
extern SVECTOR knights_fall_flash_pos, knights_charge_turn;
extern SVECTOR knights_beam_end1, knights_beam_end2; /* the beam's ends */
extern SVECTOR *knights_rubbles_scratch, *knights_fall_scratch;
extern BattleDraw knights_burst_draw, knights_burst_ring_draw, knights_rubble_draw, knights_puff_draw, knights_screen_flash_draw, knights_beam_draw, knights_streak_draw;
extern MATRIX knights_screen_flash_matrix, knights_beam_matrix; /* the flash's and the beam's scale */
extern struct {
    MATRIX a, b; /* at the beam's two ends */
    long flag;
} *knights_beam_scratch;
extern MATRIX knights_glass_place; /* where the glass sits */
extern BattleShards knights_glass_shards, knights_glass_shards1, knights_glass_shards2; /* the glass, three ways */
extern SVECTOR knights_glass_offsets[288]; /* the glass's offsets, a polygon each */
extern void *knights_packet; /* the packets of the first two layers */
extern int knights_glass_layers; /* layers drawn */
extern struct {
    CVECTOR rgb;
    unsigned char pad4[8];
    MATRIX m;
    long ofx, ofy; /* the screen offset put back */
} *knights_glass_scratch;
extern int knights_streak_owed; /* streaks owed, in 256ths */
extern KnightsScale *knights_burst_ring_scratch;

long ReadGeomScreen(void);
void SetGeomScreen(long h);
void *battle_draw_shards(BattleShards *s, unsigned int *ot, int shift, void *packet);

/* A dust mote's task: swept round by angle, its height easing with the frame. */
typedef struct {
    short state, frame;
    short pad4[4];
    short size;
    short padE;
    short angle;
} KnightsMote;

/* A fade's task: up over in frames, holding hold, down over out. */
typedef struct {
    short state, frame;
    short in, hold, out;
} KnightsFade;

/* A spinning piece: turned by rot, stepped by spin each frame, faded by in, hold and out; kind picks the model. */
typedef struct {
    SVECTOR rot;
    SVECTOR spin;
    short in, hold, out;
    short kind;
} KnightsPiece;

/* A piece's task: at pos, the piece's record from piece. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC[4];
    KnightsPiece *piece;
} KnightsPieceTask;

/* A screen sprite as knights_add_sprite packs it. */
typedef struct {
    short x, y;
    short u, v;
    short w, h;
    unsigned char r, g, b, code;
    unsigned short tpage, clut;
} KnightsSprite;

/* libgpu's SPRT, its words as the code writes them, and the mode before it. */
typedef struct {
    unsigned int tag;
    unsigned int rgbc;
    unsigned int xy;
    unsigned char u, v;
    unsigned short clut;
    unsigned int wh;
    DR_MODE mode;
} KnightsSprt;

/* A shard a target breaks into: a triangle of the model, turned and scaled; time is when it flies. */
typedef struct {
    short time;
    short scale, shrink;
    short pad6;
    SVECTOR pos, v, rot, spin;
} KnightsShard;

/* The shards, then their matrices and colours, then two ordering tables to draw them in. */
typedef struct {
    KnightsShard shards[273];
    MATRIX m[273];
    unsigned int rgb[273];
    unsigned int ot[2][0x1000];
} KnightsShards;

/* A sound task: plays its three at the 0x40 pan on frame delay (state holds it till then). */
typedef struct {
    short delay, frame;
    short a, b, c;
} KnightsSounds;

extern unsigned char D_800F8380;
extern short D_800F5B74; /* battle_scene.c's eased value */
extern struct {
    unsigned char r, g, b;
} D_800F5B70; /* the stage's fog colour */
extern unsigned char knights_hoop_model0[], knights_hoop_model1[]; /* the ring's models */
extern int knights_shard_tris_at; /* where the triangles start in the model below */
extern unsigned char knights_shard_model[]; /* the model the targets break into */
extern int knights_images[]; /* the file's images: offsets to a TIM and to three RECTs with their pixels */
extern int *knights_knight_files[2]; /* the knights' model files */
extern short D_801EC4E8[]; /* the camera script */
extern BattleDraw knights_dust_draw; /* a dust mote */
extern KnightsScratch *knights_dust_place;
extern int knights_dust_count; /* the motes' count, in 256ths */
extern KnightsSprite knights_glow_band; /* the glow's band */
extern int knights_glow_scroll; /* its scroll */
extern BattleDraw knights_dome_draw; /* the dome */
extern KnightsScale *knights_dome_place;
extern BattleDraw knights_piece_draw0, knights_piece_draw1; /* the pieces */
extern KnightsScale *knights_piece_place;
extern BattleDraw knights_hoop_draw; /* the ring */
extern KnightsScratch *knights_hoop_place;
extern KnightsGlass D_801ECF10[2], D_801ECF78[2], D_801ECFE0, D_801ED014, D_801ED07C; /* glass layers */
extern KnightsPiece knights_piece0, knights_piece1;
extern KnightsScale *knights_shard_place_spin, *knights_shard_place_fly;
extern KnightsScratch *knights_shard_place;
extern BattleDraw knights_shard_draw; /* a shard */
extern int knights_shard_ot; /* which ordering table */
extern TILE knights_shard_fades[2]; /* the fade over the shards */
extern int knights_knight; /* which knight's model */
extern int knights_packet_turn; /* which packet buffer */
extern BattleDraw *knights_piece_drawn;
extern KnightsShards knights_shard_buffer;
extern unsigned char knights_packets[2][0x5A00]; /* the packets of this frame and the last */
extern short knights_hit_mask; /* the targets and the enemies standing where one does */
extern unsigned char knights_flags_before[10]; /* the actors' flags25 before */
extern KnightsShard *knights_shard_list;
extern MATRIX *knights_shard_matrices;
extern unsigned int *knights_shard_colours;
extern unsigned int *knights_shard_ots;

void AddPrims(void *ot, void *head, void *tail); /* a reversed table: its head is its last entry */
void func_80044A68(void *p, int dfe, int dtd, int tpage, RECT *tw); /* SetDrawMode */
void func_80044244(unsigned int *ot, int n); /* ClearOTagR */
void func_8001C3C4(SVECTOR *a, SVECTOR *b); /* an empty stub in the exe */
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
int OuterProduct0(VECTOR *v0, VECTOR *v1, VECTOR *v2);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_queue_load_image(RECT *rect, void *p);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
void battle_ease_start(int to, int n);
int battle_task60_start(void (*fn)(void));
void battle_proc_party_hide(void);

unsigned int *knights_draw_part(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p);
unsigned int *knights_draw_lowered(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p, int dy, int flip);
unsigned int *knights_draw_shards(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p, MATRIX *m, unsigned int *rgb);
unsigned int *knights_draw_clipped(BattleShards *d, unsigned int *ot, int depth, unsigned int *p);
int knights_ease(int x, int k);
void knights_camera_task(void);
void knights_pit_shape(int depth, int outer, int inner);
void knights_pit_task(void);
void knights_spark_task(void);
void knights_trail_task(void);
void knights_rise_task(void);
void knights_halo_task(void);
void knights_screen_flash_task(void);
void knights_dust_task(void);
void knights_dusts_task(void);
void knights_begin(int targets, int attacker);

void knights_start(int targets, int attacker)
{
    knights_begin(targets, attacker);
}

/* A matrix at pos under the camera, scaled, pushed push units away from the eye; set as the GTE's. */
MATRIX *knights_sprite_matrix(SVECTOR *pos, short scale, int push)
{
    VECTOR n;
    long flag;

    knights_sprite_m.m[0][0] = knights_sprite_m.m[1][1] = knights_sprite_m.m[2][2] = scale;
    SetRotMatrix(&knights_camera);
    SetTransMatrix(&knights_camera);
    RotTrans(pos, (VECTOR *)knights_sprite_m.t, &flag);
    if (push) {
        VectorNormal((VECTOR *)knights_sprite_m.t, &n);
        knights_sprite_m.t[0] += push * n.vx >> 12;
        knights_sprite_m.t[1] += push * n.vy >> 12;
        knights_sprite_m.t[2] += push * n.vz >> 12;
    }
    SetRotMatrix(&knights_sprite_m);
    SetTransMatrix(&knights_sprite_m);
    return &knights_sprite_m;
}

/* Where an actor's bone is in the camera's space. */
void knights_actor_bone_view(int actor, int bone, SVECTOR *out)
{
    MATRIX t;

    out->vx = D_801518E4[actor].bones[bone].m.t[0] - knights_camera.t[0];
    out->vy = D_801518E4[actor].bones[bone].m.t[1] - knights_camera.t[1];
    out->vz = D_801518E4[actor].bones[bone].m.t[2] - knights_camera.t[2];
    TransposeMatrix(&knights_camera, &t);
    ApplyMatrixSV(&t, out, out);
}

/* Where a node is in the camera's space. */
void knights_node_view(BattleNode *n, SVECTOR *out)
{
    MATRIX t;

    out->vx = n->m.t[0] - knights_camera.t[0];
    out->vy = n->m.t[1] - knights_camera.t[1];
    out->vz = n->m.t[2] - knights_camera.t[2];
    TransposeMatrix(&knights_camera, &t);
    ApplyMatrixSV(&t, out, out);
}

/* Draws a model part (BattleDraw, as battle_draw_part takes it) into ot, each polygon at its average depth >> (14 -
 * depth): its textured triangles and quads, then its gouraud triangles and quads. */
#ifdef NON_MATCHING
/* alex.c's alex_draw_part, the same code and parked there too: registers throughout. */
unsigned int *knights_draw_part(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p)
{
    long flag, opz, otz;
    unsigned int c;
    unsigned char *verts;
    union {
        short *s;
        KnightsFT3 *ft3;
        KnightsFT4 *ft4;
        KnightsG3 *g3;
        KnightsG4 *g4;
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
        ((POLY_G3 *)p)->tag = 0x06000000;
        gte_stotz(&otz);
        addPrim(ot + (otz >> (14 - depth)), p);
        gte_stsxy3(&((POLY_G3 *)p)->x0, &((POLY_G3 *)p)->x1, &((POLY_G3 *)p)->x2);
        if (d->shade) {
            gte_ldrgb3(&at.g3->rgb[0], &at.g3->rgb[1], &at.g3->rgb[2]);
            gte_lddp(d->shade);
            gte_dpct();
            gte_strgb3(&((POLY_G3 *)p)->r0, &((POLY_G3 *)p)->r1, &((POLY_G3 *)p)->r2);
        } else {
            *(unsigned int *)&((POLY_G3 *)p)->r0 = at.g3->rgb[0];
            *(unsigned int *)&((POLY_G3 *)p)->r1 = at.g3->rgb[1];
            *(unsigned int *)&((POLY_G3 *)p)->r2 = at.g3->rgb[2];
        }
        if (d->flags & 8)
            ((POLY_G3 *)p)->code |= 2;
        p = (unsigned int *)((POLY_G3 *)p + 1);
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
        gte_stsxy3(&((POLY_G4 *)p)->x0, &((POLY_G4 *)p)->x1, &((POLY_G4 *)p)->x2);
        gte_ldv0(verts + at.g4->v[3]);
        gte_rtps();
        gte_stsxy(&((POLY_G4 *)p)->x3);
        gte_avsz4();
        gte_stotz(&otz);
        ((POLY_G4 *)p)->tag = 0x08000000;
        addPrim(ot + (otz >> (14 - depth)), p);
        if (d->shade) {
            gte_ldrgb3(&at.g4->rgb[0], &at.g4->rgb[1], &at.g4->rgb[2]);
            gte_lddp(d->shade);
            gte_dpct();
            gte_strgb3(&((POLY_G4 *)p)->r0, &((POLY_G4 *)p)->r1, &((POLY_G4 *)p)->r2);
            gte_ldrgb(&at.g4->rgb[3]);
            gte_lddp(d->shade);
            gte_dpcs();
            gte_strgb(&((POLY_G4 *)p)->r3);
        } else {
            *(unsigned int *)&((POLY_G4 *)p)->r0 = at.g4->rgb[0];
            *(unsigned int *)&((POLY_G4 *)p)->r1 = at.g4->rgb[1];
            *(unsigned int *)&((POLY_G4 *)p)->r2 = at.g4->rgb[2];
            *(unsigned int *)&((POLY_G4 *)p)->r3 = at.g4->rgb[3];
        }
        if (d->flags & 8)
            ((POLY_G4 *)p)->code |= 2;
        p = (unsigned int *)((POLY_G4 *)p + 1);
    }
    return p;
}
#else
INCLUDE_ASM("asm/magic/knights/nonmatchings/knights", knights_draw_part);
#endif

/* Draws a model part's quads (it has no triangles) moved down by dy, each into the low list if any of its first three
 * corners is below the floor, else the high one; flip turns the texture upside down. ot and depth are not used. */
#ifdef NON_MATCHING
/* Registers: the game spills the page to the stack (a frame 8 bytes bigger) and keeps the count in s3; libgte's inline
 * macros (splat calls it hand-written for its cfc2). */
unsigned int *knights_draw_lowered(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p, int dy, int flip)
{
    unsigned char *verts = (unsigned char *)d->model + 4;
    unsigned char *polys = verts + *(int *)d->model;
    POLY_FT4 *q = (POLY_FT4 *)p;
    SVECTOR *a, *b, *c;
    unsigned int rgb, *z;
    unsigned short tpage;
    long flag, opz;
    short *v;
    int n, i;

    polys += 2;
    tpage = d->tpage | (*(unsigned short *)polys & 0x19F);
    polys += 2;
    n = *(short *)polys;
    polys += 4;
    v = (short *)polys;
    a = (SVECTOR *)(verts + v[0]);
    b = (SVECTOR *)(verts + v[1]);
    c = (SVECTOR *)(verts + v[2]);
    for (i = 0; i < n; i++, v += 10) {
        knights_lowered_scratch[0].vx = a->vx;
        knights_lowered_scratch[0].vy = a->vy + dy;
        knights_lowered_scratch[0].vz = a->vz;
        knights_lowered_scratch[1].vx = b->vx;
        knights_lowered_scratch[1].vy = b->vy + dy;
        knights_lowered_scratch[1].vz = b->vz;
        knights_lowered_scratch[2].vx = c->vx;
        knights_lowered_scratch[2].vy = c->vy + dy;
        knights_lowered_scratch[2].vz = c->vz;
        gte_ldv3(&knights_lowered_scratch[0], &knights_lowered_scratch[1], &knights_lowered_scratch[2]);
        gte_rtpt();
        if (knights_lowered_scratch[0].vy > 0 || knights_lowered_scratch[1].vy > 0 || knights_lowered_scratch[2].vy > 0)
            z = &D_801517C0->tail[2];
        else
            z = &D_801517C0->tail[5];
        a = (SVECTOR *)(verts + v[10]);
        c = (SVECTOR *)(verts + v[12]);
        b = (SVECTOR *)(verts + v[11]);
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
        gte_stsxy3(&q->x0, &q->x1, &q->x2);
        knights_lowered_scratch[3].vx = ((SVECTOR *)(verts + v[3]))->vx;
        knights_lowered_scratch[3].vy = ((SVECTOR *)(verts + v[3]))->vy + dy;
        knights_lowered_scratch[3].vz = ((SVECTOR *)(verts + v[3]))->vz;
        gte_ldv0(&knights_lowered_scratch[3]);
        gte_rtps();
        gte_stsxy(&q->x3);
        q->tag = 0x09000000;
        addPrim(z, q);
        *(unsigned int *)&q->u0 = *(unsigned int *)&v[4];
        *(unsigned short *)&q->u1 = v[6];
        *(unsigned short *)&q->u2 = v[7];
        *(unsigned short *)&q->u3 = v[8];
        if (flip) {
            q->v0 = ~(q->v0 + 2);
            q->v1 = ~(q->v1 + 2);
            q->v2 = ~(q->v2 + 2);
            q->v3 = ~(q->v3 + 2);
        }
        q->tpage = tpage;
        if (d->flags & 0x80) {
            rgb = ((unsigned char *)v)[0x12];
            rgb = rgb << 16 | rgb << 8 | 0x2C000000 | rgb;
            if (d->shade) {
                gte_ldrgb(&rgb);
                gte_lddp(d->shade);
                gte_dpcs();
                gte_strgb(&q->r0);
                q->code = 0x2C;
            } else
                *(unsigned int *)&q->r0 = rgb;
        } else {
            rgb = d->shade & 0xFF;
            *(unsigned int *)&q->r0 = rgb << 16 | rgb << 8 | 0x2C000000 | rgb;
        }
        if (d->flags & 8)
            q->code |= 2;
        q++;
    }
    return (unsigned int *)q;
}
#else
INCLUDE_ASM("asm/magic/knights/nonmatchings/knights", knights_draw_lowered);
#endif

/* Draws a model part's triangles as shards, each turned about its own middle by its own matrix (m, one a triangle)
 * and flat in its own colour (rgb, one a triangle). */
#ifdef NON_MATCHING
/* Registers: the game keeps the matrix pointer in a2 and the count in s4, this C them in s-registers (one more saved,
 * a bigger frame); libgte's inline macros. */
unsigned int *knights_draw_shards(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p, MATRIX *m, unsigned int *rgb)
{
    unsigned char *verts = (unsigned char *)d->model + 4;
    short *v = (short *)(verts + *(int *)d->model);
    POLY_F3 *t = (POLY_F3 *)p;
    SVECTOR *a, *b, *c;
    long flag, opz, otz;
    int n, i, shift = 14 - depth;

    n = *v;
    v += 2;
    a = (SVECTOR *)(verts + v[0]);
    c = (SVECTOR *)(verts + v[2]);
    b = (SVECTOR *)(verts + v[1]);
    for (i = 0; i < n; i++, rgb++) {
        knights_shard_scratch->mid.vx = (a->vx + b->vx + c->vx) / 3;
        knights_shard_scratch->mid.vy = (a->vy + b->vy + c->vy) / 3;
        knights_shard_scratch->mid.vz = (a->vz + b->vz + c->vz) / 3;
        knights_shard_scratch->v[0].vx = a->vx - knights_shard_scratch->mid.vx;
        knights_shard_scratch->v[0].vy = a->vy - knights_shard_scratch->mid.vy;
        knights_shard_scratch->v[0].vz = a->vz - knights_shard_scratch->mid.vz;
        knights_shard_scratch->v[1].vx = b->vx - knights_shard_scratch->mid.vx;
        knights_shard_scratch->v[1].vy = b->vy - knights_shard_scratch->mid.vy;
        knights_shard_scratch->v[1].vz = b->vz - knights_shard_scratch->mid.vz;
        knights_shard_scratch->v[2].vx = c->vx - knights_shard_scratch->mid.vx;
        knights_shard_scratch->v[2].vy = c->vy - knights_shard_scratch->mid.vy;
        knights_shard_scratch->v[2].vz = c->vz - knights_shard_scratch->mid.vz;
        gte_SetRotMatrix(m);
        gte_SetTransMatrix(m);
        m++;
        gte_ldv3(&knights_shard_scratch->v[0], &knights_shard_scratch->v[1], &knights_shard_scratch->v[2]);
        gte_rtpt();
        v += 8;
        a = (SVECTOR *)(verts + v[0]);
        c = (SVECTOR *)(verts + v[2]);
        b = (SVECTOR *)(verts + v[1]);
        gte_stflg(&flag);
        if (flag & 0x60000)
            continue;
        gte_nclip();
        gte_stopz(&opz);
        if (opz <= 0)
            continue;
        gte_avsz3();
        t->tag = 0x04000000;
        gte_stotz(&otz);
        addPrim(&ot[otz >> shift], t);
        gte_stsxy3(&t->x0, &t->x1, &t->x2);
        *(unsigned int *)&t->r0 = *rgb;
        t++;
    }
    return (unsigned int *)t;
}
#else
INCLUDE_ASM("asm/magic/knights/nonmatchings/knights", knights_draw_shards);
#endif

/* Draws a model part's quads (it has no triangles) moved along z by its first offset's z, skipping those wholly off screen; their
 * texture coordinates are doubled, and flags 0x200 turns the texture upside down. */
#ifdef NON_MATCHING
/* Registers and scheduling throughout (libgte's inline macros, splat calls it hand-written for its cfc2); 398
 * instructions to the game's 402. */
unsigned int *knights_draw_clipped(BattleShards *d, unsigned int *ot, int depth, unsigned int *p)
{
    unsigned char *verts = d->data + 4;
    short *v = (short *)(verts + *(int *)d->data);
    POLY_FT4 *q = (POLY_FT4 *)p;
    SVECTOR *a, *b, *c;
    long flag, opz, otz;
    unsigned int rgb;
    int n, i, z;

    v += 2;
    n = *v;
    v += 2;
    a = (SVECTOR *)(verts + v[0]);
    b = (SVECTOR *)(verts + v[1]);
    c = (SVECTOR *)(verts + v[2]);
    z = ((SVECTOR *)d->offsets)->vz;
    for (i = 0; i < n; i++, v += 10) {
        knights_clip_scratch->v[0].vx = a->vx;
        knights_clip_scratch->v[0].vy = a->vy;
        knights_clip_scratch->v[0].vz = a->vz + z;
        knights_clip_scratch->v[1].vx = b->vx;
        knights_clip_scratch->v[1].vy = b->vy;
        knights_clip_scratch->v[1].vz = b->vz + z;
        knights_clip_scratch->v[2].vx = c->vx;
        knights_clip_scratch->v[2].vy = c->vy;
        knights_clip_scratch->v[2].vz = c->vz + z;
        gte_ldv3(&knights_clip_scratch->v[0], &knights_clip_scratch->v[1], &knights_clip_scratch->v[2]);
        gte_rtpt();
        a = (SVECTOR *)(verts + v[10]);
        c = (SVECTOR *)(verts + v[12]);
        b = (SVECTOR *)(verts + v[11]);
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
        gte_stsxy3(&knights_clip_scratch->sxy[0], &knights_clip_scratch->sxy[1], &knights_clip_scratch->sxy[2]);
        knights_clip_scratch->v[3].vx = ((SVECTOR *)(verts + v[3]))->vx;
        knights_clip_scratch->v[3].vy = ((SVECTOR *)(verts + v[3]))->vy;
        knights_clip_scratch->v[3].vz = ((SVECTOR *)(verts + v[3]))->vz + z;
        gte_ldv0(&knights_clip_scratch->v[3]);
        gte_rtps();
        gte_stsxy(&knights_clip_scratch->sxy[3]);
        if (knights_clip_scratch->sxy[0].vx < 0 && knights_clip_scratch->sxy[1].vx < 0 && knights_clip_scratch->sxy[2].vx < 0 &&
            knights_clip_scratch->sxy[3].vx < 0)
            continue;
        if (knights_clip_scratch->sxy[0].vx > 320 && knights_clip_scratch->sxy[1].vx > 320 && knights_clip_scratch->sxy[2].vx > 320 &&
            knights_clip_scratch->sxy[3].vx > 320)
            continue;
        if (knights_clip_scratch->sxy[0].vy < 0 && knights_clip_scratch->sxy[1].vy < 0 && knights_clip_scratch->sxy[2].vy < 0 &&
            knights_clip_scratch->sxy[3].vy < 0)
            continue;
        if (knights_clip_scratch->sxy[0].vy > 166 && knights_clip_scratch->sxy[1].vy > 166 && knights_clip_scratch->sxy[2].vy > 166 &&
            knights_clip_scratch->sxy[3].vy > 166)
            continue;
        *(unsigned int *)&q->x0 = *(unsigned int *)&knights_clip_scratch->sxy[0];
        *(unsigned int *)&q->x1 = *(unsigned int *)&knights_clip_scratch->sxy[1];
        *(unsigned int *)&q->x2 = *(unsigned int *)&knights_clip_scratch->sxy[2];
        *(unsigned int *)&q->x3 = *(unsigned int *)&knights_clip_scratch->sxy[3];
        gte_avsz4();
        gte_stotz(&otz);
        q->tag = 0x09000000;
        addPrim(&ot[otz >> (14 - depth)], q);
        *(unsigned int *)&q->u0 = *(unsigned int *)&v[4];
        *(unsigned short *)&q->u1 = v[6];
        *(unsigned short *)&q->u2 = v[7];
        q->u0 <<= 1;
        q->u1 <<= 1;
        *(unsigned short *)&q->u3 = v[8];
        q->u2 <<= 1;
        q->u3 <<= 1;
        if (d->flags & 0x200) {
            q->v0 = ~(q->v0 + 2);
            q->v1 = ~(q->v1 + 2);
            q->v2 = ~(q->v2 + 2);
            q->v3 = ~(q->v3 + 2);
        }
        q->tpage = 0x2C;
        if (d->flags & 0x80) {
            rgb = ((unsigned char *)v)[0x12];
            rgb = rgb << 16 | rgb << 8 | 0x2C000000 | rgb;
            if (d->rgb) {
                gte_ldrgb(&rgb);
                gte_lddp(d->rgb);
                gte_dpcs();
                gte_strgb(&q->r0);
                q->code = 0x2C;
            } else
                *(unsigned int *)&q->r0 = rgb;
        } else {
            rgb = d->rgb & 0xFF;
            *(unsigned int *)&q->r0 = rgb << 16 | rgb << 8 | 0x2C000000 | rgb;
        }
        if (d->flags & 8)
            q->code |= 2;
        q++;
    }
    return (unsigned int *)q;
}
#else
INCLUDE_ASM("asm/magic/knights/nonmatchings/knights", knights_draw_clipped);
#endif

/* Draws the stage under m into the pit's texture at r, a black frame first. */
void knights_draw_texture(MATRIX *m, RECT *r)
{
    long ox, oy;

    func_80044AC0(&knights_draw_env, &D_800FAFF4[D_800F8368 ^ 1].draw);
    AddPrim(&D_801517C0->tail[5], &knights_draw_env);
    knights_texture_quad.x1 = knights_texture_quad.x3 = r->w;
    knights_texture_quad.y2 = knights_texture_quad.y3 = r->h;
    AddPrim(&D_801517C0->tail[5], &knights_texture_quad);
    ReadGeomOffset(&ox, &oy);
    SetGeomOffset(r->w / 2, r->h / 2);
    SetRotMatrix(m);
    SetTransMatrix(m);
    knights_stage_draw.model = D_8016209C;
    D_80163C74 = knights_draw_part(&knights_stage_draw, &D_801517C0->tail[5], 0, D_80163C74);
    SetGeomOffset(ox, oy);
    knights_clear_tile.w = r->w;
    knights_clear_tile.h = r->h;
    AddPrim(&D_801517C0->tail[5], &knights_clear_tile);
    func_80044978(&knights_draw_area, r);
    AddPrim(&D_801517C0->tail[5], &knights_draw_area);
    knights_offset[0] = r->x;
    knights_offset[1] = r->y;
    func_800449FC(&knights_draw_offset, knights_offset);
    AddPrim(&D_801517C0->tail[5], &knights_draw_offset);
}

/* The camera script's next value: negative, one of its variables. */
int knights_script_value(short **pc)
{
    int v = *(*pc)++;

    if (v < 0)
        v = knights_script_vars[-v];
    return v;
}

/* Eases x (0-0x1000): each 0x100 of k folds it through a quarter sine (k negative: from the other end), the low byte
 * blends the last fold with x. */
#ifdef NON_MATCHING
/* Two registers: the game keeps the running x in a0 where the folds start from the other end, this C its copy (as in
 * every file that has it). */
int knights_ease(int x, int k)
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
INCLUDE_ASM("asm/magic/knights/nonmatchings/knights", knights_ease);
#endif

/* Where a knight's bone (-1: the knight) is in the camera's space; m is not used. */
void knights_point(int who, int bone, MATRIX *m, SVECTOR *out)
{
    MATRIX unused;

    if (bone != -1)
        knights_node_view(&knights_bodies[who].bones[bone], out);
    else {
        out->vx = knights_bodies[who].seen.vx;
        out->vy = knights_bodies[who].seen.vy;
        out->vz = knights_bodies[who].seen.vz;
    }
}

/* Runs the camera script: each step moves the eye or the point it looks at (op 0x40) for some frames; then both are
 * placed, under t->m when there is one. */
#ifdef NON_MATCHING
/* 1112 instructions and two switches: this C does the same work (antlion.c's camera task with this file's ops), not
 * matched yet. */
void knights_camera_task(void)
{
    KnightsCamTask *t = (KnightsCamTask *)&D_80162978[D_8015169C];
    SVECTOR *va = CAM_A, *vb = CAM_B;
    VECTOR *vc = CAM_C;
    long unused[64];
    long flag;
    unsigned short op;
    int i, e, w;

    if (D_80062D98)
        goto place;
    if (!t->frame) {
        knights_eye.actor = -1;
        knights_target.actor = -1;
        knights_eye.frames = 0;
        knights_target.frames = 0;
        t->frame = 1;
    }
    while (!knights_eye.frames || !knights_target.frames) {
        op = *t->script++;
        if (op & 0x40) {
            knights_cam_cur = &knights_eye;
            knights_cam_other = &knights_target;
        } else {
            knights_cam_cur = &knights_target;
            knights_cam_other = &knights_eye;
        }
        knights_cam_cur->op = op & 0xFF3F;
        switch (knights_cam_cur->op) {
        case 1:
            knights_cam_cur->pos.vx = *t->script++;
            knights_cam_cur->pos.vy = *t->script++;
            knights_cam_cur->pos.vz = *t->script++;
            break;
        case 2:
            knights_cam_cur->frames = knights_script_value(&t->script);
            knights_cam_cur->vel.vx = (*t->script++ - knights_cam_cur->pos.vx) / knights_cam_cur->frames;
            knights_cam_cur->vel.vy = (*t->script++ - knights_cam_cur->pos.vy) / knights_cam_cur->frames;
            knights_cam_cur->vel.vz = (*t->script++ - knights_cam_cur->pos.vz) / knights_cam_cur->frames;
            break;
        case 3:
            va->vx = knights_cam_other->pos.vx - knights_cam_cur->pos.vx;
            va->vy = knights_cam_other->pos.vy - knights_cam_cur->pos.vy;
            va->vz = knights_cam_other->pos.vz - knights_cam_cur->pos.vz;
            knights_cam_cur->dist = SquareRoot0(va->vx * va->vx + va->vy * va->vy + va->vz * va->vz);
            knights_cam_cur->from = knights_cam_cur->pos;
            knights_cam_cur->frames = knights_script_value(&t->script);
            va->vx = *t->script++;
            va->vy = *t->script++;
            va->vz = *t->script++;
            knights_cam_cur->vel.vx = (va->vx - knights_cam_cur->pos.vx) / knights_cam_cur->frames;
            knights_cam_cur->vel.vy = (va->vy - knights_cam_cur->pos.vy) / knights_cam_cur->frames;
            knights_cam_cur->vel.vz = (va->vz - knights_cam_cur->pos.vz) / knights_cam_cur->frames;
            if (knights_cam_other->op == 2) {
                vb->vx = knights_cam_other->pos.vx + knights_cam_other->vel.vx * knights_cam_cur->frames;
                vb->vy = knights_cam_other->pos.vy + knights_cam_other->vel.vy * knights_cam_cur->frames;
                vb->vz = knights_cam_other->pos.vz + knights_cam_other->vel.vz * knights_cam_cur->frames;
            } else {
                vb->vx = knights_cam_other->pos.vx;
                vb->vy = knights_cam_other->pos.vy;
                vb->vz = knights_cam_other->pos.vz;
            }
            va->vx -= vb->vx;
            va->vy -= vb->vy;
            va->vz -= vb->vz;
            knights_cam_cur->step =
                (SquareRoot0(va->vx * va->vx + va->vy * va->vy + va->vz * va->vz) - knights_cam_cur->dist) /
                knights_cam_cur->frames;
            break;
        case 4:
            knights_cam_cur->frames = knights_script_value(&t->script);
            va->vx = *t->script++ - knights_cam_cur->pos.vx;
            va->vy = *t->script++ - knights_cam_cur->pos.vy;
            va->vz = *t->script++ - knights_cam_cur->pos.vz;
            knights_cam_cur->from.vx = (va->vx - knights_cam_cur->vel.vx * knights_cam_cur->frames) * 2 /
                                  (knights_cam_cur->frames * knights_cam_cur->frames);
            knights_cam_cur->from.vy = (va->vy - knights_cam_cur->vel.vy * knights_cam_cur->frames) * 2 /
                                  (knights_cam_cur->frames * knights_cam_cur->frames);
            knights_cam_cur->from.vz = (va->vz - knights_cam_cur->vel.vz * knights_cam_cur->frames) * 2 /
                                  (knights_cam_cur->frames * knights_cam_cur->frames);
            break;
        case 5:
            knights_cam_cur->frames = knights_script_value(&t->script);
            knights_cam_cur->dist = 0;
            knights_cam_cur->from.vy = knights_cam_cur->pos.vy;
            knights_cam_cur->from.vz = knights_cam_cur->pos.vz;
            knights_cam_cur->ease = *t->script++;
            knights_cam_cur->from.vx = knights_cam_cur->pos.vx;
            knights_cam_cur->step = 0x1000 / knights_cam_cur->frames;
            knights_cam_cur->vel.vx = *t->script++ - knights_cam_cur->pos.vx;
            knights_cam_cur->vel.vy = *t->script++ - knights_cam_cur->pos.vy;
            knights_cam_cur->vel.vz = *t->script++ - knights_cam_cur->pos.vz;
            break;
        case 6:
        case 7:
            knights_cam_cur->frames = knights_script_value(&t->script);
            knights_cam_cur->ease = *t->script++;
            knights_cam_cur->dist = 0;
            knights_cam_cur->from.vy = knights_cam_cur->pos.vy;
            knights_cam_cur->from.vz = knights_cam_cur->pos.vz;
            knights_cam_cur->swing = *t->script++;
            knights_cam_cur->from.vx = knights_cam_cur->pos.vx;
            knights_cam_cur->step = 0x1000 / knights_cam_cur->frames;
            knights_cam_cur->vel.vx = *t->script++ - knights_cam_cur->pos.vx;
            knights_cam_cur->vel.vy = *t->script++ - knights_cam_cur->pos.vy;
            knights_cam_cur->vel.vz = *t->script++ - knights_cam_cur->pos.vz;
            break;
        case 8:
            knights_cam_cur->actor = *t->script++;
            knights_cam_cur->bone = *t->script++;
            knights_point(knights_cam_cur->actor, knights_cam_cur->bone, t->m, va);
            knights_cam_cur->pos.vx -= va->vx;
            knights_cam_cur->pos.vy -= va->vy;
            knights_cam_cur->pos.vz -= va->vz;
            break;
        case 9:
            knights_point(knights_cam_cur->actor, knights_cam_cur->bone, t->m, va);
            knights_cam_cur->pos.vx += va->vx;
            knights_cam_cur->pos.vy += va->vy;
            knights_cam_cur->actor = -1;
            knights_cam_cur->pos.vz += va->vz;
            break;
        case 10:
            D_80162084 = *t->script++;
            break;
        case 0:
        case 11:
            knights_cam_cur->frames = knights_script_value(&t->script);
            break;
        default:
            t->state = -1;
            return;
        }
    }
    knights_cam_cur = &knights_eye;
    knights_cam_other = &knights_target;
    for (i = 0; i < 2; i++) {
        switch (knights_cam_cur->op) {
        case 0:
        case 1:
            break;
        case 4:
            knights_cam_cur->vel.vx += knights_cam_cur->from.vx;
            knights_cam_cur->vel.vy += knights_cam_cur->from.vy;
            knights_cam_cur->vel.vz += knights_cam_cur->from.vz;
        case 2:
            knights_cam_cur->pos.vx += knights_cam_cur->vel.vx;
            knights_cam_cur->pos.vy += knights_cam_cur->vel.vy;
            knights_cam_cur->pos.vz += knights_cam_cur->vel.vz;
            break;
        case 3:
            knights_cam_cur->from.vx += knights_cam_cur->vel.vx;
            knights_cam_cur->from.vy += knights_cam_cur->vel.vy;
            knights_cam_cur->from.vz += knights_cam_cur->vel.vz;
            knights_cam_cur->dist += knights_cam_cur->step;
            vc->vx = knights_cam_other->pos.vx - knights_cam_cur->from.vx;
            vc->vy = knights_cam_other->pos.vy - knights_cam_cur->from.vy;
            vc->vz = knights_cam_other->pos.vz - knights_cam_cur->from.vz;
            VectorNormalS(vc, va);
            knights_cam_cur->pos.vx = knights_cam_other->pos.vx - (va->vx * knights_cam_cur->dist >> 12);
            knights_cam_cur->pos.vy = knights_cam_other->pos.vy - (va->vy * knights_cam_cur->dist >> 12);
            knights_cam_cur->pos.vz = knights_cam_other->pos.vz - (va->vz * knights_cam_cur->dist >> 12);
            break;
        case 5:
            knights_cam_cur->dist += knights_cam_cur->step;
            e = knights_ease(knights_cam_cur->dist, knights_cam_cur->ease);
            knights_cam_cur->pos.vx = knights_cam_cur->from.vx + (knights_cam_cur->vel.vx * e >> 12);
            knights_cam_cur->pos.vy = knights_cam_cur->from.vy + (knights_cam_cur->vel.vy * e >> 12);
            knights_cam_cur->pos.vz = knights_cam_cur->from.vz + (knights_cam_cur->vel.vz * e >> 12);
            break;
        case 6: /* bowed sideways by a half sine of the eased progress */
            knights_cam_cur->dist += knights_cam_cur->step;
            e = knights_cam_cur->dist;
            w = rsin(knights_ease(e, knights_cam_cur->ease) / 2) * knights_cam_cur->swing >> 12;
            e = knights_ease(e, knights_cam_cur->ease);
            knights_cam_cur->pos.vx = knights_cam_cur->from.vx + (knights_cam_cur->vel.vx * e >> 12) - (knights_cam_cur->vel.vz * w >> 12);
            knights_cam_cur->pos.vy = knights_cam_cur->from.vy + (knights_cam_cur->vel.vy * e >> 12);
            knights_cam_cur->pos.vz = knights_cam_cur->from.vz + (knights_cam_cur->vel.vz * e >> 12) + (knights_cam_cur->vel.vx * w >> 12);
            break;
        case 7: /* the same, the bow's progress eased from the other end */
            knights_cam_cur->dist += knights_cam_cur->step;
            e = knights_cam_cur->dist;
            w = rsin(knights_ease(e, -knights_cam_cur->ease) / 2) * knights_cam_cur->swing >> 12;
            e = knights_ease(e, knights_cam_cur->ease);
            knights_cam_cur->pos.vx = knights_cam_cur->from.vx + (knights_cam_cur->vel.vx * e >> 12) - (knights_cam_cur->vel.vz * w >> 12);
            knights_cam_cur->pos.vy = knights_cam_cur->from.vy + (knights_cam_cur->vel.vy * e >> 12);
            knights_cam_cur->pos.vz = knights_cam_cur->from.vz + (knights_cam_cur->vel.vz * e >> 12) + (knights_cam_cur->vel.vx * w >> 12);
            break;
        }
        knights_cam_cur->frames--;
        knights_cam_cur = &knights_target;
        knights_cam_other = &knights_eye;
    }
place:
    if (t->m) {
        if (knights_eye.op != 11) {
            SetRotMatrix(t->m);
            SetTransMatrix(t->m);
            if (knights_eye.actor == -1)
                RotTrans(&knights_eye.pos, vc, &flag);
            else {
                knights_point(knights_eye.actor, knights_eye.bone, t->m, va);
                va->vx += knights_eye.pos.vx;
                va->vy += knights_eye.pos.vy;
                va->vz += knights_eye.pos.vz;
                SetRotMatrix(t->m);
                SetTransMatrix(t->m);
                RotTrans(va, vc, &flag);
            }
            D_80158D00.x = vc->vx;
            D_80158D00.y = vc->vy;
            D_80158D00.z = vc->vz;
        }
        if (knights_target.op == 11)
            return;
        if (knights_target.actor == -1)
            RotTrans(&knights_target.pos, vc, &flag);
        else {
            knights_point(knights_target.actor, knights_target.bone, t->m, va);
            va->vx += knights_target.pos.vx;
            va->vy += knights_target.pos.vy;
            va->vz += knights_target.pos.vz;
            SetRotMatrix(t->m);
            SetTransMatrix(t->m);
            RotTrans(va, vc, &flag);
        }
        D_801031E8.x = vc->vx;
        D_801031E8.y = vc->vy;
        D_801031E8.z = vc->vz;
        return;
    }
    if (knights_eye.op != 11)
        *(SVECTOR *)&D_80158D00 = knights_eye.pos;
    if (knights_target.op != 11)
        *(SVECTOR *)&D_801031E8 = knights_target.pos;
}
#else
INCLUDE_ASM("asm/magic/knights/nonmatchings/knights", knights_camera_task);
#endif

/* Starts the camera script in the last slot, so that it runs after every other task. */
void knights_camera_start(short *script, MATRIX *m, int actor)
{
    KnightsCamTask *t = (KnightsCamTask *)&D_80162978[99];

    D_80161EF0[99] = knights_camera_task;
    t->state = 0;
    t->script = script;
    t->m = m;
    t->actor = actor;
    D_80162080++;
}

void knights_shake_task(void)
{
    KnightsShake *t = (KnightsShake *)&D_80162978[D_8015169C];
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

void knights_shake(int size, int in, int hold, int out)
{
    KnightsShake *t = (KnightsShake *)&D_80162978[battle_task_start(knights_shake_task)];

    t->size = size;
    t->in = in;
    t->hold = hold;
    t->out = out;
}

/* Draws the stage, flattened and seen from straight above the pit, into the pit's texture. */
void knights_render_texture(void)
{
    MATRIX m;

    knights_flatten.m[0][0] = knights_flatten.m[2][2] = knights_pit_matrix.m[0][0];
    if (knights_pit_rot.vy)
        knights_flatten.t[2] = knights_pit_matrix.t[2];
    else
        knights_flatten.t[2] = -knights_pit_matrix.t[2];
    CompMatrix(&knights_top_view, &knights_flatten, &m);
    knights_draw_texture(&m, &knights_texture_rect);
}

/* Builds the pit flat: its cells' corners and packets, its points and colours. */
void knights_pit_build(void)
{
    KnightsCell *c;
    int ring, seg, k, r, r2, turn0, turn1;

    for (ring = 0; ring < 16; ring++) {
        r = ring * 6;
        r2 = r + 6;
        if (r2 >= 0x60)
            r2 = 0x5F;
        for (seg = 0; seg < 32; seg++) {
            c = &knights_pit->cells[ring][seg];
            c->v[0] = &knights_pit->v[ring][seg];
            c->v[1] = &knights_pit->v[ring][(seg + 1) % 32];
            c->v[2] = &knights_pit->v[ring + 1][seg];
            c->v[3] = &knights_pit->v[ring + 1][(seg + 1) % 32];
            turn0 = seg << 7;
            turn1 = (seg + 1) << 7;
            for (k = 0; k < 2; k++) {
                c->q[k].tag = 0x0C000000;
                c->q[k].u0 = (r * rsin(turn0) >> 12) + 0x60;
                c->q[k].v0 = (r * rcos(turn0) >> 12) + 0x60;
                c->q[k].u1 = (r * rsin(turn1) >> 12) + 0x60;
                c->q[k].v1 = (r * rcos(turn1) >> 12) + 0x60;
                c->q[k].u2 = (r2 * rsin(turn0) >> 12) + 0x60;
                c->q[k].v2 = (r2 * rcos(turn0) >> 12) + 0x60;
                c->q[k].u3 = (r2 * rsin(turn1) >> 12) + 0x60;
                c->q[k].v3 = (r2 * rcos(turn1) >> 12) + 0x60;
                c->q[k].tpage = 0x14D;
                if (ring < 15) {
                    *(unsigned int *)&c->q[k].r0 = 0x3C808080;
                    *(unsigned int *)&c->q[k].r1 = 0x3C808080;
                    *(unsigned int *)&c->q[k].r2 = 0x3C808080;
                    *(unsigned int *)&c->q[k].r3 = 0x3C808080;
                } else {
                    *(unsigned int *)&c->q[k].r0 = 0x3C202020;
                    *(unsigned int *)&c->q[k].r1 = 0x3C202020;
                    *(unsigned int *)&c->q[k].r2 = 0x3C202020;
                    *(unsigned int *)&c->q[k].r3 = 0x3C202020;
                }
            }
        }
    }
    for (ring = 0; ring < 17; ring++) {
        r = ring < 16 ? ring * 288 : 0x11D0;
        for (seg = 0; seg < 32; seg++) {
            turn0 = seg << 7;
            knights_pit->v[ring][seg].vx = r * rsin(turn0) >> 12;
            knights_pit->v[ring][seg].vy = 0;
            knights_pit->v[ring][seg].vz = -r * rcos(turn0) >> 12;
        }
        knights_pit->rgb[ring] = 0x3C808080;
    }
}

/* Gives the pit its depth (eased by ring) and its rings their grey, from outer at the rim to inner at the bottom. */
#ifdef NON_MATCHING
/* Registers: the game hoists 0x1000 into s5 and keeps the eased value in a1 (antlion.c's twin is parked too). */
void knights_pit_shape(int depth, int outer, int inner)
{
    int ring, seg, e, y, c, fade = (depth << 12) / 2500;

    for (ring = 0; ring < 16; ring++) {
        e = knights_ease((ring << 12) / 15, -0x3FF);
        y = depth * (0x1000 - e) >> 12;
        for (seg = 0; seg < 32; seg++)
            knights_pit->v[ring][seg].vy = y;
        c = inner - outer;
        c = outer + (c * (fade * e >> 12) >> 12);
        knights_pit->rgb[ring] = c | (c << 8 | 0x3C000000) | c << 16;
    }
}
#else
INCLUDE_ASM("asm/magic/knights/nonmatchings/knights", knights_pit_shape);
#endif

/* The pit: built at frame 0, it opens over 10 frames, deepens to 40, then a black disc covers it to 70; the task ends
 * at 110. */
#ifdef NON_MATCHING
/* Registers: the game keeps the ring in s1 and the spoke in s3 (this C the reverse), and steps the black disc's spoke
 * after the rcos call, this C before it. */
void knights_pit_task(void)
{
    KnightsTask *t = (KnightsTask *)&D_80162978[D_8015169C];
    KnightsCell *c;
    POLY_F3 *p;
    int f, e, i, j, turn;

    if (!t->frame) {
        knights_render_texture();
        knights_pit_build();
    } else {
        if ((f = t->frame) < 40) {
            if (f < 10) {
                e = (f << 12) / 10;
                if (!D_80062D98) {
                    e = knights_ease(e, 0x2FF);
                    knights_pit_shape(e * 1000 >> 12, (-(e * 32) >> 12) + 0x80, (-(e * 96) >> 12) + 0x80);
                }
            } else {
                e = ((f - 10) << 12) / 30;
                if (!D_80062D98) {
                    e = knights_ease(e, 0);
                    knights_pit_shape((e * 500 >> 12) + 1000, (-(e * 96) >> 12) + 0x60, (-(e * 32) >> 12) + 0x20);
                }
            }
            SetRotMatrix(&knights_camera);
            SetTransMatrix(&knights_camera);
            for (i = 0; i < 16; i++) {
                for (j = 0; j < 32; j++) {
                    c = &knights_pit->cells[i][j];
                    knights_pit_scratch->otz = RotAverage4(c->v[0], c->v[1], c->v[2], c->v[3], (long *)&c->q[knights_pit_buffer].x0,
                                                  (long *)&c->q[knights_pit_buffer].x1, (long *)&c->q[knights_pit_buffer].x2,
                                                  (long *)&c->q[knights_pit_buffer].x3, &knights_pit_scratch->p, &knights_pit_scratch->flag);
                    if (knights_pit_scratch->flag & 0x60000)
                        continue;
                    *(unsigned int *)&c->q[knights_pit_buffer].r0 = *(unsigned int *)&c->q[knights_pit_buffer].r1 =
                        knights_pit->rgb[i];
                    *(unsigned int *)&c->q[knights_pit_buffer].r2 = *(unsigned int *)&c->q[knights_pit_buffer].r3 =
                        knights_pit->rgb[i + 1];
                    AddPrim(&D_801517C0->tail[2], &c->q[knights_pit_buffer]);
                }
            }
            knights_pit_buffer ^= 1;
        } else if ((f = t->frame - 40) < 30) {
            p = D_80163C74;
            knights_pit_scratch->a.vx = knights_pit_scratch->a.vy = knights_pit_scratch->a.vz = knights_pit_scratch->b.vy = knights_pit_scratch->c.vy = 0;
            SetRotMatrix(&knights_camera);
            SetTransMatrix(&knights_camera);
            for (j = 0; j < 32;) {
                turn = j << 7;
                knights_pit_scratch->b.vx = rsin(turn) * 285U >> 8;
                knights_pit_scratch->b.vz = rcos(turn) * 285U >> 8;
                knights_pit_scratch->c.vx = rsin(turn = ++j << 7) * 285U >> 8;
                knights_pit_scratch->c.vz = rcos(turn) * 285U >> 8;
                RotTransPers3(&knights_pit_scratch->a, &knights_pit_scratch->b, &knights_pit_scratch->c, (long *)&p->x0, (long *)&p->x1,
                              (long *)&p->x2, &knights_pit_scratch->p, &knights_pit_scratch->flag);
                if (knights_pit_scratch->flag & 0x60000)
                    continue;
                p->tag = 0x04000000;
                *(unsigned int *)&p->r0 = 0x20000000;
                AddPrim(&D_801517C0->tail[2], p);
                p++;
            }
            D_80163C74 = p;
        } else if ((f = t->frame - 50) < 30) {
        } else if ((f = t->frame - 80) < 30) {
        } else {
            t->state = -1;
            return;
        }
        if (D_80062D98)
            return;
    }
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/knights/nonmatchings/knights", knights_pit_task);
#endif

/* The floor: grows up out of the ground over 30 frames, turning; then three copies of it scroll down for 28 frames, the
 * last 10 fading out. */
void knights_floor_task(void)
{
    KnightsTask *t = (KnightsTask *)&D_80162978[D_8015169C];
    unsigned int *ot; /* never set: knights_draw_lowered doesn't read it */
    int f, y, flip, i;

    SetFarColor(0, 0, 0);
    f = t->frame;
    if (f < 30) {
        knights_floor_work->v.vx = knights_floor_work->v.vz = 0;
        knights_floor_work->v.vy = t->frame * 32;
        RotMatrixYXZ(&knights_floor_work->v, &knights_floor_work->m2);
        knights_floor_work->m2.t[0] = knights_floor_work->m2.t[1] = knights_floor_work->m2.t[2] = 0;
        CompMatrix(&knights_camera, &knights_floor_work->m2, &knights_floor_work->m2);
        knights_floor_stretch.m[1][1] = ((f << 12) / 30) * 0x2000 >> 12;
        CompMatrix(&knights_floor_work->m2, &knights_floor_stretch, &knights_floor_work->m);
        SetRotMatrix(&knights_floor_work->m);
        SetTransMatrix(&knights_floor_work->m);
        D_80163C74 = battle_draw_part(&knights_floor_draw, D_801517C0->ot, 12, D_80163C74);
    } else if ((f -= 30) < 28) {
        knights_floor_work->v.vx = knights_floor_work->v.vz = 0;
        knights_floor_work->v.vy = t->frame * 32;
        RotMatrixYXZ(&knights_floor_work->v, &knights_floor_work->m2);
        knights_floor_work->m2.t[0] = knights_floor_work->m2.t[1] = knights_floor_work->m2.t[2] = 0;
        CompMatrix(&knights_camera, &knights_floor_work->m2, &knights_floor_work->m2);
        if (f >= 18) {
            f -= 18;
            knights_floor_draw.shade = (f << 12) / 10;
            SetFarColor(0, 0, 0);
        }
        y = 16000 - t->frame * 500 % 16000;
        if (y >= 8000) {
            y -= 8000;
            flip = 1;
        } else
            flip = 0;
        knights_floor_stretch.m[1][1] = 0x1000;
        CompMatrix(&knights_floor_work->m2, &knights_floor_stretch, &knights_floor_work->m);
        SetRotMatrix(&knights_floor_work->m);
        SetTransMatrix(&knights_floor_work->m);
        for (i = 0; i < 3; i++) {
            D_80163C74 = knights_draw_lowered(&knights_floor_draw, ot, 0, D_80163C74, y, flip);
            y -= 8000;
            flip ^= 1;
        }
    } else {
        t->state = -1;
        return;
    }
    if (!D_80062D98)
        t->frame++;
}

/* The floor's height d from the middle. */
int knights_floor_height(int d)
{
    int i, y;

    d /= 48;
    i = d / 6;
    if (i < 16) {
        y = knights_pit->v[i][0].vy;
        return y + ((knights_pit->v[i + 1][0].vy - y) * (((d - i * 6) << 12) / 6) >> 12);
    }
    return 0;
}

/* A spark: a square of state texels from u, v on the screen at pos, flying at d and slowing; lit 5 frames, then fading
 * out over 5. */
#ifdef NON_MATCHING
/* The fade's colour word ORs in another order and GCC puts the end (state -1) branch before the fade, one jump fewer. */
void knights_spark_task(void)
{
    KnightsSpark *t = (KnightsSpark *)&D_80162978[D_8015169C];
    POLY_FT4 *p = D_80163C74;
    int f, c, s, x, y, u, v;

    f = t->frame;
    if (f < 5)
        *(unsigned int *)&p->r0 = 0x2C808080;
    else {
        f -= 5;
        if (f < 5) {
            c = (0x1000 - (f << 12) / 5) * 0x80 >> 12;
            *(unsigned int *)&p->r0 = c | (c << 8 | 0x2E000000) | c << 16;
        } else {
            t->state = -1;
            return;
        }
    }
    SetRotMatrix(&knights_camera);
    SetTransMatrix(&knights_camera);
    knights_spark_work->otz = RotTransPers(&t->pos, (long *)&p->x0, &knights_spark_work->p, &knights_spark_work->flag);
    if (!(knights_spark_work->flag & 0x60000)) {
        s = t->state;
        p->tag = 0x09000000;
        x = (unsigned short)p->x0;
        y = (unsigned short)p->y0;
        p->x2 = x;
        p->x1 = p->x3 = x + s;
        p->y1 = y;
        p->y2 = p->y3 = y + s;
        u = t->u;
        p->u0 = p->u2 = u;
        p->u1 = p->u3 = u + s;
        v = t->v;
        p->v0 = p->v1 = v;
        p->v2 = p->v3 = v + s;
        p->tpage = 0x12D;
        AddPrim(&D_801517C0->ot[knights_spark_work->otz >> 2], p);
        D_80163C74 = p + 1;
    }
    if (D_80062D98)
        return;
    t->frame++;
    t->pos.vx += t->dx;
    t->pos.vy += t->dy;
    t->pos.vz += t->dz;
    t->dx = t->dx * 13 >> 4;
    t->dy = t->dy * 13 >> 4;
    t->dz = t->dz * 13 >> 4;
}
#else
INCLUDE_ASM("asm/magic/knights/nonmatchings/knights", knights_spark_task);
#endif

/* Throws sparks off the floor's rim: 7 a frame for 10 frames (in 256ths), then fewer over 30; each at a random angle
 * and reach out to 0x1200, at the floor's height there, flying out and up; its texels from the emitter's pos (the same for all). */
void knights_sparks_task(void)
{
    KnightsSpin *t = (KnightsSpin *)&D_80162978[D_8015169C];
    KnightsSpark *s;
    int rate, a, r;

    if (D_80062D98)
        return;
    rate = 0x700;
    if (t->frame >= 10) {
        if (t->frame - 10 >= 30) {
            t->state = -1;
            return;
        }
        rate = (0x1000 - ((t->frame - 10) << 12) / 30) * 0x700 >> 12;
    }
    knights_spark_count += rate;
    while (rate >= 0x100) {
        rate -= 0x100;
        s = (KnightsSpark *)&D_80162978[battle_task_start(knights_spark_task)];
        s->state = (rand() & 1) + 1;
        a = rand() & 0x7FF;
        r = (knights_ease(rand() & 0xFFF, 0x1FF) * 0x800 >> 12) + 0x800;
        r = r * 0x1200 >> 12;
        s->pos.vx = rsin(a) * r >> 12;
        s->pos.vy = knights_floor_height(r);
        s->pos.vz = rcos(a) * r >> 12;
        s->dx = s->pos.vx * 64 >> 12;
        s->dy = -(rand() % 100 + 200);
        s->dz = s->pos.vz * 64 >> 12;
        s->u = (t->pos.vx + 0x1200) * 189 / 0x2400;
        s->v = (t->pos.vz + 0x1200) * 189 / 0x2400;
    }
    t->frame++;
}

/* Lifts a target: it follows the floor as it rises (its shadow drawn on the ground), then is thrown up and rocks in
 * the air, falls back and is put back where it stood. */
void knights_lift_task(void)
{
    KnightsLift *t = (KnightsLift *)&D_80162978[D_8015169C];
    BattleModel *m = &D_801518E4[t->actor];
    KnightsLift *o;
    int f, phase, rise;

    if (D_80062D98)
        return;
    if (!t->frame) {
        t->pos = m->node.pos;
        t->flags = m->flags25;
        m->flags25 |= 0x10;
        battle_matrix_position(&m->bones[m->bone[0]].m, &knights_lift_work->v);
        t->rise = t->pos.vy - knights_lift_work->v.vy;
    }
    if (!(knights_stacked >> t->actor & 1)) {
        phase = t->phase;
        rise = t->rise;
    } else {
        o = knights_lifts[knights_stacked_with[t->actor]];
        phase = o->phase;
        rise = o->rise;
    }
    f = t->frame;
    if (f < 39) {
        m->node.pos.vy = t->pos.vy + knights_floor_height(SquareRoot0((m->node.pos.vx - knights_pit_matrix.t[0]) *
                                                                    (m->node.pos.vx - knights_pit_matrix.t[0]) +
                                                                (m->node.pos.vz - knights_pit_matrix.t[2]) *
                                                                    (m->node.pos.vz - knights_pit_matrix.t[2])) /
                                                    48);
        if (!(t->flags & 0x10)) {
            knights_lift_work->v.vx = knights_lift_work->v.vy = knights_lift_work->v.vz = 0;
            RotMatrixYXZ(&knights_lift_work->v, &knights_lift_work->m);
            if (m->shadow_z == -1) {
                knights_lift_work->m.t[0] = knights_lift_work->m.t[1] = -t->pos.vy;
                knights_lift_work->m.t[2] = 0;
            } else {
                knights_lift_work->m.t[0] = m->bones[0].pos.vx;
                knights_lift_work->m.t[1] = -t->pos.vy;
                knights_lift_work->m.t[2] = m->bones[0].pos.vz + m->shadow_z;
            }
            knights_lift_work->scale.vx = m->shadow_w;
            knights_lift_work->scale.vy = 0;
            knights_lift_work->scale.vz = m->shadow_l;
            ScaleMatrix(&knights_lift_work->m, &knights_lift_work->scale);
            CompMatrix(&m->node.m, &knights_lift_work->m, &knights_lift_work->m);
            SetRotMatrix(&knights_lift_work->m);
            SetTransMatrix(&knights_lift_work->m);
            battle_add_draw_mode(&D_801517C0->ot[4095], 0x20);
            D_80163C74 = battle_draw_part(&knights_shadow_draw, &D_801517C0->ot[4095], 0, D_80163C74);
            battle_add_draw_mode(&D_801517C0->ot[4095], 0x40);
        }
    } else if ((f -= 39) < 30) {
        if (!f)
            t->speed = 0;
        m->node.pos.vy += t->speed;
        if (m->node.pos.vy > 25000)
            m->node.pos.vy = 25000;
        t->speed += 50;
    } else if ((f -= 30) < 955)
        m->node.pos.vy = rise + (rsin(phase + (f << 7)) * 50 >> 12);
    else {
        f -= 955;
        if (f < 75) {
            if (!f) {
                m->node.pos.vy = rise;
                m->flags25 |= 4;
            }
        } else {
            m->node.pos = t->pos;
            m->flags25 = (m->flags25 & 0xEB) | (t->flags & 0x14);
            t->actor = -1;
            return;
        }
    }
    t->frame++;
}

void knights_lift(int actor, int arg)
{
    KnightsLift *t = (KnightsLift *)&D_80162978[battle_task_start(knights_lift_task)];

    t->actor = actor;
    t->phase = rand() & 0xFFF;
    knights_lifts[actor] = t;
}

/* out = b in a's frame. */
void knights_matrix_into(MATRIX *a, MATRIX *b, MATRIX *out)
{
    out->t[0] = b->t[0] - a->t[0];
    out->t[1] = b->t[1] - a->t[1];
    out->t[2] = b->t[2] - a->t[2];
    TransposeMatrix(a, out);
    ApplyMatrixLV(out, (VECTOR *)out->t, (VECTOR *)out->t);
    MulMatrix2(b, out);
}

/* A wisp: a short line, black to grey to black, at pos turned by rot, bending back and forth for 8 frames as it spins. */
void knights_wisp_task(void)
{
    KnightsSpin *t = (KnightsSpin *)&D_80162978[D_8015169C];
    LINE_G3 *p;
    int bend;

    bend = rsin((t->frame << 12) / 8) * 100 >> 12;
    p = D_80163C74;
    knights_wisp_points[0].vy = -(knights_wisp_points[2].vy = bend);
    RotMatrixYXZ(&t->rot, &knights_wisp_work->m);
    SetRotMatrix(&knights_camera);
    SetTransMatrix(&knights_camera);
    RotTrans(&t->pos, (VECTOR *)knights_wisp_work->m.t, &knights_wisp_work->flag);
    SetRotMatrix(&knights_wisp_work->m);
    SetTransMatrix(&knights_wisp_work->m);
    knights_wisp_work->otz = RotTransPers3(&knights_wisp_points[0], &knights_wisp_points[1], &knights_wisp_points[2], (long *)&p->x0, (long *)&p->x1,
                                    (long *)&p->x2, &knights_wisp_work->p, &knights_wisp_work->flag);
    if (!(knights_wisp_work->flag & 0x60000)) {
        setlen(p, 7);
        setcode(p, 0x58);
        p->pad = 0x55555555;
        *(unsigned int *)&p->r0 = 0x5A000000;
        *(unsigned int *)&p->r1 = 0x808080;
        *(unsigned int *)&p->r2 = 0;
        addPrim(&D_801517C0->ot[knights_wisp_work->otz >> 2], p);
        D_80163C74 = p + 1;
    }
    if (D_80062D98)
        return;
    if (++t->frame >= 8) {
        t->state = -1;
        return;
    }
    t->rot.vz += 0x200 + rand() % 1024;
}

/* A blade's trail: 8 steps of a band from where the blade's ends were last frame to where they are, each step bowed
 * out about the point between them so the band sweeps an arc; the colour fades along it. */
#ifdef NON_MATCHING
/* One instruction: the game leaves the load of b->flags unfilled (nop) where this C schedules the frame's lui into it. */
void knights_trail_task(void)
{
    KnightsTrail *t = (KnightsTrail *)&D_80162978[D_8015169C];
    KnightsBody *b = t->body;
    KnightsBlade *blade = t->blade;
    POLY_G4 *p;
    MATRIX *m;
    int r0, r1, w1, w0, last, i, k;

    if (b->flags & 1) {
        SetRotMatrix(&b->bones[b->bone].m);
        SetTransMatrix(&b->bones[b->bone].m);
    } else {
        battle_matrix_relative(&knights_camera, &b->bones[b->bone].m, &knights_trail_work->m);
        SetRotMatrix(&knights_trail_work->m);
        SetTransMatrix(&knights_trail_work->m);
    }
    RotTrans(&blade->base, &knights_trail_work->v, &knights_trail_work->flag);
    knights_trail_work->base.vx = knights_trail_work->v.vx;
    knights_trail_work->base.vy = knights_trail_work->v.vy;
    knights_trail_work->base.vz = knights_trail_work->v.vz;
    RotTrans(&blade->tip, &knights_trail_work->v, &knights_trail_work->flag);
    knights_trail_work->tip.vx = knights_trail_work->v.vx;
    knights_trail_work->tip.vy = knights_trail_work->v.vy;
    knights_trail_work->tip.vz = knights_trail_work->v.vz;
    r0 = (blade->base.vz < 0 ? -blade->base.vz : blade->base.vz) * b->scale >> 12;
    r1 = (blade->tip.vz < 0 ? -blade->tip.vz : blade->tip.vz) * b->scale >> 12;
    if (r0 + r1) {
        int a = (r0 << 12) / (r0 + r1);
        int c = (r1 << 12) / (r0 + r1);

        w1 = a < 0 ? -a : a;
        w0 = c < 0 ? -c : c;
    } else
        w1 = w0 = 0;
    knights_trail_work->last0 = t->base;
    knights_trail_work->last1 = t->tip;
    SetFarColor(0, 0, 0);
    last = 0;
    if (t->frame >= 2) {
        m = b->flags & 1 ? &knights_screen_frame : &knights_camera;
        SetRotMatrix(m);
        SetTransMatrix(m);
        p = D_80163C74;
        for (i = 1; i < 9; i++) {
            k = (i << 12) / 8;
            knights_trail_work->q0.vx = t->base.vx + ((knights_trail_work->base.vx - t->base.vx) * k >> 12);
            knights_trail_work->q0.vy = t->base.vy + ((knights_trail_work->base.vy - t->base.vy) * k >> 12);
            knights_trail_work->q0.vz = t->base.vz + ((knights_trail_work->base.vz - t->base.vz) * k >> 12);
            knights_trail_work->q1.vx = t->tip.vx + ((knights_trail_work->tip.vx - t->tip.vx) * k >> 12);
            knights_trail_work->q1.vy = t->tip.vy + ((knights_trail_work->tip.vy - t->tip.vy) * k >> 12);
            knights_trail_work->q1.vz = t->tip.vz + ((knights_trail_work->tip.vz - t->tip.vz) * k >> 12);
            knights_trail_work->mid.vx = (knights_trail_work->q0.vx * w0 + knights_trail_work->q1.vx * w1) >> 12;
            knights_trail_work->mid.vy = (knights_trail_work->q0.vy * w0 + knights_trail_work->q1.vy * w1) >> 12;
            knights_trail_work->mid.vz = (knights_trail_work->q0.vz * w0 + knights_trail_work->q1.vz * w1) >> 12;
            knights_trail_work->v.vx = knights_trail_work->q0.vx - knights_trail_work->mid.vx;
            knights_trail_work->v.vy = knights_trail_work->q0.vy - knights_trail_work->mid.vy;
            knights_trail_work->v.vz = knights_trail_work->q0.vz - knights_trail_work->mid.vz;
            VectorNormal(&knights_trail_work->v, &knights_trail_work->v);
            knights_trail_work->q0.vx = knights_trail_work->mid.vx + (r0 * knights_trail_work->v.vx >> 12);
            knights_trail_work->q0.vy = knights_trail_work->mid.vy + (r0 * knights_trail_work->v.vy >> 12);
            knights_trail_work->q0.vz = knights_trail_work->mid.vz + (r0 * knights_trail_work->v.vz >> 12);
            knights_trail_work->v.vx = knights_trail_work->q1.vx - knights_trail_work->mid.vx;
            knights_trail_work->v.vy = knights_trail_work->q1.vy - knights_trail_work->mid.vy;
            knights_trail_work->v.vz = knights_trail_work->q1.vz - knights_trail_work->mid.vz;
            VectorNormal(&knights_trail_work->v, &knights_trail_work->v);
            knights_trail_work->q1.vx = knights_trail_work->mid.vx + (r1 * knights_trail_work->v.vx >> 12);
            knights_trail_work->q1.vy = knights_trail_work->mid.vy + (r1 * knights_trail_work->v.vy >> 12);
            knights_trail_work->q1.vz = knights_trail_work->mid.vz + (r1 * knights_trail_work->v.vz >> 12);
            knights_trail_work->otz = RotAverage4(&knights_trail_work->last0, &knights_trail_work->last1, &knights_trail_work->q0, &knights_trail_work->q1,
                                          (long *)&p->x0, (long *)&p->x1, (long *)&p->x2, (long *)&p->x3,
                                          &knights_trail_work->p, &knights_trail_work->flag);
            if (!(knights_trail_work->flag & 0x60000)) {
                p->tag = 0x08000000;
                DpqColor(&blade->color, 0x1000 - last, &knights_trail_work->c);
                *(unsigned int *)&p->r0 = *(unsigned int *)&p->r1 =
                    (*(unsigned int *)&knights_trail_work->c & 0xFFFFFF) | 0x3A000000;
                DpqColor(&blade->color, 0x1000 - k, &knights_trail_work->c);
                *(unsigned int *)&p->r2 = *(unsigned int *)&p->r3 = *(unsigned int *)&knights_trail_work->c;
                AddPrim(&D_801517C0->ot[knights_trail_work->otz >> 2], p);
                p++;
            }
            last = k;
            knights_trail_work->last0 = knights_trail_work->q0;
            knights_trail_work->last1 = knights_trail_work->q1;
        }
        D_80163C74 = p;
    }
    if (D_80062D98)
        return;
    if (++t->frame >= t->frames - 1)
        t->state = -1;
    t->base = knights_trail_work->base;
    t->tip = knights_trail_work->tip;
}
#else
INCLUDE_ASM("asm/magic/knights/nonmatchings/knights", knights_trail_task);
#endif

void knights_trail(KnightsBody *body, int frames, KnightsBlade *blade)
{
    KnightsTrail *t = (KnightsTrail *)&D_80162978[battle_task_start(knights_trail_task)];

    t->body = body;
    t->frames = frames;
    t->blade = blade;
}

/* Poses and draws a body: turned by off (1: to look from off to pos, 2: from off back to the origin), stretched by
 * xA68, at pos in the summon's frame unless x0 & 1, scaled; its parts' shade from xBAA, which also sheds two wisps a
 * frame about it. */
void knights_body_draw(KnightsBody *b)
{
    KnightsSpin *s;
    int i;

    switch (b->look) {
    case 1:
        knights_body_work->v.vx = b->pos.vx - b->aim.vx;
        knights_body_work->v.vy = b->pos.vy - b->aim.vy;
        knights_body_work->v.vz = b->pos.vz - b->aim.vz;
        battle_look_matrix(&knights_body_work->v, &knights_body_work->m);
        break;
    case 2:
        knights_body_work->v.vx = -b->aim.vx;
        knights_body_work->v.vy = -b->aim.vy;
        knights_body_work->v.vz = -b->aim.vz;
        battle_look_matrix(&knights_body_work->v, &knights_body_work->m);
        break;
    default:
        RotMatrixYXZ(&b->aim, &knights_body_work->m);
    }
    RotMatrixYXZ(&b->rot, &knights_body_work->m2);
    MulMatrix(&knights_body_work->m, &knights_body_work->m2);
    knights_body_work->m.t[0] = b->pos.vx;
    knights_body_work->m.t[1] = b->pos.vy;
    knights_body_work->m.t[2] = b->pos.vz;
    if (!(b->flags & 1)) {
        battle_matrix_relative(&b->m, &knights_body_work->m, &knights_body_work->m2);
        b->seen.vx = knights_body_work->m2.t[0];
        b->seen.vy = knights_body_work->m2.t[1];
        b->seen.vz = knights_body_work->m2.t[2];
        CompMatrix(&knights_camera, &knights_body_work->m2, &knights_body_work->m);
    }
    knights_body_work->scale.vx = knights_body_work->scale.vy = knights_body_work->scale.vz = b->scale;
    ScaleMatrix(&knights_body_work->m, &knights_body_work->scale);
    SetFarColor(0xFF, 0xFF, 0xFF);
    knights_part_draw.shade = b->shade;
    for (i = 0; i < b->count; i++) {
        RotMatrixYXZ(&b->bones[i].rot, &knights_body_work->m2);
        knights_body_work->m2.t[0] = b->bones[i].pos.vx;
        knights_body_work->m2.t[1] = b->bones[i].pos.vy;
        knights_body_work->m2.t[2] = b->bones[i].pos.vz;
        if (!i)
            CompMatrix(&knights_body_work->m, &knights_body_work->m2, &b->bones[0].m);
        else
            CompMatrix(b->bones[i].parent, &knights_body_work->m2, &b->bones[i].m);
        if ((knights_part_draw.model = b->parts[i])) {
            SetRotMatrix(&b->bones[i].m);
            SetTransMatrix(&b->bones[i].m);
            D_80163C74 = battle_draw_part(&knights_part_draw, D_801517C0->ot, 12, D_80163C74);
        }
    }
    if (D_80062D98 || !b->shade)
        return;
    battle_matrix_relative(&knights_camera, &knights_body_work->m, &knights_body_work->m);
    for (i = 0; i < 2; i++) {
        s = (KnightsSpin *)&D_80162978[battle_task_start(knights_wisp_task)];
        s->pos.vx = knights_body_work->m.t[0] + (rand() % 400 - 200);
        s->pos.vy = knights_body_work->m.t[1] + (rand() % 400 - 200);
        s->pos.vz = knights_body_work->m.t[2] + (rand() % 400 - 200);
        s->rot.vx = s->rot.vy = 0;
        s->rot.vz = rand();
    }
}

void knights_body_animate(KnightsBody *b)
{
    if (b->anim_pos == -1)
        return;
    if (!(b->anim_pos = battle_anim_step(b->bones, b->anim_pos, b->count, b->anim)))
        b->anim_pos = -1;
}

void knights_body_skeleton(KnightsSkeleton *s, KnightsBody *b)
{
    KnightsJoint *j = s->bones;
    int i, n;

    n = b->count = s->count + 1;
    for (i = 0; i < n; i++) {
        b->bones[i].parent = &b->bones[j->parent].m;
        b->bones[i].pos.vx = b->bones[i].pos.vy = 0;
        b->bones[i].pos.vz = b->lengths[j->parent];
        b->lengths[i] = j->length;
        if (j->part & 0x7FFFFFFF)
            b->parts[i] = (char *)s + (j->part & 0x7FFFFFFF);
        else
            b->parts[i] = 0;
        j++;
    }
}

/* Sets up the next body from the summon's file (its skeleton and animation) and starts fn to run it, its frame the
 * camera's view of the summon's frame. */
void knights_body_start(int *file, KnightsBody *b, void (*fn)(void))
{
    KnightsBodyTask *t = (KnightsBodyTask *)&D_80162978[battle_task_start(fn)];
    SVECTOR at, eye;
    MATRIX m;
    int *anim;
    int n;

    battle_wait_flag();
    knights_body_skeleton((KnightsSkeleton *)(file + file[1]), b);
    anim = file + file[2];
    n = knights_next_body;
    b->anim_pos = 0;
    b->aim.vx = b->aim.vy = b->aim.vz = 0;
    b->look = 0;
    b->rot.vx = b->rot.vy = b->rot.vz = 0;
    b->scale = 0x1000;
    b->anim = (unsigned char *)anim;
    b->bone = knights_body_bones[n];
    b->shade = 0;
    b->xBAC = knights_body_xBAC[n];
    b->flags = 0;
    t->body = b;
    ApplyMatrixSV(&knights_pit_matrix, &knights_body_cameras[n].at, &at);
    at.vx += knights_pit_matrix.t[0];
    at.vy += knights_pit_matrix.t[1];
    at.vz += knights_pit_matrix.t[2];
    ApplyMatrixSV(&knights_pit_matrix, &knights_body_cameras[knights_next_body].eye, &eye);
    eye.vx += knights_pit_matrix.t[0];
    eye.vy += knights_pit_matrix.t[1];
    eye.vz += knights_pit_matrix.t[2];
    battle_look_at(&m, &eye, &at, &D_800E7D10);
    CompMatrix(&m, &knights_pit_matrix, &b->m);
    knights_next_body++;
}

/* Queues the hits of the next blow: the run of targets in rising order. */
void knights_blow_hits(void)
{
    int actor;
    BattleHitRequest *r;

    if (D_80062D98)
        return;
    do {
        if ((actor = D_801517F0[knights_next_hit]) == 0xFF)
            return;
        r = battle_new_hit_request(10);
        r->actor = actor;
        r->x10 = knights_next_hit;
        knights_next_hit++;
    } while (D_801517F0[knights_next_hit] > D_801517F0[knights_next_hit - 1]);
}

/* A mote flying off a target, slowing. */
void knights_mote_task(void)
{
    KnightsSpark *t = (KnightsSpark *)&D_80162978[D_8015169C];

    knights_sprite_matrix(&t->pos, 0x6000, 0);
    knights_mote_set.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&knights_mote_set, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= knights_mote_book[4]) {
        t->state = -1;
        return;
    }
    t->pos.vx += t->dx;
    t->pos.vy += t->dy;
    t->pos.vz += t->dz;
    t->dx = t->dx * 15 >> 4;
    t->dy = t->dy * 15 >> 4;
    t->dz = t->dz * 15 >> 4;
}

/* Three motes off each target, flying away from from, scattered a little. */
void knights_motes(SVECTOR *from)
{
    KnightsSpark *t;
    SVECTOR v, rot;
    VECTOR d;
    MATRIX m;
    int i, j;

    if (D_80062D98)
        return;
    for (i = 0; i < 10; i++) {
        if (!(knights_targets >> i & 1))
            continue;
        for (j = 0; j < 3; j++) {
            t = (KnightsSpark *)&D_80162978[battle_task_start(knights_mote_task)];
            knights_actor_bone_view(i, D_801518E4[i].bone[0], &v);
            t->pos = v;
            d.vx = v.vx - from->vx;
            d.vy = v.vy - from->vy;
            d.vz = v.vz - from->vz;
            VectorNormalS(&d, &v);
            v.vx >>= 4;
            v.vy >>= 4;
            v.vz >>= 4;
            rot.vx = rand() % 512 - 256;
            rot.vy = rand() % 512 - 256;
            rot.vz = rand() % 512 - 256;
            RotMatrixYXZ(&rot, &m);
            ApplyMatrixSV(&m, &v, (SVECTOR *)&t->dx);
        }
    }
}

/* A flash: fade in for a frame, then out. */
void knights_flash_task(void)
{
    KnightsTask *t = (KnightsTask *)&D_80162978[D_8015169C];

    if (D_80062D98)
        return;
    if (!t->frame)
        battle_fade_in(1);
    else if (t->frame == 1) {
        battle_fade_out(7);
        t->state = -1;
    }
    t->frame++;
}

void knights_body_motes(KnightsBody *b)
{
    SVECTOR v;

    knights_node_view(&b->bones[b->bone], &v);
    knights_motes(&v);
}

/* Draws d fogged towards far by t (0-0x1000), its shade eased up by t too. */
unsigned int *knights_draw_fogged(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p, CVECTOR *far, int t)
{
    CVECTOR c;

    SetFarColor(0, 0, 0);
    DpqColor(far, t, &c);
    d->shade += (0x1000 - (short)d->shade) * t >> 12;
    SetFarColor(c.r, c.g, c.b);
    return battle_draw_part(d, ot, depth, p);
}

/* A ring: spun, scaled and shaded along its shape's eases. */
void knights_ring_task(void)
{
    KnightsRing *t = (KnightsRing *)&D_80162978[D_8015169C];
    KnightsShape *s = t->shape;
    int f, e;

    f = (t->frame << 12) / s->frames;
    e = knights_ease(f, s->spin_ease);
    knights_ring_work->v.vx = knights_ring_work->v.vz = 0;
    knights_ring_work->v.vy = s->spin * e >> 12;
    RotMatrixYXZ(&knights_ring_work->v, &knights_ring_work->m);
    RotMatrixYXZ(&s->rot, &knights_ring_work->m2);
    MulMatrix2(&knights_ring_work->m2, &knights_ring_work->m);
    knights_ring_work->m.t[0] = t->pos.vx;
    knights_ring_work->m.t[1] = t->pos.vy;
    knights_ring_work->m.t[2] = t->pos.vz;
    e = knights_ease(f, s->scale_ease);
    knights_ring_work->scale.vx = knights_ring_work->scale.vy = knights_ring_work->scale.vz = s->scale0 + ((s->scale1 - s->scale0) * e >> 12);
    ScaleMatrix(&knights_ring_work->m, &knights_ring_work->scale);
    knights_ring_draw.shade = knights_ease(f, s->shade_ease);
    CompMatrix(&knights_camera, &knights_ring_work->m, &knights_ring_work->m);
    SetRotMatrix(&knights_ring_work->m);
    SetTransMatrix(&knights_ring_work->m);
    knights_ring_draw.model = s->model;
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&knights_ring_draw, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= s->frames)
        t->state = -1;
}

void knights_ring(KnightsShape *shape, SVECTOR *pos)
{
    KnightsRing *t = (KnightsRing *)&D_80162978[battle_task_start(knights_ring_task)];

    t->pos.vx = pos->vx;
    t->pos.vy = pos->vy;
    t->pos.vz = pos->vz;
    t->shape = shape;
}

void knights_ring1(int n, int arg)
{
    knights_ring(&knights_ring1_shape, &knights_hit_points[n]);
}

/* Puts a ring on each target, where it is hit, for a frame. */
void knights_rings1_task(void)
{
    KnightsTask *t = (KnightsTask *)&D_80162978[D_8015169C];
    int i;

    if (D_80062D98)
        return;
    if (!t->frame)
        for (i = 0; i < 10; i++)
            if (knights_targets >> i & 1)
                knights_actor_bone_view(i, D_801518E4[i].bone[0], &knights_hit_points[i]);
    battle_each_target(knights_targets, 0, 0, knights_ring1);
    if (++t->frame > 0)
        t->state = -1;
}

/* A knight's swing on a circle about the summon's frame: grows in over 30 frames, holds, the blow lands at frame 50
 * (motes, rings, a flash, the hits), then it shrinks away over 30. */
void knights_swing_task(void)
{
    KnightsBodyTask *t = (KnightsBodyTask *)&D_80162978[D_8015169C];
    KnightsBody *b = t->body;
    int f, e;

    if (t->frame)
        knights_body_draw(b);
    else
        knights_trail(b, 0x56, &knights_swing_blade);
    if (D_80062D98)
        return;
    if (t->frame == 50) {
        knights_body_motes(b);
        battle_task_start(knights_rings1_task);
        battle_task_start(knights_flash_task);
        knights_blow_hits();
    }
    f = t->frame;
    if (f < 30) {
        if (!f) {
            b->look = 1;
            b->aim.vy = -500;
            b->aim.vx = 0;
            b->aim.vz = 10000;
        }
        e = knights_ease((f << 12) / 30, -0x3D0);
        knights_swing_radius = 3000;
        knights_swing_angle = e * 0x800 >> 12;
        b->scale = e;
        b->shade = 0x1000 - e;
        knights_swing_work->scale.vy = 0x1000;
        b->rot.vx = b->rot.vz = (-(e * 0x400) >> 12) + 0x400;
    } else if ((f -= 30) < 26) {
        if (!f) {
            b->scale = 0x1000;
            b->shade = 0;
            b->rot.vx = b->rot.vz = 0;
        }
        knights_swing_angle = 0x800;
        knights_swing_radius = 3000;
        knights_swing_work->scale.vy = 0x1000;
    } else if ((f -= 26) < 30) {
        if (!f) {
            b->look = 2;
            b->aim.vx = -b->pos.vx;
            b->aim.vy = -500 - b->pos.vy;
            b->aim.vz = 10000 - b->pos.vz;
        }
        e = knights_ease((f << 12) / 30, -0x1E0);
        knights_swing_angle = (e * 0x800 >> 12) + 0x800;
        knights_swing_radius = (e * 7000 >> 12) + 3000;
        b->scale = (-(e * 0x1000) >> 12) + 0x1000;
        b->shade = e;
        knights_swing_work->scale.vy = 0x400;
    } else {
        t->state = -1;
        return;
    }
    knights_swing_work->v.vx = -0x300;
    knights_swing_work->v.vy = -0x280;
    knights_swing_work->v.vz = -0x100;
    RotMatrixYXZ(&knights_swing_work->v, &knights_swing_work->m);
    knights_swing_work->scale.vx = knights_swing_work->scale.vz = 0x1000;
    ScaleMatrix(&knights_swing_work->m, &knights_swing_work->scale);
    knights_swing_work->v.vx = rcos(knights_swing_angle) * knights_swing_radius >> 12;
    knights_swing_work->v.vy = rsin(knights_swing_angle) * knights_swing_radius >> 12;
    knights_swing_work->v.vz = 0;
    ApplyMatrixSV(&knights_swing_work->m, &knights_swing_work->v, &b->pos);
    b->pos.vx += 0;
    b->pos.vy += -500;
    b->pos.vz += 10000;
    knights_body_animate(b);
    t->frame++;
}

void knights_ring2(int n, int arg)
{
    knights_ring(&knights_ring2_shape, &knights_hit_points[n]);
}

/* Puts a ring on each target, where it is hit, for a frame. */
void knights_rings2_task(void)
{
    KnightsTask *t = (KnightsTask *)&D_80162978[D_8015169C];
    int i;

    if (D_80062D98)
        return;
    if (!t->frame)
        for (i = 0; i < 10; i++)
            if (knights_targets >> i & 1)
                knights_actor_bone_view(i, D_801518E4[i].bone[0], &knights_hit_points[i]);
    battle_each_target(knights_targets, 0, 0, knights_ring2);
    if (++t->frame > 0)
        t->state = -1;
}

/* A knight rising out of the depth as it swells, the blow at frame 50, then sinking away over 16 frames. */
#ifdef NON_MATCHING
/* The rising height: the game negates after multiplying ((-e * 12000) >> 12) + 5000; this C's equal form subtracts first. */
void knights_rise_task(void)
{
    KnightsBodyTask *t = (KnightsBodyTask *)&D_80162978[D_8015169C];
    KnightsBody *b = t->body;
    int f;

    if (t->frame)
        knights_body_draw(b);
    else {
        knights_trail(b, 0x48, &knights_rise_blade1);
        knights_trail(b, 0x48, &knights_rise_blade2);
    }
    if (D_80062D98)
        return;
    if (t->frame == 50) {
        knights_body_motes(b);
        battle_task_start(knights_rings2_task);
        battle_task_start(knights_flash_task);
        knights_blow_hits();
    }
    f = t->frame;
    if (f < 56) {
        if (!f) {
            t->v.vy = 5000;
            t->v.vx = 0;
            t->v.vz = 0;
            b->aim.vx = 0x480;
            b->aim.vy = 0x800;
            b->aim.vz = 0x800;
        }
        if (f < 40)
            b->shade = 0x1000 - knights_ease((f << 12) / 40, -0x3D0);
        else
            b->shade = 0;
        f = (f << 12) / 56;
        b->scale = (knights_ease(f, -0x3D0) * 0xF00 >> 12) + 0x100;
        t->v.vy = ((0x1000 - knights_ease(f, -0x3D0)) * 12000 >> 12) - 7000;
    } else if ((f -= 56) < 16) {
        f = (f << 12) / 16;
        b->shade = knights_ease(f, 0x1FF);
        b->scale = (-(knights_ease(f, 0x1FF) * 0x1000) >> 12) + 0x1000;
        t->v.vy = (-(knights_ease(f, 0x1FF) * 8000) >> 12) - 7000;
    } else {
        t->state = -1;
        return;
    }
    knights_rise_work->v.vx = 0x380;
    knights_rise_work->v.vy = 0x800;
    knights_rise_work->v.vz = 0x800;
    RotMatrixYXZ(&knights_rise_work->v, &knights_rise_work->m);
    ApplyMatrixSV(&knights_rise_work->m, &t->v, &b->pos);
    b->pos.vx += 0;
    b->pos.vy += -500;
    b->pos.vz += 10000;
    knights_body_animate(b);
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/knights/nonmatchings/knights", knights_rise_task);
#endif

/* A glint drifting at d. */
void knights_glint_task(void)
{
    KnightsSpark *t = (KnightsSpark *)&D_80162978[D_8015169C];

    knights_sprite_matrix(&t->pos, 0x1000, 0);
    knights_glint_set.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&knights_glint_set, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= knights_glint_book[4]) {
        t->state = -1;
        return;
    }
    t->pos.vx += t->dx;
    t->pos.vy += t->dy;
    t->pos.vz += t->dz;
}

/* A flare at pos, turned by rot, spinning and swelling: lit 10 frames, then fading out over 10. */
void knights_flare_task(void)
{
    KnightsSpin *t = (KnightsSpin *)&D_80162978[D_8015169C];
    int f;

    f = t->frame;
    if (f < 10) {
        knights_flare_draw.flags = 0x80;
        knights_flare_draw.shade = 0;
    } else {
        f -= 10;
        if (f < 10) {
            knights_flare_draw.flags |= 8;
            knights_flare_draw.shade = (f << 12) / 10;
        } else {
            t->state = -1;
            return;
        }
    }
    knights_flare_work->scale.vx = knights_flare_work->scale.vy = knights_flare_work->scale.vz =
        knights_ease((t->frame << 12) / 20, 0x3FF) * 0x2000 >> 12;
    RotMatrixYXZ(&t->rot, &knights_flare_work->m);
    knights_flare_work->v.vx = 0;
    knights_flare_work->v.vy = t->frame * 32;
    knights_flare_work->v.vz = 0;
    RotMatrixYXZ(&knights_flare_work->v, &knights_flare_work->m2);
    MulMatrix0(&knights_flare_work->m, &knights_flare_work->m2, &knights_flare_work->m2);
    knights_flare_work->m2.t[0] = t->pos.vx;
    knights_flare_work->m2.t[1] = t->pos.vy;
    knights_flare_work->m2.t[2] = t->pos.vz;
    CompMatrix(&knights_camera, &knights_flare_work->m2, &knights_flare_work->m2);
    ScaleMatrix(&knights_flare_work->m2, &knights_flare_work->scale);
    SetRotMatrix(&knights_flare_work->m2);
    SetTransMatrix(&knights_flare_work->m2);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&knights_flare_draw, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}

/* A halo of 16 glints about pos, turned by rot, widening for 16 frames; the depth pushed back so it sorts behind. */
#ifdef NON_MATCHING
/* The game reloads m->t[2] after storing it before the range check; this C tests the value in the register. */
void knights_halo_task(void)
{
    KnightsSpin *t = (KnightsSpin *)&D_80162978[D_8015169C];
    MATRIX *m;
    int e, r, i;

    e = knights_ease((t->frame << 12) / 15, 0x3FF);
    knights_halo_set.frame = t->frame;
    r = e * 5000 >> 12;
    RotMatrixYXZ(&t->rot, &knights_halo_work->m);
    for (i = 0; i < 16; i++) {
        knights_halo_work->v.vx = r * rsin(i << 8) >> 12;
        knights_halo_work->v.vy = 0;
        knights_halo_work->v.vz = r * rcos(i << 8) >> 12;
        ApplyMatrixSV(&knights_halo_work->m, &knights_halo_work->v, &knights_halo_work->v);
        m = knights_sprite_matrix(&knights_halo_work->v, 0x2000, 0);
        m->t[2] = ((m->t[2] - knights_camera.t[2]) * 0x4000 >> 12) + knights_camera.t[2];
        if (m->t[2] > 0 && m->t[2] < 0x8000) {
            SetTransMatrix(m);
            D_80163C74 = battle_draw_sprite_set(&knights_halo_set, D_801517C0->ot, 12, D_80163C74);
        }
    }
    if (D_80062D98)
        return;
    if (++t->frame >= 16)
        t->state = -1;
}
#else
INCLUDE_ASM("asm/magic/knights/nonmatchings/knights", knights_halo_task);
#endif

/* The hand's light: five glints flying off it for its first 5 frames, flares about it every third frame from 15, halos
 * at 15, 20 and 25; the hits at 20. */
void knights_hand_task(void)
{
    KnightsTask *t = (KnightsTask *)&D_80162978[D_8015169C];
    KnightsSpin *s;
    int i;

    if (D_80062D98)
        return;
    if (t->frame >= 0 && t->frame < 5) {
        battle_matrix_relative(&knights_camera, &knights_bodies[0].bones[30].m, &knights_hand_work->m);
        knights_hand_work->v.vx = knights_hand_work->v.vy = 0;
        knights_hand_work->v.vz = knights_bodies[0].lengths[30];
        ApplyMatrixSV(&knights_hand_work->m, &knights_hand_work->v, &knights_hand_work->v);
        knights_hand_work->v.vx += knights_hand_work->m.t[0];
        knights_hand_work->v.vy += knights_hand_work->m.t[1];
        knights_hand_work->v.vz += knights_hand_work->m.t[2];
        knights_hand_work->d.vx = -knights_hand_work->v.vx / 16;
        knights_hand_work->d.vy = -knights_hand_work->v.vy / 16;
        knights_hand_work->d.vz = -knights_hand_work->v.vz / 16;
        for (i = 0; i < 5; i++) {
            s = (KnightsSpin *)&D_80162978[battle_task_start(knights_glint_task)];
            s->pos = knights_hand_work->v;
            knights_hand_work->rot.vx = rand() % 64 - 32;
            knights_hand_work->rot.vy = rand() % 64 - 32;
            knights_hand_work->rot.vz = rand() % 64 - 32;
            RotMatrixYXZ(&knights_hand_work->rot, &knights_hand_work->m);
            ApplyMatrixSV(&knights_hand_work->m, &knights_hand_work->d, &s->rot); /* a glint's drift */
        }
    }
    if (t->frame >= 15 && t->frame < 27 && (t->frame - 15) % 3 == 0) {
        i = (t->frame - 15) / 3;
        s = (KnightsSpin *)&D_80162978[battle_task_start(knights_flare_task)];
        s->pos.vx = knights_flare_places[i].vx;
        s->pos.vy = knights_flare_places[i].vy;
        s->pos.vz = knights_flare_places[i].vz;
        s->rot.vx = rand() & 0xFFF;
        s->rot.vy = rand() & 0xFFF;
        s->rot.vz = rand() & 0xFFF;
    }
    if (t->frame == 15 || t->frame == 20 || t->frame == 25) {
        s = (KnightsSpin *)&D_80162978[battle_task_start(knights_halo_task)];
        s->rot.vx = 0x200;
        s->rot.vy = 0x400;
        s->rot.vz = rand() % 512 - 256;
    }
    if (t->frame == 20)
        knights_blow_hits();
    if (t->frame == 25)
        t->state = -1;
    t->frame++;
}

/* The knight that raises its hand: in over 15 frames, the hand's light from frame 26, out over 25. Declared int
 * though it returns nothing: the game keeps v0 live at its end. */
int knights_raise_task(void)
{
    KnightsBodyTask *t = (KnightsBodyTask *)&D_80162978[D_8015169C];
    KnightsBody *b = t->body;
    int f, e, v;

    if (t->frame)
        knights_body_draw(b);
    else {
        knights_trail(b, 0x44, &knights_raise_blade1);
        knights_trail(b, 0x44, &knights_raise_blade2);
        b->flags |= 1;
    }
    if (D_80062D98)
        goto end;
    if (t->frame == 26)
        battle_task_start(knights_hand_task);
    f = t->frame;
    if (f < 15) {
        if (!f) {
            b->look = 1;
            b->aim.vy = -500;
            b->aim.vz = 15000;
            b->aim.vx = 0;
            b->rot.vy = -0x300;
        }
        e = knights_ease((f << 12) / 15, 0x1FF);
        knights_raise_radius = (-(e * 2000) >> 12) + 8000;
        knights_raise_angle = (e * 0x80 >> 12) + 0x300;
        b->scale = e;
        b->shade = 0x1000 - e;
    } else if ((f -= 15) < 28) {
        if (!f) {
            b->scale = 0x1000;
            b->shade = 0;
        }
        knights_raise_angle = 0x380;
        knights_raise_radius = 6000;
    } else if ((f -= 28) < 25) {
        if (!f) {
            b->look = 2;
            b->aim.vx = -b->pos.vx;
            b->aim.vy = -500 - b->pos.vy;
            b->aim.vz = 15000 - b->pos.vz;
        }
        e = (f << 12) / 25;
        v = knights_ease(e, -0x3C0);
        knights_raise_angle = (v * 0x280 >> 12) + 0x380;
        knights_raise_radius = (v * 4000 >> 12) + 6000;
        b->rot.vy = (v * 0x400 >> 12) - 0x400;
        v = knights_ease(e, -0x4FF);
        b->scale = (-(v * 0x1000) >> 12) + 0x1000;
        b->shade = v;
    } else {
        t->state = -1;
        goto end;
    }
    knights_raise_work->v.vx = -0x380;
    knights_raise_work->v.vy = 0x400;
    knights_raise_work->v.vz = -0x400;
    RotMatrixYXZ(&knights_raise_work->v, &knights_raise_work->m);
    knights_raise_work->v.vx = rcos(knights_raise_angle) * knights_raise_radius >> 12;
    knights_raise_work->v.vy = rsin(knights_raise_angle) * knights_raise_radius >> 12;
    knights_raise_work->v.vz = 0;
    ApplyMatrixSV(&knights_raise_work->m, &knights_raise_work->v, &knights_raise_work->v);
    b->pos.vx = knights_raise_work->v.vx;
    b->pos.vy = knights_raise_work->v.vy - 500;
    b->pos.vz = knights_raise_work->v.vz + 15000;
    knights_body_animate(b);
    t->frame++;
end:
    FALL_OFF;
}

void knights_swing2_hit(int target, int arg)
{
    SVECTOR pos;

    knights_actor_bone_view(target, D_801518E4[target].bone[0], &pos);
    knights_ring(&knights_swing2_flash, &pos);
}

int knights_swing2_task(void)
{
    KnightsBodyTask *t = (KnightsBodyTask *)&D_80162978[D_8015169C];
    KnightsBody *k = t->body;
    int f, e;

    if (t->frame)
        knights_body_draw(k);
    else
        knights_trail(k, 0x54, &knights_swing2_trail);
    if (D_80062D98)
        return;
    if (t->frame == 52) {
        knights_body_motes(k);
        battle_each_target(knights_targets, 0, 0, knights_swing2_hit);
        battle_task_start(knights_flash_task);
        knights_blow_hits();
    }
    f = t->frame;
    if (f < 24) {
        if (!f) {
            k->look = 1;
            k->aim.vy = -1000;
            k->aim.vx = 0;
            k->aim.vz = 10000;
        }
        e = knights_ease((f << 12) / 24, -0x3D0);
        knights_swing2_radius = 3000;
        knights_swing2_angle = -(e << 11) >> 12;
        k->scale = e;
        k->shade = 0x1000 - e;
    } else if ((f -= 24) < 6) {
        if (!f) {
            k->scale = 0x1000;
            k->shade = 0;
        }
        knights_swing2_angle = -0x800;
        knights_swing2_radius = 3000;
    } else if ((f -= 6) < 54) {
        if (!f) {
            k->look = 2;
            k->aim.vx = -k->pos.vx;
            k->aim.vy = -1000 - k->pos.vy;
            k->aim.vz = 10000 - k->pos.vz;
        }
        e = knights_ease((f << 12) / 54, -0x3D0);
        knights_swing2_angle = -0x800;
        knights_swing2_radius = (e * -15000 >> 12) + 3000;
        if (f > 24)
            knights_ease(((f - 24) << 12) / 30, -0x1FF);
    } else {
        t->state = -1;
        return;
    }
    knights_swing2_scratch->v.vx = 0;
    knights_swing2_scratch->v.vy = -0x480;
    knights_swing2_scratch->v.vz = 0;
    RotMatrixYXZ(&knights_swing2_scratch->v, &knights_swing2_scratch->m);
    knights_swing2_scratch->v.vx = rcos(knights_swing2_angle) * knights_swing2_radius >> 12;
    knights_swing2_scratch->v.vy = rsin(knights_swing2_angle) * knights_swing2_radius >> 12;
    knights_swing2_scratch->v.vz = 0;
    ApplyMatrixSV(&knights_swing2_scratch->m, &knights_swing2_scratch->v, &knights_swing2_scratch->v);
    k->pos.vx = knights_swing2_scratch->v.vx;
    k->pos.vy = knights_swing2_scratch->v.vy - 1000;
    k->pos.vz = knights_swing2_scratch->v.vz + 10000;
    knights_body_animate(k);
    t->frame++;
}

void knights_rise2_hit(int target, int arg)
{
    SVECTOR pos;

    knights_actor_bone_view(target, D_801518E4[target].bone[0], &pos);
    knights_ring(&knights_rise2_flash, &pos);
}

int knights_rise2_task(void)
{
    KnightsBodyTask *t = (KnightsBodyTask *)&D_80162978[D_8015169C];
    KnightsBody *k = t->body;
    int f, e;

    if (t->frame)
        knights_body_draw(k);
    else
        knights_trail(k, 0x38, &knights_rise2_trail);
    if (D_80062D98)
        return;
    if (t->frame == 35) {
        knights_body_motes(k);
        battle_each_target(knights_targets, 0, 0, knights_rise2_hit);
        battle_task_start(knights_flash_task);
        knights_blow_hits();
    }
    f = t->frame;
    if (f < 15) {
        if (!f)
            k->aim.vy = 0x800;
        f = (f << 12) / 15;
        k->scale = knights_ease(f, -0x1FF);
        k->shade = 0x1000 - f;
        e = knights_ease(f, 0x1FF);
        k->pos.vx = 2000;
        k->pos.vy = (e * -5000 >> 12) + 5000;
        k->pos.vz = 8000;
    } else if ((f -= 15) < 41) {
        e = knights_ease((f << 12) / 41, -0x1FF);
        k->pos.vx = (e * -3000 >> 12) + 2000;
        k->pos.vy = e * -2000 >> 12;
        k->pos.vz = (e * 12000 >> 12) + 8000;
        if (f < 26) {
            if (!f) {
                k->scale = 0x1000;
                k->shade = 0;
            }
        } else {
            f -= 26;
            e = knights_ease((f << 12) / 15, -0x1FF);
            k->scale = (e * -0x1000 >> 12) + 0x1000;
            k->shade = e;
        }
    } else {
        t->state = -1;
        return;
    }
    knights_body_animate(k);
    t->frame++;
}

void knights_glide_hit(int target, int arg)
{
    SVECTOR pos;

    knights_actor_bone_view(target, D_801518E4[target].bone[0], &pos);
    knights_ring(&knights_glide_flash, &pos);
    knights_ring(&knights_glide_flash2, &pos);
}

int knights_glide_task(void)
{
    KnightsBodyTask *t = (KnightsBodyTask *)&D_80162978[D_8015169C];
    KnightsBody *k = t->body;
    int f, e;

    if (t->frame)
        knights_body_draw(k);
    else
        knights_trail(k, 0x30, &knights_glide_trail);
    if (D_80062D98)
        return;
    if (t->frame == 14) {
        knights_body_motes(k);
        battle_each_target(knights_targets, 0, 0, knights_glide_hit);
        battle_task_start(knights_flash_task);
        knights_blow_hits();
    }
    f = t->frame;
    if (f < 7) {
        if (!f)
            k->aim.vy = 0x900;
    } else if ((f -= 7) < 27) {
        if (!f) {
            k->scale = 0x1000;
            k->shade = 0;
        }
    } else if ((f -= 27) < 14) {
        e = knights_ease((f << 12) / 14, -0x1FF);
        k->scale = (e * -0xFF0 >> 12) + 0x1000;
        k->shade = e;
    } else {
        t->state = -1;
        return;
    }
    e = knights_ease((t->frame << 12) / 48, 0x1C0);
    knights_glide_scratch->v.vx = 0x100;
    knights_glide_scratch->v.vy = 0x100;
    knights_glide_scratch->v.vz = 0;
    RotMatrixYXZ(&knights_glide_scratch->v, &knights_glide_scratch->m);
    knights_glide_scratch->v.vx = knights_glide_scratch->v.vy = 0;
    knights_glide_scratch->v.vz = (e * 14000 >> 12) - 2000;
    ApplyMatrixSV(&knights_glide_scratch->m, &knights_glide_scratch->v, &knights_glide_scratch->v);
    k->pos.vx = knights_glide_scratch->v.vx - 1500;
    k->pos.vy = knights_glide_scratch->v.vy;
    k->pos.vz = knights_glide_scratch->v.vz + 10000;
    knights_body_animate(k);
    t->frame++;
}

/* A flash's sprite: grows in, then shrinks away. */
void knights_burst_sprite_task(void)
{
    BattleTask *t = &D_80162978[D_8015169C];
    int f = t->s.x2, e;
    short s;

    if (f < 10) {
        e = knights_ease((f << 12) / 10, 0x1FF);
        s = (e * -0x2F00 >> 12) + 0x3000;
    } else if ((f -= 10) < 10) {
        e = knights_ease((f << 12) / 10, 0);
        s = (e * -0x100 >> 12) + 0x100;
    }
    else {
        t->s.state = -1;
        return;
    }
    knights_sprite_matrix(&knights_burst_pos, s, -1000);
    D_80163C74 = battle_draw_part(&knights_burst_draw, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98)
        t->s.x2++;
}

void knights_burst_ring_task(void)
{
    KnightsSpin *t = (KnightsSpin *)&D_80162978[D_8015169C];
    int f = t->frame, s;

    if (f >= 10) {
        if ((f -= 10) < 10) {
            if (!f)
                knights_burst_ring_draw.flags |= 8;
            knights_burst_ring_draw.shade = (f << 12) / 10;
        } else {
            t->state = -1;
            return;
        }
    }
    s = knights_ease((t->frame << 12) / 20, 0x2F0) * 5 * 1024 >> 12;
    knights_burst_ring_scratch->scale.vx = knights_burst_ring_scratch->scale.vy = knights_burst_ring_scratch->scale.vz = s;
    RotMatrixYXZ(&t->rot, &knights_burst_ring_scratch->m);
    knights_burst_ring_scratch->m.t[0] = knights_burst_ring_scratch->m.t[1] = knights_burst_ring_scratch->m.t[2] = 0;
    ScaleMatrix(&knights_burst_ring_scratch->m, &knights_burst_ring_scratch->scale);
    CompMatrix(&knights_camera, &knights_burst_ring_scratch->m, &knights_burst_ring_scratch->m);
    SetRotMatrix(&knights_burst_ring_scratch->m);
    SetTransMatrix(&knights_burst_ring_scratch->m);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&knights_burst_ring_draw, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->rot.vx += 0;
    t->rot.vy += 0;
    t->rot.vz += 0;
    t->frame++;
}

void knights_burst_task(void)
{
    BattleTask *t = &D_80162978[D_8015169C];

    if (D_80062D98)
        return;
    if (!t->s.x2)
        battle_task_start(knights_burst_sprite_task);
    if (t->s.x2 == 10) {
        KnightsSpin *r = (KnightsSpin *)&D_80162978[battle_task_start(knights_burst_ring_task)];
        r->rot.vx = r->rot.vy = r->rot.vz = 0;
    }
    if (t->s.x2 == 20)
        knights_blow_hits();
    if (t->s.x2 == 20)
        t->s.state = -1;
    t->s.x2++;
}

int knights_orbit_task(void)
{
    KnightsBodyTask *t = (KnightsBodyTask *)&D_80162978[D_8015169C];
    KnightsBody *k = t->body;
    int f, x, e, r, a;

    if (t->frame)
        knights_body_draw(k);
    else {
        knights_trail(k, 0x47, &knights_orbit_trail);
        knights_trail(k, 0x47, &knights_orbit_trail2);
    }
    if (!D_80062D98) {
        if (t->frame == 30)
            battle_task_start(knights_burst_task);
        f = t->frame;
        if (f < 15) {
            if (!f) {
                k->look = 1;
                k->aim.vx = 0;
                k->aim.vy = 0;
                k->aim.vz = 15000;
            }
            x = (f << 12) / 15;
            a = knights_ease(x, -0x1FF) * 0x600 >> 12;
            r = 5000;
            k->rot.vz = (x * 0x400 >> 12) - 0x400;
            e = knights_ease(x, -0x1FF);
            k->scale = (e * 0xFF8 >> 12) + 8;
            k->shade = 0x1000 - e;
        } else if ((f -= 15) < 31) {
            if (!f) {
                k->scale = 0x1000;
                k->shade = 0;
                k->rot.vz = 0;
            }
            if (f >= 16) {
                x = ((f - 15) << 12) / 16;
                k->rot.vy = (unsigned int)x >> 1;
                k->rot.vx = (unsigned int)(x * 3) >> 4;
            }
            a = 0x600;
            r = 5000;
        } else if ((f -= 31) < 25) {
            x = (f << 12) / 25;
            e = knights_ease(x, 0x2FF);
            a = 0x600;
            r = (e * 5000 >> 12) + 5000;
            e = knights_ease(x, -0x1FF);
            k->scale = (e * -0xFF8 >> 12) + 0x1000;
            k->shade = e;
        } else {
            t->state = -1;
            return;
        }
        RotMatrixYXZ(&knights_orbit_turn, &knights_orbit_scratch->m);
        knights_orbit_scratch->v.vx = rcos(a) * r >> 12;
        knights_orbit_scratch->v.vy = rsin(a) * r >> 12;
        knights_orbit_scratch->v.vz = 0;
        knights_orbit_scratch->scale.vx = knights_orbit_scratch->scale.vz = 0x1000;
        knights_orbit_scratch->scale.vy = 0x800;
        ScaleMatrix(&knights_orbit_scratch->m, &knights_orbit_scratch->scale);
        ApplyMatrixSV(&knights_orbit_scratch->m, &knights_orbit_scratch->v, &knights_orbit_scratch->v);
        k->pos.vx = knights_orbit_scratch->v.vx;
        k->pos.vy = knights_orbit_scratch->v.vy;
        k->pos.vz = knights_orbit_scratch->v.vz + 15000;
        knights_body_animate(k);
        t->frame++;
    }
}

void knights_point_hit(int target, int arg)
{
    knights_ring(&knights_point_flash, &knights_hit_points[target]);
}

/* Takes each target's hit point once, then starts a flash on each. */
void knights_points_task(void)
{
    BattleTask *t = &D_80162978[D_8015169C];
    int i;

    if (D_80062D98)
        return;
    if (!t->s.x2)
        for (i = 0; i < 10; i++)
            if (knights_targets >> i & 1)
                knights_actor_bone_view(i, D_801518E4[i].bone[0], &knights_hit_points[i]);
    battle_each_target(knights_targets, 0, 0, knights_point_hit);
    if (++t->s.x2 > 0)
        t->s.state = -1;
}

int knights_dive_task(void)
{
    KnightsBodyTask *t = (KnightsBodyTask *)&D_80162978[D_8015169C];
    KnightsBody *k = t->body;
    int f, e, z;

    if (t->frame)
        knights_body_draw(k);
    else
        k->flags |= 1;
    if (t->frame == 5) {
        knights_trail(k, 0x2E, &knights_dive_trail);
        knights_trail(k, 0x2E, &knights_dive_trail2);
    }
    if (D_80062D98)
        return;
    if (t->frame == 26) {
        knights_body_motes(k);
        battle_task_start(knights_points_task);
        battle_task_start(knights_flash_task);
        knights_blow_hits();
    }
    f = t->frame;
    if (f < 37) {
        e = knights_ease((f << 12) / 37, -0x3D0);
        z = (e * -15000 >> 12) + 10000;
        if (f < 12) {
            if (!f)
                k->aim.vx = 0x200;
            e = knights_ease((f << 12) / 12, -0x1FF);
            k->scale = e;
            k->shade = 0x1000 - e;
        } else if ((f -= 12) < 25) {
            if (!f) {
                k->scale = 0x1000;
                k->shade = 0;
            }
        }
    } else if ((f -= 37) < 14) {
        f = (f << 12) / 14;
        e = knights_ease(f, -0x1FF);
        k->scale = (e * -0x1000 >> 12) + 0x1000;
        k->shade = e;
        e = knights_ease(f, 0x3FF);
        z = (e * -10000 >> 12) - 5000;
    } else {
        t->state = -1;
        return;
    }
    RotMatrixYXZ(&knights_dive_turn, &knights_dive_scratch->m);
    knights_dive_scratch->v.vx = 0;
    knights_dive_scratch->v.vy = 0;
    knights_dive_scratch->v.vz = z;
    ApplyMatrixSV(&knights_dive_scratch->m, &knights_dive_scratch->v, &knights_dive_scratch->v);
    k->pos.vx = knights_dive_scratch->v.vx;
    k->pos.vy = knights_dive_scratch->v.vy - 500;
    k->pos.vz = knights_dive_scratch->v.vz + 10000;
    knights_body_animate(k);
    t->frame++;
}

void knights_rubble_task(void)
{
    KnightsFlyingShard *t = (KnightsFlyingShard *)&D_80162978[D_8015169C];
    int x, e;

    x = (t->frame << 12) / 30;
    e = knights_ease(x, 0x1E0);
    knights_rubble_scratch->v.vx = t->rot.b[0] << 4;
    knights_rubble_scratch->v.vy = t->rot.b[1] << 4;
    knights_rubble_scratch->v.vz = t->rot.b[2] << 4;
    RotMatrixYXZ(&knights_rubble_scratch->v, &knights_rubble_scratch->m);
    knights_rubble_scratch->m.t[0] = t->pos.vx + (t->move.vx * e >> 12);
    knights_rubble_scratch->m.t[1] = t->pos.vy + (t->move.vy * e >> 12);
    knights_rubble_scratch->m.t[2] = t->pos.vz + (t->move.vz * e >> 12);
    knights_rubble_scratch->scale.vx = knights_rubble_scratch->scale.vy = knights_rubble_scratch->scale.vz =
        t->size * ((knights_ease(x, -0x1E0) * -0x1000 >> 12) + 0x1000) >> 12;
    ScaleMatrix(&knights_rubble_scratch->m, &knights_rubble_scratch->scale);
    CompMatrix(&knights_camera, &knights_rubble_scratch->m, &knights_rubble_scratch->m);
    SetRotMatrix(&knights_rubble_scratch->m);
    SetTransMatrix(&knights_rubble_scratch->m);
    D_80163C74 = battle_draw_part(&knights_rubble_draw, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= 30) {
        t->state = -1;
        return;
    }
    t->rot.b[0] += t->spin[0];
    t->rot.b[1] += t->spin[1];
    t->rot.b[2] += t->spin[2];
}

/* Throws shards out from around knights_rubbles_from, away from knights_rubbles_away: one a frame (a rate in 256ths) for 10 frames. */
void knights_rubbles_task(void)
{
    BattleTask *t = &D_80162978[D_8015169C];
    KnightsFlyingShard *s;
    int n, i, r;

    if (D_80062D98)
        return;
    n = t->s.x2 * 0x100 & 0xFF;
    for (i = n + 0x100; i >= 0x100; i -= 0x100) {
        s = (KnightsFlyingShard *)&D_80162978[battle_task_start(knights_rubble_task)];
        knights_rubbles_scratch->vx = rand() % 8000 - 4000;
        knights_rubbles_scratch->vy = 0;
        knights_rubbles_scratch->vz = rand() % 8000 - 4000;
        s->pos.vx = knights_rubbles_from.vx + knights_rubbles_scratch->vx;
        s->pos.vy = knights_rubbles_from.vy;
        s->pos.vz = knights_rubbles_from.vz + knights_rubbles_scratch->vz;
        knights_rubbles_scratch->vx = knights_rubbles_away.vx - knights_rubbles_from.vx;
        knights_rubbles_scratch->vy = knights_rubbles_away.vy - knights_rubbles_from.vy;
        knights_rubbles_scratch->vz = knights_rubbles_away.vz - knights_rubbles_from.vz;
        r = rand() % 1024 + 0x1400;
        s->move.vx = knights_rubbles_scratch->vx * r >> 12;
        s->move.vy = knights_rubbles_scratch->vy * r >> 12;
        s->move.vz = knights_rubbles_scratch->vz * r >> 12;
        s->rot.all = rand() & 0xFFFFFF;
        s->spin[0] = rand() % 4 - 2;
        s->spin[1] = rand() % 4 - 2;
        s->spin[2] = rand() % 4 - 2;
        s->size = rand() % 4096 + 0x2000;
    }
    if (++t->s.x2 >= 10)
        t->s.state = -1;
}

/* A puff: grows in over 5 frames and shrinks away over 5. */
void knights_puff_task(void)
{
    KnightsFlyingShard *t = (KnightsFlyingShard *)&D_80162978[D_8015169C];
    int f = t->frame, e, s;

    if (f < 5) {
        e = knights_ease((f << 12) / 5, 0x1FF);
        s = t->size * e >> 12;
    } else if ((f -= 5) < 5) {
        e = knights_ease((f << 12) / 5, -0x1FF);
        s = t->size * (0x1000 - e) >> 12;
    } else {
        t->state = -1;
        return;
    }
    knights_sprite_matrix(&t->pos, s, -500);
    D_80163C74 = battle_draw_part(&knights_puff_draw, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}

/* The ground breaking at pos: starts the shards, then a puff every other frame from frame 30 to 39. */
void knights_quake_task(void)
{
    KnightsFlyingShard *t = (KnightsFlyingShard *)&D_80162978[D_8015169C];
    KnightsFlyingShard *s;
    int n, i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        s = (KnightsFlyingShard *)&D_80162978[battle_task_start(knights_rubbles_task)];
        s->pos.vx = t->pos.vx * 2;
        s->pos.vy = t->pos.vy * 2;
        s->pos.vz = t->pos.vz * 2;
        s->move.vx = -s->pos.vx / 30;
        s->move.vy = -s->pos.vy / 30;
        s->move.vz = -s->pos.vz / 30;
    }
    if (t->frame >= 30 && t->frame < 40) {
        n = (t->frame - 30) * 0x80 & 0xFF;
        for (i = n + 0x80; i >= 0x100; i -= 0x100) {
            s = (KnightsFlyingShard *)&D_80162978[battle_task_start(knights_puff_task)];
            s->pos.vx = rand() % 6000 - 3000;
            s->pos.vy = 0;
            s->pos.vz = rand() % 6000 - 3000;
            s->size = rand() % 2048 + 0x800;
        }
    }
    if (t->frame == 30)
        knights_blow_hits();
    if (t->frame == 35)
        t->state = -1;
    t->frame++;
}

int knights_slam_task(void)
{
    KnightsBodyTask *t = (KnightsBodyTask *)&D_80162978[D_8015169C];
    KnightsBody *k = t->body;
    int f, x, e, r, a;

    if (t->frame)
        knights_body_draw(k);
    else {
        knights_trail(k, 0x5F, &knights_slam_trail);
        knights_trail(k, 0x5F, &knights_slam_trail2);
    }
    if (!D_80062D98) {
        if (t->frame == 71)
            knights_node_view(&k->bones[30],
                          &((KnightsFlyingShard *)&D_80162978[battle_task_start(knights_quake_task)])->pos);
        f = t->frame;
        if (f < 40) {
            if (!f) {
                k->look = 1;
                k->aim.vx = 0;
                k->aim.vy = 0;
                k->aim.vz = 20000;
            }
            x = (f << 12) / 40;
            e = knights_ease(x, -0x3D0);
            a = (e * 0x380 >> 12) + 0x300;
            r = (e * 7000 >> 12) + 5000;
            e = knights_ease(x, -0x1FF);
            k->scale = (e * 0xFF8 >> 12) + 8;
            k->shade = 0x1000 - e;
        } else if ((f -= 40) < 40) {
            a = 0x680;
            if (!f) {
                k->scale = 0x1000;
                k->shade = 0;
            }
            r = 12000;
        } else if ((f -= 40) < 15) {
            x = (f << 12) / 15;
            e = knights_ease(x, 0x2FF);
            r = (e * 8000 >> 12) + 12000;
            a = 0x680;
        } else {
            t->state = -1;
            return;
        }
        RotMatrixYXZ(&knights_slam_turn, &knights_slam_scratch->m);
        knights_slam_scratch->v.vx = rcos(a) * r >> 12;
        knights_slam_scratch->v.vy = rsin(a) * r >> 12;
        knights_slam_scratch->v.vz = 0;
        knights_slam_scratch->scale.vx = knights_slam_scratch->scale.vz = 0x1000;
        knights_slam_scratch->scale.vy = 0x800;
        ScaleMatrix(&knights_slam_scratch->m, &knights_slam_scratch->scale);
        ApplyMatrixSV(&knights_slam_scratch->m, &knights_slam_scratch->v, &knights_slam_scratch->v);
        k->pos.vx = knights_slam_scratch->v.vx;
        k->pos.vy = knights_slam_scratch->v.vy;
        k->pos.vz = knights_slam_scratch->v.vz + 20000;
        if (k->pos.vz > 20000)
            k->rot.vz = 0x800;
        else
            k->rot.vz = 0;
        knights_body_animate(k);
        t->frame++;
    }
}

void knights_arc_hit(int target, int arg)
{
    SVECTOR pos;

    knights_actor_bone_view(target, D_801518E4[target].bone[0], &pos);
    knights_ring(&knights_arc_flash, &pos);
}

int knights_arc_task(void)
{
    KnightsBodyTask *t = (KnightsBodyTask *)&D_80162978[D_8015169C];
    KnightsBody *k = t->body;
    int f, e, r, a;

    if (t->frame)
        knights_body_draw(k);
    else {
        knights_trail(k, 0x4C, &knights_arc_trail);
        knights_trail(k, 0x4C, &knights_arc_trail2);
    }
    if (D_80062D98)
        return;
    if (t->frame == 51) {
        knights_body_motes(k);
        battle_each_target(knights_targets, 0, 0, knights_arc_hit);
        battle_task_start(knights_flash_task);
        knights_blow_hits();
    }
    f = t->frame;
    if (f < 25) {
        if (!f) {
            k->aim.vx = -0x400;
            k->aim.vy = 0;
            k->aim.vz = 0x800;
        }
        f = (f << 12) / 25;
        e = knights_ease(f, 0x2F0);
        a = (e * 0x600 >> 12) + 0x200;
        r = (e * -1000 >> 12) + 5000;
        e = knights_ease(f, -0x1FF);
        k->scale = (e * 0xFF8 >> 12) + 8;
        k->shade = 0x1000 - e;
    } else if ((f -= 25) < 10) {
        if (!f) {
            k->scale = 0x1000;
            k->shade = 0;
        }
        a = 0x800;
        r = 4000;
        e = knights_ease((f << 12) / 10, 0x2FF);
        k->aim.vx = (e * -0x400 >> 12) - 0x400;
    } else if ((f -= 10) < 41) {
        if (!f)
            k->aim.vx = -0x800;
        e = knights_ease((f << 12) / 41, -0x2F0);
        a = 0x800;
        r = (e * -14000 >> 12) + 4000;
        if (f > 26) {
            e = knights_ease(((f - 26) << 12) / 15, -0x1FF);
            k->scale = (e * -0xFF8 >> 12) + 0x1000;
            k->shade = e;
        }
    } else {
        t->state = -1;
        return;
    }
    RotMatrixYXZ(&knights_arc_turn, &knights_arc_scratch->m);
    knights_arc_scratch->v.vx = rcos(a) * r >> 12;
    knights_arc_scratch->v.vy = rsin(a) * r >> 12;
    knights_arc_scratch->v.vz = 0;
    knights_arc_scratch->scale.vy = knights_arc_scratch->scale.vx = knights_arc_scratch->scale.vz = 0x1000;
    ScaleMatrix(&knights_arc_scratch->m, &knights_arc_scratch->scale);
    ApplyMatrixSV(&knights_arc_scratch->m, &knights_arc_scratch->v, &knights_arc_scratch->v);
    k->pos.vx = knights_arc_scratch->v.vx;
    k->pos.vy = knights_arc_scratch->v.vy;
    k->pos.vz = knights_arc_scratch->v.vz + 10000;
    knights_body_animate(k);
    t->frame++;
}

void knights_fall_hit(int target, int arg)
{
    SVECTOR pos;

    knights_actor_bone_view(target, D_801518E4[target].bone[0], &pos);
    knights_ring(&knights_fall_flash1, &pos);
    knights_ring(&knights_fall_flash2, &pos);
}

void knights_fall_flash(void)
{
    knights_ring(&knights_fall_flash3, &knights_fall_flash_pos);
    battle_each_target(knights_targets, 0, 0, knights_fall_hit);
}

int knights_fall_task(void)
{
    KnightsBodyTask *t = (KnightsBodyTask *)&D_80162978[D_8015169C];
    KnightsBody *k = t->body;
    int f, x, e;

    if (t->frame)
        knights_body_draw(k);
    else
        knights_trail(k, 0x48, &knights_fall_trail);
    if (D_80062D98)
        return;
    if (t->frame == 56) {
        knights_body_motes(k);
        knights_fall_flash();
        battle_task_start(knights_flash_task);
        knights_blow_hits();
    }
    f = t->frame;
    if (f < 18) {
        x = (f << 12) / 18;
        e = knights_ease(x, 0x3D0);
        knights_fall_scratch->vx = 0;
        knights_fall_scratch->vy = (e * -6000 >> 12) + 5000;
        knights_fall_scratch->vz = 3000;
        e = knights_ease(x, 0x3D0);
        k->scale = (e * 0xFF8 >> 12) + 8;
        k->shade = 0x1000 - e;
    } else if ((f -= 18) < 38) {
        if (!f) {
            k->scale = 0x1000;
            k->shade = 0;
        }
        knights_fall_scratch->vx = 0;
        knights_fall_scratch->vy = -1000;
        knights_fall_scratch->vz = 3000;
    } else if ((f -= 38) < 16) {
        x = (f << 12) / 16;
        e = knights_ease(x, -0x3D0);
        knights_fall_scratch->vx = 0;
        knights_fall_scratch->vy = (e * -9000 >> 12) - 1000;
        knights_fall_scratch->vz = 3000;
        e = knights_ease(x, -0x3D0);
        k->scale = (e * -0xFF8 >> 12) + 0x1000;
        k->shade = e;
    } else {
        t->state = -1;
        return;
    }
    k->pos.vx = knights_fall_scratch->vx;
    k->pos.vy = knights_fall_scratch->vy;
    k->pos.vz = knights_fall_scratch->vz + 10000;
    knights_body_animate(k);
    t->frame++;
}

void knights_charge_hit(int target, int arg)
{
    SVECTOR pos;

    knights_actor_bone_view(target, D_801518E4[target].bone[0], &pos);
    knights_ring(&knights_charge_flash, &pos);
    knights_ring(&knights_charge_flash2, &pos);
}

int knights_charge_task(void)
{
    KnightsBodyTask *t = (KnightsBodyTask *)&D_80162978[D_8015169C];
    KnightsBody *k = t->body;
    int f, x, e, r, a;

    if (t->frame)
        knights_body_draw(k);
    else
        knights_trail(k, 0x47, &knights_charge_trail);
    if (!D_80062D98) {
        if (t->frame == 56) {
            knights_body_motes(k);
            battle_each_target(knights_targets, 0, 0, knights_charge_hit);
            battle_task_start(knights_flash_task);
            knights_blow_hits();
        }
        f = t->frame;
        if (f < 30) {
            if (!f) {
                k->look = 1;
                k->aim.vx = 0;
                k->aim.vy = 0;
                k->aim.vz = 15000;
            }
            x = (f << 12) / 30;
            e = knights_ease(x, -0x2F0);
            r = 5000;
            a = e * 0x800 >> 12;
            k->rot.vx = k->rot.vz = (e * -0x400 >> 12) + 0x400;
            e = knights_ease(x, -0x2F0);
            k->scale = (e * 0xFF8 >> 12) + 8;
            k->shade = 0x1000 - e;
        } else if ((f -= 30) < 11) {
            a = 0x800;
            if (!f) {
                k->look = 2;
                k->scale = 0x1000;
                k->rot.vx = k->rot.vz = 0;
                k->shade = 0;
                k->aim.vx = -k->pos.vx;
                k->aim.vy = -k->pos.vy;
                k->aim.vz = 15000 - k->pos.vz;
            }
            r = 5000;
        } else if ((f -= 11) < 30) {
            x = (f << 12) / 30;
            e = knights_ease(x, -0x3F0);
            a = 0x800;
            r = (e * -15000 >> 12) + 5000;
        } else {
            t->state = -1;
            return;
        }
        RotMatrixYXZ(&knights_charge_turn, &knights_charge_scratch->m);
        knights_charge_scratch->v.vx = rcos(a) * r >> 12;
        knights_charge_scratch->v.vy = rsin(a) * r >> 12;
        knights_charge_scratch->v.vz = 0;
        knights_charge_scratch->scale.vx = knights_charge_scratch->scale.vz = 0x1000;
        knights_charge_scratch->scale.vy = 0x800;
        ScaleMatrix(&knights_charge_scratch->m, &knights_charge_scratch->scale);
        ApplyMatrixSV(&knights_charge_scratch->m, &knights_charge_scratch->v, &knights_charge_scratch->v);
        k->pos.vx = knights_charge_scratch->v.vx;
        k->pos.vy = knights_charge_scratch->v.vy;
        k->pos.vz = knights_charge_scratch->v.vz + 15000;
        knights_body_animate(k);
        t->frame++;
    }
}

/* A flash over the screen: grows over 4 frames, holds 4, then stretches out over 15 as the screen fades back in;
 * the screen fades out as it ends. */
void knights_screen_flash_task(void);

#ifdef NON_MATCHING
/* One register: the game moves the ease into v1 and works the width out in v0, this C the other way round. */
void knights_screen_flash_task(void)
{
    BattleTask *t = &D_80162978[D_8015169C];
    int f = t->s.x2, e;

    if (f < 4) {
        f = (f << 12) / 4;
        knights_screen_flash_matrix.m[2][2] = knights_screen_flash_matrix.m[1][1] = knights_screen_flash_matrix.m[0][0] = f >> 3;
    } else if ((f -= 4) < 4) {
        knights_screen_flash_matrix.m[2][2] = knights_screen_flash_matrix.m[1][1] = knights_screen_flash_matrix.m[0][0] = 0x200;
    } else if ((f -= 4) < 15) {
        e = knights_ease((f << 12) / 15, 0x3FF);
        knights_screen_flash_matrix.m[0][0] = (e * 0x1600 >> 12) + 0x200;
        knights_screen_flash_matrix.m[2][2] = knights_screen_flash_matrix.m[1][1] = 0x200;
        if (f == 11)
            battle_fade_in(4);
    } else {
        battle_fade_out(5);
        t->s.state = -1;
        return;
    }
    SetRotMatrix(&knights_screen_flash_matrix);
    SetTransMatrix(&knights_screen_flash_matrix);
    D_80163C74 = battle_draw_part(&knights_screen_flash_draw, &D_801517C0->tail[5], 0, D_80163C74);
    if (!D_80062D98)
        t->s.x2++;
}
#else
INCLUDE_ASM("asm/magic/knights/nonmatchings/knights", knights_screen_flash_task);
#endif

void knights_last_hit(int target, int arg)
{
    SVECTOR pos;

    knights_actor_bone_view(target, D_801518E4[target].bone[0], &pos);
    knights_ring(&knights_last_flash, &pos);
}

/* A beam between two points, drawn twice: swells in over 5 frames, then stretches and thins out over 20. */
void knights_beam_task(void)
{
    BattleTask *t = &D_80162978[D_8015169C];
    int f = t->s.x2, x, e;

    if (f < 5) {
        x = knights_ease((f << 12) / 5, 0x1F0);
        knights_beam_matrix.m[0][0] = knights_beam_matrix.m[1][1] = knights_beam_matrix.m[2][2] = x >> 2;
    } else if ((f -= 5) < 20) {
        x = (f << 12) / 20;
        e = knights_ease(x, -0x1F0);
        knights_beam_matrix.m[0][0] = (e * 0x7C00 >> 12) + 0x400;
        e = knights_ease(x, 0x4FF);
        knights_beam_matrix.m[1][1] = (e * -0x400 >> 12) + 0x400;
    } else {
        t->s.state = -1;
        return;
    }
    SetRotMatrix(&knights_camera);
    SetTransMatrix(&knights_camera);
    RotTrans(&knights_beam_end1, (VECTOR *)knights_beam_scratch->a.t, &knights_beam_scratch->flag);
    RotTrans(&knights_beam_end2, (VECTOR *)knights_beam_scratch->b.t, &knights_beam_scratch->flag);
    SetRotMatrix(&knights_beam_matrix);
    SetTransMatrix(&knights_beam_scratch->a);
    D_80163C74 = battle_draw_part(&knights_beam_draw, &D_801517C0->tail[5], 0, D_80163C74);
    SetTransMatrix(&knights_beam_scratch->b);
    D_80163C74 = battle_draw_part(&knights_beam_draw, &D_801517C0->tail[5], 0, D_80163C74);
    if (!D_80062D98)
        t->s.x2++;
}

int knights_last_task(void)
{
    KnightsBodyTask *t = (KnightsBodyTask *)&D_80162978[D_8015169C];
    KnightsBody *k = t->body;
    int f, e;

    if (t->frame)
        knights_body_draw(k);
    else
        knights_trail(k, 0x78, &knights_last_trail);
    if (D_80062D98)
        return;
    if (t->frame == 110)
        battle_task_start(knights_screen_flash_task);
    if (t->frame == 112) {
        battle_each_target(knights_targets, 0, 0, knights_last_hit);
        knights_body_motes(k);
        knights_blow_hits();
    }
    f = t->frame;
    if (f < 48) {
        if (!f) {
            k->pos.vz = -5000;
            k->pos.vx = 0;
            k->aim.vy = 0x800;
        }
        e = knights_ease((f << 12) / 48, 0x180);
        k->pos.vy = (e * -12000 >> 12) + 10000;
        k->shade = 0x1000 - e;
        k->scale = e;
    } else if ((f -= 48) < 18) {
        if (!f) {
            k->pos.vy = -2000;
            k->shade = 0;
            k->scale = 0x1000;
        }
        if (f == 5)
            battle_task_start(knights_beam_task);
    } else if ((f -= 18) >= 54) {
        t->state = -1;
        return;
    }
    /* held still while it strikes */
    if (!(t->frame >= 48 && t->frame < 66))
        knights_body_animate(k);
    t->frame++;
}

/* A broken-glass layer: count copies of the shards, each 0x99E further back from z + (scroll % 4924) and with v
 * mirrored every other one, drawn by the camera matrix m in front of everything. */
void knights_glass_draw(MATRIX *m, int scroll, int z, int count, int kind)
{
    BattleShards *s;
    MATRIX cm;
    int i, j, back, depth, screen;

    switch (kind) {
    case 0:
        s = &knights_glass_shards;
        break;
    case 1:
        s = &knights_glass_shards1;
        break;
    default:
        s = &knights_glass_shards2;
    }
    depth = scroll % 4924;
    if (depth < 0x99E) {
        s->flags &= ~0x200;
        s->uv &= 0xFF;
    } else {
        depth -= 0x99E;
        s->flags |= 0x200;
        s->uv = (s->uv & 0xFF) | 0x200;
    }
    knights_glass_place.t[0] = knights_glass_place.t[1] = 0;
    knights_glass_place.t[2] = depth + z;
    back = 0;
    screen = ReadGeomScreen();
    SetGeomScreen(0x100);
    CompMatrix(m, &knights_glass_place, &cm);
    SetRotMatrix(&cm);
    SetTransMatrix(&cm);
    for (i = 0; i < 288; i++)
        knights_glass_offsets[i].vx = knights_glass_offsets[i].vy = knights_glass_offsets[i].vz = 0;
    for (i = 0; i < count; i++) {
        if (kind < 2) {
            if (knights_glass_layers >= 2)
                D_80163C74 = battle_draw_shards(s, &D_801517C0->ot[4094], 0, D_80163C74);
            else
                knights_packet = battle_draw_shards(s, &D_801517C0->ot[4094], 0, knights_packet);
        } else {
            if (knights_glass_layers >= 2)
                D_80163C74 = knights_draw_clipped(s, &D_801517C0->ot[4094], 0, D_80163C74);
            else
                knights_packet = knights_draw_clipped(s, &D_801517C0->ot[4094], 0, knights_packet);
        }
        back += 0x99E;
        s->flags ^= 0x200;
        s->uv ^= 0x200;
        for (j = 287; j >= 0; j--)
            knights_glass_offsets[j].vz = back;
        knights_glass_layers++;
    }
    SetGeomScreen(screen);
}

void knights_glass_task(void)
{
    KnightsGlassTask *t = (KnightsGlassTask *)&D_80162978[D_8015169C];
    KnightsGlass *g = t->glass;
    int f, x;

    RotMatrixYXZ(&g->rot, &knights_glass_scratch->m);
    ScaleMatrix(&knights_glass_scratch->m, &g->scale);
    f = t->frame;
    if (f < g->in) {
        x = (f << 12) / g->in;
        SetFarColor(0, 0, 0);
        DpqColor(&g->rgb, 0x1000 - x, &knights_glass_scratch->rgb);
    } else if ((f -= g->in) < g->hold) {
        knights_glass_scratch->rgb = g->rgb;
    } else if ((f -= g->hold) < g->out) {
        x = (f << 12) / g->out;
        SetFarColor(0, 0, 0);
        DpqColor(&g->rgb, x, &knights_glass_scratch->rgb);
    } else {
        t->state = -1;
        return;
    }
    knights_glass_scratch->m.t[0] = 0;
    knights_glass_scratch->m.t[1] = 0;
    knights_glass_scratch->m.t[2] = 0x100;
    SetFarColor(knights_glass_scratch->rgb.r, knights_glass_scratch->rgb.g, knights_glass_scratch->rgb.b);
    ReadGeomOffset(&knights_glass_scratch->ofx, &knights_glass_scratch->ofy);
    SetGeomOffset(0xA0, 0x53);
    knights_glass_draw(&knights_glass_scratch->m, t->frame * g->speed + g->scroll, g->z, g->count, g->kind);
    SetGeomOffset(knights_glass_scratch->ofx, knights_glass_scratch->ofy);
    if (!D_80062D98) {
        g->rot.vx += g->spin.vx;
        g->rot.vy += g->spin.vy;
        g->rot.vz += g->spin.vz;
        t->frame++;
    }
}

void knights_glass_start(KnightsGlass *g)
{
    ((KnightsGlassTask *)&D_80162978[battle_task_start(knights_glass_task)])->glass = g;
}

void knights_streak_task(void)
{
    KnightsStreak *t = (KnightsStreak *)&D_80162978[D_8015169C];
    int s, r;

    knights_streak_scratch->v.vx = 0;
    knights_streak_scratch->v.vy = 0;
    knights_streak_scratch->v.vz = t->angle;
    RotMatrixYXZ(&knights_streak_scratch->v, &knights_streak_scratch->m);
    s = 0x1000 - knights_ease((t->frame << 12) / 10, 0x4E0);
    r = t->dist * s >> 12;
    knights_streak_scratch->m.t[0] = -(r * rsin(t->angle) >> 12);
    knights_streak_scratch->m.t[1] = (r * rcos(t->angle) >> 12) - 0x25;
    knights_streak_scratch->m.t[2] = 0x200;
    knights_streak_scratch->scale.vx = 0x20;
    knights_streak_scratch->scale.vy = s * 0x100 >> 12;
    knights_streak_scratch->scale.vz = 0;
    ScaleMatrix(&knights_streak_scratch->m, &knights_streak_scratch->scale);
    SetRotMatrix(&knights_streak_scratch->m);
    SetTransMatrix(&knights_streak_scratch->m);
    D_80163C74 = battle_draw_part(&knights_streak_draw, &D_801517C0->ot[4093], 0, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= 10)
        t->state = -1;
}

/* Starts streaks at a rate (in 256ths a frame) that rises over 30 frames, holds 56 and falls over 37. */
void knights_streaks_task(void)
{
    BattleTask *t = &D_80162978[D_8015169C];
    KnightsStreak *s;
    int f, rate;

    if (D_80062D98)
        return;
    f = t->s.x2;
    if (f < 30)
        rate = (f << 12) / 30 * 0x400 >> 12;
    else if ((f -= 30) < 56)
        rate = 0x400;
    else if ((f -= 56) < 37)
        rate = ((f << 12) / 37 * -0x400 >> 12) + 0x400;
    else {
        t->s.state = -1;
        return;
    }
    for (knights_streak_owed += rate; knights_streak_owed >= 0x100; knights_streak_owed -= 0x100) {
        s = (KnightsStreak *)&D_80162978[battle_task_start(knights_streak_task)];
        s->dist = rand() % 200 + 300;
        s->xE = -s->dist / 10;
        s->angle = rand() & 0xFFF;
    }
    t->s.x2++;
}

/* A dust mote: 10 frames, swept round by angle as its height eases down. */
#ifdef NON_MATCHING
/* Register allocation only: the game keeps the ease in s0 and the radius in s1, this C the other way round. */
void knights_dust_task(void)
{
    KnightsMote *t = (KnightsMote *)&D_80162978[D_8015169C];
    KnightsScratch *p = knights_dust_place;
    int k, r;

    p->v.vx = 0;
    p->v.vy = 0;
    p->v.vz = t->angle;
    RotMatrixYXZ(&p->v, &p->m);
    k = knights_ease((t->frame << 12) / 10, -0x4E0);
    r = t->size * k >> 12;
    knights_dust_place->m.t[0] = -(r * rsin(t->angle) >> 12);
    knights_dust_place->m.t[1] = (r * rcos(t->angle) >> 12) - 0x25;
    knights_dust_place->m.t[2] = 0x200;
    knights_dust_place->scale.vx = 0x20;
    knights_dust_place->scale.vy = (k << 8) >> 12;
    knights_dust_place->scale.vz = 0;
    ScaleMatrix(&knights_dust_place->m, &knights_dust_place->scale);
    SetRotMatrix(&knights_dust_place->m);
    SetTransMatrix(&knights_dust_place->m);
    D_80163C74 = battle_draw_part(&knights_dust_draw, &D_801517C0->ot[4093], 0, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= 10)
        t->state = -1;
}
#else
INCLUDE_ASM("asm/magic/knights/nonmatchings/knights", knights_dust_task);
#endif

/* Starts dust motes: more each frame up to 57, 3 a frame till 189, fewer over 15 more, then ends. */
#ifdef NON_MATCHING
/* Register allocation only: the game keeps f in v1, this C in a0 (the paused flag's register). */
void knights_dusts_task(void)
{
    KnightsFade *t = (KnightsFade *)&D_80162978[D_8015169C];
    KnightsMote *m;
    int f;

    if (D_80062D98)
        return;
    /* f becomes the frame's share */
    f = t->frame;
    if (f < 57) {
        f = (f << 12) / 57 * 0x300 >> 12;
    } else if ((f -= 57) < 132) {
        f = 0x300;
    } else if ((f -= 132) < 15) {
        f = 0x300 + (-0x300 * ((f << 12) / 15) >> 12);
    } else {
        t->state = -1;
        return;
    }
    knights_dust_count += f;
    while (knights_dust_count >= 0x100) {
        m = (KnightsMote *)&D_80162978[battle_task_start(knights_dust_task)];
        m->size = rand() % 200 + 300;
        m->angle = rand() & 0xFFF;
        knights_dust_count -= 0x100;
    }
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/knights/nonmatchings/knights", knights_dusts_task);
#endif

/* Packs s as a sprite and its draw mode into p, both onto ot; returns the next packet. */
KnightsSprt *knights_add_sprite(KnightsSprite *s, unsigned int *ot, KnightsSprt *p)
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

/* The glow: a band of three sprites scrolling across the screen, faded in, held and out. */
void knights_glow_task(void)
{
    KnightsFade *t = (KnightsFade *)&D_80162978[D_8015169C];
    KnightsSprite *s;
    int f, k;

    f = t->frame;
    if (f < t->in) {
        k = (f << 12) / t->in;
        knights_glow_band.r = knights_glow_band.g = knights_glow_band.b = k >> 5;
    } else if ((f -= t->in) < t->hold) {
        knights_glow_band.r = knights_glow_band.g = knights_glow_band.b = 0x80;
    } else if ((f -= t->hold) < t->out) {
        k = (f << 12) / t->out;
        knights_glow_band.r = knights_glow_band.g = knights_glow_band.b = 0x80 + (-0x80 * k >> 12);
    } else {
        t->state = -1;
        return;
    }
    s = &knights_glow_band;
    s->x = knights_glow_scroll - 0x100;
    D_80163C74 = knights_add_sprite(s, &D_801517C0->ot[4095], D_80163C74);
    s->x += 0x100;
    D_80163C74 = knights_add_sprite(s, &D_801517C0->ot[4095], D_80163C74);
    s->x += 0x100;
    D_80163C74 = knights_add_sprite(s, &D_801517C0->ot[4095], D_80163C74);
    if (!D_80062D98) {
        knights_glow_scroll = (knights_glow_scroll + 4) & 0xFF;
        t->frame++;
    }
}

/* The dome over the scene: fades in, holds, fades out (its shade the other way round). */
void knights_dome_task(void)
{
    KnightsFade *t = (KnightsFade *)&D_80162978[D_8015169C];
    int f;

    f = t->frame;
    if (f < t->in) {
        f = (f << 12) / t->in;
        knights_dome_draw.shade = 0x1000 - f;
    } else if ((f -= t->in) < t->hold) {
        knights_dome_draw.shade = 0;
    } else if ((f -= t->hold) < t->out) {
        f = (f << 12) / t->out;
        knights_dome_draw.shade = f;
    } else {
        t->state = -1;
        return;
    }
    knights_dome_place->m = knights_camera;
    knights_dome_place->scale.vx = knights_dome_place->scale.vy = knights_dome_place->scale.vz = 0x300;
    ScaleMatrix(&knights_dome_place->m, &knights_dome_place->scale);
    knights_dome_place->m.t[1] = -0x25;
    knights_dome_place->m.t[0] = 0;
    knights_dome_place->m.t[2] = 0x200;
    SetRotMatrix(&knights_dome_place->m);
    SetTransMatrix(&knights_dome_place->m);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&knights_dome_draw, &D_801517C0->ot[4094], 0, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}

/* A spinning piece at pos, faded in, held and out by its record. */
void knights_piece_task(void)
{
    KnightsPieceTask *t = (KnightsPieceTask *)&D_80162978[D_8015169C];
    KnightsPiece *p = t->piece;
    int f, k;

    if (!p->kind)
        knights_piece_drawn = &knights_piece_draw0;
    else
        knights_piece_drawn = &knights_piece_draw1;
    f = t->frame;
    if (f < p->in) {
        k = (f << 12) / p->in;
        knights_piece_drawn->shade = 0x1000 - k;
    } else if ((f -= p->in) < p->hold) {
        knights_piece_drawn->shade = 0;
    } else if ((f -= p->hold) < p->out) {
        k = (f << 12) / p->out;
        knights_piece_drawn->shade = k;
    } else {
        t->state = -1;
        return;
    }
    RotMatrixYXZ(&p->rot, &knights_piece_place->m);
    knights_piece_place->scale.vx = knights_piece_place->scale.vy = knights_piece_place->scale.vz = 0x300;
    ScaleMatrix(&knights_piece_place->m, &knights_piece_place->scale);
    knights_piece_place->m.t[0] = t->pos.vx;
    knights_piece_place->m.t[1] = t->pos.vy;
    knights_piece_place->m.t[2] = t->pos.vz;
    SetRotMatrix(&knights_piece_place->m);
    SetTransMatrix(&knights_piece_place->m);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(knights_piece_drawn, &D_801517C0->ot[4094], 0, D_80163C74);
    if (!D_80062D98) {
        p->rot.vx += p->spin.vx;
        p->rot.vy += p->spin.vy;
        p->rot.vz += p->spin.vz;
        t->frame++;
    }
}

/* The ring: two models tumbling, fading in over 36 frames, swelling and pulsing for 359, fading out over the last 30. */
void knights_hoop_task(void)
{
    KnightsFade *t = (KnightsFade *)&D_80162978[D_8015169C];
    KnightsScratch *p;
    int f, k, w, scale;

    f = t->frame;
    if (f < 36) {
        k = (f << 12) / 36;
        knights_hoop_draw.shade = 0x1000 - k;
        scale = 0x40;
    } else if ((f -= 36) < 359) {
        k = (f << 12) / 359;
        scale = (k >> 8) + 0x40;
        w = (rsin(((f % 15) << 12) / 15) + 0x1000) / 2;
        scale = scale * (((((w * 3 << 11) >> 12) - 0x800) * k >> 12) + 0x1000) >> 12;
        if (f < 329) {
            knights_hoop_draw.shade = 0;
        } else {
            k = ((f - 329) << 12) / 30;
            knights_hoop_draw.shade = k;
        }
    } else {
        t->state = -1;
        return;
    }
    p = knights_hoop_place;
    p->v.vx = t->frame * 128;
    p->v.vy = t->frame * 64;
    p->v.vz = t->frame * 32;
    RotMatrixYXZ(&p->v, &p->m);
    knights_hoop_place->m.t[1] = -0x25;
    knights_hoop_place->m.t[0] = 0;
    knights_hoop_place->m.t[2] = 0x200;
    knights_hoop_place->scale.vx = knights_hoop_place->scale.vy = knights_hoop_place->scale.vz = scale;
    ScaleMatrix(&knights_hoop_place->m, &knights_hoop_place->scale);
    SetRotMatrix(&knights_hoop_place->m);
    SetTransMatrix(&knights_hoop_place->m);
    SetFarColor(0, 0, 0);
    knights_hoop_draw.model = knights_hoop_model0;
    D_80163C74 = battle_draw_part(&knights_hoop_draw, &D_801517C0->ot[4093], 0, D_80163C74);
    p = knights_hoop_place;
    p->v.vx = p->v.vy = p->v.vz = 0;
    RotMatrixYXZ(&p->v, &p->m);
    ScaleMatrix(&knights_hoop_place->m, &knights_hoop_place->scale);
    SetRotMatrix(&knights_hoop_place->m);
    knights_hoop_draw.model = knights_hoop_model1;
    D_80163C74 = battle_draw_part(&knights_hoop_draw, &D_801517C0->ot[4092], 0, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}

void knights_flashes_a_task(void)
{
    KnightsFade *t = (KnightsFade *)&D_80162978[D_8015169C];

    knights_glass_start(&D_801ECF10[0]);
    knights_glass_start(&D_801ECF10[1]);
    t->state = -1;
}

void knights_flashes_b_task(void)
{
    KnightsFade *t = (KnightsFade *)&D_80162978[D_8015169C];

    knights_glass_start(&D_801ECF78[0]);
    knights_glass_start(&D_801ECF78[1]);
    t->state = -1;
}

void knights_flash_c_task(void)
{
    KnightsFade *t = (KnightsFade *)&D_80162978[D_8015169C];

    knights_glass_start(&D_801ECFE0);
    battle_task_start(knights_streaks_task);
    t->state = -1;
}

/* Starts the glow at once and a flash at 37. */
void knights_glow_start_task(void)
{
    KnightsFade *t = (KnightsFade *)&D_80162978[D_8015169C];
    KnightsFade *g;

    if (D_80062D98)
        return;
    if (!t->frame) {
        g = (KnightsFade *)&D_80162978[battle_task_start(knights_glow_task)];
        g->in = 37;
        g->hold = 115;
        g->out = 108;
    } else if (t->frame == 37) {
        knights_glass_start(&D_801ED014);
        t->state = -1;
    }
    t->frame++;
}

/* The ring, a flash and a piece. */
void knights_hoop_start_task(void)
{
    KnightsFade *t = (KnightsFade *)&D_80162978[D_8015169C];
    KnightsPieceTask *p;

    battle_task_start(knights_hoop_task);
    knights_glass_start(&D_801ED07C);
    p = (KnightsPieceTask *)&D_80162978[battle_task_start(knights_piece_task)];
    p->piece = &knights_piece0;
    p->pos.vy = -0x25;
    p->pos.vx = 0;
    p->pos.vz = 0x200;
    t->state = -1;
}

void knights_piece_start_task(void)
{
    KnightsFade *t = (KnightsFade *)&D_80162978[D_8015169C];
    KnightsPieceTask *p;

    p = (KnightsPieceTask *)&D_80162978[battle_task_start(knights_piece_task)];
    p->piece = &knights_piece1;
    p->pos.vy = -0x25;
    p->pos.vx = 0;
    p->pos.vz = 0x200;
    t->state = -1;
}

void knights_dusts_start_task(void)
{
    KnightsFade *t = (KnightsFade *)&D_80162978[D_8015169C];

    battle_task_start(knights_dusts_task);
    t->state = -1;
}

/* Draws an actor's model with its own bones' matrices, if it is shown. */
unsigned int *knights_draw_actor(int actor, unsigned int *ot, int depth, unsigned int *p)
{
    BattleModel *m = &D_801518E4[actor];
    BattleDraw d;
    int i;

    if (!(m->flags25 & 0x80))
        return p;
    for (i = 0; i < m->bone_count; i++) {
        if (!m->parts[i])
            continue;
        SetRotMatrix(&m->bones[i].m);
        SetTransMatrix(&m->bones[i].m);
        d.model = m->parts[i];
        d.flags = m->part_flags[i] | 0x90;
        d.uv = D_80151200[actor].x2E;
        d.shade = 0;
        d.tpage = 0x20;
        d.clut = m->x16;
        p = battle_draw_part(&d, ot, depth, p);
    }
    return p;
}

/* Cuts the model into shards, one per triangle: each at its triangle's middle, flying out along its normal, spinning,
 * its time by its height. */
void knights_shards_cut(void)
{
    KnightsShards *all = &knights_shard_buffer;
    KnightsShard *s;
    unsigned char *model = knights_shard_model;
    short *tri;
    SVECTOR *a, *b, *c;
    VECTOR u, v, n;
    int i, count, speed;

    knights_shard_matrices = all->m;
    knights_shard_colours = all->rgb;
    knights_shard_ots = all->ot[0];
    knights_shard_list = s = all->shards;
    tri = (short *)(model + knights_shard_tris_at);
    count = tri[0];
    tri += 2;
    for (i = 0; i < count; i++) {
        a = (SVECTOR *)(model + tri[0]);
        b = (SVECTOR *)(model + tri[1]);
        c = (SVECTOR *)(model + tri[2]);
        s->pos.vx = (a->vx + b->vx + c->vx) / 3;
        s->pos.vy = (a->vy + b->vy + c->vy) / 3;
        s->pos.vz = (a->vz + b->vz + c->vz) / 3;
        u.vx = a->vx - b->vx;
        u.vy = a->vy - b->vy;
        u.vz = a->vz - b->vz;
        v.vx = b->vx - c->vx;
        v.vy = b->vy - c->vy;
        v.vz = b->vz - c->vz;
        OuterProduct0(&u, &v, &n);
        while (n.vx < -0x4000 || n.vx > 0x4000 || n.vy < -0x4000 || n.vy > 0x4000 || n.vz < -0x4000 ||
               n.vz > 0x4000) {
            n.vx >>= 1;
            n.vy >>= 1;
            n.vz >>= 1;
        }
        VectorNormal(&n, &n);
        speed = rand() % 500 + 1000;
        s->v.vx = speed * n.vx >> 12;
        s->v.vy = speed * n.vy >> 12;
        s->v.vz = speed * n.vz >> 12;
        s->time = 25 - (s->pos.vy + 12300) / 984;
        s->rot.vx = 0;
        s->rot.vy = 0;
        s->rot.vz = 0;
        s->spin.vx = rand() % 16 - 8;
        s->spin.vy = rand() % 16 - 8;
        s->spin.vz = rand() % 16 - 8;
        s->scale = 0x1000;
        s->shrink = rand() % 20 + 4;
        s++;
        tri += 8;
        knights_shard_colours[i] = 0x22FFFFFF;
    }
}

/* The shards' matrices under base, those whose time is within 5 of from spinning and shrinking. */
void knights_shards_spin(MATRIX *base, int from)
{
    KnightsShard *s = knights_shard_list;
    MATRIX *out = knights_shard_matrices;
    int i;

    for (i = 0; i < 273; i++) {
        if (!D_80062D98 && s->time >= from && s->time < from + 5) {
            s->rot.vx += s->spin.vx;
            s->rot.vy += s->spin.vy;
            s->rot.vz += s->spin.vz;
            s->scale -= s->shrink;
        }
        RotMatrix(&s->rot, &knights_shard_place_spin->m);
        knights_shard_place_spin->m.t[0] = s->pos.vx;
        knights_shard_place_spin->m.t[1] = s->pos.vy;
        knights_shard_place_spin->m.t[2] = s->pos.vz;
        knights_shard_place_spin->scale.vx = knights_shard_place_spin->scale.vy = 0x1000;
        knights_shard_place_spin->scale.vz = s->scale;
        ScaleMatrix(&knights_shard_place_spin->m, &knights_shard_place_spin->scale);
        CompMatrix(base, &knights_shard_place_spin->m, out);
        s++;
        out++;
    }
}

/* The shards flying: those whose time has come fly, slow, fall, spin and fade; all scaled by scale under base. */
void knights_shards_fly(MATRIX *base, int frame, int scale)
{
    KnightsShard *s = knights_shard_list;
    MATRIX *out = knights_shard_matrices;
    int i, k;
    unsigned int rgb;

    for (i = 0; i < 273; i++) {
        if (!D_80062D98 && 25 - s->time < frame) {
            s->pos.vx += s->v.vx;
            s->pos.vy += s->v.vy;
            s->pos.vz += s->v.vz;
            s->v.vx = s->v.vx * 15 >> 4;
            s->v.vy = (s->v.vy * 15 >> 4) - 10;
            s->v.vz = s->v.vz * 15 >> 4;
            s->rot.vx += s->spin.vx;
            s->rot.vy += s->spin.vy;
            s->rot.vz += s->spin.vz;
            k = frame - (25 - s->time);
            if (k < 30) {
                rgb = 0xFF - (k << 8) / 30;
                rgb = rgb | 0x22000000 | rgb << 8 | rgb << 16;
            } else {
                rgb = 0x22000000;
            }
            knights_shard_colours[i] = rgb;
        }
        RotMatrix(&s->rot, &knights_shard_place_fly->m);
        knights_shard_place_fly->m.t[0] = s->pos.vx;
        knights_shard_place_fly->m.t[1] = s->pos.vy;
        knights_shard_place_fly->m.t[2] = s->pos.vz;
        knights_shard_place_fly->scale.vx = s->scale * scale >> 12;
        knights_shard_place_fly->scale.vy = scale;
        knights_shard_place_fly->scale.vz = scale;
        ScaleMatrix(&knights_shard_place_fly->m, &knights_shard_place_fly->scale);
        CompMatrix(base, &knights_shard_place_fly->m, out);
        s++;
        out++;
    }
}

/* The targets breaking: their models drawn into an ordering table of the effect's own, then shattered into shards
 * that spin for 30 frames and fly for 45, under a fading tile. */
void knights_shatter_task(void)
{
    KnightsFade *t = (KnightsFade *)&D_80162978[D_8015169C];
    int i, f, k, grey;

    if (!t->frame)
        knights_shards_cut();
    func_80044244(knights_shard_ots + knights_shard_ot * 0x1000, 0x1000);
    for (i = 0; i < 10; i++) {
        if ((knights_hit_mask >> i & 1) && (D_801518E4[i].flags25 & 0x80) && !(knights_flags_before[i] & 0x46))
            D_80163C74 = knights_draw_actor(i, knights_shard_ots + knights_shard_ot * 0x1000, 12, D_80163C74);
    }
    knights_shard_place->v.vx = 0;
    knights_shard_place->v.vy = 0x400;
    knights_shard_place->v.vz = 0;
    RotMatrixYXZ(&knights_shard_place->v, &knights_shard_place->m);
    knights_shard_place->m.t[2] = 0;
    knights_shard_place->m.t[0] = 0;
    knights_shard_place->m.t[1] = -2000;
    CompMatrix(&knights_camera, &knights_shard_place->m, &knights_shard_place->m);
    f = t->frame;
    if (f < 30) {
        knights_shards_spin(&knights_shard_place->m, f);
        *(unsigned int *)&knights_shard_fades[knights_shard_ot].r0 = 0x62808080;
    } else if ((f -= 30) < 45) {
        if (!f) {
            for (i = 0; i < 273; i++) {
                knights_shard_list[i].spin.vx = rand() % 512 - 0x100;
                knights_shard_list[i].spin.vy = rand() % 512 - 0x100;
                knights_shard_list[i].spin.vz = rand() % 512 - 0x100;
            }
        }
        k = (f << 12) / 45;
        knights_shards_fly(&knights_shard_place->m, f, 0x1000);
        grey = (0x1000 - k) >> 5;
        knights_shard_fades[knights_shard_ot].r0 = knights_shard_fades[knights_shard_ot].g0 = knights_shard_fades[knights_shard_ot].b0 = grey;
        if (f == 44)
            t->state = -1;
    }
    battle_add_draw_mode(knights_shard_ots + knights_shard_ot * 0x1000 + 0xFFE, 0x20);
    D_80163C74 = knights_draw_shards(&knights_shard_draw, knights_shard_ots + knights_shard_ot * 0x1000 + 0xFFE, 0, D_80163C74, knights_shard_matrices,
                               knights_shard_colours);
    battle_add_draw_mode(knights_shard_ots + knights_shard_ot * 0x1000 + 0xFFE, 0x40);
    AddPrim(knights_shard_ots + knights_shard_ot * 0x1000 + 0xFFE, &knights_shard_fades[knights_shard_ot]);
    AddPrims(&D_801517C0->ot[1], knights_shard_ots + knights_shard_ot * 0x1000 + 0xFFF, knights_shard_ots + knights_shard_ot * 0x1000);
    knights_shard_ot ^= 1;
    if (D_80062D98)
        return;
    t->frame++;
}

/* Queues a hit request of kind with dest. */
void knights_hit_request(int kind, void *dest)
{
    BattleHitRequest *r = battle_new_hit_request(7);

    r->x10 = kind;
    r->dest = dest;
}

void knights_sounds_task(void)
{
    KnightsSounds *t = (KnightsSounds *)&D_80162978[D_8015169C];

    if (D_80062D98)
        return;
    if (t->frame == t->delay) {
        battle_sound(0x28, 0x40, t->a);
        battle_sound(0x29, 0x40, t->b);
        if (t->c)
            battle_sound(0x2A, 0x40, t->c);
        t->delay = -1;
    }
    t->frame++;
}

void knights_sounds(int delay, int a, int b, int c)
{
    KnightsSounds *t = (KnightsSounds *)&D_80162978[battle_task_start(knights_sounds_task)];

    t->delay = delay;
    t->a = a;
    t->b = b;
    t->c = c;
}

/* The summon's timeline: the pit opens, the scene darkens, then the 13 knights strike one after another (each with
 * its sounds and its hit), the targets shatter, and the party comes back. */
void knights_main_task(void)
{
    KnightsFade *t = (KnightsFade *)&D_80162978[D_8015169C];
    int f, i;

    knights_glass_layers = 0;
    knights_packet = knights_packets[knights_packet_turn];
    knights_packet_turn ^= 1;
    CompMatrix(&D_800FA63C.m, &knights_pit_matrix, &knights_camera);
    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 5) {
    } else if ((f -= 5) < 20) {
        if (f == 10) {
            battle_task_start(knights_pit_task);
            battle_task_start(knights_sparks_task);
            battle_each_target(knights_targets, 0, 0, knights_lift);
            if (knights_hit_mask & ~knights_targets)
                battle_each_target(knights_hit_mask & ~knights_targets, 0, 0, knights_lift);
            knights_shake(50, 0, 10, 30);
            battle_sound(0x28, 0x40, 0x2B1);
            battle_sound(0x29, 0x40, 0x2B2);
            battle_sound(0x2A, 0x40, 0x2B3);
        }
    } else if ((f -= 20) < 30) {
        if (!f)
            battle_task_start(knights_floor_task);
    } else if ((f -= 30) < 30) {
        if (!f) {
            D_800F5B70.r = D_800F5B70.g = D_800F5B70.b = 0;
            battle_ease_start(0x1000, 30);
        }
        if (f == 29) {
            D_800F8380 |= 7;
            for (i = 4; i < 10; i++) {
                if (!(knights_hit_mask >> i & 1))
                    D_801518E4[i].flags25 |= 4;
            }
        }
        if (!f)
            knights_hit_request(11, knights_images);
        if (f == 28) {
            battle_wait_flag();
            battle_queue_tim(knights_images, 0, 0, 0);
        }
    } else if ((f -= 30) < 25) {
        if (!f) {
            battle_task_start(knights_flashes_a_task);
            knights_sounds(20, 0x2B4, 0x2B5, 0x2D2);
        }
        if (f == 1)
            knights_hit_request(12, knights_knight_files[knights_knight]);
    } else if ((f -= 25) < 5) {
    } else if ((f -= 5) < 5) {
        if (!f) {
            knights_body_start(knights_knight_files[knights_knight], &knights_bodies[knights_knight], knights_swing_task);
            knights_knight ^= 1;
        }
    } else if ((f -= 5) < 49) {
        if (f == 1)
            knights_hit_request(13, knights_knight_files[knights_knight]);
    } else if ((f -= 49) < 0) {
        /* a step of no length */
    } else if (f < 32) {
        if (!f) {
            knights_body_start(knights_knight_files[knights_knight], &knights_bodies[knights_knight], knights_rise_task);
            knights_knight ^= 1;
            knights_sounds(20, 0x2B6, 0x2B7, 0);
        }
    } else if ((f -= 32) < 27) {
        if (!f)
            battle_task_start(knights_flashes_b_task);
        if (f == 1)
            knights_hit_request(14, knights_knight_files[knights_knight]);
    } else if ((f -= 27) < 33) {
        if (!f) {
            knights_body_start(knights_knight_files[knights_knight], &knights_bodies[knights_knight], (void (*)(void))knights_raise_task);
            knights_knight ^= 1;
            knights_sounds(5, 0x2B8, 0x2B9, 0x2D3);
        }
    } else if ((f -= 33) < 11) {
        if (f == 1)
            knights_hit_request(15, knights_knight_files[knights_knight]);
    } else if ((f -= 11) < 34) {
        if (!f) {
            knights_body_start(knights_knight_files[knights_knight], &knights_bodies[knights_knight], (void (*)(void))knights_swing2_task);
            knights_knight ^= 1;
            knights_sounds(35, 0x2BA, 0x2BB, 0);
        }
    } else if ((f -= 34) < 30) {
        if (!f)
            battle_task_start(knights_flash_c_task);
        if (f == 1)
            knights_hit_request(16, knights_knight_files[knights_knight]);
    } else if ((f -= 30) < 0) {
        /* a step of no length */
    } else if (f < 35) {
        if (!f) {
            knights_body_start(knights_knight_files[knights_knight], &knights_bodies[knights_knight], (void (*)(void))knights_rise2_task);
            knights_knight ^= 1;
            knights_sounds(0, 0x2BC, 0x2BD, 0);
        }
    } else if ((f -= 35) < 16) {
        if (f == 1)
            knights_hit_request(17, knights_knight_files[knights_knight]);
    } else if ((f -= 16) < 5) {
        if (!f) {
            knights_body_start(knights_knight_files[knights_knight], &knights_bodies[knights_knight], (void (*)(void))knights_glide_task);
            knights_knight ^= 1;
            knights_sounds(0, 0x2BE, 0x2BF, 0);
        }
    } else if ((f -= 5) < 37) {
        if (!f)
            battle_task_start(knights_glow_start_task);
        if (f == 1)
            knights_hit_request(18, knights_knight_files[knights_knight]);
    } else if ((f -= 37) < 6) {
        if (!f) {
            knights_body_start(knights_knight_files[knights_knight], &knights_bodies[knights_knight], (void (*)(void))knights_orbit_task);
            knights_knight ^= 1;
            knights_sounds(0, 0x2C0, 0x2C1, 0x2D4);
        }
    } else if ((f -= 6) < 58) {
        if (f == 1)
            knights_hit_request(19, knights_knight_files[knights_knight]);
    } else if ((f -= 58) < 7) {
        if (!f) {
            knights_body_start(knights_knight_files[knights_knight], &knights_bodies[knights_knight], (void (*)(void))knights_dive_task);
            knights_knight ^= 1;
            knights_sounds(10, 0x2C2, 0x2C3, 0);
        }
    } else if ((f -= 7) < 36) {
        if (!f)
            battle_task_start(knights_hoop_start_task);
        if (f == 1)
            knights_hit_request(20, knights_knight_files[knights_knight]);
    } else if ((f -= 36) < 8) {
        if (!f) {
            knights_body_start(knights_knight_files[knights_knight], &knights_bodies[knights_knight], (void (*)(void))knights_slam_task);
            knights_knight ^= 1;
            knights_sounds(0, 0x2C4, 0x2C5, 0);
        }
    } else if ((f -= 8) < 108) {
        if (f == 1)
            knights_hit_request(21, knights_knight_files[knights_knight]);
        if (!f)
            battle_task_start(knights_piece_start_task);
    } else if ((f -= 108) < 0) {
        /* a step of no length */
    } else if (f < 9) {
        if (!f) {
            knights_body_start(knights_knight_files[knights_knight], &knights_bodies[knights_knight], (void (*)(void))knights_arc_task);
            knights_knight ^= 1;
            knights_sounds(15, 0x2C6, 0x2C7, 0);
        }
    } else if ((f -= 9) < 57) {
        if (f == 1)
            knights_hit_request(22, knights_knight_files[knights_knight]);
        if (!f)
            battle_task_start(knights_dusts_start_task);
    } else if ((f -= 57) < 0) {
        /* a step of no length */
    } else if (f < 10) {
        if (!f) {
            knights_body_start(knights_knight_files[knights_knight], &knights_bodies[knights_knight], (void (*)(void))knights_fall_task);
            knights_knight ^= 1;
            knights_sounds(20, 0x2C8, 0x2C9, 0);
        }
    } else if ((f -= 10) < 51) {
        if (f == 1)
            knights_hit_request(23, knights_knight_files[knights_knight]);
    } else if ((f -= 51) < 0) {
        /* a step of no length */
    } else if (f < 11) {
        if (!f) {
            knights_body_start(knights_knight_files[knights_knight], &knights_bodies[knights_knight], (void (*)(void))knights_charge_task);
            knights_knight ^= 1;
            knights_sounds(30, 0x2CA, 0x2CB, 0);
        }
    } else if ((f -= 11) < 60) {
    } else if ((f -= 60) < 15) {
        if (!f) {
            battle_sound(0x28, 0x40, 0x2CC);
            battle_sound(0x29, 0x40, 0x2CD);
            battle_sound(0x2A, 0x40, 0x2CE);
        }
    } else if ((f -= 15) < 15) {
    } else if ((f -= 15) < 15) {
        if (f == 1)
            knights_hit_request(24, knights_knight_files[knights_knight]);
    } else if ((f -= 15) < 48) {
        if (!f) {
            knights_body_start(knights_knight_files[knights_knight], &knights_bodies[knights_knight], (void (*)(void))knights_last_task);
            knights_knight ^= 1;
            knights_sounds(5, 0x2CF, 0x2D0, 0x2D1);
        }
    } else if ((f -= 48) < 18) {
    } else if ((f -= 18) < 54) {
    } else if ((f -= 54) < 10) {
    } else if ((f -= 10) < 5) {
    } else if ((f -= 5) < 5) {
    } else if ((f -= 5) < 5) {
    } else if ((f -= 5) < 10) {
        if (!f) {
            D_800F5B74 = 0;
            D_800F8380 &= ~7;
            for (i = 4; i < 10; i++) {
                if (!(knights_hit_mask >> i & 1))
                    D_801518E4[i].flags25 = (D_801518E4[i].flags25 & ~4) | (knights_flags_before[i] & 4);
            }
            battle_task_start(knights_shatter_task);
        }
    } else if ((f -= 10) < 10) {
    } else if ((f -= 10) < 10) {
    } else if ((f -= 10) < 45) {
        if (f == 10)
            battle_sound(0x28, 0x40, 0x2D8);
    } else if ((f -= 45) < 15) {
        if (f == 1)
            knights_hit_request(25, knights_images);
        if (f == 13) {
            battle_wait_flag();
            battle_queue_tim(knights_images, 0, 0, 0);
        }
    } else {
        battle_task60_start(battle_proc_party_hide);
        D_800F8380 = 0;
        t->state = -1;
    }
    t->frame++;
}

/* The entry: queues the images, turns the pit to face the attacker, marks the enemies standing on a target's spot (they
 * break with it) and starts the timeline and the camera. */
void knights_begin(int targets, int attacker)
{
    SVECTOR mid;
    int i, j;

    battle_queue_tim(knights_images + knights_images[1], 0, 0, 0);
    battle_queue_load_image((RECT *)(knights_images + knights_images[2]), knights_images + knights_images[2] + 2);
    battle_queue_load_image((RECT *)(knights_images + knights_images[3]), knights_images + knights_images[3] + 2);
    battle_queue_load_image((RECT *)(knights_images + knights_images[4]), knights_images + knights_images[4] + 2);
    knights_targets = targets;
    battle_targets_middle((short)targets, &mid);
    if (mid.vz < D_801518E4[attacker].node.pos.vz)
        knights_pit_rot.vy = 0x800;
    RotMatrixYXZ(&knights_pit_rot, &knights_pit_matrix);
    knights_stacked = 0;
    knights_pit_matrix.t[2] = mid.vz;
    knights_hit_mask = knights_targets;
    for (i = 4; i < 10; i++) {
        knights_flags_before[i] = D_801518E4[i].flags25;
        if (!(knights_targets >> i & 1) || (knights_stacked >> i & 1))
            continue;
        for (j = 4; j < 10; j++) {
            if (i != j && D_801518E4[i].node.pos.vx == D_801518E4[j].node.pos.vx &&
                D_801518E4[i].node.pos.vz == D_801518E4[j].node.pos.vz) {
                knights_stacked_with[j] = i;
                knights_hit_mask |= 1 << j;
                knights_stacked |= 1 << j;
            }
        }
    }
    battle_task_start(knights_main_task);
    knights_camera_start(D_801EC4E8, &knights_pit_matrix, attacker);
    D_800F8380 |= 8;
    func_8001C3C4(&D_801518E4[4].node.pos, &D_801518E4[5].node.pos);
}
