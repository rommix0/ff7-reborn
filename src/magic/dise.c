/* MAGIC/DISE.BIN, a dice throw: 0x801B0000-0x801B1700, then its texture, the die's model and the packet buffers. At
 * frame 9 the attacker throws up to 6 dice from its hand (bone 6), one for each nibble of D_80163774 that isn't 15,
 * fanned out ahead with sound 0x15; each die flies, falls, bounces and tumbles until it rests on a face, knocking aside
 * any other it comes near (sound 0x226 as it lands); they fade from frame 42; the hit at 55. GCC 2.6.3, ASPSX 2.21,
 * -G0, divides checked (--expand-div). */

#include "magic.h"

/* A die (and the timeline: frame only): its place (pos.pad 1 while unused, see dise_places), scale, how it moves
 * (mode 0 flying, 1 bouncing, 2 tumbling to rest) and which die it is. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short scale;
    short padE[3];
    short mode;
    short n;
} DiseDie;

/* What a die keeps besides its task: its speed and fall, its spins, the tumble's angle about axis (count frames of
 * dangle each), the face it shows and the way it heads. */
typedef struct {
    short vx, vy, vz;
    short g;
    short rx, drx;
    short rz, drz;
    short angle, dangle;
    int face;
    int pad18;
    int count;
    VECTOR axis;
    VECTOR dir;
} DiseMotion;

#define DRAW ((BattleDraw *)0x1F800000)

int rand(void);
int SquareRoot0(int a);
int OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
int SquareRoot12(int a);
int ratan2(int y, int x);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int rsin(int a);
int rcos(int a);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix2(MATRIX *m0, MATRIX *m1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1);
void battle_queue_tim(void *tim, short page, short x, short y);
int battle_pan_of(SVECTOR *v);

extern int D_80163774; /* the dice to throw: a nibble each, 15 none */

extern unsigned char dise_tim[]; /* the texture (a TIM) */
extern unsigned char dise_die_model[]; /* the die */
extern unsigned char dise_result[]; /* what the entry hands back */
extern VECTOR dise_face_normals[16]; /* each face's normal */
extern VECTOR dise_up; /* up */
extern VECTOR dise_ahead; /* ahead */
extern unsigned char dise_packets0[0xC000], dise_packets1[0xC000]; /* the packets of this frame and the last */
extern unsigned int *dise_packet; /* the next free packet */
extern int *dise_flip; /* the flip task's record */
extern int dise_targets; /* the targets */
extern int dise_target; /* the first target */
extern int dise_attacker; /* the attacker */
extern DiseMotion dise_motions[6];
extern SVECTOR dise_places[6]; /* where each die is; pad set while it isn't thrown */

void dise_setup(int targets, int attacker);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void dise_flip_task(void)
{
    dise_packet = !D_800F8368 ? (unsigned int *)dise_packets0 : (unsigned int *)dise_packets1;
    if (D_80162080 < 2)
        *dise_flip = -1;
}


unsigned char *dise_start(int targets, int attacker)
{
    dise_setup(targets, attacker);
    return dise_result;
}

/* The angle from a to b, and the axis to turn about (normalised) into axis. */
int dise_angle_axis(VECTOR *a, VECTOR *b, VECTOR *axis)
{
    int dot = (a->vx * b->vx + a->vy * b->vy + a->vz * b->vz) >> 12;
    int angle;
    VECTOR unused;

    OuterProduct12(a, b, axis);
    angle = ratan2(SquareRoot12((axis->vx * axis->vx + axis->vy * axis->vy + axis->vz * axis->vz) >> 12), dot);
    VectorNormal(axis, axis);
    return angle;
}

/* The rotation by angle about a unit axis. */
void dise_axis_matrix(int angle, MATRIX *m, VECTOR *axis);

