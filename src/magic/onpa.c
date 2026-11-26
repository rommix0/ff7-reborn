/* MAGIC/ONPA.BIN: 0x801B0000-0x801B0600, then its ring model, note flipbook and packet buffers. A sound wave: for 10
 * frames a ring leaves the attacker's mouth each frame and flies to the target over 20 frames, widening; from frame 16
 * notes spray out of the target in a turning fan; the hit is at frame 24. Sound 0x118. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

typedef struct {
    short state, frame;
} OnpaFlip;

/* A ring (pos flying along v, widening by scale) or a note (pos drifting by v). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v;
    short scale;
} OnpaPiece;

/* A target's task: from the attacker's mouth to the target's hit bone. */
typedef struct {
    short state, frame;
    SVECTOR from;
    SVECTOR to;
    short pad14[2];
    short target;
} OnpaTarget;

int rsin(int a);
int rcos(int a);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);

extern int onpa_note_frames;                      /* the note flipbook's frame count */
extern BattleSpriteSet onpa_note_sprite;          /* the note */
extern BattleDraw onpa_ring_draw;               /* the ring */
extern SVECTOR onpa_ring_tilt;                  /* the ring's tilt */
extern unsigned char onpa_packets[2][0x8000]; /* the packets of this frame and the last */
extern void *onpa_packet;                    /* the next free packet */

void onpa_begin(int targets, int attacker);

void onpa_start(int targets, int attacker)
{
    onpa_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void onpa_flip_task(void)
{
    OnpaFlip *t = (OnpaFlip *)&D_80162978[D_8015169C];

    onpa_packet = onpa_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A note plays its flipbook once, drifting. */
void onpa_note_task(void)
{
    OnpaPiece *t = (OnpaPiece *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2000, 0);
    onpa_note_sprite.frame = t->frame;
    onpa_packet = battle_draw_sprite_set(&onpa_note_sprite, D_801517C0->ot, 12, onpa_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->v.vx;
    t->pos.vy += t->v.vy;
    if (++t->frame == onpa_note_frames)
        t->state = -1;
}

/* A ring: 20 frames on its way, widening. */
void onpa_ring_task(void)
{
    OnpaPiece *t = (OnpaPiece *)&D_80162978[D_8015169C];
    MATRIX m, out, look;
    VECTOR scale;

    battle_look_matrix(&t->v, &look);
    RotMatrixYXZ(&onpa_ring_tilt, &m);
    MulMatrix0(&look, &m, &m);
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &out);
    SetRotMatrix(&out);
    SetTransMatrix(&out);
    SetFarColor(0, 0, 0);
    onpa_packet = battle_draw_part(&onpa_ring_draw, D_801517C0->ot, 12, onpa_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->v.vx;
    t->pos.vy += t->v.vy;
    t->pos.vz += t->v.vz;
    t->scale += 400;
    if (++t->frame == 20)
        t->state = -1;
}

void onpa_target_task(void)
{
    BattleTask *tasks = D_80162978;
    OnpaTarget *t = (OnpaTarget *)&tasks[D_8015169C];
    OnpaPiece *p;

    if (D_80062D98)
        return;
    if (t->frame < 10) {
        p = (OnpaPiece *)&tasks[battle_task_start(onpa_ring_task)];
        p->pos.vx = t->from.vx;
        p->pos.vy = t->from.vy;
        p->pos.vz = t->from.vz;
        p->v.vx = (t->to.vx - t->from.vx) / 20;
        p->v.vy = (t->to.vy - t->from.vy) / 20;
        p->v.vz = (t->to.vz - t->from.vz) / 20;
        p->scale = 0x800;
    }
    if (t->frame >= 16 && t->frame < 25) {
        p = (OnpaPiece *)&tasks[battle_task_start(onpa_note_task)];
        /* unsigned as the game shifts it: the same low 16 bits */
        p->v.vx = (unsigned)(rcos((t->frame << 9) - 0x2400) * 15) >> 10;
        p->v.vy = (unsigned)(rsin((t->frame << 9) - 0x2400) * 15) >> 10;
        p->pos.vx = t->to.vx + p->v.vx * 10;
        p->pos.vy = t->to.vy + p->v.vy * 10;
        p->pos.vz = t->to.vz;
    }
    if (++t->frame == 24) {
        battle_queue_target_hit(t->target);
        t->state = -1;
    }
}

void onpa_target(int target, int attacker)
{
    OnpaTarget *t = (OnpaTarget *)&D_80162978[battle_task_start(onpa_target_task)];
    SVECTOR unused; /* the game's frame has 8 bytes nothing uses */

    battle_bone_position(attacker, D_801518E4[attacker].bone[8], &t->from);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    t->target = target;
}

void onpa_begin(int targets, int attacker)
{
    battle_task_start(onpa_flip_task);
    battle_each_target(targets, attacker, 4, onpa_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x118, attacker, 0x40);
}
