/* MAGIC/BARRIER.BIN, Barrier: 0x801B0000-0x801B0B68, then its two models. On each target, turned as it is, four
 * panels (the model mirrored four ways) fly in one every other frame, then four more of the other model; all fold
 * into place at frame 17 and fade out over 8 frames as the hit lands; sound 0x5E panned to the targets.
 * GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

VECTOR *ApplyMatrix(MATRIX *m, SVECTOR *v0, VECTOR *v1);
int rsin(int a);
int rcos(int a);

/* A target's task: starts the panels at the target's bone 0, pushed back along its facing by its size. */
typedef struct {
    short state, frame;
    short target, pad6;
    SVECTOR pos, rot;
} BarrierTarget;

/* A panel: state is the target task's frame when it started (so all line up at 17), -1 once it ends; flags the
 * mirroring it is drawn with. */
typedef struct {
    short state, frame;
    short pad4[2];
    SVECTOR pos, rot;
    unsigned short flags;
} BarrierPanel;

extern SVECTOR barrier_panel_place; /* the first panels' place from the target */
extern BattleDraw barrier_panel_draw;
extern SVECTOR barrier_panel2_place; /* the second panels' */
extern BattleDraw barrier_panel2_draw;
extern int barrier_size; /* past the file: the panels' size */
extern unsigned char barrier_packets[2][0x10000]; /* the packets of this frame and the last */
extern void *barrier_packet; /* the next free packet */

void barrier_begin(int targets, int attacker);

void barrier_start(int targets, int attacker)
{
    barrier_begin(targets, attacker);
}

