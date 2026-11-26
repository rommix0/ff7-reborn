/* MAGIC/NANNTOKA.BIN: a switch table, then 0x801B0018-0x801B2234, then its texture, models and tables, its packet
 * buffers and its work arrays to 0x801E2DF4. The screen shatters: the frame shown is copied aside in VRAM and redrawn
 * as 21 x 40 tiles of 8 x 8 that fly apart, each turning by one of 15 spinning turns and falling, while a wipe of 170
 * lines scrolls the copy; meanwhile models swoop in (a flash, two turning shapes, three tumbling pieces, a last one
 * rising), and from frame 30 to 215 sparks stream out of a point far down the view as glowing lines, faster and more
 * of them as it goes. The scene's other drawing is held from frame 23 to 225; the targets are hit at frame 250.
 * Sounds 0x127 and 0x128. GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* A tile of the shattered screen (nanntoka_tiles[21][40]). */
typedef struct {
    short x, y, z; /* x, y in quarters */
    short turn;    /* which of the 15 turns */
    short vx, vy, vz;
    short padE;
    unsigned int uv0; /* the corner's u, v and the palette */
    unsigned int uv1; /* the next corner's u, v and the page */
} NanntokaTile;

/* A spark: a line from pos toward the source, len/4096 of the way. */
typedef struct {
    SVECTOR pos; /* pad: frames alive, 0 free */
    SVECTOR vel; /* pad: the line's length */
    unsigned char r, g, b, pad;
} NanntokaSpark;

/* The scratchpad as the tiles' and the sparks' drawers use it. */
typedef struct {
    int pad0[3];
    int flag;       /* the GTE's flags of the last projection */
    SVECTOR v[4];   /* a tile's corners; the sparks: a line's two ends and [3] the source */
    MATRIX m;       /* the tile's place */
    MATRIX turn[15];
    int pad230[4];
    VECTOR dir;     /* a new spark's direction */
} NanntokaWork;
#define WORK ((NanntokaWork *)0x1F800000)
#define DRAW ((BattleDraw *)0x1F800000)

/* libgpu's DR_MOVE: copy a rectangle within VRAM. */
typedef struct {
    unsigned int tag;
    unsigned char pad4[3], flush; /* 1: flush the texture cache */
    unsigned int copy;            /* 0x80000000 */
    short sx, sy, dx, dy, w, h;
} NanntokaMove;

/* libgpu's LINE_G2. */
typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char r1, g1, b1, pad;
    short x1, y1;
} NanntokaLine;

/* The timeline, the tiles' and the sparks' tasks. */
typedef struct {
    short state, frame;
    short pad4[12];
    short step; /* the timeline's */
} NanntokaTask;

/* The flash: its scale grows by step. */
typedef struct {
    short state, frame;
    short pad4[8];
    short scale, step;
} NanntokaFlash;

/* A turning shape. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short rz, drz, ry, dry;
    short scale;
} NanntokaShape;

/* A tumbling piece and the last piece (that one turns about y only). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short rx, drx, ry, dry;
    short scale;
    short model;
} NanntokaPiece;

/* libgte's inline macros as this file has them: each operand used as the base register itself. */
#ifdef NATIVE
unsigned int gte_read_ctrl(int reg);
#define nt_ldv0(v) (gte_write(0, ((unsigned int *)(v))[0]), gte_write(1, ((unsigned int *)(v))[1]))
#define nt_ldv3(a, b, c) (nt_ldv0(a), gte_write(2, ((unsigned int *)(b))[0]), gte_write(3, ((unsigned int *)(b))[1]),   \
                          gte_write(4, ((unsigned int *)(c))[0]), gte_write(5, ((unsigned int *)(c))[1]))
#define nt_rtps() gte_cmd(0x180001)
#define nt_rtpt() gte_cmd(0x280030)
#define nt_SetRotMatrix(r) gte_SetRotMatrix(r)
#define nt_SetTransMatrix(r) gte_SetTransMatrix(r)
#define nt_stflg(p) (*(unsigned int *)(p) = gte_read_ctrl(31))
#define nt_stsxy(p) (*(unsigned int *)(p) = gte_read(14))
#define nt_stsxy3(a, b, c)                                                                                             \
    (*(unsigned int *)(a) = gte_read(12), *(unsigned int *)(b) = gte_read(13), *(unsigned int *)(c) = gte_read(14))
