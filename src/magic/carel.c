/* MAGIC/CAREL.BIN: ten sparkle effects, each a start (its own sound) and a per-target spawner; the entry runs one
 * (sound 0x166), nothing in the file calls the other nine. A spawner, for 30 (or 15) frames, throws two sparkles a frame
 * at random bones of its target, then queues the hit. A sparkle is a 31x31 sprite of a 9-frame (8 for v 0x80)
 * flipbook whose row (v) and palette set the colour. Needs MASPSXFLAGS=--expand-div. */

#include "magic.h"

/* A spawner's task, and a sparkle's: they share the colour fields, which a spawner hands on. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    unsigned char xC;
    unsigned char v;      /* the flipbook's row in the texture */
    unsigned short clut;
    short scale;
    short target, bone;   /* the spawner's: the next sparkle goes a few bones on */
    unsigned short tpage;
} CarelSpark;

/* battle_draw_sprite's sprite as this file lays it out in the scratchpad. */
typedef struct {
    short x, y;
    unsigned char u, v, w, h;
    unsigned int rgbc;
    unsigned short tpage, clut;
} CarelSprite;
#define SPRITE ((CarelSprite *)0x1F800000)

typedef struct BattleSprite BattleSprite;
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite(BattleSprite *s, unsigned int *ot, int shift, POLY_FT4 *p);
int battle_count_targets(int mask);
int rand(void);

extern unsigned char carel_sparkle_u[]; /* the flipbook's u per frame */
extern unsigned short carel_palettes[]; /* palettes the many-coloured spawner picks from, 5 with the 2 bytes after */
extern unsigned char carel_packets[2][0x10000]; /* past the file: the packets of this frame and the last */
extern POLY_FT4 *carel_packet; /* the next free packet */

void carel_begin(int targets, int arg);

void carel_start(int targets, int arg)
{
    carel_begin(targets, arg);
}

void carel_sparkle_task(void)
{
    CarelSpark *s = (CarelSpark *)&D_80162978[D_8015169C];
    int frame;

    battle_place_scaled(&s->pos, s->scale, -500);
    SPRITE->x = SPRITE->y = -16;
    SPRITE->u = carel_sparkle_u[s->frame];
    SPRITE->v = s->v;
    SPRITE->h = SPRITE->w = 31;
    SPRITE->tpage = s->tpage;
    SPRITE->clut = s->clut;
    SPRITE->rgbc = 0x2E808080;
    carel_packet = battle_draw_sprite((BattleSprite *)SPRITE, D_801517C0->ot, 12, carel_packet);
    if (D_80062D98)
        return;
    frame = ++s->frame;
    if (s->v == 0x80 ? frame >= 8 : frame >= 9)
        s->state = -1;
}

void carel_spawner_task(void)
{
    CarelSpark *t = (CarelSpark *)&D_80162978[D_8015169C];
    CarelSpark *s;
    int i;

    if (D_80062D98)
        return;
    for (i = 0; i < 2; i++) {
        t->bone = (t->bone + (rand() & 3) + 1) % D_801518E4[t->target].bone_count;
        s = (CarelSpark *)&D_80162978[battle_task_start(carel_sparkle_task)];
        battle_bone_position(t->target, t->bone, &s->pos);
        s->pos.vx += rand() % 500 - 250;
        s->pos.vy += rand() % 500 - 250;
        s->pos.vz += rand() % 500 - 250;
        s->v = t->v;
        s->clut = t->clut;
        s->scale = (rand() & 0xFFF) + 0x1000;
        s->tpage = t->tpage;
    }
    if (++t->frame >= 30) {
        battle_queue_target_hit(t->target);
        t->state = -1;
    }
}

