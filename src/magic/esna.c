/* MAGIC/ESNA.BIN, Esuna: 0x801B0000-0x801B05F4, then its texture and sprite. Its texture is queued; on each target (10
 * frames apart when there are 4 or more) for 10 frames a ring of sparks (6 on one target, else 3) flies out from the
 * ground under its hit bone, each a sprite that slows and tilts down, fading from its 13th frame; then the hit. Sound
 * 0x8B panned to the targets, or per target when there are 4 or more. GCC 2.6.3, ASPSX 2.21, -G0, its divide checked
 * (--expand-div). */

#include "magic.h"

/* A sprite as battle_draw_sprite draws it (battle_scene.c's BattleSprite, its colour as bytes). */
typedef struct {
    unsigned int xy;
    unsigned int uvwh;
    unsigned char r, g, b, code;
    unsigned int tpage_clut;
} EsnaSprite;

/* A target's task: for 10 frames it throws a ring of sparks from pos, then queues the hit. */
typedef struct {
    short state, frame, target;
    short pad6;
    SVECTOR pos;
} EsnaTarget;

/* A spark: flies along its turn at speed / 16 a frame, slowing by an eighth, its tilt easing to -0x400. */
typedef struct {
    short state, frame;
    short pad4[2];
    SVECTOR pos;
    SVECTOR rot;
    short speed;
    short scale;
    short spin; /* added to rot.vx each frame */
} EsnaSpark;

MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite(EsnaSprite *s, unsigned int *ot, int shift, POLY_FT4 *p);
int battle_pan_of(SVECTOR *v);
int battle_count_targets(int mask);
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);

extern unsigned char esna_tim[]; /* the texture (a TIM) */
extern EsnaSprite esna_sprite;      /* the spark */
extern SVECTOR esna_turn;         /* the next spark's turn */
extern int esna_sparks;             /* sparks per ring */
extern int esna_target_count;             /* how many targets */
extern unsigned char esna_packets[2][0x10000]; /* past the file: the packets of this frame and the last */
extern POLY_FT4 *esna_packet;       /* the next free packet */

void esna_begin(int targets, int attacker);

void esna_start(int targets, int attacker)
{
    esna_begin(targets, attacker);
}

void esna_spark_task(void)
{
    EsnaSpark *s = (EsnaSpark *)&D_80162978[D_8015169C];
    MATRIX *m = (MATRIX *)0x1F800008; /* the scratchpad */
    SVECTOR *v = (SVECTOR *)0x1F800000;

    if (s->frame < 13)
        esna_sprite.r = esna_sprite.g = esna_sprite.b = 0x80;
    else if (s->frame - 13 < 4)
        esna_sprite.r = esna_sprite.g = esna_sprite.b = (s->frame - 13) * -128 / 4 + 0x80;
    else {
        s->state = -1;
        return;
    }
    battle_place_scaled(&s->pos, s->scale, 0);
    esna_packet = battle_draw_sprite(&esna_sprite, D_801517C0->ot, 12, esna_packet);
    if (D_80062D98)
        return;
    s->frame++;
    v->vx = s->speed;
    v->vy = 0;
    v->vz = 0;
    RotMatrixYXZ(&s->rot, m);
    ApplyMatrixSV(m, v, v);
    s->pos.vx += v->vx >> 4;
    s->pos.vy += v->vy >> 4;
    s->pos.vz += v->vz >> 4;
    s->speed -= s->speed >> 3;
    s->rot.vz += (-0x400 - s->rot.vz) >> 2;
    s->rot.vx += s->spin;
}

void esna_target_task(void)
{
    EsnaTarget *t = (EsnaTarget *)&D_80162978[D_8015169C];
    EsnaSpark *s;
    int i;

    if (D_80062D98)
        return;
    if (t->frame < 10) {
        esna_turn.vy = rand() & 0xFFF;
        for (i = 0; i < esna_sparks; i++) {
            s = (EsnaSpark *)&D_80162978[battle_task_start(esna_spark_task)];
            s->pos = t->pos;
            s->scale = rand() % 0x800 + 0x800;
            s->rot = esna_turn;
            s->speed = (rand() % 400 + 100) * 16;
            s->spin = rand() % 100 - 50;
            esna_turn.vy += 0x1000 / esna_sparks;
        }
    } else {
        battle_queue_target_hit(t->target);
        t->state = -1;
    }
    t->frame++;
}

void esna_target(int target, int attacker)
{
    EsnaTarget *t = (EsnaTarget *)&D_80162978[battle_task_start(esna_target_task)];

    t->target = target;
    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
    t->pos.vy = 0;
    if (esna_target_count >= 4)
        battle_sound(0x20, battle_pan_of(&t->pos), 0x8B);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void esna_flip_task(void)
{
    EsnaTarget *t = (EsnaTarget *)&D_80162978[D_8015169C];

    esna_packet = (POLY_FT4 *)esna_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void esna_begin(int targets, int attacker)
{
    int n, sparks;

    battle_queue_tim(esna_tim, 0, 0, 0);
    battle_task_start(esna_flip_task);
    n = battle_count_targets(targets);
    esna_target_count = n;
    sparks = 3;
    if (n == 1)
        sparks = 6;
    esna_sparks = sparks;
    battle_each_target(targets, attacker, n >= 4 ? 10 : 0, esna_target);
    if (esna_target_count < 4)
        battle_sound(0x20, battle_pan_of_targets(targets), 0x8B);
}
