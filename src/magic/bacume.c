/* MAGIC/BACUME.BIN: 0x801B0000-0x801B0E40, then its texture, sprites and model. A ring opens before the attacker,
 * turned to each target (4 frames apart), and for 23 frames sparks fly out of it, each leaving a fading grey streak;
 * the camera shakes while the ring lasts; the target flinches and is hit at frame 20; the fog darkens; sound 0x61 at
 * the attacker. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* The sprite sets battle_draw_sprite_set draws (battle_scene.c's). */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned int rgbc;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

extern struct {
    unsigned char r, g, b;
} D_800F5B70; /* the fog's colour */

POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_ease_start(int to, int n);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
void battle_start_actor_flipbook(int actor, int kind, int scale);
int rsin(int a);
int rcos(int a);
int ratan2(int y, int x);
void RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
long RotAverage4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                 long *p, long *flag);

/* A target's task: from the attacker's bone 8 to the target's bone 0, 30 frames and until no streak is left. */
typedef struct {
    short state, frame;
    SVECTOR from, to;
    short pad14[4];
    short target;
} BacumeShot;

/* A spark (off its drift) or the ring, at pos turned by rot. */
typedef struct {
    short state, frame;
    SVECTOR pos, off, rot;
} BacumeSpark;

/* A streak of the pool: a quad from a to b, 8 frames, growing taller and darker. */
typedef struct {
    short used, frame;
    SVECTOR a, b;
} BacumeStreak;

extern unsigned char bacume_texture[]; /* the texture */
extern BattleSpriteSet bacume_spark; /* the spark */
extern short bacume_ring_shade; /* the ring's shade, /16 x 7 */
extern VECTOR bacume_ring_scale; /* the ring's scale */
extern BattleDraw bacume_ring_draw; /* the ring */
extern SVECTOR bacume_turn; /* the turn to the target */
extern SVECTOR bacume_ring_place; /* the ring's place from the attacker */
extern MATRIX bacume_turn_matrix;
extern short bacume_spark_angle; /* a spark's angle */
extern BacumeStreak bacume_streaks[200];
extern unsigned char bacume_packets[2][0xC000]; /* past the file: the packets of this frame and the last */
extern void *bacume_packet; /* the next free packet */
extern BattleVec D_801031E8; /* BATTLE.X's: the camera's target */

void bacume_begin(int targets, int attacker);

