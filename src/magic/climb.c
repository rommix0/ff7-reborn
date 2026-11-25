/* MAGIC/CLIMB.BIN: 0x801B0000-0x801B0BBC, then its texture, flipbook sprite and data, and past the file its trail and
 * packet buffers. The screen fades, a flash bursts in front of the attacker's weapon (sound 0x12), then the weapon
 * sweeps a fading pink ribbon for 15 frames (sound 0x1B) and every target is hit at frame 0x4F. */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* battle_scene.c's: an actor's weapon (0x40 bytes), a skeleton like the body's with one part. */
typedef struct {
    int anim_pos;
    void *parts[1];
    BattleNode bones[1];
    short x3C;
    unsigned char part_flags[1];
    unsigned char pad3F;
} BattleWeapon;
extern BattleWeapon D_800FA6D8[10];

/* libgte's. */
typedef struct {
    unsigned char r, g, b, cd;
} CVECTOR;

/* A point of the ribbon: where the weapon's base and tip were. */
typedef struct {
    SVECTOR base, tip;
} ClimbPoint;

/* The scratchpad's work for the ribbon. */
typedef struct {
    SVECTOR base, tip; /* the last point */
    SVECTOR mid_base, mid_tip; /* between it and the weapon now */
    SVECTOR out; /* the ribbon's width there */
    VECTOR now_base, now_tip; /* the weapon now */
    MATRIX m; /* the weapon's bone, in the camera's frame */
    long flag;
} ClimbWork;

/* The scratchpad's work for the flash. */
typedef struct {
    SVECTOR pos;
    MATRIX m;
} ClimbFlashWork;

/* The ribbon's task: it adds 4 points a frame. Its count is the slot's state: -1 ends it. */
typedef struct {
    short count, frame;
} ClimbRibbon;

/* A quad of the ribbon, from the point before to its own; fades as frame runs to 40. */
typedef struct {
    short state, frame;
    int pad4[2];
    ClimbPoint *point;
} ClimbSegment;

/* The flash in front of the weapon. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC[3];
    short dist;
} ClimbFlash;

typedef struct {
    short state, frame;
} ClimbTask;

void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_matrix_relative(MATRIX *a, MATRIX *b, MATRIX *out);
void battle_fade_in(int n);
void battle_fade_out(int n);
int battle_pan_of(SVECTOR *v);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
long RotAverage4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                 long *p, long *flag);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void DpqColor(CVECTOR *v0, long p, CVECTOR *v1);
void AddPrim(void *ot, void *p);

extern unsigned char climb_texture[]; /* the texture */
extern unsigned char climb_flash_frames[]; /* [0] the flash's frames */
extern unsigned char climb_sections[]; /* sections: a count, then offsets; the entry hands it back to BATTLE.X */
extern CVECTOR climb_ribbon_rgb; /* the ribbon's colour */
extern SVECTOR climb_weapon_ends[2]; /* the weapon's base and tip in its bone */
extern ClimbWork *climb_ribbon_work;
extern BattleSpriteSet climb_flash; /* the flash */
extern ClimbFlashWork *climb_flash_work;
extern ClimbPoint climb_points[60];
extern int climb_targets; /* the targets */
extern int climb_attacker; /* the attacker */
extern unsigned char climb_packets[2][0x10000]; /* the packets of this frame and the last */
extern void *climb_packet; /* the next free packet */

void climb_begin(int targets, int attacker);

unsigned char *climb_start(int targets, int attacker)
{
    climb_begin(targets, attacker);
    return climb_sections;
}

/* out = a + len along a->b, less b. */
void climb_ribbon_width(SVECTOR *a, SVECTOR *b, int len, SVECTOR *out)
{
    VECTOR d;

    d.vx = b->vx - a->vx;
    d.vy = b->vy - a->vy;
    d.vz = b->vz - a->vz;
    VectorNormal(&d, &d);
    out->vx = a->vx + (len * d.vx >> 12) - b->vx;
    out->vy = a->vy + (len * d.vy >> 12) - b->vy;
    out->vz = a->vz + (len * d.vz >> 12) - b->vz;
}

