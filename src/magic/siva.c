/* MAGIC/SIVA.BIN, Shiva: switch tables to 0x801B0054, the code to 0x801B4B1C, then its texture, models, sprites and
 * camera scripts to 0x801F0394, then bss. GCC 2.6.3, ASPSX 2.34 (indexed loads fold into the symbol), --expand-div
 * (the camera's divides carry break checks), -G0. */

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
    unsigned short frame, clut;
} BattleSpriteSet;

typedef struct {
    short state, frame;
} SivaTask;

/* The eye or the point it looks at (siva_eye, siva_look), as the camera script drives it. */
typedef struct {
    short op;     /* the word running; 9 not driven */
    short frames; /* left of it */
    int dist, step; /* word 3: from the other point; word 5: the ease, 0-0x1000 */
    short actor, bone; /* hung on, -1 none */
    SVECTOR pos;
    SVECTOR base; /* word 4: the acceleration */
    SVECTOR vel;
    short curve; /* word 5's, as siva_ease takes it */
} SivaCamPoint;

/* The camera script's task. */
typedef struct {
    short state, frame;
    short pad4[4];
    short *pc;
    MATRIX *space; /* what the points are placed under, or none */
    short actor;   /* word 6's actor 0 */
} SivaCamera;

/* A record of the file's pool (12 bytes, siva_pool[500]; siva_pool_add hands out the next, its function called with it
 * each frame): a sparkle. */
typedef struct {
    short state, frame;
    SVECTOR pos;
} SivaBit;

/* A shard of the snow (24 bytes, siva_shards[200]): moved by the forces whose bits are in mask, drawn by draw from
 * where it goes to where it was; life 0 free. */
typedef struct {
    short mask, life;
    SVECTOR pos;
    SVECTOR vel;
    void (*draw)(SVECTOR *pos, SVECTOR *was, int life);
} SivaShard;

/* A force on the shards (20 bytes; the list siva_forces points to ends with kind -1): 1 a push away from pos
 * stronger along vec, 2 a pull to pos scaled by vec, 3 a wind vec, 4 a swirl about pos around vec. */
typedef struct {
    short kind, frame;
    SVECTOR pos;
    SVECTOR vec;
} SivaForce;

/* A task the file starts: a place, a turn (or a velocity), the matrix it's drawn on and a scale. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR rot;
    MATRIX *m;
    short scale;
    short x1A;
} SivaPart;

/* libgpu's two-colour line. */
typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char r1, g1, b1, pad;
    short x1, y1;
} LINE_G2;

/* An ice block's polygons, after its vertices (byte offsets into them): textured triangles, then quads, each with its
 * own colour, page and CLUT. */
typedef struct {
    short v[3];
    unsigned short tpage;
    unsigned int rgbc;
    unsigned int uv0; /* and the CLUT */
    unsigned short uv1, uv2;
} SivaFT3;

typedef struct {
    short v[4];
    unsigned int rgbc;
    unsigned int uv0; /* and the CLUT */
    unsigned short uv1, uv2, uv3, tpage;
} SivaFT4;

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
#define gte_stflg(p) (*(long *)(p) = gte_read_ctrl(31))
#define gte_stopz(p) (*(long *)(p) = gte_read(24))
#define gte_stotz(p) (*(long *)(p) = gte_read(7))
#define gte_stsxy(p) (*(unsigned int *)(p) = gte_read(14))
#define gte_stsxy3(r0, r1, r2)                                                                                         \
    (*(unsigned int *)(r0) = gte_read(12), *(unsigned int *)(r1) = gte_read(13), *(unsigned int *)(r2) = gte_read(14))
#define gte_ldrgb(p) gte_write(6, *(unsigned int *)(p))
#define gte_lddp(v) gte_write(8, (v))
#define gte_strgb(p) (*(unsigned int *)(p) = gte_read(22))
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
#endif

/* The scratchpad as each part uses it, through the file's pointers to it. */
typedef struct {
    VECTOR scale;
    MATRIX m;
} SivaScalePad;
typedef struct {
    SVECTOR v;
    VECTOR scale;
    MATRIX m;
} SivaIciclePad;
typedef struct {
    SVECTOR v;
    MATRIX m;
} SivaTurnPad;
typedef struct {
    SVECTOR v;
    VECTOR scale;
    MATRIX m, world;
} SivaBlockPad;
typedef struct {
    VECTOR a, b, n;
} SivaNormalPad;
typedef struct {
    SVECTOR v[3];
    SVECTOR pad18;
    SVECTOR mid;
} SivaTriPad;

/* A piece of a shattered ice block (32 bytes, siva_pieces): flies at vel, slowing; rot and spin unused. */
typedef struct {
    SVECTOR pos;
    SVECTOR vel;
    SVECTOR rot;
    SVECTOR spin;
} SivaPiece;

VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
long RotTransPers3(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, long *sxy0, long *sxy1, long *sxy2, long *p, long *flag);
VECTOR *ApplyRotMatrix(SVECTOR *v0, VECTOR *v1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
void OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
void OuterProduct0(VECTOR *v0, VECTOR *v1, VECTOR *v2);
int VectorNormalS(VECTOR *v0, SVECTOR *v1);
int SquareRoot0(int a);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void SetPolyF4(void *p);
void SetLineG2(void *p);
void AddPrim(void *ot, void *p);
int rsin(int a);
int rand(void);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_matrix_relative(MATRIX *a, MATRIX *b, MATRIX *out);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_square_matrix(MATRIX *m);
BattleHitRequest *battle_new_hit_request(int kind);
void battle_ease_start(int to, int n);

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the screen's fade colour */
extern unsigned char D_800F8380;                         /* 8: the stage isn't drawn */
extern short D_80162084;                                 /* the projection's distance */
extern BattleVec D_80158D00, D_801031E8;                 /* the camera's eye and the point it looks at */

extern unsigned char siva_tim[];           /* the texture (a TIM) */
extern unsigned char siva_sparkle_book[];           /* the sparkle's flipbook: +4 its frame count */
extern unsigned char siva_mist_book[];           /* the mist's flipbook: +4 its frame count */
extern BattleSections siva_model;            /* the summon's model file */
extern int *siva_block_models[4];                   /* the four ice blocks' models */
extern SVECTOR siva_turn;                   /* the scene's turn: 0x800 when the targets stand nearer */
extern MATRIX siva_place;                    /* the scene: turned, at the targets */
extern MATRIX siva_sprite_m;                    /* a sprite's, under the camera */
extern short siva_script_a[], siva_script_b[];     /* the two camera scripts */
extern SivaForce siva_forces_snow[], siva_forces_bone[], siva_forces_icicles[]; /* the shards' forces, as the summon moves */
extern SivaTriPad *siva_tri_pad;
extern BattleSpriteSet siva_flake_set;           /* the snowflake */
extern SVECTOR siva_shard_vel;                   /* a new shard's velocity */
extern SVECTOR *siva_shard_pos;                  /* a new shard's place */
extern BattleDraw siva_frost_draw;                /* the ground's frost */
extern BattleDraw siva_ball_draw;                /* the ice ball */
extern BattleDraw siva_burst_draw;                /* the burst */
extern SivaScalePad *siva_burst_pad;
extern int siva_sparkle_acc;                       /* the icicles' sparkles, in 256ths */
extern BattleSpriteSet siva_sparkle_set;           /* the sparkle */
extern BattleDraw siva_icicle_draw;                /* the icicle */
extern SivaIciclePad *siva_icicle_pad;
extern int siva_icicle_next;                       /* the next of the icicles' matrices */
extern SivaTurnPad *siva_fling_pad;
extern SVECTOR siva_corners[4];                /* the ice blocks' corners */
extern SivaNormalPad *siva_normal_pad;
extern BattleDraw siva_block_draw;                /* the ice block */
extern SivaBlockPad *siva_block_pad;
extern BattleSpriteSet siva_mist_set;           /* the mist */
extern SivaScalePad *siva_mist_pad;
extern int siva_mist_next;                       /* the next of the mist's matrices */
extern SVECTOR siva_mist_turn;                   /* the mist's turn */
extern SivaTurnPad *siva_mist_turn_pad;
extern SVECTOR siva_bone_push;                   /* the push along bone 48 */
extern MATRIX *siva_bone_pad;
extern SVECTOR siva_hand_offset;                   /* the hand, off bone 47 */
extern SivaTurnPad *siva_hand_pad;
extern SVECTOR siva_summon_place;                   /* the summon's place in the scene */
extern SVECTOR *siva_summon_pad;
extern SivaCamPoint siva_eye, siva_look;  /* the eye, the point it looks at */
extern SivaCamPoint *siva_cam_point, *siva_cam_other; /* the one a word drives, the other */
extern MATRIX siva_icicle_ms[60];                /* the icicles' matrices, a ring */
extern MATRIX siva_block_ms[4];                 /* the ice blocks' */
extern MATRIX siva_mist_ms[60];                /* the mist's, a ring */
extern MATRIX siva_camera_m;                    /* the scene under the camera */
extern int siva_targets;                       /* the targets */
extern SVECTOR siva_hand; /* the hand; the camera script's variables -1 to -3 are its z, y, x */
extern SivaShard siva_shards[200];
extern SivaForce *siva_forces;                /* the shards' forces */
extern SivaBit siva_pool[500];
extern void (*siva_pool_fns[500])(SivaBit *b);
extern MATRIX siva_piece_ms[616];               /* the ice blocks' pieces' matrices */
extern SivaPiece siva_pieces[616];            /* the ice blocks' pieces */

int siva_ease(int x, int curve);
int siva_script_word(short **pc);
void siva_camera_task(void);
void siva_camera_start(short *pc, MATRIX *space, int actor);
unsigned int *siva_draw_block(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p);
unsigned int *siva_draw_shattered(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p, MATRIX *m);
void siva_shard_forces(SivaShard *s);
int siva_shards_run(void);
void siva_shards_clear(void);
SivaShard *siva_shard_add(SVECTOR *pos, SVECTOR *vel, int life);
void siva_pool_clear(void);
SivaBit *siva_pool_add(void (*fn)(SivaBit *b));
void siva_pool_task(void);
void siva_set_forces(SivaForce *forces);
void siva_draw_flake(SVECTOR *pos);
void siva_draw_tile(SVECTOR *pos, SVECTOR *was, int life);
void siva_snow_task(void);
void siva_frost_task(void);
void siva_ball_task(void);
void siva_burst_task(void);
void siva_ball_start_task(void);
void siva_sparkle(SivaBit *b);
void siva_icicle_task(void);
void siva_icicles_task(void);
int siva_pieces_init(int *model, int n);
void siva_pieces_move(int *model, int first, MATRIX *m, MATRIX *world);
void siva_block_task(void);
void siva_blocks_task(void);
void siva_mist_task(void);
void siva_mists_task(void);
void siva_bone_forces_task(void);
void siva_timeline_task(void);
void siva_place_task(void);
void siva_begin(int targets, int attacker);

BattleSections *siva_start(int targets, int attacker)
{
    siva_begin(targets, attacker);
    return &siva_model;
}

/* A matrix at pos under the camera, scaled, pushed push units away from the eye; set as the GTE's. */
MATRIX *siva_sprite_matrix(SVECTOR *pos, short scale, int push)
{
    VECTOR n;
    long flag;

    siva_sprite_m.m[0][0] = siva_sprite_m.m[1][1] = siva_sprite_m.m[2][2] = scale;
    SetRotMatrix(&siva_camera_m);
    SetTransMatrix(&siva_camera_m);
    RotTrans(pos, (VECTOR *)siva_sprite_m.t, &flag);
    if (push) {
        VectorNormal((VECTOR *)siva_sprite_m.t, &n);
        siva_sprite_m.t[0] += push * n.vx >> 12;
        siva_sprite_m.t[1] += push * n.vy >> 12;
        siva_sprite_m.t[2] += push * n.vz >> 12;
    }
    SetRotMatrix(&siva_sprite_m);
    SetTransMatrix(&siva_sprite_m);
    return &siva_sprite_m;
}

/* The script's next word: below zero, one of the variables. */
int siva_script_word(short **pc)
{
    int v = *(*pc)++;

    if (v < 0)
        v = (&siva_hand.pad)[-v];
    return v;
}

#ifdef NON_MATCHING
/* Two registers: the game folds from x in a0 where the other way starts, this C from its copy x0 (as ifleet_ease). */
/* x (0-0x1000) folded through a sine curve >> 8 times (the other way below zero), blended with x by the low byte. */
int siva_ease(int x, int curve)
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
INCLUDE_ASM("asm/magic/siva/nonmatchings/siva", siva_ease);
#endif

void siva_camera_task(void)
{
    SivaCamera *t = (SivaCamera *)&D_80162978[D_8015169C];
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
        siva_look.actor = siva_eye.actor = -1;
        siva_eye.frames = 0;
        siva_look.frames = 0;
        t->frame = 1;
    }
    while (!siva_eye.frames || !siva_look.frames) {
        op = *t->pc++;
        if (op & 0x40) {
            siva_cam_point = &siva_eye;
            siva_cam_other = &siva_look;
        } else {
            siva_cam_point = &siva_look;
            siva_cam_other = &siva_eye;
        }
        siva_cam_point->op = op & 0xFF3F;
        switch ((short)(op & 0xFF3F)) {
        case 1:
            siva_cam_point->pos.vx = *t->pc++;
            siva_cam_point->pos.vy = *t->pc++;
            siva_cam_point->pos.vz = *t->pc++;
            break;
        case 2:
            siva_cam_point->frames = siva_script_word(&t->pc);
            siva_cam_point->vel.vx = (*t->pc++ - siva_cam_point->pos.vx) / siva_cam_point->frames;
            siva_cam_point->vel.vy = (*t->pc++ - siva_cam_point->pos.vy) / siva_cam_point->frames;
            siva_cam_point->vel.vz = (*t->pc++ - siva_cam_point->pos.vz) / siva_cam_point->frames;
            break;
        case 3:
            d->vx = siva_cam_other->pos.vx - siva_cam_point->pos.vx;
            d->vy = siva_cam_other->pos.vy - siva_cam_point->pos.vy;
            d->vz = siva_cam_other->pos.vz - siva_cam_point->pos.vz;
            siva_cam_point->dist = SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz);
            siva_cam_point->base = siva_cam_point->pos;
            siva_cam_point->frames = siva_script_word(&t->pc);
            d->vx = *t->pc++;
            d->vy = *t->pc++;
            d->vz = *t->pc++;
            siva_cam_point->vel.vx = (d->vx - siva_cam_point->pos.vx) / siva_cam_point->frames;
            siva_cam_point->vel.vy = (d->vy - siva_cam_point->pos.vy) / siva_cam_point->frames;
            siva_cam_point->vel.vz = (d->vz - siva_cam_point->pos.vz) / siva_cam_point->frames;
            if (siva_cam_other->op == 2) {
                p->vx = siva_cam_other->pos.vx + siva_cam_other->vel.vx * siva_cam_other->frames;
                p->vy = siva_cam_other->pos.vy + siva_cam_other->vel.vy * siva_cam_other->frames;
                p->vz = siva_cam_other->pos.vz + siva_cam_other->vel.vz * siva_cam_other->frames;
            } else {
                p->vx = siva_cam_other->pos.vx;
                p->vy = siva_cam_other->pos.vy;
                p->vz = siva_cam_other->pos.vz;
            }
            d->vx -= p->vx;
            d->vy -= p->vy;
            d->vz -= p->vz;
            siva_cam_point->step = (SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz) - siva_cam_point->dist) /
                               siva_cam_point->frames;
            break;
        case 4:
            siva_cam_point->frames = siva_script_word(&t->pc);
            d->vx = *t->pc++ - siva_cam_point->pos.vx;
            d->vy = *t->pc++ - siva_cam_point->pos.vy;
            d->vz = *t->pc++ - siva_cam_point->pos.vz;
            siva_cam_point->base.vx = (d->vx - siva_cam_point->vel.vx * siva_cam_point->frames) * 2 /
                                  (siva_cam_point->frames * siva_cam_point->frames);
            siva_cam_point->base.vy = (d->vy - siva_cam_point->vel.vy * siva_cam_point->frames) * 2 /
                                  (siva_cam_point->frames * siva_cam_point->frames);
            siva_cam_point->base.vz = (d->vz - siva_cam_point->vel.vz * siva_cam_point->frames) * 2 /
                                  (siva_cam_point->frames * siva_cam_point->frames);
            break;
        case 5:
            siva_cam_point->frames = siva_script_word(&t->pc);
            siva_cam_point->curve = *t->pc++;
            siva_cam_point->dist = 0;
            siva_cam_point->base.vx = siva_cam_point->pos.vx;
            siva_cam_point->base.vy = siva_cam_point->pos.vy;
            siva_cam_point->base.vz = siva_cam_point->pos.vz;
            siva_cam_point->step = 0x1000 / siva_cam_point->frames;
            siva_cam_point->vel.vx = *t->pc++ - siva_cam_point->pos.vx;
            siva_cam_point->vel.vy = *t->pc++ - siva_cam_point->pos.vy;
            siva_cam_point->vel.vz = *t->pc++ - siva_cam_point->pos.vz;
            break;
        case 6:
            if (!(siva_cam_point->actor = *t->pc++))
                siva_cam_point->actor = t->actor;
            siva_cam_point->bone = *t->pc++;
            break;
        case 7:
            siva_cam_point->actor = -1;
            break;
        case 0:
        case 9:
            siva_cam_point->frames = siva_script_word(&t->pc);
            break;
        case 8:
            D_80162084 = *t->pc++;
            break;
        default:
            t->state = -1;
            return;
        }
    }
    siva_cam_point = &siva_eye;
    siva_cam_other = &siva_look;
    for (i = 0; i < 2; i++) {
        switch (siva_cam_point->op) {
        case 4:
            siva_cam_point->vel.vx += siva_cam_point->base.vx;
            siva_cam_point->vel.vy += siva_cam_point->base.vy;
            siva_cam_point->vel.vz += siva_cam_point->base.vz;
        case 2:
            siva_cam_point->pos.vx += siva_cam_point->vel.vx;
            siva_cam_point->pos.vy += siva_cam_point->vel.vy;
            siva_cam_point->pos.vz += siva_cam_point->vel.vz;
            break;
        case 3:
            siva_cam_point->base.vx += siva_cam_point->vel.vx;
            siva_cam_point->base.vy += siva_cam_point->vel.vy;
            siva_cam_point->base.vz += siva_cam_point->vel.vz;
            siva_cam_point->dist += siva_cam_point->step;
            v->vx = siva_cam_other->pos.vx - siva_cam_point->base.vx;
            v->vy = siva_cam_other->pos.vy - siva_cam_point->base.vy;
            v->vz = siva_cam_other->pos.vz - siva_cam_point->base.vz;
            VectorNormalS(v, d);
            siva_cam_point->pos.vx = siva_cam_other->pos.vx - (d->vx * siva_cam_point->dist >> 12);
            siva_cam_point->pos.vy = siva_cam_other->pos.vy - (d->vy * siva_cam_point->dist >> 12);
            siva_cam_point->pos.vz = siva_cam_other->pos.vz - (d->vz * siva_cam_point->dist >> 12);
            break;
        case 5:
            s = siva_cam_point->dist += siva_cam_point->step;
            s = siva_ease(s, siva_cam_point->curve);
            siva_cam_point->pos.vx = siva_cam_point->base.vx + (siva_cam_point->vel.vx * s >> 12);
            siva_cam_point->pos.vy = siva_cam_point->base.vy + (siva_cam_point->vel.vy * s >> 12);
            siva_cam_point->pos.vz = siva_cam_point->base.vz + (siva_cam_point->vel.vz * s >> 12);
            break;
        case 0:
        case 1:
            break;
        }
        siva_cam_point->frames--;
        siva_cam_point = &siva_look;
        siva_cam_other = &siva_eye;
    }
