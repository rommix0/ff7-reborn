/* MAGIC/WHIRL.BIN: 0x801B0000-0x801B1150, then its texture, two models and the packet buffers. A whirlwind on each
 * target, 90 frames apart (sound 0x4E): the view darkens, for 30 frames wisps (glowing sprite trails) and streaks
 * (grey ribbons) spawn and spiral up round the target as a funnel spins and swells, the hit at frame 34, then the
 * wisps dim and the funnel fades. GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* A wisp or a streak (100 of each): spirals round the target, rising, its radius closing in as it climbs; its last
 * 8 points kept. */
typedef struct {
    short state, frame;
    short radius, height, angle;
    short head; /* the next point's slot */
    SVECTOR trail[8];
} WhirlWisp;

/* A target's task, and the funnel's: pos the target's bone. */
typedef struct {
    short state, frame;
    short target, attacker;
    SVECTOR pos;
} WhirlTask;

/* battle_draw_sprite's sprite: corner, texture corner and size, the colour and code, the CLUT and page. */
typedef struct {
    unsigned int xy;
    unsigned char u, v, w, h;
    unsigned char r, g, b, code;
    unsigned int tpage_clut;
} WhirlSprite;

/* The scratchpad's work while a wisp moves. */
typedef struct {
    SVECTOR v;
    SVECTOR rot;
    MATRIX m;
} WhirlDotJob;

#define DOT ((WhirlDotJob *)0x1F800000)

/* The scratchpad's work while a streak moves and is drawn. */
typedef struct {
    SVECTOR v;
    SVECTOR rot;
    SVECTOR q[4]; /* a streak's quad */
    MATRIX m;
} WhirlJob;

#define JOB ((WhirlJob *)0x1F800000)

/* The scratchpad's work while the funnel is drawn. */
typedef struct {
    MATRIX m;
    VECTOR scale;
} WhirlFunnelJob;

#define FUNNEL ((WhirlFunnelJob *)0x1F800000)

