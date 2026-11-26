/* MAGIC/ESCAPE.BIN, Escape: 0x801B0000-0x801B0EB8, then a few words; its grid and tiles are bss. The screen's 320x168
 * is copied to VRAM and cut into 40x21 tiles of 8x8 pixels on a grid of points. For 30 frames a ripple runs out from
 * the middle and swells the grid; then for 30 frames the tiles fly apart, each turning, drifting out from the middle and
 * falling; 5 frames of nothing and it ends. Meanwhile the actors aren't drawn. Sound 0x5D. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* A point of the grid the tiles' corners sit on, and its distance from the screen's middle. */
typedef struct {
    DVECTOR xy;
    int dist;
    int pad8;
} EscapePoint;

/* A tile: a quad for each frame buffer, its corners on the grid; once it flies, its place from where it was, its speed,
 * turn and spin. */
typedef struct {
    POLY_FT4 poly[2];
    EscapePoint *corner[4];
    SVECTOR pos, vel, rot, spin;
} EscapeTile;

/* The scratchpad: a tile's corners round its middle, the middle, and its matrix. */
typedef struct {
    SVECTOR v[4];
    SVECTOR mid;
    MATRIX m;
} EscapeScratch;

/* The effect's one task. */
typedef struct {
    short state, frame;
} EscapeRun;

extern unsigned char D_800F8380;

/* libgpu's setRGB0. */
#define setRGB0(p, r, g, b) ((p)->r0 = (r), (p)->g0 = (g), (p)->b0 = (b))

void MoveImage(RECT *r, int x, int y);
int SquareRoot0(int a);
int rsin(int a);
void CatPrim(void *p0, void *p1);
void AddPrims(void *ot, void *head, void *tail);
void SetPolyF4(void *p);
long ReadGeomScreen(void);
long RotTransPers4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                   long *p, long *flag);

extern int escape_buffer;    /* which of a tile's quads this frame draws */
extern int escape_swell;    /* how far the ripple swells the grid */
extern VECTOR escape_tile_scale; /* a flying tile's scale */
extern EscapePoint escape_grid[22][41];
extern EscapeTile escape_tiles[840];
extern POLY_F4 escape_black[2]; /* two black quads over the top 166 lines: nothing draws them */

void escape_begin(int targets, int attacker);
void escape_init_tiles(void);
void escape_shatter_task(void);

void escape_start(int targets, int attacker)
{
    escape_begin(targets, attacker);
}

/* Copies the screen's left and right halves to the tiles' texture pages. */
void escape_copy_screen(void)
{
    RECT r[2];

    r[0].x = D_801517C0->disp.disp.x;
    r[1].x = r[0].x + 0xA0;
    r[0].y = r[1].y = D_801517C0->disp.disp.y;
    r[0].w = r[1].w = 0xA0;
    r[0].h = r[1].h = 0xA8;
    MoveImage(&r[0], 0x300, 0);
    MoveImage(&r[1], 0x280, 0x100);
    DrawSync(0);
}