#else
#define nt_SetRotMatrix(r)                                                                                             \
    __asm__ volatile("lw $12, 0(%0)\nlw $13, 4(%0)\nctc2 $12, $0\nctc2 $13, $1\nlw $12, 8(%0)\nlw $13, 12(%0)\n"     \
                     "lw $14, 16(%0)\nctc2 $12, $2\nctc2 $13, $3\nctc2 $14, $4"                                       \
                     :                                                                                                 \
                     : "r"(r)                                                                                          \
                     : "$12", "$13", "$14")
#define nt_SetTransMatrix(r)                                                                                           \
    __asm__ volatile("lw $12, 20(%0)\nlw $13, 24(%0)\nctc2 $12, $5\nlw $14, 28(%0)\nctc2 $13, $6\nctc2 $14, $7"      \
                     :                                                                                                 \
                     : "r"(r)                                                                                          \
                     : "$12", "$13", "$14")
#define nt_ldv0(v) __asm__ volatile("lwc2 $0, 0(%0)\nlwc2 $1, 4(%0)" : : "r"(v))
#define nt_ldv3(a, b, c)                                                                                               \
    __asm__ volatile("lwc2 $0, 0(%0)\nlwc2 $1, 4(%0)\nlwc2 $2, 0(%1)\nlwc2 $3, 4(%1)\nlwc2 $4, 0(%2)\nlwc2 $5, 4(%2)" \
                     :                                                                                                 \
                     : "r"(a), "r"(b), "r"(c))
#define nt_rtps() __asm__ volatile("nop\nnop\n.word 0x4A180001")
#define nt_rtpt() __asm__ volatile("nop\nnop\n.word 0x4A280030")
#define nt_stflg(p) __asm__ volatile("cfc2 $12, $31\nnop\nsw $12, 0(%0)" : : "r"(p) : "$12", "memory")
#define nt_stsxy(p) __asm__ volatile("swc2 $14, 0(%0)" : : "r"(p) : "memory")
#define nt_stsxy3(a, b, c)                                                                                             \
    __asm__ volatile("swc2 $12, 0(%0)\nswc2 $13, 0(%1)\nswc2 $14, 0(%2)" : : "r"(a), "r"(b), "r"(c) : "memory")
#endif

void battle_queue_tim(void *tim, short page, short x, short y);
int rand(void);
long ReadGeomScreen(void);
void ReadGeomOffset(long *x, long *y);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void RotMatrix(SVECTOR *r, MATRIX *m);

extern unsigned char D_800F8380;      /* 7: the scene's other drawing held */
extern unsigned short D_800D3544, D_800D3546; /* counts of the sparks alive and drawn */

extern unsigned char nanntoka_texture[];    /* the texture */
extern unsigned char nanntoka_last_piece_model[];    /* the last piece */
extern unsigned char nanntoka_flash_model[];    /* the flash */
extern unsigned char nanntoka_shape_model[];    /* the turning shapes */
extern struct {
    unsigned int uv0, uv1;
} nanntoka_wipe_uvs[10];                     /* the wipe's corners, a frame each */
extern unsigned char *nanntoka_piece_models[3];  /* the tumbling pieces */
extern unsigned char nanntoka_packets0[0xC000], nanntoka_packets1[0xC000]; /* the packets of the two frames */
extern void *nanntoka_packet;              /* the next free packet */
extern int *nanntoka_flip;               /* the flip task's record: ended by a word store */
extern NanntokaTile nanntoka_tiles[21][40];
extern SVECTOR nanntoka_turns[15];        /* the turns */
extern SVECTOR nanntoka_turn_steps[15];        /* their steps */
extern NanntokaSpark nanntoka_sparks[400];
extern int nanntoka_flag;
extern int nanntoka_unbroken;                /* set until the screen breaks */
extern int nanntoka_targets;                /* the targets */

void nanntoka_begin(int targets, int arg);
void nanntoka_copy_screen(int depth);
void nanntoka_tiles_init(void);
void nanntoka_tiles_draw(NanntokaWork *w);
void nanntoka_sparks_draw(NanntokaWork *w, int frame);
void nanntoka_sparks_task(void);

