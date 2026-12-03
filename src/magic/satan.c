/* MAGIC/SATAN.BIN: two jump tables as read-only data, then 0x801B008C-0x801B67C8, then its models, tables and the two
 * packet buffers. A model rises out of the ground under the targets, lifting the actors standing over it (each one's
 * height found through a grid of its polygons); its eyes glow, it morphs, fires 8 homing shots trailing motes, sinks
 * and breaks into shards that tumble down, fading out; a camera script runs throughout as a battle task. The first
 * flip task and the onto-plane helper are left from shared code: nothing calls them. GCC 2.6.3,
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
#ifdef NATIVE
unsigned int gte_read_ctrl(int reg);
#define gte_SetRotMatrix_r(r) gte_SetRotMatrix(r)
#define gte_SetTransMatrix_r(r) gte_SetTransMatrix(r)
#define gte_ldv0_r(v) gte_ldv0(v)
#define gte_stlvnl_r(v) gte_stlvnl(v)
#define gte_ldv3(a, b, c)                                                                                              \
    (gte_ldv0(a), gte_write(2, ((unsigned int *)(b))[0]), gte_write(3, ((unsigned int *)(b))[1]),                      \
     gte_write(4, ((unsigned int *)(c))[0]), gte_write(5, ((unsigned int *)(c))[1]))
#define gte_rtpt() gte_cmd(0x280030)
#define gte_rtps() gte_cmd(0x180001)
#define gte_nclip() gte_cmd(0x1400006)
#define gte_avsz3() gte_cmd(0x158002D)
#define gte_avsz4() gte_cmd(0x168002E)
#define gte_dpcs() gte_cmd(0x780010)
#define gte_dpct() gte_cmd(0xF8002A)
#define gte_stopz(p) (*(int *)(p) = gte_read(24))
#define gte_stotz(p) (*(int *)(p) = gte_read(7))
#define gte_stsxy(p) (*(int *)(p) = gte_read(14))
#define gte_stsxy3(a, b, c) (*(int *)(a) = gte_read(12), *(int *)(b) = gte_read(13), *(int *)(c) = gte_read(14))
#define gte_ldrgb(p) gte_write(6, *(unsigned int *)(p))
#define gte_ldrgb3(a, b, c)                                                                                            \
    (gte_write(20, *(unsigned int *)(a)), gte_write(21, *(unsigned int *)(b)), gte_write(22, *(unsigned int *)(c)),    \
     gte_write(6, *(unsigned int *)(c)))
#define gte_lddp(v) gte_write(8, (v))
#define gte_strgb(p) (*(unsigned int *)(p) = gte_read(22))
#define gte_strgb3(a, b, c)                                                                                            \
    (*(unsigned int *)(a) = gte_read(20), *(unsigned int *)(b) = gte_read(21), *(unsigned int *)(c) = gte_read(22))
#define gte_stflg(p) (*(int *)(p) = gte_read_ctrl(31))
#define gte_SetFarColor(r, g, b) (gte_write_ctrl(21, (r) << 4), gte_write_ctrl(22, (g) << 4), gte_write_ctrl(23, (b) << 4))
#else
#define gte_SetRotMatrix_r(r)                                                                                          \
    __asm__ volatile("lw $12, 0(%0)\nlw $13, 4(%0)\nctc2 $12, $0\nctc2 $13, $1\nlw $12, 8(%0)\nlw $13, 12(%0)\n"       \
                     "lw $14, 16(%0)\nctc2 $12, $2\nctc2 $13, $3\nctc2 $14, $4"                                         \
                     :                                                                                                 \
                     : "r"(r)                                                                                          \
                     : "$12", "$13", "$14")
#define gte_SetTransMatrix_r(r)                                                                                        \
    __asm__ volatile("lw $12, 20(%0)\nlw $13, 24(%0)\nctc2 $12, $5\nlw $14, 28(%0)\nctc2 $13, $6\nctc2 $14, $7"         \
                     :                                                                                                 \
                     : "r"(r)                                                                                          \
                     : "$12", "$13", "$14")
#define gte_ldv0_r(v) __asm__ volatile("lwc2 $0, 0(%0)\nlwc2 $1, 4(%0)" : : "r"(v))
#define gte_stlvnl_r(v) __asm__ volatile("swc2 $25, 0(%0)\nswc2 $26, 4(%0)\nswc2 $27, 8(%0)" : : "r"(v) : "memory")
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
#define gte_dpct() __asm__ volatile("nop\nnop\n.word 0x4AF8002A")
#define gte_stopz(p) __asm__ volatile("swc2 $24, 0(%0)" : : "r"(p) : "memory")
#define gte_stotz(p) __asm__ volatile("swc2 $7, 0(%0)" : : "r"(p) : "memory")
#define gte_stsxy(p) __asm__ volatile("swc2 $14, 0(%0)" : : "r"(p) : "memory")
#define gte_stsxy3(a, b, c)                                                                                            \
    __asm__ volatile("swc2 $12, 0(%0)\nswc2 $13, 0(%1)\nswc2 $14, 0(%2)" : : "r"(a), "r"(b), "r"(c) : "memory")
#define gte_ldrgb(p) __asm__ volatile("lwc2 $6, 0(%0)" : : "r"(p))
#define gte_ldrgb3(a, b, c)                                                                                            \
    __asm__ volatile("lwc2 $20, 0(%0)\nlwc2 $21, 0(%1)\nlwc2 $22, 0(%2)\nlwc2 $6, 0(%2)" : : "r"(a), "r"(b), "r"(c))
#define gte_lddp(v) __asm__ volatile("mtc2 %0, $8" : : "r"(v))
#define gte_strgb(p) __asm__ volatile("swc2 $22, 0(%0)" : : "r"(p) : "memory")
#define gte_strgb3(a, b, c)                                                                                            \
    __asm__ volatile("swc2 $20, 0(%0)\nswc2 $21, 0(%1)\nswc2 $22, 0(%2)" : : "r"(a), "r"(b), "r"(c) : "memory")
#define gte_stflg(p) __asm__ volatile("cfc2 $12, $31\nnop\nsw $12, 0(%0)" : : "r"(p) : "$12", "memory")
#define gte_SetFarColor(r, g, b)                                                                                       \
    __asm__ volatile("sll $12, %0, 4\nsll $13, %1, 4\nsll $14, %2, 4\nctc2 $12, $21\nctc2 $13, $22\nctc2 $14, $23"     \
                     :                                                                                                 \
                     : "r"(r), "r"(g), "r"(b)                                                                          \
                     : "$12", "$13", "$14")
#endif

/* A model's textured polygons as the drawers read them: corners (byte offsets into the vertices), the grey (low byte),
 * the texture's corners (the first with the CLUT, the second gets the page). */
typedef struct {
    unsigned short v[3];
    unsigned short shade;
    unsigned int uv0;
    unsigned short uv1, uv2;
} SatanTri;
typedef struct {
    unsigned short v[4];
    unsigned int uv0;
    unsigned short uv1, uv2, uv3;
    unsigned short shade;
} SatanQuad;

/* A shard: a polygon of the ground, falling on its own. pos its middle (pad the frames it waits), rot its turn (pad its
 * age: gone at 12), spin the turn's step (vy how far it has dropped, pad its pull). */
typedef struct {
    SVECTOR pos, rot, spin;
} SatanShard;

/* A polygon in a cell of the ground's grid, and the cell's next (1: none). */
typedef struct SatanCell {
    struct SatanCell *next;
    unsigned short *poly;
    int quad;
} SatanCell;

/* The scratchpad's work while the ground is drawn, broken, binned or stood on. */
typedef struct {
    int *model; /* its vertices' size, the vertices, then the polygon lists */
    union {
        unsigned int *ot;
        unsigned char *verts; /* the shards are made from */
    } u;
    int depth; /* the ordering table's, in bits */
    void *packet;
    int flags; /* drawn: 1 both faces, 2 the grey as the far colour; stood on: mirrored */
    int tpage; /* the polygon lists' header, its high half */
    int opz;   /* nclip's */
    int pad1C;
    int otz;
    int flag; /* the GTE's */
    unsigned int rgb;
    int shard; /* the next */
    MATRIX camera;
    MATRIX m;
    SVECTOR v[4];
    SVECTOR center;
    SVECTOR point;  /* the one looked up, in the ground's space */
    SVECTOR ground; /* a corner of the polygon found under it */
    VECTOR normal;  /* that polygon's */
    VECTOR edge1, edge0;
    int found; /* polygons found under it */
    int cells; /* cells of the grid looked in */
} SatanJob;

int rand(void);
int rsin(int a);
int rcos(int a);
int ratan2(int y, int x);
int SquareRoot12(int a);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);

extern unsigned char satan_packets0[0xC000], satan_packets1[0xC000]; /* the packets of the two frames */
extern void *satan_packet; /* the next free packet */
extern int *satan_flip;  /* the flip task's record */
extern SatanShard satan_shards[]; /* the shards */
extern SatanCell *satan_grid[14][9]; /* the ground's grid, 512 units a cell: each cell's first polygon (1: none) */
extern int satan_grid_used; /* the grid's polygons */
extern SatanCell satan_grid_cells[1042];
extern short D_800D3544, D_800D3546; /* polygons tried, polygons found under a point */
extern short satan_script_vars[]; /* the camera script's variables */

/* The camera script's task (on BATTLE.X's D_801621F0). */
typedef struct {
    short state, frame;
    short pad4[4];
    short *script;
    MATRIX *m;   /* the script's points are under it */
    short actor; /* followed when a script names actor 0 */
} SatanCamera;

/* A camera point the script moves (0x2C bytes): the eye (satan_camera_eye) or what it looks at (satan_camera_target). */
typedef struct {
    short op;     /* the move under way: 2 at a speed, 3 round the other point, 4 speeding up, 5 eased, 9 not applied */
    short frames; /* left of it */
    int t, dt;    /* op 3's distance from the other point, op 5's progress (0x1000 the whole way) */
    short actor, bone; /* -1 none */
    SVECTOR pos;
    SVECTOR a; /* op 3's centre, op 4's speed-up, op 5's start */
    SVECTOR v; /* its speed, or op 5's way */
    short curve; /* op 5's, as satan_ease takes it */
    short pad2A;
} SatanCam;

int SquareRoot0(int a);
int VectorNormalS(VECTOR *v0, SVECTOR *v1);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
VECTOR *ApplyRotMatrix(SVECTOR *v0, VECTOR *v1);

extern short D_801590D4; /* the battle task running (D_801621F0) */
extern SVECTOR D_80158D00, D_801031E8; /* the camera's eye and the point it looks at */
extern short D_80162084; /* the projection's distance */
extern int satan_flags; /* 2 the camera done, 0x40 hits done, 0x80 all done, 0x10000000 the rise done, 0x20000000 the
                          last call, 0x40000000 waiting, sign ends */
