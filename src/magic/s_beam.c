/* MAGIC/S_BEAM.BIN: 0x801B0000-0x801B2308, then its texture, models, sprites, draw records and matrices, then the
 * packet buffers. A satellite beam: from frame 18 the screen tints blue while a lock-on sweeps the targets, one every 5
 * frames (a cross flies in from before the camera, shrinks onto the target, then corner brackets and a pair of rings
 * close on it), sound 0x246; at frame 90 a beam strikes each enemy slot 5 frames apart (the target's place, or a random
 * spot about the targets' middle where there is none): a column fades in, a glowing burst grows and spins, sparks fly,
 * flashes rise and a ring spreads, the hit queued; then for 33 frames columns strike at random about the middle. The
 * entry hands BATTLE.X a model file. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's sprite set (battle_draw_sprite_set), its colour as bytes. */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned char r, g, b, code;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

/* A file as loaded, LZS sections (BATTLE.X's). */
typedef struct {
    int count;
    int offsets[0];
} BattleSections;

/* A line as the cross writes it: its tag and colour as words. */
typedef struct {
    unsigned int tag, rgbc;
    short x0, y0, x1, y1;
} SbeamLine;

/* What the tasks share. The lock-on's state is the frame (of the sweep) it started at, kept to end them together. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v; /* where the cross flies to; a model's turn; a spark's speed; the rings' spread (vx, vy) */
    short target; /* -1 none */
    short size; /* a flash's or ring's size; a spark's spin about x */
    short dist; /* how far a column is pulled toward the camera; a spark's spin about y */
} SbeamTask;

int rsin(int a);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
void ReadGeomOffset(long *x, long *y);
long ReadGeomScreen(void);
MATRIX *TransposeMatrix(MATRIX *m0, MATRIX *m1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void AddPrim(void *ot, void *p);
int battle_count_targets(int mask);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
void battle_queue_tim(void *tim, short page, short x, short y);
void *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, void *p);
void battle_add_draw_mode(void *ot, unsigned short tpage);
void battle_square_matrix(MATRIX *m);

extern unsigned char s_beam_tim[]; /* the texture (a TIM) */
extern unsigned char s_beam_bracket_model[]; /* a bracket */
extern unsigned char s_beam_burst_model0[], s_beam_burst_model1[], s_beam_burst_ring_model[]; /* the burst's two layers and its ring */
extern BattleSections s_beam_model; /* the model file */
extern BattleDraw s_beam_bracket_draw; /* the brackets: flags 1, 2 mirror them */
extern MATRIX s_beam_bracket_matrix; /* the brackets' place and size */
extern BattleSpriteSet s_beam_rings_set; /* the closing rings */
extern MATRIX s_beam_rings_matrix; /* their place and size */
extern SVECTOR s_beam_cross_from; /* where the cross starts, before the camera */
extern TILE s_beam_tint[2]; /* the blue tint, a frame each */
extern BattleDraw s_beam_column_draw; /* a beam column */
extern BattleDraw s_beam_burst_draw; /* the burst */
extern SVECTOR s_beam_burst_ring_rot; /* the burst ring's turn */
extern BattleDraw s_beam_flash_draw; /* a rising flash */
extern MATRIX s_beam_flash_matrix; /* its place and size */
extern BattleSpriteSet s_beam_spark_set; /* a spark */
extern BattleDraw s_beam_ring_draw; /* the spreading ring */
extern MATRIX s_beam_ring_matrix; /* its place and size */
extern MATRIX *s_beam_ring_work; /* where the ring's matrix goes (the scratchpad) */
extern BattleDraw s_beam_stray_draw; /* a strike's column */
extern SVECTOR s_beam_middle; /* the targets' middle */
extern int s_beam_targets; /* the targets */
extern int s_beam_sweep_length; /* the sweep's length: 23 + 5 a target after the first */
extern unsigned char s_beam_packets[2][0x10000]; /* the packets of this frame and the last */
extern void *s_beam_packet; /* the next free packet */
extern int s_beam_tilt; /* the columns' tilt: away from the attacker */

