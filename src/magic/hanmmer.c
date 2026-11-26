/* MAGIC/HANMMER.BIN, a hammer: 0x801B0000-0x801B087C, then its model, sprite and the two packet buffers. On each
 * target (5 frames apart) a hammer sized to the target swings down at its hit bone, hits it on frame 16 and is gone
 * after 26; meanwhile 9 dust puffs a frame for 4 frames burst out round the target's feet. Sound 0xA4 per target.
 * GCC 2.6.3, ASPSX 2.21, -G0, its one divide checked (--expand-div). */

#include "magic.h"

/* A sprite as battle_draw_sprite draws it (battle_scene.c's BattleSprite, its texture corner and size as bytes). */
typedef struct {
    unsigned int xy;
    unsigned char u, v, w, h;
    unsigned int rgbc;
    unsigned int tpage_clut;
} BattleSprite;

/* The hammer: turned to the target's facing and swung by angle, scale grown by grow for 8 frames. Also the dust
 * burst: puffs thrown between ring - spread and ring + spread from pos, their scale and speed copied from it. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short angle; /* the burst's ring */
    short swing; /* the burst's spread */
    short facing;
    short scale;
    short grow;  /* the burst's puffs' speed */
    short reach; /* how far out from the bone */
    short lift;  /* how far up */
    short target;
} HanmmerTask;

/* A puff of dust: drifts by dx, dz for 7 frames of animation. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short pad[3];
    short scale;
    short pad14;
    short dx, dz;
} HanmmerPuff;

#define DRAW ((BattleDraw *)0x1F800000)

MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
VECTOR *ApplyMatrix(MATRIX *m, SVECTOR *v0, VECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite(BattleSprite *s, unsigned int *ot, int shift, POLY_FT4 *p);
int battle_pan_of(SVECTOR *v);

extern unsigned char hanmmer_hammer_model[]; /* the hammer's model */
extern BattleSprite hanmmer_puff;    /* the dust */
extern unsigned char hanmmer_packets0[0xC000], hanmmer_packets1[0xC000]; /* the packets of the two frames */
extern void *hanmmer_packet; /* the next free packet */
extern int *hanmmer_flip;  /* the flip task's record: ended by a word store */

void hanmmer_begin(int targets, int arg);

/* Picks the frame's packet buffer; ends when it's the last task running. */
void hanmmer_flip_task(void)
{
    hanmmer_packet = !D_800F8368 ? hanmmer_packets0 : hanmmer_packets1;
    if (D_80162080 < 2)
        *hanmmer_flip = -1;
}

void hanmmer_start(int targets, int arg)
{
    hanmmer_begin(targets, arg);
}

/* The hammer: swings down from frame 10 to 14, hits on 16, ends after 26. */
void hanmmer_hammer_task(void)
{
    HanmmerTask *t = (HanmmerTask *)&D_80162978[D_8015169C];
    SVECTOR swing, turn, out;
    MATRIX m, facing;
    VECTOR scale;

    swing.vx = 0;
    swing.vy = 0;
    swing.vz = t->angle;
    RotMatrix(&swing, &m);
    out.vx = t->reach;
    out.vy = 0;
    out.vz = 0;
    turn.vx = 0;
    turn.vy = t->facing + 0x400;
    turn.vz = 0;
    RotMatrix(&turn, &facing);
    MulMatrix0(&facing, &m, &m);
    ApplyMatrix(&facing, &out, (VECTOR *)m.t);
    m.t[0] += t->pos.vx;
    m.t[1] += t->pos.vy - t->lift;
    m.t[2] += t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = hanmmer_hammer_model;
    DRAW->flags = 0x80;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    hanmmer_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, hanmmer_packet);
    if (t->frame >= 26)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame == 16)
        battle_queue_target_hit(t->target);
    if (t->frame >= 10 && t->frame < 14)
        t->angle += t->swing;
    if (t->frame < 8)
        t->scale += t->grow;
    t->frame++;
}

/* A puff of dust, 7 frames. */
void hanmmer_puff_task(void)
{
    HanmmerPuff *t = (HanmmerPuff *)&D_80162978[D_8015169C];

    hanmmer_puff.u = t->frame * 32;
    battle_place_scaled(&t->pos, t->scale, 0);
    hanmmer_packet = battle_draw_sprite(&hanmmer_puff, D_801517C0->ot, 12, hanmmer_packet);
    if (t->frame >= 7)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->dx;
    t->pos.vz += t->dz;
    t->frame++;
}

/* The dust burst: 9 puffs a frame from frame 14 to 18, ends after 26. */
void hanmmer_dust_task(void)
{
    HanmmerTask *t = (HanmmerTask *)&D_80162978[D_8015169C];
    HanmmerPuff *p;
    VECTOR dir;
    int i, r, speed;

    if (D_80062D98)
        return;
    if (t->frame >= 14 && t->frame < 18) {
        for (i = 0; i < 9; i++) {
            p = (HanmmerPuff *)&D_80162978[battle_task_start(hanmmer_puff_task)];
            dir.vx = rand() % 1200 - 600;
            dir.vy = 0;
            dir.vz = rand() % 1200 - 600;
            VectorNormal(&dir, &dir);
            r = t->angle - t->swing + rand() % (t->swing * 2);
            p->pos.vx = t->pos.vx + (r * dir.vx >> 12);
            p->pos.vy = t->pos.vy;
            p->pos.vz = t->pos.vz + (r * dir.vz >> 12);
            p->scale = t->scale;
            speed = t->grow + rand() % 32;
            p->dx = speed * dir.vx >> 12;
            p->dz = speed * dir.vz >> 12;
        }
    }
    if (t->frame >= 26)
        t->state = -1;
    t->frame++;
}

/* A target: the hammer at its hit bone and the dust burst, sized to the target. */
void hanmmer_target(int target, int arg)
{
    HanmmerTask *t, *p;
    int size;

    t = (HanmmerTask *)&D_80162978[battle_task_start(hanmmer_hammer_task)];
    battle_bone_position(target, D_801518E4[target].bone[10], &t->pos);
    size = D_801518E4[target].size + 0x120;
    if (size > 0x76C)
        size = 0x76C;
    t->angle = 0;
    t->swing = -0x100;
    t->facing = D_801518E4[target].node.rot.vy;
    t->scale = 0;
    t->grow = (size << 12) / 6000;
    t->target = target;
    t->reach = size * 750 / 650;
    t->lift = size * 750 / 900;
    p = (HanmmerTask *)&D_80162978[battle_task_start(hanmmer_dust_task)];
    if (size > 0x4F2)
        size = 0x4F2;
    p->pos = t->pos;
    p->angle = size / 2;
    p->swing = p->angle / 2;
    p->scale = (size << 12) / 350;
    p->grow = size / 12;
    battle_sound(0x20, battle_pan_of(&t->pos), 0xA4);
}

void hanmmer_begin(int targets, int arg)
{
    hanmmer_flip = (int *)&D_80162978[battle_task_start(hanmmer_flip_task)];
    battle_each_target(targets, arg, 5, hanmmer_target);
}
