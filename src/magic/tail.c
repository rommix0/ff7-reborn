/* MAGIC/TAIL.BIN: 0x801B0000-0x801B1634, then its texture, models, flipbooks and sprites to 0x801D2C84, its packet
 * buffers to the end. A sweep of the tail: from beside the targets' middle a blast slides across the ground for 15
 * frames (sound 0x173; the stage's far colour goes black and eases back), drawing a flipbook at the attacker's bone,
 * leaving stretched rings, rocks and dust; each target it passes (sound 0x176 at it) gets a ring of sparks, swelling
 * domes round it, flames and dust, and the hit 20 frames later. GCC 2.6.3, ASPSX 2.21, -G0, divides checked
 * (--expand-div). */

#include "magic.h"

/* A flipbook: +4 its frames. */
typedef struct {
    unsigned char pad0[4];
    int frames;
} TailFlipbook;

/* battle_draw_sprite_set's flipbook, the packet's colour and code, the frame. */
typedef struct {
    TailFlipbook *book;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} TailSprites;

/* A task's record. The sweep: pos, v its step. Dust: pos, kind its flipbook. A rock: pos, v its velocity, spin, kind
 * its size. A spark: pos, v its velocity, spin and kind its turn. A flame, a dome: pos. A ring: v its foot. A
 * target's: v the target's bone. The first task: pos the targets' middle, attacker. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v;
    short spin, kind;
    short pad18[2];
    short target, attacker;
} TailTask;

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the stage's far colour */
extern short D_801590D4; /* the battle task running (D_801621F0) */
extern unsigned char tail_texture[];    /* the texture */
extern int tail_sweep_frames;                /* the sweep's flipbook's frames */
extern TailSprites tail_dust;        /* dust */
extern TailFlipbook *tail_dust_books[6];   /* dust's flipbooks */
extern TailSprites tail_flame;        /* a flame */
extern TailSprites tail_rock;        /* a rock */
extern TailSprites tail_spark;        /* a spark */
extern BattleDraw tail_ring_draw;         /* a ring */
extern VECTOR tail_ring_scale;             /* its scale */
extern SVECTOR tail_ring_rot;            /* the ring's turn */
extern BattleDraw tail_dome_draw;         /* a dome */
extern VECTOR tail_dome_scale;             /* its scale */
extern SVECTOR tail_dome_rot;            /* a dome's turn */
extern TailSprites tail_sweep_sprites;        /* the sweep's flipbook */
extern BattleDraw tail_sweep_draw;         /* the sweep */
extern unsigned char tail_packets[2][0xC000]; /* the packets of this frame and the last */
extern unsigned int *tail_packet;      /* the next free packet */
extern SVECTOR tail_attacker_bone;            /* the attacker's bone */
extern short tail_targets;              /* the targets not yet swept */

int rand(void);
int rsin(int a);
int rcos(int a);
int SquareRoot0(int a);
void battle_ease_start(int to, int n);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
int battle_task60_start(void (*fn)(void));
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(TailSprites *set, unsigned int *ot, int shift, void *p);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);

void tail_begin(int targets, int attacker);