#ifdef NON_MATCHING
/* Registers: the right half's u and the rows' v + 8 swap (s7/fp), and corner[0]'s two adds swap operands. */
void escape_init_tiles(void)
{
    int n, j, y, u, x, i, v, vx, vy;

    for (i = 0; i < 10; i++)
        D_801518E4[i].flags25 = (D_801518E4[i].flags25 & 0x7F) | 2;
    for (i = 0; i < 22; i++) {
        y = i * 8 - 0x78;
        for (j = 0; j < 41; j++) {
            x = j * 8 - 0xA0;
            escape_grid[i][j].dist = SquareRoot0(x * x + y * y);
        }
    }
    n = 0;
    vy = -0x20;
    for (i = 0; i < 21; i++) {
        u = -0xA0;
        v = i * 8;
        vx = -0x2A;
        for (j = 0; j < 40; j++) {
            escape_tiles[n].rot.vx = escape_tiles[n].rot.vy = escape_tiles[n].rot.vz = 0;
            escape_tiles[n].spin.vx = (rand() & 0x3FF) - 0x200;
            escape_tiles[n].spin.vy = (rand() & 0x3FF) - 0x200;
            escape_tiles[n].spin.vz = (rand() & 0x3FF) - 0x200;
            escape_tiles[n].pos.vx = escape_tiles[n].pos.vy = escape_tiles[n].pos.vz = 0;
            escape_tiles[n].vel.vx = vx + (rand() & 3);
            escape_tiles[n].vel.vy = vy + (rand() & 3);
            escape_tiles[n].vel.vz = rand() | 0xFF80;
            SetPolyFT4(&escape_tiles[n].poly[0]);
            setRGB0(&escape_tiles[n].poly[0], 0x80, 0x80, 0x80);
            SetPolyFT4(&escape_tiles[n].poly[1]);
            setRGB0(&escape_tiles[n].poly[1], 0x80, 0x80, 0x80);
            if (j < 20) {
                escape_tiles[n].poly[0].u0 = escape_tiles[n].poly[1].u0 = escape_tiles[n].poly[0].u2 = escape_tiles[n].poly[1].u2 = j * 8;
                escape_tiles[n].poly[0].u1 = escape_tiles[n].poly[1].u1 = escape_tiles[n].poly[0].u3 = escape_tiles[n].poly[1].u3 = j * 8 + 8;
                escape_tiles[n].poly[0].tpage = GetTPage(2, 0, 0x300, 0);
                escape_tiles[n].poly[1].tpage = GetTPage(2, 0, 0x300, 0);
            } else {
                escape_tiles[n].poly[0].u0 = escape_tiles[n].poly[1].u0 = escape_tiles[n].poly[0].u2 = escape_tiles[n].poly[1].u2 = u;
                escape_tiles[n].poly[0].u1 = escape_tiles[n].poly[1].u1 = escape_tiles[n].poly[0].u3 = escape_tiles[n].poly[1].u3 = u + 8;
                escape_tiles[n].poly[0].tpage = GetTPage(2, 0, 0x280, 0x100);
                escape_tiles[n].poly[1].tpage = GetTPage(2, 0, 0x280, 0x100);
            }
            escape_tiles[n].poly[0].v0 = escape_tiles[n].poly[1].v0 = escape_tiles[n].poly[0].v1 = escape_tiles[n].poly[1].v1 = v;
            escape_tiles[n].poly[0].v2 = escape_tiles[n].poly[1].v2 = escape_tiles[n].poly[0].v3 = escape_tiles[n].poly[1].v3 = v + 8;
            escape_tiles[n].corner[0] = &escape_grid[0][j] + i * 41;
            escape_tiles[n].corner[1] = &escape_grid[i][j + 1];
            escape_tiles[n].corner[2] = &escape_grid[i + 1][j];
            escape_tiles[n].corner[3] = &escape_grid[i + 1][j + 1];
            if (n) {
                CatPrim(&escape_tiles[n - 1].poly[0], &escape_tiles[n].poly[0]);
                CatPrim(&escape_tiles[n - 1].poly[1], &escape_tiles[n].poly[1]);
            }
            n++;
            u += 8;
            vx += 2;
        }
        vy += 2;
    }
    SetPolyF4(&escape_black[0]);
    escape_black[0].r0 = 0;
    escape_black[0].g0 = 0;
    escape_black[0].b0 = 0;
    escape_black[0].x0 = 0;
    escape_black[0].y0 = 0;
    escape_black[0].x1 = 0x140;
    escape_black[0].y1 = 0;
    escape_black[0].x2 = 0;
    escape_black[0].y2 = 0xA6;
    escape_black[0].x3 = 0x140;
    escape_black[0].y3 = 0xA6;
    SetPolyF4(&escape_black[1]);
    escape_black[1].r0 = 0;
    escape_black[1].g0 = 0;
    escape_black[1].b0 = 0;
    escape_black[1].x0 = 0;
    escape_black[1].y0 = 0;
    escape_black[1].x1 = 0x140;
    escape_black[1].y1 = 0;
    escape_black[1].x2 = 0;
    escape_black[1].y2 = 0xA6;
    escape_black[1].x3 = 0x140;
    escape_black[1].y3 = 0xA6;
}
#else
INCLUDE_ASM("asm/magic/escape/nonmatchings/escape", escape_init_tiles);
#endif

