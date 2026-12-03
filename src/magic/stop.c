/* MAGIC/STOP.BIN, Stop: 0x801B0000-0x801B0E54, then its texture, models, glow table and the packet buffers. At each
 * target, a frame apart, five cards stand round it, sized by it (JOKER2.BIN's cards): one at it, one above and one
 * below, one to each side with four glows behind; they turn and shrink away from frame 25, when it is hit. Sound 0x57. */

#include "magic.h"

/* A card: +0x10 how far from the target's middle it stands, +0x1A how fast it shrinks at the end. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short rz, ry;
    short h, dh;
    short size, dsize;
    short maxsize, shrink;
    short target;
} StopCard;

#define DRAW ((BattleDraw *)0x1F800000)

MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
VECTOR *ApplyMatrix(MATRIX *m, SVECTOR *v0, VECTOR *v1);
void battle_queue_tim(void *tim, short page, short x, short y);

extern unsigned char stop_tim[]; /* the cards' texture (a TIM) */
extern unsigned char stop_side_card_model[]; /* the side cards */
extern unsigned char stop_card_model[]; /* the card at the target */
extern unsigned char stop_upper_card_model[]; /* the cards above and below */
extern short stop_glow_angles[4]; /* the side cards' glows: their angles */
extern short stop_glow_shades[4]; /* and their shades */
extern unsigned char stop_packets0[0xC000], stop_packets1[0xC000]; /* the packets of this frame and the last */
extern unsigned int *stop_packet; /* the next free packet */
extern int *stop_flip; /* the flip task's record */

void stop_begin(int targets, int attacker);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void stop_flip_task(void)
{
    stop_packet = !D_800F8368 ? (unsigned int *)stop_packets0 : (unsigned int *)stop_packets1;
    if (D_80162080 < 2)
        *stop_flip = -1;
}

void stop_start(int targets, int attacker)
{
    stop_begin(targets, attacker);
}

/* The card at the target: grows 4 frames, from frame 25 turns and shrinks away; the hit at frame 25. */
void stop_card_task(void)
{
    StopCard *t = (StopCard *)&D_80162978[D_8015169C];
    SVECTOR rot, turn, up;
    MATRIX m, facing;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = t->ry;
    rot.vz = t->rz;
    RotMatrix(&rot, &m);
    turn.vx = 0;
    turn.vy = t->ry;
    turn.vz = 0;
    RotMatrix(&turn, &facing);
    up.vx = 0;
    up.vy = 0;
    up.vz = -t->h;
    ApplyMatrix(&facing, &up, (VECTOR *)m.t);
    m.t[0] += t->pos.vx;
    m.t[1] += t->pos.vy;
    m.t[2] += t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->size;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = stop_card_model;
    DRAW->flags = 0x80;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    stop_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, stop_packet);
    if (t->frame >= 35)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame == 25)
        battle_queue_target_hit(t->target);
    if (t->frame < 4)
        t->size += t->dsize;
    if (t->frame >= 25) {
        t->rz += 0x80;
        t->size -= t->shrink;
    }
    t->frame++;
}

/* A card above or below the first, from frame 3: grows to frame 11, from frame 25 turns, closes in and shrinks. */
void stop_upper_card_task(void)
{
    StopCard *t = (StopCard *)&D_80162978[D_8015169C];
    SVECTOR rot, turn, up;
    MATRIX m, facing;
    VECTOR scale;

    if (t->frame < 3) {
        if (!D_80062D98)
            t->frame++;
        return;
    }
    rot.vx = 0;
    rot.vy = t->ry;
    rot.vz = t->rz;
    RotMatrix(&rot, &m);
    turn.vx = 0;
    turn.vy = t->ry;
    turn.vz = 0;
    RotMatrix(&turn, &facing);
    up.vx = 0;
    up.vy = 0;
    up.vz = -t->h;
    ApplyMatrix(&facing, &up, (VECTOR *)m.t);
    m.t[0] += t->pos.vx;
    m.t[1] += t->pos.vy;
    m.t[2] += t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->size;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = stop_upper_card_model;
    DRAW->flags = 0x28;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    stop_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, stop_packet);
    if (t->frame >= 35)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame < 11)
        t->size += t->dsize;
    if (t->frame >= 25) {
        t->rz += 0x80;
        t->size -= t->shrink;
        t->h -= t->dh;
    }
    t->frame++;
}

/* A card beside the first, from frame 15, with 4 glows behind it, each shown while its angle runs through the second
 * half turn. */
