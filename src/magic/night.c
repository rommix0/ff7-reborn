/* MAGIC/NIGHT.BIN: 0x801B0000-0x801B25F4, then its texture, models and sprite sets, then the trails' records and its
 * packet buffers. On the first target: the screen fades dark, a dome rises and spreads over it (sound 0x21B), sparks
 * rise from frame 36, from 50 every other frame a coloured shell swells and fades round the target, at 60 four streaks
 * spiral up off the ground trailing sparkles; the hit at 65, the screen fades back from 77; sounds 0x16A, 0x17B and 0.
 * The dome's texture is wrapped round its quads once at the start. GCC 2.6.3, ASPSX 2.21, -G0, --expand-div. */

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

/* libgte's inline macros as this file has them; the NATIVE forms run them on the PC's GTE. */
#undef gte_ldv0
#ifdef NATIVE
#define gte_ldv0(v) (gte_write(0, ((unsigned int *)(v))[0]), gte_write(1, ((unsigned int *)(v))[1]))
#define gte_ldv3(a, b, c)                                                                                              \
    (gte_ldv0(a), gte_write(2, ((unsigned int *)(b))[0]), gte_write(3, ((unsigned int *)(b))[1]),                      \
     gte_write(4, ((unsigned int *)(c))[0]), gte_write(5, ((unsigned int *)(c))[1]))
#define gte_rtpt() gte_cmd(0x280030)
#define gte_rtps() gte_cmd(0x180001)
#define gte_nclip() gte_cmd(0x1400006)
#define gte_avsz4() gte_cmd(0x168002E)
#define gte_dpcs() gte_cmd(0x780010)
#define gte_stopz(p) (*(int *)(p) = gte_read(24))
#define gte_stotz(p) (*(int *)(p) = gte_read(7))
#define gte_stsxy(p) (*(int *)(p) = gte_read(14))
#define gte_stsxy3(a, b, c) (*(int *)(a) = gte_read(12), *(int *)(b) = gte_read(13), *(int *)(c) = gte_read(14))
#define gte_ldrgb(p) gte_write(6, *(unsigned int *)(p))
#define gte_lddp(v) gte_write(8, (v))
#define gte_strgb(p) (*(unsigned int *)(p) = gte_read(22))
#else
#define gte_ldv0(v) __asm__ volatile("lwc2 $0, 0(%0)\nlwc2 $1, 4(%0)" : : "r"(v))
#define gte_ldv3(a, b, c)                                                                                              \
    __asm__ volatile("lwc2 $0, 0(%0)\nlwc2 $1, 4(%0)\nlwc2 $2, 0(%1)\nlwc2 $3, 4(%1)\nlwc2 $4, 0(%2)\nlwc2 $5, 4(%2)" \
                     :                                                                                                 \
                     : "r"(a), "r"(b), "r"(c))
#define gte_rtpt() __asm__ volatile("nop\nnop\n.word 0x4A280030")
#define gte_rtps() __asm__ volatile("nop\nnop\n.word 0x4A180001")
#define gte_nclip() __asm__ volatile("nop\nnop\n.word 0x4B400006")
#define gte_avsz4() __asm__ volatile("nop\nnop\n.word 0x4B68002E")
#define gte_dpcs() __asm__ volatile("nop\nnop\n.word 0x4A780010")
#define gte_stopz(p) __asm__ volatile("swc2 $24, 0(%0)" : : "r"(p) : "memory")
#define gte_stotz(p) __asm__ volatile("swc2 $7, 0(%0)" : : "r"(p) : "memory")
#define gte_stsxy(p) __asm__ volatile("swc2 $14, 0(%0)" : : "r"(p) : "memory")
#define gte_stsxy3(a, b, c)                                                                                            \
    __asm__ volatile("swc2 $12, 0(%0)\nswc2 $13, 0(%1)\nswc2 $14, 0(%2)" : : "r"(a), "r"(b), "r"(c) : "memory")
#define gte_ldrgb(p) __asm__ volatile("lwc2 $6, 0(%0)" : : "r"(p))
#define gte_lddp(v) __asm__ volatile("mtc2 %0, $8" : : "r"(v))
#define gte_strgb(p) __asm__ volatile("swc2 $22, 0(%0)" : : "r"(p) : "memory")
#endif

