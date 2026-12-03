/* MAGIC/SENNKOKU.BIN: 0x801B0000-0x801B0930, then its texture, the sections the entry hands back, the roulette's
 * delays, and the packet buffers. Two entries: the first shakes the first target at once (JOKER1.BIN's shake through
 * the hit queue, sound 0x1A4, the hit at 36); the second first runs a roulette, a hand sprite hopping from one active,
 * living actor to the next (sound 0x1E3 each hop) at a slowing pace for 48 hops and then until it is on the target,
 * the shake 10 frames after it stops. GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* A file as loaded, LZS sections (BATTLE.X's): what the entry returns. */
typedef struct {
    int count;
    int offsets[0];
} BattleSections;

/* The tasks' record: +4 the target's place, +C its facing. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short facing;
} SennkokuTask;

/* The scratchpad as the roulette uses it: RotTransPers' depth and flag, the actor's bone, the hand's four corners. */
typedef struct {
    unsigned char pad0[4];
    long p;
    unsigned char pad8[4];
    long flag;
    unsigned char pad10[0x20];
    SVECTOR pos;
    unsigned char pad38[0x78];
    DVECTOR xy[4];
} SennkokuScratch;

#define SCRATCH ((SennkokuScratch *)0x1F800000)

void battle_queue_tim(void *tim, short page, short x, short y);
int battle_pan_of(SVECTOR *v);
BattleHitRequest *battle_new_hit_request(int kind);
long RotTransPers(SVECTOR *v0, long *sxy, long *p, long *flag);

extern short D_800D3544, D_800D3546; /* given the targets and the actors the roulette runs over */

extern unsigned char sennkoku_texture[]; /* the texture */
extern BattleSections sennkoku_sections; /* what the entry returns */
extern int sennkoku_hop_delays[48]; /* the frames between hops, slowing; the last also once the 48 are done */
extern unsigned char sennkoku_packets0[0xC000], sennkoku_packets1[0xC000]; /* the packets of this frame and the last */
extern unsigned int *sennkoku_packet; /* the next free packet */
extern int *sennkoku_flip; /* the flip task's record */
extern int sennkoku_actors_mask; /* the actors the roulette runs over */
extern int sennkoku_targets; /* the targets */
extern int sennkoku_target; /* the first target */
extern int sennkoku_roulette; /* 1: the roulette first */
extern int sennkoku_actors[10]; /* the actors the roulette runs over */
extern int sennkoku_hand; /* the one the hand is on */
extern int sennkoku_actor_count; /* how many */
extern int sennkoku_hops; /* the hops */
extern int sennkoku_hop_wait; /* frames to the next hop */
extern int sennkoku_stopped; /* frames since the hand stopped */

void sennkoku_setup(int targets, int attacker);

/* Swaps the packet buffers each frame; ends when it's the last task running. Nothing here starts it. */
void sennkoku_flip_task(void)
{
    sennkoku_packet = !D_800F8368 ? (unsigned int *)sennkoku_packets0 : (unsigned int *)sennkoku_packets1;
    if (D_80162080 < 2)
        *sennkoku_flip = -1;
}

BattleSections *sennkoku_start(int targets, int attacker)
{
    sennkoku_roulette = 0;
    sennkoku_setup(targets, attacker);
    return &sennkoku_sections;
}

BattleSections *sennkoku_start_roulette(int targets, int attacker)
{
    sennkoku_roulette = 1;
    sennkoku_setup(targets, attacker);
    return &sennkoku_sections;
}

/* The shake at the first target: the hit queue's shake from frame 1, its sound at 17, stopped at 32; the hit at 36. */
void sennkoku_shake_task(void)
{
    SennkokuTask *t = (SennkokuTask *)&D_80162978[D_8015169C];
    BattleHitRequest *r;

    if (t->frame == 1) {
        r = battle_new_hit_request(1);
        *(SVECTOR *)&r->x4 = t->pos;
        r->x10 = t->facing;
    } else if (t->frame == 17)
        battle_sound(0x20, battle_pan_of(&t->pos), 0x1A4);
    else if (t->frame == 32)
        battle_new_hit_request(2);
    if (t->frame >= 50)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame == 36)
        battle_queue_target_hit(sennkoku_target);
    t->frame++;
}

/* The roulette: the hand hops on its delays, and on the target after 48 hops stops; it draws over the actor's bone,
 * mirrored for the party's. The shake 10 frames after the stop, the end at 45. */
