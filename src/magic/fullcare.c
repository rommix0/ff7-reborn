/* MAGIC/FULLCARE.BIN, Full Cure: 0x801B0000-0x801B10DC, then its texture and models to 0x801C4994, then bss. On each
 * target the fog goes black, rings spread on the ground, motes rise and sparks swirl up, then a disc whose palette
 * cycles fades; the hit at frame 35, sound 0x1FE panned to the targets. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* A target's task and the tasks it starts: they draw at its hit bone. The target's task keeps its target in state. */
typedef struct {
    short state, frame;
    SVECTOR pos;
} FullcareTask;

/* A mote of the pool (28 bytes): a sprite that rises (rise slowing) or swirls radius out from pos, turned by rot. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR rot; /* a rising mote's vy is its rise, slowing */
    short scale;
    short radius;
    short rise;
    short pad1A;
} FullcareMote;

/* The swirling mote's point, in the scratchpad (fullcare_swirl_scratch). */
typedef struct {
    SVECTOR v;
    MATRIX m;
} FullcareSwirl;

/* battle_draw_sprite's sprite as this file lays it out. */
typedef struct {
    short x, y;
    unsigned char u, v, w, h;
    unsigned char r, g, b, code;
    unsigned short tpage, clut;
} FullcareSprite;

extern struct {
    unsigned char r, g, b;
} D_800F5B70; /* the fog's colour */

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_queue_load_image(RECT *rect, void *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite(FullcareSprite *s, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_ease_start(int to, int n);
int rand(void);
int rsin(int a);
int rcos(int a);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);

extern unsigned char fullcare_tim[];       /* the texture */
extern unsigned short fullcare_palette[16];    /* its palette */
extern BattleDraw fullcare_ring_draw;            /* a ring */
extern MATRIX fullcare_ring_m;                /* its placing: flat on the ground, scaled */
extern MATRIX *fullcare_ring_scratch;               /* the scratchpad */
extern FullcareSprite fullcare_rise_sprite;        /* a rising mote */
extern FullcareSprite fullcare_swirl_sprite;        /* a swirling one */
extern FullcareSwirl *fullcare_swirl_scratch;        /* the scratchpad */
extern BattleDraw fullcare_disc_draw;            /* the disc */
extern MATRIX fullcare_disc_m;                /* its placing */
extern RECT fullcare_palette_rect;                  /* where its palette goes in VRAM */
extern int fullcare_palette_turn;                   /* the palette's turn while paused */
extern MATRIX *fullcare_disc_scratch;               /* the scratchpad */
extern unsigned char fullcare_packets[2][0x10000]; /* past the file: the packets of this frame and the last */
extern POLY_FT4 *fullcare_packet;             /* the next free packet */
extern unsigned short fullcare_palettes[16][16]; /* the palette turned by 0-15 */
extern FullcareMote fullcare_motes[200];     /* the pool */
extern void (*fullcare_mote_fns[200])(FullcareMote *m); /* each mote's function, 0 free */

void fullcare_begin(int targets, int arg);

void fullcare_start(int targets, int arg)
{
    fullcare_begin(targets, arg);
}

void fullcare_pool_clear(void)
{
    int i;

    for (i = 0; i < 200; i++)
        fullcare_mote_fns[i] = 0;
}

FullcareMote *fullcare_pool_new(void (*fn)(FullcareMote *m))
{
    int i;

    for (i = 0; i < 200; i++) {
        if (!fullcare_mote_fns[i]) {
            fullcare_mote_fns[i] = fn;
            fullcare_motes[i].state = 0;
            fullcare_motes[i].frame = 0;
            return &fullcare_motes[i];
        }
    }
    return 0;
}

/* Runs the pool; ends once it's empty and the last task. */
void fullcare_pool_task(void)
{
    FullcareTask *t = (FullcareTask *)&D_80162978[D_8015169C];
    int i, live = 0;

    for (i = 0; i < 200; i++) {
        if (!fullcare_mote_fns[i])
            continue;
        fullcare_mote_fns[i](&fullcare_motes[i]);
        if (fullcare_motes[i].state == -1)
            fullcare_mote_fns[i] = 0;
        else
            live++;
    }
    if (!live && D_80162080 < 2)
        t->state = -1;
}

/* A ring on the ground: grows from 0x80 to 0x800 over 15 frames. */
void fullcare_ring_task(void)
{
    FullcareTask *t = (FullcareTask *)&D_80162978[D_8015169C];
    int s;

    if (t->frame < 15) {
        s = (t->frame << 12) / 15;
        fullcare_ring_m.m[0][0] = fullcare_ring_m.m[1][2] = fullcare_ring_m.m[2][1] = 0x80 + (0x780 * s >> 12);
        fullcare_ring_draw.shade = s;
    } else {
        t->state = -1;
        return;
    }
    fullcare_ring_m.t[0] = t->pos.vx;
    fullcare_ring_m.t[1] = 0;
    fullcare_ring_m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &fullcare_ring_m, fullcare_ring_scratch);
    SetRotMatrix(fullcare_ring_scratch);
    SetTransMatrix(fullcare_ring_scratch);
    SetFarColor(0, 0, 0);
    fullcare_packet = battle_draw_part(&fullcare_ring_draw, D_801517C0->ot, 12, fullcare_packet);
    if (!D_80062D98)
        t->frame++;
}