/* libgte's colour. */
typedef struct {
    unsigned char r, g, b, cd;
} CVECTOR;

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

/* A model's textured quads as the dome's wrap reads them, and its shaded quads: corners (byte offsets into the
 * vertices), then the texture's corners or each corner's colour (its first byte how far to fade toward black). */
typedef struct {
    unsigned short v[4];
    unsigned char u0, v0;
    unsigned short clut;
    unsigned char u1, v1, u2, v2, u3, v3;
    unsigned short shade;
} NightTexQuad;
typedef struct {
    unsigned short v[4];
    unsigned char c[4][4];
} NightQuad;

/* The scratchpad's work while a model is drawn or wrapped. */
typedef struct {
    unsigned int *model; /* its vertices' size, the vertices, then its polygon lists */
    unsigned int *ot;
    int depth; /* the ordering table's, in bits */
    unsigned int *packet;
    unsigned int tpage;
    int opz; /* nclip's */
    int pad18;
    int otz;
    unsigned char pad20[0x44];
    SVECTOR v[4]; /* a polygon's corners */
    unsigned char pad84[0x18];
    VECTOR up;   /* the wrap's: straight down the screen */
    VECTOR dir;  /* toward a quad's middle, flat */
    VECTOR axis; /* the turn from up to dir */
    int padCC[2];
    CVECTOR rgb;  /* a shaded corner's colour, faded once */
    int padD8;
    CVECTOR base; /* the shaded quads' colour */
    CVECTOR far;  /* and the one they fade to */
} NightModel;
#define MODEL_PAD ((NightModel *)0x1F800000)
#define DRAW_PAD ((BattleDraw *)0x1F800000)

/* A quad of the dome in the wrap's sort: its turn round the dome, which quad, whether in the upper row. */
typedef union {
    struct {
        short angle;
        unsigned char index, upper;
    } q;
    int word; /* the sort swaps them whole */
} NightSlice;

/* A streak's trail: a ring of up to cap of its last points, oldest at tail, the newest two last and prev. */
typedef struct {
    int head, tail, len, cap;
    int last, prev;
    SVECTOR *slot[20];
} NightTrail;

/* Every task of the file sees its slot this way. */
typedef struct {
    short state, frame;
    SVECTOR pos; /* pos.pad: a streak's frames to wait */
    short turn, spin;
    short w, dw; /* the dome's width and its step; a shell's tilt about x; a streak's radius */
    short h, dh; /* the dome's height and its step; a shell's tilt about z */
    short size, grow; /* a spark's: its size and CLUT; a streak's grow is its rise */
    short life; /* a shell's frames; a streak's trail */
    short waited; /* a streak's */
} NightTask;
#define TASK(i) ((NightTask *)&D_80162978[i])

void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
int battle_pan_of(SVECTOR *v);
void battle_fade_in(int n);
void battle_fade_out(int n);
int rand(void);
int rsin(int a);
int rcos(int a);
int ratan2(int y, int x);
int SquareRoot12(int a);
void OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix2(MATRIX *m0, MATRIX *m1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);

/* BATTLE.X's screen fade: its colour and how far it fades. */
typedef struct {
    unsigned char r, g, b, pad;
    short fade;
} BattleFade;
extern BattleFade D_800F5B70;

extern unsigned char night_texture[]; /* the texture */
extern unsigned char night_streak_model[]; /* a streak */
extern unsigned int night_dome_model[]; /* the dome, its texture wrapped round it at the start */
extern unsigned int night_shell_model[]; /* a shell */
extern VECTOR night_streak_dir; /* a streak's model's own direction */
extern BattleSpriteSet night_sparkle; /* a trail's sparkle */
extern BattleSpriteSet night_spark; /* a spark */
extern unsigned char night_packets0[0xC000], night_packets1[0xC000]; /* the packets of this frame and the last */
extern unsigned int *night_packet; /* the next free packet */
extern int *night_flip; /* the flip task's record */
extern int night_targets; /* the targets */
extern int night_target; /* the first target */
extern int night_attacker; /* the attacker */
extern NightTrail night_trails[4]; /* the streaks' trails */
extern SVECTOR night_trail_points[4][20]; /* and their points */
extern NightSlice night_upper_slices[24], night_lower_slices[24]; /* the dome's upper and lower quads */

