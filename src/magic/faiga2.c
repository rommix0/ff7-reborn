/* MAGIC/FAIGA2.BIN, Fire3 over several targets: a switch table, 0x801B0030-0x801B1808, then its texture, models and
 * packet buffers. Its texture is queued; over the targets' middle, high up, a flash grows and shrinks as the stage
 * blinks dark and back; from frame 3 to 34 burning bits fly from it, three a frame, each a model that fades out; on
 * frame 32 a burst of flame (its own renderer, faded to black as it ages) and a ring of fire grow there; the stage fogs
 * red meanwhile and the hit lands at frame 57. Sound 0xA9 panned to the targets. GCC 2.6.3, ASPSX 2.21, -G0, its
 * divides checked (--expand-div). */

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

/* libgte's inline macros as brizag2.c has them; the NATIVE forms run them on the PC's GTE. */
#ifdef NATIVE
#define gte_ldv0_r(v) gte_ldv0(v)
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
#else
#define gte_ldv0_r(v) __asm__ volatile("lwc2 $0, 0(%0)\nlwc2 $1, 4(%0)" : : "r"(v))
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
#endif

/* A model's polygons as the drawers read them (brizag2.c's G2TexTri ...): corners (byte offsets into the vertices),
 * then for the textured ones the texture's corners (the second gets the page) and the grey (low byte); for the shaded
 * ones each corner's colour. */
typedef struct {
    unsigned short v[3];
    unsigned short shade;
    unsigned int uv0;
    unsigned short uv1, uv2;
} F2TexTri;
typedef struct {
    unsigned short v[4];
    unsigned int uv0;
    unsigned short uv1, uv2, uv3;
    unsigned short shade;
} F2TexQuad;
typedef struct {
    unsigned short v[3], pad;
    unsigned int c[3];
} F2Tri;
typedef struct {
    unsigned short v[4];
    unsigned int c[4];
} F2Quad;

/* The scratchpad's work while the burst's model is drawn. */
typedef struct {
    unsigned int *model; /* a part: its vertices' size, the vertices, then four polygon lists */
    unsigned int *ot;
    int depth; /* the ordering table's, in bits */
    unsigned int *packet;
    unsigned int tpage; /* the first list's page, in the high half */
    int opz; /* nclip's */
    int pad18;
    int otz;
    int pad20;
    unsigned int rgb;
    int x28;
    SVECTOR v[4]; /* a polygon's corners */
} F2Model;
#define MODEL ((F2Model *)0x1F800000)
#define DRAW ((BattleDraw *)0x1F800000)

/* The burst, the ring of fire and the burning bits: pos and scale, growing (or, for a bit, shrinking) by grow. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC[3];
    short scale, grow;
} Faiga2Flame;

/* The flash: pulled toward the camera by dist, shrinking by shrink a frame; scale2 its size again from frame 4. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC[2];
    short dist;
    short scale, shrink, scale2;
} Faiga2Flash;

/* The run (the fog, the burst and the ring, the hit) and the bits' (thrown within 1.5 x size, base growing by grow). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC[3];
    short size, base, grow;
} Faiga2Run;

extern struct {
    unsigned char r, g, b;
} D_800F5B70; /* the stage's fog colour */
extern struct {
    short v;
} D_800F5B74; /* and how far it fogs */

void RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
void battle_fade_in(int n);
void battle_fade_out(int n);

extern unsigned char faiga2_tim[]; /* the texture (a TIM) */
extern unsigned int faiga2_burst_model[];  /* the burst's model */
extern unsigned char faiga2_bit_model[]; /* the flash's and the bits' */
extern unsigned char faiga2_ring_model[]; /* the ring's */
extern unsigned char faiga2_packets0[0xC000]; /* the packets of one frame */
extern unsigned char faiga2_packets1[0xC000]; /* and the other's */
extern void *faiga2_packet;          /* the next free packet */
extern int *faiga2_flip;           /* the flip task's record: its state and frame as one */
extern unsigned int faiga2_targets;   /* the targets */

void faiga2_begin(int targets, int attacker);