void s_beam_cross_task(void);
void s_beam_brackets_task(void);
void s_beam_rings_task(void);
void s_beam_lock_task(void);
void s_beam_column_task(void);
void s_beam_burst_task(void);
void s_beam_flash_task(void);
void s_beam_flashes_task(void);
void s_beam_spark_task(void);
void s_beam_ring_task(void);
void s_beam_strike_task(void);
void s_beam_stray_column_task(void);
void s_beam_strays_task(void);
void s_beam_strike(int target, int arg);
void s_beam_begin(int targets, int attacker);

BattleSections *s_beam_start(int targets, int attacker)
{
    s_beam_begin(targets, attacker);
    return &s_beam_model;
}

/* The cross: flies from before the camera onto the target over 5 frames, shrinks over 5, then holds small until the
 * sweep ends. Two white lines in the screen's space. */
void s_beam_cross_task(void)
{
    SbeamTask *t = (SbeamTask *)&D_80162978[D_8015169C];
    SVECTOR *v = (SVECTOR *)0x1F800000;
    long *p = (long *)0x1F800008;
    long *flag = (long *)0x1F80000C;
    DVECTOR *sxy = (DVECTOR *)0x1F800010;
    SbeamLine *l;
    int f, k, size, lo, hi;

    if ((f = t->frame) < 5) {
        k = (f << 12) / 5;
        t->pos.vx = v->vx = (t->v.vx * k + t->pos.vx * (0x1000 - k)) >> 12;
        t->pos.vy = v->vy = (t->v.vy * k + t->pos.vy * (0x1000 - k)) >> 12;
        t->pos.vz = v->vz = (t->v.vz * k + t->pos.vz * (0x1000 - k)) >> 12;
        size = 0x140;
    } else if (f - 5 < 5) {
        v->vx = t->v.vx;
        v->vy = t->v.vy;
        v->vz = t->v.vz;
        size = (f - 5) * -304 / 5 + 0x140;
    } else if (t->state + f <= 64) {
        v->vx = t->v.vx;
        v->vy = t->v.vy;
        v->vz = t->v.vz;
        size = 16;
    } else {
        t->state = -1;
        return;
    }
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTransPers(v, (long *)sxy, p, flag);
    if (!(*flag & 0x60000)) {
        l = s_beam_packet;
        l->tag = 0x3000000;
        l->rgbc = 0x40FFFFFF;
        l->x0 = l->x1 = sxy->vx;
        lo = sxy->vy - size;
        if (lo < 0)
            lo = 0;
        l->y0 = lo;
        hi = sxy->vy + size;
        if (hi > 166)
            hi = 166;
        l->y1 = hi;
        AddPrim(&D_801517C0->tail[5], l++);
        l->tag = 0x3000000;
        l->rgbc = 0x40FFFFFF;
        l->y0 = l->y1 = sxy->vy;
        lo = sxy->vx - size;
        if (lo < 0)
            lo = 0;
        l->x0 = lo;
        hi = sxy->vx + size;
        if (hi > 320)
            hi = 320;
        l->x1 = hi;
        AddPrim(&D_801517C0->tail[5], l);
        s_beam_packet = l + 1;
    }
    if (!D_80062D98)
        t->frame++;
}

