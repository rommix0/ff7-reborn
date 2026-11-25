/* MAGIC/BRIZARA.BIN, Ice2: 0x801B0000-0x801B07A4, then its texture and crystal models to 0x801B8F98. On each target
 * three crystals spin and shrink while three more grow, hold and fade, all at once, while sound 0x1D plays panned to
 * the targets. */

#include "magic.h"

/* A target's task: starts the crystals frame by frame and queues the hit on frame 25. */
typedef struct {
    short state, frame, target;
    short pad6[5];
    SVECTOR pos;
} Ice2Target;

/* A crystal at the target's hit bone, turned by rot. The second kind holds for state + 5 frames. */
typedef struct {
    short state, frame;
    short pad4[2];
    SVECTOR rot;
    SVECTOR pos;
} Ice2Crystal;

#define SCALE ((VECTOR *)0x1F800000)
#define SCALE_X (*(int *)0x1F800000)
#define SCALE_Y (*(int *)0x1F800004)
#define SCALE_Z (*(int *)0x1F800008)
#define CRYSTAL_M ((MATRIX *)0x1F800010)

extern BattleDraw brizara_spin_draw; /* the spinning crystal; its shade fades in */
extern BattleDraw brizara_grow_draw; /* the growing one */
extern unsigned char brizara_texture[]; /* the crystals' texture */
extern unsigned char brizara_packets[2][0x10000]; /* past the file: the packets of this frame and the last */
extern unsigned int *brizara_packet; /* the next free packet */

void battle_queue_tim(void *tim, short page, short x, short y);
void brizara_spin_crystal_task(void);
void brizara_grow_crystal_task(void);

/* 15 frames: shrinks from 0xC00 while it turns, fading in over the first 5. */
#ifdef NON_MATCHING
/* Branch layout: the game keeps each branch's shade store and the end case last; GCC here merges the stores. */
void brizara_spin_crystal_task(void)
{
    Ice2Crystal *c = (Ice2Crystal *)&D_80162978[D_8015169C];
    VECTOR *scale = SCALE;
    MATRIX *m = CRYSTAL_M;
    int f;

    scale->vx = scale->vy = scale->vz = -(c->frame * 0xC00) / 15 + 0xC00;
    f = c->frame;
    if (f < 5)
        brizara_spin_draw.shade = (f << 7) / 5;
    else if ((f -= 5) < 10)
        brizara_spin_draw.shade = 0x80;
    else {
        c->state = -1;
        return;
    }
    RotMatrixYXZ(&c->rot, m);
    ScaleMatrix(m, scale);
    m->t[0] = c->pos.vx;
    m->t[1] = c->pos.vy;
    m->t[2] = c->pos.vz;
    CompMatrix(&D_800FA63C.m, m, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    brizara_packet = battle_draw_part(&brizara_spin_draw, D_801517C0->ot, 12, brizara_packet);
    if (D_80062D98)
        return;
    c->frame++;
    c->rot.vx += 0x100;
    c->rot.vy += 0x80;
    c->rot.vz += 0x40;
}
#else
INCLUDE_ASM("asm/magic/brizara/nonmatchings/brizara", brizara_spin_crystal_task);
#endif

/* Grows to 0x800 over 5 frames, holds, then fades out over 5. */
#ifdef NON_MATCHING
/* Branch layout: the game keeps the end case after the third branch; GCC here moves it up. */
void brizara_grow_crystal_task(void)
{
    Ice2Crystal *c = (Ice2Crystal *)&D_80162978[D_8015169C];
    MATRIX *m = CRYSTAL_M;
    VECTOR *scale = SCALE;
    int f;

    f = c->frame;
    if (f < 5) {
        brizara_grow_draw.shade = 0x80;
        SCALE_X = SCALE_Y = SCALE_Z = (f << 11) / 5;
    } else if ((f -= 5) < c->state + 5) {
        brizara_grow_draw.shade = 0x80;
        SCALE_X = SCALE_Y = SCALE_Z = 0x800;
    } else if ((f -= 5 + c->state) < 5) {
        SCALE_X = SCALE_Y = SCALE_Z = 0x800;
        brizara_grow_draw.shade = -(f << 7) / 5 + 0x80;
    } else {
        c->state = -1;
        return;
    }
    RotMatrixYXZ(&c->rot, m);
    ScaleMatrix(m, scale);
    m->t[0] = c->pos.vx;
    m->t[1] = c->pos.vy;
    m->t[2] = c->pos.vz;
    CompMatrix(&D_800FA63C.m, m, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    brizara_packet = battle_draw_part(&brizara_grow_draw, D_801517C0->ot, 12, brizara_packet);
    if (D_80062D98)
        return;
    c->frame++;
}
#else
INCLUDE_ASM("asm/magic/brizara/nonmatchings/brizara", brizara_grow_crystal_task);
#endif

void brizara_target_task(void)
{
    Ice2Target *t = (Ice2Target *)&D_80162978[D_8015169C];
    Ice2Crystal *c;

    if (D_80062D98)
        return;
    if (!t->frame) {
        c = (Ice2Crystal *)&D_80162978[battle_task_start(brizara_spin_crystal_task)];
        c->pos = t->pos;
        c->rot.vx = c->rot.vy = c->rot.vz = 0;
        c = (Ice2Crystal *)&D_80162978[battle_task_start(brizara_spin_crystal_task)];
        c->pos = t->pos;
        c->rot.vx = c->rot.vy = 0x200;
        c->rot.vz = -0x200;
        c = (Ice2Crystal *)&D_80162978[battle_task_start(brizara_spin_crystal_task)];
        c->pos = t->pos;
        c->rot.vx = c->rot.vy = -0x200;
        c->rot.vz = 0x200;
    }
    if (t->frame == 15) {
        c = (Ice2Crystal *)&D_80162978[battle_task_start(brizara_grow_crystal_task)];
        c->state = 4;
        c->pos = t->pos;
        c->rot.vx = c->rot.vy = c->rot.vz = 0;
    }
    if (t->frame == 17) {
        c = (Ice2Crystal *)&D_80162978[battle_task_start(brizara_grow_crystal_task)];
        c->state = 2;
        c->pos = t->pos;
        c->rot.vx = c->rot.vy = 0x200;
        c->rot.vz = -0x200;
    }
    if (t->frame == 19) {
        c = (Ice2Crystal *)&D_80162978[battle_task_start(brizara_grow_crystal_task)];
        c->state = 0;
        c->pos = t->pos;
        c->rot.vx = c->rot.vy = -0x200;
        c->rot.vz = 0x200;
    }
    if (t->frame == 25) {
        battle_queue_target_hit(t->target);
        if (t->frame == 25)
            t->state = -1;
    }
    t->frame++;
}

void brizara_target(int target, int arg)
{
    Ice2Target *t = (Ice2Target *)&D_80162978[battle_task_start(brizara_target_task)];

    t->target = target;
    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void brizara_flip_task(void)
{
    Ice2Target *t = (Ice2Target *)&D_80162978[D_8015169C];

    brizara_packet = (unsigned int *)brizara_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void brizara_start(int targets, int arg)
{
    battle_queue_tim(brizara_texture, 0, 0, 0);
    battle_task_start(brizara_flip_task);
    battle_each_target(targets, arg, 0, brizara_target);
    battle_sound(0x20, battle_pan_of_targets(D_80151774), 0x1D);
}
