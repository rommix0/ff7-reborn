/* MAGIC/RENBAKU.BIN: 0x801B0000-0x801B0948, then its texture and sprite; past the file its packet buffers, a ring of
 * 311 puffs and the path's vectors. A run of explosions: a point starts 0xEA0 short of the targets' middle on the line
 * from the camera and walks through it, weaving side to side; from frame 2 to 34 it drops four puffs a frame around
 * it (sound 0x7C every 4 frames), each puff a sprite drawn for 7 frames that drifts toward the walking point; the
 * hits at 0x25. Needs MASPSXFLAGS=--expand-div (its divides carry break checks). */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* A puff: where it is (drawn as an SVECTOR) and its size. */
typedef struct {
    short x, y, z;
    short size;
} RenbakuPuff;

/* Every task of the file sees its slot this way: the walk (pos, its weave, the puffs' spread and size) and a draw
 * task (head: the first of its four puffs). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short weave, weave_step; /* the angle of the weave and what it turns by a frame */
    short spread, range; /* the puffs fall within range of pos, less spread */
    short size;
    short pad16;
    short head; /* the walk: its sway (in eighths) */
} RenbakuTask;

extern BattleVec D_80158D00; /* the camera's eye */

void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
int battle_pan_of(SVECTOR *v);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int SquareRoot0(int a);
int rsin(int a);

extern unsigned char renbaku_texture[]; /* the texture */
extern BattleSpriteSet renbaku_puff; /* the puff */
extern unsigned char renbaku_packets0[0xC000], renbaku_packets1[0xC000]; /* the packets of this frame and the last */
extern void *renbaku_packet; /* the next free packet */
extern int *renbaku_flip; /* the flipping task's record */
extern int renbaku_targets; /* the targets */
extern int renbaku_next_puff; /* the next puff of the ring */
extern RenbakuPuff renbaku_puffs[311]; /* the ring of puffs */
extern SVECTOR renbaku_point; /* the walking point */
extern SVECTOR renbaku_line; /* the walk's line */
extern VECTOR renbaku_dir; /* its direction */
extern VECTOR renbaku_across; /* across it */
extern VECTOR renbaku_step; /* its step */

void renbaku_begin(int targets, int arg);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void renbaku_flip_task(void)
{
    renbaku_packet = !D_800F8368 ? renbaku_packets0 : renbaku_packets1;
    if (D_80162080 < 2)
        *renbaku_flip = -1;
}

void renbaku_start(int targets, int arg)
{
    renbaku_begin(targets, arg);
}

