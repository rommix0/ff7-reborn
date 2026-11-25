/* MAGIC/ALEX.BIN, Alexander: switch tables to 0x801B0040, the code to 0x801B6BEC, then its data (the summon's model
 * file at 0x801DED44, its textures, sprites and morph keys) to 0x801EE17C, then bss. GCC 2.6.3, ASPSX 2.21 with
 * --expand-div (its divides carry break checks), -G0. */

#include "magic.h"

/* A file as loaded, LZS sections (BATTLE.X's): what the entry returns, the summon's model. */
typedef struct {
    int count;
    int offsets[0];
} BattleSections;

/* A flipbook as battle_draw_sprite_set draws it (BATTLE.X's). */
typedef struct {
    unsigned char *data; /* the frames from +8; +4 their count */
    unsigned int rgbc;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

/* libgte's colour vector. */
typedef struct {
    unsigned char r, g, b, cd;
} CVECTOR;

/* A record of the file's own pool (24 bytes, alex_pool[200]; alex_pool_add hands out the next, its function called
 * with it each frame): a dust puff, a puff or a spark. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short dx, dy, dz; /* the summon's dust (alex_dust_update) turns about the origin by dx instead */
    short pad12;
    short scale;
    short pad16;
} AlexBit;

/* The quad the water's surface is cut into, in the scratchpad (alex_water_quad). */
typedef struct {
    SVECTOR v[4];
    MATRIX m;
    long p, flag;
} AlexQuad;

typedef struct {
    short state, frame;
} AlexTask;

/* The camera script's task: its words at pc. */
typedef struct {
    short state, frame;
    short pad4[4];
    short *pc;
    MATRIX *space; /* what the points are placed under, or none */
    short actor; /* word 6's actor 0 */
} AlexCamera;

/* The eye or the point it looks at (alex_eye, alex_look), as the camera script drives it. */
typedef struct {
    short op; /* the word running; 8 not driven */
    short frames; /* left of it */
    int dist, step; /* word 3: from the other point; word 5: the ease, 0-0x1000 */
    short actor, bone; /* hung on, -1 none */
    SVECTOR pos;
    SVECTOR base; /* word 4: the acceleration */
    SVECTOR vel;
} AlexCamPoint;

/* A rock (kind 0-2) or a puff thrown up: flies at d, slowing by a sixteenth a frame (a rock falls and tumbles). */
typedef struct {
    short state, frame; /* a rock's state is its kind */
    SVECTOR pos;
    short dx, dy, dz;
    short pad12;
    unsigned char rx, ry, rz; /* a rock's turn, in sixteenths */
    unsigned char pad17;
    short scale;
    short rise; /* alex_blown_rock_task's: added to pos.vy each frame, easing */
} AlexRock;

/* A stone pillar: pos, turned by rot, stretched along x by scale. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR rot;
    short pad14[2];
    short scale;
} AlexStone;

/* A beam's sweep: two points turned about pos.vy, swept along two angles; each frame it lays a triangle and a wall
 * between the last points and the new. */
typedef struct {
    short state, frame;
    short a, b;    /* the angles */
    short turn;
    short padA;
    short da, db;  /* added to a and b each step */
    short pad10[4];
    short radius;
} AlexSweep;

/* A task the timeline starts, seen as the kind it starts. */
typedef union {
    AlexRock rock;
    AlexSweep sweep;
} AlexKid;

/* A strip of the sweep: a triangle (fan from the file's corner of kind state) and a wall between p0 and p1. */
typedef struct {
    short state, frame; /* the wall's state is the sweep's frame when laid */
    SVECTOR p0;
    SVECTOR p1;
    short pad14[4];
    short fade0, fade1; /* the triangle's corners' colour ramp starts */
} AlexStrip;

/* The scratchpad as each part uses it, through the file's pointers to it. */
typedef struct {
    SVECTOR rot;
    VECTOR scale;
    MATRIX m;
} AlexRockScratch;
typedef struct {
    SVECTOR v;
    MATRIX m;
} AlexAim;
typedef struct {
    long otz, p, flag;
} AlexDepth;
typedef struct {
    SVECTOR q[4];
    long p, flag;
} AlexBand;
typedef struct {
    SVECTOR a, b;
    MATRIX m;
} AlexSweepScratch;
typedef struct {
    MATRIX m;
    int pad20[3];
    VECTOR scale;
} AlexStoneScratch;
typedef struct {
    long p, flag;
} AlexPF;

/* A triangle of the rubble. */
typedef struct {
    SVECTOR v[3];
} AlexTri;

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

/* A model part's polygons, after its vertices: textured triangles and quads, gouraud triangles and quads. Vertices
 * are byte offsets into the part's vertices. */
typedef struct {
    short v[3];
    unsigned char grey, pad7;
    unsigned int uv0; /* and the CLUT */
    unsigned short uv1, uv2;
} AlexFT3;

typedef struct {
    short v[4];
    unsigned int uv0;
    unsigned short uv1, uv2, uv3;
    unsigned char grey, pad13;
} AlexFT4;

typedef struct {
    short v[3], pad6;
    unsigned int rgb[3];
} AlexG3;

typedef struct {
    short v[4];
    unsigned int rgb[4];
} AlexG4;

int rsin(int a);
int rcos(int a);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int VectorNormalS(VECTOR *v0, SVECTOR *v1);
VECTOR *ApplyRotMatrix(SVECTOR *v0, VECTOR *v1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
int SquareRoot0(int a);
unsigned long RotTransPers3(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, long *sxy0, long *sxy1, long *sxy2, long *p,
                            long *flag);
long RotTransPers4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                   long *p, long *flag);
void ReadGeomOffset(long *x, long *y);
void SetGeomOffset(long x, long y);
void func_80044244(unsigned int *ot, int n);    /* ClearOTagR */
void func_80044AC0(DR_ENV *p, DRAWENV *env);     /* SetDrawEnv */
void func_80044978(DR_ENV *p, RECT *r);          /* SetDrawArea */
void func_800449FC(DR_ENV *p, short *ofs);       /* SetDrawOffset */
void AddPrims(void *ot, void *head, void *tail);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
BattleHitRequest *battle_new_hit_request(int kind);
void battle_ease_start(int to, int n);
void battle_fade_in(int n);
void battle_fade_out(int n);
void battle_wait_flag(void);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
void battle_queue_tim(void *tim, short page, short x, short y);

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the stage's far colour */
extern struct {
    short v;
} D_800F5B74;
extern unsigned char D_800F8380;
extern void *D_8016209C; /* the stage's section 1 */
extern BattleVec D_80158D00, D_801031E8; /* the camera's eye and the point it looks at */

