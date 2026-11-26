/* MAGIC/GARYU.BIN: 0x801B0000-0x801B381C, then its texture, models and sprites, its records and pools, its quads to
 * 0x801DEBD4. A summon-like effect in two calls. The first (garyu_start): a ring opens before the attacker (sound
 * 0x130) and flashes, then a dragon of 16 rings of quads rises from there, swaying and growing as it flies to the
 * targets' middle, motes swirling out under it and rocks thrown up; on frame 60 each target is lifted and spun (with
 * every actor standing on its spot), then dropped back in a spray of motes (sound 0xA6); hits at 95 and the effect
 * waits. The second (garyu_again) lets it go on: hits again at 110 and ends at 120 (or at once when the targets are
 * the attacker alone). Sound 0x182 at 53. GCC 2.7.2 (2.6.3 narrows and allocates differently), ASPSX 2.21, -G0, its divides checked
 * (--expand-div). */

#include "magic.h"

/* A flipbook as battle_draw_sprite_set draws it, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} GaryuSprites;

/* A ring of the dragon's body: its centre, its turn, its radius. */
typedef struct {
    SVECTOR pos;
    short rx, ry, rz, padE;
    int radius;
} GaryuSegment;

/* The scratchpad as the body's drawing uses it: a ring's centre, the points of the last ring and this one, the
 * projected depth. */
typedef struct {
    SVECTOR center;
    int pad8[2];
    SVECTOR points[2][16];
    long z, p, flag;
} GaryuBodyScratch;

/* The scratchpad as the body's sway uses it: a vector, the turn's matrix. */
typedef struct {
    SVECTOR v;
    int pad8[4];
    MATRIX m;
} GaryuSwayScratch;

/* A mote of the pools (the dragon's, a target's spray). */
typedef struct {
    short active, frame;
    SVECTOR pos;
    SVECTOR vel;
    short pad14, size;
} GaryuMote;

/* The actors standing on a target's spot, lifted with it; wait: the target's lift's delay, -1 none yet. */
typedef struct {
    short wait, count;
    int others[10];
} GaryuPile;

/* garyu_hold_task: holds the effect open until a bit of garyu_flags, then 6 frames. */
typedef struct {
    short state, frame;
    short pad4[12];
    short mask;
} GaryuHold;

/* The main task, the dragon (pos and vel, an eighth of vel lost a frame), a rock (falling by fall, a turn about x
 * and z, a model of 3), the ring and the flash (scale, grow, shrink), a spark (pos, vel, size). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short scale, grow, x18, shrink, size, model;
} GaryuTask;

/* A rock's view of the same record: vel.vy its fall, its turns. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC, fall, pad10[2];
    short rx, rx_step, rz, rz_step;
    short scale, model;
} GaryuRock;

/* A spray: count motes a frame for frames frames, around pos at radius + [0, radius_range), flying out at speed +
 * [0, speed_range), their size from size; the pool of actor. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short speed, speed_range, size, pad12;
    short radius, radius_range;
    short frames, count;
    short actor;
} GaryuSpray;

/* A target's lift: after wait frames it is hidden (with its pile) and rises, rise growing by a sixth a frame, spinning;
 * from frame 35 it falls back to base by fall a frame; at 45 all is put back and a spray thrown (unless hurt). */
typedef struct {
    short state, frame;
    short pad4, rise, pad8, fall;
    short spin, spin_step;
    short pad10[2];
    short actor, wait, base, hurt, count;
} GaryuLift;

/* An actor's matrix (0x40 bytes a record). */
typedef struct {
    MATRIX m;
    unsigned char pad20[0x20];
} BattleActorMatrix;
extern BattleActorMatrix D_800FA6E0[];

#define DRAW ((BattleDraw *)0x1F800000) /* the scratchpad */

extern short D_801590D4; /* the battle task running (D_801621F0) */
extern short D_80163C78; /* how many battle tasks run */
extern short D_80161DE8; /* actors with hit flag 4, a bit each */

