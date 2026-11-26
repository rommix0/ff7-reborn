/* MAGIC/DETHFO.BIN: 0x801B0000-0x801B0B5C, then its texture, sine table, model and sprite, and its two packet buffers.
 * Death Force (?) on the first target: the screen dims and a band of the texture waves over the middle of the screen
 * (166 one-line sprites shifted by a sine), at frame 21 a spinning model bursts from the target's hit bone throwing
 * puffs (a flipbook) round it, the target is hit at 55 and the screen comes back by 70. Sound 0x169.
 * Needs MASPSXFLAGS=--expand-div (its divides carry break checks). */

#include "magic.h"

/* A sprite as battle_draw_sprite draws it (battle_scene.c's BattleSprite, its texture corner and size as bytes). */
typedef struct {
    unsigned int xy;
    unsigned char u, v, w, h;
    unsigned int rgbc;
    unsigned int tpage_clut;
} BattleSprite;

/* Every task of the file sees its slot this way. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short rx, drx, ry, dry, rz, drz; /* the model's turn and its spin */
    short size;
    short spread; /* how far round pos the puffs start */
} DethfoTask;

#define DRAW ((BattleDraw *)0x1F800000)

MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
int rsin(int a);
int rcos(int a);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite(BattleSprite *s, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void func_80044A68(void *p, int dfe, int dtd, int tpage, RECT *tw); /* SetDrawMode */

extern volatile int D_800F8368; /* which frame's buffers */
/* The scene's far colour and how far it fades, 0x1000 dark. */
extern struct {
    unsigned char r, g, b, pad;
    short fade;
} D_800F5B70;

extern unsigned char dethfo_tim[]; /* the texture (a TIM) */
extern short dethfo_sine[]; /* sine, a quarter turn */
extern unsigned char dethfo_model[]; /* the model */
extern BattleSprite dethfo_puff; /* a puff */
extern unsigned char dethfo_packets0[0xC000], dethfo_packets1[0xC000]; /* the packets of the two frames */
extern void *dethfo_packet; /* the next free packet */
extern int *dethfo_flip; /* the flip task's record: ended by a word store */
extern int dethfo_target; /* the target */

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void dethfo_flip_task(void)
{
    dethfo_packet = !D_800F8368 ? dethfo_packets0 : dethfo_packets1;
    if (D_80162080 < 2)
        *dethfo_flip = -1;
}

void dethfo_begin(int targets, int arg);

void dethfo_start(int targets, int arg)
{
    dethfo_begin(targets, arg);
}

/* A puff: the sprite's 7 frames at pos, sized by size. */
void dethfo_puff_task(void)
{
    DethfoTask *t = (DethfoTask *)&D_80162978[D_8015169C];

    dethfo_puff.u = t->frame * 32;
    battle_place_scaled(&t->pos, t->size, -(t->size >> 4));
    dethfo_packet = battle_draw_sprite(&dethfo_puff, D_801517C0->ot, 12, dethfo_packet);
    if (t->frame >= 7)
        t->state = -1;
    if (D_80062D98)
        return;
    t->frame++;
}

/* The model spinning at the target, fading in over 8 frames and out from 16, throwing 4 puffs a frame for 20. */
void dethfo_model_task(void)
{
    DethfoTask *t = (DethfoTask *)&D_80162978[D_8015169C];
    DethfoTask *p;
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    BattleDraw *d;
    int i, spread, k;

    rot.vx = t->rx;
    rot.vy = t->ry;
    rot.vz = t->rz;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->size;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    d = DRAW;
    d->model = dethfo_model;
    DRAW->flags = 0x88;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    if (t->frame < 8)
        DRAW->shade = 0x1000 - t->frame * 512;
    else if (t->frame >= 16)
        DRAW->shade = (t->frame - 16) * 512;
    SetFarColor(0, 0, 0);
    dethfo_packet = battle_draw_part(d, D_801517C0->ot, 12, dethfo_packet);
    if (t->frame >= 24)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame < 20) {
        k = (t->spread << 12) / 350;
        spread = t->spread;
        for (i = 0; i < 4; i++) {
            p = (DethfoTask *)&D_80162978[battle_task_start(dethfo_puff_task)];
            p->pos = t->pos;
            p->pos.vx += rand() % (spread * 2) - spread;
            p->pos.vy += rand() % (spread * 2) - spread;
            p->pos.vz += rand() % (spread * 2) - spread;
            p->size = (short)(rand() % 4096 + 0x800) * k >> 12;
        }
    }
    t->rx += t->drx;
    t->ry += t->dry;
    t->rz += t->drz;
    t->frame++;
}

