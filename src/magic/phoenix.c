/* MAGIC/PHOENIX.BIN, Phoenix: the camera script's jump table, 0x801B0040-0x801B48FC, then its texture, models,
 * sprites and camera scripts, and past the file its buffers. A camera script (one of two) runs the summon: the stage
 * is drawn from above into VRAM and laid on a disc of 32 x 16 quads whose rings rise in a wave; a source of sparks
 * falls in, twin wing models turn and swell, puffs and 20 rays rise, the phoenix climbs with a glow the camera
 * follows, a burst of 100 motes, a flash, then spinning shards, a fire of model copies and a fountain of sparks.
 * Sounds 0x1F1-0x1F9 in threes, two hit requests (1 at frame 74, 2 at 213), the targets hit at 215.
 * GCC 2.6.3, ASPSX 2.21, -G0, its divides checked (--expand-div). */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* libgpu's */
typedef struct {
    unsigned int tag;
    unsigned int code[2];
} DR_AREA;

extern void *D_8016209C; /* the stage's section 1 */
extern MATRIX phoenix_space; /* the summon's space: its place (x, z) and turn */
extern SVECTOR phoenix_turn; /* the summon's turn: 0 or 0x800 */
extern SVECTOR phoenix_bird; /* the phoenix, in the summon's space */
extern SVECTOR D_80153D20;
extern MATRIX D_80153F34; /* BATTLE.X's */
extern unsigned char D_800F8380; /* 8: the stage isn't drawn */ /* BATTLE.X's: a point the summon's camera follows */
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
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
long RotTransPers(SVECTOR *v0, long *sxy, long *p, long *flag);
void ReadGeomOffset(long *ofx, long *ofy);
long ReadGeomScreen(void);
void SetGeomOffset(int x, int y);
void func_80044AC0(DR_ENV *p, DRAWENV *env);  /* SetDrawEnv */
void func_80044978(DR_AREA *p, RECT *r);      /* SetDrawArea */
void func_800449FC(DR_OFFSET *p, short *ofs); /* SetDrawOffset */
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
void AddPrim(void *ot, void *p);
void CatPrim(void *p0, void *p1);
void AddPrims(void *ot, void *p0, void *p1);
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
BattleHitRequest *battle_new_hit_request(int kind);
void battle_matrix_relative(MATRIX *a, MATRIX *b, MATRIX *out);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
long RotAverage4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                 long *p, long *flag);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);

/* libgte's inline macros, one asm statement per register move as the game's code has them (alex.c's; gte_ldv0 is
 * gte.h's). */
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

/* The camera script's task. */
typedef struct {
    short state, frame;
    short pad4[4];
    short *script;
    MATRIX *m;
    short actor;
} PhoenixScript;

/* A camera point the script moves (0x2C bytes): the eye (phoenix_camera_eye) or what it looks at (phoenix_camera_target). */
typedef struct {
    short op; /* the move under way: 2 at a speed, 3 round the other point, 4 speeding up, 5 eased, 9 not applied */
    short frames; /* left of it */
    int t, dt; /* op 3's distance from the other point, op 5's progress (0x1000 the whole way) */
    short actor, bone; /* -1 none */
    SVECTOR pos;
    SVECTOR a; /* op 3's centre, op 4's speed-up, op 5's start */
    SVECTOR v; /* its speed, or op 5's way */
    short curve; /* op 5's, as phoenix_ease takes it */
    short pad2A;
} PhoenixCam;

/* The other tasks of the file. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v;
    short scale;
    short spin;
    short pad18[4];
} PhoenixTask;
#define TASK(i) ((PhoenixTask *)&D_80162978[i])

/* A quad of the disc: its corners, and its quad for each of the two frames. */
typedef struct {
    SVECTOR *v[4];
    POLY_FT4 poly[2];
} PhoenixCell;

/* BATTLE.X's BattleHitRequest as this file fills it: a place, signed (as hades.c's). */
typedef struct {
    short actor, pad2;
    short x4, x6, x8, padA;
    void *dest;
    short x10, pad12;
} PhoenixHitRequest;

/* A mote of the burst (phoenix_motes). */
typedef struct {
    SVECTOR pos;
    SVECTOR v;
    int scale;
} PhoenixMote;

/* Where the phoenix is put into the camera's space (phoenix_rise_pad). */
typedef struct {
    VECTOR v;
    long flag;
} PhoenixRisePad;

/* Where the glow's place is worked out (phoenix_glow_pad). */
typedef struct {
    SVECTOR pos;
    VECTOR v;
    VECTOR n;
    long flag;
} PhoenixGlowPad;

/* Where a spark of the fountain is worked out (phoenix_fountain_pad). */
typedef struct {
    SVECTOR pos;
    VECTOR v;
    MATRIX m;
    long flag;
} PhoenixSparkPad;

extern unsigned char phoenix_texture[]; /* the texture */
extern unsigned char phoenix_wing_model0[], phoenix_wing_model1[]; /* the wings' models */
extern unsigned char phoenix_spark_sprites[]; /* the spark's sprites: [4] their count */
extern unsigned char phoenix_model[]; /* the summon's model */
extern MATRIX phoenix_sprite_m; /* phoenix_sprite_matrix's */
extern BattleSpriteSet phoenix_spark; /* a spark */
extern BattleSpriteSet phoenix_sparks_source; /* the sparks' source */
extern BattleDraw phoenix_wings_draw; /* the wings */
extern BattleSpriteSet phoenix_puff; /* a puff */
extern SVECTOR phoenix_ray_quad[4]; /* a ray's quad */
extern int phoenix_ray_angle; /* the ray's place, then its angle */
extern BattleDraw phoenix_flash_draw; /* the flash */
extern BattleDraw phoenix_fire_draw0, phoenix_fire_draw1; /* the fire's models */
extern VECTOR phoenix_fire_scale; /* their scale */
extern SVECTOR phoenix_fire_rot; /* the fire's turn */
extern SVECTOR phoenix_fire_step; /* the step between its copies */
extern SVECTOR phoenix_shard_tri[3]; /* a shard's triangle */
extern int phoenix_shard_turn; /* the last shard's turn */
extern BattleSpriteSet phoenix_fountain_spark; /* a spark of the fountain */
extern SVECTOR phoenix_fountain_rot; /* the fountain's turn */
extern PhoenixSparkPad *phoenix_fountain_pad; /* the fountain's sparks' work space */
extern BattleDraw phoenix_stage_draw; /* the stage, as drawn into VRAM */
extern MATRIX phoenix_stage_view, phoenix_stage_view_mirrored; /* the views of the stage from above, mirrored and not */
extern TILE phoenix_clear_tile; /* clears the stage's picture */
extern int phoenix_disc_buffer; /* which of the disc's quads this frame */
extern PhoenixMote *phoenix_motes; /* the burst's motes */
extern short phoenix_camera_script0[], phoenix_camera_script1[]; /* the camera scripts */
extern PhoenixRisePad *phoenix_rise_pad;
extern BattleDraw phoenix_glow_draw; /* the glow */
extern MATRIX phoenix_glow_matrix; /* its matrix */
extern PhoenixGlowPad *phoenix_glow_pad;
extern BattleSpriteSet phoenix_mote; /* a mote */
extern SVECTOR phoenix_picture_eye; /* the eye the stage's picture is taken from */
extern RECT phoenix_picture_area; /* where the picture goes in VRAM */
extern SVECTOR phoenix_follow[2]; /* what the camera looks at and the eye, following the phoenix */
extern PhoenixSparkPad *phoenix_work_pad;
extern PhoenixCam phoenix_camera_eye, phoenix_camera_target; /* the camera's eye and target */
extern PhoenixCam *phoenix_camera_point, *phoenix_camera_other; /* the point a script step moves, and the other */
extern unsigned char phoenix_ray_places[20]; /* the rays' places taken */
extern DR_ENV phoenix_draw_env;
extern DR_AREA phoenix_draw_area;
extern DR_OFFSET phoenix_draw_offset;
extern short phoenix_draw_origin[2]; /* the picture's origin */
extern MATRIX phoenix_camera_m; /* the camera */
extern SVECTOR phoenix_disc[33][16]; /* the disc's corners */
extern PhoenixCell phoenix_disc_cells[32][16]; /* its quads */
extern int phoenix_targets; /* the targets */
extern short phoenix_script_vars[]; /* the camera script's variables, by minus their number */