/* Swaps the packet buffers with the frame's; ends when it's the last task running. */
void faiga2_flip_task(void)
{
    faiga2_packet = !D_800F8368 ? faiga2_packets0 : faiga2_packets1;
    if (D_80162080 < 2)
        *faiga2_flip = -1;
}

void faiga2_start(int targets, int attacker)
{
    faiga2_begin(targets, attacker);
}

/* Draws a model's textured triangles, shaded by their grey and faded toward the far colour by dp. */
unsigned short *faiga2_draw_ft3(F2Model *m, unsigned char *verts, unsigned short *list, int dp)
{
    F2TexTri *t = (F2TexTri *)(list + 2);
    int count = list[0];
    POLY_FT3 *poly = (POLY_FT3 *)m->packet;
    int shift = 14 - m->depth;
    int i, grey;

    for (i = 0; i < count; i++, t++) {
        m->v[0] = *(SVECTOR *)(verts + t->v[0]);
        m->v[1] = *(SVECTOR *)(verts + t->v[1]);
        m->v[2] = *(SVECTOR *)(verts + t->v[2]);
        gte_ldv3(&m->v[0], &m->v[1], &m->v[2]);
        gte_rtpt();
        setlen(poly, 7);
        *(unsigned int *)&poly->u1 = t->uv1 | m->tpage;
        *(unsigned int *)&poly->u0 = t->uv0;
        gte_nclip();
        *(unsigned short *)&poly->u2 = t->uv2;
        gte_stopz(&m->opz);
        if (m->opz <= 0)
            continue;
        gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
        gte_avsz3();
        gte_stotz(&m->otz);
        grey = t->shade & 0xFF;
        m->rgb = grey << 16 | grey << 8 | grey;
        gte_ldrgb(&m->rgb);
        gte_lddp(dp);
        gte_dpcs();
        gte_strgb(&poly->r0);
        poly->code = 0x26;
        addPrim(m->ot + (m->otz >> shift), poly);
        poly++;
    }
    m->packet = (unsigned int *)poly;
    return (unsigned short *)t;
}

/* The same for the textured quads. */
unsigned short *faiga2_draw_ft4(F2Model *m, unsigned char *verts, unsigned short *list, int dp)
{
    F2TexQuad *t = (F2TexQuad *)(list + 2);
    int count = list[0];
    POLY_FT4 *poly = (POLY_FT4 *)m->packet;
    int shift = 14 - m->depth;
    int i, grey;

    for (i = 0; i < count; i++, t++) {
        m->v[0] = *(SVECTOR *)(verts + t->v[0]);
        m->v[1] = *(SVECTOR *)(verts + t->v[1]);
        m->v[2] = *(SVECTOR *)(verts + t->v[2]);
        m->v[3] = *(SVECTOR *)(verts + t->v[3]);
        gte_ldv3(&m->v[0], &m->v[1], &m->v[2]);
        gte_rtpt();
        setlen(poly, 9);
        *(unsigned int *)&poly->u1 = t->uv1 | m->tpage;
        *(unsigned int *)&poly->u0 = t->uv0;
        gte_nclip();
        *(unsigned short *)&poly->u2 = t->uv2;
        *(unsigned short *)&poly->u3 = t->uv3;
        gte_stopz(&m->opz);
        if (m->opz <= 0)
            continue;
        gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
        gte_ldv0_r(&m->v[3]);
        gte_rtps();
        gte_stsxy(&poly->x3);
        gte_avsz4();
        gte_stotz(&m->otz);
        grey = t->shade & 0xFF;
        m->rgb = grey << 16 | grey << 8 | grey;
        gte_ldrgb(&m->rgb);
        gte_lddp(dp);
        gte_dpcs();
        gte_strgb(&poly->r0);
        poly->code = 0x2E;
        addPrim(m->ot + (m->otz >> shift), poly);
        poly++;
    }
    m->packet = (unsigned int *)poly;
    return (unsigned short *)t;
}

