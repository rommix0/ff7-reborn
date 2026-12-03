/* MAGIC/TUPON.BIN, the summon Typhoon: two jump tables as read-only data, then 0x801B0040-0x801B6660, then its TIM,
 * models, flipbooks and the camera script to 0x801EDA6C, then bss. The stage's colours cycle while rocks and rings
 * rise round the targets; the summon climbs out of a flash, sparks fly, a tornado of textured rings grows and throws
 * up chunks of the stage (drawn flattened into a texture); the camera rolls over, rocks burst from hexagonal holes,
 * the targets are thrown up and fall back to their hits. Sounds 0x21A-0x225. GCC 2.6.3, ASPSX 2.21, -G0, divides
 * checked (--expand-div). */

#include "magic.h"

/* libgpu's, which prims.h lacks. */
typedef struct {
    unsigned int tag;
    unsigned int code[2];
} DR_AREA;

/* libgte's colour vector. */
typedef struct {
    unsigned char r, g, b, cd;
} CVECTOR;

/* A record of the file's own pool (28 bytes, tupon_pool[300]; tupon_pool_add hands out the next, its function called
 * with it each frame). */
typedef struct {
    short state, frame;
    short pad4[12];
} TuponBit;

/* The camera script's task: its words at pc. */
typedef struct {
    short state, frame;
    short pad4[4];
    short *pc;
    MATRIX *space; /* what the points are placed under, or none */
    short actor; /* word 6's actor 0 */
} TuponCamera;

/* The eye or the point it looks at, as the camera script drives it (0x2C bytes). */
typedef struct {
    short op; /* the word running; 8 not driven */
    short frames; /* left of it */
    int dist, step; /* word 3: from the other point; word 5: the ease, 0-0x1000 */
    short actor, bone; /* hung on, -1 none */
    SVECTOR pos;
    SVECTOR base; /* word 4: the acceleration */
    SVECTOR vel;
    short sines; /* word 5: how many times through a quarter sine */
    short pad2A;
} TuponCamPoint;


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
/* The moves clobber memory (alex.c's: its strip task reloads its packet pointer for each). */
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
} TuponFT3;

typedef struct {
    short v[4];
    unsigned int uv0;
    unsigned short uv1, uv2, uv3;
    unsigned char grey, pad13;
} TuponFT4;

typedef struct {
    short v[3], pad6;
    unsigned int rgb[3];
} TuponG3;

typedef struct {
    short v[4];
    unsigned int rgb[4];
} TuponG4;

void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
VECTOR *ApplyRotMatrix(SVECTOR *v0, VECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int VectorNormalS(VECTOR *v0, SVECTOR *v1);
int SquareRoot0(int a);
void ReadGeomOffset(long *x, long *y);
void SetGeomOffset(long x, long y);
void AddPrim(void *ot, void *p);
void func_80044AC0(DR_ENV *p, DRAWENV *env); /* SetDrawEnv */
void func_80044978(DR_AREA *p, RECT *r);     /* SetDrawArea */
void func_800449FC(DR_OFFSET *p, short *ofs); /* SetDrawOffset */
int rsin(int a);
int rcos(int a);
int rand(void);

extern unsigned char D_800F8380; /* 8: the stage isn't drawn */
extern short D_801517B4;
extern void *D_8016209C; /* the stage's section 1 */
extern BattleVec D_80158D00, D_801031E8; /* the camera's eye and the point it looks at */

extern unsigned char tupon_tim[]; /* the TIM */
extern unsigned char tupon_model[]; /* the summon's model sections */
extern MATRIX tupon_frame; /* the effect's frame: over the targets, facing the party */
extern SVECTOR tupon_turn; /* and its turn */
extern BattleDraw tupon_stage_draw; /* the stage, drawn into the texture */
extern TILE tupon_clear_tile; /* clears the texture */
extern POLY_FT4 tupon_texture_quad;
extern short tupon_camera_script[]; /* the camera script */
extern MATRIX tupon_scaled; /* tupon_place_scaled's */
extern MATRIX tupon_top_view; /* the stage seen from straight above */
extern MATRIX tupon_flatten; /* the stage flattened */
extern RECT tupon_texture_rect; /* the texture in VRAM */
extern TuponCamPoint tupon_eye, tupon_look; /* the eye, the point the camera looks at */
extern TuponCamPoint *tupon_cam_point, *tupon_cam_other; /* the one a word drives, the other */
extern DR_ENV tupon_draw_env;
extern DR_AREA tupon_draw_area;
extern DR_OFFSET tupon_draw_offset;
extern short tupon_offset[2];
extern MATRIX tupon_view; /* the effect's frame under the camera */
extern int tupon_targets; /* the targets */
extern short tupon_heights[10]; /* the actors' heights */
extern short tupon_script_vars[]; /* the camera script's variables, from 1 */
extern TuponBit tupon_pool[300];
extern void (*tupon_pool_fns[300])(TuponBit *b);

void tupon_begin(int targets, int attacker);
unsigned int *tupon_draw_part(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p);

unsigned char *tupon_start(int targets, int attacker)
{
    tupon_begin(targets, attacker);
    return tupon_model;
}

/* The script's next word: below zero, one of the variables. */
int tupon_script_word(short **pc)
{
    int v = *(*pc)++;

    if (v < 0)
        v = tupon_script_vars[-v];
    return v;
}

/* Runs the summon's camera script: the eye and the point it looks at each follow their own words (bit 0x40 picks the
 * eye), each word lasting its frames; with a frame of reference both are placed under it, else taken as they are.
 * Words: 0/8 wait, 1 place, 2 glide, 3 swing about the other point, 4 accelerate, 5 ease (through a quarter sine as
 * many times as it says), 6 hang on an actor's bone, 7 let go. */
void tupon_camera_task(void)
{
    TuponCamera *t = (TuponCamera *)&D_80162978[D_8015169C];
    SVECTOR *d = (SVECTOR *)0x1F800000;
    SVECTOR *p = (SVECTOR *)0x1F800008;
    VECTOR *v = (VECTOR *)0x1F800010;
    long unused[64]; /* the game's frame has these 256 bytes, which nothing touches */
    long flag;
    unsigned short op;
    int i, k, s;

    if (D_80062D98)
        goto place;
    if (!t->frame) {
        tupon_look.actor = tupon_eye.actor = -1;
        tupon_eye.frames = 0;
        tupon_look.frames = 0;
        t->frame = 1;
    }
    while (!tupon_eye.frames || !tupon_look.frames) {
        op = *t->pc++;
        if (op & 0x40) {
            tupon_cam_point = &tupon_eye;
            tupon_cam_other = &tupon_look;
        } else {
            tupon_cam_point = &tupon_look;
            tupon_cam_other = &tupon_eye;
        }
        tupon_cam_point->op = op & 0xFF3F;
        switch ((short)(op & 0xFF3F)) {
        case 1:
            tupon_cam_point->pos.vx = *t->pc++;
            tupon_cam_point->pos.vy = *t->pc++;
            tupon_cam_point->pos.vz = *t->pc++;
            break;
        case 2:
            tupon_cam_point->frames = tupon_script_word(&t->pc);
            tupon_cam_point->vel.vx = (*t->pc++ - tupon_cam_point->pos.vx) / tupon_cam_point->frames;
            tupon_cam_point->vel.vy = (*t->pc++ - tupon_cam_point->pos.vy) / tupon_cam_point->frames;
            tupon_cam_point->vel.vz = (*t->pc++ - tupon_cam_point->pos.vz) / tupon_cam_point->frames;
            break;
        case 3:
            d->vx = tupon_cam_other->pos.vx - tupon_cam_point->pos.vx;
            d->vy = tupon_cam_other->pos.vy - tupon_cam_point->pos.vy;
            d->vz = tupon_cam_other->pos.vz - tupon_cam_point->pos.vz;
            tupon_cam_point->dist = SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz);
            tupon_cam_point->base = tupon_cam_point->pos;
            tupon_cam_point->frames = tupon_script_word(&t->pc);
            d->vx = *t->pc++;
            d->vy = *t->pc++;
            d->vz = *t->pc++;
            tupon_cam_point->vel.vx = (d->vx - tupon_cam_point->pos.vx) / tupon_cam_point->frames;
            tupon_cam_point->vel.vy = (d->vy - tupon_cam_point->pos.vy) / tupon_cam_point->frames;
            tupon_cam_point->vel.vz = (d->vz - tupon_cam_point->pos.vz) / tupon_cam_point->frames;
            if (tupon_cam_other->op == 2) {
                p->vx = tupon_cam_other->pos.vx + tupon_cam_other->vel.vx * tupon_cam_other->frames;
                p->vy = tupon_cam_other->pos.vy + tupon_cam_other->vel.vy * tupon_cam_other->frames;
                p->vz = tupon_cam_other->pos.vz + tupon_cam_other->vel.vz * tupon_cam_other->frames;
            } else {
                p->vx = tupon_cam_other->pos.vx;
                p->vy = tupon_cam_other->pos.vy;
                p->vz = tupon_cam_other->pos.vz;
            }
            d->vx -= p->vx;
            d->vy -= p->vy;
            d->vz -= p->vz;
            tupon_cam_point->step = (SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz) - tupon_cam_point->dist) /
                               tupon_cam_point->frames;
            break;
        case 4:
            tupon_cam_point->frames = tupon_script_word(&t->pc);
            d->vx = *t->pc++ - tupon_cam_point->pos.vx;
            d->vy = *t->pc++ - tupon_cam_point->pos.vy;
            d->vz = *t->pc++ - tupon_cam_point->pos.vz;
            tupon_cam_point->base.vx = (d->vx - tupon_cam_point->vel.vx * tupon_cam_point->frames) * 2 /
                                  (tupon_cam_point->frames * tupon_cam_point->frames);
            tupon_cam_point->base.vy = (d->vy - tupon_cam_point->vel.vy * tupon_cam_point->frames) * 2 /
                                  (tupon_cam_point->frames * tupon_cam_point->frames);
            tupon_cam_point->base.vz = (d->vz - tupon_cam_point->vel.vz * tupon_cam_point->frames) * 2 /
                                  (tupon_cam_point->frames * tupon_cam_point->frames);
            break;
        case 5:
            tupon_cam_point->frames = tupon_script_word(&t->pc);
            tupon_cam_point->sines = *t->pc++;
            tupon_cam_point->dist = 0;
            tupon_cam_point->base.vx = tupon_cam_point->pos.vx;
            tupon_cam_point->base.vy = tupon_cam_point->pos.vy;
            tupon_cam_point->base.vz = tupon_cam_point->pos.vz;
            tupon_cam_point->step = 0x1000 / tupon_cam_point->frames;
            tupon_cam_point->vel.vx = *t->pc++ - tupon_cam_point->pos.vx;
            tupon_cam_point->vel.vy = *t->pc++ - tupon_cam_point->pos.vy;
            tupon_cam_point->vel.vz = *t->pc++ - tupon_cam_point->pos.vz;
            break;
        case 6:
            if (!(tupon_cam_point->actor = *t->pc++))
                tupon_cam_point->actor = t->actor;
            tupon_cam_point->bone = *t->pc++;
            break;
        case 7:
            tupon_cam_point->actor = -1;
            break;
        case 0:
        case 8:
            tupon_cam_point->frames = tupon_script_word(&t->pc);
            break;
        default:
            t->state = -1;
            return;
        }
    }
    tupon_cam_point = &tupon_eye;
    tupon_cam_other = &tupon_look;
    for (i = 0; i < 2; i++) {
        switch (tupon_cam_point->op) {
        case 4:
            tupon_cam_point->vel.vx += tupon_cam_point->base.vx;
            tupon_cam_point->vel.vy += tupon_cam_point->base.vy;
            tupon_cam_point->vel.vz += tupon_cam_point->base.vz;
        case 2:
            tupon_cam_point->pos.vx += tupon_cam_point->vel.vx;
            tupon_cam_point->pos.vy += tupon_cam_point->vel.vy;
            tupon_cam_point->pos.vz += tupon_cam_point->vel.vz;
            break;
        case 3:
            tupon_cam_point->base.vx += tupon_cam_point->vel.vx;
            tupon_cam_point->base.vy += tupon_cam_point->vel.vy;
            tupon_cam_point->base.vz += tupon_cam_point->vel.vz;
            tupon_cam_point->dist += tupon_cam_point->step;
            v->vx = tupon_cam_other->pos.vx - tupon_cam_point->base.vx;
            v->vy = tupon_cam_other->pos.vy - tupon_cam_point->base.vy;
            v->vz = tupon_cam_other->pos.vz - tupon_cam_point->base.vz;
            VectorNormalS(v, d);
            tupon_cam_point->pos.vx = tupon_cam_other->pos.vx - (d->vx * tupon_cam_point->dist >> 12);
            tupon_cam_point->pos.vy = tupon_cam_other->pos.vy - (d->vy * tupon_cam_point->dist >> 12);
            tupon_cam_point->pos.vz = tupon_cam_other->pos.vz - (d->vz * tupon_cam_point->dist >> 12);
            break;
        case 5:
            s = tupon_cam_point->dist += tupon_cam_point->step;
            for (k = 0; k < tupon_cam_point->sines; k++)
                s = rsin(s / 4);
            tupon_cam_point->pos.vx = tupon_cam_point->base.vx + (tupon_cam_point->vel.vx * s >> 12);
            tupon_cam_point->pos.vy = tupon_cam_point->base.vy + (tupon_cam_point->vel.vy * s >> 12);
            tupon_cam_point->pos.vz = tupon_cam_point->base.vz + (tupon_cam_point->vel.vz * s >> 12);
            break;
        case 0:
        case 1:
            break;
        }
        tupon_cam_point->frames--;
        tupon_cam_point = &tupon_look;
        tupon_cam_other = &tupon_eye;
    }
