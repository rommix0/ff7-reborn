/* MAGIC/HAKOU.BIN: 0x801B0000-0x801B0010 read-only data (two local initialisers), its code to 0x801B1D24, then its
 * texture, models, flipbooks, draw records and offset table, and past the file its spark records and packet buffers.
 * A run of bolts, each from the last point hit (the first from the attacker's hit bone) to the next target: the
 * bolt flies 8 frames trailing sprites and throwing sparks, hits, and bursts on the target (a ring of sprites and 50
 * glowing sparks, or 100 fading streaks when D_80163A98 is set). The first entry starts the run at the first
 * target (sound 0x173, then 0x1B at the hit); the second sends the next bolts to the targets (sound 0x1A3), or ends
 * the run. Its tasks are mostly the battle's (D_801621F0). GCC 2.6.3, ASPSX 2.21, -G0, divides checked
 * (--expand-div). */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    void *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* libgpu's two-colour line. */
typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char r1, g1, b1, p1;
    short x1, y1;
} LINE_G2;

/* Every task here, the effect's and the battle's: a bolt (pos stepping by dir, aim its turn), a trail sprite (scale,
 * pos, dir its own way), a spark (state its cel), a burst (target and attacker), a flare (dir its turn). */
typedef struct {
    short state, frame;
    unsigned char target, attacker;
    short scale;
    SVECTOR pos;
    SVECTOR dir;
    MATRIX *aim;
} HakouTask;

/* A glowing spark (cel, scale) or a streak (state, frame), flying by vel. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
} HakouSpark;

/* The scratchpad as the burst lays it out. */
typedef struct {
    SVECTOR v;
    SVECTOR rot;
    MATRIX m;
} HakouScratch;
#define SCRATCH ((HakouScratch *)0x1F800000)

/* The scratchpad as the trail sprite lays it out. */
typedef struct {
    MATRIX look;
    MATRIX m;
    int pad40[12];
    VECTOR scale;
    SVECTOR off;
} HakouTrailScratch;
#define TRAIL ((HakouTrailScratch *)0x1F800000)

#define SCRATCH_MATRIX ((MATRIX *)0x1F800000)

/* The GTE steps of the streak, one asm statement per register move as the game's code has them (alex.c's). */
#ifdef NATIVE
unsigned int gte_read_ctrl(int reg);
#define gte_ldv3(r0, r1, r2)                                                                                           \
    (gte_write(0, ((unsigned int *)(r0))[0]), gte_write(1, ((unsigned int *)(r0))[1]),                                 \
     gte_write(2, ((unsigned int *)(r1))[0]), gte_write(3, ((unsigned int *)(r1))[1]),                                 \
     gte_write(4, ((unsigned int *)(r2))[0]), gte_write(5, ((unsigned int *)(r2))[1]))
#define gte_rtpt() gte_cmd(0x280030)
#define gte_avsz3() gte_cmd(0x158002D)
#define gte_stflg(p) (*(long *)(p) = gte_read_ctrl(31))
#define gte_stotz(p) (*(long *)(p) = gte_read(7))
#define gte_stdp(p) (*(long *)(p) = gte_read(8))
#define gte_stsxy3(r0, r1, r2)                                                                                         \
    (*(unsigned int *)(r0) = gte_read(12), *(unsigned int *)(r1) = gte_read(13), *(unsigned int *)(r2) = gte_read(14))
#else
#define gte_mv12(v) __asm__ volatile("move $12, %0" : : "r"(v) : "$12", "$15")
#define gte_mv13(v) __asm__ volatile("move $13, %0" : : "r"(v) : "$13")
#define gte_mv14(v) __asm__ volatile("move $14, %0" : : "r"(v) : "$14")
#define gte_ldv3(r0, r1, r2)                                                                                           \
    {                                                                                                                  \
        gte_mv12(r0);                                                                                                  \
        gte_mv13(r1);                                                                                                  \
        gte_mv14(r2);                                                                                                  \
        __asm__ volatile("lwc2 $0, 0($12)\nlwc2 $1, 4($12)\nlwc2 $2, 0($13)\nlwc2 $3, 4($13)\nlwc2 $4, 0($14)\n"       \
                         "lwc2 $5, 4($14)");                                                                           \
    }