/* The brackets: four corners closing on the target over 5 frames, blinking at 7-12, held until the sweep ends. */
void s_beam_brackets_task(void)
{
    SbeamTask *t = (SbeamTask *)&D_80162978[D_8015169C];
    long *p = (long *)0x1F800000;
    long *flag = (long *)0x1F800004;
    DVECTOR *sxy = (DVECTOR *)0x1F800008;
    long *ofx = (long *)0x1F80000C;
    long *ofy = (long *)0x1F800010;
    int dx, dy, d;

    if (t->frame < 5) {
        dx = t->frame * -80 / 5 + 80;
        dy = t->frame * -60 / 5 + 60;
    } else if ((d = t->frame - 5) < 2) {
        dx = 0;
        dy = 0;
    } else if ((d = t->frame - 7) < 6) {
        dx = 0;
        if (d & 1) {
            if (!D_80062D98)
                t->frame++;
            return;
        }
        dy = 0;
    } else if (t->state + t->frame <= 64) {
        dx = 0;
        dy = 0;
    } else {
        t->state = -1;
        return;
    }
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTransPers(&t->pos, (long *)sxy, p, flag);
    if (!(*flag & 0x60000)) {
        ReadGeomOffset(ofx, ofy);
        sxy->vx -= *ofx;
        sxy->vy -= *ofy;
        s_beam_bracket_matrix.t[0] = (sxy->vx + dx) << 3;
        s_beam_bracket_matrix.t[1] = (sxy->vy - dy) << 3;
        s_beam_bracket_matrix.t[2] = ReadGeomScreen() << 3;
        s_beam_bracket_draw.flags = 0xA0;
        SetRotMatrix(&s_beam_bracket_matrix);
        SetTransMatrix(&s_beam_bracket_matrix);
        s_beam_packet = battle_draw_part(&s_beam_bracket_draw, &D_801517C0->tail[5], 0, s_beam_packet);
        s_beam_bracket_matrix.t[0] = (sxy->vx - dx) << 3;
        s_beam_bracket_draw.flags |= 1;
        SetTransMatrix(&s_beam_bracket_matrix);
        s_beam_packet = battle_draw_part(&s_beam_bracket_draw, &D_801517C0->tail[5], 0, s_beam_packet);
        s_beam_bracket_matrix.t[1] = (sxy->vy + dy) << 3;
        s_beam_bracket_draw.flags |= 2;
        SetRotMatrix(&s_beam_bracket_matrix);
        SetTransMatrix(&s_beam_bracket_matrix);
        s_beam_packet = battle_draw_part(&s_beam_bracket_draw, &D_801517C0->tail[5], 0, s_beam_packet);
        s_beam_bracket_matrix.t[0] = (sxy->vx + dx) << 3;
        s_beam_bracket_draw.flags &= ~1;
        SetRotMatrix(&s_beam_bracket_matrix);
        SetTransMatrix(&s_beam_bracket_matrix);
        s_beam_packet = battle_draw_part(&s_beam_bracket_draw, &D_801517C0->tail[5], 0, s_beam_packet);
    }
    if (!D_80062D98)
        t->frame++;
}

/* The rings: a pair spiralling in from their spread onto the target and shrinking over 5 frames, held until the
 * sweep ends. */
void s_beam_rings_task(void)
{
    SbeamTask *t = (SbeamTask *)&D_80162978[D_8015169C];
    DVECTOR *sxy = (DVECTOR *)0x1F800000;
    long *p = (long *)0x1F800004;
    long *flag = (long *)0x1F800008;
    long *ofx = (long *)0x1F80000C;
    long *ofy = (long *)0x1F800010;
    int f, dx, dy, a;

    if ((f = t->frame) < 5) {
        dx = t->v.vx + -t->v.vx * f / 5;
        dy = t->v.vy + -t->v.vy * f / 5;
        a = f << 11;
        dx -= rsin(a / 5) * 50 >> 12;
        s_beam_rings_matrix.m[0][0] = s_beam_rings_matrix.m[1][1] = s_beam_rings_matrix.m[2][2] = -a / 5 + 0x1000;
    } else if (t->state + f <= 64) {
        dx = 0;
        dy = 0;
        s_beam_rings_matrix.m[0][0] = s_beam_rings_matrix.m[1][1] = s_beam_rings_matrix.m[2][2] = 0x800;
    } else {
        t->state = -1;
        return;
    }
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTransPers(&t->pos, (long *)sxy, p, flag);
    if (!(*flag & 0x60000)) {
        ReadGeomOffset(ofx, ofy);
        sxy->vx -= *ofx;
        sxy->vy -= *ofy;
        s_beam_rings_matrix.t[0] = (sxy->vx + dx) << 3;
        s_beam_rings_matrix.t[1] = (sxy->vy + dy) << 3;
        s_beam_rings_matrix.t[2] = ReadGeomScreen() << 3;
        SetRotMatrix(&s_beam_rings_matrix);
        SetTransMatrix(&s_beam_rings_matrix);
        s_beam_rings_set.frame = 0;
        s_beam_packet = battle_draw_sprite_set(&s_beam_rings_set, &D_801517C0->tail[5], 0, s_beam_packet);
        s_beam_rings_matrix.t[0] = (sxy->vx - dx) << 3;
        s_beam_rings_matrix.t[1] = (sxy->vy - dy) << 3;
        SetTransMatrix(&s_beam_rings_matrix);
        s_beam_rings_set.frame = 1;
        s_beam_packet = battle_draw_sprite_set(&s_beam_rings_set, &D_801517C0->tail[5], 0, s_beam_packet);
    }
    if (!D_80062D98)
        t->frame++;
}