place:
    if (t->space) {
        if (tupon_eye.op != 8) {
            SetRotMatrix(t->space);
            SetTransMatrix(t->space);
            if (tupon_eye.actor == -1) {
                RotTrans(&tupon_eye.pos, v, &flag);
                D_80158D00.x = v->vx;
                D_80158D00.y = v->vy;
                D_80158D00.z = v->vz;
            } else {
                ApplyRotMatrix(&tupon_eye.pos, v);
                if (tupon_eye.bone != -1) {
                    battle_bone_position(tupon_eye.actor, tupon_eye.bone, d);
                } else {
                    d->vx = D_801518E4[tupon_eye.actor].node.pos.vx;
                    d->vy = D_801518E4[tupon_eye.actor].node.pos.vy;
                    d->vz = D_801518E4[tupon_eye.actor].node.pos.vz;
                }
                D_80158D00.x = v->vx + d->vx;
                D_80158D00.y = v->vy + d->vy;
                D_80158D00.z = v->vz + d->vz;
                SetRotMatrix(t->space);
                SetTransMatrix(t->space);
            }
        }
        if (tupon_look.op == 8)
            return;
        if (tupon_look.actor == -1) {
            RotTrans(&tupon_look.pos, v, &flag);
            D_801031E8.x = v->vx;
            D_801031E8.y = v->vy;
            D_801031E8.z = v->vz;
        } else {
            ApplyRotMatrix(&tupon_look.pos, v);
            if (tupon_look.bone != -1) {
                battle_bone_position(tupon_look.actor, tupon_look.bone, d);
            } else {
                d->vx = D_801518E4[tupon_look.actor].node.pos.vx;
                d->vy = D_801518E4[tupon_look.actor].node.pos.vy;
                d->vz = D_801518E4[tupon_look.actor].node.pos.vz;
            }
            D_801031E8.x = v->vx + d->vx;
            D_801031E8.y = v->vy + d->vy;
            D_801031E8.z = v->vz + d->vz;
        }
    } else {
        if (tupon_eye.op != 8)
            *(SVECTOR *)&D_80158D00 = tupon_eye.pos;
        if (tupon_look.op != 8)
            *(SVECTOR *)&D_801031E8 = tupon_look.pos;
    }
}

void tupon_camera_start(short *pc, MATRIX *space, int actor)
{
    TuponCamera *t = (TuponCamera *)&D_80162978[battle_task_start(tupon_camera_task)];

    t->pc = pc;
    t->space = space;
    t->actor = actor;
}

#ifdef NON_MATCHING
/* Registers throughout (the GTE steps, the lists and the packet code as the game's; the shade test is lh there,
 * lhu here, and the vertex pointers and constants land in other registers). */
/* Draws a model part (BattleDraw, as battle_draw_part takes it) into ot, each polygon at its average depth >> (14 -
 * depth): its textured triangles and quads, then its gouraud triangles and quads. */
