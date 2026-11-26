/* MAGIC/LASER.BIN, Laser: 0x801B0000-0x801B0764, then its texture and sprites to 0x801C88F4. On each target, a frame
 * apart: at frame 3 a beam (a textured quad from the attacker's bone 9 to the target, 8 frames, its texture row
 * stepping) and a flash at the attacker (sound 0x3A), at frame 7 a burst on the target and the hit. GCC 2.6.3, ASPSX
 * 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* battle_scene.c's: a flipbook of sprites, battle_draw_sprite_set draws its frame. */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned int rgbc;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

/* Every task of the file: a target's (target, attacker), the beam (from a to b), the flash and the burst (at a). */
typedef struct {
    short state, frame;
    SVECTOR a, b;
    short target, attacker;
} LaserTask;

long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
int VectorNormal(VECTOR *v0, VECTOR *v1);
long ReadGeomScreen(void);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);

extern unsigned char laser_texture[];          /* the texture */
extern BattleSpriteSet laser_flash;         /* the flash, 3 frames */
extern BattleSpriteSet laser_burst;         /* the burst */
extern unsigned char laser_packets[2][0x10000]; /* past the file: the packets of this frame and the last */
extern POLY_FT4 *laser_packet;               /* the next free packet */

void laser_begin(int targets, int attacker);

void laser_start(int targets, int attacker)
{
    laser_begin(targets, attacker);
}

/* The beam: a quad as wide as 64 units at its depth, across the line from a to b on screen. */
void laser_beam_task(void)
{
    LaserTask *t = (LaserTask *)&D_80162978[D_8015169C];
    SVECTOR s0, s1;
    VECTOR d;
    long p, flag;
    POLY_FT4 *pk;
    int z, g;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    z = RotTransPers(&t->a, (long *)&s0, &p, &flag);
    z += RotTransPers(&t->b, (long *)&s1, &p, &flag);
    z /= 2;
    if (z > 0) {
        pk = laser_packet;
        laser_packet = pk + 1;
        d.vx = s1.vx - s0.vx;
        d.vy = s1.vy - s0.vy;
        d.vz = 0;
        VectorNormal(&d, &d);
        g = ReadGeomScreen();
        d.vx = g * d.vx / z >> 6;
        d.vy = g * d.vy / z >> 6;
        pk->tag = 0x09000000;
        *(unsigned int *)&pk->r0 = 0x2E808080;
        pk->x0 = s0.vx + d.vy;
        pk->y0 = s0.vy - d.vx;
        pk->x1 = s0.vx - d.vy;
        pk->y1 = s0.vy + d.vx;
        pk->x2 = s1.vx + d.vy;
        pk->y2 = s1.vy - d.vx;
        pk->x3 = s1.vx - d.vy;
        pk->y3 = s1.vy + d.vx;
        pk->u0 = pk->u1 = 0;
        pk->u2 = pk->u3 = 0xFF;
        pk->v0 = pk->v2 = t->frame * 32;
        pk->v1 = pk->v3 = t->frame * 32 | 0x1F;
        pk->tpage = 0x2E;
        pk->clut = 0x7808;
        /* the entry, not its address: linked in after whatever the entry points at (the game's) */
        AddPrim((void *)D_801517C0->ot[z >> 2], pk);
    }
    if (D_80062D98)
        return;
    if (++t->frame == 8)
        t->state = -1;
}

void laser_flash_task(void)
{
    LaserTask *t = (LaserTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->a, 0x1000, -200);
    laser_flash.frame = t->frame % 3;
    laser_packet = battle_draw_sprite_set(&laser_flash, D_801517C0->ot, 12, laser_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 8)
        t->state = -1;
}

void laser_burst_task(void)
{
    LaserTask *t = (LaserTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->a, 0x1000, -200);
    laser_burst.frame = t->frame;
    laser_packet = battle_draw_sprite_set(&laser_burst, D_801517C0->ot, 12, laser_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 8)
        t->state = -1;
}

void laser_target_task(void)
{
    LaserTask *t = (LaserTask *)&D_80162978[D_8015169C];
    LaserTask *s;
    SVECTOR unused[5]; /* the game's frame holds 40 bytes nothing uses */
    VECTOR at; /* never set: the flash takes whatever the stack holds (the game's) */

    if (D_80062D98)
        return;
    if (t->frame == 3) {
        s = (LaserTask *)&D_80162978[battle_task_start(laser_beam_task)];
        battle_bone_position(t->attacker, D_801518E4[t->attacker].bone[9], &s->a);
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &s->b);
        s = (LaserTask *)&D_80162978[battle_task_start(laser_flash_task)];
        s->a.vx = at.vx;
        s->a.vy = at.vy;
        s->a.vz = at.vz;
        battle_sound(0x20, &s->b, 0x3A);
    } else if (t->frame == 7) {
        s = (LaserTask *)&D_80162978[battle_task_start(laser_burst_task)];
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &s->a);
        battle_queue_target_hit(t->target);
        t->state = -1;
    }
    t->frame++;
}

void laser_target(int target, int attacker)
{
    LaserTask *t = (LaserTask *)&D_80162978[battle_task_start(laser_target_task)];

    t->target = target;
    t->attacker = attacker;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void laser_flip_task(void)
{
    LaserTask *t = (LaserTask *)&D_80162978[D_8015169C];

    laser_packet = (POLY_FT4 *)laser_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void laser_begin(int targets, int attacker)
{
    battle_queue_tim(laser_texture, 0, 0, 0);
    battle_task_start(laser_flip_task);
    battle_each_target(targets, attacker, 1, laser_target);
}