/* A ring every 5 frames for 30. */
void fullcare_rings_task(void)
{
    FullcareTask *t = (FullcareTask *)&D_80162978[D_8015169C];

    if (D_80062D98)
        return;
    if (!(t->frame % 5))
        ((FullcareTask *)&D_80162978[battle_task_start(fullcare_ring_task)])->pos = t->pos;
    if (++t->frame >= 30)
        t->state = -1;
}

/* A rising mote: holds 10 frames, fades over 5. */
void fullcare_rise_mote(FullcareMote *m)
{
    int f = m->frame;

    if (f < 10) {
        fullcare_rise_sprite.r = fullcare_rise_sprite.g = fullcare_rise_sprite.b = 0x80;
    } else if ((f -= 10) < 5) {
        fullcare_rise_sprite.r = fullcare_rise_sprite.g = fullcare_rise_sprite.b = 0x80 + (-0x80 * ((f << 12) / 5) >> 12);
    } else {
        m->state = -1;
        return;
    }
    battle_place_scaled(&m->pos, m->scale, 0);
    fullcare_packet = battle_draw_sprite(&fullcare_rise_sprite, D_801517C0->ot, 12, fullcare_packet);
    if (!D_80062D98) {
        m->frame++;
        m->pos.vy += m->rot.vy;
        m->rot.vy = m->rot.vy * 31 >> 5;
    }
}

/* Three rising motes a frame for 20, up to 1000 out. */
void fullcare_rise_motes_task(void)
{
    FullcareTask *t = (FullcareTask *)&D_80162978[D_8015169C];
    FullcareMote *m;
    int i, r, a;

    if (D_80062D98)
        return;
    for (i = 0; i < 3; i++) {
        m = fullcare_pool_new(fullcare_rise_mote);
        r = rand() % 1000;
        a = rand() & 0xFFF;
        m->pos.vx = t->pos.vx + (r * rsin(a) >> 12);
        m->pos.vy = 0;
        m->pos.vz = t->pos.vz + (r * rcos(a) >> 12);
        m->rot.vy = -(rand() % 200 + 200);
        m->scale = rand() % 1024 + 0x400;
    }
    if (++t->frame >= 20)
        t->state = -1;
}

/* A swirling mote: fades in over 5 frames, holds 25, fades over 5, rising as it turns. */
void fullcare_swirl_mote(FullcareMote *m)
{
    int f = m->frame;

    if (f < 5) {
        fullcare_swirl_sprite.r = fullcare_swirl_sprite.g = fullcare_swirl_sprite.b = ((f << 12) / 5) >> 5;
    } else if ((f -= 5) < 25) {
        fullcare_swirl_sprite.r = fullcare_swirl_sprite.g = fullcare_swirl_sprite.b = 0x80;
    } else if ((f -= 25) < 5) {
        fullcare_swirl_sprite.r = fullcare_swirl_sprite.g = fullcare_swirl_sprite.b = 0x80 + (-0x80 * ((f << 12) / 5) >> 12);
    } else {
        m->state = -1;
        return;
    }
    RotMatrixYXZ(&m->rot, &fullcare_swirl_scratch->m);
    fullcare_swirl_scratch->v.vx = m->radius;
    fullcare_swirl_scratch->v.vy = fullcare_swirl_scratch->v.vz = 0;
    ApplyMatrixSV(&fullcare_swirl_scratch->m, &fullcare_swirl_scratch->v, &fullcare_swirl_scratch->v);
    fullcare_swirl_scratch->v.vx += m->pos.vx;
    fullcare_swirl_scratch->v.vy += m->pos.vy;
    fullcare_swirl_scratch->v.vz += m->pos.vz;
    battle_place_scaled(&fullcare_swirl_scratch->v, m->scale, 0);
    fullcare_packet = battle_draw_sprite(&fullcare_swirl_sprite, D_801517C0->ot, 12, fullcare_packet);
    if (!D_80062D98) {
        m->frame++;
        m->pos.vy += m->rise;
        m->rot.vx += 0x12;
        m->rot.vy += 0x45;
        m->rot.vz += 0x78;
    }
}

