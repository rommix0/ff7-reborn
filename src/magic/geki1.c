/* MAGIC/GEKI1.BIN: 0x801B0000-0x801B0EF4, then its texture, sprites and model to 0x801BD4CC, its packet buffers to the
 * end. A shock wave runs along the ground from the attacker's bone to each target in 12 steps, each step leaving a ring
 * facing its way, a tumbling rock and a puff; at the target 8 rocks burst out (sound 0x14), dust rises while the
 * camera shakes, then the hit. Sound 0x173 at the start. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* A flipbook: +4 its frames. */
typedef struct {
    unsigned char pad0[4];
    int frames;
} Geki1Flipbook;

/* battle_draw_sprite_set's flipbook, the packet's colour and code, the frame. */
typedef struct {
    Geki1Flipbook *book;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} Geki1Sprites;

/* A task's record. The wave: pos, v its step, 12 frames. A rock: pos, v its velocity, spin, kind its size. A puff,
 * a dust sprite: pos, kind its flipbook. A ring: v its foot, kind its step. A target's: v the target's bone, 35 frames,
 * the burst at 10, dust 7-13, the hit at 12. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v;
    short spin, kind;
    short pad18[2];
    short target;
} Geki1Task;

extern short D_801590D4; /* the battle task running (D_801621F0) */
extern BattleVec D_801031E8; /* the point the camera looks at */
extern unsigned char geki1_texture[]; /* the texture */
extern int geki1_puff_frames; /* the puff's frames */
extern Geki1Sprites geki1_dust; /* dust */
extern Geki1Flipbook *geki1_dust_books[2]; /* dust's two flipbooks */
extern Geki1Sprites geki1_puff; /* the puff */
extern Geki1Sprites geki1_rock; /* a rock */
extern SVECTOR geki1_ring_rot; /* the ring's turn */
extern BattleDraw geki1_ring_draw; /* the ring */
extern unsigned char geki1_packets[2][0xC000]; /* the packets of this frame and the last */
extern unsigned int *geki1_packet; /* the next free packet */
extern SVECTOR geki1_attacker_bone; /* the attacker's bone */

int rand(void);
int rsin(int a);
int rcos(int a);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
int battle_task60_start(void (*fn)(void));
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(Geki1Sprites *set, unsigned int *ot, int shift, void *p);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_queue_tim(void *tim, short page, short x, short y);

void geki1_begin(int targets, int attacker);