extern unsigned char garyu_texture[]; /* the texture; its room is the packets once queued */
extern unsigned char garyu_flash_model[], garyu_ring_model[]; /* the flash's and the ring's models */
extern unsigned char garyu_result[]; /* what garyu_start hands BATTLE.X */
extern void *garyu_rock_models[3]; /* the rocks' models */
extern int garyu_quad_set; /* which of the quads' two sets */
extern GaryuBodyScratch *garyu_body_scratch;
extern SVECTOR garyu_head_turn; /* the head's turn */
extern SVECTOR garyu_head_wobble; /* its wobble's angles */
extern GaryuSwayScratch *garyu_sway_scratch;
extern MATRIX garyu_place; /* where the dragon is */
extern GaryuSprites garyu_mote_sprites; /* a mote of the dragon */
extern GaryuSprites garyu_spray_sprites; /* a mote of a spray */
extern GaryuSprites garyu_spark_sprites; /* a spark */
extern int garyu_flash_scales[4]; /* the flash's scale by frame */
extern unsigned char *garyu_packets; /* the packets' base */
extern void *garyu_packet; /* the next free packet */
extern int *garyu_flip; /* the packet task's record: -1 into its first word ends it */
extern unsigned int garyu_targets; /* the targets */
extern int garyu_attacker; /* the attacker */
extern SVECTOR garyu_front; /* before the attacker; pad its size */
extern SVECTOR garyu_saved_pos[10]; /* the actors' places before */
extern SVECTOR garyu_saved_rot[10]; /* their turns */
extern unsigned char garyu_saved_flags[10]; /* their flags25 */
extern GaryuMote garyu_spray_motes[10][48]; /* by actor, its spray */
extern GaryuMote garyu_motes[140]; /* the dragon's motes */
extern SVECTOR garyu_mote_source; /* where the dragon's motes come from; pad their radius */
extern GaryuPile garyu_piles[10];
extern int garyu_flags; /* 0x40 hits done, 0x80 all done, 0x20000000 the last call, 0x40000000 waiting, sign ends */
extern GaryuSegment garyu_segments[16]; /* the dragon's rings, head first */
extern POLY_FT4 garyu_quads[15][16][2]; /* between two rings, 16 quads, two sets */

int rand(void);
int rsin(int a);
int rcos(int a);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *TransposeMatrix(MATRIX *m0, MATRIX *m1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
long RotAverage4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                 long *p, long *flag);
int battle_task60_start(void (*fn)(void));
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
MATRIX *battle_place_under_camera(SVECTOR *pos, int dist, MATRIX *m);
void *battle_draw_sprite_set(GaryuSprites *set, unsigned int *ot, int shift, void *p);
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
int battle_pan_of(SVECTOR *v);

void garyu_body_init(void);
void garyu_body_draw(int angle, int shade);
void garyu_run_task(void);
void garyu_begin(int targets, int attacker);
void garyu_continue(int targets, int attacker);

/* Points at this frame's packets; ends when it's the last task running. Nothing calls it. */
void garyu_flip_task_unused(void)
{
    garyu_packet = D_800F8368 ? garyu_packets + 0xE000 : garyu_packets;
    if (D_80162080 < 2)
        *garyu_flip = -1;
}

unsigned char *garyu_start(int targets, int attacker)
{
    garyu_begin(targets, attacker);
    return garyu_result;
}

unsigned char *garyu_again(int targets, int attacker)
{
    garyu_continue(targets, attacker);
    return garyu_result;
}

/* A rock: thrown up, turning, fading from frame 14; 20 frames. */
void garyu_rock_task(void)
{
    GaryuRock *r = (GaryuRock *)&D_801621F0[D_801590D4];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    rot.vx = r->rx;
    rot.vy = 0;
    rot.vz = r->rz;
    RotMatrix(&rot, &m);
    m.t[0] = r->pos.vx;
    m.t[1] = r->pos.vy;
    m.t[2] = r->pos.vz;
    scale.vx = scale.vy = scale.vz = r->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = garyu_rock_models[r->model];
    DRAW->shade = 0x80;
    DRAW->flags = 0;
    DRAW->uv = 0;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    if (r->frame >= 14) {
        DRAW->flags = 8;
        DRAW->shade = 0x80 - (r->frame - 14) * 21;
    }
    garyu_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, garyu_packet);
    if (r->frame >= 20)
        r->state = -1;
    if (D_80062D98)
        return;
    r->pos.vy += r->fall;
    r->fall += r->fall >> 3;
    r->rx += r->rx_step;
    r->rz += r->rz_step;
    r->frame++;
}

/* Sets up the body's quads (a band of the texture between each two rings) and its rings. */
/* Registers: the game keeps the tag and CLUT in registers across the loops, this C the colour word. */
#ifdef NON_MATCHING
void garyu_body_init(void)
{
    POLY_FT4 *p;
    int i, j, k, n;
    unsigned char u0, u1, v0, v1;

    for (i = 0; i < 15; i++) {
        v0 = -2 - ((i << 12) / 16 * 254 >> 12);
        v1 = -2 - (((i + 1) << 12) / 16 * 254 >> 12);
        for (j = 0; j < 16; j++) {
            n = j % 8;
            if (n < 4) {
                u0 = n << 4;
                u1 = n << 4 | 0xF;
            } else {
                n = 8 - n;
                u0 = (n << 4) - 1;
                u1 = (n << 4) - 0x10;
            }
            for (k = 0; k < 2; k++) {
                p = &garyu_quads[i][j][k];
                *(int *)&p->r0 = 0x2E808080;
                p->tag = 0x9000000;
                p->u0 = p->u2 = u0;
                p->u1 = p->u3 = u1;
                p->v0 = p->v1 = v1;
                p->v2 = p->v3 = v0;
                p->clut = 0x3FF0;
                p->tpage = 0xAC;
            }
        }
    }
    for (i = 0; i < 16; i++) {
        garyu_segments[i].pos.vx = 0;
        garyu_segments[i].pos.vy = i * 10 / 15;
        garyu_segments[i].pos.vz = 0;
        garyu_segments[i].radius = 600;
    }
}
#else
INCLUDE_ASM("asm/magic/garyu/nonmatchings/garyu", garyu_body_init);
#endif

