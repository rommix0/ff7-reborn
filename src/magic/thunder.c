/* MAGIC/THUNDER.BIN: 0x801B0000-0x801B073C, then its flipbooks, model and texture, a matrix and its sprites, and past
 * the file its packet buffers. Bolt: on each target, 2 frames apart, a bolt model stands at its feet turning about,
 * bright for 8 frames then fading over 8, a flash flipbook plays there and the hit comes at once; from frame 2 to 15
 * sparks burst round it, mirrored at random. Sound 0xB panned to each target. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* A flipbook: +4 its frames. */
typedef struct {
    unsigned char pad0[4];
    int frames;
} ThunderFlipbook;

/* battle_draw_sprite_set's flipbook, the packet's colour and code, the frame. */
typedef struct {
    ThunderFlipbook *book;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} ThunderSprites;

/* A task's record. A target's: pos its bone, target. The bolt: pos, spin and its step. A spark: pos, flip (1 mirrors
 * x, 2 y). Each is pushed dist toward the eye: minus the target's size. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC[4];
    short target;
    short spin, step;
    short flip;
    short dist;
} ThunderTask;

extern unsigned char thunder_texture[];           /* the texture */
extern MATRIX thunder_bolt_matrix;                    /* the bolt's */
extern BattleDraw thunder_bolt_draw;                /* the bolt */
extern ThunderSprites thunder_flash;            /* the flash */
extern ThunderSprites thunder_spark;            /* a spark */
extern unsigned char thunder_packets[2][0x10000]; /* the packets of this frame and the last */
extern void *thunder_packet;                     /* the next free packet */

int rand(void);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(ThunderSprites *set, unsigned int *ot, int shift, void *p);
void battle_queue_tim(void *tim, short page, short x, short y);
int battle_pan_of(SVECTOR *v);

void thunder_begin(int targets, int attacker);

void thunder_start(int targets, int attacker)
{
    thunder_begin(targets, attacker);
}

/* The bolt: bright 8 frames, fading 8, turning by its step. */
void thunder_bolt_task(void)
{
    ThunderTask *t = (ThunderTask *)&D_80162978[D_8015169C];
    MATRIX m;

    if (t->frame < 8) {
        thunder_bolt_draw.shade = 0x80;
    } else if (t->frame < 16) {
        thunder_bolt_draw.shade = 0x80 - (t->frame - 8) * 16;
    } else {
        t->state = -1;
        return;
    }
    thunder_bolt_matrix.m[0][0] = thunder_bolt_matrix.m[2][1] = t->spin;
    thunder_bolt_matrix.m[1][2] = -t->spin;
    thunder_bolt_matrix.t[0] = t->pos.vx;
    thunder_bolt_matrix.t[1] = t->pos.vy;
    thunder_bolt_matrix.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &thunder_bolt_matrix, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    thunder_packet = battle_draw_part(&thunder_bolt_draw, D_801517C0->ot, 12, thunder_packet);
    if (!D_80062D98) {
        t->frame++;
        t->spin += t->step;
    }
}

void thunder_flash_task(void)
{
    ThunderTask *t = (ThunderTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2000, t->dist);
    thunder_flash.frame = t->frame >> 1;
    thunder_packet = battle_draw_sprite_set(&thunder_flash, D_801517C0->ot, 12, thunder_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 9)
        t->state = -1;
}

void thunder_spark_task(void)
{
    ThunderTask *t = (ThunderTask *)&D_80162978[D_8015169C];
    MATRIX *m;

    m = battle_place_scaled(&t->pos, 0x2000, t->dist);
    if (t->flip & 1)
        m->m[0][0] = -m->m[0][0];
    if (t->flip & 2)
        m->m[1][1] = -m->m[1][1];
    SetRotMatrix(m);
    SetTransMatrix(m);
    thunder_spark.frame = t->frame;
    thunder_packet = battle_draw_sprite_set(&thunder_spark, D_801517C0->ot, 12, thunder_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 8)
        t->state = -1;
}

/* A target's: the flash and the hit, the bolt, then sparks from frame 2; 16 frames. */
void thunder_target_task(void)
{
    ThunderTask *t = (ThunderTask *)&D_80162978[D_8015169C];
    ThunderTask *n;

    if (D_80062D98)
        return;
    if (!t->frame) {
        n = (ThunderTask *)&D_80162978[battle_task_start(thunder_flash_task)];
        n->pos = t->pos;
        n->pos.vy = 0;
        n->dist = t->dist;
        battle_queue_target_hit(t->target);
    }
    if (!t->frame) {
        n = (ThunderTask *)&D_80162978[battle_task_start(thunder_bolt_task)];
        n->pos = t->pos;
        n->spin = 0x1000;
        n->pos.vy = 0;
        n->step = 0x200;
        n->dist = t->dist;
    }
    if (t->frame >= 2) {
        n = (ThunderTask *)&D_80162978[battle_task_start(thunder_spark_task)];
        n->pos.vx = t->pos.vx + rand() % 1000 - 500;
        n->pos.vy = t->pos.vy + rand() % 1000 - 500;
        n->pos.vz = t->pos.vz + rand() % 1000 - 500;
        n->flip = rand() & 3;
        n->dist = t->dist;
    }
    if (++t->frame == 16)
        t->state = -1;
}

void thunder_target(int target, int attacker)
{
    ThunderTask *t = (ThunderTask *)&D_80162978[battle_task_start(thunder_target_task)];

    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
    t->target = target;
    t->dist = -D_801518E4[target].size;
    battle_sound(0x20, battle_pan_of(&t->pos), 0xB);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void thunder_flip_task(void)
{
    ThunderTask *t = (ThunderTask *)&D_80162978[D_8015169C];

    thunder_packet = thunder_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void thunder_begin(int targets, int attacker)
{
    battle_queue_tim(thunder_texture, 0, 0, 0);
    battle_task_start(thunder_flip_task);
    battle_each_target(targets, attacker, 2, thunder_target);
}
