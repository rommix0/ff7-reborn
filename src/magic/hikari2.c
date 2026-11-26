/* MAGIC/HIKARI2.BIN: 0x801B0000-0x801B08E8, then two textures, two sprite sets and their frame counts, and past the
 * file the packet buffers. Hikari's tasks, the sparks the flash's size; where Hikari fades the screen in and out
 * (frames 4 and 20) the view flashes blue, the screen easing dark and back. GCC 2.6.3, ASPSX 2.21, -G0, divides
 * checked (--expand-div). */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet. */
typedef struct {
    unsigned char *data;
    unsigned int rgbc;
    unsigned short frame, clut;
} BattleSpriteSet;

/* BATTLE.X's screen fade: its colour and how far it fades. */
typedef struct {
    unsigned char r, g, b, pad;
    short fade;
} BattleFade;

/* A target's task, and the flash and sparks it starts: the flash is turned to face from the target to look (never
 * set: whatever the slot held). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR rot; /* the flash's; the target's look.vx, look.vz */
    short pad14[3];
    short target;
} HikariTask;

void SetRotMatrix(MATRIX *m);
void SetTransMatrix(MATRIX *m);
int ratan2(int y, int x);
int rand(void);
void RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_play_effect_at_actor(int id, int actor, int pan); /* the game passes ints */
void battle_ease_start(int to, int n);
void *battle_flash_view(int r, int g, int b); /* battle_scene.c says unsigned char: this file passes shorts unmasked */

extern BattleFade D_800F5B70;
extern void *D_80163C74; /* BATTLE.X's packet pointer */

extern unsigned char hikari2_tim0[], hikari2_tim1[]; /* the textures (TIMs) */
extern int hikari2_flash_frames; /* the flash's frames */
extern int hikari2_spark_frames; /* a spark's frames */
extern BattleSpriteSet hikari2_flash, hikari2_spark; /* the flash, a spark */
extern unsigned char hikari2_packets[2][0xC000]; /* the packets of this frame and the last */
extern POLY_FT4 *hikari2_packet; /* the next free packet */
extern short hikari2_level, hikari2_step; /* the flash's level and its step a frame */
extern short hikari2_saved_flags[10]; /* the actors' flags25 while their poses are held */

void hikari2_setup(int targets, int attacker);

void hikari2_start(int targets, int attacker)
{
    hikari2_setup(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void hikari2_flip_task(void)
{
    HikariTask *t = (HikariTask *)&D_80162978[D_8015169C];

    hikari2_packet = (POLY_FT4 *)hikari2_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* The view flashed blue: level steps by step each frame until it is back at 0. */
void hikari2_flash_view_task(void)
{
    HikariTask *t = (HikariTask *)&D_80162978[D_8015169C];

    D_80163C74 = battle_flash_view(0, 0, hikari2_level);
    if (D_80062D98)
        return;
    if (!(hikari2_level += hikari2_step))
        t->state = -1;
}

/* Flashes in over n frames, the screen easing dark. */
void hikari2_flash_in(short n)
{
    hikari2_level = 0;
    hikari2_step = 255 / n;
    battle_task_start(hikari2_flash_view_task);
    D_800F5B70.r = D_800F5B70.g = D_800F5B70.b = 0;
    battle_ease_start(0x1000, 15);
}

/* Flashes out over n frames, the screen easing back. */
void hikari2_flash_out(short n)
{
    hikari2_level = 0xFF;
    hikari2_step = -(255 / n);
    battle_ease_start(0, 15);
}

void hikari2_flash_task(void)
{
    HikariTask *s = (HikariTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&s->pos, 0x1800, 0);
    hikari2_flash.frame = s->frame;
    hikari2_packet = battle_draw_sprite_set(&hikari2_flash, D_801517C0->ot, 12, hikari2_packet);
    if (D_80062D98)
        return;
    if (++s->frame == hikari2_flash_frames)
        s->state = -1;
}

void hikari2_spark_task(void)
{
    HikariTask *s = (HikariTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&s->pos, 0x1800, 0);
    hikari2_spark.frame = s->frame;
    hikari2_packet = battle_draw_sprite_set(&hikari2_spark, D_801517C0->ot, 12, hikari2_packet);
    if (D_80062D98)
        return;
    if (++s->frame >= hikari2_spark_frames)
        s->state = -1;
}

/* A target: the flash 100 ahead of the attacker's bone at once; the screen black with the poses held from 2 to 4, faded out at 20;
 * the hit at 30, sparks at 31-34; 40 frames. */
void hikari2_target_task(void)
{
    HikariTask *t = (HikariTask *)&D_80162978[D_8015169C];
    HikariTask *s;
    SVECTOR v;
    MATRIX m;
    long flag;
    short i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        s = (HikariTask *)&D_80162978[battle_task_start(hikari2_flash_task)];
        s->rot.vx = 0;
        s->rot.vy = ratan2(t->rot.vx - t->pos.vx, t->rot.vz - t->pos.vz);
        v.vx = v.vy = 0;
        v.vz = 100;
        RotMatrixYXZ(&s->rot, &m);
        m.t[0] = m.t[1] = m.t[2] = 0;
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        RotTransSV(&v, &v, &flag);
        s->pos.vx = t->pos.vx + v.vx;
        s->pos.vy = t->pos.vy + v.vy;
        s->pos.vz = t->pos.vz + v.vz;
    }
    if (t->frame == 2) {
        D_800F5B70.r = D_800F5B70.g = D_800F5B70.b = 0;
        D_800F5B70.fade = 0x1000;
        for (i = 0; i < 10; i++) {
            hikari2_saved_flags[i] = D_801518E4[i].flags25;
            D_801518E4[i].flags25 |= 2;
        }
    }
    if (t->frame == 4) {
        D_800F5B70.fade = 0;
        hikari2_flash_in(15);
        for (i = 0; i < 10; i++)
            D_801518E4[i].flags25 = hikari2_saved_flags[i];
    }
    if (t->frame == 20)
        hikari2_flash_out(15);
    if (t->frame == 30) {
        battle_queue_target_hit(t->target);
        battle_play_effect_at_actor(0x95, t->target, 0x40);
    }
    if (t->frame >= 31 && t->frame < 35) {
        for (i = 0; i < 2; i++) {
            s = (HikariTask *)&D_80162978[battle_task_start(hikari2_spark_task)];
            battle_bone_position(t->target, D_801518E4[t->target].bone[0], &s->pos);
            s->pos.vx += rand() % 1000 - 500;
            s->pos.vy += rand() % 1000 - 500;
            s->pos.vz += rand() % 1000 - 500;
        }
    }
    if (++t->frame == 40)
        t->state = -1;
}

/* A target's task, started at the attacker's bone 9. */
void hikari2_target(int target, int attacker)
{
    HikariTask *t = (HikariTask *)&D_80162978[battle_task_start(hikari2_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &t->pos);
    t->target = target;
}

void hikari2_setup(int targets, int attacker)
{
    battle_task_start(hikari2_flip_task);
    battle_queue_tim(hikari2_tim0, 0, 0, 0);
    battle_queue_tim(hikari2_tim1, 0, 0, 0);
    battle_each_target(targets, attacker, 4, hikari2_target);
    battle_play_effect_at_actor(0x6B, attacker, 0x40);
}