int phoenix_ease(int x, int curve);
void phoenix_begin(int targets, int attacker);
void phoenix_main_task(void);

void *phoenix_start(int targets, int attacker)
{
    phoenix_begin(targets, attacker);
    return phoenix_model;
}

/* The camera script's next value: a number, or (negative) one of its variables. */
int phoenix_script_value(short **pc)
{
    int v = *(*pc)++;

    if (v < 0)
        v = phoenix_script_vars[-v];
    return v;
}

/* Eases x (0-0x1000) along a curve: its high byte how many times through a quarter sine (negative: from the other
 * end), its low byte how much of that to take over x itself. */
#ifdef NON_MATCHING
/* One register: the game takes 0x1000 - x from a0, this C from x's copy in s3 (as kujata_ease). */
int phoenix_ease(int x, int curve)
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
INCLUDE_ASM("asm/magic/phoenix/nonmatchings/phoenix", phoenix_ease);
#endif

/* Runs the camera script: each step (a word: the op, 0x40 for the eye) sets up a move of one point, read until both
 * points have frames to go; then moves them a frame and sets the battle camera from them. */
void phoenix_camera_task(void)
{
    PhoenixScript *t = (PhoenixScript *)&D_80162978[D_8015169C];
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
        phoenix_camera_target.actor = phoenix_camera_eye.actor = -1;
        phoenix_camera_eye.frames = 0;
        phoenix_camera_target.frames = 0;
        t->frame = 1;
    }
    while (!phoenix_camera_eye.frames || !phoenix_camera_target.frames) {
        op = *t->script++;
        if (op & 0x40) {
            phoenix_camera_point = &phoenix_camera_eye;
            phoenix_camera_other = &phoenix_camera_target;
        } else {
            phoenix_camera_point = &phoenix_camera_target;
            phoenix_camera_other = &phoenix_camera_eye;
        }
        phoenix_camera_point->op = op & 0xFF3F;
        switch ((short)(op & 0xFF3F)) {
        case 1:
            phoenix_camera_point->pos.vx = *t->script++;
            phoenix_camera_point->pos.vy = *t->script++;
            phoenix_camera_point->pos.vz = *t->script++;
            break;
        case 2:
            phoenix_camera_point->frames = phoenix_script_value(&t->script);
            phoenix_camera_point->v.vx = (*t->script++ - phoenix_camera_point->pos.vx) / phoenix_camera_point->frames;
            phoenix_camera_point->v.vy = (*t->script++ - phoenix_camera_point->pos.vy) / phoenix_camera_point->frames;
            phoenix_camera_point->v.vz = (*t->script++ - phoenix_camera_point->pos.vz) / phoenix_camera_point->frames;
            break;
        case 3:
            d->vx = phoenix_camera_other->pos.vx - phoenix_camera_point->pos.vx;
            d->vy = phoenix_camera_other->pos.vy - phoenix_camera_point->pos.vy;
            d->vz = phoenix_camera_other->pos.vz - phoenix_camera_point->pos.vz;
            phoenix_camera_point->t = SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz);
            phoenix_camera_point->a = phoenix_camera_point->pos;
            phoenix_camera_point->frames = phoenix_script_value(&t->script);
            d->vx = *t->script++;
            d->vy = *t->script++;
            d->vz = *t->script++;
            phoenix_camera_point->v.vx = (d->vx - phoenix_camera_point->pos.vx) / phoenix_camera_point->frames;
            phoenix_camera_point->v.vy = (d->vy - phoenix_camera_point->pos.vy) / phoenix_camera_point->frames;
            phoenix_camera_point->v.vz = (d->vz - phoenix_camera_point->pos.vz) / phoenix_camera_point->frames;
            if (phoenix_camera_other->op == 2) {
                p->vx = phoenix_camera_other->pos.vx + phoenix_camera_other->v.vx * phoenix_camera_other->frames;
                p->vy = phoenix_camera_other->pos.vy + phoenix_camera_other->v.vy * phoenix_camera_other->frames;
                p->vz = phoenix_camera_other->pos.vz + phoenix_camera_other->v.vz * phoenix_camera_other->frames;
            } else {
                p->vx = phoenix_camera_other->pos.vx;
                p->vy = phoenix_camera_other->pos.vy;
                p->vz = phoenix_camera_other->pos.vz;
            }
            d->vx -= p->vx;
            d->vy -= p->vy;
            d->vz -= p->vz;
            phoenix_camera_point->dt = (SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz) - phoenix_camera_point->t) /
                               phoenix_camera_point->frames;
            break;
        case 4:
            phoenix_camera_point->frames = phoenix_script_value(&t->script);
            d->vx = *t->script++ - phoenix_camera_point->pos.vx;
            d->vy = *t->script++ - phoenix_camera_point->pos.vy;
            d->vz = *t->script++ - phoenix_camera_point->pos.vz;
            phoenix_camera_point->a.vx = (d->vx - phoenix_camera_point->v.vx * phoenix_camera_point->frames) * 2 /
                                  (phoenix_camera_point->frames * phoenix_camera_point->frames);
            phoenix_camera_point->a.vy = (d->vy - phoenix_camera_point->v.vy * phoenix_camera_point->frames) * 2 /
                                  (phoenix_camera_point->frames * phoenix_camera_point->frames);
            phoenix_camera_point->a.vz = (d->vz - phoenix_camera_point->v.vz * phoenix_camera_point->frames) * 2 /
                                  (phoenix_camera_point->frames * phoenix_camera_point->frames);
            break;
        case 5:
            phoenix_camera_point->frames = phoenix_script_value(&t->script);
            phoenix_camera_point->curve = *t->script++;
            phoenix_camera_point->t = 0;
            phoenix_camera_point->a.vx = phoenix_camera_point->pos.vx;
            phoenix_camera_point->a.vy = phoenix_camera_point->pos.vy;
            phoenix_camera_point->a.vz = phoenix_camera_point->pos.vz;
            phoenix_camera_point->dt = 0x1000 / phoenix_camera_point->frames;
            phoenix_camera_point->v.vx = *t->script++ - phoenix_camera_point->pos.vx;
            phoenix_camera_point->v.vy = *t->script++ - phoenix_camera_point->pos.vy;
            phoenix_camera_point->v.vz = *t->script++ - phoenix_camera_point->pos.vz;
            break;
        case 6:
            if (!(phoenix_camera_point->actor = *t->script++))
                phoenix_camera_point->actor = t->actor;
            phoenix_camera_point->bone = *t->script++;
            break;
        case 7:
            phoenix_camera_point->actor = -1;
            break;
        case 0:
        case 9:
            phoenix_camera_point->frames = phoenix_script_value(&t->script);
            break;
        case 8:
            D_80162084 = *t->script++;
            break;
        default:
            t->state = -1;
            return;
        }
    }
    phoenix_camera_point = &phoenix_camera_eye;
    phoenix_camera_other = &phoenix_camera_target;
    for (i = 0; i < 2; i++) {
        switch (phoenix_camera_point->op) {
        case 4:
            phoenix_camera_point->v.vx += phoenix_camera_point->a.vx;
            phoenix_camera_point->v.vy += phoenix_camera_point->a.vy;
            phoenix_camera_point->v.vz += phoenix_camera_point->a.vz;
        case 2:
            phoenix_camera_point->pos.vx += phoenix_camera_point->v.vx;
            phoenix_camera_point->pos.vy += phoenix_camera_point->v.vy;
            phoenix_camera_point->pos.vz += phoenix_camera_point->v.vz;
            break;
        case 3:
            phoenix_camera_point->a.vx += phoenix_camera_point->v.vx;
            phoenix_camera_point->a.vy += phoenix_camera_point->v.vy;
            phoenix_camera_point->a.vz += phoenix_camera_point->v.vz;
            phoenix_camera_point->t += phoenix_camera_point->dt;
            v->vx = phoenix_camera_other->pos.vx - phoenix_camera_point->a.vx;
            v->vy = phoenix_camera_other->pos.vy - phoenix_camera_point->a.vy;
            v->vz = phoenix_camera_other->pos.vz - phoenix_camera_point->a.vz;
            VectorNormalS(v, d);
            phoenix_camera_point->pos.vx = phoenix_camera_other->pos.vx - (d->vx * phoenix_camera_point->t >> 12);
            phoenix_camera_point->pos.vy = phoenix_camera_other->pos.vy - (d->vy * phoenix_camera_point->t >> 12);
            phoenix_camera_point->pos.vz = phoenix_camera_other->pos.vz - (d->vz * phoenix_camera_point->t >> 12);
            break;
        case 5:
            s = phoenix_ease(phoenix_camera_point->t += phoenix_camera_point->dt, phoenix_camera_point->curve);
            phoenix_camera_point->pos.vx = phoenix_camera_point->a.vx + (phoenix_camera_point->v.vx * s >> 12);
            phoenix_camera_point->pos.vy = phoenix_camera_point->a.vy + (phoenix_camera_point->v.vy * s >> 12);
            phoenix_camera_point->pos.vz = phoenix_camera_point->a.vz + (phoenix_camera_point->v.vz * s >> 12);
            break;
        case 0:
        case 1:
            break;
        }
        phoenix_camera_point->frames--;
        phoenix_camera_point = &phoenix_camera_target;
        phoenix_camera_other = &phoenix_camera_eye;
    }
