/* MAGIC/GRAVIGA2.BIN, Demi3: 0x801B0000-0x801B1DF0, then its texture, models and sprites to 0x801D3C74. At the targets'
 * middle (sound 0x93) the screen darkens; a black hole grows there, its swirl and two flipbook layers turning, while
 * sparks are drawn into it, then three rings of 12 sparks spin out and burst; a dark disc faces the camera there and
 * from frame 54 dark spheres swell round the middle; every target is hit on frame 69. Its own renderer (graviga2_draw_part)
 * draws the hole and the spheres, their gouraud polygons subtracted from the screen. GCC 2.6.3, ASPSX 2.21, -G0, its
 * divides checked (--expand-div). */

#include "magic.h"

/* battle_scene.c's: a flipbook of sprites, battle_draw_sprite_set draws its frame. */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned int rgbc;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

/* A sprite as battle_draw_sprite draws it (battle_scene.c's BattleSprite, its texture corner and size as bytes). */
typedef struct {
    unsigned int xy;
    unsigned char u, v, w, h;
    unsigned char r, g, b, code;
    unsigned int tpage_clut;
} BattleSprite;

/* Every task of the file: the timeline, a spawner, the hole, the disc, a spark (pos, v its speed), a ring and a
 * dark sphere (v its turn). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v;
} Graviga2Task;

/* A model part's polygons as graviga2_draw_part reads them: textured triangles and quads (corners, then UV and palette,
 * the other UVs), gouraud triangles and quads (corners, then a colour word each). */
typedef struct {
    short v[3], pad;
    unsigned int uv0; /* with the palette */
    unsigned short uv1, uv2;
} Graviga2FT3;

typedef struct {
    short v[4];
    unsigned int uv0;
    unsigned short uv1, uv2, uv3, pad;
} Graviga2FT4;

typedef struct {
    short v[3], pad;
    unsigned int rgb[3];
} Graviga2G3;

typedef struct {
    short v[4];
    unsigned int rgb[4];
} Graviga2G4;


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

extern unsigned char D_801517BC; /* set while the effect's texture is still in VRAM */
extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the stage's far colour */

