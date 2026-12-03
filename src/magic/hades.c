/* MAGIC/HADES.BIN, the summon Hades: 0x801B0000-0x801BA9FC (a header of read-only data, then the code), then its
 * models, textures and camera script. The entry, model drawers that cut a model at a height or a length (things rising
 * out of the ground, growing out from a point), the camera script, the rings, bands and trails the tube effects are
 * built of; the fog, the flames, the smoke, the pillars and waves; the flame wisps and the column, the embers, the
 * rings, the motes and flakes drawn to the attractors, the pillars on the targets and the run's timeline. GCC 2.6.3,
 * ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* Runs calls on a stack at the top of the scratchpad, as the game does for its heavier per-frame work. */
#ifdef NATIVE
#define SetSpadStack(addr)
#define ResetSpadStack()
#else
#define SetSpadStack(addr)                                                                                             \
    __asm__ volatile("move $8, %0\nsw $29, 0($8)\naddiu $8, $8, -4\nmove $29, $8" : : "r"(addr) : "$8", "memory")
#define ResetSpadStack() __asm__ volatile("addiu $sp, $sp, 4\nlw $sp, 0($sp)" : : : "memory")
#endif

/* libgte's inline macros as this file has them: straight from pointers' registers, single GTE moves and commands;
 * the NATIVE forms run them on the PC's GTE. */
#undef gte_ldv0
#ifdef NATIVE
#define gte_ldv0(v) (gte_write(0, ((unsigned int *)(v))[0]), gte_write(1, ((unsigned int *)(v))[1]))
#define gte_ldv3(a, b, c)                                                                                              \
    (gte_ldv0(a), gte_write(2, ((unsigned int *)(b))[0]), gte_write(3, ((unsigned int *)(b))[1]),                      \
     gte_write(4, ((unsigned int *)(c))[0]), gte_write(5, ((unsigned int *)(c))[1]))
#define gte_rtpt() gte_cmd(0x280030)
#define gte_rtps() gte_cmd(0x180001)
#define gte_nclip() gte_cmd(0x1400006)
#define gte_avsz3() gte_cmd(0x158002D)
#define gte_avsz4() gte_cmd(0x168002E)
#define gte_dpcs() gte_cmd(0x780010)
#define gte_stopz(p) (*(int *)(p) = gte_read(24))
#define gte_stotz(p) (*(int *)(p) = gte_read(7))
#define gte_stszotz(p) (*(int *)(p) = (int)gte_read(19) >> 2)
#define gte_stsxy(p) (*(int *)(p) = gte_read(14))
#define gte_stsxy3(a, b, c) (*(int *)(a) = gte_read(12), *(int *)(b) = gte_read(13), *(int *)(c) = gte_read(14))
#define gte_ldrgb(p) gte_write(6, *(unsigned int *)(p))
#define gte_lddp(v) gte_write(8, (v))
#define gte_strgb(p) (*(unsigned int *)(p) = gte_read(22))
#define gte_stflg(p) (*(int *)(p) = gte_read_ctrl(31))
#else
#define gte_ldv0(v) __asm__ volatile("lwc2 $0, 0(%0)\nlwc2 $1, 4(%0)" : : "r"(v))
#define gte_ldv3(a, b, c)                                                                                              \
    __asm__ volatile("lwc2 $0, 0(%0)\nlwc2 $1, 4(%0)\nlwc2 $2, 0(%1)\nlwc2 $3, 4(%1)\nlwc2 $4, 0(%2)\nlwc2 $5, 4(%2)" \
                     :                                                                                                 \
                     : "r"(a), "r"(b), "r"(c))
#define gte_rtpt() __asm__ volatile("nop\nnop\n.word 0x4A280030")
#define gte_rtps() __asm__ volatile("nop\nnop\n.word 0x4A180001")
#define gte_nclip() __asm__ volatile("nop\nnop\n.word 0x4B400006")
#define gte_avsz3() __asm__ volatile("nop\nnop\n.word 0x4B58002D")
#define gte_avsz4() __asm__ volatile("nop\nnop\n.word 0x4B68002E")
#define gte_dpcs() __asm__ volatile("nop\nnop\n.word 0x4A780010")
#define gte_stopz(p) __asm__ volatile("swc2 $24, 0(%0)" : : "r"(p) : "memory")
#define gte_stotz(p) __asm__ volatile("swc2 $7, 0(%0)" : : "r"(p) : "memory")
#define gte_stszotz(p)                                                                                                 \
    __asm__ volatile("mfc2 $12, $19\nnop\nsra $12, $12, 2\nsw $12, 0(%0)" : : "r"(p) : "$12", "memory")
#define gte_stsxy(p) __asm__ volatile("swc2 $14, 0(%0)" : : "r"(p) : "memory")
#define gte_stsxy3(a, b, c)                                                                                            \
    __asm__ volatile("swc2 $12, 0(%0)\nswc2 $13, 0(%1)\nswc2 $14, 0(%2)" : : "r"(a), "r"(b), "r"(c) : "memory")
#define gte_ldrgb(p) __asm__ volatile("lwc2 $6, 0(%0)" : : "r"(p))
#define gte_lddp(v) __asm__ volatile("mtc2 %0, $8" : : "r"(v))
#define gte_strgb(p) __asm__ volatile("swc2 $22, 0(%0)" : : "r"(p) : "memory")
#define gte_stflg(p) __asm__ volatile("cfc2 $12, $31\nnop\nsw $12, 0(%0)" : : "r"(p) : "$12", "memory")
#endif

/* libgte's colour. */
typedef struct {
    unsigned char r, g, b, cd;
} CVECTOR;

/* A colour the code sets by bytes in one place and moves as a word in another. */
typedef union {
    CVECTOR c;
    unsigned int word;
} HadesRgb;

/* libgpu's two-colour line. */
typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char r1, g1, b1, p1;
    short x1, y1;
} LINE_G2;

