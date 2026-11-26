/* MAGIC/GOBLINP.BIN, Goblin Punch: 0x801B0000-0x801B0F38, then its texture, sprites and the two packet buffers, then
 * a ring of 222 streaks. On the first target: for frames 1-7 flashes pop up at random around it, the screen fading
 * out and in with them; at 8-10 the screen flashes and bursts of 18 streaks fly out from it, each streak a shaded line
 * drawn for 8 frames; at 9 a spark and the hit. Sound 0x9E. Needs MASPSXFLAGS=--expand-div (its divides by the
 * target's size carry break checks). */

#include "magic.h"

typedef struct {
    unsigned char r, g, b, cd;
} CVECTOR;

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* libgpu's gouraud line. */
typedef struct {
    unsigned int tag;
    CVECTOR c0;
    short x0, y0;
    CVECTOR c1;
    short x1, y1;
} LINE_G2;

/* Every task of the file sees its slot this way. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short size;     /* a flash's or the spark's scale; the director's spread around the target */
    short spread;   /* twice size */
    short rise;     /* the director's: above pos, and */
    short height;   /* the spread up from there */
    short reach;    /* a streak's length */
    short speed;    /* and speed */
    short first;    /* the first streak a burst draws; the frame a flash was made */
    short pad1A[3];
} GoblinpTask;
#define TASK(i) ((GoblinpTask *)&D_80162978[i])

/* A streak: from pos to pos + d, moving by v a frame. */
typedef struct {
    SVECTOR pos;
    SVECTOR d;
    SVECTOR v;
} GoblinpStreak;

/* The scratchpad as the streaks use it. */
typedef struct {
    long pad0;
    long p;
    long otz;
    long flag;
    CVECTOR c0, c1; /* the line's colours */
    CVECTOR f0, f1; /* and fogged */
    SVECTOR end;
} GoblinpScratch;
#define SCRATCH ((GoblinpScratch *)0x1F800000)

void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_fade_in(int n);
void battle_fade_out(int n);
int rand(void);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
void DpqColor(CVECTOR *v0, long p, CVECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);

extern unsigned char goblinp_texture[]; /* the texture */
extern BattleSpriteSet goblinp_flash; /* a flash */
extern BattleSpriteSet goblinp_spark; /* the spark */
extern unsigned char goblinp_packets0[0xC000], goblinp_packets1[0xC000]; /* the packets of the two frames */
extern void *goblinp_packet; /* the next free packet */
extern int *goblinp_flip; /* the flip task's record: ended by a word store */
extern int goblinp_target; /* the target */
extern int goblinp_next_streak; /* the next streak */
extern GoblinpStreak goblinp_streaks[222];

void goblinp_begin(int targets, int attacker);

/* Picks the frame's packet buffer; ends when it's the last task running. */
void goblinp_flip_task(void)
{
    goblinp_packet = !D_800F8368 ? goblinp_packets0 : goblinp_packets1;
    if (D_80162080 < 2)
        *goblinp_flip = -1;
}

void goblinp_start(int targets, int attacker)
{
    goblinp_begin(targets, attacker);
}

/* A flash for two frames, half size on the second; made on frames 2 and 5 it fades the screen out and back in. */
void goblinp_flash_task(void)
{
    GoblinpTask *t = TASK(D_8015169C);
    short scale;

    if (t->frame)
        scale = t->size >> 1;
    else
        scale = t->size;
    battle_place_scaled(&t->pos, scale, 0);
    goblinp_packet = battle_draw_sprite_set(&goblinp_flash, D_801517C0->ot, 12, goblinp_packet);
    if (t->frame > 0)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->first == 2 || t->first == 5) {
        if (t->frame)
            battle_fade_out(1);
        else
            battle_fade_in(1);
    }
    t->frame++;
}

void goblinp_streaks_task(void);

/* Draws 18 streaks from first as fogged lines, moving them, 8 frames. */
#ifdef NON_MATCHING
/* Order only: the game sets up the camera pointer before the scratchpad pointers, this C after; a handful of
 * declaration orders tried. */