extern SatanCam satan_camera_eye, satan_camera_target; /* the camera's eye and the point it looks at */
extern SatanCam *satan_camera_point, *satan_camera_other; /* the point a script step moves, and the other */

/* A homing shot (0x98 bytes): flies along dir at speed, turning toward target, at most max_turn a frame once
 * 0x4000000 is set; 0x80000000 once within near of it (0x40000000: re-aimed, not again); 0x10000000: m follows dir
 * alone, else it is kept level. */
typedef struct {
    int flags;
    SVECTOR pos;
    SVECTOR last;
    VECTOR dir;
    int pad24[4];
    SVECTOR target;
    VECTOR to; /* toward target, normalised */
    int max_turn, turn, want, speed, last_speed, dist, near;
    VECTOR up;
    MATRIX m;
} SatanShot;

/* A shot's launch (0x38 bytes): on frame frame of the volley, from from toward to, re-aimed at aim once near. */
typedef struct {
    int frame;
    SVECTOR from;
    SVECTOR to;
    SVECTOR aim;
    VECTOR dir;
    int max_turn, speed, aim_turn;
} SatanLaunch;

/* A shot's trail: its last 8 places, newest at head - 1, oldest at tail. */
typedef struct {
    int head, tail, count;
    SVECTOR *points[8];
} SatanTrail;

/* A flipbook as battle_draw_sprite_set draws it, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} SatanSprites;

#define JOB ((SatanJob *)0x1F800000)
#define DRAW ((BattleDraw *)0x1F800000)

/* The hand-made camera's work: the eye and the point it looks at, each moved by a total over frames (frames < 0: the
 * step still to be worked out), and the eye turned about pivot. dir runs from the eye to the point, normalised. */
typedef struct {
    VECTOR dir;
    SVECTOR eye;
    SVECTOR eye_move; /* pad the frames */
    SVECTOR eye_step;
    SVECTOR look;
    SVECTOR look_move; /* pad the frames */
    SVECTOR look_step;
    SVECTOR pivot;
    SVECTOR turn; /* vy the whole turn, pad the frames */
    SVECTOR turn_step; /* vy */
} SatanHandCam;

/* A task's record as the run's tasks use it: a phase and the frame in it. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC[4];
    short phase, step;
} SatanRun;

/* A shot's task: its launch and its shot. */
typedef struct {
    short state, frame;
    short pad4[4];
    short scale, launch;
    short pad10[2];
    short phase, shot;
} SatanShotTask;

/* The eyes' glow. */
typedef struct {
    short state, frame;
    short pad4[4];
    short scale, grow;
} SatanGlow;

/* The hold task: holds the effect open until a bit of satan_flags. */
typedef struct {
    short state, frame;
    short pad4[8];
    short mask;
} SatanHold;

typedef struct {
    unsigned int tag;
    unsigned int code[2];
} DR_AREA;

/* The stage's far colour, and battle_scene.c's eased value: the stage's fade. */
extern struct {
    unsigned char r, g, b, pad;
    short fade;
} D_800F5B70;
extern unsigned char D_800FAFDC; /* set while an effect moves the camera */
extern void *D_8016209C; /* the stage's section 1 */

extern unsigned char satan_texture[]; /* the texture */
extern unsigned char satan_eye_model[], satan_shot_model[]; /* the eye's and the shot's models */
extern int satan_model[]; /* the morphing model: its size, then its vertices */
extern SVECTOR satan_model_verts[309];
extern SVECTOR satan_shape0[309], satan_shape1[309]; /* its key shapes */
extern SatanLaunch satan_launches[8];
extern VECTOR satan_up; /* up */
extern short satan_camera_script[]; /* the camera script */
extern SatanSprites satan_mote_sprites; /* a trail's mote */
extern POLY_F4 satan_stage_quad;
extern TILE satan_stage_tile;
extern RECT satan_stage_rect;
extern unsigned short satan_pixels[2]; /* a 2x1 image */
extern RECT satan_pixels_rect; /* where it goes */
extern DR_ENV satan_stage_env;
extern DR_AREA satan_stage_area;
extern DR_OFFSET satan_stage_offset;
extern short satan_stage_origin[2];
extern int satan_targets; /* the targets */
extern int satan_attacker; /* the attacker */
extern int satan_side; /* the attacker faces the other way */
extern SVECTOR satan_saved_pos[10]; /* the actors' places before */
extern unsigned char satan_saved_flags[10]; /* their flags25 */
extern MATRIX satan_place; /* where it happens; t is the ground's middle too */
extern SVECTOR satan_morph_step[309]; /* the morph's steps */
extern int satan_shot_count; /* shots flying */
extern SatanShot satan_shots[8];
extern SatanTrail satan_trails[8];
extern SVECTOR satan_trail_points[8][8]; /* the trails' places */
extern SatanHandCam satan_hand_cam;

int battle_task60_start(void (*fn)(void));
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_queue_load_image(RECT *rect, void *p);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(SatanSprites *set, unsigned int *ot, int shift, void *p);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
MATRIX *MulMatrix2(MATRIX *m0, MATRIX *m1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1);
SVECTOR *RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
void gteMIMefunc(SVECTOR *otp, SVECTOR *dfp, long n, long p);
void ReadGeomOffset(long *x, long *y);
void SetGeomOffset(long x, long y);
void func_80044AC0(DR_ENV *p, DRAWENV *env); /* SetDrawEnv */
void func_80044978(DR_AREA *p, RECT *r); /* SetDrawArea */
void func_800449FC(DR_OFFSET *p, short *ofs); /* SetDrawOffset */

int satan_ease(int x, int k);
void satan_shot_fly(SatanShot *h);
void satan_trail_push(SatanTrail *r, SVECTOR *p);
void satan_shot_task(void);
void satan_volley_task(void);
void satan_eyes_task(void);
void satan_draw_stage_texture(RECT *r);
void satan_model_task(void);
void satan_run_task(void);
void satan_setup_task(void);
void satan_begin(int targets, int attacker);
void satan_continue(int targets, int attacker);


/* Swaps the packet buffers each frame; ends when it's the last task running. Nothing calls it. */
void satan_flip_task_unused(void)
{
    satan_packet = !D_800F8368 ? satan_packets0 : satan_packets1;
    if (D_80162080 < 2)
        *satan_flip = -1;
}

int satan_start(int targets, int attacker)
{
    satan_begin(targets, attacker);
    return 0;
}

int satan_again(int targets, int attacker)
{
    satan_continue(targets, attacker);
    return 0;
}

/* The turn from a to b: their cross product, normalised into axis, and the angle between them. */
int satan_turn_between(VECTOR *a, VECTOR *b, VECTOR *axis)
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
#ifdef NON_MATCHING
/* Register allocation only: x and the constant 0x1000 swap t4 and t5, as in every file that has it. */
void satan_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
{
    int s = rsin(angle);
    int c = rcos(angle);
    int x = axis->vx;
    int y = axis->vy;
    int z = axis->vz;
    int xx = x * x >> 12;
    int yy = y * y >> 12;
    int zz = z * z >> 12;
    m->m[0][0] = xx + ((0x1000 - xx) * c >> 12);
    m->m[0][1] = ((x * y >> 12) * (0x1000 - c) >> 12) - (z * s >> 12);
    m->m[0][2] = ((x * z >> 12) * (0x1000 - c) >> 12) + (y * s >> 12);
    m->m[1][0] = ((x * y >> 12) * (0x1000 - c) >> 12) + (z * s >> 12);
    m->m[1][1] = yy + ((0x1000 - yy) * c >> 12);
    m->m[1][2] = ((y * z >> 12) * (0x1000 - c) >> 12) - (x * s >> 12);
    m->m[2][0] = ((x * z >> 12) * (0x1000 - c) >> 12) - (y * s >> 12);
    m->m[2][1] = ((y * z >> 12) * (0x1000 - c) >> 12) + (x * s >> 12);
    m->m[2][2] = zz + ((0x1000 - zz) * c >> 12);
}
#else
INCLUDE_ASM("asm/magic/satan/nonmatchings/satan", satan_axis_matrix);
#endif

/* Moves p onto the plane through o with normal n. Nothing calls it. */
void satan_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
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
short satan_plane_drop(SVECTOR *a, SVECTOR *b, VECTOR *n)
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

/* Draws the model's textured triangles, faded toward the far colour by dp: in their grey, or (flags 2) with the grey as
 * the far colour; back faces too with flags 1; one the GTE overflows on is dropped. */
unsigned short *satan_draw_tris(SatanJob *job, unsigned char *verts, unsigned short *list, int dp)
{
    SatanTri *t = (SatanTri *)(list + 2);
    int count = list[0];
    POLY_FT3 *poly = (POLY_FT3 *)job->packet;
    int shift = 14 - job->depth;
    int flags = job->flags;
    int i, grey;

    for (i = 0; i < count; i++, t++) {
        job->v[0] = *(SVECTOR *)(verts + t->v[0]);
        job->v[1] = *(SVECTOR *)(verts + t->v[1]);
        job->v[2] = *(SVECTOR *)(verts + t->v[2]);
        gte_ldv3(&job->v[0], &job->v[1], &job->v[2]);
        gte_rtpt();
        setlen(poly, 7);
        *(unsigned int *)&poly->u1 = t->uv1 | job->tpage;
        *(unsigned int *)&poly->u0 = t->uv0;
        gte_stflg(&job->flag);
        if (job->flag & 0x60000)
            continue;
        gte_nclip();
        *(unsigned short *)&poly->u2 = t->uv2;
        gte_stopz(&job->opz);
        if (job->opz <= 0 && !(flags & 1))
            continue;
        gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
        gte_avsz3();
        gte_stotz(&job->otz);
        grey = t->shade & 0xFF;
        if (flags & 2)
            gte_SetFarColor(grey, grey, grey);
        else
            job->rgb = grey << 16 | grey << 8 | grey;
        gte_ldrgb(&job->rgb);
        gte_lddp(dp);
        gte_dpcs();
        gte_strgb(&poly->r0);
        poly->code = 0x24;
        addPrim(job->u.ot + (job->otz >> shift), poly);
        poly++;
    }
    job->packet = poly;
    return (unsigned short *)t;
}

