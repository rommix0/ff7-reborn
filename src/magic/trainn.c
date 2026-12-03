/* MAGIC/TRAINN.BIN: 0x801B0000-0x801B06F0, then its TIM, its model, the two packet buffers and its globals to
 * 0x801D9140. Its texture is queued, then two copies of one model turn and grow at the targets' middle, one 0x380
 * above, while the scene fades yellow; both fade out from frame 44 and the targets are hit on frame 49. Sound 0xA0.
 * GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* A turning model: its place, each turn and its step, and its scale (grown by its step for 18 frames). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short rx, drx, ry, dry, rz, drz;
    short scale, dscale;
} TrainnModel;

#define DRAW ((BattleDraw *)0x1F800000)

MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
void battle_queue_tim(void *tim, short page, short x, short y);

extern unsigned char trainn_tim[]; /* the TIM */
extern unsigned char trainn_model[]; /* the model */
extern unsigned char trainn_packets1[], trainn_packets2[]; /* the packets of the two frames */
extern void *trainn_packet; /* the next free packet */
extern int *trainn_flip; /* the flip task's record */
extern int trainn_targets; /* the targets */
extern unsigned char D_800F5B70[3]; /* the scene's fade colour */
extern struct {
    short v;
} D_800F5B74;

void trainn_begin(int targets);

/* Points the packets at the buffer of the frame being built; ends when it's the last task running. */
void trainn_flip_task(void)
{
    trainn_packet = !D_800F8368 ? trainn_packets1 : trainn_packets2;
    if (D_80162080 < 2)
        *trainn_flip = -1;
}

void trainn_start(int targets, int attacker)
{
    trainn_begin(targets);
}

/* The lower model, which also fades the scene and hits the targets. */
void trainn_lower_task(void)
{
    TrainnModel *t = (TrainnModel *)&D_80162978[D_8015169C];
    BattleDraw *d;
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    int shade;
    short fade;
    int i, bit;

    rot.vx = t->rx;
    rot.vy = t->ry;
    rot.vz = t->rz;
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
    d->model = trainn_model;
    d->flags = 8;
    d->uv = 0;
    d->shade = shade = 0x80;
    d->tpage = 0x20;
    d->clut = 0;
    if (t->frame >= 44) {
        d->shade = shade - (t->frame - 44) * 10;
        if ((short)d->shade < 0)
            d->shade = 0;
    }
    trainn_packet = battle_draw_part(d, D_801517C0->ot, 12, trainn_packet);
    if (t->frame < 8) {
        D_800F5B70[0] = D_800F5B70[1] = 0x30;
        D_800F5B70[2] = 0;
        fade = t->frame * 0x180;
    } else if (t->frame >= 52) {
        fade = 0xC00 - (t->frame - 52) * 0x180;
        if (fade < 0)
            fade = 0;
    } else
        fade = 0xC00;
    if (t->frame >= 60) {
        fade = 0;
        D_800F5B70[0] = D_800F5B70[1] = 0;
        t->state = -1;
    }
    D_800F5B74.v = fade;
    if (D_80062D98)
        return;
    if (t->frame == 49)
        for (i = 0; i < 10; i++) {
            bit = 1;
            if (trainn_targets & bit << i)
                battle_queue_target_hit(i);
        }
    t->rx += t->drx;
    t->ry += t->dry;
    t->rz += t->drz;
    if (t->frame < 18)
        t->scale += t->dscale;
    t->frame++;
}

/* The upper model. */
void trainn_upper_task(void)
{
    TrainnModel *t = (TrainnModel *)&D_80162978[D_8015169C];
    BattleDraw *d;
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    int shade;

    rot.vx = t->rx;
    rot.vy = t->ry;
    rot.vz = t->rz;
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
    d->model = trainn_model;
    d->flags = 8;
    d->uv = 0;
    d->shade = shade = 0x80;
    d->tpage = 0x20;
    d->clut = 0;
    if (t->frame >= 44) {
        d->shade = shade - (t->frame - 44) * 10;
        if ((short)d->shade < 0)
            d->shade = 0;
    }
    trainn_packet = battle_draw_part(d, D_801517C0->ot, 12, trainn_packet);
    if (t->frame >= 60)
        t->state = -1;
    if (D_80062D98)
        return;
    t->rx += t->drx;
    t->ry += t->dry;
    t->rz += t->drz;
    if (t->frame < 18)
        t->scale += t->dscale;
    t->frame++;
}

/* Starts the two models at the targets' middle, ending itself on its first frame. */
void trainn_setup_task(void)
{
    BattleTask *tasks;
    TrainnModel *a, *b;

    D_80162978[D_8015169C].rocks.state = -1;
    tasks = D_80162978;
    a = (TrainnModel *)&tasks[battle_task_start(trainn_lower_task)];
    battle_targets_middle(trainn_targets, &a->pos);
    a->pos.vy = -0x380;
    a->rx = 0;
    a->drx = -0x28;
    a->ry = 0;
    a->dry = 8;
    a->rz = 0;
    a->drz = -0x28;
    a->scale = 0;
    a->dscale = 0x20C;
    b = (TrainnModel *)&tasks[battle_task_start(trainn_upper_task)];
    b->pos = a->pos;
    b->rx = 0;
    b->drx = 0x28;
    b->ry = 0;
    b->dry = -8;
    b->rz = 0;
    b->drz = 0x28;
    b->scale = 0;
    b->dscale = 0xDA;
}

void trainn_begin(int targets)
{
    trainn_flip = (int *)&D_80162978[battle_task_start(trainn_flip_task)];
    battle_queue_tim(trainn_tim, 0, 0, 0);
    battle_task_start(trainn_setup_task);
    trainn_targets = targets;
    battle_sound(0x20, battle_pan_of_targets(targets), 0xA0);
}
