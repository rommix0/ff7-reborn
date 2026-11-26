/* MAGIC/FLAME.BIN, the fire breath and flamethrower attacks (seven entries, one per user): 0x801B0000-0x801B134C, then
 * its texture, flipbook and a few words. A stream of flames runs from the attacker's mouth or hands (bones 8 and 9, or
 * two points on bone 2) to each target, or swinging over the targets' middle from both hands at once: for 18 frames
 * four flames a frame from each source, each a flipbook sprite drawn from a pool of 200 that flies out along the
 * stream on a sine, rising faster each frame; the hit lands at frame 30. Sounds 0x1DE and 0x1FA. GCC 2.6.3, ASPSX
 * 2.21, -G0, its divide checked (--expand-div). */

#include "magic.h"

/* A flipbook as battle_draw_sprite_set draws it (battle_scene.c's BattleSpriteSet). */
typedef struct {
    unsigned char *data;
    unsigned int rgbc;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

/* A flame of the pool: at pos + dir x sin(speed x frame / 20), risen by rise, which grows by climb, which grows by
 * pull; life frames of the flipbook, clut its palette. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR dir;
    short rise, climb, pull;
    short speed;
    short clut;
    short life;
} FlameSpark;

/* A stream: from pos along dir, or (swinging) along dir turned by turn, which grows by spin; the actor in the slot's
 * first word (the attacker, or for one target's stream the target), which also keeps the task running. */
typedef struct {
    short actor, frame;
    SVECTOR pos;
    SVECTOR dir;
    short turn, spin;
} FlameStream;

/* The scratchpad as the swinging streams use it: a source's direction (first its turn) and point, the two hand points
 * on bone 2, the matrix. */
typedef struct {
    SVECTOR v;
    SVECTOR pos;
    MATRIX m;
} FlameSwing;
typedef struct {
    SVECTOR v;
    SVECTOR pos;
    VECTOR hand[2];
    MATRIX m;
    int pad50[8];
    long flag;
} FlameSwingHands;

VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int rsin(int a);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
void battle_matrix_relative(MATRIX *a, MATRIX *b, MATRIX *out);

extern unsigned char flame_tim[]; /* the texture (a TIM) */
extern BattleSpriteSet flame_sprites; /* the flame */
extern SVECTOR *flame_point; /* the scratchpad: a flame's point */
extern int flame_flicker;      /* the palette of the flames' third kind, flipping each frame */
extern FlameSwing *flame_swing_scratch;
extern SVECTOR flame_hand0, flame_hand1; /* the two hand points on bone 2 */
extern FlameSwingHands *flame_hands_scratch;
extern unsigned char flame_packets[2][0x10000]; /* past the file: the packets of this frame and the last */
extern POLY_FT4 *flame_packet; /* the next free packet */
extern int flame_targets; /* the targets */
extern int flame_palette; /* the flames' palette: 0, 0x40 or flipping */
extern FlameSpark flame_pool[200];

void flame_begin(int targets, int attacker);
void flame_begin2(int targets, int attacker);
void flame_begin_swing(int targets, int attacker);
void flame_begin_swing_bone2(int targets, int attacker);

void flame_start_breath(int targets, int attacker)
{
    flame_palette = 0;
    flame_begin(targets, attacker);
    battle_sound(0x20, battle_pan_of_targets(targets), 0x1DE);
}

void flame_start_mouth(int targets, int attacker)
{
    flame_palette = 1;
    flame_begin(D_80151774, attacker);
    battle_sound(0x20, battle_pan_of_targets(D_80151774), 0x1FA);
}

void flame_start_mouth2(int targets, int attacker)
{
    flame_palette = 1;
    flame_begin2(D_80151774, attacker);
    battle_sound(0x20, battle_pan_of_targets(D_80151774), 0x1FA);
}

void flame_start_swing(int targets, int attacker)
{
    flame_palette = 0;
    flame_begin_swing(targets, attacker);
    battle_sound(0x20, battle_pan_of_targets(targets), 0x1DE);
}

void flame_start_swing_blue(int targets, int attacker)
{
    flame_palette = 1;
    flame_begin_swing(targets, attacker);
}

void flame_start_swing_mixed(int targets, int attacker)
{
    flame_palette = 2;
    flame_begin_swing(targets, attacker);
    battle_sound(0x21, battle_pan_of_targets(targets), 0x1DE, 0x1FA);
}

void flame_start_swing_bone2(int targets, int attacker)
{
    flame_palette = 0;
    flame_begin_swing_bone2(targets, attacker);
    battle_sound(0x20, battle_pan_of_targets(targets), 0x1DE);
}

/* Draws a flame and moves it on; it ends after its life. */
void flame_spark_draw(FlameSpark *p)
{
    int s = rsin(p->speed * p->frame / 20);

    flame_point->vx = p->pos.vx + (p->dir.vx * s >> 12);
    flame_point->vy = p->pos.vy + (p->dir.vy * s >> 12) + p->rise;
    flame_point->vz = p->pos.vz + (p->dir.vz * s >> 12);
    flame_sprites.frame = p->frame * 10 / p->life | 0x8000;
    flame_sprites.clut = p->clut;
    battle_place_scaled(flame_point, 0x1800, -0x180);
    flame_packet = battle_draw_sprite_set(&flame_sprites, D_801517C0->ot, 12, flame_packet);
    if (D_80062D98)
        return;
    if (++p->frame >= p->life) {
        p->state = -1;
        return;
    }
    p->rise += p->climb;
    p->climb += p->pull;
}

/* Runs the pool; ends once it's empty and only the flip task and one other are left. */
void flame_pool_task(void)
{
    BattleTask *t = &D_80162978[D_8015169C];
    int i, n;

    n = 0;
    for (i = 0; i < 200; i++) {
        if (flame_pool[i].state != -1) {
            flame_spark_draw(&flame_pool[i]);
            n++;
        }
    }
    if (!n && D_80162080 < 3)
        t->t.state = -1;
}

void flame_pool_clear(void)
{
    int i;

    for (i = 199; i >= 0; i--)
        flame_pool[i].state = -1;
}

/* A free flame of the pool, or 0. */
FlameSpark *flame_pool_take(void)
{
    int i;

    for (i = 0; i < 200; i++) {
        if (flame_pool[i].state == -1) {
            flame_pool[i].state = 0;
            flame_pool[i].frame = 0;
            return &flame_pool[i];
        }
    }
    return 0;
}

/* Starts count flames round from, thrown along dir, further as the stream's frame swings a sine. */
void flame_sparks(SVECTOR *from, SVECTOR *dir, int frame, int count)
{
    FlameSpark *p;
    int i, s, reach, jitter;

    for (i = 0; i < count; i++) {
        p = flame_pool_take();
        p->life = rand() % 15 + 10;
        p->pos.vx = (short)(from->vx - 100) + rand() % 200;
        p->pos.vy = (short)(from->vy - 100) + rand() % 200;
        p->pos.vz = (short)(from->vz - 100) + rand() % 200;
        s = rsin((frame << 12) / 6);
        reach = (s << 10 >> 12) + (jitter = rand() % 1024 + 0xE00);
        p->dir.vx = dir->vx * reach >> 12;
        p->dir.vy = dir->vy * reach >> 12;
        p->dir.vz = dir->vz * reach >> 12;
        p->rise = 0;
        p->climb = 0x4B;
        p->pull = -(rand() % 15 + 5);
        p->speed = rand() % 384 + 0x440;
        switch (flame_palette) {
        case 0:
            p->clut = 0;
            break;
        case 1:
            p->clut = 0x40;
            break;
        case 2:
            p->clut = flame_flicker;
            break;
        }
    }
    flame_flicker ^= 0x40;
}

/* One target's stream: 18 frames of flames from pos to the target, the hit at frame 30. */
void flame_stream_task(void)
{
    FlameStream *t = (FlameStream *)&D_80162978[D_8015169C];

    if (D_80062D98)
        return;
    if (!t->frame) {
        flame_pool_clear();
        battle_task_start(flame_pool_task);
    }
    if (t->frame >= 0 && t->frame < 18)
        flame_sparks(&t->pos, &t->dir, t->frame, 4);
    if (t->frame == 30)
        battle_queue_target_hit(t->actor);
    if (t->frame == 30)
        t->actor = -1;
    t->frame++;
}

/* The swinging stream from the attacker's bones 8 and 9, turning opposite ways. */
void flame_swing_task(void)
{
    FlameStream *t = (FlameStream *)&D_80162978[D_8015169C];
    int i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        flame_pool_clear();
        battle_task_start(flame_pool_task);
    }
    if (t->frame >= 0 && t->frame < 18) {
        flame_swing_scratch->v.vx = 0;
        flame_swing_scratch->v.vy = t->turn;
        flame_swing_scratch->v.vz = 0;
        RotMatrixYXZ(&flame_swing_scratch->v, &flame_swing_scratch->m);
        ApplyMatrixSV(&flame_swing_scratch->m, &t->dir, &flame_swing_scratch->v);
        battle_bone_position(t->actor, D_801518E4[t->actor].bone[8], &flame_swing_scratch->pos);
        flame_sparks(&flame_swing_scratch->pos, &flame_swing_scratch->v, t->frame, 4);
        flame_swing_scratch->v.vx = 0;
        flame_swing_scratch->v.vy = -t->turn;
        flame_swing_scratch->v.vz = 0;
        RotMatrixYXZ(&flame_swing_scratch->v, &flame_swing_scratch->m);
        ApplyMatrixSV(&flame_swing_scratch->m, &t->dir, &flame_swing_scratch->v);
        battle_bone_position(t->actor, D_801518E4[t->actor].bone[9], &flame_swing_scratch->pos);
        flame_sparks(&flame_swing_scratch->pos, &flame_swing_scratch->v, t->frame, 4);
        t->turn += t->spin;
    }
    if (t->frame == 30) {
        for (i = 0; i < 10; i++)
            if (flame_targets >> i & 1)
                battle_queue_target_hit(i);
        if (t->frame == 30)
            t->actor = -1;
    }
    t->frame++;
}