place:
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
    if (t->space) {
        if (siva_eye.op != 9) {
            SetRotMatrix(t->space);
            SetTransMatrix(t->space);
            if (siva_eye.actor == -1) {
                RotTrans(&siva_eye.pos, v, &flag);
                D_80158D00.x = v->vx;
                D_80158D00.y = v->vy;
                D_80158D00.z = v->vz;
            } else {
                ApplyRotMatrix(&siva_eye.pos, v);
                if (siva_eye.bone != -1) {
                    battle_bone_position(siva_eye.actor, siva_eye.bone, d);
                } else {
                    d->vx = D_801518E4[siva_eye.actor].node.pos.vx;
                    d->vy = D_801518E4[siva_eye.actor].node.pos.vy;
                    d->vz = D_801518E4[siva_eye.actor].node.pos.vz;
                }
                D_80158D00.x = v->vx + d->vx;
                D_80158D00.y = v->vy + d->vy;
                D_80158D00.z = v->vz + d->vz;
                SetRotMatrix(t->space);
                SetTransMatrix(t->space);
            }
        }
        if (siva_look.op == 9)
            return;
        if (siva_look.actor == -1) {
            RotTrans(&siva_look.pos, v, &flag);
            D_801031E8.x = v->vx;
            D_801031E8.y = v->vy;
            D_801031E8.z = v->vz;
        } else {
            ApplyRotMatrix(&siva_look.pos, v);
            if (siva_look.bone != -1) {
                battle_bone_position(siva_look.actor, siva_look.bone, d);
            } else {
                d->vx = D_801518E4[siva_look.actor].node.pos.vx;
                d->vy = D_801518E4[siva_look.actor].node.pos.vy;
                d->vz = D_801518E4[siva_look.actor].node.pos.vz;
            }
            D_801031E8.x = v->vx + d->vx;
            D_801031E8.y = v->vy + d->vy;
            D_801031E8.z = v->vz + d->vz;
        }
    } else {
        if (siva_eye.op != 9)
            *(SVECTOR *)&D_80158D00 = siva_eye.pos;
        if (siva_look.op != 9)
            *(SVECTOR *)&D_801031E8 = siva_look.pos;
    }
}


void siva_camera_start(short *pc, MATRIX *space, int actor)
{
    SivaCamera *t = (SivaCamera *)&D_80162978[battle_task_start(siva_camera_task)];

    t->pc = pc;
    t->space = space;
    t->actor = actor;
}

/* Draws an ice block (a model part as battle_draw_part takes it, its polygons carrying their own colour and page)
 * into ot, each polygon at its average depth >> (14 - depth): its textured triangles, then its quads. */
#ifdef NON_MATCHING
/* Registers throughout: the game keeps the packet in a3 and its fields off a second pointer, this C the other way
 * round (as alex_draw_part and knights_draw_part). */
