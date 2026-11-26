/* MAGIC/DRAGONN.BIN: 0x801B0000-0x801B0B20, then its texture, models, sprites and the packet buffers. On the first
 * target a glowing sprite and a ring under it swell for 12 frames, hold and shrink from 40, while 4 models shrink away
 * and 4 others grow in on frames the file lists; the hit at 55. Sound 0x130 panned to the targets. GCC 2.6.3, ASPSX
 * 2.21, -G0. */

#include "magic.h"

/* The effect's pieces: the timeline (n the next of the 8 models to start, the scales and steps it hands them), a glow
 * that swells to full over 12 frames and shrinks from 40, a model that turns as it shrinks or grows. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short rz, drz;
    short scale, dscale; /* the glow's: full and its step in */
    short scale2, dscale2; /* the glow's: its size and its step out */
    short n;
} DragonnTask;

#define DRAW ((BattleDraw *)0x1F800000)

MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *battle_place_under_camera(SVECTOR *pos, int dist, MATRIX *m);
unsigned int *battle_draw_sprite_set(void *set, unsigned int *ot, int shift, unsigned int *p);
void battle_queue_tim(void *tim, short page, short x, short y);

extern unsigned char dragonn_tim[]; /* the texture (a TIM) */
extern unsigned char dragonn_ring_model[]; /* the ring */
extern unsigned char dragonn_glow_sprites[]; /* the glow's sprite set */
extern unsigned char *dragonn_shrink_models[4]; /* the models that shrink away */
extern unsigned char *dragonn_grow_models[4]; /* the models that grow in */
extern short dragonn_model_frames[8]; /* the frames the 8 models start on */
extern unsigned char dragonn_packets0[0xC000], dragonn_packets1[0xC000]; /* the packets of this frame and the last */
extern unsigned int *dragonn_packet; /* the next free packet */
extern int *dragonn_flip; /* the flip task's record */
extern int dragonn_target; /* the first target */

void dragonn_setup(int targets, int attacker);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void dragonn_flip_task(void)
{
    dragonn_packet = !D_800F8368 ? (unsigned int *)dragonn_packets0 : (unsigned int *)dragonn_packets1;
    if (D_80162080 < 2)
        *dragonn_flip = -1;
}

void dragonn_start(int targets, int attacker)
{
    dragonn_setup(targets, attacker);
}

