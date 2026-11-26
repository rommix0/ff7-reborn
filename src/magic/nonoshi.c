/* MAGIC/NONOSHI.BIN: 0x801B0000-0x801B2484, then its texture, models and sprite sets, then its packet buffers.
 * On each target, 4 frames apart: every 3 frames for 15 a spinning blade flies from the attacker's bone 8 to the
 * target in a widening spiral, puffs of smoke left where it set off; the last one throws ground pieces up where it
 * lands; at 50 a burst at the target and the hit, splashes from 41. Sound 0x121 at the start. Two renderers copied in
 * from other effect files (one used, for the pieces), and two helpers nothing calls. GCC 2.6.3, ASPSX 2.21, -G0,
 * --expand-div. */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* A target's task: from the attacker's bone 8 to the target's bone 0, 80 frames. */
typedef struct {
    short state, frame;
    SVECTOR from, to;
    short pad14[4];
    short target;
} NonoshiShot;

/* The other tasks: a blade spiralling round pos as it moves by vel, a burst, the pieces, smoke and splashes. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short angle;  /* round the flight, and the blade's turn */
    short kind;   /* which blade model */
    short radius; /* the spiral's */
    short size;
    short spin;   /* the blade's tumble */
} NonoshiTask;
#define TASK(i) ((NonoshiTask *)&D_80162978[i])

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(int id, int actor, int pan); /* the game passes ints */
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
int battle_task60_start(void (*fn)(void));
int rand(void);
int rsin(int a);
int rcos(int a);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);

/* Single GTE moves and commands for the renderers' C; the NATIVE forms run them on the PC's GTE. */
#ifdef NATIVE
unsigned int gte_read_ctrl(int reg);
#define gte_mtc2(reg, v) gte_write(reg, (v))
#define gte_mfc2(reg) ((int)gte_read(reg))
#define gte_cfc2(reg) ((int)gte_read_ctrl(reg))
#define gte_rtpt() gte_cmd(0x280030)
#define gte_rtps() gte_cmd(0x180001)
#define gte_nclip() gte_cmd(0x1400006)
#define gte_avsz3() gte_cmd(0x158002D)
#define gte_avsz4() gte_cmd(0x168002E)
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
#define gte_nclip() __asm__ volatile("nop\nnop\n.word 0x4B400006")
#define gte_avsz3() __asm__ volatile("nop\nnop\n.word 0x4B58002D")
#define gte_avsz4() __asm__ volatile("nop\nnop\n.word 0x4B68002E")
#define gte_dpct() __asm__ volatile("nop\nnop\n.word 0x4AF8002A")
#endif

extern short D_801590D4; /* the battle task running (D_801621F0) */
extern unsigned char D_800FA6D4; /* the actor acting */

extern unsigned char nonoshi_texture[]; /* the texture */
extern int nonoshi_smoke_frames; /* the smoke's frame count, in its sprite file */
extern int nonoshi_splash_frames; /* a splash's frame count, in its sprite file */
extern short nonoshi_pieces_flying; /* set once the pieces fly: every blade ends */
extern BattleSpriteSet nonoshi_splash; /* a splash */
extern BattleSpriteSet nonoshi_smoke; /* the smoke */
extern BattleDraw nonoshi_burst_draw; /* the burst */
extern SVECTOR nonoshi_burst_rot; /* its turn */
extern BattleDraw nonoshi_pieces_draw; /* the pieces */
extern VECTOR nonoshi_pieces_scale; /* their scale */
extern SVECTOR nonoshi_pieces_rot; /* their turn */
extern BattleDraw nonoshi_blade_draw; /* a blade */
extern void *nonoshi_blade_models[]; /* its models, by kind */
extern SVECTOR nonoshi_pieces[0x80]; /* the pieces' offsets */
extern SVECTOR nonoshi_piece_steps[0x80]; /* their steps */
extern unsigned char nonoshi_packets[2][0xC000]; /* the packets of this frame and the last */
extern unsigned int *nonoshi_packet; /* the next free packet */

void nonoshi_begin(int targets, int attacker);

void nonoshi_start(int targets, int attacker)
{
    nonoshi_begin(targets, attacker);
}

