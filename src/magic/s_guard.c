/* MAGIC/S_GUARD.BIN: 0x801B0000-0x801B0BFC, then its texture, a model file, two sprite sets, then the spark pool and
 * the packet buffers. On each target the fog turns orange; from frame 25 to 49, every 5 frames, a pair of trails
 * spiral up around it (each leaving a sprite a frame in a 150-sprite pool that fade as they shrink); at frame 70 20 orbs
 * burst out of it, the hit is queued and the fog eases back. Sound 0x7D panned to the targets at frame 32. The entry
 * hands BATTLE.X the model file. GCC 2.6.3, ASPSX 2.21 with --expand-div (its divide by a variable checks), -G0. */

#include "magic.h"

/* The sprite sets battle_draw_sprite_set draws (battle_scene.c's), the grey set byte by byte. */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* A file as loaded, LZS sections (BATTLE.X's). */
typedef struct {
    int count;
    int offsets[0];
} BattleSections;

/* A sprite of the pool: shows while life is above 0, its grey and size going with life. */
typedef struct {
    short life, pad2;
    SVECTOR pos;
    short size, rz;
} SguardSpark;

/* A target's task: state holds the target. */
typedef struct {
    short target, frame;
    SVECTOR pos;
} SguardTarget;

/* A trail (state: which way it winds; radius shrinking, rising by rise) or an orb (state: frames to wait, flying by vel). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short radius, angle, rise;
    short size, rz;
} SguardTask;

int rand(void);
int rsin(int a);
int rcos(int a);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
void battle_queue_tim(void *tim, short page, short x, short y);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
MATRIX *battle_place_under_camera(SVECTOR *pos, int dist, MATRIX *m);
void battle_ease_start(int to, int n);

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the fog's colour */

extern unsigned char s_guard_tim[]; /* the texture (a TIM) */
extern BattleSections s_guard_model; /* the model file */
extern BattleSpriteSet s_guard_spark_set; /* a spark */
extern BattleSpriteSet s_guard_orb_set; /* an orb */
extern SguardSpark s_guard_sparks[150]; /* the spark pool */
extern unsigned char s_guard_packets[2][0x10000]; /* the packets of this frame and the last */
extern POLY_FT4 *s_guard_packet; /* the next free packet */
extern int s_guard_targets; /* the targets */

void s_guard_begin(int targets, int attacker);

BattleSections *s_guard_start(int targets, int attacker)
{
    s_guard_begin(targets, attacker);
    return &s_guard_model;
}

/* Draws the pool's live sparks, each fading 2 a frame; ends when none is left and only it and the flip task run. */
void s_guard_sparks_task(void)
{
    BattleTask *t = &D_80162978[D_8015169C];
    MATRIX *m = (MATRIX *)0x1F800000;
    long *flag = (long *)0x1F800020;
    SVECTOR *rot = (SVECTOR *)0x1F800024;
    VECTOR *scale = (VECTOR *)0x1F80002C;
    SguardSpark *p = s_guard_sparks;
    int i, n = 0;
    int grey;

    rot->vx = rot->vy = 0;
    for (i = 0; i < 150; i++, p++) {
        if (p->life <= 0)
            continue;
        SetRotMatrix(&D_800FA63C.m);
        SetTransMatrix(&D_800FA63C.m);
        RotTrans(&p->pos, (VECTOR *)m->t, flag);
        rot->vz = p->rz;
        RotMatrixYXZ(rot, m);
        scale->vx = scale->vy = scale->vz = (p->size << 9) * p->life >> 12;
        ScaleMatrix(m, scale);
        SetRotMatrix(m);
        SetTransMatrix(m);
        grey = p->life << 4;
        s_guard_spark_set.r = s_guard_spark_set.g = s_guard_spark_set.b = grey;
        s_guard_packet = battle_draw_sprite_set(&s_guard_spark_set, D_801517C0->ot, 12, s_guard_packet);
        n++;
        p->life -= 2;
    }
    if (!n && D_80162080 < 3)
        t->t.state = -1;
}

/* Empties the pool. */
void s_guard_sparks_clear(void)
{
    int i;

    for (i = 149 * sizeof(SguardSpark); i >= 0; i -= sizeof(SguardSpark))
        ((SguardSpark *)((char *)s_guard_sparks + i))->life = 0;
}

/* The first free spark, or none. */
SguardSpark *s_guard_spark_alloc(void)
{
    int i;

    for (i = 0; i < 150; i++) {
        if (s_guard_sparks[i].life <= 0)
            return &s_guard_sparks[i];
    }
    FALL_OFF; /* none free: the game's $v0 holds 0 here */
}

/* A pair of trails winding up around the target, one way or the other, closing in: a spark each a frame, 20 frames. */
void s_guard_trail_task(void)
{
    SguardTask *t = (SguardTask *)&D_80162978[D_8015169C];
    SguardSpark *p;
    int i, a, step;

    if (D_80062D98)
        return;
    for (i = 0; i < 2; i++) {
        a = t->angle;
        if (!t->state)
            a = -a;
        p = s_guard_spark_alloc();
        p->life = i + 7;
        p->pos.vx = t->pos.vx + (t->radius * rsin(a) >> 12);
        p->pos.vy = t->pos.vy;
        p->pos.vz = t->pos.vz + (t->radius * rcos(a) >> 12);
        p->size = t->size;
        p->rz = t->rz;
        if (t->radius > 500)
            t->radius = t->radius * 13 >> 4;
        step = 0x21555 / t->radius;
        t->pos.vy += t->rise;
        t->angle += step;
        if (t->rise >= 31)
            t->rise = t->rise * 7 >> 3;
        t->rz += 0x100;
    }
    if (++t->frame >= 20)
        t->state = -1;
}

/* An orb: waits state frames, then flies out slowing and fades over 5 frames. */
void s_guard_orb_task(void)
{
    SguardTask *t = (SguardTask *)&D_80162978[D_8015169C];
    SVECTOR *rot = (SVECTOR *)0x1F800000;
    MATRIX *m = (MATRIX *)0x1F800008;
    VECTOR *scale = (VECTOR *)0x1F800028;
    int d;

    if ((d = t->frame) < t->state)
        *(unsigned int *)&s_guard_orb_set.r = 0x2E808080;
    else if ((d -= t->state) < 5)
        s_guard_orb_set.r = s_guard_orb_set.g = s_guard_orb_set.b = d * -0x80 / 5 + 0x80;
    else {
        t->state = -1;
        return;
    }
    battle_place_under_camera(&t->pos, 0, m);
    rot->vx = rot->vy = 0;
    rot->vz = t->rz;
    RotMatrixYXZ(rot, m);
    scale->vx = scale->vy = scale->vz = t->size;
    ScaleMatrix(m, scale);
    SetRotMatrix(m);
    SetTransMatrix(m);
    s_guard_packet = battle_draw_sprite_set(&s_guard_orb_set, D_801517C0->ot, 12, s_guard_packet);
    if (!D_80062D98) {
        t->frame++;
        t->pos.vx += t->vel.vx;
        t->pos.vy += t->vel.vy;
        t->pos.vz += t->vel.vz;
        t->vel.vx = t->vel.vx * 7 >> 3;
        t->vel.vy = t->vel.vy * 7 >> 3;
        t->vel.vz = t->vel.vz * 7 >> 3;
    }
    t->rz += 0x100;
}

/* The target's timeline: the fog orange at 0, the trails from 25 to 49 every 5 frames, the orbs and the hit at 70. */
void s_guard_target_task(void)
{
    SguardTarget *t = (SguardTarget *)&D_80162978[D_8015169C];
    SguardTask *c;
    SVECTOR *v;
    MATRIX *m;
    int i;

    if (D_80062D98)
        return;
    m = (MATRIX *)0x1F800008;
    v = (SVECTOR *)0x1F800000;
    if (!t->frame) {
        D_800F5B70 = 0x80;
        D_800F5B71 = 0x60;
        D_800F5B72 = 0;
        battle_ease_start(0x800, 10);
    }
    if (t->frame >= 25 && t->frame < 50 && (t->frame - 25) % 5 == 0) {
        c = (SguardTask *)&D_80162978[battle_task_start(s_guard_trail_task)];
        c->pos.vx = t->pos.vx;
        c->pos.vy = -(rand() % 1000 + 4500);
        c->pos.vz = t->pos.vz;
        c->radius = 5000;
        c->angle = (((t->frame - 25) / 5) << 12) / 5;
        c->rise = 0x226;
        c->size = rand() % 4096 + 0x800;
        c->state = rand() & 1;
        c->rz = rand() & 0xFFF;
    }
    if (t->frame == 70) {
        for (i = 0; i < 20; i++) {
            c = (SguardTask *)&D_80162978[battle_task_start(s_guard_orb_task)];
            c->state = rand() % 5 + 5;
            c->size = rand() % 4096 + 0x800;
            v->vx = rand() % 2048 - 0x400;
            v->vy = rand() & 0xFFF;
            v->vz = 0;
            RotMatrixYXZ(v, m);
            v->vx = 0;
            v->vy = -(rand() % 200 + 300);
            v->vz = 0;
            ApplyMatrixSV(m, v, &c->vel);
            c->pos = t->pos;
            c->rz = rand() & 0xFFF;
        }
    }
    if (t->frame == 70)
        battle_queue_target_hit(t->target);
    if (t->frame == 70) {
        battle_ease_start(0, 10);
        t->target = -1;
    }
    t->frame++;
}

/* Sound 0x7D at frame 32. */
void s_guard_sound_task(void)
{
    SguardTarget *t = (SguardTarget *)&D_80162978[D_8015169C];

    if (D_80062D98)
        return;
    if (t->frame == 32) {
        battle_sound(0x20, battle_pan_of_targets(s_guard_targets), 0x7D);
        t->target = -1;
    }
    t->frame++;
}

void s_guard_target(int target, int attacker)
{
    SguardTarget *t = (SguardTarget *)&D_80162978[battle_task_start(s_guard_target_task)];

    t->target = target;
    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void s_guard_flip_task(void)
{
    SguardTarget *t = (SguardTarget *)&D_80162978[D_8015169C];

    s_guard_packet = (POLY_FT4 *)s_guard_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->target = -1;
}

void s_guard_begin(int targets, int attacker)
{
    battle_queue_tim(s_guard_tim, 0, 0, 0);
    battle_task_start(s_guard_flip_task);
    s_guard_sparks_clear();
    battle_task_start(s_guard_sparks_task);
    s_guard_targets = targets;
    battle_each_target(targets, attacker, 0, s_guard_target);
    battle_task_start(s_guard_sound_task);
}
