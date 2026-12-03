/* MAGIC/SEKIKA.BIN: 0x801B0000-0x801B29BC (a table of the shimmer's two flipbooks, then the code), then its texture,
 * models, flipbooks and draw records to 0x801CD86C, and past them its packet buffers and the block's 128 pieces. On
 * each target (4 frames apart, effect 0x62 at the attacker): four slabs rise from the attacker's bone 9 toward the
 * target, rocking and fading in and out, two of them shedding shimmers; puffs burst round the target over frames
 * 45-56 with a ring (effect 0x188); at 55 a stone block forms on the target with mist rising round it (effect 0x13C),
 * from its frame 30 it breaks, 24 sparks fly and its pieces fall and bounce; the hit at 85 (effect 0x189). The fog
 * goes black. The two renderers are REITO.BIN's (parked there too). Needs MASPSXFLAGS=--expand-div. */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    void *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* Every task here. A target's: pos the attacker's bone 9, vel the target's hit bone. A slab: vel.vy its turn, scale
 * its height, dist its reach, kind which (the even ones shed shimmers). A wisp of mist circling pos at dist
 * by angle; a puff (kind its flipbook) or spark moving by vel; a shimmer (kind which of its two flipbooks). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short scale;
    short angle;
    short dist;
    short kind;
    short target;
} SekikaTask;

MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *RotMatrixX(long r, MATRIX *m);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
void RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
int SquareRoot0(int a);
int ratan2(int y, int x);
int rsin(int a);
int rcos(int a);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(int id, int actor, int pan); /* the game passes ints */
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_ease_start(int to, int n);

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

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the fog's colour */

extern unsigned char sekika_texture[]; /* the texture */
extern unsigned char sekika_slab_model1[], sekika_slab_model0[]; /* the slabs' two models */
extern int sekika_shimmer1[], sekika_shimmer2[]; /* the shimmer's two flipbooks: the frame count at +4 */
extern int sekika_mist_frames; /* the mist's and the sparks' frames, in their flipbook */
extern BattleSpriteSet sekika_shimmer; /* the shimmer */
extern BattleSpriteSet sekika_puff; /* a puff */
extern int *sekika_puff_books[3]; /* its flipbooks: the frame count at +4 */
extern BattleSpriteSet sekika_mist; /* the mist */
extern BattleSpriteSet sekika_spark; /* a spark */
extern BattleDraw sekika_ring_draw; /* the ring */
extern SVECTOR sekika_ring_rot; /* its turn */
extern SVECTOR sekika_block_rot; /* the block's turn */
extern VECTOR sekika_block_scale; /* its scale */
extern BattleDraw sekika_block_draw; /* the block */
extern void *sekika_block_models[8]; /* its models as it forms */
extern short sekika_slab_fade; /* the slabs' fade */
extern BattleDraw sekika_slab_draw; /* a slab */
extern SVECTOR sekika_aim_dir; /* from the attacker to the last target */
extern MATRIX sekika_aim; /* turned that way */
extern unsigned char sekika_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *sekika_packet; /* the next free packet */
extern SVECTOR sekika_pieces[0x80]; /* the block's pieces' offsets */
extern SVECTOR sekika_piece_steps[0x80]; /* their steps */

void sekika_begin(int targets, int attacker);

void sekika_start(int targets, int attacker)
{
    sekika_begin(targets, attacker);
}

unsigned int *sekika_draw_pieces(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p, SVECTOR *offs, MATRIX *m,
                            MATRIX *r);

/* What the piece renderer keeps in the scratchpad. */
typedef struct {
    SVECTOR corner[3]; /* the triangle's corners less its middle */
    SVECTOR middle;
    MATRIX m; /* the piece's matrix */
} SekikaPieceScratch;
#define PIECE ((SekikaPieceScratch *)0x1F800300)

#ifdef NON_MATCHING
/* Compiled C with libgte's inline macros (splat calls it hand-written for its cfc2), 650 instructions: this C does the
 * same work and was not tried against the macros' register moves. */
/* Draws a part's textured triangles, then (skipping the textured quads' count, so there must be none) its gouraud
 * ones, each as a piece: its corners about its middle, placed at the middle plus the piece's next offset by r, which
 * m then places. The textured ones are grey by d->shade unless flags 0x80. */