/* Picks the frame's packet buffer; ends when it's the last task running. */
void nanntoka_flip_task(void)
{
    nanntoka_packet = !D_800F8368 ? nanntoka_packets0 : nanntoka_packets1;
    if (D_80162080 < 2)
        *nanntoka_flip = -1;
}

void nanntoka_start(int targets, int arg)
{
    nanntoka_begin(targets, arg);
}

/* Copies the frame shown aside in VRAM (to 0x300, 0: its left 240 x 168, the rest in three 80 x 56 pieces under it),
 * the copies sorted at depth. */
#ifdef NON_MATCHING
/* Scheduling: the game reads disp.y into a register it keeps and fills the delay slots differently. */
void nanntoka_copy_screen(int depth)
{
    NanntokaMove *p = nanntoka_packet;
    BattleFrame *f;
    short x, y;

    setlen(&p[0], 5);
    p[0].flush = 1;
    setlen(&p[1], 5);
    p[1].flush = 1;
    setlen(&p[2], 5);
    p[2].flush = 1;
    setlen(&p[3], 5);
    p[3].flush = 1;
    f = D_801517C0;
    p[3].copy = p[2].copy = p[1].copy = p[0].copy = 0x80000000;
    x = f->disp.disp.x;
    p[0].sx = x;
    p[1].sx = p[2].sx = p[3].sx = x + 240;
    y = f->disp.disp.y;
    p[0].w = 240;
    p[1].w = p[2].w = p[3].w = 80;
    p[1].sy = y;
    p[0].h = 168;
    p[1].h = p[2].h = p[3].h = 56;
    p[0].sy = y;
    p[2].sy = p[1].sy + 56;
    p[3].sy = p[1].sy + 112;
    p[0].dx = p[1].dx = 0x300;
    p[2].dx = 0x350;
    p[1].dy = p[2].dy = p[3].dy = 168;
    p[3].dx = 0x3A0;
    p[0].dy = 0;
    addPrim(&f->ot[depth], &p[0]);
    addPrim(&f->ot[depth], &p[1]);
    addPrim(&f->ot[depth], &p[2]);
    addPrim(&f->ot[depth], &p[3]);
    nanntoka_packet = &p[4];
}
#else
INCLUDE_ASM("asm/magic/nanntoka/nonmatchings/nanntoka", nanntoka_copy_screen);
#endif

/* Lays out the tiles over the screen with their speeds and corners in the copy, and the 15 turns' steps. */
#ifdef NON_MATCHING
/* Loops: the game keeps x = c * 8 and y = r * 8 unreduced and r * 2 - 48 per row; GCC folds them differently. */
void nanntoka_tiles_init(void)
{
    VECTOR ofs; /* the screen's offset, and (vz) its distance x4 */
    unsigned int page;
    int r, c, k, i;

    page = GetTPage(2, 0, 0x300, 0) << 16;
    ofs.vz = ReadGeomScreen() * 4;
    ReadGeomOffset((long *)&ofs.vx, (long *)&ofs.vy);
    for (r = 0; r < 21; r++) {
        for (c = 0; c < 40; c++) {
            nanntoka_tiles[r][c].z = ofs.vz;
            nanntoka_tiles[r][c].x = c * 8 - (ofs.vx - 4);
            nanntoka_tiles[r][c].y = r * 8 - (ofs.vy - 4);
            nanntoka_tiles[r][c].turn = rand() % 15;
            k = rand();
            nanntoka_tiles[r][c].vy = r * 2 - 48 - (k & 3);
            nanntoka_tiles[r][c].vx = c * 2 - 40 - ((c - 20) >> 1);
            nanntoka_tiles[r][c].uv0 = r << 11 | c * 8;
            nanntoka_tiles[r][c].uv1 = (nanntoka_tiles[r][c].uv0 + 8) | page;
            nanntoka_tiles[r][c].vz = -((32 - r) * 2 * (k % 5));
        }
    }
    /* The copy's right part sits under its left: the three pieces. */
    for (r = 0; r < 7; r++) {
        for (c = 30; c < 40; c++) {
            nanntoka_tiles[r][c].uv0 = (r + 21) << 11 | (c - 30) * 8;
            nanntoka_tiles[r][c].uv1 &= 0xFFFF0000;
            nanntoka_tiles[r][c].uv1 = (nanntoka_tiles[r][c].uv0 + 8) | nanntoka_tiles[r][c].uv1;
        }
    }
    for (r = 7; r < 14; r++) {
        for (c = 30; c < 40; c++) {
            nanntoka_tiles[r][c].uv0 = (r + 14) << 11 | (c - 20) * 8;
            nanntoka_tiles[r][c].uv1 &= 0xFFFF0000;
            nanntoka_tiles[r][c].uv1 = (nanntoka_tiles[r][c].uv0 + 8) | nanntoka_tiles[r][c].uv1;
        }
    }
    for (r = 14; r < 21; r++) {
        for (c = 30; c < 40; c++) {
            nanntoka_tiles[r][c].uv0 = (r + 7) << 11 | (c - 10) * 8;
            nanntoka_tiles[r][c].uv1 &= 0xFFFF0000;
            nanntoka_tiles[r][c].uv1 = (nanntoka_tiles[r][c].uv0 + 8) | nanntoka_tiles[r][c].uv1;
        }
    }
    for (i = 0; i < 15; i++) {
        nanntoka_turns[i].vx = nanntoka_turns[i].vy = nanntoka_turns[i].vz = 0;
        nanntoka_turn_steps[i].vx = rand() % (i * 96 + 144) - (i * 48 + 72);
        nanntoka_turn_steps[i].vy = rand() % (i * 96 + 144) - (i * 48 + 72);
        nanntoka_turn_steps[i].vz = rand() % (i * 96 + 144) - (i * 48 + 72);
    }
}
#else
INCLUDE_ASM("asm/magic/nanntoka/nonmatchings/nanntoka", nanntoka_tiles_init);
#endif