/* Three swirling motes a frame for 20, 500-3000 out and 3000 up. */
void fullcare_swirl_motes_task(void)
{
    FullcareTask *t = (FullcareTask *)&D_80162978[D_8015169C];
    FullcareMote *m;
    int i, r, a;

    if (D_80062D98)
        return;
    for (i = 0; i < 3; i++) {
        m = fullcare_pool_new(fullcare_swirl_mote);
        r = rand() % 2500 + 500;
        a = rand() & 0xFFF;
        m->pos.vx = t->pos.vx + (r * rsin(a) >> 12);
        m->pos.vy = -3000;
        m->pos.vz = t->pos.vz + (r * rcos(a) >> 12);
        m->rot.vx = rand() & 0xFFF;
        m->rot.vy = rand() & 0xFFF;
        m->rot.vz = rand() & 0xFFF;
        m->scale = rand() % 1024 + 0x400;
        m->radius = rand() % 190 + 10;
        m->rise = rand() % 50 + 35;
    }
    if (++t->frame >= 20)
        t->state = -1;
}

/* The disc: fades in over 10 frames, then over 40 shrinks in x and z, fading out over the last 20; its palette turns
 * a step a frame. */
void fullcare_disc_task(void)
{
    FullcareTask *t = (FullcareTask *)&D_80162978[D_8015169C];
    int f = t->frame;
    int s;

    if (f < 10) {
        s = (f << 12) / 10;
        fullcare_disc_m.m[0][0] = fullcare_disc_m.m[2][2] = 0x1000;
        fullcare_disc_draw.shade = 0x1000 - s;
    } else if ((f -= 10) < 40) {
        s = (f << 12) / 40;
        fullcare_disc_m.m[0][0] = fullcare_disc_m.m[2][2] = 0x1000 + (-0x1000 * s >> 12);
        if (f < 20) {
            fullcare_disc_draw.shade = 0;
        } else {
            s = ((f - 20) << 12) / 20;
            fullcare_disc_draw.shade = s;
        }
    } else {
        t->state = -1;
        return;
    }
    fullcare_disc_m.t[0] = t->pos.vx;
    fullcare_disc_m.t[1] = 0;
    fullcare_disc_m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &fullcare_disc_m, fullcare_disc_scratch);
    SetRotMatrix(fullcare_disc_scratch);
    SetTransMatrix(fullcare_disc_scratch);
    SetFarColor(0, 0, 0);
    fullcare_packet = battle_draw_part(&fullcare_disc_draw, D_801517C0->ot, 12, fullcare_packet);
    if (!D_80062D98) {
        battle_queue_load_image(&fullcare_palette_rect, fullcare_palettes[++t->frame & 15]);
        return;
    }
    battle_queue_load_image(&fullcare_palette_rect, fullcare_palettes[fullcare_palette_turn & 15]);
    fullcare_palette_turn++;
}

/* A target's: the fog to black, then rings, rising motes, swirling ones and the disc; the hit at frame 35, the fog back
 * at 75. */
void fullcare_target_task(void)
{
    FullcareTask *t = (FullcareTask *)&D_80162978[D_8015169C];
    FullcareTask *c;

    if (D_80062D98)
        return;
    if (!t->frame) {
        D_800F5B70.r = 0;
        D_800F5B70.g = 0;
        D_800F5B70.b = 0;
        battle_ease_start(0x800, 5);
    }
    if (t->frame == 5) {
        c = (FullcareTask *)&D_80162978[battle_task_start(fullcare_rings_task)];
        c->pos = t->pos;
    }
    if (t->frame == 10) {
        c = (FullcareTask *)&D_80162978[battle_task_start(fullcare_rise_motes_task)];
        c->pos = t->pos;
    }
    if (t->frame == 15) {
        c = (FullcareTask *)&D_80162978[battle_task_start(fullcare_swirl_motes_task)];
        c->pos = t->pos;
    }
    if (t->frame == 25) {
        c = (FullcareTask *)&D_80162978[battle_task_start(fullcare_disc_task)];
        c->pos = t->pos;
    }
    if (t->frame == 35)
        battle_queue_target_hit(t->state);
    if (t->frame == 75) {
        battle_ease_start(0, 5);
        if (t->frame == 75)
            t->state = -1;
    }
    t->frame++;
}

void fullcare_target(int target, int arg)
{
    FullcareTask *t = (FullcareTask *)&D_80162978[battle_task_start(fullcare_target_task)];

    t->state = target;
    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
}

/* Swaps the packet buffers each frame; ends when it and the pool are the last tasks running. */
void fullcare_flip_task(void)
{
    FullcareTask *t = (FullcareTask *)&D_80162978[D_8015169C];

    fullcare_packet = (POLY_FT4 *)fullcare_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 3)
        t->state = -1;
}

void fullcare_turn_palettes(void)
{
    unsigned short *clut = fullcare_palette;
    int i, j;

    for (i = 0; i < 16; i++)
        for (j = 0; j < 16; j++)
            fullcare_palettes[i][j] = clut[(j + i) & 15];
}

void fullcare_begin(int targets, int arg)
{
    battle_queue_tim(fullcare_tim, 0, 0, 0);
    fullcare_turn_palettes();
    battle_task_start(fullcare_flip_task);
    fullcare_pool_clear();
    battle_task_start(fullcare_pool_task);
    battle_each_target(targets, arg, 0, fullcare_target);
    battle_sound(0x20, battle_pan_of_targets(targets), 0x1FE);
}
