/* MAGIC/BRIZAD.BIN, Ice: 0x801B0000-0x801B03F0, then its crystal model to 0x801B1014. A crystal grows on each target,
 * 4 frames apart, while sound 0x18 plays panned to the targets. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* A target's task: on its one frame it starts the crystal and queues the hit. */
typedef struct {
    short state, frame, target;
} IceTarget;

/* A crystal at the target's hit bone: 15 frames, scaled by frame x the target's size. */
typedef struct {
    short state, frame;
    short pad4[2];
    SVECTOR rot;
    SVECTOR pos;
    short size;
} IceCrystal;

extern unsigned char ice_crystal_model[];
extern BattleDraw ice_crystal_draw; /* its shade is set from the frame */
extern unsigned char ice_packets[2][0x10000]; /* past the file: the packets of this frame and the last */
extern unsigned int *ice_packet; /* the next free packet */

void ice_crystal_task(void);

#ifdef NON_MATCHING
/* One register: the game keeps size x 877 in v0, this C in v1 (two dozen ways of writing the scale tried). */
void ice_crystal_task(void)
{
    IceCrystal *c = (IceCrystal *)&D_80162978[D_8015169C];
    MATRIX m;
    VECTOR scale;
    int s, shade;

    s = (c->size * 877) * c->frame >> 12;
    if (s > 0x7FFF)
        s = 0x7FFF;
    scale.vx = scale.vy = scale.vz = s;
    if (c->frame < 0)
        shade = 0;
    else
        shade = c->frame * 292;
    RotMatrixYXZ(&c->rot, &m);
    ScaleMatrix(&m, &scale);
    m.t[0] = c->pos.vx;
    m.t[1] = c->pos.vy;
    m.t[2] = c->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    ice_crystal_draw.shade = shade;
    ice_packet = battle_draw_part(&ice_crystal_draw, D_801517C0->ot, 12, ice_packet);
    if (D_80062D98)
        return;
    if (++c->frame >= 15)
        c->state = -1;
}
#else
INCLUDE_ASM("asm/magic/brizad/nonmatchings/brizad", ice_crystal_task);
#endif

void ice_target_task(void)
{
    IceTarget *t = (IceTarget *)&D_80162978[D_8015169C];
    IceCrystal *c;

    if (D_80062D98)
        return;
    if (!t->frame) {
        c = (IceCrystal *)&D_80162978[battle_task_start(ice_crystal_task)];
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &c->pos);
        c->rot.vx = c->rot.vy = c->rot.vz = 0;
        c->size = battle_effect_size(t->target);
        battle_queue_target_hit(t->target);
        if (!t->frame)
            t->state = -1;
    }
    t->frame++;
}

/* A copy of ice_target that nothing calls. */
void ice_target_unused(int target, int arg)
{
    ((IceTarget *)&D_80162978[battle_task_start(ice_target_task)])->target = target;
}

void ice_target(int target, int arg)
{
    ((IceTarget *)&D_80162978[battle_task_start(ice_target_task)])->target = target;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void ice_flip_task(void)
{
    IceTarget *t = (IceTarget *)&D_80162978[D_8015169C];

    ice_packet = (unsigned int *)ice_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void ice_start(int targets, int arg)
{
    battle_task_start(ice_flip_task);
    battle_each_target(targets, arg, 4, ice_target);
    battle_sound(0x20, battle_pan_of_targets(D_80151774), 0x18);
}
