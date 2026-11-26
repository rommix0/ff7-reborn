/* MAGIC/NADARE.BIN, Avalanche: 0x801B0000-0x801B2118, then its texture, models, sprites and the two packet buffers.
 * A wall of snow slides in along z from the attacker's side, growing and throwing snow puffs for 15 frames; at frame 40
 * a block of ice settles on each target and breaks into its 36 triangles, two more falling each frame from the top
 * down from frame 30 of its own, throwing snow; flurries round the targets at frames 87-93 and the hit at 90. The fog
 * goes blue meanwhile. Sounds 0x18B, 0x189, 0x18A. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* The sprite sets battle_draw_sprite_set draws (battle_scene.c's). */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned int rgbc;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

/* Every task's record: a position, and the wall's speed along z. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC[2];
    short speed;
} NadareTask;

/* The begin task: from the attacker to the targets' middle. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR mid;
    short pad14[4];
    short attacker;
} NadareBegin;

/* The ice block's model: its size, then the vertices, then (at verts + size) the polygon lists. */
typedef struct {
    unsigned int size;
    unsigned char verts[1];
} NadareModel;

/* A textured triangle of the ice block: its corners' offsets into verts, and its grey. */
typedef struct {
    short corner[3];
    short shade;
    unsigned char pad8[8];
} NadareTri;

int rsin(int a);
int rcos(int a);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_ease_start(int to, int n);
void battle_play_effect_at_actor(int id, int actor, int pan);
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

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the fog's colour */
extern BattleVec D_801031E8; /* the point the camera looks at */

extern unsigned char nadare_tim[]; /* the texture (a TIM) */
extern NadareModel nadare_ice_model; /* the ice block */
extern int nadare_puff_frames, nadare_flurry_frames, nadare_snow_frames; /* the frame counts in the sprite files */
extern short nadare_dir; /* 1, or -1 when the wall slides the other way */
extern short nadare_fallen; /* the ice triangles let fall */
extern BattleSpriteSet nadare_snow; /* the ice's snow */
extern SVECTOR nadare_ice_turn; /* the ice block's turn */
extern VECTOR nadare_ice_scale; /* and scale */
extern BattleDraw nadare_ice_draw; /* the ice block */
extern BattleSpriteSet nadare_puff; /* the wall's puffs */
extern BattleSpriteSet nadare_flurry; /* the flurries */
extern VECTOR nadare_wall_scale; /* the wall's scale */
extern BattleDraw nadare_wall_draw; /* the wall */
extern unsigned char nadare_packets[2][0xC000]; /* the packets of this frame and the last */
extern unsigned int *nadare_packet; /* the next free packet */
extern short nadare_order[36]; /* the ice triangles, top first */
extern short nadare_falling[36]; /* 1: a triangle picked, or falling */
extern SVECTOR nadare_offsets[36]; /* the triangles' offsets */
extern short nadare_targets; /* the targets */

unsigned int *nadare_draw_pieces(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p, SVECTOR *offs, MATRIX *m,
                            MATRIX *r);
void nadare_begin(int targets, int attacker);

void nadare_start(int targets, int attacker)
{
    nadare_begin(targets, attacker);
}

/* What the piece renderer keeps in the scratchpad. */
typedef struct {
    SVECTOR corner[3]; /* the triangle's corners less its middle */
    SVECTOR middle;
    MATRIX m; /* the piece's matrix */
} NadarePieceScratch;
#define PIECE ((NadarePieceScratch *)0x1F800300)

#ifdef NON_MATCHING
/* Compiled C with libgte's inline macros (splat calls it hand-written for its cfc2), 650 instructions: this C does the
 * same work and was not tried against the macros' register moves. */
/* Draws a part's textured triangles, then (skipping the textured quads' count, so there must be none) its gouraud
 * ones, each as a piece: its corners about its middle, placed at the middle plus the piece's next offset by r, which
 * m then places. The textured ones are grey by d->shade unless flags 0x80. */
