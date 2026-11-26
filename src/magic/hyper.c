/* MAGIC/HYPER.BIN: 0x801B0000-0x801B25E8, then its texture, models, flipbooks and draw records to 0x801D4780, its
 * packet buffers (zeros in the file) and state to 0x801ED2A0. The attacker's bone 0 is tracked each frame: sound 0x30
 * at frame 28, a streak at its bone 7 turned along its move at 54 (sound 0xD4); at 60, on the ground under bone 0: a
 * flash and a flipbook, eight swirls fanning out, a ring of rubble rising (sound 0x98) that breaks into 176 falling
 * pieces, more flashes and sparks thrown up to 79; the targets are hit at 80 (sound 0xFA), the effect ends at 100.
 * Two renderers are FROG.BIN's. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's: a flipbook of sprites, battle_draw_sprite_set draws its frame. */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned int rgbc;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

/* Every task of the file sees its slot this way. A swirl's vel is its turn, spun about y by spin a frame, and it
 * rocks about x by kind (+-1); a flash's kind is its model. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short spin;
    short pad16;
    short scale; /* a swirl's height */
    short kind;
    short pad1C;
    short attacker;
} HyperTask;

/* A model's part: its size, then its vertices. */
typedef struct {
    int size;
    SVECTOR v[0];
} HyperMesh;

MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *RotMatrixX(long r, MATRIX *m);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
int rsin(int a);
int rcos(int a);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);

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

extern unsigned char hyper_texture[]; /* the texture (a TIM) */
extern HyperMesh hyper_rubble_model, hyper_rubble_part1, hyper_rubble_part2; /* the rubble ring's models; the last two move */
extern SVECTOR hyper_part1_from[0x72], hyper_part1_to[0x72]; /* the first moving part's vertices as it rises, and at the top */
extern SVECTOR hyper_part2_from[0x72], hyper_part2_to[0x72]; /* the second's */
extern int hyper_spark_frames; /* a spark's frames */
extern int hyper_flipbook_frames; /* the flipbook's frames */
extern unsigned char hyper_sections[]; /* the models' sections, handed back to BATTLE.X */
extern BattleSpriteSet hyper_sprites[2]; /* the flipbook at the landing, a spark */
extern SVECTOR hyper_flash_rot; /* a flash's turn */
extern BattleDraw hyper_flash_draw; /* a flash */
extern void *hyper_flash_models[2]; /* its models */
extern BattleDraw hyper_swirl_draw; /* a swirl */
extern VECTOR hyper_swirl_scale; /* its scale */
extern BattleDraw hyper_pieces_draw; /* the pieces */
extern VECTOR hyper_pieces_scale; /* their scale */
extern SVECTOR hyper_pieces_rot; /* their turn */
extern VECTOR hyper_rubble_scale; /* the rubble ring's scale */
extern SVECTOR hyper_rubble_rot; /* its turn */
extern BattleDraw hyper_rubble_draw; /* the rubble ring */
extern VECTOR hyper_streak_scale; /* the streak's scale */
extern SVECTOR hyper_streak_rot; /* its turn */
extern BattleDraw hyper_streak_draw; /* the streak */
extern short hyper_flash_heights[3]; /* the later flashes' heights */
extern unsigned char hyper_packets[2][0xC000]; /* the packets of this frame and the last */
extern unsigned int *hyper_packet; /* the next free packet */
extern short hyper_targets; /* the targets, a bit each */
extern SVECTOR hyper_middle; /* their middle */
extern SVECTOR hyper_last; /* the attacker's bone 0 last frame */
extern SVECTOR hyper_move; /* its move since */
extern SVECTOR hyper_pieces[176]; /* the pieces, */
extern SVECTOR hyper_piece_steps[176]; /* and their steps */

void hyper_begin(int targets, int attacker);

void *hyper_start(int targets, int attacker)
{
    hyper_begin(targets, attacker);
    return hyper_sections;
}

/* What the piece renderer keeps in the scratchpad. */
typedef struct {
    SVECTOR corner[3]; /* the triangle's corners less its middle */
    SVECTOR middle;
    MATRIX m; /* the piece's matrix */
} HyperPieceScratch;
#define PIECE ((HyperPieceScratch *)0x1F800300)