unsigned int *tupon_draw_part(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p)
{
    long flag, opz, otz;
    unsigned int c;
    unsigned char *verts;
    union {
        short *s;
        TuponFT3 *ft3;
        TuponFT4 *ft4;
        TuponG3 *g3;
        TuponG4 *g4;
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
INCLUDE_ASM("asm/magic/tupon/nonmatchings/tupon", tupon_draw_part);
#endif

/* Draws the stage under m into the texture at r, a black frame first. */
void tupon_draw_texture(MATRIX *m, RECT *r)
{
    long ox, oy;

    func_80044AC0(&tupon_draw_env, &D_800FAFF4[D_800F8368 ^ 1].draw);
    AddPrim(&D_801517C0->tail[5], &tupon_draw_env);
    tupon_texture_quad.x1 = tupon_texture_quad.x3 = r->w;
    tupon_texture_quad.y2 = tupon_texture_quad.y3 = r->h;
    AddPrim(&D_801517C0->tail[5], &tupon_texture_quad);
    ReadGeomOffset(&ox, &oy);
    SetGeomOffset(r->w / 2, r->h / 2);
    SetRotMatrix(m);
    SetTransMatrix(m);
    tupon_stage_draw.model = D_8016209C;
    D_80163C74 = tupon_draw_part(&tupon_stage_draw, &D_801517C0->tail[5], 0, D_80163C74);
    SetGeomOffset(ox, oy);
    tupon_clear_tile.w = r->w;
    tupon_clear_tile.h = r->h;
    AddPrim(&D_801517C0->tail[5], &tupon_clear_tile);
    func_80044978(&tupon_draw_area, r);
    AddPrim(&D_801517C0->tail[5], &tupon_draw_area);
    tupon_offset[0] = r->x;
    tupon_offset[1] = r->y;
    func_800449FC(&tupon_draw_offset, tupon_offset);
    AddPrim(&D_801517C0->tail[5], &tupon_draw_offset);
}

void tupon_pool_clear(void)
{
    int i;

    for (i = 0; i < 300; i++)
        tupon_pool_fns[i] = 0;
}

TuponBit *tupon_pool_add(void (*fn)(TuponBit *b))
{
    int i;

    for (i = 0; i < 300; i++) {
        if (!tupon_pool_fns[i]) {
            tupon_pool_fns[i] = fn;
            tupon_pool[i].state = 0;
            tupon_pool[i].frame = 0;
            return &tupon_pool[i];
        }
    }
    return 0;
}

/* Runs the pool; ends once it's empty and the last task. */
void tupon_pool_task(void)
{
    TuponBit *t = (TuponBit *)&D_80162978[D_8015169C];
    int i, live = 0;

    for (i = 0; i < 300; i++) {
        if (!tupon_pool_fns[i])
            continue;
        tupon_pool_fns[i](&tupon_pool[i]);
        if (tupon_pool[i].state == -1)
            tupon_pool_fns[i] = 0;
        else
            live++;
    }
    if (!live && D_80162080 < 2)
        t->state = -1;
}

/* A matrix at pos in the effect's frame, scaled, pushed dist units away from the eye; set as the GTE's. */
MATRIX *tupon_place_scaled(SVECTOR *pos, short scale, int dist)
{
    VECTOR n;
    long flag;

    tupon_scaled.m[0][0] = tupon_scaled.m[1][1] = tupon_scaled.m[2][2] = scale;
    SetRotMatrix(&tupon_view);
    SetTransMatrix(&tupon_view);
    RotTrans(pos, (VECTOR *)tupon_scaled.t, &flag);
    if (dist) {
        VectorNormal((VECTOR *)tupon_scaled.t, &n);
        tupon_scaled.t[0] += dist * n.vx >> 12;
        tupon_scaled.t[1] += dist * n.vy >> 12;
        tupon_scaled.t[2] += dist * n.vz >> 12;
    }
    SetRotMatrix(&tupon_scaled);
    SetTransMatrix(&tupon_scaled);
    return &tupon_scaled;
}

/* A fade's task: level climbs (or falls) by step a frame to 0xFFFF (or 0, where it ends). */
typedef struct {
    short state, frame;
    int level;
    int pad8;
    int step;
} TuponFade;

/* A task of the range tupon_rock_task-tupon_sparks_task: a rock, a ring, a flash or a spark. */
typedef struct {
    short state; /* a rock's or ring's: its delay, added to the frame */
    short frame;
    SVECTOR pos;
    SVECTOR v; /* a ring's turn; a rock's fall in vy; a flash's second place; a spark's way */
    unsigned char rot[4]; /* a rock's turn, in 16ths */
    short scale;
} TuponTask;

/* battle_draw_sprite_set's set (battle_scene.c's BattleSpriteSet), its colour a byte at a time. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} TuponSprites;

/* A rock's scale and matrix on the scratchpad, its turn first. */
typedef struct {
    SVECTOR rot;
    VECTOR scale;
    MATRIX m;
} TuponRockPad;

/* A ring's scale and matrix on the scratchpad. */
typedef struct {
    VECTOR scale;
    MATRIX m;
} TuponRingPad;

void *battle_draw_sprite_set(TuponSprites *set, unsigned int *ot, int shift, void *p);

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the stage's far colour */
extern TuponFade *tupon_fade; /* the fade running, or none */
extern TILE tupon_fade_tiles[2]; /* the fade's tiles, one a frame */
extern int tupon_fade_which; /* which */
extern CVECTOR tupon_colours[6]; /* the stage's colours, cycled through */
extern BattleDraw tupon_rock_draw; /* a rock */
extern TuponRockPad *tupon_rock_scratch;
extern BattleDraw tupon_ring_draw; /* a ring */
extern TuponRingPad *tupon_ring_scratch;
extern BattleDraw tupon_flash_draw; /* the flash */
extern unsigned char *tupon_spark_frames[16]; /* the spark's frames */
extern TuponSprites tupon_spark_sprites; /* the spark */
extern SVECTOR *tupon_spark_scratch;
extern SVECTOR tupon_spark_origin; /* where the sparks fly from */

/* The fade's task: draws a tile the grey of the level over the frame. */
void tupon_fade_task(void)
{
    TuponFade *t = (TuponFade *)&D_80162978[D_8015169C];

    if (!D_80062D98 && t->step) {
        t->level += t->step;
        if (t->level <= 0) {
            t->state = -1;
            tupon_fade = 0;
            return;
        }
        if (t->level > 0xFFFF) {
            t->level = 0xFFFF;
            t->step = 0;
        }
    }
    /* the grey is the level's second byte, read as a byte */
    tupon_fade_tiles[tupon_fade_which].r0 = tupon_fade_tiles[tupon_fade_which].g0 = tupon_fade_tiles[tupon_fade_which].b0 = ((unsigned char *)&t->level)[1];
    AddPrim(&D_801517C0->tail[6], &tupon_fade_tiles[tupon_fade_which]);
    tupon_fade_which ^= 1;
}

/* Fades in over n frames, unless a fade runs. */
void tupon_fade_in(int n)
{
    TuponFade *t;

    if (tupon_fade)
        return;
    t = (TuponFade *)&D_80162978[battle_task_start(tupon_fade_task)];
    tupon_fade = t;
    t->level = 0;
    t->step = 0x10000 / n;
}

/* Fades the running fade out over n frames. */
void tupon_fade_out(int n)
{
    if (tupon_fade)
        tupon_fade->step = -tupon_fade->level / n;
}

/* Cycles the stage's colour through the six, 16 frames each; done at 405. */
void tupon_colour_task(void)
{
    TuponTask *t = (TuponTask *)&D_80162978[D_8015169C];
    unsigned char *far;
    short i;
    int j, k;

    if (D_80062D98)
        return;
    far = &D_800F5B70; /* the game writes the colour through a pointer */
    k = ((short)(t->frame % 16) << 12) / 16;
    i = t->frame / 16 % 6;
    j = (i + 1) % 6;
    far[0] = tupon_colours[i].r + ((tupon_colours[j].r - tupon_colours[i].r) * k >> 12);
    far[1] = tupon_colours[i].g + ((tupon_colours[j].g - tupon_colours[i].g) * k >> 12);
    far[2] = tupon_colours[i].b + ((tupon_colours[j].b - tupon_colours[i].b) * k >> 12);
    if (++t->frame >= 405)
        t->state = -1;
}

void tupon_rock_task(void);

/* A rock: fades in over 5 frames, is gone 5, back over 5, then from its delay + frame 90 flattens out over 10; turns
 * and falls as it goes. */
#ifdef NON_MATCHING
/* Registers: the game keeps the frame in a0 and the chain's copy in v1, this C the other way round (a dozen forms of
 * the chain tried). */
void tupon_rock_task(void)
{
    TuponTask *t = (TuponTask *)&D_80162978[D_8015169C];
    int p, i, s;

    p = t->frame + t->state;
    if (p >= 90) {
        if ((p -= 90) >= 10)
            goto end;
        s = (p << 12) / 10;
        tupon_rock_draw.shade = s;
        for (i = 0; i < 3; i++)
            s = rsin(s / 4);
        tupon_rock_scratch->scale.vx = tupon_rock_scratch->scale.vz = t->scale * ((s * 0x1000 >> 12) + 0x1000) >> 12;
        tupon_rock_scratch->scale.vy = t->scale;
    } else {
        p = t->frame;
        if (p < 5)
            tupon_rock_draw.shade = 0x1000 - (p << 12) / 5;
        else if ((p -= 5) < 5)
            tupon_rock_draw.shade = 0;
        else if ((p -= 5) >= 5) {
        end:
            t->state = -1;
            return;
        } else
            tupon_rock_draw.shade = (p << 12) / 5;
        tupon_rock_scratch->scale.vx = tupon_rock_scratch->scale.vy = tupon_rock_scratch->scale.vz =
            t->scale * ((((t->frame << 12) / 15) * -0x800 >> 12) + 0x1000) >> 12;
    }
    tupon_rock_scratch->rot.vx = t->rot[0] << 4;
    tupon_rock_scratch->rot.vy = t->rot[1] << 4;
    tupon_rock_scratch->rot.vz = t->rot[2] << 4;
    RotMatrixYXZ(&tupon_rock_scratch->rot, &tupon_rock_scratch->m);
    ScaleMatrix(&tupon_rock_scratch->m, &tupon_rock_scratch->scale);
    tupon_rock_scratch->m.t[0] = t->pos.vx;
    tupon_rock_scratch->m.t[1] = t->pos.vy;
    tupon_rock_scratch->m.t[2] = t->pos.vz;
    CompMatrix(&tupon_view, &tupon_rock_scratch->m, &tupon_rock_scratch->m);
    SetRotMatrix(&tupon_rock_scratch->m);
    SetTransMatrix(&tupon_rock_scratch->m);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&tupon_rock_draw, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->frame++;
    t->pos.vy += t->v.vy;
    t->rot[1] += 16;
}
#else
INCLUDE_ASM("asm/magic/tupon/nonmatchings/tupon", tupon_rock_task);
#endif

/* Throws up rocks round the middle, more each frame to 60, then a frame's worth to 85. */
void tupon_rocks_task(void)
{
    TuponTask *t = (TuponTask *)&D_80162978[D_8015169C];
    TuponTask *s;
    int f, n, k, spread, size, a, r;

    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 60) {
        k = (f << 12) / 60;
        n = (k << 7 >> 12) + 0x80;
        spread = k;
        size = (spread * 3 << 10 >> 12) + 0x400;
    } else if ((f -= 60) < 25) {
        n = 0x100;
        spread = 0x1000;
        size = 0x1000;
    } else {
        t->state = -1;
        return;
    }
    n += n * t->frame & 0xFF;
    while (n >= 0x100) {
        s = (TuponTask *)&D_80162978[battle_task_start(tupon_rock_task)];
        s->state = t->frame;
        a = rand() & 0xFFF;
        r = rand() % 300;
        s->pos.vx = r * rsin(a) >> 12;
        s->pos.vy = (rand() % 4000 - 8000) * spread >> 12;
        s->pos.vz = r * rcos(a) >> 12;
        s->v.vy = (rand() % 20 + 30) * spread >> 12;
        s->rot[0] = (rand() % 64 - 32) >> 4;
        s->rot[1] = rand();
        s->rot[2] = (rand() % 64 - 32) >> 4;
        s->scale = (rand() % 512 + 0x700) * size >> 12;
        n -= 0x100;
    }
    t->frame++;
}

void tupon_ring_task(void);

/* A ring: fades in over 10 frames, is gone 10, back over 10, then from its delay + frame 90 swells out over 10;
 * turns as it goes. */
#ifdef NON_MATCHING
/* As tupon_rock_task's: the frame and the chain's copy in swapped registers, two instructions short. */
void tupon_ring_task(void)
{
    TuponTask *t = (TuponTask *)&D_80162978[D_8015169C];
    int p, i, s;

    p = t->frame + t->state;
    if (p >= 90) {
        if ((p -= 90) >= 10)
            goto end;
        s = (p << 12) / 10;
        tupon_ring_draw.shade = s;
        for (i = 0; i < 3; i++)
            s = rsin(s / 4);
        tupon_ring_scratch->scale.vy = 0x400;
        tupon_ring_scratch->scale.vx = tupon_ring_scratch->scale.vz = t->scale * ((s * 0x1000 >> 12) + 0x1000) >> 12;
    } else {
        p = t->frame;
        if (p < 10)
            tupon_ring_draw.shade = 0x1000 - (p << 12) / 10;
        else if ((p -= 10) < 10)
            tupon_ring_draw.shade = 0;
        else if ((p -= 10) >= 10) {
        end:
            t->state = -1;
            return;
        } else
            tupon_ring_draw.shade = (p << 12) / 10;
        tupon_ring_scratch->scale.vz = tupon_ring_scratch->scale.vx = t->scale;
        tupon_ring_scratch->scale.vy = 0x400;
    }
    RotMatrixYXZ(&t->v, &tupon_ring_scratch->m);
    tupon_ring_scratch->m.t[0] = t->pos.vx;
    tupon_ring_scratch->m.t[1] = t->pos.vy;
    tupon_ring_scratch->m.t[2] = t->pos.vz;
    ScaleMatrix(&tupon_ring_scratch->m, &tupon_ring_scratch->scale);
    CompMatrix(&tupon_view, &tupon_ring_scratch->m, &tupon_ring_scratch->m);
    SetRotMatrix(&tupon_ring_scratch->m);
    SetTransMatrix(&tupon_ring_scratch->m);
    D_80163C74 = battle_draw_part(&tupon_ring_draw, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->frame++;
    t->v.vy += 0x40;
}
#else
INCLUDE_ASM("asm/magic/tupon/nonmatchings/tupon", tupon_ring_task);
#endif

/* Throws up rings round the middle, more each frame to 60, then a quarter-frame's worth to 85. */
void tupon_rings_task(void)
{
    TuponTask *t = (TuponTask *)&D_80162978[D_8015169C];
    TuponTask *s;
    int f, n, k, spread, size, a, r;

    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 60) {
        k = (f << 12) / 60;
        n = (k * 3 << 4 >> 12) + 0x10;
        spread = k;
        size = (spread * 3 << 10 >> 12) + 0x400;
    } else if ((f -= 60) < 25) {
        n = 0x40;
        spread = 0x1000;
        size = 0x1000;
    } else {
        t->state = -1;
        return;
    }
    n += n * t->frame & 0xFF;
    while (n >= 0x100) {
        n -= 0x100;
        s = (TuponTask *)&D_80162978[battle_task_start(tupon_ring_task)];
        s->state = t->frame;
        a = rand() & 0xFFF;
        r = rand() % 200;
        s->pos.vx = r * rsin(a) >> 12;
        s->pos.vy = (rand() % 4000 - 8000) * spread >> 12;
        s->pos.vz = r * rcos(a) >> 12;
        s->v.vx = 0;
        s->v.vy = rand() & 0xFFF;
        s->v.vz = 0;
        s->scale = (rand() % 592 + 0x600) * size >> 12;
    }
    t->frame++;
}

/* The flash: a model at both its places, growing to half size over 3 frames and shrinking away over 12 as it fades. */
void tupon_flash_task(void)
{
    TuponTask *t = (TuponTask *)&D_80162978[D_8015169C];
    int f, k, scale;

    f = t->frame;
    if (f < 3) {
        tupon_flash_draw.shade = 0;
        k = (f << 12) / 3;
        scale = k * 0x800 >> 12;
    } else if ((f -= 3) < 12) {
        k = (f << 12) / 12;
        scale = (0x1000 - k) * 0x800 >> 12;
        tupon_flash_draw.shade = k;
    } else {
        t->state = -1;
        goto end;
    }
    SetFarColor(0, 0, 0);
    tupon_place_scaled(&t->pos, scale, 0);
    D_80163C74 = battle_draw_part(&tupon_flash_draw, &D_801517C0->tail[5], 0, D_80163C74);
    tupon_place_scaled(&t->v, scale, 0);
    D_80163C74 = battle_draw_part(&tupon_flash_draw, &D_801517C0->tail[5], 0, D_80163C74);
    if (!D_80062D98)
        t->frame++;
end:;
}

void tupon_spark_task(void);

/* A spark: flies its way over 16 frames, weaving, through its 16 frames. */
#ifdef NON_MATCHING
/* Registers: the game keeps the record in s2 and the frame (then frame << 12, then the half) in s0, this C the
 * record in s1 and the shifted frame in s2. */
void tupon_spark_task(void)
{
    TuponTask *t = (TuponTask *)&D_80162978[D_8015169C];
    int k, h;

    h = t->frame;
    if (h < 16) {
        k = (h << 12) / 16;
        tupon_spark_scratch->vx = t->pos.vx + (t->v.vx * k >> 12);
        tupon_spark_scratch->vy = t->pos.vy + (t->v.vy * k >> 12);
        tupon_spark_scratch->vz = t->pos.vz + (t->v.vz * k >> 12);
        h = k / 2;
        tupon_spark_scratch->vy += (t->v.vz * rsin(h) >> 12) * 5 >> 5;
        tupon_spark_scratch->vz -= (t->v.vy * rsin(h) >> 12) * 5 >> 5;
        k >>= 8;
    } else {
        t->state = -1;
        goto end;
    }
    tupon_place_scaled(tupon_spark_scratch, t->scale, 0);
    tupon_spark_sprites.data = tupon_spark_frames[k];
    D_80163C74 = battle_draw_sprite_set(&tupon_spark_sprites, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98)
        t->frame++;
end:;
}
#else
INCLUDE_ASM("asm/magic/tupon/nonmatchings/tupon", tupon_spark_task);
#endif

/* Two sparks a frame for 40 frames, from tupon_spark_origin out to a circle 7000 nearer. */
void tupon_sparks_task(void)
{
    TuponTask *t = (TuponTask *)&D_80162978[D_8015169C];
    TuponTask *s;
    int i, a, r;

    if (D_80062D98)
        return;
    for (i = 0; i < 2; i++) {
        s = (TuponTask *)&D_80162978[battle_task_start(tupon_spark_task)];
        s->pos = tupon_spark_origin;
        a = rand() & 0xFFF;
        r = rand() % 2000;
        s->v.vx = (r * rsin(a) >> 12) - tupon_spark_origin.vx;
        s->v.vy = -tupon_spark_origin.vy;
        s->v.vz = (r * rcos(a) >> 12) - (short)(tupon_spark_origin.vz - 7000);
        s->scale = rand() % 4096 + 0x2000;
    }
    if (++t->frame >= 40)
        t->state = -1;
}

/* A GTE work record on the scratchpad: a vector, a long one and a matrix. */
typedef struct {
    SVECTOR v;
    VECTOR w;
    MATRIX m;
} TuponPad;

/* A ring of the tornado (0x14 bytes, tupon_tornado_rings[16], the bottom first): its middle, its wobble's angles and its
 * radius. */
typedef struct {
    SVECTOR pos;
    SVECTOR turn;
    int radius;
} TuponRing;

/* The tornado's work on the scratchpad: a ring's middle, two rings' 16 points (this one and the last), the depth. */
typedef struct {
    SVECTOR mid;
    long pad8[2];
    SVECTOR pts[2][16];
    long otz, p, flag;
} TuponTornadoPad;

/* A chunk thrown up by the tornado: which of three models, rising at vel.vy, tumbling; 15 frames. */
typedef struct {
    short state, frame; /* state: the model */
    SVECTOR pos;
    SVECTOR vel;
    unsigned char rot[4]; /* in 16ths */
    short scale;
    unsigned short uv; /* where in the texture: the stage under it */
} TuponChunk;

long RotAverage4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                 long *p, long *flag);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
MATRIX *RotMatrixY(long r, MATRIX *m);

