/* MAGIC/TIMEDMG.BIN: 0x801B0000-0x801B1834, then its TIM, sprites and tables to 0x801B31E8, and past the file the
 * lens's mesh, its packet buffers. A lens on the first target: each frame the screen around it is copied to VRAM
 * (0x300, 0) and laid back as a disc of 16x16 textured quads; the disc bulges, then ripples. Four rings of sparks
 * turn about it and a clock face with two hands spins (sound 0x181); the hit lands at frame 39. GCC 2.6.3, ASPSX
 * 2.21, -G0, MASPSXFLAGS=--expand-div. */

#include "magic.h"

/* battle_draw_sprite_set's set (battle_scene.c's BattleSpriteSet), its colour a byte at a time too. */
typedef struct {
    unsigned char *data;
    union {
        unsigned int rgbc;
        struct {
            unsigned char r, g, b, code;
        } c;
    } col;
    unsigned short frame, clut;
} TimedmgSprites;

/* libgpu's DR_MOVE: a VRAM copy from (sx, sy) to (dx, dy). */
typedef struct {
    unsigned int tag;
    unsigned int code[2];
    short sx, sy, dx, dy, w, h;
} DR_MOVE;

/* Every task of the file: the main task's state is its target; the rings turn by rot. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR rot;
} TimedmgTask;

/* A quad of the lens: its four corners in the grid, and its packet for each frame. */
typedef struct {
    DVECTOR *v[4];
    POLY_FT4 poly[2];
} TimedmgQuad;

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_ease_start(int to, int n);
int battle_pan_of(SVECTOR *v);
void *battle_draw_sprite_set(TimedmgSprites *set, unsigned int *ot, int shift, void *p);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
long ReadGeomScreen(void);
void ReadGeomOffset(long *x, long *y);
int SquareRoot0(int a);
int rsin(int a);
int rcos(int a);
void SetPolyF3(void *p);
void SetDrawMove(DR_MOVE *p); /* this libgpu's: the header and the command only */
void CatPrim(void *p0, void *p1);
void AddPrims(void *ot, void *p0, void *p1);

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the fog's colour */

extern unsigned char timedmg_tim[]; /* the TIM */
extern unsigned char timedmg_clock_frames[]; /* the clock's frames */
extern unsigned char timedmg_spark_frame[]; /* the spark's frame */
extern short timedmg_copy_side;           /* the copied square's side, less 1 */
extern int timedmg_lens_radius;            /* the lens's radius on screen, the texture's offset too */
extern MATRIX timedmg_lens_matrix;         /* the lens is projected with */
extern TimedmgSprites timedmg_spark; /* a spark */
extern MATRIX timedmg_spark_matrix;         /* the sparks' scale */
extern TimedmgSprites timedmg_clock; /* the clock */
extern VECTOR timedmg_clock_face_scale;         /* the clock's face */
extern VECTOR timedmg_clock_hand_scale;         /* its hand */
extern TimedmgQuad timedmg_quads[16][16];    /* past the file: the lens's quads */
extern DVECTOR timedmg_grid[17][16];        /* the grid, rings out from the middle, about it */
extern int timedmg_grid_weight[17][16];            /* each point's depth weight: 1 in the middle, 0 on the rim */
extern DVECTOR timedmg_target_xy;                /* the target on screen */
extern POLY_F3 timedmg_fans[2][16];         /* black fans, per frame */
extern DR_MOVE timedmg_moves[2];             /* the screen's square copied to VRAM, per frame */
extern unsigned char timedmg_packets[2][0x10000]; /* the packets of this frame and the last */
extern void *timedmg_packet;                  /* the next free packet */
extern int timedmg_targets;                    /* the targets */

void timedmg_begin(int targets);

void timedmg_start(int targets, int arg)
{
    timedmg_begin(targets);
}