extern unsigned char alex_tim[];  /* the texture (a TIM) */
extern unsigned char alex_tim2[]; /* the second texture (a TIM) */
extern unsigned char alex_water_part[]; /* the water's model part */
extern unsigned char alex_dust_book[]; /* the dust's flipbook: +4 its frames */
extern BattleSections alex_model;
extern MATRIX alex_place;           /* the summon's place */
extern SVECTOR alex_turn;          /* and turn */
extern BattleDraw alex_stage_draw; /* the stage, drawn again into the water's reflection */
extern TILE alex_reflect_tile;
extern POLY_FT4 alex_reflect_quad;
extern short alex_script0[], alex_script1[]; /* the summon's two camera scripts */
extern MATRIX alex_sprite_m;
extern MATRIX alex_reflect_base_m;
extern MATRIX alex_reflect_m;
extern RECT alex_reflect_rect;
extern BattleDraw alex_water_draw; /* the water */
extern MATRIX alex_water_m;
extern SVECTOR *alex_water_keys[10]; /* the water's morph keys */
extern int alex_water_buffer; /* which of the two buffers below */
extern POLY_F4 alex_water_quads[2][4];
extern AlexQuad *alex_water_quad;
extern BattleSpriteSet alex_dust_set; /* the dust */
extern BattleDraw alex_rock_draw;       /* a rock */
extern void *alex_rock_models[3];         /* the rocks' models */
extern AlexRockScratch *alex_rock_scratch;
extern BattleSpriteSet alex_sparks;  /* the sparks */
extern SVECTOR alex_spark_from;          /* where the sparks are thrown from */
extern AlexAim *alex_aim;
extern SVECTOR alex_fan_corners[2];       /* the strips' fan corners */
extern AlexDepth *alex_depth;
extern AlexBand *alex_band;
extern AlexSweepScratch *alex_sweep_scratch;
extern BattleDraw alex_grow_draw;       /* the growing model */
extern BattleDraw alex_pillar_draw;       /* a pillar */
extern AlexStoneScratch *alex_pillar_scratch;
extern BattleDraw alex_dome_draw;       /* the dome */
extern MATRIX alex_dome_matrix;           /* the dome's scale */
extern MATRIX *alex_dome_out;
extern unsigned char *alex_flash_frames[12]; /* the flash's frames */
extern BattleSpriteSet alex_flash;  /* the flash */
extern MATRIX alex_flash_matrix;
extern BattleDraw alex_blown_draw;       /* a rock blown up */
extern void *alex_blown_models[3];         /* its models */
extern AlexRockScratch *alex_blown_scratch;
extern AlexPF *alex_rubble_depth;
extern SVECTOR alex_hands[2];       /* where the hands throw the dust from */
extern SVECTOR *alex_rubble_point;
extern AlexCamPoint alex_eye, alex_look; /* the eye, the point it looks at */
extern AlexCamPoint *alex_cam_point, *alex_cam_other; /* the one a word drives, the other */
extern DR_ENV alex_reflect_env;
extern DR_ENV alex_reflect_area;
extern DR_ENV alex_reflect_offset;
extern short alex_reflect_origin[2];
extern int alex_shake_y, alex_shake_z; /* the camera's shake, up and along */
extern SVECTOR alex_water_delta[]; /* the water's vertices less the key's */
extern unsigned int alex_water_ot[2][256];
extern short alex_jet_turn[3];         /* the spark jets' turns */
extern short alex_jet_wait[3];         /* frames to each jet's next turn */
extern short alex_jet_speed[3];         /* the jets' speeds */
extern POLY_G3 *alex_g3;
extern POLY_G4 *alex_g4;
extern MATRIX alex_camera_m;           /* the camera's, set for the frame */
extern int alex_targets;              /* the targets */
extern short alex_script_vars[];          /* the camera script's variables, from 1 */
extern AlexBit alex_pool[200];
extern void (*alex_pool_fns[200])(AlexBit *b);
extern AlexTri alex_rubble[100];     /* the rubble */

void alex_begin(int targets, int attacker);
void alex_camera_task(void);
unsigned int *alex_draw_part(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p);
unsigned int *alex_draw_water_part(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p);
void alex_water_task(void);

BattleSections *alex_start(int targets, int attacker)
{
    alex_begin(targets, attacker);
    return &alex_model;
}

/* The script's next word: below zero, one of the variables. */
int alex_script_word(short **pc)
{
    int v = *(*pc)++;

    if (v < 0)
        v = alex_script_vars[-v];
    return v;
}

/* Runs the summon's camera script: the eye and the point it looks at each follow their own words (bit 0x40 picks the
 * eye), each word lasting its frames; with a frame of reference (x10) both are placed under it, else taken as they are.
 * Words: 0/8 wait, 1 place, 2 glide, 3 swing about the other point, 4 accelerate, 5 ease (a double sine), 6 hang on an
 * actor's bone, 7 let go. */
void alex_camera_task(void)
{
    AlexCamera *t = (AlexCamera *)&D_80162978[D_8015169C];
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
        alex_look.actor = alex_eye.actor = -1;
        alex_eye.frames = 0;
        alex_look.frames = 0;
        t->frame = 1;
    }
    while (!alex_eye.frames || !alex_look.frames) {
        op = *t->pc++;
        if (op & 0x40) {
            alex_cam_point = &alex_eye;
            alex_cam_other = &alex_look;
        } else {
            alex_cam_point = &alex_look;
            alex_cam_other = &alex_eye;
        }
        alex_cam_point->op = op & 0xFF3F;
        switch ((short)(op & 0xFF3F)) {
        case 1:
            alex_cam_point->pos.vx = *t->pc++;
            alex_cam_point->pos.vy = *t->pc++;
            alex_cam_point->pos.vz = *t->pc++;
            break;
        case 2:
            alex_cam_point->frames = alex_script_word(&t->pc);
            alex_cam_point->vel.vx = (*t->pc++ - alex_cam_point->pos.vx) / alex_cam_point->frames;
            alex_cam_point->vel.vy = (*t->pc++ - alex_cam_point->pos.vy) / alex_cam_point->frames;
            alex_cam_point->vel.vz = (*t->pc++ - alex_cam_point->pos.vz) / alex_cam_point->frames;
            break;
        case 3:
            d->vx = alex_cam_other->pos.vx - alex_cam_point->pos.vx;
            d->vy = alex_cam_other->pos.vy - alex_cam_point->pos.vy;
            d->vz = alex_cam_other->pos.vz - alex_cam_point->pos.vz;
            alex_cam_point->dist = SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz);
            alex_cam_point->base = alex_cam_point->pos;
            alex_cam_point->frames = alex_script_word(&t->pc);
            d->vx = *t->pc++;
            d->vy = *t->pc++;
            d->vz = *t->pc++;
            alex_cam_point->vel.vx = (d->vx - alex_cam_point->pos.vx) / alex_cam_point->frames;
            alex_cam_point->vel.vy = (d->vy - alex_cam_point->pos.vy) / alex_cam_point->frames;
            alex_cam_point->vel.vz = (d->vz - alex_cam_point->pos.vz) / alex_cam_point->frames;
            if (alex_cam_other->op == 2) {
                p->vx = alex_cam_other->pos.vx + alex_cam_other->vel.vx * alex_cam_other->frames;
                p->vy = alex_cam_other->pos.vy + alex_cam_other->vel.vy * alex_cam_other->frames;
                p->vz = alex_cam_other->pos.vz + alex_cam_other->vel.vz * alex_cam_other->frames;
            } else {
                p->vx = alex_cam_other->pos.vx;
                p->vy = alex_cam_other->pos.vy;
                p->vz = alex_cam_other->pos.vz;
            }
            d->vx -= p->vx;
            d->vy -= p->vy;
            d->vz -= p->vz;
            alex_cam_point->step = (SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz) - alex_cam_point->dist) /
                               alex_cam_point->frames;
            break;
        case 4:
            alex_cam_point->frames = alex_script_word(&t->pc);
            d->vx = *t->pc++ - alex_cam_point->pos.vx;
            d->vy = *t->pc++ - alex_cam_point->pos.vy;
            d->vz = *t->pc++ - alex_cam_point->pos.vz;
            alex_cam_point->base.vx = (d->vx - alex_cam_point->vel.vx * alex_cam_point->frames) * 2 /
                                  (alex_cam_point->frames * alex_cam_point->frames);
            alex_cam_point->base.vy = (d->vy - alex_cam_point->vel.vy * alex_cam_point->frames) * 2 /
                                  (alex_cam_point->frames * alex_cam_point->frames);
            alex_cam_point->base.vz = (d->vz - alex_cam_point->vel.vz * alex_cam_point->frames) * 2 /
                                  (alex_cam_point->frames * alex_cam_point->frames);
            break;
        case 5:
            alex_cam_point->frames = alex_script_word(&t->pc);
            alex_cam_point->dist = 0;
            alex_cam_point->base.vx = alex_cam_point->pos.vx;
            alex_cam_point->base.vy = alex_cam_point->pos.vy;
            alex_cam_point->base.vz = alex_cam_point->pos.vz;
            alex_cam_point->step = 0x1000 / alex_cam_point->frames;
            alex_cam_point->vel.vx = *t->pc++ - alex_cam_point->pos.vx;
            alex_cam_point->vel.vy = *t->pc++ - alex_cam_point->pos.vy;
            alex_cam_point->vel.vz = *t->pc++ - alex_cam_point->pos.vz;
            break;
        case 6:
            if (!(alex_cam_point->actor = *t->pc++))
                alex_cam_point->actor = t->actor;
            alex_cam_point->bone = *t->pc++;
            break;
        case 7:
            alex_cam_point->actor = -1;
            break;
        case 0:
        case 8:
            alex_cam_point->frames = alex_script_word(&t->pc);
            break;
        default:
            t->state = -1;
            return;
        }
    }
    alex_cam_point = &alex_eye;
    alex_cam_other = &alex_look;
    for (i = 0; i < 2; i++) {
        switch (alex_cam_point->op) {
        case 4:
            alex_cam_point->vel.vx += alex_cam_point->base.vx;
            alex_cam_point->vel.vy += alex_cam_point->base.vy;
            alex_cam_point->vel.vz += alex_cam_point->base.vz;
        case 2:
            alex_cam_point->pos.vx += alex_cam_point->vel.vx;
            alex_cam_point->pos.vy += alex_cam_point->vel.vy;
            alex_cam_point->pos.vz += alex_cam_point->vel.vz;
            break;
        case 3:
            alex_cam_point->base.vx += alex_cam_point->vel.vx;
            alex_cam_point->base.vy += alex_cam_point->vel.vy;
            alex_cam_point->base.vz += alex_cam_point->vel.vz;
            alex_cam_point->dist += alex_cam_point->step;
            v->vx = alex_cam_other->pos.vx - alex_cam_point->base.vx;
            v->vy = alex_cam_other->pos.vy - alex_cam_point->base.vy;
            v->vz = alex_cam_other->pos.vz - alex_cam_point->base.vz;
            VectorNormalS(v, d);
            alex_cam_point->pos.vx = alex_cam_other->pos.vx - (d->vx * alex_cam_point->dist >> 12);
            alex_cam_point->pos.vy = alex_cam_other->pos.vy - (d->vy * alex_cam_point->dist >> 12);
            alex_cam_point->pos.vz = alex_cam_other->pos.vz - (d->vz * alex_cam_point->dist >> 12);
            break;
        case 5:
            s = alex_cam_point->dist += alex_cam_point->step;
            s = rsin(rsin(s / 4) / 4);
            alex_cam_point->pos.vx = alex_cam_point->base.vx + (alex_cam_point->vel.vx * s >> 12);
            alex_cam_point->pos.vy = alex_cam_point->base.vy + (alex_cam_point->vel.vy * s >> 12);
            alex_cam_point->pos.vz = alex_cam_point->base.vz + (alex_cam_point->vel.vz * s >> 12);
            break;
        case 0:
        case 1:
            break;
        }
        alex_cam_point->frames--;
        alex_cam_point = &alex_look;
        alex_cam_other = &alex_eye;
    }