/* A target locked on: the cross at 0 (from before the camera), the brackets and rings at 5. */
void s_beam_lock_task(void)
{
    SbeamTask *t = (SbeamTask *)&D_80162978[D_8015169C];
    SbeamTask *c;
    MATRIX *m;
    SVECTOR *v;

    if (D_80062D98)
        return;
    v = (SVECTOR *)0x1F800020;
    if (!t->frame) {
        c = (SbeamTask *)&D_80162978[battle_task_start(s_beam_cross_task)];
        c->state = t->state + t->frame;
        m = (MATRIX *)0x1F800000;
        TransposeMatrix(&D_800FA63C.m, m);
        v->vx = s_beam_cross_from.vx - D_800FA63C.m.t[0];
        v->vy = s_beam_cross_from.vy - D_800FA63C.m.t[1];
        v->vz = s_beam_cross_from.vz - D_800FA63C.m.t[2];
        ApplyMatrixSV(m, v, &c->pos);
        c->v = t->pos;
    }
    if (t->frame == 5) {
        c = (SbeamTask *)&D_80162978[battle_task_start(s_beam_brackets_task)];
        c->state = t->state + t->frame;
        c->pos = t->pos;
    }
    if (t->frame == 5) {
        c = (SbeamTask *)&D_80162978[battle_task_start(s_beam_rings_task)];
        c->state = t->state + t->frame;
        c->pos = t->pos;
        c->v.vx = rand() % 40 + 80;
        c->v.vy = rand() % 30 + 60;
        t->state = -1;
    }
    t->frame++;
}

/* The sweep: tints the screen blue and locks on the next target every 5 frames (state the next to look at); 65
 * frames. */
void s_beam_sweep_task(void)
{
    SbeamTask *t = (SbeamTask *)&D_80162978[D_8015169C];
    SbeamTask *c;

    battle_add_draw_mode(&D_801517C0->tail[6], 0x20);
    AddPrim(&D_801517C0->tail[6], &s_beam_tint[D_800F8368]);
    battle_add_draw_mode(&D_801517C0->tail[6], 0x40);
    if (D_80062D98)
        return;
    if (s_beam_targets >= 1 << t->state && t->frame % 5 == 0) {
        while (!(s_beam_targets >> t->state & 1))
            t->state++;
        c = (SbeamTask *)&D_80162978[battle_task_start(s_beam_lock_task)];
        c->state = t->frame;
        battle_bone_position(t->state, D_801518E4[t->state].bone[0], &c->pos);
        t->state++;
    }
    if (t->frame > 64)
        t->state = -1;
    t->frame++;
}

/* A beam column: full for 10 frames, narrowing over 5, turned by v and drawn toward the camera by dist. */
void s_beam_column_task(void)
{
    SbeamTask *t = (SbeamTask *)&D_80162978[D_8015169C];
    MATRIX *m = (MATRIX *)0x1F800000;
    VECTOR *scale = (VECTOR *)0x1F800020;
    int d;

    if (t->frame < 10) {
        scale->vx = scale->vz = 0x800;
        scale->vy = 0x800;
    } else if ((d = t->frame - 10) < 5) {
        scale->vy = 0x800;
        scale->vx = scale->vz = d * -0x800 / 5 + 0x800;
    } else {
        t->state = -1;
        return;
    }
    RotMatrixYXZ(&t->v, m);
    m->t[0] = t->pos.vx;
    m->t[1] = t->pos.vy;
    m->t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, m, m);
    battle_square_matrix(m);
    ScaleMatrix(m, scale);
    VectorNormal((VECTOR *)m->t, scale);
    m->t[0] -= t->dist * scale->vx >> 12;
    m->t[1] -= t->dist * scale->vy >> 12;
    m->t[2] -= t->dist * scale->vz >> 12;
    SetRotMatrix(m);
    SetTransMatrix(m);
    s_beam_packet = battle_draw_part(&s_beam_column_draw, D_801517C0->ot, 12, s_beam_packet);
    if (!D_80062D98)
        t->frame++;
}