/* The same for the textured quads; one at or behind the eye is dropped. */
unsigned short *satan_draw_quads(SatanJob *job, unsigned char *verts, unsigned short *list, int dp)
{
    SatanQuad *t = (SatanQuad *)(list + 2);
    int count = *(int *)list;
    POLY_FT4 *poly = (POLY_FT4 *)job->packet;
    int shift = 14 - job->depth;
    int flags = job->flags;
    int i, grey;

    for (i = 0; i < count; i++, t++) {
        job->v[0] = *(SVECTOR *)(verts + t->v[0]);
        job->v[1] = *(SVECTOR *)(verts + t->v[1]);
        job->v[2] = *(SVECTOR *)(verts + t->v[2]);
        job->v[3] = *(SVECTOR *)(verts + t->v[3]);
        gte_ldv3(&job->v[0], &job->v[1], &job->v[2]);
        gte_rtpt();
        setlen(poly, 9);
        *(unsigned int *)&poly->u1 = t->uv1 | job->tpage;
        *(unsigned int *)&poly->u0 = t->uv0;
        gte_stflg(&job->flag);
        if (job->flag & 0x60000)
            continue;
        gte_nclip();
        *(unsigned short *)&poly->u2 = t->uv2;
        *(unsigned short *)&poly->u3 = t->uv3;
        gte_stopz(&job->opz);
        if (job->opz <= 0 && !(flags & 1))
            continue;
        gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
        gte_ldv0_r(&job->v[3]);
        gte_rtps();
        gte_stsxy(&poly->x3);
        gte_avsz4();
        gte_stotz(&job->otz);
        if (job->otz <= 0)
            continue;
        grey = t->shade & 0xFF;
        if (flags & 2)
            gte_SetFarColor(grey, grey, grey);
        else
            job->rgb = grey << 16 | grey << 8 | grey;
        gte_ldrgb(&job->rgb);
        gte_lddp(dp);
        gte_dpcs();
        gte_strgb(&poly->r0);
        poly->code = 0x2C;
        addPrim(job->u.ot + (job->otz >> shift), poly);
        poly++;
    }
    job->packet = poly;
    return (unsigned short *)t;
}

/* Draws the model, faded by dp, on the scratchpad's stack; gives back the next free packet. */
void *satan_draw_ground(SatanJob *job, int dp)
{
    int *model = job->model;
    unsigned char *verts = (unsigned char *)(model + 1);
    unsigned short *list = (unsigned short *)(verts + *model);

    job->tpage = *(int *)list & 0xFFFF0000;
    SetSpadStack(0x1F8003FC);
    list = satan_draw_tris(job, verts, list, dp);
    satan_draw_quads(job, verts, list, dp);
    ResetSpadStack();
    return job->packet;
}

/* Makes a shard of each triangle at its middle: the lower it is, the longer it waits and the harder it falls. */
unsigned short *satan_make_tri_shards(SatanJob *job, unsigned char *verts, unsigned short *list)
{
    SatanTri *p = (SatanTri *)(list + 2);
    int k = job->shard;
    int n = *list;
    int i, x, y, z, r;
    int spread = 0x4D85C;
    SVECTOR *v;

    for (i = 0; i < n; p++, i++) {
        v = (SVECTOR *)(verts + p->v[0]);
        x = v->vx;
        y = v->vy;
        z = v->vz;
        v = (SVECTOR *)(verts + p->v[1]);
        x += v->vx;
        y += v->vy;
        z += v->vz;
        v = (SVECTOR *)(verts + p->v[2]);
        x += v->vx;
        y += v->vy;
        z += v->vz;
        x /= 3;
        y /= 3;
        z /= 3;
        satan_shards[k].pos.vy = y;
        y += 0x8CE;
        y = y * y / spread;
        satan_shards[k].pos.vx = x;
        satan_shards[k].pos.vz = z;
        satan_shards[k].pos.pad = y;
        satan_shards[k].rot.vx = satan_shards[k].rot.vy = satan_shards[k].rot.vz = satan_shards[k].rot.pad = 0;
        r = rand();
        y >>= 1;
        if (r & 0x800)
            satan_shards[k].spin.vx = (r & 7) * 12;
        else
            satan_shards[k].spin.vx = -((r & 7) * 12);
        satan_shards[k].spin.vy = 0;
        if (r & 0x204080)
            satan_shards[k].spin.vz = (r >> 3 & 7) * 12;
        else
            satan_shards[k].spin.vz = -((r >> 3 & 7) * 12);
        satan_shards[k].spin.pad = -((y + 28) * ((r & 7) + 2));
        k++;
    }
    job->shard = k;
    return (unsigned short *)p;
}

/* The same for each quad, at the middle of its four corners. */
unsigned short *satan_make_quad_shards(SatanJob *job, unsigned char *verts, unsigned short *list)
{
    SatanQuad *p = (SatanQuad *)(list + 2);
    int k = job->shard;
    int n = *(int *)list;
    int i, x, y, z, r;
    int spread = 0x4D85C;
    SVECTOR *v;

    for (i = 0; i < n; p++, i++) {
        v = (SVECTOR *)(verts + p->v[0]);
        x = v->vx;
        y = v->vy;
        z = v->vz;
        v = (SVECTOR *)(verts + p->v[1]);
        x += v->vx;
        y += v->vy;
        z += v->vz;
        v = (SVECTOR *)(verts + p->v[2]);
        x += v->vx;
        y += v->vy;
        z += v->vz;
        v = (SVECTOR *)(verts + p->v[3]);
        x += v->vx;
        y += v->vy;
        z += v->vz;
        x /= 4;
        y /= 4;
        z /= 4;
        satan_shards[k].pos.vy = y;
        y += 0x8CE;
        y = y * y / spread;
        satan_shards[k].pos.vx = x;
        satan_shards[k].pos.vz = z;
        satan_shards[k].pos.pad = y;
        satan_shards[k].rot.vx = satan_shards[k].rot.vy = satan_shards[k].rot.vz = satan_shards[k].rot.pad = 0;
        r = rand();
        y >>= 1;
        if (r & 0x800)
            satan_shards[k].spin.vx = (r & 7) * 12;
        else
            satan_shards[k].spin.vx = -((r & 7) * 12);
        satan_shards[k].spin.vy = 0;
        if (r & 0x204080)
            satan_shards[k].spin.vz = (r >> 3 & 7) * 12;
        else
            satan_shards[k].spin.vz = -((r >> 3 & 7) * 12);
        satan_shards[k].spin.pad = -((y + 28) * ((r & 7) + 2));
        k++;
    }
    job->shard = k;
    return (unsigned short *)p;
}

/* Breaks the ground into shards, from the vertices job->u.verts, on the scratchpad's stack. */
void satan_shatter(SatanJob *job)
{
    unsigned char *verts = job->u.verts;
    unsigned short *list = (unsigned short *)((unsigned char *)(job->model + 1) + *job->model);

    job->shard = 0;
    SetSpadStack(0x1F8003FC);
    list = satan_make_tri_shards(job, verts, list);
    satan_make_quad_shards(job, verts, list);
    ResetSpadStack();
}

/* Draws the triangles as shards: each turns about its middle and drops once its wait is up, fading out from age 5 and
 * gone at 12 (or once the GTE overflows on it); gives back the list's end. */
unsigned short *satan_draw_tri_shards(SatanJob *job, unsigned char *verts, unsigned short *list, int frame)
{
    int i;
    int k = job->shard;
    int n = list[0];
    int shift = 14 - job->depth;
    SatanTri *p = (SatanTri *)(list + 2);
    POLY_FT3 *poly = job->packet;
    int dp, code, grey;

    for (i = 0; i < n; i++, k++, p++) {
        if (satan_shards[k].rot.pad >= 12)
            continue;
        job->center = satan_shards[k].pos;
        job->v[0] = *(SVECTOR *)(verts + p->v[0]);
        job->v[0].vx -= job->center.vx;
        job->v[0].vy -= job->center.vy;
        job->v[0].vz -= job->center.vz;
        job->v[1] = *(SVECTOR *)(verts + p->v[1]);
        job->v[1].vx -= job->center.vx;
        job->v[1].vy -= job->center.vy;
        job->v[1].vz -= job->center.vz;
        job->v[2] = *(SVECTOR *)(verts + p->v[2]);
        job->v[2].vx -= job->center.vx;
        job->v[2].vy -= job->center.vy;
        job->v[2].vz -= job->center.vz;
        job->m.t[0] = job->center.vx;
        job->m.t[1] = job->center.vy + satan_shards[k].spin.vy;
        job->m.t[2] = job->center.vz;
        if (satan_shards[k].pos.pad < frame && !D_80062D98) {
            satan_shards[k].rot.vx += satan_shards[k].spin.vx;
            satan_shards[k].rot.vz += satan_shards[k].spin.vz;
            satan_shards[k].spin.vy += satan_shards[k].spin.pad;
            satan_shards[k].rot.pad++;
        }
        RotMatrix(&satan_shards[k].rot, &job->m);
        CompMatrix(&job->camera, &job->m, &job->m);
        gte_SetRotMatrix_r(&job->m);
        gte_SetTransMatrix_r(&job->m);
        gte_ldv3(&job->v[0], &job->v[1], &job->v[2]);
        gte_rtpt();
        setlen(poly, 7);
        *(unsigned int *)&poly->u1 = p->uv1 | job->tpage;
        *(unsigned int *)&poly->u0 = p->uv0;
        if (satan_shards[k].rot.pad < 5) {
            dp = 0;
            code = 0x24;
        } else {
            dp = (satan_shards[k].rot.pad - 4) << 9;
            code = 0x26;
        }
        gte_stflg(&job->flag);
        if (job->flag & 0x60000) {
            satan_shards[k].rot.pad = 12;
            continue;
        }
        gte_nclip();
        *(unsigned short *)&poly->u2 = p->uv2;
        gte_stopz(&job->opz);
        if (!job->opz)
            continue;
        gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
        gte_avsz3();
        gte_stotz(&job->otz);
        grey = p->shade & 0xFF;
        job->rgb = grey << 16 | grey << 8 | grey;
        gte_ldrgb(&job->rgb);
        gte_lddp(dp);
        gte_dpcs();
        gte_strgb(&poly->r0);
        poly->code = code;
        addPrim(job->u.ot + (job->otz >> shift), poly);
        poly++;
    }
    job->shard = k;
    job->packet = poly;
    return (unsigned short *)p;
}

