/* MAGIC/FROG.BIN, Toad: 0x801B0000-0x801B1EAC (two pointers of read-only data first), then its texture, models,
 * sprites and the two packet buffers. On each target, 4 frames apart: four frogs leap from the attacker's bone 9 to
 * the target in pairs, a shimmer bursts where they land (sound 0x62 at the attacker), at frame 35 a flash at the target,
 * sound 0x134 at 45, then sparkles round it for 20 frames and the hit at 50. The fog goes yellow. GCC 2.6.3,
 * ASPSX 2.21, -G0, --expand-div. Two renderers copied in from other effect files are never called here. */

#include "magic.h"

/* The sprite sets battle_draw_sprite_set draws (battle_scene.c's). */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned int rgbc;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

/* A target's task: from the attacker's bone 9 to the target's bone 0, 80 frames. */
typedef struct {
    short state, frame;
    SVECTOR from, to;
    short size; /* the target's, plus 200 */
    short pad16[3];
    short target;
} FrogShot;

/* A frog (which: 0..3, the odd ones the second model, landing a frame pair later), its shimmer (which: its sprite
 * set) and the sparkles and flash. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short dx, angle, dz;
    short pad12;
    short size;
    short pad16;
    short dist;
    short which;
} FrogTask;

int rsin(int a);
int rand(void);
int ratan2(int y, int x);
int SquareRoot0(int a);
void RotMatrixYXZ(SVECTOR *r, MATRIX *m);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
SVECTOR *RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_ease_start(int to, int n);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_play_effect_at_actor(int id, int actor, int pan); /* the file's own prototype: no narrowing */
BattleHitRequest *battle_new_hit_request(int kind);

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
extern short D_800F836C;  /* actors with a hit flag bit, a bit each */
extern short D_801517B4;

extern unsigned char frog_tim[]; /* the texture (a TIM) */
extern unsigned char frog_model2[]; /* the second frog */
extern unsigned char frog_model1[]; /* the first frog */
extern int frog_shimmer1[], frog_shimmer2[]; /* the shimmer's two sprite files: the frame count at +4 */
extern int frog_sparkle_frames; /* a sparkle's frame count, in its sprite file */
extern BattleSpriteSet frog_shimmer; /* the shimmer */
extern BattleSpriteSet frog_sparkle; /* a sparkle */
extern BattleDraw frog_flash_draw; /* the flash */
extern SVECTOR frog_flash_turn; /* its turn */
extern short frog_fade; /* the frogs' fade */
extern BattleDraw frog_frog_draw; /* a frog */
extern SVECTOR frog_leap; /* the leap, from the attacker to the target */
extern MATRIX frog_leap_matrix; /* turned along it */
extern unsigned char frog_packets[2][0xC000]; /* the packets of this frame and the last */
extern unsigned int *frog_packet; /* the next free packet */

void frog_begin(int targets, int attacker);

void frog_start(int targets, int attacker)
{
    frog_begin(targets, attacker);
}

/* What the piece renderer keeps in the scratchpad. */
typedef struct {
    SVECTOR corner[3]; /* the triangle's corners less its middle */
    SVECTOR middle;
    MATRIX m; /* the piece's matrix */
} FrogPieceScratch;
#define PIECE ((FrogPieceScratch *)0x1F800300)

#ifdef NON_MATCHING
/* Compiled C with libgte's inline macros (splat calls it hand-written for its cfc2), 650 instructions: this C does the
 * same work and was not tried against the macros' register moves. */
/* Draws a part's textured triangles, then (skipping the textured quads' count, so there must be none) its gouraud
 * ones, each as a piece: its corners about its middle, placed at the middle plus the piece's next offset by r, which
 * m then places. The textured ones are grey by d->shade unless flags 0x80. */
