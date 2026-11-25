/* MAGIC/BREAK.BIN: 0x801B0000-0x801B08DC, then its texture and models to 0x801CD328. Break: on each target a
 * spinning shape grows and fades, a shell closes over it and a ring widens round it, then the hit; sound 0x55 panned
 * to the targets. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

void battle_queue_tim(void *tim, short page, short x, short y);

/* The scratchpad's matrix and scale. */
#define SCRATCH_MATRIX ((MATRIX *)0x1F800000)
#define SCRATCH_SCALE ((VECTOR *)0x1F800020)

/* A target's task (state holds the target) and the three it starts, at the target's bone, sized by the target. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short size;
} BreakTask;

extern unsigned char break_texture[]; /* the texture */
extern SVECTOR break_shape_turn; /* the shape's turn */
extern BattleDraw break_shape_draw; /* the shape */
extern BattleDraw break_shell_draw; /* the shell */
extern MATRIX break_shell_matrix; /* the shell's */
extern MATRIX break_ring_matrix; /* the ring's */
extern BattleDraw break_ring_draw; /* the ring */
extern unsigned char break_packets[2][0x10000]; /* the packets of this frame and the last */
extern void *break_packet; /* the next free packet */

void break_shape_task(void)
{
    BreakTask *t = (BreakTask *)&D_80162978[D_8015169C];
    MATRIX *m = SCRATCH_MATRIX;
    VECTOR *scale = SCRATCH_SCALE;
    int f;

    scale->vx = scale->vz = (t->frame * 848 / 25 + 0x100) * t->size >> 12;
    scale->vy = t->frame * 896 / 25 * t->size >> 12;
    if (scale->vz > 0x7FFF)
        scale->vz = 0x7FFF;
    if (scale->vy > 0x7FFF)
        scale->vy = 0x7FFF;
    f = t->frame;
    if (f < 15) {
        break_shape_draw.shade = 0x80;
    } else if ((f -= 15) < 10) {
        break_shape_draw.shade = -(f * 128) / 10 + 0x80;
    } else {
        t->state = -1;
        return;
    }
    RotMatrixYXZ(&break_shape_turn, m);
    m->t[0] = t->pos.vx;
    m->t[1] = t->pos.vy;
    m->t[2] = t->pos.vz;
    ScaleMatrix(m, scale);
    CompMatrix(&D_800FA63C.m, m, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    break_packet = battle_draw_part(&break_shape_draw, D_801517C0->ot, 12, break_packet);
    if (!D_80062D98) {
        break_shape_turn.vy -= 0xC0;
        t->frame++;
    }
}

void break_shell_task(void)
{
    VECTOR *scale = SCRATCH_SCALE;
    BreakTask *t = (BreakTask *)&D_80162978[D_8015169C];
    MATRIX *m = SCRATCH_MATRIX;
    int f = t->frame, s;

    if (f < 5) {
        break_shell_draw.flags = 0x88;
        break_shell_draw.shade = -(f << 12) / 5 + 0x1000;
    } else if ((f -= 5) < 15) {
        break_shell_draw.flags = 0x80;
        break_shell_draw.shade = 0;
    } else if ((f -= 15) < 10) {
        break_shell_draw.flags = 0x88;
        break_shell_draw.shade = (f << 12) / 10;
    } else {
        t->state = -1;
        return;
    }
    s = t->size * 3 >> 4;
    if (s > 0x7FFF)
        s = 0x7FFF;
    scale->vx = scale->vy = scale->vz = s;
    break_shell_matrix.t[0] = t->pos.vx;
    break_shell_matrix.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &break_shell_matrix, m);
    ScaleMatrix(m, scale);
    SetRotMatrix(m);
    SetTransMatrix(m);
    break_packet = battle_draw_part(&break_shell_draw, D_801517C0->ot, 12, break_packet);
    if (!D_80062D98)
        t->frame++;
}

void break_ring_task(void)
{
    BreakTask *t = (BreakTask *)&D_80162978[D_8015169C];
    MATRIX *m = SCRATCH_MATRIX;
    int s, f;

    s = (t->frame * 4352 / 20 + 0x400) * t->size >> 12;
    if (s > 0x7FFF)
        s = 0x7FFF;
    break_ring_matrix.m[0][0] = break_ring_matrix.m[2][2] = s;
    break_ring_matrix.t[0] = t->pos.vx;
    break_ring_matrix.t[2] = t->pos.vz;
    f = t->frame;
    if (f < 0) {
        break_ring_draw.shade = 0;
    } else if (f < 20) {
        break_ring_draw.shade = (f << 12) / 20;
    } else {
        t->state = -1;
        return;
    }
    SetFarColor(0, 0, 0);
    CompMatrix(&D_800FA63C.m, &break_ring_matrix, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    break_packet = battle_draw_part(&break_ring_draw, D_801517C0->ot, 12, break_packet);
    if (!D_80062D98)
        t->frame++;
}

void break_target_task(void)
{
    BreakTask *t = (BreakTask *)&D_80162978[D_8015169C];
    BreakTask *s;

    if (D_80062D98)
        return;
    if (t->frame == 0) {
        s = (BreakTask *)&D_80162978[battle_task_start(break_shape_task)];
        s->pos.vx = t->pos.vx;
        s->pos.vy = 0;
        s->pos.vz = t->pos.vz;
        s->size = t->size;
    }
    if (t->frame == 15) {
        s = (BreakTask *)&D_80162978[battle_task_start(break_shell_task)];
        s->pos.vx = t->pos.vx;
        s->pos.vy = 0;
        s->pos.vz = t->pos.vz;
        s->size = t->size;
    }
    if (t->frame == 20) {
        s = (BreakTask *)&D_80162978[battle_task_start(break_ring_task)];
        s->pos.vx = t->pos.vx;
        s->pos.vy = 0;
        s->pos.vz = t->pos.vz;
        s->size = t->size;
    }
    if (t->frame == 20)
        battle_queue_target_hit(t->state);
    if (t->frame == 20)
        t->state = -1;
    t->frame++;
}

void break_target(int target, int attacker)
{
    BreakTask *t = (BreakTask *)&D_80162978[battle_task_start(break_target_task)];

    t->state = target;
    t->size = battle_effect_size(target) / 2;
    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void break_flip_task(void)
{
    BreakTask *t = (BreakTask *)&D_80162978[D_8015169C];

    break_packet = break_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void break_start(int targets, int attacker)
{
    battle_queue_tim(break_texture, 0, 0, 0);
    battle_task_start(break_flip_task);
    battle_each_target(targets, attacker, 0, break_target);
    battle_sound(0x20, battle_pan_of_targets(targets), 0x55);
}