void climb_segment_task(void)
{
    ClimbSegment *t = (ClimbSegment *)&D_80162978[D_8015169C];
    POLY_G4 *p;
    long z, sxy, flag;
    unsigned int c;
    int fade0, fade1;

    fade0 = ((t->frame + 1) << 12) / 40;
    fade1 = (t->frame << 12) / 40;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    p = climb_packet;
    z = RotAverage4(&t->point[-1].base, &t->point[-1].tip, &t->point->base, &t->point->tip, (long *)&p->x0, (long *)&p->x1,
                    (long *)&p->x2, (long *)&p->x3, &sxy, &flag);
    if (!(flag & 0x60000)) {
        p->tag = 0x08000000;
        DpqColor(&climb_ribbon_rgb, fade0, (CVECTOR *)&c);
        *(unsigned int *)&p->r0 = *(unsigned int *)&p->r1 = c | 0x3A000000;
        DpqColor(&climb_ribbon_rgb, fade1, (CVECTOR *)&c);
        *(unsigned int *)&p->r2 = *(unsigned int *)&p->r3 = c;
        AddPrim(&D_801517C0->ot[z >> 2], p);
        climb_packet = p + 1;
    }
    if (D_80062D98)
        return;
    t->frame += 4;
    if (t->frame >= 40)
        t->state = -1;
}

void climb_ribbon_task(void)
{
    ClimbRibbon *t = (ClimbRibbon *)&D_80162978[D_8015169C];
    ClimbSegment *s;
    int k, part, rest;

    if (D_80062D98)
        return;
    battle_matrix_relative(&D_800FA63C.m, &D_800FA6D8[climb_attacker].bones[0].m, &climb_ribbon_work->m);
    SetRotMatrix(&climb_ribbon_work->m);
    SetTransMatrix(&climb_ribbon_work->m);
    RotTrans(&climb_weapon_ends[0], &climb_ribbon_work->now_base, &climb_ribbon_work->flag);
    RotTrans(&climb_weapon_ends[1], &climb_ribbon_work->now_tip, &climb_ribbon_work->flag);
    if (t->count) {
        climb_ribbon_work->base = climb_points[t->count - 1].base;
        climb_ribbon_work->tip = climb_points[t->count - 1].tip;
        for (k = 1; k < 5; k++) {
            part = (k << 12) / 4;
            rest = 0x1000 - part;
            climb_ribbon_work->mid_base.vx = (part * climb_ribbon_work->now_base.vx + climb_ribbon_work->base.vx * rest) >> 12;
            climb_ribbon_work->mid_base.vy = (part * climb_ribbon_work->now_base.vy + climb_ribbon_work->base.vy * rest) >> 12;
            climb_ribbon_work->mid_base.vz = (part * climb_ribbon_work->now_base.vz + climb_ribbon_work->base.vz * rest) >> 12;
            climb_ribbon_work->mid_tip.vx = (part * climb_ribbon_work->now_tip.vx + climb_ribbon_work->tip.vx * rest) >> 12;
            climb_ribbon_work->mid_tip.vy = (part * climb_ribbon_work->now_tip.vy + climb_ribbon_work->tip.vy * rest) >> 12;
            climb_ribbon_work->mid_tip.vz = (part * climb_ribbon_work->now_tip.vz + climb_ribbon_work->tip.vz * rest) >> 12;
            climb_ribbon_width(&climb_ribbon_work->mid_base, &climb_ribbon_work->mid_tip, 1000, &climb_ribbon_work->out);
            climb_points[t->count].base.vx = climb_ribbon_work->mid_base.vx + climb_ribbon_work->out.vx;
            climb_points[t->count].base.vy = climb_ribbon_work->mid_base.vy + climb_ribbon_work->out.vy;
            climb_points[t->count].base.vz = climb_ribbon_work->mid_base.vz + climb_ribbon_work->out.vz;
            climb_points[t->count].tip.vx = climb_ribbon_work->mid_tip.vx + climb_ribbon_work->out.vx * 2;
            climb_points[t->count].tip.vy = climb_ribbon_work->mid_tip.vy + climb_ribbon_work->out.vy * 2;
            climb_points[t->count].tip.vz = climb_ribbon_work->mid_tip.vz + climb_ribbon_work->out.vz * 2;
            s = (ClimbSegment *)&D_80162978[battle_task_start(climb_segment_task)];
            s->state = t->frame * 4 + k - 1;
            s->frame = 4 - k;
            s->point = &climb_points[t->count];
            t->count++;
        }
    } else {
        climb_points[t->count].base.vx = climb_ribbon_work->now_base.vx;
        climb_points[t->count].base.vy = climb_ribbon_work->now_base.vy;
        climb_points[t->count].base.vz = climb_ribbon_work->now_base.vz;
        climb_points[t->count].tip.vx = climb_ribbon_work->now_tip.vx;
        climb_points[t->count].tip.vy = climb_ribbon_work->now_tip.vy;
        climb_points[t->count].tip.vz = climb_ribbon_work->now_tip.vz;
        t->count++;
    }
    if (++t->frame >= 15)
        t->count = -1;
}