#define gte_rtpt() __asm__ volatile("nop\nnop\n.word 0x4A280030")
#define gte_avsz3() __asm__ volatile("nop\nnop\n.word 0x4B58002D")
#define gte_stflg(p)                                                                                                   \
    {                                                                                                                  \
        gte_mv12(p);                                                                                                   \
        __asm__ volatile("cfc2 $13, $31\nnop\nsw $13, 0($12)" : : : "$13", "memory");                                  \
    }
#define gte_stotz(p)                                                                                                   \
    {                                                                                                                  \
        gte_mv12(p);                                                                                                   \
        __asm__ volatile("swc2 $7, 0($12)" : : : "memory");                                                            \
    }
#define gte_stdp(p)                                                                                                    \
    {                                                                                                                  \
        gte_mv12(p);                                                                                                   \
        __asm__ volatile("swc2 $8, 0($12)" : : : "memory");                                                            \
    }
#define gte_stsxy3(r0, r1, r2)                                                                                         \
    {                                                                                                                  \
        __asm__ volatile("move $12, %0" : : "r"(r0) : "$12", "$15", "memory");                                         \
        __asm__ volatile("move $13, %0" : : "r"(r1) : "$13", "memory");                                                \
        __asm__ volatile("move $14, %0" : : "r"(r2) : "$14", "memory");                                                \
        __asm__ volatile("swc2 $12, 0($12)\nswc2 $13, 0($13)\nswc2 $14, 0($14)" : : : "memory");                       \
    }
#endif

