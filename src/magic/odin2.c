/* MAGIC/ODIN2.BIN, a summon (Odin's second attack: actor 3 rides in and every target is cut in two): two jump tables
 * as read-only data, then 0x801B0040-0x801B53B0, then its TIM, models, flipbooks and two camera scripts to 0x801F1DC0.
 * Set in a frame 5000 beyond the targets' middle from the attacker, one of the two camera scripts running throughout:
 * the stage fades out (a strip of the screen kept); at frame 10 a row of three sprites with one behind it (sounds
 * 0x239-0x23B), at 85 a ring model and a sliding row; from 84 Odin rides in, sparks off six of his bones (sounds
 * 0x23C-0x23E at 145); the stage fades back from 170 and the kept strip goes back over the screen as a grey negative;
 * at 214, 229 and 244 he slashes, each slash leaving 9 fading afterimages of his blade's bone and a fading ribbon, with
 * a flash 9 frames later (sounds 0x247-0x249 each); from 259, 15 frames a target: each that can be cut is drawn into
 * VRAM and its two halves slide apart along the cut (sound 0x1A3), the others are hit; then Odin rides off over his
 * shadow (sounds 0x24A-0x24C). GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* battle_draw_sprite_set's set (battle_scene.c's BattleSpriteSet), its colour a byte at a time. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} Odin2Sprites;

/* libgte's */
typedef struct {
    unsigned char r, g, b, cd;
} CVECTOR;

/* libgpu's */
typedef struct {
    unsigned int tag;
    unsigned int code[2];
} DR_AREA;

typedef struct {
    unsigned int tag;
    unsigned int code[2];
    short sx, sy, dx, dy, w, h;
} DR_MOVE;

/* A task of the file: a sprite at pos, Odin (speed how he falls), a spark (scale). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC;
    short speed;
    short pad10[6];
    short scale;
} Odin2Task;

/* BATTLE.X's BattleHitRequest as this file fills it: a place, signed. */
typedef struct {
    short actor, pad2;
    short x4, x6, x8, padA;
    void *dest;
    short x10, pad12;
} Odin2HitRequest;

/* The camera script's task: its words at pc. */
typedef struct {
    short state, frame;
    short pad4[4];
    short *pc;
    MATRIX *space; /* what the points are placed under, or none */
    short actor; /* word 6's actor 0 */
} Odin2Camera;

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
} Odin2CamPoint;

/* A target being cut: the slot's state is the target; where its picture was taken on the screen (x, y) and its depth. */
typedef struct {
    short actor, frame;
    short x, y, z;
} Odin2Cut;

/* The task that takes the targets in turn: its state the target. */
typedef struct {
    short actor, frame;
} Odin2Cutter;

/* An afterimage of the blade: its age the slot's state, at the matrix it was left at. */
typedef struct {
    short age, frame;
    short pad4[8];
    MATRIX *m;
} Odin2Image;

/* A point of the blade's ribbon: where the blade's base and tip were. */
typedef struct {
    SVECTOR base, tip;
} Odin2Point;

/* A quad of the ribbon, from the point before to its own; its delay the slot's state. */
typedef struct {
    short delay, frame;
    short pad4[10];
    Odin2Point *point;
} Odin2Segment;

/* The ribbon's task: it adds 4 points a frame. Its count is the slot's state: -1 ends it. */
typedef struct {
    short count, frame;
} Odin2Ribbon;

/* The scratchpad's work for the ribbon. */
typedef struct {
    SVECTOR base, tip; /* the last point */
    SVECTOR mid_base, mid_tip; /* between it and the blade now */
    SVECTOR out; /* the ribbon's width there */
    VECTOR now_base, now_tip; /* the blade now */
    MATRIX m; /* the blade's bone, in the camera's frame */
    long flag;
} Odin2Work;

/* The scratchpad's work for a cut: a turn, then the matrix from it. */
typedef struct {
    SVECTOR v;
    MATRIX m;
} Odin2CutPad;

/* The scratchpad's work for Odin: where he is, then his shadow's matrix. */
typedef struct {
    SVECTOR pos;
    short pad8[8];
    MATRIX m;
} Odin2RiderPad;

/* A model part's gouraud polygons (after empty textured lists), as odin2_draw_gouraud_part draws them. */
typedef struct {
    short v[3], pad6;
    unsigned int rgb[3];
} Odin2G3;

typedef struct {
    short v[4];
    unsigned int rgb[4];
} Odin2G4;

/* A model part's textured polygons, as odin2_draw_part draws them. */
typedef struct {
    short v[3];
    unsigned char grey, pad7;
    unsigned int uv0; /* and the CLUT */
    unsigned short uv1, uv2;
} Odin2FT3;

typedef struct {
    short v[4];
    unsigned int uv0;
    unsigned short uv1, uv2, uv3;
    unsigned char grey, pad13;
} Odin2FT4;