/* Draws the tiles, each turned by its turn, and moves them: falling and slowing toward the eye. */
#ifdef NON_MATCHING
/* The game reads each tile through the array (no row pointer) and loads the moved fields before storing them. */
void nanntoka_tiles_draw(NanntokaWork *w)
{
    POLY_FT4 *p;
    NanntokaTile *tile;
    int i, r, c;

    w->v[0].vx = -16;
    w->v[0].vy = -16;
    w->v[0].vz = 0;
    w->v[1].vx = 16;
    w->v[1].vy = -16;
    w->v[1].vz = 0;
    w->v[2].vx = -16;
    w->v[2].vy = 16;
    w->v[2].vz = 0;
    w->v[3].vx = 16;
    w->v[3].vy = 16;
    w->v[3].vz = 0;
    for (i = 0; i < 15; i++) {
        RotMatrix(&nanntoka_turns[i], &w->turn[i]);
        if (D_80062D98)
            continue;
        nanntoka_turns[i].vx += nanntoka_turn_steps[i].vx;
        nanntoka_turns[i].vy += nanntoka_turn_steps[i].vy;
        nanntoka_turns[i].vz += nanntoka_turn_steps[i].vz;
    }
    p = nanntoka_packet;
    for (r = 0; r < 21; r++) {
        for (c = 0; c < 40; c++) {
            tile = &nanntoka_tiles[r][c];
            w->m.t[0] = tile->x << 2;
            w->m.t[1] = tile->y << 2;
            w->m.t[2] = tile->z;
            nt_SetRotMatrix(&w->turn[tile->turn]);
            nt_SetTransMatrix(&w->m);
            nt_ldv3(&w->v[0], &w->v[1], &w->v[2]);
            nt_rtpt();
            if (!D_80062D98) {
                tile->x += tile->vx;
                tile->z += tile->vz;
                tile->vz -= tile->vz >> 4;
                tile->y += tile->vy;
                tile->vy += 5;
            }
            nt_stflg(&w->flag);
            if (w->flag & 0x60000)
                continue;
            nt_stsxy3(&p->x0, &p->x1, &p->x2);
            nt_ldv0(&w->v[3]);
            nt_rtps();
            *(unsigned int *)&p->r0 = 0x808080;
            *(unsigned int *)&p->u0 = tile->uv0;
            *(unsigned int *)&p->u2 = tile->uv0 + 0x800;
            *(unsigned int *)&p->u3 = tile->uv0 + 0x808;
            *(unsigned int *)&p->u1 = tile->uv1;
            nt_stsxy(&p->x3);
            setlen(p, 9);
            setcode(p, 0x2C);
            addPrim(&D_801517C0->ot[4], p);
            p++;
        }
    }
    nanntoka_packet = p;
}
#else
INCLUDE_ASM("asm/magic/nanntoka/nonmatchings/nanntoka", nanntoka_tiles_draw);
#endif