int rsin(int a);
int rcos(int a);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
MATRIX *MulMatrix2(MATRIX *m0, MATRIX *m1);
void SetLineG2(LINE_G2 *p);
void battle_square_matrix(MATRIX *m);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
MATRIX *battle_place_scaled(SVECTOR *pos, short scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
int battle_task60_start(void (*fn)(void));
int battle_pan_of(SVECTOR *v);
void func_8001C3C4(void);

extern short D_801590D4; /* the battle task running */
extern unsigned char D_80163A98; /* set when the actor isn't D_800FA9E8: the burst is streaks */

extern unsigned char hakou_texture[]; /* the texture */
extern struct {
    unsigned char pad[4];
    unsigned char frames;
} hakou_glow_book; /* the trail's and the flare's flipbook: its frames read as a byte */
extern int hakou_first_target; /* the first target */
extern HakouTask *hakou_flip; /* the flip task (never read) */
extern int hakou_over; /* set when the run is over */
extern unsigned char hakou_table[]; /* a table of offsets handed back to BATTLE.X */
extern BattleSpriteSet hakou_trail_sprites; /* the trail sprite */
extern BattleSpriteSet hakou_spark_sprites; /* a bolt's spark */
extern SVECTOR hakou_spark_rot; /* its turn */
extern BattleDraw hakou_bolt_draw; /* the bolt */
extern BattleSpriteSet hakou_ring_sprites; /* the ring's sprite */
extern BattleSpriteSet hakou_glow_sprites; /* a glowing spark */
extern BattleSpriteSet hakou_flare_sprites; /* the flare */
extern VECTOR hakou_flare_scale; /* its scale */
extern MATRIX *hakou_scratch; /* the scratchpad */
extern SVECTOR hakou_first_hit; /* past the file: the first target's hit bone */
extern SVECTOR hakou_next_hit; /* the next target's hit bone */
extern MATRIX hakou_aims[8]; /* the bolts' turns */
extern MATRIX *hakou_next_aim; /* the next free one */
extern int hakou_next_targets; /* the targets of the next bolts (never read) */
extern int hakou_first; /* set while the first bolt flies: it trails sparks and lasts longer */
extern HakouSpark hakou_sparks[100];
extern unsigned char hakou_packets[2][0x10000]; /* the packets of this frame and the last */
extern void *hakou_packet; /* the next free packet */
extern SVECTOR hakou_last_hit; /* the last point hit */

void hakou_begin(int targets, int attacker);
void hakou_begin_next(int targets, int n);

/* The entry for the first bolt; hands back the offset table, as beat.c's. */
void *hakou_start(int targets, int attacker)
{
    hakou_begin(targets, attacker);
    return hakou_table;
}

/* The entry for the next bolts. */
void *hakou_next(int targets, int n)
{
    hakou_begin_next(targets, n);
    return hakou_table;
}

/* A trail sprite: two glows either side of pos across its heading, 5 frames two at a time. */
void hakou_trail_task(void)
{
    SVECTOR left = { 0, 0, 0x200 };
    SVECTOR right = { 0, 0, -0x200 };
    HakouTask *t = (HakouTask *)&D_80162978[D_8015169C];
    SVECTOR *off = &TRAIL->off;

    TRAIL->scale.vx = TRAIL->scale.vy = TRAIL->scale.vz = t->scale;
    battle_look_matrix(&t->dir, &TRAIL->look);
    off->vy = 0;
    off->vx = TRAIL->look.m[2][0] >> 6;
    off->vz = TRAIL->look.m[2][2] >> 6;
    RotMatrixYXZ(&left, &TRAIL->m);
    MulMatrix2(&TRAIL->look, &TRAIL->m);
    TRAIL->m.t[0] = t->pos.vx + off->vz;
    TRAIL->m.t[1] = t->pos.vy;
    TRAIL->m.t[2] = t->pos.vz + off->vx;
    CompMatrix(&D_800FA63C.m, &TRAIL->m, &TRAIL->m);
    battle_square_matrix(&TRAIL->m);
    ScaleMatrix(&TRAIL->m, &TRAIL->scale);
    SetRotMatrix(&TRAIL->m);
    SetTransMatrix(&TRAIL->m);
    hakou_trail_sprites.frame = t->frame / 2;
    hakou_packet = battle_draw_sprite_set(&hakou_trail_sprites, D_801517C0->ot, 12, hakou_packet);
    RotMatrixYXZ(&right, &TRAIL->m);
    MulMatrix2(&TRAIL->look, &TRAIL->m);
    TRAIL->m.t[0] = t->pos.vx - off->vz;
    TRAIL->m.t[1] = t->pos.vy;
    TRAIL->m.t[2] = t->pos.vz - off->vx;
    CompMatrix(&D_800FA63C.m, &TRAIL->m, &TRAIL->m);
    battle_square_matrix(&TRAIL->m);
    ScaleMatrix(&TRAIL->m, &TRAIL->scale);
    SetRotMatrix(&TRAIL->m);
    SetTransMatrix(&TRAIL->m);
    hakou_packet = battle_draw_sprite_set(&hakou_trail_sprites, D_801517C0->ot, 12, hakou_packet);
    if (D_80062D98)
        return;
    t->frame += 2;
    if (t->frame >= 10)
        t->state = -1;
}

/* A bolt's spark, turned with the bolt, its cel in state, 5 frames. */
void hakou_spark_task(void)
{
    HakouTask *t = (HakouTask *)&D_801621F0[D_801590D4];

    RotMatrixYXZ(&hakou_spark_rot, SCRATCH_MATRIX);
    MulMatrix2(t->aim, SCRATCH_MATRIX);
    SCRATCH_MATRIX->t[0] = t->pos.vx;
    SCRATCH_MATRIX->t[1] = t->pos.vy;
    SCRATCH_MATRIX->t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, SCRATCH_MATRIX, SCRATCH_MATRIX);
    SetRotMatrix(SCRATCH_MATRIX);
    SetTransMatrix(SCRATCH_MATRIX);
    hakou_spark_sprites.frame = t->state;
    hakou_packet = battle_draw_sprite_set(&hakou_spark_sprites, D_801517C0->ot, 12, hakou_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= 5)
        t->state = -1;
}

void hakou_bolt_task(void);