void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(Odin2Sprites *set, unsigned int *ot, int shift, void *p);
void battle_ease_start(int to, int n);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
int battle_count_targets(int mask);
void battle_actor_ready(unsigned char actor);
void battle_fade_in(int n);
void battle_fade_out(int n);
void battle_matrix_relative(MATRIX *a, MATRIX *b, MATRIX *out);
BattleHitRequest *battle_new_hit_request(int kind);
void battle_queue_store_image(RECT *rect, void *p);
void battle_queue_load_image(RECT *rect, void *p);
void func_80044244(unsigned int *ot, int n);      /* ClearOTagR */
void func_80044978(DR_AREA *p, RECT *r);          /* SetDrawArea */
void func_800449FC(DR_OFFSET *p, short *ofs);     /* SetDrawOffset */
void func_80044AC0(DR_ENV *p, DRAWENV *env);      /* SetDrawEnv */
void SetDrawMove(DR_MOVE *p); /* this libgpu's: the header and the command only */
void ReadGeomOffset(long *ofx, long *ofy);
void SetGeomOffset(long x, long y);
void AddPrim(void *ot, void *p);
void AddPrims(void *ot, void *head, void *tail);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
long RotAverage4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                 long *p, long *flag);
VECTOR *ApplyRotMatrix(SVECTOR *v0, VECTOR *v1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int VectorNormalS(VECTOR *v0, SVECTOR *v1);
int SquareRoot0(int a);
void DpqColor(CVECTOR *v0, long p, CVECTOR *v1);
int rand(void);
int rsin(int a);

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the stage's far colour */
extern short D_800F5B74; /* and how far it fades */
extern unsigned char D_800F8380; /* 0xF: the stage isn't drawn */
extern BattleVec D_80158D00, D_801031E8; /* the camera's eye and the point it looks at */
extern short D_801517B4; /* the actors still standing, a bit each */

extern unsigned char odin2_tim[]; /* the TIM */
extern unsigned char odin2_spark_book[]; /* the spark's flipbook: [4] its frames */
extern MATRIX odin2_frame; /* the effect's frame: at the attacker, turned toward the targets */
extern SVECTOR odin2_turn; /* and its turn */
extern unsigned char odin2_sections[]; /* the summon's model sections */
extern short odin2_script_a[], odin2_script_b[]; /* the camera's two scripts */
extern MATRIX odin2_scaled; /* odin2_place_scaled's */
extern Odin2Sprites odin2_row_sprites; /* drawn three in a row */
extern int odin2_row_drift; /* the row's drift */
extern Odin2Sprites odin2_back_sprites; /* the sprite behind the row */
extern BattleDraw odin2_ring_draw; /* the ring model */
extern MATRIX odin2_ring_matrix; /* its place */
extern MATRIX *odin2_ring_scratch;
extern Odin2Sprites odin2_slide_sprites; /* the sliding row */
extern MATRIX odin2_slide_matrix; /* its place */
extern int odin2_slide_drift; /* its drift */
extern TILE odin2_clear_tile; /* clears a target's picture */
extern SVECTOR odin2_bone_origin; /* a bone's origin */
extern RECT odin2_picture_area; /* where a target's picture goes in VRAM */
extern int odin2_halves_buffer; /* which of the halves' two packets */
extern Odin2CutPad *odin2_cut_scratch;
extern Odin2Sprites odin2_spark_sprites; /* a spark */
extern short odin2_spark_bones[6]; /* the bones sparks fly from */
extern BattleDraw odin2_image_draw; /* an afterimage of the blade */
extern MATRIX *odin2_image_scratch;
extern CVECTOR odin2_ribbon_rgb; /* the ribbon's colour */
extern SVECTOR odin2_blade_ends[2]; /* the blade's base and tip in its bone */
extern Odin2Work *odin2_ribbon_work;
extern SVECTOR odin2_rider_pos; /* Odin's place in the effect's frame */
extern BattleModel *odin2_rider; /* Odin, actor 3 */
extern MATRIX odin2_shadow_matrix; /* his shadow's place: t[2] follows him */
extern BattleDraw odin2_shadow_draw; /* his shadow */
extern BattleDraw odin2_blade_draw; /* drawn at his blade's bone */
extern int odin2_blade_shown; /* odin2_blade_draw is drawn */
extern int odin2_gallop; /* the gallop's frames */
extern Odin2RiderPad *odin2_rider_scratch;
extern RECT odin2_kept_area; /* the strip of the screen kept */
extern RECT odin2_back_area; /* where it goes back, a strip at a time */
extern Odin2CamPoint odin2_eye, odin2_look; /* the eye, the point the camera looks at */
extern Odin2CamPoint *odin2_cam_point, *odin2_cam_other; /* the one a word drives, the other */
extern unsigned int odin2_picture_ot[4096]; /* a target's picture's ordering table */
extern short odin2_picture_origin[2]; /* its origin */
extern DR_OFFSET odin2_picture_offset;
extern DR_AREA odin2_picture_draw_area;
extern DR_ENV odin2_picture_env;
extern int odin2_cut_slope; /* the cut's slope */
extern int odin2_cut_a, odin2_cut_b; /* how far the halves have slid */
extern int odin2_cut_speed; /* and how fast */
extern unsigned int odin2_cut_rgb, odin2_cut_fade; /* a colour and its fade */
extern SVECTOR odin2_cut_look, odin2_cut_eye; /* the camera on a target being cut: the point it looks at, the eye */
extern MATRIX odin2_image_matrices[9]; /* the afterimages' places */
extern Odin2Point odin2_ribbon_points[36]; /* the ribbon */
extern DR_MOVE odin2_strip_move; /* a strip of the screen copied */
extern MATRIX odin2_view; /* the effect's frame under the camera */
extern int odin2_targets; /* the targets */
extern short odin2_cut_frames; /* their count x 15: the cuts' frames */
extern unsigned short odin2_strip[0x800]; /* the strip of the screen */
extern unsigned char odin2_saved_flags[10]; /* the targets' flags25 while cut */
extern short odin2_script_vars[]; /* the camera script's variables, from 1 */
extern POLY_FT4 odin2_halves[2][2]; /* a cut target's halves, two packets each */
extern short odin2_corners[2][4][2]; /* and their corners */

/* The renderers' GTE steps, as alex.c has them. */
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

void odin2_begin(int targets, int attacker);

unsigned char *odin2_start(int targets, int attacker)
{
    odin2_begin(targets, attacker);
    return odin2_sections;
}

/* The script's next word: below zero, one of the variables. */
int odin2_script_word(short **pc)
{
    int v = *(*pc)++;

    if (v < 0)
        v = odin2_script_vars[-v];
    return v;
}

/* Runs the summon's camera script: the eye and the point it looks at each follow their own words (bit 0x40 picks the
 * eye), each word lasting its frames; with a frame of reference both are placed under it, else taken as they are.
 * Words: 0/8 wait, 1 place, 2 glide, 3 swing about the other point, 4 accelerate, 5 ease (through a quarter sine as
 * many times as it says), 6 hang on an actor's bone, 7 let go. */
void odin2_camera_task(void)
{
    Odin2Camera *t = (Odin2Camera *)&D_80162978[D_8015169C];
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
        odin2_look.actor = odin2_eye.actor = -1;
        odin2_eye.frames = 0;
        odin2_look.frames = 0;
        t->frame = 1;
    }
    while (!odin2_eye.frames || !odin2_look.frames) {
        op = *t->pc++;
        if (op & 0x40) {
            odin2_cam_point = &odin2_eye;
            odin2_cam_other = &odin2_look;
        } else {
            odin2_cam_point = &odin2_look;
            odin2_cam_other = &odin2_eye;
        }
        odin2_cam_point->op = op & 0xFF3F;
        switch ((short)(op & 0xFF3F)) {
        case 1:
            odin2_cam_point->pos.vx = *t->pc++;
            odin2_cam_point->pos.vy = *t->pc++;
            odin2_cam_point->pos.vz = *t->pc++;
            break;
        case 2:
            odin2_cam_point->frames = odin2_script_word(&t->pc);
            odin2_cam_point->vel.vx = (*t->pc++ - odin2_cam_point->pos.vx) / odin2_cam_point->frames;
            odin2_cam_point->vel.vy = (*t->pc++ - odin2_cam_point->pos.vy) / odin2_cam_point->frames;
            odin2_cam_point->vel.vz = (*t->pc++ - odin2_cam_point->pos.vz) / odin2_cam_point->frames;
            break;
        case 3:
            d->vx = odin2_cam_other->pos.vx - odin2_cam_point->pos.vx;
            d->vy = odin2_cam_other->pos.vy - odin2_cam_point->pos.vy;
            d->vz = odin2_cam_other->pos.vz - odin2_cam_point->pos.vz;
            odin2_cam_point->dist = SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz);
            odin2_cam_point->base = odin2_cam_point->pos;
            odin2_cam_point->frames = odin2_script_word(&t->pc);
            d->vx = *t->pc++;
            d->vy = *t->pc++;
            d->vz = *t->pc++;
            odin2_cam_point->vel.vx = (d->vx - odin2_cam_point->pos.vx) / odin2_cam_point->frames;
            odin2_cam_point->vel.vy = (d->vy - odin2_cam_point->pos.vy) / odin2_cam_point->frames;
            odin2_cam_point->vel.vz = (d->vz - odin2_cam_point->pos.vz) / odin2_cam_point->frames;
            if (odin2_cam_other->op == 2) {
                p->vx = odin2_cam_other->pos.vx + odin2_cam_other->vel.vx * odin2_cam_other->frames;
                p->vy = odin2_cam_other->pos.vy + odin2_cam_other->vel.vy * odin2_cam_other->frames;
                p->vz = odin2_cam_other->pos.vz + odin2_cam_other->vel.vz * odin2_cam_other->frames;
            } else {
                p->vx = odin2_cam_other->pos.vx;
                p->vy = odin2_cam_other->pos.vy;
                p->vz = odin2_cam_other->pos.vz;
            }
            d->vx -= p->vx;
            d->vy -= p->vy;
            d->vz -= p->vz;
            odin2_cam_point->step =
                (SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz) - odin2_cam_point->dist) / odin2_cam_point->frames;
            break;
        case 4:
            odin2_cam_point->frames = odin2_script_word(&t->pc);
            d->vx = *t->pc++ - odin2_cam_point->pos.vx;
            d->vy = *t->pc++ - odin2_cam_point->pos.vy;
            d->vz = *t->pc++ - odin2_cam_point->pos.vz;
            odin2_cam_point->base.vx =
                (d->vx - odin2_cam_point->vel.vx * odin2_cam_point->frames) * 2 / (odin2_cam_point->frames * odin2_cam_point->frames);
            odin2_cam_point->base.vy =
                (d->vy - odin2_cam_point->vel.vy * odin2_cam_point->frames) * 2 / (odin2_cam_point->frames * odin2_cam_point->frames);
            odin2_cam_point->base.vz =
                (d->vz - odin2_cam_point->vel.vz * odin2_cam_point->frames) * 2 / (odin2_cam_point->frames * odin2_cam_point->frames);
            break;
        case 5:
            odin2_cam_point->frames = odin2_script_word(&t->pc);
            odin2_cam_point->sines = *t->pc++;
            odin2_cam_point->dist = 0;
            odin2_cam_point->base.vx = odin2_cam_point->pos.vx;
            odin2_cam_point->base.vy = odin2_cam_point->pos.vy;
            odin2_cam_point->base.vz = odin2_cam_point->pos.vz;
            odin2_cam_point->step = 0x1000 / odin2_cam_point->frames;
            odin2_cam_point->vel.vx = *t->pc++ - odin2_cam_point->pos.vx;
            odin2_cam_point->vel.vy = *t->pc++ - odin2_cam_point->pos.vy;
            odin2_cam_point->vel.vz = *t->pc++ - odin2_cam_point->pos.vz;
            break;
        case 6:
            if (!(odin2_cam_point->actor = *t->pc++))
                odin2_cam_point->actor = t->actor;
            odin2_cam_point->bone = *t->pc++;
            break;
        case 7:
            odin2_cam_point->actor = -1;
            break;
        case 0:
        case 8:
            odin2_cam_point->frames = odin2_script_word(&t->pc);
            break;
        default:
            t->state = -1;
            return;
        }
    }
    odin2_cam_point = &odin2_eye;
    odin2_cam_other = &odin2_look;
    for (i = 0; i < 2; i++) {
        switch (odin2_cam_point->op) {
        case 4:
            odin2_cam_point->vel.vx += odin2_cam_point->base.vx;
            odin2_cam_point->vel.vy += odin2_cam_point->base.vy;
            odin2_cam_point->vel.vz += odin2_cam_point->base.vz;
        case 2:
            odin2_cam_point->pos.vx += odin2_cam_point->vel.vx;
            odin2_cam_point->pos.vy += odin2_cam_point->vel.vy;
            odin2_cam_point->pos.vz += odin2_cam_point->vel.vz;
            break;
        case 3:
            odin2_cam_point->base.vx += odin2_cam_point->vel.vx;
            odin2_cam_point->base.vy += odin2_cam_point->vel.vy;
            odin2_cam_point->base.vz += odin2_cam_point->vel.vz;
            odin2_cam_point->dist += odin2_cam_point->step;
            v->vx = odin2_cam_other->pos.vx - odin2_cam_point->base.vx;
            v->vy = odin2_cam_other->pos.vy - odin2_cam_point->base.vy;
            v->vz = odin2_cam_other->pos.vz - odin2_cam_point->base.vz;
            VectorNormalS(v, d);
            odin2_cam_point->pos.vx = odin2_cam_other->pos.vx - (d->vx * odin2_cam_point->dist >> 12);
            odin2_cam_point->pos.vy = odin2_cam_other->pos.vy - (d->vy * odin2_cam_point->dist >> 12);
            odin2_cam_point->pos.vz = odin2_cam_other->pos.vz - (d->vz * odin2_cam_point->dist >> 12);
            break;
        case 5:
            s = odin2_cam_point->dist += odin2_cam_point->step;
            for (k = 0; k < odin2_cam_point->sines; k++)
                s = rsin(s / 4);
            odin2_cam_point->pos.vx = odin2_cam_point->base.vx + (odin2_cam_point->vel.vx * s >> 12);
            odin2_cam_point->pos.vy = odin2_cam_point->base.vy + (odin2_cam_point->vel.vy * s >> 12);
            odin2_cam_point->pos.vz = odin2_cam_point->base.vz + (odin2_cam_point->vel.vz * s >> 12);
            break;
        case 0:
        case 1:
            break;
        }
        odin2_cam_point->frames--;
        odin2_cam_point = &odin2_look;
        odin2_cam_other = &odin2_eye;
    }