int rand(void);
int rsin(int a);
int rcos(int a);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
VECTOR *ApplyRotMatrix(SVECTOR *v0, VECTOR *v1);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
POLY_FT4 *battle_draw_sprite(BattleSprite *s, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_ease_start(int to, int n);

extern unsigned char graviga2_texture[];  /* the texture (a TIM); once loaded, one of the packet buffers */
extern unsigned char graviga2_hole_sprites[];  /* the hole's flipbook: its frame count at +4 */
extern BattleDraw graviga2_disc;       /* the dark disc */
extern SVECTOR graviga2_disc_rot;          /* its turn */
extern BattleSprite graviga2_spark_sprite;     /* a spark */
extern unsigned char graviga2_ring_colour[3]; /* a ring's sparks' colour */
extern BattleDraw graviga2_hole;       /* the hole */
extern BattleSpriteSet graviga2_hole_layers;  /* the hole's flipbook layers */
extern VECTOR graviga2_layer_scale;           /* one layer's scale */
extern VECTOR graviga2_layer2_scale;           /* the other's */
extern BattleDraw graviga2_sphere;       /* a dark sphere */
extern unsigned char graviga2_packets[];  /* past the file: the other packet buffer */
extern POLY_FT4 *graviga2_packet;        /* the next free packet */
extern int graviga2_targets;              /* the targets */
extern SVECTOR graviga2_middle;          /* their middle, raised */
extern int graviga2_pull;              /* the hole's pull toward the camera, by its scale */

void graviga2_begin(int targets, int attacker);

void graviga2_start(int targets, int attacker)
{
    graviga2_begin(targets, attacker);
}

unsigned int *graviga2_draw_part(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p);
#ifdef NON_MATCHING
/* Registers and scheduling throughout (the GTE steps, the lists and the packets as the game's; a renderer of the same
 * family as alex_draw_part, parked there too). */
/* Draws a model part (BattleDraw, as battle_draw_part takes it) into ot, each polygon at its average depth >> (14 -
 * depth): its textured triangles and quads grey, then its gouraud triangles and quads, each between two draw modes so
 * that it is subtracted from the screen (the hole's darkness), faded by the shade. */
unsigned int *graviga2_draw_part(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p)
{
    long flag, opz, otz;
    unsigned char *verts;
    union {
        short *s;
        Graviga2FT3 *ft3;
        Graviga2FT4 *ft4;
        Graviga2G3 *g3;
        Graviga2G4 *g4;
    } at;
    SVECTOR *v0, *v1, *v2;
    unsigned short tpage;
    DR_MODE *mode;
    POLY_G3 *g3;
    POLY_G4 *g4;
    int i, n;

    verts = (unsigned char *)d->model + 4;
    at.s = (short *)(verts + *(int *)d->model);
    n = *at.s++;
    tpage = d->tpage | (*at.s++ & 0x1F);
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
        addPrim(ot + (otz >> (14 - depth)), p);
        gte_stsxy3(&((POLY_FT3 *)p)->x0, &((POLY_FT3 *)p)->x1, &((POLY_FT3 *)p)->x2);
        *(unsigned int *)&((POLY_FT3 *)p)->u0 = at.ft3->uv0;
        *(unsigned short *)&((POLY_FT3 *)p)->u1 = at.ft3->uv1;
        ((POLY_FT3 *)p)->tpage = tpage;
        *(unsigned int *)&((POLY_FT3 *)p)->r0 = 0x24808080;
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
        addPrim(ot + (otz >> (14 - depth)), p);
        *(unsigned int *)&((POLY_FT4 *)p)->u0 = at.ft4->uv0;
        *(unsigned short *)&((POLY_FT4 *)p)->u1 = at.ft4->uv1;
        *(unsigned short *)&((POLY_FT4 *)p)->u2 = at.ft4->uv2;
        ((POLY_FT4 *)p)->tpage = tpage;
        *(unsigned int *)&((POLY_FT4 *)p)->r0 = 0x2C808080;
        *(unsigned short *)&((POLY_FT4 *)p)->u3 = at.ft4->uv3;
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
        gte_nclip();
        if (flag & 0x60000)
            continue;
        gte_stopz(&opz);
        if (opz < 0)
            continue;
        gte_avsz3();
        gte_stotz(&otz);
        mode = (DR_MODE *)p;
        mode->tag = 0x02000000;
        mode->code[0] = 0xE1000240;
        mode->code[1] = 0;
        g3 = (POLY_G3 *)(mode + 1);
        addPrim(ot + (otz >> (14 - depth)), mode);
        g3->tag = 0x06000000;
        addPrim(mode, g3);
        gte_stsxy3(&g3->x0, &g3->x1, &g3->x2);
        if ((short)d->shade > 0) {
            gte_ldrgb3(&at.g3->rgb[0], &at.g3->rgb[1], &at.g3->rgb[2]);
            gte_lddp(d->shade);
            gte_dpct();
            gte_strgb3(&g3->r0, &g3->r1, &g3->r2);
            g3->code = 0x32;
        } else {
            *(unsigned int *)&g3->r0 = at.g3->rgb[0] | 0x02000000;
            *(unsigned int *)&g3->r1 = at.g3->rgb[1];
            *(unsigned int *)&g3->r2 = at.g3->rgb[2];
        }
        mode = (DR_MODE *)(g3 + 1);
        mode->tag = 0x02000000;
        mode->code[0] = 0xE1000220;
        mode->code[1] = 0;
        addPrim(g3, mode);
        p = (unsigned int *)(mode + 1);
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
        gte_nclip();
        if (flag & 0x60000)
            continue;
        gte_stopz(&opz);
        if (opz < 0)
            continue;
        mode = (DR_MODE *)p;
        mode->tag = 0x02000000;
        mode->code[0] = 0xE1000240;
        mode->code[1] = 0;
        g4 = (POLY_G4 *)(mode + 1);
        gte_stsxy3(&g4->x0, &g4->x1, &g4->x2);
        gte_ldv0(verts + at.g4->v[3]);
        gte_rtps();
        gte_stsxy(&g4->x3);
        gte_avsz4();
        gte_stotz(&otz);
        g4->tag = 0x08000000;
        addPrim(ot + (otz >> (14 - depth)), mode);
        addPrim(mode, g4);
        if ((short)d->shade > 0) {
            gte_ldrgb3(&at.g4->rgb[0], &at.g4->rgb[1], &at.g4->rgb[2]);
            gte_lddp(d->shade);
            gte_dpct();
            gte_strgb3(&g4->r0, &g4->r1, &g4->r2);
            gte_ldrgb(&at.g4->rgb[3]);
            gte_lddp(d->shade);
            gte_dpcs();
            gte_strgb(&g4->r3);
            g4->code = 0x3A;
        } else {
            *(unsigned int *)&g4->r0 = at.g4->rgb[0] | 0x02000000;
            *(unsigned int *)&g4->r1 = at.g4->rgb[1];
            *(unsigned int *)&g4->r2 = at.g4->rgb[2];
            *(unsigned int *)&g4->r3 = at.g4->rgb[3];
        }
        mode = (DR_MODE *)(g4 + 1);
        mode->tag = 0x02000000;
        mode->code[0] = 0xE1000220;
        mode->code[1] = 0;
        addPrim(g4, mode);
        p = (unsigned int *)(mode + 1);
    }
    return p;
}
#else
INCLUDE_ASM("asm/magic/graviga2/nonmatchings/graviga2", graviga2_draw_part);
#endif