/* Draws the body: each ring's 16 points round its centre (turned by angle), a quad of grey shade between each two. */
/* The game recomputes a point's offset (i * 8 + ring * 0x80) each pass, this C steps it. */
#ifdef NON_MATCHING
void garyu_body_draw(int angle, int shade)
{
    int code, ring, i, j, next, r, a, k, quads;

    code = shade | shade << 8 | shade << 16 | 0x2E000000;
    ring = 0;
    garyu_body_scratch->center = garyu_segments[0].pos;
    r = garyu_segments[0].radius;
    for (i = 0, a = angle; i < 16; i++, a += 0x100) {
        garyu_body_scratch->points[ring][i].vx = garyu_body_scratch->center.vx + (r * rsin(a) >> 12);
        garyu_body_scratch->points[ring][i].vy = garyu_body_scratch->center.vy;
        garyu_body_scratch->points[ring][i].vz = garyu_body_scratch->center.vz + (r * rcos(a) >> 12);
    }
    for (k = 1, quads = 0x500; k < 16; k++, quads += 0x500) {
        ring ^= 1;
        angle -= 0x40;
        garyu_body_scratch->center = garyu_segments[k].pos;
        r = garyu_segments[k].radius;
        for (i = 0, a = angle; i < 16; i++, a += 0x100) {
            garyu_body_scratch->points[ring][i].vx = garyu_body_scratch->center.vx + (r * rsin(a) >> 12);
            garyu_body_scratch->points[ring][i].vy = garyu_body_scratch->center.vy;
            garyu_body_scratch->points[ring][i].vz = garyu_body_scratch->center.vz + (r * rcos(a) >> 12);
        }
        for (j = 0; j < 16; j = next) {
            POLY_FT4 *p = &garyu_quads[k - 1][j][garyu_quad_set];

            next = j + 1;
            garyu_body_scratch->z = RotAverage4(&garyu_body_scratch->points[ring][j], &garyu_body_scratch->points[ring][next % 16],
                                        &garyu_body_scratch->points[ring ^ 1][j], &garyu_body_scratch->points[ring ^ 1][next % 16],
                                        (long *)&p->x0, (long *)&p->x1, (long *)&p->x2, (long *)&p->x3,
                                        &garyu_body_scratch->p, &garyu_body_scratch->flag);
            if (!(garyu_body_scratch->flag & 0x60000)) {
                *(int *)&p->r0 = code;
                AddPrim(&D_801517C0->ot[garyu_body_scratch->z >> 2], p);
            }
        }
    }
    garyu_quad_set ^= 1;
}
#else
INCLUDE_ASM("asm/magic/garyu/nonmatchings/garyu", garyu_body_draw);
#endif

/* Moves the body: each ring turns a little at random from the one before, the head wobbles; each is put along the
 * body (len its length, sway how far it swings), its radius narrowing to the tail by taper. */