/* What the piece renderer keeps in the scratchpad. */
typedef struct {
    SVECTOR corner[3]; /* the triangle's corners less its middle */
    SVECTOR middle;
    MATRIX m; /* the piece's matrix */
} NonoshiPieceScratch;
#define PIECE ((NonoshiPieceScratch *)0x1F800300)

unsigned int *nonoshi_draw_pieces(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p, SVECTOR *offs, MATRIX *m,
                            MATRIX *r);

#ifdef NON_MATCHING
/* Compiled C with libgte's inline macros (splat calls it hand-written for its cfc2), 650 instructions: this C does the
 * same work and was not tried against the macros' register moves. */
/* Draws a part's textured triangles, then (skipping the textured quads' count, so there must be none) its gouraud
 * ones, each as a piece: its corners about its middle, placed at the middle plus the piece's next offset by r, which
 * m then places. The textured ones are grey by d->shade unless flags 0x80. */
unsigned int *nonoshi_draw_pieces(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p, SVECTOR *offs, MATRIX *m,
                            MATRIX *r)
{
    unsigned char *verts = (unsigned char *)d->model + 4;
    unsigned char *poly = verts + *(unsigned int *)d->model;
    SVECTOR *c0, *c1, *c2;
    unsigned int tpage, g, *slot;
    int n, i, k, shift = 14 - depth;

    n = ((short *)poly)[0];
    tpage = d->tpage | (((unsigned short *)poly)[1] & 0x19F);
    poly += 4;
    for (i = 0; i < n; i++, poly += 16) {
        c0 = (SVECTOR *)(verts + ((short *)poly)[0]);
        c1 = (SVECTOR *)(verts + ((short *)poly)[1]);
        c2 = (SVECTOR *)(verts + ((short *)poly)[2]);
        PIECE->middle.vx = (c0->vx + c1->vx + c2->vx) / 3;
        PIECE->middle.vy = (c0->vy + c1->vy + c2->vy) / 3;
        PIECE->middle.vz = (c0->vz + c1->vz + c2->vz) / 3;
        for (k = 0; k < 3; k++) {
            SVECTOR *c = k == 0 ? c0 : k == 1 ? c1 : c2;

            PIECE->corner[k].vx = c->vx - PIECE->middle.vx;
            PIECE->corner[k].vy = c->vy - PIECE->middle.vy;
            PIECE->corner[k].vz = c->vz - PIECE->middle.vz;
        }
        r->t[0] = PIECE->middle.vx + offs->vx;
        r->t[1] = PIECE->middle.vy + offs->vy;
        r->t[2] = PIECE->middle.vz + offs->vz;
        offs++;
        gte_CompMatrix(m, r, &PIECE->m);
        gte_SetRotMatrix(&PIECE->m);
        gte_SetTransMatrix(&PIECE->m);
        gte_mtc2(0, ((unsigned int *)&PIECE->corner[0])[0]);
        gte_mtc2(1, ((unsigned int *)&PIECE->corner[0])[1]);
        gte_mtc2(2, ((unsigned int *)&PIECE->corner[1])[0]);
        gte_mtc2(3, ((unsigned int *)&PIECE->corner[1])[1]);
        gte_mtc2(4, ((unsigned int *)&PIECE->corner[2])[0]);
        gte_mtc2(5, ((unsigned int *)&PIECE->corner[2])[1]);
        gte_rtpt();
        if (gte_cfc2(31) & 0x60000)
            continue;
        gte_avsz3();
        p[0] = 0x07000000;
        slot = &ot[gte_mfc2(7) >> shift];
        p[0] = (p[0] & 0xFF000000) | (*slot & 0xFFFFFF);
        *slot = (*slot & 0xFF000000) | ((unsigned int)p & 0xFFFFFF);
        p[2] = gte_mfc2(12);
        p[4] = gte_mfc2(13);
        p[6] = gte_mfc2(14);
        p[3] = *(unsigned int *)(poly + 8);
        ((unsigned short *)p)[10] = *(unsigned short *)(poly + 12);
        ((unsigned short *)p)[11] = tpage;
        ((unsigned short *)p)[14] = *(unsigned short *)(poly + 14);
        g = d->flags & 0x80 ? poly[6] : (short)d->shade;
        p[1] = g << 16 | g << 8 | 0x24000000 | g;
        if (d->flags & 8)
            ((unsigned char *)p)[7] |= 2;
        p += 8;
    }
    poly += 4;
    n = ((short *)poly)[0];
    poly += 4;
    for (i = 0; i < n; i++, poly += 20) {
        c0 = (SVECTOR *)(verts + ((short *)poly)[0]);
        c1 = (SVECTOR *)(verts + ((short *)poly)[1]);
        c2 = (SVECTOR *)(verts + ((short *)poly)[2]);
        PIECE->middle.vx = (c0->vx + c1->vx + c2->vx) / 3;
        PIECE->middle.vy = (c0->vy + c1->vy + c2->vy) / 3;
        PIECE->middle.vz = (c0->vz + c1->vz + c2->vz) / 3;
        for (k = 0; k < 3; k++) {
            SVECTOR *c = k == 0 ? c0 : k == 1 ? c1 : c2;

            PIECE->corner[k].vx = c->vx - PIECE->middle.vx;
            PIECE->corner[k].vy = c->vy - PIECE->middle.vy;
            PIECE->corner[k].vz = c->vz - PIECE->middle.vz;
        }
        r->t[0] = PIECE->middle.vx + offs->vx;
        r->t[1] = PIECE->middle.vy + offs->vy;
        r->t[2] = PIECE->middle.vz + offs->vz;
        offs++;
        gte_CompMatrix(m, r, &PIECE->m);
        gte_SetRotMatrix(&PIECE->m);
        gte_SetTransMatrix(&PIECE->m);
        gte_mtc2(0, ((unsigned int *)&PIECE->corner[0])[0]);
        gte_mtc2(1, ((unsigned int *)&PIECE->corner[0])[1]);
        gte_mtc2(2, ((unsigned int *)&PIECE->corner[1])[0]);
        gte_mtc2(3, ((unsigned int *)&PIECE->corner[1])[1]);
        gte_mtc2(4, ((unsigned int *)&PIECE->corner[2])[0]);
        gte_mtc2(5, ((unsigned int *)&PIECE->corner[2])[1]);
        gte_rtpt();
        if (gte_cfc2(31) & 0x60000)
            continue;
        gte_avsz3();
        p[0] = 0x06000000;
        slot = &ot[gte_mfc2(7) >> shift];
        p[0] = (p[0] & 0xFF000000) | (*slot & 0xFFFFFF);
        *slot = (*slot & 0xFF000000) | ((unsigned int)p & 0xFFFFFF);
        p[2] = gte_mfc2(12);
        p[4] = gte_mfc2(13);
        p[6] = gte_mfc2(14);
        /* Depth-cues the three colours by d->shade. */
        gte_mtc2(20, *(unsigned int *)(poly + 8));
        gte_mtc2(21, *(unsigned int *)(poly + 12));
        gte_mtc2(22, *(unsigned int *)(poly + 16));
        gte_mtc2(6, *(unsigned int *)(poly + 16));
        gte_mtc2(8, d->shade);
        gte_dpct();
        p[1] = gte_mfc2(20);
        p[3] = gte_mfc2(21);
        p[5] = gte_mfc2(22);
        ((unsigned char *)p)[7] = d->flags & 8 ? 0x32 : 0x30;
        p += 7;
    }
    return p;
}
#else
INCLUDE_ASM("asm/magic/nonoshi/nonmatchings/nonoshi", nonoshi_draw_pieces);
#endif

