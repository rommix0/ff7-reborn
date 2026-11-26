/* MAGIC/JIBAKU1.BIN: 0x801B0000-0x801B03B4, then its texture and a flipbook to 0x801B8588, its packet buffers to the
 * end. For each target, 4 frames apart: 10 bursts flare up round the attacker's hit bone, one a frame, and the target is
 * hit at once. Sound 0x7C at the attacker. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's sprite set (battle_draw_sprite_set), its colour as bytes. */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned char r, g, b, code;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

/* A target's task: 20 frames; a burst: pos. */
typedef struct {
    short state, frame;
    SVECTOR pos; /* the attacker's hit bone */
    short padC[4];
    short target;
} Jibaku1Task;

MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, void *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(int id, int actor, int pan); /* the file's own prototype: no narrowing */
int rand(void);

extern unsigned char jibaku1_texture[]; /* the texture (a TIM) */
extern int jibaku1_burst_frames; /* the burst's frames */
extern BattleSpriteSet jibaku1_burst; /* the burst */
extern unsigned char jibaku1_packets[2][0xC000]; /* the packets of this frame and the last */
extern unsigned int *jibaku1_packet; /* the next free packet */

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void jibaku1_flip_task(void)
{
    Jibaku1Task *t = (Jibaku1Task *)&D_80162978[D_8015169C];

    jibaku1_packet = (unsigned int *)jibaku1_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A burst: a flipbook, once through. */
void jibaku1_burst_task(void)
{
    Jibaku1Task *s = (Jibaku1Task *)&D_80162978[D_8015169C];

    battle_place_scaled(&s->pos, 0x2000, 0);
    jibaku1_burst.frame = s->frame;
    jibaku1_packet = battle_draw_sprite_set(&jibaku1_burst, D_801517C0->ot, 12, jibaku1_packet);
    if (D_80062D98)
        return;
    if (++s->frame >= jibaku1_burst_frames)
        s->state = -1;
}

void jibaku1_target_task(void)
{
    BattleTask *tasks = D_80162978;
    Jibaku1Task *t = (Jibaku1Task *)&tasks[D_8015169C];
    Jibaku1Task *s;

    if (D_80062D98)
        return;
    if ((unsigned short)t->frame < 10) {
        s = (Jibaku1Task *)&tasks[battle_task_start(jibaku1_burst_task)];
        s->pos.vx = t->pos.vx + rand() % 1000 - 500;
        s->pos.vy = t->pos.vy + rand() % 1000 - 500;
        s->pos.vz = t->pos.vz + rand() % 1000 - 500;
    }
    if (!t->frame)
        battle_queue_target_hit(t->target);
    if (++t->frame == 20)
        t->state = -1;
}

void jibaku1_target(int target, int attacker)
{
    Jibaku1Task *t = (Jibaku1Task *)&D_80162978[battle_task_start(jibaku1_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[0], &t->pos);
    t->target = target;
}

void jibaku1_start(int targets, int attacker)
{
    battle_task_start(jibaku1_flip_task);
    battle_queue_tim(jibaku1_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, jibaku1_target);
    battle_play_effect_at_actor(0x7C, attacker, 0);
}