#ifdef NON_MATCHING
/* Two temporaries swap: the game keeps x in t4 and 0x1000 in t5 (a dozen forms tried). */
void dise_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
{
    int s = rsin(angle);
    int c = rcos(angle);
    int x = axis->vx, y = axis->vy, z = axis->vz;
    int xx = x * x >> 12, yy = y * y >> 12, zz = z * z >> 12;
    int xy, xz, yz;

    m->m[0][0] = xx + ((0x1000 - xx) * c >> 12);
    xy = (x * y >> 12) * (0x1000 - c) >> 12;
    m->m[0][1] = xy - (z * s >> 12);
    xz = (x * z >> 12) * (0x1000 - c) >> 12;
    m->m[0][2] = xz + (y * s >> 12);
    m->m[1][0] = xy + (z * s >> 12);
    m->m[1][1] = yy + ((0x1000 - yy) * c >> 12);
    yz = (y * z >> 12) * (0x1000 - c) >> 12;
    m->m[1][2] = yz - (x * s >> 12);
    m->m[2][0] = xz - (y * s >> 12);
    m->m[2][1] = yz + (x * s >> 12);
    m->m[2][2] = zz + ((0x1000 - zz) * c >> 12);
}
#else
INCLUDE_ASM("asm/magic/dise/nonmatchings/dise", dise_axis_matrix);
#endif

/* Moves p onto the plane through o with the unit normal n. */
void dise_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
{
    VECTOR d;
    int dist;

    d.vx = p->vx - o->vx;
    d.vy = p->vy - o->vy;
    d.vz = p->vz - o->vz;
    dist = (n->vx * d.vx + n->vy * d.vy + n->vz * d.vz) >> 12;
    p->vx -= dist * n->vx >> 12;
    p->vy -= dist * n->vy >> 12;
    p->vz -= dist * n->vz >> 12;
}

/* How far up from a the plane through b with the normal n is. */
short dise_plane_height(SVECTOR *a, SVECTOR *b, VECTOR *n)
{
    VECTOR up;
    int da, db;

    up.vx = 0;
    up.vy = -0x1000;
    up.vz = 0;
    da = a->vx * n->vx + a->vy * n->vy + a->vz * n->vz;
    db = b->vx * n->vx + b->vy * n->vy + b->vz * n->vz;
    return (db - da) / ((n->vx * up.vx + n->vy * up.vy + n->vz * up.vz) >> 12);
}

/* How many frames a fall from y at speed v, pulled by g (which fades), takes to pass floor going down; 99 at most. */
int dise_fall_frames(int y, int v, int g, int floor)
{
    int n;

    y += v;
    v += g;
    for (n = 0; n < 99; n++) {
        y += v;
        v += g;
        g -= g >> 4;
        if (y >= floor && v > 0)
            break;
    }
    return n;
}

/* A die: flies and falls; on the floor it bounces (an odd tilt), skids (an even one) or, nearly flat, tumbles onto its
 * face; it pushes away any other die within 150; fades from 42, done at 50. */
void dise_die_task(void);

#ifdef NON_MATCHING
/* Same code and branches; the registers differ (the die's index kept in $v1 for both arrays, the record's
 * address summed the other way), 745 instructions against 747. */