/* The dark disc: fades in over 15 frames, stays 30, fades out over 10; facing the camera, turning. */
void graviga2_disc_task(void)
{
    Graviga2Task *t = (Graviga2Task *)&D_80162978[D_8015169C];
    SVECTOR *v = (SVECTOR *)0x1F800000; /* the scratchpad */
    MATRIX *m = (MATRIX *)0x1F800008;
    MATRIX *turn = (MATRIX *)0x1F800028;
    VECTOR *scale = (VECTOR *)0x1F800048;
    int f = t->frame;
    int i;

    if (f < 15) {
        graviga2_disc.shade = -(f << 12) / 15 + 0x1000;
    } else if ((f -= 15) < 30) {
        graviga2_disc.shade = 0;
    } else if ((f -= 30) < 10) {
        graviga2_disc.shade = (f << 12) / 10;
    } else {
        t->state = -1;
        return;
    }
    ApplyMatrixSV(&D_800FA63C.m, &t->pos, v);
    v->vx += D_800FA63C.m.t[0];
    v->vy += D_800FA63C.m.t[1];
    v->vz += D_800FA63C.m.t[2];
    battle_look_matrix(v, m);
    scale->vx = scale->vy = scale->vz = 0x5800;
    ScaleMatrix(m, scale);
    graviga2_disc_rot.vz = t->frame * 24;
    RotMatrixYXZ(&graviga2_disc_rot, turn);
    MulMatrix0(m, turn, m);
    m->t[0] = v->vx;
    m->t[1] = v->vy;
    m->t[2] = v->vz;
    SetRotMatrix(m);
    v->vx = 0;
    v->vy = 0;
    v->vz = -1000;
    ApplyRotMatrix(v, scale);
    for (i = 0; i < 1; i++) {
        SetTransMatrix(m);
        graviga2_packet = (POLY_FT4 *)battle_draw_part(&graviga2_disc, D_801517C0->ot, 12, (unsigned int *)graviga2_packet);
        m->t[0] += scale->vx;
        m->t[1] += scale->vy;
        m->t[2] += scale->vz;
    }
    if (!D_80062D98)
        t->frame++;
}