/* The same for the shaded triangles, their corners' colours faded. */
unsigned short *faiga2_draw_g3(F2Model *m, unsigned char *verts, unsigned short *list, int dp)
{
    F2Tri *t = (F2Tri *)(list + 2);
    int count = *(int *)list;
    POLY_G3 *poly = (POLY_G3 *)m->packet;
    int shift = 14 - m->depth;
    int i;

    for (i = 0; i < count; i++, t++) {
        m->v[0] = *(SVECTOR *)(verts + t->v[0]);
        m->v[1] = *(SVECTOR *)(verts + t->v[1]);
        m->v[2] = *(SVECTOR *)(verts + t->v[2]);
        gte_ldv3(&m->v[0], &m->v[1], &m->v[2]);
        gte_rtpt();
        *(unsigned int *)&poly->r0 = t->c[0];
        *(unsigned int *)&poly->r1 = t->c[1];
        *(unsigned int *)&poly->r2 = t->c[2];
        gte_nclip();
        gte_stopz(&m->opz);
        if (m->opz <= 0)
            continue;
        gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
        gte_avsz3();
        gte_stotz(&m->otz);
        gte_ldrgb3(&t->c[0], &t->c[1], &t->c[2]);
        gte_lddp(dp);
        gte_dpct();
        gte_strgb3(&poly->r0, &poly->r1, &poly->r2);
        setlen(poly, 6);
        poly->code = 0x32;
        addPrim(m->ot + (m->otz >> shift), poly);
        poly++;
    }
    m->packet = (unsigned int *)poly;
    return (unsigned short *)t;
}

/* The same for the shaded quads. */
unsigned short *faiga2_draw_g4(F2Model *m, unsigned char *verts, unsigned short *list, int dp)
{
    F2Quad *t = (F2Quad *)(list + 2);
    int count = list[0];
    POLY_G4 *poly = (POLY_G4 *)m->packet;
    int shift = 14 - m->depth;
    int i;

    for (i = 0; i < count; i++, t++) {
        m->v[0] = *(SVECTOR *)(verts + t->v[0]);
        m->v[1] = *(SVECTOR *)(verts + t->v[1]);
        m->v[2] = *(SVECTOR *)(verts + t->v[2]);
        m->v[3] = *(SVECTOR *)(verts + t->v[3]);
        gte_ldv3(&m->v[0], &m->v[1], &m->v[2]);
        gte_rtpt();
        *(unsigned int *)&poly->r0 = t->c[0];
        *(unsigned int *)&poly->r1 = t->c[1];
        *(unsigned int *)&poly->r2 = t->c[2];
        *(unsigned int *)&poly->r3 = t->c[3];
        gte_nclip();
        gte_stopz(&m->opz);
        if (m->opz <= 0)
            continue;
        gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
        gte_ldv0_r(&m->v[3]);
        gte_rtps();
        gte_stsxy(&poly->x3);
        gte_avsz4();
        gte_stotz(&m->otz);
        gte_ldrgb3(&t->c[0], &t->c[1], &t->c[2]);
        gte_lddp(dp);
        gte_dpct();
        gte_strgb3(&poly->r0, &poly->r1, &poly->r2);
        gte_ldrgb(&t->c[3]);
        gte_lddp(dp);
        gte_dpcs();
        gte_strgb(&poly->r3);
        setlen(poly, 8);
        poly->code = 0x3A;
        addPrim(m->ot + (m->otz >> shift), poly);
        poly++;
    }
    m->packet = (unsigned int *)poly;
    return (unsigned short *)t;
}

/* Draws a model whole, its four lists on the scratchpad's stack; dp fades it to the far colour. */
unsigned int *faiga2_draw_model(F2Model *m, int dp)
{
    unsigned char *verts = (unsigned char *)(m->model + 1);
    unsigned short *p = (unsigned short *)(verts + m->model[0]);

    m->tpage = *(unsigned int *)p & 0xFFFF0000;
    m->x28 = 0;
    SetSpadStack(0x1F8003FC);
    p = faiga2_draw_ft3(m, verts, p, dp);
    p = faiga2_draw_ft4(m, verts, p, dp);
    p = faiga2_draw_g3(m, verts, p, dp);
    faiga2_draw_g4(m, verts, p, dp);
    ResetSpadStack();
    return m->packet;
}

