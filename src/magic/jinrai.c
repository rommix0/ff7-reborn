/* MAGIC/JINRAI.BIN: 0x801B0000-0x801B0310, then its texture, a flipbook, the sections the entry hands back and a
 * sprite set. On each target, 4 frames apart: at frames 22 and 55 a sparkle at its middle (sound 0x155 at the
 * attacker), sound 0x30 at the attacker at 30, the hit at 55; 70 frames. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* The sprite sets battle_draw_sprite_set draws (battle_scene.c's). */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned int rgbc;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

/* A file as loaded, LZS sections (BATTLE.X's): what the entry returns. */
typedef struct {
    int count;
    int offsets[0];
} BattleSections;

/* A target's task: pos the attacker's hit bone, at the target's; the sparkle: pos. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR at;
    short pad14[4];
    short target, attacker;
} JinraiTask;

POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(int id, int actor, int pan); /* the file's own prototype: no narrowing */

extern unsigned char jinrai_texture[]; /* the texture (a TIM) */
extern int jinrai_sparkle_frames; /* the sparkle's frames */
extern BattleSections jinrai_sections; /* what the entry returns */
extern BattleSpriteSet jinrai_sparkle; /* the sparkle */

void jinrai_begin(int targets, int attacker);

BattleSections *jinrai_start(int targets, int attacker)
{
    jinrai_begin(targets, attacker);
    return &jinrai_sections;
}

/* The sparkle: a flipbook, once through. */
void jinrai_sparkle_task(void)
{
    JinraiTask *t = (JinraiTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x3000, 0);
    jinrai_sparkle.frame = t->frame;
    D_80163C74 = (unsigned int *)battle_draw_sprite_set(&jinrai_sparkle, D_801517C0->ot, 12, (POLY_FT4 *)D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame == jinrai_sparkle_frames)
        t->state = -1;
}

void jinrai_target_task(void)
{
    BattleTask *tasks = D_80162978;
    JinraiTask *t = (JinraiTask *)&tasks[D_8015169C];
    JinraiTask *s;

    if (D_80062D98)
        return;
    if (t->frame == 22 || t->frame == 55) {
        s = (JinraiTask *)&tasks[battle_task_start(jinrai_sparkle_task)];
        s->pos.vx = t->at.vx;
        s->pos.vy = t->at.vy;
        s->pos.vz = t->at.vz;
        battle_play_effect_at_actor(0x155, t->attacker, 0);
    }
    if (t->frame == 30)
        battle_play_effect_at_actor(0x30, t->attacker, 0);
    if (t->frame == 55)
        battle_queue_target_hit(t->target);
    if (++t->frame == 70)
        t->state = -1;
}

void jinrai_target(int target, int attacker)
{
    JinraiTask *t = (JinraiTask *)&D_80162978[battle_task_start(jinrai_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[0], &t->pos);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->at);
    t->target = target;
    t->attacker = attacker;
}

void jinrai_begin(int targets, int attacker)
{
    battle_queue_tim(jinrai_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, jinrai_target);
}