void sennkoku_roulette_task(void)
{
    SennkokuTask *t = (SennkokuTask *)&D_80162978[D_8015169C];
    SennkokuTask *n;
    SennkokuScratch *sc = SCRATCH;
    POLY_FT4 *p;
    int actor;

    if (!sennkoku_stopped && !D_80062D98 && --sennkoku_hop_wait <= 0) {
        if (++sennkoku_hand >= sennkoku_actor_count)
            sennkoku_hand = 0;
        if (++sennkoku_hops >= 48) {
            if (sennkoku_target == sennkoku_actors[sennkoku_hand])
                sennkoku_stopped = 1;
            sennkoku_hop_wait = sennkoku_hop_delays[47];
        } else
            sennkoku_hop_wait = sennkoku_hop_delays[sennkoku_hops];
        actor = sennkoku_actors[sennkoku_hand];
        battle_bone_position(actor, D_801518E4[actor].bone[0], &sc->pos);
        battle_sound(0x20, battle_pan_of(&sc->pos), 0x1E3);
    }
    actor = sennkoku_actors[sennkoku_hand];
    D_800D3544 = sennkoku_targets;
    D_800D3546 = sennkoku_actors_mask;
    battle_bone_position(actor, D_801518E4[actor].bone[0], &sc->pos);
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTransPers(&sc->pos, (long *)&sc->xy[0], &sc->p, &sc->flag);
    sc->xy[3] = sc->xy[0];
    sc->xy[2] = sc->xy[3];
    sc->xy[1] = sc->xy[2];
    p = D_80163C74;
    if (actor < 4) {
        sc->xy[0].vx -= 24;
        sc->xy[2].vx -= 24;
        *(int *)&p->u1 = 0x4D0000;
        *(int *)&p->u2 = 0x1018;
        *(int *)&p->u0 = 0x78480018;
        *(int *)&p->u3 = 0x1000;
    } else {
        sc->xy[1].vx += 24;
        sc->xy[3].vx += 24;
        *(int *)&p->u0 = 0x78480000;
        *(int *)&p->u2 = 0x1000;
        *(int *)&p->u1 = 0x4D0018;
        *(int *)&p->u3 = 0x1018;
    }
    sc->xy[2].vy += 16;
    sc->xy[3].vy += 16;
    *(long *)&p->x0 = *(long *)&sc->xy[0];
    *(long *)&p->x1 = *(long *)&sc->xy[1];
    *(long *)&p->x2 = *(long *)&sc->xy[2];
    *(long *)&p->x3 = *(long *)&sc->xy[3];
    setlen(p, 9);
    *(int *)&p->r0 = 0x808080;
    p->code = 0x2E;
    addPrim(&D_801517C0->ot[3], p);
    D_80163C74 = ++p;
    if (sennkoku_stopped) {
        if (sennkoku_stopped == 10) {
            n = (SennkokuTask *)&D_80162978[battle_task_start(sennkoku_shake_task)];
            n->pos = t->pos;
            n->facing = t->facing;
        }
        if (sennkoku_stopped >= 45)
            t->state = -1;
        sennkoku_stopped++;
    }
    if (!D_80062D98)
        t->frame++;
}

/* Runs once: the roulette, over the active living actors from a random one, or the shake at once; either at the first
 * target's bone 10, facing the way it faces. */
void sennkoku_begin_task(void)
{
    BattleTask *tasks;
    SennkokuTask *n;
    int i, count, mask, bit;

    D_80162978[D_8015169C].t.state = -1;
    tasks = D_80162978;
    if (sennkoku_roulette) {
        n = (SennkokuTask *)&tasks[battle_task_start(sennkoku_roulette_task)];
        battle_bone_position(sennkoku_target, D_801518E4[sennkoku_target].bone[10], &n->pos);
        count = 0;
        n->facing = D_801518E4[sennkoku_target].node.rot.vy;
        sennkoku_actors_mask = mask = scene.active & ~scene.dead;
        for (i = 0; i < 10; i++) {
            bit = 1 << i;
            if (mask & bit) {
                sennkoku_actors[count++] = i;
            }
        }
        sennkoku_actor_count = count;
        sennkoku_hand = rand() % count;
        sennkoku_hops = 0;
        sennkoku_stopped = 0;
        sennkoku_hop_wait = sennkoku_hop_delays[0];
    } else {
        n = (SennkokuTask *)&tasks[battle_task_start(sennkoku_shake_task)];
        battle_bone_position(sennkoku_target, D_801518E4[sennkoku_target].bone[10], &n->pos);
        n->facing = D_801518E4[sennkoku_target].node.rot.vy;
    }
}

void sennkoku_setup(int targets, int attacker)
{
    int i, n;

    battle_queue_tim(sennkoku_texture, 0, 0, 0);
    sennkoku_targets = targets;
    for (i = 0, n = 0; i < 10; i++) {
        if ((targets >> i) & 1 && ++n == 1)
            sennkoku_target = i;
    }
    battle_task_start(sennkoku_begin_task);
}
