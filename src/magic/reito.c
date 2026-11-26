/* MAGIC/REITO.BIN: 0x801B0000-0x801B2400, then its texture, models, flipbooks and draw records; past the file its
 * packet buffers, the order of the ice block's 80 pieces and their offsets, and the aim. On each target (4 frames
 * apart) a flash at the attacker's bone 6, then for 15 frames three shards a frame fly from it at the target's hit
 * bone, frost puffs round the target from frame 9 to 17; at 13 an ice block forms on the target with two spinning
 * rings above it throwing off mist (effect 0x187), from its frame 30 it breaks: its pieces, highest first, fall away
 * four a frame and fade; the hit at 0x41. Effect 0x65 at the attacker; the fog goes blue. Needs
 * MASPSXFLAGS=--expand-div (its divide carries break checks). */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    void *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* A flipbook's head, as battle_draw_sprite_set reads it. */
typedef struct {
    unsigned char pad0[4];
    int frames;
} BattleFlipbook;

/* Every task here: a target's (pos the attacker's bone 6, to the target's hit bone), a shard (moving by to), the
 * block, the rings, the flash, a frost puff and a wisp of mist (circling pos at dist, angle turning). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR to;
    short pad14[2];
    short angle, dist; /* a wisp's */
    short target;
} ReitoTask;

SVECTOR *RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
int rsin(int a);
int rcos(int a);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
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

extern unsigned char reito_texture[]; /* the texture */
extern int reito_block_model; /* the block's model: its size, then the model; the pieces' list at its offset */
extern unsigned char D_801D3FE4[];
extern int reito_frost_frames; /* the frost's frames, in its flipbook */
extern int reito_mist_frames; /* the mist's frames, in its flipbook */
extern BattleFlipbook reito_flash_book; /* the flash */
extern BattleSpriteSet reito_flash_sprites;
extern SVECTOR reito_flash_rot; /* its turn */
extern VECTOR reito_flash_scale; /* its scale */
extern BattleSpriteSet reito_mist; /* the mist */
extern BattleSpriteSet reito_frost; /* the frost */
extern short reito_next_piece; /* the next piece to break off */
extern SVECTOR reito_block_rot; /* the block's turn */
extern VECTOR reito_block_scale; /* its scale */
extern BattleDraw reito_block_draw; /* the block */
extern void *reito_block_models[8]; /* its models as it forms */
extern BattleDraw reito_ring_draw; /* a ring */
extern VECTOR reito_shard_scale; /* a shard's scale */
extern BattleDraw reito_shard_draw; /* a shard */
extern SVECTOR reito_shard_rot; /* its turn */
extern unsigned char reito_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *reito_packet; /* the next free packet */
extern short reito_piece_order[80]; /* the block's pieces, highest first */
extern short reito_piece_taken[80]; /* a piece taken (sorting) or broken off */
extern SVECTOR reito_piece_offsets[80]; /* the pieces' offsets */
extern MATRIX reito_aim; /* turned toward the last target, at the attacker's bone */

void reito_begin(int targets, int attacker);

void reito_start(int targets, int attacker)
{
    reito_begin(targets, attacker);
}

unsigned int *reito_draw_pieces(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p, SVECTOR *offs, MATRIX *m,
                           MATRIX *r);

/* What the piece renderer keeps in the scratchpad. */
typedef struct {
    SVECTOR corner[3]; /* the triangle's corners less its middle */
    SVECTOR middle;
    MATRIX m; /* the piece's matrix */
} ReitoPieceScratch;
#define PIECE ((ReitoPieceScratch *)0x1F800300)

#ifdef NON_MATCHING
/* Compiled C with libgte's inline macros (splat calls it hand-written for its cfc2), 650 instructions: this C does the
 * same work and was not tried against the macros' register moves. */
/* Draws a part's textured triangles, then (skipping the textured quads' count, so there must be none) its gouraud
 * ones, each as a piece: its corners about its middle, placed at the middle plus the piece's next offset by r, which
 * m then places. The textured ones are grey by d->shade unless flags 0x80. */