unsigned int *siva_draw_block(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p)
{
    long flag, opz, otz;
    unsigned char *verts;
    union {
        short *s;
        SivaFT3 *ft3;
        SivaFT4 *ft4;
    } at;
    SVECTOR *v0, *v1, *v2;
    int i, n;

    verts = (unsigned char *)d->model + 4;
    at.s = (short *)(verts + *(int *)d->model);
    n = *at.s;
    at.s += 2;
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
        gte_nclip();
        if (flag & 0x60000)
            continue;
        gte_stopz(&opz);
        if (opz <= 0)
            continue;
        gte_avsz3();
        ((POLY_FT3 *)p)->tag = 0x07000000;
        gte_stotz(&otz);
        /* the game takes the depth's entry as a pointer to a tag and links the polygon in after it */
        addPrim(((unsigned int **)ot)[otz >> (14 - depth)], p);
        gte_stsxy3(&((POLY_FT3 *)p)->x0, &((POLY_FT3 *)p)->x1, &((POLY_FT3 *)p)->x2);
        ((POLY_FT3 *)p)->tpage = at.ft3->tpage;
        *(unsigned int *)&((POLY_FT3 *)p)->r0 = at.ft3->rgbc;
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
    for (i = 0; i < n; i++, at.ft4++) {
        gte_ldv3(v0, v1, v2);
        gte_rtpt();
        v0 = (SVECTOR *)(verts + at.ft4[1].v[0]);
        v1 = (SVECTOR *)(verts + at.ft4[1].v[1]);
        v2 = (SVECTOR *)(verts + at.ft4[1].v[2]);
        gte_stflg(&flag);
        gte_nclip();
        if (flag & 0x60000)
            continue;
        gte_stopz(&opz);
        if (opz < 0)
            continue;
        gte_stsxy3(&((POLY_FT4 *)p)->x0, &((POLY_FT4 *)p)->x1, &((POLY_FT4 *)p)->x2);
        gte_ldv0(verts + at.ft4->v[3]);
        gte_rtps();
        gte_stsxy(&((POLY_FT4 *)p)->x3);
        gte_avsz4();
        gte_stotz(&otz);
        ((POLY_FT4 *)p)->tag = 0x09000000;
        addPrim(((unsigned int **)ot)[otz >> (14 - depth)], p);
        *(unsigned int *)&((POLY_FT4 *)p)->r0 = at.ft4->rgbc;
        *(unsigned int *)&((POLY_FT4 *)p)->u0 = at.ft4->uv0;
        *(unsigned short *)&((POLY_FT4 *)p)->u1 = at.ft4->uv1;
        *(unsigned short *)&((POLY_FT4 *)p)->u2 = at.ft4->uv2;
        *(unsigned short *)&((POLY_FT4 *)p)->u3 = at.ft4->uv3;
        ((POLY_FT4 *)p)->tpage = at.ft4->tpage;
        p = (unsigned int *)((POLY_FT4 *)p + 1);
    }
    return p;
}
#else
INCLUDE_ASM("asm/magic/siva/nonmatchings/siva", siva_draw_block);
#endif

/* Draws an ice block shattered: each triangle about its middle on its own matrix (m, one per triangle), both faces,
 * semi-transparent and shaded by d->shade. */
#ifdef NON_MATCHING
/* Registers throughout, as siva_draw_block (two instructions short besides). */
unsigned int *siva_draw_shattered(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p, MATRIX *m)
{
    long flag, otz;
    unsigned char *verts;
    SivaFT3 *at;
    SVECTOR *v0, *v1, *v2;
    int i, n;

    verts = (unsigned char *)d->model + 4;
    at = (SivaFT3 *)(verts + *(int *)d->model);
    n = *(short *)at;
    at = (SivaFT3 *)((short *)at + 2);
    v0 = (SVECTOR *)(verts + at->v[0]);
    v1 = (SVECTOR *)(verts + at->v[1]);
    v2 = (SVECTOR *)(verts + at->v[2]);
    for (i = 0; i < n; i++, at++) {
        siva_tri_pad->mid.vx = (v0->vx + v1->vx + v2->vx) / 3;
        siva_tri_pad->mid.vy = (v0->vy + v1->vy + v2->vy) / 3;
        siva_tri_pad->mid.vz = (v0->vz + v1->vz + v2->vz) / 3;
        siva_tri_pad->v[0].vx = v0->vx - siva_tri_pad->mid.vx;
        siva_tri_pad->v[0].vy = v0->vy - siva_tri_pad->mid.vy;
        siva_tri_pad->v[0].vz = v0->vz - siva_tri_pad->mid.vz;
        siva_tri_pad->v[1].vx = v1->vx - siva_tri_pad->mid.vx;
        siva_tri_pad->v[1].vy = v1->vy - siva_tri_pad->mid.vy;
        siva_tri_pad->v[1].vz = v1->vz - siva_tri_pad->mid.vz;
        siva_tri_pad->v[2].vx = v2->vx - siva_tri_pad->mid.vx;
        siva_tri_pad->v[2].vy = v2->vy - siva_tri_pad->mid.vy;
        siva_tri_pad->v[2].vz = v2->vz - siva_tri_pad->mid.vz;
        gte_SetRotMatrix(m);
        gte_SetTransMatrix(m);
        m++;
        gte_ldv3(&siva_tri_pad->v[0], &siva_tri_pad->v[1], &siva_tri_pad->v[2]);
        gte_rtpt();
        v0 = (SVECTOR *)(verts + at[1].v[0]);
        v1 = (SVECTOR *)(verts + at[1].v[1]);
        v2 = (SVECTOR *)(verts + at[1].v[2]);
        gte_stflg(&flag);
        if (flag & 0x60000)
            continue;
        gte_avsz3();
        ((POLY_FT3 *)p)->tag = 0x07000000;
        gte_stotz(&otz);
        addPrim(((unsigned int **)ot)[otz >> (14 - depth)], p);
        gte_stsxy3(&((POLY_FT3 *)p)->x0, &((POLY_FT3 *)p)->x1, &((POLY_FT3 *)p)->x2);
        ((POLY_FT3 *)p)->tpage = at->tpage | 0x20;
        gte_ldrgb(&at->rgbc);
        gte_lddp(d->shade);
        gte_dpcs();
        gte_strgb(&((POLY_FT3 *)p)->r0);
        ((POLY_FT3 *)p)->code = 0x26;
        *(unsigned int *)&((POLY_FT3 *)p)->u0 = at->uv0;
        *(unsigned short *)&((POLY_FT3 *)p)->u1 = at->uv1;
        *(unsigned short *)&((POLY_FT3 *)p)->u2 = at->uv2;
        p = (unsigned int *)((POLY_FT3 *)p + 1);
    }
    return p;
}
#else
INCLUDE_ASM("asm/magic/siva/nonmatchings/siva", siva_draw_shattered);
#endif

/* Turns a shard's velocity by the forces it answers to. */
void siva_shard_forces(SivaShard *s)
{
    SVECTOR *n = (SVECTOR *)0x1F800000;
    VECTOR *d = (VECTOR *)0x1F800008;
    VECTOR *v = (VECTOR *)0x1F800018;
    int i, len, dot, k;

    for (i = 0; siva_forces[i].kind != -1; i++) {
        if (!((s->mask >> i) & 1))
            continue;
        switch (siva_forces[i].kind) {
        case 0:
            break;
        case 1:
            d->vx = s->pos.vx - siva_forces[i].pos.vx;
            d->vy = s->pos.vy - siva_forces[i].pos.vy;
            d->vz = s->pos.vz - siva_forces[i].pos.vz;
            while ((d->vx < 0 ? -d->vx : d->vx) > 0x7FFF || (d->vy < 0 ? -d->vy : d->vy) > 0x7FFF ||
                   (d->vz < 0 ? -d->vz : d->vz) > 0x7FFF) {
                d->vx /= 2;
                d->vy /= 2;
                d->vz /= 2;
            }
            len = VectorNormalS(d, n);
            if (len <= 0)
                break;
            dot = n->vx * siva_forces[i].vec.vx + n->vy * siva_forces[i].vec.vy + n->vz * siva_forces[i].vec.vz;
            if (dot <= 0)
                break;
            k = (dot >> 8) / SquareRoot0(len);
            s->vel.vx += (siva_forces[i].vec.vx + n->vx) * k >> 10;
            s->vel.vy += (siva_forces[i].vec.vy + n->vy) * k >> 10;
            s->vel.vz += (siva_forces[i].vec.vz + n->vz) * k >> 10;
            break;
        case 2:
            d->vx = siva_forces[i].pos.vx - s->pos.vx;
            d->vy = siva_forces[i].pos.vy - s->pos.vy;
            d->vz = siva_forces[i].pos.vz - s->pos.vz;
            VectorNormalS(d, n);
            s->vel.vx += n->vx * siva_forces[i].vec.vx >> 12;
            s->vel.vy += n->vy * siva_forces[i].vec.vy >> 12;
            s->vel.vz += n->vz * siva_forces[i].vec.vz >> 12;
            break;
        case 3:
            s->vel.vx += siva_forces[i].vec.vx;
            s->vel.vy += siva_forces[i].vec.vy;
            s->vel.vz += siva_forces[i].vec.vz;
            break;
        case 4:
            d->vx = siva_forces[i].pos.vx - s->pos.vx;
            d->vy = siva_forces[i].pos.vy - s->pos.vy;
            d->vz = siva_forces[i].pos.vz - s->pos.vz;
            VectorNormal(d, d);
            v->vx = siva_forces[i].vec.vx;
            v->vy = siva_forces[i].vec.vy;
            v->vz = siva_forces[i].vec.vz;
            OuterProduct12(d, v, d);
            s->vel.vx += d->vx >> 4;
            s->vel.vy += d->vy >> 4;
            s->vel.vz += d->vz >> 4;
            break;
        }
    }
}