void garyu_body_move(int len, int radius, int sway, int taper)
{
    int i, f, j, a;

    for (i = 15; i >= 0; i--) {
        f = (i << 12) / 15;
        if (i > 0) {
            garyu_segments[i].rx = garyu_segments[i - 1].rx + (rand() % 32 - 16);
            garyu_segments[i].ry = garyu_segments[i - 1].ry + (rand() % 32 - 16);
            garyu_segments[i].rz = garyu_segments[i - 1].rz + (rand() % 32 - 16);
        } else {
            garyu_segments[i].rx = garyu_head_turn.vx;
            garyu_segments[i].ry = garyu_head_turn.vy;
            garyu_segments[i].rz = garyu_head_turn.vz;
            garyu_head_wobble.vx += rand() % 256 - 0x80;
            garyu_head_wobble.vy += rand() % 256 - 0x80;
            garyu_head_wobble.vz += rand() % 256 - 0x80;
            garyu_head_turn.vx += rsin(garyu_head_wobble.vx) * 512 >> 12;
            garyu_head_turn.vy += rsin(garyu_head_wobble.vy) * 512 >> 12;
            garyu_head_turn.vz += rsin(garyu_head_wobble.vz) * 512 >> 12;
        }
        garyu_sway_scratch->v.vx = (unsigned)rsin(garyu_segments[i].rx) >> 3;
        garyu_sway_scratch->v.vy = (unsigned)rsin(garyu_segments[i].ry) >> 3;
        garyu_sway_scratch->v.vz = (unsigned)rsin(garyu_segments[i].rz) >> 3;
        RotMatrixYXZ(&garyu_sway_scratch->v, &garyu_sway_scratch->m);
        garyu_sway_scratch->v.vx = sway * ((f * 7 << 9 >> 12) + 0x200) >> 12;
        garyu_sway_scratch->v.vy = 0;
        garyu_sway_scratch->v.vz = 0;
        ApplyMatrixSV(&garyu_sway_scratch->m, &garyu_sway_scratch->v, &garyu_sway_scratch->v);
        garyu_segments[i].pos.vx = garyu_sway_scratch->v.vx;
        garyu_segments[i].pos.vy = (garyu_sway_scratch->v.vy >> 4) - (len * f >> 12);
        garyu_segments[i].pos.vz = garyu_sway_scratch->v.vz;
        a = rsin(f << 11 >> 12);
        for (j = 0; j < 1; j++)
            a = rsin(a / 4);
        garyu_segments[i].radius = radius * (0x1000 - ((0x1000 - taper) * a >> 12)) >> 12;
    }
}

/* The dragon: fades in over 10 frames and out from 54; grows and flies in four stages (lerps over 17, 10, 22, 17
 * frames), drawn where its task is; motes from its foot, 3 rocks a frame in 32-54. */
void garyu_dragon_task(void)
{
    GaryuTask *t = (GaryuTask *)&D_801621F0[D_801590D4];
    MATRIX m;
    GaryuRock *r;
    int shade, f, len, radius, sway, taper, i, a;

    if (!t->frame && !D_80062D98)
        garyu_body_init();
    if (t->frame < 10)
        shade = (t->frame << 7) / 10;
    else if (t->frame >= 54)
        shade = 0x80 - ((t->frame - 54) << 7) / 12;
    else
        shade = 0x80;
    if (!D_80062D98) {
        f = t->frame;
        if (f < 17) {
            f = (f << 12) / 17;
            len = (f * 790 >> 12) + 10;
            radius = (f * 500 >> 12) + 600;
            sway = (f * 200 >> 12) + 50;
            taper = 0xE00;
        } else if ((f -= 17) < 10) {
            f = (f << 12) / 10;
            t->pos.vx += t->vel.vx;
            t->pos.vz += t->vel.vz;
            t->vel.vx -= t->vel.vx >> 3;
            t->vel.vz -= t->vel.vz >> 3;
            len = (f * 1800 >> 12) + 800;
            radius = (f * 1000 >> 12) + 1100;
            sway = (f * 250 >> 12) + 250;
            taper = (f * -1280 >> 12) + 0xE00;
        } else if ((f -= 10) < 22) {
            f = (f << 12) / 22;
            len = (f * 6400 >> 12) + 2600;
            radius = (f * 2000 >> 12) + 2100;
            sway = (f * 1200 >> 12) + 500;
            taper = (f * -992 >> 12) + 0x900;
        } else if ((f -= 22) < 17) {
            f = (f << 12) / 17;
            len = (f * -4000 >> 12) + 9000;
            radius = (f * -2300 >> 12) + 4100;
            sway = (f * -800 >> 12) + 1700;
            taper = (f * 1024 >> 12) + 0x520;
        } else {
            t->state = -1;
            return;
        }
        garyu_body_move(len, radius, sway, taper);
    }
    garyu_place.t[0] = t->pos.vx;
    garyu_place.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &garyu_place, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    garyu_body_draw(t->frame << 7, shade);
    garyu_mote_source = t->pos;
    garyu_mote_source.pad = radius; /* the game's too: unset while paused, read only once it isn't */
    if (D_80062D98)
        return;
    if (t->frame >= 32 && t->frame < 55) {
        for (i = 0; i < 3; i++) {
            if (D_80163C78 >= 51)
                break;
            r = (GaryuRock *)&D_801621F0[battle_task60_start(garyu_rock_task)];
            a = rand() % 4096;
            rand(); /* a draw the game makes and drops */
            r->pos.vx = t->pos.vx + (rcos(a) * radius >> 12);
            r->pos.vy = t->pos.vy;
            r->pos.vz = t->pos.vz - (rsin(a) * radius >> 12);
            r->fall = -(rand() % 108 + 38);
            r->rz = 0;
            r->rx = 0;
            r->rx_step = rand() % 230 + 64;
            r->rz_step = rand() % 180 + 48;
            r->scale = rand() % 1408 + 608;
            r->model = r->scale % 3;
        }
    }
    t->frame++;
}

