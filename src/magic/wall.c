/* MAGIC/WALL.BIN, Wall: 0x801B0000-0x801B0830, then its models and draw records; past the file its packet buffers,
 * size and fade. On each target, at its bone 0 pushed back along its facing by its size and turned as it is, a shell
 * shrinks in for 32 frames, then two more (frames 4 and 8) for 16; the hit lands at frame 16. Sound 0x44. GCC 2.6.3,
 * ASPSX 2.21, -G0. */

#include "magic.h"

int rsin(int a);
int rcos(int a);

/* Every task of the file sees its slot this way. */
typedef struct {
    short state, frame;
    SVECTOR pos, rot;
    short target;
} WallTask;

extern BattleDraw wall_first_shell_draw; /* the first shell */
extern BattleDraw wall_shell_draw; /* the other two */
extern unsigned char wall_packets[2][0x10000]; /* past the file: the packets of this frame and the last */
extern void *wall_packet; /* the next free packet */
extern int wall_size; /* the shells' size */
extern int wall_fade; /* how far the shells are faded from the start (0x1000 all) */

void wall_begin(int targets, int attacker);

void wall_start(int targets, int attacker)
{
    wall_begin(targets, attacker);
}

/* The first shell: shrinks from three times its size over 16 frames, fading in over 8 and out over the last 8. */
void wall_first_shell_task(void)
{
    WallTask *t = (WallTask *)&D_80162978[D_8015169C];
    VECTOR scale;
    MATRIX m;
    int s, f, shade;

    if (t->frame < 16)
        s = -(t->frame << 13) / 16 + 0x3000;
    else
        s = 0x1000;
    scale.vx = scale.vy = scale.vz = s * wall_size >> 12;
    f = t->frame;
    if (f < 8)
        shade = 0x1000 - (f << 9);
    else if ((f -= 8) < 16)
        shade = 0;
    else if ((f -= 16) < 8)
        shade = f << 9;
    shade += (0x1000 - shade) * wall_fade >> 12;
    RotMatrixYXZ(&t->rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    wall_first_shell_draw.shade = shade;
    wall_packet = battle_draw_part(&wall_first_shell_draw, D_801517C0->ot, 12, wall_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= 32)
        t->state = -1;
}

/* The later shells: shrink from three times their size over 16 frames, fading in over 8 and out over 8. */
void wall_shell_task(void)
{
    WallTask *t = (WallTask *)&D_80162978[D_8015169C];
    VECTOR scale;
    MATRIX m;
    int shade;

    scale.vx = scale.vy = scale.vz = (-(t->frame << 13) / 16 + 0x3000) * wall_size >> 12;
    if (t->frame < 8)
        shade = 0x1000 - (t->frame << 9);
    else if (t->frame - 8 < 8)
        shade = (t->frame - 8) << 9;
    shade += (0x1000 - shade) * wall_fade >> 12;
    RotMatrixYXZ(&t->rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    wall_shell_draw.shade = shade;
    wall_packet = battle_draw_part(&wall_shell_draw, D_801517C0->ot, 12, wall_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= 16)
        t->state = -1;
}

/* A target's task: the first shell at frame 0, the others at 4 and 8, the hit at 16. */
void wall_target_task(void)
{
    WallTask *t = (WallTask *)&D_80162978[D_8015169C];
    WallTask *s;

    if (D_80062D98)
        return;
    if (!t->frame) {
        s = (WallTask *)&D_80162978[battle_task_start(wall_first_shell_task)];
        s->rot = t->rot;
        s->pos = t->pos;
    }
    if (t->frame == 4) {
        s = (WallTask *)&D_80162978[battle_task_start(wall_shell_task)];
        s->rot = t->rot;
        s->pos = t->pos;
    }
    if (t->frame == 8) {
        s = (WallTask *)&D_80162978[battle_task_start(wall_shell_task)];
        s->rot = t->rot;
        s->pos = t->pos;
    }
    if (t->frame == 16) {
        battle_queue_target_hit(t->target);
        t->state = -1;
    }
    t->frame++;
}

void wall_target(int target, int attacker)
{
    WallTask *t = (WallTask *)&D_80162978[battle_task_start(wall_target_task)];
    BattleModel *m = &D_801518E4[target];

    battle_bone_position(target, m->bone[0], &t->pos);
    t->pos.vx -= rsin(m->node.rot.vy) * m->size >> 12;
    t->pos.vz -= rcos(m->node.rot.vy) * m->size >> 12;
    t->rot = m->node.rot;
    t->target = target;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void wall_flip_task(void)
{
    WallTask *t = (WallTask *)&D_80162978[D_8015169C];

    wall_packet = wall_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* Unused: smaller shells, faded part way. */
void wall_begin_small(int targets, int attacker)
{
    wall_size = 0x1000;
    wall_fade = 0xD00;
    battle_task_start(wall_flip_task);
    battle_each_target(targets, attacker, 0, wall_target);
    battle_sound(0x20, 0x40, 0x44);
}

void wall_begin(int targets, int attacker)
{
    wall_size = 0x1800;
    wall_fade = 0x800;
    battle_task_start(wall_flip_task);
    battle_each_target(targets, attacker, 0, wall_target);
    battle_sound(0x20, 0x40, 0x44);
}

/* Unused: bigger shells, unfaded, silent. */
void wall_begin_silent(int targets, int attacker)
{
    wall_size = 0x2000;
    wall_fade = 0;
    battle_task_start(wall_flip_task);
    battle_each_target(targets, attacker, 0, wall_target);
}
