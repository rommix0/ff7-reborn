/* MAGIC/TO_SEKI.BIN: 0x801B0000-0x801B1ADC, then its texture, stone model, puff flipbook and packet buffers. On each
 * target (4 frames apart, effect 0x163 at the attacker): a stone flies from the attacker's bone 15 to the target's
 * bone 10 over 20 frames, spinning and arcing, with a dust puff left behind; there it shatters, its 20 pieces flying
 * apart and fading, 10 puffs burst out, and the hit (effect 0x14 at the target). The two renderers are REITO.BIN's
 * (parked there too). GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    void *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* The stone (pos moving by v for 20 frames) or a puff (pos moving by v, slowing). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v;
} ToSekiPiece;

/* A target's task: from the attacker's bone 15 to the target's bone 10. */
typedef struct {
    short state, frame;
    SVECTOR from;
    SVECTOR to;
    short pad14[4];
    short target, attacker;
} ToSekiTarget;

MATRIX *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int rsin(int a);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(int id, int actor, int pan); /* the game passes ints */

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

extern unsigned char to_seki_texture[]; /* the texture */
extern int to_seki_puff_frames;             /* the puff's frame count, in its flipbook */
extern BattleSpriteSet to_seki_puff; /* the puff */
extern BattleDraw to_seki_stone_draw;      /* the stone */
extern VECTOR to_seki_stone_scale;          /* its scale */
extern SVECTOR to_seki_stone_spin;         /* its spin */
extern SVECTOR to_seki_pieces_tumble;         /* its pieces' tumble */
extern SVECTOR to_seki_pieces[20];     /* its pieces' offsets */
extern SVECTOR to_seki_piece_steps[20];     /* their steps */
extern unsigned char to_seki_packets[2][0x4000]; /* the packets of this frame and the last */
extern void *to_seki_packet;           /* the next free packet */

void to_seki_begin(int targets, int attacker);

void to_seki_start(int targets, int attacker)
{
    to_seki_begin(targets, attacker);
}

unsigned int *to_seki_draw_pieces(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p, SVECTOR *offs, MATRIX *m,
                            MATRIX *r);

/* What the piece renderer keeps in the scratchpad. */
typedef struct {
    SVECTOR corner[3]; /* the triangle's corners less its middle */
    SVECTOR middle;
    MATRIX m; /* the piece's matrix */
} ToSekiPieceScratch;
#define PIECE ((ToSekiPieceScratch *)0x1F800300)

#ifdef NON_MATCHING
/* Compiled C with libgte's inline macros (splat calls it hand-written for its cfc2), 650 instructions: this C does the
 * same work and was not tried against the macros' register moves. */
/* Draws a part's textured triangles, then (skipping the textured quads' count, so there must be none) its gouraud
 * ones, each as a piece: its corners about its middle, placed at the middle plus the piece's next offset by r, which
 * m then places. The textured ones are grey by d->shade unless flags 0x80. */