/* A point off a bone's matrix (in the camera's frame) in the world: the bone's place and off turned by it. */
void garyu_bone_point(MATRIX *bone, SVECTOR *off, SVECTOR *out)
{
    SVECTOR d;
    MATRIX cam, m;

    d.vx = bone->t[0] - D_800FA63C.m.t[0];
    d.vy = bone->t[1] - D_800FA63C.m.t[1];
    d.vz = bone->t[2] - D_800FA63C.m.t[2];
    TransposeMatrix(&D_800FA63C.m, &cam);
    ApplyMatrixSV(&cam, &d, &d);
    MulMatrix0(&cam, bone, &m);
    ApplyMatrixSV(&m, off, out);
    out->vx += d.vx;
    out->vy += d.vy;
    out->vz += d.vz;
}

/* The dragon's motes: 9 a frame till frame 65 round its foot, flying out; 75 frames. */
void garyu_motes_task(void)
{
    GaryuTask *t = (GaryuTask *)&D_801621F0[D_801590D4];
    int i, j, a, r, size;

    for (i = 0; i < 140; i++) {
        if (garyu_motes[i].active) {
            garyu_mote_sprites.frame = (unsigned short)garyu_motes[i].frame * 2;
            battle_place_scaled(&garyu_motes[i].pos, garyu_motes[i].size, -(garyu_motes[i].size >> 3));
            garyu_packet = battle_draw_sprite_set(&garyu_mote_sprites, D_801517C0->ot, 12, garyu_packet);
            if (!D_80062D98) {
                garyu_motes[i].pos.vx += garyu_motes[i].vel.vx;
                garyu_motes[i].pos.vz += garyu_motes[i].vel.vz;
                garyu_motes[i].vel.vx -= garyu_motes[i].vel.vx >> 3;
                garyu_motes[i].vel.vz -= garyu_motes[i].vel.vz >> 3;
                if (garyu_motes[i].frame >= 7)
                    garyu_motes[i].active = 0;
                garyu_motes[i].frame++;
            }
        }
    }
    if (D_80062D98)
        return;
    if (t->frame >= 75)
        t->state = -1;
    if (t->frame < 65) {
        size = (short)(garyu_mote_source.pad / 3) << 4;
        for (i = 0; i < 9; i++) {
            for (j = 0; j < 140 && garyu_motes[j].active; j++)
                ;
            if (j >= 140)
                break;
            garyu_motes[j].active = 1;
            garyu_motes[j].frame = 0;
            a = rand() % 4096;
            r = garyu_mote_source.pad + rand() % (garyu_mote_source.pad >> 2);
            garyu_motes[j].pos.vx = garyu_mote_source.vx + (rcos(a) * r >> 12);
            garyu_motes[j].pos.vy = 0;
            garyu_motes[j].pos.vz = garyu_mote_source.vz - (rsin(a) * r >> 12);
            r = rand() % 50 + 60 + t->frame * 8;
            garyu_motes[j].vel.vx = rcos(a) * r >> 12;
            garyu_motes[j].vel.vz = -(rsin(a) * r >> 12);
            a = rand() % 2560 + 0x800 + t->frame * 8;
            garyu_motes[j].size = size * a >> 12;
        }
    }
    t->frame++;
}

/* A target's spray of motes (its own pool); 20 frames. */
void garyu_spray_task(void)
{
    GaryuSpray *t = (GaryuSpray *)&D_80162978[D_8015169C];
    GaryuMote *p;
    GaryuMote *pool = garyu_spray_motes[t->actor];
    int i, j, a, r, size;

    for (i = 0; i < 48; i++) {
        p = &pool[i];
        if (p->active) {
            garyu_spray_sprites.frame = p->frame;
            battle_place_scaled(&p->pos, p->size, -(p->size >> 3));
            garyu_packet = battle_draw_sprite_set(&garyu_spray_sprites, D_801517C0->ot, 12, garyu_packet);
            if (!D_80062D98) {
                p->pos.vx += p->vel.vx;
                p->pos.vz += p->vel.vz;
                p->vel.vx -= p->vel.vx >> 3;
                p->vel.vz -= p->vel.vz >> 3;
                if (p->frame >= 15)
                    p->active = 0;
                p->frame++;
            }
        }
    }
    if (D_80062D98)
        return;
    if (t->frame >= 20)
        t->state = -1;
    if (t->frame < t->frames) {
        size = t->size << 4;
        for (i = 0; i < t->count; i++) {
            for (j = 0; j < 48; j++)
                if (!pool[j].active)
                    break;
            if (j >= 48)
                break;
            pool[j].active = 1;
            pool[j].frame = 0;
            a = rand() % 4096;
            r = t->radius + rand() % t->radius_range;
            pool[j].pos.vx = t->pos.vx + (rcos(a) * r >> 12);
            pool[j].pos.vy = t->pos.vy;
            pool[j].pos.vz = t->pos.vz - (rsin(a) * r >> 12);
            r = t->speed + rand() % t->speed_range + (t->radius >> 4);
            pool[j].vel.vx = rcos(a) * r >> 12;
            pool[j].vel.vz = -(rsin(a) * r >> 12);
            a = rand() % 2816 + 0x600;
            pool[j].size = size * a >> 12;
        }
    }
    t->frame++;
}