#ifdef NON_MATCHING
/* Compiled C with libgte's inline macros (splat calls it hand-written for its cfc2), 452 instructions: this C does the
 * same work and was not tried against the macros' register moves. */
/* battle_draw_part's older copy: the four lists with no mirroring, fog or off-screen test; textured polygons grey 0x80
 * unless flags 0x80, triangles facing away (or edge on) dropped, quads and gouraud ones only when facing away. */
unsigned int *nonoshi_draw_part(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p)
{
    unsigned char *verts = (unsigned char *)d->model + 4;
    unsigned char *poly = verts + *(unsigned int *)d->model;
    unsigned int tpage, g, *slot;
    short *c;
    int n, i, shift = 14 - depth;

    n = ((short *)poly)[0];
    tpage = d->tpage | (((unsigned short *)poly)[1] & 0x19F);
    poly += 4;
    for (i = 0; i < n; i++, poly += 16) {
        c = (short *)poly;
        gte_mtc2(0, *(unsigned int *)(verts + c[0]));
        gte_mtc2(1, *(unsigned int *)(verts + c[0] + 4));
        gte_mtc2(2, *(unsigned int *)(verts + c[1]));
        gte_mtc2(3, *(unsigned int *)(verts + c[1] + 4));
        gte_mtc2(4, *(unsigned int *)(verts + c[2]));
        gte_mtc2(5, *(unsigned int *)(verts + c[2] + 4));
        gte_rtpt();
        if (gte_cfc2(31) & 0x60000)
            continue;
        gte_nclip();
        if (gte_mfc2(24) <= 0)
            continue;
        gte_avsz3();
        p[0] = 0x07000000;
        slot = &ot[gte_mfc2(7) >> shift];
        p[0] = (p[0] & 0xFF000000) | (*slot & 0xFFFFFF);
        *slot = (*slot & 0xFF000000) | ((unsigned int)p & 0xFFFFFF);
        p[2] = gte_mfc2(12);
        p[4] = gte_mfc2(13);
        p[6] = gte_mfc2(14);
        p[3] = *(unsigned int *)(poly + 8);
        ((unsigned short *)p)[10] = *(unsigned short *)(poly + 12);
        ((unsigned short *)p)[11] = tpage;
        ((unsigned short *)p)[14] = *(unsigned short *)(poly + 14);
        if (d->flags & 0x80) {
            g = poly[6];
            p[1] = g << 16 | g << 8 | 0x24000000 | g;
        } else
            p[1] = 0x24808080;
        p += 8;
    }
    n = ((short *)poly)[0];
    poly += 4;
    for (i = 0; i < n; i++, poly += 20) {
        c = (short *)poly;
        gte_mtc2(0, *(unsigned int *)(verts + c[0]));
        gte_mtc2(1, *(unsigned int *)(verts + c[0] + 4));
        gte_mtc2(2, *(unsigned int *)(verts + c[1]));
        gte_mtc2(3, *(unsigned int *)(verts + c[1] + 4));
        gte_mtc2(4, *(unsigned int *)(verts + c[2]));
        gte_mtc2(5, *(unsigned int *)(verts + c[2] + 4));
        gte_rtpt();
        if (gte_cfc2(31) & 0x60000)
            continue;
        gte_nclip();
        if (gte_mfc2(24) < 0)
            continue;
        p[2] = gte_mfc2(12);
        p[4] = gte_mfc2(13);
        p[6] = gte_mfc2(14);
        gte_mtc2(0, *(unsigned int *)(verts + c[3]));
        gte_mtc2(1, *(unsigned int *)(verts + c[3] + 4));
        gte_rtps();
        p[8] = gte_mfc2(14);
        gte_avsz4();
        p[0] = 0x09000000;
        slot = &ot[gte_mfc2(7) >> shift];
        p[0] = (*slot & 0xFFFFFF) | 0x09000000;
        *slot = (*slot & 0xFF000000) | ((unsigned int)p & 0xFFFFFF);
        p[3] = *(unsigned int *)(poly + 8);
        ((unsigned short *)p)[10] = *(unsigned short *)(poly + 12);
        ((unsigned short *)p)[14] = *(unsigned short *)(poly + 14);
        ((unsigned short *)p)[18] = *(unsigned short *)(poly + 16);
        ((unsigned short *)p)[11] = tpage;
        if (d->flags & 0x80) {
            g = poly[18];
            p[1] = g << 16 | g << 8 | 0x2C000000 | g;
        } else
            p[1] = 0x2C808080;
        p += 10;
    }
    n = ((short *)poly)[0];
    poly += 4;
    for (i = 0; i < n; i++, poly += 20) {
        c = (short *)poly;
        gte_mtc2(0, *(unsigned int *)(verts + c[0]));
        gte_mtc2(1, *(unsigned int *)(verts + c[0] + 4));
        gte_mtc2(2, *(unsigned int *)(verts + c[1]));
        gte_mtc2(3, *(unsigned int *)(verts + c[1] + 4));
        gte_mtc2(4, *(unsigned int *)(verts + c[2]));
        gte_mtc2(5, *(unsigned int *)(verts + c[2] + 4));
        gte_rtpt();
        if (gte_cfc2(31) & 0x60000)
            continue;
        gte_nclip();
        if (gte_mfc2(24) < 0)
            continue;
        gte_avsz3();
        p[0] = 0x06000000;
        slot = &ot[gte_mfc2(7) >> shift];
        p[0] = (p[0] & 0xFF000000) | (*slot & 0xFFFFFF);
        *slot = (*slot & 0xFF000000) | ((unsigned int)p & 0xFFFFFF);
        p[2] = gte_mfc2(12);
        p[4] = gte_mfc2(13);
        p[6] = gte_mfc2(14);
        p[1] = *(unsigned int *)(poly + 8);
        p[3] = *(unsigned int *)(poly + 12);
        p[5] = *(unsigned int *)(poly + 16);
        p += 7;
    }
    n = ((short *)poly)[0];
    poly += 4;
    for (i = 0; i < n; i++, poly += 24) {
        c = (short *)poly;
        gte_mtc2(0, *(unsigned int *)(verts + c[0]));
        gte_mtc2(1, *(unsigned int *)(verts + c[0] + 4));
        gte_mtc2(2, *(unsigned int *)(verts + c[1]));
        gte_mtc2(3, *(unsigned int *)(verts + c[1] + 4));
        gte_mtc2(4, *(unsigned int *)(verts + c[2]));
        gte_mtc2(5, *(unsigned int *)(verts + c[2] + 4));
        gte_rtpt();
        if (gte_cfc2(31) & 0x60000)
            continue;
        gte_nclip();
        if (gte_mfc2(24) < 0)
            continue;
        p[2] = gte_mfc2(12);
        p[4] = gte_mfc2(13);
        p[6] = gte_mfc2(14);
        gte_mtc2(0, *(unsigned int *)(verts + c[3]));
        gte_mtc2(1, *(unsigned int *)(verts + c[3] + 4));
        gte_rtps();
        p[8] = gte_mfc2(14);
        gte_avsz4();
        p[0] = 0x08000000;
        slot = &ot[gte_mfc2(7) >> shift];
        p[0] = (*slot & 0xFFFFFF) | 0x08000000;
        *slot = (*slot & 0xFF000000) | ((unsigned int)p & 0xFFFFFF);
        p[1] = *(unsigned int *)(poly + 8);
        p[3] = *(unsigned int *)(poly + 12);
        p[5] = *(unsigned int *)(poly + 16);
        p[7] = *(unsigned int *)(poly + 20);
        p += 9;
    }
    return p;
}
#else
INCLUDE_ASM("asm/magic/nonoshi/nonmatchings/nonoshi", nonoshi_draw_part);
#endif

