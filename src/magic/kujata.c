/* MAGIC/KUJATA.BIN, Kjata: two jump tables, 0x801B0040-0x801B89E0, then its models, sprites, textures and camera
 * script. A camera script runs the summon; the fog fades between colours; a lightning bolt (a tree of points that wobble
 * on their own waves) is drawn as quads and throws off sparks; models are drawn triangle by triangle, each turned about
 * its middle and flung out, morphed or shaded towards the fog, or broken into sprites; the stage is drawn again into
 * the other frame's buffer over a dark disc. GCC 2.6.3, ASPSX 2.21, -G0, its divides checked (--expand-div). */

#include "magic.h"

typedef struct {
    unsigned char *data;
    unsigned int rgbc;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

/* libgte's colour vector. */
typedef struct {
    unsigned char r, g, b, cd;
} CVECTOR;

/* libgpu's */
typedef struct {
    unsigned int tag;
    unsigned int code[2];
} DR_AREA;

extern struct {
    unsigned char r, g, b;
} D_800F5B70; /* the stage's fog colour */
extern void *D_8016209C; /* the stage's section 1 */
extern BattleVec D_80158D00, D_801031E8; /* the camera's eye and the point it looks at */
extern short D_80162084; /* the projection's distance */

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
void DpqColor(CVECTOR *v0, long p, CVECTOR *v1);
long RotTransPers3(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, long *sxy0, long *sxy1, long *sxy2, long *p, long *flag);
long RotAverage4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                 long *p, long *flag);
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
} KujataScript;

/* A camera point the script moves (0x2C bytes): the eye (kujata_camera_eye) or what it looks at (kujata_camera_target). */
typedef struct {
    short op; /* the move under way: 2 at a speed, 3 round the other point, 4 speeding up, 5 eased, 9 not applied */
    short frames; /* left of it */
    int t, dt; /* op 3's distance from the other point, op 5's progress (0x1000 the whole way) */
    short actor, bone; /* -1 none */
    SVECTOR pos;
    SVECTOR a; /* op 3's centre, op 4's speed-up, op 5's start */
    SVECTOR v; /* its speed, or op 5's way */
    short curve; /* op 5's, as kujata_ease takes it */
    short pad2A;
} KujataCam;

/* The fog's fade from one colour to another. */
typedef struct {
    short state, frame;
    CVECTOR from, to;
    short t, dt; /* 0x1000 the whole way */
} KujataFade;

/* A spark off the bolt. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC[4];
    short size;
} KujataSpark;

/* A point of the bolt (0x14 bytes), drawn as a quad from its parent's point; it wobbles round (x, y, z) by radius. */
typedef struct {
    unsigned char parent; /* 0: none */
    unsigned char kind; /* which sprite, 0x10 kept */
    unsigned char wave; /* its kujata_bolt_waves */
    unsigned char sparks; /* 0: none, else its count | 0x80 */
    short radius, width;
    short a, b; /* its turns */
    short x, y, z;
    short pad12;
} KujataBolt;

/* A wave the bolt's points follow (12 bytes). */
typedef struct {
    short a, b, radius, radius_speed, width, width_speed;
} KujataWave;

/* A quad of the bolt, as its packet. */
typedef struct {
    unsigned int tag, rgbc;
    short x0, y0;
    unsigned int uv0; /* and the palette */
    short x1, y1;
    unsigned int uv1; /* and the page */
    short x2, y2;
    unsigned short uv2, pad1E;
    short x3, y3;
    unsigned short uv3, pad26;
} KujataQuad;

/* The scratchpad as the triangles' drawing uses it: the corners from the middle, the middle. */
typedef struct {
    SVECTOR v[3];
    long pad18[2];
    SVECTOR mid;
} KujataTriPad;

/* A flat textured triangle of a model (0x10 bytes): its corners (byte offsets into the vertices), its grey, its UVs. */
typedef struct {
    short v[3];
    short grey;
    unsigned int uv0; /* and the palette */
    unsigned short uv1, uv2;
} KujataTri;

/* A model part's polygons, after its vertices: textured triangles and quads, gouraud triangles and quads. Vertices
 * are byte offsets into the part's vertices. */
typedef struct {
    short v[3];
    unsigned char grey, pad7;
    unsigned int uv0; /* and the palette */
    unsigned short uv1, uv2;
} KujataFT3;

typedef struct {
    short v[4];
    unsigned int uv0;
    unsigned short uv1, uv2, uv3;
    unsigned char grey, pad13;
} KujataFT4;

typedef struct {
    short v[3], pad6;
    unsigned int rgb[3];
} KujataG3;

typedef struct {
    short v[4];
    unsigned int rgb[4];
} KujataG4;

/* BattleDraw as kujata_draw_part tests it: its shade signed. */
typedef struct {
    void *model;
    unsigned int flags;
    unsigned short uv;
    short shade;
    unsigned short tpage, clut;
} KujataDraw;

/* The scratchpad as the bolt's drawing uses it. */
typedef struct {
    SVECTOR v[4];
    long pad20[12];
    long otz, p, flag;
} KujataBoltPad;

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

extern unsigned char kujata_spark_sprites[]; /* the sparks' sprite file: [4] its frame count */
extern unsigned char kujata_model[];
extern MATRIX kujata_place; /* the summon's place */
extern SVECTOR kujata_turn; /* and turn */
extern MATRIX kujata_sprite_m; /* a sprite's matrix */
extern BattleSpriteSet kujata_shard_set; /* the triangles' sprite */
extern BattleDraw kujata_stage_draw; /* the stage, drawn again */
extern BattleDraw kujata_reflect_draw;
extern TILE kujata_reflect_tile;
extern MATRIX kujata_reflect_m;
extern int kujata_bolt_count; /* the bolt's points */
extern BattleSpriteSet kujata_spark_set; /* the sparks */
extern struct {
    unsigned short uv[4];
} kujata_bolt_uvs[]; /* the bolt's sprites */
extern KujataBoltPad *kujata_bolt_pad;
extern KujataCam kujata_camera_eye, kujata_camera_target; /* the camera's eye and the point it looks at */
extern KujataCam *kujata_camera_point, *kujata_camera_other; /* the point a script step moves, and the other */
extern DR_ENV kujata_reflect_env;
extern DR_AREA kujata_reflect_area;
extern DR_OFFSET kujata_reflect_offset;
extern short kujata_reflect_origin[2];
extern MATRIX kujata_camera_m; /* the camera */
extern short kujata_script_vars[]; /* the camera script's variables: script value -1 is [0] */
extern KujataBolt kujata_bolt[];
extern KujataWave kujata_bolt_waves[];
typedef struct {
    short state, frame;
} KujataTask;

/* A trail of the bolt: it adds two points a frame, each the child of the last, drifting by vel; every few frames it
 * climbs back up its branch a random number of points and turns off a new way. */
typedef struct {
    short state; /* the point it added last */
    short frame;
    SVECTOR pos;
    SVECTOR vel;
    short pad14;
    short wait; /* frames to its next turn */
} KujataTrail;

/* The scratchpad as a trail's turn uses it. */
typedef struct {
    SVECTOR v;
    SVECTOR rot;
    MATRIX m;
} KujataTurnPad;

/* The scratchpad as the morph from the bolt to the summon uses it. */
typedef struct {
    SVECTOR rot;
    VECTOR scale;
    MATRIX world;
    MATRIX turn;
} KujataMorphPad;

/* A puff of the flash, at (x, y) of the camera's space. */
typedef struct {
    short state, frame;
    short x, y;
    short pad8[6];
    short size;
} KujataPuff;

void kujata_morph_begin(void);
void kujata_normals_task(void);
void kujata_blast_ring_task(void);
void kujata_drops_clear(void);
void kujata_drop_add(SVECTOR *pos);
void kujata_stone_task(void);
void kujata_drops_task(void);
void kujata_pillar_flash_task(void);
void kujata_water_swell(int y);
void kujata_water_grid(void);
void kujata_shake_task(void);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);

/* A ring, a wave or the flash: a place and a turn. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR rot;
} KujataRing;

/* A face of the summon's model: its vertices, byte offsets into the model. */
typedef struct {
    short v[3];
    short pad6[5];
} KujataFace;

/* A drop of the rain (12 bytes, a ring of 160 at kujata_drops). */
typedef struct {
    short state, frame;
    SVECTOR pos;
} KujataDrop;

/* The scratchpad as the normals use it. */
typedef struct {
    VECTOR a, b, n;
} KujataNormalPad;

/* The scratchpad as a scaled part uses it. */
typedef struct {
    VECTOR scale;
    MATRIX m;
} KujataScalePad;

/* The scratchpad as the sparks off the summon use it. */
typedef struct {
    SVECTOR rot;
    MATRIX world;
    MATRIX turn;
} KujataTurnPad2;

void OuterProduct0(VECTOR *v0, VECTOR *v1, VECTOR *v2);

extern int kujata_summon_faces; /* the faces' offset in the summon's model */
extern unsigned char kujata_summon_model[]; /* the summon's model */
extern KujataNormalPad *kujata_normal_pad;
extern KujataMorphPad *kujata_summon_pad;
extern BattleDraw kujata_ring_draw; /* a ring of the blast */
extern KujataScalePad *kujata_ring_pad;
extern BattleDraw kujata_flash_draw; /* the flash */
extern BattleSpriteSet kujata_sparks; /* the sparks off the summon */
extern KujataTurnPad2 *kujata_sparks_pad;
extern BattleDraw kujata_wave_draw; /* the shock wave */
extern KujataScalePad *kujata_wave_pad;
extern BattleDraw kujata_ripple_draw; /* a small wave */
extern KujataScalePad *kujata_ripple_pad;
extern int kujata_drop_next; /* the drops' ring's next */
extern KujataDrop kujata_drops[160];

/* A stone hopping toward the summon: three hops, each a third shorter. */
typedef struct {
    short state; /* the hops made */
    short frame;
    SVECTOR pos;
    SVECTOR vel; /* its way, 0x1000 long */
    short height, speed;
} KujataStone;

/* The scratchpad as the drops use it. */
typedef struct {
    MATRIX m;
    long flag;
    BattleSpriteSet set;
} KujataDropPad;

/* The scratchpad as a stone's aim uses it. */
typedef struct {
    SVECTOR n;
    VECTOR v;
} KujataAimPad;

void RotMatrixY(long r, MATRIX *m);

extern unsigned char *kujata_drop_frames[16]; /* a drop's frames */
extern KujataDropPad *kujata_drop_pad;
extern BattleSpriteSet kujata_stone_sprites; /* a stone */
extern KujataAimPad *kujata_aim_pad;
extern BattleDraw kujata_pillar_draw, kujata_pillar_draw2; /* the pillar's layers */
extern MATRIX kujata_pillar_turn0, kujata_pillar_turn1, kujata_pillar_turn2; /* and their turns */
extern KujataScalePad *kujata_pillar_pad;
extern BattleDraw kujata_pillar_flash_draw; /* a flash round the pillar */
extern KujataScalePad *kujata_pillar_flash_pad;
extern int kujata_pillar_scale; /* the pillar's scale */

/* A target riding the water. */
typedef struct {
    short target, frame;
    short flags; /* its flags25 as it was */
    short y; /* its height as it was */
} KujataRider;

/* The camera's shake. */
typedef struct {
    short state, frame;
    short amp, in, hold, out;
} KujataShake;

/* A quad of the water: its corners and its packet in each of the two frames. */
typedef struct {
    SVECTOR *v[4];
    POLY_FT4 p[2];
} KujataCell;

/* The water's grid, in the scratch room kujata_water points at. */
typedef struct {
    SVECTOR v[33][16];
    KujataCell cells[32][16];
} KujataGrid;

/* The scratchpad as the water's drawing uses it. */
typedef struct {
    long otz, p, flag;
} KujataDepthPad;

/* Where the summon's blast lands. */
typedef struct {
    VECTOR v;
    long flag;
} KujataPointPad;

BattleHitRequest *battle_new_hit_request(int kind);
void battle_ease_start(int to, int n);
void battle_fade_in(int n);
void battle_fade_out(int n);
void battle_wait_flag(void);
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);

extern unsigned char D_800F8380; /* 8: the stage isn't drawn */
extern short D_800F5B74; /* the stage's fog */
extern short D_80153BBE[];
extern short kujata_script0[], kujata_script1[]; /* the two camera scripts */
extern KujataGrid *kujata_water;
extern BattleDraw kujata_glint_draw; /* a glint */
extern MATRIX kujata_reflect_base, kujata_reflect_mirror; /* the reflection's base and mirror */
extern RECT kujata_reflect_rect; /* the reflection's rectangle */
extern int kujata_water_buffer; /* which of the water's packets */
extern CVECTOR kujata_water_color; /* the water's colour */
extern KujataDepthPad *kujata_water_pad;
extern KujataAimPad *kujata_rider_pad;
extern BattleDraw kujata_dome_draw; /* the sky dome */
extern MATRIX kujata_dome_matrix;
extern MATRIX *kujata_dome_out;
extern CVECTOR kujata_fog0, kujata_fog1, kujata_fog2; /* the fog's colours */
extern SVECTOR kujata_blast_point; /* where the blast lands, on the summon */
extern KujataPointPad *kujata_blast_pad;
extern int kujata_targets; /* the targets */

