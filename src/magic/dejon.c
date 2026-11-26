/* MAGIC/DEJON.BIN: 0x801B0000-0x801B0E24, then its texture, the palette's colours, sprites, model and draw records,
 * and past the file its palettes and packet buffers. A hole opens on the ground at the targets' middle (two sprites,
 * its palette cycled), sparks are drawn in to it for 30 frames and a ring turns over it; at frame 20 each target
 * still standing sinks into it, shrinking to nothing, and is left there. Sound 0x4F. */

#include "magic.h"

/* A sprite as battle_draw_sprite draws it (battle_scene.c's BattleSprite, its texture corner, size and colour as
 * bytes). */
typedef struct {
    unsigned int xy;
    unsigned char u, v, w, h;
    unsigned char r, g, b, code;
    unsigned int tpage_clut;
} BattleSprite;

/* battle_scene.c's BattleSpriteSet. */
typedef struct {
    unsigned char *data;
    unsigned int rgbc;
    unsigned short frame, clut;
} BattleSpriteSet;

/* Every task of the file sees its slot this way. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short scale; /* a spark's size; a target's own scale as it started */
    short actor;
} DejonTask;

MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite(BattleSprite *s, unsigned int *ot, int shift, POLY_FT4 *p);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_queue_load_image(RECT *rect, void *p);
void battle_actor_ready(unsigned char actor);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
int rsin(int a);

extern short D_801517B4; /* the actors still standing, a bit each */

extern unsigned char dejon_tim[]; /* the texture (a TIM) */
extern unsigned short dejon_colors[15]; /* the texture's palette, colours 1-15: cycled */
extern BattleSpriteSet dejon_hole0, dejon_hole1; /* the hole */
extern MATRIX dejon_hole_matrix; /* the hole lying on the ground: its tilt set each frame */
extern RECT dejon_palette_rect; /* where the hole's palette goes */
extern BattleSprite dejon_spark; /* a spark */
extern SVECTOR dejon_ring_rot; /* the ring's turn */
extern VECTOR dejon_ring_scale; /* the ring's scale */
extern BattleDraw dejon_ring_draw; /* the ring */
extern unsigned short dejon_palettes[15][16]; /* the hole's palette each frame of its cycle */
extern int dejon_targets; /* the targets */
extern SVECTOR dejon_middle; /* their middle */
extern unsigned char dejon_packets[2][0x10000]; /* the packets of this frame and the last */
extern void *dejon_packet; /* the next free packet */

void dejon_begin(int targets, int arg);
void dejon_hole_task(void);
void dejon_ring_task(void);

void dejon_start(int targets, int arg)
{
    dejon_begin(targets, arg);
}

