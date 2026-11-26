/* MAGIC/KONA.BIN: a stream of powder sprites spirals from the attacker to each target, a burst of smoke puffs rises
 * from the target and it is hit at frame 70; the screen flashes purple meanwhile. The stream is a pool of 150 streaks
 * of its own (not BATTLE.X's tasks). Sound 0x11E at the attacker, 0x19B at each target. Needs MASPSXFLAGS=--expand-div. */

#include "magic.h"

typedef struct {
    unsigned char *data;
    unsigned int rgbc;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

/* Every task of this file, and a streak of the pool. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR to;     /* a target's: its hit bone; a streak's: its step */
    short angle;    /* a streak's: its turn about pos; the stream's: its heading */
    short radius;   /* a streak's: its distance from pos */
    short scale;    /* the stream's: its length */
    short kind;     /* a puff's: which sprite; a streak's: its frame */
    short target;
    short pad1E;
} KonaTask;
#define TASK(i) ((KonaTask *)&D_80162978[i])

void *battle_flash_view(int r, int g, int b); /* battle_scene.c says unsigned char: this file passes shorts unmasked */
void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_play_effect_at_actor(int id, int actor, int pan); /* the file's own prototype: no narrowing */
int rsin(int a);
int rcos(int a);
int ratan2(int y, int x);
int SquareRoot0(int a);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
SVECTOR *RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
MATRIX *RotMatrixZYX(SVECTOR *r, MATRIX *m);
MATRIX *RotMatrixY(long r, MATRIX *m);

extern unsigned char kona_tim[]; /* the TIM */
extern int kona_streak_life; /* a streak's life, in steps of 2 frames */
extern int kona_spark_frames; /* the streak's sprite's frames */
extern short kona_done; /* set when the flash ends: the stream ends */
extern short kona_flash_level; /* the flash's level */
extern BattleSpriteSet kona_puff_set; /* the puffs */
extern unsigned char *kona_puff_kinds[]; /* their kinds */
extern BattleDraw kona_burst_draw; /* the burst */
extern SVECTOR kona_burst_rot; /* its turn */
extern BattleSpriteSet kona_core_set; /* a streak's core */
extern BattleSpriteSet kona_spark_set; /* a streak's spark */
extern unsigned char kona_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *kona_packet; /* the next free packet */
extern KonaTask kona_streaks[150]; /* the streaks */
extern short kona_streak; /* the streak running */

void kona_begin(int targets, int attacker);
short kona_new_streak(void);
void kona_burst_task(void);
void kona_stream_task(void);

