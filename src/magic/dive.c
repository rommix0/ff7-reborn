/* MAGIC/DIVE.BIN, a diving attack: 0x801B0000-0x801B0CA4, then its texture, splash model and sprites. The attacker
 * leaps at up to 6 targets in turn on frames the file lists, landing beside each: effect 0x15A and the target hurt
 * (hit request 10, flipbook 0x23) 10 frames in, then a splash on the target (its model morphed between two shapes,
 * spitting drops) with a screen flash and effect 0xFA; effect 0x30 at frame 54, the attacker back at 240. GCC 2.6.3,
 * ASPSX 2.21, -G0. */

#include "magic.h"

/* The sprite sets battle_draw_sprite_set draws (battle_scene.c's). */
typedef struct {
    unsigned char *data;
    unsigned int rgbc;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

/* The effect's tasks: the leaps' timeline (attacker the actor, pos and ry where it stood), a leap at one target (n
 * which leap), the splash (s its scale), a drop (s.vy its fall). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR s;
    short ry;
    short pad16[2];
    short n;
    short target;
    short attacker;
} DiveTask;

/* The flip task: frame is the buffer. */
typedef struct {
    short state, frame;
} DiveFlip;

int rand(void);
int rsin(int a);
int rcos(int a);
int ratan2(int y, int x);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void battle_queue_tim(void *tim, short page, short x, short y);
void *battle_flash_view(unsigned char a, unsigned char b, unsigned char c);
BattleHitRequest *battle_new_hit_request(int kind);
void battle_start_actor_flipbook(int actor, int kind, int scale);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
extern unsigned char D_801517F0[]; /* by hit: the actor */

extern unsigned char dive_tim[]; /* the texture (a TIM) */
extern SVECTOR dive_splash_verts[122]; /* the splash model's vertices */
extern SVECTOR dive_splash_shape0[122]; /* the splash's first shape */
extern SVECTOR dive_splash_shape1[122]; /* the splash's second shape */
extern int dive_drop_frames; /* the drop's frame count */
extern unsigned char dive_result[]; /* what the entry hands back */
extern struct {
    short r, b;
} dive_flash_colour; /* the flash's red and blue */
extern BattleSpriteSet dive_drop_sprites; /* the drop */
extern SVECTOR dive_splash_rot; /* the splash's turn */
extern BattleDraw dive_splash_draw; /* the splash */
extern short dive_next_leap; /* the next leap */
extern short dive_leap_frames[6]; /* the frames the leaps start on */
extern unsigned char dive_packets[2][0x8000]; /* the packets of this frame and the last */
extern unsigned int *dive_packet; /* the next free packet */

void dive_begin(int targets, int attacker);

unsigned char *dive_start(int targets, int attacker)
{
    dive_begin(targets, attacker);
    return dive_result;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void dive_flip_task(void)
{
    DiveFlip *t = (DiveFlip *)&D_80162978[D_8015169C];

    dive_packet = (unsigned int *)dive_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* The screen flash: red and blue up for 5 frames, red down for 5, blue down for 5. */
void dive_flash_task(void);

#ifdef NON_MATCHING
/* The game reaches the red at its address each time; this C keeps the address in $s1 (the colours tried as an
 * array, a struct and with other offsets, the updates in other forms). */
void dive_flash_task(void)
{
    DiveTask *t = (DiveTask *)&D_80162978[D_8015169C];

    D_80163C74 = VIEW(battle_flash_view, void *(*)(int, int, int))(dive_flash_colour.r, 0, dive_flash_colour.b);
    if (D_80062D98)
        return;
    if (t->frame < 5) {
        dive_flash_colour.r += 24;
        dive_flash_colour.b += 24;
    }
    if (t->frame >= 5 && t->frame < 10)
        dive_flash_colour.r -= 24;
    if (t->frame >= 10)
        dive_flash_colour.b -= 24;
    if (++t->frame == 15)
        t->state = -1;
}
#else
INCLUDE_ASM("asm/magic/dive/nonmatchings/dive", dive_flash_task);
#endif

/* A drop: falls at its speed, playing its flipbook once. */
void dive_drop_task(void)
{
    DiveTask *t = (DiveTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x4000, 0);
    dive_drop_sprites.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&dive_drop_sprites, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->pos.vy += t->s.vy;
    if (++t->frame == dive_drop_frames)
        t->state = -1;
}

/* The splash on the floor: morphs from the first shape to the second over 5 frames, then stretches up spitting a drop
 * a frame, and from frame 10 flattens out; at 15 the model is put back. */
void dive_splash_task(void)
{
    DiveTask *t = (DiveTask *)&D_80162978[D_8015169C];
    DiveTask *c;
    MATRIX m, world;
    VECTOR scale;
    SVECTOR *shape0, *shape1, *verts, *from, *to, *v;
    short i, a;

    RotMatrixYXZ(&dive_splash_rot, &m);
    scale.vx = t->s.vx;
    scale.vy = t->s.vy;
    scale.vz = t->s.vz;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = 0;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &world);
    SetRotMatrix(&world);
    SetTransMatrix(&world);
    SetFarColor(0, 0, 0);
    dive_packet = battle_draw_part(&dive_splash_draw, D_801517C0->ot, 12, dive_packet);
    if (D_80062D98)
        return;
    if (t->frame < 10) {
        if (t->frame < 5) {
            shape0 = dive_splash_shape0;
            shape1 = dive_splash_shape1;
            verts = dive_splash_verts;
            for (i = 0; i < 122; i++) {
                from = &shape0[i];
                to = &shape1[i];
                v = &verts[i];
                v->vx = from->vx + (to->vx - from->vx) * (t->frame + 1) / 5;
                v->vy = from->vy + (to->vy - from->vy) * (t->frame + 1) / 5;
                v->vz = from->vz + (to->vz - from->vz) * (t->frame + 1) / 5;
            }
        } else
            t->s.vy += 400;
    }
    if (t->frame >= 10) {
        t->s.vx -= 400;
        t->s.vz -= 400;
        t->s.vy += 200;
    } else {
        c = (DiveTask *)&D_80162978[battle_task_start(dive_drop_task)];
        a = rand() % 4096;
        c->pos.vx = t->pos.vx + (rsin(a) * 1500 >> 12);
        c->pos.vz = t->pos.vz + (rcos(a) * 1500 >> 12);
        c->pos.vy = -rand() % 1000;
        c->s.vy = -400;
    }
    if (++t->frame == 15) {
        t->state = -1;
        shape0 = dive_splash_shape0;
        verts = dive_splash_verts;
        for (i = 0; i < 122; i++) {
            from = &shape0[i];
            v = &verts[i];
            v->vx = from->vx;
            v->vy = from->vy;
            v->vz = from->vz;
        }
    }
}

/* A leap: the attacker held where it landed; at 10 the target hurt, at 15 the splash and the flash; done at 28. */
void dive_leap_task(void)
{
    DiveTask *t = (DiveTask *)&D_80162978[D_8015169C];
    DiveTask *c;
    BattleHitRequest *r;
    MATRIX unused;

    if (D_80062D98)
        return;
    if (t->frame == 10) {
        r = battle_new_hit_request(10);
        r->actor = t->target;
        r->x10 = t->n;
        t->s.vy = -210;
        battle_start_actor_flipbook(t->target, 0x23, 0x1000);
        VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x15A, t->attacker, 0);
    }
    if (t->frame == 15) {
        c = (DiveTask *)&D_80162978[battle_task_start(dive_splash_task)];
        c->pos.vx = D_801518E4[t->target].node.pos.vx;
        c->pos.vy = D_801518E4[t->target].node.pos.vy;
        c->pos.vz = D_801518E4[t->target].node.pos.vz;
        c->s.vx = 2000;
        c->s.vy = 2000;
        c->s.vz = 2000;
        battle_task_start(dive_flash_task);
        VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0xFA, t->attacker, 0);
    }
    if (++t->frame == 28)
        t->state = -1;
    D_801518E4[t->attacker].node.pos.vx = t->pos.vx;
    D_801518E4[t->attacker].node.pos.vy = t->pos.vy;
    D_801518E4[t->attacker].node.pos.vz = t->pos.vz;
    D_801518E4[t->attacker].node.rot.vy = t->ry;
}