/* Sine of a 4096-step turn, from the quarter table. */
int dethfo_sin(int a)
{
    int r;

    a &= 0xFFF;
    if (a < 0x800) {
        if (a < 0x400)
            r = dethfo_sine[a];
        else
            r = dethfo_sine[0x800 - a];
    } else if (a < 0xC00)
        r = -dethfo_sine[a - 0x800];
    else
        r = -dethfo_sine[0x1000 - a];
    return r;
}

/* The wave: 166 one-line sprites of the texture down the screen, each shifted amp x the sine of phase (stepped by
 * step a line), in grey; then a draw mode setting the texture page for them. */
void dethfo_wave(int amp, int step, int phase, int grey)
{
    SPRT *p = dethfo_packet;
    int i, x, y, uv, rgb, wh, left;

    rgb = (grey << 16) + (grey << 8) + grey;
    y = 0;
    uv = 0x3FF00000;
    wh = 0x200A6;
    left = 77;
    for (i = 0; i < 166; i++) {
        if (amp) {
            x = amp * dethfo_sin(phase) >> 12;
            phase += step;
        } else
            x = 0;
        p->y0 = y++;
        *(int *)&p->u0 = uv;
        uv += 0x100;
        *(int *)&p->r0 = rgb;
        p->x0 = left + x;
        *(int *)&p->w = wh;
        setlen(p, 4);
        setcode(p, 0x66);
        addPrim(&D_801517C0->ot[4], p);
        p++;
    }
    func_80044A68(p, 0, 1, 0xAC, 0);
    addPrim(&D_801517C0->ot[4], p);
    dethfo_packet = (DR_MODE *)p + 1;
}

/* The effect's clock, 70 frames: the wave swelling then easing and swelling again, the screen dimming and back,
 * the model at 21 and the hit at 55. */
void dethfo_main_task(void)
{
    int amp, grey, phase, fade;
    DethfoTask *t = (DethfoTask *)&D_80162978[D_8015169C];
    DethfoTask *p;

    phase = t->frame << 7;
    if (t->frame < 21) {
        amp = rcos(t->frame * 51);
        amp = amp * 128 >> 12;
    } else if (t->frame >= 50) {
        amp = rsin((t->frame - 50) * 51);
        amp = amp * 256 >> 12;
    } else
        amp = 0;
    if (t->frame < 16)
        grey = t->frame * 8;
    else if (t->frame < 58)
        grey = 128;
    else
        grey = 128 - (t->frame - 58) * 10;
    if (t->frame == 21) {
        p = (DethfoTask *)&D_80162978[battle_task_start(dethfo_model_task)];
        p->pos = t->pos;
        p->drx = 0x84;
        p->dry = 0x30;
        p->rx = 0;
        p->ry = 0;
        p->rz = 0;
        p->drz = -0x52;
        p->size = (t->size << 12) / 800;
        p->spread = t->size;
    }
    dethfo_wave(amp, 32, phase, grey);
    if (t->frame < 12) {
        D_800F5B70.r = D_800F5B70.g = D_800F5B70.b = 0;
        fade = t->frame << 8;
    } else if (t->frame >= 62)
        fade = 0xC00 - (t->frame - 62) * 384;
    else
        fade = 0xC00;
    if (t->frame >= 70) {
        fade = 0;
        t->state = -1;
    }
    D_800F5B70.fade = fade;
    if (D_80062D98)
        return;
    if (t->frame == 55)
        battle_queue_target_hit(dethfo_target);
    t->frame++;
}

/* Starts the clock at the target's hit bone, its size from the target's. */
void dethfo_begin_task(void)
{
    DethfoTask *t;
    int size;

    t = (DethfoTask *)&D_80162978[D_8015169C];
    t->state = -1;
    t = (DethfoTask *)&D_80162978[battle_task_start(dethfo_main_task)];
    battle_bone_position(dethfo_target, D_801518E4[dethfo_target].bone[0], &t->pos);
    size = D_801518E4[dethfo_target].size + 0x180;
    if (size > 0x76C)
        size = 0x76C;
    t->size = size;
}

/* The first of the targets takes it. */
void dethfo_begin(int targets, int arg)
{
    int i, n;

    dethfo_flip = (int *)&D_80162978[battle_task_start(dethfo_flip_task)];
    battle_queue_tim(dethfo_tim, 0, 0, 0);
    for (i = 0, n = 0; i < 10; i++)
        if (targets >> i & 1)
            if (++n == 1)
                dethfo_target = i;
    battle_task_start(dethfo_begin_task);
    battle_sound(0x20, battle_pan_of_targets(targets), 0x169);
}
