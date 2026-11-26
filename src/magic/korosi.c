/* MAGIC/KOROSI.BIN: three bursts of sparks spray out round the first target, in a fan turned to face the camera,
 * then a flash swells on it and it is hit at frame 35; sounds 0x1A5, 0x1A4 and 0x1A8. The plane functions are left
 * from shared code: nothing here uses them. Needs MASPSXFLAGS=--expand-div. */

#include "magic.h"

/* A flipbook as battle_draw_sprite_set draws it (BATTLE.X's). */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

/* Every task of this file. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short size;   /* the main task's: the target's size; a spark's or the flash's: its scale */
    short size2;  /* twice it: unused */
    short rise;   /* half the target's height: unused */
    short rise2;
    short burst;  /* the main task's: the bursts done, into korosi_burst_dirs */
} KorosiTask;
#define TASK(i) ((KorosiTask *)&D_80162978[i])

extern BattleVec D_80158D00; /* the camera's eye */

void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
int battle_pan_of(SVECTOR *v);
void func_80044A68(void *p, int dfe, int dtd, int tpage, RECT *tw); /* SetDrawMode */
int ratan2(int y, int x);
int rsin(int a);
int rcos(int a);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
int SquareRoot12(int a);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);

extern unsigned char korosi_tim[]; /* the TIM */
extern VECTOR korosi_ahead; /* ahead: the fan's own facing */
extern VECTOR korosi_burst_dirs[3]; /* each burst's direction, in the fan */
extern BattleSpriteSet korosi_flash_set; /* the flash */
extern BattleSpriteSet korosi_spark_set; /* a spark */
extern unsigned char korosi_packets0[0xC000], korosi_packets1[0xC000]; /* the packets of this frame and the last */
extern void *korosi_packet; /* the next free packet */
extern int *korosi_flip; /* the flipping task's record */
extern int korosi_target; /* the first target */
extern MATRIX korosi_fan_matrix; /* the fan's turn: toward the camera */
extern int korosi_fan_pending; /* set until the fan's turn is worked out */

void korosi_axis_matrix(int angle, MATRIX *m, VECTOR *axis);
void korosi_begin(int targets, int attacker);
void korosi_begin_task(void);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void korosi_flip_task(void)
{
    korosi_packet = !D_800F8368 ? korosi_packets0 : korosi_packets1;
    if (D_80162080 < 2)
        *korosi_flip = -1;
}

void korosi_start(int targets, int attacker)
{
    korosi_begin(targets, attacker);
}

/* The turn from a to b: their cross product, normalised into axis, and the angle between them. */
int korosi_turn_between(VECTOR *a, VECTOR *b, VECTOR *axis)
{
    VECTOR unused; /* the game's frame has room for one */
    int dot = (a->vx * b->vx + a->vy * b->vy + a->vz * b->vz) >> 12;
    int angle;

    OuterProduct12(a, b, axis);
    angle = ratan2(SquareRoot12((axis->vx * axis->vx + axis->vy * axis->vy + axis->vz * axis->vz) >> 12), dot);
    VectorNormal(axis, axis);
    return angle;
}

/* The matrix turning by angle round axis. */
#ifdef NON_MATCHING
/* Register allocation only: x and the constant 0x1000 swap t4 and t5 (brizag2_axis_matrix's twin). */
void korosi_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
{
    int s = rsin(angle);
    int c = rcos(angle);
    int x = axis->vx;
    int y = axis->vy;
    int z = axis->vz;
    int xx = x * x >> 12;
    int yy = y * y >> 12;
    int zz = z * z >> 12;
    m->m[0][0] = xx + ((0x1000 - xx) * c >> 12);
    m->m[0][1] = ((x * y >> 12) * (0x1000 - c) >> 12) - (z * s >> 12);
    m->m[0][2] = ((x * z >> 12) * (0x1000 - c) >> 12) + (y * s >> 12);
    m->m[1][0] = ((x * y >> 12) * (0x1000 - c) >> 12) + (z * s >> 12);
    m->m[1][1] = yy + ((0x1000 - yy) * c >> 12);
    m->m[1][2] = ((y * z >> 12) * (0x1000 - c) >> 12) - (x * s >> 12);
    m->m[2][0] = ((x * z >> 12) * (0x1000 - c) >> 12) - (y * s >> 12);
    m->m[2][1] = ((y * z >> 12) * (0x1000 - c) >> 12) + (x * s >> 12);
    m->m[2][2] = zz + ((0x1000 - zz) * c >> 12);
}
#else
INCLUDE_ASM("asm/magic/korosi/nonmatchings/korosi", korosi_axis_matrix);
#endif

/* Moves p onto the plane through o with normal n. */
void korosi_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
{
    VECTOR d;
    int dot;

    d.vx = p->vx - o->vx;
    d.vy = p->vy - o->vy;
    d.vz = p->vz - o->vz;
    dot = (n->vx * d.vx + n->vy * d.vy + n->vz * d.vz) >> 12;
    p->vx -= dot * n->vx >> 12;
    p->vy -= dot * n->vy >> 12;
    p->vz -= dot * n->vz >> 12;
}

/* How far below a, along up, the plane through b with normal n is. */
short korosi_plane_drop(SVECTOR *a, SVECTOR *b, VECTOR *n)
{
    VECTOR up;
    int da, db;

    up.vx = 0;
    up.vy = -0x1000;
    up.vz = 0;
    da = a->vx * n->vx + a->vy * n->vy + a->vz * n->vz;
    db = b->vx * n->vx + b->vy * n->vy + b->vz * n->vz;
    return (db - da) / ((up.vx * n->vx + up.vy * n->vy + up.vz * n->vz) >> 12);
}