unsigned int *reito_draw_pieces(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p, SVECTOR *offs, MATRIX *m,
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
INCLUDE_ASM("asm/magic/reito/nonmatchings/reito", reito_draw_pieces);
#endif

#ifdef NON_MATCHING
/* Compiled C with libgte's inline macros (splat calls it hand-written for its cfc2), 452 instructions: this C does the
 * same work and was not tried against the macros' register moves. */
/* battle_draw_part's older copy: the four lists with no mirroring, fog or off-screen test; textured polygons grey 0x80
 * unless flags 0x80, triangles facing away (or edge on) dropped, quads and gouraud ones only when facing away. */
unsigned int *reito_draw_part(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p)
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
INCLUDE_ASM("asm/magic/reito/nonmatchings/reito", reito_draw_part);
#endif

/* Sorts the block's 80 pieces by the height of their first corner, highest first, and clears their offsets. */
void reito_sort_pieces(void)
{
    unsigned char *model, *pieces;
    short i, j, best, top, y;

    for (i = 0; i < 80; i++) {
        reito_piece_taken[i] = 0;
        reito_piece_offsets[i].vx = reito_piece_offsets[i].vy = reito_piece_offsets[i].vz = 0;
    }
    model = D_801D3FE4;
    pieces = model + reito_block_model;
    pieces += 4;
    for (i = 0; i < 80; i++) {
        best = -0x8000;
        for (j = 0; j < 80; j++) {
            if (!reito_piece_taken[j]) {
                y = *(short *)(model + *(short *)(pieces + j * 16) + 2);
                if (y > best) {
                    best = y;
                    top = j;
                }
            }
        }
        reito_piece_order[i] = top;
        reito_piece_taken[top] = 1;
    }
    for (i = 0; i < 80; i++)
        reito_piece_taken[i] = 0;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void reito_flip_task(void)
{
    ReitoTask *t = (ReitoTask *)&D_80162978[D_8015169C];

    reito_packet = reito_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* The flash at the attacker's bone, 20 frames. */
void reito_flash_task(void)
{
    ReitoTask *t = (ReitoTask *)&D_80162978[D_8015169C];
    MATRIX m;

    RotMatrixYXZ(&reito_flash_rot, &m);
    MulMatrix0(&reito_aim, &m, &m);
    ScaleMatrix(&m, &reito_flash_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    reito_flash_sprites.frame = t->frame % reito_flash_book.frames;
    reito_packet = battle_draw_sprite_set(&reito_flash_sprites, D_801517C0->ot, 12, reito_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 20)
        t->state = -1;
}

/* A wisp of mist circling pos at dist, rising, through its flipbook. */
void reito_mist_task(void)
{
    ReitoTask *t = (ReitoTask *)&D_80162978[D_8015169C];
    SVECTOR p;

    p.vx = t->pos.vx + (rcos(t->angle) * t->dist >> 12);
    p.vz = t->pos.vz + (rsin(t->angle) * t->dist >> 12);
    p.vy = t->pos.vy;
    battle_place_scaled(&p, 0x2000, 0);
    reito_mist.frame = t->frame;
    reito_packet = battle_draw_sprite_set(&reito_mist, D_801517C0->ot, 12, reito_packet);
    if (D_80062D98)
        return;
    t->pos.vy -= 50;
    t->angle += 0x100;
    if (++t->frame == reito_mist_frames)
        t->state = -1;
}

/* A frost puff through its flipbook. */
void reito_frost_task(void)
{
    ReitoTask *t = (ReitoTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x1000, 0);
    reito_frost.frame = t->frame;
    reito_packet = battle_draw_sprite_set(&reito_frost, D_801517C0->ot, 12, reito_packet);
    if (D_80062D98)
        return;
    if (++t->frame == reito_frost_frames)
        t->state = -1;
}

/* The ice block: forms through 8 models over 16 frames, from frame 30 breaks, its pieces (highest first, four a
 * frame) falling and fading; 60 frames. */
void reito_block_task(void)
{
    ReitoTask *t = (ReitoTask *)&D_80162978[D_8015169C];
    MATRIX m, r;
    void **models;
    unsigned char *pieces;
    short i;

    RotMatrixYXZ(&reito_block_rot, &m);
    ScaleMatrix(&m, &reito_block_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetFarColor(0, 0, 0);
    if (t->frame < 30) {
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        models = reito_block_models;
        reito_block_draw.model = *(t->frame < 16 ? &models[t->frame >> 1] : &models[7]);
        reito_packet = battle_draw_part(&reito_block_draw, D_801517C0->ot, 12, reito_packet);
    } else {
        RotMatrixYXZ(&reito_block_rot, &r);
        reito_packet = reito_draw_pieces(&reito_block_draw, D_801517C0->ot, 12, reito_packet, reito_piece_offsets, &m, &r);
    }
    if (D_80062D98)
        return;
    if (t->frame >= 30) {
        if (reito_next_piece != 80) {
            for (i = 0; i < 4; i++) {
                reito_piece_taken[reito_piece_order[reito_next_piece]] = 1;
                reito_next_piece++;
            }
        }
        pieces = D_801D3FE4 + 4;
        pieces += reito_block_model;
        for (i = 0; i < 80; i++) {
            if (reito_piece_taken[i] == 1) {
                reito_piece_offsets[i].vy += 20;
                if (*(short *)(pieces + i * 16 + 6))
                    *(short *)(pieces + i * 16 + 6) -= 16;
            }
        }
    }
    if (++t->frame == 60)
        t->state = -1;
}

/* Two rings spinning opposite ways above the block, pulsing, rising, throwing off three wisps a frame; 15 frames. */
void reito_rings_task(void)
{
    ReitoTask *t = (ReitoTask *)&D_80162978[D_8015169C];
    ReitoTask *n;
    MATRIX m, unused; /* the game's frame has room for one */
    SVECTOR rot;
    VECTOR scale;
    short i;

    rot.vx = rot.vz = 0;
    rot.vy = t->frame << 8;
    RotMatrixYXZ(&rot, &m);
    scale.vy = 0x3000;
    scale.vx = scale.vz = (rsin(t->frame << 7) * 0x4000 + 0x2000) >> 12;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    reito_packet = battle_draw_part(&reito_ring_draw, D_801517C0->ot, 12, reito_packet);
    rot.vx = rot.vz = 0;
    rot.vy = -t->frame << 8;
    RotMatrixYXZ(&rot, &m);
    scale.vx = scale.vz = (rsin(t->frame << 7) * 0x3000 + 0x2000) >> 12;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    reito_packet = battle_draw_part(&reito_ring_draw, D_801517C0->ot, 12, reito_packet);
    if (D_80062D98)
        return;
    t->pos.vy += 190;
    for (i = 0; i < 3; i++) {
        n = (ReitoTask *)&D_80162978[battle_task_start(reito_mist_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vz = t->pos.vz;
        n->pos.vy = t->pos.vy;
        n->angle = rand() % 4096;
        n->dist = (rsin(t->frame << 7) * 800 + 400) >> 12;
    }
    if (++t->frame == 15)
        t->state = -1;
}

/* A shard flying along the aim by to, 7 frames. */
void reito_shard_task(void)
{
    ReitoTask *t = (ReitoTask *)&D_80162978[D_8015169C];
    MATRIX m, unused; /* the game's frame has room for one */

    RotMatrix(&reito_shard_rot, &m);
    MulMatrix0(&reito_aim, &m, &m);
    ScaleMatrix(&m, &reito_shard_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    reito_packet = battle_draw_part(&reito_shard_draw, D_801517C0->ot, 12, reito_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->to.vx;
    t->pos.vy += t->to.vy;
    t->pos.vz += t->to.vz;
    if (++t->frame == 7)
        t->state = -1;
}

/* A target's task: the flash, three shards a frame for 15 frames, frost from 9 to 17, the block and rings at 13,
 * the hit at 0x41; 70 frames. */
void reito_target_task(void)
{
    ReitoTask *t = (ReitoTask *)&D_80162978[D_8015169C];
    ReitoTask *n;
    SVECTOR unused0;
    SVECTOR v, d, z;
    MATRIX unused1; /* the game's frame has room for these */
    long flag;
    short i;
    int a;

    if (D_80062D98)
        return;
    if (!t->frame) {
        z.vx = 0;
        z.vy = 0;
        z.vz = 200;
        reito_aim.t[0] = t->pos.vx;
        reito_aim.t[1] = t->pos.vy;
        reito_aim.t[2] = t->pos.vz;
        SetRotMatrix(&reito_aim);
        SetTransMatrix(&reito_aim);
        RotTransSV(&z, &t->pos, &flag);
        n = (ReitoTask *)&D_80162978[battle_task_start(reito_flash_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
    }
    if (t->frame < 15) {
        reito_aim.t[0] = t->pos.vx;
        reito_aim.t[1] = t->pos.vy;
        reito_aim.t[2] = t->pos.vz;
        SetRotMatrix(&reito_aim);
        SetTransMatrix(&reito_aim);
        d.vx = (t->to.vx - t->pos.vx) / 8;
        d.vy = (t->to.vy - t->pos.vy) / 8;
        d.vz = (t->to.vz - t->pos.vz) / 8;
        for (i = 0; i < 3; i++) {
            n = (ReitoTask *)&D_80162978[battle_task_start(reito_shard_task)];
            a = i * 1365;
            v.vx = (unsigned)(rcos((t->frame << 9) + a) * 5) >> 8;
            v.vy = (unsigned)(rsin((t->frame << 9) + a) * 5) >> 8;
            v.vz = rand() % 100 - 50;
            RotTransSV(&v, &n->pos, &flag);
            n->to.vx = d.vx;
            n->to.vy = d.vy;
            n->to.vz = d.vz;
        }
    }
    if (t->frame >= 9 && t->frame < 18) {
        n = (ReitoTask *)&D_80162978[battle_task_start(reito_frost_task)];
        n->pos.vx = t->to.vx + rand() % 800 - 400;
        n->pos.vy = t->to.vy + rand() % 800 - 400;
        n->pos.vz = t->to.vz + rand() % 800 - 400;
    }
    if (t->frame == 13) {
        n = (ReitoTask *)&D_80162978[battle_task_start(reito_block_task)];
        n->pos.vx = t->to.vx;
        n->pos.vy = t->to.vy;
        n->pos.vz = t->to.vz;
        n = (ReitoTask *)&D_80162978[battle_task_start(reito_rings_task)];
        n->pos.vx = t->to.vx;
        n->pos.vy = t->to.vy - 1400;
        n->pos.vz = t->to.vz;
        VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x187, t->target, 0);
    }
    if (t->frame == 0x41)
        battle_queue_target_hit(t->target);
    if (++t->frame == 70) {
        battle_ease_start(0, 10);
        t->state = -1;
    }
}

void reito_target(int target, int attacker)
{
    ReitoTask *t = (ReitoTask *)&D_80162978[battle_task_start(reito_target_task)];
    SVECTOR d;

    battle_bone_position(attacker, D_801518E4[attacker].bone[6], &t->pos);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    t->target = target;
    d.vx = (t->to.vx - t->pos.vx) / 8;
    d.vy = (t->to.vy - t->pos.vy) / 8;
    d.vz = (t->to.vz - t->pos.vz) / 8;
    battle_look_matrix(&d, &reito_aim);
}

void reito_begin(int targets, int attacker)
{
    battle_task_start(reito_flip_task);
    battle_queue_tim(reito_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, reito_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x65, attacker, 0);
    reito_sort_pieces();
    D_800F5B70 = D_800F5B71 = 0;
    D_800F5B72 = 0x40;
    battle_ease_start(0xB00, 10);
}