extern BattleNode D_80153CF8; /* a node of BATTLE.X's, hung on the camera */
extern int tupon_tornado_buf; /* the tornado's packets of this frame */
extern TuponTornadoPad *tupon_tornado_pad;
extern SVECTOR tupon_wobble; /* the bottom ring's wobble, wandering */
extern SVECTOR tupon_wobble_turn; /* the angles it wanders by (their sines steer it) */
extern TuponPad *tupon_tornado_work;
extern BattleDraw tupon_chunk_draw_rec; /* a chunk */
extern void *tupon_chunk_models[3]; /* the chunks' models */
extern TuponPad *tupon_chunk_pad;
extern BattleDraw tupon_spinner_draw; /* the spinning model */
extern MATRIX tupon_spinner_matrix; /* its place */
extern MATRIX *tupon_spinner_scratch;
extern TuponPad *tupon_roll_pad;
extern SVECTOR tupon_roll_node_pos; /* the node's place when the roll starts */
extern TuponRing tupon_tornado_rings[16];
extern POLY_FT4 tupon_tornado_quads[15][16][2]; /* the tornado's quads, between rings, two frames' */

void tupon_tornado_move(int height, int radius, int len, int phase);
void tupon_tornado_draw(int angle, int grey);

void tupon_tornado_init(void);

/* Sets up the tornado's quads (the texture's two halves as two bands up its height) and its rings in a column. */
#ifdef NON_MATCHING
/* Registers: the game divides the first v's (k << 12) into another register and schedules the loop's start earlier
 * (a dozen forms tried). */
