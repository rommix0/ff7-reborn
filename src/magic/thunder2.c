/* MAGIC/THUNDER2.BIN: 0x801B0000-0x801B151C, then its texture, models, flipbooks and sprites to 0x801D220C, its
 * packet buffers to the end. A bolt runs along the ground from the attacker's bone 9 to each target, 4 frames apart,
 * in 14 steps, each step drawing a beam back to the attacker's bone with a glow, and leaving a rock every other;
 * at the target (frame 10) a ring of 12 sparks, domes round it every 4 frames to 21, flames on frames 11 to 13 (effect
 * 0x7C at it), dust 27 to 33, the hit at 30; 60 frames. Sound 0x119 at the attacker; the stage's far colour goes
 * black and eases back once the last task ends. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* A flipbook: +4 its frames. */
typedef struct {
    unsigned char pad0[4];
    int frames;
} Thunder2Flipbook;

/* battle_draw_sprite_set's flipbook, the packet's colour and code, the frame. */
typedef struct {
    Thunder2Flipbook *book;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} Thunder2Sprites;

/* A task's record. The bolt: pos, v its step. Dust: pos, kind its flipbook. A rock: pos, v its velocity, spin, kind
 * its size. A spark: pos, v its velocity, spin and kind its turn. A flame, a dome: pos. A beam: v its foot, kind its
 * glow's frame. A target's: v the target's bone. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v;
    short spin, kind;
    short pad18[2];
    short target;
} Thunder2Task;

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the stage's far colour */
extern short D_801590D4; /* the battle task running (D_801621F0) */
extern unsigned char thunder2_texture[];    /* the texture */
extern Thunder2Sprites thunder2_dust;    /* dust */
extern Thunder2Flipbook *thunder2_dust_books[4]; /* dust's flipbooks */
extern Thunder2Sprites thunder2_flame;    /* a flame */
extern Thunder2Sprites thunder2_rock;    /* a rock */
extern Thunder2Sprites thunder2_spark;    /* a spark */
extern Thunder2Sprites thunder2_glow;    /* the beam's glow */
extern SVECTOR thunder2_beam_rot;            /* the beam's turn */
extern SVECTOR thunder2_foot_rot;            /* the foot's turn */
extern BattleDraw thunder2_beam_draw;         /* the beam's foot */
extern BattleDraw thunder2_dome_draw;         /* a dome */
extern VECTOR thunder2_dome_scale;             /* its scale */
extern unsigned char thunder2_packets[2][0xC000]; /* the packets of this frame and the last */
extern unsigned int *thunder2_packet;      /* the next free packet */
extern SVECTOR thunder2_attacker_bone;            /* the attacker's bone */

int rand(void);
int rsin(int a);
int rcos(int a);
int SquareRoot0(int a);
void RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
void battle_ease_start(int to, int n);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
void RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
int battle_task60_start(void (*fn)(void));
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(Thunder2Sprites *set, unsigned int *ot, int shift, void *p);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(int id, int actor, int pan); /* the game passes ints */

void thunder2_begin(int targets, int attacker);

void thunder2_start(int targets, int attacker)
{
    thunder2_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; when it's the last task running, eases the far colour back and ends. */
void thunder2_flip_task(void)
{
    Thunder2Task *t = (Thunder2Task *)&D_80162978[D_8015169C];

    thunder2_packet = (unsigned int *)thunder2_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2) {
        battle_ease_start(0, 10);
        t->state = -1;
    }
}

void thunder2_dust_task(void)
{
    Thunder2Task *s = (Thunder2Task *)&D_801621F0[D_801590D4];

    battle_place_scaled(&s->pos, 0x2000, 0);
    thunder2_dust.book = thunder2_dust_books[s->kind];
    thunder2_dust.frame = s->frame;
    D_80163C74 = battle_draw_sprite_set(&thunder2_dust, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++s->frame == thunder2_dust_books[s->kind]->frames)
        s->state = -1;
}

/* A flame: a flipbook held on its last frame, growing and dimming; 24 frames. */
void thunder2_flame_task(void)
{
    Thunder2Task *t = (Thunder2Task *)&D_80162978[D_8015169C];
    int f = t->frame;

    if (f > 7)
        f = 7;
    battle_place_scaled(&t->pos, (short)(t->frame * 192 + 0x2000), 0);
    thunder2_flame.frame = f;
    thunder2_flame.r = thunder2_flame.g = thunder2_flame.b = 0x60 - t->frame * 4;
    thunder2_packet = battle_draw_sprite_set(&thunder2_flame, D_801517C0->ot, 12, thunder2_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 24)
        t->state = -1;
}