/* The same for the quads. */
unsigned short *satan_draw_quad_shards(SatanJob *job, unsigned char *verts, unsigned short *list, int frame)
{
    int i;
    int n = *(int *)list;
    int k = job->shard;
    int shift = 14 - job->depth;
    SatanQuad *p = (SatanQuad *)(list + 2);
    POLY_FT4 *poly = job->packet;
    int dp, code, grey;

    for (i = 0; i < n; i++, k++, p++) {
        if (satan_shards[k].rot.pad >= 12)
            continue;
        job->center = satan_shards[k].pos;
        job->v[0] = *(SVECTOR *)(verts + p->v[0]);
        job->v[0].vx -= job->center.vx;
        job->v[0].vy -= job->center.vy;
        job->v[0].vz -= job->center.vz;
        job->v[1] = *(SVECTOR *)(verts + p->v[1]);
        job->v[1].vx -= job->center.vx;
        job->v[1].vy -= job->center.vy;
        job->v[1].vz -= job->center.vz;
        job->v[2] = *(SVECTOR *)(verts + p->v[2]);
        job->v[2].vx -= job->center.vx;
        job->v[2].vy -= job->center.vy;
        job->v[2].vz -= job->center.vz;
        job->v[3] = *(SVECTOR *)(verts + p->v[3]);
        job->v[3].vx -= job->center.vx;
        job->v[3].vy -= job->center.vy;
        job->v[3].vz -= job->center.vz;
        job->m.t[0] = job->center.vx;
        job->m.t[1] = job->center.vy + satan_shards[k].spin.vy;
        job->m.t[2] = job->center.vz;
        if (satan_shards[k].pos.pad < frame && !D_80062D98) {
            satan_shards[k].rot.vx += satan_shards[k].spin.vx;
            satan_shards[k].rot.vz += satan_shards[k].spin.vz;
            satan_shards[k].spin.vy += satan_shards[k].spin.pad;
            satan_shards[k].rot.pad++;
        }
        RotMatrix(&satan_shards[k].rot, &job->m);
        CompMatrix(&job->camera, &job->m, &job->m);
        gte_SetRotMatrix_r(&job->m);
        gte_SetTransMatrix_r(&job->m);
        gte_ldv3(&job->v[0], &job->v[1], &job->v[2]);
        gte_rtpt();
        setlen(poly, 9);
        *(unsigned int *)&poly->u1 = p->uv1 | job->tpage;
        *(unsigned int *)&poly->u0 = p->uv0;
        if (satan_shards[k].rot.pad < 5) {
            dp = 0;
            code = 0x2C;
        } else {
            dp = (satan_shards[k].rot.pad - 4) << 9;
            code = 0x2E;
        }
        gte_stflg(&job->flag);
        if (job->flag & 0x60000) {
            satan_shards[k].rot.pad = 12;
            continue;
        }
        gte_nclip();
        *(unsigned short *)&poly->u2 = p->uv2;
        *(unsigned short *)&poly->u3 = p->uv3;
        gte_stopz(&job->opz);
        if (!job->opz)
            continue;
        gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
        gte_ldv0_r(&job->v[3]);
        gte_rtps();
        gte_stsxy(&poly->x3);
        gte_avsz4();
        gte_stotz(&job->otz);
        grey = p->shade & 0xFF;
        job->rgb = grey << 16 | grey << 8 | grey;
        gte_ldrgb(&job->rgb);
        gte_lddp(dp);
        gte_dpcs();
        gte_strgb(&poly->r0);
        poly->code = code;
        addPrim(job->u.ot + (job->otz >> shift), poly);
        poly++;
    }
    job->shard = k;
    job->packet = poly;
    return (unsigned short *)p;
}

/* Draws the ground as its shards, frame frames into their fall, on the scratchpad's stack; gives back the next free
 * packet. */
void *satan_fall(SatanJob *job, int frame)
{
    int *model = job->model;
    unsigned char *verts = (unsigned char *)(model + 1);
    unsigned short *list = (unsigned short *)(verts + *model);

    job->tpage = *(int *)list & 0xFFFF0000;
    job->shard = 0;
    SetSpadStack(0x1F8003FC);
    list = satan_draw_tri_shards(job, verts, list, frame);
    satan_draw_quad_shards(job, verts, list, frame);
    ResetSpadStack();
    return job->packet;
}

/* Bins each triangle into the grid's cell under its middle. */
unsigned short *satan_bin_tris(SatanJob *job, unsigned char *verts, unsigned short *list)
{
    SatanTri *p = (SatanTri *)(list + 2);
    int n = list[0];
    int i, k, x, z;

    for (i = 0; i < n; i++, p++) {
        job->v[0] = *(SVECTOR *)(verts + p->v[0]);
        job->v[1] = *(SVECTOR *)(verts + p->v[1]);
        job->v[2] = *(SVECTOR *)(verts + p->v[2]);
        x = job->v[0].vx + job->v[1].vx + job->v[2].vx;
        z = job->v[0].vz + job->v[1].vz + job->v[2].vz;
        x /= 3;
        z /= 3;
        x += 0x888;
        z += 0xE70;
        x /= 512;
        z /= 512;
        if (satan_grid[z][x] != (SatanCell *)1)
            satan_grid_cells[satan_grid_used].next = satan_grid[z][x];
        k = satan_grid_used;
        satan_grid[z][x] = &satan_grid_cells[k];
        satan_grid_cells[k].poly = (unsigned short *)p;
        satan_grid_cells[k].quad = 0;
        satan_grid_used = k + 1;
    }
    return (unsigned short *)p;
}

/* The same for each quad. */
unsigned short *satan_bin_quads(SatanJob *job, unsigned char *verts, unsigned short *list)
{
    SatanQuad *p = (SatanQuad *)(list + 2);
    int n = list[0];
    int i, k, x, z;

    for (i = 0; i < n; i++, p++) {
        job->v[0] = *(SVECTOR *)(verts + p->v[0]);
        job->v[1] = *(SVECTOR *)(verts + p->v[1]);
        job->v[2] = *(SVECTOR *)(verts + p->v[2]);
        job->v[3] = *(SVECTOR *)(verts + p->v[3]);
        x = job->v[0].vx + job->v[1].vx + job->v[2].vx + job->v[3].vx;
        x /= 4;
        z = job->v[0].vz + job->v[1].vz + job->v[2].vz + job->v[3].vz;
        z /= 4;
        x += 0x888;
        z += 0xE70;
        x /= 512;
        z /= 512;
        if (satan_grid[z][x] != (SatanCell *)1)
            satan_grid_cells[satan_grid_used].next = satan_grid[z][x];
        k = satan_grid_used;
        satan_grid[z][x] = &satan_grid_cells[k];
        satan_grid_cells[k].poly = (unsigned short *)p;
        satan_grid_cells[k].quad = 1;
        satan_grid_used = k + 1;
    }
    return (unsigned short *)p;
}

/* Empties the grid and bins the ground's polygons into it. */
void satan_bin_ground(SatanJob *job)
{
    int i, j;
    unsigned char *verts;

    satan_grid_used = 0;
    for (i = 0; i < 14; i++)
        for (j = 0; j < 9; j++)
            satan_grid[i][j] = (SatanCell *)1;
    for (i = 0; i < 1042; i++)
        satan_grid_cells[i].next = (SatanCell *)1;
    verts = (unsigned char *)(job->model + 1);
    satan_bin_quads(job, verts, satan_bin_tris(job, verts, (unsigned short *)(verts + *job->model)));
}

/* Whether p is inside the triangle a b c, seen from above (on an edge counts). */
int satan_inside_tri(SVECTOR *p, SVECTOR *a, SVECTOR *b, SVECTOR *c)
{
    int e0 = (p->vx - a->vx) * (a->vz - b->vz) + (p->vz - a->vz) * (b->vx - a->vx);
    int e1 = (p->vx - b->vx) * (b->vz - c->vz) + (p->vz - b->vz) * (c->vx - b->vx);
    int e2 = (p->vx - c->vx) * (c->vz - a->vz) + (p->vz - c->vz) * (a->vx - c->vx);

    if (!e0)
        e0 = -1;
    if (!e1)
        e1 = -1;
    if (!e2)
        e2 = -1;
    e0 = e0 & e1 & e2;
    return (unsigned int)e0 >> 31;
}

/* Finds the highest polygon of the ground under pos (its normal, a corner and its height), looking in the grid's
 * cells round it. */
void satan_ground_under(SatanJob *job, SVECTOR *pos)
{
    int best = 1;
    int x, z, c0, c1, r0, r1, r, c, in, y;
    unsigned char *verts;
    SatanCell *cell, *next;
    unsigned short *poly;

    x = pos->vx - satan_place.t[0];
    z = pos->vz - satan_place.t[2];
    verts = (unsigned char *)(job->model + 1);
    if (job->flags) {
        x = -x;
        z = -z;
    }
    job->point.vx = x;
    job->point.vy = pos->vy;
    job->point.vz = z;
    x += 0x888;
    z += 0xE70;
    x /= 512;
    z /= 512;
    c0 = x - 1;
    c1 = x + 2;
    r0 = z - 1;
    r1 = z + 2;
    c0 = c0 < 0 ? 0 : c0 < 9 ? c0 : 8;
    c1 = c1 < 0 ? 0 : c1 < 9 ? c1 : 8;
    r0 = r0 < 0 ? 0 : r0 < 14 ? r0 : 13;
    r1 = r1 < 0 ? 0 : r1 < 14 ? r1 : 13;
    job->cells = 0;
    job->found = 0;
    for (r = r0; r < r1; r++) {
        for (c = c0; c < c1; c++) {
            if (satan_grid[r][c] == (SatanCell *)1)
                continue;
            job->cells++;
            cell = satan_grid[r][c];
            for (;;) {
                poly = cell->poly;
                job->v[0] = *(SVECTOR *)(verts + poly[0]);
                job->v[1] = *(SVECTOR *)(verts + poly[1]);
                job->v[2] = *(SVECTOR *)(verts + poly[2]);
                job->v[3] = *(SVECTOR *)(verts + poly[3]);
                in = satan_inside_tri(&job->point, &job->v[0], &job->v[1], &job->v[2]);
                y = job->v[0].vy + job->v[1].vy + job->v[2].vy;
                if (cell->quad) {
                    if (!in)
                        in = satan_inside_tri(&job->point, &job->v[1], &job->v[3], &job->v[2]);
                    y += job->v[3].vy;
                    y /= 4;
                } else
                    y /= 3;
                if (in == 1 && y < best) {
                    job->edge1.vx = job->v[1].vx - job->v[2].vx;
                    job->edge1.vy = job->v[1].vy - job->v[2].vy;
                    job->edge1.vz = job->v[1].vz - job->v[2].vz;
                    job->edge0.vx = job->v[0].vx - job->v[1].vx;
                    job->edge0.vy = job->v[0].vy - job->v[1].vy;
                    job->edge0.vz = job->v[0].vz - job->v[1].vz;
                    OuterProduct12(&job->edge1, &job->edge0, &job->normal);
                    if (job->normal.vy <= 0) {
                        VectorNormal(&job->normal, &job->normal);
                        best = y;
                        job->ground = job->v[0];
                        job->found++;
                        D_800D3546++;
                    }
                }
                D_800D3544++;
                next = cell->next;
                if (next == (SatanCell *)1)
                    break;
                cell = next;
            }
        }
    }
}

/* The camera script's next value: negative, one of its variables. */
int satan_script_value(short **pc)
{
    int v = *(*pc)++;

    if (v < 0)
        v = satan_script_vars[-v];
    return v;
}

/* Eases x (0-0x1000): each 0x100 of k folds it through a quarter sine (k negative: from the other end), the low byte
 * blends the last fold with x. */