unsigned int *to_seki_draw_pieces(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p, SVECTOR *offs, MATRIX *m,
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
INCLUDE_ASM("asm/magic/to_seki/nonmatchings/to_seki", to_seki_draw_pieces);
#endif

#ifdef NON_MATCHING
/* Compiled C with libgte's inline macros (splat calls it hand-written for its cfc2), 452 instructions: this C does the
 * same work and was not tried against the macros' register moves. */
/* battle_draw_part's older copy: the four lists with no mirroring, fog or off-screen test; textured polygons grey 0x80
 * unless flags 0x80, triangles facing away (or edge on) dropped, quads and gouraud ones only when facing away. */
unsigned int *to_seki_draw_part(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p)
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
INCLUDE_ASM("asm/magic/to_seki/nonmatchings/to_seki", to_seki_draw_part);
#endif

/* Clears the stone's pieces' offsets and gives each a step of 600 in a random direction. */
void to_seki_pieces_init(void)
{
    MATRIX m;
    SVECTOR r, v;
    short i;

    for (i = 0; i < 20; i++) {
        to_seki_pieces[i].vx = to_seki_pieces[i].vy = to_seki_pieces[i].vz = 0;
        v.vx = 0;
        v.vy = 0;
        v.vz = 600;
        r.vx = rand();
        r.vy = rand();
        r.vz = 0;
        RotMatrixYXZ(&r, &m);
        ApplyMatrixSV(&m, &v, &to_seki_piece_steps[i]);
    }
}

/* Moves the pieces a frame. */
void to_seki_pieces_step(void)
{
    short i;

    for (i = 0; i < 20; i++) {
        to_seki_pieces[i].vx += to_seki_piece_steps[i].vx;
        to_seki_pieces[i].vy += to_seki_piece_steps[i].vy;
        to_seki_pieces[i].vz += to_seki_piece_steps[i].vz;
    }
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void to_seki_flip_task(void)
{
    ToSekiPiece *t = (ToSekiPiece *)&D_80162978[D_8015169C];

    to_seki_packet = to_seki_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A puff plays its flipbook once, drifting and slowing. */
void to_seki_puff_task(void)
{
    ToSekiPiece *t = (ToSekiPiece *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2000, 0);
    to_seki_puff.frame = t->frame;
    to_seki_packet = battle_draw_sprite_set(&to_seki_puff, D_801517C0->ot, 12, to_seki_packet);
    if (D_80062D98)
        return;
    t->v.vx = t->v.vx * 192 / 256;
    t->v.vy = t->v.vy * 192 / 256;
    t->v.vz = t->v.vz * 192 / 256;
    t->pos.vx += t->v.vx;
    t->pos.vy += t->v.vy;
    t->pos.vz += t->v.vz;
    if (++t->frame == to_seki_puff_frames)
        t->state = -1;
}

/* The stone: 20 frames flying in an arc, spinning; then 8 frames its pieces fly apart, fading. */
void to_seki_stone_task(void)
{
    ToSekiPiece *t = (ToSekiPiece *)&D_80162978[D_8015169C];
    MATRIX m, r, out;
    short i;

    if (t->frame < 20) {
        to_seki_stone_spin.vx = -t->frame * 128;
        RotMatrixYXZ(&to_seki_stone_spin, &m);
        ScaleMatrix(&m, &to_seki_stone_scale);
        m.t[0] = t->pos.vx;
        m.t[1] = t->pos.vy - (rsin(t->frame * 102) * 2000 >> 12);
        m.t[2] = t->pos.vz;
        CompMatrix(&D_800FA63C.m, &m, &out);
        SetRotMatrix(&out);
        SetTransMatrix(&out);
        to_seki_packet = battle_draw_part(&to_seki_stone_draw, D_801517C0->ot, 12, to_seki_packet);
    } else {
        i = t->frame - 20;
        to_seki_stone_draw.flags = 8;
        to_seki_stone_draw.shade = 0x80 - i * 16;
        RotMatrixYXZ(&to_seki_stone_spin, &m);
        ScaleMatrix(&m, &to_seki_stone_scale);
        m.t[0] = t->pos.vx;
        m.t[1] = t->pos.vy;
        m.t[2] = t->pos.vz;
        CompMatrix(&D_800FA63C.m, &m, &out);
        to_seki_pieces_tumble.vx = i * 256;
        RotMatrixYXZ(&to_seki_pieces_tumble, &r);
        to_seki_packet = to_seki_draw_pieces(&to_seki_stone_draw, D_801517C0->ot, 12, to_seki_packet, to_seki_pieces, &out, &r);
    }
    if (D_80062D98)
        return;
    if (t->frame < 20) {
        t->pos.vx += t->v.vx;
        t->pos.vy += t->v.vy;
        t->pos.vz += t->v.vz;
    } else
        to_seki_pieces_step();
    if (++t->frame == 28)
        t->state = -1;
}

void to_seki_target_task(void)
{
    BattleTask *tasks = D_80162978;
    ToSekiTarget *t = (ToSekiTarget *)&tasks[D_8015169C];
    ToSekiPiece *p;
    SVECTOR v, r;
    MATRIX m;
    short i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        p = (ToSekiPiece *)&tasks[battle_task_start(to_seki_stone_task)];
        p->pos.vx = t->from.vx;
        p->pos.vy = t->from.vy;
        p->pos.vz = t->from.vz;
        p->v.vx = (t->to.vx - t->from.vx) / 20;
        p->v.vy = (t->to.vy - t->from.vy) / 20;
        p->v.vz = (t->to.vz - t->from.vz) / 20;
        p = (ToSekiPiece *)&tasks[battle_task_start(to_seki_puff_task)];
        p->pos.vx = t->from.vx;
        p->pos.vy = t->from.vy;
        p->pos.vz = t->from.vz;
        p->v.vx = 0;
        p->v.vy = -80;
        p->v.vz = 0;
    }
    if (t->frame == 20) {
        for (i = 0; i < 10; i++) {
            p = (ToSekiPiece *)&D_80162978[battle_task_start(to_seki_puff_task)];
            p->pos.vx = t->to.vx;
            p->pos.vy = t->to.vy;
            p->pos.vz = t->to.vz;
            v.vx = 0;
            v.vy = 0;
            v.vz = 400;
            r.vx = rand();
            r.vy = rand();
            r.vz = 0;
            RotMatrixYXZ(&r, &m);
            ApplyMatrixSV(&m, &v, &p->v);
        }
        battle_queue_target_hit(t->target);
        battle_play_effect_at_actor(0x14, t->target, 0);
    }
    if (++t->frame == 30)
        t->state = -1;
}

void to_seki_target(int target, int attacker)
{
    ToSekiTarget *t = (ToSekiTarget *)&D_80162978[battle_task_start(to_seki_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[15], &t->from);
    battle_bone_position(target, D_801518E4[target].bone[10], &t->to);
    t->attacker = attacker;
    t->target = target;
}

void to_seki_begin(int targets, int attacker)
{
    battle_task_start(to_seki_flip_task);
    battle_queue_tim(to_seki_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, to_seki_target);
    battle_play_effect_at_actor(0x163, attacker, 0);
    to_seki_pieces_init();
}
