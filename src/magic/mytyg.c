/* MAGIC/MYTYG.BIN: 0x801B0000-0x801B0ADC, then its texture, two models and sprite, and the two packet buffers. On each
 * target (3 frames apart) puffs of sprites rise from the hit bone on odd frames 1-44, a spinning model is thrown every
 * 6th frame from 6 to 18, a second model sweeps out along the target's facing at frame 26, and the hit lands at frame
 * 48. Sound 0x170 panned to the targets. GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* A sprite as battle_draw_sprite draws it (battle_scene.c's BattleSprite, its texture corner and size as bytes). */
typedef struct {
    unsigned int xy;
    unsigned char u, v, w, h;
    unsigned int rgbc;
    unsigned int tpage_clut;
} BattleSprite;

#define DRAW ((BattleDraw *)0x1F800000)

/* A target's task: what it throws starts at the hit bone, sized from the target. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short pad[6];
    short size;
    short facing;
    short target;
} MytygTarget;

/* A puff: a sprite rising by rise a frame through its 8 frames of animation. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC;
    short rise;
    short pad10[4];
    short scale;
} MytygPuff;

/* A model spinning by step a frame (or, the sweep, turned by spin.vx and pushed out by spin.vy) while it grows. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short rx, step_x;
    short ry, step_y;
    short rz, step_z;
    short scale, grow;
} MytygModel;

MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
VECTOR *ApplyMatrix(MATRIX *m, SVECTOR *v0, VECTOR *v1);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite(BattleSprite *s, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);

extern unsigned char mytyg_tim[]; /* the texture (a TIM) */
extern unsigned char mytyg_sweep_model[]; /* the sweep's model */
extern unsigned char mytyg_spin_model[]; /* the spinning model */
extern BattleSprite mytyg_puff;    /* the puff */
extern unsigned char mytyg_packets0[0xC000], mytyg_packets1[0xC000]; /* the packets of the two frames */
extern void *mytyg_packet;           /* the next free packet */
extern int *mytyg_flip;            /* the flip task's record: ended by a word store */

void mytyg_begin(int targets, int arg);

/* Picks the frame's packet buffer; ends when it's the last task running. */
void mytyg_flip_task(void)
{
    mytyg_packet = !D_800F8368 ? mytyg_packets0 : mytyg_packets1;
    if (D_80162080 < 2)
        *mytyg_flip = -1;
}

void mytyg_start(int targets, int arg)
{
    mytyg_begin(targets, arg);
}

void mytyg_sweep_task(void)
{
    MytygModel *t = (MytygModel *)&D_80162978[D_8015169C];
    SVECTOR rot;
    SVECTOR out;
    MATRIX m;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = t->rx;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    out.vx = 0;
    out.vy = 0;
    out.vz = -t->ry;
    ApplyMatrix(&m, &out, (VECTOR *)m.t);
    m.t[0] += t->pos.vx;
    m.t[1] += t->pos.vy;
    m.t[2] += t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = mytyg_sweep_model;
    DRAW->flags = 8;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    if (t->frame >= 8)
        DRAW->shade -= (t->frame - 8) * 16;
    SetFarColor(0, 0, 0);
    mytyg_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, mytyg_packet);
    if (t->frame >= 16)
        t->state = -1;
    if (D_80062D98)
        return;
    t->scale += t->grow;
    t->frame++;
}

void mytyg_spin_task(void)
{
    MytygModel *t = (MytygModel *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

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
    DRAW->model = mytyg_spin_model;
    DRAW->flags = 0x88;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    if (t->frame >= 2)
        DRAW->shade = (t->frame - 2) * 512;
    SetFarColor(0, 0, 0);
    mytyg_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, mytyg_packet);
    if (t->frame >= 10)
        t->state = -1;
    if (D_80062D98)
        return;
    t->rx += t->step_x;
    t->ry += t->step_y;
    t->rz += t->step_z;
    t->scale += t->grow;
    t->frame++;
}

void mytyg_puff_task(void)
{
    MytygPuff *t = (MytygPuff *)&D_80162978[D_8015169C];
    int cel = t->frame;

    mytyg_puff.u = cel << 5;
    battle_place_scaled(&t->pos, t->scale, -(t->scale >> 4));
    mytyg_packet = battle_draw_sprite(&mytyg_puff, D_801517C0->ot, 12, mytyg_packet);
    if (t->frame >= 7)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vy -= t->rise;
    t->frame++;
}

void mytyg_target_task(void)
{
    MytygTarget *t = (MytygTarget *)&D_80162978[D_8015169C];
    MytygPuff *p;
    MytygModel *m;
    int i, size, width, grow, r;

    if (D_80062D98)
        return;
    if (t->frame >= 1 && t->frame <= 44 && t->frame & 1) {
        size = t->size;
        grow = (size << 12) / 350;
        width = size * 2;
        for (i = 0; i < 3; i++) {
            p = (MytygPuff *)&D_80162978[battle_task_start(mytyg_puff_task)];
            p->pos = t->pos;
            p->pos.vx += rand() % width - size;
            p->pos.vy = -(rand() % size);
            p->pos.vz += rand() % width - size;
            r = rand();
            p->rise = r % 90 + 50;
            p->scale = (short)(r % 4096 + 0x800) * grow >> 12;
        }
    }
    if (t->frame >= 2 && t->frame <= 18 && !(t->frame % 6)) {
        m = (MytygModel *)&D_80162978[battle_task_start(mytyg_spin_task)];
        m->pos = t->pos;
        m->rx = 0;
        m->step_x = rand() % 48 + 100;
        m->ry = m->step_x * t->frame;
        m->step_y = rand() % 48 + 20;
        m->rz = 0;
        m->step_z = -(rand() % 32 + 70);
        m->scale = 0;
        m->grow = (t->size << 12) / 2250;
    }
    if (t->frame == 26) {
        m = (MytygModel *)&D_80162978[battle_task_start(mytyg_sweep_task)];
        m->pos = t->pos;
        m->rx = t->facing;
        m->ry = t->size;
        m->scale = 0;
        m->grow = (t->size << 12) / 7000;
    }
    if (t->frame == 48)
        battle_queue_target_hit(t->target);
    if (t->frame >= 55)
        t->state = -1;
    t->frame++;
}

void mytyg_target(int target, int arg)
{
    MytygTarget *t = (MytygTarget *)&D_80162978[battle_task_start(mytyg_target_task)];
    int size;

    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
    size = D_801518E4[target].size + 0xE0;
    if (size > 0x76C)
        size = 0x76C;
    t->size = size;
    t->facing = D_801518E4[target].node.rot.vy;
    t->target = target;
}

void mytyg_begin(int targets, int arg)
{
    mytyg_flip = (int *)&D_80162978[battle_task_start(mytyg_flip_task)];
    battle_queue_tim(mytyg_tim, 0, 0, 0);
    battle_each_target(targets, arg, 3, mytyg_target);
    battle_sound(0x20, battle_pan_of_targets(targets), 0x170);
}