/* The shattering tiles, 30 frames. */
void nanntoka_tiles_task(void)
{
    NanntokaTask *t = (NanntokaTask *)&D_80162978[D_8015169C];

    nanntoka_tiles_draw(WORK);
    if (t->frame >= 30)
        t->state = -1;
    if (D_80062D98)
        return;
    t->frame++;
}

/* The wipe: 170 lines of the copy, each 2 high, scrolling with the frame's corners; 10 frames. */
#ifdef NON_MATCHING
/* One register: the game keeps the divide-by-10 constant in s1 across the loop, this C rebuilds it each line. */
void nanntoka_wipe_task(void)
{
    NanntokaTask *t = (NanntokaTask *)&D_80162978[D_8015169C];
    POLY_FT4 *p = nanntoka_packet;
    unsigned int uv0, uv1, v, xy0, xy1;
    int i;

    uv0 = nanntoka_wipe_uvs[t->frame].uv0;
    uv1 = nanntoka_wipe_uvs[t->frame].uv1;
    xy0 = 0;
    xy1 = 320;
    for (i = 0; i < 170; i++) {
        *(unsigned int *)&p->x0 = xy0;
        *(unsigned int *)&p->x1 = xy1;
        *(unsigned int *)&p->x3 = xy1 + 0x20000;
        setlen(p, 9);
        *(unsigned int *)&p->x2 = xy0 + 0x20000;
        *(unsigned int *)&p->r0 = 0x606060;
        v = i * 7 / 10 << 8;
        *(unsigned int *)&p->u0 = uv0 + v;
        *(unsigned int *)&p->u1 = uv1 + v;
        *(unsigned int *)&p->u2 = uv0 + v + 0x10000;
        *(unsigned int *)&p->u3 = uv1 + v + 0x10000;
        setcode(p, 0x2E);
        addPrim(&D_801517C0->ot[4], p);
        p++;
        xy0 += 0x10000;
        xy1 += 0x10000;
    }
    nanntoka_packet = p;
    if (t->frame >= 9)
        t->state = -1;
    if (D_80062D98)
        return;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/nanntoka/nonmatchings/nanntoka", nanntoka_wipe_task);
#endif

/* The last piece: turning, rising and flying off, 135 frames. */
void nanntoka_last_piece_task(void)
{
    NanntokaPiece *t = (NanntokaPiece *)&D_80162978[D_8015169C];
    SVECTOR r;
    MATRIX m;
    VECTOR scale;

    r.vx = 0x400;
    r.vy = t->rx;
    r.vz = 0;
    RotMatrixYXZ(&r, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = nanntoka_last_piece_model;
    DRAW->flags = 0x80;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    nanntoka_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, nanntoka_packet);
    if (t->frame >= 135)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->pos.vx < 0)
        t->pos.vx += 2;
    t->pos.vy -= 3;
    t->pos.vz += 80;
    if (t->frame < 60)
        t->rx += t->drx;
    t->frame++;
}

/* A tumbling piece, 65 frames. */
void nanntoka_piece_task(void)
{
    NanntokaPiece *t = (NanntokaPiece *)&D_80162978[D_8015169C];
    SVECTOR r;
    MATRIX m;
    VECTOR scale;

    r.vx = t->rx;
    r.vy = t->ry;
    r.vz = 0;
    RotMatrix(&r, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = nanntoka_piece_models[t->model];
    DRAW->flags = 0;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    nanntoka_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, nanntoka_packet);
    if (t->frame >= 65)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    t->rx += t->drx;
    t->ry += t->dry;
    t->frame++;
}

/* A turning shape, 200 frames; the first to end breaks the screen. */
void nanntoka_shape_task(void)
{
    NanntokaShape *t = (NanntokaShape *)&D_80162978[D_8015169C];
    SVECTOR r;
    MATRIX m;
    VECTOR scale;

    r.vx = 0;
    r.vy = t->ry;
    r.vz = t->rz;
    RotMatrix(&r, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = nanntoka_shape_model;
    DRAW->flags = 8;
    DRAW->shade = 0x30;
    DRAW->uv = 0;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    nanntoka_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, nanntoka_packet);
    if (t->frame >= 201) {
        t->state = -1;
        if (nanntoka_unbroken) {
            battle_task_start(nanntoka_tiles_task);
            nanntoka_unbroken = 0;
            nanntoka_copy_screen(6);
        }
    }
    if (D_80062D98)
        return;
    t->rz += t->drz;
    t->ry += t->dry;
    t->frame++;
}