void carel_spawner_colours_task(void)
{
    CarelSpark *t = (CarelSpark *)&D_80162978[D_8015169C];
    CarelSpark *s;
    int i;

    if (D_80062D98)
        return;
    for (i = 0; i < 2; i++) {
        s = (CarelSpark *)&D_80162978[battle_task_start(carel_sparkle_task)];
        t->bone = (t->bone + (rand() & 3) + 1) % D_801518E4[t->target].bone_count;
        battle_bone_position(t->target, t->bone, &s->pos);
        s->pos.vx += rand() % 500 - 250;
        s->pos.vy += rand() % 500 - 250;
        s->pos.vz += rand() % 500 - 250;
        s->v = rand() % 3 * 32;
        s->clut = carel_palettes[rand() % 5];
        s->scale = (rand() & 0xFFF) + 0x1000;
        s->tpage = t->tpage;
    }
    if (++t->frame >= 30) {
        battle_queue_target_hit(t->target);
        t->state = -1;
    }
}

void carel_spawner_short_task(void)
{
    CarelSpark *t = (CarelSpark *)&D_80162978[D_8015169C];
    CarelSpark *s;
    int i;

    if (D_80062D98)
        return;
    for (i = 0; i < 2; i++) {
        s = (CarelSpark *)&D_80162978[battle_task_start(carel_sparkle_task)];
        t->bone = (t->bone + (rand() & 3) + 1) % D_801518E4[t->target].bone_count;
        battle_bone_position(t->target, t->bone, &s->pos);
        /* & not %: the offsets come out in steps, not evenly */
        s->pos.vx += (rand() & 500) - 250;
        s->pos.vy += (rand() & 500) - 250;
        s->pos.vz += (rand() & 500) - 250;
        s->v = (rand() & 1) * 96 + 32;
        s->clut = 0x7887;
        s->scale = (rand() & 0xFFF) + 0x1000;
        s->tpage = t->tpage;
    }
    if (t->frame++ >= 15) {
        battle_queue_target_hit(t->target);
        t->state = -1;
    }
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void carel_flip_task(void)
{
    CarelSpark *t = (CarelSpark *)&D_80162978[D_8015169C];

    carel_packet = (POLY_FT4 *)carel_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void carel_s06_target(int target, int arg)
{
    CarelSpark *t = (CarelSpark *)&D_80162978[battle_task_start(carel_spawner_task)];

    t->clut = 0x7807;
    t->target = target;
    t->bone = 0;
    t->v = 0;
    t->tpage = 0x3A;
}

void carel_s06_begin(int targets, int arg)
{
    battle_task_start(carel_flip_task);
    battle_each_target(targets, arg, battle_count_targets(targets) >= 5 ? 10 : 0, carel_s06_target);
    battle_sound(0x20, battle_pan_of_targets(targets), 6);
}

void carel_s08_target(int target, int arg)
{
    CarelSpark *t = (CarelSpark *)&D_80162978[battle_task_start(carel_spawner_task)];

    t->v = 0x40;
    t->clut = 0x7947;
    t->target = target;
    t->bone = 0;
    t->tpage = 0x3A;
}

void carel_s08_begin(int targets, int arg)
{
    battle_task_start(carel_flip_task);
    battle_each_target(targets, arg, battle_count_targets(targets) >= 5 ? 10 : 0, carel_s08_target);
    battle_sound(0x20, battle_pan_of_targets(targets), 8);
}

void carel_s45_target(int target, int arg)
{
    CarelSpark *t = (CarelSpark *)&D_80162978[battle_task_start(carel_spawner_colours_task)];

    t->target = target;
    t->bone = 0;
    t->tpage = 0x3A;
}

void carel_s45_begin(int targets, int arg)
{
    battle_task_start(carel_flip_task);
    battle_each_target(targets, arg, battle_count_targets(targets) >= 5 ? 10 : 0, carel_s45_target);
    battle_sound(0x20, battle_pan_of_targets(targets), 0x45);
}

void carel_s5c_target(int target, int arg)
{
    CarelSpark *t = (CarelSpark *)&D_80162978[battle_task_start(carel_spawner_short_task)];

    t->target = target;
    t->bone = 0;
    t->tpage = 0x3A;
}

void carel_s5c_begin(int targets, int arg)
{
    battle_task_start(carel_flip_task);
    battle_each_target(targets, arg, battle_count_targets(targets) >= 5 ? 10 : 0, carel_s5c_target);
    battle_sound(0x20, battle_pan_of_targets(targets), 0x5C);
}

void carel_s5b_target(int target, int arg)
{
    CarelSpark *t = (CarelSpark *)&D_80162978[battle_task_start(carel_spawner_task)];

    t->v = 0x60;
    t->clut = 0x7887;
    t->target = target;
    t->bone = 0;
    t->tpage = 0x3A;
}

void carel_s5b_begin(int targets, int arg)
{
    battle_task_start(carel_flip_task);
    battle_each_target(targets, arg, battle_count_targets(targets) >= 5 ? 10 : 0, carel_s5b_target);
    battle_sound(0x20, battle_pan_of_targets(targets), 0x5B);
}

void carel_s1f_target(int target, int arg)
{
    CarelSpark *t = (CarelSpark *)&D_80162978[battle_task_start(carel_spawner_task)];

    t->clut = 0x7A47;
    t->target = target;
    t->bone = 0;
    t->v = 0;
    t->tpage = 0x3A;
}

void carel_s1f_begin(int targets, int arg)
{
    battle_task_start(carel_flip_task);
    battle_each_target(targets, arg, battle_count_targets(targets) >= 5 ? 10 : 0, carel_s1f_target);
    battle_sound(0x20, battle_pan_of_targets(targets), 0x1F);
}

void carel_s1f_target2(int target, int arg)
{
    CarelSpark *t = (CarelSpark *)&D_80162978[battle_task_start(carel_spawner_task)];

    t->v = 0x20;
    t->clut = 0x7907;
    t->target = target;
    t->bone = 0;
    t->tpage = 0x3A;
}

void carel_s1f_begin2(int targets, int arg)
{
    battle_task_start(carel_flip_task);
    battle_each_target(targets, arg, battle_count_targets(targets) >= 5 ? 10 : 0, carel_s1f_target2);
    battle_sound(0x20, battle_pan_of_targets(targets), 0x1F);
}

void carel_s17e_target(int target, int arg)
{
    CarelSpark *t = (CarelSpark *)&D_80162978[battle_task_start(carel_spawner_task)];

    t->v = 0x20;
    t->clut = 0x78C7;
    t->target = target;
    t->bone = 0;
    t->tpage = 0x3A;
}

void carel_s17e_begin(int targets, int arg)
{
    battle_task_start(carel_flip_task);
    battle_each_target(targets, arg, battle_count_targets(targets) >= 5 ? 10 : 0, carel_s17e_target);
    battle_sound(0x20, battle_pan_of_targets(targets), 0x17E);
}

void carel_target(int target, int arg)
{
    CarelSpark *t = (CarelSpark *)&D_80162978[battle_task_start(carel_spawner_task)];

    t->clut = 0x7A07;
    t->target = target;
    t->bone = 0;
    t->v = 0;
    t->tpage = 0x3A;
}

void carel_begin(int targets, int arg)
{
    battle_task_start(carel_flip_task);
    battle_each_target(targets, arg, 0, carel_target);
    battle_sound(0x20, battle_pan_of_targets(targets), 0x166);
}

void carel_s07_target(int target, int arg)
{
    CarelSpark *t = (CarelSpark *)&D_80162978[battle_task_start(carel_spawner_task)];

    t->v = 0x20;
    t->clut = 0x7847;
    t->target = target;
    t->bone = 0;
    t->tpage = 0x3A;
}

void carel_s07_begin(int targets, int arg)
{
    battle_task_start(carel_flip_task);
    battle_each_target(targets, arg, battle_count_targets(targets) >= 5 ? 10 : 0, carel_s07_target);
    battle_sound(0x20, battle_pan_of_targets(targets), 7);
}