/* A spark in the colour rgb, pulled toward the camera by dist. */
void graviga2_spark(SVECTOR *pos, unsigned char *rgb, int dist)
{
    battle_place_scaled(pos, 0x900, dist);
    graviga2_spark_sprite.r = rgb[0];
    graviga2_spark_sprite.g = rgb[1];
    graviga2_spark_sprite.b = rgb[2];
    graviga2_packet = battle_draw_sprite(&graviga2_spark_sprite, D_801517C0->ot, 12, graviga2_packet);
}

/* A spark falling into the hole: fades in over 5 frames, then 5 more. */
void graviga2_falling_spark_task(void)
{
    Graviga2Task *t = (Graviga2Task *)&D_80162978[D_8015169C];
    int f = t->frame;
    unsigned char rgb[3];

    if (f < 5) {
        rgb[0] = rgb[1] = rgb[2] = (f << 7) / 5;
    } else if ((f -= 5) < 5) {
        rgb[0] = rgb[1] = rgb[2] = 0x80;
    } else {
        t->state = -1;
        return;
    }
    if (!D_80062D98) {
        t->frame++;
        t->pos.vx += t->v.vx;
        t->pos.vy += t->v.vy;
        t->pos.vz += t->v.vz;
    }
    graviga2_spark(&t->pos, rgb, -14);
}

/* A spark of a burst ring flying out: 10 frames, then fades out over 5. */
void graviga2_burst_spark_task(void)
{
    Graviga2Task *t = (Graviga2Task *)&D_80162978[D_8015169C];
    int f = t->frame;
    unsigned char rgb[3];

    if (f < 10) {
        rgb[0] = rgb[1] = rgb[2] = 0x80;
    } else if ((f -= 10) < 5) {
        rgb[0] = rgb[1] = rgb[2] = -(f << 7) / 5 + 0x80;
    } else {
        t->state = -1;
        return;
    }
    if (!D_80062D98) {
        t->frame++;
        t->pos.vx += t->v.vx;
        t->pos.vy += t->v.vy;
        t->pos.vz += t->v.vz;
    }
    graviga2_spark(&t->pos, rgb, -14);
}

/* A ring of 12 sparks, turned by v and turning: grows over 5 frames, holds 20, then bursts into 12 flying sparks. */
void graviga2_ring_task(void)
{
    Graviga2Task *t = (Graviga2Task *)&D_80162978[D_8015169C];
    Graviga2Task *s;
    SVECTOR *v = (SVECTOR *)0x1F800000;
    MATRIX *m = (MATRIX *)0x1F800008;
    int f = t->frame;
    int a, r, i, k;

    if (f < 5) {
        r = f * 200;
    } else if ((f -= 5) < 20) {
        r = 1000;
    } else {
        RotMatrixYXZ(&t->v, m);
        for (i = 0; i < 12; i++) {
            s = (Graviga2Task *)&D_80162978[battle_task_start(graviga2_burst_spark_task)];
            v->vx = (unsigned)(rsin((i << 12) / 12) * 125) >> 9;
            v->vy = 0;
            v->vz = rcos((i << 12) / 12) * 1000 >> 12;
            ApplyMatrixSV(m, v, v);
            s->pos.vx = v->vx + t->pos.vx;
            s->pos.vy = v->vy + t->pos.vy;
            s->pos.vz = v->vz + t->pos.vz;
            k = rand() % 0x700 + 0x500;
            s->v.vx = v->vx * k >> 12;
            s->v.vy = v->vy * k >> 12;
            s->v.vz = v->vz * k >> 12;
        }
        t->state = -1;
        return;
    }
    RotMatrixYXZ(&t->v, m);
    for (i = 0; i < 12; i++) {
        a = (i << 12) / 12;
        v->vx = r * rsin(a) >> 12;
        v->vy = 0;
        v->vz = r * rcos(a) >> 12;
        ApplyMatrixSV(m, v, v);
        v->vx += t->pos.vx;
        v->vy += t->pos.vy;
        v->vz += t->pos.vz;
        graviga2_spark(v, graviga2_ring_colour, graviga2_pull - 14);
    }
    if (D_80062D98)
        return;
    t->frame++;
    t->v.vx += 8;
    t->v.vy += 0x80;
    t->v.vz += 0x20;
}