/* The flash: growing for 20 frames, shrinking from 31 by a twentieth, 50 frames. */
void nanntoka_flash_task(void)
{
    NanntokaFlash *t = (NanntokaFlash *)&D_80162978[D_8015169C];
    SVECTOR r;
    MATRIX m;
    VECTOR scale;

    r.vx = 0;
    r.vy = 0;
    r.vz = 0;
    RotMatrix(&r, &m);
    m.t[0] = -170;
    m.t[1] = -130;
    m.t[2] = 0x200;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = nanntoka_flash_model;
    DRAW->flags = 0x88;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    nanntoka_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, nanntoka_packet);
    if (t->frame >= 50)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame < 20)
        t->scale += t->step;
    if (t->frame == 30)
        t->step = t->scale / 20;
    if (t->frame >= 31)
        t->scale -= t->step;
    t->frame++;
}

/* The timeline, 255 frames, one step after another: the flash; at 23 the scene's other drawing held, at 24 the two
 * turning shapes; at 34, 35 and 37 a tumbling piece; at 90 the last piece; at 225 the scene back. The hits at 250. */
void nanntoka_timeline_task(void)
{
    NanntokaTask *t = (NanntokaTask *)&D_80162978[D_8015169C];
    NanntokaShape *n;
    NanntokaPiece *c;
    int i, bit;

    if (D_80062D98)
        return;
    switch (t->step) {
    case 0:
        n = (NanntokaShape *)&D_80162978[battle_task_start(nanntoka_flash_task)];
        ((NanntokaFlash *)n)->scale = 0;
        ((NanntokaFlash *)n)->step = 0xA3;
        t->step++;
        break;
    case 1:
        if (t->frame == 23) {
            D_800F8380 |= 7;
            for (i = 0; i < 10; i++)
                D_801518E4[i].flags25 |= 2;
        }
        if (t->frame == 24) {
            n = (NanntokaShape *)&D_80162978[battle_task_start(nanntoka_shape_task)];
            n->pos.vy = -1140;
            n->pos.vz = 19400;
            n->rz = 0x100;
            n->pos.vx = 0;
            n->drz = 4;
            n->dry = 6;
            n->ry = 0;
            n->scale = 0xE66;
            n = (NanntokaShape *)&D_80162978[battle_task_start(nanntoka_shape_task)];
            n->pos.vy = -1120;
            n->pos.vz = 19100;
            n->drz = 3;
            n->pos.vx = 0;
            n->rz = 0;
            n->ry = 0;
            n->dry = 4;
            n->scale = 0xD99;
            t->step++;
        }
        break;
    case 2:
        if (t->frame == 34) {
            c = (NanntokaPiece *)&D_80162978[battle_task_start(nanntoka_piece_task)];
            c->pos.vx = -1300;
            c->pos.vy = 100;
            c->pos.vz = 2000;
            c->vel.vx = 63;
            c->vel.vy = -11;
            c->vel.vz = -34;
            c->drx = 32;
            c->dry = 24;
            c->rx = 0;
            c->ry = 0;
            c->scale = 0x200;
            c->model = 0;
        }
        if (t->frame == 35) {
            c = (NanntokaPiece *)&D_80162978[battle_task_start(nanntoka_piece_task)];
            c->pos.vx = -1300;
            c->pos.vy = -100;
            c->pos.vz = 2200;
            c->vel.vx = 52;
            c->vel.vy = 3;
            c->vel.vz = -64;
            c->drx = 20;
            c->dry = 38;
            c->scale = 500;
            c->rx = 0;
            c->ry = 0;
            c->model = 1;
        }
        if (t->frame == 37) {
            c = (NanntokaPiece *)&D_80162978[battle_task_start(nanntoka_piece_task)];
            c->pos.vx = 1300;
            c->pos.vy = 80;
            c->pos.vz = 1800;
            c->vel.vx = -39;
            c->vel.vy = -4;
            c->vel.vz = -22;
            c->drx = 28;
            c->dry = 36;
            c->scale = 409;
            c->rx = 0;
            c->ry = 0;
            c->model = 2;
            t->step++;
        }
        break;
    case 3:
        if (t->frame == 90) {
            c = (NanntokaPiece *)&D_80162978[battle_task_start(nanntoka_last_piece_task)];
            c->pos.vx = -200;
            c->pos.vy = -40;
            c->pos.vz = 0x200;
            c->rx = -0x400;
            c->drx = 17;
            c->scale = 0xB60;
            t->step++;
        }
        break;
    case 4:
        if (t->frame == 225) {
            D_800F8380 &= ~7;
            for (i = 0; i < 10; i++)
                D_801518E4[i].flags25 &= ~2;
            t->step++;
        }
        break;
    case 5:
        break;
    }
    if (t->frame == 250) {
        for (i = 0; i < 10; i++) {
            bit = 1 << i;
            if (nanntoka_targets & bit)
                battle_queue_target_hit(i);
        }
    }
    if (t->frame >= 255)
        t->state = -1;
    t->frame++;
}

