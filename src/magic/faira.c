/* MAGIC/FAIRA.BIN, Fire2: 0x801B0000-0x801B03A4, then its texture and model. Its texture is queued; at each target's feet
 * (under its hit bone) a model of flame, sized by the target, fades in over 8 frames, holds, fades out by frame 24, its texture
 * cycling through 4 cells and 2 pages. The hit lands at once. Sound 0xA panned to the targets. GCC 2.6.3, ASPSX 2.21,
 * -G0. */

#include "magic.h"

/* A target's flame. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short scale;
} FairaFlame;

void battle_queue_tim(void *tim, short page, short x, short y);

extern unsigned char faira_tim[]; /* the texture (a TIM) */
extern unsigned char faira_flame_model[]; /* the flame's model */
extern SVECTOR faira_flame_turn;         /* its turn */
extern unsigned short faira_flame_uvs[4]; /* its texture's cells, a UV each */
extern MATRIX faira_matrix;
extern unsigned char faira_packets[2][0x10000]; /* past the file: the packets of this frame and the last */
extern unsigned int *faira_packet; /* the next free packet */

void faira_begin(int targets, int attacker);

void faira_start(int targets, int attacker)
{
    faira_begin(targets, attacker);
}

void faira_flame_task(void)
{
    FairaFlame *f = (FairaFlame *)&D_80162978[D_8015169C];
    BattleDraw *d = (BattleDraw *)0x1F800000; /* the scratchpad */
    MATRIX m;
    VECTOR unused; /* stack the game reserves and never uses */
    VECTOR scale;

    RotMatrixYXZ(&faira_flame_turn, &faira_matrix);
    scale.vx = scale.vy = scale.vz = f->scale;
    ScaleMatrix(&faira_matrix, &scale);
    faira_matrix.t[0] = f->pos.vx;
    faira_matrix.t[1] = f->pos.vy;
    faira_matrix.t[2] = f->pos.vz;
    CompMatrix(&D_800FA63C.m, &faira_matrix, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    d->model = faira_flame_model;
    d->flags = 8;
    d->uv = faira_flame_uvs[f->frame & 3];
    if (f->frame < 8)
        d->shade = (f->frame + 1) * 14;
    else if (f->frame < 16)
        d->shade = 0x80;
    else if (f->frame < 24)
        d->shade = 0x80 - (f->frame - 15) * 14;
    else {
        f->state = -1;
        return;
    }
    d->tpage = (f->frame >> 3 & 1) | 0x20;
    d->clut = 0;
    faira_packet = battle_draw_part(d, D_801517C0->ot, 12, faira_packet);
    if (!D_80062D98)
        f->frame++;
}

void faira_target(int target, int attacker)
{
    FairaFlame *f = (FairaFlame *)&D_80162978[battle_task_start(faira_flame_task)];
    int s;

    battle_bone_position(target, D_801518E4[target].bone[0], &f->pos);
    f->pos.vy = 0;
    s = battle_effect_size(target);
    if (s > 0x7FFF)
        s = 0x7FFF;
    f->scale = s;
    battle_queue_target_hit(target);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void faira_flip_task(void)
{
    FairaFlame *f = (FairaFlame *)&D_80162978[D_8015169C];

    faira_packet = (unsigned int *)faira_packets[f->frame];
    f->frame ^= 1;
    if (D_80162080 < 2)
        f->state = -1;
}

void faira_begin(int targets, int attacker)
{
    battle_queue_tim(faira_tim, 0, 0, 0);
    battle_task_start(faira_flip_task);
    battle_each_target(targets, attacker, 0, faira_target);
    battle_sound(0x20, battle_pan_of_targets(targets), 0xA);
}
