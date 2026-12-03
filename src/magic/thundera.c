/* MAGIC/THUNDERA.BIN: 0x801B0000-0x801B097C, then its flipbooks, model, texture, a sprite set and a matrix, and past
 * the file its packet buffers. Bolt2: on each target, 2 frames apart, bolts strike round it every other frame to 20
 * (each turning and fading over 8 frames), a flash and the hit at frame 1, a burst flipbook at 8, sparks for 16 frames,
 * mirrored and one of two flipbooks at random. Sound 0xC panned to the targets. Its draw records are built on the
 * scratchpad each time. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* A flipbook: +4 its frames. */
typedef struct {
    unsigned char pad0[4];
    int frames;
} ThunderaFlipbook;

/* battle_draw_sprite_set's flipbook, the packet's colour and code (by the byte or as a word), the frame. */
typedef struct {
    ThunderaFlipbook *book;
    union {
        struct {
            unsigned char r, g, b, code;
        } c;
        unsigned int word;
    } rgbc;
    unsigned short frame, clut;
} ThunderaSprites;

/* A task's record. A target's: pos its bone, target. A bolt: pos, spin and its step. A spark: pos, flip (1 mirrors x,
 * 2 y, 4 picks the flipbook). Each but the bolt is pushed dist toward the eye: minus the target's size. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short target;
    short spin, step;
    short flip;
    short dist;
} ThunderaTask;

/* The scratchpad, where the draw records are built. */
#define SCRATCH_DRAW ((BattleDraw *)0x1F800000)
#define SCRATCH_SPRITES ((ThunderaSprites *)0x1F800000)

extern ThunderaFlipbook thundera_flash_book;          /* the flash */
extern ThunderaFlipbook thundera_spark_book, thundera_spark_book2; /* the sparks */
extern unsigned char thundera_bolt_model[];           /* the bolt's model */
extern unsigned char thundera_texture[];           /* the texture */
extern ThunderaSprites thundera_burst;           /* the burst */
extern MATRIX thundera_spark_matrix;                    /* a spark's */
extern unsigned char thundera_packets[2][0x10000]; /* the packets of this frame and the last */
extern void *thundera_packet;                     /* the next free packet */

int rand(void);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(ThunderaSprites *set, unsigned int *ot, int shift, void *p);
void battle_queue_tim(void *tim, short page, short x, short y);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);

void thundera_begin(int targets, int attacker);

void thundera_start(int targets, int attacker)
{
    thundera_begin(targets, attacker);
}

/* A bolt: turning ever slower and fading, 8 frames. */
void thundera_bolt_task(void)
{
    ThunderaTask *t = (ThunderaTask *)&D_80162978[D_8015169C];
    MATRIX m;
    short shade;

    shade = 0x80 - (t->frame << 4);
    m.m[0][0] = m.m[2][1] = t->spin;
    m.m[1][2] = -t->spin;
    m.m[0][1] = m.m[0][2] = m.m[1][0] = m.m[1][1] = m.m[2][0] = m.m[2][2] = 0;
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SCRATCH_DRAW->model = thundera_bolt_model;
    SCRATCH_DRAW->flags = 8;
    SCRATCH_DRAW->uv = 0;
    SCRATCH_DRAW->shade = shade;
    SCRATCH_DRAW->tpage = 0x20;
    SCRATCH_DRAW->clut = 0;
    thundera_packet = battle_draw_part(SCRATCH_DRAW, D_801517C0->ot, 12, thundera_packet);
    if (D_80062D98)
        return;
    t->spin += t->step;
    t->step -= t->step >> 2;
    if (++t->frame == 8)
        t->state = -1;
}

/* The flash: one frame, dimming over 4. */
void thundera_flash_task(void)
{
    ThunderaTask *t = (ThunderaTask *)&D_80162978[D_8015169C];

    SCRATCH_SPRITES->book = &thundera_flash_book;
    SCRATCH_SPRITES->frame = 0;
    SCRATCH_SPRITES->rgbc.c.r = SCRATCH_SPRITES->rgbc.c.g = SCRATCH_SPRITES->rgbc.c.b = 0xFF - (t->frame << 6);
    SCRATCH_SPRITES->rgbc.c.code = 0x2C;
    battle_place_scaled(&t->pos, 0x2000, t->dist);
    thundera_packet = battle_draw_sprite_set(SCRATCH_SPRITES, D_801517C0->ot, 12, thundera_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 4)
        t->state = -1;
}