/* The leaps' timeline: each leap lands the attacker beside its target, facing it; at 240 the attacker back. */
void dive_timeline_task(void);

#ifdef NON_MATCHING
/* Registers: the game takes the target's place pointer into $a1 ahead of the stores, this C into $v0 after them. */
void dive_timeline_task(void)
{
    DiveTask *t = (DiveTask *)&D_80162978[D_8015169C];
    DiveTask *c;
    SVECTOR at, unused[2];
    SVECTOR *p;
    int target;
    short a, dist;

    if (D_80062D98)
        return;
    if (t->frame == 54)
        VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x30, t->attacker, 0);
    if (dive_next_leap < 6 && t->frame == dive_leap_frames[dive_next_leap]) {
        c = (DiveTask *)&D_80162978[battle_task_start(dive_leap_task)];
        c->attacker = t->attacker;
        target = D_801517F0[dive_next_leap];
        c->n = dive_next_leap;
        c->target = target;
        p = (SVECTOR *)((char *)&D_801518E4->node.pos + target * sizeof(BattleModel));
        at.vx = p->vx;
        at.vy = p->vy;
        at.vz = p->vz;
        c->ry = a = ratan2(at.vx - t->pos.vx, at.vz - t->pos.vz) + 0x800;
        dist = D_801518E4[target].size + 0xDAC;
        at.vx += rsin(a) * dist >> 12;
        c->pos.vx = at.vx;
        c->pos.vy = 0;
        at.vz += rcos(a) * dist >> 12;
        dive_next_leap++;
        c->pos.vz = at.vz;
    }
    if (++t->frame == 240) {
        D_801518E4[t->attacker].node.pos.vx = t->pos.vx;
        D_801518E4[t->attacker].node.pos.vy = t->pos.vy;
        D_801518E4[t->attacker].node.pos.vz = t->pos.vz;
        D_801518E4[t->attacker].node.rot.vy = t->ry;
        t->state = -1;
    }
}
#else
INCLUDE_ASM("asm/magic/dive/nonmatchings/dive", dive_timeline_task);
#endif

void dive_begin(int targets, int attacker)
{
    DiveTask *t;
    SVECTOR *at;

    battle_task_start(dive_flip_task);
    battle_queue_tim(dive_tim, 0, 0, 0);
    t = (DiveTask *)&D_80162978[battle_task_start(dive_timeline_task)];
    t->attacker = attacker;
    t->ry = D_801518E4[attacker].node.rot.vy;
    /* the game steps from the first actor's place */
    at = (SVECTOR *)((char *)&D_801518E4->node.pos + attacker * sizeof(BattleModel));
    t->pos.vx = at->vx;
    t->pos.vy = at->vy;
    t->pos.vz = at->vz;
}