extern unsigned char kujata_textures[]; /* the textures; their room is the morph's vertices once they are queued */
extern SVECTOR kujata_textures_8C0[];
extern BattleDraw kujata_morph_draw; /* the morph */
extern MATRIX kujata_morph_matrix;
extern int kujata_wave_count; /* the bolt's waves */
extern KujataTurnPad *kujata_turn_pad;
extern short kujata_bolt_side_uvs[2][3]; /* a bolt point's two sides' UVs */
extern KujataMorphPad *kujata_morph_pad;
extern BattleDraw kujata_puff_draw; /* a puff */
extern MATRIX kujata_puff_matrix;
extern int kujata_trail_angle; /* the trails' way round */
extern short kujata_unused_04B4[8];
/* The morph's: the summon's face normals (first the textures' room), the morph's other end, the bolt's vertices. */
extern SVECTOR *kujata_normals, *kujata_morph_to, *kujata_bolt_verts;
extern unsigned short *kujata_morph_uvs; /* the morph's UVs */
void kujata_begin(int targets, int attacker);
int kujata_ease(int x, int curve);
POLY_FT3 *kujata_draw_morph(BattleDraw *d, unsigned int *ot, int depth, POLY_FT3 *p, SVECTOR *from, SVECTOR *to,
                        unsigned short *uvs, short t, short fog, MATRIX *m, MATRIX *w);
POLY_FT3 *kujata_draw_flung(BattleDraw *d, unsigned int *ot, int depth, POLY_FT3 *p, SVECTOR *offs, unsigned short *uvs,
                        short scale, short fog, MATRIX *m, MATRIX *w);
POLY_FT3 *kujata_draw_shards(BattleDraw *d, unsigned int *ot, int depth, POLY_FT3 *p, SVECTOR *offs, short scale,
                        short fog, MATRIX *m, MATRIX *w);
unsigned int *kujata_draw_part(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p);

void *kujata_start(int targets, int attacker)
{
    kujata_begin(targets, attacker);
    return kujata_model;
}

/* A matrix at pos under the camera, scaled, pushed push units away from the eye; set as the GTE's. */
MATRIX *kujata_sprite_matrix(SVECTOR *pos, short scale, int push)
{
    VECTOR n;
    long flag;

    kujata_sprite_m.m[0][0] = kujata_sprite_m.m[1][1] = kujata_sprite_m.m[2][2] = scale;
    SetRotMatrix(&kujata_camera_m);
    SetTransMatrix(&kujata_camera_m);
    RotTrans(pos, (VECTOR *)kujata_sprite_m.t, &flag);
    if (push) {
        VectorNormal((VECTOR *)kujata_sprite_m.t, &n);
        kujata_sprite_m.t[0] += push * n.vx >> 12;
        kujata_sprite_m.t[1] += push * n.vy >> 12;
        kujata_sprite_m.t[2] += push * n.vz >> 12;
    }
    SetRotMatrix(&kujata_sprite_m);
    SetTransMatrix(&kujata_sprite_m);
    return &kujata_sprite_m;
}

/* The camera script's next value: a number, or (negative) one of its variables. */
int kujata_script_value(short **pc)
{
    int v = *(*pc)++;

    if (v < 0)
        v = kujata_script_vars[-v - 1];
    return v;
}

/* Eases x (0-0x1000) along a curve: its high byte how many times through a quarter sine (negative: from the other
 * end), its low byte how much of that to take over x itself. */
#ifdef NON_MATCHING
/* One register: the game takes 0x1000 - x from a0, this C from x's copy in s3 (as catastro_ease; a few forms tried). */
int kujata_ease(int x, int curve)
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
INCLUDE_ASM("asm/magic/kujata/nonmatchings/kujata", kujata_ease);
#endif
/* Runs the camera script: each step (a word: the op, 0x40 for the eye) sets up a move of one point, read until both
 * points have frames to go; then moves them a frame and sets the battle camera from them. */
void kujata_camera_task(void)
{
    KujataScript *t = (KujataScript *)&D_80162978[D_8015169C];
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
        kujata_camera_target.actor = kujata_camera_eye.actor = -1;
        kujata_camera_eye.frames = 0;
        kujata_camera_target.frames = 0;
        t->frame = 1;
    }
    while (!kujata_camera_eye.frames || !kujata_camera_target.frames) {
        op = *t->script++;
        if (op & 0x40) {
            kujata_camera_point = &kujata_camera_eye;
            kujata_camera_other = &kujata_camera_target;
        } else {
            kujata_camera_point = &kujata_camera_target;
            kujata_camera_other = &kujata_camera_eye;
        }
        kujata_camera_point->op = op & 0xFF3F;
        switch ((short)(op & 0xFF3F)) {
        case 1:
            kujata_camera_point->pos.vx = *t->script++;
            kujata_camera_point->pos.vy = *t->script++;
            kujata_camera_point->pos.vz = *t->script++;
            break;
        case 2:
            kujata_camera_point->frames = kujata_script_value(&t->script);
            kujata_camera_point->v.vx = (*t->script++ - kujata_camera_point->pos.vx) / kujata_camera_point->frames;
            kujata_camera_point->v.vy = (*t->script++ - kujata_camera_point->pos.vy) / kujata_camera_point->frames;
            kujata_camera_point->v.vz = (*t->script++ - kujata_camera_point->pos.vz) / kujata_camera_point->frames;
            break;
        case 3:
            d->vx = kujata_camera_other->pos.vx - kujata_camera_point->pos.vx;
            d->vy = kujata_camera_other->pos.vy - kujata_camera_point->pos.vy;
            d->vz = kujata_camera_other->pos.vz - kujata_camera_point->pos.vz;
            kujata_camera_point->t = SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz);
            kujata_camera_point->a = kujata_camera_point->pos;
            kujata_camera_point->frames = kujata_script_value(&t->script);
            d->vx = *t->script++;
            d->vy = *t->script++;
            d->vz = *t->script++;
            kujata_camera_point->v.vx = (d->vx - kujata_camera_point->pos.vx) / kujata_camera_point->frames;
            kujata_camera_point->v.vy = (d->vy - kujata_camera_point->pos.vy) / kujata_camera_point->frames;
            kujata_camera_point->v.vz = (d->vz - kujata_camera_point->pos.vz) / kujata_camera_point->frames;
            if (kujata_camera_other->op == 2) {
                p->vx = kujata_camera_other->pos.vx + kujata_camera_other->v.vx * kujata_camera_other->frames;
                p->vy = kujata_camera_other->pos.vy + kujata_camera_other->v.vy * kujata_camera_other->frames;
                p->vz = kujata_camera_other->pos.vz + kujata_camera_other->v.vz * kujata_camera_other->frames;
            } else {
                p->vx = kujata_camera_other->pos.vx;
                p->vy = kujata_camera_other->pos.vy;
                p->vz = kujata_camera_other->pos.vz;
            }
            d->vx -= p->vx;
            d->vy -= p->vy;
            d->vz -= p->vz;
            kujata_camera_point->dt = (SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz) - kujata_camera_point->t) /
                               kujata_camera_point->frames;
            break;
        case 4:
            kujata_camera_point->frames = kujata_script_value(&t->script);
            d->vx = *t->script++ - kujata_camera_point->pos.vx;
            d->vy = *t->script++ - kujata_camera_point->pos.vy;
            d->vz = *t->script++ - kujata_camera_point->pos.vz;
            kujata_camera_point->a.vx = (d->vx - kujata_camera_point->v.vx * kujata_camera_point->frames) * 2 /
                                  (kujata_camera_point->frames * kujata_camera_point->frames);
            kujata_camera_point->a.vy = (d->vy - kujata_camera_point->v.vy * kujata_camera_point->frames) * 2 /
                                  (kujata_camera_point->frames * kujata_camera_point->frames);
            kujata_camera_point->a.vz = (d->vz - kujata_camera_point->v.vz * kujata_camera_point->frames) * 2 /
                                  (kujata_camera_point->frames * kujata_camera_point->frames);
            break;
        case 5:
            kujata_camera_point->frames = kujata_script_value(&t->script);
            kujata_camera_point->curve = *t->script++;
            kujata_camera_point->t = 0;
            kujata_camera_point->a.vx = kujata_camera_point->pos.vx;
            kujata_camera_point->a.vy = kujata_camera_point->pos.vy;
            kujata_camera_point->a.vz = kujata_camera_point->pos.vz;
            kujata_camera_point->dt = 0x1000 / kujata_camera_point->frames;
            kujata_camera_point->v.vx = *t->script++ - kujata_camera_point->pos.vx;
            kujata_camera_point->v.vy = *t->script++ - kujata_camera_point->pos.vy;
            kujata_camera_point->v.vz = *t->script++ - kujata_camera_point->pos.vz;
            break;
        case 6:
            if (!(kujata_camera_point->actor = *t->script++))
                kujata_camera_point->actor = t->actor;
            kujata_camera_point->bone = *t->script++;
            break;
        case 7:
            kujata_camera_point->actor = -1;
            break;
        case 0:
        case 9:
            kujata_camera_point->frames = kujata_script_value(&t->script);
            break;
        case 8:
            D_80162084 = *t->script++;
            break;
        default:
            t->state = -1;
            return;
        }
    }
    kujata_camera_point = &kujata_camera_eye;
    kujata_camera_other = &kujata_camera_target;
    for (i = 0; i < 2; i++) {
        switch (kujata_camera_point->op) {
        case 4:
            kujata_camera_point->v.vx += kujata_camera_point->a.vx;
            kujata_camera_point->v.vy += kujata_camera_point->a.vy;
            kujata_camera_point->v.vz += kujata_camera_point->a.vz;
        case 2:
            kujata_camera_point->pos.vx += kujata_camera_point->v.vx;
            kujata_camera_point->pos.vy += kujata_camera_point->v.vy;
            kujata_camera_point->pos.vz += kujata_camera_point->v.vz;
            break;
        case 3:
            kujata_camera_point->a.vx += kujata_camera_point->v.vx;
            kujata_camera_point->a.vy += kujata_camera_point->v.vy;
            kujata_camera_point->a.vz += kujata_camera_point->v.vz;
            kujata_camera_point->t += kujata_camera_point->dt;
            v->vx = kujata_camera_other->pos.vx - kujata_camera_point->a.vx;
            v->vy = kujata_camera_other->pos.vy - kujata_camera_point->a.vy;
            v->vz = kujata_camera_other->pos.vz - kujata_camera_point->a.vz;
            VectorNormalS(v, d);
            kujata_camera_point->pos.vx = kujata_camera_other->pos.vx - (d->vx * kujata_camera_point->t >> 12);
            kujata_camera_point->pos.vy = kujata_camera_other->pos.vy - (d->vy * kujata_camera_point->t >> 12);
            kujata_camera_point->pos.vz = kujata_camera_other->pos.vz - (d->vz * kujata_camera_point->t >> 12);
            break;
        case 5:
            s = kujata_ease(kujata_camera_point->t += kujata_camera_point->dt, kujata_camera_point->curve);
            kujata_camera_point->pos.vx = kujata_camera_point->a.vx + (kujata_camera_point->v.vx * s >> 12);
            kujata_camera_point->pos.vy = kujata_camera_point->a.vy + (kujata_camera_point->v.vy * s >> 12);
            kujata_camera_point->pos.vz = kujata_camera_point->a.vz + (kujata_camera_point->v.vz * s >> 12);
            break;
        case 0:
        case 1:
            break;
        }
        kujata_camera_point->frames--;
        kujata_camera_point = &kujata_camera_target;
        kujata_camera_other = &kujata_camera_eye;
    }
place:
    if (t->m) {
        if (kujata_camera_eye.op != 9) {
            SetRotMatrix(t->m);
            SetTransMatrix(t->m);
            if (kujata_camera_eye.actor == -1) {
                RotTrans(&kujata_camera_eye.pos, v, &flag);
                D_80158D00.x = v->vx;
                D_80158D00.y = v->vy;
                D_80158D00.z = v->vz;
            } else {
                ApplyRotMatrix(&kujata_camera_eye.pos, v);
                if (kujata_camera_eye.bone != -1) {
                    battle_bone_position(kujata_camera_eye.actor, kujata_camera_eye.bone, d);
                } else {
                    d->vx = D_801518E4[kujata_camera_eye.actor].node.pos.vx;
                    d->vy = D_801518E4[kujata_camera_eye.actor].node.pos.vy;
                    d->vz = D_801518E4[kujata_camera_eye.actor].node.pos.vz;
                }
                D_80158D00.x = v->vx + d->vx;
                D_80158D00.y = v->vy + d->vy;
                D_80158D00.z = v->vz + d->vz;
                SetRotMatrix(t->m);
                SetTransMatrix(t->m);
            }
        }
        if (kujata_camera_target.op == 9)
            return;
        if (kujata_camera_target.actor == -1) {
            RotTrans(&kujata_camera_target.pos, v, &flag);
            D_801031E8.x = v->vx;
            D_801031E8.y = v->vy;
            D_801031E8.z = v->vz;
        } else {
            ApplyRotMatrix(&kujata_camera_target.pos, v);
            if (kujata_camera_target.bone != -1) {
                battle_bone_position(kujata_camera_target.actor, kujata_camera_target.bone, d);
            } else {
                d->vx = D_801518E4[kujata_camera_target.actor].node.pos.vx;
                d->vy = D_801518E4[kujata_camera_target.actor].node.pos.vy;
                d->vz = D_801518E4[kujata_camera_target.actor].node.pos.vz;
            }
            D_801031E8.x = v->vx + d->vx;
            D_801031E8.y = v->vy + d->vy;
            D_801031E8.z = v->vz + d->vz;
        }
    } else {
        if (kujata_camera_eye.op != 9)
            *(SVECTOR *)&D_80158D00 = kujata_camera_eye.pos;
        if (kujata_camera_target.op != 9)
            *(SVECTOR *)&D_801031E8 = kujata_camera_target.pos;
    }
}