void tail_start(int targets, int attacker)
{
    tail_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void tail_flip_task(void)
{
    TailTask *t = (TailTask *)&D_80162978[D_8015169C];

    tail_packet = (unsigned int *)tail_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void tail_dust_task(void)
{
    TailTask *s = (TailTask *)&D_801621F0[D_801590D4];

    battle_place_scaled(&s->pos, 0x2000, 0);
    tail_dust.book = tail_dust_books[s->kind];
    tail_dust.frame = s->frame;
    D_80163C74 = battle_draw_sprite_set(&tail_dust, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++s->frame == tail_dust_books[s->kind]->frames)
        s->state = -1;
}

/* A flame: a flipbook held on its last frame, growing and dimming; 24 frames. */
void tail_flame_task(void)
{
    TailTask *t = (TailTask *)&D_80162978[D_8015169C];
    int f = t->frame;

    if (f > 7)
        f = 7;
    battle_place_scaled(&t->pos, (short)(t->frame * 192 + 0x2000), 0);
    tail_flame.frame = f;
    tail_flame.r = tail_flame.g = tail_flame.b = 0x60 - t->frame * 4;
    tail_packet = battle_draw_sprite_set(&tail_flame, D_801517C0->ot, 12, tail_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 24)
        t->state = -1;
}

/* A rock: bounces off the ground, spinning, dimming from its 8th frame; 15 frames. */
void tail_rock_task(void)
{
    TailTask *s = (TailTask *)&D_80162978[D_8015169C];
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
    tail_rock.frame = s->kind;
    tail_rock.code = shade == 8 ? 0x2C : 0x2E;
    tail_rock.r = tail_rock.g = tail_rock.b = shade << 4;
    D_80163C74 = battle_draw_sprite_set(&tail_rock, D_801517C0->ot, 12, D_80163C74);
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
void tail_spark_task(void)
{
    TailTask *s = (TailTask *)&D_801621F0[D_801590D4];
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
    tail_spark.r = tail_spark.g = tail_spark.b = 0x80 - s->frame * 16;
    D_80163C74 = battle_draw_sprite_set(&tail_spark, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    s->pos.vx += s->v.vx;
    s->pos.vy += s->v.vy;
    s->pos.vz += s->v.vz;
    if (++s->frame == 8)
        s->state = -1;
}

/* A ring at the sweep's foot, facing the attacker's bone and stretched to reach it, dimming; 4 frames. */
void tail_ring_task(void)
{
    TailTask *t = (TailTask *)&D_80162978[D_8015169C];
    MATRIX look, m, world;
    SVECTOR dir;
    short d;

    RotMatrixYXZ(&tail_ring_rot, &m);
    dir.vx = t->v.vx - tail_attacker_bone.vx;
    dir.vy = t->v.vy - tail_attacker_bone.vy;
    dir.vz = t->v.vz - tail_attacker_bone.vz;
    d = SquareRoot0(dir.vx * dir.vx + dir.vy * dir.vy + dir.vz * dir.vz);
    battle_look_matrix(&dir, &look);
    MulMatrix0(&look, &m, &m);
    tail_ring_scale.vy = (d << 12) / 2600;
    ScaleMatrix(&m, &tail_ring_scale);
    m.t[0] = tail_attacker_bone.vx;
    m.t[1] = tail_attacker_bone.vy;
    m.t[2] = tail_attacker_bone.vz;
    CompMatrix(&D_800FA63C.m, &m, &world);
    SetRotMatrix(&world);
    SetTransMatrix(&world);
    SetFarColor(0, 0, 0);
    tail_ring_draw.shade = t->frame * 1024;
    tail_packet = battle_draw_part(&tail_ring_draw, D_801517C0->ot, 12, tail_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 4)
        t->state = -1;
}

/* A dome round a target: pulsing in width and dimming; 30 frames. */
void tail_dome_task(void)
{
    TailTask *t = (TailTask *)&D_80162978[D_8015169C];
    MATRIX world, m;

    RotMatrixYXZ(&tail_dome_rot, &m);
    tail_dome_scale.vx = tail_dome_scale.vz = (rsin(t->frame * 34) * 0x2000 >> 12) + 0x2000;
    ScaleMatrix(&m, &tail_dome_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &world);
    SetRotMatrix(&world);
    SetTransMatrix(&world);
    tail_dome_draw.shade = (unsigned int)rcos(t->frame * 34) >> 5;
    tail_packet = battle_draw_part(&tail_dome_draw, D_801517C0->ot, 12, tail_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 30)
        t->state = -1;
}

/* A target the sweep passed: a ring of 12 sparks, domes round it every 4 frames to 12, flames to 6, dust 19-29, the
 * hit at 20; 30 frames. */
void tail_hit_task(void)
{
    TailTask *t = (TailTask *)&D_80162978[D_8015169C];
    TailTask *s;
    MATRIX m;
    SVECTOR rot, v;
    short i, a, n, size;

    if (D_80062D98)
        return;
    if (!t->frame) {
        for (i = 0; i < 12; i++) {
            s = (TailTask *)&D_801621F0[battle_task60_start(tail_spark_task)];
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
            ApplyMatrixSV(&m, &v, &s->v);
        }
    }
    if (t->frame < 12 && !(t->frame % 4)) {
        n = t->frame >> 2;
        size = D_801518E4[t->target].size;
        s = (TailTask *)&D_80162978[battle_task_start(tail_dome_task)];
        s->pos.vx = t->v.vx + (rsin(n * 1365) * size >> 12);
        s->pos.vy = 0;
        s->pos.vz = t->v.vz + (rcos(n * 1365) * size >> 12);
    }
    if (t->frame < 6) {
        for (i = 0; i < 2; i++) {
            s = (TailTask *)&D_80162978[battle_task_start(tail_flame_task)];
            s->pos.vx = t->v.vx + rand() % 1600 - 800;
            s->pos.vy = -rand() % 500;
            s->pos.vz = t->v.vz + rand() % 1600 - 800;
        }
    }
    if (t->frame >= 19 && t->frame <= 29) {
        s = (TailTask *)&D_801621F0[battle_task60_start(tail_dust_task)];
        s->pos.vx = t->v.vx + rand() % 1200 - 600;
        s->pos.vy = t->v.vy + -rand() % 500 - 200;
        s->pos.vz = t->v.vz + rand() % 1200 - 600;
        s->kind = rand() % 2 + 2;
        s = (TailTask *)&D_801621F0[battle_task60_start(tail_dust_task)];
        s->pos.vx = t->v.vx + rand() % 1200 - 600;
        s->pos.vy = t->v.vy + -rand() % 500 - 200;
        s->pos.vz = t->v.vz + rand() % 1200 - 600;
        s->kind = rand() % 2;
    }
    if (t->frame == 20)
        battle_queue_target_hit(t->target);
    if (++t->frame == 30)
        t->state = -1;
}

/* The sweep: slides v a frame for 15 frames, a ring a frame, a rock every other, dust; each target within 600 of it
 * across gets its task, once. */
void tail_sweep_task(void)
{
    TailTask *t = (TailTask *)&D_80162978[D_8015169C];
    TailTask *s;
    SVECTOR v;
    short i, a;
    int d;

    battle_place_scaled(&tail_attacker_bone, 0x3000, 0);
    tail_sweep_sprites.frame = t->frame % tail_sweep_frames;
    tail_packet = battle_draw_sprite_set(&tail_sweep_sprites, D_801517C0->ot, 12, tail_packet);
    battle_place_scaled(&tail_attacker_bone, 0x1000, 0);
    SetFarColor(0, 0, 0);
    tail_packet = battle_draw_part(&tail_sweep_draw, D_801517C0->ot, 12, tail_packet);
    if (D_80062D98)
        return;
    s = (TailTask *)&D_80162978[battle_task_start(tail_ring_task)];
    s->v.vx = t->pos.vx;
    s->v.vz = t->pos.vz;
    s->v.vy = 0;
    s->kind = t->frame % 2 + 3;
    t->pos.vx += t->v.vx;
    if (!(t->frame & 1)) {
        s = (TailTask *)&D_80162978[battle_task_start(tail_rock_task)];
        s->pos.vx = t->pos.vx;
        s->pos.vz = t->pos.vz;
        s->pos.vy = 0;
        a = rand() % 4096;
        s->v.vx = (unsigned)rcos(a) * 25 >> 10;
        s->v.vz = (unsigned)rsin(a) * 25 >> 10;
        s->v.vy = -rand() % 200 - 100;
        s->kind = rand() % 16 + 4;
    }
    s = (TailTask *)&D_801621F0[battle_task60_start(tail_dust_task)];
    s->pos.vx = t->pos.vx + rand() % 200 - 100;
    s->pos.vz = t->pos.vz + rand() % 200 - 100;
    s->kind = 5;
    s->pos.vy = 0;
    for (i = 0; i < 10; i++) {
        if (!(tail_targets >> i & 1))
            continue;
        battle_bone_position(i, D_801518E4[i].bone[0], &v);
        d = v.vx - t->pos.vx;
        if (d < 0)
            d = -d;
        if (d >= 600)
            continue;
        s = (TailTask *)&D_80162978[battle_task_start(tail_hit_task)];
        battle_bone_position(i, D_801518E4[i].bone[0], &s->v);
        s->target = i;
        snd_request.id = 0x29;
        /* volatile: the game keeps snd_request's address out of a register in this loop */
        ((volatile SoundCommand *)&snd_request)->arg[0] = 0x40;
        ((volatile SoundCommand *)&snd_request)->arg[1] = 0x176;
        tail_targets ^= 1 << i;
        snd_submit_request();
    }
    if (++t->frame == 15)
        t->state = -1;
}

/* Starts the sweep beside the targets' middle, sound 0x173, and fades the stage's far colour to black and back. */
void tail_main_task(void)
{
    TailTask *t = (TailTask *)&D_80162978[D_8015169C];
    TailTask *s;
    MATRIX unused_m; /* the game's frame has room for these */
    VECTOR unused_v;

    if (D_80062D98)
        return;
    if (!t->frame) {
        s = (TailTask *)&D_80162978[battle_task_start(tail_sweep_task)];
        s->pos.vx = t->pos.vx + 0x1000;
        s->pos.vy = 0;
        s->pos.vz = t->pos.vz;
        s->v.vx = -0x222;
        s->v.vy = s->v.vz = 0;
        snd_request.id = 0x28;
        snd_request.arg[0] = 0x40;
        snd_request.arg[1] = 0x173;
        snd_submit_request();
        D_800F5B70 = D_800F5B71 = D_800F5B72 = 0;
        battle_ease_start(0xC00, 10);
    }
    if (++t->frame == 45) {
        t->state = -1;
        battle_ease_start(0, 10);
    }
}

void tail_begin(int targets, int attacker)
{
    TailTask *t;

    battle_task_start(tail_flip_task);
    tail_targets = targets;
    battle_queue_tim(tail_texture, 0, 0, 0);
    t = (TailTask *)&D_80162978[battle_task_start(tail_main_task)];
    t->attacker = attacker;
    battle_bone_position(attacker, D_801518E4[attacker].bone[15], &tail_attacker_bone);
    battle_targets_middle(targets, &t->pos);
}