void bacume_start(int targets, int attacker)
{
    bacume_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void bacume_flip_task(void)
{
    BacumeShot *t = (BacumeShot *)&D_80162978[D_8015169C];

    bacume_packet = bacume_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void bacume_draw_streak(BacumeStreak *s)
{
    SVECTOR v[4];
    long pz, flag, z;
    POLY_G4 *p;
    int h0, h1, rgb;

    h0 = (s->frame + 1) * 30 + 30;
    h1 = s->frame * 30 + 30;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    v[0].vx = s->a.vx;
    v[0].vy = s->a.vy - h0;
    v[0].vz = s->a.vz;
    v[1].vx = s->b.vx;
    v[1].vy = s->b.vy - h1;
    v[1].vz = s->b.vz;
    v[2].vx = s->a.vx;
    v[2].vy = h0 + s->a.vy;
    v[2].vz = s->a.vz;
    v[3].vx = s->b.vx;
    v[3].vy = h1 + s->b.vy;
    v[3].vz = s->b.vz;
    rgb = 0x3A000000;
    p = bacume_packet;
    z = RotAverage4(&v[0], &v[1], &v[2], &v[3], (long *)&p->x0, (long *)&p->x1, (long *)&p->x2, (long *)&p->x3, &pz,
                    &flag);
    if (z > 0) {
        rgb += (8 - s->frame) * 0x101010;
        p->tag = 0x08000000;
        *(int *)&p->r0 = *(int *)&p->r2 = rgb - 0x101010;
        *(int *)&p->r1 = *(int *)&p->r3 = rgb;
        AddPrim(&D_801517C0->ot[z >> 2], p);
        bacume_packet = p + 1;
    }
    if (D_80062D98)
        return;
    if (++s->frame == 8)
        s->used = 0;
}

/* Draws the streaks; how many there are. */
int bacume_draw_streaks(void)
{
    int i, n = 0;

    for (i = 0; i < 200; i++) {
        if (bacume_streaks[i].used) {
            bacume_draw_streak(&bacume_streaks[i]);
            n++;
        }
    }
    return n;
}

/* A free streak of the pool, marked used; 0 if none. */
BacumeStreak *bacume_new_streak(void)
{
    int i;

    for (i = 0; i < 200; i++) {
        if (!bacume_streaks[i].used) {
            bacume_streaks[i].used = 1;
            return &bacume_streaks[i];
        }
    }
    return 0;
}

void bacume_spark_task(void)
{
    BacumeSpark *t = (BacumeSpark *)&D_80162978[D_8015169C];
    SVECTOR v;
    MATRIX m;
    long flag;

    v.vx = t->off.vx;
    v.vy = t->off.vy;
    v.vz = t->off.vz;
    RotMatrixYXZ(&t->rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    RotTransSV(&v, &v, &flag);
    battle_place_scaled(&v, 0x2000, 0);
    bacume_spark.frame = t->frame % 2;
    bacume_packet = battle_draw_sprite_set(&bacume_spark, D_801517C0->ot, 12, bacume_packet);
    if (D_80062D98)
        return;
    t->off.vx += -t->off.vx / 4;
    t->off.vy += -t->off.vy / 4;
    t->off.vz -= 300;
    if (++t->frame == 10)
        t->state = -1;
}

/* A spark's emitter: each frame it leaves a streak from where its spark was to where it is. */
void bacume_emitter_task(void)
{
    BacumeSpark *t = (BacumeSpark *)&D_80162978[D_8015169C];
    SVECTOR unused, a, b; /* unused takes the game's frame its first 8 bytes */
    MATRIX m;
    long flag;
    BacumeStreak *s;

    if (D_80062D98)
        return;
    a.vx = t->off.vx;
    a.vy = t->off.vy;
    a.vz = t->off.vz;
    b.vx = t->off.vx += -t->off.vx / 4;
    b.vy = t->off.vy += -t->off.vy / 4;
    b.vz = t->off.vz -= 300;
    RotMatrixYXZ(&t->rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    RotTransSV(&a, &a, &flag);
    RotTransSV(&b, &b, &flag);
    s = bacume_new_streak();
    if (s) {
        s->a.vx = a.vx;
        s->a.vy = a.vy;
        s->a.vz = a.vz;
        s->b.vx = b.vx;
        s->b.vy = b.vy;
        s->b.vz = b.vz;
        s->frame = 0;
    }
    if (++t->frame == 10)
        t->state = -1;
}

void bacume_ring_task(void)
{
    BacumeSpark *t = (BacumeSpark *)&D_80162978[D_8015169C];
    MATRIX m, cm;
    short f;

    RotMatrixYXZ(&t->rot, &m);
    ScaleMatrix(&m, &bacume_ring_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &cm);
    SetRotMatrix(&cm);
    SetTransMatrix(&cm);
    f = t->frame % 5;
    bacume_ring_draw.clut = f * 192;
    bacume_ring_draw.shade = bacume_ring_shade * 112 / 6;
    bacume_packet = battle_draw_part(&bacume_ring_draw, D_801517C0->ot, 12, bacume_packet);
    if (D_80062D98)
        return;
    if (t->frame < 6)
        bacume_ring_shade++;
    if (t->frame >= 31)
        bacume_ring_shade--;
    D_801031E8.y += (short)(t->frame % 2) * 64 - 32;
    if (++t->frame == 36)
        t->state = -1;
}

void bacume_target_task(void)
{
    BacumeShot *t = (BacumeShot *)&D_80162978[D_8015169C];
    BacumeSpark *s;
    short n, i;
    long flag;

    n = bacume_draw_streaks();
    if (D_80062D98)
        return;
    if (!t->frame) {
        bacume_turn.vy = ratan2(t->to.vx - t->from.vx, t->to.vz - t->from.vz);
        bacume_turn.vx = bacume_turn.vz = 0;
        RotMatrixYXZ(&bacume_turn, &bacume_turn_matrix);
        bacume_turn_matrix.t[0] = bacume_turn_matrix.t[1] = bacume_turn_matrix.t[2] = 0;
        SetRotMatrix(&bacume_turn_matrix);
        SetTransMatrix(&bacume_turn_matrix);
        bacume_ring_place.vx = 0;
        bacume_ring_place.vy = 0;
        bacume_ring_place.vz = 0x960;
        RotTransSV(&bacume_ring_place, &bacume_ring_place, &flag);
        s = (BacumeSpark *)&D_80162978[battle_task_start(bacume_ring_task)];
        s->pos.vx = t->from.vx + bacume_ring_place.vx;
        s->pos.vy = t->from.vy + bacume_ring_place.vy;
        s->pos.vz = t->from.vz + bacume_ring_place.vz;
        s->rot.vy = bacume_turn.vy + 0x800;
        s->rot.vx = s->rot.vz = 0;
    }
    if (t->frame >= 1 && t->frame <= 23) {
        s = (BacumeSpark *)&D_80162978[battle_task_start(bacume_emitter_task)];
        bacume_spark_angle = rand() % 4096;
        s->off.vx = rcos(bacume_spark_angle) * 375U >> 9;
        s->off.vy = rsin(bacume_spark_angle) * 375U >> 9;
        s->off.vz = 5000;
        s->pos.vx = t->from.vx;
        s->pos.vy = t->from.vy;
        s->pos.vz = t->from.vz;
        s->rot.vy = bacume_turn.vy;
        s->rot.vx = s->rot.vz = 0;
        for (i = 0; i < 2; i++) {
            s = (BacumeSpark *)&D_80162978[battle_task_start(bacume_spark_task)];
            bacume_spark_angle = rand() % 4096;
            s->off.vx = rcos(bacume_spark_angle) * 375U >> 9;
            s->off.vy = rsin(bacume_spark_angle) * 375U >> 9;
            s->off.vz = 5000;
            s->pos.vx = t->from.vx;
            s->pos.vy = t->from.vy;
            s->pos.vz = t->from.vz;
            s->rot.vy = bacume_turn.vy;
            s->rot.vx = s->rot.vz = 0;
        }
    }
    if (t->frame == 20) {
        battle_start_actor_flipbook(t->target, 0x31, 0x4000);
        battle_queue_target_hit(t->target);
    }
    if (++t->frame >= 30 && !n) {
        battle_ease_start(0, 10);
        t->state = -1;
    }
}

void bacume_target(int target, int attacker)
{
    BacumeShot *t = (BacumeShot *)&D_80162978[battle_task_start(bacume_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[8], &t->from);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    t->target = target;
}

void bacume_begin(int targets, int attacker)
{
    short i;

    battle_task_start(bacume_flip_task);
    battle_queue_tim(bacume_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, bacume_target);
    for (i = 0; i < 200; i++)
        bacume_streaks[i].used = 0;
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x61, attacker, 0x40);
    D_800F5B70.r = D_800F5B70.g = D_800F5B70.b = 0;
    battle_ease_start(0xC00, 8);
}