unsigned int *nadare_draw_pieces(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p, SVECTOR *offs, MATRIX *m,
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
INCLUDE_ASM("asm/magic/nadare/nonmatchings/nadare", nadare_draw_pieces);
#endif

#ifdef NON_MATCHING
/* Compiled C with libgte's inline macros (splat calls it hand-written for its cfc2), 452 instructions: this C does the
 * same work and was not tried against the macros' register moves. */
/* battle_draw_part's older copy: the four lists with no mirroring, fog or off-screen test; textured polygons grey 0x80
 * unless flags 0x80, triangles facing away (or edge on) dropped, quads and gouraud ones only when facing away. */
unsigned int *nadare_draw_part(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p)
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
INCLUDE_ASM("asm/magic/nadare/nonmatchings/nadare", nadare_draw_part);
#endif

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void nadare_flip_task(void)
{
    NadareTask *t = (NadareTask *)&D_80162978[D_8015169C];

    nadare_packet = (unsigned int *)nadare_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* Orders the ice block's triangles by their first corner's height, top first, and clears their offsets. */
int nadare_order_pieces(void)
{
    unsigned char *verts;
    NadareTri *tri;
    short i, j, top, pick, y;

    for (i = 0; i < 36; i++) {
        nadare_falling[i] = 0;
        nadare_offsets[i].vx = nadare_offsets[i].vy = nadare_offsets[i].vz = 0;
    }
    verts = nadare_ice_model.verts;
    tri = (NadareTri *)(verts + nadare_ice_model.size);
    tri = (NadareTri *)((short *)tri + 2); /* past the list's count and page */
    for (i = 0; i < 36; i++) {
        top = -0x8000;
        for (j = 0; j < 36; j++) {
            if (!nadare_falling[j]) {
                y = ((SVECTOR *)(verts + tri[j].corner[0]))->vy;
                if (y > top) {
                    top = y;
                    pick = j;
                }
            }
        }
        nadare_order[i] = pick;
        nadare_falling[pick] = 1;
    }
    for (i = 0; i < 36; i++)
        nadare_falling[i] = 0;
}

/* From frame 30 lets two triangles fall a frame, each dropping and fading. */
void nadare_break_task(void)
{
    NadareTask *t = (NadareTask *)&D_80162978[D_8015169C];
    NadareTri *tri;
    short i;

    if (D_80062D98)
        return;
    if (t->frame == 30)
        battle_play_effect_at_actor(0x18A, -1, 0x40);
    if (t->frame >= 30) {
        if (nadare_fallen != 36)
            for (i = 0; i < 2; i++)
            {
                nadare_falling[nadare_order[nadare_fallen]] = 1;
                nadare_fallen++;
            }
        tri = (NadareTri *)((short *)nadare_ice_model.verts + 2);
        tri = (NadareTri *)((unsigned char *)tri + nadare_ice_model.size);
        for (i = 0; i < 36; i++) {
            if (nadare_falling[i] == 1) {
                nadare_offsets[i].vy += 40;
                if (tri[i].shade)
                    tri[i].shade -= 16;
            }
        }
    }
    if (++t->frame == 60)
        t->state = -1;
}

void nadare_snow_task(void)
{
    NadareTask *t = (NadareTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2000, 0);
    nadare_snow.frame = t->frame;
    nadare_packet = (unsigned int *)battle_draw_sprite_set(&nadare_snow, D_801517C0->ot, 12, (POLY_FT4 *)nadare_packet);
    if (D_80062D98)
        return;
    t->pos.vy += 80;
    if (++t->frame >= nadare_snow_frames)
        t->state = -1;
}

/* The ice block on a target: drawn as pieces at their offsets; throws snow while it breaks. */
void nadare_ice_task(void)
{
    NadareTask *t = (NadareTask *)&D_80162978[D_8015169C];
    NadareTask *s;
    MATRIX m, r;
    short k, a;

    RotMatrixYXZ(&nadare_ice_turn, &m);
    ScaleMatrix(&m, &nadare_ice_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m);
    RotMatrixYXZ(&nadare_ice_turn, &r);
    SetFarColor(0, 0, 0);
    nadare_packet = nadare_draw_pieces(&nadare_ice_draw, D_801517C0->ot, 12, nadare_packet, nadare_offsets, &m, &r);
    if (D_80062D98)
        return;
    if (t->frame >= 30 && t->frame <= 47) {
        k = t->frame - 30;
        s = (NadareTask *)&D_80162978[battle_task_start(nadare_snow_task)];
        a = rand() % 4096;
        s->pos.vx = t->pos.vx + (rsin(a) * 700 >> 12);
        s->pos.vz = t->pos.vz + (rcos(a) * 700 >> 12);
        s->pos.vy = -k * 90 + rand() % 400 - 200;
    }
    if (++t->frame == 60)
        t->state = -1;
}

void nadare_puff_task(void)
{
    NadareTask *t = (NadareTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x3000, 0);
    nadare_puff.frame = t->frame;
    nadare_packet = (unsigned int *)battle_draw_sprite_set(&nadare_puff, D_801517C0->ot, 12, (POLY_FT4 *)nadare_packet);
    if (D_80062D98)
        return;
    t->pos.vy -= 100;
    t->pos.vz += nadare_dir * 900;
    if (++t->frame >= nadare_puff_frames)
        t->state = -1;
}

void nadare_flurry_task(void)
{
    NadareTask *t = (NadareTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x1800, 0);
    nadare_flurry.frame = t->frame;
    nadare_packet = (unsigned int *)battle_draw_sprite_set(&nadare_flurry, D_801517C0->ot, 12, (POLY_FT4 *)nadare_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= nadare_flurry_frames)
        t->state = -1;
}

/* The wall: slides along z, slowing, growing, fading from frame 42; the camera shakes. */
void nadare_wall_task(void)
{
    NadareTask *t;
    NadareTask *s;
    MATRIX m, r; /* r and v unused: the frame holds them */
    SVECTOR v, rot;
    short i;

    rot.vz = 0;
    rot.vx = 0;
    rot.vy = nadare_dir * -1024;
    t = (NadareTask *)&D_80162978[D_8015169C];
    RotMatrixYXZ(&rot, &m);
    ScaleMatrix(&m, &nadare_wall_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    nadare_wall_draw.shade = t->frame >= 42 ? (50 - t->frame) << 4 : 0x80;
    nadare_wall_draw.flags = (short)nadare_wall_draw.shade != 0x80 ? 8 : 0;
    nadare_packet = battle_draw_part(&nadare_wall_draw, D_801517C0->ot, 12, nadare_packet);
    if (D_80062D98)
        return;
    nadare_wall_scale.vx += 300;
    nadare_wall_scale.vy += 400;
    if (t->frame < 15) {
        for (i = 0; i < 6; i++) {
            s = (NadareTask *)&D_80162978[battle_task_start(nadare_puff_task)];
            s->pos.vx = rand() % 0x4000 - 0x2000;
            s->pos.vz = t->pos.vz;
            s->pos.vy = 0;
        }
    }
    t->pos.vz += t->speed;
    t->speed -= nadare_dir * 15;
    D_801031E8.y += 0x40 - (short)(t->frame % 2) * 128;
    if (++t->frame == 50)
        t->state = -1;
}

void nadare_main_task(void)
{
    NadareTask *t = (NadareTask *)&D_80162978[D_8015169C];
    NadareTask *s;
    MATRIX m, r; /* unused: the frame holds them */
    short i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        s = (NadareTask *)&D_80162978[battle_task_start(nadare_wall_task)];
        s->pos.vx = 0;
        s->pos.vy = 0;
        s->pos.vz = nadare_dir * -8192;
        s->speed = nadare_dir * 1000;
    }
    if (t->frame >= 87 && t->frame <= 93) {
        for (i = 0; i < 10; i++) {
            if (nadare_targets >> i & 1) {
                s = (NadareTask *)&D_80162978[battle_task_start(nadare_flurry_task)];
                battle_bone_position(i, D_801518E4[i].bone[0], &s->pos);
                s->pos.vx += rand() % 600 - 300;
                s->pos.vy += rand() % 600 - 300;
                s->pos.vz += rand() % 600 - 300;
            }
        }
    }
    if (t->frame == 40) {
        for (i = 0; i < 10; i++)
            if (nadare_targets >> i & 1) {
                s = (NadareTask *)&D_80162978[battle_task_start(nadare_ice_task)];
                battle_bone_position(i, D_801518E4[i].bone[0], &s->pos);
            }
        battle_task_start(nadare_break_task);
        battle_play_effect_at_actor(0x189, -1, 0x40);
    }
    if (t->frame == 90)
        for (i = 0; i < 10; i++)
            if (nadare_targets >> i & 1)
                battle_queue_target_hit(i);
    if (++t->frame == 100) {
        battle_ease_start(0, 10);
        t->state = -1;
    }
}

void nadare_begin(int targets, int attacker)
{
    NadareBegin *t;

    battle_task_start(nadare_flip_task);
    battle_queue_tim(nadare_tim, 0, 0, 0);
    t = (NadareBegin *)&D_80162978[battle_task_start(nadare_main_task)];
    t->attacker = attacker;
    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &t->pos);
    battle_targets_middle(targets, &t->mid);
    if (t->pos.vz > t->mid.vz)
        nadare_dir *= -1;
    nadare_targets = targets;
    nadare_order_pieces();
    battle_play_effect_at_actor(0x18B, attacker, 0x40);
    D_800F5B71 = 0;
    D_800F5B70 = 0;
    D_800F5B72 = 0x40;
    battle_ease_start(0xE00, 30);
}