void kujata_camera_start(short *script, MATRIX *m, int actor)
{
    KujataScript *t = (KujataScript *)&D_80162978[battle_task_start(kujata_camera_task)];

    t->script = script;
    t->m = m;
    t->actor = actor;
}

#ifdef NON_MATCHING
/* Registers: the same code, but the game keeps fog and m in other spill slots and its pointers in other registers (frame 0xA8, this C 0xB8). */
/* Draws d's model under m, each triangle turned about its middle by w and placed between from and its middle moved by
 * to (t of the way, 0x1000 all of it): a grey triangle on page 0x2C with uvs' UVs, shaded towards the fog by fog, and
 * with fog the model's own triangle over it, shaded by the rest. */
POLY_FT3 *kujata_draw_morph(BattleDraw *d, unsigned int *ot, int depth, POLY_FT3 *p, SVECTOR *from, SVECTOR *to,
                        unsigned short *uvs, short t, short fog, MATRIX *m, MATRIX *w)
{
    KujataTriPad *pad;
    MATRIX *s;
    long flag, otz;
    unsigned int c;
    unsigned char *verts;
    short *poly;
    KujataTri *tri;
    SVECTOR *a, *b, *v;
    unsigned int *o;
    unsigned short tpage;
    int n, i;

    SetFarColor(0, 0, 0);
    pad = (KujataTriPad *)0x1F800300;
    s = (MATRIX *)0x1F800328;
    verts = (unsigned char *)d->model + 4;
    poly = (short *)(verts + *(int *)d->model);
    n = *poly++;
    tpage = (*poly++ & 0x19F) | d->tpage;
    tri = (KujataTri *)poly;
    a = (SVECTOR *)(verts + tri->v[0]);
    b = (SVECTOR *)(verts + tri->v[1]);
    v = (SVECTOR *)(verts + tri->v[2]);
    for (i = 0; i < n; i++, tri++, uvs += 3) {
        pad->mid.vx = (a->vx + b->vx + v->vx) / 3;
        pad->mid.vy = (a->vy + b->vy + v->vy) / 3;
        pad->mid.vz = (a->vz + b->vz + v->vz) / 3;
        pad->v[0].vx = a->vx - pad->mid.vx;
        pad->v[0].vy = a->vy - pad->mid.vy;
        pad->v[0].vz = a->vz - pad->mid.vz;
        pad->v[1].vx = b->vx - pad->mid.vx;
        pad->v[1].vy = b->vy - pad->mid.vy;
        pad->v[1].vz = b->vz - pad->mid.vz;
        pad->v[2].vx = v->vx - pad->mid.vx;
        pad->v[2].vy = v->vy - pad->mid.vy;
        pad->v[2].vz = v->vz - pad->mid.vz;
        w->t[0] = ((pad->mid.vx + to->vx) * t + from->vx * (0x1000 - t)) >> 12;
        w->t[1] = ((pad->mid.vy + to->vy) * t + from->vy * (0x1000 - t)) >> 12;
        w->t[2] = ((pad->mid.vz + to->vz) * t + from->vz * (0x1000 - t)) >> 12;
        to++;
        from++;
        gte_CompMatrix(m, w, s);
        gte_SetRotMatrix(s);
        gte_SetTransMatrix(s);
        gte_ldv3(&pad->v[0], &pad->v[1], &pad->v[2]);
        gte_rtpt();
        a = (SVECTOR *)(verts + tri[1].v[0]);
        v = (SVECTOR *)(verts + tri[1].v[2]);
        b = (SVECTOR *)(verts + tri[1].v[1]);
        gte_stflg(&flag);
        if (flag & 0x60000)
            continue;
        gte_avsz3();
        p->tag = 0x7000000;
        gte_stotz(&otz);
        o = &ot[otz >> (14 - depth)];
        p->tag = (p->tag & 0xFF000000) | (*o & 0xFFFFFF);
        *o = (*o & 0xFF000000) | ((unsigned int)p & 0xFFFFFF);
        gte_stsxy3(&p->x0, &p->x1, &p->x2);
        p->tpage = 0x2C;
        c = 0x808080;
        gte_ldrgb(&c);
        gte_lddp(fog);
        gte_dpcs();
        gte_strgb(&c);
        *(unsigned int *)&p->r0 = c | 0x26000000;
        *(unsigned int *)&p->u0 = uvs[0] | 0x78080000;
        *(unsigned short *)&p->u1 = uvs[1];
        *(unsigned short *)&p->u2 = uvs[2];
        p++;
        if (!fog)
            continue;
        p->tag = 0x7000000;
        o = &ot[otz >> (14 - depth)];
        p->tag = (p->tag & 0xFF000000) | (*o & 0xFFFFFF);
        *o = (*o & 0xFF000000) | ((unsigned int)p & 0xFFFFFF);
        gte_stsxy3(&p->x0, &p->x1, &p->x2);
        p->tpage = tpage;
        c = tri->grey | tri->grey << 8 | tri->grey << 16;
        gte_ldrgb(&c);
        gte_lddp(0x1000 - fog);
        gte_dpcs();
        gte_strgb(&c);
        *(unsigned int *)&p->r0 = c | 0x26000000;
        *(unsigned int *)&p->u0 = tri->uv0;
        *(unsigned short *)&p->u1 = tri->uv1;
        *(unsigned short *)&p->u2 = tri->uv2;
        p++;
    }
    return p;
}
#else
INCLUDE_ASM("asm/magic/kujata/nonmatchings/kujata", kujata_draw_morph);
#endif


#ifdef NON_MATCHING
/* Registers: the same code, but the game spills and allocates its values differently (two more instructions here). */
/* Draws d's model under m, each triangle turned about its middle by w and moved by its offset (offs, scaled): the
 * model's own triangle shaded towards the fog by fog, and with fog a grey one on page 0x2C with uvs' UVs over it,
 * shaded by the rest. */
POLY_FT3 *kujata_draw_flung(BattleDraw *d, unsigned int *ot, int depth, POLY_FT3 *p, SVECTOR *offs, unsigned short *uvs,
                        short scale, short fog, MATRIX *m, MATRIX *w)
{
    KujataTriPad *pad;
    MATRIX *s;
    long flag, otz;
    unsigned int c;
    unsigned char *verts;
    short *poly;
    KujataTri *tri;
    SVECTOR *a, *b, *v;
    unsigned int *o;
    unsigned short tpage;
    int n, i;

    SetFarColor(0, 0, 0);
    pad = (KujataTriPad *)0x1F800300;
    s = (MATRIX *)0x1F800328;
    verts = (unsigned char *)d->model + 4;
    poly = (short *)(verts + *(int *)d->model);
    n = *poly++;
    tpage = (*poly++ & 0x19F) | d->tpage;
    tri = (KujataTri *)poly;
    a = (SVECTOR *)(verts + tri->v[0]);
    b = (SVECTOR *)(verts + tri->v[1]);
    v = (SVECTOR *)(verts + tri->v[2]);
    for (i = 0; i < n; i++, tri++, uvs += 3) {
        pad->mid.vx = (a->vx + b->vx + v->vx) / 3;
        pad->mid.vy = (a->vy + b->vy + v->vy) / 3;
        pad->mid.vz = (a->vz + b->vz + v->vz) / 3;
        pad->v[0].vx = a->vx - pad->mid.vx;
        pad->v[0].vy = a->vy - pad->mid.vy;
        pad->v[0].vz = a->vz - pad->mid.vz;
        pad->v[1].vx = b->vx - pad->mid.vx;
        pad->v[1].vy = b->vy - pad->mid.vy;
        pad->v[1].vz = b->vz - pad->mid.vz;
        pad->v[2].vx = v->vx - pad->mid.vx;
        pad->v[2].vy = v->vy - pad->mid.vy;
        pad->v[2].vz = v->vz - pad->mid.vz;
        w->t[0] = pad->mid.vx + (offs->vx * scale >> 12);
        w->t[1] = pad->mid.vy + (offs->vy * scale >> 12);
        w->t[2] = pad->mid.vz + (offs->vz * scale >> 12);
        offs++;
        gte_CompMatrix(m, w, s);
        gte_SetRotMatrix(s);
        gte_SetTransMatrix(s);
        gte_ldv3(&pad->v[0], &pad->v[1], &pad->v[2]);
        gte_rtpt();
        a = (SVECTOR *)(verts + tri[1].v[0]);
        v = (SVECTOR *)(verts + tri[1].v[2]);
        b = (SVECTOR *)(verts + tri[1].v[1]);
        gte_stflg(&flag);
        if (flag & 0x60000)
            continue;
        gte_avsz3();
        p->tag = 0x7000000;
        gte_stotz(&otz);
        o = &ot[otz >> (14 - depth)];
        p->tag = (p->tag & 0xFF000000) | (*o & 0xFFFFFF);
        *o = (*o & 0xFF000000) | ((unsigned int)p & 0xFFFFFF);
        gte_stsxy3(&p->x0, &p->x1, &p->x2);
        p->tpage = tpage;
        c = tri->grey | tri->grey << 8 | tri->grey << 16;
        gte_ldrgb(&c);
        gte_lddp(fog);
        gte_dpcs();
        gte_strgb(&c);
        *(unsigned int *)&p->r0 = c | 0x26000000;
        *(unsigned int *)&p->u0 = tri->uv0;
        *(unsigned short *)&p->u1 = tri->uv1;
        *(unsigned short *)&p->u2 = tri->uv2;
        p++;
        if (!fog)
            continue;
        p->tag = 0x7000000;
        o = &ot[otz >> (14 - depth)];
        p->tag = (p->tag & 0xFF000000) | (*o & 0xFFFFFF);
        *o = (*o & 0xFF000000) | ((unsigned int)p & 0xFFFFFF);
        gte_stsxy3(&p->x0, &p->x1, &p->x2);
        p->tpage = 0x2C;
        c = 0x808080;
        gte_ldrgb(&c);
        gte_lddp(0x1000 - fog);
        gte_dpcs();
        gte_strgb(&c);
        *(unsigned int *)&p->r0 = c | 0x26000000;
        *(unsigned int *)&p->u0 = uvs[0] | 0x78080000;
        *(unsigned short *)&p->u1 = uvs[1];
        *(unsigned short *)&p->u2 = uvs[2];
        p++;
    }
    return p;
}
#else
INCLUDE_ASM("asm/magic/kujata/nonmatchings/kujata", kujata_draw_flung);
#endif


#ifdef NON_MATCHING
/* Registers: the same code, but the game keeps scale in s6 (later the triangle pointer), this C spills it (frame 0x98 vs 0xA0). */
/* Draws d's model (flat textured triangles) under m, each triangle turned about its middle by w and moved by its
 * offset (offs, scaled), shaded towards the fog by fog; with fog, every other triangle also throws a sprite. */