/* The flash on the target: brightens for 6 frames, holds, dims from 17; 25 frames, drawn additive. */
void korosi_flash_task(void)
{
    KorosiTask *t = TASK(D_8015169C);
    MATRIX *m;
    DR_MODE *p;
    int grey;

    if (t->frame < 6)
        grey = t->frame << 4;
    else if (t->frame >= 17)
        grey = 0x60 - (t->frame - 17) * 12;
    else
        grey = 0x60;
    korosi_flash_set.r = korosi_flash_set.g = korosi_flash_set.b = grey;
    m = battle_place_scaled(&t->pos, t->size, -(t->size >> 2));
    if (m->t[2] > 0) {
        p = korosi_packet;
        func_80044A68(p, 0, 1, 0x20, 0);
        addPrim(D_801517C0->ot + (m->t[2] >> 4), p);
        p++;
    }
    /* behind the camera p is never set: the game passes what its register held */
    korosi_packet = battle_draw_sprite_set(&korosi_flash_set, D_801517C0->ot, 12, (POLY_FT4 *)p);
    if (t->frame >= 25)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

/* A spark: 11 frames of its flipbook. */
void korosi_spark_task(void)
{
    KorosiTask *t = TASK(D_8015169C);

    korosi_spark_set.frame = t->frame;
    battle_place_scaled(&t->pos, t->size, -(t->size >> 2));
    korosi_packet = battle_draw_sprite_set(&korosi_spark_set, D_801517C0->ot, 12, korosi_packet);
    if (t->frame >= 11)
        t->state = -1;
    if (D_80062D98)
        return;
    t->frame++;
}

/* The main task at the target: a burst at frames 2, 6 and 9 (the first turns the fan to the camera), the flash at 12,
 * the hit at 35; 40 frames. */
void korosi_main_task(void)
{
    KorosiTask *t;
    KorosiTask *s;
    VECTOR d, n, axis;
    SVECTOR v;
    int r;

    if (D_80062D98)
        return;
    t = TASK(D_8015169C);
    if (t->frame == 2 || t->frame == 6 || t->frame == 9) {
        if (korosi_fan_pending) {
            d.vx = D_80158D00.x - t->pos.vx;
            d.vy = 0;
            d.vz = D_80158D00.z - t->pos.vz;
            VectorNormal(&d, &n);
            korosi_axis_matrix(korosi_turn_between(&korosi_ahead, &n, &axis), &korosi_fan_matrix, &axis);
            korosi_fan_pending = 0;
        }
        s = TASK(battle_task_start(korosi_spark_task));
        s->pos = t->pos;
        r = rand() % (t->size >> 1) + (t->size >> 1);
        v.vx = r * korosi_burst_dirs[t->burst].vx >> 12;
        v.vy = r * korosi_burst_dirs[t->burst].vy >> 12;
        v.vz = 0;
        ApplyMatrixSV(&korosi_fan_matrix, &v, &v);
        s->pos.vx += v.vx;
        s->pos.vy += v.vy;
        s->pos.vz += v.vz;
        r = rand() % 2048 + 0xA00;
        s->size = (t->size << 12) / 350 * r >> 12;
        t->burst++;
    }
    if (t->frame == 2)
        battle_sound(0x20, battle_pan_of(&t->pos), 0x1A5);
    if (t->frame == 12) {
        s = TASK(battle_task_start(korosi_flash_task));
        s->pos = t->pos;
        s->size = (t->size << 12) / 800;
        battle_sound(0x20, battle_pan_of(&t->pos), 0x1A4);
    }
    if (t->frame == 35) {
        battle_queue_target_hit(korosi_target);
        battle_sound(0x20, battle_pan_of(&t->pos), 0x1A8);
    }
    if (t->frame >= 40)
        t->state = -1;
    t->frame++;
}

/* Ends at once, starting the main task at the first target's hit bone, sized by the target. */
#ifdef NON_MATCHING
/* Scheduling only: the game loads the task table's address before the first target, this C after. */
void korosi_begin_task(void)
{
    KorosiTask *t;
    int size, rise, i;

    D_80162978[D_8015169C].s.state = -1;
    t = TASK(battle_task_start(korosi_main_task));
    battle_bone_position(korosi_target, D_801518E4[korosi_target].bone[0], &t->pos);
    size = D_801518E4[korosi_target].size + 224;
    if (size > 1266)
        size = 1266;
    t->size = size;
    t->size2 = size * 2;
    t->burst = 0;
    t->rise = rise = -(t->pos.vy >> 1);
    t->rise2 = rise * 2;
    for (i = 0; i < 3; i++)
        VectorNormal(&korosi_burst_dirs[i], &korosi_burst_dirs[i]);
}
#else
INCLUDE_ASM("asm/magic/korosi/nonmatchings/korosi", korosi_begin_task);
#endif

void korosi_begin(int targets, int attacker)
{
    int i, n;

    korosi_flip = (int *)TASK(battle_task_start(korosi_flip_task));
    battle_queue_tim(korosi_tim, 0, 0, 0);
    for (i = 0, n = 0; i < 10; i++) {
        if (targets >> i & 1) {
            if (++n == 1)
                korosi_target = i;
        }
    }
    battle_task_start(korosi_begin_task);
    korosi_fan_pending = 1;
}
