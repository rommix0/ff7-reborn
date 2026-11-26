/* MAGIC/MABARIA.BIN, MBarrier: 0x801B0000-0x801B05B4, then its model to 0x801B0CA0, and past the file its size, fade
 * and packet buffers. On each target, at its bone 0 pushed back along its facing by its size and turned as it is,
 * three shells (frames 0, 4 and 8) swell for 16 frames each, fading from their 8th; the hit lands at frame 16. Sound
 * 0x43. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

int rsin(int a);
int rcos(int a);

/* Every task of the file sees its slot this way. */
typedef struct {
    short state, frame;
    SVECTOR pos, rot;
    short target;
} MabariaTask;

extern BattleDraw mabaria_shell_draw; /* the shell */
extern int mabaria_size;        /* past the file: the shells' size */
extern int mabaria_fade;        /* past the file: how far the shells are faded from the start (0x1000 all) */
extern unsigned char mabaria_packets[2][0x10000]; /* the packets of this frame and the last */
extern void *mabaria_packet;      /* the next free packet */

void mabaria_begin(int targets, int attacker);

void mabaria_start(int targets, int attacker)
{
    mabaria_begin(targets, attacker);
}

/* A shell: swells from a quarter of its size for 16 frames, fading out from frame 8. */
void mabaria_shell_task(void)
{
    MabariaTask *t = (MabariaTask *)&D_80162978[D_8015169C];
    MATRIX m;
    VECTOR scale;
    int shade;

    scale.vx = scale.vy = scale.vz = (t->frame * 0x3BFF / 16 + 0x400) * mabaria_size >> 12;
    if (t->frame < 8)
        shade = 0;
    else
        shade = (t->frame - 8) << 9;
    shade += (0x1000 - shade) * mabaria_fade >> 12;
    RotMatrixYXZ(&t->rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    mabaria_shell_draw.shade = shade;
    mabaria_packet = battle_draw_part(&mabaria_shell_draw, D_801517C0->ot, 12, mabaria_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= 16)
        t->state = -1;
}

/* A target's task: a shell at frames 0, 4 and 8, the hit at 16. */
void mabaria_target_task(void)
{
    MabariaTask *t = (MabariaTask *)&D_80162978[D_8015169C];
    MabariaTask *s;

    if (D_80062D98)
        return;
    if (!t->frame) {
        s = (MabariaTask *)&D_80162978[battle_task_start(mabaria_shell_task)];
        s->pos = t->pos;
        s->rot = t->rot;
    }
    if (t->frame == 4) {
        s = (MabariaTask *)&D_80162978[battle_task_start(mabaria_shell_task)];
        s->pos = t->pos;
        s->rot = t->rot;
    }
    if (t->frame == 8) {
        s = (MabariaTask *)&D_80162978[battle_task_start(mabaria_shell_task)];
        s->pos = t->pos;
        s->rot = t->rot;
    }
    if (t->frame == 16) {
        battle_queue_target_hit(t->target);
        t->state = -1;
    }
    t->frame++;
}

void mabaria_target(int target, int attacker)
{
    MabariaTask *t = (MabariaTask *)&D_80162978[battle_task_start(mabaria_target_task)];

    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
    t->pos.vx -= rsin(D_801518E4[target].node.rot.vy) * D_801518E4[target].size >> 12;
    t->pos.vz -= rcos(D_801518E4[target].node.rot.vy) * D_801518E4[target].size >> 12;
    t->rot = D_801518E4[target].node.rot;
    t->target = target;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void mabaria_flip_task(void)
{
    MabariaTask *t = (MabariaTask *)&D_80162978[D_8015169C];

    mabaria_packet = mabaria_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void mabaria_begin(int targets, int attacker)
{
    mabaria_size = 0x2000;
    mabaria_fade = 0;
    battle_task_start(mabaria_flip_task);
    battle_each_target(targets, attacker, 0, mabaria_target);
    battle_sound(0x20, 0x40, 0x43);
}