void goblinp_streaks_task(void)
{
    GoblinpScratch *scr = SCRATCH;
    GoblinpTask *t = TASK(D_8015169C);
    VECTOR unused; /* takes 16 bytes of the game's frame */
    int i;
    long *proj = &SCRATCH->p;
    long *flag = &SCRATCH->flag;
    LINE_G2 *p;
    int k;
    long fog;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    fog = t->frame << 9;
    p = goblinp_packet;
    SetFarColor(0, 0, 0);
    *(unsigned int *)&SCRATCH->c0 = 0x1C1450;
    *(unsigned int *)&SCRATCH->c1 = 0x6050F0;
    DpqColor(&SCRATCH->c0, fog, &SCRATCH->f0);
    DpqColor(&SCRATCH->c1, fog, &SCRATCH->f1);
    SCRATCH->f0.cd = 0x52;
    k = t->first;
    for (i = 0; i < 18; i++) {
        scr->end.vx = goblinp_streaks[k].pos.vx + goblinp_streaks[k].d.vx;
        scr->end.vy = goblinp_streaks[k].pos.vy + goblinp_streaks[k].d.vy;
        scr->end.vz = goblinp_streaks[k].pos.vz + goblinp_streaks[k].d.vz;
        scr->otz = RotTransPers(&goblinp_streaks[k].pos, (long *)&p->x0, proj, flag);
        RotTransPers(&scr->end, (long *)&p->x1, proj, flag);
        setlen(p, 4);
        *(unsigned int *)&p->c0 = *(unsigned int *)&scr->f0;
        *(unsigned int *)&p->c1 = *(unsigned int *)&scr->f1;
        addPrim(&D_801517C0->ot[scr->otz >> 2], p);
        if (!D_80062D98) {
            goblinp_streaks[k].pos.vx += goblinp_streaks[k].v.vx;
            goblinp_streaks[k].pos.vy += goblinp_streaks[k].v.vy;
            goblinp_streaks[k].pos.vz += goblinp_streaks[k].v.vz;
        }
        if (++k >= 222)
            k = 0;
        p++;
    }
    goblinp_packet = p;
    if (t->frame >= 8)
        t->state = -1;
    if (D_80062D98)
        return;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/goblinp/nonmatchings/goblinp", goblinp_streaks_task);
#endif

/* The spark at the target, 11 frames of its flipbook. */
void goblinp_spark_task(void)
{
    GoblinpTask *t = TASK(D_8015169C);

    goblinp_spark.frame = t->frame;
    battle_place_scaled(&t->pos, t->size, -(t->size >> 2));
    goblinp_packet = battle_draw_sprite_set(&goblinp_spark, D_801517C0->ot, 12, goblinp_packet);
    if (t->frame >= 11)
        t->state = -1;
    if (D_80062D98)
        return;
    t->frame++;
}

/* The effect's run, 25 frames. */
void goblinp_main_task(void)
{
    GoblinpTask *t;
    GoblinpTask *n;
    VECTOR v;
    VECTOR o; /* the burst's lean */
    int i, k, sum, len;

    if (D_80062D98)
        return;
    t = TASK(D_8015169C);
    if (t->frame >= 1 && t->frame < 8) {
        n = TASK(battle_task_start(goblinp_flash_task));
        n->pos.vx = t->pos.vx + rand() % t->spread - t->size;
        n->pos.vy = t->pos.vy - rand() % t->height + t->rise;
        n->pos.vz = t->pos.vz + rand() % t->spread - t->size;
        i = (t->size << 12) / 400;
        k = rand() % 4096 + 0x800;
        n->size = i * k >> 12;
        n->first = t->frame;
    }
    if (t->frame >= 8 && t->frame < 11) {
        if (t->frame == 9)
            battle_fade_in(1);
        if (t->frame == 10)
            battle_fade_out(4);
        k = goblinp_next_streak;
        TASK(battle_task_start(goblinp_streaks_task))->first = k;
        o.vx = rand() % t->spread - t->size;
        o.vy = rand() % t->spread - t->size;
        o.vz = rand() % t->spread - t->size;
        for (i = 0; i < 18; i++) {
            goblinp_streaks[k].pos = t->pos;
            v.vx = rand() % t->spread - t->size + o.vx;
            v.vy = rand() % t->spread - t->size + o.vy;
            v.vz = rand() % t->spread - t->size + o.vz;
            VectorNormal(&v, &v);
            sum = v.vx + v.vy + v.vz;
            len = t->reach + (sum & 0x1F);
            goblinp_streaks[k].d.vx = len * v.vx >> 12;
            goblinp_streaks[k].d.vy = len * v.vy >> 12;
            goblinp_streaks[k].d.vz = len * v.vz >> 12;
            len = sum < 0 ? t->speed >> 1 : 0;
            len += t->speed + (sum & 0xF) + (v.vx & 0xF);
            goblinp_streaks[k].v.vx = len * v.vx >> 12;
            goblinp_streaks[k].v.vy = len * v.vy >> 12;
            goblinp_streaks[k].v.vz = len * v.vz >> 12;
            /* the game's own mix-up: a streak starts off by these, not by its own step */
            goblinp_streaks[k].pos.vx += goblinp_streaks[k].d.vy;
            goblinp_streaks[k].pos.vy += goblinp_streaks[k].v.vz;
            goblinp_streaks[k].pos.vz += goblinp_streaks[k].d.vx;
            if (++k >= 222)
                k = 0;
        }
        goblinp_next_streak = k;
    }
    if (t->frame == 9) {
        n = TASK(battle_task_start(goblinp_spark_task));
        n->pos = t->pos;
        n->size = (t->size << 12) / 350;
        if (t->frame == 9)
            battle_queue_target_hit(goblinp_target);
    }
    if (t->frame >= 24)
        t->state = -1;
    t->frame++;
}

void goblinp_aim_task(void);

/* Starts the run at the target's hit bone, sized by the target; runs once. */
#ifdef NON_MATCHING
/* Order only: the game loads the task array's address after the ended slot's, this C before (brizag2_begin_task
 * has the same); seven forms tried. */
void goblinp_aim_task(void)
{
    GoblinpTask *n;
    int size;

    D_80162978[D_8015169C].t.state = -1;
    n = (GoblinpTask *)D_80162978;
    n += battle_task_start(goblinp_main_task);
    battle_bone_position(goblinp_target, D_801518E4[goblinp_target].bone[0], &n->pos);
    size = D_801518E4[goblinp_target].size + 0xE0;
    if (size > 0x4F2)
        size = 0x4F2;
    n->size = size;
    n->spread = size * 2;
    n->rise = -(n->pos.vy >> 1);
    n->height = n->rise * 3;
    n->reach = size / 10 + 0x8C;
    n->speed = size / 8 + 0x37;
}
#else
INCLUDE_ASM("asm/magic/goblinp/nonmatchings/goblinp", goblinp_aim_task);
#endif

void goblinp_begin(int targets, int attacker)
{
    int i, n;

    goblinp_flip = (int *)&D_80162978[battle_task_start(goblinp_flip_task)];
    battle_queue_tim(goblinp_texture, 0, 0, 0);
    for (i = 0, n = 0; i < 10; i++) {
        if (targets >> i & 1) {
            if (++n == 1)
                goblinp_target = i;
        }
    }
    battle_task_start(goblinp_aim_task);
    goblinp_next_streak = 0;
    battle_sound(0x20, battle_pan_of_targets(targets), 0x9E);
}
