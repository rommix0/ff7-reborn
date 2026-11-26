/* MAGIC/MEIKYO.BIN: 0x801B0000-0x801B0B28, then its texture, two ring models, its sections, a sprite set, a model
 * draw and the packet buffers, and past them a pool of 300 sparks and streaks. At frame 60 two rings swell on each
 * target for 40 frames (sized by the target, at most 800), throwing streaks of light up for their first 20 frames, and
 * at their frame 35 two circles of 16 sparks fly out; sound 0x130 there, the hit and sound 0x6C at 100. GCC 2.6.3,
 * ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* libgpu's LINE_G2. */
typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char r1, g1, b1, pad;
    short x1, y1;
} LINE_G2;

/* One of the pool's sparks (kind 2: flies by vel for 16 frames, dimming) or streaks (kind 1: a line along rot, shorter
 * each frame for 10); kind 0 is free. */
typedef struct {
    short kind, frame;
    SVECTOR pos;
    SVECTOR vel; /* a streak's turn */
} MeikyoMote;

/* A target's rings: at its bone 0, scale a frame. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short pad[6];
    short scale;
} MeikyoRing;

MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *RotMatrixZYX(SVECTOR *r, MATRIX *m);
SVECTOR *RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
void SetLineG2(LINE_G2 *p);
void func_80046848(void *p, int on); /* SetSemiTrans */
void AddPrim(void *ot, void *p);
int rand(void);
int rsin(int a);
int rcos(int a);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, void *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);

extern unsigned char meikyo_tim[];  /* the texture (a TIM) */
extern unsigned char meikyo_ring_model[];  /* the inner ring */
extern unsigned char meikyo_ring2_model[];  /* the outer ring */
extern unsigned char meikyo_sections[];  /* the models' sections, handed back to BATTLE.X */
extern BattleSpriteSet meikyo_spark_sprites;  /* a spark */
extern BattleDraw meikyo_ring_draw;       /* the rings */
extern SVECTOR meikyo_ring_rot;          /* the rings' turn */
extern unsigned char meikyo_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *meikyo_packet;            /* the next free packet */
extern MeikyoMote meikyo_motes_pool[300];
extern short meikyo_targets;            /* the targets */

void meikyo_begin(int targets, int attacker);