/* battle_scene.c's: a flipbook of sprites, battle_draw_sprite_set draws its frame. */
typedef struct {
    unsigned char *data;
    HadesRgb rgbc; /* the packet's colour and code */
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

/* A model's polygons as the drawers read them: corners (byte offsets into the vertices), the grey (low byte) and
 * the texture's corners, the first with the CLUT; the shaded quads' corners each carry how far to fade the model's
 * colour (low byte, 0 for black). */
typedef struct {
    unsigned short v[3];
    unsigned short shade;
    unsigned short uv0, clut, uv1, uv2;
} HadesTexTri;
typedef struct {
    unsigned short v[4];
    unsigned short uv0, clut, uv1, uv2, uv3;
    unsigned short shade;
} HadesTexQuad;
typedef struct {
    unsigned short v[4];
    unsigned char c[4][4];
} HadesQuad;

/* The scratchpad's work while a model is drawn. */
typedef struct {
    unsigned int *model; /* its vertices' size, the vertices, then its polygon lists */
    unsigned int *ot;
    int depth; /* the ordering table's, in bits */
    unsigned int *packet;
    unsigned int tpage;
    int opz; /* nclip's */
    int pad18;
    int otz;
    int pad20;
    int flag; /* the GTE's */
    SVECTOR v[4]; /* a polygon's corners */
    unsigned char pad48[0x68];
    CVECTOR rgb; /* a shaded corner's colour, faded once */
    unsigned char padB4[0x5C];
    VECTOR side[2]; /* a cut triangle's sides from its third corner, flat */
    unsigned char uv[4][2]; /* a polygon's texture corners, cut to what is drawn */
    HadesRgb base; /* the shaded quads' colour */
    HadesRgb far; /* and the one they fade to */
} HadesModel;
#define MODEL_PAD ((HadesModel *)0x1F800000)

/* The scratchpad while a ring, a band or a trail is drawn: the ring of points round center (hades_ring_points, projected to
 * hades_ring_xy, the last ring's to hades_ring_xy_prev), or three points projected at once (sxy); depths, colours faded from col
 * toward far (out, and the last ring's), the same for a band's other edge, the turn and its matrix. */
typedef struct {
    unsigned char pad0[0x1C];
    long z, z_prev; /* the ring's depth, and the last ring's */
    long pad24;
    SVECTOR a, b;
    SVECTOR center;
    long pad40[2];
    SVECTOR p0, p1, p2; /* hades_ring_build's radius, and turned round the ring */
    long pad60[2];
    long sxy[3];
    long pad74[5];
    long sxy_prev[3];
    long pad94[5];
    HadesRgb far, col, out, out_prev;
    HadesRgb far2, col2, out2, out2_prev;
    SVECTOR rot;
    MATRIX m;
} HadesScratch;
#define S ((HadesScratch *)0x1F800000)

#define DRAW_PAD ((BattleDraw *)0x1F800000)

/* A trail: a ring of the last size points (each a pointer into the trail's own history, hades_trail_points), tail the
 * oldest, last the slot pushed last. */
typedef struct {
    int head, tail, count, size, last;
    SVECTOR *items[64];
} HadesTrail;

/* The camera script's task. */
typedef struct {
    short state, frame;
    int pad4[2];
    short *script;
    MATRIX *m; /* the script's points are under it; none: in the world */
    short actor; /* followed when a script names actor 0 */
} HadesCamTask;

/* A camera point the script moves (0x2C bytes): the eye or what it looks at, in the script's matrix, or relative to
 * an actor (its bone, or its place). */
typedef struct {
    short op; /* the move under way: 2 at a speed, 3 round the other point, 4 speeding up, 5 eased, 9 not applied */
    short frames; /* left of it */
    int t, dt; /* op 3's distance from the other point, op 5's progress (0x1000 the whole way) */
    short actor, bone; /* -1 none */
    SVECTOR pos;
    SVECTOR a; /* op 3's centre, op 4's speed-up, op 5's start */
    SVECTOR v; /* its speed, or op 5's way */
    short curve; /* op 5's, as hades_ease takes it */
    short pad2A;
} HadesCam;

/* A model rising out of the ground: drawn only above limit. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC[6];
    short limit, speed;
} HadesRise;

/* A task counting frames. */
typedef struct {
    short state, frame;
} HadesClock;

/* A task drawing a trail: the trail's ring is fed a point off pos each frame (turned by turn, radius out) and drawn
 * for 40 frames while pos rises by rise and turn turns by spin. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC;
    short turn;
    short pad10;
    short spin;
    short radius;
    short pad16;
    short rise;
    short pad1A;
    short trail;
} HadesTrailTask;

/* A flame: two flipbook sheets (turned a or b half-turns) and the glow model over them, fading in over 8 frames and
 * out over the last 8 of its table's length, the glow flickering with angle. */
typedef struct {
    short state, frame;
    short pad4[8];
    short a, b;
    short phase;
    short angle;
    short id;
} HadesFlame;

/* A mote of the smoke (0x18 bytes, 300 for each emitter from hades_work): it drifts by dx, dz, slowing by an eighth
 * a frame, and grows for 15 frames. */
typedef struct {
    short state, frame;
    short x, y, z;
    short padA;
    short dx;
    short padE;
    short dz;
    short pad12[2];
    short size;
} HadesSmoke;

/* The smoke's emitter: rate motes a frame (to 25) thrown round pos at speed, speed slowing by slow. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC;
    short speed;
    short pad10;
    short slow;
    short pad14[2];
    short rate;
    short pad1A;
    short id;
} HadesEmitter;

/* The turning model: turn turns by spin (slowing by an eighth a frame), scale grows by dscale. */
typedef struct {
    short state, frame;
    short pad4[4];
    short c, turn, spin, grow, d, dd, scale, dscale;
} HadesSpin;

/* The second burst's glow: its tilt rocks with wave. */
typedef struct {
    short state, frame;
    short pad4[4];
    short tilt;
    short padE[2];
    short wave;
} HadesGlow;

/* A pillar of hades_pillar_task. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC;
    short dy;
    short pad10[4];
    short anim, danim;
    short id;
    short until;
} HadesPillar;

/* A task as the task that starts it fills it. */
typedef union {
    HadesFlame flame;
    HadesGlow glow;
    HadesSpin spin;
    HadesEmitter smoke;
    HadesPillar pillar;
} HadesStart;

/* A wave of hades_wave_task. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC;
    short turn;
    short pad10[2];
    short width, dwidth;
    short depth;
    short rise;
    short trail;
    short life;
} HadesWave;

/* A colour two halves of which fade into each other: red and green, blue and the code. */
typedef union {
    unsigned int rgb;
    struct {
        short red, blue;
    } half;
} HadesFade;

/* An ember flying up off the ground and out, slowing, shrinking. */
typedef struct {
    short state, frame;
    short x, y, z;
    short shrink;
    short vx, vy, vz;
    short fall; /* added to vy, growing for 5 frames */
    short colour; /* into hades_ember_colours */
    short size;
} HadesEmber;

/* A mote drawn along the two attractors nearest it, its colour fading between red and blue; state counts up from a
 * random start, its low 4 bits the sprite's frame, until it passes until and its frame wraps. */
typedef struct {
    short state, until;
    short x, y, z;
    short padA;
    HadesFade colour;
    short step; /* of the fade */
    short to_red; /* the fade's way */
    short slow; /* the attractors' pull divided by it */
    short size;
} HadesMote;

/* A flake like an ember that fades like a mote. */
typedef struct {
    short state, frame;
    short x, y, z;
    short grow;
    short vx, vy, vz;
    short fall;
    HadesFade colour;
    short step, to_red;
    short pad1C;
    short size;
} HadesFlake;

/* What the effect keeps in its texture's place once the texture is in VRAM: first the smoke of five emitters, later
 * the attractors' motes; the embers and the flakes. */
typedef struct {
    union {
        HadesSmoke smoke[5 * 300];
        HadesMote motes[430];
    } pool;
    HadesEmber embers[200];
    HadesFlake flakes[300];
} HadesWork;

/* An attractor of the motes: where, and the way it pulls. */
typedef struct {
    SVECTOR pos, dir;
} HadesFlow;

/* The scratchpad while the motes are drawn: the two attractors nearest a mote, the view, a mote's scale and place,
 * its sprite and the attractors. */
typedef struct {
    int best, second;
    int pad8[2];
    int best_i, second_i;
    int pad18[2];
    MATRIX view;
    MATRIX scale;
    MATRIX place;
    BattleSpriteSet sprite;
    HadesFlow flow[20];
} HadesMotePad;
#define MOTE_PAD ((HadesMotePad *)0x1F800000)

/* A flame wisp (hades_wave_task's, and the column's): a trail of rings turning about pos, rising by rise, width
 * growing by grow for half of life frames then shrinking. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC;
    short turn;
    short pad10[2];
    short width, grow;
    short radius, rise;
    short trail, life;
} HadesWisp;

/* The wisps' spawner: count of them a frame, one more every 3 frames. */
typedef struct {
    short state, frame;
    short pad4[13];
    short count;
} HadesWisps;

/* A ring on the ground, turned and spread on y. */
typedef struct {
    short state, frame;
    short pad4[5];
    short turn;
    short pad10[2];
    short size, grow;
} HadesRing;

/* A pillar on a target: a model turning by spin and growing, its colour cycling through hades_pillar_colours every period
 * frames; also a target's task starting them at pos, spread over size. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC;
    short turn;
    short pad10;
    short spin;
    short size, grow;
    short phase, period;
    short pad1C[2];
} HadesTargetPillar;

/* The run's task: at the targets' middle. */
typedef struct {
    short state, frame;
    SVECTOR pos;
} HadesRun;

/* BATTLE.X's BattleHitRequest as this file fills it: a place, signed. */
typedef struct {
    short actor, pad2;
    short x4, x6, x8, padA;
    void *dest;
    short x10, pad12;
} HadesHitRequest;

typedef struct {
    unsigned char r, g, b, pad;
} HadesFog;
extern HadesFog hades_fog_color; /* the fog colour this effect gives the stage, copied whole */
extern short D_800D3544, D_800D3546; /* the renderer's two counters */
extern SVECTOR D_80158D00, D_801031E8; /* the battle camera's eye and target */
extern short D_80162084; /* the projection's distance */

extern unsigned char hades_texture[]; /* the texture */
extern unsigned short hades_ember_palette[15]; /* in it: the embers' palette */
extern unsigned char hades_mote_sprites[], hades_ring_model[], hades_target_pillar_model[];
extern unsigned char hades_burst_glow_model[], hades_burst_glow_model2[]; /* the glow's two models */
extern unsigned char hades_flame_glow_model[]; /* the glow */
extern unsigned int hades_spin_model[]; /* the turning model */
extern unsigned int hades_pillar_model[]; /* the pillar */
extern unsigned char hades_result[];
extern MATRIX D_801F0C60, hades_grow_matrix;
extern SVECTOR D_801F0CA0; /* the stage's turn */
extern unsigned int hades_ember_colours[16]; /* the embers' colours */
extern HadesFlow hades_flows[20];
extern unsigned int hades_pillar_colours[4]; /* the pillars' colours */
extern short hades_camera_script[]; /* the camera script */
extern int hades_flame_flicker[4]; /* by flame: its flicker's step */
extern int hades_flame_turns[4]; /* by flame: its turn */
extern int hades_flame_lengths[4]; /* by flame: its length */
extern BattleSpriteSet hades_flame_sheets; /* the flame's sheets */
extern MATRIX hades_flame_glow_scale; /* the glow's scale */
extern int hades_flame_frames[4]; /* the frames a flame starts, the last also the end */
extern int hades_smoke_trail_turns[2]; /* by trail: its turn */
extern long hades_smoke_trail_colors, D_801F1020, D_801F1024, D_801F1028; /* the smoke trail's colours */
extern int hades_smoke_trail_frames[2]; /* the frames a trail starts, the last also the end */
extern BattleSpriteSet hades_mote_sheet; /* a mote */
extern MATRIX hades_mote_matrix; /* a mote's scale */
extern BattleSpriteSet hades_pillar_mote_sheet; /* a pillar's mote */
extern MATRIX hades_pillar_mote_matrix; /* a pillar's mote's scale */
extern int hades_pillar_widths[4], hades_pillar_heights[4]; /* by pillar: its width and height */
extern int hades_pillar_turns[4]; /* by pillar: its turn */
extern int hades_pillar_rise_frames[4]; /* by pillar: how long it rises */
extern int hades_pillar_x[4], hades_pillar_z[4], hades_pillar_y[4]; /* by pillar: where it starts */
extern int hades_pillar_frames[4]; /* the frames a pillar starts, the last also the end */
extern int hades_burst_flame_x[4], hades_burst_flame_z[4]; /* by flame of the second burst: where it stands */
extern int hades_burst_flame_flicker[4]; /* by flame of the second burst: its flicker's step */
extern BattleSpriteSet hades_burst_flame_sheets; /* the second burst's flame sheets */
extern MATRIX hades_burst_glow_scale; /* its glow's scale */
extern long hades_wave_color, hades_wave_far_color; /* the waves' colour and far colour */
extern CVECTOR hades_column_flash, hades_column_fade_to, hades_column_colour, hades_column_far; /* the column's far colour, and its colours */
extern BattleSpriteSet hades_ember; /* an ember */
extern MATRIX hades_ember_matrix;
extern RECT hades_ember_palette_rect; /* the embers' palette in VRAM */
extern BattleSpriteSet hades_flake; /* a flake */
extern MATRIX hades_flake_matrix;
extern HadesCam hades_camera_eye, hades_camera_target; /* the camera's eye and what it looks at */
extern HadesCam *hades_camera_point, *hades_camera_other; /* the point a script step moves, and the other */
extern HadesWork *hades_work;
extern int hades_targets; /* the targets */
extern int hades_attacker; /* the attacker */
extern int hades_trails_used; /* the trails in use */
extern HadesTrail hades_trails[32];
extern SVECTOR hades_trail_points[][64]; /* the trails' histories */
extern SVECTOR hades_ring_points[32]; /* a ring's points, pad their depth */
extern long hades_ring_xy[64], hades_ring_xy_prev[64]; /* a ring's points on screen, and the last ring's */
extern int hades_mote_reach; /* how far out the motes start */
extern int hades_hit_flag; /* negative from the hit on: the rings and embers end */
extern MATRIX D_801F78D8, hades_spin_model_matrix, hades_burst_glow_matrix, D_801F7938, D_801F7958;
extern unsigned short hades_ember_palettes[16][16]; /* the embers' palette, turned a step a row */
extern short hades_script_vars[]; /* the camera script's variables */

int abs(int x);
BattleHitRequest *battle_new_hit_request(int kind);

void hades_axis_matrix(int angle, MATRIX *m, VECTOR *axis);
int hades_ease(int x, int k);
void hades_camera_task(void);
void hades_fog_in_task(void);
void hades_fog_out_task(void);
void hades_flame_task(void);
void hades_flames_task(void);
void hades_smoke_trail_task(void);
void hades_smoke_trails_task(void);
void hades_smoke_task(void);
void hades_spin_model_task(void);
void hades_spin_start_task(void);
void hades_pillars_task(void);
void hades_burst_flame_task(void);
void hades_burst_glow_task(void);
void hades_burst_task(void);
void hades_wave_task(void);
void hades_wisps_task(void);
void hades_draw_motes(HadesMote *motes, HadesMotePad *pad);
void hades_target_pillar_unused(int target);
void hades_setup_task(void);
void hades_begin(int targets, int attacker);

unsigned char *hades_start(int targets, int attacker)
{
    hades_begin(targets, attacker);
    return hades_result;
}

/* The turn from a to b: their cross product, normalised into axis, and the angle between them. */
int hades_turn_between(VECTOR *a, VECTOR *b, VECTOR *axis)
{
    VECTOR unused; /* the game's frame has room for one */
    int dot = (a->vx * b->vx + a->vy * b->vy + a->vz * b->vz) >> 12;
    int angle;

    OuterProduct12(a, b, axis);
    angle = ratan2(SquareRoot12((axis->vx * axis->vx + axis->vy * axis->vy + axis->vz * axis->vz) >> 12), dot);
    VectorNormal(axis, axis);
    return angle;
}

/* The matrix turning by angle round axis. */
/* 0x1000 sits in a variable of its own: as a constant GCC gives it the register x gets in the game. */
void hades_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
{
    int s = rsin(angle);
    int c = rcos(angle);
    int x = axis->vx;
    int y = axis->vy;
    int z = axis->vz;
    int one = 0x1000;
    int xx = x * x >> 12;
    int yy = y * y >> 12;
    int zz = z * z >> 12;
    m->m[0][0] = xx + ((one - xx) * c >> 12);
    m->m[0][1] = ((x * y >> 12) * (one - c) >> 12) - (z * s >> 12);
    m->m[0][2] = ((x * z >> 12) * (one - c) >> 12) + (y * s >> 12);
    m->m[1][0] = ((x * y >> 12) * (one - c) >> 12) + (z * s >> 12);
    m->m[1][1] = yy + ((one - yy) * c >> 12);
    m->m[1][2] = ((y * z >> 12) * (one - c) >> 12) - (x * s >> 12);
    m->m[2][0] = ((x * z >> 12) * (one - c) >> 12) - (y * s >> 12);
    m->m[2][1] = ((y * z >> 12) * (one - c) >> 12) + (x * s >> 12);
    m->m[2][2] = zz + ((one - zz) * c >> 12);
}

/* Moves p onto the plane through o with normal n. */
void hades_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
{
    VECTOR d;
    int dot;

    d.vx = p->vx - o->vx;
    d.vy = p->vy - o->vy;
    d.vz = p->vz - o->vz;
    dot = (n->vx * d.vx + n->vy * d.vy + n->vz * d.vz) >> 12;
    p->vx -= dot * n->vx >> 12;
    p->vy -= dot * n->vy >> 12;
    p->vz -= dot * n->vz >> 12;
}

/* How far below a, along up, the plane through b with normal n is. */
short hades_plane_drop(SVECTOR *a, SVECTOR *b, VECTOR *n)
{
    VECTOR up;
    int da, db;

    up.vx = 0;
    up.vy = -0x1000;
    up.vz = 0;
    da = a->vx * n->vx + a->vy * n->vy + a->vz * n->vz;
    db = b->vx * n->vx + b->vy * n->vy + b->vz * n->vz;
    return (db - da) / ((up.vx * n->vx + up.vy * n->vy + up.vz * n->vz) >> 12);
}

/* Draws a model's textured triangles whose first corner is above limit (y under it). */
unsigned short *hades_draw_ft3_above(HadesModel *m, unsigned char *verts, unsigned short *list, int limit)
{
    HadesTexTri *t = (HadesTexTri *)(list + 2);
    int count = list[0];
    POLY_FT3 *poly = (POLY_FT3 *)m->packet;
    int shift = 14 - m->depth;
    int i, grey;

    for (i = 0; i < count; i++, t++) {
        m->v[0] = *(SVECTOR *)(verts + t->v[0]);
        if (m->v[0].vy >= limit)
            continue;
        m->v[1] = *(SVECTOR *)(verts + t->v[1]);
        m->v[2] = *(SVECTOR *)(verts + t->v[2]);
        gte_ldv3(&m->v[0], &m->v[1], &m->v[2]);
        gte_rtpt();
        grey = t->shade & 0xFF;
        *(unsigned int *)&poly->r0 = grey << 16 | grey << 8 | grey;
        poly->tpage = m->tpage;
        poly->clut = t->clut;
        *(unsigned short *)&poly->u0 = t->uv0;
        *(unsigned short *)&poly->u1 = t->uv1;
        *(unsigned short *)&poly->u2 = t->uv2;
        setlen(poly, 7);
        poly->code = 0x24;
        gte_stflg(&m->flag);
        if (m->flag & 0x60000)
            continue;
        gte_nclip();
        gte_stopz(&m->opz);
        if (m->opz <= 0)
            continue;
        gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
        gte_avsz3();
        gte_stotz(&m->otz);
        addPrim(m->ot + (m->otz >> shift), poly);
        poly++;
    }
    m->packet = (unsigned int *)poly;
    return (unsigned short *)t;
}

/* The same for the textured quads, cut where they cross limit: a quad's first two corners and its last two each
 * stand on one side of it. */
unsigned short *hades_draw_ft4_above(HadesModel *m, unsigned char *verts, unsigned short *list, int limit);

#ifdef NON_MATCHING
/* Register allocation: the game keeps y0 in a2 and needs no s3; this C one register more, its uv sums scheduled
 * later (a dozen orders tried). */
unsigned short *hades_draw_ft4_above(HadesModel *m, unsigned char *verts, unsigned short *list, int limit)
{
    HadesTexQuad *t = (HadesTexQuad *)(list + 2);
    int count = *(int *)list;
    POLY_FT4 *poly = (POLY_FT4 *)m->packet;
    int shift = 14 - m->depth;
    int i, grey, y0, y2, below;

    for (i = 0; i < count; i++, t++) {
        m->v[0] = *(SVECTOR *)(verts + t->v[0]);
        m->v[1] = *(SVECTOR *)(verts + t->v[1]);
        m->v[2] = *(SVECTOR *)(verts + t->v[2]);
        m->v[3] = *(SVECTOR *)(verts + t->v[3]);
        y0 = m->v[0].vy;
        y2 = m->v[2].vy;
        below = y0 >= limit;
        if (y2 >= limit)
            below |= 2;
        if (below == 3)
            continue;
        *(unsigned short *)m->uv[0] = t->uv0;
        *(unsigned short *)m->uv[1] = t->uv1;
        *(unsigned short *)m->uv[2] = t->uv2;
        *(unsigned short *)m->uv[3] = t->uv3;
        if (below == 1) {
            m->v[0].vy = m->v[1].vy = limit + 1;
            m->uv[0][1] = m->uv[2][1] + (limit - y2) * (m->uv[0][1] - m->uv[2][1]) / (y0 - y2);
            m->uv[1][1] = m->uv[3][1] + (limit - y2) * (m->uv[1][1] - m->uv[3][1]) / (y0 - y2);
        } else if (below == 2) {
            m->v[2].vy = m->v[3].vy = limit + 1;
            m->uv[2][1] = m->uv[0][1] + (limit - y0) * (m->uv[2][1] - m->uv[0][1]) / (y2 - y0);
            m->uv[3][1] = m->uv[1][1] + (limit - y0) * (m->uv[3][1] - m->uv[1][1]) / (y2 - y0);
        }
        gte_ldv3(&m->v[0], &m->v[1], &m->v[2]);
        gte_rtpt();
        grey = t->shade & 0xFF;
        *(unsigned int *)&poly->r0 = grey << 16 | grey << 8 | grey;
        poly->tpage = m->tpage;
        poly->clut = t->clut;
        *(unsigned short *)&poly->u0 = *(unsigned short *)m->uv[0];
        *(unsigned short *)&poly->u1 = *(unsigned short *)m->uv[1];
        *(unsigned short *)&poly->u2 = *(unsigned short *)m->uv[2];
        setlen(poly, 9);
        poly->code = 0x2C;
        *(unsigned short *)&poly->u3 = *(unsigned short *)m->uv[3];
        gte_stflg(&m->flag);
        if (m->flag & 0x60000)
            continue;
        gte_nclip();
        gte_stopz(&m->opz);
        if (m->opz <= 0)
            continue;
        gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
        gte_ldv0(&m->v[3]);
        gte_rtps();
        gte_stsxy(&poly->x3);
        gte_avsz4();
        gte_stotz(&m->otz);
        addPrim(m->ot + (m->otz >> shift), poly);
        poly++;
    }
    m->packet = (unsigned int *)poly;
    return (unsigned short *)t;
}
#else
INCLUDE_ASM("asm/magic/hades/nonmatchings/hades", hades_draw_ft4_above);
#endif

/* Draws a model above limit (y under it), its lists on the scratchpad's stack. */
unsigned int *hades_draw_model_above(HadesModel *m, int limit)
{
    unsigned char *verts = (unsigned char *)(m->model + 1);
    unsigned short *p = (unsigned short *)(verts + m->model[0]);

    m->tpage = p[1];
    SetSpadStack(0x1F8003FC);
    p = hades_draw_ft3_above(m, verts, p, limit);
    hades_draw_ft4_above(m, verts, p, limit);
    ResetSpadStack();
    return m->packet;
}

/* Draws a model's textured triangles, those longer than len from their third corner cut to len (flat, in x and z). */
unsigned short *hades_draw_ft3_cut(HadesModel *m, unsigned char *verts, unsigned short *list, int len);

#ifdef NON_MATCHING
/* Scheduling: the game adds each cut uv right after its divide, into a2, a1, a0, v1; this C after all four (same
 * count; locals, orders and char sums tried). */
unsigned short *hades_draw_ft3_cut(HadesModel *m, unsigned char *verts, unsigned short *list, int len)
{
    HadesTexTri *t = (HadesTexTri *)(list + 2);
    int count = list[0];
    POLY_FT3 *poly = (POLY_FT3 *)m->packet;
    int shift = 14 - m->depth;
    int i, grey, len0, len1;

    for (i = 0; i < count; i++, t++) {
        m->v[0] = *(SVECTOR *)(verts + t->v[0]);
        m->v[1] = *(SVECTOR *)(verts + t->v[1]);
        m->v[2] = *(SVECTOR *)(verts + t->v[2]);
        *(unsigned short *)m->uv[0] = t->uv0;
        *(unsigned short *)m->uv[1] = t->uv1;
        *(unsigned short *)m->uv[2] = t->uv2;
        m->side[0].vx = m->v[0].vx - m->v[2].vx;
        m->side[0].vy = 0;
        m->side[0].vz = m->v[0].vz - m->v[2].vz;
        len0 = SquareRoot0(VectorNormal(&m->side[0], &m->side[0]));
        m->side[1].vx = m->v[1].vx - m->v[2].vx;
        m->side[1].vy = 0;
        m->side[1].vz = m->v[1].vz - m->v[2].vz;
        len1 = SquareRoot0(VectorNormal(&m->side[1], &m->side[1]));
        if (len < len0) {
            m->v[0].vx = m->v[2].vx + (len * m->side[0].vx >> 12);
            m->v[0].vz = m->v[2].vz + (len * m->side[0].vz >> 12);
            m->v[1].vx = m->v[2].vx + (len * m->side[1].vx >> 12);
            m->v[1].vz = m->v[2].vz + (len * m->side[1].vz >> 12);
            m->uv[0][0] = m->uv[2][0] + len * (m->uv[0][0] - m->uv[2][0]) / len0;
            m->uv[0][1] = m->uv[2][1] + len * (m->uv[0][1] - m->uv[2][1]) / len0;
            m->uv[1][0] = m->uv[2][0] + len * (m->uv[1][0] - m->uv[2][0]) / len1;
            m->uv[1][1] = m->uv[2][1] + len * (m->uv[1][1] - m->uv[2][1]) / len1;
        }
        gte_ldv3(&m->v[0], &m->v[1], &m->v[2]);
        gte_rtpt();
        grey = t->shade & 0xFF;
        *(unsigned int *)&poly->r0 = grey << 16 | grey << 8 | grey;
        poly->tpage = m->tpage;
        poly->clut = t->clut;
        *(unsigned short *)&poly->u0 = *(unsigned short *)m->uv[0];
        *(unsigned short *)&poly->u1 = *(unsigned short *)m->uv[1];
        setlen(poly, 7);
        poly->code = 0x24;
        *(unsigned short *)&poly->u2 = *(unsigned short *)m->uv[2];
        gte_stflg(&m->flag);
        if (m->flag & 0x60000)
            continue;
        gte_nclip();
        gte_stopz(&m->opz);
        if (m->opz <= 0)
            continue;
        gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
        gte_avsz3();
        gte_stotz(&m->otz);
        addPrim(m->ot + (m->otz >> shift), poly);
        poly++;
    }
    m->packet = (unsigned int *)poly;
    return (unsigned short *)t;
}
#else
INCLUDE_ASM("asm/magic/hades/nonmatchings/hades", hades_draw_ft3_cut);
#endif

/* Draws a model's textured quads. */
unsigned short *hades_draw_ft4(HadesModel *m, unsigned char *verts, unsigned short *list, int len)
{
    HadesTexQuad *t = (HadesTexQuad *)(list + 2);
    int count = *(int *)list;
    POLY_FT4 *poly = (POLY_FT4 *)m->packet;
    int shift = 14 - m->depth;
    int i, grey;

    for (i = 0; i < count; i++, t++) {
        m->v[0] = *(SVECTOR *)(verts + t->v[0]);
        m->v[1] = *(SVECTOR *)(verts + t->v[1]);
        m->v[2] = *(SVECTOR *)(verts + t->v[2]);
        m->v[3] = *(SVECTOR *)(verts + t->v[3]);
        gte_ldv3(&m->v[0], &m->v[1], &m->v[2]);
        gte_rtpt();
        grey = t->shade & 0xFF;
        *(unsigned int *)&poly->r0 = grey << 16 | grey << 8 | grey;
        poly->tpage = m->tpage;
        poly->clut = t->clut;
        *(unsigned short *)&poly->u0 = t->uv0;
        *(unsigned short *)&poly->u1 = t->uv1;
        *(unsigned short *)&poly->u2 = t->uv2;
        *(unsigned short *)&poly->u3 = t->uv3;
        setlen(poly, 9);
        poly->code = 0x2C;
        gte_stflg(&m->flag);
        if (m->flag & 0x60000)
            continue;
        gte_nclip();
        gte_stopz(&m->opz);
        if (m->opz <= 0)
            continue;
        gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
        gte_ldv0(&m->v[3]);
        gte_rtps();
        gte_stsxy(&poly->x3);
        gte_avsz4();
        gte_stotz(&m->otz);
        addPrim(m->ot + (m->otz >> shift), poly);
        poly++;
    }
    m->packet = (unsigned int *)poly;
    return (unsigned short *)t;
}

/* Draws a model, its triangles cut to len, its lists on the scratchpad's stack. */
unsigned int *hades_draw_model_cut(HadesModel *m, int len)
{
    unsigned char *verts = (unsigned char *)(m->model + 1);
    unsigned short *p = (unsigned short *)(verts + m->model[0]);

    m->tpage = p[1];
    SetSpadStack(0x1F8003FC);
    p = hades_draw_ft3_cut(m, verts, p, len);
    hades_draw_ft4(m, verts, p, len);
    ResetSpadStack();
    return m->packet;
}

/* Draws a model's shaded quads, two-sided and semi-transparent: each corner the model's colour faded toward black by
 * its byte, then toward the far colour by dp. */
unsigned short *hades_draw_g4_faded(HadesModel *m, unsigned char *verts, unsigned short *list, int dp)
{
    int count = *(int *)list;
    int i, k;
    POLY_G4 *poly = (POLY_G4 *)m->packet;
    int shift = 14 - m->depth;
    HadesQuad *t = (HadesQuad *)(list + 2);

    for (i = 0; i < count; i++, t++) {
        m->v[0] = *(SVECTOR *)(verts + t->v[0]);
        m->v[1] = *(SVECTOR *)(verts + t->v[1]);
        m->v[2] = *(SVECTOR *)(verts + t->v[2]);
        m->v[3] = *(SVECTOR *)(verts + t->v[3]);
        gte_ldv3(&m->v[0], &m->v[1], &m->v[2]);
        gte_rtpt();
        gte_nclip();
        gte_stopz(&m->opz);
        if (!m->opz)
            continue;
        gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
        gte_ldv0(&m->v[3]);
        gte_rtps();
        gte_stsxy(&poly->x3);
        gte_avsz4();
        gte_stotz(&m->otz);
        if (t->c[0][0]) {
            k = 0x1000 - (t->c[0][0] << 5);
            SetFarColor(0, 0, 0);
            gte_ldrgb(&m->base);
            gte_lddp(k);
            gte_dpcs();
            gte_strgb(&m->rgb);
            SetFarColor(m->far.c.r, m->far.c.g, m->far.c.b);
            gte_ldrgb(&m->rgb);
            gte_lddp(dp);
            gte_dpcs();
            gte_strgb(&poly->r0);
        } else
            *(unsigned int *)&poly->r0 = 0;
        if (t->c[1][0]) {
            k = 0x1000 - (t->c[1][0] << 5);
            SetFarColor(0, 0, 0);
            gte_ldrgb(&m->base);
            gte_lddp(k);
            gte_dpcs();
            gte_strgb(&m->rgb);
            SetFarColor(m->far.c.r, m->far.c.g, m->far.c.b);
            gte_ldrgb(&m->rgb);
            gte_lddp(dp);
            gte_dpcs();
            gte_strgb(&poly->r1);
        } else
            *(unsigned int *)&poly->r1 = 0;
        if (t->c[2][0]) {
            k = 0x1000 - (t->c[2][0] << 5);
            SetFarColor(0, 0, 0);
            gte_ldrgb(&m->base);
            gte_lddp(k);
            gte_dpcs();
            gte_strgb(&m->rgb);
            SetFarColor(m->far.c.r, m->far.c.g, m->far.c.b);
            gte_ldrgb(&m->rgb);
            gte_lddp(dp);
            gte_dpcs();
            gte_strgb(&poly->r2);
        } else
            *(unsigned int *)&poly->r2 = 0;
        if (t->c[3][0]) {
            k = 0x1000 - (t->c[3][0] << 5);
            SetFarColor(0, 0, 0);
            gte_ldrgb(&m->base);
            gte_lddp(k);
            gte_dpcs();
            gte_strgb(&m->rgb);
            SetFarColor(m->far.c.r, m->far.c.g, m->far.c.b);
            gte_ldrgb(&m->rgb);
            gte_lddp(dp);
            gte_dpcs();
            gte_strgb(&poly->r3);
        } else
            *(unsigned int *)&poly->r3 = 0;
        setlen(poly, 8);
        poly->code = 0x3A;
        addPrim(m->ot + (m->otz >> shift), poly);
        poly++;
    }
    m->packet = (unsigned int *)poly;
    return (unsigned short *)t;
}

/* Draws a model's shaded quads (its first three lists are empty), its lists on the scratchpad's stack. */
unsigned int *hades_draw_model_faded(HadesModel *m, int dp)
{
    unsigned char *verts = (unsigned char *)(m->model + 1);
    unsigned short *p = (unsigned short *)(verts + m->model[0]);

    m->tpage = *(unsigned int *)p & 0xFFFF0000;
    SetSpadStack(0x1F8003FC);
    hades_draw_g4_faded(m, verts, p + 6, dp);
    ResetSpadStack();
    return m->packet;
}

/* The camera script's next value: negative, one of its variables. */
int hades_script_value(short **pc)
{
    int v = *(*pc)++;

    if (v < 0)
        v = hades_script_vars[-v];
    return v;
}

/* Eases x (0-0x1000): each 0x100 of k folds it through a quarter sine (k negative: from the other end), the low byte
 * blends the last fold with x. */
/* The blend goes through x before the return: returned directly, x0 outlives x and cse makes it the copy the
 * other way's 0x1000 - x reads, where the game reads x in a0. */
int hades_ease(int x, int k)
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
    x = (x * n + x0 * (0x100 - n)) >> 8;
    return x;
}