/* Projects pos and keeps it a radius inside the screen. */
void timedmg_project(SVECTOR *pos, DVECTOR *out)
{
    long p, flag;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTransPers(pos, (long *)out, &p, &flag);
    if (out->vx < timedmg_lens_radius)
        out->vx = timedmg_lens_radius;
    else if (out->vx > 319 - timedmg_lens_radius)
        out->vx = 319 - timedmg_lens_radius;
    if (out->vy < timedmg_lens_radius)
        out->vy = timedmg_lens_radius;
    else if (out->vy > 166 - timedmg_lens_radius)
        out->vy = 166 - timedmg_lens_radius;
}

/* Lays this frame's lens at (x, y): the quads, the fans and the copy of the screen under it. */
void timedmg_lens_draw(int x, int y)
{
    int i, j;

    for (i = 0; i < 16; i++) {
        for (j = 0; j < 16; j++) {
            timedmg_quads[i][j].poly[D_800F8368].x0 = timedmg_quads[i][j].v[0]->vx + x;
            timedmg_quads[i][j].poly[D_800F8368].y0 = timedmg_quads[i][j].v[0]->vy + y;
            timedmg_quads[i][j].poly[D_800F8368].x1 = timedmg_quads[i][j].v[1]->vx + x;
            timedmg_quads[i][j].poly[D_800F8368].y1 = timedmg_quads[i][j].v[1]->vy + y;
            timedmg_quads[i][j].poly[D_800F8368].x2 = timedmg_quads[i][j].v[2]->vx + x;
            timedmg_quads[i][j].poly[D_800F8368].y2 = timedmg_quads[i][j].v[2]->vy + y;
            timedmg_quads[i][j].poly[D_800F8368].x3 = timedmg_quads[i][j].v[3]->vx + x;
            timedmg_quads[i][j].poly[D_800F8368].y3 = timedmg_quads[i][j].v[3]->vy + y;
        }
    }
    /* The game turns these by j, left at 16 by the loop above: every fan is a line. */
    for (i = 0; i < 16; i++) {
        timedmg_fans[D_800F8368][i].x0 = x;
        timedmg_fans[D_800F8368][i].y0 = y;
        timedmg_fans[D_800F8368][i].x1 = (rsin(j << 8) * timedmg_lens_radius >> 12) + x;
        timedmg_fans[D_800F8368][i].y1 = (rcos(j << 8) * timedmg_lens_radius >> 12) + y;
        timedmg_fans[D_800F8368][i].x2 = (rsin((j + 1) << 8) * timedmg_lens_radius >> 12) + x;
        timedmg_fans[D_800F8368][i].y2 = (rcos((j + 1) << 8) * timedmg_lens_radius >> 12) + y;
    }
    AddPrims(&D_801517C0->tail[6], &timedmg_quads[0][0].poly[D_800F8368], &timedmg_quads[15][15].poly[D_800F8368]);
    AddPrims(&D_801517C0->tail[6], &timedmg_fans[D_800F8368][0], &timedmg_fans[D_800F8368][15]);
    SetDrawMove(&timedmg_moves[D_800F8368]);
    timedmg_moves[D_800F8368].sx = x - timedmg_lens_radius;
    timedmg_moves[D_800F8368].sy = y - timedmg_lens_radius + (D_800F8368 ^ 1) * 240;
    AddPrim(&D_801517C0->tail[6], &timedmg_moves[D_800F8368]);
}

/* Sets the grid's screen points: pushed toward the eye by pull x each point's weight, then, with wave, rippled out
 * from the middle by phase. */