void *meikyo_start(int targets, int attacker)
{
    meikyo_begin(targets, attacker);
    return meikyo_sections;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void meikyo_flip_task(void)
{
    MeikyoRing *t = (MeikyoRing *)&D_80162978[D_8015169C];

    meikyo_packet = meikyo_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void meikyo_spark(MeikyoMote *p)
{
    battle_place_scaled(&p->pos, 0x800, 0);
    meikyo_spark_sprites.r = meikyo_spark_sprites.g = meikyo_spark_sprites.b = 0x80 - p->frame * 8;
    meikyo_packet = battle_draw_sprite_set(&meikyo_spark_sprites, D_801517C0->ot, 12, meikyo_packet);
    if (D_80062D98)
        return;
    p->pos.vx += p->vel.vx;
    p->pos.vy += p->vel.vy;
    p->pos.vz += p->vel.vz;
    if (++p->frame == 16)
        p->kind = 0;
}

/* A streak: from its place along its turn, its near end black, its far end cyan. */
void meikyo_streak(MeikyoMote *p)
{
    MATRIX m;
    SVECTOR far, near;
    long flag, depth;
    LINE_G2 *line;
    int z;

    RotMatrixYXZ(&p->vel, &m);
    m.t[0] = p->pos.vx;
    m.t[1] = p->pos.vy;
    m.t[2] = p->pos.vz;
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    far.vz = (10 - p->frame) * 600;
    far.vx = far.vy = 0;
    RotTransSV(&far, &far, &flag);
    near.vz = (10 - p->frame) * 200;
    near.vx = near.vy = 0;
    RotTransSV(&near, &near, &flag);
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    line = meikyo_packet;
    SetLineG2(line);
    func_80046848(line, 1);
    z = RotTransPers(&far, (long *)&line->x0, &depth, &flag);
    if (z > 0) {
        line->r0 = line->g0 = line->b0 = 0;
        line->r1 = 0;
        line->g1 = line->b1 = 0x80;
        RotTransPers(&near, (long *)&line->x1, &depth, &flag);
        AddPrim(&D_801517C0->ot[z >> 2], line);
        meikyo_packet = line + 1;
    }
    if (D_80062D98)
        return;
    if (++p->frame == 10)
        p->kind = 0;
}

/* Draws and moves the pool. */
void meikyo_motes(void)
{
    MeikyoMote *p;
    short i;

    for (i = 0, p = meikyo_motes_pool; i < 300; i++, p++) {
        switch (p->kind) {
        case 1:
            meikyo_streak(p);
            break;
        case 2:
            meikyo_spark(p);
            break;
        }
    }
}

MeikyoMote *meikyo_new_mote(short kind)
{
    short i;

    for (i = 0; i < 300; i++) {
        if (!meikyo_motes_pool[i].kind) {
            meikyo_motes_pool[i].kind = kind;
            meikyo_motes_pool[i].frame = 0;
            return &meikyo_motes_pool[i];
        }
    }
    return 0;
}

/* A target's rings, 40 frames: streaks for 20, fewer each frame, two circles of sparks at 35. */
void meikyo_rings_task(void)
{
    MeikyoRing *t = (MeikyoRing *)&D_80162978[D_8015169C];
    MeikyoMote *p;
    MATRIX m, w;
    VECTOR scale;
    SVECTOR v, r;
    long flag;
    short i, j;

    RotMatrix(&meikyo_ring_rot, &m);
    scale.vx = scale.vy = scale.vz = t->scale * t->frame;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = 0;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    meikyo_ring_draw.shade = t->frame * 100;
    meikyo_ring_draw.model = meikyo_ring_model;
    meikyo_packet = battle_draw_part(&meikyo_ring_draw, D_801517C0->ot, 12, meikyo_packet);
    RotMatrix(&meikyo_ring_rot, &m);
    scale.vx = scale.vy = scale.vz = t->scale * t->frame;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = 0;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    meikyo_ring_draw.model = meikyo_ring2_model;
    meikyo_packet = battle_draw_part(&meikyo_ring_draw, D_801517C0->ot, 12, meikyo_packet);
    if (D_80062D98)
        return;
    if (t->frame < 20) {
        for (i = 0; i < (20 - t->frame) / 4 + 1; i++) {
            p = meikyo_new_mote(1);
            p->pos.vx = t->pos.vx;
            p->pos.vy = t->pos.vy;
            p->pos.vz = t->pos.vz;
            p->vel.vx = rand() % 4096;
            p->vel.vy = rand() % 4096;
            p->vel.vz = 0;
        }
    }
    if (t->frame == 35) {
        for (i = 0; i < 2; i++) {
            for (j = 0; j < 16; j++) {
                p = meikyo_new_mote(2);
                if (!p)
                    continue;
                p->pos.vx = t->pos.vx;
                p->pos.vy = t->pos.vy;
                p->pos.vz = t->pos.vz;
                v.vx = rsin(j << 8) * 200 >> 12;
                v.vy = 0;
                v.vz = rcos(j << 8) * 200 >> 12;
                r.vx = r.vy = 0;
                r.vz = i * 1024 - 0x200;
                RotMatrixZYX(&r, &m);
                m.t[0] = m.t[1] = m.t[2] = 0;
                SetRotMatrix(&m);
                SetTransMatrix(&m);
                RotTransSV(&v, &p->vel, &flag);
            }
        }
    }
    if (++t->frame == 40)
        t->state = -1;
}

/* The run, 110 frames: the pool every frame, the rings at 60, the hit at 100. */
void meikyo_main_task(void)
{
    MeikyoRing *t = (MeikyoRing *)&D_80162978[D_8015169C];
    MeikyoRing *n;
    MATRIX m; /* m and v unused: the game's frame has room for them */
    VECTOR v;
    short i;

    meikyo_motes();
    if (D_80062D98)
        return;
    if (t->frame == 60) {
        for (i = 0; i < 10; i++) {
            if (meikyo_targets >> i & 1) {
                n = (MeikyoRing *)&D_80162978[battle_task_start(meikyo_rings_task)];
                battle_bone_position(i, D_801518E4[i].bone[0], &n->pos);
                n->scale = D_801518E4[i].size / 2;
                if (n->scale > 800)
                    n->scale = 800;
            }
        }
        battle_play_effect_at_actor(0x130, -1, 0x40);
    }
    if (t->frame == 100) {
        for (i = 0; i < 10; i++)
            if (meikyo_targets >> i & 1)
                battle_queue_target_hit(i);
        battle_play_effect_at_actor(0x6C, -1, 0x40);
    }
    if (++t->frame == 110)
        t->state = -1;
}

void meikyo_begin(int targets, int attacker)
{
    short i;

    battle_task_start(meikyo_flip_task);
    meikyo_targets = targets;
    battle_queue_tim(meikyo_tim, 0, 0, 0);
    battle_task_start(meikyo_main_task);
    for (i = 0; i < 300; i++)
        meikyo_motes_pool[i].kind = 0;
}