void barrier_panel_task(void)
{
    BarrierPanel *t = (BarrierPanel *)&D_80162978[D_8015169C];
    MATRIX *m = (MATRIX *)0x1F800000; /* the scratchpad */
    VECTOR *scale = (VECTOR *)0x1F800020;
    int f, s, flags, shade;

    f = t->frame + t->state - 17;
    if (f < 0) {
        s = barrier_size * 0xC00 >> 12;
        scale->vx = scale->vy = scale->vz = s;
        flags = t->flags;
        shade = 0;
    } else if (f >= 8) {
        t->state = -1;
        return;
    } else {
        s = (f * 0x180 + 0xC00) * barrier_size >> 12;
        flags = t->flags | 8;
        shade = f << 9;
        scale->vx = scale->vy = scale->vz = s;
    }
    SetFarColor(0, 0, 0);
    RotMatrixYXZ(&t->rot, m);
    ScaleMatrix(m, scale);
    ApplyMatrix(m, &barrier_panel_place, (VECTOR *)m->t);
    m->t[0] += t->pos.vx;
    m->t[1] += t->pos.vy;
    m->t[2] += t->pos.vz;
    CompMatrix(&D_800FA63C.m, m, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    barrier_panel_draw.flags = flags | 0x80;
    barrier_panel_draw.shade = shade;
    barrier_packet = battle_draw_part(&barrier_panel_draw, D_801517C0->ot, 12, barrier_packet);
    if (!D_80062D98)
        t->frame++;
}

/* The second panels: they grow in over their first 6 frames, flatter than they are wide. */
void barrier_panel2_task(void)
{
    BarrierPanel *t = (BarrierPanel *)&D_80162978[D_8015169C];
    MATRIX *m = (MATRIX *)0x1F800000;
    MATRIX *m2 = (MATRIX *)0x1F800020;
    VECTOR *scale = (VECTOR *)0x1F800040;
    VECTOR *scale2 = (VECTOR *)0x1F800050;
    int f, s, flags, shade;

    f = t->frame + t->state - 17;
    if (f < 0) {
        if (t->frame < 6) {
            s = t->frame * (barrier_size << 9) >> 12;
            scale->vx = scale->vy = scale->vz = s;
        } else {
            s = barrier_size * 0xC00 >> 12;
            scale->vx = scale->vy = scale->vz = s;
        }
        scale2->vx = scale2->vy = scale2->vz = barrier_size * 0xC00 >> 12;
        flags = t->flags;
        shade = 0;
    } else if (f >= 8) {
        t->state = -1;
        return;
    } else {
        s = (f * 0x180 + 0xC00) * barrier_size >> 12;
        flags = t->flags | 8;
        shade = f << 9;
        scale->vx = scale->vy = scale->vz = scale2->vx = scale2->vy =
            scale2->vz = s;
    }
    SetFarColor(0, 0, 0);
    RotMatrixYXZ(&t->rot, m);
    *m2 = *m;
    ScaleMatrix(m, scale);
    ScaleMatrix(m2, scale2);
    ApplyMatrix(m2, &barrier_panel2_place, (VECTOR *)m->t);
    m->t[0] += t->pos.vx;
    m->t[1] += t->pos.vy;
    m->t[2] += t->pos.vz;
    CompMatrix(&D_800FA63C.m, m, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    barrier_panel2_draw.flags = flags | 0x80;
    barrier_panel2_draw.shade = shade;
    barrier_packet = battle_draw_part(&barrier_panel2_draw, D_801517C0->ot, 12, barrier_packet);
    if (!D_80062D98)
        t->frame++;
}

void barrier_target_task(void)
{
    BarrierTarget *t = (BarrierTarget *)&D_80162978[D_8015169C];
    BarrierPanel *p;

    if (D_80062D98)
        return;
    if (!t->frame) {
        p = (BarrierPanel *)&D_80162978[battle_task_start(barrier_panel_task)];
        p->state = t->frame;
        p->flags = 0;
        p->rot = t->rot;
        p->pos = t->pos;
    }
    if (t->frame == 2) {
        p = (BarrierPanel *)&D_80162978[battle_task_start(barrier_panel_task)];
        p->state = t->frame;
        p->flags = 1;
        p->rot = t->rot;
        p->pos = t->pos;
    }
    if (t->frame == 4) {
        p = (BarrierPanel *)&D_80162978[battle_task_start(barrier_panel_task)];
        p->state = t->frame;
        p->flags = 3;
        p->rot = t->rot;
        p->pos = t->pos;
    }
    if (t->frame == 6) {
        p = (BarrierPanel *)&D_80162978[battle_task_start(barrier_panel_task)];
        p->state = t->frame;
        p->flags = 2;
        p->rot = t->rot;
        p->pos = t->pos;
    }
    if (t->frame == 1) {
        p = (BarrierPanel *)&D_80162978[battle_task_start(barrier_panel2_task)];
        p->state = t->frame;
        p->flags = 0;
        p->rot = t->rot;
        p->pos = t->pos;
    }
    if (t->frame == 3) {
        p = (BarrierPanel *)&D_80162978[battle_task_start(barrier_panel2_task)];
        p->state = t->frame;
        p->flags = 1;
        p->rot = t->rot;
        p->pos = t->pos;
    }
    if (t->frame == 5) {
        p = (BarrierPanel *)&D_80162978[battle_task_start(barrier_panel2_task)];
        p->state = t->frame;
        p->flags = 3;
        p->rot = t->rot;
        p->pos = t->pos;
    }
    if (t->frame == 7) {
        p = (BarrierPanel *)&D_80162978[battle_task_start(barrier_panel2_task)];
        p->state = t->frame;
        p->flags = 2;
        p->rot = t->rot;
        p->pos = t->pos;
    }
    if (t->frame == 17) {
        battle_queue_target_hit(t->target);
        t->state = -1;
    }
    t->frame++;
}

void barrier_target(int target, int attacker)
{
    BarrierTarget *t = (BarrierTarget *)&D_80162978[battle_task_start(barrier_target_task)];

    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
    t->pos.vx -= rsin(D_801518E4[target].node.rot.vy) * D_801518E4[target].size >> 12;
    t->pos.vz -= rcos(D_801518E4[target].node.rot.vy) * D_801518E4[target].size >> 12;
    t->rot = D_801518E4[target].node.rot;
    t->target = target;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void barrier_flip_task(void)
{
    BarrierPanel *t = (BarrierPanel *)&D_80162978[D_8015169C];

    barrier_packet = barrier_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void barrier_begin(int targets, int attacker)
{
    barrier_size = 0x3000;
    battle_task_start(barrier_flip_task);
    battle_each_target(targets, attacker, 4, barrier_target);
    battle_sound(0x20, battle_pan_of_targets(targets), 0x5E);
}
