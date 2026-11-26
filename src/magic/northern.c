/* MAGIC/NORTHERN.BIN: 0x801B0000-0x801B0F08, then its texture, models and sprite sets, then its packet buffers.
 * Northern Cross: the screen fades to black; for 30 frames sparkles and ice shards whirl down in spirals over the
 * targets' middle, each shard leaving a spinning, growing ring where it lands; splashes burst on each target from
 * frame 21, a wave of bigger ones from 67, the hit at 70 with sound 0xFA. Sound 0x123 at the start. GCC 2.6.3,
 * ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* Every task of the file sees its slot this way. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC[4];
    short angle;  /* around the spiral's axis */
    short kind;   /* a splash's flipbook; a spiral's turn: 0 one way, 1 the other */
    short radius; /* the spiral's */
} NorthernTask;
#define TASK(i) ((NorthernTask *)&D_80162978[i])

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(int id, int actor, int pan); /* the game passes ints */
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
void battle_ease_start(int to, int n);
int battle_task60_start(void (*fn)(void));
int rand(void);
int rsin(int a);
int rcos(int a);

extern short D_801590D4; /* the battle task running (D_801621F0) */
extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the fade colour */

extern unsigned char northern_texture[]; /* the texture */
extern unsigned char northern_ring_model2[], northern_ring_model1[]; /* the ring's two models */
extern BattleSpriteSet northern_splash; /* the splash */
extern int *northern_splash_flipbooks[]; /* its flipbooks by kind; [1] of each is its frame count */
extern BattleDraw northern_ring_draw; /* the ring */
extern BattleSpriteSet northern_sparkle; /* the sparkle */
extern BattleDraw northern_shard_draw; /* the shard */
extern VECTOR northern_ring_scale; /* the ring's scale */
extern unsigned char northern_packets[2][0xC000]; /* the packets of this frame and the last */
extern unsigned int *northern_packet; /* the next free packet */
extern SVECTOR northern_middle; /* the targets' middle */
extern short northern_targets; /* the targets */

void northern_begin(int targets, int attacker);