void timedmg_lens_warp(int pull, int phase, int wave)
{
    SVECTOR *v = (SVECTOR *)0x1F800000; /* the scratchpad */
    DVECTOR *s = (DVECTOR *)0x1F800008;
    long ofx, ofy, p, flag;
    int i, j, r, k;

    timedmg_lens_matrix.t[2] = ReadGeomScreen() * 4;
    ReadGeomOffset(&ofx, &ofy);
    SetRotMatrix(&timedmg_lens_matrix);
    SetTransMatrix(&timedmg_lens_matrix);
    for (i = 0; i < 16; i++) {
        r = i * timedmg_lens_radius / 16;
        for (j = 0; j < 16; j++) {
            v->vx = r * rsin(j << 8) >> 12;
            v->vy = r * rcos(j << 8) >> 12;
            v->vz = pull * timedmg_grid_weight[i][j] >> 12;
            RotTransPers(v, (long *)s, &p, &flag);
            if (wave) {
                s->vx -= ofx;
                s->vy -= ofy;
                k = (rsin(SquareRoot0(s->vx * s->vx + s->vy * s->vy) * 100 + phase) * wave >> 12) + 0x1000;
                s->vx = (s->vx * k >> 12) + ofx;
                s->vy = (s->vy * k >> 12) + ofy;
            }
            timedmg_grid[i][j].vx = s->vx - ofx;
            timedmg_grid[i][j].vy = s->vy - ofy;
        }
    }
}

/* Builds the lens: the grid and its weights, the quads chained per frame, the fans and the copies. */
void timedmg_lens_build(void)
{
    TimedmgQuad *q;
    int i, j, k, r, w;

    for (i = 0; i < 17; i++) {
        r = i * timedmg_lens_radius / 16;
        w = ((timedmg_lens_radius - r) << 12) / timedmg_lens_radius;
        w = w * w >> 12;
        for (j = 0; j < 16; j++) {
            timedmg_grid[i][j].vx = r * rsin(j << 8) >> 12;
            timedmg_grid[i][j].vy = r * rcos(j << 8) >> 12;
            timedmg_grid_weight[i][j] = w;
        }
    }
    for (i = 0; i < 16; i++) {
        for (j = 0; j < 16; j++) {
            q = &timedmg_quads[i][j];
            q->v[0] = &timedmg_grid[i][j];
            q->v[1] = &timedmg_grid[i][(j + 1) % 16];
            q->v[2] = &timedmg_grid[i + 1][j];
            q->v[3] = &timedmg_grid[i + 1][(j + 1) % 16];
            for (k = 0; k < 2; k++) {
                SetPolyFT4(&q->poly[k]);
                q->poly[k].u0 = q->v[0]->vx + timedmg_lens_radius;
                q->poly[k].v0 = q->v[0]->vy + timedmg_lens_radius;
                q->poly[k].u1 = q->v[1]->vx + timedmg_lens_radius;
                q->poly[k].v1 = q->v[1]->vy + timedmg_lens_radius;
                q->poly[k].u2 = q->v[2]->vx + timedmg_lens_radius;
                q->poly[k].v2 = q->v[2]->vy + timedmg_lens_radius;
                q->poly[k].u3 = q->v[3]->vx + timedmg_lens_radius;
                q->poly[k].v3 = q->v[3]->vy + timedmg_lens_radius;
                q->poly[k].r0 = q->poly[k].g0 = q->poly[k].b0 = 0x80;
                q->poly[k].tpage = 0x10C;
                if (i || j)
                    CatPrim(&q[-1].poly[k], &q->poly[k]);
            }
        }
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 16; j++) {
            SetPolyF3(&timedmg_fans[i][j]);
            timedmg_fans[i][j].r0 = timedmg_fans[i][j].g0 = timedmg_fans[i][j].b0 = 0;
            if (j)
                CatPrim(&timedmg_fans[i][j - 1], &timedmg_fans[i][j]);
        }
        SetDrawMove(&timedmg_moves[i]);
        timedmg_moves[i].dx = 0x300;
        timedmg_moves[i].dy = 0;
        timedmg_moves[i].w = timedmg_moves[i].h = timedmg_copy_side + 1;
    }
}

/* The lens, 50 frames: bulges over 10, holds 5, flattens over 5 as the ripple grows, ripples 15, the ripple dies
 * over 10. */