#ifdef NON_MATCHING
/* Two registers: the game keeps the running x in a0 where the folds start from the other end, this C its copy (as in
 * every file that has it). */
int satan_ease(int x, int k)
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
INCLUDE_ASM("asm/magic/satan/nonmatchings/satan", satan_ease);
#endif

/* Runs the camera script (a battle task; ends at once when the effect's flags have 0x80): each step (a word: the op, 0x40 for the eye) sets up a move of one point, read until both
 * points have frames to go; then moves them a frame and sets the battle camera from them. */
void satan_camera_task(void)
{
    SatanCamera *t = (SatanCamera *)&D_801621F0[D_801590D4];
    SVECTOR *d, *p;
    VECTOR *v;
    long unused[64]; /* the game's frame has these 256 bytes, which nothing touches */
    long flag;
    unsigned short op;
    int i, s;

    if (satan_flags & 0x80) {
        t->state = -1;
        return;
    }
    d = (SVECTOR *)0x1F800000;
    p = (SVECTOR *)0x1F800008;
    v = (VECTOR *)0x1F800010;
    if (D_80062D98)
        goto place;
    if (!t->frame) {
        satan_camera_target.actor = satan_camera_eye.actor = -1;
        satan_camera_eye.frames = 0;
        satan_camera_target.frames = 0;
        t->frame = 1;
    }
    while (!satan_camera_eye.frames || !satan_camera_target.frames) {
        op = *t->script++;
        if (op & 0x40) {
            satan_camera_point = &satan_camera_eye;
            satan_camera_other = &satan_camera_target;
        } else {
            satan_camera_point = &satan_camera_target;
            satan_camera_other = &satan_camera_eye;
        }
        satan_camera_point->op = op & 0xFF3F;
        switch ((short)(op & 0xFF3F)) {
        case 1:
            satan_camera_point->pos.vx = *t->script++;
            satan_camera_point->pos.vy = *t->script++;
            satan_camera_point->pos.vz = *t->script++;
            break;
        case 2:
            satan_camera_point->frames = satan_script_value(&t->script);
            satan_camera_point->v.vx = (*t->script++ - satan_camera_point->pos.vx) / satan_camera_point->frames;
            satan_camera_point->v.vy = (*t->script++ - satan_camera_point->pos.vy) / satan_camera_point->frames;
            satan_camera_point->v.vz = (*t->script++ - satan_camera_point->pos.vz) / satan_camera_point->frames;
            break;
        case 3:
            d->vx = satan_camera_other->pos.vx - satan_camera_point->pos.vx;
            d->vy = satan_camera_other->pos.vy - satan_camera_point->pos.vy;
            d->vz = satan_camera_other->pos.vz - satan_camera_point->pos.vz;
            satan_camera_point->t = SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz);
            satan_camera_point->a = satan_camera_point->pos;
            satan_camera_point->frames = satan_script_value(&t->script);
            d->vx = *t->script++;
            d->vy = *t->script++;
            d->vz = *t->script++;
            satan_camera_point->v.vx = (d->vx - satan_camera_point->pos.vx) / satan_camera_point->frames;
            satan_camera_point->v.vy = (d->vy - satan_camera_point->pos.vy) / satan_camera_point->frames;
            satan_camera_point->v.vz = (d->vz - satan_camera_point->pos.vz) / satan_camera_point->frames;
            if (satan_camera_other->op == 2) {
                p->vx = satan_camera_other->pos.vx + satan_camera_other->v.vx * satan_camera_point->frames;
                p->vy = satan_camera_other->pos.vy + satan_camera_other->v.vy * satan_camera_point->frames;
                p->vz = satan_camera_other->pos.vz + satan_camera_other->v.vz * satan_camera_point->frames;
            } else {
                p->vx = satan_camera_other->pos.vx;
                p->vy = satan_camera_other->pos.vy;
                p->vz = satan_camera_other->pos.vz;
            }
            d->vx -= p->vx;
            d->vy -= p->vy;
            d->vz -= p->vz;
            satan_camera_point->dt = (SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz) - satan_camera_point->t) /
                               satan_camera_point->frames;
            break;
        case 4:
            satan_camera_point->frames = satan_script_value(&t->script);
            d->vx = *t->script++ - satan_camera_point->pos.vx;
            d->vy = *t->script++ - satan_camera_point->pos.vy;
            d->vz = *t->script++ - satan_camera_point->pos.vz;
            satan_camera_point->a.vx = (d->vx - satan_camera_point->v.vx * satan_camera_point->frames) * 2 /
                                  (satan_camera_point->frames * satan_camera_point->frames);
            satan_camera_point->a.vy = (d->vy - satan_camera_point->v.vy * satan_camera_point->frames) * 2 /
                                  (satan_camera_point->frames * satan_camera_point->frames);
            satan_camera_point->a.vz = (d->vz - satan_camera_point->v.vz * satan_camera_point->frames) * 2 /
                                  (satan_camera_point->frames * satan_camera_point->frames);
            break;
        case 5:
            satan_camera_point->frames = satan_script_value(&t->script);
            satan_camera_point->curve = *t->script++;
            satan_camera_point->t = 0;
            satan_camera_point->a.vx = satan_camera_point->pos.vx;
            satan_camera_point->a.vy = satan_camera_point->pos.vy;
            satan_camera_point->a.vz = satan_camera_point->pos.vz;
            satan_camera_point->dt = 0x1000 / satan_camera_point->frames;
            satan_camera_point->v.vx = *t->script++ - satan_camera_point->pos.vx;
            satan_camera_point->v.vy = *t->script++ - satan_camera_point->pos.vy;
            satan_camera_point->v.vz = *t->script++ - satan_camera_point->pos.vz;
            break;
        case 6:
            if (!(satan_camera_point->actor = *t->script++))
                satan_camera_point->actor = t->actor;
            satan_camera_point->bone = *t->script++;
            break;
        case 7:
            satan_camera_point->actor = -1;
            break;
        case 0:
        case 9:
            satan_camera_point->frames = satan_script_value(&t->script);
            break;
        case 8:
            D_80162084 = *t->script++;
            break;
        default:
            t->state = -1;
            return;
        }
    }
    satan_camera_point = &satan_camera_eye;
    satan_camera_other = &satan_camera_target;
    for (i = 0; i < 2; i++) {
        switch (satan_camera_point->op) {
        case 4:
            satan_camera_point->v.vx += satan_camera_point->a.vx;
            satan_camera_point->v.vy += satan_camera_point->a.vy;
            satan_camera_point->v.vz += satan_camera_point->a.vz;
        case 2:
            satan_camera_point->pos.vx += satan_camera_point->v.vx;
            satan_camera_point->pos.vy += satan_camera_point->v.vy;
            satan_camera_point->pos.vz += satan_camera_point->v.vz;
            break;
        case 3:
            satan_camera_point->a.vx += satan_camera_point->v.vx;
            satan_camera_point->a.vy += satan_camera_point->v.vy;
            satan_camera_point->a.vz += satan_camera_point->v.vz;
            satan_camera_point->t += satan_camera_point->dt;
            v->vx = satan_camera_other->pos.vx - satan_camera_point->a.vx;
            v->vy = satan_camera_other->pos.vy - satan_camera_point->a.vy;
            v->vz = satan_camera_other->pos.vz - satan_camera_point->a.vz;
            VectorNormalS(v, d);
            satan_camera_point->pos.vx = satan_camera_other->pos.vx - (d->vx * satan_camera_point->t >> 12);
            satan_camera_point->pos.vy = satan_camera_other->pos.vy - (d->vy * satan_camera_point->t >> 12);
            satan_camera_point->pos.vz = satan_camera_other->pos.vz - (d->vz * satan_camera_point->t >> 12);
            break;
        case 5:
            s = satan_ease(satan_camera_point->t += satan_camera_point->dt, satan_camera_point->curve);
            satan_camera_point->pos.vx = satan_camera_point->a.vx + (satan_camera_point->v.vx * s >> 12);
            satan_camera_point->pos.vy = satan_camera_point->a.vy + (satan_camera_point->v.vy * s >> 12);
            satan_camera_point->pos.vz = satan_camera_point->a.vz + (satan_camera_point->v.vz * s >> 12);
            break;
        case 0:
        case 1:
            break;
        }
        satan_camera_point->frames--;
        satan_camera_point = &satan_camera_target;
        satan_camera_other = &satan_camera_eye;
    }
place:
    if (t->m) {
        if (satan_camera_eye.op != 9) {
            SetRotMatrix(t->m);
            SetTransMatrix(t->m);
            if (satan_camera_eye.actor == -1) {
                RotTrans(&satan_camera_eye.pos, v, &flag);
                D_80158D00.vx = v->vx;
                D_80158D00.vy = v->vy;
                D_80158D00.vz = v->vz;
            } else {
                ApplyRotMatrix(&satan_camera_eye.pos, v);
                if (satan_camera_eye.bone != -1) {
                    battle_bone_position(satan_camera_eye.actor, satan_camera_eye.bone, d);
                } else {
                    d->vx = D_801518E4[satan_camera_eye.actor].node.pos.vx;
                    d->vy = D_801518E4[satan_camera_eye.actor].node.pos.vy;
                    d->vz = D_801518E4[satan_camera_eye.actor].node.pos.vz;
                }
                D_80158D00.vx = v->vx + d->vx;
                D_80158D00.vy = v->vy + d->vy;
                D_80158D00.vz = v->vz + d->vz;
                SetRotMatrix(t->m);
                SetTransMatrix(t->m);
            }
        }
        if (satan_camera_target.op == 9)
            return;
        if (satan_camera_target.actor == -1) {
            RotTrans(&satan_camera_target.pos, v, &flag);
            D_801031E8.vx = v->vx;
            D_801031E8.vy = v->vy;
            D_801031E8.vz = v->vz;
        } else {
            ApplyRotMatrix(&satan_camera_target.pos, v);
            if (satan_camera_target.bone != -1) {
                battle_bone_position(satan_camera_target.actor, satan_camera_target.bone, d);
            } else {
                d->vx = D_801518E4[satan_camera_target.actor].node.pos.vx;
                d->vy = D_801518E4[satan_camera_target.actor].node.pos.vy;
                d->vz = D_801518E4[satan_camera_target.actor].node.pos.vz;
            }
            D_801031E8.vx = v->vx + d->vx;
            D_801031E8.vy = v->vy + d->vy;
            D_801031E8.vz = v->vz + d->vz;
        }
    } else {
        if (satan_camera_eye.op != 9)
            D_80158D00 = satan_camera_eye.pos;
        if (satan_camera_target.op != 9)
            D_801031E8 = satan_camera_target.pos;
    }
}



void satan_camera_start(short *script, MATRIX *m, int actor)
{
    SatanCamera *t = (SatanCamera *)&D_801621F0[battle_task60_start(satan_camera_task)];

    t->script = script;
    t->m = m;
    t->actor = actor;
}