/* Kujata's camera task, but op 3 projects the other point by this point's frames, not its own (as the game). */
/* Runs the camera script: each step (a word: the op, 0x40 for the eye) sets up a move of one point, read until both
 * points have frames to go; then moves them a frame and sets the battle camera from them. */
void hades_camera_task(void)
{
    HadesCamTask *t = (HadesCamTask *)&D_80162978[D_8015169C];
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
        hades_camera_target.actor = hades_camera_eye.actor = -1;
        hades_camera_eye.frames = 0;
        hades_camera_target.frames = 0;
        t->frame = 1;
    }
    while (!hades_camera_eye.frames || !hades_camera_target.frames) {
        op = *t->script++;
        if (op & 0x40) {
            hades_camera_point = &hades_camera_eye;
            hades_camera_other = &hades_camera_target;
        } else {
            hades_camera_point = &hades_camera_target;
            hades_camera_other = &hades_camera_eye;
        }
        hades_camera_point->op = op & 0xFF3F;
        switch ((short)(op & 0xFF3F)) {
        case 1:
            hades_camera_point->pos.vx = *t->script++;
            hades_camera_point->pos.vy = *t->script++;
            hades_camera_point->pos.vz = *t->script++;
            break;
        case 2:
            hades_camera_point->frames = hades_script_value(&t->script);
            hades_camera_point->v.vx = (*t->script++ - hades_camera_point->pos.vx) / hades_camera_point->frames;
            hades_camera_point->v.vy = (*t->script++ - hades_camera_point->pos.vy) / hades_camera_point->frames;
            hades_camera_point->v.vz = (*t->script++ - hades_camera_point->pos.vz) / hades_camera_point->frames;
            break;
        case 3:
            d->vx = hades_camera_other->pos.vx - hades_camera_point->pos.vx;
            d->vy = hades_camera_other->pos.vy - hades_camera_point->pos.vy;
            d->vz = hades_camera_other->pos.vz - hades_camera_point->pos.vz;
            hades_camera_point->t = SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz);
            hades_camera_point->a = hades_camera_point->pos;
            hades_camera_point->frames = hades_script_value(&t->script);
            d->vx = *t->script++;
            d->vy = *t->script++;
            d->vz = *t->script++;
            hades_camera_point->v.vx = (d->vx - hades_camera_point->pos.vx) / hades_camera_point->frames;
            hades_camera_point->v.vy = (d->vy - hades_camera_point->pos.vy) / hades_camera_point->frames;
            hades_camera_point->v.vz = (d->vz - hades_camera_point->pos.vz) / hades_camera_point->frames;
            if (hades_camera_other->op == 2) {
                p->vx = hades_camera_other->pos.vx + hades_camera_other->v.vx * hades_camera_point->frames;
                p->vy = hades_camera_other->pos.vy + hades_camera_other->v.vy * hades_camera_point->frames;
                p->vz = hades_camera_other->pos.vz + hades_camera_other->v.vz * hades_camera_point->frames;
            } else {
                p->vx = hades_camera_other->pos.vx;
                p->vy = hades_camera_other->pos.vy;
                p->vz = hades_camera_other->pos.vz;
            }
            d->vx -= p->vx;
            d->vy -= p->vy;
            d->vz -= p->vz;
            hades_camera_point->dt = (SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz) - hades_camera_point->t) /
                               hades_camera_point->frames;
            break;
        case 4:
            hades_camera_point->frames = hades_script_value(&t->script);
            d->vx = *t->script++ - hades_camera_point->pos.vx;
            d->vy = *t->script++ - hades_camera_point->pos.vy;
            d->vz = *t->script++ - hades_camera_point->pos.vz;
            hades_camera_point->a.vx = (d->vx - hades_camera_point->v.vx * hades_camera_point->frames) * 2 /
                                  (hades_camera_point->frames * hades_camera_point->frames);
            hades_camera_point->a.vy = (d->vy - hades_camera_point->v.vy * hades_camera_point->frames) * 2 /
                                  (hades_camera_point->frames * hades_camera_point->frames);
            hades_camera_point->a.vz = (d->vz - hades_camera_point->v.vz * hades_camera_point->frames) * 2 /
                                  (hades_camera_point->frames * hades_camera_point->frames);
            break;
        case 5:
            hades_camera_point->frames = hades_script_value(&t->script);
            hades_camera_point->curve = *t->script++;
            hades_camera_point->t = 0;
            hades_camera_point->a.vx = hades_camera_point->pos.vx;
            hades_camera_point->a.vy = hades_camera_point->pos.vy;
            hades_camera_point->a.vz = hades_camera_point->pos.vz;
            hades_camera_point->dt = 0x1000 / hades_camera_point->frames;
            hades_camera_point->v.vx = *t->script++ - hades_camera_point->pos.vx;
            hades_camera_point->v.vy = *t->script++ - hades_camera_point->pos.vy;
            hades_camera_point->v.vz = *t->script++ - hades_camera_point->pos.vz;
            break;
        case 6:
            if (!(hades_camera_point->actor = *t->script++))
                hades_camera_point->actor = t->actor;
            hades_camera_point->bone = *t->script++;
            break;
        case 7:
            hades_camera_point->actor = -1;
            break;
        case 0:
        case 9:
            hades_camera_point->frames = hades_script_value(&t->script);
            break;
        case 8:
            D_80162084 = *t->script++;
            break;
        default:
            t->state = -1;
            return;
        }
    }
    hades_camera_point = &hades_camera_eye;
    hades_camera_other = &hades_camera_target;
    for (i = 0; i < 2; i++) {
        switch (hades_camera_point->op) {
        case 4:
            hades_camera_point->v.vx += hades_camera_point->a.vx;
            hades_camera_point->v.vy += hades_camera_point->a.vy;
            hades_camera_point->v.vz += hades_camera_point->a.vz;
        case 2:
            hades_camera_point->pos.vx += hades_camera_point->v.vx;
            hades_camera_point->pos.vy += hades_camera_point->v.vy;
            hades_camera_point->pos.vz += hades_camera_point->v.vz;
            break;
        case 3:
            hades_camera_point->a.vx += hades_camera_point->v.vx;
            hades_camera_point->a.vy += hades_camera_point->v.vy;
            hades_camera_point->a.vz += hades_camera_point->v.vz;
            hades_camera_point->t += hades_camera_point->dt;
            v->vx = hades_camera_other->pos.vx - hades_camera_point->a.vx;
            v->vy = hades_camera_other->pos.vy - hades_camera_point->a.vy;
            v->vz = hades_camera_other->pos.vz - hades_camera_point->a.vz;
            VectorNormalS(v, d);
            hades_camera_point->pos.vx = hades_camera_other->pos.vx - (d->vx * hades_camera_point->t >> 12);
            hades_camera_point->pos.vy = hades_camera_other->pos.vy - (d->vy * hades_camera_point->t >> 12);
            hades_camera_point->pos.vz = hades_camera_other->pos.vz - (d->vz * hades_camera_point->t >> 12);
            break;
        case 5:
            s = hades_ease(hades_camera_point->t += hades_camera_point->dt, hades_camera_point->curve);
            hades_camera_point->pos.vx = hades_camera_point->a.vx + (hades_camera_point->v.vx * s >> 12);
            hades_camera_point->pos.vy = hades_camera_point->a.vy + (hades_camera_point->v.vy * s >> 12);
            hades_camera_point->pos.vz = hades_camera_point->a.vz + (hades_camera_point->v.vz * s >> 12);
            break;
        case 0:
        case 1:
            break;
        }
        hades_camera_point->frames--;
        hades_camera_point = &hades_camera_target;
        hades_camera_other = &hades_camera_eye;
    }
place:
    if (t->m) {
        if (hades_camera_eye.op != 9) {
            SetRotMatrix(t->m);
            SetTransMatrix(t->m);
            if (hades_camera_eye.actor == -1) {
                RotTrans(&hades_camera_eye.pos, v, &flag);
                D_80158D00.vx = v->vx;
                D_80158D00.vy = v->vy;
                D_80158D00.vz = v->vz;
            } else {
                ApplyRotMatrix(&hades_camera_eye.pos, v);
                if (hades_camera_eye.bone != -1) {
                    battle_bone_position(hades_camera_eye.actor, hades_camera_eye.bone, d);
                } else {
                    d->vx = D_801518E4[hades_camera_eye.actor].node.pos.vx;
                    d->vy = D_801518E4[hades_camera_eye.actor].node.pos.vy;
                    d->vz = D_801518E4[hades_camera_eye.actor].node.pos.vz;
                }
                D_80158D00.vx = v->vx + d->vx;
                D_80158D00.vy = v->vy + d->vy;
                D_80158D00.vz = v->vz + d->vz;
                SetRotMatrix(t->m);
                SetTransMatrix(t->m);
            }
        }
        if (hades_camera_target.op == 9)
            return;
        if (hades_camera_target.actor == -1) {
            RotTrans(&hades_camera_target.pos, v, &flag);
            D_801031E8.vx = v->vx;
            D_801031E8.vy = v->vy;
            D_801031E8.vz = v->vz;
        } else {
            ApplyRotMatrix(&hades_camera_target.pos, v);
            if (hades_camera_target.bone != -1) {
                battle_bone_position(hades_camera_target.actor, hades_camera_target.bone, d);
            } else {
                d->vx = D_801518E4[hades_camera_target.actor].node.pos.vx;
                d->vy = D_801518E4[hades_camera_target.actor].node.pos.vy;
                d->vz = D_801518E4[hades_camera_target.actor].node.pos.vz;
            }
            D_801031E8.vx = v->vx + d->vx;
            D_801031E8.vy = v->vy + d->vy;
            D_801031E8.vz = v->vz + d->vz;
        }
    } else {
        if (hades_camera_eye.op != 9)
            D_80158D00 = hades_camera_eye.pos;
        if (hades_camera_target.op != 9)
            D_801031E8 = hades_camera_target.pos;
    }
}

