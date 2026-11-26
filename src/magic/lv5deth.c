/* MAGIC/LV5DETH.BIN, Level 5 Death: 0x801B0000-0x801B05E0, then its texture, model, sprite set and the two packet
 * buffers. Its texture is queued; on each target (2 frames apart) a model and a flipbook of sprites rise from the
 * target's bone for 45 frames, the flipbook hitting the target on frame 35, while the scene fades dark and back when
 * the last flipbook ends. Sound 0xAA, panned to each target. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* The model or the flipbook at a target's bone: scale is its size there, target the one to hit. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short scale, target;
} Lv5Shape;

/* The scene's fade: in over 8 frames, held while flipbooks run, then out from the frame (end) the last one ended. */
typedef struct {
    short state, frame;
    short pad4[5];
    short end;
} Lv5Fade;

#define DRAW ((BattleDraw *)0x1F800000)

MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, void *p);
void battle_queue_tim(void *tim, short page, short x, short y);
int battle_pan_of(SVECTOR *v);

/* BATTLE.X's screen fade: its colour and how far it fades. */
typedef struct {
    unsigned char r, g, b, pad;
    short fade;
} BattleFade;
extern BattleFade D_800F5B70;

extern unsigned char lv5deth_tim[];       /* the texture (a TIM) */
extern unsigned char lv5deth_model[];       /* the model */
extern BattleSpriteSet lv5deth_sprites;       /* the flipbook */
extern unsigned char lv5deth_packets0[0xC000], lv5deth_packets1[0xC000]; /* the packets of the two frames */
extern void *lv5deth_packet;                 /* the next free packet */
extern int *lv5deth_flip;                  /* the flip task's record: ended by a word store */
extern int lv5deth_running;                   /* flipbooks still running */

void lv5deth_begin(int targets, int arg);
void lv5deth_model_task(void);

/* Picks the frame's packet buffer; ends when it's the last task running. */
void lv5deth_flip_task(void)
{
    lv5deth_packet = !D_800F8368 ? lv5deth_packets0 : lv5deth_packets1;
    if (D_80162080 < 2)
        *lv5deth_flip = -1;
}

void lv5deth_start(int targets, int arg)
{
    lv5deth_begin(targets, arg);
}
#ifdef NON_MATCHING
/* One register: the game keeps the frame in v1 into the shade, this C copies it to a0 first (a dozen forms tried). The
 * unused locals give the game's frame size. */
void lv5deth_model_task(void)
void lv5deth_model_task(void)
{
    Lv5Shape *t = (Lv5Shape *)&D_80162978[D_8015169C];
    BattleDraw *d = DRAW;
    MATRIX m;
    SVECTOR a, b;

    battle_place_scaled(&t->pos, t->scale, -(t->scale >> 3));
    d->model = lv5deth_model;
    d->flags = 0x88;
    d->uv = 0;
    d->shade = 0x800;
    d->tpage = 0;
    d->clut = 0;
    if (t->frame < 8)
        d->shade = 0x1000 - t->frame * 256;
    else if (t->frame >= 37)
        d->shade = (t->frame << 8) - 0x1D00;
    SetFarColor(0, 0, 0);
    lv5deth_packet = battle_draw_part(d, D_801517C0->ot, 12, lv5deth_packet);
    if (t->frame >= 45)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}
#else
INCLUDE_ASM("asm/magic/lv5deth/nonmatchings/lv5deth", lv5deth_model_task);
#endif

void lv5deth_sprites_task(void)
{
    Lv5Shape *t = (Lv5Shape *)&D_80162978[D_8015169C];
    unsigned char c;

    lv5deth_sprites.frame = t->frame & 7;
    if (t->frame < 8)
        c = t->frame * 16;
    else if (t->frame >= 37)
        c = 0x80 - (t->frame - 37) * 16;
    else
        c = 0x80;
    lv5deth_sprites.r = lv5deth_sprites.g = lv5deth_sprites.b = c;
    battle_place_scaled(&t->pos, t->scale, -(t->scale >> 2));
    lv5deth_packet = battle_draw_sprite_set(&lv5deth_sprites, D_801517C0->ot, 12, lv5deth_packet);
    if (t->frame >= 45) {
        t->state = -1;
        lv5deth_running--;
    }
    if (D_80062D98)
        return;
    if (t->frame == 35)
        battle_queue_target_hit(t->target);
    t->frame++;
}

void lv5deth_fade_task(void)
{
    Lv5Fade *t = (Lv5Fade *)&D_80162978[D_8015169C];
    int fade;

    if (t->frame < 8) {
        D_800F5B70.r = D_800F5B70.g = D_800F5B70.b = 0;
        fade = t->frame * 320;
    } else if (lv5deth_running <= 0) {
        if (!t->end)
            t->end = t->frame;
        fade = 0xA00 - (t->frame - t->end) * 320;
    } else {
        fade = 0xA00;
    }
    if (t->frame >= 53) {
        fade = 0;
        t->state = -1;
    }
    D_800F5B70.fade = fade;
    if (!D_80062D98)
        t->frame++;
}

void lv5deth_target(int target, int arg)
{
    Lv5Shape *s, *m;

    s = (Lv5Shape *)&D_80162978[battle_task_start(lv5deth_sprites_task)];
    battle_bone_position(target, D_801518E4[target].bone[0], &s->pos);
    s->scale = 0x1CCC;
    s->target = target;
    m = (Lv5Shape *)&D_80162978[battle_task_start(lv5deth_model_task)];
    m->pos = s->pos;
    m->scale = 0x13DC;
    battle_sound(0x20, battle_pan_of(&s->pos), 0xAA);
}

void lv5deth_begin(int targets, int arg)
{
    int i, n;

    lv5deth_flip = (int *)&D_80162978[battle_task_start(lv5deth_flip_task)];
    battle_queue_tim(lv5deth_tim, 0, 0, 0);
    ((Lv5Fade *)&D_80162978[battle_task_start(lv5deth_fade_task)])->end = 0;
    battle_each_target(targets, arg, 2, lv5deth_target);
    for (n = i = 0; i < 10; i++)
        if (targets >> i & 1)
            n++;
    lv5deth_running = n;
}