/* The same from two points on the attacker's bone 2. */
void flame_swing_bone2_task(void)
{
    FlameStream *t = (FlameStream *)&D_80162978[D_8015169C];
    int i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        flame_pool_clear();
        battle_task_start(flame_pool_task);
    }
    if (t->frame >= 0 && t->frame < 18) {
        battle_matrix_relative(&D_800FA63C.m, &D_801518E4[t->actor].bones[2].m, &flame_hands_scratch->m);
        SetRotMatrix(&flame_hands_scratch->m);
        SetTransMatrix(&flame_hands_scratch->m);
        RotTrans(&flame_hand0, &flame_hands_scratch->hand[0], &flame_hands_scratch->flag);
        RotTrans(&flame_hand1, &flame_hands_scratch->hand[1], &flame_hands_scratch->flag);
        flame_hands_scratch->v.vx = 0;
        flame_hands_scratch->v.vy = t->turn;
        flame_hands_scratch->v.vz = 0;
        RotMatrixYXZ(&flame_hands_scratch->v, &flame_hands_scratch->m);
        ApplyMatrixSV(&flame_hands_scratch->m, &t->dir, &flame_hands_scratch->v);
        flame_hands_scratch->pos.vx = flame_hands_scratch->hand[0].vx;
        flame_hands_scratch->pos.vy = flame_hands_scratch->hand[0].vy;
        flame_hands_scratch->pos.vz = flame_hands_scratch->hand[0].vz;
        flame_sparks(&flame_hands_scratch->pos, &flame_hands_scratch->v, t->frame, 4);
        flame_hands_scratch->v.vx = 0;
        flame_hands_scratch->v.vy = -t->turn;
        flame_hands_scratch->v.vz = 0;
        RotMatrixYXZ(&flame_hands_scratch->v, &flame_hands_scratch->m);
        ApplyMatrixSV(&flame_hands_scratch->m, &t->dir, &flame_hands_scratch->v);
        flame_hands_scratch->pos.vx = flame_hands_scratch->hand[1].vx;
        flame_hands_scratch->pos.vy = flame_hands_scratch->hand[1].vy;
        flame_hands_scratch->pos.vz = flame_hands_scratch->hand[1].vz;
        flame_sparks(&flame_hands_scratch->pos, &flame_hands_scratch->v, t->frame, 4);
        t->turn += t->spin;
    }
    if (t->frame == 30) {
        for (i = 0; i < 10; i++)
            if (flame_targets >> i & 1)
                battle_queue_target_hit(i);
        if (t->frame == 30)
            t->actor = -1;
    }
    t->frame++;
}