void tupon_tornado_init(void)
{
    POLY_FT4 *p;
    int i, j, k, b, ubase, clut;
    unsigned char v0, v1, u0, u1;

    for (i = 0; i < 15; i++) {
        if (i < 8) {
            k = i;
            ubase = 0;
            clut = 0x3FB0;
        } else {
            k = i - 8;
            ubase = 0x40;
            clut = 0x3F70;
        }
        v1 = -4 - (((k << 12) / 8) * 125 >> 12);
        v0 = -4 - ((((k + 1) << 12) / 8) * 125 >> 12);
        for (j = 0; j < 16; j++) {
            k = j % 8;
            if (k < 4) {
                u0 = ubase + k * 16;
                u1 = u0 | 15;
            } else {
                k = 8 - k;
                u0 = ubase + (k * 16 - 1);
                u1 = u0 - 15;
            }
            for (b = 0; b < 2; b++) {
                p = &tupon_tornado_quads[i][j][b];
                p->tag = 0x09000000;
                *(unsigned int *)&p->r0 = 0x2E808080;
                p->u0 = p->u2 = u0;
                p->u1 = p->u3 = u1;
                p->v0 = p->v1 = v0;
                p->v2 = p->v3 = v1;
                p->clut = clut;
                p->tpage = 0xAF;
            }
        }
    }
    for (i = 0; i < 16; i++) {
        tupon_tornado_rings[i].pos.vx = 0;
        tupon_tornado_rings[i].pos.vy = i * 1000 / 15;
        tupon_tornado_rings[i].pos.vz = 7000;
        tupon_tornado_rings[i].radius = 1000;
    }
}
#else
INCLUDE_ASM("asm/magic/tupon/nonmatchings/tupon", tupon_tornado_init);
#endif

/* Draws the tornado: each ring's 16 points round its middle (turned by angle, a ring 0x40 more than the one above),
 * a quad between each two of a ring and the one below. */
void tupon_tornado_draw(int angle, int grey)
{
    int rgbc, row, i, j, a, r, b, k;
    POLY_FT4 *p;

    SetRotMatrix(&tupon_view);
    SetTransMatrix(&tupon_view);
    rgbc = grey | grey << 8 | grey << 16 | 0x2E000000;
    row = 0;
    tupon_tornado_pad->mid = tupon_tornado_rings[0].pos;
    r = tupon_tornado_rings[0].radius;
    for (k = 0, b = angle; k < 16; b += 0x100, k++) {
        tupon_tornado_pad->pts[row][k].vx = tupon_tornado_pad->mid.vx + (r * rsin(b) >> 12);
        tupon_tornado_pad->pts[row][k].vy = tupon_tornado_pad->mid.vy;
        tupon_tornado_pad->pts[row][k].vz = tupon_tornado_pad->mid.vz + (r * rcos(b) >> 12);
    }
    for (i = 1; i < 16; i++) {
        row ^= 1;
        angle -= 0x40;
        tupon_tornado_pad->mid = tupon_tornado_rings[i].pos;
        r = tupon_tornado_rings[i].radius;
        for (j = 0, a = angle; j < 16; a += 0x100, j++) {
            tupon_tornado_pad->pts[row][j].vx = tupon_tornado_pad->mid.vx + (r * rsin(a) >> 12);
            tupon_tornado_pad->pts[row][j].vy = tupon_tornado_pad->mid.vy;
            tupon_tornado_pad->pts[row][j].vz = tupon_tornado_pad->mid.vz + (r * rcos(a) >> 12);
        }
        for (j = 0; j < 16; j++) {
            p = &tupon_tornado_quads[i - 1][j][tupon_tornado_buf];
            tupon_tornado_pad->otz = RotAverage4(&tupon_tornado_pad->pts[row][j], &tupon_tornado_pad->pts[row][(j + 1) % 16],
                                          &tupon_tornado_pad->pts[row ^ 1][j], &tupon_tornado_pad->pts[row ^ 1][(j + 1) % 16],
                                          (long *)&p->x0, (long *)&p->x1, (long *)&p->x2, (long *)&p->x3,
                                          &tupon_tornado_pad->p, &tupon_tornado_pad->flag);
            if (!(tupon_tornado_pad->flag & 0x60000)) {
                *(unsigned int *)&p->r0 = rgbc;
                AddPrim(&D_801517C0->ot[tupon_tornado_pad->otz >> 2], p);
            }
        }
    }
    tupon_tornado_buf ^= 1;
}

/* Moves the rings, top down: each takes the wobble of the one under it, the bottom's wanders at random and its place
 * drifts; a ring stands len out along its wobble and height up the column, its radius narrowing to the bottom. */
void tupon_tornado_move(int height, int radius, int len, int phase)
{
    int i, f, s, k;

    for (i = 15; i >= 0; i--) {
        f = (i << 12) / 15;
        if (i > 0) {
            tupon_tornado_rings[i].turn.vx = tupon_tornado_rings[i - 1].turn.vx + (rand() % 32 - 16);
            tupon_tornado_rings[i].turn.vy = tupon_tornado_rings[i - 1].turn.vy + (rand() % 32 - 16);
            tupon_tornado_rings[i].turn.vz = tupon_tornado_rings[i - 1].turn.vz + (rand() % 32 - 16);
        } else {
            tupon_tornado_rings[i].turn.vx = tupon_wobble.vx;
            tupon_tornado_rings[i].turn.vy = tupon_wobble.vy;
            tupon_tornado_rings[i].turn.vz = tupon_wobble.vz;
            tupon_wobble_turn.vx = tupon_wobble_turn.vx + (rand() % 256 - 128);
            tupon_wobble_turn.vy = tupon_wobble_turn.vy + (rand() % 256 - 128);
            tupon_wobble_turn.vz = tupon_wobble_turn.vz + (rand() % 256 - 128);
            tupon_wobble.vx += rsin(tupon_wobble_turn.vx) * 512 >> 12;
            tupon_wobble.vy += rsin(tupon_wobble_turn.vy) * 512 >> 12;
            tupon_wobble.vz += rsin(tupon_wobble_turn.vz) * 512 >> 12;
        }
        tupon_tornado_work->v.vx = (unsigned int)rsin(tupon_tornado_rings[i].turn.vx) >> 3;
        tupon_tornado_work->v.vy = (unsigned int)rsin(tupon_tornado_rings[i].turn.vy) >> 3;
        tupon_tornado_work->v.vz = (unsigned int)rsin(tupon_tornado_rings[i].turn.vz) >> 3;
        RotMatrixYXZ(&tupon_tornado_work->v, &tupon_tornado_work->m);
        tupon_tornado_work->v.vx = len * ((f * 7 * 512 >> 12) + 0x200) >> 12;
        tupon_tornado_work->v.vy = 0;
        tupon_tornado_work->v.vz = 0;
        ApplyMatrixSV(&tupon_tornado_work->m, &tupon_tornado_work->v, &tupon_tornado_work->v);
        tupon_tornado_rings[i].pos.vx = tupon_tornado_work->v.vx;
        tupon_tornado_rings[i].pos.vy = -(height * f >> 12) + (tupon_tornado_work->v.vy >> 4);
        tupon_tornado_rings[i].pos.vz = tupon_tornado_work->v.vz + 7000;
        s = rsin((f * 2048 >> 12) + phase);
        for (k = 0; k < 1; k++)
            s = rsin(s / 4);
        tupon_tornado_rings[i].radius = radius * (0x1000 - (s * 2048 >> 12)) >> 12;
    }
}

/* The tornado: grows over 50 frames (fading in over 10), whirls 120, fades over 15. */
void tupon_tornado_task(void)
{
    TuponBit *t = (TuponBit *)&D_80162978[D_8015169C];
    int grey, f, k, s, i, height, radius, len, phase;

    if (!t->frame && !D_80062D98)
        tupon_tornado_init();
    if (t->frame < 10)
        grey = (t->frame << 7) / 10;
    else
        grey = 0x80;
    if (!D_80062D98) {
        f = t->frame;
        if (f < 50) {
            k = (f << 12) / 50;
            height = (k * 19000 >> 12) + 1000;
            radius = (k * 3000 >> 12) + 1000;
            len = (k * 900 >> 12) + 100;
            s = 0x1000 - k;
            for (i = 0; i < 1; i++)
                s = rsin(s / 4);
            s = 0x1000 - s;
            phase = (-((s << 12) >> 1) >> 12) + 0x800;
        } else if ((f -= 50) < 120) {
            height = 20000;
            radius = 4000;
            len = 1000;
            phase = 0;
        } else if ((f -= 120) < 15) {
            height = 20000;
            radius = 4000;
            len = 1000;
            phase = 0;
            k = (f << 12) / 15;
            grey = (-(k << 7) >> 12) + 0x80;
        } else {
            t->state = -1;
            return;
        }
        tupon_tornado_move(height, radius, len, phase);
    }
    tupon_tornado_draw(t->frame << 7, grey);
    if (!D_80062D98)
        t->frame++;
}

/* Draws the stage, flattened and seen from straight above, into the texture. */
void tupon_render_texture(void)
{
    MATRIX m;

    tupon_flatten.m[0][0] = tupon_flatten.m[2][2] = tupon_frame.m[0][0];
    if (tupon_turn.vy)
        tupon_flatten.t[2] = tupon_frame.t[2];
    else
        tupon_flatten.t[2] = -tupon_frame.t[2];
    CompMatrix(&tupon_top_view, &tupon_flatten, &m);
    tupon_draw_texture(&m, &tupon_texture_rect);
}

/* Draws chunk model k under m at uv. */
void tupon_chunk_draw(MATRIX *m, int k, unsigned short uv)
{
    tupon_chunk_draw_rec.model = tupon_chunk_models[k];
    tupon_chunk_draw_rec.uv = uv;
    SetRotMatrix(m);
    SetTransMatrix(m);
    D_80163C74 = battle_draw_part(&tupon_chunk_draw_rec, D_801517C0->ot, 12, D_80163C74);
}