/* Draws the sparks as lines toward the source and moves them: the first 10 frames unseen, then each line lengthening
 * and its pull toward the eye growing with frame. A spark leaving the screen is freed. */
#ifdef NON_MATCHING
/* The game keeps frame in s6 and halves it inside the loop; this C hoists frame >> 1 (and a register more). */
void nanntoka_sparks_draw(NanntokaWork *w, int frame)
{
    NanntokaLine *p;
    short len;
    int i;

    w->m.m[0][0] = w->m.m[1][1] = w->m.m[2][2] = 0x1000;
    w->v[3].vy = -1100;
    w->m.m[0][1] = w->m.m[0][2] = w->m.m[1][0] = w->m.m[1][2] = w->m.m[2][0] = w->m.m[2][1] = 0;
    w->m.t[0] = w->m.t[1] = w->m.t[2] = 0;
    w->v[3].vx = 0;
    w->v[3].vz = 20000;
    SetRotMatrix(&w->m);
    SetTransMatrix(&w->m);
    p = nanntoka_packet;
    for (i = 0; i < 300; i++) {
        if (!nanntoka_sparks[i].pos.pad)
            continue;
        D_800D3544++;
        if (nanntoka_sparks[i].pos.pad < 10) {
            if (D_80062D98)
                continue;
            nanntoka_sparks[i].pos.vx += nanntoka_sparks[i].vel.vx;
            nanntoka_sparks[i].pos.vy += nanntoka_sparks[i].vel.vy;
            nanntoka_sparks[i].pos.vz += nanntoka_sparks[i].vel.vz;
            nanntoka_sparks[i].pos.pad++;
            continue;
        }
        w->v[0] = nanntoka_sparks[i].pos;
        w->dir.vx = w->v[3].vx - w->v[0].vx;
        w->dir.vy = w->v[3].vy - w->v[0].vy;
        w->dir.vz = w->v[3].vz - w->v[0].vz;
        nt_ldv0(&w->v[0]);
        nt_rtps();
        len = nanntoka_sparks[i].vel.pad;
        w->v[1].vx = w->v[0].vx + (len * w->dir.vx >> 12);
        w->v[1].vy = w->v[0].vy + (len * w->dir.vy >> 12);
        w->v[1].vz = w->v[0].vz + (len * w->dir.vz >> 12);
        nt_stsxy(&p->x0);
        nt_stflg(&w->flag);
        if ((unsigned short)(p->x0 + 40) > 400 || (unsigned short)(p->y0 + 40) > 240 || (w->flag & 0x60000)) {
            nanntoka_sparks[i].pos.pad = 0;
            continue;
        }
        nt_ldv0(&w->v[1]);
        nt_rtps();
        *(unsigned int *)&p->r1 = 0x10304;
        *(unsigned int *)&p->r0 = *(unsigned int *)&nanntoka_sparks[i].r;
        if (!D_80062D98) {
            nanntoka_sparks[i].pos.vx += nanntoka_sparks[i].vel.vx;
            nanntoka_sparks[i].pos.vy += nanntoka_sparks[i].vel.vy;
            nanntoka_sparks[i].pos.vz += nanntoka_sparks[i].vel.vz;
            len += (len >> 5) + (frame >> 1);
            nanntoka_sparks[i].vel.vz += (nanntoka_sparks[i].vel.vz >> 2) - (frame >> 1);
        }
        nanntoka_sparks[i].vel.pad = len;
        nt_stsxy(&p->x1);
        setlen(p, 4);
        setcode(p, 0x52);
        D_800D3546++;
        addPrim(&D_801517C0->ot[4092], p);
        p++;
    }
    nanntoka_packet = p;
}
#else
INCLUDE_ASM("asm/magic/nanntoka/nonmatchings/nanntoka", nanntoka_sparks_draw);
#endif