void hades_camera_start(short *script, MATRIX *m, int actor)
{
    HadesCamTask *t = (HadesCamTask *)&D_80162978[battle_task_start(hades_camera_task)];

    t->script = script;
    t->m = m;
    t->actor = actor;
}

/* A band between two rings' two points each, both edges faded i/n of the way to their far colours. */
void hades_band2(HadesScratch *r, int i, int n)
{
    int p = 0x1000 / n * i;
    POLY_G4 *poly;
    unsigned int now, last, now2, last2;
    int z;

    SetFarColor(r->far.c.r, r->far.c.g, r->far.c.b);
    DpqColor(&r->col.c, p, &r->out.c);
    now = r->out.word;
    last = r->out_prev.word;
    SetFarColor(r->far2.c.r, r->far2.c.g, r->far2.c.b);
    DpqColor(&r->col2.c, p, &r->out2.c);
    poly = D_80163C74;
    now2 = r->out2.word;
    last2 = r->out2_prev.word;
    z = (r->z + r->z_prev) >> 3;
    if (z > 0) {
        *(int *)&poly->x0 = r->sxy[0];
        *(int *)&poly->x1 = r->sxy[1];
        *(int *)&poly->x2 = r->sxy_prev[0];
        *(int *)&poly->x3 = r->sxy_prev[1];
        setlen(poly, 8);
        *(unsigned int *)&poly->r1 = now2;
        *(unsigned int *)&poly->r0 = now;
        *(unsigned int *)&poly->r2 = last;
        *(unsigned int *)&poly->r3 = last2;
        poly->code = 0x3A;
        addPrim(&D_801517C0->ot[z], poly);
        poly++;
    }
    D_80163C74 = poly;
}

/* A ring's band to the last ring: count quads round it, faded i/n of the way to the far colour. */
void hades_ring_band(HadesScratch *r, int i, int n, int count)
{
    int j = 0x1000 / n * i; /* the fade, then the point */
    POLY_G4 *poly;
    unsigned int now, last;
    int k, z;

    SetFarColor(r->far.c.r, r->far.c.g, r->far.c.b);
    DpqColor(&r->col.c, j, &r->out.c);
    poly = D_80163C74;
    now = r->out.word;
    last = r->out_prev.word;
    for (j = 0; j < count; j++) {
        k = j + 1;
        if (k >= count)
            k = 0;
        z = (hades_ring_points[j].pad + hades_ring_points[k].pad) >> 3;
        if (z <= 0)
            continue;
        *(int *)&poly->x0 = hades_ring_xy[j];
        *(int *)&poly->x1 = hades_ring_xy[k];
        *(int *)&poly->x2 = hades_ring_xy_prev[j];
        *(int *)&poly->x3 = hades_ring_xy_prev[k];
        setlen(poly, 8);
        *(unsigned int *)&poly->r0 = now;
        *(unsigned int *)&poly->r1 = now;
        *(unsigned int *)&poly->r2 = last;
        *(unsigned int *)&poly->r3 = last;
        poly->code = 0x3A;
        addPrim(&D_801517C0->ot[z], poly);
        poly++;
    }
    D_80163C74 = poly;
}

/* Two bands from a ring's three points to the last ring's, the middle point's edge the second colour. */
void hades_band3(HadesScratch *r, int i, int n)
{
    int p = 0x1000 / n * i;
    POLY_G4 *poly;
    unsigned int now, last, now2, last2;
    int z;

    SetFarColor(r->far.c.r, r->far.c.g, r->far.c.b);
    DpqColor(&r->col.c, p, &r->out.c);
    now = r->out.word;
    last = r->out_prev.word;
    SetFarColor(r->far2.c.r, r->far2.c.g, r->far2.c.b);
    DpqColor(&r->col2.c, p, &r->out2.c);
    poly = D_80163C74;
    now2 = r->out2.word;
    last2 = r->out2_prev.word;
    z = (r->z + r->z_prev) >> 3;
    if (z > 0) {
        *(int *)&poly->x0 = r->sxy[0];
        *(int *)&poly->x1 = r->sxy[2];
        *(int *)&poly->x2 = r->sxy_prev[0];
        *(int *)&poly->x3 = r->sxy_prev[2];
        *(unsigned int *)&poly->r0 = now;
        *(unsigned int *)&poly->r1 = now2;
        *(unsigned int *)&poly->r2 = last;
        *(unsigned int *)&poly->r3 = last2;
        setlen(poly, 8);
        poly->code = 0x3A;
        addPrim(&D_801517C0->ot[z], poly);
        poly++;
        *(int *)&poly->x0 = r->sxy[2];
        *(int *)&poly->x1 = r->sxy[1];
        *(int *)&poly->x2 = r->sxy_prev[2];
        *(int *)&poly->x3 = r->sxy_prev[1];
        *(unsigned int *)&poly->r0 = now2;
        *(unsigned int *)&poly->r1 = now;
        *(unsigned int *)&poly->r2 = last2;
        *(unsigned int *)&poly->r3 = last;
        setlen(poly, 8);
        poly->code = 0x3A;
        addPrim(&D_801517C0->ot[z], poly);
        poly++;
    }
    D_80163C74 = poly;
}

/* A band between two rings' two points each, faded i/n of the way to the far colour. */
void hades_band(HadesScratch *r, int i, int n)
{
    int p = 0x1000 / n * i;
    POLY_G4 *poly;
    unsigned int now, last;
    int z;

    SetFarColor(r->far.c.r, r->far.c.g, r->far.c.b);
    DpqColor(&r->col.c, p, &r->out.c);
    poly = D_80163C74;
    now = r->out.word;
    last = r->out_prev.word;
    z = (r->z + r->z_prev) >> 3;
    if (z > 0) {
        *(int *)&poly->x0 = r->sxy[0];
        *(int *)&poly->x1 = r->sxy[1];
        *(int *)&poly->x2 = r->sxy_prev[0];
        *(int *)&poly->x3 = r->sxy_prev[1];
        setlen(poly, 8);
        *(unsigned int *)&poly->r0 = now;
        *(unsigned int *)&poly->r1 = now;
        *(unsigned int *)&poly->r2 = last;
        *(unsigned int *)&poly->r3 = last;
        poly->code = 0x3A;
        addPrim(&D_801517C0->ot[z], poly);
        poly++;
    }
    D_80163C74 = poly;
}

/* A semi-transparent line from a to b in one colour. */
void hades_line(SVECTOR *a, SVECTOR *b, unsigned int rgb)
{
    LINE_G2 *l = D_80163C74;
    long p, flag;
    int z;

    z = RotTransPers(a, (long *)&l->x0, &p, &flag);
    RotTransPers(b, (long *)&l->x1, &p, &flag);
    setlen(l, 4);
    *(unsigned int *)&l->r0 = rgb;
    *(unsigned int *)&l->r1 = rgb;
    l->code = 0x52;
    addPrim(&D_801517C0->ot[z >> 2], l);
    D_80163C74 = ++l;
}

/* Puts three points on screen: their places at the ring's first three, their depth its. */
void hades_project3(HadesScratch *r, SVECTOR *a, SVECTOR *b, SVECTOR *c)
{
    gte_ldv3(a, b, c);
    gte_rtpt();
    gte_stsxy3(&r->sxy[0], &r->sxy[1], &r->sxy[2]);
    gte_stszotz(&r->z);
}

/* Puts a ring's n points on screen, each one's depth into its pad. */
void hades_ring_project(HadesScratch *r, int n)
{
    int i;

    gte_ldv0(&hades_ring_points[0]);
    gte_rtps();
    gte_stsxy(&hades_ring_xy[0]);
    gte_stszotz(&r->z);
    for (i = 1; i < n; i++) {
        gte_ldv0(&hades_ring_points[i]);
        gte_rtps();
        hades_ring_points[i - 1].pad = r->z;
        gte_stsxy(&hades_ring_xy[i]);
        gte_stszotz(&r->z);
    }
    hades_ring_points[i - 1].pad = r->z;
}

/* A flat ring of n points round pos, radius out. */
void hades_ring_build(HadesScratch *r, SVECTOR *pos, int n, int radius)
{
    int step = 0x1000 / n;
    int i;

    r->p0.vx = r->p0.vy = 0;
    r->p0.vz = radius;
    r->rot.vx = r->rot.vy = r->rot.vz = 0;
    for (i = 0; i < n; i++) {
        r->rot.vy += step;
        RotMatrix(&r->rot, &r->m);
        ApplyMatrixSV(&r->m, &r->p0, &r->p1);
        hades_ring_points[i].vx = pos->vx + r->p1.vx;
        hades_ring_points[i].vy = pos->vy + r->p1.vy;
        hades_ring_points[i].vz = pos->vz + r->p1.vz;
    }
}

/* Empties the 32 trails. */
void hades_trails_clear(void)
{
    int i, j;

    for (i = 0; i < 32; i++) {
        hades_trails[i].head = hades_trails[i].tail = hades_trails[i].count = hades_trails[i].size = 0;
        hades_trails[i].last = -1;
        for (j = 63; j >= 0; j--)
            hades_trails[i].items[j] = 0;
    }
}

/* Adds a point to a trail, dropping its oldest once it holds size. */
void hades_trail_push(HadesTrail *t, SVECTOR *p);

#ifdef NON_MATCHING
/* Two registers swap: the game keeps the old head in v1 (reused for size) and the new one in a2, this C the other
 * way round (a dozen forms tried). */
void hades_trail_push(HadesTrail *t, SVECTOR *p)
{
    int tail = t->tail, max = t->head, count = t->count, head;

    head = max;
    t->last = max;
    max = t->size;
    t->items[head++] = p;
    count++;
    if (head >= max)
        head = 0;
    if (count >= max)
        count = max;
    t->head = head;
    if (head == tail) {
        tail++;
        count--;
        if (tail >= max)
            tail = 0;
    }
    t->tail = tail;
    t->count = count;
    t->size = max;
}
#else
INCLUDE_ASM("asm/magic/hades/nonmatchings/hades", hades_trail_push);
#endif

