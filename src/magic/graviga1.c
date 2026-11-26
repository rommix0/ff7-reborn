/* MAGIC/GRAVIGA1.BIN, Demi3 (one of two): 0x801B0000-0x801B14F4, then its TIM, two flipbooks, two sprites and their
 * sets, and the streaks' table to 0x801D17B4. At each target (8 frames apart) the screen eases white, a ball flies from
 * the attacker (frames 4-12, sound 0x50); at frame 12 a sphere swells and fades, three swirls spin and for 40 frames
 * dark streaks shoot out from the target (sound 0x4A); at 16 two rings of sprites turn round it; the hit lands at
 * 19. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_draw_sprite_set's set (battle_scene.c's BattleSpriteSet), its colour a byte at a time. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} Graviga1Sprites;

/* A sprite as battle_draw_sprite draws it (battle_scene.c's BattleSprite, its colour a byte at a time). */
typedef struct {
    unsigned int xy;
    unsigned int uvwh;
    unsigned char r, g, b, code;
    unsigned int tpage_clut;
} Graviga1Sprite;

/* A streak: a thin quad on the floor plane round the target, from its far end in to its near end. */
typedef struct {
    short state, frame;
    SVECTOR from, to;
    SVECTOR wide0, wide3; /* the screen offsets of its first and last corners from the near end's */
} Graviga1Streak;

/* A streak's packet (a POLY_G4, its colours as words). */
typedef struct {
    unsigned int tag;
    unsigned int rgbc0;
    short x0, y0;
    unsigned int rgbc1;
    short x1, y1;
    unsigned int rgbc2;
    short x2, y2;
    unsigned int rgbc3;
    short x3, y3;
} Graviga1StreakPacket;

/* A task of the file; state is also a phase offset for the rings and swirls. */
typedef struct {
    short state, frame;
    short target, attacker;
    SVECTOR pos;
    SVECTOR vel; /* the ball's a frame; a ring's turn; a swirl's x, y offset */
    short dist; /* from the camera; a ring's radius */
    short scale;
} Graviga1Task;

/* The streak's ends on the scratchpad. */
typedef struct {
    SVECTOR from, to, along;
} Graviga1StreakScratch;

/* The scratchpad while a streak is placed: its normal in and out. */
typedef struct {
    VECTOR v;
    SVECTOR n;
} Graviga1NormalScratch;

#define STREAK_SCRATCH ((Graviga1StreakScratch *)0x1F800000)
#define NORMAL_SCRATCH ((Graviga1NormalScratch *)0x1F800000)

void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(Graviga1Sprites *set, unsigned int *ot, int shift, void *p);
void *battle_draw_sprite(Graviga1Sprite *s, unsigned int *ot, int shift, void *p);
void battle_add_draw_mode(void *ot, unsigned short tpage);
int battle_pan_of(SVECTOR *v);
void battle_ease_start(int to, int n);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int VectorNormalS(VECTOR *v0, SVECTOR *v1);
long RotTransPers3(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, long *sxy0, long *sxy1, long *sxy2, long *p, long *flag);
void AddPrim(void *ot, void *p);
int rand(void);
int rsin(int a);
int rcos(int a);

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the stage's far colour */
extern unsigned char graviga1_tim[]; /* the TIM */
extern Graviga1Sprites graviga1_trail_sprites; /* the ball's trail */
extern Graviga1Sprite graviga1_sphere_sprite; /* the sphere */
extern Graviga1Sprite graviga1_ring_sprite; /* a ring's sprite */
extern Graviga1Sprites graviga1_swirl_sprites; /* the swirl */
extern Graviga1Streak graviga1_streaks[20]; /* the streaks, state -1 free */
extern unsigned char graviga1_packets[2][0xF000]; /* past the file: the packets of this frame and the last */
extern void *graviga1_packet; /* the next free packet */

/* A trail sprite: its flipbook to frame 5. */
void graviga1_trail_task(void)
{
    Graviga1Task *t = (Graviga1Task *)&D_80162978[D_8015169C];
    MATRIX *m = battle_place_scaled(&t->pos, 0x1200, 0);

    if (m->t[2] > 0) {
        battle_add_draw_mode(&D_801517C0->ot[m->t[2] >> 4], 0x20);
        graviga1_trail_sprites.frame = t->frame;
        graviga1_packet = battle_draw_sprite_set(&graviga1_trail_sprites, D_801517C0->ot, 12, graviga1_packet);
    }
    if (D_80062D98)
        return;
    if (++t->frame >= 5)
        t->state = -1;
}