/* The sparks' task, 225 frames: from 30 to 215 a few new sparks a frame (7, from 100 10, from 140 14, from 160 18)
 * in random directions out of the source, faster and longer as it goes. */
#ifdef NON_MATCHING
/* Two spots: the game adds 100 to rand() % 170 before adding the frame part, and orders i = 0 after the test. */
void nanntoka_sparks_task(void)
{
    NanntokaTask *t = (NanntokaTask *)&D_80162978[D_8015169C];
    NanntokaWork *w;
    int i, j, k, n, len, speed, spread;

    nanntoka_sparks_draw(WORK, t->frame);
    w = WORK;
    if (D_80062D98)
        return;
    if (t->frame >= 30 && t->frame < 216) {
        if (t->frame < 100) {
            n = 7;
            len = t->frame;
        } else if (t->frame < 140) {
            n = 10;
            len = t->frame * 4;
        } else if (t->frame < 160) {
            n = 14;
            len = t->frame * 8;
        } else {
            n = 18;
            len = t->frame * 17;
        }
        spread = 0x1554;
        for (i = 0; i < n; i++) {
            j = 0;
            k = -1;
            for (; j < 300; j++) {
                if (!nanntoka_sparks[j].pos.pad) {
                    k = j;
                    break;
                }
            }
            if (k < 0)
                break;
            nanntoka_sparks[k].pos.vy = -1100;
            nanntoka_sparks[k].pos.vz = 20000;
            nanntoka_sparks[k].pos.vx = 0;
            nanntoka_sparks[k].pos.pad = 1;
            w->dir.vx = rand() % spread - 0xAAA;
            w->dir.vy = rand() % spread - 0xAAA;
            w->dir.vz = -(rand() % 4096);
            VectorNormal(&w->dir, &w->dir);
            speed = t->frame + (t->frame >> 1) + (rand() % 170 + 100);
            nanntoka_sparks[k].vel.vx = speed * w->dir.vx >> 12;
            nanntoka_sparks[k].vel.vy = speed * w->dir.vy >> 12;
            nanntoka_sparks[k].vel.vz = speed * w->dir.vz >> 12;
            nanntoka_sparks[k].vel.pad = len;
            nanntoka_sparks[k].r = (w->dir.vx & 0x3F) + 0x48;
            nanntoka_sparks[k].g = (w->dir.vy & 0x3F) + 0x4A;
            nanntoka_sparks[k].b = (w->dir.vz & 0x3F) + 0x44;
        }
    }
    if (t->frame >= 225)
        t->state = -1;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/nanntoka/nonmatchings/nanntoka", nanntoka_sparks_task);
#endif

/* Frees every spark. */
void nanntoka_sparks_clear(void)
{
    int i;

    /* By the byte offset, as the game counts. */
    for (i = 399 * sizeof(NanntokaSpark); i >= 0; i -= sizeof(NanntokaSpark))
        ((NanntokaSpark *)((char *)nanntoka_sparks + i))->pos.pad = 0;
}

void nanntoka_begin_task(void)
{
    SVECTOR pad; /* unused: the game's frame has room for it */

    D_80162978[D_8015169C].t.state = -1;
    D_80162978[battle_task_start(nanntoka_timeline_task)].s.x1C = 0;
    battle_task_start(nanntoka_sparks_task);
    nanntoka_tiles_init();
    nanntoka_sparks_clear();
}

void nanntoka_begin(int targets, int arg)
{
    nanntoka_flip = (int *)&D_80162978[battle_task_start(nanntoka_flip_task)];
    battle_queue_tim(nanntoka_texture, 0, 0, 0);
    battle_task_start(nanntoka_begin_task);
    nanntoka_targets = targets;
    nanntoka_flag = nanntoka_unbroken = 1;
    battle_sound(0x21, 0x40, 0x127, 0x128);
}