/* Draws model hades_spin_model, its triangles growing out from their third corners by 64 a frame, for 90 frames. */
void hades_grow_task(void)
{
    HadesClock *t = (HadesClock *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &hades_grow_matrix);
    scale.vx = scale.vy = scale.vz = 0x1000;
    ScaleMatrix(&m, &scale); /* the game's slip: m is never set */
    MODEL_PAD->model = hades_spin_model;
    MODEL_PAD->depth = 12;
    MODEL_PAD->ot = D_801517C0->ot;
    MODEL_PAD->packet = D_80163C74;
    D_80163C74 = hades_draw_model_cut(MODEL_PAD, (t->frame + 1) << 6);
    if (t->frame >= 90)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

/* Draws model hades_pillar_model at pos, only above limit: for 16 frames it rises by speed and the limit sinks as much, so it
 * comes up out of the ground; 40 frames. */
void hades_rise_task(void)
{
    HadesRise *t = (HadesRise *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = 0x1000;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    MODEL_PAD->model = hades_pillar_model;
    MODEL_PAD->depth = 12;
    MODEL_PAD->ot = D_801517C0->ot;
    MODEL_PAD->packet = D_80163C74;
    D_80163C74 = hades_draw_model_above(MODEL_PAD, t->limit);
    if (t->frame >= 40)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame < 16) {
        t->pos.vy += t->speed;
        t->limit -= t->speed;
    }
    t->frame++;
}

/* Unused: a trail drawn as a tube, a ring of 32 points round each of its points, for 40 frames. */
void hades_tube_trail_task(void)
{
    HadesScratch *s = S;
    HadesTrailTask *t = (HadesTrailTask *)&D_80162978[D_8015169C];
    HadesTrail *r = &hades_trails[t->trail];
    SVECTOR *hist = hades_trail_points[t->trail];
    int i, j, k, n, last;

    if (!D_80062D98) {
        hist[r->head] = t->pos;
        hades_trail_push(r, &hist[r->head]);
    }
    if (!t->frame) {
        t->frame++;
        return;
    }
    s->far.word = 0x400202;
    s->col.word = s->out.word = 0x787878;
    i = r->tail;
    last = r->count - 1;
    s->center = *r->items[i];
    hades_ring_build(s, &s->center, 32, t->radius);
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    hades_ring_project(s, 32);
    for (n = 1; n <= last; n++, i++) {
        if (i >= r->size)
            i = 0;
        j = i + 1;
        if (j >= r->size)
            j = 0;
        s->z_prev = s->z;
        s->out_prev.word = s->out.word;
        s->center = *r->items[j];
        for (k = 0; k < 32; k++) {
            hades_ring_xy_prev[k] = hades_ring_xy[k];
            hades_ring_points[k].vy = s->center.vy;
        }
        hades_ring_project(s, 32);
        hades_ring_band(s, n, last, 32);
    }
    if (t->frame >= 40)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vy += t->rise;
    t->frame++;
}

/* Unused: two trails radius and radius + 100 off pos, drawn as a ribbon 360 high between them and the second. */
void hades_twin_trail_task(void)
{
    HadesScratch *s = S;
    HadesTrailTask *t = (HadesTrailTask *)&D_80162978[D_8015169C];
    HadesTrail *r = &hades_trails[t->trail];
    HadesTrail *r2 = &hades_trails[t->trail + 1];
    SVECTOR *hist = hades_trail_points[t->trail];
    int i, j, n, last;

    s->rot.vx = 0;
    s->rot.vy = t->turn;
    s->rot.vz = 0;
    RotMatrix(&s->rot, &s->m);
    if (!D_80062D98) {
        s->a.vx = 0;
        s->a.vy = 0;
        s->a.vz = -t->radius;
        ApplyMatrixSV(&s->m, &s->a, &s->a);
        hist[r->head].vx = t->pos.vx + s->a.vx;
        hist[r->head].vy = t->pos.vy + s->a.vy;
        hist[r->head].vz = t->pos.vz + s->a.vz;
        hades_trail_push(r, &hist[r->head]);
        s->a.vx = 0;
        s->a.vy = 0;
        s->a.vz = -t->radius - 100;
        ApplyMatrixSV(&s->m, &s->a, &s->a);
        hist[r->head].vx = t->pos.vx + s->a.vx;
        hist[r->head].vy = t->pos.vy + s->a.vy;
        hist[r->head].vz = t->pos.vz + s->a.vz;
        hades_trail_push(r2, &hist[r2->head]);
    }
    if (!t->frame) {
        t->frame++;
        return;
    }
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    s->far.word = 0x301818;
    s->col.word = s->out.word = 0x100202;
    s->far2.word = 0x787878;
    s->col2.word = s->out2.word = 0x480202;
    i = r->tail;
    last = r->count - 1;
    s->center = *r->items[i];
    s->p0.vx = s->center.vx;
    s->p0.vy = s->center.vy - 180;
    s->p0.vz = s->center.vz;
    s->p1.vx = s->center.vx;
    s->p1.vy = s->center.vy + 180;
    s->p1.vz = s->center.vz;
    s->p2 = *r2->items[i];
    hades_project3(s, &s->p0, &s->p1, &s->p2);
    for (n = 1; n <= last; n++, i++) {
        if (i >= r->size)
            i = 0;
        j = i + 1;
        if (j >= r->size)
            j = 0;
        s->sxy_prev[0] = s->sxy[0];
        s->sxy_prev[1] = s->sxy[1];
        s->sxy_prev[2] = s->sxy[2];
        s->z_prev = s->z;
        s->out_prev.word = s->out.word;
        s->out2_prev.word = s->out2.word;
        s->center = *r->items[j];
        s->p0.vx = s->center.vx;
        s->p0.vy = s->center.vy - 180;
        s->p0.vz = s->center.vz;
        s->p1.vx = s->center.vx;
        s->p1.vy = s->center.vy + 180;
        s->p1.vz = s->center.vz;
        s->p2 = *r2->items[j];
        hades_project3(s, &s->p0, &s->p1, &s->p2);
        hades_band3(s, n, last);
    }
    if (t->frame >= 40)
        t->state = -1;
    if (D_80062D98)
        return;
    t->turn += t->spin;
    t->frame++;
}

/* Unused: a trail drawn as a flat ribbon 600 wide across its turn. */
void hades_ribbon_trail_task(void)
{
    HadesScratch *s = S;
    HadesTrailTask *t = (HadesTrailTask *)&D_80162978[D_8015169C];
    HadesTrail *r = &hades_trails[t->trail];
    SVECTOR *hist = hades_trail_points[t->trail];
    int i, j, n, last;

    s->rot.vx = 0;
    s->rot.vy = t->turn;
    s->rot.vz = 0;
    RotMatrix(&s->rot, &s->m);
    if (!D_80062D98) {
        s->a.vx = 0;
        s->a.vy = 0;
        s->a.vz = -t->radius;
        ApplyMatrixSV(&s->m, &s->a, &s->a);
        hist[r->head].vx = t->pos.vx + s->a.vx;
        hist[r->head].vy = t->pos.vy + s->a.vy;
        hist[r->head].vz = t->pos.vz + s->a.vz;
        hades_trail_push(r, &hist[r->head]);
    }
    if (!t->frame) {
        t->frame++;
        return;
    }
    s->a.vx = -300;
    s->a.vy = 0;
    s->a.vz = 0;
    s->b.vx = 300;
    s->b.vy = 0;
    s->b.vz = 0;
    ApplyMatrixSV(&s->m, &s->a, &s->a);
    ApplyMatrixSV(&s->m, &s->b, &s->b);
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    s->far.word = 0x400202;
    s->col.word = s->out.word = 0x787878;
    i = r->tail;
    last = r->count - 1;
    s->center = *r->items[i];
    s->p0.vx = s->center.vx + s->a.vx;
    s->p0.vy = s->center.vy + s->a.vy;
    s->p0.vz = s->center.vz + s->a.vz;
    s->p1.vx = s->center.vx + s->b.vx;
    s->p1.vy = s->center.vy + s->b.vy;
    s->p1.vz = s->center.vz + s->b.vz;
    hades_project3(s, &s->p0, &s->p1, &s->p0);
    for (n = 1; n <= last; n++, i++) {
        if (i >= r->size)
            i = 0;
        j = i + 1;
        if (j >= r->size)
            j = 0;
        s->sxy_prev[0] = s->sxy[0];
        s->sxy_prev[1] = s->sxy[1];
        s->z_prev = s->z;
        s->out_prev.word = s->out.word;
        s->center = *r->items[j];
        s->p0.vx = s->center.vx + s->a.vx;
        s->p0.vy = s->center.vy + s->a.vy;
        s->p0.vz = s->center.vz + s->a.vz;
        s->p1.vx = s->center.vx + s->b.vx;
        s->p1.vy = s->center.vy + s->b.vy;
        s->p1.vz = s->center.vz + s->b.vz;
        hades_project3(s, &s->p0, &s->p1, &s->p0);
        hades_band(s, n, last);
    }
    if (t->frame >= 40)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vy += t->rise;
    t->frame++;
}

/* Unused: holds the draw count at 320. */
void hades_draw_count_task(void)
{
    D_800D3544 = 0x140;
    if (!D_80062D98)
        ((HadesClock *)&D_80162978[D_8015169C])->frame++;
}

/* Fogs the stage over 8 frames. */
void hades_fog_in_task(void)
{
    HadesClock *t;

    if (D_80062D98)
        return;
    t = (HadesClock *)&D_80162978[D_8015169C];
    if (!t->frame)
        *(HadesFog *)&D_800F5B70 = hades_fog_color;
    D_800D3546 = D_800F5B74.v = t->frame * 384;
    if (t->frame >= 7)
        t->state = -1;
    t->frame++;
}

/* Lifts the fog over 8 frames. */
void hades_fog_out_task(void)
{
    HadesClock *t;

    CompMatrix(&D_800FA63C.m, &D_801F0C60, &D_801F78D8);
    CompMatrix(&D_801F78D8, &D_801F7938, &D_801F7958);
    if (D_80062D98)
        return;
    t = (HadesClock *)&D_80162978[D_8015169C];
    D_800F5B74.v = 0xC00 - t->frame * 384;
    if (t->frame >= 7) {
        D_800F5B70 = D_800F5B71 = D_800F5B72 = 0;
        t->state = -1;
    }
    t->frame++;
}

void hades_flame_task(void)
{
    HadesFlame *t = (HadesFlame *)&D_80162978[D_8015169C];
    int id = t->id;
    SVECTOR rot, off;
    MATRIX m, m2;
    VECTOR scale, dir;
    unsigned char fade;
    int v;

    rot.vx = 0;
    rot.vy = hades_flame_turns[id];
    rot.vz = 0;
    RotMatrix(&rot, &m);
    off.vx = 0;
    off.vy = -200;
    off.vz = -2600;
    ApplyMatrix(&m, &off, (VECTOR *)m.t);
    CompMatrix(&D_801F78D8, &hades_grow_matrix, &m2);
    CompMatrix(&m2, &m, &m);
    hades_flame_sheets.frame = (t->frame + t->phase) % 8;
    if (t->frame < 8)
        fade = t->frame * 10;
    else if (t->frame < hades_flame_lengths[id] - 8)
        fade = 80;
    else
        fade = 80 - (t->frame + (8 - hades_flame_lengths[id])) * 10;
    hades_flame_sheets.rgbc.c.r = hades_flame_sheets.rgbc.c.g = hades_flame_sheets.rgbc.c.b = fade;
    v = 0x1C20;
    scale.vx = scale.vy = scale.vz = v;
    rot.vx = 0;
    rot.vy = t->a * 0x800;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &m);
    ScaleMatrix(&m, &scale);
    SetRotMatrix(&m);
    VectorNormal((VECTOR *)m.t, &dir);
    v = -900;
    m2.t[0] = (dir.vx * v >> 12) + m.t[0];
    m2.t[1] = (dir.vy * v >> 12) + m.t[1];
    m2.t[2] = (dir.vz * v >> 12) + m.t[2];
    SetTransMatrix(&m2);
    D_80163C74 = battle_draw_sprite_set(&hades_flame_sheets, D_801517C0->ot, 12, D_80163C74);
    hades_flame_sheets.frame = (hades_flame_sheets.frame + 4) % 8;
    rot.vy = t->b * 0x800;
    RotMatrixYXZ(&rot, &m);
    ScaleMatrix(&m, &scale);
    SetRotMatrix(&m);
    D_80163C74 = battle_draw_sprite_set(&hades_flame_sheets, D_801517C0->ot, 12, D_80163C74);
    DRAW_PAD->model = hades_flame_glow_model;
    DRAW_PAD->flags = 0x88;
    DRAW_PAD->uv = 0;
    DRAW_PAD->shade = 0x1000 - fade * 32;
    DRAW_PAD->tpage = 0;
    DRAW_PAD->clut = 0;
    v = rsin(t->angle);
    if (v < 0)
        v = -v;
    v += 0x300;
    if (v > 0x1000)
        v = 0x1000;
    DRAW_PAD->shade = 0x1000 - (v * (0x1000 - (short)DRAW_PAD->shade) >> 12);
    if ((short)DRAW_PAD->shade < 0)
        DRAW_PAD->shade = 0;
    if ((short)DRAW_PAD->shade > 0x1000)
        DRAW_PAD->shade = 0x1000;
    hades_flame_glow_scale.m[0][0] = hades_flame_glow_scale.m[1][1] = hades_flame_glow_scale.m[2][2] = 0x2000;
    SetRotMatrix(&hades_flame_glow_scale);
    m2.t[0] += 0; /* the game stores t[0] back unchanged */
    m2.t[1] -= 50;
    SetTransMatrix(&m2);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(DRAW_PAD, D_801517C0->ot, 12, D_80163C74);
    if (hades_hit_flag < 0)
        t->state = -1;
    if (D_80062D98)
        return;
    if (!hades_flame_sheets.frame)
        t->b = rand() % 2;
    if (hades_flame_sheets.frame == 4)
        t->a = rand() % 2;
    t->angle += hades_flame_flicker[id];
    t->frame++;
}

/* Starts the four flames on the frames of hades_flame_frames. */
void hades_flames_task(void)
{
    HadesClock *t;
    HadesFlame *f;
    int i;

    if (D_80062D98)
        return;
    t = (HadesClock *)&D_80162978[D_8015169C];
    for (i = 0; i < 4; i++) {
        if (t->frame == hades_flame_frames[i]) {
            f = (HadesFlame *)&D_80162978[battle_task_start(hades_flame_task)];
            f->b = (f->a = rand() % 2) ^ 1;
            f->phase = rand() % 8;
            f->angle = (rand() % 4) << 10;
            f->id = i;
        }
    }
    if (t->frame >= hades_flame_frames[3])
        t->state = -1;
    t->frame++;
}

/* A smoke trail: 3000 behind the trail's turn, drawn as a ribbon 1000 high for 60 frames, the oldest points dropped
 * from frame 40 on. */
void hades_smoke_trail_task(void)
{
    HadesScratch *s = S;
    HadesTrailTask *t = (HadesTrailTask *)&D_80162978[D_8015169C];
    int trail = t->trail;
    HadesTrail *r = &hades_trails[trail];
    SVECTOR *hist = hades_trail_points[trail];
    int i, j, n, last;

    s->rot.vx = 0;
    s->rot.vy = hades_smoke_trail_turns[trail] + t->turn;
    s->rot.vz = 0;
    RotMatrix(&s->rot, &s->m);
    if (!D_80062D98) {
        s->a.vx = 0;
        s->a.vy = 0;
        s->a.vz = -3000;
        ApplyMatrixSV(&s->m, &s->a, &hist[r->head]);
        hades_trail_push(r, &hist[r->head]);
    }
    if (!t->frame) {
        t->frame++;
        return;
    }
    SetRotMatrix(&D_801F78D8);
    SetTransMatrix(&D_801F78D8);
    s->far.word = D_801F1020;
    s->col.word = s->out.word = hades_smoke_trail_colors;
    s->far2.word = D_801F1028;
    s->col2.word = s->out2.word = D_801F1024;
    i = r->tail;
    last = r->count - 1;
    s->p0 = *r->items[i];
    s->p1.vx = s->p0.vx;
    s->p1.vy = s->p0.vy - 1000;
    s->p1.vz = s->p0.vz;
    hades_project3(s, &s->p0, &s->p1, &s->p0);
    for (n = 1; n <= last; n++, i++) {
        if (i >= r->size)
            i = 0;
        j = i + 1;
        if (j >= r->size)
            j = 0;
        s->sxy_prev[0] = s->sxy[0];
        s->sxy_prev[1] = s->sxy[1];
        s->z_prev = s->z;
        s->out_prev.word = s->out.word;
        s->out2_prev.word = s->out2.word;
        s->p0 = *r->items[j];
        s->p1.vx = s->p0.vx;
        s->p1.vy = s->p0.vy - 1000;
        s->p1.vz = s->p0.vz;
        hades_project3(s, &s->p0, &s->p1, &s->p0);
        hades_band2(s, n, last);
    }
    if (t->frame >= 60)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame >= 40) {
        for (i = 0; i < 2; i++) {
            if (++r->tail >= r->size)
                r->tail = 0;
            if (--r->count < 3) {
                t->state = -1;
                break;
            }
        }
    }
    t->turn += 80;
    t->frame++;
}

/* Starts the two smoke trails on the frames of hades_smoke_trail_frames. */
void hades_smoke_trails_task(void)
{
    HadesClock *t;
    HadesTrailTask *u;
    int i;

    if (D_80062D98)
        return;
    t = (HadesClock *)&D_80162978[D_8015169C];
    for (i = 0; i < 2; i++) {
        if (t->frame == hades_smoke_trail_frames[i]) {
            u = (HadesTrailTask *)&D_80162978[battle_task_start(hades_smoke_trail_task)];
            u->turn = 0;
            u->trail = i;
            hades_trails[i].head = hades_trails[i].tail = hades_trails[i].count = 0;
            hades_trails[i].size = 44;
        }
    }
    if (t->frame >= hades_smoke_trail_frames[1])
        t->state = -1;
    t->frame++;
}

