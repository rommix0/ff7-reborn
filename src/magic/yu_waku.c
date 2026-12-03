/* MAGIC/YU_WAKU.BIN: 0x801B0000-0x801B0E74, then its texture, models, sprites and packet buffers. The stage fades
 * to a dark violet (eased back at the end); at each target a spinning swirl rises from the attacker, glides to the
 * target for 20 frames shedding bubbles, then widens and lifts, throwing off sprites round its rim; at 40 sixteen
 * sprites burst out of the target with the hit. Effect 0x7D on the attacker as it starts. Needs
 * MASPSXFLAGS=--expand-div (its divides carry break checks). */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data; /* +4 the frame count */
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* Every task of the file sees its slot this way: the swirl (pos, vel, spin its turn, scale, wave its sway's phase),
 * a sprite (pos, vel or kind and wave) and the target's task (pos the attacker's bone, vel the target's). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short ry; /* the swirl's heading: set, never read */
    short spin; /* a sprite's: which flipbook */
    short scale;
    short wave;
    short target;
} YuWakuTask;

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the stage's far colour */

int rsin(int a);
int rcos(int a);
int ratan2(int y, int x);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
void battle_ease_start(int to, int n);

extern unsigned char yu_waku_texture[]; /* the texture */
extern unsigned char yu_waku_shell_model[]; /* the swirl's shell */
extern int yu_waku_burst_frames; /* a burst sprite's frame count */
extern BattleSpriteSet yu_waku_burst_sprite; /* a burst sprite */
extern BattleSpriteSet yu_waku_bubble_sprite; /* a bubble */
extern int *yu_waku_bubble_flipbooks[4]; /* the bubbles' flipbooks */
extern BattleSpriteSet yu_waku_rim_sprite; /* a rim sprite */
extern int *yu_waku_rim_flipbooks[4]; /* the rim sprites' flipbooks */
extern BattleDraw yu_waku_swirl_draw; /* the swirl */
extern void *yu_waku_core_models[7]; /* the swirl's core, turning */
extern short yu_waku_unused_fade; /* raised and lowered, never read */
extern short yu_waku_rim_angle; /* a rim sprite's angle */
extern unsigned char yu_waku_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *yu_waku_packet; /* the next free packet */

void yu_waku_begin(int targets, int attacker);

void yu_waku_start(int targets, int attacker)
{
    yu_waku_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; when it's the last task running, eases the far colour back and ends. */
void yu_waku_flip_task(void)
{
    YuWakuTask *t = (YuWakuTask *)&D_80162978[D_8015169C];

    yu_waku_packet = yu_waku_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2) {
        battle_ease_start(0, 10);
        t->state = -1;
    }
}

/* A burst sprite flying out, slowing by an eighth a frame; its flipbook once. */
void yu_waku_burst_task(void)
{
    YuWakuTask *t = (YuWakuTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x1000, 0);
    yu_waku_burst_sprite.frame = t->frame;
    yu_waku_packet = battle_draw_sprite_set(&yu_waku_burst_sprite, D_801517C0->ot, 12, yu_waku_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    t->vel.vx -= t->vel.vx / 8;
    t->vel.vy -= t->vel.vy / 8;
    t->vel.vz -= t->vel.vz / 8;
    if (++t->frame == yu_waku_burst_frames)
        t->state = -1;
}

/* A bubble bobbing where it was shed; its flipbook twice, at half speed. */
void yu_waku_bubble_task(void)
{
    YuWakuTask *t = (YuWakuTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2000, 0);
    yu_waku_bubble_sprite.frame = t->frame % yu_waku_bubble_flipbooks[t->spin][1];
    yu_waku_bubble_sprite.data = (unsigned char *)yu_waku_bubble_flipbooks[t->spin];
    yu_waku_packet = battle_draw_sprite_set(&yu_waku_bubble_sprite, D_801517C0->ot, 12, yu_waku_packet);
    if (D_80062D98)
        return;
    t->pos.vy += rsin(++t->wave << 9) * 50 >> 12;
    if (++t->frame == yu_waku_bubble_flipbooks[t->spin][1] * 2)
        t->state = -1;
}

/* A rim sprite rising; its flipbook once. */
void yu_waku_rim_task(void)
{
    YuWakuTask *t = (YuWakuTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2000, 0);
    yu_waku_rim_sprite.frame = t->frame;
    yu_waku_rim_sprite.data = (unsigned char *)yu_waku_rim_flipbooks[t->spin];
    yu_waku_packet = battle_draw_sprite_set(&yu_waku_rim_sprite, D_801517C0->ot, 12, yu_waku_packet);
    if (D_80062D98)
        return;
    t->pos.vy += 180;
    if (++t->frame == yu_waku_rim_flipbooks[t->spin][1])
        t->state = -1;
}

/* The swirl: its shell and turning core, swaying; glides at vel shedding two bubbles a frame to 20, then turns
 * faster, narrows and lifts, two rim sprites a frame; 40 frames. */
void yu_waku_swirl_task(void)
{
    YuWakuTask *t = (YuWakuTask *)&D_80162978[D_8015169C];
    MATRIX m, cm;
    VECTOR scale;
    SVECTOR r;
    YuWakuTask *s;
    short i;

    scale.vx = scale.vy = scale.vz = t->scale * 9 >> 2;
    r.vx = -0x400;
    r.vy = t->spin;
    r.vz = 0;
    RotMatrixYXZ(&r, &m);
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx + (rsin((t->wave << 12) / 20) >> 2);
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &cm);
    SetRotMatrix(&cm);
    SetTransMatrix(&cm);
    SetFarColor(0, 0, 0);
    yu_waku_swirl_draw.flags = 0x88;
    yu_waku_swirl_draw.model = yu_waku_shell_model;
    yu_waku_packet = battle_draw_part(&yu_waku_swirl_draw, D_801517C0->ot, 12, yu_waku_packet);
    scale.vx = scale.vy = scale.vz = t->scale;
    RotMatrixYXZ(&r, &m);
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx + (rsin((t->wave << 12) / 20) >> 2);
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &cm);
    SetRotMatrix(&cm);
    SetTransMatrix(&cm);
    yu_waku_swirl_draw.flags = 0x80;
    yu_waku_swirl_draw.model = yu_waku_core_models[(short)(t->frame % 7)];
    yu_waku_packet = battle_draw_part(&yu_waku_swirl_draw, D_801517C0->ot, 12, yu_waku_packet);
    if (D_80062D98)
        return;
    if (t->frame < 20) {
        t->spin += 0x80;
        t->wave++;
        t->pos.vx += t->vel.vx;
        t->pos.vz += t->vel.vz;
        for (i = 0; i < 2; i++) {
            s = (YuWakuTask *)&D_80162978[battle_task_start(yu_waku_bubble_task)];
            s->pos.vx = t->pos.vx + rand() % 400 - 200;
            s->pos.vy = t->pos.vy + rand() % 400 - 200;
            s->pos.vz = t->pos.vz + rand() % 400 - 200;
            s->spin = rand() % 4;
            s->wave = rand();
        }
    }
    if (t->frame >= 20) {
        t->spin += 0x200;
        t->pos.vy += 40;
        t->scale -= 200;
        for (i = 0; i < 2; i++) {
            s = (YuWakuTask *)&D_80162978[battle_task_start(yu_waku_rim_task)];
            s->pos.vx = t->pos.vx + (rsin(yu_waku_rim_angle = rand() % 4096) * t->scale / 12 >> 12);
            s->pos.vz = t->pos.vz + (rcos(yu_waku_rim_angle) * t->scale / 12 >> 12);
            s->pos.vy = t->pos.vy + rand() % 200 - 100;
            s->spin = rand() % 4;
        }
    }
    if (++t->frame == 40)
        t->state = -1;
}

