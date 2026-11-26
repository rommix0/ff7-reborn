/* MAGIC/GRAVIDE.BIN, Demi: 0x801B0000-0x801B07A0, then its TIM and three flipbooks with their sets to 0x801D0A64. From
 * the attacker a ball flies to each target over 8 frames (8 frames apart), dropping a trail of shrinking sprites; at
 * the target a sphere swells and a 12-frame swirl spins for 36 frames as the hit lands. Sounds 0x50 and 0x1E. GCC
 * 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_draw_sprite_set's set (battle_scene.c's BattleSpriteSet). */
typedef struct {
    unsigned char *data;
    unsigned int col;
    unsigned short frame, clut;
} GravideSprites;

/* A target's ball, a trail sprite, the sphere or the swirl. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel; /* the ball's, a frame */
    short scale, grow; /* the sphere's */
    short target;
} GravideTask;

void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(GravideSprites *set, unsigned int *ot, int shift, void *p);
void battle_add_draw_mode(void *ot, unsigned short tpage);
int battle_pan_of(SVECTOR *v);

extern unsigned char gravide_tim[]; /* the TIM */
extern GravideSprites gravide_trail_sprites; /* the trail */
extern GravideSprites gravide_sphere_sprites; /* the sphere */
extern GravideSprites gravide_swirl_sprites; /* the swirl */
extern unsigned char gravide_packets[2][0xF000]; /* past the file: the packets of this frame and the last */
extern void *gravide_packet; /* the next free packet */

/* A trail sprite: its flipbook from the frame it was dropped at, 3 frames a step, to frame 5. */
void gravide_trail_task(void)
{
    GravideTask *t = (GravideTask *)&D_80162978[D_8015169C];
    MATRIX *m;

    gravide_trail_sprites.frame = t->frame;
    m = battle_place_scaled(&t->pos, 0x800, 0);
    if (m->t[2] > 0) {
        /* The game passes the slot's link, not the slot: the mode goes in after the slot's first packet. */
        battle_add_draw_mode((void *)D_801517C0->ot[m->t[2] >> 4], 0x20);
        gravide_packet = battle_draw_sprite_set(&gravide_trail_sprites, D_801517C0->ot, 12, gravide_packet);
    }
    if (D_80062D98)
        return;
    if ((t->frame += 3) >= 5)
        t->state = -1;
}

/* The sphere: swells fast then slows and shrinks, drawn nearer the camera the bigger it is; 36 frames. */
void gravide_sphere_task(void)
{
    GravideTask *t = (GravideTask *)&D_80162978[D_8015169C];
    MATRIX *m = battle_place_scaled(&t->pos, t->scale, -(t->scale >> 4));

    if (m->t[2] > 0) {
        battle_add_draw_mode((void *)D_801517C0->ot[m->t[2] >> 4], 0x20);
        gravide_packet = battle_draw_sprite_set(&gravide_sphere_sprites, D_801517C0->ot, 12, gravide_packet);
    }
    if (D_80062D98)
        return;
    t->scale += t->grow;
    t->grow -= 40;
    if (++t->frame >= 36)
        t->state = -1;
}

/* The swirl: its 12 frames over and over for 36. */
void gravide_swirl_task(void)
{
    GravideTask *t = (GravideTask *)&D_80162978[D_8015169C];

    gravide_swirl_sprites.frame = t->frame % 12;
    battle_place_scaled(&t->pos, 0x1000, -200);
    gravide_packet = battle_draw_sprite_set(&gravide_swirl_sprites, D_801517C0->ot, 12, gravide_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= 36)
        t->state = -1;
}

/* The ball: three trail sprites a frame along its path; at frame 8 the sphere, the swirl, the hit. */
void gravide_ball_task(void)
{
    GravideTask *t = (GravideTask *)&D_80162978[D_8015169C];
    GravideTask *p;

    if (D_80062D98)
        return;
    p = (GravideTask *)&D_80162978[battle_task_start(gravide_trail_task)];
    p->pos = t->pos;
    p->frame = 2;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    p = (GravideTask *)&D_80162978[battle_task_start(gravide_trail_task)];
    p->pos = t->pos;
    p->frame = 1;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    p = (GravideTask *)&D_80162978[battle_task_start(gravide_trail_task)];
    p->pos = t->pos;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    if (++t->frame < 8)
        return;
    p = (GravideTask *)&D_80162978[battle_task_start(gravide_swirl_task)];
    p->pos = t->pos;
    p = (GravideTask *)&D_80162978[battle_task_start(gravide_sphere_task)];
    p->pos = t->pos;
    p->scale = 0x200;
    p->grow = 720;
    battle_queue_target_hit(t->target);
    battle_sound(0x20, battle_pan_of(&D_801518E4[t->target].node.pos), 0x1E);
    t->state = -1;
}

/* The ball leaves the attacker's bone for the target's, a 24th of the way a frame. */
void gravide_target(int target, int attacker)
{
    GravideTask *t = (GravideTask *)&D_80162978[battle_task_start(gravide_ball_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[0], &t->pos);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->vel);
    t->target = target;
    t->vel.vx = (t->vel.vx - t->pos.vx) / 24;
    t->vel.vy = (t->vel.vy - t->pos.vy) / 24;
    t->vel.vz = (t->vel.vz - t->pos.vz) / 24;
    battle_sound(0x20, battle_pan_of(&D_801518E4[attacker].node.pos), 0x50);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void gravide_flip_task(void)
{
    GravideTask *t = (GravideTask *)&D_80162978[D_8015169C];

    gravide_packet = gravide_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void gravide_start(int targets, int attacker)
{
    battle_queue_tim(gravide_tim, 0, 0, 0);
    battle_task_start(gravide_flip_task);
    battle_each_target(targets, attacker, 8, gravide_target);
}