/* A bolt: 8 frames on its way stepping by dir, trailing two sprites a frame and, the first bolt, 6 sparks; a later
 * bolt then holds 4 frames more, brightening. */
#ifdef NON_MATCHING
/* Two registers: the game keeps glow in s0 and frame - 8 in a temporary; this C puts frame - 8 straight in s0 (the
 * forms that keep the temporary swap glow and the scratchpad pointer instead). */
void hakou_bolt_task(void)
{
    HakouTask *t = (HakouTask *)&D_801621F0[D_801590D4];
    MATRIX *m = SCRATCH_MATRIX;
    HakouTask *p;
    SVECTOR unused[2];
    int glow, i;

    if (t->frame < 8)
        glow = 0;
    else if ((glow = t->frame - 8) < 4 && hakou_first <= 0)
        glow <<= 10;
    else {
        t->state = -1;
        return;
    }
    t->aim->t[0] = t->pos.vx;
    t->aim->t[1] = t->pos.vy;
    t->aim->t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, t->aim, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    SetFarColor(0, 0, 0);
    hakou_bolt_draw.shade = (glow >> 1) + 0x800;
    hakou_packet = battle_draw_part(&hakou_bolt_draw, D_801517C0->ot, 12, hakou_packet);
    if (D_80062D98)
        return;
    for (i = 0; i < 2; i++) {
        p = (HakouTask *)&D_80162978[battle_task_start(hakou_trail_task)];
        p->frame = i;
        p->pos.vx = t->pos.vx - t->dir.vx * i / 2;
        p->pos.vy = 0;
        p->pos.vz = t->pos.vz - t->dir.vz * i / 2;
        p->dir.vx = -t->dir.vx;
        p->dir.vy = 0;
        p->dir.vz = -t->dir.vz;
        p->scale = rand() % 2048 + 0x1000;
    }
    if (t->frame > 0 && hakou_first > 0) {
        for (i = 0; i < 6; i++) {
            int r, y;

            p = (HakouTask *)&D_801621F0[battle_task60_start(hakou_spark_task)];
            p->state = rand() % 3;
            r = rand() & 0xFFF;
            p->pos.vx = t->pos.vx - (t->dir.vx * r >> 12);
            p->pos.vz = t->pos.vz - (t->dir.vz * r >> 12);
            y = rand() % 600 - 300;
            p->pos.vy = t->pos.vy + y;
            p->frame = (y < 0 ? -y : y) / 60;
            p->aim = t->aim;
        }
    }
    t->frame++;
    t->pos.vx += t->dir.vx;
    t->pos.vy += t->dir.vy;
    t->pos.vz += t->dir.vz;
}
#else
INCLUDE_ASM("asm/magic/hakou/nonmatchings/hakou", hakou_bolt_task);
#endif

/* A streak: a line from pos back along vel (up to 3 steps), col fading to black, flying by vel for 10 frames. */
void hakou_draw_streak(HakouSpark *s, unsigned char *col)
{
    SVECTOR *tail = (SVECTOR *)0x1F800000;
    LINE_G2 *p;
    long dp, flag, otz;
    int i, n;

    tail->vx = s->pos.vx;
    tail->vy = s->pos.vy;
    tail->vz = s->pos.vz;
    p = hakou_packet;
    n = s->frame;
    if (n > 3)
        n = 3;
    for (i = 0; i < n; i++) {
        tail->vx -= s->vel.vx;
        tail->vy -= s->vel.vy;
        tail->vz -= s->vel.vz;
    }
    gte_ldv3(&s->pos, tail, tail);
    gte_rtpt();
    gte_stsxy3(&p->x0, &p->x1, &p->x1);
    gte_stdp(&dp);
    gte_stflg(&flag);
    gte_avsz3();
    gte_stotz(&otz);
    if (!(flag & 0x60000)) {
        SetLineG2(p);
        p->code |= 2;
        p->r0 = col[0];
        p->g0 = col[1];
        p->b0 = col[2];
        p->b1 = p->g1 = p->r1 = 0;
        AddPrim(&D_801517C0->ot[otz >> 2], p);
        hakou_packet = p + 1;
    }
    if (D_80062D98)
        return;
    if (++s->frame >= 10) {
        s->state = -1;
        return;
    }
    s->pos.vx += s->vel.vx;
    s->pos.vy += s->vel.vy;
    s->pos.vz += s->vel.vz;
}

