/* MAGIC/BOOST.BIN: 0x801B0000-0x801B04CC, then its texture, sprites and models to 0x801BA27C. At each target's bone:
 * sound 0x30, then 16 sparks burst out along the ground with a flipbook on the target and sound 0x15A, then a flash,
 * the hit and sound 0x141, the sounds panned to the attacker. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's: a flipbook of sprites, battle_draw_sprite_set draws its frame. */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned int rgbc;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

int rsin(int a);
int rcos(int a);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
void battle_start_actor_flipbook(int actor, int kind, int scale);
void battle_queue_tim(void *tim, short page, short x, short y);

/* A target's task: 100 frames, the burst at 0x3A, the flash and the hit at 0x44. */
typedef struct {
    short state, frame;
    short pad4[4];
    SVECTOR pos; /* the target's bone */
    short pad14[4];
    short target, attacker;
} BoostTarget;

/* A sprite: the burst's sparks drift by vel, the flash stands still. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
} BoostSprite;

extern unsigned char boost_texture[]; /* the sprites' texture */
extern BattleSpriteSet boost_sprites[2]; /* the flash, a spark */
extern int boost_flash_frames; /* the flash's frames */
extern int boost_spark_frames; /* a spark's frames */
extern unsigned char boost_sections[]; /* the models' sections, handed back to BATTLE.X */

void boost_begin(int targets, int attacker);

void *boost_start(int targets, int attacker)
{
    boost_begin(targets, attacker);
    return boost_sections;
}

void boost_flash_task(void)
{
    BoostSprite *s = (BoostSprite *)&D_80162978[D_8015169C];

    battle_place_scaled(&s->pos, 0x2000, 0);
    boost_sprites[0].frame = s->frame;
    D_80163C74 = battle_draw_sprite_set(&boost_sprites[0], D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++s->frame == boost_flash_frames)
        s->state = -1;
}

void boost_spark_task(void)
{
    BoostSprite *s = (BoostSprite *)&D_80162978[D_8015169C];

    battle_place_scaled(&s->pos, 0x2000, 0);
    boost_sprites[1].frame = s->frame;
    D_80163C74 = battle_draw_sprite_set(&boost_sprites[1], D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    s->pos.vx += s->vel.vx;
    s->pos.vy += s->vel.vy;
    s->pos.vz += s->vel.vz;
    if (++s->frame == boost_spark_frames)
        s->state = -1;
}

void boost_target_task(void)
{
    BoostTarget *t = (BoostTarget *)&D_80162978[D_8015169C];
    BoostSprite *s;
    short i;
    int a;

    if (D_80062D98)
        return;
    if (t->frame == 0x20)
        battle_play_effect_at_actor(0x30, t->attacker, 0);
    if (t->frame == 0x3A) {
        for (i = 0; i < 16; i++) {
            s = (BoostSprite *)&D_80162978[battle_task_start(boost_spark_task)];
            a = i << 8;
            s->pos.vx = t->pos.vx;
            s->pos.vy = 0;
            s->pos.vz = t->pos.vz;
            s->vel.vx = (unsigned)(rsin(a) * 25) >> 9;
            s->vel.vz = (unsigned)(rcos(a) * 25) >> 9;
            s->vel.vy = -rand() % 200;
        }
        battle_start_actor_flipbook(t->target, 0x21, 0x1000);
        battle_play_effect_at_actor(0x15A, t->attacker, 0);
    }
    if (t->frame == 0x44) {
        s = (BoostSprite *)&D_80162978[battle_task_start(boost_flash_task)];
        s->pos.vx = t->pos.vx;
        s->pos.vy = t->pos.vy;
        s->pos.vz = t->pos.vz;
        battle_queue_target_hit(t->target);
        battle_play_effect_at_actor(0x141, t->attacker, 0);
    }
    if (++t->frame == 100)
        t->state = -1;
}

void boost_target(int target, int attacker)
{
    BoostTarget *t = (BoostTarget *)&D_80162978[battle_task_start(boost_target_task)];

    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
    t->target = target;
    t->attacker = attacker;
}

void boost_begin(int targets, int attacker)
{
    battle_queue_tim(boost_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, boost_target);
}