void dise_die_task(void)
{
    DiseDie *t = (DiseDie *)&D_80162978[D_8015169C];
    DiseMotion *s;
    SVECTOR rot;
    MATRIX m, turn;
    VECTOR scale, d, axis;
    int k, n, angle;

    n = t->n;
    dise_places[n] = t->pos;
    s = &dise_motions[n];
    if (t->frame >= 8) {
        for (k = 0; k < 6; k++) {
            if (dise_places[k].pad || k == t->n)
                continue;
            d.vx = dise_places[k].vx - t->pos.vx;
            d.vy = dise_places[k].vy - t->pos.vy;
            d.vz = dise_places[k].vz - t->pos.vz;
            if (SquareRoot0(VectorNormal(&d, &d)) >= 151)
                continue;
            d.vy = 0;
            VectorNormal(&d, &d);
            dise_angle_axis(&s->dir, &d, &axis);
            dise_axis_matrix(-(rand() % 200 + 400), &turn, &axis);
            d.vx = s->vx;
            d.vy = 0;
            d.vz = s->vz;
            ApplyMatrixLV(&turn, &d, &d);
            s->vx = d.vx;
            s->vz = d.vz;
            VectorNormal(&d, &d);
            s->dir = d;
            t->pos.vx += s->vx + (s->vx >> 1);
            t->pos.vz += s->vz + (s->vz >> 1);
        }
    }
    rot.vx = s->rx;
    rot.vy = 0;
    rot.vz = s->rz;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    switch (t->mode) {
    case 0:
        if (D_80062D98)
            break;
        if (t->pos.vy < -100) {
            t->pos.vx += s->vx;
            t->pos.vy += s->vy;
            t->pos.vz += s->vz;
            s->vy += s->g;
            s->g -= s->g >> 4;
            s->rx += s->drx;
            s->rz += s->drz;
            if (t->pos.vy > -100)
                t->pos.vy = -100;
            break;
        }
        ApplyMatrixLV(&m, &dise_face_normals[s->face], &d);
        angle = dise_angle_axis(&d, &dise_up, &s->axis);
        if (angle > 0x200) {
            t->mode = 1;
            if (angle & 1) {
                rot.vx = 0;
                rot.vy = rand() % 4096;
                rot.vz = 0;
                RotMatrix(&rot, &turn);
                ApplyMatrixSV(&turn, (SVECTOR *)s, (SVECTOR *)s);
                s->vx = s->vx / 3 * 2;
                s->vz = s->vz / 3 * 2;
                s->vy = -(rand() % 40 + 100);
                s->g = rand() % 16 + 32;
                n = dise_fall_frames(0, s->vy, s->g, 0);
                s->angle = 0;
                if (angle > 0x400)
                    angle = 0x400;
                angle = (angle + 0x1000) / n;
            } else {
                rot.vx = 0;
                rot.vy = rand() % 600 - 300;
                rot.vz = 0;
                RotMatrix(&rot, &turn);
                ApplyMatrixSV(&turn, (SVECTOR *)s, (SVECTOR *)s);
                s->vx = s->vx / 3 * 2;
                s->vz = s->vz / 3 * 2;
                t->pos.vy = -101;
                s->g = 0;
                s->vy = 0;
                n = rand() % 4 + 6;
                s->angle = 0;
                s->count = n;
                s->dangle = (angle + 0x2000) / n;
                t->pos.vx += s->vx;
                t->pos.vz += s->vz;
                battle_sound(0x20, battle_pan_of(&t->pos), 0x226);
                break;
            }
            s->count = n;
            s->dangle = angle;
            t->pos.vy += s->vy;
            s->vy += s->g;
            s->g -= s->g >> 4;
        } else {
            t->mode = 2;
            s->angle = angle;
            s->dangle = 0;
            s->count = 1;
        }
        break;
    case 1:
        if (!D_80062D98) {
            if (t->pos.vy < -100 && s->count > 0) {
                t->pos.vx += s->vx;
                t->pos.vy += s->vy;
                t->pos.vz += s->vz;
                s->vy += s->g;
                s->g -= s->g >> 4;
                if (t->pos.vy > -100)
                    t->pos.vy = -100;
            } else
                t->mode = 2;
        }
        /* fall through: the tumble runs from here, paused or not */
    case 2:
        dise_axis_matrix(s->angle, &turn, &s->axis);
        MulMatrix2(&turn, &m);
        if (s->count > 0) {
            s->angle += s->dangle;
            s->count--;
            break;
        }
        ApplyMatrixLV(&m, &dise_face_normals[s->face], &d);
        angle = dise_angle_axis(&d, &dise_up, &axis);
        if (angle <= 0x200) {
            s->dangle = 0;
            s->count = 1;
            s->angle += angle;
            t->pos.vy = -100;
            break;
        }
        rot.vx = 0;
        rot.vy = rand() % 4096;
        rot.vz = 0;
        RotMatrix(&rot, &turn);
        ApplyMatrixSV(&turn, (SVECTOR *)s, (SVECTOR *)s);
        t->mode = 1;
        s->vx = s->vx / 3 * 2;
        s->vz = s->vz / 3 * 2;
        s->vy = -(rand() % 30 + 80);
        s->g = rand() % 10 + 26;
        n = dise_fall_frames(0, s->vy, s->g, 0);
        s->count = n;
        s->dangle = angle / n;
        t->pos.vy += s->vy;
        s->vy += s->g;
        s->g -= s->g >> 4;
        break;
    }
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = dise_die_model;
    DRAW->flags = 0;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    if (t->frame >= 42) {
        DRAW->flags = 8;
        DRAW->shade = 0x80 - (t->frame - 42) * 16;
    }
    if (s->face >= 7)
        DRAW->shade = 0;
    SetFarColor(0, 0, 0);
    dise_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, dise_packet);
    if (t->frame >= 50)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}