/* A target's task: starts the swirl over the attacker, the burst and the hit at 40; 60 frames. */
void yu_waku_target_task(void)
{
    BattleTask *tasks;
    YuWakuTask *t, *s;
    SVECTOR r;
    SVECTOR unused;
    SVECTOR v;
    MATRIX m;
    short i;

    tasks = D_80162978;
    t = (YuWakuTask *)&tasks[D_8015169C];
    if (D_80062D98)
        return;
    if (!t->frame) {
        s = (YuWakuTask *)&tasks[battle_task_start(yu_waku_swirl_task)];
        s->pos.vx = t->pos.vx;
        s->pos.vy = t->pos.vy;
        s->pos.vz = t->pos.vz;
        s->wave = 0;
        s->spin = 0;
        s->scale = 0x1000;
        s->ry = ratan2(t->vel.vx - t->pos.vx, t->vel.vz - t->pos.vz);
        s->pos.vy = -0x640;
        s->vel.vx = (t->vel.vx - t->pos.vx) / 20;
        s->vel.vy = 0;
        s->vel.vz = (t->vel.vz - t->pos.vz) / 20;
    }
    if (t->frame == 40) {
        for (i = 0; i < 16; i++) {
            s = (YuWakuTask *)&D_80162978[battle_task_start(yu_waku_burst_task)];
            battle_bone_position(t->target, D_801518E4[t->target].bone[0], &s->pos);
            v.vz = 0x50;
            v.vx = 0;
            v.vy = 0;
            r.vx = i * 256;
            r.vy = rand();
            r.vz = 0;
            RotMatrixYXZ(&r, &m);
            ApplyMatrixSV(&m, &v, &s->vel);
            s->pos.vx += s->vel.vx * 4;
            s->pos.vy += s->vel.vy * 4;
            s->pos.vz += s->vel.vz * 4;
        }
        battle_queue_target_hit(t->target);
    }
    if (t->frame < 8)
        yu_waku_unused_fade += 6;
    if (t->frame >= 0x35)
        yu_waku_unused_fade -= 6;
    if (++t->frame == 0x3C)
        t->state = -1;
}

void yu_waku_target(int target, int attacker)
{
    YuWakuTask *t = (YuWakuTask *)&D_80162978[battle_task_start(yu_waku_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[0], &t->pos);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->vel);
    t->target = target;
}

void yu_waku_begin(int targets, int attacker)
{
    battle_task_start(yu_waku_flip_task);
    battle_queue_tim(yu_waku_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, yu_waku_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x7D, attacker, 0x40);
    D_800F5B70 = 0x40;
    D_800F5B71 = 0x20;
    D_800F5B72 = 0x60;
    battle_ease_start(0x1000, 10);
}