place:
    if (t->m) {
        if (phoenix_camera_eye.op != 9) {
            SetRotMatrix(t->m);
            SetTransMatrix(t->m);
            if (phoenix_camera_eye.actor == -1) {
                RotTrans(&phoenix_camera_eye.pos, v, &flag);
                D_80158D00.x = v->vx;
                D_80158D00.y = v->vy;
                D_80158D00.z = v->vz;
            } else {
                ApplyRotMatrix(&phoenix_camera_eye.pos, v);
                if (phoenix_camera_eye.bone != -1) {
                    battle_bone_position(phoenix_camera_eye.actor, phoenix_camera_eye.bone, d);
                } else {
                    d->vx = D_801518E4[phoenix_camera_eye.actor].node.pos.vx;
                    d->vy = D_801518E4[phoenix_camera_eye.actor].node.pos.vy;
                    d->vz = D_801518E4[phoenix_camera_eye.actor].node.pos.vz;
                }
                D_80158D00.x = v->vx + d->vx;
                D_80158D00.y = v->vy + d->vy;
                D_80158D00.z = v->vz + d->vz;
                SetRotMatrix(t->m);
                SetTransMatrix(t->m);
            }
        }
        if (phoenix_camera_target.op == 9)
            return;
        if (phoenix_camera_target.actor == -1) {
            RotTrans(&phoenix_camera_target.pos, v, &flag);
            D_801031E8.x = v->vx;
            D_801031E8.y = v->vy;
            D_801031E8.z = v->vz;
        } else {
            ApplyRotMatrix(&phoenix_camera_target.pos, v);
            if (phoenix_camera_target.bone != -1) {
                battle_bone_position(phoenix_camera_target.actor, phoenix_camera_target.bone, d);
            } else {
                d->vx = D_801518E4[phoenix_camera_target.actor].node.pos.vx;
                d->vy = D_801518E4[phoenix_camera_target.actor].node.pos.vy;
                d->vz = D_801518E4[phoenix_camera_target.actor].node.pos.vz;
            }
            D_801031E8.x = v->vx + d->vx;
            D_801031E8.y = v->vy + d->vy;
            D_801031E8.z = v->vz + d->vz;
        }
    } else {
        if (phoenix_camera_eye.op != 9)
            *(SVECTOR *)&D_80158D00 = phoenix_camera_eye.pos;
        if (phoenix_camera_target.op != 9)
            *(SVECTOR *)&D_801031E8 = phoenix_camera_target.pos;
    }
}

void phoenix_camera_start(short *script, MATRIX *m, int actor)
{
    PhoenixScript *t = (PhoenixScript *)&D_80162978[battle_task_start(phoenix_camera_task)];

    t->script = script;
    t->m = m;
    t->actor = actor;
}

/* A battle_draw_part of a model's textured triangles and quads only, with libgte's inline macros, each polygon's
 * corners fetched while the last is turned: draws the stage into VRAM. */
#ifdef NON_MATCHING
/* Written from the asm, not matched: a 348-instruction GTE loop pair (as catastro_draw_stage, parked there too). */
unsigned int *phoenix_draw_stage(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p)
{
    unsigned char *verts = (unsigned char *)d->model + 4;
    short *v = (short *)(verts + *(int *)d->model);
    unsigned char *a, *b, *c;
    long flag, opz, otz;
    unsigned int rgb;
    unsigned short tpage;
    unsigned int *z;
    int n, i, shift = 14 - depth;

    n = *v++;
    tpage = d->tpage | (*(unsigned short *)v++ & 0x19F);
    a = verts + v[0];
    b = verts + v[1];
    c = verts + v[2];
    for (i = 0; i < n; i++, v += 8) {
        POLY_FT3 *t = (POLY_FT3 *)p;

        gte_ldv3(a, b, c);
        gte_rtpt();
        a = verts + v[8];
        c = verts + v[10];
        b = verts + v[9];
        gte_stflg(&flag);
        if (flag & 0x60000)
            continue;
        if (d->flags & 0x20) {
            opz = 1;
        } else {
            gte_nclip();
            gte_stopz(&opz);
        }
        if (opz <= 0)
            continue;
        gte_avsz3();
        t->tag = 0x07000000;
        gte_stotz(&otz);
        z = &ot[otz >> shift];
        addPrim(z, t);
        gte_stsxy3(&t->x0, &t->x1, &t->x2);
        *(unsigned int *)&t->u0 = *(unsigned int *)&v[4];
        *(unsigned short *)&t->u1 = v[6];
        t->tpage = tpage;
        *(unsigned short *)&t->u2 = v[7];
        if (d->flags & 0x80) {
            rgb = ((unsigned char *)v)[6];
            rgb = rgb << 16 | rgb << 8 | 0x24000000 | rgb;
            if (d->shade) {
                gte_ldrgb(&rgb);
                gte_lddp(d->shade);
                gte_dpcs();
                gte_strgb(&t->r0);
                t->code = 0x24;
            } else {
                *(unsigned int *)&t->r0 = rgb;
            }
        } else {
            /* the game's grey here is whatever the last triangle left */
            *(unsigned int *)&t->r0 = rgb << 16 | rgb << 8 | 0x24000000 | rgb;
        }
        p = (unsigned int *)(t + 1);
    }
    n = *v;
    v += 2;
    a = verts + v[0];
    b = verts + v[1];
    c = verts + v[2];
    for (i = 0; i < n; i++, v += 10) {
        POLY_FT4 *q = (POLY_FT4 *)p;

        gte_ldv3(a, b, c);
        gte_rtpt();
        a = verts + v[10];
        c = verts + v[12];
        b = verts + v[11];
        gte_stflg(&flag);
        if (flag & 0x60000)
            continue;
        if (d->flags & 0x20) {
            opz = 1;
        } else {
            gte_nclip();
            gte_stopz(&opz);
        }
        if (opz < 0)
            continue;
        gte_stsxy3(&q->x0, &q->x1, &q->x2);
        gte_ldv0(verts + v[3]);
        gte_rtps();
        gte_stsxy(&q->x3);
        gte_avsz4();
        gte_stotz(&otz);
        q->tag = 0x09000000;
        z = &ot[otz >> shift];
        addPrim(z, q);
        *(unsigned int *)&q->u0 = *(unsigned int *)&v[4];
        *(unsigned short *)&q->u1 = v[6];
        *(unsigned short *)&q->u2 = v[7];
        q->tpage = tpage;
        *(unsigned short *)&q->u3 = v[8];
        if (d->flags & 0x80) {
            rgb = ((unsigned char *)v)[18];
            rgb = rgb << 16 | rgb << 8 | 0x2C000000 | rgb;
            if (d->shade) {
                gte_ldrgb(&rgb);
                gte_lddp(d->shade);
                gte_dpcs();
                gte_strgb(&q->r0);
                q->code = 0x2C;
            } else {
                *(unsigned int *)&q->r0 = rgb;
            }
        } else {
            rgb = d->shade & 0xFF;
            *(unsigned int *)&q->r0 = rgb << 16 | rgb << 8 | 0x2C000000 | rgb;
        }
        p = (unsigned int *)(q + 1);
    }
    return p;
}
#else
INCLUDE_ASM("asm/magic/phoenix/nonmatchings/phoenix", phoenix_draw_stage);
#endif