place:
    if (t->space) {
        if (odin2_eye.op != 8) {
            SetRotMatrix(t->space);
            SetTransMatrix(t->space);
            if (odin2_eye.actor == -1) {
                RotTrans(&odin2_eye.pos, v, &flag);
                D_80158D00.x = v->vx;
                D_80158D00.y = v->vy;
                D_80158D00.z = v->vz;
            } else {
                ApplyRotMatrix(&odin2_eye.pos, v);
                if (odin2_eye.bone != -1) {
                    battle_bone_position(odin2_eye.actor, odin2_eye.bone, d);
                } else {
                    d->vx = D_801518E4[odin2_eye.actor].node.pos.vx;
                    d->vy = D_801518E4[odin2_eye.actor].node.pos.vy;
                    d->vz = D_801518E4[odin2_eye.actor].node.pos.vz;
                }
                D_80158D00.x = v->vx + d->vx;
                D_80158D00.y = v->vy + d->vy;
                D_80158D00.z = v->vz + d->vz;
                SetRotMatrix(t->space);
                SetTransMatrix(t->space);
            }
        }
        if (odin2_look.op == 8)
            return;
        if (odin2_look.actor == -1) {
            RotTrans(&odin2_look.pos, v, &flag);
            D_801031E8.x = v->vx;
            D_801031E8.y = v->vy;
            D_801031E8.z = v->vz;
        } else {
            ApplyRotMatrix(&odin2_look.pos, v);
            if (odin2_look.bone != -1) {
                battle_bone_position(odin2_look.actor, odin2_look.bone, d);
            } else {
                d->vx = D_801518E4[odin2_look.actor].node.pos.vx;
                d->vy = D_801518E4[odin2_look.actor].node.pos.vy;
                d->vz = D_801518E4[odin2_look.actor].node.pos.vz;
            }
            D_801031E8.x = v->vx + d->vx;
            D_801031E8.y = v->vy + d->vy;
            D_801031E8.z = v->vz + d->vz;
        }
    } else {
        if (odin2_eye.op != 8)
            *(SVECTOR *)&D_80158D00 = odin2_eye.pos;
        if (odin2_look.op != 8)
            *(SVECTOR *)&D_801031E8 = odin2_look.pos;
    }
}

void odin2_camera_start(short *pc, MATRIX *space, int actor)
{
    Odin2Camera *t = (Odin2Camera *)&D_80162978[battle_task_start(odin2_camera_task)];

    t->pc = pc;
    t->space = space;
    t->actor = actor;
}

unsigned int *odin2_draw_part(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p);

#ifdef NON_MATCHING
/* Hand-written: GTE steps, the stack spill of depth and registers throughout (alex_draw_part's C, as parked there). */
/* Draws a model part (BattleDraw, as battle_draw_part takes it) into ot, each polygon at its average depth >> (14 -
 * depth): its textured triangles and quads, the draw's uv and CLUT added to theirs and its page to theirs, then its
 * gouraud triangles and quads. */