/* The 100 streaks, fading over 10 frames. */
void hakou_streaks_task(void)
{
    HakouTask *t = (HakouTask *)&D_801621F0[D_801590D4];
    unsigned char col[4];
    int i;

    col[0] = col[1] = col[2] = -255 * t->frame / 10 + 255;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    for (i = 0; i < 100; i++)
        hakou_draw_streak(&hakou_sparks[i], col);
    if (D_80062D98)
        return;
    if (++t->frame >= 10)
        t->state = -1;
}

/* A ring sprite at pos, growing and fading over 8 frames. */
void hakou_ring_task(void)
{
    HakouTask *t = (HakouTask *)&D_801621F0[D_801590D4];
    int f, scale;

    f = t->frame;
    scale = f << 11;
    if (f < 0)
        hakou_ring_sprites.r = hakou_ring_sprites.g = hakou_ring_sprites.b = 0x80;
    else if (f < 8)
        hakou_ring_sprites.r = hakou_ring_sprites.g = hakou_ring_sprites.b = -(f * 128) / 8 + 0x80;
    else {
        t->state = -1;
        return;
    }
    battle_place_scaled(&t->pos, scale, 0);
    hakou_packet = battle_draw_sprite_set(&hakou_ring_sprites, D_801517C0->ot, 12, hakou_packet);
    if (D_80062D98)
        return;
    t->frame++;
}

/* Starts a ring every other frame for 6 frames. */
void hakou_rings_task(void)
{
    HakouTask *t = (HakouTask *)&D_801621F0[D_801590D4];

    if (D_80062D98)
        return;
    if (!(t->frame & 1))
        ((HakouTask *)&D_801621F0[battle_task60_start(hakou_ring_task)])->pos = t->pos;
    if (++t->frame >= 6)
        t->state = -1;
}

/* A glowing spark: its cel and scale, col; flies by vel, slowing by a quarter. */
void hakou_draw_glow(HakouSpark *s, unsigned char *col)
{
    hakou_glow_sprites.frame = s->state;
    hakou_glow_sprites.r = col[0];
    hakou_glow_sprites.g = col[1];
    hakou_glow_sprites.b = col[2];
    battle_place_scaled(&s->pos, s->frame, 0);
    hakou_packet = battle_draw_sprite_set(&hakou_glow_sprites, D_801517C0->ot, 12, hakou_packet);
    if (D_80062D98)
        return;
    s->pos.vx += s->vel.vx;
    s->pos.vy += s->vel.vy;
    s->pos.vz += s->vel.vz;
    s->vel.vx -= s->vel.vx >> 2;
    s->vel.vy -= s->vel.vy >> 2;
    s->vel.vz -= s->vel.vz >> 2;
}

/* The 50 glowing sparks, fading over 15 frames. */
void hakou_glows_task(void)
{
    HakouTask *t = (HakouTask *)&D_801621F0[D_801590D4];
    unsigned char col[4];
    int i;

    col[0] = col[1] = col[2] = -(t->frame * 128) / 15 + 0x80;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    for (i = 0; i < 50; i++)
        hakou_draw_glow(&hakou_sparks[i], col);
    if (D_80062D98)
        return;
    if (++t->frame >= 15)
        t->state = -1;
}

/* A flare standing on the ground, turned by dir, through its flipbook. */
void hakou_flare_task(void)
{
    HakouTask *t = (HakouTask *)&D_801621F0[D_801590D4];

    RotMatrixYXZ(&t->dir, hakou_scratch);
    hakou_scratch->t[0] = t->pos.vx;
    hakou_scratch->t[1] = t->pos.vy;
    hakou_scratch->t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, hakou_scratch, hakou_scratch);
    battle_square_matrix(hakou_scratch);
    ScaleMatrix(hakou_scratch, &hakou_flare_scale);
    SetRotMatrix(hakou_scratch);
    SetTransMatrix(hakou_scratch);
    hakou_flare_sprites.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&hakou_flare_sprites, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= hakou_glow_book.frames)
        t->state = -1;
}