unsigned int *frog_draw_pieces(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p, SVECTOR *offs, MATRIX *m,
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
INCLUDE_ASM("asm/magic/frog/nonmatchings/frog", frog_draw_pieces);
#endif

#ifdef NON_MATCHING
/* Compiled C with libgte's inline macros (splat calls it hand-written for its cfc2), 452 instructions: this C does the
 * same work and was not tried against the macros' register moves. */
/* battle_draw_part's older copy: the four lists with no mirroring, fog or off-screen test; textured polygons grey 0x80
 * unless flags 0x80, triangles facing away (or edge on) dropped, quads and gouraud ones only when facing away. */
unsigned int *frog_draw_part(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p)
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
INCLUDE_ASM("asm/magic/frog/nonmatchings/frog", frog_draw_part);
#endif

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void frog_flip_task(void)
{
    FrogTask *t = (FrogTask *)&D_80162978[D_8015169C];

    frog_packet = (unsigned int *)frog_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* The shimmer where a frog lands: one sprite file, then the other. */
void frog_shimmer_task(void)
{
    int *sets[2] = {frog_shimmer1, frog_shimmer2};
    FrogTask *t = (FrogTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2400, 0);
    frog_shimmer.data = (unsigned char *)sets[t->which];
    frog_shimmer.frame = t->frame;
    frog_packet = (unsigned int *)battle_draw_sprite_set(&frog_shimmer, D_801517C0->ot, 12, (POLY_FT4 *)frog_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= sets[t->which][1]) {
        if (!t->which) {
            t->which = 1;
            t->frame = 0;
        } else {
            t->state = -1;
        }
    }
}

void frog_sparkle_task(void)
{
    FrogTask *t = (FrogTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x3000, 0);
    frog_sparkle.frame = t->frame;
    frog_packet = (unsigned int *)battle_draw_sprite_set(&frog_sparkle, D_801517C0->ot, 12, (POLY_FT4 *)frog_packet);
    if (D_80062D98)
        return;
    if (++t->frame == frog_sparkle_frames)
        t->state = -1;
}

/* The flash: facing the camera at the target, growing for 15 frames. */
void frog_flash_task(void)
{
    FrogTask *t = (FrogTask *)&D_80162978[D_8015169C];
    MATRIX m, r;
    long flag;
    short i;

    for (i = 0; i < 3; i++)
        m.m[0][i] = m.m[1][i] = m.m[2][i] = 0;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&t->pos, (VECTOR *)m.t, &flag);
    m.m[0][0] = m.m[1][1] = m.m[2][2] = t->frame * 1000 + 0x400;
    RotMatrixYXZ(&frog_flash_turn, &r);
    MulMatrix(&m, &r);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    frog_flash_draw.shade = t->frame * 256;
    frog_packet = battle_draw_part(&frog_flash_draw, D_801517C0->ot, 12, frog_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 15)
        t->state = -1;
}

/* A frog: rocking and swaying along the leap for 32 frames, stretched to its length; the first of each pair starts a
 * shimmer at its landing. Declared int though it returns nothing: the game keeps v0 live at its end. */
int frog_leap_task(void)
{
    FrogTask *t = (FrogTask *)&D_80162978[D_8015169C];
    MATRIX m, unused;
    SVECTOR rot, turn, off;
    VECTOR scale;
    long flag;
    FrogTask *n;
    short sign;

    sign = (t->which >> 1) * 2 - 1;
    turn.vx = rot.vx = rsin(t->frame << 8) / 40 * sign;
    turn.vy = rot.vy = (rsin(t->frame << 7) >> 5) * sign;
    rot.vx -= 0x400;
    rot.vz = 0;
    turn.vz = 0;
    RotMatrixYXZ(&rot, &m);
    MulMatrix0(&frog_leap_matrix, &m, &m);
    scale.vy = t->size;
    scale.vx = scale.vz = 0x3000;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    frog_frog_draw.model = !(t->which & 1) ? frog_model1 : frog_model2;
    frog_frog_draw.shade = !(t->which & 1) ? 0x1000 - frog_fade * 96 : 0x1000 - frog_fade * 32;
    frog_packet = battle_draw_part(&frog_frog_draw, D_801517C0->ot, 12, frog_packet);
    if (D_80062D98)
        return;
    if (!(t->which & 1)) {
        n = (FrogTask *)&D_80162978[battle_task_start(frog_shimmer_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        off.vx = 0;
        off.vy = 0;
        off.vz = t->dist;
        RotMatrixYXZ(&turn, &m);
        MulMatrix0(&frog_leap_matrix, &m, &m);
        m.t[0] = n->pos.vx;
        m.t[1] = n->pos.vy;
        m.t[2] = n->pos.vz;
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        RotTransSV(&off, &n->pos, &flag);
        n->dx = 0;
        n->angle = t->angle;
        n->dz = 0;
        n->which = 0;
    }
    if (t->frame < 8)
        frog_fade++;
    if (t->frame >= 25)
        frog_fade--;
    if (++t->frame == 32)
        t->state = -1;
}

void frog_target_task(void)
{
    FrogShot *t = (FrogShot *)&D_80162978[D_8015169C];
    FrogTask *n;
    SVECTOR off, rot;
    MATRIX m;
    long flag;
    BattleHitRequest *hit;
    short dist;
    short i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        frog_leap.vx = t->to.vx - t->from.vx;
        frog_leap.vy = t->to.vy - t->from.vy;
        frog_leap.vz = t->to.vz - t->from.vz;
        dist = SquareRoot0(frog_leap.vx * frog_leap.vx + frog_leap.vy * frog_leap.vy +
                           frog_leap.vz * frog_leap.vz);
        for (i = 0; i < 4; i++) {
            n = (FrogTask *)&D_80162978[battle_task_start((void (*)(void))frog_leap_task)];
            n->pos.vx = t->from.vx;
            n->pos.vy = t->from.vy;
            n->pos.vz = t->from.vz;
            n->angle = ratan2(t->to.vx - t->from.vx, t->to.vz - t->from.vz);
            n->which = i;
            n->dist = dist;
            n->size = dist * 0x1500 / 2800;
        }
    }
    if (t->frame == 35) {
        n = (FrogTask *)&D_80162978[battle_task_start(frog_flash_task)];
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &n->pos);
    }
    if (t->frame == 45)
        battle_play_effect_at_actor(0x134, t->target, 0x40);
    if (t->frame >= 45 && t->frame < 65) {
        for (i = 0; i < 5; i++) {
            n = (FrogTask *)&D_80162978[battle_task_start(frog_sparkle_task)];
            battle_bone_position(t->target, D_801518E4[t->target].bone[0], &n->pos);
            off.vy = rand() % t->size;
            off.vz = 0;
            off.vx = 0;
            rot.vx = rand() % 4096;
            rot.vz = rand() % 4096;
            rot.vy = 0;
            RotMatrixYXZ(&rot, &m);
            m.t[0] = n->pos.vx;
            m.t[1] = n->pos.vy;
            m.t[2] = n->pos.vz;
            SetRotMatrix(&m);
            SetTransMatrix(&m);
            RotTransSV(&off, &n->pos, &flag);
        }
    }
    if (t->frame == 50) {
        if (D_800F836C >> t->target & 1) {
            hit = battle_new_hit_request(6);
        } else if (D_801517B4 >> t->target & 1) {
            hit = battle_new_hit_request(4);
            hit->x10 = 0;
        } else {
            hit = battle_new_hit_request(4);
        }
        hit->actor = t->target;
    }
    if (++t->frame == 80) {
        battle_ease_start(0, 10);
        t->state = -1;
    }
}

void frog_target(int target, int attacker)
{
    FrogShot *t = (FrogShot *)&D_80162978[battle_task_start(frog_target_task)];
    SVECTOR dir;

    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &t->from);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    t->size = D_801518E4[target].size + 200;
    t->target = target;
    dir.vx = t->to.vx - t->from.vx;
    dir.vy = t->to.vy - t->from.vy;
    dir.vz = t->to.vz - t->from.vz;
    battle_look_matrix(&dir, &frog_leap_matrix);
    battle_play_effect_at_actor(0x62, attacker, 0x40);
}

void frog_begin(int targets, int attacker)
{
    SVECTOR unused;

    battle_task_start(frog_flip_task);
    battle_queue_tim(frog_tim, 0, 0, 0);
    battle_each_target(targets, attacker, 4, frog_target);
    battle_ease_start(0x1000, 10);
    D_800F5B70 = 0x18;
    D_800F5B71 = 0x10;
    D_800F5B72 = 0;
}