/* The ball: 8 frames to the target, a trail sprite each. */
void graviga1_ball_task(void)
{
    Graviga1Task *t = (Graviga1Task *)&D_80162978[D_8015169C];
    Graviga1Task *p;

    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    p = (Graviga1Task *)&D_80162978[battle_task_start(graviga1_trail_task)];
    p->pos = t->pos;
    if (++t->frame >= 8)
        t->state = -1;
}

/* The sphere: swells over 15 frames, holds 20, swells on and fades over 15. */
void graviga1_sphere_task(void)
{
    Graviga1Task *t = (Graviga1Task *)&D_80162978[D_8015169C];
    MATRIX *m;
    int f = t->frame;
    short scale;

    if (f < 15) {
        graviga1_sphere_sprite.r = graviga1_sphere_sprite.g = graviga1_sphere_sprite.b = 0x80;
        scale = (f * 9 << 10) / 15 + 0x100;
    } else if ((f -= 15) < 20) {
        graviga1_sphere_sprite.r = graviga1_sphere_sprite.g = graviga1_sphere_sprite.b = 0x80;
        scale = 0x2500;
    } else if ((f -= 20) < 15) {
        graviga1_sphere_sprite.r = graviga1_sphere_sprite.g = graviga1_sphere_sprite.b = -(f << 7) / 15 + 0x80;
        scale = (f * 27 << 8) / 15 + 0x2500;
    } else {
        t->state = -1;
        return;
    }
    m = battle_place_scaled(&t->pos, scale, t->dist);
    if (m->t[2] > 0) {
        battle_add_draw_mode(&D_801517C0->ot[m->t[2] >> 4], 0x20);
        graviga1_packet = battle_draw_sprite(&graviga1_sphere_sprite, D_801517C0->ot, 12, graviga1_packet);
    }
    if (!D_80062D98)
        t->frame++;
}

/* A ring of 16 sprites round the target, turning and breathing: fades in over 5 frames, holds 30, out over 5. */
void graviga1_ring_task(void)
{
    Graviga1Task *t = (Graviga1Task *)&D_80162978[D_8015169C];
    SVECTOR v;
    SVECTOR unused; /* declared and never used: the game's frame has room for it */
    MATRIX m;
    int f = t->frame;
    int r, i, a, s;

    if (f < 5) {
        graviga1_ring_sprite.r = graviga1_ring_sprite.g = graviga1_ring_sprite.b = (f << 7) / 5;
    } else if ((f -= 5) < 30) {
        graviga1_ring_sprite.r = graviga1_ring_sprite.g = graviga1_ring_sprite.b = 0x80;
    } else if ((f -= 30) < 5) {
        graviga1_ring_sprite.r = graviga1_ring_sprite.g = graviga1_ring_sprite.b = -(f << 7) / 5 + 0x80;
    } else {
        t->state = -1;
        return;
    }
    r = t->dist * ((rsin(((t->state + t->frame) << 12) / 30) << 10 >> 12) + 0xC00) >> 12;
    for (i = 0; i < 16; i++) {
        a = (t->frame << 6) + (i << 8);
        s = rsin(a);
        v.vx = (s * rcos(a) >> 12) * r >> 12;
        v.vy = rcos(a) * r >> 12;
        v.vz = 0;
        RotMatrixYXZ(&t->vel, &m);
        ApplyMatrixSV(&m, &v, &v);
        v.vx += t->pos.vx;
        v.vy += t->pos.vy;
        v.vz += t->pos.vz;
        battle_place_scaled(&v, 0x900, 0);
        graviga1_packet = battle_draw_sprite(&graviga1_ring_sprite, D_801517C0->ot, 12, graviga1_packet);
    }
    if (D_80062D98)
        return;
    t->vel.vx += 80;
    t->vel.vy += 64;
    t->vel.vz += 80;
    t->frame++;
}

/* A swirl: its 12 frames from its phase, fading in over 5 frames, holding 40, out over 5. */
void graviga1_swirl_task(void)
{
    Graviga1Task *t = (Graviga1Task *)&D_80162978[D_8015169C];
    MATRIX *m;
    int f = t->frame;

    if (f < 5) {
        graviga1_swirl_sprites.r = graviga1_swirl_sprites.g = graviga1_swirl_sprites.b = (f << 7) / 5;
    } else if ((f -= 5) < 40) {
        graviga1_swirl_sprites.r = graviga1_swirl_sprites.g = graviga1_swirl_sprites.b = 0x80;
    } else if ((f -= 40) < 5) {
        graviga1_swirl_sprites.r = graviga1_swirl_sprites.g = graviga1_swirl_sprites.b = -(f << 7) / 5 + 0x80;
    } else {
        t->state = -1;
        return;
    }
    graviga1_swirl_sprites.frame = (t->frame + t->state) % 12;
    m = battle_place_scaled(&t->pos, t->scale, t->dist);
    m->t[0] += t->vel.vx;
    m->t[1] += t->vel.vy;
    SetTransMatrix(m);
    graviga1_packet = battle_draw_sprite_set(&graviga1_swirl_sprites, D_801517C0->ot, 12, graviga1_packet);
    if (!D_80062D98)
        t->frame++;
}