/* Puts an actor and its pile back where they were, their flags 0x10 and 1 as they were. */
#define GARYU_PUT_BACK(k)                                                                                              \
    D_801518E4[k].node.pos.vy = garyu_saved_pos[k].vy;                                                                      \
    D_801518E4[k].node.rot = garyu_saved_rot[k];                                                                            \
    if (!(garyu_saved_flags[k] & 0x10))                                                                                       \
        D_801518E4[k].flags25 &= ~0x10;                                                                                \
    if (!(garyu_saved_flags[k] & 1))                                                                                          \
        D_801518E4[k].flags25 &= ~1;

void garyu_lift_task(void)
{
    GaryuLift *t;
    GaryuSpray *s;
    int i, j, k, third;

    if (D_80062D98)
        return;
    t = (GaryuLift *)&D_801621F0[D_801590D4];
    i = t->actor;
    if (t->count < t->wait) {
        if (++t->count == t->wait && garyu_piles[i].wait > 0) {
            D_801518E4[i].flags25 |= 0x11;
            for (j = 0; j < garyu_piles[i].count; j++) {
                k = garyu_piles[i].others[j];
                D_801518E4[k].flags25 |= 0x11;
            }
        }
        return;
    }
    if (garyu_flags & 0x20000000) {
        t->state = -1;
        return;
    }
    if (garyu_flags & 0x40000000)
        return;
    if (garyu_piles[i].wait > 0) {
        if (t->frame < 35) {
            if (D_801518E4[i].node.pos.vy >= -9999) {
                D_801518E4[i].node.pos.vy += t->rise;
                t->rise += t->rise / 6;
                D_801518E4[i].node.rot.vy += t->spin;
                t->spin += t->spin_step;
                t->spin_step += t->spin_step >> 4;
            }
        } else if (!t->hurt) {
            if (t->frame == 35) {
                t->rise = D_801518E4[i].node.pos.vy;
                t->fall = t->rise / 10;
            }
            t->rise -= t->fall;
            D_801518E4[i].node.pos.vy = t->rise + t->base;
            D_801518E4[i].node.rot.vz = 0x800;
            D_801518E4[i].node.rot.vy += t->spin;
            t->spin += t->spin_step;
            t->spin_step -= t->spin_step >> 3;
        }
        for (j = 0; j < garyu_piles[i].count; j++) {
            k = garyu_piles[i].others[j];
            D_801518E4[k].node.pos = D_801518E4[i].node.pos;
            D_801518E4[k].node.rot = D_801518E4[i].node.rot;
        }
    }
    if (t->frame >= 45) {
        if (garyu_piles[i].wait > 0) {
            if (!t->hurt) {
                s = (GaryuSpray *)&D_80162978[battle_task_start(garyu_spray_task)];
                s->pos = garyu_saved_pos[i];
                s->speed = 90;
                s->speed_range = 70;
                s->pos.vy = 0;
                third = (short)(D_801518E4[i].size / 3);
                s->frames = 2;
                s->count = 10;
                s->radius = third * 2;
                s->radius_range = s->radius >> 3;
                s->size = s->radius + 0xE0;
                if (s->size > 0x4F2)
                    s->size = 0x4F2;
                s->actor = i;
                for (j = 47; j >= 0; j--)
                    garyu_spray_motes[i][j].active = 0;
                battle_sound(0x20, battle_pan_of(&s->pos), 0xA6);
            }
            GARYU_PUT_BACK(i)
            for (j = 0; j < garyu_piles[i].count; j++) {
                k = garyu_piles[i].others[j];
                GARYU_PUT_BACK(k)
            }
        }
        t->state = -1;
    }
    t->frame++;
}

/* A spark: drawn at pos, flying out slowing, darkening from frame 7; 15 frames. */
void garyu_spark_task(void)
{
    GaryuTask *t = (GaryuTask *)&D_80162978[D_8015169C];
    int shade;

    garyu_spark_sprites.frame = t->frame;
    if (t->frame >= 7)
        shade = 0x60 - (t->frame - 7) * 12;
    else
        shade = 0x60;
    garyu_spark_sprites.r = garyu_spark_sprites.g = garyu_spark_sprites.b = shade;
    battle_place_scaled(&t->pos, t->size, -(t->size >> 3));
    garyu_packet = battle_draw_sprite_set(&garyu_spark_sprites, D_801517C0->ot, 12, garyu_packet);
    if (t->frame >= 15)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vz += t->vel.vz;
    t->frame++;
    t->vel.vx -= t->vel.vx >> 3;
    t->vel.vz -= t->vel.vz >> 3;
}