/* The smoke: draws and moves the emitter's motes, then (until frame 54) throws new ones, more each frame. */
/* One operand order: the game adds a new mote's offset as k*24 + motes, this C as motes + k*24. */
#ifdef NON_MATCHING
void hades_smoke_task(void)
{
    HadesEmitter *t = (HadesEmitter *)&D_80162978[D_8015169C];
    HadesSmoke *motes = &hades_work->pool.smoke[t->id * 300];
    HadesSmoke *p;
    MATRIX m;
    int i, k, a, d, big, spd;

    for (i = 0; i < 300; i++) {
        p = &motes[i];
        if (!p->state)
            continue;
        hades_mote_sheet.frame = p->frame | 0x8000;
        hades_mote_sheet.clut = 0x40;
        hades_mote_matrix.m[0][0] = hades_mote_matrix.m[1][1] = hades_mote_matrix.m[2][2] = p->size;
        hades_mote_matrix.t[0] = p->x;
        hades_mote_matrix.t[1] = p->y;
        hades_mote_matrix.t[2] = p->z;
        CompMatrix(&D_801F78D8, &hades_mote_matrix, &m);
        SetRotMatrix(&hades_mote_matrix);
        SetTransMatrix(&m);
        D_80163C74 = battle_draw_sprite_set(&hades_mote_sheet, D_801517C0->ot, 12, D_80163C74);
        if (D_80062D98)
            continue;
        p->x += p->dx;
        p->z += p->dz;
        p->dx -= p->dx >> 3;
        p->dz -= p->dz >> 3;
        p->size += 16;
        if (p->frame >= 15)
            p->state = 0;
        p->frame++;
    }
    if (D_80062D98)
        return;
    if (t->frame >= 72)
        t->state = -1;
    if (t->frame < 54) {
        big = 0x1900;
        if (t->rate > 24)
            t->rate = 24;
        t->rate++;
        for (i = 0; i < t->rate;) {
            for (k = 0; k < 300 && motes[k].state; k++)
                ;
            if (k >= 300)
                break;
            p = motes + k;
            p->state = 1;
            p->frame = 0;
            a = rand() % 4096;
            i++;
            d = rand() % 240 + hades_mote_reach;
            p->x = t->pos.vx + (rcos(a) * d >> 12);
            p->y = t->pos.vy - rand() % 40;
            p->z = t->pos.vz - (rsin(a) * d >> 12);
            spd = rand() % 95 + 190;
            d = t->speed + spd;
            p->dx = rcos(a) * d >> 12;
            p->dz = -(rsin(a) * d >> 12);
            a = rand() % 3328 + 0x600;
            p->size = big * a >> 12;
        }
        t->speed += t->slow;
        if (t->speed < 0)
            t->speed = 0;
    }
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/hades/nonmatchings/hades", hades_smoke_task);
#endif

/* The turning model: drawn turning at scale; its phases (by frame) push the smoke's start out with c, shake the
 * camera and lift the model. */
void hades_spin_model_task(void)
{
    HadesSpin *t = (HadesSpin *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    int f;

    rot.vx = 0;
    rot.vy = t->turn + 100;
    rot.vz = 0;
    RotMatrix(&rot, &hades_grow_matrix);
    m = hades_grow_matrix;
    m.t[0] = m.t[1] = m.t[2] = 0;
    scale.vx = scale.vz = 0x2000;
    scale.vy = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_801F78D8, &hades_grow_matrix, &hades_spin_model_matrix);
    CompMatrix(&D_801F78D8, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    MODEL_PAD->model = hades_spin_model;
    MODEL_PAD->depth = 12;
    MODEL_PAD->ot = D_801517C0->ot;
    MODEL_PAD->packet = D_80163C74;
    D_80163C74 = hades_draw_model_cut(MODEL_PAD, t->d);
    if (D_80062D98)
        return;
    if ((f = t->frame) < 2) {
        t->c += t->grow;
        hades_mote_reach = (short)(t->c / 3) * 2 - 100;
    } else if ((f -= 2) < 12) {
        t->d += t->dd;
        t->c += t->grow;
        hades_mote_reach = (short)(t->c / 3) * 2 - 100;
    } else if ((f -= 12) < 8) {
        t->d = 0x60E;
        D_800FA63C.pos.vy = (t->frame & 1) * 35;
        hades_mote_reach = (short)(t->c / 3) * 2 - 100;
    } else if ((f -= 8) < 32) {
        t->turn += t->spin;
        t->spin -= t->spin >> 3;
        hades_grow_matrix.t[1] = -(f * 12);
        t->scale += t->dscale;
        D_800FA63C.pos.vy = (t->frame & 1) * 70;
    } else if ((f -= 32) < 34) {
        D_800FA63C.pos.vy = (t->frame & 1) * 70;
    } else if ((f -= 34) < 99) {
        D_800FA63C.pos.vy = 0;
    } else if (hades_hit_flag < 0) {
        t->state = -1;
    }
    t->frame++;
}

/* Starts the turning model and the smoke at frame 6, the smoke's motes cleared. */
void hades_spin_start_task(void)
{
    HadesClock *t;
    HadesStart *u;
    int i;

    if (D_80062D98)
        return;
    t = (HadesClock *)&D_80162978[D_8015169C];
    if (t->frame == 6) {
        u = (HadesStart *)&D_80162978[battle_task_start(hades_spin_model_task)];
        u->spin.grow = 250;
        u->spin.spin = 76;
        u->spin.dd = 120;
        u->spin.c = 0;
        u->spin.turn = 0;
        u->spin.scale = 0;
        u->spin.d = 0;
        u->spin.dscale = 157;
        u = (HadesStart *)&D_80162978[battle_task_start(hades_smoke_task)];
        u->smoke.pos.vy = -110;
        u->smoke.speed = 190;
        u->smoke.slow = -8;
        u->smoke.pos.vz = 0;
        u->smoke.pos.vx = 0;
        u->smoke.rate = 4;
        u->smoke.id = 0;
        for (i = 299; i >= 0; i--)
            hades_work->pool.smoke[i].state = 0;
        t->state = -1;
    }
    t->frame++;
}

/* The rising smoke of a pillar: as hades_smoke_task, its motes shrinking, at most 6 a frame, until frame 20. */
/* As hades_smoke_task: a new mote's address adds k*24 + motes, this C motes + k*24. */
#ifdef NON_MATCHING
void hades_pillar_smoke_task(void)
{
    HadesEmitter *t = (HadesEmitter *)&D_80162978[D_8015169C];
    HadesSmoke *motes = &hades_work->pool.smoke[t->id * 300];
    HadesSmoke *p;
    MATRIX m;
    int i, k, a, d, big, spd;

    for (i = 0; i < 300; i++) {
        p = &motes[i];
        if (!p->state)
            continue;
        hades_pillar_mote_sheet.frame = p->frame | 0x8000;
        hades_pillar_mote_sheet.clut = 0x40;
        hades_pillar_mote_matrix.m[0][0] = hades_pillar_mote_matrix.m[1][1] = hades_pillar_mote_matrix.m[2][2] = p->size;
        hades_pillar_mote_matrix.t[0] = p->x;
        hades_pillar_mote_matrix.t[1] = p->y;
        hades_pillar_mote_matrix.t[2] = p->z;
        CompMatrix(&D_801F78D8, &hades_pillar_mote_matrix, &m);
        SetRotMatrix(&hades_pillar_mote_matrix);
        SetTransMatrix(&m);
        D_80163C74 = battle_draw_sprite_set(&hades_pillar_mote_sheet, D_801517C0->ot, 12, D_80163C74);
        if (D_80062D98)
            continue;
        p->x += p->dx;
        p->z += p->dz;
        p->dx -= p->dx >> 3;
        p->dz -= p->dz >> 3;
        p->size -= 8;
        if (p->frame >= 15)
            p->state = 0;
        p->frame++;
    }
    if (D_80062D98)
        return;
    if (t->frame >= 36)
        t->state = -1;
    if (t->frame < 20) {
        big = 0x1900;
        if (t->rate > 5)
            t->rate = 5;
        t->rate++;
        for (i = 0; i < t->rate;) {
            for (k = 0; k < 300 && motes[k].state; k++)
                ;
            if (k >= 300)
                break;
            p = motes + k;
            p->state = 1;
            p->frame = 0;
            a = rand() % 4096;
            i++;
            d = rand() % 90 + 180;
            p->x = t->pos.vx + (rcos(a) * d >> 12);
            p->y = t->pos.vy - rand() % 30;
            p->z = t->pos.vz - (rsin(a) * d >> 12);
            spd = rand() % 55 + 110;
            d = t->speed + spd;
            p->dx = rcos(a) * d >> 12;
            p->dz = -(rsin(a) * d >> 12);
            a = rand() % 2944 + 0x580;
            p->size = big * a >> 12;
        }
        t->speed += t->slow;
        if (t->speed < 0)
            t->speed = 0;
    }
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/hades/nonmatchings/hades", hades_pillar_smoke_task);
#endif

/* A pillar rising out of the ground: the model scaled from its table, lifted by dy (slowing by an eighth a frame)
 * and its animation run back by danim until frame until. */
void hades_pillar_task(void)
{
    HadesPillar *t = (HadesPillar *)&D_80162978[D_8015169C];
    int id = t->id;
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = hades_pillar_turns[id];
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vz = (hades_pillar_widths[id] << 12) / 320;
    scale.vy = (hades_pillar_heights[id] << 12) / 2805;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_801F78D8, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    MODEL_PAD->model = hades_pillar_model;
    MODEL_PAD->depth = 12;
    MODEL_PAD->ot = D_801517C0->ot;
    MODEL_PAD->packet = D_80163C74;
    D_80163C74 = hades_draw_model_above(MODEL_PAD, t->anim);
    if (hades_hit_flag < 0)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame < t->until) {
        t->pos.vy += t->dy;
        t->dy -= t->dy >> 3;
        if (t->pos.vy < 0)
            t->pos.vy = 0;
        t->anim += t->danim;
        t->danim -= t->danim >> 3;
        if (t->anim > 0)
            t->anim = 0;
    }
    t->frame++;
}

/* Starts the four pillars on the frames of hades_pillar_frames, each with its smoke (motes 300 on per pillar, cleared). */
/* Scheduling at the top: the game loads the task base before the loop's counters, this C after. */
#ifdef NON_MATCHING
void hades_pillars_task(void)
{
    HadesClock *t;
    HadesStart *u;
    HadesStart *e;
    int i, n, k, off;

    if (D_80062D98)
        return;
    t = (HadesClock *)&D_80162978[D_8015169C];
    for (i = 0, off = 300 * sizeof(HadesSmoke), n = 1; i < 4; off += 300 * sizeof(HadesSmoke), i++, n++) {
        if (t->frame != hades_pillar_frames[i])
            continue;
        u = (HadesStart *)&D_80162978[battle_task_start(hades_pillar_task)];
        u->pillar.pos.vx = hades_pillar_x[i];
        u->pillar.pos.vy = hades_pillar_y[i];
        u->pillar.pos.vz = hades_pillar_z[i];
        u->pillar.anim = -2805;
        u->pillar.danim = 400;
        u->pillar.id = i;
        u->pillar.dy = -(u->pillar.pos.vy / 7);
        u->pillar.until = hades_pillar_rise_frames[i];
        e = (HadesStart *)&D_80162978[battle_task_start(hades_pillar_smoke_task)];
        e->smoke.pos = u->pillar.pos;
        e->smoke.pos.vy = -70;
        e->smoke.speed = 110;
        e->smoke.slow = -8;
        e->smoke.rate = 2;
        e->smoke.id = n;
        for (k = 0; k < 300; k++)
            ((HadesSmoke *)((char *)hades_work + (off + k * sizeof(HadesSmoke))))->state = 0;
    }
    if (t->frame >= hades_pillar_frames[3])
        t->state = -1;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/hades/nonmatchings/hades", hades_pillars_task);
#endif

/* A flame of the second burst: as hades_flame_task, placed off the glow's matrix, only fading in. */
void hades_burst_flame_task(void)
{
    HadesFlame *t = (HadesFlame *)&D_80162978[D_8015169C];
    int id = t->id;
    SVECTOR rot, off;
    MATRIX m, m2;
    VECTOR scale, dir;
    unsigned char fade;
    int v;

    off.vx = hades_burst_flame_x[id];
    off.vy = 10;
    off.vz = hades_burst_flame_z[id];
    ApplyMatrix(&hades_burst_glow_matrix, &off, (VECTOR *)m.t);
    m.t[0] += hades_burst_glow_matrix.t[0];
    m.t[1] += hades_burst_glow_matrix.t[1];
    m.t[2] += hades_burst_glow_matrix.t[2];
    hades_burst_flame_sheets.frame = (t->frame + t->phase) % 8;
    if (t->frame < 8)
        fade = t->frame * 10;
    else
        fade = 80;
    hades_burst_flame_sheets.rgbc.c.r = hades_burst_flame_sheets.rgbc.c.g = hades_burst_flame_sheets.rgbc.c.b = fade;
    v = 0x1900;
    scale.vx = scale.vy = scale.vz = v;
    rot.vx = 0;
    rot.vy = t->a * 0x800;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &m);
    ScaleMatrix(&m, &scale);
    SetRotMatrix(&m);
    VectorNormal((VECTOR *)m.t, &dir);
    v = -800;
    m2.t[0] = (dir.vx * v >> 12) + m.t[0];
    m2.t[1] = (dir.vy * v >> 12) + m.t[1];
    m2.t[2] = (dir.vz * v >> 12) + m.t[2];
    SetTransMatrix(&m2);
    D_80163C74 = battle_draw_sprite_set(&hades_burst_flame_sheets, D_801517C0->ot, 12, D_80163C74);
    hades_burst_flame_sheets.frame = (hades_burst_flame_sheets.frame + 4) % 8;
    rot.vy = t->b * 0x800;
    RotMatrixYXZ(&rot, &m);
    ScaleMatrix(&m, &scale);
    SetRotMatrix(&m);
    D_80163C74 = battle_draw_sprite_set(&hades_burst_flame_sheets, D_801517C0->ot, 12, D_80163C74);
    DRAW_PAD->model = hades_flame_glow_model;
    DRAW_PAD->flags = 0x88;
    DRAW_PAD->uv = 0;
    DRAW_PAD->shade = 0x1000 - fade * 64;
    DRAW_PAD->tpage = 0;
    DRAW_PAD->clut = 0;
    if ((short)DRAW_PAD->shade < 0)
        DRAW_PAD->shade = 0;
    v = rsin(t->angle);
    if (v < 0)
        v = -v;
    v += 0x300;
    if (v > 0x1000)
        v = 0x1000;
    DRAW_PAD->shade = 0x1000 - (v * (0x1000 - (short)DRAW_PAD->shade) >> 12);
    if ((short)DRAW_PAD->shade < 0)
        DRAW_PAD->shade = 0;
    hades_burst_glow_scale.m[0][0] = hades_burst_glow_scale.m[1][1] = hades_burst_glow_scale.m[2][2] = 0x1CCC;
    SetRotMatrix(&hades_burst_glow_scale);
    m2.t[0] += 0; /* the game stores t[0] back unchanged */
    m2.t[1] -= 50;
    SetTransMatrix(&m2);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(DRAW_PAD, D_801517C0->ot, 12, D_80163C74);
    if (hades_hit_flag < 0)
        t->state = -1;
    if (D_80062D98)
        return;
    if (!hades_burst_flame_sheets.frame)
        t->b = rand() % 2;
    if (hades_burst_flame_sheets.frame == 4)
        t->a = rand() % 2;
    t->angle += hades_burst_flame_flicker[id];
    t->frame++;
}

/* The second burst's glow: two models, the first fading in over 12 frames, rocking. */
void hades_burst_glow_task(void)
{
    HadesGlow *t = (HadesGlow *)&D_80162978[D_8015169C];
    SVECTOR rot, off;
    MATRIX m, m2;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = 0x264;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    off.vx = 0;
    off.vy = 0x834;
    off.vz = 0;
    rot.vx = t->tilt;
    rot.vy = 300;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &m2);
    MulMatrix2(&m2, &m);
    ApplyMatrix(&m2, &off, (VECTOR *)m.t);
    m.t[1] -= 0x19C8;
    scale.vx = scale.vy = scale.vz = 0x1656;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_801F78D8, &m, &hades_burst_glow_matrix);
    SetRotMatrix(&hades_burst_glow_matrix);
    SetTransMatrix(&hades_burst_glow_matrix);
    DRAW_PAD->model = hades_burst_glow_model;
    DRAW_PAD->flags = 0x80;
    DRAW_PAD->uv = 0;
    DRAW_PAD->shade = 0;
    DRAW_PAD->tpage = 0x20;
    DRAW_PAD->clut = 0;
    if (t->frame < 12) {
        DRAW_PAD->flags = 0x88;
        DRAW_PAD->shade = 0x1000 - t->frame * 341;
    }
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(DRAW_PAD, D_801517C0->ot, 12, D_80163C74);
    DRAW_PAD->model = hades_burst_glow_model2;
    DRAW_PAD->flags = 0xA0;
    D_80163C74 = battle_draw_part(DRAW_PAD, D_801517C0->ot, 12, D_80163C74);
    if (hades_hit_flag < 0)
        t->state = -1;
    if (D_80062D98)
        return;
    t->tilt = (unsigned)(rcos(t->wave) * 25) >> 9;
    t->wave += 64;
    t->frame++;
}

/* Starts the glow and the four flames of the second burst at frame 2. */
void hades_burst_task(void)
{
    HadesClock *t;
    HadesStart *u;
    int i;

    if (D_80062D98)
        return;
    t = (HadesClock *)&D_80162978[D_8015169C];
    if (t->frame == 2) {
        u = (HadesStart *)&D_80162978[battle_task_start(hades_burst_glow_task)];
        i = 0;
        u->glow.tilt = 200;
        u->glow.wave = 64;
        for (; i < 4; i++) {
            u = (HadesStart *)&D_80162978[battle_task_start(hades_burst_flame_task)];
            u->flame.b = (u->flame.a = rand() % 2) ^ 1;
            u->flame.phase = rand() % 8;
            u->flame.angle = (rand() % 4) << 10;
            u->flame.id = i;
        }
        t->state = -1;
    }
    t->frame++;
}

/* A wave: on its first frame its trail is filled with a column of points rising by rise, depth before pos; then the
 * trail is drawn as a ribbon width wide, widening by dwidth for the first half of its life and narrowing after. */
void hades_wave_task(void)
{
    HadesScratch *s = S;
    HadesWave *t = (HadesWave *)&D_80162978[D_8015169C];
    HadesTrail *r = &hades_trails[t->trail];
    SVECTOR *hist = hades_trail_points[t->trail];
    int i, j, n, last;

    s->rot.vx = 0;
    s->rot.vy = t->turn;
    s->rot.vz = 0;
    RotMatrix(&s->rot, &s->m);
    if (!t->frame) {
        s->a.vx = 0;
        s->a.vy = 0;
        s->a.vz = -t->depth;
        ApplyMatrixSV(&s->m, &s->a, &s->a);
        s->a.vx += t->pos.vx;
        s->a.vy += t->pos.vy;
        s->a.vz += t->pos.vz;
        for (i = 0; i < r->size - 1; i++) {
            hist[r->head].vx = s->a.vx;
            hist[r->head].vy = s->a.vy;
            hist[r->head].vz = s->a.vz;
            hades_trail_push(r, &hist[r->head]);
            s->a.vy += t->rise;
        }
    }
    s->a.vx = -(t->width >> 1);
    s->a.vy = 0;
    s->a.vz = 0;
    s->b.vx = t->width >> 1;
    s->b.vy = 0;
    s->b.vz = 0;
    ApplyMatrixSV(&s->m, &s->a, &s->a);
    ApplyMatrixSV(&s->m, &s->b, &s->b);
    SetRotMatrix(&D_801F78D8);
    SetTransMatrix(&hades_spin_model_matrix);
    s->far.word = hades_wave_far_color;
    s->col.word = s->out.word = hades_wave_color;
    i = r->tail;
    last = r->count - 1;
    s->center = *r->items[i];
    s->p0.vx = s->center.vx + s->a.vx;
    s->p0.vy = s->center.vy + s->a.vy;
    s->p0.vz = s->center.vz + s->a.vz;
    s->p1.vx = s->center.vx + s->b.vx;
    s->p1.vy = s->center.vy + s->b.vy;
    s->p1.vz = s->center.vz + s->b.vz;
    hades_project3(s, &s->p0, &s->p1, &s->p0);
    for (n = 1; n <= last; n++, i++) {
        if (i >= r->size)
            i = 0;
        j = i + 1;
        if (j >= r->size)
            j = 0;
        s->sxy_prev[0] = s->sxy[0];
        s->sxy_prev[1] = s->sxy[1];
        s->z_prev = s->z;
        s->out_prev.word = s->out.word;
        s->center = *r->items[j];
        s->p0.vx = s->center.vx + s->a.vx;
        s->p0.vy = s->center.vy + s->a.vy;
        s->p0.vz = s->center.vz + s->a.vz;
        s->p1.vx = s->center.vx + s->b.vx;
        s->p1.vy = s->center.vy + s->b.vy;
        s->p1.vz = s->center.vz + s->b.vz;
        hades_project3(s, &s->p0, &s->p1, &s->p0);
        hades_band(s, n, last);
    }
    if (t->frame >= t->life - 1) {
        t->state = -1;
        hades_trails_used--;
    }
    if (D_80062D98)
        return;
    if (t->frame < t->life / 2)
        t->width += t->dwidth;
    else
        t->width -= t->dwidth;
    t->frame++;
}

