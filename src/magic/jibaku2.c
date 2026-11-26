/* MAGIC/JIBAKU2.BIN: 0x801B0000-0x801B16D8, then its texture, flipbooks, sprites and model to 0x801D2548, its packet
 * buffers to the end. A blast at the attacker for each target: smoke gathers for 15 frames, then rocks and a ring of
 * sparks fly out (sound 0x98), domes swell every 4 frames, flames and drifting smoke, more smoke; the hit at 40.
 * Sound 0x13E at the attacker; the stage's far colour goes black and eases back. GCC 2.6.3, ASPSX 2.21, -G0,
 * divides checked (--expand-div). */

#include "magic.h"

/* A flipbook: +4 its frames. */
typedef struct {
    unsigned char pad0[4];
    int frames;
} Jibaku2Flipbook;

/* battle_draw_sprite_set's flipbook, the packet's colour and code, the frame. */
typedef struct {
    Jibaku2Flipbook *book;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} Jibaku2Sprites;

/* A task's record. Smoke: pos, v its drift (kind 5), kind its flipbook. A rock: pos, v its velocity, spin, kind its
 * size. A spark: pos, v its velocity, spin and kind its turn. A flame, a dome: pos. A target's: v the attacker's hit
 * bone. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v;
    short spin, kind;
    short pad18[2];
    short target, attacker;
} Jibaku2Task;

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the stage's far colour */
extern short D_801590D4; /* the battle task running (D_801621F0) */
extern unsigned char jibaku2_texture[]; /* the texture */
extern Jibaku2Sprites jibaku2_smoke; /* smoke */
extern Jibaku2Flipbook *jibaku2_smoke_books[7]; /* smoke's flipbooks */
extern Jibaku2Sprites jibaku2_flame; /* a flame */
extern Jibaku2Sprites jibaku2_rock; /* a rock */
extern Jibaku2Sprites jibaku2_spark; /* a spark */
extern BattleDraw jibaku2_dome_draw; /* a dome */
extern VECTOR jibaku2_dome_scale; /* its scale */
extern unsigned char jibaku2_packets[2][0xC000]; /* the packets of this frame and the last */
extern unsigned int *jibaku2_packet; /* the next free packet */

int rand(void);
int rsin(int a);
int rcos(int a);
void RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
void battle_ease_start(int to, int n);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
int battle_task60_start(void (*fn)(void));
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(Jibaku2Sprites *set, unsigned int *ot, int shift, void *p);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(int id, int actor, int pan); /* the game passes ints */

void jibaku2_begin(int targets, int attacker);

void jibaku2_start(int targets, int attacker)
{
    jibaku2_begin(targets, attacker);
}

/* The middle of the targets' hit bones; nothing here calls it. */
void jibaku2_targets_middle(short mask, SVECTOR *out)
{
    VECTOR sum;
    SVECTOR p;
    short i, n;

    n = 0;
    sum.vx = sum.vy = sum.vz = 0;
    for (i = 0; i < 10; i++) {
        if (mask >> i & 1) {
            battle_bone_position(i, D_801518E4[i].bone[0], &p);
            n++;
            sum.vx += p.vx;
            sum.vy += p.vy;
            sum.vz += p.vz;
        }
    }
    out->vx = sum.vx / n;
    out->vy = sum.vy / n;
    out->vz = sum.vz / n;
}

/* A vector of y base +- range, tipped a little at random. */
void jibaku2_tipped_vector(short base, short range, SVECTOR *out)
{
    SVECTOR v, r;
    MATRIX m;

    v.vx = v.vz = 0;
    v.vy = base + (rand() % range * 2 - range);
    r.vy = 0;
    r.vx = rand() % 800 - 400;
    r.vz = rand() % 800 - 400;
    RotMatrix(&r, &m);
    ApplyMatrixSV(&m, &v, out);
}