/* The burst: grows, slowing, fading to black from frame 12; 24 frames. */
void faiga2_burst_task(void)
{
    Faiga2Flame *t = (Faiga2Flame *)&D_80162978[D_8015169C];
    SVECTOR rot; /* stack the game reserves and never uses */
    MATRIX m;
    VECTOR scale;
    int dp;

    battle_place_scaled(&t->pos, t->scale, 0);
    dp = 0;
    if (t->frame >= 12)
        dp = (t->frame - 12) * 341;
    MODEL->model = faiga2_burst_model;
    MODEL->depth = 12;
    MODEL->ot = D_801517C0->ot;
    MODEL->packet = faiga2_packet;
    SetFarColor(0, 0, 0);
    faiga2_packet = faiga2_draw_model(MODEL, dp);
    if (t->frame >= 24)
        t->state = -1;
    if (D_80062D98)
        return;
    t->scale += t->grow;
    t->grow -= t->grow >> 3;
    t->frame++;
}

/* The ring of fire: lying flat at the burst's feet, growing; fades in over 6 frames, out from frame 12; 24 frames. */
void faiga2_ring_task(void)
{
    Faiga2Flame *t = (Faiga2Flame *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    BattleDraw *d;

    rot.vx = -0x400;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = 0;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    d = DRAW;
    d->model = faiga2_ring_model;
    d->flags = 0x88;
    d->uv = 0;
    d->tpage = 0;
    d->clut = 0;
    if (t->frame < 6)
        d->shade = 0x1000 - t->frame * 597;
    else if (t->frame >= 12)
        d->shade = (t->frame - 12) * 298;
    else
        d->shade = 0x200;
    SetFarColor(0, 0, 0);
    faiga2_packet = battle_draw_part(d, D_801517C0->ot, 12, faiga2_packet);
    if (t->frame >= 24)
        t->state = -1;
    if (D_80062D98)
        return;
    t->scale += t->grow;
    t->frame++;
}

/* The run: the burst and the ring on frame 32, the fog, the hit on frame 57; 66 frames. */
void faiga2_run_task(void)
{
    Faiga2Run *t;
    Faiga2Flame *f;
    int s;
    short fog;
    int i;

    if (D_80062D98)
        return;
    t = (Faiga2Run *)&D_80162978[D_8015169C];
    if (t->frame == 32) {
        s = t->size << 12;
        f = (Faiga2Flame *)&D_80162978[battle_task_start(faiga2_burst_task)];
        f->pos = t->pos;
        f->scale = 0;
        f->grow = s / 2600;
        f = (Faiga2Flame *)&D_80162978[battle_task_start(faiga2_ring_task)];
        f->pos = t->pos;
        f->scale = 0;
        f->grow = s / 2900;
    }
    if (t->frame < 8) {
        D_800F5B70.r = 0x20;
        D_800F5B70.b = 0;
        D_800F5B70.g = 0;
        fog = t->frame * 448;
    } else if (t->frame >= 58) {
        fog = 0xE00 - (t->frame - 58) * 597;
        if (fog < 0)
            fog = 0;
    } else
        fog = 0xE00;
    if (t->frame == 57) {
        for (i = 0; i < 10; i++)
            if (faiga2_targets & 1 << i)
                battle_queue_target_hit(i);
    }
    if (t->frame >= 66) {
        fog = 0;
        D_800F5B70.r = 0;
        t->state = -1;
    }
    D_800F5B74.v = fog;
    t->frame++;
}

/* The flash: the stage blinks dark on frames 2 to 7; 12 frames. */
void faiga2_flash_task(void)
{
    Faiga2Flash *t = (Faiga2Flash *)&D_80162978[D_8015169C];
    SVECTOR rot; /* stack the game reserves and never uses */
    MATRIX m;
    VECTOR scale;

    battle_place_scaled(&t->pos, t->scale, -(t->scale >> 3));
    DRAW->model = faiga2_bit_model;
    DRAW->flags = 0x88;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    faiga2_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, faiga2_packet);
    if (t->frame >= 12)
        t->state = -1;
    if (D_80062D98)
        return;
    switch (t->frame) {
    case 2:
    case 6:
        battle_fade_in(1);
        break;
    case 3:
        battle_fade_out(2);
        break;
    case 4:
        t->scale = t->scale2;
        goto next;
    case 7:
        battle_fade_out(4);
        break;
    case 0:
    case 1:
    case 5:
    case 8:
    case 9:
    case 10:
    case 11:
        break;
    default:
        goto next;
    }
    t->scale -= t->shrink;
next:
    t->frame++;
}