/* A rock: bounces off the ground, spinning, dimming from its 8th frame; 15 frames. */
void thunder2_rock_task(void)
{
    Thunder2Task *s = (Thunder2Task *)&D_80162978[D_8015169C];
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
    size = 0x2000;
    if (s->kind < 4)
        size = 0x1400;
    scale.m[2][2] = size;
    scale.m[1][1] = size;
    scale.m[0][0] = size;
    RotMatrixYXZ(&rot, &m);
    MulMatrix(&scale, &m);
    SetRotMatrix(&scale);
    SetTransMatrix(&scale);
    thunder2_rock.frame = s->kind;
    thunder2_rock.code = shade == 8 ? 0x2C : 0x2E;
    thunder2_rock.r = thunder2_rock.g = thunder2_rock.b = shade << 4;
    D_80163C74 = battle_draw_sprite_set(&thunder2_rock, D_801517C0->ot, 12, D_80163C74);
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
void thunder2_spark_task(void)
{
    Thunder2Task *s = (Thunder2Task *)&D_801621F0[D_801590D4];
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
    thunder2_spark.r = thunder2_spark.g = thunder2_spark.b = 0x80 - s->frame * 16;
    D_80163C74 = battle_draw_sprite_set(&thunder2_spark, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    s->pos.vx += s->v.vx;
    s->pos.vy += s->v.vy;
    s->pos.vz += s->v.vz;
    if (++s->frame == 8)
        s->state = -1;
}

/* A beam from the attacker's bone to the bolt's foot, its glow dimming, and a ring at the foot facing away from the
 * attacker, shrinking and dimming; 4 frames. */
void thunder2_beam_task(void)
{
    Thunder2Task *t = (Thunder2Task *)&D_80162978[D_8015169C];
    MATRIX look, m, w;
    SVECTOR dir;
    VECTOR scale;
    short d;

    dir.vx = t->v.vx - thunder2_attacker_bone.vx;
    dir.vy = t->v.vy - thunder2_attacker_bone.vy;
    dir.vz = t->v.vz - thunder2_attacker_bone.vz;
    d = SquareRoot0(dir.vx * dir.vx + dir.vy * dir.vy + dir.vz * dir.vz);
    battle_look_matrix(&dir, &look);
    RotMatrix(&thunder2_beam_rot, &m);
    MulMatrix0(&look, &m, &m);
    scale.vx = (d << 12) / 2000;
    scale.vy = scale.vz = 0x2000;
    ScaleMatrix(&m, &scale);
    m.t[0] = thunder2_attacker_bone.vx;
    m.t[1] = thunder2_attacker_bone.vy;
    m.t[2] = thunder2_attacker_bone.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    thunder2_glow.r = thunder2_glow.g = thunder2_glow.b = 0x80 - t->frame * 32;
    thunder2_glow.frame = t->kind;
    D_80163C74 = battle_draw_sprite_set(&thunder2_glow, D_801517C0->ot, 12, D_80163C74);
    dir.vx = t->v.vx - thunder2_attacker_bone.vx;
    dir.vy = 0;
    dir.vz = t->v.vz - thunder2_attacker_bone.vz;
    battle_look_matrix(&dir, &look);
    RotMatrixYXZ(&thunder2_foot_rot, &m);
    MulMatrix0(&look, &m, &m);
    scale.vx = scale.vy = scale.vz = 0x1000 - t->frame * 512;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->v.vx;
    m.t[1] = 0;
    m.t[2] = t->v.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    thunder2_beam_draw.shade = 0x60 - t->frame * 24;
    thunder2_packet = battle_draw_part(&thunder2_beam_draw, D_801517C0->ot, 12, thunder2_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 4)
        t->state = -1;
}

/* A dome of the blast: turning, swelling and dimming; 30 frames. */
void thunder2_dome_task(void)
{
    Thunder2Task *t = (Thunder2Task *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX world, m;

    rot.vx = 0;
    rot.vy = t->frame << 6;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &m);
    thunder2_dome_scale.vx = thunder2_dome_scale.vz = (t->frame << 8) + 0x3000;
    thunder2_dome_scale.vy = (t->frame << 8) + 0x2000;
    ScaleMatrix(&m, &thunder2_dome_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &world);
    SetRotMatrix(&world);
    SetTransMatrix(&world);
    thunder2_dome_draw.shade = 0x80 - t->frame * 4;
    thunder2_packet = battle_draw_part(&thunder2_dome_draw, D_801517C0->ot, 12, thunder2_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 30)
        t->state = -1;
}

/* The bolt: a step a frame for 14, each drawing a beam, a rock every other. */
void thunder2_bolt_task(void)
{
    Thunder2Task *t = (Thunder2Task *)&D_80162978[D_8015169C];
    Thunder2Task *s;
    short a;

    if (D_80062D98)
        return;
    s = (Thunder2Task *)&D_80162978[battle_task_start(thunder2_beam_task)];
    s->v.vx = t->pos.vx;
    s->v.vz = t->pos.vz;
    s->v.vy = 0;
    s->kind = t->frame % 4 + 3;
    t->pos.vx += t->v.vx;
    t->pos.vz += t->v.vz;
    if (!(t->frame & 1)) {
        s = (Thunder2Task *)&D_80162978[battle_task_start(thunder2_rock_task)];
        s->pos.vx = t->pos.vx;
        s->pos.vz = t->pos.vz;
        s->pos.vy = 0;
        a = rand() % 4096;
        s->v.vx = (unsigned)rcos(a) * 25 >> 10;
        s->v.vz = (unsigned)rsin(a) * 25 >> 10;
        s->v.vy = -rand() % 200 - 100;
        s->kind = rand() % 16 + 4;
    }
    if (++t->frame == 14)
        t->state = -1;
}

/* A target's: the bolt; at frame 10 a ring of 12 sparks; domes every 4 frames to 21; flames 11-13 (effect 0x7C); dust
 * 27-33; the hit at 30; 60 frames. */
void thunder2_target_task(void)
{
    Thunder2Task *t = (Thunder2Task *)&D_80162978[D_8015169C];
    Thunder2Task *s;
    SVECTOR v, rot;
    MATRIX m;
    long flag;
    short i, a;
    int n;

    if (D_80062D98)
        return;
    if (!t->frame) {
        s = (Thunder2Task *)&D_80162978[battle_task_start(thunder2_bolt_task)];
        s->pos.vx = thunder2_attacker_bone.vx;
        s->pos.vy = 0;
        s->pos.vz = thunder2_attacker_bone.vz;
        s->v.vx = (t->v.vx - thunder2_attacker_bone.vx) / 10;
        s->v.vz = (t->v.vz - thunder2_attacker_bone.vz) / 10;
        s->v.vy = 0;
    }
    if (t->frame == 10) {
        for (i = 0; i < 12; i++) {
            s = (Thunder2Task *)&D_801621F0[battle_task60_start(thunder2_spark_task)];
            s->pos.vx = t->v.vx;
            s->pos.vy = 0;
            s->pos.vz = t->v.vz;
            s->spin = a = -rand() % 1024;
            v.vx = (unsigned int)(rcos(a) * 5) >> 7;
            v.vy = (unsigned int)(rsin(a) * 5) >> 7;
            v.vz = 0;
            rot.vx = rot.vz = 0;
            s->kind = rot.vy = ((unsigned int)i << 16) >> 8;
            RotMatrixYXZ(&rot, &m);
            m.t[0] = m.t[1] = m.t[2] = 0;
            SetRotMatrix(&m);
            SetTransMatrix(&m);
            RotTransSV(&v, &s->v, &flag);
        }
    }
    if (t->frame >= 10 && t->frame < 22 && !(t->frame % 4)) {
        n = (t->frame - 10) >> 2;
        s = (Thunder2Task *)&D_80162978[battle_task_start(thunder2_dome_task)];
        s->pos.vx = t->v.vx + (rsin(n * 1365) * 600 >> 12);
        s->pos.vy = 0;
        s->pos.vz = t->v.vz + (rcos(n * 1365) * 600 >> 12);
    }
    if (t->frame >= 11 && t->frame <= 13) {
        for (i = 0; i < 2; i++) {
            s = (Thunder2Task *)&D_80162978[battle_task_start(thunder2_flame_task)];
            s->pos.vx = t->v.vx + rand() % 1600 - 800;
            s->pos.vy = -rand() % 500;
            s->pos.vz = t->v.vz + rand() % 1600 - 800;
        }
        battle_play_effect_at_actor(0x7C, t->target, 0);
    }
    if (t->frame >= 27 && t->frame <= 33) {
        s = (Thunder2Task *)&D_801621F0[battle_task60_start(thunder2_dust_task)];
        s->pos.vx = t->v.vx + rand() % 1200 - 600;
        s->pos.vy = t->v.vy + -rand() % 500 - 200;
        s->pos.vz = t->v.vz + rand() % 1200 - 600;
        s->kind = rand() % 2 + 2;
        s = (Thunder2Task *)&D_801621F0[battle_task60_start(thunder2_dust_task)];
        s->pos.vx = t->v.vx + rand() % 1200 - 600;
        s->pos.vy = t->v.vy + -rand() % 500 - 200;
        s->pos.vz = t->v.vz + rand() % 1200 - 600;
        s->kind = rand() % 2;
    }
    if (t->frame == 30)
        battle_queue_target_hit(t->target);
    if (++t->frame == 60)
        t->state = -1;
}

void thunder2_target(int target, int attacker)
{
    Thunder2Task *t = (Thunder2Task *)&D_80162978[battle_task_start(thunder2_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &thunder2_attacker_bone);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->v);
    t->target = target;
}

void thunder2_begin(int targets, int attacker)
{
    battle_task_start(thunder2_flip_task);
    battle_queue_tim(thunder2_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, thunder2_target);
    battle_play_effect_at_actor(0x119, attacker, 0);
    D_800F5B70 = D_800F5B71 = D_800F5B72 = 0;
    battle_ease_start(0xC00, 10);
}