int rand(void);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
long RotAverage4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                 long *p, long *flag);
void AddPrim(void *ot, void *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite(WhirlSprite *s, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_ease_start(int to, int n);
int battle_pan_of(SVECTOR *v);

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the stage's far colour */
extern unsigned char whirl_tim[]; /* the texture (a TIM) */
extern unsigned char whirl_funnel_model0[], whirl_funnel_model1[]; /* the funnel's two models */
extern int whirl_streak_frames; /* frames the streaks have run */
extern WhirlSprite whirl_dot; /* a wisp's dot */
extern BattleDraw whirl_funnel_draw; /* the funnel */
extern SVECTOR whirl_funnel_rot; /* the funnel's turn */
extern BattleTask *whirl_wisps, *whirl_streaks, *whirl_funnel; /* the wisps', streaks' and funnel's tasks */
extern SVECTOR whirl_centre; /* the target's bone */
extern int whirl_brightness; /* the wisps' brightness, 0x1000 = full */
extern WhirlWisp whirl_wisp_pool[100]; /* the wisps */
extern WhirlWisp whirl_streak_pool[100]; /* the streaks */
extern unsigned char whirl_packets[2][0x10000]; /* the packets of this frame and the last */
extern void *whirl_packet; /* the next free packet */

void whirl_begin(int targets, int attacker);

void whirl_start(int targets, int attacker)
{
    whirl_begin(targets, attacker);
}

/* A free wisp, or none. */
WhirlWisp *whirl_wisp_new(void)
{
    int i;

    for (i = 0; i < 100; i++) {
        if (whirl_wisp_pool[i].state == -1) {
            whirl_wisp_pool[i].state = 0;
            whirl_wisp_pool[i].frame = 0;
            whirl_wisp_pool[i].head = 0;
            return &whirl_wisp_pool[i];
        }
    }
    return 0;
}

/* A wisp: three steps of its spiral a frame, then its last points drawn as dots, brighter toward the head; 51
 * frames. */
void whirl_wisp(WhirlWisp *w)
{
    SVECTOR *v = &DOT->v;
    SVECTOR *rot = &DOT->rot;
    MATRIX *m = &DOT->m;
    int i, n, k;

    if (!D_80062D98) {
        for (i = 0; i < 3; i++) {
            w->angle += 0x25000 / w->radius;
            w->height -= 15000 / (w->radius - 300);
            w->radius += w->height >> 3 < -109 ? 10 : -100 - (w->height >> 4);
            if (w->radius < 400)
                w->radius = 400;
            v->vx = w->radius;
            v->vy = w->height;
            v->vz = 0;
            rot->vx = 0;
            rot->vz = 0;
            rot->vy = w->angle;
            RotMatrixYXZ(rot, m);
            ApplyMatrixSV(m, v, v);
            w->trail[w->head].vx = v->vx + whirl_centre.vx;
            w->trail[w->head].vy = v->vy;
            w->trail[w->head].vz = v->vz + whirl_centre.vz;
            w->head = (w->head + 1) & 7;
        }
    }
    n = w->frame;
    if (n >= 6)
        n = 5;
    k = (w->head - n) & 7;
    for (i = 1; i < n; i++) {
        battle_place_scaled(&w->trail[k], 0x1000, 0);
        whirl_dot.r = whirl_dot.g = whirl_dot.b = (unsigned int)((i << 7) / 5 * whirl_brightness) >> 12;
        whirl_packet = battle_draw_sprite(&whirl_dot, D_801517C0->ot, 12, whirl_packet);
        k = (k + 1) & 7;
    }
    if (D_80062D98)
        return;
    if (++w->frame >= 51)
        w->state = -1;
}

/* A streak: moves as a wisp, then its last points drawn as a grey ribbon 50 high, brightening toward the head. */
void whirl_streak(WhirlWisp *w)
{
    unsigned int col = 0x3A000000;
    SVECTOR *v = &JOB->v;
    SVECTOR *rot = &JOB->rot;
    SVECTOR *q0 = &JOB->q[0];
    SVECTOR *q1 = &JOB->q[1];
    SVECTOR *q2 = &JOB->q[2];
    SVECTOR *q3 = &JOB->q[3];
    MATRIX *m = &JOB->m;
    POLY_G4 *p;
    long pp, flag;
    int i, n, k, next, z;
    unsigned int c;

    if (!D_80062D98) {
        for (i = 0; i < 3; i++) {
            w->angle += 0x25000 / w->radius;
            w->height -= 15000 / (w->radius - 300);
            w->radius += w->height >> 3 < -109 ? 10 : -100 - (w->height >> 4);
            if (w->radius < 400)
                w->radius = 400;
            v->vx = w->radius;
            v->vy = w->height;
            v->vz = 0;
            rot->vx = 0;
            rot->vz = 0;
            rot->vy = w->angle;
            RotMatrixYXZ(rot, m);
            ApplyMatrixSV(m, v, v);
            w->trail[w->head].vx = v->vx + whirl_centre.vx;
            w->trail[w->head].vy = v->vy;
            w->trail[w->head].vz = v->vz + whirl_centre.vz;
            w->head = (w->head + 1) & 7;
        }
    }
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    n = w->frame;
    if (n >= 9)
        n = 8;
    k = (w->head - n) & 7;
    for (i = 1; i < n; i++) {
        q0->vx = q1->vx = w->trail[k].vx;
        q0->vy = w->trail[k].vy - 25;
        q1->vy = w->trail[k].vy + 25;
        q0->vz = q1->vz = w->trail[k].vz;
        next = (k + 1) & 7;
        q2->vx = q3->vx = w->trail[next].vx;
        q2->vy = w->trail[next].vy - 25;
        q3->vy = w->trail[next].vy + 25;
        q2->vz = q3->vz = w->trail[next].vz;
        p = whirl_packet;
        z = RotAverage4(q0, q1, q2, q3, (long *)&p->x0, (long *)&p->x1,
                        (long *)&p->x2, (long *)&p->x3, &pp, &flag);
        if (!(flag & 0x60000)) {
            p->tag = 0x08000000;
            *(unsigned int *)&p->r1 = col;
            *(unsigned int *)&p->r0 = col;
            if (i == n - 1) {
                col = 0x3A000000;
            } else {
                c = whirl_brightness << 4 >> 12;
                col += c << 16 | c << 8 | c;
            }
            *(unsigned int *)&p->r3 = col;
            *(unsigned int *)&p->r2 = col;
            AddPrim(&D_801517C0->ot[z >> 2], p);
            whirl_packet = p + 1;
        }
        k = next;
    }
    if (D_80062D98)
        return;
    if (++w->frame >= 51)
        w->state = -1;
}

/* A free streak, or none. */
WhirlWisp *whirl_streak_new(void)
{
    int i;

    for (i = 0; i < 100; i++) {
        if (whirl_streak_pool[i].state == -1) {
            whirl_streak_pool[i].state = 0;
            whirl_streak_pool[i].frame = 0;
            whirl_streak_pool[i].head = 0;
            return &whirl_streak_pool[i];
        }
    }
    return 0;
}

/* Runs the wisps; once told to end (state 1), ends when none is left. */
void whirl_wisps_task(void)
{
    WhirlTask *t = (WhirlTask *)&D_80162978[D_8015169C];
    int i, n;

    n = 0;
    for (i = 0; i < 100; i++) {
        if (whirl_wisp_pool[i].state != -1) {
            whirl_wisp(&whirl_wisp_pool[i]);
            n++;
        }
    }
    if (t->state == 1 && !n)
        t->state = -1;
}

/* Runs the streaks, as whirl_wisps_task the wisps, and counts the frames. */
void whirl_streaks_task(void)
{
    WhirlTask *t = (WhirlTask *)&D_80162978[D_8015169C];
    int i, n;

    n = 0;
    for (i = 0; i < 100; i++) {
        if (whirl_streak_pool[i].state != -1) {
            whirl_streak(&whirl_streak_pool[i]);
            n++;
        }
    }
    if (t->state == 1 && !n)
        t->state = -1;
    if (!D_80062D98)
        whirl_streak_frames++;
}

/* The funnel: grows and brightens for 15 frames, then for 30 swells on and fades, spinning. */
void whirl_funnel_task(void);

#ifdef NON_MATCHING
/* Block order (154 instructions to 156): the game puts the ending branch after the scale's stores, which then jump
 * to the drawing; a dozen if/else and goto forms tried. */
void whirl_funnel_task(void)
{
    MATRIX *m = &FUNNEL->m;
    VECTOR *scale = &FUNNEL->scale;
    WhirlTask *t = (WhirlTask *)&D_80162978[D_8015169C];
    int f;

    f = t->frame;
    if (f < 15) {
        whirl_funnel_draw.shade = (f << 7) / 15;
        scale->vy = 0x1500;
        scale->vx = scale->vz = f * 0x1500 / 15;
    } else {
        f -= 15;
        if (f < 0) {
            whirl_funnel_draw.shade = 0x80;
            scale->vy = scale->vx = scale->vz = 0x1500;
        } else if (f < 30) {
            whirl_funnel_draw.shade = -(f << 7) / 30 + 0x80;
            scale->vy = scale->vx = scale->vz = (f << 12) / 30 + 0x1500;
        } else {
            t->state = -1;
            return;
        }
    }
    RotMatrixYXZ(&whirl_funnel_rot, m);
    ScaleMatrix(m, scale);
    m->t[0] = t->pos.vx;
    m->t[1] = 0;
    m->t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, m, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    whirl_funnel_draw.model = whirl_funnel_model0;
    whirl_packet = battle_draw_part(&whirl_funnel_draw, D_801517C0->ot, 12, whirl_packet);
    whirl_funnel_draw.model = whirl_funnel_model1;
    whirl_packet = battle_draw_part(&whirl_funnel_draw, D_801517C0->ot, 12, whirl_packet);
    if (D_80062D98)
        return;
    whirl_funnel_rot.vy += 0x80;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/whirl/nonmatchings/whirl", whirl_funnel_task);
#endif

/* A target's: darkens the view, at frame 4 starts the wisps, streaks and funnel, spawns for 30 frames (a streak every
 * 5th, a wisp each), then dims the wisps over 15 and ends them; the hit at 34; done at 49. */
void whirl_target_task(void)
{
    WhirlTask *t = (WhirlTask *)&D_80162978[D_8015169C];
    WhirlTask *f;
    WhirlWisp *w;
    int n;

    if (D_80062D98)
        return;
    if (t->frame == 4) {
        whirl_wisps = &D_80162978[battle_task_start(whirl_wisps_task)];
        whirl_wisps->t.state = 0;
        whirl_streaks = &D_80162978[battle_task_start(whirl_streaks_task)];
        whirl_streaks->t.state = 0;
        whirl_funnel = &D_80162978[battle_task_start(whirl_funnel_task)];
        f = (WhirlTask *)whirl_funnel;
        f->pos = whirl_centre;
    }
    if (t->frame == 34)
        battle_queue_target_hit(t->target);
    if (!t->frame) {
        battle_ease_start(0x400, 4);
        D_800F5B70 = 0;
        D_800F5B71 = 0;
        D_800F5B72 = 0;
    }
    n = t->frame - 4;
    if (n >= 0) {
        if (n < 30) {
            if (n % 5 == 0) {
                w = whirl_streak_new();
                if (w) {
                    w->radius = rand() % 1000 + 5000;
                    w->height = 0;
                    w->angle = rand() & 0xFFF;
                }
            }
            w = whirl_wisp_new();
            if (w) {
                w->radius = rand() % 1000 + 5000;
                w->height = 0;
                w->angle = rand() & 0xFFF;
                w->state = 0;
            }
        } else {
            n = t->frame - 34;
            if (n < 15) {
                whirl_brightness = -(n << 12) / 15 + 0x1000;
            } else {
                whirl_wisps->t.state = -1;
                whirl_streaks->t.state = -1;
            }
        }
    }
    if (t->frame == 49)
        t->state = -1;
    t->frame++;
}

/* A target: empties the wisps and streaks, finds its bone, starts its task. */
void whirl_target(int target, int attacker)
{
    WhirlTask *t;
    int i;

    for (i = 0; i < 100; i++)
        whirl_wisp_pool[i].state = -1;
    for (i = 0; i < 100; i++)
        whirl_streak_pool[i].state = -1;
    battle_bone_position(target, D_801518E4[target].bone[0], &whirl_centre);
    whirl_centre.vy = 0;
    whirl_brightness = 0x1000;
    t = (WhirlTask *)&D_80162978[battle_task_start(whirl_target_task)];
    t->target = target;
    t->attacker = attacker;
    battle_sound(0x20, battle_pan_of(&whirl_centre), 0x4E);
}

/* Swaps the packet buffers each frame; when it's the last task running, brings the view back and ends. */
void whirl_flip_task(void)
{
    WhirlTask *t = (WhirlTask *)&D_80162978[D_8015169C];

    whirl_packet = whirl_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2) {
        battle_ease_start(0, 4);
        t->state = -1;
    }
}

void whirl_begin(int targets, int attacker)
{
    battle_queue_tim(whirl_tim, 0, 0, 0);
    battle_task_start(whirl_flip_task);
    battle_each_target(targets, attacker, 90, whirl_target);
}