/* A burning bit: shrinks, fading to black; 5 frames. */
void faiga2_bit_task(void)
{
    Faiga2Flame *t = (Faiga2Flame *)&D_80162978[D_8015169C];
    SVECTOR rot; /* stack the game reserves and never uses */
    MATRIX m;
    VECTOR scale;

    battle_place_scaled(&t->pos, t->scale, -(t->scale >> 3));
    DRAW->model = faiga2_bit_model;
    DRAW->flags = 0x88;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    DRAW->shade = t->frame * 682;
    SetFarColor(0, 0, 0);
    faiga2_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, faiga2_packet);
    if (t->frame >= 5)
        t->state = -1;
    if (D_80062D98)
        return;
    t->scale -= t->grow;
    t->frame++;
}

/* Throws three bits a frame from frame 3 to 34 within 1.5 x size of pos; 46 frames. */
void faiga2_bits_task(void)
{
    Faiga2Run *t = (Faiga2Run *)&D_80162978[D_8015169C];
    Faiga2Flame *e;
    int half, spread, unit, i, jitter;

    if (D_80062D98)
        return;
    if (t->frame >= 3 && t->frame < 35) {
        half = t->size;
        unit = (half << 12) / 2000;
        half += half >> 1;
        spread = half * 2;
        for (i = 0; i < 3; i++) {
            e = (Faiga2Flame *)&D_80162978[battle_task_start(faiga2_bit_task)];
            e->pos = t->pos;
            e->pos.vx += rand() % spread - half;
            e->pos.vy += rand() % spread - half;
            e->pos.vz += rand() % spread - half;
            e->scale = (t->base + (jitter = rand() % 4096 + 0x800)) * unit >> 12;
            e->grow = e->scale / 6;
        }
        t->base += t->grow;
    }
    if (t->frame >= 46)
        t->state = -1;
    t->frame++;
}

/* Puts the flash, the run and the bits high over the targets' middle; ends. */
void faiga2_setup_task(void)
{
    Faiga2Flash *f;
    Faiga2Run *r;
    int i, first, size;

    /* left from faiga's one-target case: counted, never used */
    for (size = i = 0; i < 10; i++)
        if (faiga2_targets & 1 << i)
            if (++size == 1)
                first = i;
    f = (Faiga2Flash *)&D_80162978[D_8015169C];
    f->state = -1;
    size = 0x600;
    f = (Faiga2Flash *)&D_80162978[battle_task_start(faiga2_flash_task)];
    battle_targets_middle(faiga2_targets, &f->pos);
    f->pos.vy = -0x700;
    f->scale = 0x2ABD;
    f->shrink = 0x557;
    f->dist = 0x300;
    f->scale2 = f->scale;
    r = (Faiga2Run *)&D_80162978[battle_task_start(faiga2_run_task)];
    r->pos = f->pos;
    r->size = size;
    r = (Faiga2Run *)&D_80162978[battle_task_start(faiga2_bits_task)];
    r->pos = f->pos;
    r->size = size;
    r->base = 0;
    r->grow = 0x80;
}

void faiga2_begin(int targets, int attacker)
{
    faiga2_flip = (int *)&D_80162978[battle_task_start(faiga2_flip_task)];
    battle_queue_tim(faiga2_tim, 0, 0, 0);
    battle_task_start(faiga2_setup_task);
    faiga2_targets = targets;
    battle_sound(0x20, battle_pan_of_targets(targets), 0xA9);
}
