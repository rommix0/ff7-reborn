/* MAGIC/KAMA.BIN: a sprite set as read-only data, then 0x801B0010-0x801B0A40, then its texture, model, flipbooks and
 * packet buffers. Smoke puffs up by the attacker while a blade swings once round the point halfway to each target, 35
 * frames; flashes burst at the target on frames 14 to 16 and the hit comes at 17 as the attacker's flipbook plays.
 * Sound 0x83. */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* A flipbook's head, as battle_draw_sprite_set reads it. */
typedef struct {
    unsigned char pad0[4];
    int frames;
} BattleFlipbook;

/* A target's task. */
typedef struct {
    short state, frame;
    SVECTOR from; /* the attacker's hit bone */
    SVECTOR to;   /* the target's */
    short pad14[4];
    short target;
} KamaTarget;

/* The blade, swinging round pos at radius a 35th of a turn a frame; a flash at the target, one of five flipbooks;
 * or the smoke, rising. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR rot;
    short pad14;
    short angle;
    short step; /* a flash's flipbook */
    short radius;
} KamaPart;

typedef struct {
    short state, frame;
} KamaFlip;

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_start_actor_flipbook(int actor, int kind, int scale);
SVECTOR *RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
MATRIX *RotMatrixZYX(SVECTOR *r, MATRIX *m);
MATRIX *RotMatrixY(long r, MATRIX *m);
int SquareRoot0(int a);
int ratan2(int y, int x);
int rsin(int a);
int rcos(int a);

extern unsigned char D_800FA6D4; /* the attacker */

extern unsigned char kama_texture[];          /* the texture */
extern unsigned char kama_blade_model[];          /* the blade's model */
extern int kama_smoke_frames;                      /* the smoke flipbook's frame count */
extern BattleSpriteSet kama_flash_sprite;          /* the flashes' sprite */
extern BattleFlipbook *kama_flash_books[5];       /* the flashes' flipbooks */
extern BattleSpriteSet kama_smoke_sprite;          /* the smoke's sprite */
extern VECTOR kama_blade_scale;                   /* the blade's scale */
extern unsigned char kama_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *kama_packet;                    /* the next free packet */

void kama_begin(int targets, int attacker);

void kama_start(int targets, int attacker)
{
    kama_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void kama_flip_task(void)
{
    KamaFlip *t = (KamaFlip *)&D_80162978[D_8015169C];

    kama_packet = kama_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void kama_flash_task(void)
{
    KamaPart *f = (KamaPart *)&D_80162978[D_8015169C];

    battle_place_scaled(&f->pos, 0x3000, 0);
    kama_flash_sprite.frame = f->frame;
    kama_flash_sprite.data = (unsigned char *)kama_flash_books[f->step];
    kama_packet = battle_draw_sprite_set(&kama_flash_sprite, D_801517C0->ot, 12, kama_packet);
    if (D_80062D98)
        return;
    if (++f->frame >= kama_flash_books[f->step]->frames)
        f->state = -1;
}

void kama_smoke_task(void)
{
    KamaPart *s = (KamaPart *)&D_80162978[D_8015169C];

    battle_place_scaled(&s->pos, 0x1600, 0);
    kama_smoke_sprite.frame = s->frame;
    kama_packet = battle_draw_sprite_set(&kama_smoke_sprite, D_801517C0->ot, 12, kama_packet);
    if (D_80062D98)
        return;
    s->pos.vy -= 50;
    if (++s->frame >= kama_smoke_frames)
        s->state = -1;
}

void kama_blade_task(void)
{
    MATRIX m, w;
    BattleDraw d = { kama_blade_model, 0x80, 0, 0, 0x20, 0 };
    SVECTOR rot, off;
    long flag;
    KamaPart *b = (KamaPart *)&D_80162978[D_8015169C];

    off.vx = rsin(b->angle * 4096 / 35 + 0x800) * b->radius >> 12;
    off.vz = rcos(b->angle * 4096 / 35 + 0x800) * b->radius >> 12;
    off.vy = 0;
    RotMatrixYXZ(&b->rot, &m);
    m.t[0] = b->pos.vx;
    m.t[1] = b->pos.vy;
    m.t[2] = b->pos.vz;
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    RotTransSV(&off, &off, &flag);
    rot.vx = 0;
    rot.vy = b->frame << 10;
    rot.vz = b->rot.vz;
    RotMatrixZYX(&rot, &m);
    RotMatrixY(b->rot.vy, &m);
    ScaleMatrix(&m, &kama_blade_scale);
    m.t[0] = off.vx;
    m.t[1] = off.vy;
    m.t[2] = off.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    kama_packet = battle_draw_part(&d, D_801517C0->ot, 12, kama_packet);
    if (D_80062D98)
        return;
    b->angle += b->step;
    if (++b->frame == 35)
        b->state = -1;
}

void kama_target_task(void)
{
    KamaTarget *t = (KamaTarget *)&D_80162978[D_8015169C];
    VECTOR unused0;
    SVECTOR unused1, d;
    MATRIX unused2;
    KamaPart *p;
    short i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        p = (KamaPart *)&D_80162978[battle_task_start(kama_smoke_task)];
        p->pos.vx = t->from.vx + rand() % 800 - 400;
        p->pos.vy = t->from.vy + rand() % 800 - 400;
        p->pos.vz = t->from.vz + rand() % 800 - 400;
        p = (KamaPart *)&D_80162978[battle_task_start(kama_blade_task)];
        p->pos.vx = (t->from.vx + t->to.vx) / 2;
        p->pos.vy = (t->from.vy + t->to.vy) / 2;
        p->pos.vz = (t->from.vz + t->to.vz) / 2;
        p->rot.vx = 0;
        p->rot.vy = ratan2(t->to.vx - t->from.vx, t->to.vz - t->from.vz);
        p->rot.vz = rand() % 1024;
        d.vx = t->to.vx - t->from.vx;
        d.vy = t->to.vy - t->from.vy;
        d.vz = t->to.vz - t->from.vz;
        p->radius = SquareRoot0(d.vx * d.vx + d.vy * d.vy + d.vz * d.vz) >> 1;
        p->angle = 0;
        p->step = 1;
    }
    if (t->frame == 17) {
        battle_start_actor_flipbook(D_800FA6D4, 9, 0x1000);
        battle_queue_target_hit(t->target);
    }
    if (t->frame >= 14 && t->frame < 17) {
        for (i = 0; i < 2; i++) {
            p = (KamaPart *)&D_80162978[battle_task_start(kama_flash_task)];
            battle_bone_position(t->target, D_801518E4[D_800FA6D4].bone[0], &p->pos);
            p->pos.vx += rand() % 1000 - 500;
            p->pos.vy += rand() % 1000 - 500;
            p->pos.vz += rand() % 1000 - 500;
            p->step = rand() % 5;
        }
    }
    if (++t->frame == 40)
        t->state = -1;
}

void kama_target(int target, int attacker)
{
    KamaTarget *t = (KamaTarget *)&D_80162978[battle_task_start(kama_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[0], &t->from);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    t->target = target;
}

void kama_begin(int targets, int attacker)
{
    battle_task_start(kama_flip_task);
    battle_queue_tim(kama_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, kama_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x83, attacker, 0x40);
}