/* The burst at the target: grows for 20 frames, its core brightening from frame 5, its ring twice its size. */
void s_beam_burst_task(void)
{
    SbeamTask *t = (SbeamTask *)&D_80162978[D_8015169C];
    MATRIX *m = (MATRIX *)0x1F800000;
    VECTOR *scale = (VECTOR *)0x1F800020;
    MATRIX *cm = (MATRIX *)0x1F800030;

    if (t->frame < 5)
        s_beam_burst_draw.shade = 0;
    else if (t->frame - 5 < 15)
        s_beam_burst_draw.shade = ((t->frame - 5) << 12) / 15;
    else {
        t->state = -1;
        return;
    }
    scale->vx = scale->vy = scale->vz = (t->frame << 12) / 20;
    RotMatrixYXZ(&t->v, m);
    m->t[0] = t->pos.vx;
    m->t[1] = t->pos.vy;
    m->t[2] = t->pos.vz;
    ScaleMatrix(m, scale);
    CompMatrix(&D_800FA63C.m, m, cm);
    SetRotMatrix(cm);
    SetTransMatrix(cm);
    SetFarColor(0, 0, 0);
    s_beam_burst_draw.model = s_beam_burst_model0;
    s_beam_packet = battle_draw_part(&s_beam_burst_draw, D_801517C0->ot, 12, s_beam_packet);
    s_beam_burst_draw.model = s_beam_burst_model1;
    s_beam_packet = battle_draw_part(&s_beam_burst_draw, D_801517C0->ot, 12, s_beam_packet);
    RotMatrixYXZ(&s_beam_burst_ring_rot, m);
    scale->vx = scale->vy = scale->vz = scale->vx << 1;
    ScaleMatrix(m, scale);
    CompMatrix(&D_800FA63C.m, m, cm);
    SetRotMatrix(cm);
    s_beam_burst_draw.model = s_beam_burst_ring_model;
    s_beam_packet = battle_draw_part(&s_beam_burst_draw, D_801517C0->ot, 12, s_beam_packet);
    if (!D_80062D98)
        t->frame++;
}

/* A rising flash, sized by size, fading over 3 frames. */
void s_beam_flash_task(void)
{
    SbeamTask *t = (SbeamTask *)&D_80162978[D_8015169C];

    s_beam_flash_draw.shade = (t->frame << 12) / 3;
    s_beam_flash_matrix.m[0][0] = s_beam_flash_matrix.m[1][1] = s_beam_flash_matrix.m[2][2] = t->size;
    s_beam_flash_matrix.t[0] = t->pos.vx;
    s_beam_flash_matrix.t[1] = t->pos.vy;
    s_beam_flash_matrix.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &s_beam_flash_matrix, (MATRIX *)0x1F800000);
    SetRotMatrix((MATRIX *)0x1F800000);
    SetTransMatrix((MATRIX *)0x1F800000);
    SetFarColor(0, 0, 0);
    s_beam_packet = battle_draw_part(&s_beam_flash_draw, D_801517C0->ot, 12, s_beam_packet);
    if (!D_80062D98 && ++t->frame >= 3)
        t->state = -1;
}

/* Rises from the target 13 frames, a growing flash each frame (from frame 11 started part spent). */
void s_beam_flashes_task(void)
{
    SbeamTask *t = (SbeamTask *)&D_80162978[D_8015169C];
    SbeamTask *c;

    if (D_80062D98)
        return;
    c = (SbeamTask *)&D_80162978[battle_task_start(s_beam_flash_task)];
    c->pos = t->pos;
    c->size = t->frame * 0xC00 / 13 + 0x400;
    if (t->frame > 10)
        c->frame = t->frame - 10;
    t->pos.vy -= 100;
    if (++t->frame >= 13)
        t->state = -1;
}