void night_setup(int targets, int attacker);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void night_flip_task(void)
{
    night_packet = !D_800F8368 ? (unsigned int *)night_packets0 : (unsigned int *)night_packets1;
    if (D_80162080 < 2)
        *night_flip = -1;
}

void night_start(int targets, int attacker)
{
    night_setup(targets, attacker);
}

/* The turn from a to b: their cross product, normalised into axis, and the angle between them. */
int night_turn_between(VECTOR *a, VECTOR *b, VECTOR *axis)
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
void night_axis_matrix(int angle, MATRIX *m, VECTOR *axis);

#ifdef NON_MATCHING
/* Register allocation only: x and the constant 0x1000 swap t4 and t5. */
void night_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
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
INCLUDE_ASM("asm/magic/night/nonmatchings/night", night_axis_matrix);
#endif

/* Moves p onto the plane through o with normal n. */
void night_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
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
short night_plane_drop(SVECTOR *a, SVECTOR *b, VECTOR *n)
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

/* Wraps the texture round a dome's quads: each by its turn round the dome from straight down the screen, the upper
 * row and the lower each sorted by it and given an even share of the texture's width, the upper row its middle band,
 * the lower its bottom. Returns the quads. */
NightTexQuad *night_wrap_quads(NightModel *m, unsigned char *verts, int *list);

#ifdef NON_MATCHING
/* Registers and loop forms: the sort keeps j as a counter (this C's ends on a pointer) and the last loop's registers
 * differ; 9 forms tried. */
NightTexQuad *night_wrap_quads(NightModel *m, unsigned char *verts, int *list)
{
    int count;
    NightTexQuad *q = (NightTexQuad *)(list + 1);
    SVECTOR *a;
    int i, tmp, j, x, y, z, angle, half, rem, u, prev, nup, nlo;

    m->up.vx = 0;
    m->up.vy = 0;
    m->up.vz = -0x1000;
    count = *list;
    nup = nlo = 0;
    for (i = 0; i < count; i++, q++) {
        a = (SVECTOR *)(verts + q->v[0]);
        x = a->vx;
        y = a->vy;
        z = a->vz;
        a = (SVECTOR *)(verts + q->v[1]);
        x += a->vx;
        y += a->vy;
        z += a->vz;
        a = (SVECTOR *)(verts + q->v[2]);
        x += a->vx;
        y += a->vy;
        z += a->vz;
        a = (SVECTOR *)(verts + q->v[3]);
        x += a->vx;
        y += a->vy;
        z += a->vz;
        q->u0 = q->u1 = q->u2 = q->u3 = 0;
        x /= 4;
        y /= 4;
        z /= 4;
        m->dir.vx = x;
        m->dir.vy = 0;
        m->dir.vz = z;
        VectorNormal(&m->dir, &m->dir);
        angle = night_turn_between(&m->up, &m->dir, &m->axis);
        if (m->axis.vy > 0)
            angle = 0x1000 - angle;
        if (y < -0x22B) {
            night_upper_slices[nup].q.angle = angle;
            night_upper_slices[nup].q.index = i;
            night_upper_slices[nup].q.upper = 1;
            nup++;
        } else {
            night_lower_slices[nlo].q.angle = angle;
            night_lower_slices[nlo].q.index = i;
            night_lower_slices[nlo].q.upper = 0;
            nlo++;
        }
    }
    half = count / 2;
    for (i = 0; i < half - 1; i++) {
        for (j = i + 1; j < half; j++) {
            if (night_upper_slices[i].q.angle > night_upper_slices[j].q.angle) {
                tmp = *(int *)&night_upper_slices[i];
                *(int *)&night_upper_slices[i] = *(int *)&night_upper_slices[j];
                *(int *)&night_upper_slices[j] = tmp;
            }
            if (night_lower_slices[i].q.angle > night_lower_slices[j].q.angle) {
                tmp = *(int *)&night_lower_slices[i];
                *(int *)&night_lower_slices[i] = *(int *)&night_lower_slices[j];
                *(int *)&night_lower_slices[j] = tmp;
            }
        }
    }
    u = 0xFF;
    rem = 0x100 % half;
    q = (NightTexQuad *)(list + 1);
    for (i = 0; i < half; i++) {
        x = night_upper_slices[i].q.index;
        y = night_lower_slices[i].q.index;
        if (i < half - rem)
            z = u - 0x100 / half;
        else {
            z = u - 0x100 / half - 1;
            if (z < 0)
                z = 0;
        }
        prev = u;
        u = z;
        q[x].u0 = q[x].u2 = u;
        q[x].u1 = q[x].u3 = prev;
        q[x].v0 = q[x].v1 = 0xC0;
        q[x].v2 = q[x].v3 = 0x80;
        q[y].u0 = q[y].u2 = prev;
        q[y].u1 = q[y].u3 = u;
        q[y].v0 = q[y].v1 = 0xC0;
        q[y].v2 = q[y].v3 = 0xFF;
    }
    return q;
}
#else
INCLUDE_ASM("asm/magic/night/nonmatchings/night", night_wrap_quads);
#endif