/* Unused: a white dot at pos. */
void siva_draw_dot_unused(SVECTOR *pos)
{
    POLY_F4 *p = D_80163C74;
    long dummy, flag;
    int z;

    z = RotTransPers(pos, (long *)&p->x0, &dummy, &flag);
    if (!(flag & 0x60000)) {
        SetPolyF4(p);
        p->r0 = 0xFF;
        p->g0 = 0xFF;
        p->b0 = 0xFF;
        p->code |= 2;
        *(int *)&p->x1 = *(int *)&p->x0 + 2;
        *(int *)&p->x2 = *(int *)&p->x0 + 0x20000;
        *(int *)&p->x3 = *(int *)&p->x0 + 0x20002;
        AddPrim(&D_801517C0->ot[z >> 2], p);
        p++;
    }
    D_80163C74 = p;
}

/* Unused: a line from a shard's place to where it was, white fading to grey. */
void siva_draw_line_unused(SVECTOR *pos, SVECTOR *was)
{
    LINE_G2 *l = D_80163C74;
    long dummy, flag;
    int z;

    z = RotTransPers3(pos, pos, was, (long *)&l->x0, (long *)&l->x0, (long *)&l->x1, &dummy, &flag);
    if (!(flag & 0x60000)) {
        SetLineG2(l);
        l->r0 = 0xFF;
        l->g0 = 0xFF;
        l->b0 = 0xFF;
        l->r1 = 0x80;
        l->g1 = 0x80;
        l->b1 = 0x80;
        l->code |= 2;
        AddPrim(&D_801517C0->ot[z >> 2], l);
        l++;
    }
    D_80163C74 = l;
}

/* Moves and draws the shards; a shard ends with its life, or once it leaves the 40000 square or rises above the
 * ground. Returns how many there were. */
int siva_shards_run(void)
{
    int live = 0;
    SVECTOR *next = (SVECTOR *)0x1F800000;
    int i;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    for (i = 0; i < 200; i++) {
        if (!siva_shards[i].life)
            continue;
        if (!D_80062D98)
            siva_shard_forces(&siva_shards[i]);
        next->vx = siva_shards[i].pos.vx + siva_shards[i].vel.vx;
        next->vy = siva_shards[i].pos.vy + siva_shards[i].vel.vy;
        next->vz = siva_shards[i].pos.vz + siva_shards[i].vel.vz;
        siva_shards[i].draw(next, &siva_shards[i].pos, siva_shards[i].life);
        if (!D_80062D98) {
            siva_shards[i].pos = *next;
            siva_shards[i].vel.vx -= siva_shards[i].vel.vx >> 2;
            siva_shards[i].vel.vy -= siva_shards[i].vel.vy >> 2;
            siva_shards[i].vel.vz -= siva_shards[i].vel.vz >> 2;
            siva_shards[i].life--;
            if (siva_shards[i].pos.vx < -20000 || siva_shards[i].pos.vx > 20000 || siva_shards[i].pos.vz < -20000 ||
                siva_shards[i].pos.vz > 20000 || siva_shards[i].pos.vy > 0)
                siva_shards[i].life = 0;
        }
        live++;
    }
    return live;
}

void siva_shards_clear(void)
{
    int i;

    for (i = 0; i < 200; i++)
        siva_shards[i].life = 0;
}

SivaShard *siva_shard_add(SVECTOR *pos, SVECTOR *vel, int life)
{
    int i;

    for (i = 0; i < 200; i++) {
        if (!siva_shards[i].life) {
            siva_shards[i].pos = *pos;
            siva_shards[i].vel = *vel;
            siva_shards[i].mask = -1;
            siva_shards[i].life = life;
            return &siva_shards[i];
        }
    }
    return 0;
}

SivaForce *siva_force_add_unused(int kind)
{
    int i;

    for (i = 0; i < 5; i++) {
        if (!siva_forces[i].kind) {
            siva_forces[i].kind = kind;
            siva_forces[i].frame = 0;
            return &siva_forces[i];
        }
    }
    return 0;
}

void siva_pool_clear(void)
{
    int i;

    for (i = 0; i < 500; i++)
        siva_pool_fns[i] = 0;
}

SivaBit *siva_pool_add(void (*fn)(SivaBit *b))
{
    int i;

    for (i = 0; i < 500; i++) {
        if (!siva_pool_fns[i]) {
            siva_pool_fns[i] = fn;
            siva_pool[i].state = 0;
            siva_pool[i].frame = 0;
            return &siva_pool[i];
        }
    }
    return 0;
}

/* Runs the pool; ends once it's empty and the last task. */
void siva_pool_task(void)
{
    SivaTask *t = (SivaTask *)&D_80162978[D_8015169C];
    int i, live = 0;

    for (i = 0; i < 500; i++) {
        if (!siva_pool_fns[i])
            continue;
        siva_pool_fns[i](&siva_pool[i]);
        if (siva_pool[i].state == -1)
            siva_pool_fns[i] = 0;
        else
            live++;
    }
    if (!live && D_80162080 < 2)
        t->state = -1;
}

void siva_set_forces(SivaForce *forces)
{
    siva_forces = forces;
}

void siva_draw_flake(SVECTOR *pos)
{
    siva_sprite_matrix(pos, 0x1000, 0);
    D_80163C74 = battle_draw_sprite_set(&siva_flake_set, D_801517C0->ot, 12, D_80163C74);
}

/* A shard's draw: a 2x2 dot, brighter as its life runs out. */
void siva_draw_tile(SVECTOR *pos, SVECTOR *was, int life)
{
    TILE *p = D_80163C74;
    long dummy, flag;
    int z, c;

    SetRotMatrix(&siva_camera_m);
    SetTransMatrix(&siva_camera_m);
    z = RotTransPers(pos, (long *)&p->x0, &dummy, &flag);
    if (flag & 0x60000)
        return;
    c = (20 - life) * 8 + 20;
    c = c | c << 8 | c << 16;
    p->tag = 0x3000000;
    *(int *)&p->r0 = c | 0x62000000;
    *(int *)&p->w = 0x20002;
    AddPrim(&D_801517C0->ot[z >> 2], p);
    D_80163C74 = p + 1;
}