void thundera_burst_task(void)
{
    ThunderaTask *t = (ThunderaTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x3000, t->dist);
    thundera_burst.frame = t->frame >> 1;
    thundera_packet = battle_draw_sprite_set(&thundera_burst, D_801517C0->ot, 12, thundera_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 16)
        t->state = -1;
}

/* A spark: mirrored by its flip, one of two flipbooks; 8 frames. */
void thundera_spark_task(void)
{
    ThunderaTask *t = (ThunderaTask *)&D_80162978[D_8015169C];
    ThunderaSprites *p = SCRATCH_SPRITES;
    long flag;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&t->pos, (VECTOR *)thundera_spark_matrix.t, &flag);
    thundera_spark_matrix.t[2] += t->dist;
    if (t->flip & 1)
        thundera_spark_matrix.m[0][0] = -0x2000;
    else
        thundera_spark_matrix.m[0][0] = 0x2000;
    if (t->flip & 2)
        thundera_spark_matrix.m[1][1] = -0x2000;
    else
        thundera_spark_matrix.m[1][1] = 0x2000;
    SetRotMatrix(&thundera_spark_matrix);
    SetTransMatrix(&thundera_spark_matrix);
    if (t->flip & 4)
        p->book = &thundera_spark_book;
    else
        p->book = &thundera_spark_book2;
    p->rgbc.word = 0x2C808080;
    p->frame = t->frame;
    thundera_packet = battle_draw_sprite_set(p, D_801517C0->ot, 12, thundera_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 8)
        t->state = -1;
}

/* A target's: the flash and the hit at 1, bolts every other frame to 20, the burst at 8, sparks to 15; 21 frames. */
void thundera_target_task(void)
{
    ThunderaTask *t = (ThunderaTask *)&D_80162978[D_8015169C];
    ThunderaTask *n;

    if (D_80062D98)
        return;
    if (t->frame == 1) {
        n = (ThunderaTask *)&D_80162978[battle_task_start(thundera_flash_task)];
        n->pos = t->pos;
        n->pos.vy = 0;
        n->dist = t->dist;
        battle_queue_target_hit(t->target);
    }
    if (t->frame >= 0 && t->frame <= 20 && !(t->frame & 1)) {
        n = (ThunderaTask *)&D_80162978[battle_task_start(thundera_bolt_task)];
        n->pos.vx = t->pos.vx + rand() % 2000 - 1000;
        n->pos.vy = 0;
        n->pos.vz = t->pos.vz + rand() % 2000 - 1000;
        n->spin = 0x1000;
        n->step = 0x800;
    }
    if (t->frame == 8) {
        n = (ThunderaTask *)&D_80162978[battle_task_start(thundera_burst_task)];
        n->pos = t->pos;
        n->dist = t->dist;
    }
    if (t->frame >= 0 && t->frame < 16) {
        n = (ThunderaTask *)&D_80162978[battle_task_start(thundera_spark_task)];
        n->pos.vx = t->pos.vx + rand() % 1000 - 500;
        n->pos.vy = t->pos.vy + rand() % 1000 - 500;
        n->pos.vz = t->pos.vz + rand() % 1000 - 500;
        n->flip = rand() & 7;
        n->dist = t->dist;
    }
    if (++t->frame == 21)
        t->state = -1;
}

void thundera_target(int target, int attacker)
{
    ThunderaTask *t = (ThunderaTask *)&D_80162978[battle_task_start(thundera_target_task)];

    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
    t->dist = -D_801518E4[target].size;
    t->target = target;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void thundera_flip_task(void)
{
    ThunderaTask *t = (ThunderaTask *)&D_80162978[D_8015169C];

    thundera_packet = thundera_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void thundera_begin(int targets, int attacker)
{
    battle_queue_tim(thundera_texture, 0, 0, 0);
    battle_task_start(thundera_flip_task);
    battle_each_target(targets, attacker, 2, thundera_target);
    battle_sound(0x20, battle_pan_of_targets(targets), 0xC);
}