/* Ends the camera's turn (satan_hand_camera_task) once the camera is done. */
void satan_camera_wait_task(void)
{
    SatanRun *t;

    if (D_80062D98)
        return;
    t = (SatanRun *)&D_80162978[D_8015169C];
    if (satan_flags & 2)
        t->state = -1;
    t->frame++;
}

/* A camera run by hand in phases rather than by the script: up and round the place, then away. Nothing starts it. */
void satan_hand_camera_task(void)
{
    SVECTOR rot, v;
    MATRIX m;
    long flag;
    SatanRun *t;
    int n;

    if (D_80062D98) {
        SetRotMatrix(&satan_place);
        SetTransMatrix(&satan_place);
        RotTransSV(&satan_hand_cam.eye, &D_80158D00, &flag);
        RotTransSV(&satan_hand_cam.look, &D_801031E8, &flag);
        return;
    }
    t = (SatanRun *)&D_801621F0[D_801590D4];
    if (satan_flags & 0x80) {
        D_800FAFDC = 0;
        t->state = -1;
        return;
    }
    switch (t->phase) {
    case 0:
        satan_hand_cam.eye.vx = -3000;
        satan_hand_cam.eye.vy = -500;
        satan_hand_cam.eye.vz = -9000;
        satan_hand_cam.look.vx = 0;
        satan_hand_cam.look.vy = 0;
        satan_hand_cam.look.vz = 0;
        satan_hand_cam.pivot = satan_hand_cam.look;
        satan_hand_cam.turn.pad = 0;
        satan_hand_cam.look_move.pad = 0;
        satan_hand_cam.eye_move.pad = 0;
        D_800FAFDC = 1;
        t->phase++;
    case 1:
        if (t->step < 10)
            break;
        t->step = 0;
        t->phase++;
    case 2:
        if (!t->step) {
            satan_hand_cam.eye_move.vy = -3500;
            satan_hand_cam.eye_move.pad = -24;
            satan_hand_cam.turn_step.vy = 16;
            satan_hand_cam.eye_move.vx = 0;
            satan_hand_cam.eye_move.vz = 0;
            satan_hand_cam.turn.pad = 160;
        }
        if (satan_hand_cam.eye_move.pad)
            break;
        t->step = 0;
        t->phase++;
    case 3:
        if (!t->step) {
            satan_hand_cam.turn_step.vy = 16;
            satan_hand_cam.turn.pad = 80;
        }
        if (satan_hand_cam.eye_move.pad)
            break;
        t->step = 0;
        t->phase++;
    case 4:
        if (t->step)
            break;
        satan_hand_cam.eye_move.vy = -3500;
        satan_hand_cam.eye_move.pad = -32;
        satan_hand_cam.turn_step.vy = 16;
        satan_hand_cam.eye_move.vx = 0;
        satan_hand_cam.eye_move.vz = 0;
        satan_hand_cam.turn.pad = 160;
        break;
    case 5:
        if (!t->step) {
            satan_hand_cam.eye.vx = 3000;
            satan_hand_cam.eye.vy = -2800;
            satan_hand_cam.eye.vz = -10000;
            battle_task_start(satan_camera_wait_task);
        }
        if (!(satan_flags & 0x80))
            break;
        t->step = 0;
        t->phase++;
    case 6:
        if (t->step < 4)
            break;
        D_800FAFDC = 0;
        t->state = -1;
        satan_flags |= 2;
        break;
    case 10:
        if (!t->step) {
            n = 1600;
            satan_hand_cam.eye_move.vx = satan_hand_cam.dir.vx * n >> 12;
            satan_hand_cam.eye_move.vy = 2000;
            satan_hand_cam.eye_move.vz = satan_hand_cam.dir.vz * n >> 12;
            satan_hand_cam.eye_move.pad = -40;
            satan_hand_cam.turn_step.vy = 16;
            satan_hand_cam.turn.pad = 80;
            battle_task_start(satan_camera_wait_task);
        }
        if (satan_flags & 0x80) {
            t->phase = 6;
            t->step = 0;
        }
        break;
    }
    if (satan_hand_cam.eye_move.pad) {
        if (satan_hand_cam.eye_move.pad < 0) {
            n = -satan_hand_cam.eye_move.pad;
            satan_hand_cam.eye_step.vx = satan_hand_cam.eye_move.vx / n;
            satan_hand_cam.eye_step.vy = satan_hand_cam.eye_move.vy / n;
            satan_hand_cam.eye_step.vz = satan_hand_cam.eye_move.vz / n;
            satan_hand_cam.eye_move.pad = n;
        } else {
            satan_hand_cam.eye_move.pad--;
            satan_hand_cam.eye.vx += satan_hand_cam.eye_step.vx;
            satan_hand_cam.eye.vy += satan_hand_cam.eye_step.vy;
            satan_hand_cam.eye.vz += satan_hand_cam.eye_step.vz;
        }
    }
    if (satan_hand_cam.look_move.pad) {
        if (satan_hand_cam.look_move.pad < 0) {
            n = -satan_hand_cam.look_move.pad;
            satan_hand_cam.look_step.vx = satan_hand_cam.look_move.vx / n;
            satan_hand_cam.look_step.vy = satan_hand_cam.look_move.vy / n;
            satan_hand_cam.look_step.vz = satan_hand_cam.look_move.vz / n;
            satan_hand_cam.look_move.pad = n;
        } else {
            satan_hand_cam.look_move.pad--;
            satan_hand_cam.look.vx += satan_hand_cam.look_step.vx;
            satan_hand_cam.look.vy += satan_hand_cam.look_step.vy;
            satan_hand_cam.look.vz += satan_hand_cam.look_step.vz;
        }
    }
    if (satan_hand_cam.turn.pad) {
        if (satan_hand_cam.turn.pad < 0) {
            n = -satan_hand_cam.turn.pad;
            satan_hand_cam.turn_step.vy = satan_hand_cam.turn.vy / n;
            satan_hand_cam.turn.pad = n;
        } else {
            satan_hand_cam.turn.pad--;
            rot.vx = 0;
            rot.vy = satan_hand_cam.turn_step.vy;
            rot.vz = 0;
            RotMatrix(&rot, &m);
            v.vx = satan_hand_cam.eye.vx - satan_hand_cam.pivot.vx;
            v.vy = 0;
            v.vz = satan_hand_cam.eye.vz - satan_hand_cam.pivot.vz;
            ApplyMatrixSV(&m, &v, &v);
            satan_hand_cam.eye.vx = v.vx + satan_hand_cam.pivot.vx;
            satan_hand_cam.eye.vz = v.vz + satan_hand_cam.pivot.vz;
        }
    }
    SetRotMatrix(&satan_place);
    SetTransMatrix(&satan_place);
    RotTransSV(&satan_hand_cam.eye, &D_80158D00, &flag);
    RotTransSV(&satan_hand_cam.look, &D_801031E8, &flag);
    satan_hand_cam.dir.vx = satan_hand_cam.look.vx - satan_hand_cam.eye.vx;
    satan_hand_cam.dir.vy = satan_hand_cam.look.vy - satan_hand_cam.eye.vy;
    satan_hand_cam.dir.vz = satan_hand_cam.look.vz - satan_hand_cam.eye.vz;
    VectorNormal(&satan_hand_cam.dir, &satan_hand_cam.dir);
    t->frame++;
    t->step++;
}

/* Empties the trails. */
void satan_trails_clear(void)
{
    int i, j;

    for (i = 0; i < 8; i++) {
        satan_trails[i].head = satan_trails[i].tail = satan_trails[i].count = 0;
        for (j = 0; j < 8; j++)
            satan_trails[i].points[j] = 0;
    }
}

/* Adds p to the trail r, dropping the oldest when full. */
void satan_trail_push(SatanTrail *r, SVECTOR *p)
{
    int head, tail, count;

    head = r->head;
    tail = r->tail;
    count = r->count;
    r->points[head++] = p;
    if (++count >= 8)
        count = 8;
    if (head >= 8)
        head = 0;
    if (head == tail) {
        tail++;
        if (--count < 0)
            count = 0;
        if (tail >= 8)
            tail = 0;
    }
    r->head = head;
    r->tail = tail;
    r->count = count;
}

/* No shots flying. */
void satan_shots_clear(void)
{
    int i;

    satan_shot_count = 0;
    for (i = 0; i < 8; i++)
        satan_shots[i].flags = 0;
}

#ifdef NON_MATCHING
/* Scheduling: the game stores the distance before setting up the turn's arguments, this C after (and the branch steals one). */
/* A frame of a shot's flight: turns toward its target (flagging it once near), moves on and sets its matrix. */
void satan_shot_fly(SatanShot *h)
{
    VECTOR v, axis;
    MATRIX turn, m;
    int dist, a;

    h->to.vx = h->target.vx - h->pos.vx;
    h->to.vy = h->target.vy - h->pos.vy;
    h->to.vz = h->target.vz - h->pos.vz;
    dist = SquareRoot0(VectorNormal(&h->to, &h->to));
    if (dist <= h->near) {
        if (!(h->flags & 0x40000000))
            h->flags |= 0x80000000;
    } else
        h->flags &= 0x3FFFFFFF;
    h->dist = dist;
    h->last_speed = dist = h->speed;
    a = satan_turn_between(&h->dir, &h->to, &v);
    h->want = a;
    if (h->flags & 0x4000000 && h->max_turn < a)
        a = h->max_turn;
    h->turn = a;
    satan_axis_matrix(a, &turn, &v);
    ApplyMatrixLV(&turn, &h->dir, &h->dir);
    h->last = h->pos;
    h->pos.vx += dist * h->dir.vx >> 12;
    h->pos.vy += dist * h->dir.vy >> 12;
    h->pos.vz += dist * h->dir.vz >> 12;
    if (h->flags & 0x10000000) {
        satan_axis_matrix(satan_turn_between(&h->up, &h->dir, &v), &h->m, &v);
        return;
    }
    v.vx = h->dir.vx;
    v.vy = 0;
    v.vz = h->dir.vz;
    VectorNormal(&v, &v);
    satan_axis_matrix(satan_turn_between(&h->up, &v, &axis), &turn, &axis);
    satan_axis_matrix(satan_turn_between(&v, &h->dir, &axis), &m, &axis);
    MulMatrix0(&m, &turn, &h->m);
}
#else
INCLUDE_ASM("asm/magic/satan/nonmatchings/satan", satan_shot_fly);
#endif

/* A shot: flies (leaving its trail), re-aimed level at its launch's aim once near its first target, then climbing; drawn
 * with its trail of motes, fading from frame 43; 55 frames. */
