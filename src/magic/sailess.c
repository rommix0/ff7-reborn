/* MAGIC/SAILESS.BIN: 0x801B0000-0x801B0498, then its texture, its model and the packet buffers. A flash on each target
 * that spins in, swells and closes on it (dia2's flash, another model), sound 0x54 panned to the targets; each hit at
 * the flash's frame 20. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* The flash on the target: its turns, how far out from the target, and its size. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short rz, ry;
    short dist, step;
    short scale, dscale;
    short target;
} SailessFlash;

#define DRAW ((BattleDraw *)0x1F800000)

MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
VECTOR *ApplyMatrix(MATRIX *m, SVECTOR *v0, VECTOR *v1);
void battle_queue_tim(void *tim, short page, short x, short y);

extern unsigned char sailess_tim[]; /* the texture (a TIM) */
extern unsigned char sailess_flash_model[]; /* the flash */
extern unsigned char sailess_packets0[0xC000], sailess_packets1[0xC000]; /* the packets of this frame and the last */
extern unsigned int *sailess_packet; /* the next free packet */
extern int *sailess_flip; /* the flip task's record */

void sailess_begin(int targets, int attacker);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void sailess_flip_task(void)
{
    sailess_packet = !D_800F8368 ? (unsigned int *)sailess_packets0 : (unsigned int *)sailess_packets1;
    if (D_80162080 < 2)
        *sailess_flip = -1;
}

void sailess_start(int targets, int attacker)
{
    sailess_begin(targets, attacker);
}

/* The flash: turns on the target, swung out from it by dist; spins and grows 8 frames, closes in from frame 12 while
 * it fades; the hit at 20, done at 28. */
void sailess_flash_task(void)
{
    SailessFlash *t = (SailessFlash *)&D_80162978[D_8015169C];
    SVECTOR rot, facing, out;
    MATRIX m, turn;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = t->ry;
    rot.vz = t->rz;
    RotMatrix(&rot, &m);
    facing.vx = 0;
    facing.vy = t->ry;
    facing.vz = 0;
    RotMatrix(&facing, &turn);
    out.vx = 0;
    out.vy = 0;
    out.vz = -t->dist;
    ApplyMatrix(&turn, &out, (VECTOR *)m.t);
    m.t[0] += t->pos.vx;
    m.t[1] += t->pos.vy;
    m.t[2] += t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = sailess_flash_model;
    DRAW->flags = 0;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    if (t->frame >= 12) {
        DRAW->flags = 8;
        DRAW->shade -= (t->frame - 12) * 8;
    }
    sailess_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, sailess_packet);
    if (t->frame >= 28)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame == 20)
        battle_queue_target_hit(t->target);
    if (t->frame < 8) {
        t->rz += 0x200;
        t->scale += t->dscale;
    } else if (t->frame >= 12)
        t->dist -= t->step;
    t->frame++;
}

/* The flash on the target, facing as it faces, sized by it. */
void sailess_flash(int target, int attacker)
{
    SailessFlash *f = (SailessFlash *)&D_80162978[battle_task_start(sailess_flash_task)];
    int size;

    battle_bone_position(target, D_801518E4[target].bone[0], &f->pos);
    f->rz = 0;
    f->ry = D_801518E4[target].node.rot.vy;
    size = D_801518E4[target].size + 0xE0;
    if (size > 0x76C)
        size = 0x76C;
    f->dist = size;
    f->step = size / 16;
    f->scale = 0;
    if (size > 0x4F2)
        size = 0x4F2;
    f->dscale = (size << 12) / 2000;
    f->target = target;
}

void sailess_begin(int targets, int attacker)
{
    sailess_flip = (int *)&D_80162978[battle_task_start(sailess_flip_task)];
    battle_queue_tim(sailess_tim, 0, 0, 0);
    battle_each_target(targets, attacker, 1, sailess_flash);
    battle_sound(0x20, battle_pan_of_targets(targets), 0x54);
}