/* Wraps the dome's texture (its first list), on the scratchpad's stack. */
unsigned int *night_wrap_model(NightModel *m)
{
    unsigned char *verts = (unsigned char *)(m->model + 1);
    unsigned int *p = (unsigned int *)(verts + m->model[0]);

    m->tpage = *p & 0xFFFF0000;
    SetSpadStack(0x1F8003FC);
    night_wrap_quads(m, verts, (int *)(p + 1));
    ResetSpadStack();
    return m->packet;
}

/* Draws a model's shaded quads, two-sided and semi-transparent: each corner the model's colour faded toward black by
 * its byte, then toward the far colour by dp. */
unsigned short *night_draw_g4_faded(NightModel *m, unsigned char *verts, unsigned short *list, int dp)
{
    int count = *(int *)list;
    int i, k;
    POLY_G4 *poly = (POLY_G4 *)m->packet;
    int shift = 14 - m->depth;
    NightQuad *t = (NightQuad *)(list + 2);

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
            SetFarColor(m->far.r, m->far.g, m->far.b);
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
            SetFarColor(m->far.r, m->far.g, m->far.b);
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
            SetFarColor(m->far.r, m->far.g, m->far.b);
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
            SetFarColor(m->far.r, m->far.g, m->far.b);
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
unsigned int *night_draw_model_faded(NightModel *m, int dp)
{
    unsigned char *verts = (unsigned char *)(m->model + 1);
    unsigned short *p = (unsigned short *)(verts + m->model[0]);

    m->tpage = *(unsigned int *)p & 0xFFFF0000;
    SetSpadStack(0x1F8003FC);
    night_draw_g4_faded(m, verts, p + 6, dp);
    ResetSpadStack();
    return m->packet;
}


/* Adds point p (in the trail's points) as the trail's newest: the oldest dropped once it holds cap. */
void night_trail_add(NightTrail *tr, SVECTOR *p);

#ifdef NON_MATCHING
/* Registers: the game moves tr to a2 and keeps head in a0 with a copy for the next slot (2 instructions more); 6 forms
 * tried. */
void night_trail_add(NightTrail *tr, SVECTOR *p)
{
    int head = tr->head;
    int tail = tr->tail;
    int len = tr->len;
    int cap = tr->cap;

    tr->prev = tr->last;
    tr->last = head;
    tr->slot[head] = p;
    if (++head >= cap)
        head = 0;
    if (++len >= cap)
        len = cap;
    tr->head = head;
    if (head == tail) {
        if (++tail >= cap)
            tail = 0;
        len--;
    }
    tr->tail = tail;
    tr->len = len;
    tr->cap = cap;
}
#else
INCLUDE_ASM("asm/magic/night/nonmatchings/night", night_trail_add);
#endif

/* A streak: after its wait, it circles up off the ground round pos, turned along its path, its trail of sparkles
 * behind; fades in over 4 frames and out from 20, 28 frames. */
void night_streak_task(void);

#ifdef NON_MATCHING
/* Registers and frame: pts and b swap s0/s1, the frame has 8 bytes less and one copy fewer; 7 forms tried. */
void night_streak_task(void)
{
    NightTask *t = TASK(D_8015169C);
    NightTrail *tr = &night_trails[t->life];
    SVECTOR *pts = night_trail_points[t->life];
    SVECTOR rot, v;
    MATRIX m, r;
    VECTOR scale, d, axis;
    SVECTOR *a, *b;
    BattleDraw *pad;
    int grey, i, k, s;

    if (t->waited < t->pos.pad) {
        if (D_80062D98)
            return;
        t->waited++;
        return;
    }
    rot.vx = 0;
    rot.vy = t->turn;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    v.vx = 0;
    v.vy = 0;
    v.vz = -t->w;
    ApplyMatrixSV(&m, &v, &v);
    v.vx += t->pos.vx;
    v.vy += t->pos.vy;
    v.vz += t->pos.vz;
    if (!D_80062D98) {
        pts[tr->head] = v;
        night_trail_add(tr, &pts[tr->head]);
    }
    if (!t->frame) {
        if (D_80062D98)
            return;
        t->frame++;
        t->turn += t->spin;
        return;
    }
    a = &pts[tr->last];
    b = &pts[tr->prev];
    d.vx = a->vx - b->vx;
    d.vy = 0;
    d.vz = a->vz - b->vz;
    VectorNormal(&d, &d);
    night_axis_matrix(night_turn_between(&night_streak_dir, &d, &axis), &m, &axis);
    axis.vx = a->vx - b->vx;
    axis.vy = a->vy - b->vy;
    axis.vz = a->vz - b->vz;
    VectorNormal(&axis, &axis);
    night_axis_matrix(night_turn_between(&d, &axis, &axis), &r, &axis);
    MulMatrix2(&r, &m);
    m.t[0] = a->vx;
    m.t[1] = a->vy;
    m.t[2] = a->vz;
    scale.vx = scale.vy = scale.vz = t->size;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    pad = DRAW_PAD;
    pad->model = night_streak_model;
    pad->flags = 0x88;
    pad->uv = 0;
    pad->shade = 0;
    pad->tpage = 0;
    pad->clut = 0;
    if (t->frame < 4) {
        pad->shade = 0x1000 - (t->frame << 9);
        grey = t->frame * 14;
    } else if (t->frame >= 20) {
        k = t->frame - 20;
        pad->shade = k << 9;
        grey = 0x70 - k * 14;
    } else {
        pad->shade = 0;
        grey = 0x70;
    }
    SetFarColor(0, 0, 0);
    s = 0x1C20;
    night_packet = battle_draw_part(pad, D_801517C0->ot, 12, night_packet);
    night_sparkle.r = night_sparkle.g = night_sparkle.b = grey;
    k = tr->tail;
    for (i = 0; i < tr->len; i++) {
        if (k >= 8)
            k = 0;
        night_sparkle.frame = i * 2;
        VIEW(battle_place_scaled, MATRIX *(*)(SVECTOR *, short, int))(tr->slot[k++], s, -(s >> 4));
        night_packet = (unsigned int *)battle_draw_sprite_set(&night_sparkle, D_801517C0->ot, 12, (POLY_FT4 *)night_packet);
    }
    if (t->frame >= 28)
        t->state = -1;
    if (D_80062D98)
        return;
    t->turn += t->spin;
    t->spin += t->spin >> 6;
    t->pos.vy += t->grow;
    if (t->frame < 12)
        t->grow += t->grow >> 4;
    else
        t->grow += t->grow / 12;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/night/nonmatchings/night", night_streak_task);
#endif

/* A shell swelling round the target, tilted, its colour running red to blue then fading; life frames. */
void night_shell_task(void)
{
    NightTask *t = TASK(D_8015169C);
    SVECTOR rot;
    MATRIX m, r;
    VECTOR scale;
    NightModel *pad;
    int third, dp;

    rot.vx = 0;
    rot.vy = t->turn;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    rot.vx = t->w;
    rot.vy = 0;
    rot.vz = t->h;
    RotMatrix(&rot, &r);
    MulMatrix2(&r, &m);
    scale.vx = scale.vy = scale.vz = t->size;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    pad = MODEL_PAD;
    pad->model = night_shell_model;
    pad->depth = 12;
    pad->ot = D_801517C0->ot;
    pad->packet = night_packet;
    third = (short)(t->life / 3);
    if (t->frame < third) {
        pad->base.r = 0x80;
        pad->base.g = 8;
        pad->base.b = 0x10;
        pad->far.r = 0x60;
        pad->far.g = 8;
        pad->far.b = 0x80;
        dp = 0x1000 / third * t->frame;
    } else if (t->frame < third * 2) {
        pad->base.r = 0x60;
        pad->base.g = 8;
        pad->base.b = 0x80;
        pad->far.r = 0x10;
        pad->far.g = 8;
        pad->far.b = 0x80;
        dp = 0x1000 / third * (t->frame - third);
    } else if (t->frame < 9) {
        pad->base.r = 0x10;
        pad->base.g = 8;
        pad->base.b = 0x80;
        pad->far.r = 0x10;
        pad->far.g = 8;
        pad->far.b = 0x80;
        dp = 0;
    } else {
        pad->base.r = 0x10;
        pad->base.g = 8;
        pad->base.b = 0x80;
        pad->far.r = 0;
        pad->far.g = 0;
        pad->far.b = 0;
        dp = (t->frame - 9) << 9;
    }
    night_packet = night_draw_model_faded(pad, dp);
    if (t->frame >= t->life)
        t->state = -1;
    if (D_80062D98)
        return;
    t->turn += t->spin;
    t->size += t->grow;
    t->frame++;
    t->grow += t->grow >> 4;
}

/* A spark: its flipbook, 8 frames. */
void night_spark_task(void)
{
    NightTask *t = TASK(D_8015169C);

    night_spark.frame = t->frame | 0x8000;
    night_spark.clut = t->grow;
    battle_place_scaled(&t->pos, t->size, -(t->size >> 4));
    night_packet = (unsigned int *)battle_draw_sprite_set(&night_spark, D_801517C0->ot, 12, (POLY_FT4 *)night_packet);
    if (t->frame >= 8)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

/* The dome over the target, turning as it spreads and rises, fading from 24; 36 frames. */
void night_dome_task(void)
{
    NightTask *t = TASK(D_8015169C);
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = t->turn;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vz = t->w;
    scale.vy = t->h;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW_PAD->model = night_dome_model;
    DRAW_PAD->flags = 0x28;
    DRAW_PAD->uv = 0;
    DRAW_PAD->shade = 0x80;
    DRAW_PAD->tpage = 0x20;
    DRAW_PAD->clut = 0;
    if (t->frame >= 24)
        DRAW_PAD->shade -= (t->frame - 24) * 10;
    night_packet = battle_draw_part(DRAW_PAD, D_801517C0->ot, 12, night_packet);
    if (t->frame >= 36)
        t->state = -1;
    if (D_80062D98)
        return;
    t->turn += t->spin;
    t->spin -= t->spin >> 6;
    t->w += t->dw;
    if (t->frame < 22)
        t->h += t->dh;
    if (!t->frame)
        battle_sound(0x29, battle_pan_of(&t->pos), 0x21B);
    t->frame++;
}

/* The effect's run at the target, 85 frames. */
void night_main_task(void)
{
    NightTask *t;
    NightTask *n;
    int i, d, size, spread, fade;
    NightTrail *tr;

    if (D_80062D98)
        return;
    t = TASK(D_8015169C);
    if (t->frame >= 13 && t->frame < 21) {
        if (t->frame == 13)
            battle_fade_in(1);
        if (t->frame == 15)
            battle_fade_out(2);
    }
    if (t->frame == 21) {
        n = TASK(battle_task_start(night_dome_task));
        n->pos = t->pos;
        n->pos.vy = 0;
        n->turn = 0;
        n->spin = 0x120;
        n->w = (t->size << 12) / 655;
        n->dw = (n->w >> 1) / 22;
        n->h = 0;
        n->dh = n->w / 3;
        n->dh /= 11;
    }
    if (t->frame >= 36 && t->frame < 57) {
        d = (short)(t->size / 3);
        spread = d * 2;
        size = spread;
        if (size > 0x4F2)
            size = 0x4F2;
        size <<= 4;
        for (i = 0; i < 2; i++) {
            n = TASK(battle_task_start(night_spark_task));
            n->pos = t->pos;
            n->pos.vx += rand() % (d * 4) - spread;
            n->pos.vy += rand() % (d * 4) - spread;
            n->pos.vz += rand() % (d * 4) - spread;
            n->size = size * (rand() % 2304 + 0x600) >> 12;
            n->grow = rand() % 3 << 6;
        }
    }
    if (t->frame >= 50 && t->frame < 65 && t->frame & 1) {
        n = TASK(battle_task_start(night_shell_task));
        n->pos = t->pos;
        n->turn = rand() % 4096;
        n->spin = rand() % 170 + 0x80;
        if (n->turn & 1)
            n->spin = -n->spin;
        n->w = rand() % 1024 - 512;
        n->h = (t->frame * 700 & 0xFFF) + rand() % 500;
        size = (t->size << 12) / 1350;
        n->size = size * (rand() % 1536 + 0xB00) >> 12;
        n->grow = size >> 4;
        n->life = rand() % 9 + 17;
    }
    if (t->frame == 60) {
        spread = t->size + (t->size >> 1);
        for (i = 0; i < 4; i++) {
            n = TASK(battle_task_start(night_streak_task));
            n->pos = t->pos;
            n->pos.vy = -108;
            n->pos.pad = rand() % 8 + i;
            n->turn = rand() % 4096;
            n->spin = rand() % 120 + 70;
            if (n->turn & 1)
                n->spin = -n->spin;
            n->w = spread + rand() % 200;
            n->size = 0x1851;
            n->grow = -(rand() % 50 + 28);
            n->life = i;
            n->waited = 0;
            tr = &night_trails[i];
            tr->len = 0;
            tr->tail = 0;
            night_trails[i].cap = 8;
            night_trails[i].head = 0;
            night_trails[i].last = -1;
        }
    }
    if (t->frame == 50)
        battle_sound(0x28, battle_pan_of(&t->pos), 0x16A);
    else if (t->frame == 60)
        battle_sound(0x29, battle_pan_of(&t->pos), 0x17B);
    else if (t->frame == 85)
        battle_sound(0x29, battle_pan_of(&t->pos), 0);
    if (t->frame < 6) {
        D_800F5B70.r = D_800F5B70.g = D_800F5B70.b = 0;
        fade = t->frame * 341;
    } else if (t->frame >= 77)
        fade = 0x800 - (t->frame - 77) * 256;
    else
        fade = 0x800;
    if (t->frame == 65)
        battle_queue_target_hit(night_target);
    if (t->frame >= 85) {
        fade = 0;
        t->state = -1;
    }
    D_800F5B70.fade = fade;
    t->frame++;
}

/* Starts the run at the first target, its size from the target's; wraps the dome's texture. */
void night_begin_task(void)
{
    NightTask *t;
    int size;
    BattleTask *tasks;

    D_80162978[D_8015169C].s.state = -1;
    tasks = D_80162978;
    t = (NightTask *)&tasks[battle_task_start(night_main_task)];
    battle_bone_position(night_target, D_801518E4[night_target].bone[0], &t->pos);
    size = D_801518E4[night_target].size + 0x1B0;
    if (size > 0x76C)
        size = 0x76C;
    t->size = size;
    MODEL_PAD->model = night_dome_model;
    night_wrap_model(MODEL_PAD);
}

void night_setup(int targets, int attacker)
{
    int i, n;

    night_flip = (int *)&D_80162978[battle_task_start(night_flip_task)];
    battle_queue_tim(night_texture, 0, 0, 0);
    night_targets = targets;
    for (i = 0, n = 0; i < 10; i++) {
        if ((targets >> i) & 1 && ++n == 1)
            night_target = i;
    }
    night_attacker = attacker;
    battle_task_start(night_begin_task);
}
