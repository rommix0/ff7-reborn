/* MAGIC/SHOWER.BIN: 0x801B0000-0x801B0DC4, then its texture, flipbooks, model and draw records to 0x801C3454, its
 * packet buffers to the end. On each target (sound 0x11F at the attacker): for 32 frames bubbles stream from the
 * attacker's bone 9 toward the target, each circling as it flies and shrinking as the stream swells (sound 0x10B at
 * frame 32); from 41 splashes burst round the target's hit bone; at 48 a model swells on the target, throwing drops
 * that fall and fade; the hit at 90, 100 frames. Needs MASPSXFLAGS=--expand-div (its divides carry break checks). */

#include "magic.h"

/* A flipbook: +4 its frames. */
typedef struct {
    unsigned char pad0[4];
    int frames;
} ShowerFlipbook;

/* battle_draw_sprite_set's flipbook, the packet's colour and code, the frame. */
typedef struct {
    ShowerFlipbook *book;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} ShowerSprites;

/* A task's record. A target's: pos the attacker's bone, v the target's bone. The stream: pos where it starts, angle
 * toward the target, scale the bubbles' speed. A bubble: pos, v its velocity, circling angle at radius, drawn at
 * scale, kind its frame. A drop: pos, v its velocity, scale. A splash: pos, kind its flipbook. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v;
    short angle, radius;
    short scale, kind;
    short target;
} ShowerTask;

int rsin(int a);
int rcos(int a);
int ratan2(int y, int x);
int SquareRoot0(int a);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
void RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *RotMatrixZYX(SVECTOR *r, MATRIX *m);
MATRIX *RotMatrixY(long r, MATRIX *m);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(ShowerSprites *set, unsigned int *ot, int shift, void *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(int id, int actor, int pan); /* the game passes ints */

extern unsigned char shower_texture[]; /* the texture */
extern ShowerFlipbook shower_bubble_book; /* the bubble's flipbook */
extern ShowerSprites shower_splash; /* a splash */
extern ShowerFlipbook *shower_splash_books[2]; /* its flipbooks */
extern ShowerSprites shower_drop; /* a drop */
extern BattleDraw shower_model_draw; /* the model */
extern SVECTOR shower_model_rot; /* its turn */
extern ShowerSprites shower_bubble; /* a bubble */
extern ShowerSprites shower_glint; /* a bubble's glint */
extern unsigned char shower_packets[2][0xC000]; /* the packets of this frame and the last */
extern unsigned int *shower_packet; /* the next free packet */

void shower_begin(int targets, int attacker);