/* A spark: tumbling, flying out, slowing and falling; fades from frame 10, 15 frames. */
void s_beam_spark_task(void)
{
    SbeamTask *t = (SbeamTask *)&D_80162978[D_8015169C];
    MATRIX *m = (MATRIX *)0x1F800000;
    SVECTOR *rot = (SVECTOR *)0x1F800020;
    int d;

    if ((d = t->frame) < 10)
        *(unsigned int *)&s_beam_spark_set.r = 0x2C808080;
    else if ((d -= 10) < 5) {
        s_beam_spark_set.code = 0x2E;
        s_beam_spark_set.r = s_beam_spark_set.g = s_beam_spark_set.b = d * -0x80 / 5 + 0x80;
    } else {
        t->state = -1;
        return;
    }
    rot->vx = t->frame * t->size;
    rot->vy = t->frame * t->dist;
    rot->vz = 0;
    RotMatrixYXZ(rot, m);
    m->t[0] = t->pos.vx;
    m->t[1] = t->pos.vy;
    m->t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, m, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    s_beam_packet = battle_draw_sprite_set(&s_beam_spark_set, D_801517C0->ot, 12, s_beam_packet);
    if (!D_80062D98) {
        t->frame++;
        t->pos.vx += t->v.vx;
        t->pos.vy += t->v.vy;
        t->pos.vz += t->v.vz;
        t->v.vx = t->v.vx * 15 >> 4;
        t->v.vy = (t->v.vy * 15 >> 4) + 60;
        t->v.vz = t->v.vz * 15 >> 4;
    }
}

/* The ring spreading on the ground, sized by size, fading, 10 frames. */
void s_beam_ring_task(void)
{
    SbeamTask *t = (SbeamTask *)&D_80162978[D_8015169C];
    int k;

    k = (t->frame << 12) / 10;
    s_beam_ring_draw.shade = (-(k << 7) >> 12) + 0x80;
    k = (k * 7 << 9 >> 12) + 0x200;
    s_beam_ring_matrix.m[0][0] = s_beam_ring_matrix.m[1][1] = s_beam_ring_matrix.m[2][2] = t->size * k >> 12;
    s_beam_ring_matrix.t[0] = t->pos.vx;
    s_beam_ring_matrix.t[1] = 0;
    s_beam_ring_matrix.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &s_beam_ring_matrix, s_beam_ring_work);
    SetRotMatrix(s_beam_ring_work);
    SetTransMatrix(s_beam_ring_work);
    s_beam_packet = battle_draw_part(&s_beam_ring_draw, &D_801517C0->ot[4095], 0, s_beam_packet);
    if (!D_80062D98 && ++t->frame >= 10)
        t->state = -1;
}

/* A strike: the column at 0; at 1 the burst, the rising flashes, 15 sparks, the ring and the hit. */
void s_beam_strike_task(void)
{
    SbeamTask *t = (SbeamTask *)&D_80162978[D_8015169C];
    SbeamTask *c;
    SVECTOR *v;
    MATRIX *m;
    int i;

    if (D_80062D98)
        return;
    m = (MATRIX *)0x1F800008;
    v = (SVECTOR *)0x1F800000;
    if (!t->frame) {
        c = (SbeamTask *)&D_80162978[battle_task_start(s_beam_column_task)];
        c->pos = t->pos;
        c->pos.vy = 0;
        c->v.vy = 0;
        c->v.vz = 0;
        c->dist = -1000;
        c->v.vx = s_beam_tilt;
    }
    if (t->frame == 1) {
        c = (SbeamTask *)&D_80162978[battle_task_start(s_beam_burst_task)];
        c->pos = t->pos;
        c->v.vx = 0;
        c->v.vy = 0;
        c->v.vz = 0;
        c = (SbeamTask *)&D_80162978[battle_task_start(s_beam_flashes_task)];
        c->pos = t->pos;
        for (i = 0; i < 15; i++) {
            c = (SbeamTask *)&D_80162978[battle_task_start(s_beam_spark_task)];
            c->pos = t->pos;
            v->vx = 0;
            v->vy = rand() & 0xFFF;
            v->vz = -((rand() & 0x1FF) + 0x200);
            RotMatrixYXZ(v, m);
            v->vx = rand() % 300 + 500;
            v->vy = 0;
            v->vz = 0;
            ApplyMatrixSV(m, v, &c->v);
            c->size = rand() & 0x3F;
            c->dist = rand() & 0x3F;
        }
        c = (SbeamTask *)&D_80162978[battle_task_start(s_beam_ring_task)];
        c->pos = t->pos;
        c->size = 0x2000;
        if (t->target != -1)
            battle_queue_target_hit(t->target);
        t->state = -1;
    }
    t->frame++;
}