void geki1_start(int targets, int attacker)
{
    geki1_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void geki1_flip_task(void)
{
    Geki1Task *t = (Geki1Task *)&D_80162978[D_8015169C];

    geki1_packet = (unsigned int *)geki1_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void geki1_dust_task(void)
{
    Geki1Task *s = (Geki1Task *)&D_801621F0[D_801590D4];

    battle_place_scaled(&s->pos, 0x2000, 0);
    geki1_dust.book = geki1_dust_books[s->kind];
    geki1_dust.frame = s->frame;
    D_80163C74 = battle_draw_sprite_set(&geki1_dust, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++s->frame == geki1_dust_books[s->kind]->frames)
        s->state = -1;
}

void geki1_puff_task(void)
{
    Geki1Task *s = (Geki1Task *)&D_80162978[D_8015169C];

    battle_place_scaled(&s->pos, 0x2000, 0);
    geki1_puff.frame = s->frame;
    geki1_packet = battle_draw_sprite_set(&geki1_puff, D_801517C0->ot, 12, geki1_packet);
    if (D_80062D98)
        return;
    if (++s->frame == geki1_puff_frames)
        s->state = -1;
}

/* A rock: bounces off the ground, spinning, dimming from its 8th frame; 15 frames. */
void geki1_rock_task(void)
{
    Geki1Task *s = (Geki1Task *)&D_80162978[D_8015169C];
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
    geki1_rock.frame = s->kind;
    geki1_rock.code = shade == 8 ? 0x2C : 0x2E;
    geki1_rock.r = geki1_rock.g = geki1_rock.b = shade << 4;
    D_80163C74 = battle_draw_sprite_set(&geki1_rock, D_801517C0->ot, 12, D_80163C74);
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

/* A ring at the wave's foot, facing away from the attacker, growing with its step; 4 frames. */
void geki1_ring_task(void)
{
    Geki1Task *t = (Geki1Task *)&D_80162978[D_8015169C];
    MATRIX look, m, world;
    SVECTOR dir;
    VECTOR scale;

    dir.vx = t->v.vx - geki1_attacker_bone.vx;
    dir.vy = 0;
    dir.vz = t->v.vz - geki1_attacker_bone.vz;
    battle_look_matrix(&dir, &look);
    RotMatrixYXZ(&geki1_ring_rot, &m);
    MulMatrix0(&look, &m, &m);
    scale.vx = scale.vy = scale.vz = t->kind * 384 + 0xE00;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->v.vx;
    m.t[1] = 0;
    m.t[2] = t->v.vz;
    CompMatrix(&D_800FA63C.m, &m, &world);
    SetRotMatrix(&world);
    SetTransMatrix(&world);
    geki1_ring_draw.shade = 0x60 - t->frame * 24;
    geki1_packet = battle_draw_part(&geki1_ring_draw, D_801517C0->ot, 12, geki1_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 4)
        t->state = -1;
}

/* The wave: a step a frame for 12, each leaving a ring, a rock and a puff. */
void geki1_wave_task(void)
{
    Geki1Task *w = (Geki1Task *)&D_80162978[D_8015169C];
    Geki1Task *s;
    short a;

    if (D_80062D98)
        return;
    s = (Geki1Task *)&D_80162978[battle_task_start(geki1_ring_task)];
    s->v.vx = w->pos.vx;
    s->v.vz = w->pos.vz;
    s->v.vy = 0;
    s->kind = w->frame;
    w->pos.vx += w->v.vx;
    w->pos.vz += w->v.vz;
    s = (Geki1Task *)&D_80162978[battle_task_start(geki1_rock_task)];
    s->pos.vx = w->pos.vx;
    s->pos.vz = w->pos.vz;
    s->pos.vy = 0;
    a = rand() % 4096;
    s->v.vx = (unsigned)rcos(a) * 25 >> 10;
    s->v.vz = (unsigned)rsin(a) * 25 >> 10;
    s->v.vy = -rand() % 200 - 100;
    s->kind = rand() % 16 + 4;
    s = (Geki1Task *)&D_80162978[battle_task_start(geki1_puff_task)];
    s->pos.vx = w->pos.vx + rand() % 600 - 300;
    s->pos.vz = w->pos.vz + rand() % 600 - 300;
    s->pos.vy = 0;
    if (++w->frame == 12)
        w->state = -1;
}

void geki1_target_task(void)
{
    Geki1Task *t = (Geki1Task *)&D_80162978[D_8015169C];
    Geki1Task *s;
    MATRIX unused_m; /* the game's frame has room for these */
    VECTOR unused_v;
    short i, a;

    if (D_80062D98)
        return;
    if (!t->frame) {
        s = (Geki1Task *)&D_80162978[battle_task_start(geki1_wave_task)];
        s->pos.vx = geki1_attacker_bone.vx;
        s->pos.vy = 0;
        s->pos.vz = geki1_attacker_bone.vz;
        s->v.vx = (t->v.vx - geki1_attacker_bone.vx) / 10;
        s->v.vz = (t->v.vz - geki1_attacker_bone.vz) / 10;
        s->v.vy = 0;
    }
    if (t->frame == 10) {
        for (i = 0; i < 8; i++) {
            s = (Geki1Task *)&D_80162978[battle_task_start(geki1_rock_task)];
            s->pos.vx = t->v.vx + rand() % 400 - 200;
            s->pos.vz = t->v.vz + rand() % 400 - 200;
            s->pos.vy = 0;
            a = rand() % 4096;
            s->v.vx = (unsigned)rcos(a) * 25 >> 10;
            s->v.vz = (unsigned)rsin(a) * 25 >> 10;
            s->v.vy = -rand() % 200 - 100;
            s->kind = rand() % 20;
        }
        snd_request.id = 0x29;
        snd_request.arg[0] = 0x40;
        snd_request.arg[1] = 0x14;
        snd_submit_request();
    }
    if (t->frame >= 7 && t->frame < 14) {
        s = (Geki1Task *)&D_801621F0[battle_task60_start(geki1_dust_task)];
        s->pos.vx = t->v.vx + rand() % 1200 - 600;
        s->pos.vy = t->v.vy + rand() % 1200 - 600;
        s->pos.vz = t->v.vz + rand() % 1200 - 600;
        s->kind = 0;
        s = (Geki1Task *)&D_801621F0[battle_task60_start(geki1_dust_task)];
        s->pos.vx = t->v.vx + rand() % 1600 - 800;
        s->pos.vy = t->v.vy + rand() % 1600 - 800;
        s->pos.vz = t->v.vz + rand() % 1600 - 800;
        s->kind = 1;
        D_801031E8.y += 32 - t->frame % 2 * 64; /* the camera shakes */
    }
    if (t->frame == 12)
        battle_queue_target_hit(t->target);
    if (++t->frame == 35)
        t->state = -1;
}

void geki1_target(int target, int attacker)
{
    Geki1Task *t = (Geki1Task *)&D_80162978[battle_task_start(geki1_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[0], &geki1_attacker_bone);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->v);
    t->target = target;
}

void geki1_begin(int targets, int attacker)
{
    battle_task_start(geki1_flip_task);
    battle_queue_tim(geki1_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, geki1_target);
    snd_request.id = 0x28;
    snd_request.arg[0] = 0x40;
    snd_request.arg[1] = 0x173;
    snd_submit_request();
}
