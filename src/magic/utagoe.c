/* MAGIC/UTAGOE.BIN: 0x801B0000-0x801B0794, then its texture, a sprite set and the packet buffers. MAGIKAL's run with
 * the notes wobbling: two sprites a frame over frames 2-39 drift from the attacker's bone 0 to random points round
 * the targets' middle, swaying on a growing sine, while the screen fades to black; the targets are hit at 53, the fade
 * lifts from 52. Sound 0x16F. GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* BATTLE.X's screen fade: its colour and how far it fades. */
typedef struct {
    unsigned char r, g, b, pad;
    short fade;
} BattleFade;

/* The clock at the targets' middle: the box the notes are aimed into (x and z from -half to half, y from rise up
 * to rise - height) and their size. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short half, spread, rise, height;
    short scale;
} UtagoeClock;

/* A note: pos.pad holds the sway added to pos.vy last frame; the sway is amp x sin(angle), angle turning by spin and
 * amp growing by a 16th a frame. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short vx, vy, vz, spin;
    short scale, grow, amp, angle;
} UtagoeNote;

int rand(void);
int rsin(int a);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int SquareRoot0(int a);
void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);

extern BattleFade D_800F5B70;

extern unsigned char utagoe_tim[]; /* the texture (a TIM) */
extern BattleSpriteSet utagoe_note; /* a note */
extern POLY_FT4 utagoe_packets0[], utagoe_packets1[]; /* the packets of this frame and the last, 0xC000 bytes each */
extern POLY_FT4 *utagoe_packet; /* the next free packet */
extern int *utagoe_flip; /* the flip task's record */
extern int utagoe_targets; /* the targets */
extern int utagoe_attacker; /* the attacker */
extern SVECTOR utagoe_origin; /* the attacker's bone 0, where the notes start */

void utagoe_setup(int targets, int attacker);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void utagoe_flip_task(void)
{
    utagoe_packet = !D_800F8368 ? utagoe_packets0 : utagoe_packets1;
    if (D_80162080 < 2)
        *utagoe_flip = -1;
}

void utagoe_start(int targets, int attacker)
{
    utagoe_setup(targets, attacker);
}

void utagoe_note_task(void);

/* A note: drifts and sways, growing to frame 12; dims from 14; 22 frames. */
#ifdef NON_MATCHING
/* Scheduling: the game loads spin into a1 and the frame for the grow test before storing amp (a dozen forms of the
 * sway tried). */
void utagoe_note_task(void)
{
    UtagoeNote *t = (UtagoeNote *)&D_80162978[D_8015169C];
    unsigned char grey;
    int sway;

    if (t->frame >= 14)
        grey = 0x80 - (t->frame - 14) * 16;
    else
        grey = 0x80;
    utagoe_note.r = utagoe_note.g = utagoe_note.b = grey;
    battle_place_scaled(&t->pos, t->scale, -(t->scale >> 2));
    utagoe_packet = battle_draw_sprite_set(&utagoe_note, D_801517C0->ot, 12, utagoe_packet);
    if (t->frame >= 22)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->vx;
    t->pos.vy += t->vy;
    t->pos.vz += t->vz;
    sway = t->amp * rsin(t->angle) >> 12;
    t->angle = t->spin + t->angle;
    t->amp += t->amp >> 4;
    sway -= t->pos.pad;
    t->pos.pad = sway;
    t->pos.vy -= sway;
    if (t->frame < 13)
        t->scale += t->grow;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/utagoe/nonmatchings/utagoe", utagoe_note_task);
#endif

void utagoe_clock_task(void);

/* The clock: two notes a frame over frames 2-39, the screen black over 8 frames and back from 52, the hit at 53; done
 * at 60. */
#ifdef NON_MATCHING
/* MAGIKAL's clock's two differences: the game multiplies scale by the random size (mult v1, v0), and the fade's clamp
 * goes through one more register copy. */
void utagoe_clock_task(void)
{
    UtagoeClock *t;
    UtagoeNote *s;
    VECTOR d;
    int i, x, y, bit;
    int fade;

    if (D_80062D98)
        return;
    t = (UtagoeClock *)&D_80162978[D_8015169C];
    if (t->frame >= 2 && t->frame < 40) {
        for (i = 0; i < 2; i++) {
            s = (UtagoeNote *)&D_80162978[battle_task_start(utagoe_note_task)];
            s->pos = utagoe_origin;
            s->pos.pad = 0;
            x = t->pos.vx + rand() % t->spread - t->half;
            y = t->pos.vy - rand() % t->height + t->rise;
            d.vz = t->pos.vz + rand() % t->spread - t->half - utagoe_origin.vz;
            d.vx = x - utagoe_origin.vx;
            d.vy = y - utagoe_origin.vy;
            s->vx = d.vx / 21;
            s->vy = d.vy / 21;
            s->vz = d.vz / 21;
            s->scale = 0;
            s->grow = ((rand() % 4096 + 0x800) * t->scale >> 12) / 13;
            s->amp = SquareRoot0(VectorNormal(&d, &d)) >> 5;
            s->angle = s->spin = rand() % 96 + 220;
        }
    }
    if (t->frame < 8) {
        D_800F5B70.r = D_800F5B70.g = D_800F5B70.b = 0;
        fade = t->frame << 7;
    } else if (t->frame >= 52) {
        fade = 0x400 - ((t->frame - 52) << 7);
        if ((short)fade < 0)
            fade = 0;
    } else
        fade = 0x400;
    if (t->frame == 53) {
        for (i = 0; i < 10; i++) {
            bit = 1 << i;
            if (utagoe_targets & bit)
                battle_queue_target_hit(i);
        }
    }
    if (t->frame >= 60) {
        fade = 0;
        t->state = -1;
    }
    D_800F5B70.fade = fade;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/utagoe/nonmatchings/utagoe", utagoe_clock_task);
#endif

/* Runs once: where the notes start, and the clock 0x600 up over the targets' middle. */
void utagoe_begin_task(void)
{
    BattleTask *tasks;
    UtagoeClock *t;

    D_80162978[D_8015169C].t.state = -1;
    battle_bone_position(utagoe_attacker, D_801518E4[utagoe_attacker].bone[0], &utagoe_origin);
    tasks = D_80162978;
    t = (UtagoeClock *)&tasks[battle_task_start(utagoe_clock_task)];
    battle_targets_middle(utagoe_targets, &t->pos);
    t->pos.vy = -0x600;
    t->half = 0xA00;
    t->spread = 0x1400;
    t->scale = 0xA3D;
    t->rise = -(t->pos.vy >> 1);
    t->height = t->rise * 3;
    t->rise <<= 1;
}

void utagoe_setup(int targets, int attacker)
{
    utagoe_flip = (int *)&D_80162978[battle_task_start(utagoe_flip_task)];
    battle_queue_tim(utagoe_tim, 0, 0, 0);
    battle_task_start(utagoe_begin_task);
    utagoe_targets = targets;
    utagoe_attacker = attacker;
    battle_sound(0x20, battle_pan_of_targets(targets), 0x16F);
}
