/* MAGIC/SUMI.BIN, Ink: 0x801B0000-0x801B0C3C, then its texture, flipbooks and sprite sets, and past the file its
 * packet buffers. From the attacker's bone 9 blots of ink fly to each target, 4 frames apart, in 12 frames (10 from the
 * second entry, which sends them all in its first 3 frames); at the target an ink splash swells and sheds drops for 30
 * frames as the hit lands. Sound 0x8A. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* A target's shot, a blot, the splash or a drop: shots and blots move by v a frame. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short vx, vy, vz;
    short pad12;
    short size; /* a blot's: an index into its sizes */
    short kind; /* a drop's flipbook */
    short target;
} SumiTask;

POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void battle_add_draw_mode(void *ot, unsigned short tpage);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
int rsin(int a);
int rcos(int a);
void RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);

extern unsigned char sumi_tim[]; /* the texture (a TIM) */
extern short sumi_burst; /* 1 from the second entry */
extern BattleSpriteSet sumi_drop_sprites; /* a drop: its flipbook set per drop */
extern int *sumi_drop_flipbooks[4]; /* the drops' flipbooks: [1] their frames */
extern BattleSpriteSet sumi_splash_sprites; /* the splash */
extern BattleSpriteSet sumi_blot_sprites; /* a blot */
extern short sumi_blot_sizes[6]; /* the blots' sizes */
extern unsigned char sumi_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *sumi_packet; /* the next free packet */

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void sumi_flip_task(void)
{
    SumiTask *t = (SumiTask *)&D_80162978[D_8015169C];

    sumi_packet = sumi_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A drop: its flipbook once through. */
void sumi_drop_task(void)
{
    SumiTask *t = (SumiTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, (short)(t->size * 200), 0);
    sumi_drop_sprites.frame = t->frame;
    sumi_drop_sprites.data = (unsigned char *)sumi_drop_flipbooks[t->kind];
    sumi_packet = battle_draw_sprite_set(&sumi_drop_sprites, D_801517C0->ot, 12, sumi_packet);
    if (D_80062D98)
        return;
    if (++t->frame == sumi_drop_flipbooks[t->kind][1])
        t->state = -1;
}

/* The splash at the target: swells with a sine over 30 frames, shedding a drop a frame round it. */
void sumi_splash_task(void)
{
    SumiTask *t = (SumiTask *)&D_80162978[D_8015169C];
    SumiTask *n;
    MATRIX m;
    SVECTOR v, rot;
    long flag;
    MATRIX *at;
    int a;

    sumi_splash_sprites.frame = 0;
    t->size = rsin(t->frame * 68) * 40 >> 12;
    at = battle_place_scaled(&t->pos, (short)(t->size * 400), 0);
    if (at->t[2] > 0) {
        battle_add_draw_mode((void *)D_801517C0->ot[at->t[2] >> 4], 0x20);
        sumi_packet = battle_draw_sprite_set(&sumi_splash_sprites, D_801517C0->ot, 12, sumi_packet);
    }
    if (D_80062D98)
        return;
    if (t->frame < 10)
        t->size += 4;
    else
        t->size--;
    n = (SumiTask *)&D_80162978[battle_task_start(sumi_drop_task)];
    a = rand() & 0xFFF;
    v.vx = (unsigned int)(rcos(a) * t->size * 5) >> 11;
    v.vy = (unsigned int)(rsin(a) * t->size * 5) >> 11;
    v.vz = 0;
    rot.vx = rot.vz = 0;
    rot.vy = rand() & 0xFFF;
    RotMatrixYXZ(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    RotTransSV(&v, &n->pos, &flag);
    n->kind = rand() % 4;
    n->size = t->size;
    if (++t->frame == 30)
        t->state = -1;
}

/* A blot flying to the target, 12 frames. */
void sumi_blot_task(void)
{
    SumiTask *t = (SumiTask *)&D_80162978[D_8015169C];
    MATRIX *at = battle_place_scaled(&t->pos, (short)(sumi_blot_sizes[t->size] * 3 >> 1), 0);

    if (at->t[2] > 0) {
        battle_add_draw_mode((void *)D_801517C0->ot[at->t[2] >> 4], 0x20);
        sumi_packet = battle_draw_sprite_set(&sumi_blot_sprites, D_801517C0->ot, 12, sumi_packet);
    }
    if (D_80062D98)
        return;
    t->pos.vx += t->vx;
    t->pos.vy += t->vy;
    t->pos.vz += t->vz;
    if (++t->frame == 12)
        t->state = -1;
}

/* A target's shot: two blots a frame, three frames in four for 12 frames, then the splash and the hit; from the second
 * entry two blots on each of the first 3 frames, the splash at 8 and the hit at 10. 40 frames. */
void sumi_shot_task(void)
{
    SumiTask *t = (SumiTask *)&D_80162978[D_8015169C];
    SumiTask *n;
    short i;

    if (D_80062D98)
        return;
    switch (sumi_burst) {
    case 0:
        if (t->frame < 12 && t->frame % 4 != 3) {
            for (i = 0; i < 2; i++) {
                n = (SumiTask *)&D_80162978[battle_task_start(sumi_blot_task)];
                n->pos.vx = t->pos.vx - i * (t->vx / 2);
                n->pos.vy = t->pos.vy - i * (t->vy / 2);
                n->pos.vz = t->pos.vz - i * (t->vz / 2);
                n->vx = t->vx;
                n->vy = t->vy;
                n->vz = t->vz;
                n->size = i + (t->frame % 4) * 2;
            }
        }
        if (t->frame == 12) {
            battle_queue_target_hit(t->target);
            if (t->frame == 12) {
                n = (SumiTask *)&D_80162978[battle_task_start(sumi_splash_task)];
                battle_bone_position(t->target, D_801518E4[t->target].bone[0], &n->pos);
                n->size = 0;
            }
        }
        break;
    case 1:
        if (t->frame < 3) {
            for (i = 0; i < 2; i++) {
                n = (SumiTask *)&D_80162978[battle_task_start(sumi_blot_task)];
                n->pos.vx = t->pos.vx - i * (t->vx / 2);
                n->pos.vy = t->pos.vy - i * (t->vy / 2);
                n->pos.vz = t->pos.vz - i * (t->vz / 2);
                n->vx = t->vx;
                n->vy = t->vy;
                n->vz = t->vz;
                n->size = i + (t->frame % 3) * 2;
            }
        }
        if (t->frame == 10)
            battle_queue_target_hit(t->target);
        if (t->frame == 8) {
            n = (SumiTask *)&D_80162978[battle_task_start(sumi_splash_task)];
            battle_bone_position(t->target, D_801518E4[t->target].bone[0], &n->pos);
        }
        break;
    default:
        return;
    }
    if (++t->frame == 40)
        t->state = -1;
}

void sumi_target(int target, int attacker)
{
    SumiTask *t = (SumiTask *)&D_80162978[battle_task_start(sumi_shot_task)];
    SVECTOR to;

    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &t->pos);
    battle_bone_position(target, D_801518E4[target].bone[0], &to);
    switch (sumi_burst) {
    case 0:
        t->vx = (to.vx - t->pos.vx) / 12;
        t->vy = (to.vy - t->pos.vy) / 12;
        t->vz = (to.vz - t->pos.vz) / 12;
        break;
    case 1:
        t->vx = (to.vx - t->pos.vx) / 10;
        t->vy = (to.vy - t->pos.vy) / 10;
        t->vz = (to.vz - t->pos.vz) / 10;
        break;
    }
    t->target = target;
}

void sumi_start(int targets, int attacker)
{
    battle_task_start(sumi_flip_task);
    battle_queue_tim(sumi_tim, 0, 0, 0);
    battle_each_target(targets, attacker, 4, sumi_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x8A, attacker, 0x40);
}

/* The same in one burst, set after: the targets' tasks start later from the each-target task. */
void sumi_start2(int targets, int attacker)
{
    battle_task_start(sumi_flip_task);
    battle_queue_tim(sumi_tim, 0, 0, 0);
    battle_each_target(targets, attacker, 4, sumi_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x8A, attacker, 0x40);
    sumi_burst = 1;
}