/* One register: the halved width's sum sits in v1 in the game, v0 here (a dozen orders of the sum tried). */
#ifdef NON_MATCHING
/* From frame 2 to 18 starts wisps (up to 31 trails), one more a frame every 3 frames, at most 5. */
void hades_wisps_task(void)
{
    HadesWisps *t;
    HadesWisp *w;
    int i, n;

    if (D_80062D98)
        return;
    t = (HadesWisps *)&D_80162978[D_8015169C];
    if (!t->frame)
        t->count = 1;
    if (t->frame >= 2 && t->frame < 19) {
        n = t->count;
        if (!(short)(t->frame % 3))
            t->count++;
        if (n >= 6)
            n = 5;
        for (i = 0; i < n; i++) {
            if (hades_trails_used >= 31)
                break;
            w = (HadesWisp *)&D_80162978[battle_task_start(hades_wave_task)];
            w->pos.vy = w->pos.vx = w->pos.vz = 0;
            w->turn = rand() % 2048 + hades_trails_used * 300;
            w->width = w->grow = (rand() % 370 + 130 + t->frame) / 2;
            w->radius = rand() % 1250 + 1550;
            w->rise = -(rand() % 250 + 250);
            w->trail = hades_trails_used;

            w->life = rand() % 4 + 4;
            hades_trails[hades_trails_used].head = hades_trails[hades_trails_used].tail = hades_trails[hades_trails_used].count = 0;
            hades_trails[hades_trails_used].size = 14;
            hades_trails_used++;
        }
    }
    if (t->frame >= 18)
        t->state = -1;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/hades/nonmatchings/hades", hades_wisps_task);
#endif

/* The column: a trail of rings rising out of the ground for 3 frames, then its colours brightening, held, and
 * fading to black; 29 frames. */
void hades_column_task(void)
{
    HadesScratch *s = S;
    HadesWisp *t = (HadesWisp *)&D_80162978[D_8015169C];
    HadesTrail *r = &hades_trails[t->trail];
    SVECTOR *hist = hades_trail_points[t->trail];
    int i, j, k, n, last, f, dp;

    if (!D_80062D98) {
        if (!t->frame || (t->frame >= 2 && t->frame < 5)) {
            hist[r->head] = t->pos;
            hades_trail_push(r, &hist[r->head]);
        }
    }
    if (!t->frame) {
        t->frame++;
        return;
    }
    s->far.word = *(long *)&hades_column_far;
    s->col.word = s->out.word = *(long *)&hades_column_colour;
    i = r->tail;
    last = r->count - 1;
    s->center = *r->items[i];
    hades_ring_build(s, &s->center, 32, 3000);
    SetRotMatrix(&D_801F78D8);
    SetTransMatrix(&hades_spin_model_matrix);
    hades_ring_project(s, 32);
    for (n = 1; n <= last; n++, i++) {
        if (i >= r->size)
            i = 0;
        j = i + 1;
        if (j >= r->size)
            j = 0;
        s->z_prev = s->z;
        s->out_prev.word = s->out.word;
        s->center = *r->items[j];
        for (k = 0; k < 32; k++) {
            hades_ring_xy_prev[k] = hades_ring_xy[k];
            hades_ring_points[k].vy = s->center.vy;
        }
        hades_ring_project(s, 32);
        hades_ring_band(s, n, last, 32);
    }
    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 2) {
    } else if ((f -= 2) < 3) {
        t->pos.vy += t->rise;
    } else if ((f -= 3) < 8) {
        dp = (f + 1) * 512;
        if (dp > 0x1000)
            dp = 0x1000;
        SetFarColor(hades_column_flash.r, hades_column_flash.g, hades_column_flash.b);
        DpqColor(&hades_column_fade_to, dp, &hades_column_far);
    } else if ((f -= 8) < 6) {
        hades_column_fade_to = hades_column_flash;
    } else if ((f -= 6) < 10) {
        dp = f * 409;
        SetFarColor(0, 0, 0);
        DpqColor(&hades_column_flash, dp, &hades_column_colour);
        DpqColor(&hades_column_fade_to, dp, &hades_column_far);
    } else {
        t->state = -1;
    }
    t->frame++;
}

/* At frame 8 starts the column on trail 31, 5 points long. */
void hades_column_start_task(void)
{
    HadesClock *t;
    HadesWisp *w;

    if (D_80062D98)
        return;
    t = (HadesClock *)&D_80162978[D_8015169C];
    if (t->frame == 8) {
        w = (HadesWisp *)&D_80162978[battle_task_start(hades_column_task)];
        w->rise = -3400;
        w->pos.vy = w->pos.vx = w->pos.vz = 0;
        w->trail = 31;
        hades_trails[31].size = 5;
        hades_trails[31].head = hades_trails[31].tail = hades_trails[31].count = 0;
        t->state = -1;
    }
    t->frame++;
}

/* The embers: draws and moves the live ones, turns their palette, and starts 6 to 11 a frame. */
void hades_embers_task(void)
{
    HadesClock *t = (HadesClock *)&D_80162978[D_8015169C];
    HadesEmber *embers = hades_work->embers;
    HadesEmber *e;
    MATRIX m;
    int i, j, n, a, r, big;

    for (j = 0; j < 200; j++) {
        e = &embers[j];
        if (!e->state)
            continue;

        hades_ember.frame = e->frame;
        hades_ember.rgbc.word = hades_ember_colours[e->colour];
        hades_ember_matrix.m[0][0] = hades_ember_matrix.m[1][1] = hades_ember_matrix.m[2][2] = e->size;
        hades_ember_matrix.t[0] = e->x;
        hades_ember_matrix.t[1] = e->y;
        hades_ember_matrix.t[2] = e->z;
        CompMatrix(&D_801F7958, &hades_ember_matrix, &m);
        SetRotMatrix(&hades_ember_matrix);
        SetTransMatrix(&m);
        D_80163C74 = battle_draw_sprite_set(&hades_ember, D_801517C0->ot, 12, D_80163C74);
        if (D_80062D98)
            continue;
        e->x += e->vx;
        e->y += e->vy;
        e->z += e->vz;
        e->vx -= e->vx >> 4;
        e->vz -= e->vz >> 4;
        e->size -= e->shrink;
        e->vy += e->fall;
        if (e->frame < 5)
            e->fall++;
        if (e->frame >= 15 || e->size < 0)
            e->state = 0;
        e->frame++;
    }
    if (D_80062D98)
        return;
    battle_queue_load_image(&hades_ember_palette_rect, hades_ember_palettes[(short)(t->frame % 15)]);
    if (hades_hit_flag < 0)
        t->state = -1;
    n = rand() % 6 + 6;
    big = 0xE38;
    for (j = 0; j < n; j++) {
        for (i = 0; i < 200; i++) {
            if (!embers[i].state)
                break;
        }        if (i >= 200)
            break;
        embers[i].state = 1;
        embers[i].frame = 0;
        a = rand() % 4096;
        r = rand() % 90 + 180;
        embers[i].x = rcos(a) * r >> 12;
        embers[i].y = -(rand() % 30 + 28);
        embers[i].z = -(rsin(a) * r >> 12);
        embers[i].shrink = rand() % 16 + 8;
        r = rand() % 26 + 55;
        embers[i].vx = rcos(a) * r >> 12;
        embers[i].vy = -(rand() % 12 + 24);
        embers[i].vz = -(rsin(a) * r >> 12);
        embers[i].fall = rand() % 6 + 4;
        embers[i].colour = rand() % 16;
        a = rand() % 1664 + 0x840;
        embers[i].size = big * a >> 12;
    }
    t->frame++;
}

/* Starts the embers, clearing them. */
void hades_embers_start_task(void)
{
    int i;

    D_80162978[D_8015169C].t.state = -1;
    battle_task_start(hades_embers_task);
    for (i = 199; i >= 0; i--)
        hades_work->embers[i].state = 0;
}

/* At frame 26 the summon leaves: a hit request toward the stage's far side, then the embers. */
void hades_leave_task(void)
{
    HadesClock *t;
    HadesHitRequest *h;
    int c;

    if (D_80062D98)
        return;
    t = (HadesClock *)&D_80162978[D_8015169C];
    if (t->frame == 26) {
        h = (HadesHitRequest *)battle_new_hit_request(1);
        h->x4 = 0;
        h->x6 = -440;
c = D_801F0C60.t[2];
        h->x8 = D_801F0CA0.vy ? c - 875 : c + 875;
        h->x10 = D_801F0CA0.vy;
        D_801518E4[3].scale = 0xE00;
        battle_task_start(hades_embers_start_task);
        t->state = -1;
    }
    t->frame++;
}

/* A ring on the ground spreading on y and fading from frame 8; 14 frames, or till the hit. */
void hades_ring_task(void)
{
    HadesRing *t = (HadesRing *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    if (hades_hit_flag < 0) {
        t->state = -1;
        return;
    }
    rot.vx = 0;
    rot.vy = t->turn;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[2] = m.t[1] = m.t[0] = 0;
    scale.vx = scale.vz = 0x1000;
    scale.vy = t->size;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_801F7958, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW_PAD->model = hades_ring_model;
    DRAW_PAD->flags = 8;
    DRAW_PAD->uv = 0;
    DRAW_PAD->shade = 0x80;
    DRAW_PAD->tpage = 0x20;
    DRAW_PAD->clut = 0;
    if (t->frame >= 8)
        DRAW_PAD->shade -= (t->frame - 8) * 21;
    D_80163C74 = battle_draw_part(DRAW_PAD, D_801517C0->ot, 12, D_80163C74);
    if (t->frame >= 14)
        t->state = -1;
    if (D_80062D98)
        return;
    t->turn += 0; /* the game stores the turn back unchanged */
    t->size += t->grow;
    t->frame++;
    t->grow -= t->grow >> 3;}

/* Starts a ring every 6 frames from frame 2 till the hit. */
void hades_rings_task(void)
{
    HadesClock *t;
    HadesRing *r;

    if (D_80062D98)
        return;
    t = (HadesClock *)&D_80162978[D_8015169C];
    if (t->frame >= 2 && (short)(t->frame % 6) == 2) {
        r = (HadesRing *)&D_80162978[battle_task_start(hades_ring_task)];
        r->turn = 0;
        r->size = r->grow = 0x400;
    }
    if (hades_hit_flag < 0)
        t->state = -1;
    t->frame++;
}

/* Scheduling: the game reads the slow divisor before the sprite's frame and the pause flag after its colour. */
#ifdef NON_MATCHING
/* Draws the live motes, each pulled by the attractor nearest it and half by the next. */
void hades_draw_motes(HadesMote *motes, HadesMotePad *pad)
{
    int n, i, dx, dy, dz, x, y, z;

    for (n = 0; n < 430; n++) {
        if (motes[n].state) {
            x = motes[n].x;
            y = motes[n].y;
            z = motes[n].z;
            pad->best = pad->second = 0x7FFFFFFF;
            pad->best_i = pad->second_i = 0;
            for (i = 0; i < 20; i++) {
                dx = x - pad->flow[i].pos.vx;
                dx = abs(dx);
                dy = y - pad->flow[i].pos.vy;
                dy = abs(dy);
                dz = z - pad->flow[i].pos.vz;
                dz = abs(dz);
                dx = dx + dy + dz;
                if (dx < pad->best) {
                    if (pad->best < pad->second) {
                        pad->second = pad->best;
                        pad->second_i = pad->best_i;
                    }
                    pad->best = dx;
                    pad->best_i = i;
                }
            }
            pad->sprite.frame = motes[n].state & 0xF;
            pad->sprite.rgbc.word = motes[n].colour.rgb | 0x2E000000;
            i = motes[n].slow;
            if (D_80062D98) {
                dx = dy = dz = 0;
            } else {
                dx = pad->flow[pad->best_i].dir.vx / i + (pad->flow[pad->second_i].dir.vx >> 1) / i;
                dy = pad->flow[pad->best_i].dir.vy / i + (pad->flow[pad->second_i].dir.vy >> 1) / i;
                dz = pad->flow[pad->best_i].dir.vz / i + (pad->flow[pad->second_i].dir.vz >> 1) / i;
                if (++motes[n].state >= motes[n].until) {
                    if ((motes[n].state & 0xF) == 0xF)
                        motes[n].state = 0;
                    else
                        motes[n].until += 0xF - (motes[n].state & 0xF);
                }
                if (motes[n].slow >= 6)
                    motes[n].slow--;
                motes[n].size += motes[n].size >> 5;
                if (motes[n].to_red) {
                    motes[n].colour.half.red -= motes[n].step;
                    motes[n].colour.half.blue += motes[n].step;
                    if (motes[n].colour.half.red < 0) {
                        motes[n].colour.half.red = 0;
                        motes[n].to_red ^= 1;
                    }
                } else {
                    motes[n].colour.half.red += motes[n].step;
                    motes[n].colour.half.blue -= motes[n].step;
                    if (motes[n].colour.half.blue < 0) {
                        motes[n].colour.half.blue = 0;
                        motes[n].to_red ^= 1;
                    }
                }
            }
            pad->scale.m[0][0] = pad->scale.m[1][1] = pad->scale.m[2][2] = motes[n].size;
            pad->scale.t[0] = motes[n].x = x + dx;
            pad->scale.t[1] = motes[n].y = y + dy;
            pad->scale.t[2] = motes[n].z = z + dz;
            ApplyMatrixLV(&pad->view, (VECTOR *)pad->scale.t, (VECTOR *)pad->place.t);
            pad->place.t[0] += pad->view.t[0];
            pad->place.t[1] += pad->view.t[1];
            pad->place.t[2] += pad->view.t[2];
            SetRotMatrix(&pad->scale);
            SetTransMatrix(&pad->place);
            D_80163C74 = battle_draw_sprite_set(&pad->sprite, D_801517C0->ot, 12, D_80163C74);
        }
    }
}
#else
INCLUDE_ASM("asm/magic/hades/nonmatchings/hades", hades_draw_motes);
#endif

/* The motes rising round the summon: drawn for 68 frames, 2 to 12 started a frame for 40. */
void hades_rising_motes_task(void)
{
    HadesMote *motes;
    HadesClock *t;
    int i, j, n, a, r, big;

    MOTE_PAD->view = D_801F7958;
    MOTE_PAD->sprite.data = hades_mote_sprites;
    MOTE_PAD->scale.m[0][1] = MOTE_PAD->scale.m[0][2] = MOTE_PAD->scale.m[1][0] = MOTE_PAD->scale.m[1][2] =
        MOTE_PAD->scale.m[2][0] = MOTE_PAD->scale.m[2][1] = 0;
    MOTE_PAD->sprite.rgbc.word = 0x2E686868;
    motes = hades_work->pool.motes;
    t = (HadesClock *)&D_80162978[D_8015169C];
    for (j = 0; j < 20; j++)
        MOTE_PAD->flow[j] = hades_flows[j];
    hades_draw_motes(motes, MOTE_PAD);
    if (t->frame >= 0x44)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame < 40) {
        big = 0x1810;
        n = (60 - t->frame) / 8 + rand() % 6;
        for (j = 0; j < n; j++) {
            for (i = 0; i < 430; i++) {
                if (!motes[i].state)
                    break;
            }
            if (i >= 430)
                break;
            motes[i].state = rand() % 8;
            motes[i].until = (short)(motes[i].state + 24) + rand() % 24;
            a = rand() % 4096;
            r = rand() % 460 + 60;
            motes[i].x = rcos(a) * r >> 12;
            motes[i].y = -(rand() % 550 + 30);
            motes[i].z = -(rsin(a) * r >> 12);
            r = rand() % 6 + 6;
            motes[i].step = 0x80 / r;
            motes[i].colour.half.blue = 0;
            motes[i].to_red = 0;
            motes[i].colour.half.red = 0x80;
            motes[i].slow = rand() % 40 + 22;
            a = rand() % 3584 + 0x800;
            motes[i].size = big * a >> 12;
        }
    }
    t->frame++;
}

