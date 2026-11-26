/* MAGIC/GATTAI.BIN: the attacker grows for 16 frames while the other two party members fade out; a task holds the
 * effect open for 30 frames. No model of its own. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

extern unsigned char D_800F8374; /* the frames of a colour fade */

int battle_task60_start(void (*fn)(void));
void battle_lift_task(void);
void battle_play_effect(unsigned short id);

/* Holds the effect open: t.x4 frames. */
void gattai_hold_task(void)
{
    if (!D_80162978[D_8015169C].t.x4)
        D_80162978[D_8015169C].t.state = -1;
    D_80162978[D_8015169C].t.x4--;
}

int gattai_start(int targets, int attacker)
{
    int k;

    D_80162978[battle_task_start(gattai_hold_task)].t.x4 = 30;
    /* battle_lift_task's record: x2 the scale step, x4 frames, x6 the actor */
    k = battle_task60_start(battle_lift_task);
    D_801621F0[k].p.x4 = 16;
    D_801621F0[k].p.x6 = attacker;
    D_801621F0[k].p.x2 = 0x100;
    D_800F8374 = 0xE;
    battle_play_effect(0x29);
    if (attacker == 0) {
        D_801518E4[1].flags3E |= 2;
        D_801518E4[2].flags3E |= 2;
    }
    if (attacker == 1) {
        D_801518E4[0].flags3E |= 2;
        D_801518E4[2].flags3E |= 2;
    }
    if (attacker == 2) {
        D_801518E4[0].flags3E |= 2;
        D_801518E4[1].flags3E |= 2;
    }
    return 0;
}
