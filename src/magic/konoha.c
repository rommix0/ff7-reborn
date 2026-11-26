/* MAGIC/KONOHA.BIN: 60 leaves whirl up in a column at the attacker, drift to the targets' middle, then scatter; the
 * targets are hit at frame 40 and flinch. Sound 0x68 at the attacker. Needs MASPSXFLAGS=--expand-div. */

#include "magic.h"

/* Every task of this file. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR to;     /* the main task's: the targets' middle; a leaf's: its step */
    short kind;     /* a leaf's model */
    short radius;   /* a leaf's distance from pos */
    short angle;    /* its turn about pos */
    short tilt;
    short pad1C[2];
} KonohaTask;
#define TASK(i) ((KonohaTask *)&D_80162978[i])

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(int id, int actor, int pan); /* the file's own prototype: no narrowing */
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
void battle_start_actor_flipbook(int actor, int kind, int scale);
int rsin(int a);
int rcos(int a);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
SVECTOR *RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);

extern unsigned char konoha_tim[]; /* the TIM */
extern short konoha_brightness; /* the leaves' brightness, 0-8 */
extern VECTOR konoha_leaf_scale; /* a leaf's scale */
extern BattleDraw konoha_leaf_draw; /* a leaf */
extern unsigned char *konoha_leaf_models[]; /* its models */
extern unsigned char konoha_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *konoha_packet; /* the next free packet */
extern int konoha_targets; /* the targets */

void konoha_begin(int targets, int attacker);

void konoha_start(int targets, int attacker)
{
    konoha_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void konoha_flip_task(void)
{
    KonohaTask *t = TASK(D_8015169C);

    konoha_packet = konoha_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A leaf: circles pos, drifts toward the targets from frame 10, drops to a height from 25, flies off from 35. */
void konoha_leaf_task(void)
{
    KonohaTask *t = TASK(D_8015169C);
    MATRIX m, w;
    SVECTOR off, rot;
    long flag;

    off.vx = rsin(t->angle) * t->radius >> 12;
    off.vz = rcos(t->angle) * t->radius >> 12;
    rot.vx = t->tilt;
    rot.vy = t->tilt << 1;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &m);
    ScaleMatrix(&m, &konoha_leaf_scale);
    m.t[0] = t->pos.vx + off.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz + off.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    konoha_leaf_draw.flags = (konoha_brightness != 8) << 3;
    konoha_leaf_draw.shade = konoha_brightness << 4;
    konoha_leaf_draw.model = konoha_leaf_models[t->kind];
    konoha_packet = battle_draw_part(&konoha_leaf_draw, D_801517C0->ot, 12, konoha_packet);
    if (D_80062D98)
        return;
    if (t->frame >= 10 && t->frame < 25) {
        t->pos.vx += t->to.vx;
        t->pos.vz += t->to.vz;
    }
    if (t->frame >= 25 && t->frame < 35) {
        t->pos.vy += (-1600 - t->pos.vy) / 8;
        t->radius -= t->radius / 6;
    }
    if (t->frame == 35) {
        off.vx = 0;
        off.vy = 0;
        off.vz = 400;
        rot.vx = rand() % 4096;
        rot.vy = rand() % 4096;
        rot.vz = 0;
        RotMatrix(&rot, &m);
        m.t[0] = m.t[1] = m.t[2] = 0;
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        RotTransSV(&off, &t->to, &flag);
    }
    if (t->frame >= 35) {
        t->radius += 200;
        t->pos.vx += t->to.vx;
        t->pos.vz += t->to.vz;
        t->pos.vy += t->to.vy;
    }
    t->angle += 0x100;
    t->tilt += 0x80;
    if (++t->frame == 45)
        t->state = -1;
}

/* The main task: starts the leaves in a column at the attacker, each stepping a 15th of the way to the targets; hits
 * them at 40; the leaves brighten for 8 frames and fade from 43. */
void konoha_main_task(void)
{
    KonohaTask *t = TASK(D_8015169C);
    KonohaTask *s;
    VECTOR unused;
    SVECTOR d;
    MATRIX unused2;
    short i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        d.vx = (t->to.vx - t->pos.vx) / 15;
        d.vz = (t->to.vz - t->pos.vz) / 15;
        for (i = 0; i < 60; i++) {
            s = TASK(battle_task_start(konoha_leaf_task));
            s->angle = rand() % 4096;
            s->kind = rand() % 3;
            s->tilt = rand() % 4096;
            s->radius = rand() % (3000 - (rsin(i * 25 + 500) * 2500 >> 12));
            s->pos.vx = t->pos.vx;
            s->pos.vy = -i * 40;
            s->pos.vz = t->pos.vz;
            s->to.vx = d.vx;
            s->to.vy = d.vy; /* never set */
            s->to.vz = d.vz;
        }
    }
    if (t->frame == 40) {
        for (i = 0; i < 10; i++) {
            if (konoha_targets >> i & 1) {
                battle_queue_target_hit(i);
                battle_start_actor_flipbook(i, 0x27, 0x1800);
            }
        }
    }
    if (t->frame < 8)
        konoha_brightness++;
    if (t->frame >= 43)
        konoha_brightness--;
    if (++t->frame == 50)
        t->state = -1;
}

void konoha_begin(int targets, int attacker)
{
    KonohaTask *t;

    battle_task_start(konoha_flip_task);
    konoha_targets = targets;
    battle_queue_tim(konoha_tim, 0, 0, 0);
    t = TASK(battle_task_start(konoha_main_task));
    battle_bone_position(attacker, D_801518E4[attacker].bone[0], &t->pos);
    battle_targets_middle(targets, &t->to);
    battle_play_effect_at_actor(0x68, attacker, 0x40);
}
