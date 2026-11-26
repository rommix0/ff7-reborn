/* MAGIC/QUEIK.BIN: 0x801B0000-0x801B03CC, then its texture and flash model to 0x801B8AE8, and its two 48 KB packet
 * buffers. A flash grows at each target's feet, sized by the target, and the target is hit at frame 14; sound 0x47
 * panned to the targets. CLUB1.BIN's flash, alone. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* The flash on the target as it's hit: grows 8 frames, holds, then shrinks from frame 14. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short size, step;
    short target;
} QueikFlash;

#define DRAW ((BattleDraw *)0x1F800000)

MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
void battle_queue_tim(void *tim, short page, short x, short y);

extern unsigned char queik_texture[]; /* the texture (a TIM) */
extern unsigned char queik_flash_model[]; /* the flash */
extern unsigned char queik_packets0[0xC000], queik_packets1[0xC000]; /* the packets of this frame and the last */
extern unsigned int *queik_packet; /* the next free packet */
extern int *queik_flip; /* the flip task's record */

void queik_begin(int targets, int attacker);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void queik_flip_task(void)
{
    queik_packet = !D_800F8368 ? (unsigned int *)queik_packets0 : (unsigned int *)queik_packets1;
    if (D_80162080 < 2)
        *queik_flip = -1;
}

void queik_start(int targets, int attacker)
{
    queik_begin(targets, attacker);
}

void queik_flash_task(void)
{
    QueikFlash *f = (QueikFlash *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = f->pos.vx;
    m.t[1] = f->pos.vy;
    m.t[2] = f->pos.vz;
    scale.vx = scale.vy = scale.vz = (f->size << 12) / 600;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = queik_flash_model;
    DRAW->flags = 0;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    queik_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, queik_packet);
    if (f->frame >= 22)
        f->state = -1;
    if (D_80062D98)
        return;
    if (f->frame == 14)
        battle_queue_target_hit(f->target);
    if (f->frame < 8)
        f->size += f->step;
    else if (f->frame >= 14)
        f->size -= f->step;
    f->frame++;
}

/* The flash at the target's feet, sized by the target. */
void queik_flash(int target, int attacker)
{
    QueikFlash *f = (QueikFlash *)&D_80162978[battle_task_start(queik_flash_task)];

    battle_bone_position(target, D_801518E4[target].bone[0], &f->pos);
    f->pos.vy = 0;
    f->size = 0;
    f->step = D_801518E4[target].size + 0xE0;
    if (f->step > 0x76C)
        f->step = 0x76C;
    f->step /= 8;
    f->target = target;
}

void queik_begin(int targets, int attacker)
{
    queik_flip = (int *)&D_80162978[battle_task_start(queik_flip_task)];
    battle_queue_tim(queik_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 1, queik_flash);
    battle_sound(0x20, battle_pan_of_targets(targets), 0x47);
}