/* The flakes: draws and moves the live ones, and for 29 frames starts 10 to 14 a frame. */
void hades_flakes_task(void)
{
    HadesClock *t = (HadesClock *)&D_80162978[D_8015169C];
    HadesFlake *flakes = hades_work->flakes;
    HadesFlake *p;
    MATRIX m;
    int i, j, n, a, r, big;

    for (j = 0; j < 300; j++) {
        p = &flakes[j];
        if (!p->state)
            continue;
        hades_flake.frame = p->frame & 0xF;
        hades_flake.rgbc.word = p->colour.rgb | 0x2E000000;
        hades_flake_matrix.m[0][0] = hades_flake_matrix.m[1][1] = hades_flake_matrix.m[2][2] = p->size;
        hades_flake_matrix.t[0] = p->x;
        hades_flake_matrix.t[1] = p->y;
        hades_flake_matrix.t[2] = p->z;
        CompMatrix(&D_801F7958, &hades_flake_matrix, &m);
        SetRotMatrix(&hades_flake_matrix);
        SetTransMatrix(&m);
        D_80163C74 = battle_draw_sprite_set(&hades_flake, D_801517C0->ot, 12, D_80163C74);
        if (D_80062D98)
            continue;
        p->x += p->vx;
        p->y += p->vy;
        p->z += p->vz;
        p->vx -= p->vx >> 6;
        p->vz -= p->vz >> 6;
        p->size += p->grow;
        p->vy += p->fall;
        p->fall -= p->fall >> 4;
        if (p->to_red) {
            p->colour.half.red -= p->step;
            p->colour.half.blue += p->step;
            if (p->colour.half.red < 0) {
                p->colour.half.red = 0;
                p->to_red ^= 1;
            }
        } else {
            p->colour.half.red += p->step;
            p->colour.half.blue -= p->step;
            if (p->colour.half.blue < 0) {
                p->colour.half.blue = 0;
                p->to_red ^= 1;
            }
        }
        if (p->frame >= 23)
            p->state = 0;
        p->frame++;
    }
    if (D_80062D98)
        return;
    if (t->frame >= 29)
        t->state = -1;
    if (t->frame < 29) {
        big = 0x1810;
        n = (59 - t->frame) / 6 + rand() % 6;
        if (n < 10)
            n = 10;
        for (j = 0; j < n; j++) {
            for (i = 0; i < 300; i++) {
                if (!flakes[i].state)
                    break;
            }
            if (i >= 300)
                break;
                flakes[i].state = 1;
            flakes[i].frame = 0;
            a = rand() % 4096;
            r = rand() % 400 + 60;
            flakes[i].x = rcos(a) * r >> 12;
            flakes[i].y = -(rand() % 110 + 35);
            flakes[i].z = -(rsin(a) * r >> 12);
            flakes[i].grow = rand() % 16 + 32;
            r = rand() % 80 + 115;
            flakes[i].vx = rcos(a) * r >> 12;
            flakes[i].vy = -(rand() % 150 + 400);
            flakes[i].vz = -(rsin(a) * r >> 12);
            flakes[i].fall = rand() % 14 + 28;
            r = rand() % 6 + 6;
            flakes[i].step = 0x80 / r;
            flakes[i].colour.half.blue = 0;
            flakes[i].to_red = 0;
            flakes[i].colour.half.red = 0x80;
            a = rand() % 2816 + 0x800;
            flakes[i].size = big * a >> 12;
        }
    }
    t->frame++;
}

/* The motes falling over the stage: drawn for 68 frames, 6 to 18 started a frame for 40. */
void hades_falling_motes_task(void)
{
    HadesMote *motes;
    HadesClock *t;
    int i, j, n, big;

    MOTE_PAD->view = D_801F7958;
    MOTE_PAD->sprite.data = hades_mote_sprites;
    MOTE_PAD->scale.m[0][1] = MOTE_PAD->scale.m[0][2] = MOTE_PAD->scale.m[1][0] = MOTE_PAD->scale.m[1][2] =
        MOTE_PAD->scale.m[2][0] = MOTE_PAD->scale.m[2][1] = 0;
    MOTE_PAD->sprite.rgbc.word = 0x2E686868;
    motes = hades_work->pool.motes;
    t = (HadesClock *)&D_80162978[D_8015169C];
    for (j = 0; j < 20; j++)
        MOTE_PAD->flow[j] = hades_flows[j];
    hades_draw_motes(motes, MOTE_PAD);
    if (t->frame >= 0x44)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame < 40) {
        big = 0x1810;
        n = (80 - t->frame) / 6 + rand() % 6;
        for (j = 0; j < n; j++) {
            for (i = 0; i < 430; i++) {
                if (!motes[i].state)
                    break;
            }
            if (i >= 430)
                break;
            motes[i].state = rand() % 8;
            motes[i].until = (short)(motes[i].state + 16) + rand() % 14;
            motes[i].x = rand() % 8000 - 4000;
            motes[i].y = rand() % 2100 - 940;
            motes[i].z = -(rand() % 1500 + 400);
            motes[i].step = 0x80 / (rand() % 6 + 6);
            motes[i].colour.half.blue = 0;
            motes[i].to_red = 0;
            motes[i].colour.half.red = 0x80;
            motes[i].slow = rand() % 40 + 22;
            motes[i].size = big * (rand() % 3584 + 0x800) >> 12;
        }
    }
    t->frame++;
}

/* At frame 2 starts the rising motes, clearing them. */
void hades_rising_motes_start_task(void)
{
    HadesClock *t;
    int i;

    if (D_80062D98)
        return;
    t = (HadesClock *)&D_80162978[D_8015169C];
    if (t->frame == 2) {
        battle_task_start(hades_rising_motes_task);
        for (i = 429; i >= 0; i--)
            hades_work->pool.motes[i].state = 0;
        t->state = -1;
    }
    t->frame++;
}

/* At frame 2 starts the flakes, clearing them. */
void hades_flakes_start_task(void)
{
    HadesClock *t;
    int i;

    if (D_80062D98)
        return;
    t = (HadesClock *)&D_80162978[D_8015169C];
    if (t->frame == 2) {
        battle_task_start(hades_flakes_task);
        for (i = 299; i >= 0; i--)
            hades_work->flakes[i].state = 0;
        t->state = -1;
    }
    t->frame++;
}

/* At frame 2 starts the falling motes; it clears the flakes, not the motes. */
void hades_falling_motes_start_task(void)
{
    HadesClock *t;
    int i;

    if (D_80062D98)
        return;
    t = (HadesClock *)&D_80162978[D_8015169C];
    if (t->frame == 2) {
        battle_task_start(hades_falling_motes_task);
        for (i = 299; i >= 0; i--)
            hades_work->flakes[i].state = 0;
        t->state = -1;
    }
    t->frame++;
}

/* A pillar: for 22 frames its colour cycles, then fades out; 28 frames. */
void hades_target_pillar_task(void)
{
    HadesTargetPillar *t = (HadesTargetPillar *)&D_80162978[D_8015169C];
    HadesModel *pad;
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    int k, next, dp;

    rot.vx = 0;
    rot.vy = t->turn;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->size;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    pad = MODEL_PAD;
    pad->model = (unsigned int *)hades_target_pillar_model;
    pad->depth = 12;
    pad->ot = D_801517C0->ot;
    pad->packet = D_80163C74;
    if (t->frame < 22) {
        next = t->phase + 1;
        k = t->frame % t->period;
        if (next >= 4)
            next = 0;
        dp = 0x1000 / t->period * k;
        pad->base.word = hades_pillar_colours[t->phase];
        pad->far.word = hades_pillar_colours[next];
        if (k == t->period - 1 && !D_80062D98) {
            if (++t->phase >= 4)
                t->phase = 0;
        }
    } else {
        next = t->phase + 1;
        k = 22 % t->period;
        if (next >= 4)
            next = 0;
        dp = 0x1000 / t->period * k;
        pad->base.word = hades_pillar_colours[t->phase];
        pad->far.word = hades_pillar_colours[next];
        SetFarColor(pad->far.c.r, pad->far.c.g, pad->far.c.b);
        DpqColor(&pad->base.c, dp, &pad->base.c);
        pad->far.c.r = pad->far.c.g = pad->far.c.b = 0;
        dp = (t->frame - 22) * 682;
    }
    D_80163C74 = hades_draw_model_faded(pad, dp);
    if (t->frame >= 28)
        t->state = -1;
    if (D_80062D98)
        return;
    t->turn += t->spin;
    t->size += t->grow;
    t->frame++;
}

/* Order: the game adds 0x800 to i << 8 before the random part, this C after. */
#ifdef NON_MATCHING
/* A pillar on a target at its hit bone, sized by it; nothing here calls it. */
void hades_target_pillar_unused(int target)
{
    HadesTargetPillar *p;
    SVECTOR at;
    int i, size, grow, spread;

    battle_bone_position(target, D_801518E4[target].bone[0], &at);
    size = D_801518E4[target].size + 0x100;
    if (size > 0x76C)
        size = 0x76C;
    grow = (size << 12) / 1250;
    for (i = 0; i < 1; i++) {
        p = (HadesTargetPillar *)&D_80162978[battle_task_start(hades_target_pillar_task)];
        p->pos = at;
        p->pos.pad = rand() % 8 + 1;
        spread = size * (i + 1);
        p->pos.vy += rand() % spread - (spread >> 1);
        p->turn = 0;
        p->spin = rand() % 100 + 40;
        p->size = grow * (rand() % 1536 + ((i << 8) + 0x800)) >> 12;
        p->grow = p->size / 20;
        p->phase = 0;
        p->pad1C[0] = 0;
        p->period = 5;

    }
}
#else
INCLUDE_ASM("asm/magic/hades/nonmatchings/hades", hades_target_pillar_unused);
#endif

/* A target's task: every 11 frames a pillar somewhere on it, 44 frames. */
void hades_target_task(void)
{
    HadesTargetPillar *t;
    HadesTargetPillar *p;

    if (D_80062D98)
        return;
    t = (HadesTargetPillar *)&D_80162978[D_8015169C];
    if (!(short)(t->frame % 11)) {
        p = (HadesTargetPillar *)&D_80162978[battle_task_start(hades_target_pillar_task)];
        p->pos = t->pos;
        p->pos.vy += rand() % t->size - (t->size >> 1);
        p->turn = rand() % 4096;
        p->spin = rand() % 100 + 40;
        p->size = 0xE14;
        p->grow = 0xB4;
        p->period = 5;
        p->phase = 0;
    }
    if (t->frame >= 44)
        t->state = -1;
    t->frame++;
}

void hades_target(int target, int attacker)
{
    HadesTargetPillar *t = (HadesTargetPillar *)&D_80162978[battle_task_start(hades_target_task)];
    int size;

    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
    size = D_801518E4[target].size + 0x100;
    if (size > 0x76C)
        size = 0x76C;
    t->size = size;
}

/* At frame 1 a hit request and the rings and embers end; at 2 the targets' pillars, 2 frames apart. */
void hades_target_pillars_task(void)
{
    HadesClock *t;

    if (D_80062D98)
        return;
    t = (HadesClock *)&D_80162978[D_8015169C];
    if (t->frame == 1) {
        battle_new_hit_request(2);
        hades_hit_flag |= 0x80000000;
    }
    if (t->frame == 2) {
        battle_each_target(hades_targets, hades_attacker, 2, hades_target);
        t->state = -1;
    }
    t->frame++;
}

/* At frame 42 the targets are hit. */
void hades_hit_task(void)
{
    HadesClock *t;
    int i, bit;

    if (D_80062D98)
        return;
    t = (HadesClock *)&D_80162978[D_8015169C];
    if (t->frame == 42) {
        for (i = 0; i < 10; i++) {
            bit = 1 << i;
            if (hades_targets & bit)
                battle_queue_target_hit(i);
        }
        t->state = -1;
    }
    t->frame++;
}

/* The run: fog in; Hades rises with sounds 0x294-0x296; the cauldron, the flames, the wisps and the column, the
 * embers as he leaves (0x297-0x29C); the rings, the flakes (0x29D-0x29F), the falling motes, the hit, the pillars;
 * fog out. */
void hades_main_task(void)
{
    HadesRun *t;
    int f;

    CompMatrix(&D_800FA63C.m, &D_801F0C60, &D_801F78D8);
    CompMatrix(&D_801F78D8, &D_801F7938, &D_801F7958);
    if (D_80062D98)
        return;
    t = (HadesRun *)&D_80162978[D_8015169C];
    f = t->frame;
    if (f < 5) {
        if (!f)
            battle_task_start(hades_fog_in_task);
    } else if ((f -= 5) < 40) {
        if (!f) {
            battle_task_start(hades_flames_task);
            battle_task_start(hades_smoke_trails_task);
            battle_sound(0x22, 0x40, 0x294, 0x295, 0x296);
        }
    } else if ((f -= 40) < 10) {
    } else if ((f -= 10) < 60) {
        if (!f)
            battle_task_start(hades_spin_start_task);
    } else if ((f -= 60) < 60) {
        if (!f)
            battle_task_start(hades_pillars_task);
    } else if ((f -= 60) < 30) {
        if (!f)
            battle_task_start(hades_burst_task);
        if (f == 3)
            battle_sound(0x22, 0x40, 0x297, 0x298, 0x299);
    } else if ((f -= 30) < 30) {
        if (!f) {
            hades_trails_used = 0;
            battle_task_start(hades_wisps_task);
            battle_task_start(hades_column_start_task);
            battle_task_start(hades_leave_task);
        }
    } else if ((f -= 30) < 48) {
        if (f == 41)
            battle_sound(0x22, 0x40, 0x29A, 0x29B, 0x29C);
    } else if ((f -= 48) < 62) {
    } else if ((f -= 62) < 30) {
        if (!f) {
            battle_task_start(hades_rings_task);
            battle_task_start(hades_flakes_start_task);
        }
        if (f == 3)
            battle_sound(0x22, 0x40, 0x29D, 0x29E, 0x29F);
    } else if ((f -= 30) < 999) {
        if (!f) {
            battle_task_start(hades_falling_motes_start_task);
            battle_task_start(hades_target_pillars_task);
            battle_task_start(hades_hit_task);
        }
        if (f == 68) {
            battle_task_start(hades_fog_out_task);
            t->state = -1;
        }
    }
    t->frame++;
}

/* Two instructions swapped: the game loads the task array's address before shifting the new slot. */
#ifdef NON_MATCHING
/* Sets the stage up: its matrices facing the targets' middle from the attacker's side, the embers' palette turned
 * a step a row, and the camera script. */
void hades_setup_task(void)
{
    HadesRun *t;
    VECTOR scale;
    SVECTOR rot;
    int i, j;
    unsigned short c, *src;

    D_80162978[D_8015169C].t.state = -1;
    t = (HadesRun *)&D_80162978[battle_task_start(hades_main_task)];
    battle_targets_middle(hades_targets, &t->pos);
    RotMatrixYXZ(&D_801F0CA0, &D_801F7938);
    scale.vx = scale.vy = scale.vz = 0xE00;
    ScaleMatrix(&D_801F7938, &scale);
    D_801F7938.t[0] = 0;
    D_801F7938.t[1] = -1665;
    D_801F7938.t[2] = 0;
    if (t->pos.vz < D_801518E4[hades_attacker].node.pos.vz) {
        D_801F0C60.t[2] = t->pos.vz + 0x157C;
    } else {
        D_801F0CA0.vy = 0x800;
        D_801F0C60.t[2] = t->pos.vz - 0x157C;
    }
    RotMatrixYXZ(&D_801F0CA0, &D_801F0C60);
    rot.vx = 0;
    rot.vy = 100;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &hades_grow_matrix);
    src = hades_ember_palette;
    for (j = 0; j < 15; j++) {
        c = *src++;
        hades_ember_palettes[j][0] = 0;
        for (i = 0; i < 15; i++)
            hades_ember_palettes[i][(i + j) % 15 + 1] = c;
    }
    hades_camera_start(hades_camera_script, &D_801F0C60, hades_attacker);
}
#else
INCLUDE_ASM("asm/magic/hades/nonmatchings/hades", hades_setup_task);
#endif

void hades_begin(int targets, int attacker)
{
    battle_queue_tim(hades_texture, 0, 0, 0);
    battle_task_start(hades_setup_task);
    hades_work = (HadesWork *)hades_texture;
    hades_targets = targets;
    hades_attacker = attacker;
    hades_hit_flag = 0;
}