/* A target's stream from the attacker's bone 8. */
void flame_target(int target, int attacker)
{
    FlameStream *t = (FlameStream *)&D_80162978[battle_task_start(flame_stream_task)];
    SVECTOR to;
    SVECTOR unused; /* stack the game reserves and never uses */

    t->actor = target;
    battle_bone_position(target, D_801518E4[target].bone[0], &to);
    battle_bone_position(attacker, D_801518E4[attacker].bone[8], &t->pos);
    t->dir.vx = to.vx - t->pos.vx;
    t->dir.vy = to.vy - t->pos.vy;
    t->dir.vz = to.vz - t->pos.vz;
}

/* The same from bone 9. */
void flame_target2(int target, int attacker)
{
    FlameStream *t = (FlameStream *)&D_80162978[battle_task_start(flame_stream_task)];
    SVECTOR to;
    SVECTOR unused; /* stack the game reserves and never uses */

    t->actor = target;
    battle_bone_position(target, D_801518E4[target].bone[0], &to);
    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &t->pos);
    t->dir.vx = to.vx - t->pos.vx;
    t->dir.vy = to.vy - t->pos.vy;
    t->dir.vz = to.vz - t->pos.vz;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void flame_flip_task(void)
{
    FlameStream *t = (FlameStream *)&D_80162978[D_8015169C];

    flame_packet = (POLY_FT4 *)flame_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->actor = -1;
}