void satan_shot_task(void)
{
    SVECTOR rot; /* unused: the game's frame has room for these */
    MATRIX m;
    VECTOR scale, d, unused;
    SVECTOR v;
    SatanShotTask *t = (SatanShotTask *)&D_80162978[D_8015169C];
    SatanShot *h = &satan_shots[t->shot];
    SatanTrail *r = &satan_trails[t->shot];
    BattleDraw *draw;
    int size, i, k;
    unsigned char shade;

    if (!D_80062D98) {
        satan_shot_fly(h);
        satan_trail_points[t->shot][r->head] = h->pos;
        satan_trail_push(r, &satan_trail_points[t->shot][r->head]);
    }
    switch (t->phase) {
    case 0:
        if (h->flags >= 0)
            break;
        ApplyMatrixSV(&satan_place, &satan_launches[t->launch].aim, &v);
        v.vx += satan_place.t[0];
        v.vy += satan_place.t[1];
        v.vz += satan_place.t[2];
        d.vx = v.vx - h->pos.vx;
        d.vy = 0;
        d.vz = v.vz - h->pos.vz;
        VectorNormal(&d, &d);
        i = 1200;
        h->target.vx = h->pos.vx + (d.vx * i >> 12);
        h->target.vy = h->pos.vy;
        h->target.vz = h->pos.vz + (d.vz * i >> 12);
        h->max_turn = satan_launches[t->launch].aim_turn;
        h->flags |= 0x40000000;
        t->phase = 1;
        break;
    case 1:
        h->target.vy -= 5;
        break;
    }
    m = satan_place;
    MulMatrix2(&h->m, &m);
    m.t[0] = h->pos.vx;
    m.t[1] = h->pos.vy;
    m.t[2] = h->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    draw = DRAW;
    draw->model = satan_shot_model;
    draw->flags = 0x88;
    draw->uv = 0;
    draw->tpage = 0;
    draw->clut = 0;
    if (t->frame >= 43) {
        k = t->frame - 43;
        draw->shade = k * 341;
        shade = 0x40 - k * 5;
    } else {
        draw->shade = 0;
        shade = 0x40;
    }
    SetFarColor(0, 0, 0);
    satan_packet = battle_draw_part(draw, D_801517C0->ot, 12, satan_packet);
    satan_mote_sprites.r = satan_mote_sprites.g = satan_mote_sprites.b = shade;
    size = 8000;
    for (i = 0, k = r->tail; i < r->count; i++) {
        if (k >= 8)
            k = 0;
        satan_mote_sprites.frame = i * 2;
        battle_place_scaled(r->points[k], size, -(size >> 4));
        k++;
        satan_packet = battle_draw_sprite_set(&satan_mote_sprites, D_801517C0->ot, 12, satan_packet);
    }
    if (t->frame >= 55)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

/* The volley: over its first 10 frames fires each launch due that frame as a shot. */
void satan_volley_task(void)
{
    SatanRun *t;
    SatanShotTask *s;
    SVECTOR v;
    VECTOR dir;
    int i, n;

    if (D_80062D98)
        return;
    t = (SatanRun *)&D_80162978[D_8015169C];
    if ((unsigned short)t->frame < 10) {
        n = satan_shot_count;
        for (i = 0; i < 8; i++) {
            if (satan_launches[i].frame != t->frame)
                continue;
            satan_launches[i].frame = -1;
            s = (SatanShotTask *)&D_80162978[battle_task_start(satan_shot_task)];
            s->scale = 0x1B85;
            s->launch = i;
            s->phase = 0;
            s->shot = n;
            satan_shots[n].flags |= 0x4000000;
            ApplyMatrixSV(&satan_place, &satan_launches[i].from, &v);
            satan_shots[n].pos.vx = v.vx + satan_place.t[0];
            satan_shots[n].pos.vy = v.vy + satan_place.t[1];
            satan_shots[n].pos.vz = v.vz + satan_place.t[2];
            ApplyMatrixSV(&satan_place, &satan_launches[i].to, &v);
            satan_shots[n].target.vx = v.vx + satan_place.t[0];
            satan_shots[n].target.vy = v.vy + satan_place.t[1];
            satan_shots[n].target.vz = v.vz + satan_place.t[2];
            VectorNormal(&satan_launches[i].dir, &dir);
            ApplyMatrixLV(&satan_place, &dir, &satan_shots[n].dir);
            satan_shots[n].max_turn = satan_launches[i].max_turn;
            satan_shots[n].speed = satan_launches[i].speed;
            satan_shots[n].near = 1200;
            ApplyMatrixLV(&satan_place, &satan_up, &satan_shots[n].up);
            satan_trail_points[n][0] = satan_shots[n].pos;
            satan_trail_push(&satan_trails[n], satan_trail_points[n]);
            n++;
        }
        satan_shot_count = n;
    }
    if (t->frame >= 12)
        t->state = -1;
    t->frame++;
}

/* The eyes: two glows, pulled toward the eye by an eighth of their size; grow by grow for 4 frames, then halve; 12
 * frames. */
void satan_eyes_task(void)
{
    SVECTOR rot;
    MATRIX m;
    VECTOR scale, a, b, n;
    SatanGlow *t = (SatanGlow *)&D_80162978[D_8015169C];
    int pull;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    a.vx = -870;
    a.vy = -1370;
    a.vz = -970;
    b.vx = 870;
    b.vy = -1370;
    b.vz = -970;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    ApplyMatrixLV(&satan_place, &a, &a);
    ApplyMatrixLV(&satan_place, &b, &b);
    a.vx += satan_place.t[0];
    a.vy += satan_place.t[1];
    a.vz += satan_place.t[2];
    b.vx += satan_place.t[0];
    b.vy += satan_place.t[1];
    b.vz += satan_place.t[2];
    ApplyMatrixLV(&D_800FA63C.m, &a, &a);
    ApplyMatrixLV(&D_800FA63C.m, &b, &b);
    a.vx += D_800FA63C.m.t[0];
    a.vy += D_800FA63C.m.t[1];
    a.vz += D_800FA63C.m.t[2];
    b.vx += D_800FA63C.m.t[0];
    b.vy += D_800FA63C.m.t[1];
    b.vz += D_800FA63C.m.t[2];
    pull = -(t->scale >> 3);
    VectorNormal(&a, &n);
    a.vx += pull * n.vx >> 12;
    a.vy += pull * n.vy >> 12;
    a.vz += pull * n.vz >> 12;
    VectorNormal(&b, &n);
    b.vx += pull * n.vx >> 12;
    b.vy += pull * n.vy >> 12;
    b.vz += pull * n.vz >> 12;
    SetRotMatrix(&m);
    DRAW->model = satan_eye_model;
    DRAW->flags = 0x88;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    SetFarColor(0, 0, 0);
    /* a whole VECTOR into the translation: its pad lands on scale, done with by now */
    *(VECTOR *)m.t = a;
    SetTransMatrix(&m);
    satan_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, satan_packet);
    *(VECTOR *)m.t = b;
    SetTransMatrix(&m);
    satan_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, satan_packet);
    if (t->frame >= 12)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame < 4)
        t->scale += t->grow;
    else
        t->scale >>= 1;
    t->frame++;
}

/* Draws the stage, flattened and seen from straight above the place, into the rectangle r of the frame not shown. */
void satan_draw_stage_texture(RECT *r)
{
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    long ofx, ofy;
    int sx = 23, sz = 28;

    if (satan_side) {
        m.t[0] = satan_place.t[0] / sx;
        m.t[1] = -(satan_place.t[2] / sz) - 5;
        rot.vx = 0x400;
        rot.vy = 0x800;
        rot.vz = 0;
    } else {
        m.t[0] = -(satan_place.t[0] / sx);
        m.t[1] = satan_place.t[2] / sz - 5;
        rot.vx = 0x400;
        rot.vy = 0;
        rot.vz = 0;
    }
    m.t[2] = 0x200;
    RotMatrix(&rot, &m);
    scale.vx = 0x1000 / sx;
    scale.vy = 1;
    scale.vz = 0x1000 / sz;
    ScaleMatrix(&m, &scale);
    func_80044AC0(&satan_stage_env, &D_800FAFF4[D_800F8368 ^ 1].draw);
    AddPrim(&D_801517C0->tail[5], &satan_stage_env);
    AddPrim(&D_801517C0->tail[5], &satan_stage_quad);
    ReadGeomOffset(&ofx, &ofy);
    SetGeomOffset(r->w / 2, r->h / 2);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    JOB->model = D_8016209C;
    JOB->u.ot = &D_801517C0->tail[5];
    JOB->depth = 0;
    JOB->packet = satan_packet;
    JOB->flags = 1;
    SetFarColor(D_800F5B70.r, D_800F5B70.g, D_800F5B70.b);
    satan_packet = satan_draw_ground(JOB, 0x200);
    SetGeomOffset(ofx, ofy);
    AddPrim(&D_801517C0->tail[5], &satan_stage_tile);
    func_80044978(&satan_stage_area, r);
    AddPrim(&D_801517C0->tail[5], &satan_stage_area);
    satan_stage_origin[0] = r->x;
    satan_stage_origin[1] = r->y;
    func_800449FC(&satan_stage_offset, satan_stage_origin);
    AddPrim(&D_801517C0->tail[5], &satan_stage_offset);
}

/* Sets the morphing model's vertices to a key shape. */
void satan_set_shape(SVECTOR *shape)
{
    int i;

    for (i = 0; i < 309; i++)
        satan_model_verts[i] = shape[i];
}

/* The step from one key shape to the next. */
void satan_shape_step(SVECTOR *from, SVECTOR *to, SVECTOR *step)
{
    int i;

    for (i = 0; i < 309; i++) {
        step[i].vx = to[i].vx - from[i].vx;
        step[i].vy = to[i].vy - from[i].vy;
        step[i].vz = to[i].vz - from[i].vz;
    }
}

/* Draws the morphing model plainly. Nothing calls it. */
void satan_model_draw_unused(void)
{
    DRAW->model = satan_model;
    DRAW->flags = 0x80;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    satan_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, satan_packet);
}

/* Draws the morphing model through job. Nothing calls it. */
void satan_model_job_unused(SatanJob *job, int fade)
{
    job->model = satan_model;
    job->depth = 12;
    job->u.ot = D_801517C0->ot;
    job->packet = satan_packet;
    job->flags = 0;
    satan_packet = satan_draw_ground(job, fade);
}