unsigned int *odin2_draw_part(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p)
{
    long flag, opz, otz;
    unsigned int c, uvclut;
    unsigned char *verts;
    union {
        short *s;
        Odin2FT3 *ft3;
        Odin2FT4 *ft4;
        Odin2G3 *g3;
        Odin2G4 *g4;
    } at;
    SVECTOR *v0, *v1, *v2;
    unsigned short tpage;
    int i, n;

    verts = (unsigned char *)d->model + 4;
    at.s = (short *)(verts + *(int *)d->model);
    n = *at.s++;
    tpage = d->tpage + (*at.s++ & 0x19F);
    v0 = (SVECTOR *)(verts + at.ft3->v[0]);
    v1 = (SVECTOR *)(verts + at.ft3->v[1]);
    v2 = (SVECTOR *)(verts + at.ft3->v[2]);
    uvclut = d->clut << 16 | d->uv;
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
        *(unsigned int *)&((POLY_FT3 *)p)->u0 = uvclut + at.ft3->uv0;
        *(unsigned short *)&((POLY_FT3 *)p)->u1 = at.ft3->uv1 + uvclut;
        ((POLY_FT3 *)p)->tpage = tpage;
        *(unsigned short *)&((POLY_FT3 *)p)->u2 = at.ft3->uv2 + uvclut;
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
        *(unsigned int *)&((POLY_FT4 *)p)->u0 = uvclut + at.ft4->uv0;
        *(unsigned short *)&((POLY_FT4 *)p)->u1 = at.ft4->uv1 + uvclut;
        *(unsigned short *)&((POLY_FT4 *)p)->u2 = at.ft4->uv2 + uvclut;
        ((POLY_FT4 *)p)->tpage = tpage;
        *(unsigned short *)&((POLY_FT4 *)p)->u3 = at.ft4->uv3 + uvclut;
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
INCLUDE_ASM("asm/magic/odin2/nonmatchings/odin2", odin2_draw_part);
#endif

unsigned int *odin2_draw_gouraud_part(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p);

#ifdef NON_MATCHING
/* Hand-written: GTE steps and registers throughout. */
/* Draws a part that has only gouraud triangles and quads into ot, each polygon 0x60 nearer than its average depth (but
 * no nearer than 0x40) >> (14 - depth). */
unsigned int *odin2_draw_gouraud_part(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p)
{
    long flag, opz, otz;
    unsigned char *verts;
    union {
        short *s;
        Odin2G3 *g3;
        Odin2G4 *g4;
    } at;
    SVECTOR *v0, *v1, *v2;
    int i, n;

    verts = (unsigned char *)d->model + 4;
    at.s = (short *)(verts + *(int *)d->model) + 4; /* past the empty textured lists */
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
        otz -= 0x60;
        if (otz < 0x40)
            otz = 0x40;
        addPrim(ot + (otz >> (14 - depth)), p);
        gte_stsxy3(&((POLY_G3 *)p)->x0, &((POLY_G3 *)p)->x1, &((POLY_G3 *)p)->x2);
        if (d->shade) {
            gte_ldrgb3(&at.g3->rgb[0], &at.g3->rgb[1], &at.g3->rgb[2]);
            gte_lddp(d->shade);
            gte_dpct();
            gte_strgb3(&((POLY_G3 *)p)->r0, &((POLY_G3 *)p)->r1, &((POLY_G3 *)p)->r2);
            ((POLY_G3 *)p)->code = 0x30;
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
        otz -= 0x60;
        if (otz < 0x40)
            otz = 0x40;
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
            ((POLY_G4 *)p)->code = 0x38;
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
INCLUDE_ASM("asm/magic/odin2/nonmatchings/odin2", odin2_draw_gouraud_part);
#endif

/* A matrix at pos in the effect's frame, scaled, pushed push units away from the eye; set as the GTE's. */
MATRIX *odin2_place_scaled(SVECTOR *pos, short scale, int push)
{
    VECTOR n;
    long flag;

    odin2_scaled.m[0][0] = odin2_scaled.m[1][1] = odin2_scaled.m[2][2] = scale;
    SetRotMatrix(&odin2_view);
    SetTransMatrix(&odin2_view);
    RotTrans(pos, (VECTOR *)odin2_scaled.t, &flag);
    if (push) {
        VectorNormal((VECTOR *)odin2_scaled.t, &n);
        odin2_scaled.t[0] += push * n.vx >> 12;
        odin2_scaled.t[1] += push * n.vy >> 12;
        odin2_scaled.t[2] += push * n.vz >> 12;
    }
    SetRotMatrix(&odin2_scaled);
    SetTransMatrix(&odin2_scaled);
    return &odin2_scaled;
}

/* m's place: pos in the effect's frame, pushed push units away from the eye. */
MATRIX *odin2_place(SVECTOR *pos, int push, MATRIX *m)
{
    VECTOR n;
    long flag;

    SetRotMatrix(&odin2_view);
    SetTransMatrix(&odin2_view);
    RotTrans(pos, (VECTOR *)m->t, &flag);
    if (push) {
        VectorNormal((VECTOR *)m->t, &n);
        m->t[0] += push * n.vx >> 12;
        m->t[1] += push * n.vy >> 12;
        m->t[2] += push * n.vz >> 12;
    }
    return m;
}

/* A sprite drawn three times side by side, drifting: it brightens over 10 frames, stays 125, then 25 more moved. */
void odin2_row_task(void)
{
    Odin2Task *t = (Odin2Task *)&D_80162978[D_8015169C];
    MATRIX *m;
    int f;

    f = t->frame;
    if (f < 10) {
        odin2_row_sprites.r = odin2_row_sprites.g = odin2_row_sprites.b = (f << 12) / 10 >> 5;
    } else if ((f -= 10) < 125) {
        *(unsigned int *)&odin2_row_sprites.r = 0x2E808080;
    } else if ((f -= 125) < 25) {
        if (!f) {
            t->pos.vx = 0;
            t->pos.vy = -4900;
            t->pos.vz = -7692;
        }
    } else {
        t->state = -1;
        return;
    }
    m = odin2_place_scaled(&t->pos, 0x2000, 0);
    m->t[0] += odin2_row_drift;
    SetTransMatrix(m);
    D_80163C74 = battle_draw_sprite_set(&odin2_row_sprites, &D_801517C0->ot[4094], 0, D_80163C74);
    m->t[0] -= 0x1000;
    SetTransMatrix(m);
    D_80163C74 = battle_draw_sprite_set(&odin2_row_sprites, &D_801517C0->ot[4094], 0, D_80163C74);
    m->t[0] += 0x2000;
    SetTransMatrix(m);
    D_80163C74 = battle_draw_sprite_set(&odin2_row_sprites, &D_801517C0->ot[4094], 0, D_80163C74);
    if (D_80062D98)
        return;
    t->frame++;
    odin2_row_drift -= 16;
}

/* The sprite behind the row: 135 frames, then 25 more moved. */
void odin2_back_task(void)
{
    Odin2Task *t = (Odin2Task *)&D_80162978[D_8015169C];
    int f;

    f = t->frame;
    if (f < 135) {
    } else if ((f -= 135) < 25) {
        if (!f) {
            t->pos.vx = 0;
            t->pos.vy = -4900;
            t->pos.vz = -7692;
        }
    } else {
        t->state = -1;
        return;
    }
    odin2_place_scaled(&t->pos, 0x2000, 0);
    D_80163C74 = battle_draw_sprite_set(&odin2_back_sprites, &D_801517C0->ot[4095], 0, D_80163C74);
    if (D_80062D98)
        return;
    t->frame++;
}

/* The ring model, 60 frames. */
void odin2_ring_task(void)
{
    Odin2Task *t = (Odin2Task *)&D_80162978[D_8015169C];

    CompMatrix(&odin2_view, &odin2_ring_matrix, odin2_ring_scratch);
    SetRotMatrix(odin2_ring_scratch);
    SetTransMatrix(odin2_ring_scratch);
    D_80163C74 = battle_draw_part(&odin2_ring_draw, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= 60)
        t->state = -1;
}

/* A sprite drawn three times side by side, sliding: dark 35 frames, brightening over 10, then 15 more. */
void odin2_slide_task(void)
{
    Odin2Task *t = (Odin2Task *)&D_80162978[D_8015169C];
    int f, c;

    f = t->frame;
    if (f < 35) {
        *(unsigned int *)&odin2_slide_sprites.r = 0x2E000000;
    } else if ((f -= 35) < 10) {
        c = (f << 12) / 10 << 6 >> 12;
        goto set;
    } else if ((f -= 10) < 15) {
        c = 0x40;
    set:
        odin2_slide_sprites.b = odin2_slide_sprites.g = odin2_slide_sprites.r = c;
    } else {
        t->state = -1;
        return;
    }
    odin2_place(&t->pos, 0, &odin2_slide_matrix);
    SetRotMatrix(&odin2_slide_matrix);
    odin2_slide_matrix.t[0] += odin2_slide_drift;
    SetTransMatrix(&odin2_slide_matrix);
    D_80163C74 = battle_draw_sprite_set(&odin2_slide_sprites, &D_801517C0->tail[5], 0, D_80163C74);
    odin2_slide_matrix.t[0] += 0x800;
    SetTransMatrix(&odin2_slide_matrix);
    D_80163C74 = battle_draw_sprite_set(&odin2_slide_sprites, &D_801517C0->tail[5], 0, D_80163C74);
    odin2_slide_matrix.t[0] += 0x800;
    SetTransMatrix(&odin2_slide_matrix);
    D_80163C74 = battle_draw_sprite_set(&odin2_slide_sprites, &D_801517C0->tail[5], 0, D_80163C74);
    if (D_80062D98)
        return;
    t->frame++;
    if ((odin2_slide_drift += 8) >= -0x400)
        odin2_slide_drift -= 0x800;
}

/* Draws an actor's parts into ot with odin2_draw_part. */
unsigned int *odin2_draw_actor(int actor, unsigned int *ot, int depth, unsigned int *p)
{
    BattleModel *a = &D_801518E4[actor];
    BattleDraw d;
    int i;

    for (i = 0; i < a->bone_count; i++) {
        if (!a->parts[i])
            continue;
        SetRotMatrix(&a->bones[i].m);
        SetTransMatrix(&a->bones[i].m);
        d.model = a->parts[i];
        d.flags = a->part_flags[i] | 0x90;
        d.uv = D_80151200[actor].x2E;
        d.shade = 0;
        d.tpage = 0x20;
        d.clut = a->x16;
        p = odin2_draw_part(&d, ot, depth, p);
    }
    return p;
}

/* Draws actor into area of VRAM (queued after the frame's, into the other frame's buffer), centred on its hit bone,
 * which is where on the screen at: x, y and the depth. */
void odin2_take_picture(int actor, RECT *area, short *at)
{
    long ofx, ofy, p, flag;
    BattleNode *bone;

    func_80044244(odin2_picture_ot, 0x1000);
    odin2_clear_tile.w = area->w;
    odin2_clear_tile.h = area->h;
    AddPrim(&odin2_picture_ot[4094], &odin2_clear_tile);
    func_80044978(&odin2_picture_draw_area, area);
    AddPrim(&odin2_picture_ot[4094], &odin2_picture_draw_area);
    odin2_picture_origin[0] = area->x;
    odin2_picture_origin[1] = area->y;
    func_800449FC(&odin2_picture_offset, odin2_picture_origin);
    AddPrim(&odin2_picture_ot[4094], &odin2_picture_offset);
    ReadGeomOffset(&ofx, &ofy);
    bone = &D_801518E4[actor].bones[D_801518E4[actor].bone[0]];
    SetRotMatrix(&bone->m);
    SetTransMatrix(&bone->m);
    at[2] = RotTransPers(&odin2_bone_origin, (long *)at, &p, &flag);
    SetGeomOffset(area->w / 2 - (at[0] - ofx), area->h / 2 - (at[1] - ofy));
    D_80163C74 = odin2_draw_actor(actor, odin2_picture_ot, 12, D_80163C74);
    SetGeomOffset(ofx, ofy);
    func_80044AC0(&odin2_picture_env, &D_800FAFF4[D_800F8368 ^ 1].draw);
    AddPrim(&odin2_picture_ot[1], &odin2_picture_env);
    AddPrims(&D_801517C0->tail[5], &odin2_picture_ot[4095], odin2_picture_ot);
}

/* Lays a cut target's picture out as two halves (both packets of each) about at on the screen, cut along slope. */
void odin2_halves_init(short *at, int slope)
{
    int i, j, top, bottom;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            odin2_halves[i][j].tag = 0x09000000;
            *(unsigned int *)&odin2_halves[i][j].r0 = 0x2C808080;
            odin2_halves[i][j].tpage = 0x12C;
            odin2_halves[i][j].u0 = odin2_halves[i][j].u2 = 0;
            odin2_halves[i][j].u1 = odin2_halves[i][j].u3 = 0xFF;
        }
        top = -(slope << 7) >> 12;
        bottom = slope * 127 >> 12;
        odin2_halves[i][0].v0 = odin2_halves[i][0].v1 = 0;
        odin2_halves[i][0].v2 = odin2_halves[i][1].v0 = top + 128;
        odin2_halves[i][0].v3 = odin2_halves[i][1].v1 = bottom + 128;
        odin2_halves[i][1].v2 = odin2_halves[i][1].v3 = 0xFF;
    }
    odin2_corners[0][0][0] = odin2_corners[0][2][0] = odin2_corners[1][0][0] = odin2_corners[1][2][0] = at[0] - 128;
    odin2_corners[0][1][0] = odin2_corners[0][3][0] = odin2_corners[1][1][0] = odin2_corners[1][3][0] = at[0] + 127;
    odin2_corners[0][0][1] = odin2_corners[0][1][1] = at[1] - 128;
    odin2_corners[0][2][1] = odin2_corners[1][0][1] = at[1] + top;
    odin2_corners[0][3][1] = odin2_corners[1][1][1] = at[1] + bottom;
    odin2_corners[1][2][1] = odin2_corners[1][3][1] = at[1] + 127;
}

/* Slides half of a cut target's picture d along the cut (the other way if the slope is below zero). */
void odin2_halves_slide(int d, int slope, int buf, int half)
{
    int dy;

    if (slope < 0)
        d = -d;
    dy = slope * d >> 12;
    odin2_halves[buf][half].x0 = odin2_halves[buf][half].x2 = odin2_corners[half][0][0] + d;
    odin2_halves[buf][half].x1 = odin2_halves[buf][half].x3 = odin2_corners[half][1][0] + d;
    odin2_halves[buf][half].y0 = odin2_corners[half][0][1] + dy;
    odin2_halves[buf][half].y1 = odin2_corners[half][1][1] + dy;
    odin2_halves[buf][half].y2 = odin2_corners[half][2][1] + dy;
    odin2_halves[buf][half].y3 = odin2_corners[half][3][1] + dy;
}

/* A target cut in two: its picture is taken, then its halves slide apart over 8 frames, fading for the last 2. */
void odin2_cut_task(void)
{
    Odin2Cut *t = (Odin2Cut *)&D_80162978[D_8015169C];
    int f;

    f = t->frame;
    if (!f) {
        if (!D_80062D98) {
            odin2_take_picture(t->actor, &odin2_picture_area, &t->x);
            D_801518E4[t->actor].flags25 = odin2_saved_flags[t->actor];
            battle_actor_ready(t->actor);
            odin2_cut_slope = 0;
            odin2_halves_init(&t->x, 0);
            odin2_cut_a = 0;
            odin2_cut_b = 0;
            odin2_cut_speed = 8;
            odin2_cut_rgb = 0x2C808080;
            odin2_cut_fade = 0x404040;
            battle_fade_in(1);
        }
    } else if (f > 0) {
        if (--f < 6) {
            if (!f)
                battle_fade_out(3);
            odin2_cut_a += odin2_cut_speed;
            odin2_cut_b -= odin2_cut_speed;
            odin2_cut_speed = odin2_cut_speed * 0xFF0 >> 12;
            odin2_halves_slide(odin2_cut_a, odin2_cut_slope, odin2_halves_buffer, 0);
        } else if ((f -= 6) < 2) {
            odin2_cut_a += odin2_cut_speed;
            odin2_cut_b -= odin2_cut_speed;
            odin2_cut_speed = odin2_cut_speed * 0xFF0 >> 12;
            odin2_cut_rgb -= odin2_cut_fade;
            odin2_halves_slide(odin2_cut_a, odin2_cut_slope, odin2_halves_buffer, 0);
        } else {
            t->actor = -1;
            return;
        }
        odin2_halves_slide(odin2_cut_b, odin2_cut_slope, odin2_halves_buffer, 1);
        AddPrim(&D_801517C0->ot[t->z >> 2], &odin2_halves[odin2_halves_buffer][0]);
        AddPrim(&D_801517C0->ot[t->z >> 2], &odin2_halves[odin2_halves_buffer][1]);
        odin2_halves_buffer ^= 1;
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
    t->frame++;
}

/* Takes the targets in turn, 15 frames each: one that can be cut gets the camera, sound 0x1A3 and at its frame 3 its
 * cut; the others are hit. */
void odin2_cutter_task(void)
{
    BattleTask *tasks = D_80162978;
    Odin2Cutter *t = (Odin2Cutter *)&tasks[D_8015169C];
    Odin2Cut *c;
    short k;

    if (D_80062D98)
        return;
    k = t->frame % 15;
    if (!k) {
        while (!(odin2_targets >> t->actor & 1))
            t->actor++;
        if (D_801517B4 >> t->actor & 1) {
            odin2_saved_flags[t->actor] = D_801518E4[t->actor].flags25;
            D_801518E4[t->actor].flags25 |= 0x10;
            battle_sound(0x20, 0x40, 0x1A3);
        } else {
            battle_queue_target_hit(t->actor);
        }
        battle_bone_position(t->actor, D_801518E4[t->actor].bone[0], &odin2_cut_look);
        odin2_cut_scratch->v.vx = rand() % 1024 - 512;
        odin2_cut_scratch->v.vy = 0x400;
        odin2_cut_scratch->v.vz = -(rand() & 0x7FF);
        RotMatrixYXZ(&odin2_cut_scratch->v, &odin2_cut_scratch->m);
        odin2_cut_scratch->v.vx = D_801518E4[t->actor].size * 20;
        odin2_cut_scratch->v.vy = 0;
        odin2_cut_scratch->v.vz = 0;
        ApplyMatrixSV(&odin2_cut_scratch->m, &odin2_cut_scratch->v, &odin2_cut_scratch->v);
        odin2_cut_eye.vx = odin2_cut_scratch->v.vx + odin2_cut_look.vx;
        odin2_cut_eye.vy = odin2_cut_scratch->v.vy + odin2_cut_look.vy;
        odin2_cut_eye.vz = odin2_cut_scratch->v.vz + odin2_cut_look.vz;
    } else if (k == 3) {
        if (D_801517B4 >> t->actor & 1) {
            c = (Odin2Cut *)&tasks[battle_task_start(odin2_cut_task)];
            c->actor = t->actor++;
        } else {
            t->actor++;
        }
    }
    *(SVECTOR *)&D_80158D00 = odin2_cut_eye;
    *(SVECTOR *)&D_801031E8 = odin2_cut_look;
    if (++t->frame >= odin2_cut_frames)
        t->actor = -1;
}

/* A spark: its flipbook once, at its scale. */
void odin2_spark_task(void)
{
    Odin2Task *t = (Odin2Task *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, t->scale, 0);
    odin2_spark_sprites.frame = t->frame | 0x8000;
    D_80163C74 = battle_draw_sprite_set(&odin2_spark_sprites, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= odin2_spark_book[4])
        t->state = -1;
}

/* n sparks off Odin, each at one of six bones and up to 200 off it. */
void odin2_sparks(int n)
{
    Odin2Task *s;
    int i;

    for (i = 0; i < n; i++) {
        s = (Odin2Task *)&D_80162978[battle_task_start(odin2_spark_task)];
        battle_bone_position(3, odin2_spark_bones[rand() % 6], &s->pos);
        s->pos.vx += rand() % 400 - 200;
        s->pos.vy += rand() % 400 - 200;
        s->pos.vz += rand() % 400 - 200;
        s->scale = rand() % 4096 + 0x1000;
    }
}

/* An afterimage of the blade, fading over 9 frames (fewer the later it was left). */
void odin2_image_task(void)
{
    Odin2Image *t = (Odin2Image *)&D_80162978[D_8015169C];

    if (t->frame + t->age < 15 && t->frame < 9) {
        odin2_image_draw.shade = (t->frame << 12) / 9;
    } else {
        t->age = -1;
        return;
    }
    CompMatrix(&odin2_view, t->m, odin2_image_scratch);
    SetRotMatrix(odin2_image_scratch);
    SetTransMatrix(odin2_image_scratch);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&odin2_image_draw, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->frame++;
}

/* Leaves an afterimage of the blade each frame for 9. */
void odin2_images_task(void)
{
    BattleTask *tasks = D_80162978;
    Odin2Task *t = (Odin2Task *)&tasks[D_8015169C];
    Odin2Image *c;

    if (D_80062D98)
        return;
    c = (Odin2Image *)&tasks[battle_task_start(odin2_image_task)];
    c->age = t->frame;
    battle_matrix_relative(&odin2_view, &D_801518E4[3].bones[18].m, &odin2_image_matrices[t->frame]);
    c->m = &odin2_image_matrices[t->frame];
    if (++t->frame >= 9)
        t->state = -1;
}

/* out = a + len along a->b, less b. */
void odin2_ribbon_width(SVECTOR *a, SVECTOR *b, int len, SVECTOR *out)
{
    VECTOR d;

    d.vx = b->vx - a->vx;
    d.vy = b->vy - a->vy;
    d.vz = b->vz - a->vz;
    VectorNormal(&d, &d);
    out->vx = a->vx + (len * d.vx >> 12) - b->vx;
    out->vy = a->vy + (len * d.vy >> 12) - b->vy;
    out->vz = a->vz + (len * d.vz >> 12) - b->vz;
}

/* A quad of the ribbon: it fades in over its frames to 36 (by 4 a frame), then out over 24 more. */
void odin2_segment_task(void)
{
    Odin2Segment *t = (Odin2Segment *)&D_80162978[D_8015169C];
    POLY_G4 *p;
    long z, sxy, flag;
    unsigned int c;
    int fade0, fade1, f, k;

    if ((f = t->frame + t->delay) < 36) {
        if (t->frame >= 36)
            goto end;
        fade0 = ((t->frame + 1) << 12) / 36;
        fade1 = (t->frame << 12) / 36;
    } else if ((f -= 36) < 24) {
        k = t->frame - f;
        fade0 = ((k + 1) << 12) / 36;
        fade1 = (k << 12) / 36;
    } else {
    end:
        t->delay = -1;
        return;
    }
    SetRotMatrix(&odin2_view);
    SetTransMatrix(&odin2_view);
    p = D_80163C74;
    z = RotAverage4(&t->point[-1].base, &t->point[-1].tip, &t->point->base, &t->point->tip, (long *)&p->x0, (long *)&p->x1,
                    (long *)&p->x2, (long *)&p->x3, &sxy, &flag);
    if (!(flag & 0x60000)) {
        p->tag = 0x08000000;
        DpqColor(&odin2_ribbon_rgb, fade0, (CVECTOR *)&c);
        *(unsigned int *)&p->r0 = *(unsigned int *)&p->r1 = c | 0x3A000000;
        DpqColor(&odin2_ribbon_rgb, fade1, (CVECTOR *)&c);
        *(unsigned int *)&p->r2 = *(unsigned int *)&p->r3 = c;
        AddPrim(&D_801517C0->ot[z >> 2], p);
        D_80163C74 = p + 1;
    }
    if (D_80062D98)
        return;
    t->frame += 4;
}

/* The blade's ribbon: 9 frames, 4 points a frame between where the blade was and is. */
void odin2_ribbon_task(void)
{
    Odin2Ribbon *t = (Odin2Ribbon *)&D_80162978[D_8015169C];
    Odin2Segment *s;
    int k, part, rest;

    if (D_80062D98)
        return;
    battle_matrix_relative(&odin2_view, &D_801518E4[3].bones[18].m, &odin2_ribbon_work->m);
    SetRotMatrix(&odin2_ribbon_work->m);
    SetTransMatrix(&odin2_ribbon_work->m);
    RotTrans(&odin2_blade_ends[0], &odin2_ribbon_work->now_base, &odin2_ribbon_work->flag);
    RotTrans(&odin2_blade_ends[1], &odin2_ribbon_work->now_tip, &odin2_ribbon_work->flag);
    if (t->count) {
        odin2_ribbon_work->base = odin2_ribbon_points[t->count - 1].base;
        odin2_ribbon_work->tip = odin2_ribbon_points[t->count - 1].tip;
        for (k = 1; k < 5; k++) {
            part = (k << 12) / 4;
            rest = 0x1000 - part;
            odin2_ribbon_work->mid_base.vx = (part * odin2_ribbon_work->now_base.vx + odin2_ribbon_work->base.vx * rest) >> 12;
            odin2_ribbon_work->mid_base.vy = (part * odin2_ribbon_work->now_base.vy + odin2_ribbon_work->base.vy * rest) >> 12;
            odin2_ribbon_work->mid_base.vz = (part * odin2_ribbon_work->now_base.vz + odin2_ribbon_work->base.vz * rest) >> 12;
            odin2_ribbon_work->mid_tip.vx = (part * odin2_ribbon_work->now_tip.vx + odin2_ribbon_work->tip.vx * rest) >> 12;
            odin2_ribbon_work->mid_tip.vy = (part * odin2_ribbon_work->now_tip.vy + odin2_ribbon_work->tip.vy * rest) >> 12;
            odin2_ribbon_work->mid_tip.vz = (part * odin2_ribbon_work->now_tip.vz + odin2_ribbon_work->tip.vz * rest) >> 12;
            odin2_ribbon_width(&odin2_ribbon_work->mid_base, &odin2_ribbon_work->mid_tip, 1400, &odin2_ribbon_work->out);
            odin2_ribbon_points[t->count].base.vx = odin2_ribbon_work->mid_base.vx + odin2_ribbon_work->out.vx;
            odin2_ribbon_points[t->count].base.vy = odin2_ribbon_work->mid_base.vy + odin2_ribbon_work->out.vy;
            odin2_ribbon_points[t->count].base.vz = odin2_ribbon_work->mid_base.vz + odin2_ribbon_work->out.vz;
            odin2_ribbon_points[t->count].tip.vx = odin2_ribbon_work->mid_tip.vx + odin2_ribbon_work->out.vx * 2;
            odin2_ribbon_points[t->count].tip.vy = odin2_ribbon_work->mid_tip.vy + odin2_ribbon_work->out.vy * 2;
            odin2_ribbon_points[t->count].tip.vz = odin2_ribbon_work->mid_tip.vz + odin2_ribbon_work->out.vz * 2;
            s = (Odin2Segment *)&D_80162978[battle_task_start(odin2_segment_task)];
            s->delay = t->frame * 4 + k - 1;
            s->frame = 4 - k;
            s->point = &odin2_ribbon_points[t->count];
            t->count++;
        }
    } else {
        odin2_ribbon_points[t->count].base.vx = odin2_ribbon_work->now_base.vx;
        odin2_ribbon_points[t->count].base.vy = odin2_ribbon_work->now_base.vy;
        odin2_ribbon_points[t->count].base.vz = odin2_ribbon_work->now_base.vz;
        odin2_ribbon_points[t->count].tip.vx = odin2_ribbon_work->now_tip.vx;
        odin2_ribbon_points[t->count].tip.vy = odin2_ribbon_work->now_tip.vy;
        odin2_ribbon_points[t->count].tip.vz = odin2_ribbon_work->now_tip.vz;
        t->count++;
    }
    if (++t->frame >= 9)
        t->count = -1;
}

/* Toggles the targets' 2 flag (BATTLE.X's flagsC). */
void odin2_toggle_targets(void)
{
    int i;

    for (i = 0; i < 10; i++)
        if (odin2_targets >> i & 1)
            D_80151200[i].flagsC ^= 2;
}

/* Odin (actor 3): from frame 84 he rides in (BATTLE.X's hit request 1 brings him), sparks flying, slashes three
 * times, is hidden while the targets are cut, then rides off with his shadow under him (request 2). The model at his
 * blade's bone pulses with the gallop while it's drawn. */
void odin2_rider_task(void)
{
    Odin2Task *t = (Odin2Task *)&D_80162978[D_8015169C];
    Odin2HitRequest *r;
    SVECTOR unused; /* the game's frame has 8 bytes nothing uses */
    int f, i;

    if (odin2_blade_shown) {
        f = odin2_gallop % 5;
        odin2_blade_draw.shade = (rsin((f << 12) / 5) << 10 >> 12) + 0x400;
        SetRotMatrix(&D_801518E4[3].bones[18].m);
        SetTransMatrix(&D_801518E4[3].bones[18].m);
        SetFarColor(0, 0, 0);
        D_80163C74 = odin2_draw_gouraud_part(&odin2_blade_draw, D_801517C0->ot, 12, D_80163C74);
    }
    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 84) {
    } else if ((f -= 84) < 60) {
        if (!f) {
            r = (Odin2HitRequest *)battle_new_hit_request(1);
            r->x4 = 0;
            r->x6 = -30000;
            r->x8 = 0;
            r->x10 = odin2_turn.vy + 0x800;
            odin2_rider->far[0] = 0;
            odin2_rider->far[1] = 0;
            odin2_rider->far[2] = 0;
            odin2_blade_shown = 1;
            odin2_rider->x14 = 0x1000;
            odin2_rider->scale = 0x200;
        }
    } else if ((f -= 60) < 25) {
        if (!f) {
            odin2_rider->scale = 0x1000;
            odin2_rider->x14 = 0;
            odin2_rider_pos.vy = -5000;
            odin2_rider_pos.vz = -4500;
        }
        odin2_gallop++;
    } else if ((f -= 25) < 35) {
        if (!f)
            t->speed = -150;
        if (f < 15)
            odin2_sparks(3);
        odin2_rider_pos.vy += t->speed;
        odin2_rider_pos.vz += 100;
        odin2_gallop++;
        t->speed += 5;
    } else if ((f -= 35) < 25) {
        if (!f) {
            odin2_rider_pos.vy = -300;
            odin2_rider_pos.vz = -3000;
        }
        if (f < 19) {
            if (odin2_rider_pos.vy < 0) {
                odin2_rider_pos.vy += 15;
                odin2_rider_pos.vz += 300;
            }
            odin2_gallop++;
        }
        if (f == 10)
            goto slash;
    } else if ((f -= 25) < 15 || (f -= 15) < 15) {
        if (!f) {
            odin2_rider_pos.vy = -150;
            odin2_rider_pos.vz = 0;
        }
        if (f < 9) {
            if (odin2_rider_pos.vy < 0) {
                odin2_rider_pos.vy += 15;
                odin2_rider_pos.vz += 300;
            }
            odin2_gallop++;
        }
        if (!f) {
        slash:
            battle_task_start(odin2_images_task);
            D_80162978[battle_task_start(odin2_ribbon_task)].t.state = 0;
        }
    } else if ((f -= 15) < odin2_cut_frames) {
        if (!f) {
            odin2_rider->flags25 |= 2;
            odin2_blade_shown = 0;
        }
        goto next;
    } else if ((f -= odin2_cut_frames) < 15) {
        if (!f) {
            odin2_rider->flags25 &= 0xFC;
            odin2_blade_shown = 1;
            odin2_rider_pos.vy = -1600;
            odin2_rider_pos.vz = 0;
        }
        if (f < 8) {
            odin2_rider_pos.vy += 200;
        } else if (f == 8) {
            t->speed = -500;
            odin2_rider->far[0] = odin2_rider->far[1] = odin2_rider->far[2] = 0;
            odin2_rider->x14 = 0;
            for (i = 0; i < odin2_rider->bone_count; i++)
                odin2_rider->part_flags[i] = 8;
        } else {
            odin2_rider->x14 = ((f - 8) << 12) / 7;
            odin2_rider_pos.vy += t->speed;
            t->speed += 50;
        }
        odin2_rider_pos.vz += 500;
        if (f) {
            odin2_shadow_matrix.t[0] = odin2_rider_pos.vx;
            odin2_shadow_matrix.t[1] = 0;
            odin2_shadow_matrix.t[2] = odin2_rider_pos.vz - 1000;
            CompMatrix(&odin2_view, &odin2_shadow_matrix, &odin2_rider_scratch->m);
            SetRotMatrix(&odin2_rider_scratch->m);
            SetTransMatrix(&odin2_rider_scratch->m);
            D_80163C74 = battle_draw_part(&odin2_shadow_draw, &D_801517C0->tail[2], 0, D_80163C74);
        }
        if (f == 14)
            battle_new_hit_request(2);
        odin2_gallop++;
    } else {
        t->state = -1;
    }
    ApplyMatrixSV(&odin2_frame, &odin2_rider_pos, &odin2_rider_scratch->pos);
    odin2_rider->node.pos.vx = odin2_frame.t[0] + odin2_rider_scratch->pos.vx;
    odin2_rider->node.pos.vy = odin2_frame.t[1] + odin2_rider_scratch->pos.vy;
    odin2_rider->node.pos.vz = odin2_frame.t[2] + odin2_rider_scratch->pos.vz;
next:
    t->frame++;
}

void odin2_negative(void);

#ifdef NON_MATCHING
/* The game reads each pixel twice (once for the mask and red, once for green and blue) into one pointer, keeps the
 * grey in a second register and doesn't hoist the 31 (a few loop and read forms tried). */
/* Turns the kept strip of the screen to its negative in grey: black stays black (white where it was opaque). */
void odin2_negative(void)
{
    int i, stp, grey;

    for (i = 0; i < 0x800; i++) {
        stp = odin2_strip[i] & 0x8000;
        grey = ((odin2_strip[i] & 0x1F) * 3 + (odin2_strip[i] >> 3 & 0x7C) + (odin2_strip[i] >> 10 & 0x1F) + 4) / 8;
        if (grey)
            grey = 31 - grey;
        else if (stp)
            grey = 31;
        odin2_strip[i] = stp | grey << 10 | grey << 5 | grey;
    }
}
#else
INCLUDE_ASM("asm/magic/odin2/nonmatchings/odin2", odin2_negative);
#endif

/* The flash: frame 0 lights the stage white and copies the negative strip over the screen's, frame 6 darkens it and
 * copies the screen's back. */
void odin2_flash_task(void)
{
    Odin2Task *t = (Odin2Task *)&D_80162978[D_8015169C];

    if (D_80062D98)
        return;
    if (!t->frame) {
        D_800F5B70 = 0x80;
        D_800F5B71 = 0x80;
        D_800F5B72 = 0x80;
        D_800F5B74 = 0x1000;
        SetDrawMove(&odin2_strip_move);
        odin2_strip_move.dx = 0x140;
        odin2_strip_move.dy = 0x1F8;
        odin2_strip_move.w = 0x100;
        odin2_strip_move.h = 8;
        odin2_strip_move.sx = 0x300;
        odin2_strip_move.sy = 8;
        AddPrim(&D_801517C0->tail[5], &odin2_strip_move);
    } else if (t->frame == 6) {
        D_800F5B70 = D_800F5B71 = D_800F5B72 = 0;
        D_800F5B74 = 0x800;
        SetDrawMove(&odin2_strip_move);
        odin2_strip_move.dx = 0x140;
        odin2_strip_move.dy = 0x1F8;
        odin2_strip_move.w = 0x100;
        odin2_strip_move.h = 8;
        odin2_strip_move.sx = 0x300;
        odin2_strip_move.sy = 0;
        AddPrim(&D_801517C0->tail[5], &odin2_strip_move);
        t->state = -1;
    }
    t->frame++;
}

/* The effect's timeline. */
void odin2_timeline_task(void)
{
    BattleTask *tasks = D_80162978;
    Odin2Task *t = (Odin2Task *)&tasks[D_8015169C];
    Odin2Task *s;
    int f;

    CompMatrix(&D_800FA63C.m, &odin2_frame, &odin2_view);
    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 10) {
        if (!f) {
            D_800F5B70 = 0;
            D_800F5B71 = 0;
            D_800F5B72 = 0;
            battle_ease_start(0x1000, 10);
            battle_queue_store_image(&odin2_kept_area, odin2_strip);
        }
        if (f == 9)
            D_800F8380 |= 0xF;
    } else if ((f -= 10) < 50) {
        if (!f) {
            s = (Odin2Task *)&tasks[battle_task_start(odin2_row_task)];
            s->pos.vx = 0;
            s->pos.vy = 0;
            s->pos.vz = -5000;
            s = (Odin2Task *)&tasks[battle_task_start(odin2_back_task)];
            s->pos.vx = 0;
            s->pos.vy = 0;
            s->pos.vz = -5000;
            battle_sound(0x22, 0x40, 0x239, 0x23A, 0x23B);
        }
    } else if ((f -= 50) < 25) {
    } else if ((f -= 25) < 40) {
        if (!f) {
            battle_task_start(odin2_ring_task);
            s = (Odin2Task *)&tasks[battle_task_start(odin2_slide_task)];
            s->pos.vy = -70;
            s->pos.vx = 0;
            s->pos.vz = -904;
        }
    } else if ((f -= 40) < 20) {
    } else if ((f -= 20) < 25) {
        if (!f)
            battle_sound(0x22, 0x40, 0x23C, 0x23D, 0x23E);
    } else if ((f -= 25) < 35) {
        if (!f) {
            D_800F8380 &= 0xF0;
            battle_ease_start(0, 35);
            battle_queue_load_image(&odin2_back_area, odin2_strip);
        }
        if (f == 5) {
            odin2_negative();
            odin2_back_area.y += odin2_back_area.h;
            battle_queue_load_image(&odin2_back_area, odin2_strip);
        }
    } else if ((f -= 35) < 25) {
        if (f == 18) {
            battle_task_start(odin2_flash_task);
            odin2_toggle_targets();
        }
        if (f == 24)
            odin2_toggle_targets();
        if (f == 10)
            battle_sound(0x22, 0x40, 0x247, 0x248, 0x249);
    } else if ((f -= 25) < 15) {
        if (f == 8) {
            battle_task_start(odin2_flash_task);
            odin2_toggle_targets();
        }
        if (f == 14)
            odin2_toggle_targets();
        if (!f)
            battle_sound(0x22, 0x40, 0x247, 0x248, 0x249);
    } else if ((f -= 15) < 15) {
        if (f == 8) {
            battle_task_start(odin2_flash_task);
            odin2_toggle_targets();
        }
        if (f == 14) {
            D_800F5B70 = 0;
            D_800F5B71 = 0;
            D_800F5B72 = 0;
            D_800F5B74 = 0x800;
            s = (Odin2Task *)&tasks[battle_task_start(odin2_cutter_task)];
            s->state = 0;
            odin2_toggle_targets();
        }
        if (!f)
            battle_sound(0x22, 0x40, 0x247, 0x248, 0x249);
    } else if ((f -= 15) < 0) {
    } else if (f < odin2_cut_frames) {
        if (f == odin2_cut_frames - 1)
            D_800F5B74 = 0;
    } else if ((f -= odin2_cut_frames) < 15) {
        if (!f)
            battle_sound(0x22, 0x40, 0x24A, 0x24B, 0x24C);
    } else {
        t->state = -1;
    }
    t->frame++;
}

#ifdef NON_MATCHING
/* One move: the game copies the targets into $a0 before the count's x 15, this C after (a handful of orders tried). */
void odin2_begin(int targets, int attacker)
{
    SVECTOR mid;

    battle_queue_tim(odin2_tim, 0, 0, 0);
    odin2_script_vars[1] = odin2_cut_frames = battle_count_targets(targets) * 15;
    odin2_targets = targets;
    battle_targets_middle(targets, &mid);
    if (mid.vz > D_801518E4[attacker].node.pos.vz) {
        odin2_frame.t[2] = mid.vz - 5000;
    } else {
        odin2_turn.vy = 0x800;
        odin2_frame.t[2] = mid.vz + 5000;
    }
    RotMatrixYXZ(&odin2_turn, &odin2_frame);
    D_80162978[battle_task_start(odin2_timeline_task)].t.state = 0;
    battle_task_start(odin2_rider_task);
    if (rand() & 0x100)
        odin2_camera_start(odin2_script_a, &odin2_frame, attacker);
    else
        odin2_camera_start(odin2_script_b, &odin2_frame, attacker);
}
#else
INCLUDE_ASM("asm/magic/odin2/nonmatchings/odin2", odin2_begin);
#endif