/* Throws up snow: a flake a frame for 165 frames, and from frame 105 on five dots a frame; ends with the last. */
void siva_snow_task(void)
{
    SivaTask *t = (SivaTask *)&D_80162978[D_8015169C];
    int i;

    if (!D_80062D98) {
        if (t->frame < 165) {
            for (i = 0; i < 1; i++) {
                siva_shard_pos->vx = rand() % 6000 - 3000;
                siva_shard_pos->vy = -5000;
                siva_shard_pos->vz = rand() % 6000 - 3000;
                siva_shard_add(siva_shard_pos, &siva_shard_vel, 100)->draw = siva_draw_flake;
            }
        }
        if (t->frame >= 105 && t->frame < 165) {
            for (i = 0; i < 5; i++) {
                siva_shard_pos->vx = rand() % 10000 - 5000;
                siva_shard_pos->vy = rand() % 10000 - 7000;
                siva_shard_pos->vz = rand() % 10000 - 5000;
                siva_shard_add(siva_shard_pos, &siva_shard_vel, 20)->draw = siva_draw_tile;
            }
        }
        t->frame++;
    }
    if (!siva_shards_run())
        t->state = -1;
}

/* The ground's frost: fades in over 30 frames, holds 50, fades out over 20. */
void siva_frost_task(void)
{
    SivaPart *t = (SivaPart *)&D_80162978[D_8015169C];
    int f = t->frame;

    if (f < 30) {
        f = (f << 12) / 30;
        siva_frost_draw.shade = 0x1000 - f;
    } else if ((f -= 30) < 50) {
        siva_frost_draw.shade = 0;
    } else if ((f -= 50) < 20) {
        f = (f << 12) / 20;
        siva_frost_draw.shade = f;
    } else {
        t->state = -1;
        return;
    }
    siva_sprite_matrix(&t->pos, 0x3000, 500);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&siva_frost_draw, &D_801517C0->tail[5], 0, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}

/* The ice ball at the hand: grows over 50 frames, then swells while it fades over 15. */
void siva_ball_task(void)
{
    SivaPart *t = (SivaPart *)&D_80162978[D_8015169C];
    int f = t->frame;
    int scale, s;

    if (f < 50) {
        siva_ball_draw.shade = 0;
        s = (f << 12) / 50;
        scale = (s * 0xB80 >> 12) + 0x80;
    } else if ((f -= 50) < 15) {
        siva_ball_draw.shade = s = (f << 12) / 15;
        s = siva_ease(s, 0x3C0);
        scale = (s * 0x3400 >> 12) + 0xC00;
    } else {
        t->state = -1;
        return;
    }
    siva_sprite_matrix(&siva_hand, scale, -500);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&siva_ball_draw, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}

/* A burst at the hand, turned by rot: shrinks from 3 over 10 frames, fading out over the first 8. */
void siva_burst_task(void)
{
    SivaPart *t = (SivaPart *)&D_80162978[D_8015169C];
    int f = t->frame;

    if (f < 8) {
        siva_burst_draw.shade = 0x1000 - (f << 12) / 8;
    } else if ((f -= 8) < 2) {
        siva_burst_draw.shade = 0;
    } else {
        t->state = -1;
        return;
    }
    RotMatrixYXZ(&t->rot, &siva_burst_pad->m);
    siva_burst_pad->m.t[0] = siva_hand.vx;
    siva_burst_pad->m.t[1] = siva_hand.vy;
    siva_burst_pad->m.t[2] = siva_hand.vz;
    f = (t->frame << 12) / 10;
    siva_burst_pad->scale.vx = siva_burst_pad->scale.vy = siva_burst_pad->scale.vz = (-(f * 0x3000) >> 12) + 0x3000;
    ScaleMatrix(&siva_burst_pad->m, &siva_burst_pad->scale);
    CompMatrix(&siva_camera_m, &siva_burst_pad->m, &siva_burst_pad->m);
    SetRotMatrix(&siva_burst_pad->m);
    SetTransMatrix(&siva_burst_pad->m);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&siva_burst_draw, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}

/* For 40 frames: the ice ball once, a burst at the hand every 4th frame. */
void siva_ball_start_task(void)
{
    BattleTask *tasks = D_80162978;
    SivaTask *t = (SivaTask *)&tasks[D_8015169C];
    SivaPart *k;

    if (D_80062D98)
        return;
    if (!t->frame) {
        k = (SivaPart *)&tasks[battle_task_start(siva_ball_task)];
        k->pos.vx = 0;
        k->pos.vy = -3000;
        k->pos.vz = 1000;
    }
    if (!(t->frame & 3)) {
        k = (SivaPart *)&tasks[battle_task_start(siva_burst_task)];
        k->pos.vx = siva_hand.vx;
        k->pos.vy = siva_hand.vy;
        k->pos.vz = siva_hand.vz;
        k->rot.vx = rand() & 0xFFF;
        k->rot.vy = rand() & 0xFFF;
        k->rot.vz = rand() & 0xFFF;
    }
    if (++t->frame >= 40)
        t->state = -1;
}

/* A pool bit: a sparkle's flipbook at pos, once through. */
void siva_sparkle(SivaBit *b)
{
    siva_sprite_matrix(&b->pos, 0x2000, 0);
    siva_sparkle_set.frame = b->frame;
    D_80163C74 = battle_draw_sprite_set(&siva_sparkle_set, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++b->frame >= siva_sparkle_book[4])
        b->state = -1;
}

/* An icicle: flies back along its velocity for 15 frames, shedding a sparkle every 1.6 frames. */
void siva_icicle_task(void)
{
    SivaPart *t = (SivaPart *)&D_80162978[D_8015169C];
    SivaBit *b;

    t->m->t[0] = t->pos.vx;
    t->m->t[1] = t->pos.vy;
    t->m->t[2] = t->pos.vz;
    CompMatrix(&siva_camera_m, t->m, &siva_icicle_pad->m);
    siva_icicle_pad->scale.vx = siva_icicle_pad->scale.vy = siva_icicle_pad->scale.vz = t->scale;
    ScaleMatrix(&siva_icicle_pad->m, &siva_icicle_pad->scale);
    SetRotMatrix(&siva_icicle_pad->m);
    SetTransMatrix(&siva_icicle_pad->m);
    D_80163C74 = battle_draw_part(&siva_icicle_draw, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= 15) {
        t->state = -1;
        return;
    }
    t->pos.vx -= t->rot.vx;
    t->pos.vy -= t->rot.vy;
    t->pos.vz -= t->rot.vz;
    for (siva_sparkle_acc += 0xA0; siva_sparkle_acc >= 0x100; siva_sparkle_acc -= 0x100) {
        b = siva_pool_add(siva_sparkle);
        b->pos.vx = t->pos.vx + (rand() % 200 - 100);
        b->pos.vy = t->pos.vy + (rand() % 200 - 100);
        b->pos.vz = t->pos.vz + (rand() % 200 - 100);
    }
}

/* For 30 frames, four icicles a frame, each flung out at a random turn and length and drawn along its flight. */
#ifdef NON_MATCHING
/* The game tests the loop once before it though the count starts at 0x400 (no form found that keeps the test). */
void siva_icicles_task(void)
{
    SivaTask *t = (SivaTask *)&D_80162978[D_8015169C];
    SivaPart *k;
    int n = 0x400;
    SVECTOR unused;

    if (D_80062D98)
        return;
    while (n >= 0x100) {
        k = (SivaPart *)&D_80162978[battle_task_start(siva_icicle_task)];
        k->pos.vx = 0;
        k->pos.vy = -3000;
        k->pos.vz = 1000;
        siva_fling_pad->v.vx = rand() & 0xFFF;
        siva_fling_pad->v.vy = 0x400;
        siva_fling_pad->v.vz = rand() % 1024 - 512;
        RotMatrixYXZ(&siva_fling_pad->v, &siva_fling_pad->m);
        siva_fling_pad->v.vx = rand() % 500 + 1500;
        siva_fling_pad->v.vy = 0;
        siva_fling_pad->v.vz = 0;
        ApplyMatrixSV(&siva_fling_pad->m, &siva_fling_pad->v, &k->rot);
        battle_look_matrix(&k->rot, &siva_icicle_ms[siva_icicle_next]);
        k->m = &siva_icicle_ms[siva_icicle_next];
        siva_icicle_next = (siva_icicle_next + 1) % 60;
        k->scale = rand() % 192 + 0x40;
        n -= 0x100;
    }
    if (++t->frame >= 30)
        t->state = -1;
}
#else
INCLUDE_ASM("asm/magic/siva/nonmatchings/siva", siva_icicles_task);
#endif

