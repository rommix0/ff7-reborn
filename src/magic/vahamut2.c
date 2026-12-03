/* MAGIC/VAHAMUT2.BIN, a Bahamut summon: two jump tables to 0x801B0040, the code, then its data from 0x801B7DD4, then bss.
 * GCC 2.6.3, ASPSX 2.21 with --expand-div (its divides carry break checks), -G0. */

#include "magic.h"

typedef struct {
    unsigned char *data;
    unsigned int rgbc;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

/* libgpu's */
typedef struct {
    unsigned int tag;
    unsigned int code[2];
} DR_AREA;

extern void *D_8016209C; /* the stage's section 1 */
extern BattleVec D_80158D00, D_801031E8; /* the camera's eye and the point it looks at */
extern short D_80162084; /* the projection's distance */

int rand(void);
int rsin(int a);
int rcos(int a);
int SquareRoot0(int a);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int VectorNormalS(VECTOR *v0, SVECTOR *v1);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
VECTOR *ApplyRotMatrix(SVECTOR *v0, VECTOR *v1);
void ReadGeomOffset(long *ofx, long *ofy);
void SetGeomOffset(int x, int y);
void AddPrim(void *ot, void *p);
void func_80044AC0(DR_ENV *p, DRAWENV *env);  /* SetDrawEnv */
void func_80044978(DR_AREA *p, RECT *r);      /* SetDrawArea */
void func_800449FC(DR_OFFSET *p, short *ofs); /* SetDrawOffset */
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_add_draw_mode(void *ot, unsigned short tpage);

/* The camera script's task. */
typedef struct {
    short state, frame;
    short pad4[4];
    short *script;
    MATRIX *m;
    short actor;
} Vahamut2Script;

/* A camera point the script moves (0x2C bytes): the eye (vahamut2_camera_eye) or what it looks at (vahamut2_camera_target). */
typedef struct {
    short op; /* the move under way: 2 at a speed, 3 round the other point, 4 speeding up, 5 eased, 9 not applied */
    short frames; /* left of it */
    int t, dt; /* op 3's distance from the other point, op 5's progress (0x1000 the whole way) */
    short actor, bone; /* -1 none */
    SVECTOR pos;
    SVECTOR a; /* op 3's centre, op 4's speed-up, op 5's start */
    SVECTOR v; /* its speed, or op 5's way */
    short curve; /* op 5's, as vahamut2_ease takes it */
    short pad2A;
} Vahamut2Cam;

/* A model part's polygons, after its vertices: textured triangles and quads, gouraud triangles and quads. Vertices
 * are byte offsets into the part's vertices. */
typedef struct {
    short v[3];
    unsigned char grey, pad7;
    unsigned int uv0; /* and the palette */
    unsigned short uv1, uv2;
} Vahamut2FT3;

typedef struct {
    short v[4];
    unsigned int uv0;
    unsigned short uv1, uv2, uv3;
    unsigned char grey, pad13;
} Vahamut2FT4;

typedef struct {
    short v[3], pad6;
    unsigned int rgb[3];
} Vahamut2G3;

typedef struct {
    short v[4];
    unsigned int rgb[4];
} Vahamut2G4;

/* BattleDraw as vahamut2_draw_part tests it: its shade signed. */
typedef struct {
    void *model;
    unsigned int flags;
    unsigned short uv;
    short shade;
    unsigned short tpage, clut;
} Vahamut2Draw;

/* The camera's shake: back and forth (z) by size, growing over in frames, holding, dying away over out. */
typedef struct {
    short state, frame;
    short size, in, hold, out;
} Vahamut2Shake;

typedef struct {
    short state, frame;
} Vahamut2Task;

/* A piece of the summon's model as it breaks up (0x1C bytes, one a polygon, vahamut2_pieces): it waits, then flies off
 * spinning, slowing, and falling (+z) until it is far enough. */
typedef struct {
    short wait; /* frames before it moves */
    short pad2;
    SVECTOR pos; /* its polygon's middle */
    SVECTOR vel;
    SVECTOR rot;
} Vahamut2Piece;

/* A spark or a flash sprite on the summon's outline. */
typedef struct {
    short state; /* a spark's: the spawner's frame it was born on */
    short frame;
    SVECTOR pos;
    short padC[6];
    short size;
} Vahamut2Spark;

/* A rock thrown up from the ground: state is which of the three models. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    union {
        unsigned char v[4]; /* its turn, x y z, a 256th of a turn each */
        int all;
    } rot;
    short size;
    short fade; /* 0x1000 - how much of the fog it takes in */
} Vahamut2Rock;

/* The scratchpad as the pieces' drawing uses it: the corners from the middle, the middle. */
typedef struct {
    SVECTOR v[4];
    SVECTOR mid;
    long otz, p, flag;
} Vahamut2PiecePad;

/* The scratchpad as a turned and placed model uses it. */
typedef struct {
    SVECTOR rot;
    MATRIX m;
} Vahamut2TurnPad;

/* The scratchpad as a turned, scaled and placed model uses it. */
typedef struct {
    SVECTOR rot;
    VECTOR scale;
    MATRIX m;
} Vahamut2RockPad;

/* The scratchpad as a placed model uses it. */
typedef struct {
    VECTOR pad0;
    MATRIX m;
} Vahamut2PlacePad;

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
#define gte_avsz3() __asm__ volatile("nop\nnop\n.word 0x4B58002D" : : : "memory")
#define gte_avsz4() __asm__ volatile("nop\nnop\n.word 0x4B68002E" : : : "memory")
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

extern unsigned char vahamut2_model_file[]; /* the summon's model */
extern SVECTOR vahamut2_turn; /* the summon's turn */
extern MATRIX vahamut2_place; /* and place */
extern MATRIX vahamut2_sprite_m; /* a sprite's matrix */
extern BattleDraw vahamut2_stage_draw; /* the stage, drawn into the texture */
extern TILE vahamut2_clear_tile; /* clears the texture */
extern POLY_FT4 vahamut2_texture_quad;
extern MATRIX vahamut2_texture_base, vahamut2_texture_mirror; /* the reflection's base and mirror */
extern RECT vahamut2_texture_rect; /* the texture's rectangle */
extern DR_ENV vahamut2_draw_env;
extern DR_AREA vahamut2_draw_area;
extern DR_OFFSET vahamut2_draw_offset;
extern short vahamut2_offset[2];
extern Vahamut2Cam vahamut2_camera_eye, vahamut2_camera_target; /* the camera's eye and the point it looks at */
extern Vahamut2Cam *vahamut2_camera_point, *vahamut2_camera_other; /* the point a script step moves, and the other */
extern MATRIX vahamut2_camera; /* the camera and the summon's place */
extern short vahamut2_script_vars[]; /* the camera script's variables: script value -1 is [1] */
extern struct {
    unsigned char r, g, b;
} D_800F5B70; /* the stage's fog colour */
extern short D_800F5B74; /* the stage's fog */
extern int vahamut2_summon_model; /* the summon's model: its vertices' size, */
extern SVECTOR vahamut2_summon_verts[]; /* then its vertices and polygons */
extern unsigned char vahamut2_spark_sprites[]; /* the sparks' sprite file: [4] its frame count */
extern unsigned char vahamut2_flash_sprites[]; /* the flashes' */
extern void *vahamut2_rock_models[3]; /* the rocks' and falling pieces' models */
extern Vahamut2PiecePad *vahamut2_piece_pad; /* the pieces' drawing's scratchpad */
extern MATRIX *vahamut2_piece_m; /* a piece's matrix */
extern BattleDraw vahamut2_rise_draw; /* the summon */
extern MATRIX vahamut2_rise_place; /* and its place */
extern Vahamut2TurnPad *vahamut2_rise_pad;
extern BattleSpriteSet vahamut2_spark_set; /* a spark */
extern BattleSpriteSet vahamut2_flash_set; /* a flash */
extern BattleDraw vahamut2_ground_rock_draw; /* a rock */
extern Vahamut2RockPad *vahamut2_ground_rock_pad;
extern SVECTOR *vahamut2_ground_rock_dir;
extern BattleDraw vahamut2_low_draw; /* a model low under the summon (scaled 6.5) */
extern MATRIX vahamut2_low_place; /* and its place */
extern Vahamut2PlacePad *vahamut2_low_pad;
extern Vahamut2Piece vahamut2_pieces[434]; /* the summon's pieces */
extern MATRIX vahamut2_piece_matrices[434]; /* and their matrices */

void vahamut2_begin(int targets, int attacker);
int vahamut2_ease(int x, int curve);
unsigned int *vahamut2_draw_part(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p);
unsigned int *vahamut2_draw_pieces(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p, MATRIX *m);
MATRIX *vahamut2_sprite_matrix(SVECTOR *pos, short scale, int push);
void vahamut2_pieces_begin(void);
void vahamut2_spark_task(void);
void vahamut2_outline_flash_task(void);
void vahamut2_outline_flashes_task(void);
void vahamut2_ground_rock_task(void);
/* libgte's colour vector. */
typedef struct {
    unsigned char r, g, b, cd;
} V2Color;

/* A colour read whole as a packet's colour word. */
typedef union {
    V2Color c;
    unsigned int rgbc;
} V2ColorWord;

/* A gouraud quad's packet with its colours read whole. */
typedef struct {
    unsigned int tag, rgb0;
    short x0, y0;
    unsigned int rgb1;
    short x1, y1;
    unsigned int rgb2;
    short x2, y2;
    unsigned int rgb3;
    short x3, y3;
} V2Band;

/* A tile's packet, its colour read whole. */
typedef struct {
    unsigned int tag, rgbc;
    short x, y, w, h;
} V2Tile;

/* A task of the timeline that only counts frames. */
typedef struct {
    short state, frame;
} V2Task;

/* A streak of light flying past (state: the spawner's frame it was born on, the streak lasting till 70 from it). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR rot;
    short pad14[2];
    short size;
    short spin; /* added to rot.vz a frame */
} V2Part;

/* A puff: drifts by vel. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short pad14[2];
    short size;
} V2Puff;

/* A gouraud triangle's packet with its colours read whole. */
typedef struct {
    unsigned int tag, rgb0;
    short x0, y0;
    unsigned int rgb1;
    short x1, y1;
    unsigned int rgb2;
    short x2, y2;
} V2Tri;

/* The scratchpad as a puff is thrown: its way out, its turn's matrix. */
typedef struct {
    SVECTOR v;
    MATRIX m;
} V2TurnPad;

/* The scratchpad as a ray is drawn: its scale and matrix, its point on the screen and depth, the screen's middle. */
typedef struct {
    VECTOR scale;
    MATRIX m;
    struct {
        short x, y;
    } sxy;
    long z, p, flag;
    long ofx, ofy;
} V2RayPad;

/* A rock: state is which of three models; drifts by vel, slowing, pushed by acc. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    SVECTOR acc;
    struct V2Spin *spin; /* the rocks' shared turn and size */
} V2Rock;

/* The rocks' shared turn and size. */
typedef struct V2Spin {
    SVECTOR rot;
    short pad8[4];
    short size;
} V2Spin;

/* A falling piece: state is which of three models; turned rot, a 256th of a turn each, x16. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    unsigned char rot[4];
    short size;
} V2Debris;

/* A lifted target. */
typedef struct {
    short target, frame;
    SVECTOR pos; /* where it stood */
    SVECTOR vel;
} V2Lift;

/* The scratchpad as a model is drawn: its turn, its scale and matrix. */
typedef struct {
    SVECTOR rot;
    VECTOR scale;
    MATRIX m;
} V2ModelPad;

/* The scratchpad as a streak is drawn: its scale and matrix. */
typedef struct {
    VECTOR scale;
    MATRIX m;
} V2ScalePad;

/* The scratchpad as the ring is drawn: its turn, its scale and matrix. */
typedef struct {
    SVECTOR rot;
    VECTOR scale;
    MATRIX m;
} V2RingPad;

/* The scratchpad as the horizon bands are drawn: their matrix and scale, the screen points of their triangle. */
typedef struct {
    MATRIX m;
    VECTOR scale;
    struct {
        short x, y;
    } sxy[3];
    long p, flag;
} V2BandPad;

extern unsigned char D_800F8380; /* 8: the stage isn't drawn */
extern unsigned char D_80154779;

void SetFarColor(int r, int g, int b);
void DpqColor(V2Color *v0, long p, V2Color *v1);
long RotTransPers3(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, long *sxy0, long *sxy1, long *sxy2, long *p, long *flag);
void battle_square_matrix(MATRIX *m);
BattleHitRequest *battle_new_hit_request(int kind);
void battle_ease_start(int to, int n);
void battle_fade_in(int n);
void battle_fade_out(int n);
void battle_wait_flag(void);
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
void func_8001C3C4(int a);
void func_80044244(unsigned int *ot, int n); /* ClearOTagR */
void AddPrims(void *ot, void *head, void *tail);
void vahamut2_swap_shadows(void);
void vahamut2_lift(int target, int arg);
int vahamut2_lean(int x);
void vahamut2_ground_glow_task(void);
void vahamut2_streaks_task(void);
void vahamut2_ring_task(void);
void vahamut2_horizon_task(void);
void vahamut2_puffs_task(void);
void vahamut2_flash_task(void);
void vahamut2_rays_task(void);
void vahamut2_shock_ring_task(void);
void vahamut2_column_task(void);
void vahamut2_rocks_task(void);
void vahamut2_back_glow_task(void);
void vahamut2_debris_shower_task(void);
void vahamut2_shards_task(void);
void vahamut2_model_task(void);
void vahamut2_timeline_task(void);
void vahamut2_summon_task(void);
void vahamut2_streak_task(void);
void vahamut2_puff_task(void);
void vahamut2_ray_task(void);
void vahamut2_rock_task(void);
void vahamut2_debris_task(void);

