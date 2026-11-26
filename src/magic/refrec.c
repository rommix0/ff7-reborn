/* MAGIC/REFREC.BIN: 0x801B0000-0x801B0584, then its model and draw record; past the file two scales and its packet
 * buffers. On each target, at its hit bone pushed back along its facing: three shells (frames 0, 8, 16) grow out of
 * it, turned as the target is, fading from their frame 8; the hit at frame 24. Sound 0x48. GCC 2.6.3, ASPSX 2.21,
 * -G0. */

#include "magic.h"

/* Every task of the file sees its slot this way: a target's task and its shells. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR rot;
    short size, grow; /* a shell's scale and what it grows by a frame */
    short target;
} RefrecTask;

extern BattleDraw refrec_shell_draw; /* the shell */
extern int refrec_scale; /* the shells' scale */
extern int refrec_fade_hold; /* how far the shells' fade is held back (0) */
extern unsigned char refrec_packets[2][0x10000]; /* the packets of this frame and the last */
extern void *refrec_packet; /* the next free packet */

int rsin(int a);
int rcos(int a);

void refrec_begin(int targets, int arg);

void refrec_start(int targets, int arg)
{
    refrec_begin(targets, arg);
}

/* A shell growing, fading from frame 8; 16 frames. */
void refrec_shell_task(void)
{
    RefrecTask *t = (RefrecTask *)&D_80162978[D_8015169C];
    VECTOR scale;
    MATRIX m;
    int shade;

    scale.vx = scale.vy = scale.vz = t->size * refrec_scale >> 12;
    if (t->frame < 8)
        shade = 0;
    else
        shade = (t->frame - 8) << 9;
    shade += (0x1000 - shade) * refrec_fade_hold >> 12;
    RotMatrixYXZ(&t->rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    refrec_shell_draw.shade = shade;
    refrec_packet = battle_draw_part(&refrec_shell_draw, D_801517C0->ot, 12, refrec_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= 16)
        t->state = -1;
    else
        t->size += t->grow;
}

/* A target's task: a shell on frames 0, 8 and 16, each growing faster; the hit at 24. */
void refrec_target_task(void)
{
    RefrecTask *t = (RefrecTask *)&D_80162978[D_8015169C];
    RefrecTask *n;

    if (D_80062D98)
        return;
    if (!t->frame) {
        n = (RefrecTask *)&D_80162978[battle_task_start(refrec_shell_task)];
        n->pos = t->pos;
        n->rot = t->rot;
        n->size = 0x200;
        n->grow = 0x160;
    }
    if (t->frame == 8) {
        n = (RefrecTask *)&D_80162978[battle_task_start(refrec_shell_task)];
        n->pos = t->pos;
        n->rot = t->rot;
        n->size = 0x200;
        n->grow = 0x180;
    }
    if (t->frame == 16) {
        n = (RefrecTask *)&D_80162978[battle_task_start(refrec_shell_task)];
        n->pos = t->pos;
        n->rot = t->rot;
        n->size = 0x200;
        n->grow = 0x1A0;
    }
    if (t->frame == 24) {
        battle_queue_target_hit(t->target);
        t->state = -1;
    }
    t->frame++;
}

void refrec_target(int target, int arg)
{
    RefrecTask *t = (RefrecTask *)&D_80162978[battle_task_start(refrec_target_task)];
    BattleModel *m = &D_801518E4[target];

    battle_bone_position(target, m->bone[0], &t->pos);
    t->pos.vx -= rsin(m->node.rot.vy) * m->size >> 12;
    t->pos.vz -= rcos(m->node.rot.vy) * m->size >> 12;
    t->rot = m->node.rot;
    t->target = target;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void refrec_flip_task(void)
{
    RefrecTask *t = (RefrecTask *)&D_80162978[D_8015169C];

    refrec_packet = refrec_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void refrec_begin(int targets, int arg)
{
    refrec_scale = 0x2000;
    refrec_fade_hold = 0;
    battle_task_start(refrec_flip_task);
    battle_each_target(targets, arg, 0, refrec_target);
    battle_sound(0x20, 0x40, 0x48);
}