/* For 15 frames 2 sparks a frame from far round the middle, falling in; then 3 rings, each turned its own way. */
void graviga2_sparks_task(void)
{
    Graviga2Task *t = (Graviga2Task *)&D_80162978[D_8015169C];
    Graviga2Task *s;
    SVECTOR *v = (SVECTOR *)0x1F800000;
    SVECTOR *rot = (SVECTOR *)0x1F800008;
    MATRIX *m = (MATRIX *)0x1F800010;
    int f, i;

    if (D_80062D98)
        return;
    if ((f = t->frame) < 15) {
        for (i = 0; i < 2; i++) {
            s = (Graviga2Task *)&D_80162978[battle_task_start(graviga2_falling_spark_task)];
            v->vx = rand() % 3000 + 3000;
            v->vy = 0;
            v->vz = 0;
            rot->vx = 0;
            rot->vy = rand() & 0xFFF;
            rot->vz = rand() % 0xA00 - 0x100;
            RotMatrixYXZ(rot, m);
            ApplyMatrixSV(m, v, v);
            s->pos.vx = graviga2_middle.vx + v->vx;
            s->pos.vy = graviga2_middle.vy + v->vy;
            s->pos.vz = graviga2_middle.vz + v->vz;
            s->v.vx = -v->vx / 10;
            s->v.vy = -v->vy / 10;
            s->v.vz = -v->vz / 10;
        }
    } else if ((f -= 15) >= 10) {
        for (i = 0; i < 3; i++) {
            s = (Graviga2Task *)&D_80162978[battle_task_start(graviga2_ring_task)];
            s->pos = graviga2_middle;
            s->v.vx = (i << 9) / 3;
            s->v.vy = 0;
            s->v.vz = (i << 11) / 3;
        }
        t->state = -1;
    }
    t->frame++;
}

/* The hole: grows over 15 frames, holds 35, shrinks over 15; its two flipbook layers 5 frames apart, then the swirl. */
void graviga2_hole_task(void)
{
    Graviga2Task *t = (Graviga2Task *)&D_80162978[D_8015169C];
    MATRIX *s = (MATRIX *)0x1F800000;
    MATRIX *m;
    int f = t->frame;
    int scale;

    if (f < 15)
        scale = f * 0x3000 / 15;
    else if ((f -= 15) < 35)
        scale = 0x3000;
    else if ((f -= 35) < 15)
        scale = -(f * 0x3000) / 15 + 0x3000;
    else {
        t->state = -1;
        return;
    }
    m = battle_place_scaled(&t->pos, (short)scale, graviga2_pull = -(scale * 500) >> 12);
    *s = *m;
    ScaleMatrix(s, &graviga2_layer_scale);
    SetRotMatrix(s);
    graviga2_hole_layers.frame = t->frame % ((int *)graviga2_hole_sprites)[1];
    graviga2_packet = battle_draw_sprite_set(&graviga2_hole_layers, D_801517C0->ot - 1, 12, graviga2_packet);
    *s = *m;
    ScaleMatrix(s, &graviga2_layer2_scale);
    SetRotMatrix(s);
    graviga2_hole_layers.frame = (t->frame + 5) % ((int *)graviga2_hole_sprites)[1];
    graviga2_packet = battle_draw_sprite_set(&graviga2_hole_layers, D_801517C0->ot - 1, 12, graviga2_packet);
    SetRotMatrix(m);
    graviga2_packet = (POLY_FT4 *)graviga2_draw_part(&graviga2_hole, D_801517C0->ot, 12, (unsigned int *)graviga2_packet);
    if (!D_80062D98)
        t->frame++;
}