POLY_FT3 *kujata_draw_shards(BattleDraw *d, unsigned int *ot, int depth, POLY_FT3 *p, SVECTOR *offs, short scale,
                        short fog, MATRIX *m, MATRIX *w)
{
    KujataTriPad *pad;
    MATRIX *s;
    long flag, otz;
    unsigned int c;
    unsigned char *verts;
    short *poly;
    KujataTri *tri;
    SVECTOR *a, *b, *v;
    unsigned int *o;
    unsigned short tpage;
    int n, i;

    SetFarColor(0, 0, 0);
    pad = (KujataTriPad *)0x1F800300;
    s = (MATRIX *)0x1F800328;
    verts = (unsigned char *)d->model + 4;
    poly = (short *)(verts + *(int *)d->model);
    n = *poly++;
    tpage = (*poly++ & 0x19F) | d->tpage;
    tri = (KujataTri *)poly;
    a = (SVECTOR *)(verts + tri->v[0]);
    b = (SVECTOR *)(verts + tri->v[1]);
    v = (SVECTOR *)(verts + tri->v[2]);
    for (i = 0; i < n; i++, tri++) {
        pad->mid.vx = (a->vx + b->vx + v->vx) / 3;
        pad->mid.vy = (a->vy + b->vy + v->vy) / 3;
        pad->mid.vz = (a->vz + b->vz + v->vz) / 3;
        pad->v[0].vx = a->vx - pad->mid.vx;
        pad->v[0].vy = a->vy - pad->mid.vy;
        pad->v[0].vz = a->vz - pad->mid.vz;
        pad->v[1].vx = b->vx - pad->mid.vx;
        pad->v[1].vy = b->vy - pad->mid.vy;
        pad->v[1].vz = b->vz - pad->mid.vz;
        pad->v[2].vx = v->vx - pad->mid.vx;
        pad->v[2].vy = v->vy - pad->mid.vy;
        pad->v[2].vz = v->vz - pad->mid.vz;
        w->t[0] = pad->mid.vx + (offs->vx * scale >> 12);
        w->t[1] = pad->mid.vy + (offs->vy * scale >> 12);
        w->t[2] = pad->mid.vz + (offs->vz * scale >> 12);
        offs++;
        gte_CompMatrix(m, w, s);
        gte_SetRotMatrix(s);
        gte_SetTransMatrix(s);
        gte_ldv3(&pad->v[0], &pad->v[1], &pad->v[2]);
        gte_rtpt();
        a = (SVECTOR *)(verts + tri[1].v[0]);
        v = (SVECTOR *)(verts + tri[1].v[2]);
        b = (SVECTOR *)(verts + tri[1].v[1]);
        gte_stflg(&flag);
        if (flag & 0x60000)
            continue;
        gte_avsz3();
        p->tag = 0x7000000;
        gte_stotz(&otz);
        o = &ot[otz >> (14 - depth)];
        p->tag = (p->tag & 0xFF000000) | (*o & 0xFFFFFF);
        *o = (*o & 0xFF000000) | ((unsigned int)p & 0xFFFFFF);
        gte_stsxy3(&p->x0, &p->x1, &p->x2);
        p->tpage = tpage;
        c = tri->grey | tri->grey << 8 | tri->grey << 16;
        gte_ldrgb(&c);
        gte_lddp(fog);
        gte_dpcs();
        gte_strgb(&c);
        *(unsigned int *)&p->r0 = c | 0x26000000;
        *(unsigned int *)&p->u0 = tri->uv0;
        *(unsigned short *)&p->u1 = tri->uv1;
        *(unsigned short *)&p->u2 = tri->uv2;
        p++;
        if (fog && !(i & 1)) {
            s->m[0][0] = s->m[1][1] = s->m[2][2] = fog * 2;
            s->m[0][1] = s->m[0][2] = s->m[1][0] = s->m[1][2] = s->m[2][0] = s->m[2][1] = 0;
            SetRotMatrix(s);
            p = (POLY_FT3 *)battle_draw_sprite_set(&kujata_shard_set, D_801517C0->ot, 12, (POLY_FT4 *)p);
        }
    }
    return p;
}
#else
INCLUDE_ASM("asm/magic/kujata/nonmatchings/kujata", kujata_draw_shards);
#endif


/* Draws a sprite at the middle of each triangle of d's model, moved by its offset (offs, two a triangle) and scaled,
 * under m: the model breaking up into sparks. */
POLY_FT4 *kujata_draw_tri_sprites(BattleDraw *d, unsigned int *ot, int depth, POLY_FT4 *p, SVECTOR *offs, short scale, MATRIX *m,
                        MATRIX *w, BattleSpriteSet *set)
{
    KujataTriPad *pad = (KujataTriPad *)0x1F800300;
    MATRIX *s = (MATRIX *)0x1F800328;
    unsigned char *verts = (unsigned char *)d->model + 4;
    short *tri = (short *)(verts + *(int *)d->model);
    int n, i;
    SVECTOR *a, *b, *c;

    n = *tri++;
    tri++;
    for (i = 0; i < n; i += 2) {
        a = (SVECTOR *)(verts + tri[0]);
        b = (SVECTOR *)(verts + tri[1]);
        c = (SVECTOR *)(verts + tri[2]);
        pad->mid.vx = (a->vx + b->vx + c->vx) / 3;
        pad->mid.vy = (a->vy + b->vy + c->vy) / 3;
        pad->mid.vz = (a->vz + b->vz + c->vz) / 3;
        pad->v[0].vx = a->vx - pad->mid.vx;
        pad->v[0].vy = a->vy - pad->mid.vy;
        pad->v[0].vz = a->vz - pad->mid.vz;
        pad->v[1].vx = b->vx - pad->mid.vx;
        pad->v[1].vy = b->vy - pad->mid.vy;
        pad->v[1].vz = b->vz - pad->mid.vz;
        pad->v[2].vx = c->vx - pad->mid.vx;
        pad->v[2].vy = c->vy - pad->mid.vy;
        pad->v[2].vz = c->vz - pad->mid.vz;
        w->t[0] = (pad->mid.vx + offs->vx) * scale >> 12;
        w->t[1] = (pad->mid.vy + offs->vy) * scale >> 12;
        w->t[2] = (pad->mid.vz + offs->vz) * scale >> 12;
        offs += 2;
        gte_CompMatrix(m, w, s);
        s->m[0][0] = s->m[1][1] = s->m[2][2] = 0x2000;
        s->m[0][1] = s->m[0][2] = s->m[1][0] = s->m[1][2] = s->m[2][0] = s->m[2][1] = 0;
        gte_SetRotMatrix(s);
        gte_SetTransMatrix(s);
        tri += 16;
        p = battle_draw_sprite_set(set, D_801517C0->ot, 12, p);
    }
    return p;
}


#ifdef NON_MATCHING
/* Registers: the game keeps p in a3 and the vertex pointers in s1, s0, a2; the quads' 0x2C000000 is not hoisted there, and the quads' colour store is scheduled later (alex_draw_part's code, closer here). */
/* Draws a model part (BattleDraw, as battle_draw_part takes it) into ot, each polygon at its average depth >> (14 -
 * depth): its textured triangles and quads, then its gouraud triangles and quads. */
