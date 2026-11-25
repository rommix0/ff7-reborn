/* MAGIC/AEROGA.BIN, Aeroga: 0x801B0000-0x801B0A64, then its data, the streak pool and two 48 KB packet buffers. A
 * whirlwind on each target: every other frame for 16 frames a task starts that winds a spiral of streaks out and up
 * around the target, each streak a translucent gouraud band in cycling colours. Sound 0xA3 at each target, the hit at
 * frame 50, the colours fade from frame 45. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* A streak: a band from a to b, 50 units above and below, alive while state is set; 2 frames a step to 16. */
typedef struct {
    short state, frame;
    SVECTOR a, b;
} AeroStreak;

typedef struct {
    unsigned char r, g, b, cd;
} CVECTOR;

/* A target's task: 60 frames. */
typedef struct {
    short state, frame;
    short pad4[4];
    SVECTOR pos; /* the target's hit bone */
    short pad14[4];
    short target;
} AeroTarget;

/* A spiral: turns 0x100 a frame around pos, its radius growing by step, two streaks a frame. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC[4];
    short angle, radius, step;
} AeroSpiral;

int rsin(int a);
int rcos(int a);
long RotAverage4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                 long *p, long *flag);
void battle_play_effect_at_actor(int id, int actor, int pan); /* the file's own prototype: no narrowing */

extern short aeroga_brightness; /* the streaks' brightness */
extern short aeroga_done; /* set once the targets' tasks end: the spirals end */
extern short aeroga_colours[7][3]; /* the streaks' colours, a step each */
extern short aeroga_rises[]; /* each spiral's rise, by the frame it starts */
extern AeroStreak aeroga_streaks[200];
extern unsigned char aeroga_packets[2][0xC000]; /* the packets of this frame and the last */
extern unsigned int *aeroga_packet; /* the next free packet */

void aeroga_begin(int targets, int arg);

