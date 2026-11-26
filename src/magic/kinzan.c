/* MAGIC/KINZAN.BIN: 0x801B0000-0x801B06F4, then its texture, sprite and packet buffers. Rocks burst up at the
 * attacker for 38 frames, three a frame, bouncing on the ground and spinning, fading over their last 8 frames, while
 * the view flashes brighter then darker; each target is hit at frame 60. Sound 0x11E. */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* A rock: 30 frames from the attacker, bouncing where y crosses 0. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short vx, vy, vz, pad12;
    short spin, sprite;
} KinzanRock;

/* A target's task: it throws the rocks. */
typedef struct {
    short state, frame;
    short pad4[4];
    SVECTOR pos; /* its hit bone; nothing reads it */
    short pad14[2];
    short target;
} KinzanTarget;

typedef struct {
    short state, frame;
} KinzanFlip;

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void *battle_flash_view(int r, int g, int b); /* battle_scene.c says unsigned char: this file passes shorts unmasked */
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
int rsin(int a);
int rcos(int a);

extern void *D_80163C74; /* BATTLE.X's packet pointer for the flash */

extern unsigned char kinzan_texture[];          /* the texture */
extern BattleSpriteSet kinzan_rock_sprite;          /* the rock's sprite */
extern short kinzan_flash_level;                    /* the flash's level */
extern SVECTOR kinzan_source;                  /* the attacker's bone the rocks burst from */
extern unsigned char kinzan_packets[2][0xC000]; /* the packets of this frame and the last */
extern POLY_FT4 *kinzan_packet;                /* the next free packet */

void kinzan_begin(int targets, int attacker);

void kinzan_start(int targets, int attacker)
{
    kinzan_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void kinzan_flip_task(void)
{
    KinzanFlip *t = (KinzanFlip *)&D_80162978[D_8015169C];

    kinzan_packet = (POLY_FT4 *)kinzan_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void kinzan_rock_task(void)
{
    MATRIX m, s;
    SVECTOR rot;
    long flag;
    short i, fade;
    KinzanRock *r = (KinzanRock *)&D_80162978[D_8015169C];

    for (i = 0; i < 3; i++)
        s.m[0][i] = s.m[1][i] = s.m[2][i] = 0;
    fade = 8;
    if (r->frame >= 22)
        fade = 30 - r->frame;
    rot.vx = r->spin;
    rot.vy = r->spin >> 1;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&r->pos, (VECTOR *)s.t, &flag);
    s.m[0][0] = s.m[1][1] = s.m[2][2] = 0x1000;
    RotMatrixYXZ(&rot, &m);
    MulMatrix(&s, &m);
    SetRotMatrix(&s);
    SetTransMatrix(&s);
    kinzan_rock_sprite.frame = r->sprite;
    kinzan_rock_sprite.r = kinzan_rock_sprite.g = kinzan_rock_sprite.b = fade << 4;
    kinzan_rock_sprite.code = fade == 8 ? 0x2C : 0x2E;
    kinzan_packet = battle_draw_sprite_set(&kinzan_rock_sprite, D_801517C0->ot, 12, kinzan_packet);
    if (D_80062D98)
        return;
    r->pos.vx += r->vx;
    r->pos.vy += r->vy;
    r->pos.vz += r->vz;
    if (r->pos.vy > 0) {
        r->pos.vy = 0;
        r->vy *= -1;
    }
    r->vy += 20;
    r->spin += 0x100;
    if (++r->frame == 30)
        r->state = -1;
}

void kinzan_target_task(void)
{
    KinzanTarget *t = (KinzanTarget *)&D_80162978[D_8015169C];
    KinzanRock *r;
    short i, a, d, level;

    level = kinzan_flash_level * (t->frame % 2 + 3) >> 2;
    D_80163C74 = battle_flash_view(level, level, level >> 1);
    if (D_80062D98)
        return;
    if (t->frame < 16)
        kinzan_flash_level += 4;
    if (t->frame >= 55)
        kinzan_flash_level -= 4;
    if (t->frame < 38) {
        for (i = 0; i < 3; i++) {
            r = (KinzanRock *)&D_80162978[battle_task_start(kinzan_rock_task)];
            r->pos.vx = kinzan_source.vx;
            r->pos.vy = kinzan_source.vy;
            r->pos.vz = kinzan_source.vz;
            a = rand() % 4096;
            d = rand() % 200;
            r->vx = rsin(a) * d >> 12;
            r->vz = rcos(a) * d >> 12;
            r->vy = -200 - rand() % 200;
            r->sprite = rand() % 4;
            r->spin = rand() % 4096;
        }
    }
    if (t->frame == 60)
        battle_queue_target_hit(t->target);
    if (++t->frame == 70)
        t->state = -1;
}

void kinzan_target(int target, int attacker)
{
    KinzanTarget *t = (KinzanTarget *)&D_80162978[battle_task_start(kinzan_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &kinzan_source);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
    t->target = target;
}

void kinzan_begin(int targets, int attacker)
{
    battle_task_start(kinzan_flip_task);
    battle_queue_tim(kinzan_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, kinzan_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x11E, attacker, 0x40);
}
