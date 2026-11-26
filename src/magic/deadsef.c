/* MAGIC/DEADSEF.BIN, a dying enemy's dissolve: 0x801B0000-0x801B3958 (its two switch tables first), then two models,
 * its tables and the camera script. The first enemy (actor 4) glows and fades for 200 frames while the screen flashes
 * on a schedule and rings of light and sparks rise round it; then its every polygon is pulled off its skeleton into a
 * loose shard (centre plus corner offsets) and the shards drift off and scatter in a sweep for 510 frames, drawn by a
 * renderer of their own; a white flash ends it and the enemy and the party are hidden. A camera script runs under a

 * matrix at the enemy. Sounds 0x2DA and 0x2DB. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

typedef struct {
    unsigned char r, g, b, cd;
} CVECTOR;

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the stage's fade colour */
extern unsigned char D_800FAFDC;  /* set while an effect moves the camera */
extern short D_80162084;
extern BattleVec D_80158D00, D_801031E8; /* the camera's eye and the point it looks at */
extern short D_801590D4; /* the battle task running (D_801621F0) */

MATRIX *TransposeMatrix(MATRIX *m0, MATRIX *m1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
int VectorNormalS(VECTOR *v0, SVECTOR *v1);
int SquareRoot0(int a);
int rsin(int a);
int rand(void);
void battle_matrix_relative(MATRIX *a, MATRIX *b, MATRIX *out);
MATRIX *battle_place_under_camera(SVECTOR *pos, int dist, MATRIX *m);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void battle_fade_in(int n);
void battle_fade_out(int n);
void battle_ease_start(int to, int n);
int battle_task60_start(void (*fn)(void));
void *battle_flash_view(int r, int g, int b); /* battle_scene.c says unsigned char: this file passes ints unmasked */

/* Single GTE moves and commands for the renderer's C; the NATIVE forms run them on the PC's GTE. */
#ifdef NATIVE
unsigned int gte_read_ctrl(int reg);
#define gte_mtc2(reg, v) gte_write(reg, (v))
#define gte_mfc2(reg) ((int)gte_read(reg))
#define gte_cfc2(reg) ((int)gte_read_ctrl(reg))
#define gte_rtpt() gte_cmd(0x280030)
#define gte_rtps() gte_cmd(0x180001)
#define gte_avsz3() gte_cmd(0x158002D)
#define gte_avsz4() gte_cmd(0x168002E)
#define gte_dpcs() gte_cmd(0x780010)
#define gte_dpct() gte_cmd(0xF8002A)
#else
#define gte_mtc2(reg, v) __asm__ volatile("mtc2 %z0, $" #reg : : "rJ"(v))
#define gte_mfc2(reg)                                                                                                  \
    ({                                                                                                                 \
        int _v;                                                                                                        \
        __asm__ volatile("mfc2 %0, $" #reg "\nnop" : "=r"(_v));                                                        \
        _v;                                                                                                            \
    })
#define gte_cfc2(reg)                                                                                                  \
    ({                                                                                                                 \
        int _v;                                                                                                        \
        __asm__ volatile("cfc2 %0, $" #reg "\nnop" : "=r"(_v));                                                        \
        _v;                                                                                                            \
    })
#define gte_rtpt() __asm__ volatile("nop\nnop\n.word 0x4A280030")
#define gte_rtps() __asm__ volatile("nop\nnop\n.word 0x4A180001")
#define gte_avsz3() __asm__ volatile("nop\nnop\n.word 0x4B58002D")
#define gte_avsz4() __asm__ volatile("nop\nnop\n.word 0x4B68002E")
#define gte_dpcs() __asm__ volatile("nop\nnop\n.word 0x4A780010")
#define gte_dpct() __asm__ volatile("nop\nnop\n.word 0x4AF8002A")
#endif

/* The scratchpad as the camera script uses it. */
typedef struct {
    SVECTOR a, b;
    VECTOR c;
} DeadsefCamScratch;
#define CAM_SCRATCH ((DeadsefCamScratch *)0x1F800000)

/* The eye or the target as the camera script moves it (0x2C bytes). */
typedef struct {
    short op;     /* the move running: 2 a line, 3 round the other point, 4 accelerating, 5 eased, 9 none */
    short frames; /* left */
    int dist;     /* from the other point */
    int step;
    short actor; /* followed, -1 none */
    short bone;
    SVECTOR pos; /* from the actor's point while one is followed */
    SVECTOR from; /* where a move started; 4: its acceleration */
    SVECTOR vel; /* a step; 5: the whole move */
    short ease;
} DeadsefCam;

/* The camera script's task. */
typedef struct {
    short state, frame;
    int pad4[2];
    short *script;
    MATRIX *m; /* the script's points are under it; none: in the world */
    short actor; /* followed when a script names actor 0 */
} DeadsefCamTask;

typedef struct {
    short state, frame;
} DeadsefTask;

/* The flash schedule's task: the state is its place in the schedule, -1 past the end. */
typedef struct {
    short step, frame;
} DeadsefFlashes;

/* A ring of light: turned by rot about the enemy, scaled by scale along x and lifted by rise. */
typedef struct {
    short state, frame;
    short pad4[4];
    SVECTOR rot;
    short scale, rise;
} DeadsefRing;

/* A spark: a sprite at pos swelling to size and back over 4 frames. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC[4];
    short size;
} DeadsefSpark;

/* When a shard sets off (frame of the drift) and its speed. */
typedef struct {
    short delay, vel;
} DeadsefShardTime;

/* The scratchpad as the drift uses it. */
typedef struct {
    SVECTOR v;
    VECTOR scale;
    MATRIX m;
} DeadsefSpin;

/* The scratchpad as the ring uses it. */
typedef struct {
    int pad[4];
    MATRIX m;
} DeadsefRingScratch;

#define SHARDS 2428

extern unsigned char deadsef_spark_model[]; /* the spark's model */
extern unsigned char deadsef_ring_model[]; /* the ring's model */
extern MATRIX deadsef_matrix; /* the camera script's points are under it: at the enemy */
extern SVECTOR *deadsef_draw_corners; /* the renderer's corners, in the scratchpad */
extern short deadsef_camera_script[]; /* the camera script */
extern VECTOR *deadsef_cut_corners; /* a polygon's corners as the shards are cut, in the scratchpad (flag after 4) */
extern DeadsefSpin *deadsef_spin;
extern MATRIX deadsef_shard_matrix; /* the shards' place: drifts down 30 a frame */
extern BattleDraw deadsef_part_draw; /* a part of the enemy, as shards */
extern MATRIX *deadsef_shard_view; /* the shards' matrix, in the scratchpad */
extern short deadsef_flash_frames[]; /* the flash schedule's frames, -1 ending */
extern BattleDraw deadsef_ring_part; /* the ring */
extern MATRIX deadsef_ring_base; /* under the camera at the enemy */
extern MATRIX deadsef_ring_stretch; /* a ring's stretch and lift */
extern DeadsefRingScratch *deadsef_ring_scratch;
extern int deadsef_rings_due; /* rings due, 0x100 each */
extern BattleDraw deadsef_spark_draw; /* the spark */
extern int deadsef_sparks_due; /* sparks due, 0x100 each */
extern DeadsefCam deadsef_eye; /* the eye */
extern DeadsefCam deadsef_target; /* the target */
extern DeadsefCam *deadsef_cam_cur, *deadsef_cam_other; /* the one a script step moves, and the other */
extern int deadsef_ring_turn; /* the next ring's turn */
extern SVECTOR deadsef_bone; /* the enemy's bone 0 */
extern SVECTOR deadsef_bone_drift; /* the same, drifting down with the shards */
extern SVECTOR deadsef_shard_corners[SHARDS][4]; /* each shard's corners from its centre */
extern SVECTOR deadsef_shard_centres[SHARDS]; /* each shard's centre */
extern short deadsef_shard_fades[SHARDS]; /* each shard's fade */
extern DeadsefShardTime deadsef_shard_times[SHARDS];
extern short deadsef_script_vars[]; /* the camera script's variables, from 1 */

unsigned int *deadsef_draw_shards(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p, SVECTOR (**offs)[4],
                            SVECTOR **centers, short **shades);
int deadsef_ease(int x, int k);
void deadsef_camera_task(void);
void deadsef_camera_start(short *script, MATRIX *m, int actor);
int deadsef_cut_part(int *model, int n);
void deadsef_cut(void);
void deadsef_drift(int frame);
void deadsef_shards_task(void);
void deadsef_flashes_task(void);
void deadsef_ring_task(void);
void deadsef_rings_task(void);
void deadsef_spark_task(void);
void deadsef_sparks_task(void);
void deadsef_whiteout_task(void);
void deadsef_main_task(void);
void deadsef_begin(int targets, int attacker);

void deadsef_start(int targets, int attacker)
{
    deadsef_begin(targets, attacker);
}

/* A battle_draw_part for the shards: each polygon of the part's four lists (textured triangles and quads, gouraud ones)
 * is drawn at its shard's centre plus corner offsets rather than at its vertices, and depth-cued by its shard's fade;
 * the shards' arrays are stepped past the part's polygons. */
#ifdef NON_MATCHING
/* Compiled C with libgte's inline macros (splat calls it hand-written for its cfc2), 865 instructions: this C does the
 * same work and was not tried against the macros' register moves. */
unsigned int *deadsef_draw_shards(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p, SVECTOR (**offs)[4],
                            SVECTOR **centers, short **shades)
{
    unsigned char *polys = (unsigned char *)d->model + 4 + *(int *)d->model;
    SVECTOR(*o)[4] = *offs;
    SVECTOR *c = *centers, *s;
    short *f = *shades;
    unsigned int tpage, rgb, *z;
    int n, i, k, shift = 14 - depth;
    unsigned char *e, g;

    tpage = d->tpage | (((unsigned short *)polys)[1] & 0x19F);
    n = ((short *)polys)[0];
    for (i = 0, e = polys + 4; i < n; i++, e += 0x10, o++, c++, f++) {
        POLY_FT3 *t = (POLY_FT3 *)p;

        s = deadsef_draw_corners;
        for (k = 0; k < 3; k++) {
            s[k].vx = (*o)[k].vx + c->vx;
            s[k].vy = (*o)[k].vy + c->vy;
            s[k].vz = (*o)[k].vz + c->vz;
        }
        gte_mtc2(0, ((unsigned int *)&s[0])[0]);
        gte_mtc2(1, ((unsigned int *)&s[0])[1]);
        gte_mtc2(2, ((unsigned int *)&s[1])[0]);
        gte_mtc2(3, ((unsigned int *)&s[1])[1]);
        gte_mtc2(4, ((unsigned int *)&s[2])[0]);
        gte_mtc2(5, ((unsigned int *)&s[2])[1]);
        gte_rtpt();
        if (gte_cfc2(31) & 0x60000)
            continue;
        gte_avsz3();
        t->tag = 0x07000000;
        z = &ot[gte_mfc2(7) >> shift];
        addPrim(z, t);
        *(int *)&t->x0 = gte_mfc2(12);
        *(int *)&t->x1 = gte_mfc2(13);
        *(int *)&t->x2 = gte_mfc2(14);
        *(unsigned int *)&t->u0 = *(unsigned int *)(e + 8);
        *(unsigned short *)&t->u1 = *(unsigned short *)(e + 0xC);
        t->tpage = tpage;
        *(unsigned short *)&t->u2 = *(unsigned short *)(e + 0xE);
        if (d->flags & 0x80) {
            g = e[6];
            rgb = g << 16 | g << 8 | 0x24000000 | g;
            if (*f) {
                gte_mtc2(6, rgb);
                gte_mtc2(8, (unsigned short)*f);
                gte_dpcs();
                *(unsigned int *)&t->r0 = gte_mfc2(22);
                t->code = 0x24;
            } else
                *(unsigned int *)&t->r0 = rgb;
        } else /* whatever grey the last polygon left */
            *(unsigned int *)&t->r0 = rgb << 16 | rgb << 8 | 0x24000000 | rgb;
        if (d->flags & 8)
            t->code |= 2;
        p = (unsigned int *)(t + 1);
    }
    n = *(short *)e;
    for (i = 0, e += 4; i < n; i++, e += 0x14, o++, c++, f++) {
        POLY_FT4 *q = (POLY_FT4 *)p;

        s = deadsef_draw_corners;
        for (k = 0; k < 3; k++) {
            s[k].vx = (*o)[k].vx + c->vx;
            s[k].vy = (*o)[k].vy + c->vy;
            s[k].vz = (*o)[k].vz + c->vz;
        }
        gte_mtc2(0, ((unsigned int *)&s[0])[0]);
        gte_mtc2(1, ((unsigned int *)&s[0])[1]);
        gte_mtc2(2, ((unsigned int *)&s[1])[0]);
        gte_mtc2(3, ((unsigned int *)&s[1])[1]);
        gte_mtc2(4, ((unsigned int *)&s[2])[0]);
        gte_mtc2(5, ((unsigned int *)&s[2])[1]);
        gte_rtpt();
        if (gte_cfc2(31) & 0x60000)
            continue;
        *(int *)&q->x0 = gte_mfc2(12);
        *(int *)&q->x1 = gte_mfc2(13);
        *(int *)&q->x2 = gte_mfc2(14);
        s[2].vx = (*o)[3].vx + c->vx;
        s[2].vy = (*o)[3].vy + c->vy;
        s[2].vz = (*o)[3].vz + c->vz;
        gte_mtc2(0, ((unsigned int *)&s[2])[0]);
        gte_mtc2(1, ((unsigned int *)&s[2])[1]);
        gte_rtps();
        *(int *)&q->x3 = gte_mfc2(14);
        gte_avsz4();
        q->tag = 0x09000000;
        z = &ot[gte_mfc2(7) >> shift];
        addPrim(z, q);
        *(unsigned int *)&q->u0 = *(unsigned int *)(e + 8);
        *(unsigned short *)&q->u1 = *(unsigned short *)(e + 0xC);
        *(unsigned short *)&q->u2 = *(unsigned short *)(e + 0xE);
        q->tpage = tpage;
        *(unsigned short *)&q->u3 = *(unsigned short *)(e + 0x10);
        if (d->flags & 0x80) {
            g = e[0x12];
            rgb = g << 16 | g << 8 | 0x2C000000 | g;
            if (*f) {
                gte_mtc2(6, rgb);
                gte_mtc2(8, (unsigned short)*f);
                gte_dpcs();
                *(unsigned int *)&q->r0 = gte_mfc2(22);
                q->code = 0x2C;
            } else
                *(unsigned int *)&q->r0 = rgb;
        } else {
            rgb = d->shade & 0xFF;
            *(unsigned int *)&q->r0 = rgb << 16 | rgb << 8 | 0x2C000000 | rgb;
        }
        if (d->flags & 8)
            q->code |= 2;
        p = (unsigned int *)(q + 1);
    }
    n = *(short *)e;
    for (i = 0, e += 4; i < n; i++, e += 0x14, o++, c++, f++) {
        POLY_G3 *t = (POLY_G3 *)p;
        unsigned int *col = (unsigned int *)(e + 8);

        s = deadsef_draw_corners;
        for (k = 0; k < 3; k++) {
            s[k].vx = (*o)[k].vx + c->vx;
            s[k].vy = (*o)[k].vy + c->vy;
            s[k].vz = (*o)[k].vz + c->vz;
        }
        gte_mtc2(0, ((unsigned int *)&s[0])[0]);
        gte_mtc2(1, ((unsigned int *)&s[0])[1]);
        gte_mtc2(2, ((unsigned int *)&s[1])[0]);
        gte_mtc2(3, ((unsigned int *)&s[1])[1]);
        gte_mtc2(4, ((unsigned int *)&s[2])[0]);
        gte_mtc2(5, ((unsigned int *)&s[2])[1]);
        gte_rtpt();
        if (gte_cfc2(31) & 0x60000)
            continue;
        gte_avsz3();
        t->tag = 0x06000000;
        z = &ot[gte_mfc2(7) >> shift];
        addPrim(z, t);
        *(int *)&t->x0 = gte_mfc2(12);
        *(int *)&t->x1 = gte_mfc2(13);
        *(int *)&t->x2 = gte_mfc2(14);
        if (*f) {
            gte_mtc2(20, col[0]);
            gte_mtc2(21, col[1]);
            gte_mtc2(22, col[2]);
            gte_mtc2(6, col[2]);
            gte_mtc2(8, (unsigned short)*f);
            gte_dpct();
            *(unsigned int *)&t->r0 = gte_mfc2(20);
            *(unsigned int *)&t->r1 = gte_mfc2(21);
            *(unsigned int *)&t->r2 = gte_mfc2(22);
            t->code = 0x30;
        } else {
            *(unsigned int *)&t->r0 = col[0];
            *(unsigned int *)&t->r1 = col[1];
            *(unsigned int *)&t->r2 = col[2];
        }
        if (d->flags & 8)
            t->code |= 2;
        p = (unsigned int *)(t + 1);
    }
    n = *(short *)e;
    for (i = 0, e += 4; i < n; i++, e += 0x18, o++, c++, f++) {
        POLY_G4 *q = (POLY_G4 *)p;
        unsigned int *col = (unsigned int *)(e + 8);

        s = deadsef_draw_corners;
        for (k = 0; k < 3; k++) {
            s[k].vx = (*o)[k].vx + c->vx;
            s[k].vy = (*o)[k].vy + c->vy;
            s[k].vz = (*o)[k].vz + c->vz;
        }
        gte_mtc2(0, ((unsigned int *)&s[0])[0]);
        gte_mtc2(1, ((unsigned int *)&s[0])[1]);
        gte_mtc2(2, ((unsigned int *)&s[1])[0]);
        gte_mtc2(3, ((unsigned int *)&s[1])[1]);
        gte_mtc2(4, ((unsigned int *)&s[2])[0]);
        gte_mtc2(5, ((unsigned int *)&s[2])[1]);
        gte_rtpt();
        if (gte_cfc2(31) & 0x60000)
            continue;
        *(int *)&q->x0 = gte_mfc2(12);
        *(int *)&q->x1 = gte_mfc2(13);
        *(int *)&q->x2 = gte_mfc2(14);
        s[2].vx = (*o)[3].vx + c->vx;
        s[2].vy = (*o)[3].vy + c->vy;
        s[2].vz = (*o)[3].vz + c->vz;
        gte_mtc2(0, ((unsigned int *)&s[2])[0]);
        gte_mtc2(1, ((unsigned int *)&s[2])[1]);
        gte_rtps();
        *(int *)&q->x3 = gte_mfc2(14);
        gte_avsz4();
        q->tag = 0x08000000;
        z = &ot[gte_mfc2(7) >> shift];
        addPrim(z, q);
        if (*f) {
            gte_mtc2(20, col[0]);
            gte_mtc2(21, col[1]);
            gte_mtc2(22, col[2]);
            gte_mtc2(6, col[2]);
            gte_mtc2(8, (unsigned short)*f);
            gte_dpct();
            *(unsigned int *)&q->r0 = gte_mfc2(20);
            *(unsigned int *)&q->r1 = gte_mfc2(21);
            *(unsigned int *)&q->r2 = gte_mfc2(22);
            gte_mtc2(6, col[3]);
            gte_mtc2(8, (unsigned short)*f);
            gte_dpcs();
            *(unsigned int *)&q->r3 = gte_mfc2(22);
            q->code = 0x38;
        } else {
            *(unsigned int *)&q->r0 = col[0];
            *(unsigned int *)&q->r1 = col[1];
            *(unsigned int *)&q->r2 = col[2];
            *(unsigned int *)&q->r3 = col[3];
        }
        if (d->flags & 8)
            q->code |= 2;
        p = (unsigned int *)(q + 1);
    }
    *offs = o;
    *centers = c;
    *shades = f;
    return p;
}
#else
INCLUDE_ASM("asm/magic/deadsef/nonmatchings/deadsef", deadsef_draw_shards);
#endif

/* The camera script's next value: negative, one of its variables. */
int deadsef_script_value(short **pc)
{
    int v = *(*pc)++;

    if (v < 0)
        v = deadsef_script_vars[-v];
    return v;
}

/* Eases x (0-0x1000): each 0x100 of k folds it through a quarter sine (k negative: from the other end), the low byte
 * blends the last fold with x. */
#ifdef NON_MATCHING
/* Two registers: the game keeps the running x in a0 where the folds start from the other end, this C its copy. */
int deadsef_ease(int x, int k)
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
INCLUDE_ASM("asm/magic/deadsef/nonmatchings/deadsef", deadsef_ease);
#endif

/* Where an actor's bone (-1: the actor) is under m. */
void deadsef_point_under(int actor, int bone, MATRIX *m, SVECTOR *out)
{
    MATRIX t;

    if (bone != -1)
        battle_bone_position(actor, bone, out);
    else {
        out->vx = D_801518E4[actor].node.pos.vx;
        out->vy = D_801518E4[actor].node.pos.vy;
        out->vz = D_801518E4[actor].node.pos.vz;
    }
    out->vx -= m->t[0];
    out->vy -= m->t[1];
    out->vz -= m->t[2];
    TransposeMatrix(m, &t);
    ApplyMatrixSV(&t, out, out);
}

/* Runs the camera script: each step moves the eye or the target (op 0x40) for some frames; then both are placed. */
#ifdef NON_MATCHING
/* ANTLION.BIN's camera script task (982 instructions, two switches): this C, ANTLION.BIN's, does the same work and
 * compiles to 873; not matched there either. */

void deadsef_camera_task(void)
{
    DeadsefCamTask *t = (DeadsefCamTask *)&D_80162978[D_8015169C];
    DeadsefCamScratch *s = CAM_SCRATCH;
    long unused[64];
    long flag;
    unsigned short op;
    int i;

    if (D_80062D98)
        goto place;
    if (!t->frame) {
        deadsef_eye.actor = -1;
        deadsef_target.actor = -1;
        deadsef_eye.frames = 0;
        deadsef_target.frames = 0;
        t->frame = 1;
    }
    while (!deadsef_eye.frames || !deadsef_target.frames) {
        op = *t->script++;
        if (op & 0x40) {
            deadsef_cam_cur = &deadsef_eye;
            deadsef_cam_other = &deadsef_target;
        } else {
            deadsef_cam_cur = &deadsef_target;
            deadsef_cam_other = &deadsef_eye;
        }
        deadsef_cam_cur->op = op & 0xFF3F;
        switch (deadsef_cam_cur->op) {
        case 1:
            deadsef_cam_cur->pos.vx = *t->script++;
            deadsef_cam_cur->pos.vy = *t->script++;
            deadsef_cam_cur->pos.vz = *t->script++;
            break;
        case 2:
            deadsef_cam_cur->frames = deadsef_script_value(&t->script);
            deadsef_cam_cur->vel.vx = ((short)*t->script++ - deadsef_cam_cur->pos.vx) / deadsef_cam_cur->frames;
            deadsef_cam_cur->vel.vy = ((short)*t->script++ - deadsef_cam_cur->pos.vy) / deadsef_cam_cur->frames;
            deadsef_cam_cur->vel.vz = ((short)*t->script++ - deadsef_cam_cur->pos.vz) / deadsef_cam_cur->frames;
            break;
        case 3:
            s->a.vx = deadsef_cam_other->pos.vx - deadsef_cam_cur->pos.vx;
            s->a.vy = deadsef_cam_other->pos.vy - deadsef_cam_cur->pos.vy;
            s->a.vz = deadsef_cam_other->pos.vz - deadsef_cam_cur->pos.vz;
            deadsef_cam_cur->dist = SquareRoot0(s->a.vx * s->a.vx + s->a.vy * s->a.vy + s->a.vz * s->a.vz);
            deadsef_cam_cur->from = deadsef_cam_cur->pos;
            deadsef_cam_cur->frames = deadsef_script_value(&t->script);
            s->a.vx = *t->script++;
            s->a.vy = *t->script++;
            s->a.vz = *t->script++;
            deadsef_cam_cur->vel.vx = (s->a.vx - deadsef_cam_cur->pos.vx) / deadsef_cam_cur->frames;
            deadsef_cam_cur->vel.vy = (s->a.vy - deadsef_cam_cur->pos.vy) / deadsef_cam_cur->frames;
            deadsef_cam_cur->vel.vz = (s->a.vz - deadsef_cam_cur->pos.vz) / deadsef_cam_cur->frames;
            if (deadsef_cam_other->op == 2) {
                s->b.vx = deadsef_cam_other->pos.vx + deadsef_cam_other->vel.vx * deadsef_cam_cur->frames;
                s->b.vy = deadsef_cam_other->pos.vy + deadsef_cam_other->vel.vy * deadsef_cam_cur->frames;
                s->b.vz = deadsef_cam_other->pos.vz + deadsef_cam_other->vel.vz * deadsef_cam_cur->frames;
            } else {
                s->b.vx = deadsef_cam_other->pos.vx;
                s->b.vy = deadsef_cam_other->pos.vy;
                s->b.vz = deadsef_cam_other->pos.vz;
            }
            s->a.vx -= s->b.vx;
            s->a.vy -= s->b.vy;
            s->a.vz -= s->b.vz;
            deadsef_cam_cur->step = (SquareRoot0(s->a.vx * s->a.vx + s->a.vy * s->a.vy + s->a.vz * s->a.vz) -
                                deadsef_cam_cur->dist) /
                               deadsef_cam_cur->frames;
            break;
        case 4:
            deadsef_cam_cur->frames = deadsef_script_value(&t->script);
            s->a.vx = *t->script++ - deadsef_cam_cur->pos.vx;
            s->a.vy = *t->script++ - deadsef_cam_cur->pos.vy;
            s->a.vz = *t->script++ - deadsef_cam_cur->pos.vz;
            deadsef_cam_cur->from.vx = (s->a.vx - deadsef_cam_cur->vel.vx * deadsef_cam_cur->frames) * 2 /
                                  (deadsef_cam_cur->frames * deadsef_cam_cur->frames);
            deadsef_cam_cur->from.vy = (s->a.vy - deadsef_cam_cur->vel.vy * deadsef_cam_cur->frames) * 2 /
                                  (deadsef_cam_cur->frames * deadsef_cam_cur->frames);
            deadsef_cam_cur->from.vz = (s->a.vz - deadsef_cam_cur->vel.vz * deadsef_cam_cur->frames) * 2 /
                                  (deadsef_cam_cur->frames * deadsef_cam_cur->frames);
            break;
        case 5:
            deadsef_cam_cur->frames = deadsef_script_value(&t->script);
            deadsef_cam_cur->dist = 0;
            deadsef_cam_cur->from.vy = deadsef_cam_cur->pos.vy;
            deadsef_cam_cur->from.vz = deadsef_cam_cur->pos.vz;
            deadsef_cam_cur->ease = *t->script++;
            deadsef_cam_cur->from.vx = deadsef_cam_cur->pos.vx;
            deadsef_cam_cur->step = 0x1000 / deadsef_cam_cur->frames;
            deadsef_cam_cur->vel.vx = *t->script++ - deadsef_cam_cur->pos.vx;
            deadsef_cam_cur->vel.vy = *t->script++ - deadsef_cam_cur->pos.vy;
            deadsef_cam_cur->vel.vz = *t->script++ - deadsef_cam_cur->pos.vz;
            break;
        case 6:
            deadsef_cam_cur->actor = *t->script++;
            if (!deadsef_cam_cur->actor)
                deadsef_cam_cur->actor = t->actor;
            deadsef_cam_cur->bone = *t->script++;
            deadsef_point_under(deadsef_cam_cur->actor, deadsef_cam_cur->bone, t->m, &s->a);
            deadsef_cam_cur->pos.vx -= s->a.vx;
            deadsef_cam_cur->pos.vy -= s->a.vy;
            deadsef_cam_cur->pos.vz -= s->a.vz;
            break;
        case 7:
            deadsef_point_under(deadsef_cam_cur->actor, deadsef_cam_cur->bone, t->m, &s->a);
            deadsef_cam_cur->pos.vx += s->a.vx;
            deadsef_cam_cur->pos.vy += s->a.vy;
            deadsef_cam_cur->actor = -1;
            deadsef_cam_cur->pos.vz += s->a.vz;
            break;
        case 8:
            D_80162084 = *t->script++;
            break;
        case 0:
        case 9:
            deadsef_cam_cur->frames = deadsef_script_value(&t->script);
            break;
        default:
            t->state = -1;
            return;
        }
    }
    deadsef_cam_cur = &deadsef_eye;
    deadsef_cam_other = &deadsef_target;
    for (i = 0; i < 2; i++) {
        switch (deadsef_cam_cur->op) {
        case 4:
            deadsef_cam_cur->vel.vx += deadsef_cam_cur->from.vx;
            deadsef_cam_cur->vel.vy += deadsef_cam_cur->from.vy;
            deadsef_cam_cur->vel.vz += deadsef_cam_cur->from.vz;
        case 2:
            deadsef_cam_cur->pos.vx += deadsef_cam_cur->vel.vx;
            deadsef_cam_cur->pos.vy += deadsef_cam_cur->vel.vy;
            deadsef_cam_cur->pos.vz += deadsef_cam_cur->vel.vz;
            break;
        case 3:
            deadsef_cam_cur->from.vx += deadsef_cam_cur->vel.vx;
            deadsef_cam_cur->from.vy += deadsef_cam_cur->vel.vy;
            deadsef_cam_cur->from.vz += deadsef_cam_cur->vel.vz;
            deadsef_cam_cur->dist += deadsef_cam_cur->step;
            s->c.vx = deadsef_cam_other->pos.vx - deadsef_cam_cur->from.vx;
            s->c.vy = deadsef_cam_other->pos.vy - deadsef_cam_cur->from.vy;
            s->c.vz = deadsef_cam_other->pos.vz - deadsef_cam_cur->from.vz;
            VectorNormalS(&s->c, &s->a);
            deadsef_cam_cur->pos.vx = deadsef_cam_other->pos.vx - (s->a.vx * deadsef_cam_cur->dist >> 12);
            deadsef_cam_cur->pos.vy = deadsef_cam_other->pos.vy - (s->a.vy * deadsef_cam_cur->dist >> 12);
            deadsef_cam_cur->pos.vz = deadsef_cam_other->pos.vz - (s->a.vz * deadsef_cam_cur->dist >> 12);
            break;
        case 5: {
            int e;

            deadsef_cam_cur->dist += deadsef_cam_cur->step;
            e = deadsef_ease(deadsef_cam_cur->dist, deadsef_cam_cur->ease);
            deadsef_cam_cur->pos.vx = deadsef_cam_cur->from.vx + (deadsef_cam_cur->vel.vx * e >> 12);
            deadsef_cam_cur->pos.vy = deadsef_cam_cur->from.vy + (deadsef_cam_cur->vel.vy * e >> 12);
            deadsef_cam_cur->pos.vz = deadsef_cam_cur->from.vz + (deadsef_cam_cur->vel.vz * e >> 12);
            break;
        }
        }
        deadsef_cam_cur = &deadsef_target;
        deadsef_cam_other = &deadsef_eye;
        deadsef_cam_cur->frames--;
    }
place:
    if (t->m) {
        if (deadsef_eye.op != 9) {
            SetRotMatrix(t->m);
            SetTransMatrix(t->m);
            if (deadsef_eye.actor == -1)
                RotTrans(&deadsef_eye.pos, &s->c, &flag);
            else {
                deadsef_point_under(deadsef_eye.actor, deadsef_eye.bone, t->m, &s->a);
                s->a.vx += deadsef_eye.pos.vx;
                s->a.vy += deadsef_eye.pos.vy;
                s->a.vz += deadsef_eye.pos.vz;
                SetRotMatrix(t->m);
                SetTransMatrix(t->m);
                RotTrans(&s->a, &s->c, &flag);
            }
            D_80158D00.x = s->c.vx;
            D_80158D00.y = s->c.vy;
            D_80158D00.z = s->c.vz;
        }
        if (deadsef_target.op == 9)
            return;
        if (deadsef_target.actor == -1)
            RotTrans(&deadsef_target.pos, &s->c, &flag);
        else {
            deadsef_point_under(deadsef_target.actor, deadsef_target.bone, t->m, &s->a);
            s->a.vx += deadsef_target.pos.vx;
            s->a.vy += deadsef_target.pos.vy;
            s->a.vz += deadsef_target.pos.vz;
            SetRotMatrix(t->m);
            SetTransMatrix(t->m);
            RotTrans(&s->a, &s->c, &flag);
        }
        D_801031E8.x = s->c.vx;
        D_801031E8.y = s->c.vy;
        D_801031E8.z = s->c.vz;
        return;
    }
    if (deadsef_eye.op != 9)
        *(SVECTOR *)&D_80158D00 = deadsef_eye.pos;
    if (deadsef_target.op != 9)
        *(SVECTOR *)&D_801031E8 = deadsef_target.pos;
}
#else
INCLUDE_ASM("asm/magic/deadsef/nonmatchings/deadsef", deadsef_camera_task);
#endif

void deadsef_camera_start(short *script, MATRIX *m, int actor)
{
    DeadsefCamTask *t = (DeadsefCamTask *)&D_80162978[battle_task_start(deadsef_camera_task)];

    t->script = script;
    t->m = m;
    t->actor = actor;
}

/* Cuts a part's polygons (under the rotation and translation set) into shards from shard n on: each polygon's centre,
 * and its corners from it. Returns the next free shard. */
#ifdef NON_MATCHING
/* The triangle lists' corner loops: the game steps the corner pointer itself and copies the centre's index, this C
 * makes a copy of the pointer too (the quad lists match). */
int deadsef_cut_part(int *model, int n)
{
    unsigned char *verts = (unsigned char *)(model + 1);
    short *e = (short *)(verts + *model);
    VECTOR *v;
    int count, i, k;

    count = *e;
    for (i = 0, e += 2; i < count; e += 8, n++, i++) {
        for (k = 0; k < 3; k++)
            RotTrans((SVECTOR *)(verts + e[k]), &deadsef_cut_corners[k], (long *)&deadsef_cut_corners[4]);
        v = deadsef_cut_corners;
        deadsef_shard_centres[n].vx = (v[0].vx + v[1].vx + v[2].vx) / 3;
        deadsef_shard_centres[n].vy = (v[0].vy + v[1].vy + v[2].vy) / 3;
        deadsef_shard_centres[n].vz = (v[0].vz + v[1].vz + v[2].vz) / 3;
        for (k = 0; k < 3; k++) {
            deadsef_shard_corners[n][k].vx = v[k].vx - deadsef_shard_centres[n].vx;
            deadsef_shard_corners[n][k].vy = v[k].vy - deadsef_shard_centres[n].vy;
            deadsef_shard_corners[n][k].vz = v[k].vz - deadsef_shard_centres[n].vz;
        }
    }
    count = *e;
    for (i = 0, e += 2; i < count; e += 10, n++, i++) {
        for (k = 0; k < 4; k++)
            RotTrans((SVECTOR *)(verts + e[k]), &deadsef_cut_corners[k], (long *)&deadsef_cut_corners[4]);
        v = deadsef_cut_corners;
        deadsef_shard_centres[n].vx = (v[0].vx + v[1].vx + v[2].vx + v[3].vx) / 4;
        deadsef_shard_centres[n].vy = (v[0].vy + v[1].vy + v[2].vy + v[3].vy) / 4;
        deadsef_shard_centres[n].vz = (v[0].vz + v[1].vz + v[2].vz + v[3].vz) / 4;
        for (k = 0; k < 4; k++) {
            deadsef_shard_corners[n][k].vx = v[k].vx - deadsef_shard_centres[n].vx;
            deadsef_shard_corners[n][k].vy = v[k].vy - deadsef_shard_centres[n].vy;
            deadsef_shard_corners[n][k].vz = v[k].vz - deadsef_shard_centres[n].vz;
        }
    }
    count = *e;
    for (i = 0, e += 2; i < count; e += 10, n++, i++) {
        for (k = 0; k < 3; k++)
            RotTrans((SVECTOR *)(verts + e[k]), &deadsef_cut_corners[k], (long *)&deadsef_cut_corners[4]);
        v = deadsef_cut_corners;
        deadsef_shard_centres[n].vx = (v[0].vx + v[1].vx + v[2].vx) / 3;
        deadsef_shard_centres[n].vy = (v[0].vy + v[1].vy + v[2].vy) / 3;
        deadsef_shard_centres[n].vz = (v[0].vz + v[1].vz + v[2].vz) / 3;
        for (k = 0; k < 3; k++) {
            deadsef_shard_corners[n][k].vx = v[k].vx - deadsef_shard_centres[n].vx;
            deadsef_shard_corners[n][k].vy = v[k].vy - deadsef_shard_centres[n].vy;
            deadsef_shard_corners[n][k].vz = v[k].vz - deadsef_shard_centres[n].vz;
        }
    }
    count = *e;
    for (i = 0, e += 2; i < count; e += 12, n++, i++) {
        for (k = 0; k < 4; k++)
            RotTrans((SVECTOR *)(verts + e[k]), &deadsef_cut_corners[k], (long *)&deadsef_cut_corners[4]);
        v = deadsef_cut_corners;
        deadsef_shard_centres[n].vx = (v[0].vx + v[1].vx + v[2].vx + v[3].vx) / 4;
        deadsef_shard_centres[n].vy = (v[0].vy + v[1].vy + v[2].vy + v[3].vy) / 4;
        deadsef_shard_centres[n].vz = (v[0].vz + v[1].vz + v[2].vz + v[3].vz) / 4;
        for (k = 0; k < 4; k++) {
            deadsef_shard_corners[n][k].vx = v[k].vx - deadsef_shard_centres[n].vx;
            deadsef_shard_corners[n][k].vy = v[k].vy - deadsef_shard_centres[n].vy;
            deadsef_shard_corners[n][k].vz = v[k].vz - deadsef_shard_centres[n].vz;
        }
    }
    return n;
}
#else
INCLUDE_ASM("asm/magic/deadsef/nonmatchings/deadsef", deadsef_cut_part);
#endif


/* Cuts the enemy's parts into shards and sets each off after a delay by its depth (and a little chance). */
void deadsef_cut(void)
{
    MATRIX m;
    BattleModel *e = &D_801518E4[4];
    int i, n = 0;

    for (i = 0; i < e->bone_count; i++) {
        if (e->parts[i]) {
            battle_matrix_relative(&D_800FA63C.m, &e->bones[i].m, &m);
            SetRotMatrix(&m);
            SetTransMatrix(&m);
            n = deadsef_cut_part(e->parts[i], n);
        }
    }
    for (i = 0; i < SHARDS; i++) {
        deadsef_shard_times[i].delay = (deadsef_shard_centres[i].vz + 3700 + rand() % 200) * 450 / 3700;



        deadsef_shard_times[i].vel = -(rand() % 5);
        deadsef_shard_fades[i] = 0;
    }
}

/* A frame of the drift: a shard due moves along z, faster each frame, and draws its corners in for 40 frames while it
 * fades, then moves 500 a frame for 20, then collapses to a point. */
void deadsef_drift(int frame)
{
    int i, k, f;

    deadsef_spin->v.vz = deadsef_spin->v.vx = deadsef_spin->v.vy = 0;
    RotMatrixYXZ(&deadsef_spin->v, &deadsef_spin->m);
    deadsef_spin->scale.vz = deadsef_spin->scale.vx = deadsef_spin->scale.vy = 0x1000;
    ScaleMatrix(&deadsef_spin->m, &deadsef_spin->scale);
    for (i = 0; i < SHARDS; i++) {
        f = frame - deadsef_shard_times[i].delay;
        if (f < 0)
            continue;
        if (f < 40) {
            deadsef_shard_times[i].vel = (deadsef_shard_times[i].vel * 15 >> 4) - 5;
            deadsef_shard_centres[i].vz += deadsef_shard_times[i].vel;
            /* turns the centre about the enemy by the matrix, which is left unturned */
            deadsef_spin->v.vx = deadsef_shard_centres[i].vx - deadsef_bone.vx;
            deadsef_spin->v.vy = deadsef_shard_centres[i].vy - deadsef_bone.vy;
            ApplyMatrixSV(&deadsef_spin->m, &deadsef_spin->v, &deadsef_spin->v);
            deadsef_shard_centres[i].vx = deadsef_spin->v.vx + deadsef_bone.vx;
            deadsef_shard_centres[i].vy = deadsef_spin->v.vy + deadsef_bone.vy;
            for (k = 0; k < 4; k++) {
                deadsef_shard_corners[i][k].vx = deadsef_shard_corners[i][k].vx * 15 >> 4;
                deadsef_shard_corners[i][k].vy = deadsef_shard_corners[i][k].vy * 15 >> 4;
            }
            deadsef_shard_corners[i][0].vz += 20;
            deadsef_shard_corners[i][2].vz -= 20;
            deadsef_shard_fades[i] = (f << 12) / 40;
        } else if ((f -= 40) < 20)
            deadsef_shard_centres[i].vz -= 500;
        else if (f == 20) {
            for (k = 0; k < 4; k++)
                deadsef_shard_corners[i][k].vx = deadsef_shard_corners[i][k].vy = deadsef_shard_corners[i][k].vz = 0;
        }
    }
}

/* Runs the drift and draws the enemy's parts as shards, drifting the whole 30 a frame, for 510 frames. */
void deadsef_shards_task(void)
{
    DeadsefTask *t = (DeadsefTask *)&D_80162978[D_8015169C];
    SVECTOR(*offs)[4];
    SVECTOR *centers;
    short *shades;
    BattleModel *e;
    int i;

    if (!D_80062D98)
        deadsef_drift(t->frame);
    offs = deadsef_shard_corners;
    centers = deadsef_shard_centres;
    shades = deadsef_shard_fades;
    CompMatrix(&D_800FA63C.m, &deadsef_shard_matrix, deadsef_shard_view);
    SetRotMatrix(deadsef_shard_view);
    SetTransMatrix(deadsef_shard_view);
    SetFarColor(0xFF, 0xFF, 0xFF);
    e = &D_801518E4[4];
    for (i = 0; i < e->bone_count
; i++) {
        if ((deadsef_part_draw.model = e->parts[i]))
            D_80163C74 = deadsef_draw_shards(&deadsef_part_draw, D_801517C0->ot, 12, D_80163C74, &offs, &centers, &shades);
    }
    if (D_80062D98)
        return;
    deadsef_shard_matrix.t[2] -= 30;
    deadsef_bone_drift.vz -= 30;
    if (++t->frame >= 510)
        t->state = -1;
}

/* Flashes the screen at each frame of the schedule, for 2 frames. */
void deadsef_flashes_task(void)
{
    DeadsefFlashes *t = (DeadsefFlashes *)&D_80162978[D_8015169C];

    if (D_80062D98)
        return;
    if (!t->frame)
        t->step = 0;
    if (t->frame == deadsef_flash_frames[t->step])
        battle_fade_in(2);
    if (t->frame == deadsef_flash_frames[t->step] + 2) {
        battle_fade_out(6);
        if (deadsef_flash_frames[++t->step] == -1)
            t->step = -1;
    }
    t->frame++;
}

/* Draws the ring under the matrix set, faded by shade. */
void deadsef_draw_ring(int shade)
{
    SetFarColor(0, 0, 0);
    deadsef_ring_part.shade = shade;
    D_80163C74 = battle_draw_part(&deadsef_ring_part, &D_801517C0->ot[2], 0, D_80163C74);
}

/* A ring: in over 20 frames, out for 5, back over 20. */
void deadsef_ring_task(void)
{
    DeadsefRing *t = (DeadsefRing *)&D_80162978[D_8015169C];
    int f = t->frame, shade;

    if (f < 20)
        shade = 0x1000 - (f << 12) / 20;
    else if ((f -= 20) < 5)
        shade = 0;
    else if ((f -= 5) < 20)
        shade = (f << 12) / 20;
    else {
        t->state = -1;
        return;
    }
    battle_place_under_camera(&deadsef_bone_drift, 0, &deadsef_ring_base);
    RotMatrixYXZ(&t->rot, &deadsef_ring_scratch->m);
    deadsef_ring_scratch->m.t[0] = deadsef_ring_scratch->m.t[1] = deadsef_ring_scratch->m.t[2] = 0;
    CompMatrix(&deadsef_ring_base, &deadsef_ring_scratch->m, &deadsef_ring_scratch->m);
    deadsef_ring_stretch.m[0][0] = t->scale;
    deadsef_ring_stretch.t[1] = t->rise;
    CompMatrix(&deadsef_ring_scratch->m, &deadsef_ring_stretch, &deadsef_ring_scratch->m);
    SetRotMatrix(&deadsef_ring_scratch->m);
    SetTransMatrix(&deadsef_ring_scratch->m);
    deadsef_draw_ring(shade);
    if (!D_80062D98)
        t->frame++;
}

/* Starts 0.625 rings a frame for 140 frames, each turned on from the last. */
void deadsef_rings_task(void)
{
    DeadsefTask *t = (DeadsefTask *)&D_80162978[D_8015169C];
    DeadsefRing *r;

    if (D_80062D98)
        return;
    for (deadsef_rings_due += 0xA0; deadsef_rings_due >= 0x100; deadsef_rings_due -= 0x100) {
        r = (DeadsefRing *)&D_80162978[battle_task_start(deadsef_ring_task)];
        r->rot.vx = 0;
        r->rot.vy = 0;
        r->rot.vz = deadsef_ring_turn += 0x400 + (rand() & 0x7FF);
        r->scale = rand() % 1024 + 0x400;
        r->rise = -(rand() % 200 + 100);
    }
    if (++t->frame >= 140)
        t->state = -1;
}

void deadsef_spark_task(void)
{
    DeadsefSpark *t = (DeadsefSpark *)&D_80162978[D_8015169C];
    SVECTOR unused[2]; /* takes 16 bytes of the game's frame */
    int f = t->frame, s;


    if (f < 2)
        s = t->size * deadsef_ease(f << 11, 0x1FF) >> 12;
    else if ((f -= 2) < 2)
        s = t->size + (-t->size * deadsef_ease((f << 12) >> 1, -0x1FF) >> 12);
    else {
        t->state = -1;
        return;
    }
    battle_place_scaled(&t->pos, (short)s, 0);
    D_80163C74 = battle_draw_part(&deadsef_spark_draw, &D_801517C0->ot[1], 0, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}

/* Starts half a spark a frame for 140 frames, within 800 of the enemy's bone. */
void deadsef_sparks_task(void)
{
    DeadsefTask *t = (DeadsefTask *)&D_80162978[D_8015169C];
    DeadsefSpark *s;

    if (D_80062D98)
        return;
    for (deadsef_sparks_due += 0x80; deadsef_sparks_due >= 0x100; deadsef_sparks_due -= 0x100) {
        s = (DeadsefSpark *)&D_80162978[battle_task_start(deadsef_spark_task)];
        s->pos.vx = rand() % 1600 + (short)(deadsef_bone.vx - 800);
        s->pos.vy = rand() % 1600 + (short)(deadsef_bone.vy - 800);
        s->pos.vz = rand() % 1600 + (short)(deadsef_bone.vz - 800);
        s->size = rand() % 2048;
    }
    if (++t->frame >= 140)
        t->state = -1;
}

/* The closing flash: the view whitens over 60 frames and stays white. A battle task, not an effect one. */
void deadsef_whiteout_task(void)
{
    DeadsefTask *t = (DeadsefTask *)&D_801621F0[D_801590D4];
    int v;

    if (t->frame < 60)
        v = ((t->frame << 12) / 60 * 255) >> 12;
    else
        v = 0xFF;
    D_80163C74 = battle_flash_view(v, v, v);
    if (!D_80062D98)
        t->frame++;
}

/* The effect's timeline: the enemy throbs (its fog by a sine) for 200 frames with the flashes, rings and sparks from
 * 60; at 199 it is cut into shards, which drift from 200; the closing flash at 650, and at 710 the party is hidden. */
void deadsef_main_task(void)
{
    DeadsefTask *t = (DeadsefTask *)&D_80162978[D_8015169C];
    int f, i;

    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 200) {
        if (!f) {
            D_800F5B72 = D_800F5B71 = D_800F5B70 = 0;
            battle_ease_start(0x400, 10);
            D_80151200[4].flagsC |= 2;
            battle_task_start(deadsef_flashes_task);
            D_801518E4[4].far[2] = D_801518E4[4].far[1] = D_801518E4[4].far[0] = 0xFF;
            D_801518E4[4].x14 = 0;
        }
        if (f == 60) {
            battle_task_start(deadsef_rings_task);
            battle_task_start(deadsef_sparks_task);
        }
        if (f == 199) {
            deadsef_cut();
            D_801518E4[4].flags25 |= 2;
            D_80151200[4].flagsC &= ~2;
        }
        /* a quarter of 0-0x2000, written as the game's halving and shift */
        D_801518E4[4].x14 = (unsigned)((rsin((f << 12) * 3 / 200 + 0xC00) + 0x1000) / 2) >> 1;


    } else if ((f -= 200) < 510) {
        if (!f)
            battle_task_start(deadsef_shards_task);
        if (f == 450)
            battle_task60_start(deadsef_whiteout_task);
    } else {
        D_801518E4[4].flags25 = (D_801518E4[4].flags25 & ~2) | 4;
        for (i = 0; i < 3; i++)
            D_801518E4[i].flags25 = (D_801518E4[i].flags25 & ~2) | 4;
        D_800FAFDC = 0;
        t->state = -1;
    }
    t->frame++;
}

void deadsef_begin(int targets, int attacker)
{
    int i;

    battle_bone_position(4, D_801518E4[4].bone[0], &deadsef_bone);
    deadsef_matrix.t[0] = deadsef_bone_drift.vx = deadsef_bone.vx;
    deadsef_matrix.t[1] = deadsef_bone_drift.vy = deadsef_bone.vy;
    deadsef_matrix.t[2] = deadsef_bone_drift.vz = deadsef_bone.vz;
    battle_task_start(deadsef_main_task);
    for (i = 0; i < 3; i++)
        D_801518E4[i].flags25 |= 2;
    deadsef_camera_start(deadsef_camera_script, &deadsef_matrix, 0);
    D_800FAFDC = 1;
    battle_sound(0x21, 0x40, 0x2DA, 0x2DB);
}