void northern_start(int targets, int attacker)
{
    northern_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void northern_flip_task(void)
{
    NorthernTask *t = TASK(D_8015169C);

    northern_packet = (unsigned int *)northern_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A splash on a target (a battle task); its flipbook once through. */
void northern_splash_task(void)
{
    NorthernTask *t = (NorthernTask *)&D_801621F0[D_801590D4];

    battle_place_scaled(&t->pos, !t->kind ? 0x1800 : 0x2000, 0);
    northern_splash.frame = t->frame;
    northern_splash.data = (unsigned char *)northern_splash_flipbooks[t->kind];
    D_80163C74 = battle_draw_sprite_set(&northern_splash, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame == northern_splash_flipbooks[t->kind][1])
        t->state = -1;
}

/* The ring where a shard landed: turning, growing and fading for 20 frames. */
void northern_ring_task(void)
{
    NorthernTask *t = TASK(D_8015169C);
    SVECTOR rot;
    MATRIX w, m;

    rot.vx = 0;
    rot.vy = t->frame << 8;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &m);
    northern_ring_scale.vx = northern_ring_scale.vy = northern_ring_scale.vz = (t->frame << 9) + 0x1000;
    ScaleMatrix(&m, &northern_ring_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    northern_ring_draw.shade = 0x80 - t->frame * 6;
    northern_ring_draw.flags = 0x28;
    northern_ring_draw.model = northern_ring_model1;
    northern_packet = battle_draw_part(&northern_ring_draw, D_801517C0->ot, 12, northern_packet);
    northern_ring_draw.model = northern_ring_model2;
    northern_packet = battle_draw_part(&northern_ring_draw, D_801517C0->ot, 12, northern_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 20)
        t->state = -1;
}

/* A sparkle spiralling down round the targets' middle, pulsing, dimming over its last 8 of 30 frames. */
void northern_sparkle_task(void)
{
    NorthernTask *t = TASK(D_8015169C);
    SVECTOR pos;
    short grey;

    grey = 8;
    if (t->frame >= 22)
        grey = 30 - t->frame;
    pos.vx = rsin(t->angle) * t->radius >> 12;
    pos.vz = rcos(t->angle) * t->radius >> 12;
    pos.vx += t->pos.vx;
    pos.vz += t->pos.vz;
    pos.vy = t->pos.vy;
    battle_place_scaled(&pos, (short)((rsin(t->frame * 3 << 8) << 11 >> 12) + 0x1000), 0);
    northern_sparkle.r = northern_sparkle.g = northern_sparkle.b = grey * 16;
    D_80163C74 = battle_draw_sprite_set(&northern_sparkle, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->pos.vy += 0x85;
    t->angle += 0x40 - t->kind * 128;
    if (++t->frame == 30)
        t->state = -1;
}

/* An ice shard spiralling down, tumbling; after 30 frames it leaves a ring where it is. */
void northern_shard_task(void)
{
    NorthernTask *t = TASK(D_8015169C);
    VECTOR scale;
    MATRIX w, m;
    SVECTOR pos, rot;
    NorthernTask *r;

    pos.vx = rsin(t->angle) * t->radius >> 12;
    pos.vz = rcos(t->angle) * t->radius >> 12;
    pos.vx += t->pos.vx;
    pos.vz += t->pos.vz;
    pos.vy = t->pos.vy;
    rot.vx = t->frame << 8;
    rot.vy = t->frame << 9;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &m);
    scale.vx = scale.vy = scale.vz = 0x1000;
    ScaleMatrix(&m, &scale);
    m.t[0] = pos.vx;
    m.t[1] = pos.vy;
    m.t[2] = pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    northern_packet = battle_draw_part(&northern_shard_draw, D_801517C0->ot, 12, northern_packet);
    if (D_80062D98)
        return;
    t->pos.vy += 0x85;
    t->angle += 0x40 - t->kind * 128;
    if (++t->frame == 30) {
        r = TASK(battle_task_start(northern_ring_task));
        r->pos.vx = pos.vx;
        r->pos.vy = pos.vy;
        r->pos.vz = pos.vz;
        t->state = -1;
    }
}

/* The effect's run, 80 frames. */
void northern_main_task(void)
{
    NorthernTask *t = TASK(D_8015169C);
    NorthernTask *n;
    SVECTOR unused; /* never used; the game keeps its 8 bytes on the stack */
    short i;

    if (D_80062D98)
        return;
    if (t->frame >= 0 && t->frame < 30) {
        for (i = 0; i < 2; i++) {
            n = TASK(battle_task_start(northern_sparkle_task));
            n->pos.vx = northern_middle.vx;
            n->pos.vy = -4000;
            n->pos.vz = northern_middle.vz;
            n->angle = rand() % 4096;
            n->radius = rand() % 4000;
            n->kind = i;
        }
    }
    if (t->frame >= 15 && t->frame < 30 && t->frame % 2 == 0) {
        n = TASK(battle_task_start(northern_shard_task));
        n->pos.vx = northern_middle.vx;
        n->pos.vy = -4000;
        n->pos.vz = northern_middle.vz;
        n->angle = rand() % 4096;
        n->radius = rand() % 4000;
        n->kind = rand() & 1;
    }
    if (t->frame >= 21 && t->frame < 60) {
        for (i = 0; i < 10; i++) {
            if (northern_targets >> i & 1) {
                n = (NorthernTask *)&D_801621F0[battle_task60_start(northern_splash_task)];
                battle_bone_position(i, D_801518E4[i].bone[0], &n->pos);
                n->pos.vx += rand() % 1000 - 500;
                n->pos.vy += rand() % 1000 - 500;
                n->pos.vz += rand() % 1000 - 500;
                n->kind = 0;
            }
        }
    }
    if (t->frame == 70) {
        for (i = 0; i < 10; i++) {
            if (northern_targets >> i & 1)
                battle_queue_target_hit(i);
        }
        battle_play_effect_at_actor(0xFA, -1, 0x40);
    }
    if (t->frame >= 67 && t->frame < 74 && t->frame % 2 == 0) {
        for (i = 0; i < 10; i++) {
            if (northern_targets >> i & 1) {
                n = (NorthernTask *)&D_801621F0[battle_task60_start(northern_splash_task)];
                battle_bone_position(i, D_801518E4[i].bone[0], &n->pos);
                n->pos.vx += rand() % 1400 - 700;
                n->pos.vy += rand() % 1400 - 700;
                n->pos.vz += rand() % 1400 - 700;
                n->kind = 5;
                n = (NorthernTask *)&D_801621F0[battle_task60_start(northern_splash_task)];
                battle_bone_position(i, D_801518E4[i].bone[0], &n->pos);
                n->pos.vx += rand() % 600 - 300;
                n->pos.vy += rand() % 600 - 300;
                n->pos.vz += rand() % 600 - 300;
                n->kind = rand() % 4 + 1;
            }
        }
    }
    if (++t->frame == 80) {
        battle_ease_start(0, 20);
        t->state = -1;
    }
}

void northern_begin(int targets, int attacker)
{
    battle_queue_tim(northern_texture, 0, 0, 0);
    northern_targets = targets;
    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &TASK(battle_task_start(northern_main_task))->pos);
    battle_targets_middle(targets, &northern_middle);
    battle_play_effect_at_actor(0x123, attacker, 0x40);
    D_800F5B70 = D_800F5B71 = D_800F5B72 = 0;
    battle_ease_start(0x1000, 20);
    battle_task_start(northern_flip_task);
}