/* Four flares a frame in a turning ring round pos, 25 frames; nothing starts it. */
void hakou_flare_ring_task(void)
{
    HakouTask *t = (HakouTask *)&D_801621F0[D_801590D4];
    HakouTask *p;
    int i, a;

    if (D_80062D98)
        return;
    for (i = 0; i < 4; i++) {
        p = (HakouTask *)&D_801621F0[battle_task60_start(hakou_flare_task)];
        a = t->dir.vy + (i << 10);
        p->pos.vx = t->pos.vx + (rcos(a) * 200 >> 12);
        p->pos.vy = 0;
        p->pos.vz = t->pos.vz - (rsin(a) * 200 >> 12);
        p->dir.vx = 0;
        p->dir.vy = a;
        p->dir.vz = 0x200;
    }
    if (++t->frame >= 25) {
        t->state = -1;
        return;
    }
    t->dir.vy += 0x147;
}

/* The first bolt, from the attacker's hit bone to the first target's: the burst and the hit on frame 8. */
void hakou_first_bolt_task(void)
{
    SVECTOR *rot = &SCRATCH->rot;
    MATRIX *m = &SCRATCH->m;
    HakouTask *t = (HakouTask *)&D_801621F0[D_801590D4];
    SVECTOR *v = &SCRATCH->v;
    HakouTask *p;
    HakouSpark *s;
    SVECTOR unused, back;
    int i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        p = (HakouTask *)&D_801621F0[battle_task60_start(hakou_bolt_task)];
        battle_bone_position(t->attacker, D_801518E4[t->attacker].bone[0], &p->pos);
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &hakou_first_hit);
        hakou_last_hit = hakou_first_hit;
        p->dir.vx = (hakou_first_hit.vx - p->pos.vx) / 8;
        p->dir.vy = (hakou_first_hit.vy - p->pos.vy) / 8;
        p->dir.vz = (hakou_first_hit.vz - p->pos.vz) / 8;
        back.vx = -p->dir.vx;
        back.vy = -p->dir.vy;
        back.vz = -p->dir.vz;
        battle_look_matrix(&back, hakou_next_aim);
        p->aim = hakou_next_aim++;
    }
    if (t->frame == 8) {
        if (!D_80163A98) {
            for (i = 0; i < 50; i++) {
                s = &hakou_sparks[i];
                s->state = (rand() & 1) + 1;
                s->frame = rand() % 4096 + 0x2000;
                s->pos = hakou_first_hit;
                v->vx = 0;
                v->vy = 0;
                v->vz = rand() % 600 + 200;
                rot->vx = rand() % 2304 - 128;
                rot->vy = rand() & 0xFFF;
                rot->vz = 0;
                RotMatrixYXZ(rot, m);
                ApplyMatrixSV(m, v, &s->vel);
            }
            battle_task60_start(hakou_glows_task);
            p = (HakouTask *)&D_801621F0[battle_task60_start(hakou_rings_task)];
            battle_bone_position(t->target, D_801518E4[t->target].bone[0], &p->pos);
        } else {
            for (i = 0; i < 100; i++) {
                s = &hakou_sparks[i];
                s->pos = hakou_first_hit;
                s->state = 0;
                s->frame = 0;
                v->vx = 0;
                v->vy = 0;
                v->vz = rand() % 600 + 200;
                rot->vx = rand() % 2304 - 128;
                rot->vy = rand() & 0xFFF;
                rot->vz = 0;
                RotMatrixYXZ(rot, m);
                ApplyMatrixSV(m, v, &s->vel);
            }
            battle_task60_start(hakou_streaks_task);
            battle_bone_position(t->target, D_801518E4[t->target].bone[0], v);
            ((HakouTask *)&D_801621F0[battle_task60_start(hakou_rings_task)])->pos = *v;
        }
    }
    if (t->frame == 8) {
        battle_queue_target_hit(t->target);
        battle_sound(0x20, battle_pan_of(&D_801518E4[t->target].node.pos), 0x1B);
    }
    if (t->frame == 20)
        t->state = -1;
    t->frame++;
}