void aeroga_start(int targets, int arg)
{
    aeroga_begin(targets, arg);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void aeroga_flip_task(void)
{
    AeroTarget *t = (AeroTarget *)&D_80162978[D_8015169C];

    aeroga_packet = (unsigned int *)aeroga_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void aeroga_streak_draw(AeroStreak *s)
{
    SVECTOR v0, v1, v2, v3;
    CVECTOR c0, c1;
    long p, flag;
    POLY_G4 *pk;
    int z, code;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    v0.vx = s->a.vx;
    v0.vy = s->a.vy - 50;
    v0.vz = s->a.vz;
    v1.vx = s->b.vx;
    v1.vy = s->b.vy - 50;
    v1.vz = s->b.vz;
    v2.vx = s->a.vx;
    v2.vy = s->a.vy + 50;
    v2.vz = s->a.vz;
    v3.vx = s->b.vx;
    v3.vy = s->b.vy + 50;
    v3.vz = s->b.vz;
    code = 0x3A000000;
    pk = (POLY_G4 *)aeroga_packet;
    z = RotAverage4(&v0, &v1, &v2, &v3, (long *)&pk->x0, (long *)&pk->x1, (long *)&pk->x2, (long *)&pk->x3, &p, &flag);
    if (z > 0) {
        c0.r = aeroga_colours[(short)(s->frame % 7)][0] * aeroga_brightness >> 1;
        c0.g = aeroga_colours[(short)(s->frame % 7)][1] * aeroga_brightness >> 1;
        c0.b = aeroga_colours[(short)(s->frame % 7)][2] * aeroga_brightness >> 1;
        c1.r = aeroga_colours[(s->frame + 1) % 7][0] * aeroga_brightness >> 1;
        c1.g = aeroga_colours[(s->frame + 1) % 7][1] * aeroga_brightness >> 1;
        c1.b = aeroga_colours[(s->frame + 1) % 7][2] * aeroga_brightness >> 1;
        pk->tag = 0x08000000;
        *(int *)&pk->r0 = *(int *)&pk->r2 = c0.r | code | c0.g << 8 | c0.b << 16;
        *(int *)&pk->r1 = *(int *)&pk->r3 = c1.r | code | c1.g << 8 | c1.b << 16;
        AddPrim(&D_801517C0->ot[z >> 2], pk);
        aeroga_packet = (unsigned int *)(pk + 1);
    }
    if (D_80062D98)
        return;
    s->frame += 2;
    if (s->frame >= 16)
        s->state = 0;
}

void aeroga_streaks_draw(void)
{
    int i;

    for (i = 0; i < 200; i++)
        if (aeroga_streaks[i].state)
            aeroga_streak_draw(&aeroga_streaks[i]);
}

AeroStreak *aeroga_streak_alloc(void)
{
    int i;

    for (i = 0; i < 200; i++) {
        if (!aeroga_streaks[i].state) {
            aeroga_streaks[i].state = 1;
            return &aeroga_streaks[i];
        }
    }
    return 0;
}

void aeroga_spiral_task(void)
{
    AeroSpiral *t = (AeroSpiral *)&D_80162978[D_8015169C];
    SVECTOR to, from;
    AeroStreak *s;
    short i;

    if (D_80062D98)
        return;
    for (i = 0; i < 2; i++) {
        from.vx = rcos(t->angle) * t->radius >> 12;
        from.vz = rsin(t->angle) * t->radius >> 12;
        t->angle += 0x100;
        t->radius += t->step;
        to.vx = rcos(t->angle) * t->radius >> 12;
        to.vz = rsin(t->angle) * t->radius >> 12;
        s = aeroga_streak_alloc();
        if (s) {
            s->a.vx = to.vx + t->pos.vx;
            s->a.vy = t->pos.vy;
            s->a.vz = to.vz + t->pos.vz;
            s->b.vx = from.vx + t->pos.vx;
            s->b.vy = t->pos.vy;
            s->b.vz = from.vz + t->pos.vz;
            s->frame = 1 - i;
        }
    }
    if (aeroga_done)
        t->state = -1;
}

void aeroga_target_task(void);

#ifdef NON_MATCHING
/* One register: the game adds the rise into the random height (mod + A in v0), this C the other way round (A + mod in
 * a1); a few dozen orderings of the sum tried. */
void aeroga_target_task(void)
{
    AeroTarget *t = (AeroTarget *)&D_80162978[D_8015169C];
    AeroSpiral *w;
    int rise;
    short ang;

    aeroga_streaks_draw();
    if (D_80062D98)
        return;
    if ((unsigned short)t->frame < 16 && !(t->frame & 1)) {
        w = (AeroSpiral *)&D_80162978[battle_task_start(aeroga_spiral_task)];
        rise = aeroga_rises[t->frame >> 1];
        ang = rise << 7;
        w->pos.vx = t->pos.vx;
        w->pos.vy = ang + t->pos.vy - 0x232 + rand() % 100;
        w->pos.vz = t->pos.vz;
        w->radius = (rsin(ang * 2) * 600 >> 12) + 200;
        w->step = (rsin(ang * 2) * 5 >> 12) + 5;
        w->angle = rand() % 4096;
    }
    if (t->frame == 50)
        battle_queue_target_hit(t->target);
    if (t->frame >= 45)
        aeroga_brightness--;
    if (++t->frame == 60) {
        aeroga_done = 1;
        t->state = -1;
    }
}
#else
INCLUDE_ASM("asm/magic/aeroga/nonmatchings/aeroga", aeroga_target_task);
#endif

void aeroga_target(int target, int arg)
{
    AeroTarget *t = (AeroTarget *)&D_80162978[battle_task_start(aeroga_target_task)];

    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
    t->target = target;
    battle_play_effect_at_actor(0xA3, target, 0x40);
}

void aeroga_begin(int targets, int arg)
{
    int i;

    battle_task_start(aeroga_flip_task);
    battle_each_target(targets, arg, 4, aeroga_target);
    for (i = 0; i < 200; i++)
        aeroga_streaks[i].state = 0;
}