unsigned int *sekika_draw_pieces(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p, SVECTOR *offs, MATRIX *m,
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
INCLUDE_ASM("asm/magic/sekika/nonmatchings/sekika", sekika_draw_pieces);
#endif

#ifdef NON_MATCHING
/* Compiled C with libgte's inline macros (splat calls it hand-written for its cfc2), 452 instructions: this C does the
 * same work and was not tried against the macros' register moves. */
/* battle_draw_part's older copy: the four lists with no mirroring, fog or off-screen test; textured polygons grey 0x80
 * unless flags 0x80, triangles facing away (or edge on) dropped, quads and gouraud ones only when facing away. */
unsigned int *sekika_draw_part(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p)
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
INCLUDE_ASM("asm/magic/sekika/nonmatchings/sekika", sekika_draw_part);
#endif

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void sekika_flip_task(void)
{
    SekikaTask *t = (SekikaTask *)&D_80162978[D_8015169C];

    sekika_packet = sekika_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A shimmer: through its first flipbook, then its second. */
void sekika_shimmer_task(void)
{
    int *sets[2] = {sekika_shimmer1, sekika_shimmer2};
    SekikaTask *t = (SekikaTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2400, 0);
    sekika_shimmer.data = sets[t->kind];
    sekika_shimmer.frame = t->frame;
    sekika_packet = battle_draw_sprite_set(&sekika_shimmer, D_801517C0->ot, 12, sekika_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= sets[t->kind][1]) {
        if (!t->kind) {
            t->kind = 1;
            t->frame = 0;
        } else {
            t->state = -1;
        }
    }
}

/* A puff round the target, drifting by vel through its flipbook. */
void sekika_puff_task(void)
{
    SekikaTask *t = (SekikaTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x1800, 0);
    sekika_puff.frame = t->frame;
    sekika_puff.data = sekika_puff_books[t->kind];
    sekika_packet = battle_draw_sprite_set(&sekika_puff, D_801517C0->ot, 12, sekika_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    if (++t->frame == sekika_puff_books[t->kind][1])
        t->state = -1;
}

/* A wisp of mist circling pos at dist, rising, through its flipbook. */
void sekika_mist_task(void)
{
    SekikaTask *t = (SekikaTask *)&D_80162978[D_8015169C];
    SVECTOR p;

    p.vx = t->pos.vx + (rcos(t->angle) * t->dist >> 12);
    p.vz = t->pos.vz + (rsin(t->angle) * t->dist >> 12);
    p.vy = t->pos.vy;
    battle_place_scaled(&p, 0x2000, 0);
    sekika_mist.frame = t->frame;
    sekika_packet = battle_draw_sprite_set(&sekika_mist, D_801517C0->ot, 12, sekika_packet);
    if (D_80062D98)
        return;
    t->pos.vy -= 50;
    t->angle += 0x100;
    if (++t->frame == sekika_mist_frames)
        t->state = -1;
}

/* A spark off the breaking block, falling, through its flipbook. */
void sekika_spark_task(void)
{
    SekikaTask *t = (SekikaTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x3000, 0);
    sekika_spark.frame = t->frame;
    sekika_packet = battle_draw_sprite_set(&sekika_spark, D_801517C0->ot, 12, sekika_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    t->vel.vy += 20;
    if (++t->frame == sekika_mist_frames)
        t->state = -1;
}

/* A ring growing at a target for 15 frames, brightening. */
void sekika_ring_task(void)
{
    SekikaTask *t = (SekikaTask *)&D_80162978[D_8015169C];
    MATRIX m, r;
    long flag;
    short i;
    int shade;

    for (i = 0; i < 3; i++)
        m.m[0][i] = m.m[1][i] = m.m[2][i] = 0;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&t->pos, (VECTOR *)m.t, &flag);
    m.m[0][0] = m.m[1][1] = m.m[2][2] = t->frame * 600 + 0x800;
    RotMatrixYXZ(&sekika_ring_rot, &r);
    MulMatrix(&m, &r);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    shade = t->frame << 8;
    sekika_ring_draw.shade = shade;
    sekika_packet = battle_draw_part(&sekika_ring_draw, D_801517C0->ot, 12, sekika_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 15)
        t->state = -1;
}

/* The mist round the block: three wisps a frame, their reach pulsing, rising; 15 frames. */
void sekika_mists_task(void)
{
    SekikaTask *t = (SekikaTask *)&D_80162978[D_8015169C];
    SekikaTask *n;
    short i;

    if (D_80062D98)
        return;
    t->pos.vy += 190;
    for (i = 0; i < 3; i++) {
        n = (SekikaTask *)&D_80162978[battle_task_start(sekika_mist_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        n->angle = rand() % 4096;
        n->dist = (rsin(t->frame << 7) * 800 + 400) >> 12;
    }
    if (++t->frame == 15)
        t->state = -1;
}

/* Clears the block's pieces' offsets and gives each a step: outward up to 180 at a random angle, up 100-199. */
void sekika_pieces_init(void)
{
    short i, a, d;

    for (i = 0; i < 0x80; i++) {
        d = rand() % 180;
        a = rand() % 4096;
        sekika_pieces[i].vx = sekika_pieces[i].vy = sekika_pieces[i].vz = 0;
        sekika_piece_steps[i].vx = rcos(a) * d >> 12;
        sekika_piece_steps[i].vz = rsin(a) * d >> 12;
        sekika_piece_steps[i].vy = -rand() % 100 - 100;
    }
}

/* Moves the pieces a frame, falling and bouncing off the ground. */
void sekika_pieces_step(void)
{
    short i;

    for (i = 0; i < 0x80; i++) {
        sekika_pieces[i].vx += sekika_piece_steps[i].vx;
        sekika_pieces[i].vy += sekika_piece_steps[i].vy;
        sekika_pieces[i].vz += sekika_piece_steps[i].vz;
        sekika_piece_steps[i].vy += 20;
        if (sekika_pieces[i].vy > 0) {
            sekika_pieces[i].vy = 0;
            sekika_piece_steps[i].vy = -sekika_piece_steps[i].vy;
        }
    }
}

/* The block: forms through 8 models over 16 frames; at 30 it breaks, 24 sparks flying, its pieces tumbling away and
 * fading; 45 frames. */
void sekika_block_task(void)
{
    SekikaTask *t = (SekikaTask *)&D_80162978[D_8015169C];
    SekikaTask *n;
    MATRIX m, r;
    void **models;
    short i, a, d;

    RotMatrixYXZ(&sekika_block_rot, &m);
    ScaleMatrix(&m, &sekika_block_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m);
    if (t->frame < 30) {
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        models = sekika_block_models;
        sekika_block_draw.model = *(t->frame < 16 ? &models[t->frame >> 1] : &models[7]);
        sekika_packet = battle_draw_part(&sekika_block_draw, D_801517C0->ot, 12, sekika_packet);
    } else {
        sekika_block_draw.shade = 0x80 - (t->frame - 30) * 8;
        RotMatrixYXZ(&sekika_block_rot, &r);
        RotMatrixX((t->frame - 30) << 8, &r);
        sekika_packet = sekika_draw_pieces(&sekika_block_draw, D_801517C0->ot, 12, sekika_packet, sekika_pieces, &m, &r);
    }
    if (D_80062D98)
        return;
    if (t->frame == 30) {
        for (i = 0; i < 24; i++) {
            n = (SekikaTask *)&D_80162978[battle_task_start(sekika_spark_task)];
            n->pos.vx = t->pos.vx;
            n->pos.vy = t->pos.vy;
            n->pos.vz = t->pos.vz;
            a = rand() % 4096;
            d = rand() % 400;
            n->vel.vx = rcos(a) * d >> 12;
            n->vel.vz = rsin(a) * d >> 12;
            n->vel.vy = -rand() % 400;
        }
    }
    if (t->frame >= 30)
        sekika_pieces_step();
    if (++t->frame == 45)
        t->state = -1;
}

/* A slab toward the target, rocking, fading in over 8 frames and out from 25; the even ones shed a shimmer a frame at
 * their reach. 32 frames. An int function falling off its end, as the game's (started through a cast). */
int sekika_slab_task(void)
{
    SekikaTask *t = (SekikaTask *)&D_80162978[D_8015169C];
    SekikaTask *n;
    MATRIX m, unused;
    SVECTOR rot, rot2, p;
    VECTOR scale;
    long flag;
    short side, v;

    side = (t->kind >> 1) * 2 - 1;
    rot2.vx = rot.vx = rsin(t->frame << 8) / 40 * side;
    v = (rsin(t->frame << 7) >> 5) * side;
    rot.vz = 0;
    rot2.vz = 0;
    rot.vx -= 0x400;
    rot.vy = v;
    rot2.vy = v;
    RotMatrixYXZ(&rot, &m);
    MulMatrix0(&sekika_aim, &m, &m);
    scale.vy = t->scale;
    scale.vx = scale.vz = 0x3000;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    sekika_slab_draw.model = !(t->kind & 1) ? sekika_slab_model0 : sekika_slab_model1;
    sekika_slab_draw.shade = !(t->kind & 1) ? 0x1000 - sekika_slab_fade * 32 : 0x1000 - sekika_slab_fade * 24;
    sekika_packet = battle_draw_part(&sekika_slab_draw, D_801517C0->ot, 12, sekika_packet);
    if (D_80062D98)
        return;
    if (!(t->kind & 1)) {
        n = (SekikaTask *)&D_80162978[battle_task_start(sekika_shimmer_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        p.vx = 0;
        p.vy = 0;
        p.vz = t->dist;
        RotMatrixYXZ(&rot2, &m);
        MulMatrix0(&sekika_aim, &m, &m);
        m.t[0] = n->pos.vx;
        m.t[1] = n->pos.vy;
        m.t[2] = n->pos.vz;
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        RotTransSV(&p, &n->pos, &flag);
        n->vel.vx = 0;
        n->vel.vy = t->vel.vy;
        n->vel.vz = 0;
        n->kind = 0;
    }
    if (t->frame < 8)
        sekika_slab_fade++;
    if (t->frame >= 25)
        sekika_slab_fade--;
    if (++t->frame == 32)
        t->state = -1;
}

/* A target's: the four slabs at once, the ring at 45 and puffs over 45-56, the block and its mist at 55, the hit at
 * 85; 100 frames. */
void sekika_target_task(void)
{
    SekikaTask *t = (SekikaTask *)&D_80162978[D_8015169C];
    SekikaTask *n;
    SVECTOR v, r;
    MATRIX m;
    long flag;
    short i, a, dist;

    if (D_80062D98)
        return;
    if (!t->frame) {
        sekika_aim_dir.vx = t->vel.vx - t->pos.vx;
        sekika_aim_dir.vy = t->vel.vy - t->pos.vy;
        sekika_aim_dir.vz = t->vel.vz - t->pos.vz;
        dist = SquareRoot0(sekika_aim_dir.vx * sekika_aim_dir.vx + sekika_aim_dir.vy * sekika_aim_dir.vy +
                           sekika_aim_dir.vz * sekika_aim_dir.vz);
        for (i = 0; i < 4; i++) {
            n = (SekikaTask *)&D_80162978[battle_task_start((void (*)(void))sekika_slab_task)];
            n->pos.vx = t->pos.vx;
            n->pos.vy = t->pos.vy;
            n->pos.vz = t->pos.vz;
            n->vel.vy = ratan2(t->vel.vx - t->pos.vx, t->vel.vz - t->pos.vz);
            n->kind = i;
            n->dist = dist;
            n->scale = dist * 5376 / 2800;
        }
    }
    if (t->frame == 45) {
        n = (SekikaTask *)&D_80162978[battle_task_start(sekika_ring_task)];
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &n->pos);
        battle_play_effect_at_actor(0x188, t->target, 0);
    }
    if (t->frame >= 45 && t->frame < 57) {
        n = (SekikaTask *)&D_80162978[battle_task_start(sekika_puff_task)];
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &n->pos);
        n->pos.vx += rand() % 1200 - 600;
        n->pos.vy += rand() % 1200 - 600;
        n->pos.vz += rand() % 1200 - 600;
        n->kind = rand() % 3;
        n->scale = rand() % 3 * 2048 + 0x1000;
        a = rand() % 4096;
        v.vx = (unsigned)(rcos(a) * 15) >> 10;
        v.vy = (unsigned)(rsin(a) * 15) >> 10;
        v.vz = 0;
        r.vz = 0;
        r.vx = 0;
        r.vy = rand() % 4096;
        RotMatrixYXZ(&r, &m);
        m.t[0] = m.t[1] = m.t[2] = 0;
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        RotTransSV(&v, &n->vel, &flag);
    }
    if (t->frame == 55) {
        n = (SekikaTask *)&D_80162978[battle_task_start(sekika_block_task)];
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &n->pos);
        n = (SekikaTask *)&D_80162978[battle_task_start(sekika_mists_task)];
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &n->pos);
        n->pos.vy -= 1400;
        battle_play_effect_at_actor(0x13C, t->target, 0);
    }
    if (t->frame == 85) {
        battle_queue_target_hit(t->target);
        battle_play_effect_at_actor(0x189, t->target, 0);
    }
    if (++t->frame == 100) {
        t->state = -1;
        battle_ease_start(0, 10);
    }
}

void sekika_target(int target, int attacker)
{
    SekikaTask *t = (SekikaTask *)&D_80162978[battle_task_start(sekika_target_task)];
    SVECTOR d;

    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &t->pos);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->vel);
    t->target = target;
    d.vx = t->vel.vx - t->pos.vx;
    d.vy = t->vel.vy - t->pos.vy;
    d.vz = t->vel.vz - t->pos.vz;
    battle_look_matrix(&d, &sekika_aim);
    battle_play_effect_at_actor(0x62, attacker, 0);
}

void sekika_begin(int targets, int attacker)
{
    SVECTOR unused; /* the game's frame has room for it */

    battle_task_start(sekika_flip_task);
    battle_queue_tim(sekika_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, sekika_target);
    D_800F5B70 = D_800F5B71 = D_800F5B72 = 0;
    battle_ease_start(0x1000, 10);
    battle_play_effect_at_actor(0x62, attacker, 0x40);
    sekika_pieces_init();
}