#ifdef NON_MATCHING
/* Two registers: the grid's row offset and y swap (s3/s4); all else matches. */
void escape_shatter_task(void)
{
    EscapeRun *r = (EscapeRun *)&D_80162978[D_8015169C];
    EscapeScratch *sc = (EscapeScratch *)0x1F800000;
    MATRIX *m = (MATRIX *)0x1F800028;
    int i, j, k, s, z, x, y, frame, wave;
    long depth, flag;

    frame = r->frame;
    if (frame < 30) {
        i = 0;
        wave = frame * 500;
        escape_swell += 0x18;
        for (; i < 22; i++) {
            for (j = 0; j < 41; j++) {
                x = j * 8 - 0xA0;
                s = (rsin(escape_grid[i][j].dist * 100 - wave) * escape_swell >> 12) + 0x1000;
                s += escape_swell;
                escape_grid[i][j].xy.vx = (x * s >> 12) + 0xA0;
                escape_grid[i][j].xy.vy = ((i * 8 - 0x78) * s >> 12) + 0x78;
            }
        }
        for (k = 0; k < 840; k++) {
            *(DVECTOR *)&escape_tiles[k].poly[escape_buffer].x0 = escape_tiles[k].corner[0]->xy;
            *(DVECTOR *)&escape_tiles[k].poly[escape_buffer].x1 = escape_tiles[k].corner[1]->xy;
            *(DVECTOR *)&escape_tiles[k].poly[escape_buffer].x2 = escape_tiles[k].corner[2]->xy;
            *(DVECTOR *)&escape_tiles[k].poly[escape_buffer].x3 = escape_tiles[k].corner[3]->xy;
        }
    } else if ((frame -= 30) < 30) {
        z = ReadGeomScreen() * 4;
        for (i = 0; i < 840; i++) {
            sc->v[0].vx = escape_tiles[i].corner[0]->xy.vx - 0xA0;
            sc->v[0].vy = escape_tiles[i].corner[0]->xy.vy - 0x78;
            sc->v[0].vz = 0;
            sc->v[1].vx = escape_tiles[i].corner[1]->xy.vx - 0xA0;
            sc->v[1].vy = escape_tiles[i].corner[1]->xy.vy - 0x78;
            sc->v[1].vz = 0;
            sc->v[2].vx = escape_tiles[i].corner[2]->xy.vx - 0xA0;
            sc->v[2].vy = escape_tiles[i].corner[2]->xy.vy - 0x78;
            sc->v[2].vz = 0;
            sc->v[3].vx = escape_tiles[i].corner[3]->xy.vx - 0xA0;
            sc->v[3].vy = escape_tiles[i].corner[3]->xy.vy - 0x78;
            sc->v[3].vz = 0;
            sc->mid.vx = (sc->v[0].vx + sc->v[1].vx + sc->v[2].vx + sc->v[3].vx) >> 2;
            sc->mid.vy = (sc->v[0].vy + sc->v[1].vy + sc->v[2].vy + sc->v[3].vy) >> 2;
            sc->v[0].vx -= sc->mid.vx;
            sc->v[0].vy -= sc->mid.vy;
            sc->v[1].vx -= sc->mid.vx;
            sc->v[1].vy -= sc->mid.vy;
            sc->v[2].vx -= sc->mid.vx;
            sc->v[2].vy -= sc->mid.vy;
            sc->v[3].vx -= sc->mid.vx;
            sc->v[3].vy -= sc->mid.vy;
            escape_tiles[i].pos.vx += escape_tiles[i].vel.vx;
            escape_tiles[i].pos.vy += escape_tiles[i].vel.vy;
            escape_tiles[i].pos.vz += escape_tiles[i].vel.vz;
            escape_tiles[i].vel.vz -= escape_tiles[i].vel.vz >> 4;
            escape_tiles[i].vel.vy += 4;
            RotMatrixYXZ(&escape_tiles[i].rot, m);
            ScaleMatrix(m, &escape_tile_scale);
            m->t[0] = (sc->mid.vx << 2) + escape_tiles[i].pos.vx;
            m->t[1] = (sc->mid.vy << 2) + escape_tiles[i].pos.vy;
            m->t[2] = z + escape_tiles[i].pos.vz;
            SetRotMatrix(m);
            SetTransMatrix(m);
            RotTransPers4(&sc->v[0], &sc->v[1], &sc->v[2], &sc->v[3], (long *)&escape_tiles[i].poly[escape_buffer].x0,
                          (long *)&escape_tiles[i].poly[escape_buffer].x1, (long *)&escape_tiles[i].poly[escape_buffer].x2, (long *)&escape_tiles[i].poly[escape_buffer].x3,
                          &depth, &flag);
            escape_tiles[i].rot.vx += escape_tiles[i].spin.vx;
            escape_tiles[i].rot.vy += escape_tiles[i].spin.vy;
            escape_tiles[i].rot.vz += escape_tiles[i].spin.vz;
        }
    } else if ((frame -= 30) < 5)
        goto next;
    else {
        r->state = -1;
        return;
    }
    AddPrims(&D_801517C0->tail[5], &escape_tiles[0].poly[escape_buffer], &escape_tiles[839].poly[escape_buffer]);
next:
    escape_buffer ^= 1;
    r->frame++;
}
#else
INCLUDE_ASM("asm/magic/escape/nonmatchings/escape", escape_shatter_task);
#endif

/* Hides the actors and ends. */
void escape_hide_task(void)
{
    BattleTask *t = &D_80162978[D_8015169C];
    int i;

    D_800F8380 |= 7;
    for (i = 0; i < 10; i++)
        D_801518E4[i].flags25 |= 2;
    t->t.state = -1;
}

void escape_begin(int targets, int attacker)
{
    escape_init_tiles();
    escape_copy_screen();
    battle_task_start(escape_shatter_task);
    battle_task_start(escape_hide_task);
    battle_sound(0x20, 0x40, 0x5D);
}