/* A column striking about the middle: thin for 5 frames, thinning to nothing over 5. */
void s_beam_stray_column_task(void)
{
    SbeamTask *t = (SbeamTask *)&D_80162978[D_8015169C];
    MATRIX *m = (MATRIX *)0x1F800000;
    VECTOR *scale = (VECTOR *)0x1F800020;
    int d;

    if (t->frame < 5) {
        scale->vx = scale->vz = 0x200;
        scale->vy = 0x800;
    } else if ((d = t->frame - 5) < 5) {
        scale->vy = 0x800;
        scale->vx = scale->vz = d * -0x200 / 5 + 0x200;
    } else {
        t->state = -1;
        return;
    }
    RotMatrixYXZ(&t->v, m);
    m->t[0] = t->pos.vx;
    m->t[1] = t->pos.vy;
    m->t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, m, m);
    battle_square_matrix(m);
    ScaleMatrix(m, scale);
    VectorNormal((VECTOR *)m->t, scale);
    m->t[0] -= t->dist * scale->vx >> 12;
    m->t[1] -= t->dist * scale->vy >> 12;
    m->t[2] -= t->dist * scale->vz >> 12;
    SetRotMatrix(m);
    SetTransMatrix(m);
    s_beam_packet = battle_draw_part(&s_beam_stray_draw, D_801517C0->ot, 12, s_beam_packet);
    if (!D_80062D98)
        t->frame++;
}

/* After the strikes: every 3 frames a column and a ring at random within 3000 of the middle; 33 frames. */
void s_beam_strays_task(void)
{
    SbeamTask *t = (SbeamTask *)&D_80162978[D_8015169C];
    SbeamTask *c, *r;

    if (D_80062D98)
        return;
    if (t->frame % 3 == 0) {
        c = (SbeamTask *)&D_80162978[battle_task_start(s_beam_stray_column_task)];
        c->pos.vx = s_beam_middle.vx + (rand() % 6000 - 3000);
        c->pos.vy = 0;
        c->pos.vz = s_beam_middle.vz + (rand() % 6000 - 3000);
        c->dist = -300;
        c->v.vx = s_beam_tilt;
        c->v.vy = 0;
        c->v.vz = 0;
        r = (SbeamTask *)&D_80162978[battle_task_start(s_beam_ring_task)];
        r->pos = c->pos;
        r->size = 0x800;
    }
    if (++t->frame > 32)
        t->state = -1;
}

/* An enemy slot's strike: at the target on its ground, or at random about the middle where it isn't a target. */
void s_beam_strike(int target, int arg)
{
    SbeamTask *t = (SbeamTask *)&D_80162978[battle_task_start(s_beam_strike_task)];

    if (s_beam_targets >> target & 1) {
        battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
        t->pos.vy = 0;
        t->dist = D_801518E4[target].size;
        t->target = target;
    } else {
        t->pos.vx = s_beam_middle.vx + (rand() % 6000 - 3000);
        t->pos.vy = 0;
        t->pos.vz = s_beam_middle.vz + (rand() % 6000 - 3000);
        t->dist = 1000;
        t->target = -1;
    }
}

/* The timeline: the sweep and sound 0x246 at 18, the strikes at 90. */
void s_beam_timeline_task(void)
{
    SbeamTask *t = (SbeamTask *)&D_80162978[D_8015169C];

    if (D_80062D98)
        return;
    if (t->frame == 18) {
        ((SbeamTask *)&D_80162978[battle_task_start(s_beam_sweep_task)])->state = 0;
        battle_sound(0x20, 0x40, 0x246);
    }
    if (t->frame == 90) {
        battle_each_target(0x3F0, 0, 5, s_beam_strike);
        battle_task_start(s_beam_strays_task);
        t->state = -1;
    }
    t->frame++;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void s_beam_flip_task(void)
{
    SbeamTask *t = (SbeamTask *)&D_80162978[D_8015169C];

    s_beam_packet = s_beam_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void s_beam_begin(int targets, int attacker)
{
    s_beam_targets = targets;
    s_beam_sweep_length = (battle_count_targets(targets) - 1) * 5 + 23;
    battle_targets_middle(targets, &s_beam_middle);
    battle_queue_tim(s_beam_tim, 0, 0, 0);
    battle_task_start(s_beam_flip_task);
    battle_task_start(s_beam_timeline_task);
    s_beam_tilt = D_801518E4[attacker].node.rot.vy + 0x400 < 0x800 ? -0x100 : 0x100;
}
