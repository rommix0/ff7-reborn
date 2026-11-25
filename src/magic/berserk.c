/* MAGIC/BERSERK.BIN, Berserk: two sprite sets as read-only data, then 0x801B0018-0x801B0858, then its TIM, model and
 * flipbooks to 0x801D1334. At each target (8 frames apart from 4 targets on) a flash spins and grows, a flipbook burst
 * flares and fades, and three puffs rise for 8 frames; the hit and sound 0x42 come at once. GCC 2.6.3, ASPSX 2.21,
 * -G0, divides checked (--expand-div). */

#include "magic.h"

/* battle_draw_sprite_set's set (battle_scene.c's BattleSpriteSet), its colour a byte at a time. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BerserkSprites;

/* A target's task. */
typedef struct {
    short state;
    short frame;
    short target;
    short arg;
    SVECTOR pos;
} BerserkTarget;

/* The flash, the burst or a puff. */
typedef struct {
    short state;
    short frame;
    short pad4[2];
    SVECTOR pos;
    SVECTOR vel; /* a puff's */
    short dist; /* the burst's */
} BerserkPart;

void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(BerserkSprites *set, unsigned int *ot, int shift, void *p);
int battle_pan_of(SVECTOR *v);
int battle_count_targets(int mask);
int rsin(int a);
int rcos(int a);

extern unsigned char berserk_tim[]; /* the TIM */
extern unsigned char berserk_burst_book[], berserk_puff_book[]; /* the burst's and the puff's flipbooks */
extern BattleDraw berserk_flash_draw; /* the flash */
extern SVECTOR berserk_flash_turn; /* its turn */
extern unsigned char berserk_packets[2][0xF000]; /* the packets of this frame and the last */
extern void *berserk_packet; /* the next free packet */

void berserk_begin(int targets, int attacker);

void berserk_start(int targets, int attacker)
{
    berserk_begin(targets, attacker);
}

/* The flash: spins, flickering through four quarters of its texture, fading from frame 12; 22 frames. */
void berserk_flash_task(void)
{
    BerserkPart *t = (BerserkPart *)&D_80162978[D_8015169C];
    MATRIX m;
    VECTOR scale;
    MATRIX unused_m; /* declared and never used: the game's frame has room for them */
    SVECTOR unused_v;
    int f;

    f = t->frame & 3;
    berserk_flash_draw.uv = (f & 1) << 7;
    berserk_flash_draw.tpage = f >> 1 | 0x20;
    berserk_flash_turn.vy = (t->frame * 80) & 0xFFF;
    /* A grow over 0 frames: full size at once; the divide by zero never runs. */
    if (t->frame < 0)
        scale.vx = scale.vy = scale.vz = (t->frame << 12) / 0;
    else
        scale.vx = scale.vy = scale.vz = 0x1000;
    if (t->frame < 12)
        berserk_flash_draw.shade = 0x80;
    else
        berserk_flash_draw.shade = 0x80 - ((t->frame - 12) << 7) / 10;
    SetFarColor(0, 0, 0);
    RotMatrixYXZ(&berserk_flash_turn, &m);
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    berserk_packet = battle_draw_part(&berserk_flash_draw, D_801517C0->ot, 12, berserk_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= 22)
        t->state = -1;
}

/* The burst: flickers through four frames, fading from frame 12; 17 frames. */
void berserk_burst_task(void)
{
    BerserkSprites set = { berserk_burst_book, 0x80, 0x80, 0x80, 0x2E, 0, 0 };
    BerserkPart *t = (BerserkPart *)&D_80162978[D_8015169C];

    set.frame = t->frame & 3;
    if (t->frame < 12)
        set.r = set.g = set.b = 0x80;
    else
        set.r = set.g = set.b = 0x80 - ((t->frame - 12) << 7) / 5;
    battle_place_scaled(&t->pos, 0x2500, t->dist);
    berserk_packet = battle_draw_sprite_set(&set, D_801517C0->ot, 12, berserk_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= 17)
        t->state = -1;
}

/* A puff: rises through its flipbook; 14 frames. */
void berserk_puff_task(void)
{
    BerserkSprites set = { berserk_puff_book, 0x80, 0x80, 0x80, 0x2E, 0, 0 };
    BerserkPart *t = (BerserkPart *)&D_80162978[D_8015169C];

    set.frame = t->frame;
    battle_place_scaled(&t->pos, 0x1500, 0);
    berserk_packet = battle_draw_sprite_set(&set, D_801517C0->ot, 12, berserk_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    t->vel.vy -= 8;
    if (++t->frame >= 14)
        t->state = -1;
}

/* Starts the flash and the burst, then three puffs a frame for 8 frames, outwards on the floor. */
void berserk_target_task(void)
{
    BerserkTarget *t = (BerserkTarget *)&D_80162978[D_8015169C];
    BerserkPart *p;
    int i, a;

    if (D_80062D98)
        return;
    if (!t->frame) {
        p = (BerserkPart *)&D_80162978[battle_task_start(berserk_flash_task)];
        p->pos = t->pos;
        p->pos.vy = 0;
    }
    if (!t->frame) {
        p = (BerserkPart *)&D_80162978[battle_task_start(berserk_burst_task)];
        p->pos = t->pos;
        p->dist = -D_801518E4[t->target].size;
    }
    if ((unsigned short)t->frame < 8) {
        for (i = 0; i < 3; i++) {
            p = (BerserkPart *)&D_80162978[battle_task_start(berserk_puff_task)];
            p->pos = t->pos;
            p->pos.vy = 0;
            a = rand() & 0xFFF;
            p->pos.vx += rsin(a) * 250 >> 12;
            p->pos.vz += rcos(a) * 250 >> 12;
            p->vel.vx = (unsigned)(rsin(a) * 35) >> 11;
            p->vel.vz = (unsigned)(rcos(a) * 35) >> 11;
            p->vel.vy = 0;
        }
    }
    if (t->frame == 8)
        t->state = -1;
    t->frame++;
}

void berserk_target(int target, int arg)
{
    BerserkTarget *t = (BerserkTarget *)&D_80162978[battle_task_start(berserk_target_task)];

    t->arg = arg;
    t->target = target;
    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
    battle_queue_target_hit(target);
    battle_sound(0x20, battle_pan_of(&D_801518E4[target].node.pos), 0x42);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void berserk_flip_task(void)
{
    BerserkPart *t = (BerserkPart *)&D_80162978[D_8015169C];

    berserk_packet = berserk_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void berserk_begin(int targets, int attacker)
{
    int every = battle_count_targets(targets) < 4 ? 0 : 8;

    battle_queue_tim(berserk_tim, 0, 0, 0);
    battle_task_start(berserk_flip_task);
    battle_each_target(targets, attacker, every, berserk_target);
}