/* Sets the GTE to draw at pos turned by rot and scaled, pushed dist away from the eye; nothing here calls it. */
void jibaku2_set_gte(SVECTOR *pos, SVECTOR *rot, short scale, int dist)
{
    MATRIX m, r;
    VECTOR n;
    long flag;
    short i;

    for (i = 0; i < 3; i++)
        m.m[0][i] = m.m[1][i] = m.m[2][i] = 0;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(pos, (VECTOR *)m.t, &flag);
    if (dist) {
        VectorNormal((VECTOR *)m.t, &n);
        m.t[0] += dist * n.vx >> 12;
        m.t[1] += dist * n.vy >> 12;
        m.t[2] += dist * n.vz >> 12;
    }
    m.m[0][0] = m.m[1][1] = m.m[2][2] = scale;
    RotMatrixYXZ(rot, &r);
    MulMatrix(&m, &r);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void jibaku2_flip_task(void)
{
    Jibaku2Task *t = (Jibaku2Task *)&D_80162978[D_8015169C];

    jibaku2_packet = (unsigned int *)jibaku2_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* Fades the stage's far colour to black and eases it in over 20 frames, then back out at frame 40. */
void jibaku2_fade_task(void)
{
    Jibaku2Task *t = (Jibaku2Task *)&D_80162978[D_8015169C];

    if (!t->frame) {
        D_800F5B70 = D_800F5B71 = D_800F5B72 = 0;
        battle_ease_start(0x1000, 20);
    }
    if (++t->frame == 40) {
        battle_ease_start(0, 20);
        t->state = -1;
    }
}

/* Smoke: a flipbook of kind's; kind 5 drifts. */
void jibaku2_smoke_task(void)
{
    Jibaku2Task *s = (Jibaku2Task *)&D_80162978[D_8015169C];

    battle_place_scaled(&s->pos, s->kind == 5 ? 0x3000 : 0x2000, 0);
    jibaku2_smoke.book = jibaku2_smoke_books[s->kind];
    jibaku2_smoke.frame = s->frame;
    jibaku2_packet = battle_draw_sprite_set(&jibaku2_smoke, D_801517C0->ot, 12, jibaku2_packet);
    if (D_80062D98)
        return;
    if (s->kind == 5) {
        s->pos.vx += s->v.vx;
        s->pos.vy += s->v.vy;
        s->pos.vz += s->v.vz;
    }
    if (++s->frame == jibaku2_smoke_books[s->kind]->frames)
        s->state = -1;
}

/* A flame: a flipbook held on its last frame, growing and dimming; 24 frames. */
void jibaku2_flame_task(void)
{
    Jibaku2Task *t = (Jibaku2Task *)&D_80162978[D_8015169C];
    int f = t->frame;

    if (f > 7)
        f = 7;
    battle_place_scaled(&t->pos, (short)(t->frame * 192 + 0x2000), 0);
    jibaku2_flame.frame = f;
    jibaku2_flame.r = jibaku2_flame.g = jibaku2_flame.b = 0x60 - t->frame * 4;
    jibaku2_packet = battle_draw_sprite_set(&jibaku2_flame, D_801517C0->ot, 12, jibaku2_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 24)
        t->state = -1;
}

/* A rock: bounces off the ground, spinning, dimming from its 7th frame; 15 frames. */
void jibaku2_rock_task(void)
{
    Jibaku2Task *s = (Jibaku2Task *)&D_801621F0[D_801590D4];
    MATRIX m, scale;
    SVECTOR rot;
    long flag;
    short i, shade;
    int size;

    for (i = 0; i < 3; i++)
        scale.m[0][i] = scale.m[1][i] = scale.m[2][i] = 0;
    shade = 8;
    if (s->frame >= 7)
        shade = 15 - s->frame;
    rot.vx = rot.vy = 0;
    rot.vz = s->spin;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&s->pos, (VECTOR *)scale.t, &flag);
    size = 0x2800;
    if (s->kind < 4)
        size = 0x2000;
    scale.m[2][2] = size;
    scale.m[1][1] = size;
    scale.m[0][0] = size;
    RotMatrixYXZ(&rot, &m);
    MulMatrix(&scale, &m);
    SetRotMatrix(&scale);
    SetTransMatrix(&scale);
    jibaku2_rock.frame = s->kind;
    jibaku2_rock.code = shade == 8 ? 0x2C : 0x2E;
    jibaku2_rock.r = jibaku2_rock.g = jibaku2_rock.b = shade << 4;
    D_80163C74 = battle_draw_sprite_set(&jibaku2_rock, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    s->pos.vx += s->v.vx;
    s->pos.vy += s->v.vy;
    s->pos.vz += s->v.vz;
    if (s->pos.vy > 0) {
        s->pos.vy = 0;
        s->v.vy *= -1;
    }
    s->v.vy += 20;
    s->spin += 0x200;
    if (++s->frame == 15)
        s->state = -1;
}

/* A spark of the ring: flat on the ground, flying out and dimming; 8 frames. */
void jibaku2_spark_task(void)
{
    Jibaku2Task *s = (Jibaku2Task *)&D_801621F0[D_801590D4];
    MATRIX m, scale;
    SVECTOR rot;
    long flag;
    short i;

    for (i = 0; i < 3; i++)
        scale.m[0][i] = scale.m[1][i] = scale.m[2][i] = 0;
    rot.vz = s->spin + 0x400;
    rot.vx = 0;
    rot.vy = s->kind;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&s->pos, (VECTOR *)scale.t, &flag);
    scale.m[0][0] = scale.m[1][1] = scale.m[2][2] = 0x6000;
    MulMatrix(&scale, &D_800FA63C.m);
    RotMatrixYXZ(&rot, &m);
    MulMatrix(&scale, &m);
    SetRotMatrix(&scale);
    SetTransMatrix(&scale);
    jibaku2_spark.r = jibaku2_spark.g = jibaku2_spark.b = 0x80 - s->frame * 16;
    D_80163C74 = battle_draw_sprite_set(&jibaku2_spark, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    s->pos.vx += s->v.vx;
    s->pos.vy += s->v.vy;
    s->pos.vz += s->v.vz;
    if (++s->frame == 8)
        s->state = -1;
}

/* A dome of the blast: turning, swelling and dimming; 30 frames. */
void jibaku2_dome_task(void)
{
    Jibaku2Task *t = (Jibaku2Task *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX world, m;

    rot.vx = 0;
    rot.vy = t->frame << 6;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &m);
    jibaku2_dome_scale.vx = jibaku2_dome_scale.vz = (t->frame << 8) + 0x3000;
    jibaku2_dome_scale.vy = (t->frame << 8) + 0x2000;
    ScaleMatrix(&m, &jibaku2_dome_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &world);
    SetRotMatrix(&world);
    SetTransMatrix(&world);
    jibaku2_dome_draw.shade = 0x80 - t->frame * 4;
    jibaku2_packet = battle_draw_part(&jibaku2_dome_draw, D_801517C0->ot, 12, jibaku2_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 30)
        t->state = -1;
}

/* The blast at the attacker: smoke gathering to frame 15; then 12 rocks and a ring of 12 sparks (sound 0x98 at the
 * attacker); domes every 4 frames to 26; flames and drifting smoke 16-20; more smoke 33-43; the hit at 40; 50
 * frames. */
void jibaku2_blast_task(void);

#ifdef NON_MATCHING
/* Scheduling only: the game loads t->v before the sparks' and smoke's first stores, and makes i << 8 as
 * (i << 16) >> 8 (a dozen forms tried). */
void jibaku2_blast_task(void)
{
    BattleTask *tasks = D_80162978;
    Jibaku2Task *t = (Jibaku2Task *)&tasks[D_8015169C];
    Jibaku2Task *s;
    SVECTOR v, rot;
    MATRIX m;
    long flag;
    short i, a;
    int n;

    if (D_80062D98)
        return;
    if (t->frame < 15) {
        s = (Jibaku2Task *)&tasks[battle_task_start(jibaku2_smoke_task)];
        s->pos.vx = t->v.vx + rand() % 1200 - 600;
        s->pos.vy = t->v.vy + rand() % 1200 - 600;
        s->pos.vz = t->v.vz + rand() % 1200 - 600;
        s->kind = rand() % 4;
    }
    if (t->frame == 15) {
        for (i = 0; i < 12; i++) {
            s = (Jibaku2Task *)&D_801621F0[battle_task60_start(jibaku2_rock_task)];
            s->pos.vx = t->v.vx + rand() % 400 - 200;
            s->pos.vz = t->v.vz + rand() % 400 - 200;
            s->pos.vy = 0;
            jibaku2_tipped_vector(-300, 100, &s->v);
            s->kind = rand() % 20;
        }
        for (i = 0; i < 12; i++) {
            s = (Jibaku2Task *)&D_801621F0[battle_task60_start(jibaku2_spark_task)];
            s->pos.vy = 0;
            s->pos.vx = t->v.vx;
            s->pos.vz = t->v.vz;
            s->spin = a = -rand() % 1024;
            v.vx = (unsigned int)(rcos(a) * 25) >> 9;
            v.vy = (unsigned int)(rsin(a) * 25) >> 9;
            v.vz = 0;
            rot.vx = rot.vz = 0;
            s->kind = rot.vy = i << 8;
            RotMatrixYXZ(&rot, &m);
            m.t[0] = m.t[1] = m.t[2] = 0;
            SetRotMatrix(&m);
            SetTransMatrix(&m);
            RotTransSV(&v, &s->v, &flag);
        }
        battle_play_effect_at_actor(0x98, t->attacker, 0);
    }
    if (t->frame >= 15 && t->frame < 27 && !(t->frame % 4)) {
        n = (t->frame - 15) >> 2;
        s = (Jibaku2Task *)&D_80162978[battle_task_start(jibaku2_dome_task)];
        s->pos.vx = t->v.vx + (rsin(n * 1365) * 1200 >> 12);
        s->pos.vy = 0;
        s->pos.vz = t->v.vz + (rcos(n * 1365) * 1200 >> 12);
    }
    if (t->frame >= 16 && t->frame < 21) {
        for (i = 0; i < 4; i++) {
            s = (Jibaku2Task *)&D_80162978[battle_task_start(jibaku2_flame_task)];
            s->pos.vx = t->v.vx + rand() % 1600 - 800;
            s->pos.vy = -rand() % 1200;
            s->pos.vz = t->v.vz + rand() % 1600 - 800;
        }
        for (i = 0; i < 8; i++) {
            a = rand() % 4096;
            s = (Jibaku2Task *)&D_80162978[battle_task_start(jibaku2_smoke_task)];
            s->pos.vy = -200;
            s->pos.vx = t->v.vx;
            s->pos.vz = t->v.vz;
            s->v.vx = (unsigned int)(rsin(a) * 15) >> 10;
            s->v.vz = (unsigned int)(rcos(a) * 15) >> 10;
            s->v.vy = -rand() % 40 - 120;
            s->kind = 5;
        }
    }
    if (t->frame >= 33 && t->frame < 44) {
        s = (Jibaku2Task *)&D_80162978[battle_task_start(jibaku2_smoke_task)];
        s->pos.vx = t->v.vx + rand() % 1200 - 600;
        s->pos.vy = t->v.vy + rand() % 1200 - 600;
        s->pos.vz = t->v.vz + rand() % 1200 - 600;
        s->kind = 4;
        s = (Jibaku2Task *)&D_80162978[battle_task_start(jibaku2_smoke_task)];
        s->pos.vx = t->v.vx + rand() % 1200 - 600;
        s->pos.vy = t->v.vy + rand() % 1200 - 600;
        s->pos.vz = t->v.vz + rand() % 1200 - 600;
        s->kind = 6;
    }
    if (t->frame == 40)
        battle_queue_target_hit(t->target);
    if (++t->frame == 50)
        t->state = -1;
}
#else
INCLUDE_ASM("asm/magic/jibaku2/nonmatchings/jibaku2", jibaku2_blast_task);
#endif

void jibaku2_target(int target, int attacker)
{
    Jibaku2Task *t = (Jibaku2Task *)&D_80162978[battle_task_start(jibaku2_blast_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[0], &t->v);
    t->target = target;
    t->attacker = attacker;
}

void jibaku2_begin(int targets, int attacker)
{
    battle_task_start(jibaku2_flip_task);
    battle_queue_tim(jibaku2_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, jibaku2_target);
    battle_play_effect_at_actor(0x13E, attacker, 0);
    battle_task_start(jibaku2_fade_task);
}