/* The hole: opens over 20 frames, holds 40, closes over 10, its palette cycling. */
#ifdef NON_MATCHING
/* Block order: the game keeps the closing branch ahead of the end (jumping over it); GCC here puts the end first. */
void dejon_hole_task(void)
{
    DejonTask *t = (DejonTask *)&D_80162978[D_8015169C];
    MATRIX m;
    int n, open;

    n = t->frame;
    if (n < 20)
        open = n * 0x2500 / 20;
    else if ((n -= 20) < 40)
        open = 0x2500;
    else if ((n -= 40) < 10)
        open = -(n * 0x2500) / 10 + 0x2500;
    else {
        t->state = -1;
        return;
    }
    dejon_hole_matrix.m[2][1] = dejon_hole_matrix.m[0][0] = open;
    dejon_hole_matrix.m[1][2] = -open;
    dejon_hole_matrix.t[1] = 0;
    dejon_hole_matrix.t[0] = t->pos.vx;
    dejon_hole_matrix.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &dejon_hole_matrix, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    dejon_packet = battle_draw_sprite_set(&dejon_hole1, D_801517C0->ot, 12, dejon_packet);
    dejon_packet = battle_draw_sprite_set(&dejon_hole0, D_801517C0->ot, 12, dejon_packet);
    battle_queue_load_image(&dejon_palette_rect, dejon_palettes[(short)(t->frame % 15)]);
    if (D_80062D98)
        return;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/dejon/nonmatchings/dejon", dejon_hole_task);
#endif

/* A spark drawn in to the hole, bobbing, 27 frames. */
void dejon_spark_task(void)
{
    DejonTask *t = (DejonTask *)&D_80162978[D_8015169C];
    SVECTOR p;
    int n, grey;

    n = t->frame;
    if (n < 2) {
        grey = n << 6;
        goto set;
    }
    if ((n -= 2) < 25) {
        grey = 0x80;
    set:
        dejon_spark.r = dejon_spark.g = dejon_spark.b = grey;
    } else {
        t->state = -1;
        return;
    }
    p.vx = t->pos.vx;
    p.vy = t->pos.vy - (rsin((t->frame << 11) / 27) * 1000 >> 12);
    p.vz = t->pos.vz;
    battle_place_scaled(&p, t->scale, 0);
    dejon_packet = battle_draw_sprite(&dejon_spark, D_801517C0->ot, 12, dejon_packet);
    if (D_80062D98)
        return;
    t->frame++;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
}

/* The ring turning over the hole: grows over 20 frames, holds 30, fades over 10. */
#ifdef NON_MATCHING
/* Block order and a merged store: the game keeps each branch's stores and the end last; GCC here shares the fade's
 * store and puts the end ahead of the fading branch. */
void dejon_ring_task(void)
{
    DejonTask *t = (DejonTask *)&D_80162978[D_8015169C];
    MATRIX m, out;
    int n;

    n = t->frame;
    if (n < 20) {
        dejon_ring_draw.shade = 0x80;
        dejon_ring_scale.vx = dejon_ring_scale.vz = (n * 3 << 12) / 20;
    } else if ((n -= 20) < 30) {
        dejon_ring_scale.vx = dejon_ring_scale.vz = 0x3000;
        dejon_ring_draw.shade = 0x80;
    } else if ((n -= 30) < 10) {
        dejon_ring_scale.vx = dejon_ring_scale.vz = 0x3000;
        dejon_ring_draw.shade = -(n << 7) / 10 + 0x80;
    } else {
        t->state = -1;
        return;
    }
    dejon_ring_rot.vy = t->frame * 32;
    RotMatrixYXZ(&dejon_ring_rot, &m);
    ScaleMatrix(&m, &dejon_ring_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = 0;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &out);
    SetRotMatrix(&out);
    SetTransMatrix(&out);
    dejon_packet = battle_draw_part(&dejon_ring_draw, D_801517C0->ot, 12, dejon_packet);
    if (D_80062D98)
        return;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/dejon/nonmatchings/dejon", dejon_ring_task);
#endif

/* A target sinking into the hole and shrinking for 30 frames; then it is put at the hole's middle at its own scale
 * (hidden by its state) and its turn handed back. */
void dejon_sink_task(void)
{
    DejonTask *t = (DejonTask *)&D_80162978[D_8015169C];

    if (D_80062D98)
        return;
    if (t->frame >= 30) {
        D_801518E4[t->actor].node.pos = t->pos;
        D_801518E4[t->actor].scale = t->scale;
        battle_actor_ready(t->actor);
        t->state = -1;
        return;
    }
    D_801518E4[t->actor].scale = t->scale + -t->scale * t->frame / 30;
    D_801518E4[t->actor].node.pos.vx += t->vel.vx;
    D_801518E4[t->actor].node.pos.vy += t->vel.vy;
    D_801518E4[t->actor].node.pos.vz += t->vel.vz;
    t->frame++;
}

/* The effect's clock, 30 frames: the hole, 3 sparks a frame, the ring at 2, the targets sinking from 20. */
void dejon_main_task(void)
{
    DejonTask *t = (DejonTask *)&D_80162978[D_8015169C];
    DejonTask *p;
    int i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        p = (DejonTask *)&D_80162978[battle_task_start(dejon_hole_task)];
        p->pos = dejon_middle;
    }
    if (t->frame >= 0 && t->frame < 30) {
        for (i = 0; i < 3;) {
            i++;
            p = (DejonTask *)&D_80162978[battle_task_start(dejon_spark_task)];
            p->pos.vx = dejon_middle.vx + rand() % 10000 - 5000;
            p->pos.vy = -rand() % 5000;
            p->pos.vz = dejon_middle.vz + rand() % 10000 - 5000;
            p->vel.vx = (dejon_middle.vx - p->pos.vx) / 27;
            p->vel.vy = -p->pos.vy / 27;
            p->vel.vz = (dejon_middle.vz - p->pos.vz) / 27;
            p->scale = rand() % 3328 + 0x500;
        }
    }
    if (t->frame == 2) {
        p = (DejonTask *)&D_80162978[battle_task_start(dejon_ring_task)];
        p->pos = dejon_middle;
        p->pos.vy = 0;
    }
    if (t->frame == 20) {
        for (i = 0; i < 10; i++) {
            if (!(dejon_targets >> i & 1) || !(D_801517B4 >> i & 1))
                continue;
            p = (DejonTask *)&D_80162978[battle_task_start(dejon_sink_task)];
            p->pos = D_801518E4[i].node.pos;
            p->scale = D_801518E4[i].scale;
            p->actor = i;
            p->vel.vx = (dejon_middle.vx - p->pos.vx) / 30;
            p->vel.vy = (dejon_middle.vy - p->pos.vy) / 30;
            p->vel.vz = (dejon_middle.vz - p->pos.vz) / 30;
        }
    }
    if (t->frame == 30)
        t->state = -1;
    t->frame++;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void dejon_flip_task(void)
{
    DejonTask *t = (DejonTask *)&D_80162978[D_8015169C];

    dejon_packet = dejon_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void dejon_begin(int targets, int arg)
{
    int i, j;
    unsigned short c, *color;

    battle_task_start(dejon_flip_task);
    dejon_targets = targets;
    battle_targets_middle(targets, &dejon_middle);
    color = dejon_colors;
    for (i = 0; i < 15; i++) {
        c = *color++;
        dejon_palettes[i][0] = 0;
        for (j = 0; j < 15; j++)
            dejon_palettes[j][(j + i) % 15 + 1] = c;
    }
    battle_queue_tim(dejon_tim, 0, 0, 0);
    battle_task_start(dejon_main_task);
    battle_sound(0x20, 0x40, 0x4F);
}