/* A dark sphere at the middle, swelling and darkening over 15 frames, turned by v. */
void graviga2_sphere_task(void)
{
    Graviga2Task *t = (Graviga2Task *)&D_80162978[D_8015169C];
    MATRIX *m = (MATRIX *)0x1F800000;
    VECTOR *scale = (VECTOR *)0x1F800020;
    int f = t->frame;

    if (f < 1) {
        graviga2_sphere.shade = 0;
    } else if ((f -= 1) < 15) {
        graviga2_sphere.shade = (f << 12) / 15;
    } else {
        t->state = -1;
        return;
    }
    scale->vx = scale->vy = scale->vz = t->frame * 3 << 9;
    RotMatrixYXZ(&t->v, m);
    ScaleMatrix(m, scale);
    m->t[0] = t->pos.vx;
    m->t[1] = t->pos.vy;
    m->t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, m, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    SetFarColor(0, 0, 0);
    graviga2_packet = (POLY_FT4 *)graviga2_draw_part(&graviga2_sphere, D_801517C0->ot, 12, (unsigned int *)graviga2_packet);
    if (!D_80062D98)
        t->frame++;
}

/* A dark sphere every 4 frames for 16, each turned at random. */
void graviga2_spheres_task(void)
{
    Graviga2Task *t = (Graviga2Task *)&D_80162978[D_8015169C];
    Graviga2Task *s;

    if (D_80062D98)
        return;
    if (!(t->frame & 3)) {
        s = (Graviga2Task *)&D_80162978[battle_task_start(graviga2_sphere_task)];
        s->pos = graviga2_middle;
        s->v.vx = (rand() & 0x3FF) - 0x200;
        s->v.vy = 0;
        s->v.vz = (rand() & 0x3FF) - 0x200;
    }
    if (++t->frame >= 16)
        t->state = -1;
}

void graviga2_timeline_task(void);

/* The timeline: the screen darkens, the hole on frame 4, the disc on 10, the dark spheres on 54, the hits on 69. */
#ifdef NON_MATCHING
/* One block's registers: on frame 4 the game copies the middle into the hole's task through a2 and a1, this C
 * through v0 and a2 (a pointer, a cast, an index and a moved block tried). */
void graviga2_timeline_task(void)
{
    Graviga2Task *t = (Graviga2Task *)&D_80162978[D_8015169C];
    Graviga2Task *s;
    int i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        battle_ease_start(0x800, 4);
        D_800F5B70 = 0x80;
        D_800F5B71 = 0x80;
        D_800F5B72 = 0x80;
    }
    if (t->frame == 4)
        battle_task_start(graviga2_sparks_task);
    if (t->frame == 4)
        ((Graviga2Task *)&D_80162978[battle_task_start(graviga2_hole_task)])->pos = graviga2_middle;
    if (t->frame == 10)
        ((Graviga2Task *)&D_80162978[battle_task_start(graviga2_disc_task)])->pos = graviga2_middle;
    if (t->frame == 54)
        battle_task_start(graviga2_spheres_task);
    if (t->frame == 69) {
        for (i = 0; i < 10; i++) {
            if (graviga2_targets >> i & 1)
                battle_queue_target_hit(i);
        }
        if (t->frame == 69)
            t->state = -1;
    }
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/graviga2/nonmatchings/graviga2", graviga2_timeline_task);
#endif

/* Swaps the packet buffers each frame (the texture's room is the second); ends when it's the last task running, the
 * screen brightening again. */
void graviga2_flip_task(void)
{
    Graviga2Task *t = (Graviga2Task *)&D_80162978[D_8015169C];

    graviga2_packet = !t->frame ? (POLY_FT4 *)graviga2_packets : (POLY_FT4 *)graviga2_texture;
    t->frame ^= 1;
    if (D_80162080 < 2) {
        battle_ease_start(0, 4);
        t->state = -1;
    }
}

void graviga2_begin(int targets, int attacker)
{
    if (!D_801517BC)
        battle_queue_tim(graviga2_texture, 0, 0, 0);
    battle_task_start(graviga2_flip_task);
    graviga2_targets = targets;
    battle_targets_middle(targets, &graviga2_middle);
    graviga2_middle.vy -= 1000;
    battle_task_start(graviga2_timeline_task);
    battle_sound(0x20, battle_pan_of_targets(targets), 0x93);
}