/* Draws four puffs from head, drifting them toward the walking point; 7 frames. */
void renbaku_puffs_task(void)
{
    RenbakuTask *t = (RenbakuTask *)&D_80162978[D_8015169C];
    VECTOR d;
    int i, k, s;

    renbaku_puff.frame = t->frame;
    i = t->head;
    for (k = 0; k < 4; k++) {
        if (!D_80062D98) {
            d.vx = renbaku_point.vx - renbaku_puffs[i].x;
            d.vy = renbaku_point.vy - renbaku_puffs[i].y;
            d.vz = renbaku_point.vz - renbaku_puffs[i].z;
            s = SquareRoot0(VectorNormal(&d, &d)) >> 5;
            renbaku_puffs[i].x += s * d.vx >> 12;
            renbaku_puffs[i].y += s * d.vy >> 12;
            renbaku_puffs[i].z += s * d.vz >> 12;
        }
        battle_place_scaled((SVECTOR *)&renbaku_puffs[i], renbaku_puffs[i].size, -(renbaku_puffs[i].size >> 3));
        renbaku_packet = battle_draw_sprite_set(&renbaku_puff, D_801517C0->ot, 12, renbaku_packet);
        if (++i >= 311)
            i = 0;
    }
    if (t->frame >= 7)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

void renbaku_walk_task(void);

/* The walk: four puffs a frame from 2 to 34, the hits at 0x25; steps along the line, swaying across it; 43 frames. */
#ifdef NON_MATCHING
/* Registers: the game keeps the task base in s4 and the puff counter in s0 (this C swaps them, and s2), and holds
 * &renbaku_line in s0 at the end; the logic is the same. */
void renbaku_walk_task(void)
{
    BattleTask *tasks;
    RenbakuTask *t;
    RenbakuTask *n;
    MATRIX m; /* unused: the frame the game keeps for them */
    SVECTOR v;
    int i, k, head, size, bit;

    if (D_80062D98)
        return;
    tasks = D_80162978;
    t = (RenbakuTask *)&tasks[D_8015169C];
    if (t->frame >= 2 && t->frame < 35) {
        head = renbaku_next_puff;
        n = (RenbakuTask *)&tasks[battle_task_start(renbaku_puffs_task)];
        n->head = head;
        for (k = 0; k < 4; k++) {
            size = rand() % 4096 + 0x800;
            renbaku_puffs[head].x = t->pos.vx + rand() % t->range - t->spread;
            renbaku_puffs[head].y = t->pos.vy + rand() % t->range - t->spread;
            renbaku_puffs[head].z = t->pos.vz + rand() % t->range - t->spread;
            renbaku_puffs[head].size = t->size * size >> 12;
            if (++head >= 311)
                head = 0;
        }
        renbaku_next_puff = head;
        if (!(t->frame & 3))
            battle_sound(0x20, battle_pan_of(&t->pos), 0x7C);
    }
    if (t->frame == 0x25) {
        for (i = 0; i < 10; i++) {
            bit = 1 << i;
            if (renbaku_targets & bit)
                battle_queue_target_hit(i);
        }
    }
    if (t->frame >= 0x2B)
        t->state = -1;
    renbaku_line.vy = 0;
    renbaku_line.vx += renbaku_step.vx;
    renbaku_line.vz += renbaku_step.vz;
    size = rsin(t->weave);
    head = t->head << 3;
    size = head * size >> 12;
    t->weave += t->weave_step;
    t->pos.vx = (size * renbaku_across.vx >> 12) + renbaku_line.vx;
    t->pos.vz = (size * renbaku_across.vz >> 12) + renbaku_line.vz;
    renbaku_point = t->pos;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/renbaku/nonmatchings/renbaku", renbaku_walk_task);
#endif

/* Starts the walk at the targets' middle, set back toward the camera; ends at once. */
void renbaku_begin_task(void)
{
    BattleTask *tasks;
    RenbakuTask *t;
    SVECTOR v;
    MATRIX m; /* unused: the frame the game keeps for them */
    VECTOR w;
    short a;
    int dist, speed;

    D_80162978[D_8015169C].t.state = -1;
    tasks = D_80162978;
    t = (RenbakuTask *)&tasks[battle_task_start(renbaku_walk_task)];
    battle_targets_middle(renbaku_targets, &t->pos);
    a = rand() % 60 + 200;
    t->spread = 0x360;
    t->range = 0x6C0;
    t->size = 0x170A;
    t->weave = t->weave_step = a;
    renbaku_dir.vx = t->pos.vx - D_80158D00.x;
    renbaku_dir.vy = 0;
    renbaku_dir.vz = t->pos.vz - D_80158D00.z;
    VectorNormal(&renbaku_dir, &renbaku_dir);
    dist = 0xEA0;
    v.vx = t->pos.vx - (renbaku_dir.vx * dist >> 12);
    v.vy = t->pos.vy;
    v.vz = t->pos.vz - (renbaku_dir.vz * dist >> 12);
    speed = 0xF9;
    t->head = speed;
    renbaku_line = v;
    renbaku_across.vx = -renbaku_dir.vz;
    renbaku_across.vy = 0;
    renbaku_across.vz = renbaku_dir.vx;
    renbaku_step.vx = renbaku_dir.vx * speed >> 12;
    renbaku_step.vy = 0;
    renbaku_step.vz = renbaku_dir.vz * speed >> 12;
    t->pos = renbaku_line;
    renbaku_point = t->pos;
}

void renbaku_begin(int targets, int arg)
{
    renbaku_flip = (int *)&D_80162978[battle_task_start(renbaku_flip_task)];
    battle_queue_tim(renbaku_texture, 0, 0, 0);
    battle_task_start(renbaku_begin_task);
    renbaku_targets = targets;
    renbaku_next_puff = 0;
}