/* A next bolt, from the last point hit to its target: the hit on frame 8; the run is over at 20. */
void hakou_next_bolt_task(void)
{
    HakouTask *t = (HakouTask *)&D_801621F0[D_801590D4];
    HakouTask *p;
    SVECTOR unused, back;

    if (D_80062D98)
        return;
    if (!t->frame) {
        p = (HakouTask *)&D_801621F0[battle_task60_start(hakou_bolt_task)];
        p->pos = hakou_last_hit;
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &hakou_next_hit);
        p->dir.vx = (hakou_next_hit.vx - p->pos.vx) / 8;
        p->dir.vy = (hakou_next_hit.vy - p->pos.vy) / 8;
        p->dir.vz = (hakou_next_hit.vz - p->pos.vz) / 8;
        back.vx = -p->dir.vx;
        back.vy = -p->dir.vy;
        back.vz = -p->dir.vz;
        battle_look_matrix(&back, hakou_next_aim);
        p->aim = hakou_next_aim++;
    }
    if (t->frame == 8)
        battle_queue_target_hit(t->target);
    if (t->frame == 20) {
        hakou_over = 1;
        t->state = -1;
    }
    t->frame++;
}

/* Waits 30 frames, then starts the first bolt. */
void hakou_wait_task(void)
{
    HakouTask *t = (HakouTask *)&D_801621F0[D_801590D4];
    HakouTask *p;

    if (D_80062D98)
        return;
    if (++t->frame == 30) {
        p = (HakouTask *)&D_801621F0[battle_task60_start(hakou_first_bolt_task)];
        p->target = t->target;
        p->attacker = t->attacker;
        t->state = -1;
        battle_sound(0x20, battle_pan_of(&D_801518E4[t->attacker].node.pos), 0x173);
    }
}

/* A next target: a bolt from the first target's hit point. */
void hakou_next_target(int target, int arg)
{
    HakouTask *p = (HakouTask *)&D_801621F0[battle_task60_start(hakou_next_bolt_task)];

    p->target = target;
    p->attacker = hakou_first_target;
}

/* Swaps the packet buffers each frame; ends once the run is over and no effect task runs. */
void hakou_flip_task(void)
{
    HakouTask *t = (HakouTask *)&D_801621F0[D_801590D4];

    hakou_packet = hakou_packets[t->frame];
    t->frame ^= 1;
    if (hakou_over == 1 && !D_80162080)
        t->state = -1;
}

void hakou_begin(int targets, int attacker)
{
    HakouTask *p;
    int i;

    battle_queue_tim(hakou_texture, 0, 0, 0);
    hakou_flip = (HakouTask *)&D_801621F0[battle_task60_start(hakou_flip_task)];
    hakou_over = 0;
    hakou_first = 1;
    for (i = 0; i < 10; i++)
        if (targets >> i & 1)
            break;
    hakou_first_target = i;
    p = (HakouTask *)&D_801621F0[battle_task60_start(hakou_wait_task)];
    p->target = i;
    p->attacker = attacker;
    hakou_next_aim = hakou_aims;
}

/* If target n is in targets the run is over; else bolts go from the first target's hit point to each target. */
void hakou_begin_next(int targets, int n)
{
    if (targets >> n & 1) {
        hakou_over = 1;
        return;
    }
    hakou_first = 0;
    hakou_next_aim = hakou_aims;
    hakou_next_targets = targets;
    battle_each_target(targets, hakou_first_target, 0, hakou_next_target);
    battle_sound(0x20, battle_pan_of(&D_801518E4[hakou_first_target].node.pos), 0x1A3);
    func_8001C3C4();
}