void tupon_chunk_task(void)
{
    TuponChunk *t = (TuponChunk *)&D_80162978[D_8015169C];

    tupon_chunk_pad->v.vx = t->rot[0] << 4;
    tupon_chunk_pad->v.vy = t->rot[1] << 4;
    tupon_chunk_pad->v.vz = t->rot[2] << 4;
    RotMatrixYXZ(&tupon_chunk_pad->v, &tupon_chunk_pad->m);
    tupon_chunk_pad->m.t[0] = t->pos.vx;
    tupon_chunk_pad->m.t[1] = t->pos.vy;
    tupon_chunk_pad->m.t[2] = t->pos.vz;
    tupon_chunk_pad->w.vx = tupon_chunk_pad->w.vy = tupon_chunk_pad->w.vz = t->scale;
    ScaleMatrix(&tupon_chunk_pad->m, &tupon_chunk_pad->w);
    CompMatrix(&tupon_view, &tupon_chunk_pad->m, &tupon_chunk_pad->m);
    tupon_chunk_draw(&tupon_chunk_pad->m, t->state, t->uv);
    if (D_80062D98)
        return;
    if (++t->frame >= 15) {
        t->state = -1;
        return;
    }
    t->pos.vy += t->vel.vy;
    t->rot[0]++;
    t->rot[1] += 16;
    t->rot[2] += 32;
}

/* Throws up two chunks a frame for 50 frames, at random 1000-5000 out round the tornado's foot, textured from the
 * stage under them. */
void tupon_chunks_task(void)
{
    TuponBit *t = (TuponBit *)&D_80162978[D_8015169C];
    TuponChunk *s;
    int i, a, r, x, z;

    if (D_80062D98)
        return;
    for (i = 0; i < 2; i++) {
        s = (TuponChunk *)&D_80162978[battle_task_start(tupon_chunk_task)];
        s->state = rand() % 3;
        a = rand() & 0xFFF;
        r = rand() % 4000 + 1000;
        x = r * rsin(a) >> 12;
        z = r * rcos(a) >> 12;
        s->pos.vx = x;
        s->pos.vy = 0;
        s->pos.vz = z + 7000;
        s->vel.vy = -(rand() % 200 + 400);
        *(unsigned int *)s->rot = rand() & 0xFFFFFF;
        s->scale = rand() % 384 + 128;
        s->uv = (unsigned char)((x + 5000) / 250 + 20) | (unsigned char)((z + 5000) / 250 + 20) << 8;
    }
    if (++t->frame >= 50)
        t->state = -1;
}

/* The spinning model: 120 frames. */
void tupon_spinner_task(void)
{
    TuponBit *t = (TuponBit *)&D_80162978[D_8015169C];

    CompMatrix(&tupon_view, &tupon_spinner_matrix, tupon_spinner_scratch);
    SetRotMatrix(tupon_spinner_scratch);
    SetTransMatrix(tupon_spinner_scratch);
    D_80163C74 = battle_draw_part(&tupon_spinner_draw, &D_801517C0->ot[4095], 0, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= 120) {
        t->state = -1;
        return;
    }
    RotMatrixY(16, &tupon_spinner_matrix);
}

void tupon_roll_task(void);

/* Rolls the camera: tips it over 10 frames, shakes 10, holds 100, then rights it; the eye and the point it looks at
 * (and the node hung on the camera) turned with it. */
#ifdef NON_MATCHING
/* Registers: the game swaps the tip's k and loop counter, keeps the shake's rot.vx address in a1 and tupon_roll_node_pos's in a0
 * (a dozen forms tried). */
void tupon_roll_task(void)
{
    TuponBit *t = (TuponBit *)&D_80162978[D_8015169C];
    int f, k, s, i, d;

    if (!D_80062D98) {
        if (!t->frame)
            tupon_roll_node_pos = D_80153CF8.pos;
        f = t->frame;
        if (f < 10) {
            k = ((f + 1) << 12) / 10;
            s = 0x1000 - k;
            for (i = 0; i < 2; i++)
                s = rsin(s / 4);
            s = 0x1000 - s;
            D_800FA63C.rot.vx = (unsigned int)(k * 3 + s * 5) >> 4;
        } else if ((f -= 10) < 10) {
            k = 0xFFB - (f << 12) / 15;
            d = k * 32 >> 12;
            if (f & 1)
                D_800FA63C.rot.vx = d + 0x800;
            else
                D_800FA63C.rot.vx = -d + 0x800;
        } else if ((f -= 10) < 100) {
            D_800FA63C.rot.vx = 0x800;
        } else {
            D_800FA63C.rot.vx = 0;
            t->state = -1;
        }
    }
    if (D_80153CF8.parent == &D_800FA63C.m) {
        D_80153CF8.rot.vx = tupon_roll_pad->v.vx = -D_800FA63C.rot.vx;
        tupon_roll_pad->v.vy = tupon_roll_pad->v.vz = 0;
        RotMatrixYXZ(&tupon_roll_pad->v, &tupon_roll_pad->m);
        SetRotMatrix(&tupon_roll_pad->m);
        tupon_roll_pad->v.vx = tupon_roll_node_pos.vx - D_801031E8.x;
        tupon_roll_pad->v.vy = tupon_roll_node_pos.vy - D_801031E8.y;
        tupon_roll_pad->v.vz = tupon_roll_node_pos.vz - D_801031E8.z;
        ApplyRotMatrix(&tupon_roll_pad->v, &tupon_roll_pad->w);
        D_80153CF8.pos.vx = D_801031E8.x + tupon_roll_pad->w.vx;
        D_80153CF8.pos.vy = D_801031E8.y + tupon_roll_pad->w.vy;
        D_80153CF8.pos.vz = D_801031E8.z + tupon_roll_pad->w.vz;
    }
    RotMatrixYXZ(&D_800FA63C.rot, &tupon_roll_pad->m);
    SetRotMatrix(&tupon_roll_pad->m);
    ApplyRotMatrix((SVECTOR *)&D_801031E8, &tupon_roll_pad->w);
    D_801031E8.x = tupon_roll_pad->w.vx;
    D_801031E8.y = tupon_roll_pad->w.vy;
    D_801031E8.z = tupon_roll_pad->w.vz;
    ApplyRotMatrix((SVECTOR *)&D_80158D00, &tupon_roll_pad->w);
    D_80158D00.x = tupon_roll_pad->w.vx;
    D_80158D00.y = tupon_roll_pad->w.vy;
    D_80158D00.z = tupon_roll_pad->w.vz;
    if (!D_80062D98)
        t->frame++;
}
#else
INCLUDE_ASM("asm/magic/tupon/nonmatchings/tupon", tupon_roll_task);
#endif

/* A record of the pool as the rocks and their dust use it. A rock is one of three morphing shapes, turning by its
 * turn bytes, textured with the patch of the stage it came out of (uv). */
typedef struct {
    short state; /* a rock's morph key */
    short frame;
    SVECTOR pos;
    short padC;
    short speed; /* down */
    short pad10[2];
    unsigned char turn[4];
    short scale;
    unsigned short uv;
} TuponRock;

/* A target's task: thrown up and falling back. */
typedef struct {
    short state; /* the target */
    short frame;
    short pad4[5];
    short speed; /* down */
} TuponTarget;

/* What RotTransPers hands back, on the scratchpad. */
typedef struct {
    long otz, p, flag;
} TuponPers;

/* A spray dot's packet (a POLY_FT4 of one texel, its corners as words). */
typedef struct {
    unsigned int tag, rgbc;
    unsigned int xy0;
    unsigned short uv0, clut;
    unsigned int xy1;
    unsigned short uv1, tpage;
    unsigned int xy2;
    unsigned short uv2, pad1E;
    unsigned int xy3;
    unsigned short uv3, pad26;
} TuponDot;

MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void battle_add_draw_mode(void *ot, unsigned short tpage);
int battle_anim_step(BattleNode *bone, int pos, short count, unsigned char *anim);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
long RotTransPers4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                   long *p, long *flag);
void DpqColor(CVECTOR *v0, long p, CVECTOR *v1);
void func_80044244(unsigned int *ot, int n); /* ClearOTagR */
void AddPrims(void *ot, void *head, void *tail);

extern unsigned char tupon_dust_book[]; /* the dust's flipbook: [0] its frames */
extern unsigned char tupon_summon_anim[]; /* the summon's animation */
extern TuponSprites tupon_dust_sprites, tupon_target_dust_sprites; /* the dust, the target's dust */
extern TuponRockPad *tupon_boulder_pad;
extern int tupon_hole_count; /* the holes made */
extern long *tupon_hole_pers; /* the holes' RotTransPers4 p and flag, on the scratchpad */
extern TuponPers *tupon_dot_pers;
extern BattleDraw tupon_summon_part_draw; /* a part of the summon, drawn into the texture */
extern int tupon_summon_ot_which; /* which of the summon's two OTs */
extern MATRIX *tupon_summon_scratch;
extern SVECTOR tupon_summon_turn; /* the summon's turn */
extern int tupon_summon_anim_pos; /* the summon's animation position */
extern SVECTOR tupon_summon_path[3]; /* where the summon starts, stops and ends */
extern TILE tupon_white_tiles[2]; /* the white flash, a packet a frame */
extern CVECTOR tupon_white_colour; /* the flash's colour, before the fade */
extern int tupon_white_which; /* which packet */
extern SVECTOR tupon_holes[][6]; /* the holes, six corners each */

/* The dust a rock throws up as it breaks out of the ground. */
int tupon_boulder_dust(TuponRock *b)
{
    tupon_place_scaled(&b->pos, b->scale, -1000);
    tupon_dust_sprites.frame = b->frame;
    D_80163C74 = battle_draw_sprite_set(&tupon_dust_sprites, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++b->frame >= tupon_dust_book[0])
        b->state = -1;
}