void timedmg_lens_task(void)
{
    TimedmgTask *t = (TimedmgTask *)&D_80162978[D_8015169C];
    int f = t->frame;
    int frame = f;
    int pull, phase, wave;

    if (f < 10) {
        pull = f * 150;
        phase = 0;
        wave = 0;
    } else if ((f -= 10) < 5) {
        pull = 1500;
        phase = 0;
        wave = 0;
    } else if ((f -= 5) < 5) {
        pull = -1500 * f / 5 + 1500;
        phase = -frame << 9;
        wave = (f << 9) / 5;
    } else if ((f -= 5) < 15) {
        pull = 0;
        phase = -frame << 9;
        wave = 0x200;
    } else if ((f -= 15) < 10) {
        pull = 0;
        phase = -frame << 9;
        wave = -(f << 9) / 10 + 0x200;
    } else {
        t->state = -1;
        return;
    }
    timedmg_lens_warp(pull, phase, wave);
    timedmg_lens_draw(timedmg_target_xy.vx, timedmg_target_xy.vy);
    if (!D_80062D98)
        t->frame++;
}

/* A ring of 16 sparks about the lens, turning by rot: grows and fades in over 10 frames, holds 25, widens and fades
 * over 10. */
void timedmg_ring_task(void)
{
    SVECTOR *v = (SVECTOR *)0x1F800008; /* the scratchpad */
    MATRIX *m = (MATRIX *)0x1F800010;
    DVECTOR *s = (DVECTOR *)0x1F800030;
    MATRIX *at = (MATRIX *)0x1F800034;
    TimedmgTask *t = (TimedmgTask *)&D_80162978[D_8015169C];
    long ofx, ofy, p, flag;
    int f = t->frame;
    int i, radius;

    if (f < 10) {
        radius = f * 100;
        timedmg_spark.col.c.r = timedmg_spark.col.c.g = timedmg_spark.col.c.b = (f << 7) / 10;
    } else if ((f -= 10) < 25) {
        radius = 1000;
        timedmg_spark.col.c.r = timedmg_spark.col.c.g = timedmg_spark.col.c.b = 0x80;
    } else if ((f -= 25) < 10) {
        radius = f * 400 + 1000;
        timedmg_spark.col.c.r = timedmg_spark.col.c.g = timedmg_spark.col.c.b = -(f << 7) / 10 + 0x80;
    } else {
        t->state = -1;
        return;
    }
    ReadGeomOffset(&ofx, &ofy);
    RotMatrixYXZ(&t->rot, m);
    m->t[0] = 0;
    m->t[1] = 0;
    m->t[2] = ReadGeomScreen() * 5;
    for (i = 0; i < 16; i++) {
        SetRotMatrix(m);
        SetTransMatrix(m);
        v->vx = rsin(i << 8) * radius >> 12;
        v->vy = rsin(i << 10) * radius >> 15;
        v->vz = rcos(i << 8) * radius >> 12;
        RotTransPers(v, (long *)s, &p, &flag);
        at->t[0] = s->vx - ofx + (timedmg_target_xy.vx - ofx) * 5;
        at->t[1] = s->vy - ofy + (timedmg_target_xy.vy - ofy) * 5;
        at->t[2] = m->t[2];
        SetRotMatrix(&timedmg_spark_matrix);
        SetTransMatrix(at);
        timedmg_packet = battle_draw_sprite_set(&timedmg_spark, &D_801517C0->tail[6], 0, timedmg_packet);
    }
    if (D_80062D98)
        return;
    if (t->frame < 35) {
        t->rot.vx += 16;
        t->rot.vy += 0xC0;
        t->rot.vz += 64;
    }
    t->frame++;
}

/* The clock over the lens: its face turns a step a frame, its hand a sixth as fast; fades in over 10 frames, holds
 * 25, fades over 10. */