/* The glow: a sprite under the camera's eye on the target, turning, done at 52. */
void dragonn_glow_task(void)
{
    DragonnTask *t = (DragonnTask *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = t->rz;
    RotMatrix(&rot, &m);
    scale.vx = scale.vy = scale.vz = t->scale2;
    ScaleMatrix(&m, &scale);
    battle_place_under_camera(&t->pos, -(t->scale2 >> 2), &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    dragonn_packet = battle_draw_sprite_set(dragonn_glow_sprites, D_801517C0->ot, 12, dragonn_packet);
    if (t->frame >= 52)
        t->state = -1;
    if (D_80062D98)
        return;
    t->rz += t->drz;
    if (t->frame < 12)
        t->scale2 += t->dscale;
    else if (t->frame >= 40)
        t->scale2 -= t->dscale2;
    else
        t->scale2 = t->scale;
    t->frame++;
}

/* The ring: as the glow, a semi-transparent model. */
void dragonn_ring_task(void)
{
    DragonnTask *t = (DragonnTask *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = t->rz;
    RotMatrix(&rot, &m);
    scale.vx = scale.vy = scale.vz = t->scale2;
    ScaleMatrix(&m, &scale);
    battle_place_under_camera(&t->pos, -(t->scale2 >> 2), &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = dragonn_ring_model;
    DRAW->flags = 8;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    dragonn_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, dragonn_packet);
    if (t->frame >= 52)
        t->state = -1;
    if (D_80062D98)
        return;
    t->rz += t->drz;
    if (t->frame < 12)
        t->scale2 += t->dscale;
    else if (t->frame >= 40)
        t->scale2 -= t->dscale2;
    else
        t->scale2 = t->scale;
    t->frame++;
}

/* A model that turns and shrinks away over 12 frames, fogged in over the first 8. */
void dragonn_shrink_task(void)
{
    DragonnTask *t = (DragonnTask *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = t->rz;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = dragonn_shrink_models[t->n];
    DRAW->flags = 0x88;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    if (t->frame < 8)
        DRAW->shade = 0x1000 - t->frame * 512;
    SetFarColor(0, 0, 0);
    dragonn_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, dragonn_packet);
    if (t->frame >= 12)
        t->state = -1;
    if (D_80062D98)
        return;
    t->rz += t->drz;
    t->scale -= t->dscale;
    if (t->scale < 0)
        t->scale = 0;
    t->frame++;
}

/* A model that turns and grows in over 12 frames, fogged out from frame 4. */
void dragonn_grow_task(void)
{
    DragonnTask *t = (DragonnTask *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    BattleDraw *d;
    short fog;

    rot.vx = 0;
    rot.vy = t->rz;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    d = DRAW;
    d->model = dragonn_grow_models[t->n];
    d->flags = 0x88;
    d->uv = 0;
    d->shade = 0;
    d->tpage = 0;
    d->clut = 0;
    if (t->frame >= 4) {
        DRAW->shade = fog = (t->frame - 4) * 512;
        if (fog > 0x1000)
            DRAW->shade = 0x1000;
    }
    SetFarColor(0, 0, 0);
    dragonn_packet = battle_draw_part(d, D_801517C0->ot, 12, dragonn_packet);
    if (t->frame >= 12)
        t->state = -1;
    if (D_80062D98)
        return;
    t->rz += t->drz;
    t->scale += t->dscale;
    t->frame++;
}

/* The timeline: each of the 8 models on its frame, the first 4 shrinking away, the rest growing in; the hit at 55,
 * done at 60. */
void dragonn_timeline_task(void)
{
    DragonnTask *t = (DragonnTask *)&D_80162978[D_8015169C];
    DragonnTask *c;

    if (D_80062D98)
        return;
    if (t->frame == dragonn_model_frames[t->n] && t->n < 8) {
        if (t->n < 4) {
            c = (DragonnTask *)&D_80162978[battle_task_start(dragonn_shrink_task)];
            c->pos = t->pos;
            c->rz = 0;
            c->drz = t->drz;
            c->scale = t->scale;
            c->dscale = t->dscale;
            c->n = t->n;
        } else {
            c = (DragonnTask *)&D_80162978[battle_task_start(dragonn_grow_task)];
            c->pos = t->pos;
            c->rz = 0x200;
            c->drz = t->drz;
            c->scale = t->scale2;
            c->dscale = t->dscale2;
            c->n = t->n - 4;
        }
        t->n++;
    }
    if (t->frame == 55)
        battle_queue_target_hit(dragonn_target);
    if (t->frame >= 60)
        t->state = -1;
    t->frame++;
}

/* Runs once: the timeline and the glow at the first target. */
void dragonn_begin_task(void);

#ifdef NON_MATCHING
/* The game reloads each scale it just stored to divide it (a volatile read gets that), and loads the tasks' base before
 * shifting the slot, as club1's begin task (a handful of forms tried). */
void dragonn_begin_task(void)
{
    DragonnTask *t, *c;

    D_80162978[D_8015169C].t.state = -1;
    t = (DragonnTask *)&D_80162978[battle_task_start(dragonn_timeline_task)];
    battle_bone_position(dragonn_target, D_801518E4[dragonn_target].bone[0], &t->pos);
    t->scale = 0x1000;
    t->dscale2 = t->scale / 12;
    t->rz = 0;
    t->scale2 = 0;
    t->n = 0;
    t->drz = -0x120;
    t->dscale = 0x155;
    c = (DragonnTask *)&D_80162978[battle_task_start(dragonn_ring_task)];
    c->pos = t->pos;
    c->scale = 0x1333;
    c->dscale2 = c->scale / 12;
    c->rz = 0;
    c->scale2 = 0;
    c->drz = 0x20;
    c->dscale = 0x199;
}
#else
INCLUDE_ASM("asm/magic/dragonn/nonmatchings/dragonn", dragonn_begin_task);
#endif

void dragonn_setup(int targets, int attacker)
{
    int i, n;

    dragonn_flip = (int *)&D_80162978[battle_task_start(dragonn_flip_task)];
    battle_queue_tim(dragonn_tim, 0, 0, 0);
    for (i = 0, n = 0; i < 10; i++) {
        if ((targets >> i) & 1 && ++n == 1)
            dragonn_target = i;
    }
    battle_task_start(dragonn_begin_task);
    battle_sound(0x20, battle_pan_of_targets(targets), 0x130);
}