/* The dust round a target as it's thrown up. */
int tupon_target_dust(TuponRock *b)
{
    battle_place_scaled(&b->pos, b->scale, -1000);
    tupon_target_dust_sprites.frame = b->frame;
    D_80163C74 = battle_draw_sprite_set(&tupon_target_dust_sprites, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++b->frame >= tupon_dust_book[0])
        b->state = -1;
}

/* A rock: shoots up out of its hole, slowing and tumbling; at 20000 up it throws dust and drops back once, then
 * ends. */
void tupon_boulder(TuponRock *b)
{
    TuponRock *d;

    tupon_boulder_pad->rot.vx = b->turn[0] << 4;
    tupon_boulder_pad->rot.vy = b->turn[1] << 4;
    tupon_boulder_pad->rot.vz = b->turn[2] << 4;
    RotMatrixYXZ(&tupon_boulder_pad->rot, &tupon_boulder_pad->m);
    tupon_boulder_pad->m.t[0] = b->pos.vx;
    tupon_boulder_pad->m.t[1] = b->pos.vy;
    tupon_boulder_pad->m.t[2] = b->pos.vz;
    tupon_boulder_pad->scale.vx = tupon_boulder_pad->scale.vy = tupon_boulder_pad->scale.vz = b->scale;
    ScaleMatrix(&tupon_boulder_pad->m, &tupon_boulder_pad->scale);
    CompMatrix(&tupon_view, &tupon_boulder_pad->m, &tupon_boulder_pad->m);
    tupon_chunk_draw(&tupon_boulder_pad->m, b->state, b->uv);
    if (D_80062D98)
        return;
    b->pos.vy += b->speed;
    if (b->pos.vy < -19999) {
        d = (TuponRock *)tupon_pool_add((void (*)(TuponBit *))tupon_boulder_dust);
        if (d) {
            d->pos.vx = b->pos.vx;
            d->pos.vy = -20000;
            d->pos.vz = b->pos.vz;
            d->scale = rand() % 20480 + 0x3000;
        }
        if (++b->frame == 1) {
            b->pos.vy = -20000;
            b->speed = rand() % 200 + 100;
        } else
            b->state = -1;
    } else {
        b->speed = (b->speed * 31 >> 5) - 50;
        b->turn[0] += 1;
        b->turn[1] += 8;
        b->turn[2] += 16;
    }
}

/* The holes the rocks left: each a black hexagon on the ground, two quads at the back of the OT; 45 frames. */
void tupon_holes_task(void)
{
    TuponTask *t = (TuponTask *)&D_80162978[D_8015169C];
    POLY_F4 *p = D_80163C74;
    int i;

    SetRotMatrix(&tupon_view);
    SetTransMatrix(&tupon_view);
    for (i = 0; i < tupon_hole_count; i++) {
        RotTransPers4(&tupon_holes[i][1], &tupon_holes[i][2], &tupon_holes[i][0], &tupon_holes[i][3], (long *)&p->x0,
                      (long *)&p->x1, (long *)&p->x2, (long *)&p->x3, &tupon_hole_pers[0], &tupon_hole_pers[1]);
        if (!(tupon_hole_pers[1] & 0x60000)) {
            *(unsigned int *)&p->tag = 0x05000000;
            *(unsigned int *)&p->r0 = 0x28000000;
            AddPrim(&D_801517C0->ot[0xFFF], p);
            p++;
        }
        RotTransPers4(&tupon_holes[i][0], &tupon_holes[i][3], &tupon_holes[i][5], &tupon_holes[i][4], (long *)&p->x0,
                      (long *)&p->x1, (long *)&p->x2, (long *)&p->x3, &tupon_hole_pers[0], &tupon_hole_pers[1]);
        if (!(tupon_hole_pers[1] & 0x60000)) {
            *(unsigned int *)&p->tag = 0x05000000;
            *(unsigned int *)&p->r0 = 0x28000000;
            AddPrim(&D_801517C0->ot[0xFFF], p);
            p++;
        }
    }
    D_80163C74 = p;
    if (D_80062D98)
        return;
    if (++t->frame >= 45)
        t->state = -1;
}

/* A dot of the target's spray: a texel of the stage's texture, falling faster and faster until 20000 down. */
void tupon_spray_dot(TuponRock *b)
{
    TuponDot *p = D_80163C74;
    unsigned int rgbc = 0x2C808080;

    tupon_dot_pers->otz = RotTransPers(&b->pos, (long *)&p->xy0, &tupon_dot_pers->p, &tupon_dot_pers->flag);
    if (!(tupon_dot_pers->flag & 0x60000)) {
        p->tag = 0x09000000;
        p->rgbc = rgbc;
        p->xy1 = p->xy0 + 1;
        p->xy2 = p->xy0 + 0x10000;
        p->xy3 = p->xy0 + 0x10001;
        p->uv0 = b->uv;
        p->uv1 = b->uv + 1;
        p->uv2 = b->uv + 0x100;
        p->uv3 = b->uv + 1;
        p->tpage = 0x12E;
        AddPrim(&D_801517C0->ot[tupon_dot_pers->otz >> 2], p);
        D_80163C74 = p + 1;
    }
    if (D_80062D98)
        return;
    b->frame++;
    b->pos.vy += b->speed;
    if (b->pos.vy < -19999)
        b->state = -1;
    else
        b->speed = (b->speed * 15 >> 4) - 50;
}

/* Breaks five rocks a frame out of the ground within 3000-10000 of the middle, each leaving a hexagonal hole; 50
 * frames. */
void tupon_eruption_task(void)
{
    TuponTask *t = (TuponTask *)&D_80162978[D_8015169C];
    TuponRock *b;
    int i, j, a, r, x, z, ang;

    if (D_80062D98)
        return;
    for (i = 0; i < 5; i++) {
        b = (TuponRock *)tupon_pool_add((void (*)(TuponBit *))tupon_boulder);
        b->state = rand() % 3;
        a = rand() & 0xFFF;
        r = rand() % 7000 + 3000;
        x = r * rsin(a) >> 12;
        z = r * rcos(a) >> 12;
        b->pos.vx = x;
        b->pos.vy = 0;
        b->speed = 0;
        b->pos.vz = z + 7000;
        *(unsigned int *)b->turn = rand() & 0xFFFFFF;
        b->scale = rand() % 1536 + 256;
        b->uv = (unsigned char)((x + 10000) / 250) | (unsigned char)((z + 10000) / 250) << 8;
        r = b->scale * 625 >> 9;
        for (j = 0; j < 6; j++) {
            a = j * 0x2AA + rand() % 512;
            tupon_holes[tupon_hole_count][j].vx = (r * rsin(a) >> 12) + x;
            tupon_holes[tupon_hole_count][j].vy = 0;
            tupon_holes[tupon_hole_count][j].vz = (r * rcos(a) >> 12) + z + 7000;
        }
        tupon_hole_count++;
    }
    if (++t->frame >= 50)
        t->state = -1;
}

/* A target thrown up, faster and faster; at 20000 up a ring of dust, then it drops back down, and the second time
 * it's hit. */
void tupon_target_task(void)
{
    TuponTarget *t = (TuponTarget *)&D_80162978[D_8015169C];
    BattleModel *m;
    TuponRock *b;
    int i, a, ang;

    if (D_80062D98)
        return;
    t->speed -= 50;
    m = &D_801518E4[t->state];
    m->node.pos.vy += t->speed;
    if (m->node.pos.vy - m->size < -19999) {
        m->node.pos.vy = m->size - 20000;
        for (i = 0, ang = 0; i < 5; i++, ang += 0x333) {
            b = (TuponRock *)tupon_pool_add((void (*)(TuponBit *))tupon_target_dust);
            a = ang + rand() % 819;
            b->pos.vx = m->node.pos.vx + (m->size * rsin(a) >> 12);
            b->pos.vy = -20000;
            b->pos.vz = m->node.pos.vz + (m->size * rcos(a) >> 12);
            b->scale = rand() % 20480 + 0x3000;
        }
        if (!t->frame) {
            t->speed = rand() % 200 + 200;
            t->frame++;
        } else {
            battle_queue_target_hit(t->state);
            t->state = -1;
        }
    }
}

void tupon_target(int target, int arg)
{
    TuponTarget *t = (TuponTarget *)&D_80162978[battle_task_start(tupon_target_task)];

    t->state = target;
    t->speed = 0;
}

/* The summon fades in from white at 3000 up, its parts semi-transparent for 15 frames, fogged out from frame 5. */
void tupon_summon_fade_task(void)
{
    TuponTask *t = (TuponTask *)&D_80162978[D_8015169C];
    int f, i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        t->frame++;
        return;
    }
    f = t->frame;
    if (f == 1) {
        D_801518E4[3].node.pos.vy = -3000;
        D_801518E4[3].x14 = 0x1000;
        D_801518E4[3].far[0] = D_801518E4[3].far[1] = D_801518E4[3].far[2] = 0;
        D_801518E4[3].scale = 0xC00;
        for (i = 0; i < D_801518E4[3].bone_count; i++)
            D_801518E4[3].part_flags[i] |= 8;
    }
    if (f >= 5)
        D_801518E4[3].x14 = 0x1000 - ((f - 5) << 12) / 10;
    if (++t->frame >= 15) {
        for (i = 0; i < D_801518E4[3].bone_count; i++)
            D_801518E4[3].part_flags[i] &= ~8;
        t->state = -1;
    }
}