void timedmg_clock_task(void)
{
    MATRIX *m = (MATRIX *)0x1F800000; /* the scratchpad */
    SVECTOR *rot = (SVECTOR *)0x1F800020;
    TimedmgTask *t = (TimedmgTask *)&D_80162978[D_8015169C];
    long ofx, ofy;
    int f = t->frame;

    if (f < 10) {
        timedmg_clock.col.c.code = 0x2E;
        timedmg_clock.col.c.r = timedmg_clock.col.c.g = timedmg_clock.col.c.b = (f << 7) / 10;
    } else if ((f -= 10) < 25) {
        timedmg_clock.col.rgbc = 0x2C808080;
    } else if ((f -= 25) < 10) {
        timedmg_clock.col.c.code = 0x2E;
        timedmg_clock.col.c.r = timedmg_clock.col.c.g = timedmg_clock.col.c.b = -(f << 7) / 10 + 0x80;
    } else {
        t->state = -1;
        return;
    }
    ReadGeomOffset(&ofx, &ofy);
    rot->vx = 0;
    rot->vy = 0;
    rot->vz = t->frame * 256;
    RotMatrixYXZ(rot, m);
    ScaleMatrix(m, &timedmg_clock_face_scale);
    m->t[0] = (timedmg_target_xy.vx - ofx) * 4;
    m->t[1] = (timedmg_target_xy.vy - ofy) * 4;
    m->t[2] = ReadGeomScreen() * 4;
    SetRotMatrix(m);
    SetTransMatrix(m);
    timedmg_packet = battle_draw_sprite_set(&timedmg_clock, &D_801517C0->tail[5], 0, timedmg_packet);
    rot->vz = rot->vz / 12;
    RotMatrixYXZ(rot, m);
    ScaleMatrix(m, &timedmg_clock_hand_scale);
    SetRotMatrix(m);
    timedmg_packet = battle_draw_sprite_set(&timedmg_clock, &D_801517C0->tail[5], 0, timedmg_packet);
    if (!D_80062D98)
        t->frame++;
}

/* The target's task: dims the stage to black, starts the lens, the rings and the clock at frame 4, the hit at 39. */
void timedmg_target_task(void)
{
    TimedmgTask *t = (TimedmgTask *)&D_80162978[D_8015169C];
    TimedmgTask *n;
    int i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        battle_ease_start(0x400, 4);
        D_800F5B70 = D_800F5B71 = D_800F5B72 = 0;
    }
    if (t->frame == 4) {
        n = (TimedmgTask *)&D_80162978[battle_task_start(timedmg_lens_task)];
        n->pos = t->pos;
        for (i = 0; i < 4; i++) {
            n = (TimedmgTask *)&D_80162978[battle_task_start(timedmg_ring_task)];
            n->state = 0;
            n->rot.vy = 0;
            n->rot.vx = 0;
            n->rot.vz = i << 9;
            n->pos = t->pos;
        }
        battle_task_start(timedmg_clock_task);
        battle_sound(0x20, battle_pan_of(&t->pos), 0x181);
    }
    if (t->frame == 39) {
        battle_queue_target_hit(t->state);
        t->state = -1;
    }
    t->frame++;
}

/* Swaps the packet buffers each frame and follows the target on screen; at the end eases the stage back. */
void timedmg_flip_task(void)
{
    TimedmgTask *t = (TimedmgTask *)&D_80162978[D_8015169C];

    timedmg_project(&t->pos, &timedmg_target_xy);
    timedmg_packet = timedmg_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2) {
        battle_ease_start(0, 4);
        t->state = -1;
    }
}

/* The lens goes on the first target only. */
void timedmg_begin(int targets)
{
    TimedmgTask *t;
    SVECTOR pos;
    int i;

    battle_queue_tim(timedmg_tim, 0, 0, 0);
    timedmg_targets = targets;
    for (i = 0; i < 10; i++) {
        if (targets >> i & 1) {
            battle_bone_position(i, D_801518E4[i].bone[0], &pos);
            break;
        }
    }
    timedmg_lens_build();
    t = (TimedmgTask *)&D_80162978[battle_task_start(timedmg_flip_task)];
    t->pos = pos;
    t = (TimedmgTask *)&D_80162978[battle_task_start(timedmg_target_task)];
    t->state = i;
    t->pos = pos;
}