/* Sets up an ice block's pieces, one per triangle from n on: each at its triangle's middle, flung out along its
 * normal, with a random spin. Returns the next piece. */
int siva_pieces_init(int *model, int n)
{
    unsigned char *verts = (unsigned char *)(model + 1);
    short *tri = (short *)(verts + *model);
    int count = *tri, i;
    SVECTOR *a, *b, *c;

    tri += 2;
    for (i = 0; i < count; i++, tri += 10) {
        a = (SVECTOR *)(verts + tri[0]);
        b = (SVECTOR *)(verts + tri[1]);
        c = (SVECTOR *)(verts + tri[2]);
        siva_pieces[n].pos.vx = (a->vx + b->vx + c->vx) / 3;
        siva_pieces[n].pos.vy = (a->vy + b->vy + c->vy) / 3;
        siva_pieces[n].pos.vz = (a->vz + b->vz + c->vz) / 3;
        siva_normal_pad->a.vx = b->vx - a->vx;
        siva_normal_pad->a.vy = b->vy - a->vy;
        siva_normal_pad->a.vz = b->vz - a->vz;
        siva_normal_pad->b.vx = c->vx - b->vx;
        siva_normal_pad->b.vy = c->vy - b->vy;
        siva_normal_pad->b.vz = c->vz - b->vz;
        OuterProduct0(&siva_normal_pad->a, &siva_normal_pad->b, &siva_normal_pad->n);
        siva_pieces[n].vel.vx = (unsigned int)-siva_normal_pad->n.vx * 3 >> 7;
        siva_pieces[n].vel.vy = (unsigned int)-siva_normal_pad->n.vy * 3 >> 7;
        siva_pieces[n].vel.vz = (unsigned int)-siva_normal_pad->n.vz * 3 >> 7;
        siva_pieces[n].rot.vx = siva_pieces[n].rot.vy = siva_pieces[n].rot.vz = 0;
        siva_pieces[n].spin.vx = rand() % 256 - 128;
        siva_pieces[n].spin.vy = rand() % 256 - 128;
        siva_pieces[n].spin.vz = rand() % 256 - 128;
        n++;
    }
    return n;
}

/* Moves an ice block's pieces (from first on) a frame, slowing by an eighth, and sets each one's matrix: m moved to
 * the piece, under world. */
void siva_pieces_move(int *model, int first, MATRIX *m, MATRIX *world)
{
    int count = *(short *)((unsigned char *)model + *model + 4);
    int i;

    for (i = first; i < first + count; i++) {
        if (!D_80062D98) {
            siva_pieces[i].pos.vx += siva_pieces[i].vel.vx;
            siva_pieces[i].pos.vy += siva_pieces[i].vel.vy;
            siva_pieces[i].pos.vz += siva_pieces[i].vel.vz;
            siva_pieces[i].vel.vx = siva_pieces[i].vel.vx * 7 >> 3;
            siva_pieces[i].vel.vy = siva_pieces[i].vel.vy * 7 >> 3;
            siva_pieces[i].vel.vz = siva_pieces[i].vel.vz * 7 >> 3;
        }
        m->t[0] = siva_pieces[i].pos.vx;
        m->t[1] = siva_pieces[i].pos.vy;
        m->t[2] = siva_pieces[i].pos.vz;
        CompMatrix(world, m, &siva_piece_ms[i]);
    }
}

/* An ice block at a corner: grows over 5 frames, holds to 25, then shatters, its pieces flying off and fading over 30. */
void siva_block_task(void)
{
    SivaPart *t = (SivaPart *)&D_80162978[D_8015169C];
    int f, s;

    siva_block_draw.model = siva_block_models[t->state];
    f = t->frame;
    if (f < 25) {
        if (f < 5) {
            s = (f << 12) / 5;
            siva_block_pad->scale.vx = siva_block_pad->scale.vy = siva_block_pad->scale.vz = s * 0x1200 >> 12;
        } else {
            siva_block_pad->scale.vx = siva_block_pad->scale.vy = siva_block_pad->scale.vz = 0x1200;
        }
        CompMatrix(&siva_camera_m, t->m, &siva_block_pad->m);
        ScaleMatrix(&siva_block_pad->m, &siva_block_pad->scale);
        SetRotMatrix(&siva_block_pad->m);
        SetTransMatrix(&siva_block_pad->m);
        D_80163C74 = siva_draw_block(&siva_block_draw, D_801517C0->ot, 12, D_80163C74);
    } else if ((f -= 25) < 30) {
        s = (f << 12) / 30;
        if (!f) {
            siva_block_pad->scale.vx = siva_block_pad->scale.vy = siva_block_pad->scale.vz = 0x1200;
            ScaleMatrix(t->m, &siva_block_pad->scale);
        }
        RotMatrixYXZ(&t->pos, &siva_block_pad->m);
        if (!D_80062D98) {
            t->pos.vx += t->rot.vx;
            t->pos.vy += t->rot.vy;
            t->pos.vz += t->rot.vz;
        }
        CompMatrix(&siva_camera_m, t->m, &siva_block_pad->world);
        siva_pieces_move(siva_block_models[t->state], t->x1A, &siva_block_pad->m, &siva_block_pad->world);
        SetFarColor(0, 0, 0);
        siva_block_draw.shade = s;
        D_80163C74 = siva_draw_shattered(&siva_block_draw, D_801517C0->ot, 12, D_80163C74, &siva_piece_ms[t->x1A]);
    } else {
        t->state = -1;
        return;
    }
    if (!D_80062D98)
        t->frame++;
}

/* Starts the four ice blocks, one at each corner, and ends. */
void siva_blocks_task(void)
{
    SivaTask *t = (SivaTask *)&D_80162978[D_8015169C];
    SivaPart *k;
    int i, n;

    if (D_80062D98)
        return;
    n = 0;
    for (i = 0; i < 4; i++) {
        k = (SivaPart *)&D_80162978[battle_task_start(siva_block_task)];
        k->state = i;
        k->pos.vx = k->pos.vy = k->pos.vz = 0;
        k->rot.vx = rand() % 256 - 128;
        k->rot.vy = rand() % 256 - 128;
        k->rot.vz = rand() % 256 - 128;
        battle_look_matrix(&siva_corners[i], &siva_block_ms[i]);
        siva_block_ms[i].t[0] = siva_corners[i].vx;
        siva_block_ms[i].t[1] = siva_corners[i].vy;
        siva_block_ms[i].t[2] = siva_corners[i].vz;
        k->m = &siva_block_ms[i];
        k->x1A = n;
        n = siva_pieces_init(siva_block_models[i], n);
    }
    t->state = -1;
}

/* A mist puff's flipbook, once through, on its matrix. */
void siva_mist_task(void)
{
    SivaPart *t = (SivaPart *)&D_80162978[D_8015169C];

    CompMatrix(&siva_camera_m, t->m, &siva_mist_pad->m);
    battle_square_matrix(&siva_mist_pad->m);
    siva_mist_pad->scale.vx = siva_mist_pad->scale.vy = siva_mist_pad->scale.vz = t->scale;
    ScaleMatrix(&siva_mist_pad->m, &siva_mist_pad->scale);
    SetRotMatrix(&siva_mist_pad->m);
    SetTransMatrix(&siva_mist_pad->m);
    siva_mist_set.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&siva_mist_set, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= siva_mist_book[4])
        t->state = -1;
}

