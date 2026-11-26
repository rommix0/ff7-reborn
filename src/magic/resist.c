/* MAGIC/RESIST.BIN: its sprite's first state (read-only), 0x801B0010-0x801B063C, then its texture; past the file its
 * packet buffers. ESNA.BIN's effect, its sprite a local copy drawn on the frame's packets: on each target (10 frames
 * apart when there are 4 or more) for 10 frames a ring of sparks (6 on one target, else 3) flies out from the ground
 * under its hit bone, each slowing and tilting down, fading from its 13th frame; then the hit. Sound 0x80 panned to
 * the targets, or per target when there are 4 or more. The file has no stub: BATTLE.X enters at resist_start. Needs
 * MASPSXFLAGS=--expand-div (its divide carries break checks). */

#include "magic.h"

/* A sprite as battle_draw_sprite draws it (battle_scene.c's BattleSprite), field by field. */
typedef struct {
    short x, y; /* in eighths */
    unsigned char u, v, w, h;
    unsigned char r, g, b, code;
    unsigned short tpage, clut;
} ResistSprite;

/* A target's task: for 10 frames it throws a ring of sparks from pos, then queues the hit. */
typedef struct {
    short state, frame, target;
    short pad6;
    SVECTOR pos;
} ResistTarget;

/* A spark: flies along its turn at speed / 16 a frame, slowing by 3/16, its tilt easing 3/16 of the way to -0x400. */
typedef struct {
    short state, frame;
    short pad4[2];
    SVECTOR pos;
    SVECTOR rot;
    short speed;
    short scale;
    short spin; /* added to rot.vx each frame */
} ResistSpark;

MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite(ResistSprite *s, unsigned int *ot, int shift, POLY_FT4 *p);
int battle_pan_of(SVECTOR *v);
int battle_count_targets(int mask);
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);

extern unsigned char resist_tim[]; /* the texture (a TIM) */
extern SVECTOR resist_turn; /* the next spark's turn */
extern int resist_sparks; /* sparks per ring */
extern unsigned char resist_packets[2][0x10000]; /* the packets of this frame and the last */
extern void *resist_packet; /* the next free packet */
extern int resist_target_count; /* how many targets */

void resist_spark_task(void)
{
    ResistSprite sprite = { -128, -128, 0, 0, 255, 255, 0x80, 0x80, 0x80, 0x2E, 0xAC, 0x3FF0 };
    ResistSpark *s = (ResistSpark *)&D_80162978[D_8015169C];
    MATRIX *m = (MATRIX *)0x1F800008; /* the scratchpad */
    SVECTOR *v = (SVECTOR *)0x1F800000;

    if (s->frame < 13)
        sprite.r = sprite.g = sprite.b = 0x80;
    else if (s->frame - 13 < 4)
        sprite.r = sprite.g = sprite.b = (s->frame - 13) * -128 / 4 + 0x80;
    else {
        s->state = -1;
        return;
    }
    battle_place_scaled(&s->pos, s->scale, 0);
    D_80163C74 = battle_draw_sprite(&sprite, D_801517C0->ot, 12, D_80163C74);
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
    s->speed -= s->speed * 3 >> 4;
    s->rot.vz += (-0x400 - s->rot.vz) * 3 >> 4;
    s->rot.vx += s->spin;
}

void resist_target_task(void)
{
    ResistTarget *t = (ResistTarget *)&D_80162978[D_8015169C];
    ResistSpark *s;
    int i;

    if (D_80062D98)
        return;
    if (t->frame < 10) {
        resist_turn.vy = rand() & 0xFFF;
        for (i = 0; i < resist_sparks; i++) {
            s = (ResistSpark *)&D_80162978[battle_task_start(resist_spark_task)];
            s->pos = t->pos;
            s->scale = rand() % 0x300 + 0x100;
            s->rot = resist_turn;
            s->speed = (rand() % 400 + 100) * 16;
            s->spin = rand() % 100 - 50;
            resist_turn.vy += 0x1000 / resist_sparks;
        }
    } else {
        battle_queue_target_hit(t->target);
        t->state = -1;
    }
    t->frame++;
}

void resist_target(int target, int attacker)
{
    ResistTarget *t = (ResistTarget *)&D_80162978[battle_task_start(resist_target_task)];

    t->target = target;
    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
    t->pos.vy = 0;
    if (resist_target_count >= 4)
        battle_sound(0x20, battle_pan_of(&t->pos), 0x80);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void resist_flip_task(void)
{
    ResistTarget *t = (ResistTarget *)&D_80162978[D_8015169C];

    resist_packet = resist_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void resist_start(int targets, int attacker)
{
    int n, sparks;

    battle_queue_tim(resist_tim, 0, 0, 0);
    battle_task_start(resist_flip_task);
    n = battle_count_targets(targets);
    resist_target_count = n;
    sparks = 3;
    if (n == 1)
        sparks = 6;
    resist_sparks = sparks;
    battle_each_target(targets, attacker, n >= 4 ? 10 : 0, resist_target);
    if (resist_target_count < 4)
        battle_sound(0x20, battle_pan_of_targets(targets), 0x80);
}
