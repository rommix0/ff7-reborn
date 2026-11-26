/* MAGIC/RANTO.BIN: 0x801B0000-0x801B0830, then its texture, sprites, what the entry returns and its packet buffers.
 * On up to 8 frames (a table) the attacker jumps to a random point around the next actor of the hit list, facing
 * it, and that actor's hit is shown (sound 0x15A); from frame 31 to 70 sparks fly up off the attacker and off the
 * ground around the targets' middle; 80 frames. GCC 2.6.3, ASPSX 2.21, -G0. */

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
    SVECTOR vel;
    short pad14[5];
    short attacker;
} RantoTask;

/* an actor's place and turn, as the game reaches them */
#define POS(a) (&D_801518E4[a].node.pos)
#define ROT(a) (&D_801518E4[a].node.rot)

extern unsigned char D_801517F0[]; /* by hit: the actor */

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
BattleHitRequest *battle_new_hit_request(int kind);
int rsin(int a);
int rcos(int a);

extern unsigned char ranto_texture[]; /* the texture */
extern int ranto_spark_frames; /* the spark's frames */
extern unsigned char ranto_result[]; /* what the entry returns */
extern BattleSpriteSet ranto_spark; /* the spark */
extern short ranto_hits; /* the hits so far */
extern short ranto_hit_frames[8]; /* the frame of each hit */
extern unsigned char ranto_packets[2][0x8000]; /* the packets of this frame and the last */
extern void *ranto_packet; /* the next free packet */
extern short ranto_targets; /* the targets */
extern SVECTOR ranto_middle; /* their middle */

void ranto_begin(int targets, int attacker);

unsigned char *ranto_start(int targets, int attacker)
{
    ranto_begin(targets, attacker);
    return ranto_result;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void ranto_flip_task(void)
{
    RantoTask *t = (RantoTask *)&D_80162978[D_8015169C];

    ranto_packet = ranto_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A spark flying along vel (on the frame's packets, not the file's). */
void ranto_spark_task(void)
{
    RantoTask *t = (RantoTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x4000, 0);
    ranto_spark.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&ranto_spark, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    if (++t->frame == ranto_spark_frames)
        t->state = -1;
}

/* The effect's run, 80 frames. */
void ranto_main_task(void)
{
    RantoTask *t = (RantoTask *)&D_80162978[D_8015169C];
    RantoTask *n;
    SVECTOR v, p;
    BattleHitRequest *r;
    short i, a, dist;
    short actor;

    if (D_80062D98)
        return;
    if (ranto_hits < 8 && t->frame == ranto_hit_frames[ranto_hits]) {
        actor = D_801517F0[ranto_hits];
        v.vx = POS(actor)->vx;
        v.vy = POS(actor)->vy;
        v.vz = POS(actor)->vz;
        a = rand() % 4096;
        dist = D_801518E4[actor].size + 1500;
        p.vx = v.vx += rsin(a) * dist >> 12;
        p.vy = 0;
        p.vz = v.vz += rcos(a) * dist >> 12;
        POS(t->attacker)->vx = p.vx;
        POS(t->attacker)->vy = p.vy;
        POS(t->attacker)->vz = p.vz;
        ROT(t->attacker)->vx = 0;
        ROT(t->attacker)->vy = a;
        ROT(t->attacker)->vz = 0;
        r = battle_new_hit_request(10);
        r->actor = actor;
        r->x10 = ranto_hits;
        VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x15A, actor, 0);
        ranto_hits++;
    }
    if (t->frame >= 31 && t->frame < 71) {
        for (i = 0; i < 2; i++) {
            n = (RantoTask *)&D_80162978[battle_task_start(ranto_spark_task)];
            n->pos.vx = POS(t->attacker)->vx;
            n->pos.vy = POS(t->attacker)->vy;
            n->pos.vz = POS(t->attacker)->vz;
            a = rand() % 4096;
            n->vel.vx = (unsigned)(rsin(a) * 25) >> 9;
            n->vel.vy = -rand() % 100;
            n->vel.vz = (unsigned)(rcos(a) * 25) >> 9;
        }
        for (i = 0; i < 2; i++) {
            n = (RantoTask *)&D_80162978[battle_task_start(ranto_spark_task)];
            a = rand() % 4096;
            dist = rand() % 4000;
            n->pos.vx = ranto_middle.vx + (rsin(a) * dist >> 12);
            n->pos.vy = 0;
            n->pos.vz = ranto_middle.vz + (rcos(a) * dist >> 12);
            a = rand() % 4096;
            n->vel.vx = (unsigned)(rsin(a) * 25) >> 10;
            n->vel.vy = -rand() % 100;
            n->vel.vz = (unsigned)(rcos(a) * 25) >> 10;
        }
    }
    if (++t->frame == 80)
        t->state = -1;
}

void ranto_begin(int targets, int attacker)
{
    battle_task_start(ranto_flip_task);
    battle_queue_tim(ranto_texture, 0, 0, 0);
    ranto_targets = targets;
    battle_targets_middle(targets, &ranto_middle);
    ((RantoTask *)&D_80162978[battle_task_start(ranto_main_task)])->attacker = attacker;
}