#else
INCLUDE_ASM("asm/magic/dise/nonmatchings/dise", dise_die_task);
#endif

/* The timeline: the throw at frame 9, the hit at 55; done at 60. */
void dise_timeline_task(void);

#ifdef NON_MATCHING
/* Same code; the game also steps a pointer to each record's dir and spills two constants to the stack (332
 * instructions against 341). */
void dise_timeline_task(void)
{
    DiseDie *t, *c;
    SVECTOR rot;
    MATRIX m;
    SVECTOR at;
    VECTOR dir;
    int i, n, dice, face, facing, speed;

    if (D_80062D98)
        return;
    t = (DiseDie *)&D_80162978[D_8015169C];
    if (t->frame == 9) {
        battle_bone_position(dise_attacker, D_801518E4[dise_attacker].bone[6], &at);
        facing = D_801518E4[dise_attacker].node.rot.vy - 350;
        dice = D_80163774;
        for (i = 0, n = 0; i < 6; i++) {
            face = dice & 0xF;
            dice >>= 4;
            if (face == 15)
                continue;
            c = (DiseDie *)&D_80162978[battle_task_start(dise_die_task)];
            c->pos = at;
            c->pos.vx += rand() % 200 - 100;
            c->pos.vz += rand() % 200 - 100;
            c->scale = 0x5D1;
            c->pos.pad = 0;
            c->mode = 0;
            c->n = n;
            rot.vx = 0;
            rot.vz = 0;
            rot.vy = facing + rand() % 700;
            RotMatrix(&rot, &m);
            ApplyMatrixLV(&m, &dise_ahead, &dir);
            speed = rand() % 30 + 80;
            dise_motions[n].vx = speed * dir.vx >> 12;
            dise_motions[n].vy = -(rand() % 90 + 320);
            dise_motions[n].vz = speed * dir.vz >> 12;
            dise_motions[n].g = rand() % 20 + 80;
            dise_motions[n].angle = 0;
            dise_motions[n].dangle = 0;
            dise_motions[n].rz = 0;
            dise_motions[n].rx = 0;
            dise_motions[n].drx = rand() % 100 + 400;
            dise_motions[n].drz = rand() % 90 + 340;
            dise_motions[n].dir = dir;
            dise_motions[n].face = face;
            n++;
        }
        battle_sound(0x20, battle_pan_of(&at), 0x15);
    }
    if (t->frame == 55)
        battle_queue_target_hit(dise_target);
    if (t->frame >= 60)
        t->state = -1;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/dise/nonmatchings/dise", dise_timeline_task);
#endif

/* Runs once: marks every die unthrown and starts the timeline. */
void dise_begin_task(void)
{
    SVECTOR unused;
    int i;

    D_80162978[D_8015169C].t.state = -1;
    ((DiseDie *)&D_80162978[battle_task_start(dise_timeline_task)])->mode = 0;
    for (i = 5; i >= 0; i--)
        dise_places[i].pad = 1;
}

void dise_setup(int targets, int attacker)
{
    int i, n;

    dise_flip = (int *)&D_80162978[battle_task_start(dise_flip_task)];
    battle_queue_tim(dise_tim, 0, 0, 0);
    dise_targets = targets;
    for (i = 0, n = 0; i < 10; i++) {
        if ((targets >> i) & 1 && ++n == 1)
            dise_target = i;
    }
    dise_attacker = attacker;
    battle_task_start(dise_begin_task);
}