/* The flash before the attacker: 3 frames, scaled by garyu_flash_scales. */
void garyu_flash_task(void)
{
    GaryuTask *t = (GaryuTask *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    scale.vx = scale.vy = scale.vz = t->scale * garyu_flash_scales[t->frame] >> 12;
    ScaleMatrix(&m, &scale);
    battle_place_under_camera(&t->pos, -(t->scale >> 3), &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = garyu_flash_model;
    DRAW->flags = 0x88;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    garyu_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, garyu_packet);
    if (t->frame >= 3)
        t->state = -1;
    if (D_80062D98)
        return;
    t->frame++;
}

/* The ring before the attacker: spinning, growing 5 frames and shrinking from 6, kept 555 before its matrix; 12
 * frames. */
void garyu_ring_task(void)
{
    GaryuTask *t = (GaryuTask *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    SVECTOR off;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = t->vel.vx;
    RotMatrix(&rot, &m);
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    off.vx = 0;
    off.vy = 0;
    off.vz = -555;
    garyu_bone_point(&D_800FA6E0[garyu_attacker].m, &off, &t->pos);
    battle_place_under_camera(&t->pos, -(t->scale >> 3), &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = garyu_ring_model;
    DRAW->flags = 0x88;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    garyu_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, garyu_packet);
    if (t->frame >= 12)
        t->state = -1;
    if (D_80062D98)
        return;
    t->vel.vx += t->vel.vy;
    if (t->frame < 5)
        t->scale += t->grow;
    if (t->frame >= 6)
        t->scale -= t->shrink;
    t->frame++;
}

/* Throws count sparks a frame round pos for frames frames. Nothing starts it. */
void garyu_sparks_task(void)
{
    GaryuSpray *t;
    GaryuTask *s;
    int i, a, r, size;

    if (D_80062D98)
        return;
    i = 0;
    t = (GaryuSpray *)&D_80162978[D_8015169C];
    size = 0xDC0;
    for (; i < t->count; i++) {
        s = (GaryuTask *)&D_80162978[battle_task_start(garyu_spark_task)];
        a = rand() % 4096;
        r = t->radius + rand() % t->radius_range;
        s->pos.vx = t->pos.vx + (rcos(a) * r >> 12);
        s->pos.vy = t->pos.vy;
        s->pos.vz = t->pos.vz + (rsin(a) * r >> 12);
        r = t->speed + rand() % t->speed_range;
        s->vel.vx = rcos(a) * r >> 12;
        s->vel.vy = 0;
        s->vel.vz = rsin(a) * r >> 12;
        a = rand() % 2560 + 0x800;
        s->size = size * a >> 12;
    }
    if (t->frame >= t->frames)
        t->state = -1;
    t->frame++;
}

/* The game starts every task through one pointer; the lift's record seen through it. */
#define LIFT ((GaryuLift *)s)

/* The effect's run, on the targets' middle. */
void garyu_run_task(void)
{
    GaryuTask *t, *s, *d;
    SVECTOR off;
    int others[10];
    int i, j, k, n;

    if (garyu_flags & 0x40000000)
        return;
    if (D_80062D98)
        return;
    t = (GaryuTask *)&D_801621F0[D_801590D4];
    if (t->frame == 24) {
        s = (GaryuTask *)&D_80162978[battle_task_start(garyu_ring_task)];
        s->pos = garyu_front;
        s->vel.vy = 300;
        s->scale = s->grow = 0x3D7;
        s->vel.vx = 0;
        s->shrink = 0x333;
        battle_sound(0x20, battle_pan_of(&t->pos), 0x130);
    }
    if (t->frame == 30) {
        s = (GaryuTask *)&D_80162978[battle_task_start(garyu_flash_task)];
        off.vx = 0;
        off.vy = 0;
        off.vz = -555;
        garyu_bone_point(&D_800FA6E0[garyu_attacker].m, &off, &s->pos);
        s->scale = 0x1CCC;
    }
    if (t->frame == 37) {
        d = (GaryuTask *)&D_801621F0[battle_task60_start(garyu_dragon_task)];
        off.vx = 0;
        off.vy = 0;
        off.vz = 0;
        garyu_bone_point(&D_800FA6E0[garyu_attacker].m, &off, &garyu_front);
        d->pos = garyu_front;
        d->vel.vx = (t->pos.vx - garyu_front.vx) / 10 * 2;
        d->vel.vz = (t->pos.vz - garyu_front.vz) / 10 * 2;
    }
    if (t->frame == 53)
        battle_sound(0x20, 0x40, 0x182);
    else if (t->frame == 105 || garyu_flags & 0x20000000)
        battle_sound(0x20, 0x40, 0);
    if (t->frame == 37) {
        battle_task60_start(garyu_motes_task);
        garyu_mote_source = garyu_front;
        garyu_mote_source.pad = 600;
    }
    if (t->frame == 60) {
        for (i = 0; i < 10; i++) {
            if (!(garyu_targets & 1 << i))
                continue;
            n = 0;
            for (j = 0; j < 10; j++) {
                if (i != j && D_801518E4[i].node.pos.vx == D_801518E4[j].node.pos.vx &&
                    D_801518E4[i].node.pos.vz == D_801518E4[j].node.pos.vz)
                    others[n++] = j;
            }
            s = (GaryuTask *)&D_801621F0[battle_task60_start(garyu_lift_task)];
            LIFT->actor = i;
            LIFT->hurt = D_80161DE8 & 1 << i;
            for (j = 0; j < n; j++) {
                k = others[j];
                if (garyu_piles[k].wait >= 0) {
                    LIFT->wait = garyu_piles[k].wait;
                    break;
                }
            }
            if (j < n)
                continue;
            LIFT->rise = -(rand() % 30 + 40);
            LIFT->spin = 0;
            LIFT->spin_step = rand() % 34 + 28;
            if (LIFT->rise & 1)
                LIFT->spin_step = -LIFT->spin_step;
            LIFT->wait = rand() % 7 + 1;
            LIFT->count = 0;
            battle_bone_position(i, D_801518E4[i].bone[10], &off);
            LIFT->base = off.vy;
            garyu_piles[i].wait = LIFT->wait;
            garyu_piles[i].count = n;
            for (k = 0; k < n; k++)
                garyu_piles[i].others[k] = others[k];
        }
    }
    if (t->frame == 95) {
        for (i = 0; i < 10; i++)
            if (garyu_targets & 1 << i)
                battle_queue_target_hit(i);
        garyu_flags = 0x40000040;
    }
    if (t->frame == 110 && !(garyu_flags & 0x20000000)) {
        for (i = 0; i < 10; i++)
            if (garyu_targets & 1 << i)
                battle_queue_target_hit(i);
    }
    if (t->frame >= 120 || garyu_flags & 0x20000000) {
        t->state = -1;
        garyu_flags |= 0x800000C0;
    }
    t->frame++;
}

#undef LIFT

/* Starts the run at the targets' middle and keeps where everyone stands; ends at once. */
void garyu_setup_task(void)
{
    int i;

    D_80162978[D_8015169C].t.state = -1;
    battle_bone_position(garyu_attacker, D_801518E4[garyu_attacker].bone[0], &garyu_front);
    garyu_front.pad = D_801518E4[garyu_attacker].size;
    battle_targets_middle(garyu_targets, (SVECTOR *)&D_801621F0[battle_task60_start(garyu_run_task)].t.x4);
    for (i = 0; i < 10; i++) {
        garyu_saved_pos[i] = D_801518E4[i].node.pos;
        garyu_saved_rot[i] = D_801518E4[i].node.rot;
        garyu_saved_flags[i] = D_801518E4[i].flags25;
        garyu_piles[i].wait = -1;
        garyu_piles[i].count = 0;
    }
}

void garyu_hold_task(void)
{
    GaryuHold *t = (GaryuHold *)&D_80162978[D_8015169C];

    if (garyu_flags & t->mask) {
        if (++t->frame >= 6)
            t->state = -1;
    }
}

/* Points at this frame's packets; ends with the effect. */
void garyu_flip_task(void)
{
    garyu_packet = D_800F8368 ? garyu_packets + 0xE000 : garyu_packets;
    if (garyu_flags < 0)
        *garyu_flip = -1;
}

void garyu_begin(int targets, int attacker)
{
    garyu_packets = garyu_texture;
    garyu_flip = (int *)&D_801621F0[battle_task60_start(garyu_flip_task)];
    battle_queue_tim(garyu_texture, 0, 0, 0);
    D_80162978[battle_task_start(garyu_hold_task)].s.x1C = 0x40;
    battle_task_start(garyu_setup_task);
    garyu_targets = targets;
    garyu_attacker = attacker;
    garyu_flags = 0;
}

/* The second call: the run goes on, to its end at once when the attacker is its own target. */
void garyu_continue(int targets, int attacker)
{
    D_80162978[battle_task_start(garyu_hold_task)].s.x1C = 0x80;
    garyu_flags &= ~0x40000000;
    if (targets == 1 << attacker)
        garyu_flags |= 0x20000000;
    garyu_targets = targets;
    garyu_attacker = attacker;
}