void kona_start(int targets, int attacker)
{
    kona_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void kona_flip_task(void)
{
    KonaTask *t = TASK(D_8015169C);

    kona_packet = kona_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* The flash: up to frame 16, down from 85; at 100 it ends the stream. */
void kona_flash_task(void)
{
    KonaTask *t = TASK(D_8015169C);

    D_80163C74 = battle_flash_view(kona_flash_level, 0, kona_flash_level);
    if (D_80062D98)
        return;
    if (t->frame < 16)
        kona_flash_level += 3;
    if (t->frame >= 85)
        kona_flash_level -= 3;
    if (++t->frame == 100) {
        kona_done = 1;
        t->state = -1;
    }
}

/* A puff: kind 0 rises, its sprite's frames once through. */
void kona_puff_task(void)
{
    KonaTask *t = TASK(D_8015169C);

    battle_place_scaled(&t->pos, !t->kind ? 0x3000 : 0x2000, 0);
    kona_puff_set.frame = t->frame;
    kona_puff_set.data = kona_puff_kinds[t->kind];
    kona_packet = battle_draw_sprite_set(&kona_puff_set, D_801517C0->ot, 12, kona_packet);
    if (D_80062D98)
        return;
    if (!t->kind)
        t->pos.vy += 20;
    if (++t->frame == ((int *)kona_puff_kinds[t->kind])[1])
        t->state = -1;
}

/* The burst at the target: grows and darkens for 30 frames, two puffs a frame for the first 20. */
#ifdef NON_MATCHING
/* One register: the game adds the drop to the rand() remainder in v0, this C into a2 (a dozen orders of the sum tried). */
void kona_burst_task(void)
{
    KonaTask *t = TASK(D_8015169C);
    KonaTask *p;
    MATRIX m, turn;
    long flag;
    short i, a;

    for (i = 0; i < 3; i++)
        m.m[0][i] = m.m[1][i] = m.m[2][i] = 0;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&t->pos, (VECTOR *)m.t, &flag);
    m.m[0][0] = m.m[1][1] = m.m[2][2] = t->frame * 300 + 0x800;
    RotMatrixYXZ(&kona_burst_rot, &turn);
    MulMatrix(&m, &turn);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    kona_burst_draw.shade = t->frame * 128;
    kona_packet = battle_draw_part(&kona_burst_draw, D_801517C0->ot, 12, kona_packet);
    if (D_80062D98)
        return;
    if (t->frame < 20) {
        for (i = 0; i < 2; i++) {
            a = rand() % 4096;
            p = TASK(battle_task_start(kona_puff_task));
            p->pos.vx = t->pos.vx + (rsin(a) * 600 >> 12);
            p->pos.vy = t->pos.vy + t->frame * 50 - 1000 + rand() % 800;
            p->pos.vz = t->pos.vz + (rcos(a) * 600 >> 12);
            p->kind = 0;
        }
    }
    if (++t->frame == 30)
        t->state = -1;
}
#else
INCLUDE_ASM("asm/magic/kona/nonmatchings/kona", kona_burst_task);
#endif

/* A streak of the pool (kona_streak the one running): its core at pos, a spark circling it; it moves by its step. */
void kona_streak_task(void)
{
    KonaTask *t = &kona_streaks[kona_streak];
    SVECTOR pos;

    battle_place_scaled(&t->pos, 0x2000, 0);
    kona_core_set.frame = t->kind;
    kona_packet = battle_draw_sprite_set(&kona_core_set, D_801517C0->ot, 12, kona_packet);
    pos.vx = t->pos.vx + (rcos(t->angle) * t->radius >> 12);
    pos.vy = t->pos.vy + (rsin(t->angle) * t->radius >> 12);
    pos.vz = t->pos.vz;
    battle_place_scaled(&pos, t->scale, 0);
    kona_spark_set.frame = t->frame % kona_spark_frames;
    kona_packet = battle_draw_sprite_set(&kona_spark_set, D_801517C0->ot, 12, kona_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->to.vx;
    t->pos.vy += t->to.vy;
    t->pos.vz += t->to.vz;
    t->angle += 0x100;
    if (++t->frame >> 1 == kona_streak_life)
        t->state = -1;
}

/* The stream: every other frame for 32 a streak heads from pos toward the target, swaying up and down. */
#ifdef NON_MATCHING
/* Scheduling only: the game copies pos.vz before working out the scale, this C after (every order of the six stores tried). */
void kona_stream_task(void)
{
    KonaTask *t = TASK(D_8015169C);
    KonaTask *s;
    SVECTOR rot, step;
    MATRIX m;
    long flag;
    int r;

    if (D_80062D98)
        return;
    if (t->frame % 2 == 0) {
        r = (rsin(t->frame << 6) * 320 >> 12) + 320;
        s = &kona_streaks[kona_new_streak()];
        s->pos.vx = t->pos.vx;
        s->pos.vy = t->pos.vy;
        s->pos.vz = t->pos.vz;
        s->scale = (short)r * 10 + 0x1000;
        s->radius = r;
        s->kind = t->frame >> 1;
        s->angle = rand() % 4096;
        step.vx = 0;
        step.vy = 0;
        step.vz = t->scale;
        rot.vx = 0;
        rot.vy = -rsin(t->frame * 136) / 16;
        rot.vz = 0x200;
        RotMatrixZYX(&rot, &m);
        RotMatrixY(t->angle, &m);
        m.t[0] = m.t[1] = m.t[2] = 0;
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        RotTransSV(&step, &s->to, &flag);
    }
    if (++t->frame == 32)
        t->state = -1;
}
#else
INCLUDE_ASM("asm/magic/kona/nonmatchings/kona", kona_stream_task);
#endif

/* A target's task: starts the stream at once, the burst at 48, the hit at 70; 80 frames. */
void kona_target_task(void)
{
    KonaTask *t = TASK(D_8015169C);
    KonaTask *s;
    SVECTOR unused, d;
    MATRIX m; /* unused */

    if (D_80062D98)
        return;
    if (!t->frame) {
        s = TASK(battle_task_start(kona_stream_task));
        s->angle = ratan2(t->to.vx - t->pos.vx, t->to.vz - t->pos.vz);
        s->pos.vx = t->pos.vx;
        s->pos.vy = t->pos.vy;
        s->pos.vz = t->pos.vz;
        d.vx = t->to.vx - s->pos.vx;
        d.vz = t->to.vz - s->pos.vz;
        s->scale = SquareRoot0(d.vx * d.vx + d.vz * d.vz) / 24;
    }
    if (t->frame == 70)
        battle_queue_target_hit(t->target);
    if (t->frame == 48) {
        s = TASK(battle_task_start(kona_burst_task));
        s->pos.vx = t->to.vx;
        s->pos.vy = t->to.vy;
        s->pos.vz = t->to.vz;
        battle_play_effect_at_actor(0x19B, t->target, 0);
    }
    if (++t->frame == 80)
        t->state = -1;
}

void kona_target(int target, int attacker)
{
    KonaTask *t = TASK(battle_task_start(kona_target_task));

    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &t->pos);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    t->target = target;
}

/* Runs the streaks; ends with the flash. */
void kona_streaks_task(void)
{
    KonaTask *t = TASK(D_8015169C);
    KonaTask *p = kona_streaks;

    for (kona_streak = 0; kona_streak < 150; kona_streak++, p++) {
        if (p->state == 1) {
            kona_streak_task();
            if (p->state == -1)
                p->state = p->frame = 0;
        }
    }
    if (kona_done == 1)
        t->state = -1;
}

void kona_streaks_start(void)
{
    KonaTask *p = kona_streaks;
    short i;

    for (i = 0; i < 150; i++) {
        p->state = p->frame = 0;
        p++;
    }
    battle_task_start(kona_streaks_task);
}

/* A free streak, now taken. With all 150 taken it plays sound 6 and returns what that left. */
short kona_new_streak(void)
{
    KonaTask *p = kona_streaks;
    short i;

    for (i = 0; i < 150; i++, p++) {
        if (!p->state) {
            p->state = 1;
            return i;
        }
    }
    battle_play_effect_at_actor(6, -1, 0x40);
    FALL_OFF;
}

void kona_begin(int targets, int attacker)
{
    battle_task_start(kona_flip_task);
    battle_queue_tim(kona_tim, 0, 0, 0);
    battle_each_target(targets, attacker, 4, kona_target);
    battle_play_effect_at_actor(0x11E, attacker, 0);
    kona_streaks_start();
    battle_task_start(kona_flash_task);
}