/* A streak: its near end runs in over 2 frames, then its far end follows over 2. */
void graviga1_streak_draw(Graviga1Streak *t)
{
    SVECTOR *from = &STREAK_SCRATCH->from;
    SVECTOR *to = &STREAK_SCRATCH->to;
    SVECTOR *along = &STREAK_SCRATCH->along;
    Graviga1StreakPacket *p;
    long otz, dummy, flag;
    int f;

    to->vx = t->to.vx;
    from->vx = t->from.vx;
    along->vx = to->vx - from->vx;
    to->vy = t->to.vy;
    from->vy = t->from.vy;
    along->vy = to->vy - from->vy;
    from->vz = 0;
    to->vz = 0;
    along->vz = 0;
    f = t->frame;
    if (f < 2) {
        to->vx = from->vx + along->vx * f / 2;
        to->vy = from->vy + along->vy * f / 2;
    } else if ((f -= 2) < 2) {
        from->vx = from->vx + along->vx * f / 2;
        from->vy = from->vy + along->vy * f / 2;
    } else {
        t->state = -1;
        return;
    }
    p = graviga1_packet;
    otz = RotTransPers3(from, from + 1, from + 1, (long *)&p->x1, (long *)&p->x2, (long *)&p->x2, &dummy, &flag);
    if (!(flag & 0x60000)) {
        p->tag = 0x08000000;
        p->rgbc0 = p->rgbc1 = p->rgbc3 = 0x3A000000;
        p->rgbc2 = 0x3A606060;
        p->x0 = p->x2 + t->wide0.vx;
        p->y0 = p->y2 + t->wide0.vy;
        p->x3 = p->x2 + t->wide3.vx;
        p->y3 = p->y2 + t->wide3.vy;
        AddPrim(&D_801517C0->ot[otz >> 2], p);
        graviga1_packet = p + 1;
    }
    if (!D_80062D98)
        t->frame++;
}

/* Draws the streaks running; how many. */
int graviga1_streaks_draw(void)
{
    int i, n = 0;

    for (i = 0; i < 20; i++) {
        if (graviga1_streaks[i].state != -1) {
            graviga1_streak_draw(&graviga1_streaks[i]);
            n++;
        }
    }
    return n;
}

/* The streaks: for 40 frames five a frame start on the floor round the target, 500-2000 out and 1000-2000 long;
 * ends when the last is done. */
void graviga1_streaks_task(void)
{
    Graviga1Task *t = (Graviga1Task *)&D_80162978[D_8015169C];
    VECTOR *v = &NORMAL_SCRATCH->v;
    SVECTOR *n = &NORMAL_SCRATCH->n;
    MATRIX *m;
    int i, k, far, near, a, sn, cs;

    if (!D_80062D98) {
        if (t->frame < 40) {
            for (k = 0; k < 5; k++) {
                for (i = 0; i < 20; i++) {
                    if (graviga1_streaks[i].state != -1)
                        continue;
                    graviga1_streaks[i].frame = 0;
                    graviga1_streaks[i].state = 0;
                    near = rand() % 1500 + 500;
                    far = near + 1000 + rand() % 1000;
                    a = rand() & 0xFFF;
                    sn = rsin(a);
                    cs = rcos(a);
                    graviga1_streaks[i].from.vx = far * sn >> 12;
                    graviga1_streaks[i].from.vy = far * cs >> 12;
                    graviga1_streaks[i].to.vx = near * sn >> 12;
                    graviga1_streaks[i].to.vy = near * cs >> 12;
                    v->vx = graviga1_streaks[i].to.vy - graviga1_streaks[i].from.vy;
                    v->vy = graviga1_streaks[i].from.vx - graviga1_streaks[i].to.vx;
                    v->vz = 0;
                    VectorNormalS(v, n);
                    graviga1_streaks[i].wide0.vx = (n->vx + n->vy) >> 12;
                    graviga1_streaks[i].wide0.vy = (n->vy - n->vx) >> 12;
                    graviga1_streaks[i].wide3.vx = (n->vy - n->vx) >> 12;
                    graviga1_streaks[i].wide3.vy = (-n->vy - n->vx) >> 12;
                    break;
                }
            }
        }
        t->frame++;
    }
    m = battle_place_scaled(&t->pos, 0x1000, 0);
    battle_add_draw_mode(&D_801517C0->ot[m->t[2] >> 4], 0x20);
    if (!graviga1_streaks_draw())
        t->state = -1;
    battle_add_draw_mode(&D_801517C0->ot[m->t[2] >> 4], 0x40);
}