/* A matrix at pos under the camera, scaled, pushed push units away from the eye; set as the GTE's. */
MATRIX *phoenix_sprite_matrix(SVECTOR *pos, short scale, int push)
{
    VECTOR n;
    long flag;

    phoenix_sprite_m.m[0][0] = phoenix_sprite_m.m[1][1] = phoenix_sprite_m.m[2][2] = scale;
    SetRotMatrix(&phoenix_camera_m);
    SetTransMatrix(&phoenix_camera_m);
    RotTrans(pos, (VECTOR *)phoenix_sprite_m.t, &flag);
    if (push) {
        VectorNormal((VECTOR *)phoenix_sprite_m.t, &n);
        phoenix_sprite_m.t[0] += push * n.vx >> 12;
        phoenix_sprite_m.t[1] += push * n.vy >> 12;
        phoenix_sprite_m.t[2] += push * n.vz >> 12;
    }
    SetRotMatrix(&phoenix_sprite_m);
    SetTransMatrix(&phoenix_sprite_m);
    return &phoenix_sprite_m;
}

/* A spark: its flipbook once through. */
void phoenix_spark_task(void)
{
    PhoenixTask *t = TASK(D_8015169C);

    phoenix_sprite_matrix(&t->pos, t->scale, 0);
    phoenix_spark.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&phoenix_spark, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= phoenix_spark_sprites[4])
        t->state = -1;
}

