/* MAGIC/MDANCE.BIN: 0x801B0000-0x801B07C8, then its sections, texture, the sparkles' table and palettes and the packet
 * buffers. A dance at the targets' middle, 900 off it towards the attacker's side: at frame 6 BATTLE.X is asked to
 * move the dancer there, sound 0x263 on frames 21, 29, 37, 44 and 50, the summon turned round at 36; at 48 each target
 * (10 frames apart when 5 or more) gets CAREL's many-coloured sparkles for 30 frames and the hit, sound 8. GCC 2.6.3,
 * ASPSX 2.21, -G0, divides checked (--expand-div). */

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
} MdanceSpark;

/* The dance: where it is and the attacker's facing. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short rot;
} MdanceDance;

/* battle_draw_sprite's sprite as this file lays it out in the scratchpad. */
typedef struct {
    short x, y;
    unsigned char u, v, w, h;
    unsigned int rgbc;
    unsigned short tpage, clut;
} MdanceSprite;
#define SPRITE ((MdanceSprite *)0x1F800000)

/* battlex.h's BattleHitRequest as this file fills it: x4..padA a place, x10 a facing. */
typedef struct {
    short actor;
    unsigned char pad2[2];
    SVECTOR pos;
    void *dest;
    short rot;
    unsigned char pad12[2];
} MdanceHitRequest;

typedef struct BattleSprite BattleSprite;
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite(BattleSprite *s, unsigned int *ot, int shift, POLY_FT4 *p);
int battle_count_targets(int mask);
int battle_pan_of(SVECTOR *v);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
MdanceHitRequest *battle_new_hit_request(int kind);
int rand(void);

extern unsigned char mdance_sections[]; /* the models' sections, handed back to BATTLE.X */
extern unsigned char mdance_sparkle_u[]; /* the flipbook's u per frame */
extern unsigned short mdance_palettes[]; /* palettes the sparkles pick from */
extern unsigned char mdance_packets0[0xC000], mdance_packets1[0xC000]; /* the packets of this frame and the last */
extern POLY_FT4 *mdance_packet; /* the next free packet */
extern int *mdance_flip;      /* the flip task's record */
extern int mdance_targets;       /* the targets */
extern int mdance_attacker;       /* the attacker */

void mdance_begin(int targets, int attacker);

/* Picks the frame's packet buffer; ends when it's the last task running. */
void mdance_flip_task(void)
{
    mdance_packet = !D_800F8368 ? (POLY_FT4 *)mdance_packets0 : (POLY_FT4 *)mdance_packets1;
    if (D_80162080 < 2)
        *mdance_flip = -1;
}

void *mdance_start(int targets, int attacker)
{
    mdance_begin(targets, attacker);
    return mdance_sections;
}

void mdance_sparkle_task(void)
{
    MdanceSpark *s = (MdanceSpark *)&D_80162978[D_8015169C];
    int frame;

    battle_place_scaled(&s->pos, s->scale, -500);
    SPRITE->x = SPRITE->y = -16;
    SPRITE->u = mdance_sparkle_u[s->frame];
    SPRITE->v = s->v;
    SPRITE->h = SPRITE->w = 31;
    SPRITE->tpage = s->tpage;
    SPRITE->clut = s->clut;
    SPRITE->rgbc = 0x2E808080;
    mdance_packet = battle_draw_sprite((BattleSprite *)SPRITE, D_801517C0->ot, 12, mdance_packet);
    if (D_80062D98)
        return;
    frame = ++s->frame;
    if (s->v == 0x80 ? frame >= 8 : frame >= 9)
        s->state = -1;
}

void mdance_spawner_task(void)
{
    MdanceSpark *t = (MdanceSpark *)&D_80162978[D_8015169C];
    MdanceSpark *s;
    int i;

    if (D_80062D98)
        return;
    for (i = 0; i < 2; i++) {
        s = (MdanceSpark *)&D_80162978[battle_task_start(mdance_sparkle_task)];
        t->bone = (t->bone + (rand() & 3) + 1) % D_801518E4[t->target].bone_count;
        battle_bone_position(t->target, t->bone, &s->pos);
        s->pos.vx += rand() % 500 - 250;
        s->pos.vy += rand() % 500 - 250;
        s->pos.vz += rand() % 500 - 250;
        s->v = rand() % 3 * 32;
        s->clut = mdance_palettes[rand() % 5];
        s->scale = (rand() & 0xFFF) + 0x1000;
        s->tpage = t->tpage;
    }
    if (++t->frame >= 30) {
        battle_queue_target_hit(t->target);
        t->state = -1;
    }
}


void mdance_spawner(int target, int arg)
{
    MdanceSpark *t = (MdanceSpark *)&D_80162978[battle_task_start(mdance_spawner_task)];

    t->target = target;
    t->bone = 0;
    t->tpage = 0x3A;
}

void mdance_sparkles(int targets, int attacker)
{
    battle_each_target(targets, attacker, battle_count_targets(targets) >= 5 ? 10 : 0, mdance_spawner);
    battle_sound(0x29, battle_pan_of_targets(targets), 8);
}

/* The dance, 51 frames. */
void mdance_dance_task(void)
{
    MdanceDance *t;
    MdanceHitRequest *r;

    if (D_80062D98)
        return;
    t = (MdanceDance *)&D_80162978[D_8015169C];
    if (t->frame == 6) {
        r = battle_new_hit_request(1);
        r->pos = t->pos;
        r->rot = t->rot + 0x800;
    }
    if (t->frame == 21 || t->frame == 29 || t->frame == 37 || t->frame == 44 || t->frame == 50)
        battle_sound(0x20, battle_pan_of(&t->pos), 0x263);
    if (t->frame == 36)
        D_801518E4[3].node.rot.vy += 0x800;
    if (t->frame == 50) {
        battle_new_hit_request(2);
        t->state = -1;
    }
    if (t->frame == 48)
        mdance_sparkles(mdance_targets, mdance_attacker);
    t->frame++;
}

/* Runs once: the dance at the targets' middle, 900 off it on the attacker's side. */
void mdance_begin_task(void)
{
    BattleTask *tasks;
    MdanceDance *t;

    D_80162978[D_8015169C].t.state = -1;
    tasks = D_80162978;
    t = (MdanceDance *)&tasks[battle_task_start(mdance_dance_task)];
    battle_targets_middle(mdance_targets, &t->pos);
    if ((t->rot = D_801518E4[mdance_attacker].node.rot.vy) == 0x800)
        t->pos.vz += 900;
    else
        t->pos.vz -= 900;
}

void mdance_begin(int targets, int attacker)
{
    mdance_flip = (int *)&D_80162978[battle_task_start(mdance_flip_task)];
    battle_task_start(mdance_begin_task);
    mdance_targets = targets;
    mdance_attacker = attacker;
}