/* Lifts the actors standing over the rising model by rise (0x1000 whole), and hides their shadows while lifted. */
void satan_lift_actors(SatanJob *job, int rise)
{
    SVECTOR *pos;
    int x0, x1, z0, z1, i, d;

    job->model = satan_model;
    job->flags = satan_side;
    if (satan_side) {
        x0 = satan_place.t[0] - 0x888;
        x1 = satan_place.t[0] + 0x888;
        z0 = satan_place.t[2] - 0xD58;
        z1 = satan_place.t[2] + 0xE70;
    } else {
        x0 = satan_place.t[0] - 0x888;
        x1 = satan_place.t[0] + 0x888;
        z0 = satan_place.t[2] - 0xE70;
        z1 = satan_place.t[2] + 0xD58;
    }
    D_800D3544 = 0;
    D_800D3546 = 0;
    for (i = 0; i < 10; i++) {
        pos = &D_801518E4[i].node.pos;
        if (pos->vx < x0 || pos->vx > x1)
            continue;
        if (pos->vz < z0 || pos->vz > z1)
            continue;
        satan_ground_under(job, pos);
        if (!job->found)
            continue;
        job->point.vy = satan_saved_pos[i].vy;
        d = satan_plane_drop(&job->point, &job->ground, &job->normal) * rise >> 12;
        D_801518E4[i].node.pos.vy = satan_saved_pos[i].vy - d;
        if (d)
            D_801518E4[i].flags25 |= 0x10;
        else if (!(satan_saved_flags[i] & 0x10))
            D_801518E4[i].flags25 &= ~0x10;
    }
}

/* The model's run: rises out of the ground over 16 frames (sound 0x14C); the eyes glow at 4 (0x189), hits due at 21;
 * on the last call it sinks; else it morphs to its second shape over 16 frames (0x14B), fires its volley at 6 of the
 * next phase (0x1A5) and sinks after 70; sinking takes 33 frames (0x152), then it shatters. */
void satan_model_task(void)
{
    SVECTOR rot; /* unused: the game's frame has room for it */
    MATRIX m;
    VECTOR scale;
    SatanRun *t = (SatanRun *)&D_801621F0[D_801590D4];
    SatanJob *job = JOB;
    SatanGlow *g;
    int fade, rise, height, morph;

    switch (t->phase) {
    case 0:
        height = t->step * 219;
        rise = (t->step + 1) * 219;
        fade = t->step << 8;
        if (D_80062D98)
            break;
        if (!t->step)
            battle_sound(0x20, battle_pan_of_targets(satan_targets), 0x14C);
        if (t->step < 16)
            break;
        t->phase = 1;
        t->step = 0;
    case 1:
        rise = 0xDB6;
        height = 0xDB6;
        fade = 0x1000;
        if (D_80062D98)
            break;
        if (t->step == 4) {
            g = (SatanGlow *)&D_80162978[battle_task_start(satan_eyes_task)];
            g->scale = 0;
            g->grow = 0xE49;
            battle_sound(0x20, battle_pan_of_targets(satan_targets), 0x189);
        }
        if (t->step == 21) {
            satan_flags |= 0x40000040;
            t->step += 1;
        }
        if (t->step < 32)
            break;
        if (satan_flags & 0x20000000)
            t->phase = 4;
        else
            t->phase = 2;
        t->step = 0;
        break;
    case 2:
        rise = 0xDB6;
        height = 0xDB6;
        fade = 0x1000;
        if (D_80062D98)
            break;
        if (t->step == 1)
            battle_sound(0x20, battle_pan_of_targets(satan_targets), 0x14B);
        morph = t->step << 8;
        satan_set_shape(satan_shape1);
        gteMIMefunc(satan_model_verts, satan_morph_step, 309, morph);
        if (t->step < 16)
            break;
        t->phase = 3;
        t->step = 0;
    case 3:
        rise = 0xDB6;
        height = 0xDB6;
        fade = 0x1000;
        if (D_80062D98)
            break;
        if (!t->step)
            battle_sound(0x20, battle_pan_of_targets(satan_targets), 0x1A5);
        if (t->step == 6)
            battle_task_start(satan_volley_task);
        if (t->step < 70)
            break;
        t->phase = 4;
        t->step = 0;
        break;
    case 4:
        height = 0xDB6;
        rise = 0xDB6 - (t->step + 1) * 109;
        if (rise < 0)
            rise = 0;
        if (D_80062D98)
            break;
        if (t->step == 1)
            battle_sound(0x20, battle_pan_of_targets(satan_targets), 0x152);
        if (t->step < 33)
            break;
        t->phase = 5;
        t->step = 0;
        break;
    case 5:
        fade = 0;
        rise = 0;
        height = 0;
        if (D_80062D98)
            break;
        if (t->step < 2)
            break;
        t->phase = 6;
        t->step = 0;
    case 6:
        fade = 0;
        rise = 0;
        height = 0;
        t->state = -1;
        satan_flags |= 0x10000000;
        break;
    }
    m = satan_place;
    scale.vx = scale.vz = 0x1000;
    scale.vy = height;
    ScaleMatrix(&m, &scale);
    job->model = satan_model;
    job->depth = 12;
    job->u.ot = D_801517C0->ot;
    job->packet = satan_packet;
    if (t->phase < 4) {
        CompMatrix(&D_800FA63C.m, &m, &m);
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        job->flags = 2;
        job->rgb = 0x80808080;
        satan_packet = satan_draw_ground(job, fade);
    } else {
        CompMatrix(&D_800FA63C.m, &m, &job->camera);
        SetFarColor(0, 0, 0);
        satan_packet = satan_fall(job, t->step + 4);
    }
    satan_lift_actors(job, rise);
    if (satan_flags & 0x40000000)
        return;
    if (D_80062D98)
        return;
    t->frame++;
    t->step++;
}

/* The effect's run, on the targets' middle: the model's run starts at 15; the stage fades out over 16-32 and back in
 * from the model's end; hits at 41 and (unless the last call) at 97; ends 8 frames after the model. */
void satan_run_task(void)
{
    BattleTask *tasks;
    SatanRun *t, *s;
    int fade, i, bit, targets;

    if (satan_flags & 0x40000000)
        return;
    if (D_80062D98)
        return;
    tasks = D_801621F0;
    t = (SatanRun *)&tasks[D_801590D4];
    switch (t->phase) {
    case 0:
        if (t->frame < 15)
            break;
        t->phase = 1;
    case 1:
        s = (SatanRun *)&tasks[battle_task60_start(satan_model_task)];
        s->pos = t->pos;
        s->step = 0;
        s->phase = 0;
        t->phase = 2;
    case 2:
        break;
    }
    if (satan_flags & 0x10000000) {
        satan_flags &= ~0x10000000;
        t->step = t->frame;
    }
    if (t->frame < 16)
        fade = 0;
    else if (t->frame >= 16 && t->frame < 32) {
        D_800F5B70.r = D_800F5B70.g = D_800F5B70.b = 0;
        fade = (t->frame - 16) << 7;
    } else if (t->frame < t->step)
        fade = 0x800;
    else
        fade = 0x800 - ((t->frame - t->step) << 8);
    if (t->frame == 41) {
        for (i = 0; i < 10; i++) {
            bit = 1 << i;
            targets = satan_targets;
            if (bit & targets)
                battle_queue_target_hit(i);
        }
    }
    if (t->frame == 97 && !(satan_flags & 0x20000000)) {
        for (i = 0; i < 10; i++) {
            bit = 1 << i;
            targets = satan_targets;
            if (bit & targets)
                battle_queue_target_hit(i);
        }
    }
    if (t->frame >= t->step + 8) {
        if (!(satan_flags & 0x20000000)) {
            for (i = 0; i < 10; i++) {
                D_801518E4[i].node.pos.vy = satan_saved_pos[i].vy;
                if (!(satan_saved_flags[i] & 0x10))
                    D_801518E4[i].flags25 &= ~0x10;
            }
        }
        fade = 0;
        t->state = -1;
        D_800FAFDC = 0;
        satan_flags |= 0x800000C0;
    }
    D_800F5B70.fade = fade;
    t->frame++;
}

#ifdef NON_MATCHING
/* One register: the game loads the attacker's facing into a2, this C into v0. */
/* Sets the run up at the targets' middle, the place turned to the attacker's side; keeps where everyone stands, draws
 * the stage into the texture, readies the model, the shots and the trails, and starts the camera script. Ends at once. */
void satan_setup_task(void)
{
    SVECTOR rot;
    SatanRun *s;
    int facing, i;

    D_80162978[D_8015169C].t.state = -1;
    s = (SatanRun *)&D_801621F0[battle_task60_start(satan_run_task)];
    battle_targets_middle(satan_targets, &s->pos);
    s->pos.vy = 0;
    s->phase = 0;
    s->step = 362;
    facing = D_801518E4[satan_attacker].node.rot.vy;
    if (facing >= 0x400 && facing < 0xC00)
        satan_side = 0;
    else
        satan_side = 1;
    rot.vx = 0;
    rot.vy = satan_side * 2048;
    rot.vz = 0;
    RotMatrix(&rot, &satan_place);
    satan_place.t[0] = s->pos.vx;
    satan_place.t[1] = 0;
    satan_place.t[2] = s->pos.vz;
    satan_draw_stage_texture(&satan_stage_rect);
    for (i = 0; i < 10; i++) {
        satan_saved_pos[i] = D_801518E4[i].node.pos;
        satan_saved_flags[i] = D_801518E4[i].flags25;
    }
    JOB->model = satan_model;
    satan_bin_ground(JOB);
    satan_shape_step((SVECTOR *)(satan_model + 1), satan_shape0, satan_morph_step);
    satan_shots_clear();
    satan_trails_clear();
    JOB->u.verts = (unsigned char *)satan_shape0;
    satan_shatter(JOB);
    satan_camera_start(satan_camera_script, &satan_place, satan_attacker);
}
#else
INCLUDE_ASM("asm/magic/satan/nonmatchings/satan", satan_setup_task);
#endif

void satan_hold_task(void)
{
    SatanHold *t = (SatanHold *)&D_80162978[D_8015169C];

    if (t->mask & satan_flags)
        t->state = -1;
}

/* Points at this frame's packets; ends with the effect. */
void satan_flip_task(void)
{
    satan_packet = !D_800F8368 ? satan_packets0 : satan_packets1;
    if (satan_flags < 0)
        *satan_flip = -1;
}

void satan_begin(int targets, int attacker)
{
    satan_flip = (int *)&D_801621F0[battle_task60_start(satan_flip_task)];
    battle_queue_tim(satan_texture, 3, 0x80, 0);
    battle_queue_load_image(&satan_pixels_rect, satan_pixels);
    ((SatanHold *)&D_80162978[battle_task_start(satan_hold_task)])->mask = 0x40;
    battle_task_start(satan_setup_task);
    satan_targets = targets;
    satan_attacker = attacker;
    satan_flags = 0;
    D_800FAFDC = 1;
}

/* The second call: the run goes on, to its end at once when the attacker is its own target. */
void satan_continue(int targets, int attacker)
{
    ((SatanHold *)&D_80162978[battle_task_start(satan_hold_task)])->mask = 0x80;
    satan_flags &= ~0x40000000;
    if (targets == 1 << attacker)
        satan_flags |= 0x20000000;
    satan_targets = targets;
    satan_attacker = attacker;
}