void stop_side_card_task(void)
{
    StopCard *t = (StopCard *)&D_80162978[D_8015169C];
    SVECTOR rot, turn, up;
    MATRIX m, world;
    VECTOR scale;
    int i, a, s;
    BattleDraw *d;

    if (t->frame < 15) {
        if (!D_80062D98)
            t->frame++;
        return;
    }
    rot.vx = 0;
    rot.vy = t->ry;
    rot.vz = t->rz;
    RotMatrix(&rot, &m);
    turn.vx = 0;
    turn.vy = t->ry;
    turn.vz = 0;
    RotMatrix(&turn, &world);
    up.vx = 0;
    up.vy = 0;
    up.vz = -t->h;
    ApplyMatrix(&world, &up, (VECTOR *)m.t);
    m.t[0] += t->pos.vx;
    m.t[1] += t->pos.vy;
    m.t[2] += t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->size;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &world);
    SetRotMatrix(&world);
    SetTransMatrix(&world);
    d = DRAW;
    d->model = stop_side_card_model;
    d->flags = 0xA0;
    d->uv = 0;
    d->shade = 0;
    d->tpage = 0;
    d->clut = 0;
    stop_packet = battle_draw_part(d, D_801517C0->ot, 12, stop_packet);
    d->flags = 0xA8;
    for (i = 0; i < 4; i++) {
        a = stop_glow_angles[i] + ((t->frame - 15) << 8);
        if (a >= 0x800 && a < 0x1000) {
            rot.vz = a;
            RotMatrix(&rot, &m);
            s = t->dsize + scale.vx;
            if (s > t->maxsize)
                s = t->maxsize;
            scale.vx = scale.vy = scale.vz = s;
            ScaleMatrix(&m, &scale);
            CompMatrix(&D_800FA63C.m, &m, &world);
            SetRotMatrix(&world);
            SetTransMatrix(&world);
            SetFarColor(0, 0, 0);
            d->shade = stop_glow_shades[i];
            stop_packet = battle_draw_part(d, D_801517C0->ot, 12, stop_packet);
        }
    }
    if (t->frame >= 35)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame < 23) {
        t->rz += 0x100;
        t->size -= t->dsize;
    }
    if (t->frame >= 25) {
        t->rz += 0x80;
        t->size -= t->shrink;
        t->h -= t->dh;
    }
    t->frame++;
}

/* The cards at the target, sized by it: one at it, one above and one below, one to each side. */
void stop_cards(int target, int attacker);

#ifdef NON_MATCHING
/* Scheduling: the game reloads each card's dh after the stores of its turn and size (a dozen orders tried). */
void stop_cards(int target, int attacker)
{
    StopCard *c, *n;
    int s, step, side;
    short big, small;

    c = (StopCard *)&D_80162978[battle_task_start(stop_card_task)];
    battle_bone_position(target, D_801518E4[target].bone[0], &c->pos);
    c->rz = 0;
    c->ry = D_801518E4[target].node.rot.vy;
    s = D_801518E4[target].size + 0x100;
    if (s > 0x76C)
        s = 0x76C;
    c->h = s;
    if (s > 0x4F2)
        s = 0x4F2;
    c->size = 0;
    c->dsize = c->shrink = big = (s << 12) / 1000;
    c->dsize = big / 4;
    c->target = target;
    c->shrink /= 10;

    n = (StopCard *)&D_80162978[battle_task_start(stop_upper_card_task)];
    n->pos = c->pos;
    n->ry = c->ry;
    n->dh = step = s / 5;
    n->rz = 0;
    n->dh /= 10;
    n->size = 0;
    n->h = c->h + step;
    n->dsize = n->shrink = small = (s << 12) / 1120;
    n->dsize = small / 8;
    n->shrink /= 10;

    n = (StopCard *)&D_80162978[battle_task_start(stop_side_card_task)];
    n->pos = c->pos;
    n->ry = c->ry;
    n->dh = side = s * 264 / 1000;
    n->rz = 0x800;
    n->dh /= 10;
    n->size = n->shrink = big;
    n->h = c->h + side;
    n->dsize = big / 8;
    n->maxsize = n->size *= 2;
    n->shrink /= 10;

    n = (StopCard *)&D_80162978[battle_task_start(stop_upper_card_task)];
    n->pos = c->pos;
    n->ry = c->ry;
    n->dh = step;
    n->rz = 0;
    n->dh /= 10;
    n->size = 0;
    n->h = c->h - step;
    n->dsize = n->shrink = small;
    n->dsize = small / 8;
    n->shrink /= 10;

    n = (StopCard *)&D_80162978[battle_task_start(stop_side_card_task)];
    n->pos = c->pos;
    n->ry = c->ry;
    n->dh = side;
    n->rz = 0x800;
    n->dh /= 10;
    n->size = n->shrink = big;
    n->h = c->h - side;
    n->dsize = big / 8;
    n->maxsize = n->size *= 2;
    n->shrink /= 10;
}
#else
INCLUDE_ASM("asm/magic/stop/nonmatchings/stop", stop_cards);
#endif

void stop_begin(int targets, int attacker)
{
    stop_flip = (int *)&D_80162978[battle_task_start(stop_flip_task)];
    battle_queue_tim(stop_tim, 0, 0, 0);
    battle_each_target(targets, attacker, 1, stop_cards);
    battle_sound(0x20, battle_pan_of_targets(targets), 0x57);
}