place:
    if (t->space) {
        if (alex_eye.op != 8) {
            SetRotMatrix(t->space);
            SetTransMatrix(t->space);
            if (alex_eye.actor == -1) {
                RotTrans(&alex_eye.pos, v, &flag);
                D_80158D00.x = v->vx;
                D_80158D00.y = v->vy;
                D_80158D00.z = v->vz;
            } else {
                ApplyRotMatrix(&alex_eye.pos, v);
                if (alex_eye.bone != -1) {
                    battle_bone_position(alex_eye.actor, alex_eye.bone, d);
                } else {
                    d->vx = D_801518E4[alex_eye.actor].node.pos.vx;
                    d->vy = D_801518E4[alex_eye.actor].node.pos.vy;
                    d->vz = D_801518E4[alex_eye.actor].node.pos.vz;
                }
                D_80158D00.x = v->vx + d->vx;
                D_80158D00.y = v->vy + d->vy;
                D_80158D00.z = v->vz + d->vz;
                SetRotMatrix(t->space);
                SetTransMatrix(t->space);
            }
        }
        if (alex_look.op == 8)
            return;
        if (alex_look.actor == -1) {
            RotTrans(&alex_look.pos, v, &flag);
            D_801031E8.x = v->vx;
            D_801031E8.y = v->vy;
            D_801031E8.z = v->vz;
        } else {
            ApplyRotMatrix(&alex_look.pos, v);
            if (alex_look.bone != -1) {
                battle_bone_position(alex_look.actor, alex_look.bone, d);
            } else {
                d->vx = D_801518E4[alex_look.actor].node.pos.vx;
                d->vy = D_801518E4[alex_look.actor].node.pos.vy;
                d->vz = D_801518E4[alex_look.actor].node.pos.vz;
            }
            D_801031E8.x = v->vx + d->vx;
            D_801031E8.y = v->vy + d->vy;
            D_801031E8.z = v->vz + d->vz;
        }
    } else {
        if (alex_eye.op != 8)
            *(SVECTOR *)&D_80158D00 = alex_eye.pos;
        if (alex_look.op != 8)
            *(SVECTOR *)&D_801031E8 = alex_look.pos;
    }
}

void alex_camera_start(short *pc, MATRIX *space, int actor)
{
    AlexCamera *t = (AlexCamera *)&D_80162978[battle_task_start(alex_camera_task)];

    t->pc = pc;
    t->space = space;
    t->actor = actor;
}

#ifdef NON_MATCHING
/* Registers throughout (the GTE steps, the lists and the packet code as the game's; the shade test is lh there,
 * lhu here, and the vertex pointers and constants land in other registers). */
/* Draws a model part (BattleDraw, as battle_draw_part takes it) into ot, each polygon at its average depth >> (14 -
 * depth): its textured triangles and quads, then its gouraud triangles and quads. */