/* Poses the summon's skeleton and draws it into its own OT (the TIM's room, two in turn), added to the frame's. */
void tupon_summon_draw(void)
{
    BattleModel *m = &D_801518E4[3];
    unsigned int *ot = (unsigned int *)(tupon_tim + (tupon_summon_ot_which << 14));
    int i;

    func_80044244(ot, 0x1000);
    for (i = 0; i < m->bone_count; i++) {
        RotMatrixYXZ(&m->bones[i].rot, tupon_summon_scratch);
        tupon_summon_scratch->t[0] = m->bones[i].pos.vx;
        tupon_summon_scratch->t[1] = m->bones[i].pos.vy;
        tupon_summon_scratch->t[2] = m->bones[i].pos.vz;
        CompMatrix(m->bones[i].parent, tupon_summon_scratch, &m->bones[i].m);
        SetRotMatrix(&m->bones[i].m);
        SetTransMatrix(&m->bones[i].m);
        if ((tupon_summon_part_draw.model = m->parts[i]))
            D_80163C74 = battle_draw_part(&tupon_summon_part_draw, ot, 12, D_80163C74);
    }
    AddPrims(&D_801517C0->tail[5], &ot[0xFFF], ot);
    tupon_summon_ot_which ^= 1;
}

/* The summon: eases from its start to where it stops over 10 frames, holds 10, eases on to its end over 10;
 * animated and drawn each frame. */
void tupon_summon_task(void)
{
    TuponTask *t = (TuponTask *)&D_80162978[D_8015169C];
    BattleModel *m = &D_801518E4[3];
    int f, s, k;

    if (!t->frame)
        RotMatrixYXZ(&tupon_summon_turn, &m->node.m);
    f = t->frame;
    if (f < 10) {
        s = (f << 12) / 10;
        for (k = 0; k < 1; k++)
            s = rsin(s / 4);
        m->node.m.t[0] = tupon_summon_path[0].vx + ((tupon_summon_path[1].vx - tupon_summon_path[0].vx) * s >> 12);
        m->node.m.t[1] = tupon_summon_path[0].vy + ((tupon_summon_path[1].vy - tupon_summon_path[0].vy) * s >> 12);
        m->node.m.t[2] = tupon_summon_path[0].vz + ((tupon_summon_path[1].vz - tupon_summon_path[0].vz) * s >> 12);
    } else if ((f -= 10) < 10) {
    } else if ((f -= 10) < 10) {
        s = (f << 12) / 10;
        s = 0x1000 - s;
        for (k = 0; k < 1; k++)
            s = rsin(s / 4);
        s = 0x1000 - s;
        m->node.m.t[0] = tupon_summon_path[1].vx + ((tupon_summon_path[2].vx - tupon_summon_path[1].vx) * s >> 12);
        m->node.m.t[1] = tupon_summon_path[1].vy + ((tupon_summon_path[2].vy - tupon_summon_path[1].vy) * s >> 12);
        m->node.m.t[2] = tupon_summon_path[1].vz + ((tupon_summon_path[2].vz - tupon_summon_path[1].vz) * s >> 12);
    } else {
        t->state = -1;
        return;
    }
    tupon_summon_draw();
    if (D_80062D98)
        return;
    t->frame++;
    tupon_summon_anim_pos = battle_anim_step(m->bones, tupon_summon_anim_pos, m->bone_count, tupon_summon_anim);
}

/* A white flash fading over 20 frames; then the stage's fog is let be. */
void tupon_white_task(void)
{
    TuponTask *t = (TuponTask *)&D_80162978[D_8015169C];
    int fade;

    if (t->frame < 20) {
        fade = (t->frame << 12) / 20;
        SetFarColor(0xFF, 0xFF, 0xFF);
        DpqColor(&tupon_white_colour, fade, (CVECTOR *)&tupon_white_tiles[tupon_white_which].r0);
        battle_add_draw_mode(&D_801517C0->tail[13], 0x20);
        AddPrim(&D_801517C0->tail[13], &tupon_white_tiles[tupon_white_which]);
        battle_add_draw_mode(&D_801517C0->tail[13], 0x40);
        tupon_white_which ^= 1;
    } else {
        t->state = -1;
        D_800F8380 |= 4;
        goto end;
    }
    if (!D_80062D98)
        t->frame++;
end:;
}

/* A flash: fade in for 4 frames, then out. */
void tupon_blink_task(void)
{
    TuponTask *t = (TuponTask *)&D_80162978[D_8015169C];

    if (D_80062D98)
        return;
    if (!t->frame)
        tupon_fade_in(4);
    else if (t->frame == 4) {
        tupon_fade_out(4);
        t->state = -1;
    }
    t->frame++;
}

BattleHitRequest *battle_new_hit_request(int kind);
void battle_ease_start(int to, int n);
void battle_wait_flag(void);

extern short D_800F5B74; /* the stage's fog */
extern SVECTOR tupon_flash_from, tupon_flash_to; /* the flash's two places */

/* The timeline: the stage's colours cycling, the rocks and rings, the summon rising out of the flash; the sparks, the
 * tornado and the chunks it throws up; the camera's roll, the spinner, the rocks out of their holes and the targets
 * thrown up; the targets put back down and hit, the stage back on. */
void tupon_timeline_task(void)
{
    TuponTask *t = (TuponTask *)&D_80162978[D_8015169C];
    TuponTask *p;
    BattleHitRequest *r;
    int f, i;

    CompMatrix(&D_800FA63C.m, &tupon_frame, &tupon_view);
    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 5) {
        if (!f) {
            battle_task_start(tupon_colour_task);
            battle_ease_start(0x1000, 5);
        }
    } else if ((f -= 5) < 50) {
        if (!f) {
            battle_task_start(tupon_rocks_task);
            battle_task_start(tupon_rings_task);
            r = battle_new_hit_request(7);
            r->x10 = 3;
            r->dest = tupon_tim;
            battle_sound(0x22, 0x40, 0x21A, 0x21B, 0x21C);
        }
    } else if ((f -= 50) < 10) {
    } else if ((f -= 10) < 10) {
        if (f == 9) {
            r = battle_new_hit_request(1);
            r->x4 = 0;
            *(short *)&r->x6 = -20000; /* battlex.h has x6 unsigned; it's signed here */
            r->x8 = tupon_frame.t[2];
            r->x10 = tupon_turn.vy + 0x800;
            battle_task_start(tupon_summon_fade_task);
        }
    } else if ((f -= 10) < 15) {
        if (!f) {
            p = (TuponTask *)&D_80162978[battle_task_start(tupon_flash_task)];
            p->pos = tupon_flash_from;
            p->v = tupon_flash_to;
        }
    } else if ((f -= 15) < 30) {
    } else if ((f -= 30) < 35) {
        if (!f)
            battle_sound(0x22, 0x40, 0x21D, 0x21E, 0x21F);
        if (f == 34)
            tupon_render_texture();
    } else if ((f -= 35) < 15) {
        if (!f)
            battle_task_start(tupon_sparks_task);
    } else if ((f -= 15) < 30) {
        if (!f) {
            p = (TuponTask *)&D_80162978[battle_task_start(tupon_tornado_task)];
            p->pos.vx = rand() & 0xFFF;
            p->pos.vy = rand() & 0xFFF;
            p->pos.vz = rand() & 0xFFF;
            p->v.vz = 0;
            p->v.vy = 0;
            p->v.vx = 0;
            battle_task_start(tupon_chunks_task);
        }
    } else if ((f -= 30) < 20) {
    } else if ((f -= 20) < 30) {
    } else if ((f -= 30) < 35) {
        if (f == 34) {
            battle_wait_flag();
            battle_queue_tim(tupon_tim, 0, 0, 0);
            battle_task_start(tupon_roll_task);
        }
        if (f == 30) {
            battle_task_start(tupon_blink_task);
            battle_sound(0x22, 0x40, 0x220, 0x221, 0x222);
        }
    } else if ((f -= 35) < 25) {
        if (!f)
            battle_task_start(tupon_spinner_task);
        if (f == 23)
            battle_new_hit_request(2);
    } else if ((f -= 25) < 45) {
        if (!f) {
            battle_task_start(tupon_eruption_task);
            battle_task_start(tupon_holes_task);
            battle_task_start(tupon_white_task);
            battle_sound(0x22, 0x40, 0x223, 0x224, 0x225);
        }
        if (f == 10 && D_801517B4)
            battle_each_target(D_801517B4, 0, 2, tupon_target);
    } else if ((f -= 45) < 50) {
        if (f == 25)
            tupon_fade_in(15);
        if (f == 49) {
            for (i = 0; i < 10; i++)
                if (tupon_targets >> i & 1)
                    D_801518E4[i].node.pos.vy = tupon_heights[i];
            D_800F5B74 = 0;
            D_800F8380 &= ~4;
        }
    } else {
        tupon_fade_out(5);
        if (~D_801517B4 & tupon_targets)
            for (i = 0; i < 10; i++)
                if ((~D_801517B4 & tupon_targets) >> i & 1)
                    battle_queue_target_hit(i);
        D_800F8380 = 0;
        t->state = -1;
    }
    t->frame++;
}

/* The summon: its texture queued, the effect's frame 7000 past (or short of) the targets' middle, facing the party;
 * the actors' heights kept, the pool, the camera and the timeline started. The camera script's variable 1 is 15 when
 * a target isn't thrown up. */
void tupon_begin(int targets, int attacker)
{
    SVECTOR mid;
    int i;

    battle_queue_tim(tupon_tim, 0, 0, 0);
    tupon_targets = targets;
    battle_targets_middle(targets, &mid);
    if (mid.vz < D_801518E4[attacker].node.pos.vz) {
        tupon_turn.vy = 0x800;
        tupon_frame.t[2] = mid.vz + 7000;
    } else
        tupon_frame.t[2] = mid.vz - 7000;
    RotMatrixYXZ(&tupon_turn, &tupon_frame);
    for (i = 0; i < 10; i++)
        tupon_heights[i] = D_801518E4[i].node.pos.vy;
    tupon_pool_clear();
    battle_task_start(tupon_pool_task);
    if (~D_801517B4 & tupon_targets)
        tupon_script_vars[1] = 15;
    else
        tupon_script_vars[1] = 0;
    tupon_camera_start(tupon_camera_script, &tupon_frame, attacker);
    battle_task_start(tupon_timeline_task);
    D_800F8380 |= 8;
}
