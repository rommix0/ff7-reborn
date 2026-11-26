/* MAGIC/FIRE.BIN, Fire: 0x801B0000-0x801B039C, then its texture and flipbook. Its texture is queued; on each target a
 * 14-frame flipbook of flame burns at a bone, a new one every other frame for 5 frames, each at a bone a random 1-16
 * further on, pulled toward the camera by the target's size. The hit lands on the first frame. Sound 9 panned to
 * the targets. GCC 2.6.3, ASPSX 2.21, -G0, its divide checked (--expand-div). */

#include "magic.h"

/* A flipbook as battle_draw_sprite_set draws it (battle_scene.c's BattleSpriteSet). */
typedef struct {
    unsigned char *data;
    unsigned int rgbc;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

/* A flame: its flipbook at pos, pulled toward the camera by dist. */
typedef struct {
    short state, frame;
    short pad4[2];
    SVECTOR pos;
    short pad10;
    short dist;
} FireFlame;

/* A target's task: a flame at bone every other frame. */
typedef struct {
    short state, frame, target, bone;
    short pad8[5];
    short dist;
} FireTarget;

MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void func_8001C3C4(int targets, int attacker);

extern unsigned char fire_tim[]; /* the texture (a TIM) */
extern BattleSpriteSet fire_flame; /* the flame */
extern unsigned char fire_packets[2][0x4000]; /* past the file: the packets of this frame and the last */
extern POLY_FT4 *fire_packet; /* the next free packet */

void fire_flame_task(void)
{
    FireFlame *f = (FireFlame *)&D_80162978[D_8015169C];

    battle_place_scaled(&f->pos, 0x1000, f->dist);
    fire_flame.frame = f->frame;
    fire_packet = battle_draw_sprite_set(&fire_flame, D_801517C0->ot, 12, fire_packet);
    if (D_80062D98)
        return;
    if (++f->frame >= 14)
        f->state = -1;
}

void fire_target_task(void)
{
    FireTarget *t = (FireTarget *)&D_80162978[D_8015169C];
    FireFlame *f;
    VECTOR unused; /* stack the game reserves and never uses */

    if (D_80062D98)
        return;
    if (!t->frame)
        battle_queue_target_hit(t->target);
    if (!(t->frame & 1)) {
        f = (FireFlame *)&D_80162978[battle_task_start(fire_flame_task)];
        t->bone = (t->bone + (rand() & 0xF) + 1) % D_801518E4[t->target].bone_count;
        battle_bone_position(t->target, t->bone, &f->pos);
        f->dist = t->dist;
    }
    if (++t->frame >= 5)
        t->state = -1;
}

void fire_target(int target, int attacker)
{
    FireTarget *t = (FireTarget *)&D_80162978[battle_task_start(fire_target_task)];

    t->target = target;
    t->bone = 0;
    t->dist = -D_801518E4[target].size;
}

/* Swaps the packet buffers with the frame's; ends when it's the last task running. */
void fire_flip_task(void)
{
    BattleTask *t = &D_80162978[D_8015169C];

    fire_packet = (POLY_FT4 *)(D_800F8368 ? fire_packets[0] : fire_packets[1]);
    if (D_80162080 < 2)
        t->t.state = -1;
}

void fire_begin(int targets, int attacker)
{
    battle_queue_tim(fire_tim, 0, 0, 0);
    battle_each_target(targets, attacker, 0, fire_target);
    battle_task_start(fire_flip_task);
    battle_sound(0x20, battle_pan_of_targets(D_80151774), 9);
}

/* The entry. It calls into the exe, not fire_begin above: a stale link (hakou, knights, titan and vahamut2 do too). */
void fire_start(int targets, int attacker)
{
    func_8001C3C4(targets, attacker);
}