extern BattleDraw vahamut2_ground_glow_draw; /* the ground's glow */
extern MATRIX vahamut2_ground_glow_matrix; /* and its matrix, squashing it flat */
extern BattleDraw vahamut2_streak_draw; /* a streak */
extern V2ScalePad *vahamut2_streak_pad;
extern BattleDraw vahamut2_ring_draw, vahamut2_ring_glow_draw; /* the ring and its glow */
extern MATRIX vahamut2_ring_glow_matrix; /* the glow's matrix */
extern V2RingPad *vahamut2_ring_pad;
extern V2Tile vahamut2_horizon_tint[2]; /* the screen's tint, one per frame */
extern V2Band vahamut2_horizon_band0[2], vahamut2_horizon_band1[2]; /* the horizon's two bands, one per frame */
extern V2ColorWord vahamut2_horizon_tint_color, vahamut2_horizon_band_color; /* the tint's and the bands' colours */
extern int vahamut2_horizon_buffer; /* which frame's packets */
extern SVECTOR vahamut2_horizon_triangle, D_801EF3AC, D_801EF3B4; /* the bands' triangle */
extern V2BandPad *vahamut2_horizon_pad;
extern MATRIX vahamut2_ring_matrix; /* the ring's */

extern SVECTOR vahamut2_ray_triangle_points[3]; /* a ray's triangle */
extern BattleSpriteSet vahamut2_puff_sprites; /* a puff */
extern V2Color vahamut2_puff_fog; /* the fog colour a puff fades in from */
extern V2TurnPad *vahamut2_puff_pad;
extern BattleDraw vahamut2_flash_draw; /* the blast's flash */
extern V2RayPad *vahamut2_ray_pad;
extern BattleDraw vahamut2_shock_ring_draw; /* a shock ring */
extern V2ScalePad *vahamut2_shock_ring_pad;
extern SVECTOR vahamut2_blast_middle; /* the blast's middle */
extern int vahamut2_ray_turn; /* the next ray's turn */
extern MATRIX vahamut2_tilt; /* the summon's tilt, about the blast's middle */
extern BattleDraw vahamut2_summon_draw, vahamut2_summon_glow_draw; /* the summon and its glow */
extern int vahamut2_summon_ot_buffer; /* which frame's ordering table */
extern V2Tile vahamut2_summon_tint[2]; /* the tint behind the summon */
extern V2ModelPad *vahamut2_summon_pad;
extern unsigned int vahamut2_summon_ots[2][0x440]; /* the summon's ordering tables */
extern BattleDraw vahamut2_column_draw; /* the blast's column */
extern MATRIX vahamut2_column_matrix; /* its stretch */
extern MATRIX *vahamut2_column_pad;
extern BattleDraw vahamut2_rock_draw; /* a rock */
extern V2ModelPad *vahamut2_rock_pad;
extern V2Spin *vahamut2_rock_spin;
extern VECTOR *vahamut2_rock_pad2;
extern BattleDraw vahamut2_back_glow_draw; /* the glow at the summon's back */
extern SVECTOR vahamut2_back_glow_point;
extern BattleDraw vahamut2_debris_draw; /* a falling piece */
extern V2ModelPad *vahamut2_debris_pad;
extern SVECTOR *vahamut2_lift_pad;
extern V2RayPad *vahamut2_shard_pad;
extern SVECTOR vahamut2_model_offset; /* the summon's model's offset from its place */
extern BattleModel *vahamut2_model; /* the summon's model */
extern SVECTOR *vahamut2_model_pad;
extern unsigned char vahamut2_textures[]; /* the textures */
extern short vahamut2_script0[], vahamut2_script1[]; /* the two camera scripts */

V2Tri *vahamut2_ray_triangle(void);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
long RotTransPers(SVECTOR *v0, long *sxy, long *p, long *flag);
long ReadGeomScreen(void);
extern int vahamut2_shadows_hidden; /* the targets' shadows are hidden */
extern unsigned char vahamut2_target_flags[10]; /* the targets' flags25 as they were */
extern int vahamut2_targets; /* the targets */

void vahamut2_lift_task(void);
void vahamut2_shard_task(void);


void *vahamut2_start(int targets, int attacker)
{
    vahamut2_begin(targets, attacker);
    return vahamut2_model_file;
}

/* A matrix at pos under the camera, scaled, pushed push units away from the eye; set as the GTE's. */
MATRIX *vahamut2_sprite_matrix(SVECTOR *pos, short scale, int push)
{
    VECTOR n;
    long flag;

    vahamut2_sprite_m.m[0][0] = vahamut2_sprite_m.m[1][1] = vahamut2_sprite_m.m[2][2] = scale;
    SetRotMatrix(&vahamut2_camera);
    SetTransMatrix(&vahamut2_camera);
    RotTrans(pos, (VECTOR *)vahamut2_sprite_m.t, &flag);
    if (push) {
        VectorNormal((VECTOR *)vahamut2_sprite_m.t, &n);
        vahamut2_sprite_m.t[0] += push * n.vx >> 12;
        vahamut2_sprite_m.t[1] += push * n.vy >> 12;
        vahamut2_sprite_m.t[2] += push * n.vz >> 12;
    }
    SetRotMatrix(&vahamut2_sprite_m);
    SetTransMatrix(&vahamut2_sprite_m);
    return &vahamut2_sprite_m;
}


#ifdef NON_MATCHING
/* Registers: the game keeps p in a3 and the vertex pointers in s1, s0, a2; the quads' 0x2C000000 is not hoisted there, and the quads' colour store is scheduled later (alex_draw_part's code, closer here). */
/* Draws a model part (BattleDraw, as battle_draw_part takes it) into ot, each polygon at its average depth >> (14 -
 * depth): its textured triangles and quads, then its gouraud triangles and quads. */