unsigned int *kujata_draw_part(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p)
{
    long flag, opz, otz;
    unsigned int c;
    unsigned char *verts;
    union {
        short *s;
        KujataFT3 *ft3;
        KujataFT4 *ft4;
        KujataG3 *g3;
        KujataG4 *g4;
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
            if (((KujataDraw *)d)->shade) {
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
            if (((KujataDraw *)d)->shade) {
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
        if (((KujataDraw *)d)->shade) {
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
        if (((KujataDraw *)d)->shade) {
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
INCLUDE_ASM("asm/magic/kujata/nonmatchings/kujata", kujata_draw_part);
#endif


/* Draws the stage again, under m and turned, into the rectangle r of the frame not shown, over a dark disc. */
void kujata_draw_reflection(MATRIX *m, RECT *r)
{
    MATRIX w;
    SVECTOR v0, v1, v2;
    long ofx, ofy, p, flag;
    POLY_FT3 *pk;
    int i;

    func_80044AC0(&kujata_reflect_env, &D_800FAFF4[D_800F8368 ^ 1].draw);
    AddPrim(&D_801517C0->tail[5], &kujata_reflect_env);
    ReadGeomOffset(&ofx, &ofy);
    SetGeomOffset(r->w / 2, r->h / 2);
    if (!kujata_turn.vy)
        kujata_reflect_m.t[2] = kujata_place.t[2] - 5000;
    else
        kujata_reflect_m.t[2] = kujata_place.t[2] + 5000;
    CompMatrix(m, &kujata_reflect_m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    pk = D_80163C74;
    v0.vy = v0.vx = v0.vz = 0;
    v1.vy = v2.vy = 0;
    for (i = 0; i < 16; i++) {
        v1.vx = (unsigned)(rsin(i << 8) * 225) >> 10;
        v1.vz = (unsigned)(rcos(i << 8) * 225) >> 10;
        v2.vx = (unsigned)(rsin(256 + (i << 8)) * 225) >> 10;
        v2.vz = (unsigned)(rcos(256 + (i << 8)) * 225) >> 10;
        RotTransPers3(&v0, &v1, &v2, (long *)&pk->x0, (long *)&pk->x1, (long *)&pk->x2, &p, &flag);
        pk->tag = 0x7000000;
        *(unsigned int *)&pk->r0 = 0x26000000;
        *(short *)&pk->u0 = *(short *)&pk->u1 = *(short *)&pk->u2 = -0xC81;
        pk->tpage = 0x130;
        AddPrim(&D_801517C0->tail[5], pk);
        pk++;
    }
    D_80163C74 = pk;
    battle_add_draw_mode(&D_801517C0->tail[5], 0x20);
    D_80163C74 = kujata_draw_part(&kujata_reflect_draw, &D_801517C0->tail[5], 0, D_80163C74);
    battle_add_draw_mode(&D_801517C0->tail[5], 0x40);
    SetRotMatrix(m);
    SetTransMatrix(m);
    kujata_stage_draw.model = D_8016209C;
    D_80163C74 = kujata_draw_part(&kujata_stage_draw, &D_801517C0->tail[5], 0, D_80163C74);
    SetGeomOffset(ofx, ofy);
    kujata_reflect_tile.w = r->w;
    kujata_reflect_tile.h = r->h;
    AddPrim(&D_801517C0->tail[5], &kujata_reflect_tile);
    func_80044978(&kujata_reflect_area, r);
    AddPrim(&D_801517C0->tail[5], &kujata_reflect_area);
    kujata_reflect_origin[0] = r->x;
    kujata_reflect_origin[1] = r->y;
    func_800449FC(&kujata_reflect_offset, kujata_reflect_origin);
    AddPrim(&D_801517C0->tail[5], &kujata_reflect_offset);
}

/* Fades the fog to the other colour. */
void kujata_fog_task(void)
{
    KujataFade *t = (KujataFade *)&D_80162978[D_8015169C];
    CVECTOR c;

    if (D_80062D98)
        return;
    t->t += t->dt;
    if (t->t >= 0x1000) {
        t->t = 0x1000;
        t->state = -1;
    }
    SetFarColor(t->to.r, t->to.g, t->to.b);
    DpqColor(&t->from, t->t, &c);
    D_800F5B70.r = c.r;
    D_800F5B70.g = c.g;
    D_800F5B70.b = c.b;
}

void kujata_fog_fade(CVECTOR *to, int frames)
{
    KujataFade *t = (KujataFade *)&D_80162978[battle_task_start(kujata_fog_task)];
    int dt = 0x1000 / frames;

    t->from.r = D_800F5B70.r;
    t->from.g = D_800F5B70.g;
    t->from.b = D_800F5B70.b;
    t->to = *to;
    t->t = 0;
    t->dt = dt;
}

/* A spark: one run of its frames. */
void kujata_spark_task(void)
{
    KujataSpark *t = (KujataSpark *)&D_80162978[D_8015169C];

    kujata_sprite_matrix(&t->pos, t->size, -1000);
    kujata_spark_set.frame = t->frame | 0x8000;
    D_80163C74 = battle_draw_sprite_set(&kujata_spark_set, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= kujata_spark_sprites[4])
        t->state = -1;
}

/* Draws the bolt: each point's quad from its parent's; a point with sparks throws one off every 3 frames. */
void kujata_bolt_draw(void)
{
    SVECTOR pts[150];
    KujataQuad *p = D_80163C74;
    KujataBolt *e;
    SVECTOR *q;
    KujataSpark *n;
    int i, k;

    SetRotMatrix(&kujata_camera_m);
    SetTransMatrix(&kujata_camera_m);
    e = kujata_bolt;
    for (i = 0; i < kujata_bolt_count; e++, i++) {
        pts[i].vx = e->x + (rsin(e->a) * e->radius >> 12) + (rsin(e->b) * e->radius >> 12);
        pts[i].vy = e->y;
        pts[i].vz = e->z + (rcos(e->a) * e->radius >> 12) + (rcos(e->b) * e->radius >> 12);
        if (e->parent) {
            q = &pts[e->parent];
            kujata_bolt_pad->v[0].vx = q->vx - e->width / 2;
            kujata_bolt_pad->v[1].vx = kujata_bolt_pad->v[0].vx + e->width;
            kujata_bolt_pad->v[0].vy = kujata_bolt_pad->v[1].vy = q->vy;
            kujata_bolt_pad->v[0].vz = kujata_bolt_pad->v[1].vz = q->vz;
            kujata_bolt_pad->v[2].vx = pts[i].vx - e->width / 2;
            kujata_bolt_pad->v[3].vx = kujata_bolt_pad->v[2].vx + e->width;
            kujata_bolt_pad->v[2].vy = kujata_bolt_pad->v[3].vy = pts[i].vy;
            kujata_bolt_pad->v[2].vz = kujata_bolt_pad->v[3].vz = pts[i].vz;
            kujata_bolt_pad->otz = RotAverage4(&kujata_bolt_pad->v[0], &kujata_bolt_pad->v[1], &kujata_bolt_pad->v[2], &kujata_bolt_pad->v[3],
                                          (long *)&p->x0, (long *)&p->x1, (long *)&p->x2, (long *)&p->x3,
                                          &kujata_bolt_pad->p, &kujata_bolt_pad->flag);
            if (!(kujata_bolt_pad->flag & 0x60000)) {
                k = e->kind;
                p->tag = 0x9000000;
                p->rgbc = 0x2E808080;
                p->uv0 = kujata_bolt_uvs[k].uv[0] | 0x78080000;
                p->uv1 = kujata_bolt_uvs[k].uv[1] | 0x2C0000;
                p->uv2 = kujata_bolt_uvs[k].uv[2];
                p->uv3 = kujata_bolt_uvs[k].uv[3];
                AddPrim(&D_801517C0->ot[kujata_bolt_pad->otz >> 2], p);
                p++;
            }
        }
        if (e->sparks && !D_80062D98) {
            if (!((e->sparks & 0x7F) % 3)) {
                n = (KujataSpark *)&D_80162978[battle_task_start(kujata_spark_task)];
                n->pos.vx = (kujata_bolt_pad->v[2].vx + kujata_bolt_pad->v[3].vx) / 2;
                n->pos.vy = kujata_bolt_pad->v[2].vy;
                n->pos.vz = kujata_bolt_pad->v[2].vz;
                n->size = rand() % 4096 + 0x6000;
            }
            e->sparks = (e->sparks + 1) | 0x80;
        }
    }
    D_80163C74 = p;
}

/* Moves the bolt's points along their waves, the last first; a point with a parent follows it. */
void kujata_bolt_move(void)
{
    KujataBolt *e = &kujata_bolt[kujata_bolt_count];
    KujataBolt *up;
    KujataWave *w;
    int i;

    for (i = 0; i < kujata_bolt_count; i++) {
        e--;
        if (!e->parent) {
            w = &kujata_bolt_waves[e->wave];
            w->a += rand() % 512 - 256;
            w->b += rand() % 512 - 256;
            w->radius_speed += rand() % 512 - 256;
            w->radius += rsin(w->radius_speed) * 256 >> 12;
            w->width_speed += rand() % 32 - 16;
            w->width += rsin(w->width_speed) * 256 >> 12;
            e->kind = rand() & 0xF;
            e->a += rsin(w->a) * 256 >> 12;
            e->b += rsin(w->b) * 256 >> 12;
            e->radius = (rsin(w->radius) * 250 >> 12) + 250;
            e->width = (rsin(w->width) * 150 >> 12) + 1350;
        } else {
            up = &kujata_bolt[e->parent];
            e->a = up->a;
            e->b = up->b;
            e->radius = up->radius + 100;
            e->width = up->width;
            e->kind = (e->kind & 0x10) | (up->kind & 0xF);
        }
    }
}

void kujata_trail_task(void)
{
    KujataTrail *t = (KujataTrail *)&D_80162978[D_8015169C];
    KujataBolt *e;
    KujataWave *w;
    int i, n, k;

    if (D_80062D98)
        return;
    e = &kujata_bolt[kujata_bolt_count];
    if (!t->frame) {
        e->parent = 0;
        e->kind = (rand() & 0xF) + 0x10;
        e->wave = kujata_wave_count;
        e->x = t->pos.vx;
        e->y = t->pos.vy;
        e->z = t->pos.vz;
        e->a = e->b = 0;
        e->radius = rand() % 500;
        e->width = rand() % 300 + 1200;
        e->sparks = 0;
        k = kujata_bolt_count++;
        w = &kujata_bolt_waves[kujata_wave_count++];
        w->a = w->b = 0;
        w->radius_speed = 0;
        w->width_speed = 0;
        t->state = k;
        e++;
    }
    for (i = 0; i < 2; e++, i++) {
        t->pos.vx += t->vel.vx;
        t->pos.vy += t->vel.vy;
        t->pos.vz += t->vel.vz;
        t->vel.vx = t->vel.vx * 7 >> 3;
        t->vel.vz = t->vel.vz * 7 >> 3;
        e->parent = t->state;
        e->kind = (rand() & 0xF) | 0x10;
        e->x = t->pos.vx;
        e->y = t->pos.vy;
        e->z = t->pos.vz;
        e->a = e->b = 0;
        e->radius = rand() % 500;
        e->width = rand() % 300 + 1200;
        e->sparks = 0;
        kujata_bolt[t->state].kind &= 0xF;
        t->state = kujata_bolt_count++;
        if (++t->frame >= 14) {
            t->state = -1;
            return;
        }
        if (!--t->wait) {
            if (t->frame == 10) {
                e->kind &= 0xF;
                e->sparks = 0x80;
            }
            n = rand() % (14 - t->frame) + 1;
            for (i = 0; i < n + 1; i++) /* the game reuses the frame's count: a turn ends the frame */
                t->state = kujata_bolt[t->state].parent;
            t->pos.vx = kujata_bolt[t->state].x;
            t->pos.vy = kujata_bolt[t->state].y;
            t->pos.vz = kujata_bolt[t->state].z;
            kujata_turn_pad->v.vx = t->pos.vx - kujata_bolt[kujata_bolt[t->state].parent].x;
            kujata_turn_pad->v.vy = t->pos.vy - kujata_bolt[kujata_bolt[t->state].parent].y;
            kujata_turn_pad->v.vz = t->pos.vz - kujata_bolt[kujata_bolt[t->state].parent].z;
            kujata_turn_pad->rot.vx = 0;
            kujata_turn_pad->rot.vy = 0;
            kujata_turn_pad->rot.vz = rand() % 384 + 128;
            if (kujata_turn_pad->v.vx < 0)
                kujata_turn_pad->rot.vz = -kujata_turn_pad->rot.vz;
            RotMatrixYXZ(&kujata_turn_pad->rot, &kujata_turn_pad->m);
            ApplyMatrixSV(&kujata_turn_pad->m, &kujata_turn_pad->v, &t->vel);
            t->wait = n;
        }
    }
}

/* Starts two trails a frame from high above, out at random ways round, till its count (+0) runs out. */
void kujata_trails_task(void)
{
    KujataTask *t = (KujataTask *)&D_80162978[D_8015169C];
    KujataTrail *b;
    int i, r;

    if (D_80062D98)
        return;
    for (i = 0; i < 2; i++) {
        b = (KujataTrail *)&D_80162978[battle_task_start(kujata_trail_task)];
        b->pos.vx = b->pos.vz = 0;
        b->pos.vy = -10000;
        kujata_trail_angle += (rand() & 0x3FF) + 0x200;
        r = rand() % 700 + 100;
        b->vel.vx = r * rsin(kujata_trail_angle) >> 12;
        b->vel.vy = 1000;
        b->vel.vz = r * rcos(kujata_trail_angle) >> 12;
        b->wait = 10;
        if (!--t->state) {
            t->state = -1;
            return;
        }
    }
    t->frame++;
}

/* The morph's ends: two vertices at each bolt point and, past them, the normals plus a quarter of those points; and
 * their UVs by the point's sprite. */
#ifdef NON_MATCHING
/* Registers: the game reads the new vertices back with lh, this C with lhu and shifts, and keeps its counters in other stack slots. */
void kujata_morph_begin(void)
{
    SVECTOR unused[149];
    SVECTOR *v = kujata_textures_8C0;
    SVECTOR *from = v + 280;
    unsigned short *uv = (unsigned short *)(v + 1120);
    SVECTOR *to = kujata_normals;
    KujataBolt *e = kujata_bolt;
    int i, j, k, c;

    kujata_unused_04B4[0] = 0;
    kujata_unused_04B4[1] = -600;
    kujata_unused_04B4[2] = 0;
    kujata_unused_04B4[3] = 600;
    kujata_unused_04B4[4] = -1000;
    kujata_unused_04B4[5] = -500;
    kujata_unused_04B4[6] = 0;
    kujata_unused_04B4[7] = -500;
    kujata_bolt_verts = v;
    kujata_morph_uvs = uv;
    kujata_morph_to = from;
    for (i = 0; i < kujata_bolt_count; i++, e++) {
        if (e->parent) {
            for (j = 0; j < 2; j++, v++, from++, to++) {
                v->vx = e->x + (rsin(e->a) * e->radius >> 12) + (rsin(e->b) * e->radius >> 12);
                v->vy = e->y;
                v->vz = e->z + (rcos(e->a) * e->radius >> 12) + (rcos(e->b) * e->radius >> 12);
                from->vx = to->vx + (v->vx >> 2);
                from->vy = to->vy + (v->vy >> 2);
                from->vz = to->vz + (v->vz >> 2);
                c = (kujata_bolt[i].kind & 3) << 6 | (kujata_bolt[i].kind & 4) << 12;
                for (k = 0; k < 3; k++)
                    *uv++ = c + kujata_bolt_side_uvs[j][k];
            }
        }
    }
}
#else
INCLUDE_ASM("asm/magic/kujata/nonmatchings/kujata", kujata_morph_begin);
#endif

/* The bolt for 45 frames, then over 15 it turns into the summon. */
void kujata_bolt_task(void)
{
    KujataTask *t = (KujataTask *)&D_80162978[D_8015169C];
    int f, fade, c;

    f = t->frame;
    if (f < 45) {
        if (!D_80062D98)
            kujata_bolt_move();
        kujata_bolt_draw();
    } else if ((f -= 45) < 15) {
        if (!f)
            kujata_morph_begin();
        f = (f << 12) / 15;
        c = kujata_ease(f, 0x3C0);
        fade = f >= 0x800 ? f - 0x800 : 0;
        CompMatrix(&kujata_camera_m, &kujata_morph_matrix, &kujata_morph_pad->world);
        kujata_morph_pad->rot.vx = 0;
        kujata_morph_pad->rot.vy = f;
        kujata_morph_pad->rot.vz = 0;
        RotMatrixYXZ(&kujata_morph_pad->rot, &kujata_morph_pad->turn);
        kujata_morph_pad->scale.vx = kujata_morph_pad->scale.vy = kujata_morph_pad->scale.vz = 0x1000;
        ScaleMatrix(&kujata_morph_pad->turn, &kujata_morph_pad->scale);
        D_80163C74 = kujata_draw_morph(&kujata_morph_draw, D_801517C0->ot, 12, D_80163C74, kujata_bolt_verts, kujata_morph_to, kujata_morph_uvs,
                                   c, fade, &kujata_morph_pad->world, &kujata_morph_pad->turn);
    } else {
        t->state = -1;
        return;
    }
    if (!D_80062D98)
        t->frame++;
}

/* A puff: grows in over a frame, then fades over two. */
void kujata_puff_task(void)
{
    KujataPuff *t = (KujataPuff *)&D_80162978[D_8015169C];
    SVECTOR unused;
    int f, s;

    f = t->frame;
    if (f < 1) {
        s = t->size * (f << 12) >> 12;
        kujata_puff_draw.shade = 0;
    } else if ((f -= 1) < 2) {
        s = t->size;
        kujata_puff_draw.shade = f = (f << 12) >> 1;
    } else {
        t->state = -1;
        return;
    }
    kujata_puff_matrix.m[0][0] = kujata_puff_matrix.m[1][1] = kujata_puff_matrix.m[2][2] = s;
    kujata_puff_matrix.t[0] = t->x;
    kujata_puff_matrix.t[1] = t->y;
    SetRotMatrix(&kujata_puff_matrix);
    SetTransMatrix(&kujata_puff_matrix);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&kujata_puff_draw, &D_801517C0->tail[5], 0, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}

/* From frame 10 to 71, a puff every other frame. */
void kujata_puffs_task(void)
{
    KujataTask *t = (KujataTask *)&D_80162978[D_8015169C];
    KujataPuff *p;
    int f;

    if (D_80062D98)
        return;
    if ((f = t->frame) >= 10) {
        if ((f -= 10) < 62) {
            if (!(f & 1)) {
                p = (KujataPuff *)&D_80162978[battle_task_start(kujata_puff_task)];
                p->x = rand() % 400 - 200;
                p->y = rand() % 400 - 200;
                p->size = rand() % 96 + 32;
            }
        } else
            t->state = -1;
    }
    t->frame++;
}


/* The summon's face normals, 2000 long, into the textures' old room; then it ends. */
#ifdef NON_MATCHING
/* Registers and two forms: the game keeps the face count unextended (sign-extending it at each test) and multiplies by 2000 from a register, this C shifts. */
void kujata_normals_task(void)
{
    SVECTOR *out = (SVECTOR *)kujata_textures;
    short *faces = (short *)(kujata_summon_model + kujata_summon_faces);
    KujataTask *t;
    KujataFace *f;
    SVECTOR *v0, *v1, *v2;
    short n;
    int i;

    kujata_normals = out;
    n = *faces;
    t = (KujataTask *)&D_80162978[D_8015169C];
    f = (KujataFace *)(faces + 2);
    for (i = 0; i < n; i++, f++, out++) {
        v1 = (SVECTOR *)(kujata_summon_model + f->v[1]);
        v2 = (SVECTOR *)(kujata_summon_model + f->v[2]);
        v0 = (SVECTOR *)(kujata_summon_model + f->v[0]);
        kujata_normal_pad->a.vx = v2->vx - v1->vx;
        kujata_normal_pad->a.vy = v2->vy - v1->vy;
        kujata_normal_pad->a.vz = v2->vz - v1->vz;
        kujata_normal_pad->b.vx = v1->vx - v0->vx;
        kujata_normal_pad->b.vy = v1->vy - v0->vy;
        kujata_normal_pad->b.vz = v1->vz - v0->vz;
        OuterProduct0(&kujata_normal_pad->a, &kujata_normal_pad->b, &kujata_normal_pad->n);
        while (kujata_normal_pad->n.vx < -0x4000 || kujata_normal_pad->n.vx > 0x4000 || kujata_normal_pad->n.vy < -0x4000 ||
               kujata_normal_pad->n.vy > 0x4000 || kujata_normal_pad->n.vz < -0x4000 || kujata_normal_pad->n.vz > 0x4000) {
            kujata_normal_pad->n.vx >>= 1;
            kujata_normal_pad->n.vy >>= 1;
            kujata_normal_pad->n.vz >>= 1;
        }
        VectorNormal(&kujata_normal_pad->n, &kujata_normal_pad->n);
        out->vx = kujata_normal_pad->n.vx * 2000 >> 12;
        out->vy = kujata_normal_pad->n.vy * 2000 >> 12;
        out->vz = kujata_normal_pad->n.vz * 2000 >> 12;
    }
    t->state = -1;
}
#else
INCLUDE_ASM("asm/magic/kujata/nonmatchings/kujata", kujata_normals_task);
#endif

/* The summon: over 15 frames it turns in from the bolt's morph, holds 20, then over 20 it spins up, blowing apart
 * along its face normals. */
void kujata_summon_task(void)
{
    KujataTask *t = (KujataTask *)&D_80162978[D_8015169C];
    int f, x, c, fade;

    CompMatrix(&kujata_camera_m, &kujata_morph_matrix, &kujata_summon_pad->world);
    f = t->frame;
    if (f < 15) {
        x = (f << 12) / 15;
        c = 0x1000 - kujata_ease(x, -0x2FF);
        fade = x < 0x800 ? 0x800 - x : 0;
        if (x >= 0xC00) {
            kujata_summon_pad->rot.vx = kujata_summon_pad->rot.vy = kujata_summon_pad->rot.vz = 0;
        } else {
            kujata_summon_pad->rot.vx = 0;
            kujata_summon_pad->rot.vz = 0;
            kujata_summon_pad->rot.vy = 0x800 - (x << 12) / 0xC00;
        }
        RotMatrixYXZ(&kujata_summon_pad->rot, &kujata_summon_pad->turn);
        kujata_summon_pad->scale.vx = kujata_summon_pad->scale.vy = kujata_summon_pad->scale.vz = 0x1000;
        ScaleMatrix(&kujata_summon_pad->turn, &kujata_summon_pad->scale);
        D_80163C74 = kujata_draw_flung(&kujata_morph_draw, D_801517C0->ot, 12, D_80163C74, kujata_morph_to, kujata_morph_uvs, c, fade,
                                   &kujata_summon_pad->world, &kujata_summon_pad->turn);
    } else if ((f -= 15) < 20) {
        SetRotMatrix(&kujata_summon_pad->world);
        SetTransMatrix(&kujata_summon_pad->world);
        D_80163C74 = battle_draw_part(&kujata_morph_draw, D_801517C0->ot, 12, D_80163C74);
    } else if ((f -= 20) < 20) {
        x = (f << 12) / 20;
        c = kujata_ease(x, 0x2FF);
        fade = x >= 0x800 ? (x - 0x800) * 2 : 0;
        kujata_summon_pad->rot.vx = x;
        kujata_summon_pad->rot.vy = x * 0x2000 >> 12;
        kujata_summon_pad->rot.vz = 0;
        RotMatrixYXZ(&kujata_summon_pad->rot, &kujata_summon_pad->turn);
        kujata_summon_pad->scale.vx = kujata_summon_pad->scale.vy = kujata_summon_pad->scale.vz = (-(fade << 11) >> 12) + 0x1000;
        ScaleMatrix(&kujata_summon_pad->turn, &kujata_summon_pad->scale);
        D_80163C74 = kujata_draw_shards(&kujata_morph_draw, D_801517C0->ot, 12, D_80163C74, kujata_normals, c, fade,
                                   &kujata_summon_pad->world, &kujata_summon_pad->turn);
    } else {
        t->state = -1;
        return;
    }
    if (!D_80062D98)
        t->frame++;
}

/* A ring of the blast: stretches out over 3 frames, then fades over 3. */
#ifdef NON_MATCHING
/* Registers: the game has the frame in a0 and the pad pointer in a1, this C in v1 and a0. */
void kujata_blast_ring_task(void)
{
    KujataRing *t = (KujataRing *)&D_80162978[D_8015169C];
    int f;

    kujata_ring_pad->scale.vy = kujata_ring_pad->scale.vz = 0x4000;
    f = t->frame;
    if (f < 3) {
        kujata_ring_pad->scale.vx = (f << 12) / 3 * 0x4000 >> 12;
        kujata_ring_draw.shade = 0;
    } else if ((f -= 3) < 3) {
        kujata_ring_pad->scale.vx = 0x4000;
        kujata_ring_draw.shade = (f << 12) / 3;
    } else {
        t->state = -1;
        return;
    }
    RotMatrixYXZ(&t->rot, &kujata_ring_pad->m);
    kujata_ring_pad->m.t[0] = t->pos.vx;
    kujata_ring_pad->m.t[1] = t->pos.vy;
    kujata_ring_pad->m.t[2] = t->pos.vz;
    ScaleMatrix(&kujata_ring_pad->m, &kujata_ring_pad->scale);
    CompMatrix(&kujata_camera_m, &kujata_ring_pad->m, &kujata_ring_pad->m);
    SetRotMatrix(&kujata_ring_pad->m);
    SetTransMatrix(&kujata_ring_pad->m);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&kujata_ring_draw, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}
#else
INCLUDE_ASM("asm/magic/kujata/nonmatchings/kujata", kujata_blast_ring_task);
#endif

/* For 5 frames, 3 rings a frame at random tilts. */
void kujata_blast_task(void)
{
    KujataTask *t = (KujataTask *)&D_80162978[D_8015169C];
    KujataRing *r;
    int i;

    if (D_80062D98)
        return;
    for (i = 0; i < 3; i++) {
        r = (KujataRing *)&D_80162978[battle_task_start(kujata_blast_ring_task)];
        r->pos.vx = 0;
        r->pos.vy = -1000;
        r->pos.vz = 0;
        r->rot.vx = rand() % 1024 + 256;
        r->rot.vy = rand() & 0xFFF;
        r->rot.vz = 0;
    }
    if (++t->frame >= 5)
        t->state = -1;
}

/* The flash: grows over 5 frames, then fades over 5. */
void kujata_flash_task(void)
{
    KujataRing *t = (KujataRing *)&D_80162978[D_8015169C];
    int f, s, shade;

    f = t->frame;
    if (f < 5) {
        shade = 0;
        f = (f << 12) / 5;
        s = (f * 0x5800 >> 12) + 0x800;
    } else if ((f -= 5) < 5) {
        s = 0x6000;
        shade = (f << 12) / 5;
    } else {
        t->state = -1;
        return;
    }
    SetFarColor(0, 0, 0);
    kujata_flash_draw.shade = shade;
    kujata_sprite_matrix(&t->pos, s, 0);
    D_80163C74 = battle_draw_part(&kujata_flash_draw, &D_801517C0->tail[5], 0, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}

/* The summon blown apart, its sparks easing out over 25 frames. */
void kujata_sparks_task(void)
{
    KujataTask *t = (KujataTask *)&D_80162978[D_8015169C];
    int c;

    if (t->frame < 25)
        c = 0x1000 - kujata_ease((t->frame << 12) / 25, -0x180);
    else {
        t->state = -1;
        return;
    }
    CompMatrix(&kujata_camera_m, &kujata_morph_matrix, &kujata_sparks_pad->world);
    kujata_sparks_pad->rot.vx = 0;
    kujata_sparks_pad->rot.vy = 0;
    kujata_sparks_pad->rot.vz = 0;
    RotMatrixYXZ(&kujata_sparks_pad->rot, &kujata_sparks_pad->turn);
    D_80163C74 = kujata_draw_tri_sprites(&kujata_morph_draw, D_801517C0->ot, 12, D_80163C74, kujata_normals, c, &kujata_sparks_pad->world,
                               &kujata_sparks_pad->turn, &kujata_sparks);
    if (!D_80062D98)
        t->frame++;
}

/* The shock wave: fades in over 10 frames as it grows to 1.125, holds 20, fades out over 10; it turns as it goes. */
void kujata_wave_task(void)
{
    KujataRing *t = (KujataRing *)&D_80162978[D_8015169C];
    int f, s;

    f = t->frame;
    if (f < 10) {
        f = (f << 12) / 10;
        kujata_wave_draw.shade = 0x1000 - f;
    } else if ((f -= 10) < 20)
        kujata_wave_draw.shade = 0;
    else if ((f -= 20) < 10) {
        f = (f << 12) / 10;
        kujata_wave_draw.shade = f;
    } else {
        t->state = -1;
        return;
    }
    f = t->frame;
    if (f < 10) {
        f = (f << 12) / 10;
        s = f * 0x1200 >> 12;
    } else if ((f -= 10) < 30)
        s = 0x1200;
    else if ((f -= 30) < 0) { /* a step of no frames: never taken */
        f = (f << 12) / 0;
        s = 0x1200 + (-(f * 0x1200) >> 12);
    }
    RotMatrixYXZ(&t->rot, &kujata_wave_pad->m);
    kujata_wave_pad->m.t[0] = t->pos.vx;
    kujata_wave_pad->m.t[1] = t->pos.vy;
    kujata_wave_pad->m.t[2] = t->pos.vz;
    kujata_wave_pad->scale.vx = kujata_wave_pad->scale.vy = kujata_wave_pad->scale.vz = s;
    ScaleMatrix(&kujata_wave_pad->m, &kujata_wave_pad->scale);
    CompMatrix(&kujata_camera_m, &kujata_wave_pad->m, &kujata_wave_pad->m);
    SetRotMatrix(&kujata_wave_pad->m);
    SetTransMatrix(&kujata_wave_pad->m);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&kujata_wave_draw, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98) {
        t->rot.vy += 0x50;
        t->frame++;
    }
}

/* A smaller wave: fades in over 5 frames as it grows to 2 x 1.5, holds 5, fades out over 5. */
void kujata_ripple_task(void)
{
    KujataRing *t = (KujataRing *)&D_80162978[D_8015169C];
    int f, sx, sy;

    f = t->frame;
    if (f < 5) {
        f = (f << 12) / 5;
        kujata_ripple_draw.shade = 0x1000 - f;
    } else if ((f -= 5) < 5)
        kujata_ripple_draw.shade = 0;
    else {
        if ((f -= 5) >= 5) {
            t->state = -1;
            return;
        }
        f = (f << 12) / 5;
        kujata_ripple_draw.shade = f;
    }
    f = t->frame;
    if (f < 15) {
        f = (f << 12) / 15;
        sx = f * 0x2000 >> 12;
        sy = f * 0x1800 >> 12;
    } else if ((f -= 15) < 0) { /* a step of no frames: never taken */
        sx = 0x2000;
        sy = 0x1800;
    }
    RotMatrixYXZ(&t->rot, &kujata_ripple_pad->m);
    kujata_ripple_pad->m.t[0] = t->pos.vx;
    kujata_ripple_pad->m.t[1] = t->pos.vy;
    kujata_ripple_pad->m.t[2] = t->pos.vz;
    kujata_ripple_pad->scale.vx = kujata_ripple_pad->scale.vz = sx;
    kujata_ripple_pad->scale.vy = sy;
    ScaleMatrix(&kujata_ripple_pad->m, &kujata_ripple_pad->scale);
    CompMatrix(&kujata_camera_m, &kujata_ripple_pad->m, &kujata_ripple_pad->m);
    SetRotMatrix(&kujata_ripple_pad->m);
    SetTransMatrix(&kujata_ripple_pad->m);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&kujata_ripple_draw, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98) {
        t->rot.vy += 0x50;
        t->frame++;
    }
}

/* For 30 frames, a small wave every other frame, 1000-1500 out at random. */
void kujata_ripples_task(void)
{
    KujataRing *t = (KujataRing *)&D_80162978[D_8015169C];
    KujataRing *w;
    int a, r;

    if (D_80062D98)
        return;
    if (!(t->frame & 1)) {
        w = (KujataRing *)&D_80162978[battle_task_start(kujata_ripple_task)];
        a = rand() & 0xFFF;
        r = rand() % 500 + 1000;
        w->pos.vx = r * rsin(a) >> 12;
        w->pos.vy = 0;
        w->pos.vz = r * rcos(a) >> 12;
        w->rot.vx = w->rot.vy = w->rot.vz = 0;
    }
    if (++t->frame >= 30) {
        t->state = -1;
        t->rot.vy += 0x40;
    }
}

#ifdef NON_MATCHING
/* Loop: the game counts down the byte offset alone, this C keeps the index too (for, do-while and pointer forms tried). */
void kujata_drops_clear(void)
{
    int i;

    for (i = 159; i >= 0; i--)
        kujata_drops[i].state = 0;
}
#else
INCLUDE_ASM("asm/magic/kujata/nonmatchings/kujata", kujata_drops_clear);
#endif

/* Puts a drop at pos in the ring of 160. */
#ifdef NON_MATCHING
/* Registers: the game has the index in v1 and the drop in v0, this C the other way round (index forms tried). */
void kujata_drop_add(SVECTOR *pos)
{
    KujataDrop *d = &kujata_drops[kujata_drop_next];

    d->state = 1;
    d->frame = 0;
    kujata_drop_next = (kujata_drop_next + 1) % 160;
    d->pos = *pos;
}
#else
INCLUDE_ASM("asm/magic/kujata/nonmatchings/kujata", kujata_drop_add);
#endif


/* Draws the live drops, each playing its 16 frames rising; ends when none is left. */
#ifdef NON_MATCHING
/* Scheduling: the game loads 0x2E808080 first thing, this C after the drop pointer (statement orders tried). */
void kujata_drops_task(void)
{
    KujataTask *t = (KujataTask *)&D_80162978[D_8015169C];
    int n = 0;
    KujataDrop *d = kujata_drops;
    int i;

    kujata_drop_pad->m.m[0][0] = kujata_drop_pad->m.m[1][1] = kujata_drop_pad->m.m[2][2] = 0x2800;
    kujata_drop_pad->m.m[0][1] = kujata_drop_pad->m.m[0][2] = kujata_drop_pad->m.m[1][0] = kujata_drop_pad->m.m[1][2] =
        kujata_drop_pad->m.m[2][0] = kujata_drop_pad->m.m[2][1] = 0;
    kujata_drop_pad->set.rgbc = 0x2E808080;
    kujata_drop_pad->set.frame = 0;
    for (i = 0; i < 160; d++, i++) {
        if (!d->state)
            continue;
        SetRotMatrix(&kujata_camera_m);
        SetTransMatrix(&kujata_camera_m);
        RotTrans(&d->pos, (VECTOR *)kujata_drop_pad->m.t, &kujata_drop_pad->flag);
        SetRotMatrix(&kujata_drop_pad->m);
        SetTransMatrix(&kujata_drop_pad->m);
        kujata_drop_pad->set.data = kujata_drop_frames[d->frame];
        D_80163C74 = battle_draw_sprite_set(&kujata_drop_pad->set, D_801517C0->ot, 12, D_80163C74);
        if (!D_80062D98) {
            if (++d->frame >= 16)
                d->state = 0;
            d->pos.vy -= 50;
        }
        n++;
    }
    if (!n)
        t->state = -1;
}
#else
INCLUDE_ASM("asm/magic/kujata/nonmatchings/kujata", kujata_drops_task);
#endif

/* A stone: three hops of 12 frames (10 in the air) toward (0, 0, -5000), each a third shorter, dropping a puff each
 * frame. */
#ifdef NON_MATCHING
/* Registers: the game holds 0x1000 in t0 and the speed's product in a3, this C the other way round. */
void kujata_stone_task(void)
{
    KujataStone *t = (KujataStone *)&D_80162978[D_8015169C];
    SVECTOR unused;
    int w, len, k;

    if (!D_80062D98) {
        k = (short)(t->frame % 12);
        if (!k) {
            if (t->state >= 3) {
                t->state = -1;
                return;
            }
            w = t->state << 11;
            kujata_aim_pad->v.vx = -t->pos.vx;
            kujata_aim_pad->v.vy = 0;
            kujata_aim_pad->v.vz = -5000 - t->pos.vz;
            len = SquareRoot0(VectorNormalS(&kujata_aim_pad->v, &kujata_aim_pad->n)) * (0x2000 - w);
            t->vel.vx = (t->vel.vx * (0x1000 - w) + kujata_aim_pad->n.vx * w) >> 12;
            t->vel.vy = (t->vel.vy * (0x1000 - w) + kujata_aim_pad->n.vy * w) >> 12;
            t->vel.vz = (t->vel.vz * (0x1000 - w) + kujata_aim_pad->n.vz * w) >> 12;
            w = 0x1000 / (3 - t->state);
            t->speed = (len >> 12) * w / 10 >> 12;
            t->height = rand() % 1000 + 2000;
            t->state++;
        }
        if (k < 10) {
            w = (k << 12) / 10;
            t->pos.vx += t->vel.vx * t->speed >> 12;
            t->pos.vy = -t->height * rsin(w / 2) >> 12;
            t->pos.vz += t->vel.vz * t->speed >> 12;
        } else
            t->pos.vy = 0;
        kujata_drop_add(&t->pos);
    }
    kujata_sprite_matrix(&t->pos, 0x2800, 0);
    D_80163C74 = battle_draw_sprite_set(&kujata_stone_sprites, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}
#else
INCLUDE_ASM("asm/magic/kujata/nonmatchings/kujata", kujata_stone_task);
#endif

/* For 10 frames, a stone a frame out from the middle at a random way. */
void kujata_stones_task(void)
{
    KujataTask *t = (KujataTask *)&D_80162978[D_8015169C];
    KujataStone *s;
    int a;

    if (D_80062D98)
        return;
    s = (KujataStone *)&D_80162978[battle_task_start(kujata_stone_task)];
    s->state = 0;
    s->pos.vx = s->pos.vy = s->pos.vz = 0;
    a = rand() & 0xFFF;
    s->vel.vx = rsin(a);
    s->vel.vy = 0;
    s->vel.vz = rcos(a);
    if (++t->frame >= 10)
        t->state = -1;
}

/* The pillar: three layers turning against each other, growing over 30 frames; after 20 they fade over 10. */
void kujata_pillar_task(void)
{
    KujataTask *t = (KujataTask *)&D_80162978[D_8015169C];
    int f, fade, s;

    f = t->frame;
    if (f < 0) { /* a step of no frames: never taken */
        fade = 0x1000 - (f << 12) / 0;
    } else if (f < 20)
        fade = 0;
    else if ((f -= 20) < 10) {
        fade = (f << 12) / 10;
    } else {
        t->state = -1;
        return;
    }
    f = t->frame;
    if (f < 30)
        s = kujata_ease((f << 12) / 30, 0x2FF) * 0x1400 >> 12;
    else if ((f -= 30) < 0) /* a step of no frames: never taken */
        s = 0x1400;
    SetFarColor(0, 0, 0);
    kujata_pillar_scale = s;
    kujata_pillar_pad->scale.vx = kujata_pillar_pad->scale.vy = kujata_pillar_pad->scale.vz = s;
    CompMatrix(&kujata_camera_m, &kujata_pillar_turn0, &kujata_pillar_pad->m);
    ScaleMatrix(&kujata_pillar_pad->m, &kujata_pillar_pad->scale);
    kujata_pillar_draw.shade = fade;
    SetRotMatrix(&kujata_pillar_pad->m);
    SetTransMatrix(&kujata_pillar_pad->m);
    D_80163C74 = battle_draw_part(&kujata_pillar_draw, D_801517C0->ot, 12, D_80163C74);
    CompMatrix(&kujata_camera_m, &kujata_pillar_turn1, &kujata_pillar_pad->m);
    ScaleMatrix(&kujata_pillar_pad->m, &kujata_pillar_pad->scale);
    kujata_pillar_draw.shade = fade / 2 + 0x800;
    SetRotMatrix(&kujata_pillar_pad->m);
    SetTransMatrix(&kujata_pillar_pad->m);
    D_80163C74 = battle_draw_part(&kujata_pillar_draw, D_801517C0->ot, 12, D_80163C74);
    CompMatrix(&kujata_camera_m, &kujata_pillar_turn2, &kujata_pillar_pad->m);
    ScaleMatrix(&kujata_pillar_pad->m, &kujata_pillar_pad->scale);
    kujata_pillar_draw2.shade = fade;
    SetRotMatrix(&kujata_pillar_pad->m);
    SetTransMatrix(&kujata_pillar_pad->m);
    D_80163C74 = battle_draw_part(&kujata_pillar_draw2, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    RotMatrixY(0x40, &kujata_pillar_turn0);
    RotMatrixY(-0x40, &kujata_pillar_turn1);
    t->frame++;
}

/* A flash round the pillar, placed at its scale: stretches out over 3 frames, fades over 5. */
#ifdef NON_MATCHING
/* Registers: as kujata_blast_ring_task, the game's frame stays in a0 while its third goes to v0; this C puts the third in a0. */
void kujata_pillar_flash_task(void)
{
    KujataRing *t = (KujataRing *)&D_80162978[D_8015169C];
    int f;

    kujata_pillar_flash_pad->scale.vy = kujata_pillar_flash_pad->scale.vz = 0x2000;
    f = t->frame;
    if (f < 3) {
        f = (f << 12) / 3;
        kujata_pillar_flash_pad->scale.vx = f * 0x2000 >> 12;
        kujata_pillar_flash_draw.shade = 0;
    } else if ((f -= 3) < 5) {
        kujata_pillar_flash_pad->scale.vx = 0x2000;
        kujata_pillar_flash_draw.shade = (f << 12) / 5;
    } else {
        t->state = -1;
        return;
    }
    RotMatrixYXZ(&t->rot, &kujata_pillar_flash_pad->m);
    kujata_pillar_flash_pad->m.t[0] = t->pos.vx * kujata_pillar_scale >> 12;
    kujata_pillar_flash_pad->m.t[1] = 0;
    kujata_pillar_flash_pad->m.t[2] = (t->pos.vz * kujata_pillar_scale >> 12) - 5000;
    CompMatrix(&kujata_camera_m, &kujata_pillar_flash_pad->m, &kujata_pillar_flash_pad->m);
    ScaleMatrix(&kujata_pillar_flash_pad->m, &kujata_pillar_flash_pad->scale);
    SetRotMatrix(&kujata_pillar_flash_pad->m);
    SetTransMatrix(&kujata_pillar_flash_pad->m);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&kujata_pillar_flash_draw, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}
#else
INCLUDE_ASM("asm/magic/kujata/nonmatchings/kujata", kujata_pillar_flash_task);
#endif


/* For 20 frames, a flash a frame round the pillar, tilted out. */
void kujata_pillar_flashes_task(void)
{
    KujataTask *t = (KujataTask *)&D_80162978[D_8015169C];
    KujataRing *r;
    int i, a;

    if (D_80062D98)
        return;
    for (i = 0; i < 1; i++) {
        r = (KujataRing *)&D_80162978[battle_task_start(kujata_pillar_flash_task)];
        a = rand() & 0xFFF;
        r->pos.vx = (unsigned)(rsin(a) * 1095) >> 10;
        r->pos.vz = (unsigned)(rcos(a) * 1095) >> 10;
        r->rot.vx = -0x100;
        r->rot.vy = a;
        r->rot.vz = 0;
    }
    if (++t->frame >= 20)
        t->state = -1;
}

/* A glint: grows over 2 frames, fades over 4. */
void kujata_glint_task(void)
{
    KujataSpark *t = (KujataSpark *)&D_80162978[D_8015169C];
    SVECTOR unused;
    int f, s;

    f = t->frame;
    if (f < 2) {
        s = t->size * (f << 11) >> 12;
        kujata_glint_draw.shade = 0;
    } else if ((f -= 2) < 4) {
        f = (f << 12) / 4;
        s = t->size;
        kujata_glint_draw.shade = f;
    } else {
        t->state = -1;
        return;
    }
    kujata_sprite_matrix(&t->pos, s, 0);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&kujata_glint_draw, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}

/* For 30 frames, a glint every other frame, 500-1500 out at random, up to 1000 high. */
void kujata_glints_task(void)
{
    KujataTask *t = (KujataTask *)&D_80162978[D_8015169C];
    KujataSpark *g;
    int a, r;

    if (D_80062D98)
        return;
    if (!(t->frame & 1)) {
        g = (KujataSpark *)&D_80162978[battle_task_start(kujata_glint_task)];
        a = rand() & 0xFFF;
        r = rand() % 1000 + 500;
        g->pos.vx = r * rsin(a) >> 12;
        g->pos.vy = rand() % 1000 - 1000;
        g->pos.vz = r * rcos(a) >> 12;
        g->size = rand() % 3584 + 512;
    }
    if (++t->frame >= 30)
        t->state = -1;
}

/* The stage mirrored under the summon, into the reflection's rectangle. */
void kujata_reflection(void)
{
    MATRIX m;

    kujata_reflect_mirror.m[0][0] = kujata_reflect_mirror.m[2][2] = kujata_place.m[0][0];
    if (kujata_turn.vy)
        kujata_reflect_mirror.t[2] = kujata_place.t[2];
    else
        kujata_reflect_mirror.t[2] = -kujata_place.t[2];
    CompMatrix(&kujata_reflect_base, &kujata_reflect_mirror, &m);
    kujata_draw_reflection(&m, &kujata_reflect_rect);
}

/* The water's grid: 33 rings of 16 points round (0, 0, -5000), 384 apart (the last 12192 out), and the quads
 * between them, mapping the reflection's circle. */
#ifdef NON_MATCHING
/* Loops: the game recomputes j + 1 and the angles each column, this C strength-reduces them into stack slots (19 instructions longer). */
void kujata_water_grid(void)
{
    KujataCell *c;
    POLY_FT4 *p;
    int i, j, k, r0, r1;

    for (i = 0; i < 32; i++) {
        r0 = i * 4;
        r1 = i * 4 + 4;
        if (r1 >= 128)
            r1 = 127;
        for (j = 0; j < 16; j++) {
            c = &kujata_water->cells[i][j];
            c->v[0] = &kujata_water->v[i][j];
            c->v[1] = &kujata_water->v[i][(j + 1) % 16];
            c->v[2] = &kujata_water->v[i + 1][j];
            c->v[3] = &kujata_water->v[i + 1][(j + 1) % 16];
            for (k = 0, p = c->p; k < 2; k++, p++) {
                *(unsigned int *)p = 0x9000000;
                p->u0 = (r0 * rsin(j << 8) >> 12) + 0x80;
                p->v0 = (r0 * rcos(j << 8) >> 12) + 0x80;
                p->u1 = (r0 * rsin((j + 1) << 8) >> 12) + 0x80;
                p->v1 = (r0 * rcos((j + 1) << 8) >> 12) + 0x80;
                p->u2 = (r1 * rsin(j << 8) >> 12) + 0x80;
                p->v2 = (r1 * rcos(j << 8) >> 12) + 0x80;
                p->u3 = (r1 * rsin((j + 1) << 8) >> 12) + 0x80;
                p->tpage = 0x12C;
                p->v3 = (r1 * rcos((j + 1) << 8) >> 12) + 0x80;
            }
        }
    }
    for (i = 0; i < 33; i++) {
        r0 = i < 32 ? i * 384 : 0x2FA0;
        for (j = 0; j < 16; j++) {
            kujata_water->v[i][j].vy = 0;
            kujata_water->v[i][j].vx = r0 * rsin(j << 8) >> 12;
            kujata_water->v[i][j].vz = (-r0 * rcos(j << 8) >> 12) - 5000;
        }
    }
}
#else
INCLUDE_ASM("asm/magic/kujata/nonmatchings/kujata", kujata_water_grid);
#endif

/* The water's wave moves out a ring; the middle rises to y. */
void kujata_water_swell(int y)
{
    int i, j;

    for (i = 32; i > 0; i--)
        for (j = 0; j < 16; j++)
            kujata_water->v[i][j].vy = kujata_water->v[i - 1][j].vy;
    for (i = 15; i >= 0; i--)
        kujata_water->v[0][i].vy = y;
}

/* The water: on frame 0 the reflection and the grid; from 13, for 30 frames a swell runs out from the middle, then
 * it settles over 32; the grid drawn in the fog's colour. */
void kujata_water_task(void)
{
    KujataTask *t = (KujataTask *)&D_80162978[D_8015169C];
    union {
        CVECTOR c;
        unsigned int rgbc;
    } col;
    KujataCell *c;
    int f, i, j, h;

    f = t->frame;
    if (f < 13) {
        if (!f) {
            kujata_reflection();
            kujata_water_grid();
        }
    } else {
        if (!D_80062D98) {
            if ((f -= 13) < 30) {
                for (i = 0; i < 1; i++) {
                    int q = ((f + i) << 12) / 30;

                    h = (-(q * 1000) >> 12) + 1000;
                    kujata_water_swell(-((rsin(q * 5) + 0x1000) / 2) * h >> 12);
                }
            } else if ((f -= 30) < 32) {
                for (i = 0; i < 1; i++)
                    kujata_water_swell(0);
            } else {
                t->state = -1;
                return;
            }
        }
        SetFarColor(D_800F5B70.r, D_800F5B70.g, D_800F5B70.b);
        DpqColor(&kujata_water_color, D_800F5B74, &col.c);
        col.rgbc = (col.rgbc & 0xFFFFFF) | 0x2C000000;
        SetRotMatrix(&kujata_camera_m);
        SetTransMatrix(&kujata_camera_m);
        for (i = 0; i < 32; i++) {
            for (j = 0; j < 16; j++) {
                c = &kujata_water->cells[i][j];
                kujata_water_pad->otz = RotAverage4(c->v[0], c->v[1], c->v[2], c->v[3], (long *)&c->p[kujata_water_buffer].x0,
                                              (long *)&c->p[kujata_water_buffer].x1, (long *)&c->p[kujata_water_buffer].x2,
                                              (long *)&c->p[kujata_water_buffer].x3, &kujata_water_pad->p, &kujata_water_pad->flag);
                if (!(kujata_water_pad->flag & 0x60000)) {
                    *(unsigned int *)&c->p[kujata_water_buffer].r0 = col.rgbc;
                    AddPrim(&D_801517C0->ot[kujata_water_pad->otz >> 2], &c->p[kujata_water_buffer]);
                }
            }
        }
        kujata_water_buffer ^= 1;
    }
    if (!D_80062D98)
        t->frame++;
}

/* A target rides the water's swell for 75 frames: its height from the grid's rings either side of it. */
void kujata_rider_task(void)
{
    KujataRider *t = (KujataRider *)&D_80162978[D_8015169C];
    BattleModel *m = &D_801518E4[t->target];
    int len, ring, frac;

    if (D_80062D98)
        return;
    if (!t->frame) {
        t->y = m->node.pos.vy;
        t->flags = m->flags25;
    }
    kujata_rider_pad->n.vx = kujata_rider_pad->n.vy = 0;
    kujata_rider_pad->n.vz = -5000;
    ApplyMatrixSV(&kujata_place, &kujata_rider_pad->n, &kujata_rider_pad->n);
    kujata_rider_pad->v.vx = m->node.pos.vx - (kujata_rider_pad->n.vx + kujata_place.t[0]);
    kujata_rider_pad->v.vy = 0;
    kujata_rider_pad->v.vz = m->node.pos.vz - (kujata_rider_pad->n.vz + kujata_place.t[2]);
    len = SquareRoot0(VectorNormal(&kujata_rider_pad->v, &kujata_rider_pad->v));
    ring = len / 384;
    frac = (len % 384 << 12) / 384;
    m->node.pos.vy =
        (kujata_water->v[ring][0].vy * (0x1000 - frac) + kujata_water->v[ring + 1][0].vy * frac) >> 12;
    if (m->node.pos.vy != t->y)
        m->flags25 |= 0x10;
    if (++t->frame >= 75) {
        m->node.pos.vy = t->y;
        m->flags25 = (m->flags25 & ~0x10) | (t->flags & 0x10);
        t->target = -1;
    }
}

void kujata_rider(int target, int arg)
{
    ((KujataRider *)&D_80162978[battle_task_start(kujata_rider_task)])->target = target;
}

/* Shakes the camera up and down, swapping each frame: in, hold and out frames, amp at the top. */
#ifdef NON_MATCHING
/* Registers: the game keeps the frame in v1 and each division's result in a0, this C the other way round. */
void kujata_shake_task(void)
{
    KujataShake *t = (KujataShake *)&D_80162978[D_8015169C];
    int f, v;

    if (D_80062D98)
        return;
    f = t->frame;
    if (f < t->in)
        v = t->amp * ((f << 12) / t->in) >> 12;
    else if ((f -= t->in) < t->hold)
        v = t->amp;
    else if ((f -= t->hold) < t->out)
        v = t->amp * (0x1000 - (f << 12) / t->out) >> 12;
    else {
        t->state = -1;
        D_800FA63C.pos.vy = 0;
        return;
    }
    D_800FA63C.pos.vy = t->frame & 1 ? v : -v;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/kujata/nonmatchings/kujata", kujata_shake_task);
#endif
void kujata_shake(int amp, int in, int hold, int out)
{
    KujataShake *t = (KujataShake *)&D_80162978[battle_task_start(kujata_shake_task)];

    t->amp = amp;
    t->in = in;
    t->hold = hold;
    t->out = out;
}

/* The flash at the end: fades the screen in, then out at frame 12. */
void kujata_fade_task(void)
{
    KujataTask *t = (KujataTask *)&D_80162978[D_8015169C];

    if (D_80062D98)
        return;
    if (!t->frame)
        battle_fade_in(7);
    if (t->frame == 12) {
        battle_fade_out(10);
        t->state = -1;
    }
    t->frame++;
}

/* The sky dome for 105 frames. */
void kujata_dome_task(void)
{
    KujataTask *t = (KujataTask *)&D_80162978[D_8015169C];

    CompMatrix(&kujata_camera_m, &kujata_dome_matrix, kujata_dome_out);
    SetRotMatrix(kujata_dome_out);
    SetTransMatrix(kujata_dome_out);
    D_80163C74 = battle_draw_part(&kujata_dome_draw, &D_801517C0->tail[2], 0, D_80163C74);
    if (!D_80062D98 && ++t->frame >= 105)
        t->state = -1;
}

/* The timeline. */
void kujata_timeline_task(void)
{
    KujataTask *t = (KujataTask *)&D_80162978[D_8015169C];
    BattleHitRequest *h;
    KujataRing *r;
    int f, i;

    CompMatrix(&D_800FA63C.m, &kujata_place, &kujata_camera_m);
    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 5) {
        if (!f) {
            D_800F5B70.g = D_800F5B70.r = 0x40;
            D_800F5B70.b = 0;
            battle_ease_start(0xA00, 5);
            battle_task_start(kujata_fade_task);
        }
    } else if ((f -= 5) < 10) {
        if (!f) {
            r = (KujataRing *)&D_80162978[battle_task_start(kujata_trails_task)];
            r->state = 10;
            battle_task_start(kujata_bolt_task);
            battle_task_start(kujata_puffs_task);
        }
        if (f == 5)
            battle_sound(0x22, 0x40, 0x26F, 0x270, 0x271);
    } else if ((f -= 10) < 35) {
        if (!f)
            battle_task_start(kujata_normals_task);
    } else if ((f -= 35) < 30) {
        if (f == 15) {
            kujata_fog_fade(&kujata_fog0, 5);
            battle_task_start(kujata_summon_task);
        }
    } else if ((f -= 30) < 20) {
        if (f == 10) {
            battle_task_start(kujata_blast_task);
            battle_sound(0x22, 0x40, 0x272, 0x273, 0x274);
        }
        if (f == 15) {
            r = (KujataRing *)&D_80162978[battle_task_start(kujata_flash_task)];
            r->pos.vx = 0;
            r->pos.vy = -1000;
            r->pos.vz = 0;
        }
    } else if ((f -= 20) < 20) {
    } else if ((f -= 20) < 15) {
        if (!f) {
            kujata_fog_fade(&kujata_fog1, 5);
            battle_task_start(kujata_sparks_task);
        }
    } else if ((f -= 15) < 30) {
        if (!f) {
            r = (KujataRing *)&D_80162978[battle_task_start(kujata_wave_task)];
            r->pos.vx = r->pos.vy = r->pos.vz = 0;
            r->rot.vx = r->rot.vy = r->rot.vz = 0;
            battle_task_start(kujata_ripples_task);
            battle_task_start(kujata_glints_task);
        }
    } else if ((f -= 30) < 25) {
        if (!f) {
            kujata_fog_fade(&kujata_fog2, 5);
            kujata_drops_clear();
            battle_task_start(kujata_stones_task);
        }
        if (f == 1)
            battle_task_start(kujata_drops_task);
        if (!f) {
            h = battle_new_hit_request(7);
            h->x10 = 4;
            h->dest = kujata_textures;
        }
        if (f == 15)
            battle_sound(0x22, 0x40, 0x275, 0x276, 0x277);
    } else if ((f -= 25) < 25) {
        if (f == 24) {
            battle_wait_flag();
            for (i = 1; i < 3; i++)
                battle_queue_tim(kujata_textures + ((int *)kujata_textures)[i] * 4, 0, 0, 0);
        }
    } else if ((f -= 25) < 15) {
        if (!f) {
            battle_task_start(kujata_pillar_task);
            battle_task_start(kujata_pillar_flashes_task);
        }
        if (f == 14) {
            h = battle_new_hit_request(1);
            SetRotMatrix(&kujata_place);
            SetTransMatrix(&kujata_place);
            RotTrans(&kujata_blast_point, &kujata_blast_pad->v, &kujata_blast_pad->flag);
            h->x4 = kujata_blast_pad->v.vx;
            h->x6 = kujata_blast_pad->v.vy;
            h->x8 = kujata_blast_pad->v.vz;
            h->x10 = kujata_turn.vy + 0x800;
            D_80153BBE[0] = 0xD00;
        }
    } else if ((f -= 15) < 30) {
        if (!f) {
            battle_task_start(kujata_dome_task);
            battle_ease_start(0, 10);
        }
    } else if ((f -= 30) < 45) {
        if (!f) {
            battle_task_start(kujata_water_task);
            battle_each_target(0x3F0, 0, 0, kujata_rider);
        }
        if (f == 8) {
            kujata_shake(0x78, 0, 0x14, 0xA);
            battle_sound(0x22, 0x40, 0x278, 0x279, 0x27A);
        }
    }
    if ((f -= 45) < 30) {
        if (!f)
            for (i = 0; i < 10; i++)
                if (kujata_targets >> i & 1)
                    battle_queue_target_hit(i);
        if (f == 28)
            battle_new_hit_request(2);
    } else {
        D_800F8380 = 0;
        t->state = -1;
    }
    t->frame++;
}

/* Kjata: the summon placed at the targets' middle (turned round when that is nearer than the attacker), its
 * camera script one of two at random. */
void kujata_begin(int targets, int attacker)
{
    SVECTOR mid;

    battle_queue_tim(kujata_textures, 0, 0, 0);
    kujata_targets = targets;
    battle_targets_middle(targets, &mid);
    if (mid.vz < D_801518E4[attacker].node.pos.vz)
        kujata_turn.vy = 0x800;
    RotMatrixYXZ((SVECTOR *)&kujata_turn, &kujata_place);
    kujata_normals = (SVECTOR *)kujata_textures;
    kujata_morph_to = (SVECTOR *)(kujata_textures + 0x8C0);
    kujata_place.t[2] = mid.vz;
    if (rand() & 0x100)
        kujata_camera_start(kujata_script0, &kujata_place, attacker);
    else
        kujata_camera_start(kujata_script1, &kujata_place, attacker);
    battle_task_start(kujata_timeline_task);
    D_800F8380 |= 8;
}