/* For 15 frames, a mist puff a frame about each corner. */
void siva_mists_task(void)
{
    SivaTask *t = (SivaTask *)&D_80162978[D_8015169C];
    SivaPart *k;
    int i;

    if (D_80062D98)
        return;
    for (i = 0; i < 4; i++) {
        k = (SivaPart *)&D_80162978[battle_task_start(siva_mist_task)];
        siva_mist_turn_pad->v.vx = siva_corners[i].vx + (rand() % 1600 - 800);
        siva_mist_turn_pad->v.vy = 0;
        siva_mist_turn_pad->v.vz = siva_corners[i].vz + (rand() % 1600 - 800);
        battle_look_matrix(&siva_mist_turn_pad->v, &siva_mist_ms[siva_mist_next]);
        RotMatrixYXZ(&siva_mist_turn, &siva_mist_turn_pad->m);
        MulMatrix(&siva_mist_ms[siva_mist_next], &siva_mist_turn_pad->m);
        siva_mist_ms[siva_mist_next].t[0] = siva_mist_turn_pad->v.vx;
        siva_mist_ms[siva_mist_next].t[1] = siva_mist_turn_pad->v.vy;
        siva_mist_ms[siva_mist_next].t[2] = siva_mist_turn_pad->v.vz;
        k->m = &siva_mist_ms[siva_mist_next];
        k->scale = rand() % 8192 + 0x4000;
        siva_mist_next++;
    }
    if (++t->frame >= 15)
        t->state = -1;
}

/* For 60 frames, hangs the shards' first two forces on the summon's bone 48: a pull to it and a push along it. */
void siva_bone_forces_task(void)
{
    SivaTask *t = (SivaTask *)&D_80162978[D_8015169C];

    battle_matrix_relative(&siva_camera_m, &D_801518E4[3].bones[48].m, siva_bone_pad);
    siva_forces[0].pos.vx = siva_forces[1].pos.vx = siva_bone_pad->t[0];
    siva_forces[0].pos.vy = siva_forces[1].pos.vy = siva_bone_pad->t[1];
    siva_forces[0].pos.vz = siva_forces[1].pos.vz = siva_bone_pad->t[2];
    ApplyMatrixSV(siva_bone_pad, &siva_bone_push, &siva_forces[1].vec);
    if (D_80062D98)
        return;
    if (++t->frame >= 60)
        t->state = -1;
}

/* The effect's timeline: the screen dims, the snow and the frost, the ice ball, the icicles, the ice blocks and the
 * mist, then the hits; the summon's hand and the scene under the camera kept up each frame. */
void siva_timeline_task(void)
{
    BattleTask *tasks = D_80162978;
    SivaTask *t = (SivaTask *)&tasks[D_8015169C];
    SivaPart *k;
    int f, i;
    MATRIX unused; /* the game's frame has these 32 bytes, which nothing touches */

    CompMatrix(&D_800FA63C.m, &siva_place, &siva_camera_m);
    battle_matrix_relative(&siva_camera_m, &D_801518E4[3].bones[47].m, &siva_hand_pad->m);
    ApplyMatrixSV(&siva_hand_pad->m, &siva_hand_offset, &siva_hand_pad->v);
    siva_hand.vx = siva_hand_pad->v.vx + siva_hand_pad->m.t[0];
    siva_hand.vy = siva_hand_pad->v.vy + siva_hand_pad->m.t[1];
    siva_hand.vz = siva_hand_pad->v.vz + siva_hand_pad->m.t[2];
    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 5) {
        battle_ease_start(0x800, 5);
        D_800F5B72 = 0;
        D_800F5B71 = 0;
        D_800F5B70 = 0;
    } else if ((f -= 5) < 30) {
        if (!f) {
            siva_set_forces(siva_forces_snow);
            battle_task_start(siva_snow_task);
            k = (SivaPart *)&tasks[battle_task_start(siva_frost_task)];
            k->pos.vx = 0;
            k->pos.vy = 0;
            k->pos.vz = 0;
            battle_sound(0x22, 0x40, 0x264, 0x265, 0x266);
        }
    } else if ((f -= 30) < 30) {
    } else if ((f -= 30) < 20) {
    } else if ((f -= 20) < 25) {
        if (!f)
            battle_sound(0x21, 0x40, 0x267, 0x268);
    } else if ((f -= 25) < 10) {
        if (!f) {
            siva_set_forces(siva_forces_bone);
            battle_task_start(siva_bone_forces_task);
        }
    } else if ((f -= 10) < 0) {
    } else if (f < 50) {
        if (!f)
            battle_task_start(siva_ball_start_task);
    } else if ((f -= 50) < 30) {
        if (!f) {
            siva_set_forces(siva_forces_icicles);
            battle_task_start(siva_icicles_task);
            battle_sound(0x22, 0x40, 0x269, 0x26A, 0x26B);
        }
    } else if ((f -= 30) < 35) {
        if (!f) {
            battle_task_start(siva_blocks_task);
            battle_task_start(siva_mists_task);
            battle_sound(0x22, 0x40, 0x26C, 0x26D, 0x26E);
        }
    } else if ((f -= 35) < 20) {
        if (!f) {
            for (i = 0; i < 10; i++) {
                if ((siva_targets >> i) & 1)
                    battle_queue_target_hit(i);
            }
        }
    } else {
        battle_ease_start(0, 4);
        D_800F8380 = 0;
        t->state = -1;
    }
    t->frame++;
}

/* Places the summon in the scene: from frame 34 she rises over 75 frames from 3000 under it; at the end the hits. */
void siva_place_task(void)
{
    SivaTask *t = (SivaTask *)&D_80162978[D_8015169C];
    BattleModel *summon = &D_801518E4[3];
    BattleHitRequest *h;
    int f;

    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 34) {
    } else if ((f -= 34) < 75) {
        if (!f) {
            h = battle_new_hit_request(1);
            ApplyMatrixSV(&siva_place, &siva_summon_place, siva_summon_pad);
            h->x4 = siva_summon_pad->vx + siva_place.t[0];
            h->x6 = siva_summon_pad->vy + siva_place.t[1];
            h->x8 = siva_summon_pad->vz + siva_place.t[2];
            h->x10 = siva_turn.vy + 0x800;
            summon->scale = 0x1800;
        }
        siva_summon_place.vy = ((f << 12) / 75 * 2000 >> 12) - 3000;
    } else if ((f -= 75) < 90) {
        if (f == 89) {
            battle_new_hit_request(2);
            t->state = -1;
        }
    }
    ApplyMatrixSV(&siva_place, &siva_summon_place, siva_summon_pad);
    summon->node.pos.vx = siva_summon_pad->vx + siva_place.t[0];
    summon->node.pos.vy = siva_summon_pad->vy + siva_place.t[1];
    summon->node.pos.vz = siva_summon_pad->vz + siva_place.t[2];
    t->frame++;
}

void siva_begin(int targets, int attacker)
{
    SVECTOR mid, unused; /* the game's frame has these 8 bytes, which nothing touches */

    battle_queue_tim(siva_tim, 0, 0, 0);
    siva_targets = targets;
    battle_targets_middle(targets, &mid);
    if (mid.vz < D_801518E4[attacker].node.pos.vz) {
        siva_turn.vy = 0x800;
        siva_place.t[2] = mid.vz + 5000;
    } else {
        siva_place.t[2] = mid.vz - 5000;
    }
    RotMatrixYXZ(&siva_turn, &siva_place);
    siva_shards_clear();
    battle_task_start(siva_place_task);
    if (rand() & 0x100)
        siva_camera_start(siva_script_a, &siva_place, attacker);
    else
        siva_camera_start(siva_script_b, &siva_place, attacker);
    battle_task_start(siva_timeline_task);
    siva_pool_clear();
    battle_task_start(siva_pool_task);
    D_800F8380 |= 8;
}