unsigned int *alex_draw_part(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p)
{
    long flag, opz, otz;
    unsigned int c;
    unsigned char *verts;
    union {
        short *s;
        AlexFT3 *ft3;
        AlexFT4 *ft4;
        AlexG3 *g3;
        AlexG4 *g4;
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
INCLUDE_ASM("asm/magic/alex/nonmatchings/alex", alex_draw_part);
#endif

/* Draws the stage again, under m, into the rectangle r of the frame not shown: the water's reflection. */
void alex_draw_reflection(MATRIX *m, RECT *r)
{
    long ofx, ofy;

    func_80044AC0(&alex_reflect_env, &D_800FAFF4[D_800F8368 ^ 1].draw);
    AddPrim(&D_801517C0->tail[5], &alex_reflect_env);
    alex_reflect_quad.x1 = alex_reflect_quad.x3 = r->w;
    alex_reflect_quad.y2 = alex_reflect_quad.y3 = r->h;
    AddPrim(&D_801517C0->tail[5], &alex_reflect_quad);
    ReadGeomOffset(&ofx, &ofy);
    SetGeomOffset(r->w / 2, r->h / 2);
    SetRotMatrix(m);
    SetTransMatrix(m);
    alex_stage_draw.model = D_8016209C;
    SetFarColor(D_800F5B70, D_800F5B71, D_800F5B72);
    alex_stage_draw.shade = D_800F5B74.v;
    D_80163C74 = alex_draw_part(&alex_stage_draw, &D_801517C0->tail[5], 0, D_80163C74);
    SetGeomOffset(ofx, ofy);
    alex_reflect_tile.w = r->w;
    alex_reflect_tile.h = r->h;
    AddPrim(&D_801517C0->tail[5], &alex_reflect_tile);
    func_80044978(&alex_reflect_area, r);
    AddPrim(&D_801517C0->tail[5], &alex_reflect_area);
    alex_reflect_origin[0] = r->x;
    alex_reflect_origin[1] = r->y;
    func_800449FC(&alex_reflect_offset, alex_reflect_origin);
    AddPrim(&D_801517C0->tail[5], &alex_reflect_offset);
}

void alex_morph_delta(int *part, SVECTOR *key, SVECTOR *out)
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

void alex_morph(int *part, SVECTOR *key, SVECTOR *delta, int t)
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
/* As alex_draw_part, and the lowest-vertex test branches the other way round. */
/* alex_draw_part for the water: its textured polygons are darkened by their lowest vertex's height (y / 4 as the depth
 * cue) rather than by the draw's shade. */
unsigned int *alex_draw_water_part(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p)
{
    long flag, opz, otz;
    unsigned int c;
    unsigned char *verts;
    union {
        short *s;
        AlexFT3 *ft3;
        AlexFT4 *ft4;
        AlexG3 *g3;
        AlexG4 *g4;
    } at;
    SVECTOR *v0, *v1, *v2;
    unsigned short tpage;
    short y;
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
        y = v0->vy < v1->vy && v0->vy < v2->vy ? v0->vy : v1->vy < v2->vy ? v1->vy : v2->vy;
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
            if (y) {
                gte_ldrgb(&c);
                gte_lddp(y >> 2);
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
        y = v0->vy < v1->vy && v0->vy < v2->vy ? v0->vy : v1->vy < v2->vy ? v1->vy : v2->vy;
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
            if (y) {
                gte_ldrgb(&c);
                gte_lddp(y >> 2);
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
INCLUDE_ASM("asm/magic/alex/nonmatchings/alex", alex_draw_water_part);
#endif

void alex_pool_clear(void)
{
    int i;

    for (i = 0; i < 200; i++)
        alex_pool_fns[i] = 0;
}

AlexBit *alex_pool_add(void (*fn)(AlexBit *d))
{
    int i;

    for (i = 0; i < 200; i++) {
        if (!alex_pool_fns[i]) {
            alex_pool_fns[i] = fn;
            alex_pool[i].state = 0;
            alex_pool[i].frame = 0;
            return &alex_pool[i];
        }
    }
    return 0;
}

/* Runs the pool; ends once it's empty and the last task. */
void alex_pool_task(void)
{
    AlexTask *t = (AlexTask *)&D_80162978[D_8015169C];
    int i, live = 0;

    for (i = 0; i < 200; i++) {
        if (!alex_pool_fns[i])
            continue;
        alex_pool_fns[i](&alex_pool[i]);
        if (alex_pool[i].state == -1)
            alex_pool_fns[i] = 0;
        else
            live++;
    }
    if (!live && D_80162080 < 2)
        t->state = -1;
}

/* A matrix at pos under the camera, scaled, pushed push units away from the eye; set as the GTE's. */
MATRIX *alex_sprite_matrix(SVECTOR *pos, short scale, int push)
{
    VECTOR n;
    long flag;

    alex_sprite_m.m[0][0] = alex_sprite_m.m[1][1] = alex_sprite_m.m[2][2] = scale;
    SetRotMatrix(&alex_camera_m);
    SetTransMatrix(&alex_camera_m);
    RotTrans(pos, (VECTOR *)alex_sprite_m.t, &flag);
    if (push) {
        VectorNormal((VECTOR *)alex_sprite_m.t, &n);
        alex_sprite_m.t[0] += push * n.vx >> 12;
        alex_sprite_m.t[1] += push * n.vy >> 12;
        alex_sprite_m.t[2] += push * n.vz >> 12;
    }
    SetRotMatrix(&alex_sprite_m);
    SetTransMatrix(&alex_sprite_m);
    return &alex_sprite_m;
}

/* Shakes the camera: up and down 40 frames, along 30, then up and down dying away over 10. */
void alex_shake_task(void)
{
    AlexTask *t = (AlexTask *)&D_80162978[D_8015169C];
    int f;

    if (D_80062D98)
        return;
    f = t->frame;
    alex_shake_z = 0;
    alex_shake_y = 0;
    if (f < 40) {
        alex_shake_y = 50;
    } else if ((f -= 40) < 30) {
        alex_shake_z = 50;
    } else if ((f -= 30) < 10) {
        alex_shake_y = (0x1000 - (f << 12) / 10) * 50 >> 12;
    } else {
        t->state = -1;
        return;
    }
    if (t->frame & 1) {
        D_80158D00.y += alex_shake_y;
        D_801031E8.y += alex_shake_y;
        D_80158D00.z += alex_shake_z;
        D_801031E8.z += alex_shake_z;
    } else {
        D_80158D00.y -= alex_shake_y;
        D_801031E8.y -= alex_shake_y;
        D_80158D00.z -= alex_shake_z;
        D_801031E8.z -= alex_shake_z;
    }
    t->frame++;
}

void alex_reflection(void)
{
    MATRIX m;

    alex_reflect_m.m[0][0] = alex_reflect_m.m[2][2] = alex_place.m[0][0];
    if (alex_turn.vy)
        alex_reflect_m.t[2] = alex_place.t[2];
    else
        alex_reflect_m.t[2] = -alex_place.t[2];
    CompMatrix(&alex_reflect_base_m, &alex_reflect_m, &m);
    alex_draw_reflection(&m, &alex_reflect_rect);
}

/* The water: on its first frame the reflection is drawn; then for 40 frames its surface morphs through the 10 keys, 4
 * frames each, and for 100 it is drawn, a 2x2 grid of quads behind it. */
#ifdef NON_MATCHING
/* Registers: the game keeps the grid's half steps ((n << 12) >> 1) in a0/a1 apart from the shift, this C in one
 * register (the halves as variables, as casts, as multiplies tried). */
void alex_water_task(void)
{
    AlexTask *t = (AlexTask *)&D_80162978[D_8015169C];
    long unused[6]; /* the game's frame has these 24 bytes, which nothing touches */
    int f, i, j, k;

    f = t->frame;
    if (!f) {
        if (!D_80062D98)
            alex_reflection();
    } else {
        f--;
        if (f < 40) {
            if (!(f & 3))
                alex_morph_delta((int *)alex_water_part, alex_water_keys[f / 4], alex_water_delta);
            j = ((f % 4 + 1) << 12) / 4;
            alex_morph((int *)alex_water_part, alex_water_keys[f / 4], alex_water_delta, j);
        } else {
            f -= 40;
            if (f >= 60) {
                t->state = -1;
                return;
            }
        }
        func_80044244(alex_water_ot[alex_water_buffer], 256);
        CompMatrix(&alex_camera_m, &alex_water_m, &alex_water_quad->m);
        SetRotMatrix(&alex_water_quad->m);
        SetTransMatrix(&alex_water_quad->m);
        SetFarColor(0, 0, 0);
        D_80163C74 = alex_draw_water_part(&alex_water_draw, alex_water_ot[alex_water_buffer], 8, D_80163C74);
        AddPrims(&D_801517C0->ot[4095], &alex_water_ot[alex_water_buffer][255], alex_water_ot[alex_water_buffer]);
        alex_water_quad->v[0].vy = alex_water_quad->v[1].vy = alex_water_quad->v[2].vy = alex_water_quad->v[3].vy = 0;
        for (k = 0, i = 0; i < 2; i++) {
            alex_water_quad->v[0].vz = alex_water_quad->v[1].vz = (((i << 12) >> 1) * 11912 >> 12) - 5860;
            alex_water_quad->v[2].vz = alex_water_quad->v[3].vz = ((((i + 1) << 12) / 2) * 11912 >> 12) - 5860;
            for (j = 0; j < 2; j++, k++) {
                alex_water_quad->v[0].vx = alex_water_quad->v[2].vx = (((j << 12) >> 1) * 11357 >> 12) - 5433;
                alex_water_quad->v[1].vx = alex_water_quad->v[3].vx = ((((j + 1) << 12) >> 1) * 11357 >> 12) - 5433;
                RotTransPers4(&alex_water_quad->v[0], &alex_water_quad->v[1], &alex_water_quad->v[2], &alex_water_quad->v[3],
                              (long *)&alex_water_quads[alex_water_buffer][k].x0, (long *)&alex_water_quads[alex_water_buffer][k].x1,
                              (long *)&alex_water_quads[alex_water_buffer][k].x2, (long *)&alex_water_quads[alex_water_buffer][k].x3,
                              &alex_water_quad->p, &alex_water_quad->flag);
                if (!(alex_water_quad->flag & 0x60000))
                    AddPrim(&D_801517C0->ot[4095], &alex_water_quads[alex_water_buffer][k]);
            }
        }
        alex_water_buffer ^= 1;
    }
    if (!D_80062D98)
        t->frame++;
}
#else
INCLUDE_ASM("asm/magic/alex/nonmatchings/alex", alex_water_task);
#endif

void alex_dust_draw(SVECTOR *pos, int frame, int scale)
{
    alex_sprite_matrix(pos, scale, 0);
    alex_dust_set.frame = frame;
    D_80163C74 = battle_draw_sprite_set(&alex_dust_set, D_801517C0->ot, 12, D_80163C74);
}

void alex_dust_update(AlexBit *d)
{
    int s, c;

    alex_dust_draw(&d->pos, d->frame, d->scale);
    if (D_80062D98)
        return;
    if (++d->frame > alex_dust_book[4]) {
        d->state = -1;
        return;
    }
    d->pos.vy += d->dy;
    s = rsin(d->dx);
    c = rcos(d->dx);
    d->pos.vx = (c * d->pos.vx + s * d->pos.vz) >> 12;
    d->pos.vz = (-s * d->pos.vx + c * d->pos.vz) >> 12;
}

/* Raises dust around the summon for 140 frames, more as it goes. */
void alex_dust_task(void)
{
    AlexTask *t = (AlexTask *)&D_80162978[D_8015169C];
    AlexBit *d;
    int f, i, n;

    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 10)
        n = 1;
    else if ((f -= 10) < 30)
        n = 2;
    else if ((f -= 30) < 30)
        n = 4;
    else
        n = 6;
    for (i = 0; i < n; i++) {
        d = alex_pool_add(alex_dust_update);
        d->pos.vy = 0;
        switch (rand() % 3) {
        case 0:
            d->pos.vx = rand() % 4000 + 2000;
            d->pos.vz = rand() % 12000 - 6000;
            break;
        case 1:
            d->pos.vx = -(rand() % 4000 + 2000);
            d->pos.vz = rand() % 12000 - 6000;
            break;
        case 2:
            d->pos.vx = rand() % 12000 - 6000;
            d->pos.vz = rand() % 4000 + 2000;
            break;
        }
        d->dy = -(rand() % 80 + 20);
        d->dx = -(rand() % 64);
        d->scale = rand() % 0x3800 + 0x1800;
    }
    if (++t->frame >= 140)
        t->state = -1;
}

/* A rock: 10 frames whole, 5 fading out; ends when it falls back below the ground. */
void alex_rock_task(void)
{
    AlexRock *t = (AlexRock *)&D_80162978[D_8015169C];
    int f = t->frame;

    if (f < 10) {
        alex_rock_draw.flags = 0x80;
        alex_rock_draw.shade = 0;
    } else if ((f -= 10) < 5) {
        alex_rock_draw.flags = 0x88;
        alex_rock_draw.shade = (f << 12) / 5;
    } else {
        t->state = -1;
        return;
    }
    alex_rock_scratch->rot.vx = t->rx << 4;
    alex_rock_scratch->rot.vy = t->ry << 4;
    alex_rock_scratch->rot.vz = t->rz << 4;
    RotMatrix(&alex_rock_scratch->rot, &alex_rock_scratch->m);
    alex_rock_scratch->m.t[0] = t->pos.vx;
    alex_rock_scratch->m.t[1] = t->pos.vy;
    alex_rock_scratch->m.t[2] = t->pos.vz;
    alex_rock_scratch->scale.vx = alex_rock_scratch->scale.vy = alex_rock_scratch->scale.vz = t->scale;
    ScaleMatrix(&alex_rock_scratch->m, &alex_rock_scratch->scale);
    CompMatrix(&alex_camera_m, &alex_rock_scratch->m, &alex_rock_scratch->m);
    SetRotMatrix(&alex_rock_scratch->m);
    SetTransMatrix(&alex_rock_scratch->m);
    alex_rock_draw.model = alex_rock_models[t->state];
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&alex_rock_draw, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->frame++;
    t->pos.vx += t->dx;
    t->pos.vy += t->dy;
    if (t->pos.vy > 0) {
        t->state = -1;
        return;
    }
    t->pos.vz += t->dz;
    t->dx = t->dx * 15 >> 4;
    t->dy = (t->dy * 15 >> 4) + 50;
    t->dz = t->dz * 15 >> 4;
    t->rx += 8;
    t->ry += 16;
    t->rz += 32;
}

/* Throws 3 rocks a frame for 50 frames, from a ring before the target side. */
void alex_rocks_task(void)
{
    AlexTask *t = (AlexTask *)&D_80162978[D_8015169C];
    AlexRock *r;
    int i, a, speed;

    if (D_80062D98)
        return;
    for (i = 0; i < 3; i++) {
        r = (AlexRock *)&D_80162978[battle_task_start(alex_rock_task)];
        r->state = rand() % 3;
        a = rand() % 0xE00 - 0x300;
        r->pos.vx = rcos(a) * 3000 >> 12;
        r->pos.vy = rand() % 4000 - 7000 + D_801518E4[3].node.pos.vy;
        r->pos.vz = (rsin(a) * 1500 >> 12) - 500;
        speed = rand() % 70 + 80;
        r->dx = speed * rcos(a) >> 12;
        r->dy = 0;
        r->dz = speed * rsin(a) >> 12;
        r->scale = rand() % 256 + 80;
    }
    if (++t->frame >= 50)
        t->state = -1;
}

/* A puff of dust rising through its flipbook. */
void alex_puff(AlexBit *b)
{
    alex_dust_draw(&b->pos, b->frame, b->scale);
    if (D_80062D98)
        return;
    if (++b->frame >= alex_dust_book[4]) {
        b->state = -1;
        return;
    }
    b->pos.vy += 130;
}

/* Raises 4 puffs a frame for 45 frames. An int function that returns nothing (the game reads no result). */
int alex_puffs_task(void)
{
    AlexTask *t = (AlexTask *)&D_80162978[D_8015169C];
    AlexBit *b;
    int i, a;

    if (!D_80062D98) {
        for (i = 0; i < 4; i++) {
            b = alex_pool_add(alex_puff);
            a = rand() & 0x7FF;
            b->pos.vx = rcos(a) * 3000 >> 12;
            b->pos.vy = rand() % 5000 - 6000;
            b->pos.vz = (rsin(a) * 1500 >> 12) - 500;
            b->scale = rand() % 0x3000 + 0x1000;
        }
        if (++t->frame >= 45)
            t->state = -1;
    }
    FALL_OFF;
}

/* Shakes the screen for 10 frames, less each frame. */
void alex_jolt_task(void)
{
    AlexTask *t = (AlexTask *)&D_80162978[D_8015169C];
    int d;

    if (D_80062D98)
        return;
    d = (t->frame << 12) / 10;
    d = (0x1000 - d) * 40 >> 12;
    if (t->frame & 1) {
        D_80158D00.y += d;
        D_801031E8.y += d;
    } else {
        D_80158D00.y -= d;
        D_801031E8.y -= d;
    }
    if (++t->frame >= 10)
        t->state = -1;
}

/* A puff of dust drifting at d, slowing by a sixteenth a frame. */
void alex_drift_task(void)
{
    AlexRock *t = (AlexRock *)&D_80162978[D_8015169C];

    alex_dust_draw(&t->pos, t->frame, t->scale);
    if (D_80062D98)
        return;
    if (++t->frame >= alex_dust_book[4]) {
        t->state = -1;
        return;
    }
    t->pos.vx += t->dx;
    t->pos.vy += t->dy;
    t->pos.vz += t->dz;
    t->dx = t->dx * 15 >> 4;
    t->dz = t->dz * 15 >> 4;
}

/* A spark: 10 frames of the flipbook, flying at d and slowing by an eighth a frame. */
void alex_spark(AlexBit *b)
{
    alex_sprite_matrix(&b->pos, b->scale, 0);
    alex_sparks.frame = b->frame * alex_dust_book[4] / 10 | 0x8000;
    D_80163C74 = battle_draw_sprite_set(&alex_sparks, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++b->frame >= 10) {
        b->state = -1;
        return;
    }
    b->pos.vx += b->dx;
    b->pos.vy += b->dy;
    b->pos.vz += b->dz;
    b->dx = b->dx * 7 >> 3;
    b->dy = b->dy * 7 >> 3;
    b->dz = b->dz * 7 >> 3;
}

/* Three jets of sparks from alex_spark_from for 5 frames, each turning to a new heading and speed every 2-4 frames. An int
 * function that returns nothing. */
int alex_jets_task(void)
{
    AlexTask *t = (AlexTask *)&D_80162978[D_8015169C];
    AlexBit *b;
    int i;

    if (!D_80062D98) {
        if (!t->frame)
            for (i = 0; i < 3; i++)
                alex_jet_wait[i] = 0;
        for (i = 0; i < 3; i++) {
            if (--alex_jet_wait[i] == -1) {
                alex_jet_turn[i] = rand() % 0x600 + 0x100;
                alex_jet_wait[i] = rand() % 3 + 2;
                alex_jet_speed[i] = rand() % 300 + 100;
            }
            alex_aim->v.vx = 0;
            alex_aim->v.vy = alex_jet_turn[i];
            alex_aim->v.vz = -0x120;
            RotMatrixYXZ(&alex_aim->v, &alex_aim->m);
            b = alex_pool_add(alex_spark);
            alex_aim->v.vx = -300;
            alex_aim->v.vy = 0;
            alex_aim->v.vz = 0;
            ApplyMatrixSV(&alex_aim->m, &alex_aim->v, &alex_aim->v);
            b->pos.vx = alex_aim->v.vx + alex_spark_from.vx;
            b->pos.vy = alex_aim->v.vy + alex_spark_from.vy;
            b->pos.vz = alex_aim->v.vz + alex_spark_from.vz;
            alex_aim->v.vx = -alex_jet_speed[i];
            alex_aim->v.vy = 0;
            alex_aim->v.vz = 0;
            ApplyMatrixSV(&alex_aim->m, &alex_aim->v, (SVECTOR *)&b->dx);
            b->scale = rand() % 0x800 + 0x1000;
        }
        if (++t->frame >= 5)
            t->state = -1;
    }
    FALL_OFF;
}

/* The strips' colour ramp at a (0-0xFFF): grey 0x80 to (0, 0x40, 0x80), to (0x20, 0, 0x40), to black. */
int alex_ramp(int a)
{
    unsigned char r, g, b;

    if (a < 0x555) {
        a *= 3;
        r = 0x80 + (-0x80 * a >> 12);
        g = 0x80 + (-0x40 * a >> 12);
        b = 0x80;
    } else if ((a -= 0x555) < 0x555) {
        a *= 3;
        r = 0x20 * a >> 12;
        g = 0x40 + (-0x40 * a >> 12);
        b = 0x80 + (-0x40 * a >> 12);
    } else if ((a -= 0x555) < 0x555) {
        a *= 3;
        r = 0x20 + (-0x20 * a >> 12);
        g = 0;
        b = 0x40 + (-0x40 * a >> 12);
    } else
        return 0;
    return r | g << 8 | b << 16;
}

/* A strip's triangle: from the fan corner of its kind to p0 and p1, fading along the ramp over 3 frames. */
void alex_strip_task(void)
{
    AlexStrip *t = (AlexStrip *)&D_80162978[D_8015169C];
    int c0, c1, f;

    alex_g3 = D_80163C74;
    SetRotMatrix(&alex_camera_m);
    SetTransMatrix(&alex_camera_m);
    gte_ldv3(&alex_fan_corners[t->state], &t->p0, &t->p1);
    gte_rtpt();
    gte_stsxy3(&alex_g3->x0, &alex_g3->x1, &alex_g3->x2);
    gte_stdp(&alex_depth->p);
    gte_stflg(&alex_depth->flag);
    gte_avsz3();
    gte_stotz(&alex_depth->otz);
    if (!(alex_depth->flag & 0x60000)) {
        f = (t->frame << 12) / 6;
        c0 = t->fade0 + ((0x1000 - t->fade0) * f >> 12);
        f = ((t->frame + 1) << 12) / 6;
        c1 = t->fade1 + ((0x1000 - t->fade1) * f >> 12);
        c0 = alex_ramp(c0);
        c1 = alex_ramp(c1);
        *(int *)&alex_g3->r0 = c0 | 0x32000000;
        *(int *)&alex_g3->r1 = c0;
        *(int *)&alex_g3->r2 = c1;
        alex_g3->tag = 0x6000000;
        AddPrim(&D_801517C0->ot[alex_depth->otz >> 2], alex_g3);
        D_80163C74 = alex_g3 + 1;
    }
    if (D_80062D98)
        return;
    t->frame += 2;
    if (t->frame >= 6)
        t->state = -1;
}

void alex_wall_task(void);

/* A strip's wall: a band of height h from p0 to p1 (h 100 for 15 frames, then growing to 1000 as it fades out),
 * drawn twice, fading in toward its top and out toward its foot. */
#ifdef NON_MATCHING
/* One register: the game sums frame and state into a0, this C into v1, which reshuffles the fade's registers. */
void alex_wall_task(void)
{
    AlexStrip *t = (AlexStrip *)&D_80162978[D_8015169C];
    int n, h, color, f;

    alex_g4 = D_80163C74;
    SetRotMatrix(&alex_camera_m);
    SetTransMatrix(&alex_camera_m);
    n = t->frame + t->state;
    if (n < 15) {
        h = 100;
        color = 0x808080;
    } else if ((n -= 15) < 15) {
        f = (n << 12) / 15;
        h = (f * 900 >> 12) + 100;
        f = 0x80 + (-0x80 * f >> 12);
        color = f << 8 | (f << 16 | 0x80);
    } else {
        h = 1000;
        color = 0x80;
    }
    alex_band->q[0].vx = alex_band->q[2].vx = t->p0.vx;
    alex_band->q[0].vz = t->p0.vz - h;
    alex_band->q[2].vz = t->p0.vz;
    alex_band->q[0].vy = alex_band->q[2].vy = 0;
    alex_band->q[1].vx = alex_band->q[3].vx = t->p1.vx;
    alex_band->q[1].vz = t->p1.vz - h;
    alex_band->q[3].vz = t->p1.vz;
    alex_band->q[1].vy = alex_band->q[3].vy = 0;
    RotTransPers4(&alex_band->q[0], &alex_band->q[1], &alex_band->q[2], &alex_band->q[3],
                  (long *)&alex_g4->x0, (long *)&alex_g4->x1, (long *)&alex_g4->x2, (long *)&alex_g4->x3,
                  &alex_band->p, &alex_band->flag);
    if (!(alex_band->flag & 0x60000)) {
        *(int *)&alex_g4->r0 = *(int *)&alex_g4->r1 = 0x3A000000;
        *(int *)&alex_g4->r2 = *(int *)&alex_g4->r3 = color;
        alex_g4->tag = 0x8000000;
        AddPrim(&D_801517C0->ot[4095], alex_g4);
        alex_g4++;
    }
    alex_band->q[0].vz += h;
    alex_band->q[2].vz += h;
    alex_band->q[1].vz += h;
    alex_band->q[3].vz += h;
    RotTransPers4(&alex_band->q[0], &alex_band->q[1], &alex_band->q[2], &alex_band->q[3],
                  (long *)&alex_g4->x0, (long *)&alex_g4->x1, (long *)&alex_g4->x2, (long *)&alex_g4->x3,
                  &alex_band->p, &alex_band->flag);
    if (!(alex_band->flag & 0x60000)) {
        *(int *)&alex_g4->r0 = *(int *)&alex_g4->r1 = color | 0x3A000000;
        *(int *)&alex_g4->r2 = *(int *)&alex_g4->r3 = 0x3A000000;
        alex_g4->tag = 0x8000000;
        AddPrim(&D_801517C0->ot[4095], alex_g4);
        alex_g4++;
    }
    D_80163C74 = alex_g4;
    if (D_80062D98)
        return;
    if (++t->frame + t->state >= 35)
        t->state = -1;
}
#else
INCLUDE_ASM("asm/magic/alex/nonmatchings/alex", alex_wall_task);
#endif

/* The sweep: 15 frames, two steps each, each step laying a strip's triangle and wall 5000 before the target side. */
void alex_sweep_task(void)
{
    AlexSweep *t = (AlexSweep *)&D_80162978[D_8015169C];
    AlexStrip *c;
    int i, k, s;

    if (D_80062D98)
        return;
    alex_sweep_scratch->a.vx = 0;
    alex_sweep_scratch->a.vy = t->turn;
    alex_sweep_scratch->a.vz = 0;
    RotMatrixYXZ(&alex_sweep_scratch->a, &alex_sweep_scratch->m);
    for (i = 0; i < 2; i++) {
        alex_sweep_scratch->b.vx = rcos(t->a) * 3000 >> 12;
        alex_sweep_scratch->b.vy = 0;
        s = rsin(t->a);
        alex_sweep_scratch->b.vz = (s * 1000 >> 12) + (t->radius * rsin(t->b) >> 12);
        ApplyMatrixSV(&alex_sweep_scratch->m, &alex_sweep_scratch->b, &alex_sweep_scratch->b);
        alex_sweep_scratch->b.vz += 5000;
        t->a += t->da;
        t->b += t->db;
        alex_sweep_scratch->a.vx = rcos(t->a) * 3000 >> 12;
        alex_sweep_scratch->a.vy = 0;
        s = rsin(t->a);
        alex_sweep_scratch->a.vz = (s * 1000 >> 12) + (t->radius * rsin(t->b) >> 12);
        ApplyMatrixSV(&alex_sweep_scratch->m, &alex_sweep_scratch->a, &alex_sweep_scratch->a);
        alex_sweep_scratch->a.vz += 5000;
        c = (AlexStrip *)&D_80162978[battle_task_start(alex_strip_task)];
        c->state = t->state;
        c->frame = 1 - i;
        if (t->frame < 10) {
            c->fade0 = 0;
            c->fade1 = 0;
        } else {
            k = (t->frame - 10) * 2 + i;
            c->fade1 = (k << 12) / 10;
            c->fade0 = ((k + 1) << 12) / 10;
        }
        c->p0 = alex_sweep_scratch->a;
        c->p1 = alex_sweep_scratch->b;
        c = (AlexStrip *)&D_80162978[battle_task_start(alex_wall_task)];
        c->state = t->frame;
        c->p0 = alex_sweep_scratch->a;
        c->p1 = alex_sweep_scratch->b;
    }
    if (++t->frame >= 15)
        t->state = -1;
}

/* A model growing over 5 frames (its fade-out never runs: the game's divisor for it is 0). */
void alex_grow_task(void)
{
    AlexRock *t = (AlexRock *)&D_80162978[D_8015169C];
    int f = t->frame;

    if (f < 5)
        alex_grow_draw.shade = 0;
    else if ((f -= 5) < 0)
        alex_grow_draw.shade = f = (f << 12) / 0;
    else {
        t->state = -1;
        return;
    }
    f = (t->frame << 12) / 5;
    alex_sprite_matrix(&t->pos, (f * 0x5B00 >> 12) + 0x500, 0);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&alex_grow_draw, D_801517C0->tail + 5, 0, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}

/* A stone pillar: stretches up over 5 frames, then fades out over 5. */
void alex_pillar_task(void)
{
    AlexStone *t = (AlexStone *)&D_80162978[D_8015169C];
    int f;

    alex_pillar_scratch->scale.vy = alex_pillar_scratch->scale.vz = 0x1000;
    f = t->frame;
    if (f < 5) {
        alex_pillar_scratch->scale.vx = t->scale * ((f << 12) / 5) >> 12;
        alex_pillar_draw.shade = 0;
    } else if ((f -= 5) < 5) {
        alex_pillar_scratch->scale.vx = t->scale;
        alex_pillar_draw.shade = (f << 12) / 5;
    } else {
        t->state = -1;
        return;
    }
    RotMatrixYXZ(&t->rot, &alex_pillar_scratch->m);
    alex_pillar_scratch->m.t[0] = t->pos.vx;
    alex_pillar_scratch->m.t[1] = t->pos.vy;
    alex_pillar_scratch->m.t[2] = t->pos.vz;
    ScaleMatrix(&alex_pillar_scratch->m, &alex_pillar_scratch->scale);
    CompMatrix(&alex_camera_m, &alex_pillar_scratch->m, &alex_pillar_scratch->m);
    SetRotMatrix(&alex_pillar_scratch->m);
    SetTransMatrix(&alex_pillar_scratch->m);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&alex_pillar_draw, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}

/* Raises 3 pillars a frame for 3 frames, spread round a ring 5000 before the target side. */
void alex_pillars_task(void)
{
    AlexTask *t = (AlexTask *)&D_80162978[D_8015169C];
    AlexStone *s;
    int i, a, turn;

    if (D_80062D98)
        return;
    for (i = 0, a = 0; i < 3; a += 0xE00, i++) {
        s = (AlexStone *)&D_80162978[battle_task_start(alex_pillar_task)];
        turn = a / 3 - 0x100 + rand() % 1194;
        s->pos.vx = rsin(turn) * 1000 >> 12;
        s->pos.vy = 0;
        s->pos.vz = (rcos(turn) * 1000 >> 12) + 5000;
        s->rot.vx = -(rand() % 256 + 0x200);
        s->rot.vy = turn;
        s->rot.vz = 0;
        s->scale = rand() % 0x1000 + 0x1000;
    }
    if (++t->frame >= 3)
        t->state = -1;
}

/* A dome: its height pulses with a sine wound four times over 25 frames; fades out from frame 15. */
void alex_dome_task(void)
{
    AlexTask *t = (AlexTask *)&D_80162978[D_8015169C];
    int f = t->frame;
    int h, s, i;

    if (f < 15)
        alex_dome_draw.shade = 0;
    else if ((f -= 15) >= 10) {
        t->state = -1;
        return;
    } else
        alex_dome_draw.shade = (f << 12) / 10;
    h = (t->frame << 12) / 25;
    s = h;
    for (i = 0; i < 4; i++)
        s = rsin(s / 4);
    h = (s * 0x600 >> 12) + (h * 0xA00 >> 12);
    alex_dome_matrix.m[0][0] = alex_dome_matrix.m[2][2] = 0x2500;
    alex_dome_matrix.m[1][1] = h * 0x3500 >> 12;
    CompMatrix(&alex_camera_m, &alex_dome_matrix, alex_dome_out);
    SetRotMatrix(alex_dome_out);
    SetTransMatrix(alex_dome_out);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&alex_dome_draw, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}

/* The flash: 12 frames of sprites, one set a frame, in front of everything. */
void alex_flash_task(void)
{
    AlexTask *t = (AlexTask *)&D_80162978[D_8015169C];
    int f = t->frame;

    if (f >= 12) {
        t->state = -1;
        return;
    }
    SetRotMatrix(&alex_flash_matrix);
    SetTransMatrix(&alex_flash_matrix);
    alex_flash.data = alex_flash_frames[f];
    D_80163C74 = battle_draw_sprite_set(&alex_flash, D_801517C0->tail + 5, 0, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}

void alex_blown_rock_task(void);

/* A rock blown up: 8 frames whole, 6 fading out; rises, its rise easing, and tumbles. */
#ifdef NON_MATCHING
/* Block order: the game keeps the fade-out case before the kill, this C gets the kill first (half a dozen forms of
 * the if-chain tried). */
void alex_blown_rock_task(void)
{
    AlexRock *t = (AlexRock *)&D_80162978[D_8015169C];
    int f = t->frame;

    if (f < 8) {
        alex_blown_draw.flags = 0x80;
        alex_blown_draw.shade = 0;
    } else if ((f -= 8) < 6) {
        alex_blown_draw.flags = 0x88;
        alex_blown_draw.shade = (f << 12) / 6;
    } else {
        t->state = -1;
        return;
    }
    alex_blown_scratch->rot.vx = t->rx << 4;
    alex_blown_scratch->rot.vy = t->ry << 4;
    alex_blown_scratch->rot.vz = t->rz << 4;
    RotMatrix(&alex_blown_scratch->rot, &alex_blown_scratch->m);
    alex_blown_scratch->m.t[0] = t->pos.vx;
    alex_blown_scratch->m.t[1] = t->pos.vy;
    alex_blown_scratch->m.t[2] = t->pos.vz;
    alex_blown_scratch->scale.vx = alex_blown_scratch->scale.vy = alex_blown_scratch->scale.vz = t->scale;
    ScaleMatrix(&alex_blown_scratch->m, &alex_blown_scratch->scale);
    CompMatrix(&alex_camera_m, &alex_blown_scratch->m, &alex_blown_scratch->m);
    SetRotMatrix(&alex_blown_scratch->m);
    SetTransMatrix(&alex_blown_scratch->m);
    alex_blown_draw.model = alex_blown_models[t->state];
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&alex_blown_draw, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->frame++;
    t->pos.vy += t->rise - 30;
    t->rise = t->rise * 13 >> 4;
    t->rx += 4;
    t->ry += 8;
    t->rz += 21;
}
#else
INCLUDE_ASM("asm/magic/alex/nonmatchings/alex", alex_blown_rock_task);
#endif

/* The rubble: 100 triangles (alex_rubble), flat dark, for 41 frames. */
void alex_rubble_task(void)
{
    AlexTask *t = (AlexTask *)&D_80162978[D_8015169C];
    POLY_F3 *p = D_80163C74;
    int i;

    SetRotMatrix(&alex_camera_m);
    SetTransMatrix(&alex_camera_m);
    for (i = 0; i < 100; i++) {
        RotTransPers3(&alex_rubble[i].v[0], &alex_rubble[i].v[1], &alex_rubble[i].v[2], (long *)&p->x0,
                      (long *)&p->x1, (long *)&p->x2, &alex_rubble_depth->p, &alex_rubble_depth->flag);
        if (!(alex_rubble_depth->flag & 0x60000)) {
            p->tag = 0x4000000;
            *(int *)&p->r0 = 0x20000000;
            AddPrim(&D_801517C0->ot[4095], p);
            p++;
        }
    }
    D_80163C74 = p;
    if (D_80062D98)
        return;
    if (++t->frame >= 41)
        t->state = -1;
}

/* Moves the summon: shakes it along z on frames 30-39, scales it up and fades it in over 30 frames, lowers it over
 * 40, then raises it 200 a frame for 5. */
void alex_move_task(void)
{
    AlexTask *t = (AlexTask *)&D_80162978[D_8015169C];
    int f, a, i;

    if (D_80062D98)
        return;
    if (t->frame >= 30 && t->frame < 40) {
        f = t->frame - 30;
        a = (f << 12) / 10;
        if (t->frame & 1)
            D_801518E4[3].node.pos.vz = alex_place.t[2] + (a * 1000 >> 12);
        else
            D_801518E4[3].node.pos.vz = alex_place.t[2] - (a * 1000 >> 12);
    } else
        D_801518E4[3].node.pos.vz = alex_place.t[2];
    if ((a = t->frame) < 30) {
        a = ((a + 1) << 12) / 30;
        a = 0x1000 - a;
        for (i = 0; i < 2; i++)
            a = rsin(a / 4);
        a = 0x1000 - a;
        D_801518E4[3].scale = (a * 0x800 >> 12) + 0x800;
        D_801518E4[3].x14 = 0x1000 - a;
    }
    if ((f = t->frame) < 40) {
        a = ((f + 1) << 12) / 40;
        a = 0x1000 - a;
        for (i = 0; i < 2; i++)
            a = rsin(a / 4);
        a = 0x1000 - a;
        D_801518E4[3].node.pos.vy = 20000 + (-21000 * a >> 12);
    } else if ((f -= 40) < 5)
        D_801518E4[3].node.pos.vy += 200;
    else {
        t->state = -1;
        return;
    }
    t->frame++;
}

/* The summon's timeline, frame by frame: Alexander's entrance, the rocks and dust, the screen shaking, the sparks,
 * the two sweeps of the beam, the pillars and the dome, the rubble, the flash, and the targets' hits. */
void alex_timeline_task(void)
{
    AlexTask *t = (AlexTask *)&D_80162978[D_8015169C];
    BattleHitRequest *r;
    int f, i, j, a, speed;
    AlexKid *c;

    CompMatrix(&D_800FA63C.m, &alex_place, &alex_camera_m);
    if (D_80062D98)
        return;
    if (t->frame == 105) {
        D_800F5B72 = D_800F5B71 = D_800F5B70 = 0;
        battle_ease_start(0x400, 50);
    }
    f = t->frame;
    if (f < 5) {
    } else if ((f -= 5) < 10) {
        if (!f) {
            battle_task_start(alex_water_task);
            battle_task_start(alex_dust_task);
            battle_task_start(alex_shake_task);
            battle_sound(0x22, 0x40, 0x20D, 0x20E, 0x20F);
        }
    } else if ((f -= 10) < 30) {
        if (f == 28) {
            r = battle_new_hit_request(1);
            r->x4 = 0;
            r->x6 = 20000;
            r->x8 = alex_place.t[2];
            r->x10 = alex_turn.vy + 0x800;
        }
        if (f == 29) {
            D_801518E4[3].far[0] = D_801518E4[3].far[1] = D_801518E4[3].far[2] = 0;
            D_801518E4[3].x14 = 0x1000;
            battle_task_start(alex_move_task);
        }
    } else if ((f -= 30) < 30) {
    } else if ((f -= 30) < 30) {
        if (!f)
            battle_task_start(alex_rocks_task);
        if (f == 10)
            battle_sound(0x22, 0x40, 0x210, 0x211, 0x212);
    } else if ((f -= 30) < 40) {
        if (!f)
            battle_task_start((void (*)(void))alex_puffs_task);
    } else if ((f -= 40) < 10) {
    } else if ((f -= 10) < 35) {
        if (f == 24) {
            battle_task_start(alex_jolt_task);
            for (i = 0; i < 20; i++) {
                for (j = 0; j < 2; j++) {
                    c = (AlexKid *)&D_80162978[battle_task_start(alex_drift_task)];
                    a = (i << 12) / 20 + rand() % 204;
                    c->rock.pos.vx = alex_hands[j].vx + (rsin(a) * 800 >> 12);
                    c->rock.pos.vy = 0;
                    c->rock.pos.vz = alex_hands[j].vz + (rcos(a) * 800 >> 12);
                    speed = rand() % 50 + 50;
                    c->rock.dx = speed * rsin(a) >> 12;
                    c->rock.dy = -(rand() % 20 + 30);
                    c->rock.dz = speed * rcos(a) >> 12;
                    c->rock.scale = rand() % 0x2000 + 0x2000;
                }
            }
        }
        if (!f)
            battle_sound(0x22, 0x40, 0x213, 0x214, 0x215);
    } else if ((f -= 35) < 25) {
        if (!f)
            battle_task_start((void (*)(void))alex_jets_task);
    } else if ((f -= 25) < 30) {
        if (!f)
            battle_queue_tim(alex_tim2, 0, 0, 0);
        if (f == 1) {
            r = battle_new_hit_request(7);
            r->x10 = 1;
            r->dest = alex_tim;
        }
        if (!f) {
            c = (AlexKid *)&D_80162978[battle_task_start(alex_sweep_task)];
            c->sweep.state = 0;
            c->sweep.a = rand() & 0xFFF;
            a = c->sweep.a;
            c->sweep.da = 0x77;
            c->sweep.b = rand() % 0x800 - 0x400;
            c->sweep.db = -(rand() % 0x2000 + 0x1000) / 30;
            c->sweep.turn = rand() % 256 + 0x180;
            c->sweep.radius = rand() % 1000 + 1000;
            c = (AlexKid *)&D_80162978[battle_task_start(alex_sweep_task)];
            c->sweep.state = 1;
            c->sweep.a = a + (rand() & 0x7FF) + 0x400;
            c->sweep.da = 0x77;
            c->sweep.b = rand() % 0x800 - 0x400;
            c->sweep.db = (rand() % 0x2000 + 0x1000) / 30;
            c->sweep.turn = -(rand() % 256 + 0x180);
            c->sweep.radius = rand() % 1000 + 1000;
            battle_sound(0x22, 0x40, 0x216, 0x217, 0x218);
        }
    } else if ((f -= 30) < 5) {
        if (!f) {
            c = (AlexKid *)&D_80162978[battle_task_start(alex_grow_task)];
            c->rock.pos.vx = 0;
            c->rock.pos.vy = 0;
            c->rock.pos.vz = 5000;
            battle_task_start(alex_pillars_task);
        }
    } else if ((f -= 5) < 20) {
        if (!f) {
            battle_task_start(alex_dome_task);
            for (i = 0; i < 40; i++) {
                c = (AlexKid *)&D_80162978[battle_task_start(alex_blown_rock_task)];
                c->rock.state = rand() % 3;
                a = rand() & 0xFFF;
                speed = rand() % 4500 + 500;
                c->rock.pos.vx = speed * rsin(a) >> 12;
                c->rock.pos.vy = 0;
                c->rock.pos.vz = (speed * rcos(a) >> 12) + 5000;
                c->rock.dy = -(rand() % 600 + 100);
                c->rock.rise = -(rand() % 600 + 200);
                c->rock.scale = rand() % 512 + 80;
                *(int *)&c->rock.rx = rand() & 0xFFFFFF;
            }
            for (i = 0; i < 100; i++) {
                a = rand() & 0xFFF;
                speed = rand() % 4500 + 500;
                alex_rubble_point->vx = speed * rsin(a) >> 12;
                alex_rubble_point->vz = (speed * rcos(a) >> 12) + 5000;
                for (j = 0; j < 3; j++) {
                    a += 0x200 + rand() % 0x500;
                    alex_rubble[i].v[j].vx = alex_rubble_point->vx + (rsin(a) * 1000 >> 12);
                    alex_rubble[i].v[j].vy = 0;
                    alex_rubble[i].v[j].vz = alex_rubble_point->vz + (rcos(a) * 1000 >> 12);
                }
            }
            battle_task_start(alex_rubble_task);
        }
        if (f == 19) {
            battle_wait_flag();
            battle_queue_tim(alex_tim, 0, 0, 0);
        }
    } else if ((f -= 20) < 21) {
        if (!f)
            battle_task_start(alex_flash_task);
        if (f == 2)
            battle_fade_in(10);
        if (f == 19) {
            battle_ease_start(0, 1);
            battle_new_hit_request(2);
        }
    } else {
        D_800F8380 = 0;
        battle_fade_out(8);
        for (i = 0; i < 10; i++)
            if (alex_targets & (1 << i))
                battle_queue_target_hit(i);
        t->state = -1;
    }
    t->frame++;
}

/* Alexander: its texture queued, the summon placed 5000 short of (or past) the targets' middle, facing them, then
 * its tasks started. */
void alex_begin(int targets, int attacker)
{
    SVECTOR mid;

    battle_queue_tim(alex_tim, 0, 0, 0);
    alex_targets = targets;
    battle_targets_middle(targets, &mid);
    if (mid.vz < D_801518E4[attacker].node.pos.vz) {
        alex_turn.vy = 0x800;
        alex_place.t[2] = mid.vz + 5000;
    } else
        alex_place.t[2] = mid.vz - 5000;
    RotMatrixYXZ(&alex_turn, &alex_place);
    alex_pool_clear();
    battle_task_start(alex_pool_task);
    if (rand() & 0x100)
        alex_camera_start(alex_script0, &alex_place, attacker);
    else
        alex_camera_start(alex_script1, &alex_place, attacker);
    battle_task_start(alex_timeline_task);
    D_800F8380 |= 8;
}