/* The sparks' source: rising by its speed, throwing off three sparks every four frames; 20 frames. */
void phoenix_sparks_task(void)
{
    PhoenixTask *t = TASK(D_8015169C);
    PhoenixTask *s;
    int n;

    phoenix_sprite_matrix(&t->pos, 0x400, 0);
    D_80163C74 = battle_draw_sprite_set(&phoenix_sparks_source, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    for (n = (t->frame * 192 & 0xFF) + 192; n >= 256; n -= 256) {
        s = TASK(battle_task_start(phoenix_spark_task));
        s->pos.vx = t->pos.vx + rand() % 400 - 200;
        s->pos.vy = t->pos.vy + rand() % 400 - 200;
        s->pos.vz = t->pos.vz + rand() % 400 - 200;
        s->scale = 0x1000;
    }
    if (++t->frame >= 20) {
        t->state = -1;
        return;
    }
    t->pos.vy += t->v.vy;
}

/* The wings: two models turning opposite ways at pos, growing over 20 frames, then on to 1.5 times while they
 * fade over 45. */
void phoenix_wings_task(void)
{
    SVECTOR *rot = (SVECTOR *)0x1F800020;
    VECTOR *scale = (VECTOR *)0x1F800028;
    MATRIX *w = (MATRIX *)0x1F800038;
    PhoenixTask *t = TASK(D_8015169C);
    MATRIX *m = (MATRIX *)0x1F800000;
    int f;

    f = t->frame;
    if (f < 20) {
        phoenix_wings_draw.shade = 0;
        scale->vx = scale->vy = scale->vz = (f << 12) / 20;
    } else if ((f -= 20) < 0) {
        scale->vx = scale->vy = scale->vz = 0x1000;
        phoenix_wings_draw.shade = 0;
    } else if (f < 45) {
        scale->vx = scale->vy = scale->vz = (f << 11) / 45 + 0x1000;
        phoenix_wings_draw.shade = (f << 12) / 45;
    } else {
        t->state = -1;
        return;
    }
    rot->vx = 0;
    rot->vy = t->frame * 128;
    rot->vz = 0;
    RotMatrixYXZ(rot, m);
    ScaleMatrix(m, scale);
    m->t[0] = t->pos.vx;
    m->t[1] = t->pos.vy;
    m->t[2] = t->pos.vz;
    CompMatrix(&phoenix_camera_m, m, w);
    SetRotMatrix(w);
    SetTransMatrix(w);
    SetFarColor(0, 0, 0);
    phoenix_wings_draw.model = phoenix_wing_model0;
    D_80163C74 = battle_draw_part(&phoenix_wings_draw, D_801517C0->ot, 12, D_80163C74);
    rot->vy = -(t->frame * 128);
    RotMatrixYXZ(rot, m);
    ScaleMatrix(m, scale);
    MulMatrix0(&phoenix_camera_m, m, w);
    SetRotMatrix(w);
    phoenix_wings_draw.model = phoenix_wing_model1;
    D_80163C74 = battle_draw_part(&phoenix_wings_draw, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}

/* A puff: grey for 10 frames, then dimming over 5; it rises, slowing. */
void phoenix_puff_task(void)
{
    PhoenixTask *t = TASK(D_8015169C);
    int f;

    if (t->frame < 10) {
        *(unsigned int *)&phoenix_puff.r = 0x2E808080;
    } else if ((f = t->frame - 10) < 5) {
        /* the byte is 0x80 - f x 128 / 5 */
        phoenix_puff.r = phoenix_puff.g = phoenix_puff.b = -(f << 7) / 5 - 0x80;
    } else {
        t->state = -1;
        return;
    }
    phoenix_sprite_matrix(&t->pos, t->scale, 0);
    D_80163C74 = battle_draw_sprite_set(&phoenix_puff, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98) {
        t->frame++;
        t->pos.vy += t->v.vy;
        t->v.vy = t->v.vy * 13 >> 4;
    }
}

/* Puffs: three a frame round the centre, rising; 45 frames. */
void phoenix_puffs_task(void)
{
    PhoenixTask *t = TASK(D_8015169C);
    PhoenixTask *p;
    short a;
    int i, r;

    if (D_80062D98)
        return;
    for (i = 0; i < 3; i++) {
        p = TASK(battle_task_start(phoenix_puff_task));
        p->scale = rand() % 1536 + 0x200;
        r = rand() % 1000 + 500;
        a = rand() & 0xFFF;
        p->pos.vx = rsin(a) * r >> 12;
        p->pos.vy = -500;
        p->pos.vz = rcos(a) * r >> 12;
        p->v.vy = -(rand() % 500 + 500);
    }
    if (++t->frame >= 45)
        t->state = -1;
}

/* A ray: a strip of 8 flat quads rising 8000 from pos, widening over 5 frames, standing 30, then spinning faster as
 * it narrows away over 10. */
void phoenix_ray_task(void)
{
    long *otz = (long *)0x1F800040;
    long *interp = (long *)0x1F800044;
    long *flag = (long *)0x1F800048;
    PhoenixTask *t = TASK(D_8015169C);
    MATRIX *m = (MATRIX *)0x1F800000;
    POLY_F4 *p;
    int f, w, i;

    f = t->frame;
    if (f < 5) {
        w = t->scale * f / 5;
    } else if ((f -= 5) < 30) {
        w = t->scale;
    } else if ((f -= 30) < 5) {
        if (!D_80062D98)
            t->v.vx -= t->spin;
        w = t->scale;
    } else if ((f -= 5) < 5) {
        if (!D_80062D98)
            t->v.vx -= t->spin;
        w = t->scale + -t->scale * f / 5;
    } else {
        t->state = -1;
        return;
    }
    phoenix_ray_quad[0].vx = phoenix_ray_quad[2].vx = -w;
    phoenix_ray_quad[1].vx = phoenix_ray_quad[3].vx = w;
    RotMatrixYXZ(&t->v, m);
    m->t[0] = t->pos.vx;
    m->t[1] = t->pos.vy;
    m->t[2] = t->pos.vz;
    CompMatrix(&phoenix_camera_m, m, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    p = D_80163C74;
    phoenix_ray_quad[0].vy = phoenix_ray_quad[1].vy = -1000;
    phoenix_ray_quad[2].vy = phoenix_ray_quad[3].vy = 0;
    for (i = 0; i < 8; i++) {
        *otz = RotAverage4(&phoenix_ray_quad[0], &phoenix_ray_quad[1], &phoenix_ray_quad[2], &phoenix_ray_quad[3], (long *)&p->x0,
                           (long *)&p->x1, (long *)&p->x2, (long *)&p->x3, interp, flag);
        if (!(*flag & 0x60000)) {
            p->tag = 0x05000000;
            *(unsigned int *)&p->r0 = 0x2A408080;
            AddPrim(&D_801517C0->ot[*otz >> 2], p);
            p++;
        }
        phoenix_ray_quad[0].vy -= 1000;
        phoenix_ray_quad[1].vy -= 1000;
        phoenix_ray_quad[2].vy -= 1000;
        phoenix_ray_quad[3].vy -= 1000;
    }
    D_80163C74 = p;
    if (!D_80062D98)
        t->frame++;
}

/* The rays: one a frame for 20, round a ring of radius 375, each at its own of 20 places in a random order. */
void phoenix_rays_task(void)
{
    PhoenixTask *t = TASK(D_8015169C);
    PhoenixTask *r;
    int i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        for (i = 0; i < 20; i++)
            phoenix_ray_places[i] = 0;
    }
    r = TASK(battle_task_start(phoenix_ray_task));
    phoenix_ray_angle = rand() % 20;
    while (phoenix_ray_places[phoenix_ray_angle])
        phoenix_ray_angle = (phoenix_ray_angle + 1) % 20;
    phoenix_ray_places[phoenix_ray_angle] = 1;
    phoenix_ray_angle = (phoenix_ray_angle << 12) / 20 + rand() % 153;
    r->pos.vx = (unsigned int)(rsin(phoenix_ray_angle) * 375) >> 10; /* the short keeps the same bits as >> */
    r->pos.vy = -500;
    r->pos.vz = (unsigned int)(rcos(phoenix_ray_angle) * 375) >> 10;
    r->v.vx = 0;
    r->v.vz = 0;
    r->v.vy = phoenix_ray_angle;
    r->scale = rand() % 250 + 50;
    r->spin = rand() % 16 + 16;
    if (++t->frame >= 20)
        t->state = -1;
}

/* A flash on the view, pushed 1000 toward the eye: fading in over 5 frames, held 5, out over 5, growing. */
void phoenix_flash_task(void)
{
    PhoenixTask *t = TASK(D_8015169C);
    int f;

    f = t->frame;
    if (f < 5) {
        phoenix_flash_draw.shade = -(f << 12) / 5 + 0x1000;
    } else if ((f -= 5) < 5) {
        phoenix_flash_draw.shade = 0;
    } else if ((f -= 5) < 5) {
        phoenix_flash_draw.shade = (f << 12) / 5;
    } else {
        t->state = -1;
        return;
    }
    phoenix_sprite_matrix(&t->pos, t->frame * 768 / 15 + 0x800, -1000);
    D_80163C74 = battle_draw_part(&phoenix_flash_draw, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}

/* The fire: four copies of a model one step apart, turning, and another at v, all drawn far back in the view;
 * shown 50 frames, then fading over 15. pos runs on through z, wrapping. */
void phoenix_fire_task(void)
{
    MATRIX *a = (MATRIX *)0x1F800020;
    MATRIX *b = (MATRIX *)0x1F800040;
    VECTOR *step = (VECTOR *)0x1F800060;
    SVECTOR *rot = (SVECTOR *)0x1F800070;
    PhoenixTask *t = TASK(D_8015169C);
    MATRIX *m = (MATRIX *)0x1F800000;
    int f, i;

    f = t->frame;
    if (f < 50) {
        phoenix_fire_draw0.shade = phoenix_fire_draw1.shade = 0;
    } else if ((f -= 50) < 15) {
        phoenix_fire_draw0.shade = phoenix_fire_draw1.shade = (f << 12) / 15;
    } else {
        t->state = -1;
        return;
    }
    RotMatrixYXZ(&phoenix_fire_rot, b);
    b->t[0] = 0;
    b->t[1] = 0;
    b->t[2] = 0;
    CompMatrix(&phoenix_camera_m, b, b);
    rot->vx = 0;
    rot->vy = 0x800;
    rot->vz = t->frame * 32;
    RotMatrix(rot, m);
    m->t[0] = t->pos.vx;
    m->t[1] = t->pos.vy;
    m->t[2] = t->pos.vz;
    ScaleMatrix(m, &phoenix_fire_scale);
    CompMatrix(b, m, a);
    SetRotMatrix(a);
    SetTransMatrix(a);
    ApplyRotMatrix(&phoenix_fire_step, step);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&phoenix_fire_draw0, &D_801517C0->ot[682], 0, D_80163C74);
    for (i = 1; i < 4; i++) {
        a->t[0] += step->vx;
        a->t[1] += step->vy;
        a->t[2] += step->vz;
        SetTransMatrix(a);
        D_80163C74 = battle_draw_part(&phoenix_fire_draw0, &D_801517C0->ot[682], 0, D_80163C74);
    }
    rot->vz = t->frame * 32;
    RotMatrix(rot, m);
    m->t[0] = t->v.vx;
    m->t[1] = t->v.vy;
    m->t[2] = t->v.vz;
    ScaleMatrix(m, &phoenix_fire_scale);
    CompMatrix(b, m, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    D_80163C74 = battle_draw_part(&phoenix_fire_draw1, &D_801517C0->ot[682], 0, D_80163C74);
    if (!D_80062D98)
        t->frame++;
    t->pos.vz += 1000;
    if (t->pos.vz >= 15000)
        t->pos.vz -= 9216;
}

/* A shard: a gradient triangle facing the view at pos's place on screen, turned by v, widening over 5 frames, held 1,
 * narrowing over 5; it spins by spin a frame. */
void phoenix_shard_task(void)
{
    long *z = (long *)0x1F800020;
    long *interp = (long *)0x1F800024;
    long *flag = (long *)0x1F800028;
    short *sxy = (short *)0x1F80002C;
    long *ofx = (long *)0x1F800030;
    long *ofy = (long *)0x1F800034;
    PhoenixTask *t = TASK(D_8015169C);
    MATRIX *m = (MATRIX *)0x1F800000;
    POLY_G3 *p;
    int f, w;

    f = t->frame;
    if (f < 5) {
        w = t->scale * f / 5;
    } else if ((f -= 5) < 1) {
        w = t->scale;
    } else if ((f -= 1) < 5) {
        w = t->scale + -t->scale * f / 5;
    } else {
        t->state = -1;
        return;
    }
    phoenix_shard_tri[0].vx = -w;
    phoenix_shard_tri[1].vx = w;
    SetRotMatrix(&phoenix_camera_m);
    SetTransMatrix(&phoenix_camera_m);
    *z = RotTransPers(&t->pos, (long *)sxy, interp, flag);
    ReadGeomOffset(ofx, ofy);
    RotMatrixYXZ(&t->v, m);
    m->t[0] = (sxy[0] - *ofx) << 3;
    m->t[1] = (sxy[1] - *ofy) << 3;
    m->t[2] = ReadGeomScreen() << 3;
    SetRotMatrix(m);
    SetTransMatrix(m);
    p = D_80163C74;
    gte_ldv3(&phoenix_shard_tri[0], &phoenix_shard_tri[1], &phoenix_shard_tri[2]);
    gte_rtpt();
    gte_stsxy3(&p->x0, &p->x1, &p->x2);
    gte_stdp(interp);
    gte_stflg(flag);
    gte_avsz3();
    /* into interp's word: the packet goes by RotTransPers's depth */
    gte_stotz(interp);
    if (!(*flag & 0x60000)) {
        p->tag = 0x06000000;
        *(unsigned int *)&p->r1 = 0x32001010;
        *(unsigned int *)&p->r0 = 0x32001010;
        *(unsigned int *)&p->r2 = 0x32FFFFFF;
        AddPrim(&D_801517C0->ot[*z >> 2], p);
        D_80163C74 = p + 1;
    }
    if (!D_80062D98) {
        t->frame++;
        t->v.vz += t->spin;
    }
}

/* The shards: one a frame from pos, each turned on round the circle by a random quarter to three quarters; 54
 * frames. */
void phoenix_shards_task(void)
{
    PhoenixTask *t = TASK(D_8015169C);
    PhoenixTask *s;
    int n, turn;

    if (D_80062D98)
        return;
    for (n = (t->frame * 256 & 0xFF) + 256; n >= 256; n -= 256) {
        s = TASK(battle_task_start(phoenix_shard_task));
        s->pos = t->pos;
        s->v.vx = 0;
        s->v.vy = 0;
        turn = (rand() & 0x7FF) + 0x400;
        s->v.vz = phoenix_shard_turn = (turn + phoenix_shard_turn) & 0xFFF;
        s->scale = rand() % 200 + 100;
        s->spin = rand() % 48 + 16;
        if (rand() & 1)
            s->spin = -s->spin;
    }
    if (++t->frame >= 54)
        t->state = -1;
}

/* A spark of the fountain: placed under the fountain's turn 3000 below its centre, rising by its speed; 30 frames. */
void phoenix_fountain_spark_task(void)
{
    PhoenixTask *t = TASK(D_8015169C);

    RotMatrixYXZ(&phoenix_fountain_rot, &phoenix_fountain_pad->m);
    phoenix_fountain_pad->m.t[0] = 0;
    phoenix_fountain_pad->m.t[1] = -3000;
    phoenix_fountain_pad->m.t[2] = 0;
    SetRotMatrix(&phoenix_fountain_pad->m);
    SetTransMatrix(&phoenix_fountain_pad->m);
    RotTrans(&t->pos, &phoenix_fountain_pad->v, &phoenix_fountain_pad->flag);
    phoenix_fountain_pad->pos.vx = phoenix_fountain_pad->v.vx;
    phoenix_fountain_pad->pos.vy = phoenix_fountain_pad->v.vy;
    phoenix_fountain_pad->pos.vz = phoenix_fountain_pad->v.vz;
    phoenix_sprite_matrix(&phoenix_fountain_pad->pos, t->scale, 0);
    D_80163C74 = battle_draw_sprite_set(&phoenix_fountain_spark, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= 30)
        t->state = -1;
    t->pos.vz += t->v.vz;
}

/* The fountain: two sparks a frame round a ring of radius 450; 35 frames. */
void phoenix_fountain_task(void)
{
    PhoenixTask *t = TASK(D_8015169C);
    PhoenixTask *s;
    int n;
    short a;

    if (D_80062D98)
        return;
    for (n = (t->frame * 512 & 0xFF) + 512; n >= 256; n -= 256) {
        s = TASK(battle_task_start(phoenix_fountain_spark_task));
        a = rand() & 0xFFF;
        s->pos.vx = (unsigned int)(rsin(a) * 225) >> 9; /* the short keeps the same bits as >> */
        s->pos.vy = (unsigned int)(rcos(a) * 225) >> 9;
        s->pos.vz = 0;
        s->v.vz = rand() % 200 + 300;
        s->scale = rand() % 8192 + 0x1000;
    }
    if (++t->frame >= 35)
        t->state = -1;
}

unsigned int *phoenix_draw_stage(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p);

/* Draws the stage, seen from above eye (mirrored while the summon faces 0), into area of VRAM (queued after the frame's, into
 * the other frame's buffer). */
void phoenix_take_picture(SVECTOR *eye, RECT *area)
{
    MATRIX *view;
    long ofx, ofy;

    if (!phoenix_turn.vy) {
        phoenix_stage_view.t[0] = -eye->vx - phoenix_space.t[0];
        phoenix_stage_view.t[1] = -eye->vz - phoenix_space.t[2];
        phoenix_stage_view.t[2] = eye->vy;
        view = &phoenix_stage_view;
    } else {
        phoenix_stage_view_mirrored.t[0] = eye->vx - phoenix_space.t[0];
        phoenix_stage_view_mirrored.t[1] = eye->vz - phoenix_space.t[2];
        phoenix_stage_view_mirrored.t[2] = eye->vy;
        view = &phoenix_stage_view_mirrored;
    }
    func_80044AC0(&phoenix_draw_env, &D_800FAFF4[D_800F8368 ^ 1].draw);
    AddPrim(&D_801517C0->tail[5], &phoenix_draw_env);
    ReadGeomOffset(&ofx, &ofy);
    SetGeomOffset(area->w / 2, area->h / 2);
    SetRotMatrix(view);
    SetTransMatrix(view);
    phoenix_stage_draw.model = D_8016209C;
    D_80163C74 = phoenix_draw_stage(&phoenix_stage_draw, &D_801517C0->tail[5], 0, D_80163C74);
    SetGeomOffset(ofx, ofy);
    phoenix_clear_tile.w = area->w;
    phoenix_clear_tile.h = area->h;
    AddPrim(&D_801517C0->tail[5], &phoenix_clear_tile);
    func_80044978(&phoenix_draw_area, area);
    AddPrim(&D_801517C0->tail[5], &phoenix_draw_area);
    phoenix_draw_origin[0] = area->x;
    phoenix_draw_origin[1] = area->y;
    func_800449FC(&phoenix_draw_offset, phoenix_draw_origin);
    AddPrim(&D_801517C0->tail[5], &phoenix_draw_offset);
}

/* Lays the disc out: 33 rings of 16 corners, 72 apart (the last 2280 out), and the 32 x 16 quads between them, each
 * frame's chained after the last, its UVs the same rings at 3 a ring in the stage's picture round (96, 96). */
#ifdef NON_MATCHING
/* Loop strength reduction: the game works (j + 1) x 256 out from j + 1 each pass and keeps i x 3 in a stack slot, this C
 * keeps both as induction variables (frame 0x70 against 0x68). */
void phoenix_disc_init(void)
{
    PhoenixCell *c;
    POLY_FT4 *p;
    int i, j, k, r0, r1, r;

    for (i = 0; i < 32; i++) {
        r0 = i * 3;
        r1 = r0 + 3;
        if (r1 >= 96)
            r1 = 95;
        for (j = 0; j < 16; j++) {
            c = &phoenix_disc_cells[i][j];
            c->v[0] = &phoenix_disc[i][j];
            c->v[1] = &phoenix_disc[i][(j + 1) % 16];
            c->v[2] = &phoenix_disc[i + 1][j];
            c->v[3] = &phoenix_disc[i + 1][(j + 1) % 16];
            for (k = 0; k < 2; k++) {
                p = &c->poly[k];
                p->tag = 0x09000000;
                *(unsigned int *)&p->r0 = 0x2C808080;
                p->u0 = (r0 * rsin(j * 256) >> 12) + 96;
                p->v0 = (r0 * rcos(j * 256) >> 12) + 96;
                p->u1 = (r0 * rsin((j + 1) * 256) >> 12) + 96;
                p->v1 = (r0 * rcos((j + 1) * 256) >> 12) + 96;
                p->u2 = (r1 * rsin(j * 256) >> 12) + 96;
                p->v2 = (r1 * rcos(j * 256) >> 12) + 96;
                p->u3 = (r1 * rsin((j + 1) * 256) >> 12) + 96;
                p->tpage = 0x14C;
                p->v3 = (r1 * rcos((j + 1) * 256) >> 12) + 96;
                if (i || j)
                    CatPrim(&(c - 1)->poly[k], p);
            }
        }
    }
    for (i = 0; i < 33; i++) {
        r = i < 32 ? i * 72 : 2280;
        for (j = 0; j < 16; j++) {
            phoenix_disc[i][j].vy = 0;
            phoenix_disc[i][j].vx = r * rsin(j * 256) >> 12;
            phoenix_disc[i][j].vz = -r * rcos(j * 256) >> 12;
        }
    }
}
#else
INCLUDE_ASM("asm/magic/phoenix/nonmatchings/phoenix", phoenix_disc_init);
#endif

/* Raises the rings: every 8th ring of the len below ring n stands up by h, the rest lie flat. */
void phoenix_disc_raise(int n, int len, int h)
{
    int i, j, y;

    for (i = 0; i < 33; i++) {
        y = 0;
        if (i <= n && n - i < len)
            y = !((n - i) & 7) ? h : 0;
        for (j = 0; j < 16; j++)
            phoenix_disc[i][j].vy = y;
    }
}

/* The disc: drawn flat for 20 frames, then its rings rise in a wave from the middle for 24, dying away; then the
 * stage's texture is queued again and it ends. */
void phoenix_disc_task(void)
{
    PhoenixTask *t = TASK(D_8015169C);
    PhoenixCell *c;
    POLY_FT4 *p;
    long interp, flag;
    int f, i, j;

    f = t->frame;
    if (f >= 20) {
        if ((f -= 20) < 24) {
            phoenix_disc_raise(f * 2, 20, -((f * -150) / 24 + 150));
        } else if (f == 24) {
            t->frame++;
            return;
        } else {
            battle_queue_tim(phoenix_texture, 0, 0, 0);
            t->state = -1;
            return;
        }
    }
    SetRotMatrix(&phoenix_camera_m);
    SetTransMatrix(&phoenix_camera_m);
    for (i = 0; i < 32; i++) {
        for (j = 0; j < 16; j++) {
            c = &phoenix_disc_cells[i][j];
            p = &c->poly[phoenix_disc_buffer];
            RotAverage4(c->v[0], c->v[1], c->v[2], c->v[3], (long *)&p->x0, (long *)&p->x1, (long *)&p->x2,
                        (long *)&p->x3, &interp, &flag);
        }
    }
    AddPrims(&D_801517C0->tail[2], &phoenix_disc_cells[0][0].poly[phoenix_disc_buffer], &phoenix_disc_cells[31][15].poly[phoenix_disc_buffer]);
    phoenix_disc_buffer ^= 1;
    if (!D_80062D98)
        t->frame++;
}

/* The phoenix rises: from 1000 above the summon's place to 2500 over 45 frames, and BATTLE.X's D_80153D20 follows it
 * in the camera's space. */
void phoenix_rise_task(void)
{
    PhoenixTask *t = TASK(D_8015169C);

    if (D_80062D98)
        return;
    if (t->frame < 45)
        phoenix_bird.vy = -(t->frame * 1500) / 45 - 1000;
    else
        t->state = -1;
    t->frame++;
    SetRotMatrix(&phoenix_space);
    SetTransMatrix(&phoenix_space);
    RotTrans(&phoenix_bird, &phoenix_rise_pad->v, &phoenix_rise_pad->flag);
    D_80153D20.vx = phoenix_rise_pad->v.vx;
    D_80153D20.vy = phoenix_rise_pad->v.vy;
    D_80153D20.vz = phoenix_rise_pad->v.vz;
}

/* The glow on the phoenix: pushed 1000 toward the eye, growing from half size over the whole run; shown 50 frames,
 * fading over 10. */
void phoenix_glow_task(void)
{
    PhoenixTask *t = TASK(D_8015169C);
    int f;

    f = t->frame;
    if (f < 50) {
        phoenix_glow_draw.shade = 0;
    } else if ((f -= 50) < 10) {
        phoenix_glow_draw.shade = (f << 12) / 10;
    } else {
        t->state = -1;
        return;
    }
    phoenix_glow_matrix.m[0][0] = phoenix_glow_matrix.m[1][1] = (t->frame << 12) / 60 + 0x800;
    SetRotMatrix(&phoenix_camera_m);
    SetTransMatrix(&phoenix_camera_m);
    phoenix_glow_pad->pos.vx = phoenix_bird.vx;
    phoenix_glow_pad->pos.vy = phoenix_bird.vy - 300;
    phoenix_glow_pad->pos.vz = phoenix_bird.vz;
    RotTrans(&phoenix_glow_pad->pos, &phoenix_glow_pad->v, &phoenix_glow_pad->flag);
    VectorNormal(&phoenix_glow_pad->v, &phoenix_glow_pad->n);
    phoenix_glow_matrix.t[0] = (phoenix_glow_pad->n.vx * 1000 >> 12) + phoenix_glow_pad->v.vx;
    phoenix_glow_matrix.t[1] = (phoenix_glow_pad->n.vy * 1000 >> 12) + phoenix_glow_pad->v.vy;
    phoenix_glow_matrix.t[2] = (phoenix_glow_pad->n.vz * 1000 >> 12) + phoenix_glow_pad->v.vz;
    SetRotMatrix(&phoenix_glow_matrix);
    SetTransMatrix(&phoenix_glow_matrix);
    D_80163C74 = battle_draw_part(&phoenix_glow_draw, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}

/* The burst: 100 motes flying out from the phoenix, slowing; growing over 5 frames, held 20, dimming over 5. */
void phoenix_burst_task(void)
{
    PhoenixTask *t = TASK(D_8015169C);
    PhoenixMote *m;
    int f, s, i;

    f = t->frame;
    if (f < 5) {
        *(unsigned int *)&phoenix_mote.r = 0x2E808080;
        s = (f << 12) / 5;
    } else if ((f -= 5) < 20) {
        *(unsigned int *)&phoenix_mote.r = 0x2E808080;
        s = 0x1000;
    } else if ((f -= 20) < 5) {
        s = 0x1000;
        /* the byte is 0x80 - the fade x 128 */
        phoenix_mote.r = phoenix_mote.g = phoenix_mote.b = (-((f << 12) / 5 << 7) >> 12) - 0x80;
    } else {
        t->state = -1;
        return;
    }
    for (i = 0; i < 100; i++) {
        phoenix_sprite_matrix(&phoenix_motes[i].pos, s * phoenix_motes[i].scale >> 12, 0);
        D_80163C74 = battle_draw_sprite_set(&phoenix_mote, D_801517C0->ot, 12, D_80163C74);
        if (D_80062D98)
            continue;
        m = &phoenix_motes[i];
        m->pos.vx += m->v.vx;
        m->pos.vy += m->v.vy;
        m->pos.vz += m->v.vz;
        m->v.vx = m->v.vx * 15 >> 4;
        m->v.vy = m->v.vy * 15 >> 4;
        m->v.vz = m->v.vz * 15 >> 4;
    }
    if (!D_80062D98)
        t->frame++;
}

/* The summon's run: the stage's picture and the disc at 0; the disc rises and the sparks' source falls at 10; the
 * wings at 55 (the first hit at 74); puffs, rays, the phoenix rising and its glow at 75; the camera follows it 95 to
 * 110; the burst at 120; the flash at 130; the shards, the fire and the fountain at 150; the second hit at 213; the
 * targets' hits at 215. */
#ifdef NON_MATCHING
/* Registers: the game keeps &phoenix_space in s2 and &D_800FA63C in s3 and reads the hit's place through s2, this C
 * the other way round with the place read by its address (3 instructions longer; locals for both tried). */
void phoenix_main_task(void)
{
    MATRIX *space = &phoenix_space;
    MATRIX *cam = &D_800FA63C.m;
    PhoenixTask *t = TASK(D_8015169C);
    PhoenixTask *n;
    PhoenixHitRequest *h;
    int f, i;

    CompMatrix(cam, space, &phoenix_camera_m);
    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 10) {
        if (!f) {
            phoenix_picture_eye.vy = ReadGeomScreen() * 24;
            phoenix_take_picture(&phoenix_picture_eye, &phoenix_picture_area);
            phoenix_disc_init();
        }
    } else if ((f -= 10) < 45) {
        if (!f) {
            n = TASK(battle_task_start(phoenix_sparks_task));
            n->pos.vy = -3125;
            n->v.vy = 156;
            n->pos.vx = 0;
            n->pos.vz = 0;
            n->v.vx = 0;
            n->v.vz = 0;
            n->scale = 0x1000;
            battle_task_start(phoenix_disc_task);
            battle_sound(0x22, 0x40, 0x1F1, 0x1F2, 0x1F3);
        }
    } else if ((f -= 45) < 20) {
        if (!f) {
            battle_sound(0x22, 0x40, 0x1F4, 0x1F5, 0x1F6);
            n = TASK(battle_task_start(phoenix_wings_task));
            n->pos.vx = 0;
            n->pos.vy = 0;
            n->pos.vz = 0;
        }
        if (f == 19) {
            h = (PhoenixHitRequest *)battle_new_hit_request(1);
            h->x6 = -1000;
            h->x4 = space->t[0];
            h->x8 = space->t[2];
            h->x10 = phoenix_turn.vy ^ 0x800;
        }
    } else if ((f -= 20) < 20) {
        if (!f) {
            battle_task_start(phoenix_puffs_task);
            battle_task_start(phoenix_rays_task);
            battle_task_start(phoenix_rise_task);
            battle_task_start(phoenix_glow_task);
        }
    } else if ((f -= 20) < 25) {
        if (f < 15) {
            battle_matrix_relative(cam, &D_80153F34, &phoenix_work_pad->m);
            SetRotMatrix(space);
            SetTransMatrix(&phoenix_work_pad->m);
            RotTrans(&phoenix_follow[0], &phoenix_work_pad->v, &phoenix_work_pad->flag);
            D_801031E8.x = phoenix_work_pad->v.vx;
            D_801031E8.y = phoenix_work_pad->v.vy;
            D_801031E8.z = phoenix_work_pad->v.vz;
            RotTrans(&phoenix_follow[1], &phoenix_work_pad->v, &phoenix_work_pad->flag);
            D_80158D00.x = phoenix_work_pad->v.vx;
            D_80158D00.y = phoenix_work_pad->v.vy;
            D_80158D00.z = phoenix_work_pad->v.vz;
        }
    } else if ((f -= 25) < 10) {
        if (!f) {
            battle_task_start(phoenix_burst_task);
            for (i = 0; i < 100; i++) {
                phoenix_motes[i].pos.vx = 0;
                phoenix_motes[i].pos.vy = -2000;
                phoenix_motes[i].pos.vz = 0;
                phoenix_motes[i].scale = rand() % 1024 + 0x200;
                phoenix_work_pad->pos.vx = rand() & 0x1FF;
                phoenix_work_pad->pos.vy = 0;
                phoenix_work_pad->pos.vz = rand() % 4096;
                RotMatrixYXZ(&phoenix_work_pad->pos, &phoenix_work_pad->m);
                phoenix_work_pad->pos.vx = 0;
                phoenix_work_pad->pos.vy = -(rand() % 200 + 300);
                phoenix_work_pad->pos.vz = 0;
                ApplyMatrixSV(&phoenix_work_pad->m, &phoenix_work_pad->pos, &phoenix_motes[i].v);
            }
        }
    } else if ((f -= 10) < 20) {
        if (!f) {
            n = TASK(battle_task_start(phoenix_flash_task));
            n->pos.vx = 0;
            n->pos.vy = -3000;
            n->pos.vz = 0;
        }
    } else if ((f -= 20) < 20) {
        if (!f) {
            battle_sound(0x22, 0x40, 0x1F7, 0x1F8, 0x1F9);
            n = TASK(battle_task_start(phoenix_shards_task));
            n->pos.vx = 0;
            n->pos.vy = -3000;
            n->pos.vz = -1000;
            n = TASK(battle_task_start(phoenix_fire_task));
            n->pos.vz = 14000;
            n->pos.vx = 0;
            n->pos.vy = -3000;
            n->v.vx = 0;
            n->v.vy = -3000;
            n->v.vz = -7000;
            battle_task_start(phoenix_fountain_task);
        }
    } else if ((f -= 20) < 45) {
        if (f == 43)
            battle_new_hit_request(2);
    } else {
        for (i = 0; i < 10; i++) {
            if (phoenix_targets >> i & 1)
                battle_queue_target_hit(i);
        }
        D_800F8380 = 0;
        t->state = -1;
    }
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/phoenix/nonmatchings/phoenix", phoenix_main_task);
#endif

/* The entry: the summon stands 5000 beyond the targets' middle from the attacker, facing back if the attacker is
 * the nearer; one of two camera scripts at random. */
#ifdef NON_MATCHING
/* Scheduling only: the game masks rand()'s result before loading the first script's address, this C after (the
 * choice written as ?:, if/else and a local tried). */
void phoenix_begin(int targets, int attacker)
{
    SVECTOR mid;

    battle_queue_tim(phoenix_texture, 0, 0, 0);
    phoenix_targets = targets;
    battle_targets_middle(targets, &mid);
    if (mid.vz > D_801518E4[attacker].node.pos.vz) {
        phoenix_space.t[2] = mid.vz - 5000;
    } else {
        phoenix_turn.vy = 0x800;
        phoenix_space.t[2] = mid.vz + 5000;
    }
    RotMatrixYXZ(&phoenix_turn, &phoenix_space);
    phoenix_camera_start(rand() & 0x100 ? phoenix_camera_script0 : phoenix_camera_script1, &phoenix_space, attacker);
    battle_task_start(phoenix_main_task);
    D_800F8380 |= 8;
}
#else
INCLUDE_ASM("asm/magic/phoenix/nonmatchings/phoenix", phoenix_begin);
#endif