/* The middle of the targets' hit bones; nothing here calls it. */
void nonoshi_targets_middle(short mask, SVECTOR *out)
{
    VECTOR sum;
    SVECTOR p;
    short i, n;

    n = 0;
    sum.vx = sum.vy = sum.vz = 0;
    for (i = 0; i < 10; i++) {
        if (mask >> i & 1) {
            battle_bone_position(i, D_801518E4[i].bone[0], &p);
            n++;
            sum.vx += p.vx;
            sum.vy += p.vy;
            sum.vz += p.vz;
        }
    }
    out->vx = sum.vx / n;
    out->vy = sum.vy / n;
    out->vz = sum.vz / n;
}

/* A vector of y base +- range, tipped a little at random. */
void nonoshi_tipped_vector(short base, short range, SVECTOR *out)
{
    SVECTOR v, r;
    MATRIX m;

    v.vx = v.vz = 0;
    v.vy = base + (rand() % range * 2 - range);
    r.vy = 0;
    r.vx = rand() % 800 - 400;
    r.vz = rand() % 800 - 400;
    RotMatrix(&r, &m);
    ApplyMatrixSV(&m, &v, out);
}

/* Sets the GTE to draw at pos turned by rot and scaled, pushed dist away from the eye; nothing here calls it. */
void nonoshi_set_gte(SVECTOR *pos, SVECTOR *rot, short scale, int dist)
{
    MATRIX m, r;
    VECTOR n;
    long flag;
    short i;

    for (i = 0; i < 3; i++)
        m.m[0][i] = m.m[1][i] = m.m[2][i] = 0;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(pos, (VECTOR *)m.t, &flag);
    if (dist) {
        VectorNormal((VECTOR *)m.t, &n);
        m.t[0] += dist * n.vx >> 12;
        m.t[1] += dist * n.vy >> 12;
        m.t[2] += dist * n.vz >> 12;
    }
    m.m[0][0] = m.m[1][1] = m.m[2][2] = scale;
    RotMatrixYXZ(rot, &r);
    MulMatrix(&m, &r);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void nonoshi_flip_task(void)
{
    NonoshiTask *t = TASK(D_8015169C);

    nonoshi_packet = (unsigned int *)nonoshi_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A splash on the target (a battle task); its flipbook once through. */
void nonoshi_splash_task(void)
{
    NonoshiTask *t = (NonoshiTask *)&D_801621F0[D_801590D4];

    battle_place_scaled(&t->pos, 0x1000, 0);
    nonoshi_splash.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&nonoshi_splash, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= nonoshi_splash_frames)
        t->state = -1;
}

/* A puff of smoke (a battle task), rising through its flipbook. */
void nonoshi_smoke_task(void)
{
    NonoshiTask *t = (NonoshiTask *)&D_801621F0[D_801590D4];

    battle_place_scaled(&t->pos, 0x1800, 0);
    nonoshi_smoke.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&nonoshi_smoke, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->pos.vy -= 20;
    if (++t->frame >= nonoshi_smoke_frames)
        t->state = -1;
}

/* The pieces at the origin, each with a step thrown up at random. */
void nonoshi_pieces_start(void)
{
    short i;

    for (i = 0; i < 0x80; i++) {
        nonoshi_pieces[i].vx = nonoshi_pieces[i].vy = nonoshi_pieces[i].vz = 0;
        nonoshi_tipped_vector(-150, 50, &nonoshi_piece_steps[i]);
    }
}

/* Moves the pieces a step, falling and bouncing off the ground. */
void nonoshi_pieces_step(void)
{
    short i;

    for (i = 0; i < 0x80; i++) {
        nonoshi_pieces[i].vx += nonoshi_piece_steps[i].vx;
        nonoshi_pieces[i].vy += nonoshi_piece_steps[i].vy;
        nonoshi_pieces[i].vz += nonoshi_piece_steps[i].vz;
        nonoshi_piece_steps[i].vy += 20;
        if (nonoshi_pieces[i].vy > 0) {
            nonoshi_pieces[i].vy = 0;
            nonoshi_piece_steps[i].vy = -nonoshi_piece_steps[i].vy;
        }
    }
}

/* The burst at the target: growing and fading for 20 frames. */
void nonoshi_burst_task(void)
{
    NonoshiTask *t = TASK(D_8015169C);
    VECTOR scale;
    MATRIX m, w;

    RotMatrixYXZ(&nonoshi_burst_rot, &m);
    scale.vx = scale.vy = scale.vz = t->frame * 1600;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    nonoshi_burst_draw.shade = 0x80 - t->frame * 6;
    nonoshi_packet = battle_draw_part(&nonoshi_burst_draw, D_801517C0->ot, 12, nonoshi_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 20)
        t->state = -1;
}

/* The ground pieces thrown up where the last blade lands, 20 frames. */
void nonoshi_pieces_task(void)
{
    NonoshiTask *t = TASK(D_8015169C);
    MATRIX w, m, r;
    SVECTOR rot;

    RotMatrixYXZ(&nonoshi_pieces_rot, &m);
    ScaleMatrix(&m, &nonoshi_pieces_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetFarColor(0, 0, 0);
    rot.vx = t->frame << 9;
    rot.vy = rot.vz = 0;
    RotMatrixYXZ(&rot, &r);
    nonoshi_pieces_draw.shade = t->frame * 200;
    nonoshi_packet = nonoshi_draw_pieces(&nonoshi_pieces_draw, D_801517C0->ot, 12, nonoshi_packet, nonoshi_pieces, &w, &r);
    if (D_80062D98)
        return;
    nonoshi_pieces_step();
    if (++t->frame == 20)
        t->state = -1;
}

/* A blade flying along vel, spiralling out and in about its line, spinning; they all end when the pieces fly. */
void nonoshi_blade_task(void)
{
    NonoshiTask *t = TASK(D_8015169C);
    MATRIX w;
    VECTOR scale;
    SVECTOR off, rot;
    MATRIX m, unused; /* the game's frame has a matrix it never uses */
    NonoshiTask *n;

    off.vx = rsin(t->angle) * t->radius >> 12;
    off.vz = rcos(t->angle) * t->radius >> 12;
    rot.vx = t->spin;
    rot.vy = t->angle;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &m);
    scale.vx = scale.vy = scale.vz = t->size;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx + off.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz + off.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetFarColor(0, 0, 0);
    nonoshi_blade_draw.model = nonoshi_blade_models[t->kind];
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    nonoshi_packet = battle_draw_part(&nonoshi_blade_draw, D_801517C0->ot, 12, nonoshi_packet);
    if (D_80062D98)
        return;
    if (t->frame < 20) {
        t->pos.vx += t->vel.vx;
        t->pos.vy += t->vel.vy;
        t->pos.vz += t->vel.vz;
        t->size += 0xC0;
        t->radius = (unsigned)(rsin(t->frame * 60) * 125) >> 9;
        t->spin += 0xBE;
    }
    if (t->frame >= 20 && t->frame <= 40)
        t->radius -= 30;
    if (t->frame == 40 && t->kind == 4) {
        n = TASK(battle_task_start(nonoshi_pieces_task));
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        nonoshi_pieces_flying = 1;
        n->pos.vy += 200;
    }
    if (nonoshi_pieces_flying == 1)
        t->state = -1;
    t->angle += 0x100;
    t->frame++;
}

/* A target's run, 80 frames: a blade every 3 for 15, the burst and the hit at 50, splashes 41-47. */
void nonoshi_target_task(void)
{
    NonoshiShot *t = (NonoshiShot *)&D_80162978[D_8015169C];
    NonoshiTask *n;
    SVECTOR unused; /* the game's frame has 8 bytes it never uses */
    short i;

    if (D_80062D98)
        return;
    if (t->frame < 15 && t->frame % 3 == 0) {
        n = TASK(battle_task_start(nonoshi_blade_task));
        n->pos.vx = t->from.vx;
        n->pos.vy = t->from.vy;
        n->pos.vz = t->from.vz;
        n->vel.vx = (t->to.vx - t->from.vx) / 20;
        n->vel.vy = (t->to.vy - t->from.vy) / 20;
        n->vel.vz = (t->to.vz - t->from.vz) / 20;
        n->angle = 0;
        n->radius = 0;
        n->spin = 0;
        n->size = 0x400;
        n->kind = t->frame / 3;
        n = (NonoshiTask *)&D_801621F0[battle_task60_start(nonoshi_smoke_task)];
        n->pos.vx = t->from.vx + rand() % 400 - 200;
        n->pos.vy = t->from.vy + rand() % 400 - 200;
        n->pos.vz = t->from.vz + rand() % 400 - 200;
    }
    if (t->frame == 50) {
        n = TASK(battle_task_start(nonoshi_burst_task));
        n->pos.vx = t->to.vx;
        n->pos.vy = t->to.vy;
        n->pos.vz = t->to.vz;
    }
    if (t->frame == 50)
        battle_queue_target_hit(t->target);
    if (t->frame >= 41 && t->frame < 48) {
        for (i = 0; i < 2; i++) {
            n = (NonoshiTask *)&D_801621F0[battle_task60_start(nonoshi_splash_task)];
            battle_bone_position(t->target, D_801518E4[D_800FA6D4].bone[0], &n->pos);
            n->pos.vx += rand() % 1000 - 500;
            n->pos.vy += rand() % 1000 - 500;
            n->pos.vz += rand() % 1000 - 500;
        }
    }
    if (++t->frame == 80)
        t->state = -1;
}

void nonoshi_target(int target, int attacker)
{
    NonoshiShot *t = (NonoshiShot *)&D_80162978[battle_task_start(nonoshi_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[8], &t->from);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    t->target = target;
}

void nonoshi_begin(int targets, int attacker)
{
    battle_task_start(nonoshi_flip_task);
    battle_queue_tim(nonoshi_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, nonoshi_target);
    battle_play_effect_at_actor(0x121, attacker, 0x40);
    nonoshi_pieces_start();
}