/* A target's timeline: the white ease, the ball, the sphere, swirls and streaks, the rings, the hit. */
void graviga1_target_task(void)
{
    Graviga1Task *t = (Graviga1Task *)&D_80162978[D_8015169C];
    Graviga1Task *p;
    SVECTOR to;
    SVECTOR unused; /* declared and never used: the game's frame has room for it */
    int f;

    if (D_80062D98)
        return;
    f = t->frame;
    if (f == 0) {
        battle_ease_start(0x400, 4);
        D_800F5B70 = 0xFF;
        D_800F5B71 = 0xFF;
        D_800F5B72 = 0xFF;
    }
    if ((f -= 4) == 0) {
        p = (Graviga1Task *)&D_80162978[battle_task_start(graviga1_ball_task)];
        battle_bone_position(t->attacker, D_801518E4[t->attacker].bone[0], &p->pos);
        to = t->pos;
        p->vel.vx = (to.vx - p->pos.vx) / 8;
        p->vel.vy = (to.vy - p->pos.vy) / 8;
        p->vel.vz = (to.vz - p->pos.vz) / 8;
        battle_sound(0x20, battle_pan_of(&p->pos), 0x50);
    }
    if (f == 12) {
        p = (Graviga1Task *)&D_80162978[battle_task_start(graviga1_ring_task)];
        p->state = 0;
        p->pos = t->pos;
        p->dist = 1000;
        p->vel.vx = p->vel.vy = p->vel.vz = 0;
        p = (Graviga1Task *)&D_80162978[battle_task_start(graviga1_ring_task)];
        p->state = 15;
        p->pos = t->pos;
        p->dist = 1000;
        p->vel.vx = 0;
        p->vel.vy = 0x400;
        p->vel.vz = 0;
    }
    if (f == 8) {
        p = (Graviga1Task *)&D_80162978[battle_task_start(graviga1_swirl_task)];
        p->state = 0;
        p->pos = t->pos;
        p->vel.vx = 0;
        p->vel.vy = -500;
        p->dist = -D_801518E4[t->target].size;
        p->scale = 0x2000;
        p = (Graviga1Task *)&D_80162978[battle_task_start(graviga1_swirl_task)];
        p->state = 2;
        p->pos = t->pos;
        p->vel.vx = -300;
        p->vel.vy = 0;
        p->dist = -D_801518E4[t->target].size;
        p->scale = 0x2000;
        p = (Graviga1Task *)&D_80162978[battle_task_start(graviga1_swirl_task)];
        p->state = 4;
        p->pos = t->pos;
        p->vel.vx = 300;
        p->vel.vy = 200;
        p->dist = -D_801518E4[t->target].size;
        p->scale = 0x2000;
        p = (Graviga1Task *)&D_80162978[battle_task_start(graviga1_sphere_task)];
        p->pos = t->pos;
        p->dist = -D_801518E4[t->target].size;
        battle_sound(0x20, battle_pan_of(&p->pos), 0x4A);
        p = (Graviga1Task *)&D_80162978[battle_task_start(graviga1_streaks_task)];
        p->pos = t->pos;
    }
    if (f == 15)
        battle_queue_target_hit(t->target);
    if (f >= 15)
        t->state = -1;
    t->frame++;
}

void graviga1_target(int target, int attacker)
{
    Graviga1Task *t = (Graviga1Task *)&D_80162978[battle_task_start(graviga1_target_task)];

    t->target = target;
    t->attacker = attacker;
    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
}

/* Swaps the packet buffers each frame; when it's the last task running, eases the screen back and ends. */
void graviga1_flip_task(void)
{
    Graviga1Task *t = (Graviga1Task *)&D_80162978[D_8015169C];

    graviga1_packet = graviga1_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2) {
        battle_ease_start(0, 4);
        t->state = -1;
    }
}

void graviga1_start(int targets, int attacker)
{
    int i;

    battle_queue_tim(graviga1_tim, 0, 0, 0);
    battle_task_start(graviga1_flip_task);
    for (i = 0; i < 20; i++)
        graviga1_streaks[i].state = -1;
    battle_each_target(targets, attacker, 8, graviga1_target);
}