unsigned int *vahamut2_draw_part(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p)
{
    long flag, opz, otz;
    unsigned int c;
    unsigned char *verts;
    union {
        short *s;
        Vahamut2FT3 *ft3;
        Vahamut2FT4 *ft4;
        Vahamut2G3 *g3;
        Vahamut2G4 *g4;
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
    for (i = 0; i < n; at.ft3++, i++) {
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
        *(unsigned short *)&((POLY_FT3 *)p)->u2 = at.ft3->uv2;
        ((POLY_FT3 *)p)->tpage = tpage;
        if (d->flags & 0x80) {
            c = at.ft3->grey;
            c = c << 16 | (c << 8 | 0x24000000 | c);
            if (((Vahamut2Draw *)d)->shade) {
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
            *(unsigned int *)&((POLY_FT3 *)p)->r0 = c << 16 | (c << 8 | 0x24000000 | c);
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
    for (i = 0; i < n; at.ft4++, i++) {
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
        *(unsigned short *)&((POLY_FT4 *)p)->u3 = at.ft4->uv3;
        ((POLY_FT4 *)p)->tpage = tpage;
        if (d->flags & 0x80) {
            c = at.ft4->grey;
            c = c << 16 | (c << 8 | 0x2C000000 | c);
            if (((Vahamut2Draw *)d)->shade) {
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
            *(unsigned int *)&((POLY_FT4 *)p)->r0 = c << 16 | (c << 8 | 0x2C000000 | c);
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
    for (i = 0; i < n; at.g3++, i++) {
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
        if (((Vahamut2Draw *)d)->shade) {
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
    for (i = 0; i < n; at.g4++, i++) {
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
        if (((Vahamut2Draw *)d)->shade) {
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
INCLUDE_ASM("asm/magic/vahamut2/nonmatchings/vahamut2", vahamut2_draw_part);
#endif

/* Draws the stage under m into the pit's texture at r, a black frame first. */
void vahamut2_draw_texture(MATRIX *m, RECT *r)
{
    long ox, oy;

    func_80044AC0(&vahamut2_draw_env, &D_800FAFF4[D_800F8368 ^ 1].draw);
    AddPrim(&D_801517C0->tail[5], &vahamut2_draw_env);
    vahamut2_texture_quad.x1 = vahamut2_texture_quad.x3 = r->w;
    vahamut2_texture_quad.y2 = vahamut2_texture_quad.y3 = r->h;
    AddPrim(&D_801517C0->tail[5], &vahamut2_texture_quad);
    ReadGeomOffset(&ox, &oy);
    SetGeomOffset(r->w / 2, r->h / 2);
    SetRotMatrix(m);
    SetTransMatrix(m);
    vahamut2_stage_draw.model = D_8016209C;
    D_80163C74 = vahamut2_draw_part(&vahamut2_stage_draw, &D_801517C0->tail[5], 0, D_80163C74);
    SetGeomOffset(ox, oy);
    vahamut2_clear_tile.w = r->w;
    vahamut2_clear_tile.h = r->h;
    AddPrim(&D_801517C0->tail[5], &vahamut2_clear_tile);
    func_80044978(&vahamut2_draw_area, r);
    AddPrim(&D_801517C0->tail[5], &vahamut2_draw_area);
    vahamut2_offset[0] = r->x;
    vahamut2_offset[1] = r->y;
    func_800449FC(&vahamut2_draw_offset, vahamut2_offset);
    AddPrim(&D_801517C0->tail[5], &vahamut2_draw_offset);
}

/* Draws the summon's model (d) into ot, each polygon placed by its own matrix of m (one a polygon, in order): its
 * corners taken from its middle, so each piece turns about its middle. Only textured triangles and quads, no culling. */
#ifdef NON_MATCHING
/* Registers: the same code, but the game keeps d in s1 and p in s0 (this C the other way round), v2 in t2 and the packet's
 * fields' pointer in t3, and steps the loop counters in another order (a few forms tried). */
unsigned int *vahamut2_draw_pieces(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p, MATRIX *m)
{
    unsigned char *verts;
    union {
        short *s;
        Vahamut2FT3 *ft3;
        Vahamut2FT4 *ft4;
    } at;
    SVECTOR *v0, *v1, *v2, *v3;
    unsigned short tpage;
    unsigned int c;
    int i, n;

    SetFarColor(0, 0, 0);
    verts = (unsigned char *)d->model + 4;
    at.s = (short *)(verts + *(int *)d->model);
    n = *at.s++;
    tpage = d->tpage | (*at.s++ & 0x19F);
    v0 = (SVECTOR *)(verts + at.ft3->v[0]);
    v1 = (SVECTOR *)(verts + at.ft3->v[1]);
    v2 = (SVECTOR *)(verts + at.ft3->v[2]);
    for (i = 0; i < n; at.ft3++, i++) {
        vahamut2_piece_pad->mid.vx = (v0->vx + v1->vx + v2->vx) / 3;
        vahamut2_piece_pad->mid.vy = (v0->vy + v1->vy + v2->vy) / 3;
        vahamut2_piece_pad->mid.vz = (v0->vz + v1->vz + v2->vz) / 3;
        vahamut2_piece_pad->v[0].vx = v0->vx - vahamut2_piece_pad->mid.vx;
        vahamut2_piece_pad->v[0].vy = v0->vy - vahamut2_piece_pad->mid.vy;
        vahamut2_piece_pad->v[0].vz = v0->vz - vahamut2_piece_pad->mid.vz;
        vahamut2_piece_pad->v[1].vx = v1->vx - vahamut2_piece_pad->mid.vx;
        vahamut2_piece_pad->v[1].vy = v1->vy - vahamut2_piece_pad->mid.vy;
        vahamut2_piece_pad->v[1].vz = v1->vz - vahamut2_piece_pad->mid.vz;
        vahamut2_piece_pad->v[2].vx = v2->vx - vahamut2_piece_pad->mid.vx;
        vahamut2_piece_pad->v[2].vy = v2->vy - vahamut2_piece_pad->mid.vy;
        vahamut2_piece_pad->v[2].vz = v2->vz - vahamut2_piece_pad->mid.vz;
        gte_SetRotMatrix(m);
        gte_SetTransMatrix(m);
        m++;
        gte_ldv3(&vahamut2_piece_pad->v[0], &vahamut2_piece_pad->v[1], &vahamut2_piece_pad->v[2]);
        gte_rtpt();
        v0 = (SVECTOR *)(verts + at.ft3[1].v[0]);
        v1 = (SVECTOR *)(verts + at.ft3[1].v[1]);
        v2 = (SVECTOR *)(verts + at.ft3[1].v[2]);
        gte_stflg(&vahamut2_piece_pad->flag);
        if (vahamut2_piece_pad->flag & 0x60000)
            continue;
        gte_avsz3();
        ((POLY_FT3 *)p)->tag = 0x07000000;
        gte_stotz(&vahamut2_piece_pad->otz);
        addPrim(ot + (vahamut2_piece_pad->otz >> (14 - depth)), p);
        gte_stsxy3(&((POLY_FT3 *)p)->x0, &((POLY_FT3 *)p)->x1, &((POLY_FT3 *)p)->x2);
        ((POLY_FT3 *)p)->tpage = tpage;
        c = at.ft3->grey;
        *(unsigned int *)&((POLY_FT3 *)p)->r0 = c | c << 8 | c << 16 | 0x24000000;
        *(unsigned int *)&((POLY_FT3 *)p)->u0 = at.ft3->uv0;
        *(unsigned short *)&((POLY_FT3 *)p)->u1 = at.ft3->uv1;
        *(unsigned short *)&((POLY_FT3 *)p)->u2 = at.ft3->uv2;
        p = (unsigned int *)((POLY_FT3 *)p + 1);
    }

    n = *at.s;
    at.s += 2;
    v0 = (SVECTOR *)(verts + at.ft4->v[0]);
    v1 = (SVECTOR *)(verts + at.ft4->v[1]);
    v2 = (SVECTOR *)(verts + at.ft4->v[2]);
    v3 = (SVECTOR *)(verts + at.ft4->v[3]);
    for (i = 0; i < n; at.ft4++, i++) {
        vahamut2_piece_pad->mid.vx = (v0->vx + v1->vx + v2->vx + v3->vx) / 4;
        vahamut2_piece_pad->mid.vy = (v0->vy + v1->vy + v2->vy + v3->vy) / 4;
        vahamut2_piece_pad->mid.vz = (v0->vz + v1->vz + v2->vz + v3->vz) / 4;
        vahamut2_piece_pad->v[0].vx = v0->vx - vahamut2_piece_pad->mid.vx;
        vahamut2_piece_pad->v[0].vy = v0->vy - vahamut2_piece_pad->mid.vy;
        vahamut2_piece_pad->v[0].vz = v0->vz - vahamut2_piece_pad->mid.vz;
        vahamut2_piece_pad->v[1].vx = v1->vx - vahamut2_piece_pad->mid.vx;
        vahamut2_piece_pad->v[1].vy = v1->vy - vahamut2_piece_pad->mid.vy;
        vahamut2_piece_pad->v[1].vz = v1->vz - vahamut2_piece_pad->mid.vz;
        vahamut2_piece_pad->v[2].vx = v2->vx - vahamut2_piece_pad->mid.vx;
        vahamut2_piece_pad->v[2].vy = v2->vy - vahamut2_piece_pad->mid.vy;
        vahamut2_piece_pad->v[2].vz = v2->vz - vahamut2_piece_pad->mid.vz;
        vahamut2_piece_pad->v[3].vx = v3->vx - vahamut2_piece_pad->mid.vx;
        vahamut2_piece_pad->v[3].vy = v3->vy - vahamut2_piece_pad->mid.vy;
        vahamut2_piece_pad->v[3].vz = v3->vz - vahamut2_piece_pad->mid.vz;
        gte_SetRotMatrix(m);
        gte_SetTransMatrix(m);
        m++;
        gte_ldv3(&vahamut2_piece_pad->v[0], &vahamut2_piece_pad->v[1], &vahamut2_piece_pad->v[2]);
        gte_rtpt();
        v0 = (SVECTOR *)(verts + at.ft4[1].v[0]);
        v1 = (SVECTOR *)(verts + at.ft4[1].v[1]);
        v2 = (SVECTOR *)(verts + at.ft4[1].v[2]);
        v3 = (SVECTOR *)(verts + at.ft4[1].v[3]);
        gte_stflg(&vahamut2_piece_pad->flag);
        if (vahamut2_piece_pad->flag & 0x60000)
            continue;
        gte_stsxy3(&((POLY_FT4 *)p)->x0, &((POLY_FT4 *)p)->x1, &((POLY_FT4 *)p)->x2);
        gte_ldv0(&vahamut2_piece_pad->v[3]);
        gte_rtps();
        ((POLY_FT4 *)p)->tag = 0x09000000;
        ((POLY_FT4 *)p)->tpage = tpage;
        c = at.ft4->grey;
        *(unsigned int *)&((POLY_FT4 *)p)->r0 = c | c << 8 | c << 16 | 0x2C000000;
        *(unsigned int *)&((POLY_FT4 *)p)->u0 = at.ft4->uv0;
        *(unsigned short *)&((POLY_FT4 *)p)->u1 = at.ft4->uv1;
        *(unsigned short *)&((POLY_FT4 *)p)->u2 = at.ft4->uv2;
        *(unsigned short *)&((POLY_FT4 *)p)->u3 = at.ft4->uv3;
        gte_stsxy(&((POLY_FT4 *)p)->x3);
        gte_avsz4();
        gte_stotz(&vahamut2_piece_pad->otz);
        addPrim(ot + (vahamut2_piece_pad->otz >> (14 - depth)), p);
        p = (unsigned int *)((POLY_FT4 *)p + 1);
    }
    return p;
}
#else
INCLUDE_ASM("asm/magic/vahamut2/nonmatchings/vahamut2", vahamut2_draw_pieces);
#endif

/* The camera script's next value: a number, or (negative) one of its variables. */
int vahamut2_script_value(short **pc)
{
    int v = *(*pc)++;

    if (v < 0)
        v = vahamut2_script_vars[-v];
    return v;
}


/* Eases x (0-0x1000) along a curve: its high byte how many times through a quarter sine (negative: from the other
 * end), its low byte how much of that to take over x itself. */
#ifdef NON_MATCHING
/* One register: the game takes 0x1000 - x from a0, this C from x's copy in s3 (as catastro_ease; a few forms tried). */
int vahamut2_ease(int x, int curve)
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
INCLUDE_ASM("asm/magic/vahamut2/nonmatchings/vahamut2", vahamut2_ease);
#endif
/* Runs the camera script: each step (a word: the op, 0x40 for the eye) sets up a move of one point, read until both
 * points have frames to go; then moves them a frame and sets the battle camera from them. */
void vahamut2_camera_task(void)
{
    Vahamut2Script *t = (Vahamut2Script *)&D_80162978[D_8015169C];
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
        vahamut2_camera_target.actor = vahamut2_camera_eye.actor = -1;
        vahamut2_camera_eye.frames = 0;
        vahamut2_camera_target.frames = 0;
        t->frame = 1;
    }
    while (!vahamut2_camera_eye.frames || !vahamut2_camera_target.frames) {
        op = *t->script++;
        if (op & 0x40) {
            vahamut2_camera_point = &vahamut2_camera_eye;
            vahamut2_camera_other = &vahamut2_camera_target;
        } else {
            vahamut2_camera_point = &vahamut2_camera_target;
            vahamut2_camera_other = &vahamut2_camera_eye;
        }
        vahamut2_camera_point->op = op & 0xFF3F;
        switch ((short)(op & 0xFF3F)) {
        case 1:
            vahamut2_camera_point->pos.vx = *t->script++;
            vahamut2_camera_point->pos.vy = *t->script++;
            vahamut2_camera_point->pos.vz = *t->script++;
            break;
        case 2:
            vahamut2_camera_point->frames = vahamut2_script_value(&t->script);
            vahamut2_camera_point->v.vx = (*t->script++ - vahamut2_camera_point->pos.vx) / vahamut2_camera_point->frames;
            vahamut2_camera_point->v.vy = (*t->script++ - vahamut2_camera_point->pos.vy) / vahamut2_camera_point->frames;
            vahamut2_camera_point->v.vz = (*t->script++ - vahamut2_camera_point->pos.vz) / vahamut2_camera_point->frames;
            break;
        case 3:
            d->vx = vahamut2_camera_other->pos.vx - vahamut2_camera_point->pos.vx;
            d->vy = vahamut2_camera_other->pos.vy - vahamut2_camera_point->pos.vy;
            d->vz = vahamut2_camera_other->pos.vz - vahamut2_camera_point->pos.vz;
            vahamut2_camera_point->t = SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz);
            vahamut2_camera_point->a = vahamut2_camera_point->pos;
            vahamut2_camera_point->frames = vahamut2_script_value(&t->script);
            d->vx = *t->script++;
            d->vy = *t->script++;
            d->vz = *t->script++;
            vahamut2_camera_point->v.vx = (d->vx - vahamut2_camera_point->pos.vx) / vahamut2_camera_point->frames;
            vahamut2_camera_point->v.vy = (d->vy - vahamut2_camera_point->pos.vy) / vahamut2_camera_point->frames;
            vahamut2_camera_point->v.vz = (d->vz - vahamut2_camera_point->pos.vz) / vahamut2_camera_point->frames;
            if (vahamut2_camera_other->op == 2) {
                p->vx = vahamut2_camera_other->pos.vx + vahamut2_camera_other->v.vx * vahamut2_camera_other->frames;
                p->vy = vahamut2_camera_other->pos.vy + vahamut2_camera_other->v.vy * vahamut2_camera_other->frames;
                p->vz = vahamut2_camera_other->pos.vz + vahamut2_camera_other->v.vz * vahamut2_camera_other->frames;
            } else {
                p->vx = vahamut2_camera_other->pos.vx;
                p->vy = vahamut2_camera_other->pos.vy;
                p->vz = vahamut2_camera_other->pos.vz;
            }
            d->vx -= p->vx;
            d->vy -= p->vy;
            d->vz -= p->vz;
            vahamut2_camera_point->dt = (SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz) - vahamut2_camera_point->t) /
                               vahamut2_camera_point->frames;
            break;
        case 4:
            vahamut2_camera_point->frames = vahamut2_script_value(&t->script);
            d->vx = *t->script++ - vahamut2_camera_point->pos.vx;
            d->vy = *t->script++ - vahamut2_camera_point->pos.vy;
            d->vz = *t->script++ - vahamut2_camera_point->pos.vz;
            vahamut2_camera_point->a.vx = (d->vx - vahamut2_camera_point->v.vx * vahamut2_camera_point->frames) * 2 /
                                  (vahamut2_camera_point->frames * vahamut2_camera_point->frames);
            vahamut2_camera_point->a.vy = (d->vy - vahamut2_camera_point->v.vy * vahamut2_camera_point->frames) * 2 /
                                  (vahamut2_camera_point->frames * vahamut2_camera_point->frames);
            vahamut2_camera_point->a.vz = (d->vz - vahamut2_camera_point->v.vz * vahamut2_camera_point->frames) * 2 /
                                  (vahamut2_camera_point->frames * vahamut2_camera_point->frames);
            break;
        case 5:
            vahamut2_camera_point->frames = vahamut2_script_value(&t->script);
            vahamut2_camera_point->curve = *t->script++;
            vahamut2_camera_point->t = 0;
            vahamut2_camera_point->a.vx = vahamut2_camera_point->pos.vx;
            vahamut2_camera_point->a.vy = vahamut2_camera_point->pos.vy;
            vahamut2_camera_point->a.vz = vahamut2_camera_point->pos.vz;
            vahamut2_camera_point->dt = 0x1000 / vahamut2_camera_point->frames;
            vahamut2_camera_point->v.vx = *t->script++ - vahamut2_camera_point->pos.vx;
            vahamut2_camera_point->v.vy = *t->script++ - vahamut2_camera_point->pos.vy;
            vahamut2_camera_point->v.vz = *t->script++ - vahamut2_camera_point->pos.vz;
            break;
        case 6:
            if (!(vahamut2_camera_point->actor = *t->script++))
                vahamut2_camera_point->actor = t->actor;
            vahamut2_camera_point->bone = *t->script++;
            break;
        case 7:
            vahamut2_camera_point->actor = -1;
            break;
        case 0:
        case 9:
            vahamut2_camera_point->frames = vahamut2_script_value(&t->script);
            break;
        case 8:
            D_80162084 = *t->script++;
            break;
        default:
            t->state = -1;
            return;
        }
    }
    vahamut2_camera_point = &vahamut2_camera_eye;
    vahamut2_camera_other = &vahamut2_camera_target;
    for (i = 0; i < 2; i++) {
        switch (vahamut2_camera_point->op) {
        case 4:
            vahamut2_camera_point->v.vx += vahamut2_camera_point->a.vx;
            vahamut2_camera_point->v.vy += vahamut2_camera_point->a.vy;
            vahamut2_camera_point->v.vz += vahamut2_camera_point->a.vz;
        case 2:
            vahamut2_camera_point->pos.vx += vahamut2_camera_point->v.vx;
            vahamut2_camera_point->pos.vy += vahamut2_camera_point->v.vy;
            vahamut2_camera_point->pos.vz += vahamut2_camera_point->v.vz;
            break;
        case 3:
            vahamut2_camera_point->a.vx += vahamut2_camera_point->v.vx;
            vahamut2_camera_point->a.vy += vahamut2_camera_point->v.vy;
            vahamut2_camera_point->a.vz += vahamut2_camera_point->v.vz;
            vahamut2_camera_point->t += vahamut2_camera_point->dt;
            v->vx = vahamut2_camera_other->pos.vx - vahamut2_camera_point->a.vx;
            v->vy = vahamut2_camera_other->pos.vy - vahamut2_camera_point->a.vy;
            v->vz = vahamut2_camera_other->pos.vz - vahamut2_camera_point->a.vz;
            VectorNormalS(v, d);
            vahamut2_camera_point->pos.vx = vahamut2_camera_other->pos.vx - (d->vx * vahamut2_camera_point->t >> 12);
            vahamut2_camera_point->pos.vy = vahamut2_camera_other->pos.vy - (d->vy * vahamut2_camera_point->t >> 12);
            vahamut2_camera_point->pos.vz = vahamut2_camera_other->pos.vz - (d->vz * vahamut2_camera_point->t >> 12);
            break;
        case 5:
            s = vahamut2_ease(vahamut2_camera_point->t += vahamut2_camera_point->dt, vahamut2_camera_point->curve);
            vahamut2_camera_point->pos.vx = vahamut2_camera_point->a.vx + (vahamut2_camera_point->v.vx * s >> 12);
            vahamut2_camera_point->pos.vy = vahamut2_camera_point->a.vy + (vahamut2_camera_point->v.vy * s >> 12);
            vahamut2_camera_point->pos.vz = vahamut2_camera_point->a.vz + (vahamut2_camera_point->v.vz * s >> 12);
            break;
        case 0:
        case 1:
            break;
        }
        vahamut2_camera_point->frames--;
        vahamut2_camera_point = &vahamut2_camera_target;
        vahamut2_camera_other = &vahamut2_camera_eye;
    }
place:
    if (t->m) {
        if (vahamut2_camera_eye.op != 9) {
            SetRotMatrix(t->m);
            SetTransMatrix(t->m);
            if (vahamut2_camera_eye.actor == -1) {
                RotTrans(&vahamut2_camera_eye.pos, v, &flag);
                D_80158D00.x = v->vx;
                D_80158D00.y = v->vy;
                D_80158D00.z = v->vz;
            } else {
                ApplyRotMatrix(&vahamut2_camera_eye.pos, v);
                if (vahamut2_camera_eye.bone != -1) {
                    battle_bone_position(vahamut2_camera_eye.actor, vahamut2_camera_eye.bone, d);
                } else {
                    d->vx = D_801518E4[vahamut2_camera_eye.actor].node.pos.vx;
                    d->vy = D_801518E4[vahamut2_camera_eye.actor].node.pos.vy;
                    d->vz = D_801518E4[vahamut2_camera_eye.actor].node.pos.vz;
                }
                D_80158D00.x = v->vx + d->vx;
                D_80158D00.y = v->vy + d->vy;
                D_80158D00.z = v->vz + d->vz;
                SetRotMatrix(t->m);
                SetTransMatrix(t->m);
            }
        }
        if (vahamut2_camera_target.op == 9)
            return;
        if (vahamut2_camera_target.actor == -1) {
            RotTrans(&vahamut2_camera_target.pos, v, &flag);
            D_801031E8.x = v->vx;
            D_801031E8.y = v->vy;
            D_801031E8.z = v->vz;
        } else {
            ApplyRotMatrix(&vahamut2_camera_target.pos, v);
            if (vahamut2_camera_target.bone != -1) {
                battle_bone_position(vahamut2_camera_target.actor, vahamut2_camera_target.bone, d);
            } else {
                d->vx = D_801518E4[vahamut2_camera_target.actor].node.pos.vx;
                d->vy = D_801518E4[vahamut2_camera_target.actor].node.pos.vy;
                d->vz = D_801518E4[vahamut2_camera_target.actor].node.pos.vz;
            }
            D_801031E8.x = v->vx + d->vx;
            D_801031E8.y = v->vy + d->vy;
            D_801031E8.z = v->vz + d->vz;
        }
    } else {
        if (vahamut2_camera_eye.op != 9)
            *(SVECTOR *)&D_80158D00 = vahamut2_camera_eye.pos;
        if (vahamut2_camera_target.op != 9)
            *(SVECTOR *)&D_801031E8 = vahamut2_camera_target.pos;
    }
}

void vahamut2_camera_start(short *script, MATRIX *m, int actor)
{
    Vahamut2Script *t = (Vahamut2Script *)&D_80162978[battle_task_start(vahamut2_camera_task)];

    t->script = script;
    t->m = m;
    t->actor = actor;
}

void vahamut2_shake_task(void)
{
    Vahamut2Shake *t = (Vahamut2Shake *)&D_80162978[D_8015169C];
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

void vahamut2_shake(int size, int in, int hold, int out)
{
    Vahamut2Shake *t = (Vahamut2Shake *)&D_80162978[battle_task_start(vahamut2_shake_task)];

    t->size = size;
    t->in = in;
    t->hold = hold;
    t->out = out;
}

/* The stage mirrored under the summon, into the reflection's rectangle. */
void vahamut2_render_texture(void)
{
    MATRIX m;

    vahamut2_texture_mirror.m[0][0] = vahamut2_texture_mirror.m[2][2] = vahamut2_place.m[0][0];
    if (vahamut2_turn.vy)
        vahamut2_texture_mirror.t[2] = vahamut2_place.t[2];
    else
        vahamut2_texture_mirror.t[2] = -vahamut2_place.t[2];
    CompMatrix(&vahamut2_texture_base, &vahamut2_texture_mirror, &m);
    vahamut2_draw_texture(&m, &vahamut2_texture_rect);
}

/* Breaks the summon's model into pieces, one a polygon: each at its polygon's middle, flung out and up at random,
 * waiting longer the higher it is. */
void vahamut2_pieces_begin(void)
{
    Vahamut2Piece *p = vahamut2_pieces;
    unsigned char *verts = (unsigned char *)vahamut2_summon_verts;
    union {
        short *s;
        Vahamut2FT3 *ft3;
        Vahamut2FT4 *ft4;
    } at;
    SVECTOR *v0, *v1, *v2, *v3;
    int i, n, s;

    at.s = (short *)(verts + vahamut2_summon_model);
    n = *at.s;
    at.s += 2;
    for (i = 0; i < n; p++, at.ft3++, i++) {
        v0 = (SVECTOR *)(verts + at.ft3->v[0]);
        v1 = (SVECTOR *)(verts + at.ft3->v[1]);
        v2 = (SVECTOR *)(verts + at.ft3->v[2]);
        p->pos.vx = (v0->vx + v1->vx + v2->vx) / 3;
        p->pos.vy = (v0->vy + v1->vy + v2->vy) / 3;
        p->pos.vz = (v0->vz + v1->vz + v2->vz) / 3;
        s = rand() % 256 + 0x200;
        p->vel.vx = p->pos.vx * s >> 12;
        p->vel.vy = (p->pos.vy - 1000) * s >> 12;
        p->vel.vz = rand() % 100;
        p->wait = (p->pos.vz + 4500) / 200;
        p->pad2 = 0;
        p->rot.vx = 0;
        p->rot.vy = 0;
        p->rot.vz = 0;
    }
    n = *at.s;
    at.s += 2;
    for (i = 0; i < n; p++, at.ft4++, i++) {
        v0 = (SVECTOR *)(verts + at.ft4->v[0]);
        v1 = (SVECTOR *)(verts + at.ft4->v[1]);
        v2 = (SVECTOR *)(verts + at.ft4->v[2]);
        v3 = (SVECTOR *)(verts + at.ft4->v[3]);
        p->pos.vx = (v0->vx + v1->vx + v2->vx + v3->vx) / 4;
        p->pos.vy = (v0->vy + v1->vy + v2->vy + v3->vy) / 4;
        p->pos.vz = (v0->vz + v1->vz + v2->vz + v3->vz) / 4;
        s = rand() % 256 + 0x200;
        p->vel.vx = p->pos.vx * s >> 12;
        p->vel.vy = (p->pos.vy - 1000) * s >> 12;
        p->vel.vz = rand() % 100;
        p->wait = (p->pos.vz + 4500) / 200;
        p->pad2 = 0;
        p->rot.vx = 0;
        p->rot.vy = 0;
        p->rot.vz = 0;
    }
}

/* Moves the pieces a frame and sets their matrices under cam; a piece far enough gets a zero matrix (drawn as a point). */
void vahamut2_pieces_move(MATRIX *cam)
{
    Vahamut2Piece *p = vahamut2_pieces;
    MATRIX *m = vahamut2_piece_matrices;
    int i;

    for (i = 0; i < 434; i++) {
        if (!D_80062D98) {
            if (p->wait > 0) {
                p->wait--;
            } else if (p->pos.vz >= 25000) {
                m->m[0][0] = m->m[0][1] = m->m[0][2] = m->m[1][0] = m->m[1][1] = m->m[1][2] = m->m[2][0] = m->m[2][1] =
                    m->m[2][2] = 0;
                p++;
                m++;
                continue;
            } else {
                p->pos.vx += p->vel.vx;
                p->pos.vy += p->vel.vy;
                p->pos.vz += p->vel.vz;
                p->vel.vx = p->vel.vx * 31 >> 5;
                p->vel.vy = p->vel.vy * 31 >> 5;
                p->vel.vz = (p->vel.vz * 31 >> 5) + 50;
                p->rot.vx += 0x12;
                p->rot.vy += 0x234;
                p->rot.vz += 0x456;
            }
        }
        RotMatrixYXZ(&p->rot, vahamut2_piece_m);
        vahamut2_piece_m->t[0] = p->pos.vx;
        vahamut2_piece_m->t[1] = p->pos.vy;
        vahamut2_piece_m->t[2] = p->pos.vz;
        CompMatrix(cam, vahamut2_piece_m, m);
        p++;
        m++;
    }
}

/* The summon: fades in from the fog and rises (45 frames), keeps rising (100), shakes (from 275 on); then breaks up,
 * tipping back for 30 frames, and its pieces fly for 45 more. */
void vahamut2_rise_task(void)
{
    Vahamut2Task *t = (Vahamut2Task *)&D_80162978[D_8015169C];
    int f = t->frame, a;

    if (f < 465) {
        if (f < 45) {
            a = (f << 12) / 45;
            vahamut2_rise_draw.shade = D_800F5B74 + (-D_800F5B74 * a >> 12);
            if (!D_80062D98)
                vahamut2_rise_place.t[1] -= 111;
        } else if ((f -= 45) < 100) {
            if (!f) {
                vahamut2_rise_place.t[1] = 0;
                vahamut2_rise_draw.shade = 0;
            }
            if (!D_80062D98)
                vahamut2_rise_place.t[1] -= 200;
        } else if ((f -= 100) < 320) {
            if (!f)
                vahamut2_rise_place.t[1] = 0;
            if (f >= 275)
                vahamut2_rise_place.t[0] = f & 1 ? 30 : -30;
        }
        CompMatrix(&vahamut2_camera, &vahamut2_rise_place, &vahamut2_rise_pad->m);
        SetRotMatrix(&vahamut2_rise_pad->m);
        SetTransMatrix(&vahamut2_rise_pad->m);
        SetFarColor(D_800F5B70.r, D_800F5B70.g, D_800F5B70.b);
        D_80163C74 = battle_draw_part(&vahamut2_rise_draw, D_801517C0->ot, 12, D_80163C74);
    } else if ((f -= 465) < 75) {
        if (!f)
            vahamut2_pieces_begin();
        if (f < 30) {
            a = (f << 12) / 30;
            vahamut2_rise_pad->rot.vy = 0;
            vahamut2_rise_pad->rot.vx = -(a << 6) >> 12;
            vahamut2_rise_pad->rot.vz = (unsigned)a >> 5;
            RotMatrixYXZ(&vahamut2_rise_pad->rot, &vahamut2_rise_pad->m);
            vahamut2_rise_pad->m.t[0] = f & 1 ? 50 : -50;
            vahamut2_rise_pad->m.t[1] = vahamut2_rise_pad->m.t[2] = f * 30;
            CompMatrix(&vahamut2_camera, &vahamut2_rise_pad->m, &vahamut2_rise_pad->m);
        } else {
            if (f == 30) {
                vahamut2_rise_place.m[0][0] = vahamut2_rise_place.m[1][1] = vahamut2_rise_place.m[2][2] = 0x100;
                vahamut2_rise_place.t[0] = -5000;
                vahamut2_rise_place.t[1] = -20000;
                vahamut2_rise_place.t[2] = 0;
            }
            CompMatrix(&vahamut2_camera, &vahamut2_rise_place, &vahamut2_rise_pad->m);
        }
        vahamut2_pieces_move(&vahamut2_rise_pad->m);
        D_80163C74 = vahamut2_draw_pieces(&vahamut2_rise_draw, D_801517C0->ot, 12, D_80163C74, vahamut2_piece_matrices);
    } else {
        t->state = -1;
        return;
    }
    if (!D_80062D98)
        t->frame++;
}

/* A spark: its sprite's frames at its place, gone at the end or at the spawner's frame 45. */
void vahamut2_spark_task(void)
{
    Vahamut2Spark *t = (Vahamut2Spark *)&D_80162978[D_8015169C];
    MATRIX *m = vahamut2_sprite_matrix(&t->pos, t->size, -1000);

    if (m->t[2] > 0) {
        battle_add_draw_mode((void *)D_801517C0->ot[m->t[2] >> 4], 0x20);
        vahamut2_spark_set.frame = t->frame;
        D_80163C74 = battle_draw_sprite_set(&vahamut2_spark_set, D_801517C0->ot, 12, D_80163C74);
    }
    if (D_80062D98)
        return;
    t->frame++;
    if (t->frame >= vahamut2_spark_sprites[4] || t->frame + t->state >= 45)
        t->state = -1;
}

/* A point at random on the summon's outline: between two neighbours of its 24 vertices from 49. */
void vahamut2_outline_point(SVECTOR *out)
{
    int i = rand() % 24;
    SVECTOR *v = vahamut2_summon_verts;
    SVECTOR *a = (SVECTOR *)((char *)v + (i * 8 + 0x188));
    SVECTOR *b = (SVECTOR *)((char *)v + ((i + 1) % 24 * 8 + 0x188));

    i = rand() & 0xFFF;
    out->vx = (a->vx * i + b->vx * (0x1000 - i)) >> 12;
    out->vy = (a->vy * i + b->vy * (0x1000 - i)) >> 12;
    out->vz = (a->vz * i + b->vz * (0x1000 - i)) >> 12;
}

/* Sparks off the summon's outline for 45 frames, more each frame for the first 20. */
void vahamut2_sparks_task(void)
{
    Vahamut2Task *t = (Vahamut2Task *)&D_80162978[D_8015169C];
    Vahamut2Spark *s;
    int f, n;

    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 20)
        n = ((f << 12) / 20 * 128 >> 12) + 0x80;
    else if ((f -= 20) < 25)
        n = 0x100;
    else {
        t->state = -1;
        return;
    }
    n += n * t->frame & 0xFF;
    while (n >= 0x100) {
        s = (Vahamut2Spark *)&D_80162978[battle_task_start(vahamut2_spark_task)];
        s->state = t->frame;
        vahamut2_outline_point(&s->pos);
        s->size = rand() % 0x1000 + 0x3000;
        n -= 0x100;
    }
    t->frame++;
}

/* A flash: its sprite's frames at its place. */
void vahamut2_outline_flash_task(void)
{
    Vahamut2Spark *t = (Vahamut2Spark *)&D_80162978[D_8015169C];

    vahamut2_sprite_matrix(&t->pos, t->size, 0);
    vahamut2_flash_set.frame = t->frame | 0x8000;
    D_80163C74 = battle_draw_sprite_set(&vahamut2_flash_set, D_801517C0->ot, 12, D_80163C74);
    if (++t->frame >= vahamut2_flash_sprites[4])
        t->state = -1;
}

/* Four flashes a frame on the summon's outline for 4 frames. */
#ifdef NON_MATCHING
/* The loop: the game tests n >= 0x100 once before it though n is 0x400 (GCC folds that test here; a few loop forms tried). */
void vahamut2_outline_flashes_task(void)
{
    Vahamut2Task *t = (Vahamut2Task *)&D_80162978[D_8015169C];
    Vahamut2Spark *s;
    long unused[2]; /* the game's frame has these 8 bytes, which nothing touches */
    int n;

    if (D_80062D98)
        return;
    n = 0x400;
    while (n >= 0x100) {
        n -= 0x100;
        s = (Vahamut2Spark *)&D_80162978[battle_task_start(vahamut2_outline_flash_task)];
        vahamut2_outline_point(&s->pos);
        s->size = rand() % 0x3000 + 0x5000;
    }
    if (++t->frame >= 4)
        t->state = -1;
}
#else
INCLUDE_ASM("asm/magic/vahamut2/nonmatchings/vahamut2", vahamut2_outline_flashes_task);
#endif

/* A rock: thrown, spinning and falling back (+y down) till it is under the ground; the fog fades it out from frame
 * 20 to 25. */
void vahamut2_ground_rock_task(void)
{
    Vahamut2Rock *t = (Vahamut2Rock *)&D_80162978[D_8015169C];
    int f = t->frame, s;

    if (f < 20) {
        vahamut2_ground_rock_draw.flags = 0x80;
        vahamut2_ground_rock_draw.shade = 0;
    } else if ((f -= 20) < 5) {
        vahamut2_ground_rock_draw.flags = 0x88;
        s = (f << 12) / 5;
        vahamut2_ground_rock_draw.shade = s;
    } else
        goto end;
    if (t->fade) {
        s = 0x1000 - (short)vahamut2_ground_rock_draw.shade;
        vahamut2_ground_rock_draw.shade = 0x1000 - (s * (0x1000 - t->fade) >> 12);
    }
    vahamut2_ground_rock_pad->rot.vx = t->rot.v[0];
    vahamut2_ground_rock_pad->rot.vy = t->rot.v[1];
    vahamut2_ground_rock_pad->rot.vz = t->rot.v[2];
    RotMatrixYXZ(&vahamut2_ground_rock_pad->rot, &vahamut2_ground_rock_pad->m);
    vahamut2_ground_rock_pad->m.t[0] = t->pos.vx;
    vahamut2_ground_rock_pad->m.t[1] = t->pos.vy;
    vahamut2_ground_rock_pad->m.t[2] = t->pos.vz;
    vahamut2_ground_rock_pad->scale.vx = vahamut2_ground_rock_pad->scale.vy = vahamut2_ground_rock_pad->scale.vz = t->size;
    ScaleMatrix(&vahamut2_ground_rock_pad->m, &vahamut2_ground_rock_pad->scale);
    CompMatrix(&vahamut2_camera, &vahamut2_ground_rock_pad->m, &vahamut2_ground_rock_pad->m);
    SetRotMatrix(&vahamut2_ground_rock_pad->m);
    SetTransMatrix(&vahamut2_ground_rock_pad->m);
    SetFarColor(0, 0, 0);
    vahamut2_ground_rock_draw.model = vahamut2_rock_models[t->state];
    D_80163C74 = battle_draw_part(&vahamut2_ground_rock_draw, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->frame++;
    t->pos.vx += t->vel.vx;
    if ((t->pos.vy += t->vel.vy) > 0) {
    end:
        t->state = -1;
        return;
    }
    t->pos.vz += t->vel.vz;
    t->vel.vy += 50;
    t->rot.v[0] += 8;
    t->rot.v[1] += 32;
    t->rot.v[2] += 48;
}

/* Throws up rocks round the summon: five a frame for 25 frames; then after 20 more, one a frame for 75, each from higher
 * up and partly fogged. */
void vahamut2_ground_rocks_task(void)
{
    Vahamut2Task *t = (Vahamut2Task *)&D_80162978[D_8015169C];
    Vahamut2Rock *r;
    int f, y, n, fade, i, a, s;

    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 25) {
        y = f * -111;
        n = 5;
        fade = 0;
    } else if ((f -= 25) < 20) {
        t->frame++;
        return;
    } else if ((f -= 20) < 75) {
        y = -(f * 200);
        n = 1;
        fade = 0x200;
    } else {
        t->state = -1;
        return;
    }
    for (i = 0; i < n; i++) {
        r = (Vahamut2Rock *)&D_80162978[battle_task_start(vahamut2_ground_rock_task)];
        r->state = rand() % 3;
        a = rand() & 0xFFF;
        vahamut2_ground_rock_dir->vx = (unsigned)(rsin(a) * 125) >> 7;
        vahamut2_ground_rock_dir->vz = (unsigned)(rcos(a) * 125) >> 7;
        a = rand() & 0xFFF;
        r->pos.vx = vahamut2_ground_rock_dir->vx * a >> 12;
        r->pos.vy = y + ((0x1000 - a) * 4000 >> 12);
        r->pos.vz = vahamut2_ground_rock_dir->vz * a >> 12;
        s = rand() % 100;
        r->vel.vx = s * rsin(a) >> 12;
        r->vel.vy = 0;
        r->vel.vz = s * rcos(a) >> 12;
        r->size = rand() % 256 + 0x100;
        r->rot.all = rand() & 0xFFFFFF;
        r->fade = fade;
    }
    t->frame++;
}

/* The model under the summon, fading into the fog from frame 15 to 45. */
void vahamut2_low_model_task(void)
{
    Vahamut2Task *t = (Vahamut2Task *)&D_80162978[D_8015169C];
    int f = t->frame;

    if (f < 15)
        vahamut2_low_draw.shade = 0;
    else if ((f -= 15) < 30)
        vahamut2_low_draw.shade = (f << 12) / 30;
    else {
        t->state = -1;
        goto end;
    }
    CompMatrix(&vahamut2_camera, &vahamut2_low_place, &vahamut2_low_pad->m);
    SetRotMatrix(&vahamut2_low_pad->m);
    SetTransMatrix(&vahamut2_low_pad->m);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&vahamut2_low_draw, &D_801517C0->ot[4093], 0, D_80163C74);
    if (!D_80062D98)
        t->frame++;
end:;
}
/* Bahamut ZERO and his mirror image either side, each with a glow, drawn into their own ordering table and that put
 * behind everything: fading in over 30 frames from frame 0 (shown whole before), swinging in from the side, eased over
 * 85 frames; gone at 85. The screen's tint is laid at frame 15. */
void vahamut2_summon_task(void)
{
    V2Part *t = (V2Part *)&D_80162978[D_8015169C];
    int f;

    f = t->frame;
    if (f < 0)
        vahamut2_summon_draw.shade = 0x1000;
    else if (f < 30) {
        f = (f << 12) / 30;
        vahamut2_summon_draw.shade = 0x1000 - f;
    }
    else if ((f -= 30) < 55)
        vahamut2_summon_draw.shade = 0;
    else {
        t->state = -1;
        return;
    }
    f = t->frame;
    if (f < 0)
        vahamut2_summon_glow_draw.shade = 0x1000;
    else if (f < 30) {
        f = (f << 12) / 30;
        vahamut2_summon_glow_draw.shade = 0x1000 - f;
    }
    else
        vahamut2_summon_glow_draw.shade = 0;
    if (t->frame == 15) {
        vahamut2_summon_tint[0].x = vahamut2_summon_tint[1].x = 0;
        vahamut2_summon_tint[0].w = vahamut2_summon_tint[1].w = 320;
    }
    t->pos.vx = (vahamut2_ease((t->frame << 12) / 85, 0x1C0) * 20400 >> 12) + 9600;
    func_80044244(vahamut2_summon_ots[vahamut2_summon_ot_buffer], 0x440);
    SetFarColor(0, 0, 0);
    vahamut2_summon_pad->rot.vx = vahamut2_summon_pad->rot.vy = 0;
    vahamut2_summon_pad->rot.vz = t->frame * 24;
    RotMatrixYXZ(&vahamut2_summon_pad->rot, &vahamut2_summon_pad->m);
    vahamut2_summon_pad->m.t[0] = t->pos.vx;
    vahamut2_summon_pad->m.t[1] = t->pos.vy;
    vahamut2_summon_pad->m.t[2] = t->pos.vz;
    vahamut2_summon_pad->scale.vx = vahamut2_summon_pad->scale.vy = vahamut2_summon_pad->scale.vz = t->size;
    ScaleMatrix(&vahamut2_summon_pad->m, &vahamut2_summon_pad->scale);
    CompMatrix(&vahamut2_camera, &vahamut2_summon_pad->m, &vahamut2_summon_pad->m);
    SetRotMatrix(&vahamut2_summon_pad->m);
    SetTransMatrix(&vahamut2_summon_pad->m);
    D_80163C74 = battle_draw_part(&vahamut2_summon_draw, &vahamut2_summon_ots[vahamut2_summon_ot_buffer][64], 10, D_80163C74);
    vahamut2_summon_pad->rot.vz = -vahamut2_summon_pad->rot.vz;
    RotMatrixYXZ(&vahamut2_summon_pad->rot, &vahamut2_summon_pad->m);
    vahamut2_summon_pad->m.t[0] = -t->pos.vx;
    vahamut2_summon_pad->m.t[1] = t->pos.vy;
    vahamut2_summon_pad->m.t[2] = t->pos.vz;
    vahamut2_summon_pad->scale.vx = vahamut2_summon_pad->scale.vy = vahamut2_summon_pad->scale.vz = t->size;
    ScaleMatrix(&vahamut2_summon_pad->m, &vahamut2_summon_pad->scale);
    CompMatrix(&vahamut2_camera, &vahamut2_summon_pad->m, &vahamut2_summon_pad->m);
    SetRotMatrix(&vahamut2_summon_pad->m);
    SetTransMatrix(&vahamut2_summon_pad->m);
    D_80163C74 = battle_draw_part(&vahamut2_summon_draw, &vahamut2_summon_ots[vahamut2_summon_ot_buffer][64], 10, D_80163C74);
    vahamut2_summon_pad->rot.vz = t->frame * 64;
    RotMatrixYXZ(&vahamut2_summon_pad->rot, &vahamut2_summon_pad->m);
    vahamut2_summon_pad->m.t[0] = t->pos.vx;
    vahamut2_summon_pad->m.t[1] = t->pos.vy;
    vahamut2_summon_pad->m.t[2] = t->pos.vz;
    vahamut2_summon_pad->scale.vx = vahamut2_summon_pad->scale.vy = vahamut2_summon_pad->scale.vz = 0x2000;
    ScaleMatrix(&vahamut2_summon_pad->m, &vahamut2_summon_pad->scale);
    CompMatrix(&vahamut2_camera, &vahamut2_summon_pad->m, &vahamut2_summon_pad->m);
    SetRotMatrix(&vahamut2_summon_pad->m);
    SetTransMatrix(&vahamut2_summon_pad->m);
    D_80163C74 = battle_draw_part(&vahamut2_summon_glow_draw, vahamut2_summon_ots[vahamut2_summon_ot_buffer], 10, D_80163C74);
    vahamut2_summon_pad->rot.vz = -vahamut2_summon_pad->rot.vz;
    RotMatrixYXZ(&vahamut2_summon_pad->rot, &vahamut2_summon_pad->m);
    vahamut2_summon_pad->m.t[0] = -t->pos.vx;
    vahamut2_summon_pad->m.t[1] = t->pos.vy;
    vahamut2_summon_pad->m.t[2] = t->pos.vz;
    vahamut2_summon_pad->scale.vx = vahamut2_summon_pad->scale.vy = vahamut2_summon_pad->scale.vz = 0x2000;
    ScaleMatrix(&vahamut2_summon_pad->m, &vahamut2_summon_pad->scale);
    CompMatrix(&vahamut2_camera, &vahamut2_summon_pad->m, &vahamut2_summon_pad->m);
    SetRotMatrix(&vahamut2_summon_pad->m);
    SetTransMatrix(&vahamut2_summon_pad->m);
    D_80163C74 = battle_draw_part(&vahamut2_summon_glow_draw, vahamut2_summon_ots[vahamut2_summon_ot_buffer], 10, D_80163C74);
    AddPrims(&D_801517C0->ot[4094], &vahamut2_summon_ots[vahamut2_summon_ot_buffer][0x43F], vahamut2_summon_ots[vahamut2_summon_ot_buffer]);
    AddPrim(&D_801517C0->ot[4095], &vahamut2_summon_tint[vahamut2_summon_ot_buffer]);
    vahamut2_summon_ot_buffer ^= 1;
    if (!D_80062D98)
        t->frame++;
}

/* The ground's glow: squashed flat, spreading out from frame 10 over 90 frames. */
void vahamut2_ground_glow_task(void)
{
    V2Task *t = (V2Task *)&D_80162978[D_8015169C];
    int f, k;

    f = t->frame;
    if (f < 10) {
        vahamut2_ground_glow_matrix.m[0][0] = vahamut2_ground_glow_matrix.m[2][1] = 0xF00;
        vahamut2_ground_glow_matrix.m[1][2] = -2000;
    } else if ((f -= 10) < 90) {
        k = (f << 12) / 90;
        vahamut2_ground_glow_matrix.m[0][0] = vahamut2_ground_glow_matrix.m[2][1] = (k * 0x780 >> 12) + 0xF00;
        vahamut2_ground_glow_matrix.m[1][2] = -((k * 1000 >> 12) + 2000);
    } else {
        t->state = -1;
        return;
    }
    SetRotMatrix(&vahamut2_ground_glow_matrix);
    SetTransMatrix(&vahamut2_ground_glow_matrix);
    battle_add_draw_mode(&D_801517C0->tail[5], 0x20);
    D_80163C74 = battle_draw_part(&vahamut2_ground_glow_draw, &D_801517C0->tail[5], 0, D_80163C74);
    battle_add_draw_mode(&D_801517C0->tail[5], 0x40);
    if (!D_80062D98)
        t->frame++;
}

/* A streak: fades in over 10 frames, holds 5, out over 10. */
void vahamut2_streak_task(void)
{
    V2Part *t = (V2Part *)&D_80162978[D_8015169C];
    int f;

    f = t->frame;
    if (f < 10) {
        f = (f << 12) / 10;
        vahamut2_streak_draw.shade = 0x1000 - f;
    } else if ((f -= 10) < 5)
        vahamut2_streak_draw.shade = 0;
    else if ((f -= 5) < 10) {
        f = (f << 12) / 10;
        vahamut2_streak_draw.shade = f;
    }
    else {
        t->state = -1;
        return;
    }
    RotMatrixYXZ(&t->rot, &vahamut2_streak_pad->m);
    vahamut2_streak_pad->m.t[0] = t->pos.vx;
    vahamut2_streak_pad->m.t[1] = t->pos.vy;
    vahamut2_streak_pad->m.t[2] = t->pos.vz;
    vahamut2_streak_pad->scale.vx = t->size;
    vahamut2_streak_pad->scale.vz = 0x2000;
    vahamut2_streak_pad->scale.vy = 0x2000;
    ScaleMatrix(&vahamut2_streak_pad->m, &vahamut2_streak_pad->scale);
    CompMatrix(&vahamut2_camera, &vahamut2_streak_pad->m, &vahamut2_streak_pad->m);
    SetRotMatrix(&vahamut2_streak_pad->m);
    SetTransMatrix(&vahamut2_streak_pad->m);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&vahamut2_streak_draw, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame + t->state >= 70)
        t->state = -1;
}

/* Streaks for 30 frames, 3 every 8 frames, high up to either side. */
void vahamut2_streaks_task(void)
{
    V2Task *t = (V2Task *)&D_80162978[D_8015169C];
    V2Part *s;
    int n;

    if (D_80062D98)
        return;
    for (n = (t->frame * 96 & 0xFF) + 0x60; n >= 0x100; n -= 0x100) {
        s = (V2Part *)&D_80162978[battle_task_start(vahamut2_streak_task)];
        s->state = t->frame;
        s->pos.vx = rand() % 1000 + 5000;
        s->pos.vy = -20000;
        s->pos.vz = rand() % 20000 - 10000;
        s->rot.vx = rand() % 64 + 64;
        if (rand() & 0x1000) {
            s->pos.vx = -s->pos.vx;
            s->rot.vx = -s->rot.vx;
        }
        s->rot.vy = 0x400;
        s->rot.vz = 0;
        s->size = rand() % 12288 + 0x5000;
    }
    if (++t->frame >= 30)
        t->state = -1;
}

#ifdef NON_MATCHING
/* Registers: the game keeps the sinking ring's frame in a0 and the quotient in v1, this C the other way round. */
/* The ring round the summon and its glow: shown from frame 218, fading in over 42 frames; it sinks as it runs. */
void vahamut2_ring_task(void)
{
    V2Task *t = (V2Task *)&D_80162978[D_8015169C];
    int f;
    unsigned int s;

    if (!t->frame) {
        vahamut2_ring_pad->rot.vx = 0;
        vahamut2_ring_pad->rot.vy = 0x400;
        vahamut2_ring_pad->rot.vz = 0;
        RotMatrixYXZ(&vahamut2_ring_pad->rot, &vahamut2_ring_matrix);
        vahamut2_ring_matrix.t[0] = 1000;
        vahamut2_ring_matrix.t[1] = 5000;
        vahamut2_ring_matrix.t[2] = 0;
        vahamut2_ring_pad->scale.vx = vahamut2_ring_pad->scale.vy = vahamut2_ring_pad->scale.vz = 0x3800;
        ScaleMatrix(&vahamut2_ring_matrix, &vahamut2_ring_pad->scale);
    }
    f = t->frame;
    if (f < 218)
        vahamut2_ring_draw.shade = 0;
    else {
        if ((f -= 218) < 42)
            s = (f << 12) / 42;
        else if ((f -= 42) < 0) /* never: the fade out it was meant to be */
            s = 0x1000 - (f << 12) / 42;
        else {
            t->state = -1;
            return;
        }
        vahamut2_ring_draw.shade = s * 3 >> 2;
    }
    CompMatrix(&vahamut2_camera, &vahamut2_ring_matrix, &vahamut2_ring_pad->m);
    SetRotMatrix(&vahamut2_ring_pad->m);
    SetTransMatrix(&vahamut2_ring_pad->m);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&vahamut2_ring_draw, &D_801517C0->ot[4094], 0, D_80163C74);
    CompMatrix(&vahamut2_camera, &vahamut2_ring_glow_matrix, &vahamut2_ring_pad->m);
    SetRotMatrix(&vahamut2_ring_pad->m);
    SetTransMatrix(&vahamut2_ring_pad->m);
    battle_add_draw_mode(&D_801517C0->ot[4093], 0x20);
    D_80163C74 = battle_draw_part(&vahamut2_ring_glow_draw, &D_801517C0->ot[4093], 0, D_80163C74);
    battle_add_draw_mode(&D_801517C0->ot[4093], 0x40);
    if (D_80062D98)
        return;
    vahamut2_ring_matrix.t[0] = ((++t->frame << 12) / 260 * -2000 >> 12) + 1000;
    vahamut2_ring_matrix.t[1] = 5000;
    vahamut2_ring_matrix.t[2] = 0;
}
#else
INCLUDE_ASM("asm/magic/vahamut2/nonmatchings/vahamut2", vahamut2_ring_task);
#endif

#ifdef NON_MATCHING
/* The game reloads vahamut2_horizon_buffer after the tint's store and addresses each colour word on its own; this C keeps the index. */
/* The screen's tint and the horizon's bands: from frame 218 they fade in over 42 frames, out over 15, then hold. */
void vahamut2_horizon_task(void)
{
    V2Task *t = (V2Task *)&D_80162978[D_8015169C];
    V2ColorWord c0, c1;
    int f, s, i;

    f = t->frame;
    if (f >= 218) {
        if ((f -= 218) < 42) {
            s = (f << 12) / 42;
            s = s * 0xC00 >> 12;
            SetFarColor(0, 0, 0);
            DpqColor(&vahamut2_horizon_tint_color.c, s, &c0.c);
            DpqColor(&vahamut2_horizon_band_color.c, s, &c1.c);
            vahamut2_horizon_tint[vahamut2_horizon_buffer].rgbc = (c0.rgbc & 0xFFFFFF) | 0x60000000;
            vahamut2_horizon_band0[vahamut2_horizon_buffer].rgb2 = vahamut2_horizon_band0[vahamut2_horizon_buffer].rgb3 = vahamut2_horizon_band1[vahamut2_horizon_buffer].rgb0 =
                vahamut2_horizon_band1[vahamut2_horizon_buffer].rgb1 = (c1.rgbc & 0xFFFFFF) | 0x3A000000;
        } else if ((f -= 42) < 15) {
            s = 0x1000 - (f << 12) / 15;
            s = s * 0xC00 >> 12;
            SetFarColor(0, 0, 0);
            DpqColor(&vahamut2_horizon_tint_color.c, s, &c0.c);
            DpqColor(&vahamut2_horizon_band_color.c, s, &c1.c);
            vahamut2_horizon_tint[vahamut2_horizon_buffer].rgbc = (c0.rgbc & 0xFFFFFF) | 0x60000000;
            vahamut2_horizon_band0[vahamut2_horizon_buffer].rgb2 = vahamut2_horizon_band0[vahamut2_horizon_buffer].rgb3 = vahamut2_horizon_band1[vahamut2_horizon_buffer].rgb0 =
                vahamut2_horizon_band1[vahamut2_horizon_buffer].rgb1 = (c1.rgbc & 0xFFFFFF) | 0x3A000000;
        } else if ((f -= 15) < 95) {
            if (!f) {
                for (i = 0; i < 2; i++) {
                    vahamut2_horizon_tint[i].rgbc = vahamut2_horizon_tint_color.rgbc | 0x60000000;
                    vahamut2_horizon_band0[i].rgb2 = vahamut2_horizon_band0[i].rgb3 = vahamut2_horizon_band1[i].rgb0 = vahamut2_horizon_band1[i].rgb1 =
                        vahamut2_horizon_band_color.rgbc | 0x3A000000;
                }
            }
        } else {
            t->state = -1;
            return;
        }
    }
    AddPrim(&D_801517C0->ot[4095], &vahamut2_horizon_tint[vahamut2_horizon_buffer]);
    vahamut2_horizon_pad->m = vahamut2_camera;
    battle_square_matrix(&vahamut2_horizon_pad->m);
    vahamut2_horizon_pad->scale.vx = vahamut2_horizon_pad->scale.vy = vahamut2_horizon_pad->scale.vz = 0x3800;
    ScaleMatrix(&vahamut2_horizon_pad->m, &vahamut2_horizon_pad->scale);
    SetRotMatrix(&vahamut2_horizon_pad->m);
    SetTransMatrix(&vahamut2_horizon_pad->m);
    RotTransPers3(&vahamut2_horizon_triangle, &D_801EF3AC, &D_801EF3B4, (long *)&vahamut2_horizon_pad->sxy[0], (long *)&vahamut2_horizon_pad->sxy[1],
                  (long *)&vahamut2_horizon_pad->sxy[2], &vahamut2_horizon_pad->p, &vahamut2_horizon_pad->flag);
    vahamut2_horizon_band0[vahamut2_horizon_buffer].y0 = vahamut2_horizon_band0[vahamut2_horizon_buffer].y1 = vahamut2_horizon_pad->sxy[1].y;
    vahamut2_horizon_band0[vahamut2_horizon_buffer].y2 = vahamut2_horizon_band0[vahamut2_horizon_buffer].y3 = vahamut2_horizon_pad->sxy[0].y;
    vahamut2_horizon_band1[vahamut2_horizon_buffer].y0 = vahamut2_horizon_band1[vahamut2_horizon_buffer].y1 = vahamut2_horizon_pad->sxy[0].y;
    vahamut2_horizon_band1[vahamut2_horizon_buffer].y2 = vahamut2_horizon_band1[vahamut2_horizon_buffer].y3 = vahamut2_horizon_pad->sxy[2].y;
    AddPrim(&D_801517C0->ot[4092], &vahamut2_horizon_band0[vahamut2_horizon_buffer]);
    AddPrim(&D_801517C0->ot[4092], &vahamut2_horizon_band1[vahamut2_horizon_buffer]);
    vahamut2_horizon_buffer ^= 1;
    if (!D_80062D98)
        t->frame++;
}
#else
INCLUDE_ASM("asm/magic/vahamut2/nonmatchings/vahamut2", vahamut2_horizon_task);
#endif

#ifdef NON_MATCHING
/* Block order: the game lays the end (state -1) after the second fade branch, GCC 2.6.3 inverts that test here. */
/* A puff of the blast: fades in from the fog colour over 10 frames, then 10 at full, drifting. */
void vahamut2_puff_task(void)
{
    V2Puff *t = (V2Puff *)&D_80162978[D_8015169C];
    int f, k;

    f = t->frame;
    if (f < 10) {
        k = (f << 12) / 10;
        SetFarColor(0, 0, 0);
        DpqColor(&vahamut2_puff_fog, 0x1000 - k, (V2Color *)&vahamut2_puff_sprites.rgbc);
    } else if ((f -= 10) < 10)
        vahamut2_puff_sprites.rgbc = 0x2E808080;
    else {
        t->state = -1;
        return;
    }
    vahamut2_sprite_matrix(&t->pos, t->size, 0);
    D_80163C74 = battle_draw_sprite_set(&vahamut2_puff_sprites, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->frame++;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
}
#else
INCLUDE_ASM("asm/magic/vahamut2/nonmatchings/vahamut2", vahamut2_puff_task);
#endif

/* Three puffs a frame for 22 frames, thrown out round the blast's middle and drifting back in. */
void vahamut2_puffs_task(void)
{
    V2Task *t = (V2Task *)&D_80162978[D_8015169C];
    V2Puff *s;
    int i;

    if (D_80062D98)
        return;
    for (i = 0; i < 3; i++) {
        s = (V2Puff *)&D_80162978[battle_task_start(vahamut2_puff_task)];
        vahamut2_puff_pad->v.vx = rand() & 0xFFF;
        vahamut2_puff_pad->v.vy = -0x400;
        vahamut2_puff_pad->v.vz = rand() % 768;
        RotMatrixYXZ(&vahamut2_puff_pad->v, &vahamut2_puff_pad->m);
        vahamut2_puff_pad->v.vx = rand() % 2000 + 3000;
        vahamut2_puff_pad->v.vy = 0;
        vahamut2_puff_pad->v.vz = 0;
        ApplyMatrixSV(&vahamut2_puff_pad->m, &vahamut2_puff_pad->v, &vahamut2_puff_pad->v);
        s->pos.vx = vahamut2_blast_middle.vx + vahamut2_puff_pad->v.vx;
        s->pos.vy = vahamut2_blast_middle.vy + vahamut2_puff_pad->v.vy;
        s->pos.vz = vahamut2_blast_middle.vz + vahamut2_puff_pad->v.vz;
        s->vel.vx = -vahamut2_puff_pad->v.vx / 20;
        s->vel.vy = -vahamut2_puff_pad->v.vy / 20;
        s->vel.vz = -vahamut2_puff_pad->v.vz / 20;
        s->size = rand() % 768 + 0x300;
    }
    if (++t->frame >= 22)
        t->state = -1;
}

/* The blast's flash at its middle: grows to half size over 37 frames, to twice over 10, back to half over 15. */
void vahamut2_flash_task(void)
{
    V2Task *t = (V2Task *)&D_80162978[D_8015169C];
    int f, s;

    f = t->frame;
    if (f < 37) {
        f = (f << 12) / 37;
        s = f * 0x800 >> 12;
    } else if ((f -= 37) < 10) {
        f = (f << 12) / 10;
        s = (f * 0x1800 >> 12) + 0x800;
    } else if ((f -= 10) < 15) {
        f = (f << 12) / 15;
        s = (f * -0x1800 >> 12) + 0x2000;
    }
    else {
        t->state = -1;
        return;
    }
    vahamut2_sprite_matrix(&vahamut2_blast_middle, s, 0);
    D_80163C74 = battle_draw_part(&vahamut2_flash_draw, &D_801517C0->tail[5], 0, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}

/* Projects the triangle vahamut2_ray_triangle_points into the next free packet, a gouraud triangle, and takes it. */
V2Tri *vahamut2_ray_triangle(void)
{
    V2Tri *p = D_80163C74;
    long z, flag;

    RotTransPers3(&vahamut2_ray_triangle_points[0], &vahamut2_ray_triangle_points[1], &vahamut2_ray_triangle_points[2], (long *)&p->x0, (long *)&p->x1, (long *)&p->x2, &z,
                  &flag);
    p->tag = 0x6000000;
    D_80163C74 = p + 1;
    return p;
}

#ifdef NON_MATCHING
/* Block order as vahamut2_puff_task (the end branch inverted), and the colour stores are scheduled after the AddPrim's loads. */
/* A ray out of the blast's middle, on the screen at its point: a triangle turning by spin, its length growing over
 * 5 frames, holding 5, shrinking over 5. */
void vahamut2_ray_task(void)
{
    V2Part *t = (V2Part *)&D_80162978[D_8015169C];
    unsigned int *p; /* the triangle's packet, its colours set as words */
    int f, k;

    f = t->frame;
    if (f < 5) {
        k = (f << 12) / 5;
        vahamut2_ray_pad->scale.vx = t->size * k >> 12;
    } else if ((f -= 5) < 5)
        vahamut2_ray_pad->scale.vx = t->size;
    else if ((f -= 5) < 5) {
        k = (f << 12) / 5;
        vahamut2_ray_pad->scale.vx = t->size * (0x1000 - k) >> 12;
    }
    else {
        t->state = -1;
        return;
    }
    SetRotMatrix(&vahamut2_camera);
    SetTransMatrix(&vahamut2_camera);
    vahamut2_ray_pad->z = RotTransPers(&t->pos, (long *)&vahamut2_ray_pad->sxy, &vahamut2_ray_pad->p, &vahamut2_ray_pad->flag);
    RotMatrixYXZ(&t->rot, &vahamut2_ray_pad->m);
    ReadGeomOffset(&vahamut2_ray_pad->ofx, &vahamut2_ray_pad->ofy);
    vahamut2_ray_pad->m.t[0] = vahamut2_ray_pad->sxy.x - vahamut2_ray_pad->ofx;
    vahamut2_ray_pad->m.t[1] = vahamut2_ray_pad->sxy.y - vahamut2_ray_pad->ofy;
    vahamut2_ray_pad->m.t[2] = ReadGeomScreen();
    vahamut2_ray_pad->scale.vy = vahamut2_ray_pad->scale.vz = 0x1000;
    ScaleMatrix(&vahamut2_ray_pad->m, &vahamut2_ray_pad->scale);
    SetRotMatrix(&vahamut2_ray_pad->m);
    SetTransMatrix(&vahamut2_ray_pad->m);
    p = (unsigned int *)vahamut2_ray_triangle();
    p[1] = 0x32808080;
    p[3] = p[5] = 0x32808040;
    AddPrim(&D_801517C0->ot[(vahamut2_ray_pad->z >> 2) - 32], p);
    if (D_80062D98)
        return;
    t->frame++;
    t->rot.vz += t->spin;
}
#else
INCLUDE_ASM("asm/magic/vahamut2/nonmatchings/vahamut2", vahamut2_ray_task);
#endif

/* Rays for 27 frames, one every other frame, each turned on round from the last. */
void vahamut2_rays_task(void)
{
    V2Task *t = (V2Task *)&D_80162978[D_8015169C];
    V2Part *s;
    int n, step;

    if (D_80062D98)
        return;
    for (n = (t->frame * 0x80 & 0xFF) + 0x80; n >= 0x100; n -= 0x100) {
        s = (V2Part *)&D_80162978[battle_task_start(vahamut2_ray_task)];
        s->state = t->frame;
        s->pos = vahamut2_blast_middle;
        s->rot.vx = s->rot.vy = 0;
        step = (rand() & 0x7FF) + 0x400;
        s->rot.vz = vahamut2_ray_turn += step;
        s->spin = rand() % 32 + 32;
        if (rand() & 0x800)
            s->spin = -s->spin;
        s->size = rand() % 4096 + 0x800;
    }
    if (++t->frame >= 27)
        t->state = -1;
}

#ifdef NON_MATCHING
/* Block order: GCC inverts the frame test, putting the end first; the game keeps the shade's store before the jump. */
/* A shock ring: spreads, eased, and fades over 10 frames, spinning. */
void vahamut2_shock_ring_task(void)
{
    V2Part *t = (V2Part *)&D_80162978[D_8015169C];
    int e;

    if (t->frame < 10) {
        e = vahamut2_ease((t->frame << 12) / 10, 0x1FF);
        vahamut2_shock_ring_pad->scale.vx = vahamut2_shock_ring_pad->scale.vy = vahamut2_shock_ring_pad->scale.vz = (e * 0x400 >> 12) + 0x400;
        vahamut2_shock_ring_draw.shade = e;
    } else {
        t->state = -1;
        return;
    }
    RotMatrixYXZ(&t->rot, &vahamut2_shock_ring_pad->m);
    vahamut2_shock_ring_pad->m.t[0] = t->pos.vx;
    vahamut2_shock_ring_pad->m.t[1] = t->pos.vy;
    vahamut2_shock_ring_pad->m.t[2] = t->pos.vz;
    ScaleMatrix(&vahamut2_shock_ring_pad->m, &vahamut2_shock_ring_pad->scale);
    CompMatrix(&vahamut2_tilt, &vahamut2_shock_ring_pad->m, &vahamut2_shock_ring_pad->m);
    CompMatrix(&vahamut2_camera, &vahamut2_shock_ring_pad->m, &vahamut2_shock_ring_pad->m);
    SetRotMatrix(&vahamut2_shock_ring_pad->m);
    SetTransMatrix(&vahamut2_shock_ring_pad->m);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&vahamut2_shock_ring_draw, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->frame++;
    t->rot.vz += 0x80;
}
#else
INCLUDE_ASM("asm/magic/vahamut2/nonmatchings/vahamut2", vahamut2_shock_ring_task);
#endif

#ifdef NON_MATCHING
/* The game keeps the rings' first n >= 0x100 test (this C's folds away) and holds the divisor's constant in a0. */
/* The blast's column: four shock rings at once out of the summon, then it stretches up over 4 frames, holds 35,
 * widens, eased, over 40 into the far layer and holds 30 more. */
void vahamut2_column_task(void)
{
    V2Task *t = (V2Task *)&D_80162978[D_8015169C];
    V2Part *s;
    unsigned int *ot;
    int f, a, n, z, step, depth;

    f = t->frame;
    if (f < 4) {
        a = (f << 12) / 4 * 31500 >> 12;
        vahamut2_column_matrix.m[2][2] = -(a << 12) / 9000;
        n = 0x200;
        if (!D_80062D98) {
            for (z = a - 500, step = 3937; n >= 0x100; n -= 0x100, z -= step) {
                s = (V2Part *)&D_80162978[battle_task_start(vahamut2_shock_ring_task)];
                s->pos.vx = 0;
                s->pos.vy = 0;
                s->pos.vz = z;
                s->rot.vx = 0;
                s->rot.vy = 0;
                s->rot.vz = rand() & 0xFFF;
            }
        }
        ot = D_801517C0->ot;
        depth = 12;
    } else if ((f -= 4) < 35) {
        ot = D_801517C0->ot;
        depth = 12;
    } else if ((f -= 35) < 40) {
        a = vahamut2_ease((f << 12) / 40, 0x180);
        vahamut2_column_matrix.m[1][1] = (a * 11008 >> 12) + 0x500;
        vahamut2_column_matrix.m[0][0] = -vahamut2_column_matrix.m[1][1];
        depth = 0;
        ot = &D_801517C0->ot[2];
    } else if ((f -= 40) < 30) {
        depth = 0;
        ot = &D_801517C0->ot[2];
    } else {
        t->state = -1;
        return;
    }
    CompMatrix(&vahamut2_tilt, &vahamut2_column_matrix, vahamut2_column_pad);
    vahamut2_column_pad->t[0] += vahamut2_blast_middle.vx;
    vahamut2_column_pad->t[1] += 1500 + vahamut2_blast_middle.vy;
    vahamut2_column_pad->t[2] += 7500 + vahamut2_blast_middle.vz;
    CompMatrix(&vahamut2_camera, vahamut2_column_pad, vahamut2_column_pad);
    SetRotMatrix(vahamut2_column_pad);
    SetTransMatrix(vahamut2_column_pad);
    D_80163C74 = battle_draw_part(&vahamut2_column_draw, ot, depth, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}
#else
INCLUDE_ASM("asm/magic/vahamut2/nonmatchings/vahamut2", vahamut2_column_task);
#endif

#ifdef NON_MATCHING
/* Block order: the end (state -1) is laid after the fade in the game; GCC 2.6.3 inverts the second test. */
/* A rock thrown up by the blast: shown 20 frames, fading over 10; slowing by a 32nd a frame, pushed by acc, the
 * rocks' shared turn spinning. */
void vahamut2_rock_task(void)
{
    V2Rock *t = (V2Rock *)&D_80162978[D_8015169C];
    int f, e;

    f = t->frame;
    if (f < 20)
        vahamut2_rock_draw.shade = 0;
    else if ((f -= 20) < 10) {
        e = (f << 12) / 10;
        vahamut2_rock_draw.shade = e;
    }
    else {
        t->state = -1;
        return;
    }
    RotMatrixYXZ(&t->spin->rot, &vahamut2_rock_pad->m);
    vahamut2_rock_pad->m.t[0] = t->pos.vx;
    vahamut2_rock_pad->m.t[1] = t->pos.vy;
    vahamut2_rock_pad->m.t[2] = t->pos.vz;
    vahamut2_rock_pad->scale.vx = vahamut2_rock_pad->scale.vy = vahamut2_rock_pad->scale.vz = t->spin->size;
    ScaleMatrix(&vahamut2_rock_pad->m, &vahamut2_rock_pad->scale);
    CompMatrix(&vahamut2_camera, &vahamut2_rock_pad->m, &vahamut2_rock_pad->m);
    SetRotMatrix(&vahamut2_rock_pad->m);
    SetTransMatrix(&vahamut2_rock_pad->m);
    SetFarColor(0, 0, 0);
    vahamut2_rock_draw.model = vahamut2_rock_models[t->state];
    D_80163C74 = battle_draw_part(&vahamut2_rock_draw, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    t->vel.vx = (t->vel.vx * 31 >> 5) + t->acc.vx;
    t->vel.vy = t->vel.vy * 31 >> 5;
    t->vel.vz = (t->vel.vz * 31 >> 5) + t->acc.vz;
    e = vahamut2_ease((t->frame << 12) / 30, -0x2E0);
    t->spin->rot.vx += e * 786 >> 12;
    t->spin->rot.vy += e * 0 >> 12;
    t->spin->rot.vz += e * 37 >> 12;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/vahamut2/nonmatchings/vahamut2", vahamut2_rock_task);
#endif

/* A rock a frame for 40 frames, from round the blast's middle, thrown out from it and slowing. */
void vahamut2_rocks_task(void)
{
    V2Task *t = (V2Task *)&D_80162978[D_8015169C];
    V2Rock *s;
    int i, k;

    if (D_80062D98)
        return;
    for (i = 0; i < 1; i++) {
        s = (V2Rock *)&D_80162978[battle_task_start(vahamut2_rock_task)];
        s->state = rand() % 3;
        s->pos.vx = rand() % 6000 - 3000;
        s->pos.vy = 0;
        s->pos.vz = rand() % 6000 - 3000;
        vahamut2_rock_pad2->vx = vahamut2_blast_middle.vx - s->pos.vx;
        vahamut2_rock_pad2->vy = vahamut2_blast_middle.vy - s->pos.vy;
        vahamut2_rock_pad2->vz = vahamut2_blast_middle.vz - s->pos.vz;
        while (vahamut2_rock_pad2->vx < -0x4000 || vahamut2_rock_pad2->vx > 0x4000 || vahamut2_rock_pad2->vy < -0x4000 ||
               vahamut2_rock_pad2->vy > 0x4000 || vahamut2_rock_pad2->vz < -0x4000 || vahamut2_rock_pad2->vz > 0x4000) {
            vahamut2_rock_pad2->vx >>= 1;
            vahamut2_rock_pad2->vy >>= 1;
            vahamut2_rock_pad2->vz >>= 1;
        }
        VectorNormal(vahamut2_rock_pad2, vahamut2_rock_pad2);
        k = rand() % 200 + 300;
        s->vel.vx = k * vahamut2_rock_pad2->vx >> 12;
        s->vel.vy = k * vahamut2_rock_pad2->vy >> 12;
        s->vel.vz = k * vahamut2_rock_pad2->vz >> 12;
        k = rand() % 30 + 70;
        s->acc.vx = -vahamut2_rock_pad2->vx * k >> 12;
        s->acc.vy = 0;
        s->acc.vz = -vahamut2_rock_pad2->vz * k >> 12;
        vahamut2_rock_spin->size = rand() % 256 + 32;
        s->spin = vahamut2_rock_spin;
    }
    if (++t->frame >= 40)
        t->state = -1;
}

/* The glow at the summon's back: shown 15 frames, fading over 15, shrinking, eased, over 30. */
void vahamut2_back_glow_task(void)
{
    V2Task *t = (V2Task *)&D_80162978[D_8015169C];
    int f;

    f = t->frame;
    if (f < 15)
        vahamut2_back_glow_draw.shade = 0;
    else if ((f -= 15) < 15)
        vahamut2_back_glow_draw.shade = (f << 12) / 15;
    else {
        t->state = -1;
        return;
    }
    vahamut2_sprite_matrix(&vahamut2_back_glow_point, (vahamut2_ease((t->frame << 12) / 30, -0x210) * 0x4B00 >> 12) + 0x500, 0);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&vahamut2_back_glow_draw, &D_801517C0->ot[4092], 0, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}

/* x a quarter of the way: x * 5000 / 20000. */
int vahamut2_lean(int x)
{
    return x * -5000 / -20000;
}

/* A piece of the summon falling from high up, tumbling, slowing to a steady fall; it leans out as it falls. Ends at the
 * ground. */
void vahamut2_debris_task(void)
{
    V2Debris *t = (V2Debris *)&D_80162978[D_8015169C];

    vahamut2_debris_pad->rot.vx = t->rot[0] << 4;
    vahamut2_debris_pad->rot.vy = t->rot[1] << 4;
    vahamut2_debris_pad->rot.vz = t->rot[2] << 4;
    RotMatrixYXZ(&vahamut2_debris_pad->rot, &vahamut2_debris_pad->m);
    vahamut2_debris_pad->m.t[0] = t->pos.vx + vahamut2_lean(t->pos.vy);
    vahamut2_debris_pad->m.t[1] = t->pos.vy;
    vahamut2_debris_pad->m.t[2] = t->pos.vz;
    vahamut2_debris_pad->scale.vx = vahamut2_debris_pad->scale.vy = vahamut2_debris_pad->scale.vz = t->size;
    ScaleMatrix(&vahamut2_debris_pad->m, &vahamut2_debris_pad->scale);
    CompMatrix(&vahamut2_camera, &vahamut2_debris_pad->m, &vahamut2_debris_pad->m);
    SetRotMatrix(&vahamut2_debris_pad->m);
    SetTransMatrix(&vahamut2_debris_pad->m);
    vahamut2_debris_draw.model = vahamut2_rock_models[t->state];
    D_80163C74 = battle_draw_part(&vahamut2_debris_draw, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if ((t->pos.vy += t->vel.vy) >= 0) {
        t->state = -1;
        return;
    }
    t->vel.vy = (t->vel.vy * 63 >> 6) + 60;
    t->frame++;
    t->rot[0] += 1;
    t->rot[1] += 8;
    t->rot[2] += 16;
}

/* Six pieces a frame for 10 frames, high above round the summon. */
void vahamut2_debris_shower_task(void)
{
    V2Task *t = (V2Task *)&D_80162978[D_8015169C];
    V2Debris *s;
    int i;

    if (D_80062D98)
        return;
    for (i = 0; i < 6; i++) {
        s = (V2Debris *)&D_80162978[battle_task_start(vahamut2_debris_task)];
        s->state = rand() % 3;
        s->pos.vx = rand() % 4000 - 2000;
        s->pos.vy = -20000;
        s->pos.vz = rand() % 4000 - 2000;
        s->vel.vy = rand() % 100;
        s->size = rand() % 496 + 0x50;
        *(int *)s->rot = rand() & 0xFFFFFF;
    }
    if (++t->frame >= 10)
        t->state = -1;
}

/* A target: lifted up over 45 frames, further over 100, held, set down at frame 465; dropped from high up at 495 to
 * fall back, leaning out as it falls, and put back where it was at 535. state is the target. */
void vahamut2_lift_task(void)
{
    V2Lift *t = (V2Lift *)&D_80162978[D_8015169C];
    BattleModel *m = &D_801518E4[t->target];
    int f;

    if (D_80062D98)
        return;
    if (!t->frame) {
        t->pos.vx = m->node.pos.vx;
        t->pos.vy = m->node.pos.vy;
        t->pos.vz = m->node.pos.vz;
    }
    f = t->frame;
    if (f < 45) {
        f = (f << 12) / 45;
        m->node.pos.vy = f * -5000 >> 12;
    } else if ((f -= 45) < 100) {
        f = (f << 12) / 100;
        m->node.pos.vy = f * -20000 >> 12;
    }
    else if ((f -= 100) < 320) {
        if (!f)
            m->node.pos.vy = 0;
    } else if ((f -= 320) < 30) {
    } else if ((f -= 30) < 40) {
        if (!f) {
            t->vel.vy = 0;
            m->node.pos.vy -= 20000;
        }
        if (m->node.pos.vy >= 0)
            m->node.pos.vy = 0;
        else {
            m->node.pos.vy += t->vel.vy;
            t->vel.vy = (t->vel.vy * 63 >> 6) + 60;
            vahamut2_lift_pad->vx = vahamut2_lean(m->node.pos.vy);
            vahamut2_lift_pad->vy = 0;
            vahamut2_lift_pad->vz = 0;
            ApplyMatrixSV(&vahamut2_place, vahamut2_lift_pad, vahamut2_lift_pad);
            m->node.pos.vx = t->pos.vx + vahamut2_lift_pad->vx;
            m->node.pos.vz = t->pos.vz + vahamut2_lift_pad->vz;
        }
    } else {
        m->node.pos = t->pos;
        t->target = -1;
        return;
    }
    t->frame++;
}

void vahamut2_lift(int target, int arg)
{
    ((V2Task *)&D_80162978[battle_task_start(vahamut2_lift_task)])->state = target;
}

#ifdef NON_MATCHING
/* Scheduling: the game sets the triangle's colours before loading the ordering table, this C after. */
/* A shard: a ray from high up on the screen at its point, turned rot.vz; its length growing over 5 frames, shrinking
 * over 5 (its hold none). Ends 40 frames after the spawner's frame it was born on. */
void vahamut2_shard_task(void)
{
    V2Part *t = (V2Part *)&D_80162978[D_8015169C];
    unsigned int *p; /* the triangle's packet, its colours set as words */
    int f, k;

    f = t->frame;
    if (f < 5) {
        k = (f << 12) / 5;
        vahamut2_shard_pad->scale.vx = t->size * k >> 12;
    } else if ((f -= 5) < 0)
        vahamut2_shard_pad->scale.vx = t->size;
    else if ((f -= 0) < 5) {
        k = (f << 12) / 5;
        vahamut2_shard_pad->scale.vx = t->size * (0x1000 - k) >> 12;
    } else
        goto end;
    SetRotMatrix(&vahamut2_camera);
    SetTransMatrix(&vahamut2_camera);
    vahamut2_shard_pad->z = RotTransPers(&t->pos, (long *)&vahamut2_shard_pad->sxy, &vahamut2_shard_pad->p, &vahamut2_shard_pad->flag);
    RotMatrixYXZ(&t->rot, &vahamut2_shard_pad->m);
    ReadGeomOffset(&vahamut2_shard_pad->ofx, &vahamut2_shard_pad->ofy);
    vahamut2_shard_pad->m.t[0] = vahamut2_shard_pad->sxy.x - vahamut2_shard_pad->ofx;
    vahamut2_shard_pad->m.t[1] = vahamut2_shard_pad->sxy.y - vahamut2_shard_pad->ofy;
    vahamut2_shard_pad->m.t[2] = ReadGeomScreen();
    vahamut2_shard_pad->scale.vy = vahamut2_shard_pad->scale.vz = 0x1000;
    ScaleMatrix(&vahamut2_shard_pad->m, &vahamut2_shard_pad->scale);
    SetRotMatrix(&vahamut2_shard_pad->m);
    SetTransMatrix(&vahamut2_shard_pad->m);
    p = (unsigned int *)vahamut2_ray_triangle();
    p[1] = 0x32808080;
    p[3] = p[5] = 0x32208080;
    AddPrim(&D_801517C0->ot[4093], p);
    if (D_80062D98)
        return;
    if (++t->frame + t->state >= 40)
    end:
        t->state = -1;
}
#else
INCLUDE_ASM("asm/magic/vahamut2/nonmatchings/vahamut2", vahamut2_shard_task);
#endif

/* Shards for 40 frames, one a frame (at the streaks' rate of 0x100 a frame), high up to the left. */
void vahamut2_shards_task(void)
{
    V2Task *t = (V2Task *)&D_80162978[D_8015169C];
    V2Part *s;
    int n;

    if (D_80062D98)
        return;
    for (n = (t->frame * 0x100 & 0xFF) + 0x100; n >= 0x100; n -= 0x100) {
        s = (V2Part *)&D_80162978[battle_task_start(vahamut2_shard_task)];
        s->state = t->frame;
        s->pos.vx = -5000;
        s->pos.vy = -20000;
        s->pos.vz = 0;
        s->rot.vx = s->rot.vy = 0;
        s->rot.vz = rand() % 2048 - 0x200;
        s->size = rand() % 4096 + 0x800;
    }
    if (++t->frame >= 40)
        t->state = -1;
}

/* Hides the targets' shadows (keeping their flags), or puts them back: each call the other. */
void vahamut2_swap_shadows(void)
{
    int i;

    if (!vahamut2_shadows_hidden) {
        for (i = 0; i < 10; i++) {
            if (vahamut2_targets >> i & 1) {
                vahamut2_target_flags[i] = D_801518E4[i].flags25;
                D_801518E4[i].flags25 |= 0x10;
            }
        }
    } else {
        for (i = 0; i < 10; i++)
            if (vahamut2_targets >> i & 1)
                D_801518E4[i].flags25 = vahamut2_target_flags[i];
    }
    vahamut2_shadows_hidden ^= 1;
}

#ifdef NON_MATCHING
/* Registers and scheduling in the sweep: the game computes both z values before its stores. */
/* Places the summon's model: at its offset from the summon's place, risen, eased, over 110 frames from frame 207
 * (asking for the summon's model then), held 112, swept back out of the way, eased, over 15; the summon's own end
 * requested at its 74th frame after. */
void vahamut2_model_task(void)
{
    V2Task *t = (V2Task *)&D_80162978[D_8015169C];
    BattleHitRequest *h;
    int f, e;

    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 207) {
        t->frame++;
        return;
    }
    if ((f -= 207) < 110) {
        if (!f) {
            h = battle_new_hit_request(1);
            ApplyMatrixSV(&vahamut2_place, &vahamut2_model_offset, vahamut2_model_pad);
            h->x4 = vahamut2_model_pad->vx + vahamut2_place.t[0];
            h->x6 = vahamut2_model_pad->vy + vahamut2_place.t[1];
            h->x8 = vahamut2_model_pad->vz + vahamut2_place.t[2];
            h->x10 = vahamut2_turn.vy + 0x800;
        }
        e = vahamut2_ease((f << 12) / 110, 0x3E0);
        vahamut2_model_offset.vy = (e * 11200 >> 12) - 10000;
    } else if ((f -= 110) < 112) {
    } else if ((f -= 112) < 15) {
        e = vahamut2_ease((f << 12) / 15, 0x1C0);
        f = e * -8000 >> 12;
        e = f - 10000;
        vahamut2_model_offset.vy = 1200;
        vahamut2_model_offset.vx = 0;
        vahamut2_blast_middle.vx = 0;
        vahamut2_blast_middle.vy = -1500;
        vahamut2_model_offset.vz = e;
        vahamut2_blast_middle.vz = f - 7500;
    } else if ((f -= 15) < 75) {
        if (f == 74)
            battle_new_hit_request(2);
    } else {
        t->state = -1;
        return;
    }
    ApplyMatrixSV(&vahamut2_place, &vahamut2_model_offset, vahamut2_model_pad);
    vahamut2_model->node.pos.vx = vahamut2_model_pad->vx + vahamut2_place.t[0];
    vahamut2_model->node.pos.vy = vahamut2_model_pad->vy + vahamut2_place.t[1];
    vahamut2_model->node.pos.vz = vahamut2_model_pad->vz + vahamut2_place.t[2];
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/vahamut2/nonmatchings/vahamut2", vahamut2_model_task);
#endif

/* The timeline. */
void vahamut2_timeline_task(void)
{
    V2Task *t = (V2Task *)&D_80162978[D_8015169C];
    BattleHitRequest *h;
    V2Part *s;
    int f, i;

    CompMatrix(&D_800FA63C.m, &vahamut2_place, &vahamut2_camera);
    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 5) {
        if (!f)
            D_800F5B74 = 0;
        if (f == 4)
            vahamut2_render_texture();
    } else if ((f -= 5) < 10) {
        if (!f) {
            battle_task_start(vahamut2_sparks_task);
            h = battle_new_hit_request(7);
            h->x10 = 5;
            h->dest = vahamut2_textures;
            vahamut2_shake(50, 0, 20, 0);
        }
        if (f == 5) {
            D_800F5B70.r = 0;
            D_800F5B70.g = 0;
            D_800F5B70.b = 0;
            battle_ease_start(0x800, 25);
        }
        if (!f)
            battle_sound(0x22, 0x40, 0x288, 0x289, 0x28A);
    } else if ((f -= 10) < 10) {
        if (f == 9) {
            battle_each_target(0x3F0, 0, 0, vahamut2_lift);
            vahamut2_swap_shadows();
        }
    } else if ((f -= 10) < 25) {
        if (!f) {
            battle_task_start(vahamut2_rise_task);
            battle_task_start(vahamut2_outline_flashes_task);
            battle_task_start(vahamut2_ground_rocks_task);
            vahamut2_shake(100, 0, 45, 0);
        }
    } else if ((f -= 25) < 20) {
        if (f == 18) {
            battle_wait_flag();
            battle_queue_tim(vahamut2_textures, 0, 0, 0);
            D_800F8380 |= 7;
        }
    } else if ((f -= 20) < 100) {
        if (!f) {
            battle_task_start(vahamut2_low_model_task);
            battle_task_start(vahamut2_ground_glow_task);
            h = battle_new_hit_request(7);
            h->x10 = 6;
            h->dest = vahamut2_textures;
        }
        if (f == 15) {
            s = (V2Part *)&D_80162978[battle_task_start(vahamut2_summon_task)];
            s->pos.vx = 9600;
            s->pos.vy = -20000;
            s->pos.vz = 0;
            s->rot.vx = s->rot.vy = s->rot.vz = 0;
            s->size = 0x1F00;
        }
        if (f == 30)
            battle_task_start(vahamut2_streaks_task);
        if (f == 80)
            battle_fade_in(10);
        if (f == 90) {
            D_800F5B74 = 0;
            D_800F8380 |= 7;
        }
        if (f == 98) {
            battle_wait_flag();
            battle_queue_tim(vahamut2_textures + ((int *)vahamut2_textures)[1] * 4, 0, 0, 0);
            battle_queue_tim(vahamut2_textures + ((int *)vahamut2_textures)[2] * 4, 0, 0, 0);
        }
    } else if ((f -= 100) < 55) {
        if (!f) {
            battle_fade_out(15);
            battle_task_start(vahamut2_ring_task);
            battle_task_start(vahamut2_horizon_task);
            battle_sound(0x22, 0x40, 0x28B, 0x28C, 0x28D);
        }
    } else if ((f -= 55) < 163) {
    } else if ((f -= 163) < 42) {
        if (!f) {
            battle_task_start(vahamut2_puffs_task);
            battle_task_start(vahamut2_flash_task);
            battle_task_start(vahamut2_rays_task);
            battle_sound(0x22, 0x40, 0x28E, 0x28F, 0x290);
        }
    } else if ((f -= 42) < 15) {
        if (!f)
            battle_task_start(vahamut2_column_task);
    } else if ((f -= 15) < 45) {
        if (!f)
            battle_task_start(vahamut2_rocks_task);
    } else if ((f -= 45) < 30) {
    } else if ((f -= 30) < 40) {
        if (!f) {
            battle_task_start(vahamut2_back_glow_task);
            battle_task_start(vahamut2_debris_shower_task);
            battle_task_start(vahamut2_shards_task);
        }
        if (f == 20)
            battle_fade_in(10);
        if (f == 39) {
            D_800F8380 &= 0xF8;
            vahamut2_swap_shadows();
        }
        if (!f)
            battle_sound(0x22, 0x40, 0x291, 0x292, 0x293);
    } else if ((f -= 40) <= 0) {
        if (!f)
            battle_fade_out(10);
    } else {
        func_8001C3C4(D_80154779);
        for (i = 0; i < 10; i++)
            if (vahamut2_targets >> i & 1)
                battle_queue_target_hit(i);
        D_800F8380 = 0;
        t->state = -1;
        return;
    }
    t->frame++;
}

/* Bahamut ZERO: the summon placed at the targets' middle (turned round when that is nearer than the attacker), tilted
 * back a little about the blast's middle; its camera script one of two at random. */
void vahamut2_begin(int targets, int attacker)
{
    SVECTOR mid;

    battle_queue_tim(vahamut2_textures, 0, 0, 0);
    vahamut2_targets = targets;
    battle_targets_middle(targets, &mid);
    if (mid.vz < D_801518E4[attacker].node.pos.vz)
        vahamut2_turn.vy = 0x800;
    RotMatrixYXZ(&vahamut2_turn, &vahamut2_place);
    mid.vx = -21;
    vahamut2_place.t[2] = mid.vz;
    mid.vy = mid.vz = 0;
    RotMatrixYXZ(&mid, &vahamut2_tilt);
    vahamut2_tilt.t[0] = vahamut2_blast_middle.vx;
    vahamut2_tilt.t[1] = vahamut2_blast_middle.vy;
    vahamut2_tilt.t[2] = vahamut2_blast_middle.vz;
    battle_task_start(vahamut2_model_task);
    if (rand() & 0x100)
        vahamut2_camera_start(vahamut2_script0, &vahamut2_place, attacker);
    else
        vahamut2_camera_start(vahamut2_script1, &vahamut2_place, attacker);
    battle_task_start(vahamut2_timeline_task);
    D_800F8380 |= 8;
    func_8001C3C4(D_80154779);
}