#ifdef NON_MATCHING
/* Compiled C with libgte's inline macros (splat calls it hand-written for its cfc2), 650 instructions, FROG.BIN's
 * frog_draw_pieces: this C (frog.c's) does the same work, not tried against the macros' register moves. */
/* Draws a part's textured triangles, then (skipping the textured quads' count, so there must be none) its gouraud
 * ones, each as a piece: its corners about its middle, placed at the middle plus the piece's next offset by r, which
 * m then places. The textured ones are grey by d->shade unless flags 0x80. */
unsigned int *hyper_draw_pieces(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p, SVECTOR *offs, MATRIX *m,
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
INCLUDE_ASM("asm/magic/hyper/nonmatchings/hyper", hyper_draw_pieces);
#endif

#ifdef NON_MATCHING
/* Compiled C with libgte's inline macros (splat calls it hand-written for its cfc2), 452 instructions, FROG.BIN's
 * frog_draw_part, nothing here calls it: this C (frog.c's) does the same work, not tried against the macros' register
 * moves. */
/* battle_draw_part's older copy: the four lists with no mirroring, fog or off-screen test; textured polygons grey 0x80
 * unless flags 0x80, triangles facing away (or edge on) dropped, quads and gouraud ones only when facing away. */
unsigned int *hyper_draw_part(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p)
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
INCLUDE_ASM("asm/magic/hyper/nonmatchings/hyper", hyper_draw_part);
#endif

/* Scatters the pieces: all at the middle, each stepping out up to 200 at random, up 100 to 199. */
void hyper_pieces_start(void)
{
    short i, r, a;

    for (i = 0; i < 176; i++) {
        r = rand() % 200;
        a = rand() % 4096;
        hyper_pieces[i].vx = hyper_pieces[i].vy = hyper_pieces[i].vz = 0;
        hyper_piece_steps[i].vx = rcos(a) * r >> 12;
        hyper_piece_steps[i].vz = rsin(a) * r >> 12;
        hyper_piece_steps[i].vy = -rand() % 100 - 100;
    }
}

/* Moves the pieces a step, falling and bouncing off the ground. */
void hyper_pieces_step(void)
{
    short i;

    for (i = 0; i < 176; i++) {
        hyper_pieces[i].vx += hyper_piece_steps[i].vx;
        hyper_pieces[i].vy += hyper_piece_steps[i].vy;
        hyper_pieces[i].vz += hyper_piece_steps[i].vz;
        hyper_piece_steps[i].vy += 20;
        if (hyper_pieces[i].vy > 0) {
            hyper_pieces[i].vy = 0;
            hyper_piece_steps[i].vy = -hyper_piece_steps[i].vy;
        }
    }
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void hyper_flip_task(void)
{
    HyperTask *t = (HyperTask *)&D_80162978[D_8015169C];

    hyper_packet = (unsigned int *)hyper_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* The flipbook at the landing, at pos. */
void hyper_flipbook_task(void)
{
    HyperTask *t = (HyperTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2000, 0);
    hyper_sprites[0].frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&hyper_sprites[0], D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame == hyper_flipbook_frames)
        t->state = -1;
}

/* A spark thrown up from the landing, drifting by vel. */
void hyper_spark_task(void)
{
    HyperTask *t = (HyperTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2000, 0);
    hyper_sprites[1].frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&hyper_sprites[1], D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    if (++t->frame == hyper_spark_frames)
        t->state = -1;
}

/* A flash at the landing, growing and fading, 20 frames. */
void hyper_flash_task(void)
{
    HyperTask *t = (HyperTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    VECTOR scale;

    RotMatrix(&hyper_flash_rot, &m);
    scale.vx = scale.vy = scale.vz = t->frame * 1200;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    hyper_flash_draw.shade = t->frame * 200;
    hyper_flash_draw.model = hyper_flash_models[t->kind];
    hyper_packet = battle_draw_part(&hyper_flash_draw, D_801517C0->ot, 12, hyper_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 20)
        t->state = -1;
}

/* A swirl at the landing: spinning about y, rocking, rising for 20 frames, then fading, 40 frames. */
void hyper_swirl_task(void)
{
    HyperTask *t = (HyperTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    SVECTOR rot;

    hyper_swirl_draw.shade = t->frame < 20 ? 0 : (t->frame - 20) * 200;
    rot.vx = t->vel.vx + (rsin(t->frame << 9) * 64 >> 12) * t->kind;
    rot.vy = t->vel.vy;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &m);
    hyper_swirl_scale.vy = t->scale;
    ScaleMatrix(&m, &hyper_swirl_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    hyper_packet = battle_draw_part(&hyper_swirl_draw, D_801517C0->ot, 12, hyper_packet);
    if (D_80062D98)
        return;
    if (t->frame < 20)
        t->scale += 120;
    t->vel.vy += t->spin;
    if (++t->frame == 40)
        t->state = -1;
}

/* The rubble ring broken: its pieces tumbling and falling, fading, 20 frames. */
void hyper_broken_task(void)
{
    HyperTask *t = (HyperTask *)&D_80162978[D_8015169C];
    MATRIX m, r, w;

    RotMatrixYXZ(&hyper_pieces_rot, &m);
    ScaleMatrix(&m, &hyper_pieces_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    RotMatrixYXZ(&hyper_pieces_rot, &r);
    RotMatrixX(t->frame << 8, &r);
    SetFarColor(0, 0, 0);
    hyper_pieces_draw.shade = 0x80 - t->frame * 6;
    hyper_packet = hyper_draw_pieces(&hyper_pieces_draw, D_801517C0->ot, 12, hyper_packet, hyper_pieces, &w, &r);
    if (D_80062D98)
        return;
    hyper_pieces_step();
    if (++t->frame == 20)
        t->state = -1;
}

/* The rubble ring rising at the landing, its two moving parts going from their first shape to their last, 20 frames;
 * then it breaks (sound 0x98). */
void hyper_rubble_task(void)
{
    HyperTask *t = (HyperTask *)&D_80162978[D_8015169C];
    HyperTask *n;
    MATRIX m, spare, w; /* spare unused: the game's frame has room for it */
    SVECTOR *from, *to, *dst, *a, *b, *d;
    short i, f;

    RotMatrixYXZ(&hyper_rubble_rot, &m);
    hyper_rubble_scale.vx = hyper_rubble_scale.vy = hyper_rubble_scale.vz = t->frame * 200 + 0x2000;
    ScaleMatrix(&m, &hyper_rubble_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    hyper_rubble_draw.model = &hyper_rubble_part1;
    hyper_packet = battle_draw_part(&hyper_rubble_draw, D_801517C0->ot, 12, hyper_packet);
    hyper_rubble_draw.model = &hyper_rubble_part2;
    hyper_packet = battle_draw_part(&hyper_rubble_draw, D_801517C0->ot, 12, hyper_packet);
    hyper_rubble_draw.model = &hyper_rubble_model;
    hyper_packet = battle_draw_part(&hyper_rubble_draw, D_801517C0->ot, 12, hyper_packet);
    if (D_80062D98)
        return;
    f = t->frame;
    from = hyper_part1_from;
    to = hyper_part1_to;
    dst = hyper_rubble_part1.v;
    for (i = 0; i < 0x72; i++) {
        a = &from[i];
        b = &to[i];
        d = &dst[i];
        d->vx = a->vx + (b->vx - a->vx) * f / 20;
        d->vy = a->vy + (b->vy - a->vy) * f / 20;
        d->vz = a->vz + (b->vz - a->vz) * f / 20;
    }
    from = hyper_part2_from;
    to = hyper_part2_to;
    dst = hyper_rubble_part2.v;
    for (i = 0; i < 0x72; i++) {
        a = &from[i];
        b = &to[i];
        d = &dst[i];
        d->vx = a->vx + (b->vx - a->vx) * f / 20;
        d->vy = a->vy + (b->vy - a->vy) * f / 20;
        d->vz = a->vz + (b->vz - a->vz) * f / 20;
    }
    if (++t->frame == 20) {
        n = (HyperTask *)&D_80162978[battle_task_start(hyper_broken_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        battle_play_effect_at_actor(0x98, t->attacker, 0);
        t->state = -1;
    }
}

/* The streak at the attacker's bone 7, turned along its move this frame, 6 frames. */
void hyper_streak_task(void)
{
    HyperTask *t = (HyperTask *)&D_80162978[D_8015169C];
    MATRIX m, w, look;
    SVECTOR spare; /* unused: the game's frame has room for it */

    battle_bone_position(t->attacker, D_801518E4[t->attacker].bone[7], &t->pos);
    battle_look_matrix(&hyper_move, &look);
    RotMatrixYXZ(&hyper_streak_rot, &m);
    MulMatrix0(&look, &m, &m);
    ScaleMatrix(&m, &hyper_streak_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    hyper_packet = battle_draw_part(&hyper_streak_draw, D_801517C0->ot, 12, hyper_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 6)
        t->state = -1;
}

/* The attacker's run, 100 frames: its move tracked each frame; sound 0x30 at 28, the streak at 54; the landing at 60
 * on its bone 0's ground spot; three more flashes there to 65, sparks to 79; the targets hit at 80. */
void hyper_main_task(void)
{
    HyperTask *t = (HyperTask *)&D_80162978[D_8015169C];
    HyperTask *n;
    SVECTOR spare1, p, spare2; /* the spares unused: the game's frame has room for them */
    short i, a;

    if (D_80062D98)
        return;
    battle_bone_position(t->attacker, D_801518E4[t->attacker].bone[0], &p);
    hyper_move.vx = p.vx - hyper_last.vx;
    hyper_move.vy = p.vy - hyper_last.vy;
    hyper_move.vz = p.vz - hyper_last.vz;
    hyper_last.vx = p.vx;
    hyper_last.vy = p.vy;
    hyper_last.vz = p.vz;
    if (t->frame == 28)
        battle_play_effect_at_actor(0x30, t->attacker, 0);
    if (t->frame == 54) {
        n = (HyperTask *)&D_80162978[battle_task_start(hyper_streak_task)];
        n->attacker = t->attacker;
        battle_play_effect_at_actor(0xD4, t->attacker, 0);
    }
    if (t->frame == 60) {
        battle_bone_position(t->attacker, D_801518E4[t->attacker].bone[0], &t->pos);
        t->pos.vy = 0;
        n = (HyperTask *)&D_80162978[battle_task_start(hyper_flash_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        n->kind = 0;
        n = (HyperTask *)&D_80162978[battle_task_start(hyper_flipbook_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        for (i = 0; i < 8; i++) {
            n = (HyperTask *)&D_80162978[battle_task_start(hyper_swirl_task)];
            n->pos.vx = t->pos.vx;
            n->pos.vy = t->pos.vy;
            n->pos.vz = t->pos.vz;
            n->vel.vx = (i / 4 << 8) + 0x200;
            n->vel.vy = i * 1024;
            n->spin = 0x100;
            n->scale = 1000;
            n->kind = i / 4 * 2 - 1;
        }
        n = (HyperTask *)&D_80162978[battle_task_start(hyper_rubble_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        battle_play_effect_at_actor(0x98, t->attacker, 0);
    }
    if (t->frame >= 60 && t->frame < 66 && !(t->frame % 2)) {
        n = (HyperTask *)&D_80162978[battle_task_start(hyper_flash_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        n->pos.vy += hyper_flash_heights[(t->frame - 60) / 2];
        n->kind = 1;
    }
    if (t->frame >= 60 && t->frame < 80) {
        for (i = 0; i < 3; i++) {
            a = rand() % 4096;
            n = (HyperTask *)&D_80162978[battle_task_start(hyper_spark_task)];
            n->pos.vx = t->pos.vx;
            n->pos.vy = t->pos.vy;
            n->pos.vz = t->pos.vz;
            n->vel.vx = (unsigned int)(rsin(a) * 75) >> 10;
            n->vel.vz = (unsigned int)(rcos(a) * 75) >> 10;
            n->vel.vy = -rand() % 100;
        }
    }
    if (t->frame == 80) {
        for (i = 0; i < 10; i++) {
            if (hyper_targets >> i & 1)
                battle_queue_target_hit(i);
        }
        battle_play_effect_at_actor(0xFA, t->attacker, 0);
    }
    if (++t->frame == 100)
        t->state = -1;
}

void hyper_begin(int targets, int attacker)
{
    battle_task_start(hyper_flip_task);
    battle_queue_tim(hyper_texture, 0, 0, 0);
    hyper_targets = targets;
    battle_targets_middle(targets, &hyper_middle);
    ((HyperTask *)&D_80162978[battle_task_start(hyper_main_task)])->attacker = attacker;
    hyper_pieces_start();
}