void flame_begin(int targets, int attacker)
{
    battle_queue_tim(flame_tim, 0, 0, 0);
    battle_task_start(flame_flip_task);
    battle_each_target(targets, attacker, 0, flame_target);
}

void flame_begin2(int targets, int attacker)
{
    battle_queue_tim(flame_tim, 0, 0, 0);
    battle_task_start(flame_flip_task);
    battle_each_target(targets, attacker, 0, flame_target2);
}

/* The swinging stream, aimed from the attacker's hit bone at the targets' middle (raised). */
void flame_begin_swing(int targets, int attacker)
{
    FlameStream *t;
    SVECTOR mid, from;

    battle_queue_tim(flame_tim, 0, 0, 0);
    battle_task_start(flame_flip_task);
    flame_targets = targets;
    battle_targets_middle(targets, &mid);
    mid.vy = -500;
    battle_bone_position(attacker, D_801518E4[attacker].bone[0], &from);
    mid.vx -= from.vx;
    mid.vy -= from.vy;
    mid.vz -= from.vz;
    t = (FlameStream *)&D_80162978[battle_task_start(flame_swing_task)];
    t->actor = attacker;
    t->dir = mid;
    t->turn = 0x200;
    t->spin = -0x38;
}

void flame_begin_swing_bone2(int targets, int attacker)
{
    FlameStream *t;
    SVECTOR mid, from;

    battle_queue_tim(flame_tim, 0, 0, 0);
    battle_task_start(flame_flip_task);
    flame_targets = targets;
    battle_targets_middle(targets, &mid);
    mid.vy = -500;
    battle_bone_position(attacker, D_801518E4[attacker].bone[0], &from);
    mid.vx -= from.vx;
    mid.vy -= from.vy;
    mid.vz -= from.vz;
    t = (FlameStream *)&D_80162978[battle_task_start(flame_swing_bone2_task)];
    t->actor = attacker;
    t->dir = mid;
    t->turn = 0x200;
    t->spin = -0x38;
}