void climb_flash_task(void)
{
    ClimbFlash *t = (ClimbFlash *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x1800, t->dist);
    climb_flash.frame = t->frame;
    climb_packet = battle_draw_sprite_set(&climb_flash, D_801517C0->ot, 12, climb_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= climb_flash_frames[0])
        t->state = -1;
}

void climb_main_task(void)
{
    ClimbTask *t = (ClimbTask *)&D_80162978[D_8015169C];
    ClimbFlash *f;
    int i;

    if (D_80062D98)
        return;
    if (t->frame == 0x24)
        battle_fade_in(1);
    if (t->frame == 0x25) {
        f = (ClimbFlash *)&D_80162978[battle_task_start(climb_flash_task)];
        battle_matrix_relative(&D_800FA63C.m, &D_800FA6D8[climb_attacker].bones[0].m, &climb_flash_work->m);
        climb_flash_work->pos.vx = 0;
        climb_flash_work->pos.vy = 0;
        climb_flash_work->pos.vz = -500;
        ApplyMatrixSV(&climb_flash_work->m, &climb_flash_work->pos, &climb_flash_work->pos);
        f->pos.vx = climb_flash_work->pos.vx + climb_flash_work->m.t[0];
        f->pos.vy = climb_flash_work->pos.vy + climb_flash_work->m.t[1];
        f->pos.vz = climb_flash_work->pos.vz + climb_flash_work->m.t[2];
        f->dist = -1000;
        battle_fade_out(5);
        battle_sound(0x20, battle_pan_of(&f->pos), 0x12);
    }
    if (t->frame == 0x38) {
        f = (ClimbFlash *)&D_80162978[battle_task_start(climb_ribbon_task)];
        f->state = 0; /* the ribbon's count */
    }
    if (t->frame == 0x3B)
        battle_sound(0x20, battle_pan_of(&D_801518E4[climb_attacker].node.pos), 0x1B);
    if (t->frame == 0x4F) {
        for (i = 0; i < 10; i++) {
            if (climb_targets >> i & 1)
                battle_queue_target_hit(i);
        }
        t->state = -1;
    }
    t->frame++;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void climb_flip_task(void)
{
    ClimbTask *t = (ClimbTask *)&D_80162978[D_8015169C];

    climb_packet = climb_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void climb_begin(int targets, int attacker)
{
    battle_queue_tim(climb_texture, 0, 0, 0);
    climb_targets = targets;
    climb_attacker = attacker;
    battle_task_start(climb_flip_task);
    battle_task_start(climb_main_task);
}