void shower_start(int targets, int attacker)
{
    shower_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void shower_flip_task(void)
{
    ShowerTask *t = (ShowerTask *)&D_80162978[D_8015169C];

    shower_packet = (unsigned int *)shower_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A splash round the target, one of two flipbooks played through. */
void shower_splash_task(void)
{
    ShowerTask *t = (ShowerTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, !t->kind ? 0x2000 : 0x3000, 0);
    shower_splash.frame = t->frame;
    shower_splash.book = shower_splash_books[t->kind];
    shower_packet = battle_draw_sprite_set(&shower_splash, D_801517C0->ot, 12, shower_packet);
    if (D_80062D98)
        return;
    if (++t->frame == shower_splash_books[t->kind]->frames)
        t->state = -1;
}

/* A drop thrown off the model, falling and fading from its frame 22; 30 frames. */
void shower_drop_task(void)
{
    ShowerTask *t = (ShowerTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, t->scale, 0);
    shower_drop.r = shower_drop.g = shower_drop.b = t->frame < 22 ? 0x80 : (30 - t->frame) << 4;
    shower_packet = battle_draw_sprite_set(&shower_drop, D_801517C0->ot, 12, shower_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->v.vx;
    t->pos.vy += t->v.vy;
    t->pos.vz += t->v.vz;
    t->v.vy += 10;
    if (++t->frame == 30)
        t->state = -1;
}

/* The model on the target, swelling and brightening, throwing two drops a frame for 35 frames; 60 frames. */
void shower_model_task(void)
{
    ShowerTask *t = (ShowerTask *)&D_80162978[D_8015169C];
    ShowerTask *n;
    MATRIX m, r;
    long flag;
    short i, angle;

    for (i = 0; i < 3; i++)
        m.m[0][i] = m.m[1][i] = m.m[2][i] = 0;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&t->pos, (VECTOR *)m.t, &flag);
    m.m[0][0] = m.m[1][1] = m.m[2][2] = t->frame * 200 + 0x800;
    RotMatrixYXZ(&shower_model_rot, &r);
    MulMatrix(&m, &r);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    shower_model_draw.shade = t->frame * 64;
    shower_packet = battle_draw_part(&shower_model_draw, D_801517C0->ot, 12, shower_packet);
    if (D_80062D98)
        return;
    if (t->frame < 35) {
        for (i = 0; i < 2; i++) {
            n = (ShowerTask *)&D_80162978[battle_task_start(shower_drop_task)];
            n->pos.vx = t->pos.vx;
            n->pos.vy = 0;
            n->pos.vz = t->pos.vz;
            angle = rand() % 4096;
            n->v.vx = (unsigned)(rsin(angle) * 15) >> 10;
            n->v.vz = (unsigned)(rcos(angle) * 15) >> 10;
            n->v.vy = -150 - rand() % 50;
            n->scale = rand() % 3 * 256 + 0x600;
        }
    }
    if (++t->frame == 60)
        t->state = -1;
}

/* A bubble flying and circling at its radius, with a glint, until its flipbook's frames are played at half speed. */
void shower_bubble_task(void)
{
    ShowerTask *t = (ShowerTask *)&D_80162978[D_8015169C];
    SVECTOR p;

    battle_place_scaled(&t->pos, 0x2000, 0);
    shower_bubble.frame = t->kind;
    shower_packet = battle_draw_sprite_set(&shower_bubble, D_801517C0->ot, 12, shower_packet);
    p.vx = t->pos.vx + (rcos(t->angle) * t->radius >> 12);
    p.vy = t->pos.vy + (rsin(t->angle) * t->radius >> 12);
    p.vz = t->pos.vz;
    battle_place_scaled(&p, t->scale, 0);
    shower_packet = battle_draw_sprite_set(&shower_glint, D_801517C0->ot, 12, shower_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->v.vx;
    t->pos.vy += t->v.vy;
    t->pos.vz += t->v.vz;
    t->angle += 0x100;
    if (++t->frame >> 1 == shower_bubble_book.frames)
        t->state = -1;
}

/* The stream: a bubble a frame toward the target, its radius swelling and its course wavering; 32 frames. */
void shower_stream_task(void)
{
    ShowerTask *t = (ShowerTask *)&D_80162978[D_8015169C];
    ShowerTask *n;
    SVECTOR rot, v;
    MATRIX m;
    long flag;
    short radius;

    if (D_80062D98)
        return;
    radius = (rsin(t->frame << 6) * 320 >> 12) + 320;
    n = (ShowerTask *)&D_80162978[battle_task_start(shower_bubble_task)];
    n->pos.vx = t->pos.vx;
    n->pos.vy = t->pos.vy;
    n->pos.vz = t->pos.vz;
    n->kind = t->frame >> 1;
    n->scale = radius * 5;
    n->radius = radius;
    n->angle = rand() % 4096;
    v.vx = 0;
    v.vy = 0;
    v.vz = t->scale;
    rot.vx = 0;
    rot.vy = -rsin(t->frame * 136) / 16;
    rot.vz = 0x200;
    RotMatrixZYX(&rot, &m);
    RotMatrixY(t->angle, &m);
    m.t[0] = m.t[1] = m.t[2] = 0;
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    RotTransSV(&v, &n->v, &flag);
    if (++t->frame == 32)
        t->state = -1;
}

/* A target's: the stream on frame 0, its sound at 32, splashes on 41-47, the model at 48, the hit at 90; 100
 * frames. */
void shower_target_task(void)
{
    ShowerTask *t = (ShowerTask *)&D_80162978[D_8015169C];
    ShowerTask *n;
    SVECTOR unused; /* the game's frame has room for these */
    SVECTOR d;
    MATRIX unused2;
    short a;

    if (D_80062D98)
        return;
    if (!t->frame) {
        n = (ShowerTask *)&D_80162978[battle_task_start(shower_stream_task)];
        n->angle = ratan2(t->v.vx - t->pos.vx, t->v.vz - t->pos.vz);
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        d.vx = t->v.vx - n->pos.vx;
        d.vz = t->v.vz - n->pos.vz;
        n->scale = SquareRoot0(d.vx * d.vx + d.vz * d.vz) / 24;
    }
    if (t->frame == 32)
        battle_play_effect_at_actor(0x10B, t->target, 0);
    if (t->frame == 48) {
        n = (ShowerTask *)&D_80162978[battle_task_start(shower_model_task)];
        n->pos.vx = t->v.vx;
        n->pos.vy = t->v.vy;
        n->pos.vz = t->v.vz;
    }
    if (t->frame >= 41 && t->frame < 48) {
        a = t->frame * 512 - 0x5400;
        n = (ShowerTask *)&D_80162978[battle_task_start(shower_splash_task)];
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &n->pos);
        n->pos.vx += rcos(a) * 800 >> 12;
        n->pos.vy += rsin(a) * 800 >> 12;
        n->kind = 1;
        n = (ShowerTask *)&D_80162978[battle_task_start(shower_splash_task)];
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &n->pos);
        n->pos.vx += rand() % 600 - 300;
        n->pos.vy += rand() % 600 - 300;
        n->pos.vz += rand() % 600 - 300;
        n->kind = 0;
    }
    if (t->frame == 90)
        battle_queue_target_hit(t->target);
    if (++t->frame == 100)
        t->state = -1;
}

void shower_target(int target, int attacker)
{
    ShowerTask *t = (ShowerTask *)&D_80162978[battle_task_start(shower_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &t->pos);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->v);
    t->target = target;
    battle_play_effect_at_actor(0x11F, attacker, 0);
}

void shower_begin(int targets, int attacker)
{
    battle_task_start(shower_flip_task);
    battle_queue_tim(shower_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, shower_target);
}
