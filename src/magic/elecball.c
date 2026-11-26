/* MAGIC/ELECBALL.BIN: 0x801B0000-0x801B0F18, then its texture and sprites to 0x801D11E4, and past the file its packet
 * buffers. A ball of sparks flies from the attacker's bone 8 to each target leaving a trail (sound 0x50); on a target
 * a flash shrinks, two rings of sparks turn and a crackle plays (sound 0x4B), and the target is hit. A charge sparks at
 * the attacker first (sound 0x13F). GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's BattleSprite, its colour as bytes. */
typedef struct {
    unsigned int xy;
    unsigned int uvwh;
    unsigned char r, g, b, code;
    unsigned int tpage_clut;
} BattleSprite;

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* Every task of the file sees its slot this way: the main task and a target's read target (the targets for the
 * main task) and attacker, the sprites their pos pulled toward the camera by dist. */
typedef struct {
    short state, frame;
    short target, attacker;
    SVECTOR pos;
    SVECTOR vel; /* the rings' turn */
    short dist;
} ElecballTask;

void battle_queue_tim(void *tim, short page, short x, short y);
int battle_pan_of(SVECTOR *v);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
POLY_FT4 *battle_draw_sprite(BattleSprite *s, unsigned int *ot, int shift, POLY_FT4 *p);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int rsin(int a);
int rcos(int a);

extern unsigned char elecball_texture[]; /* the texture */
extern BattleSpriteSet elecball_trail; /* the ball's trail */
extern BattleSprite elecball_flash;    /* the flash on a target */
extern BattleSprite elecball_spark;    /* a spark of the rings */
extern BattleSpriteSet elecball_crackle; /* the crackle on a target */
extern BattleSpriteSet elecball_charge; /* the charge */
extern unsigned char elecball_packets[2][0xF000]; /* the packets of this frame and the last */
extern POLY_FT4 *elecball_packet;                /* the next free packet */

void elecball_begin(int targets, int attacker);

void elecball_start(int targets, int attacker)
{
    elecball_begin(targets, attacker);
}

/* A puff of the ball's trail, 5 frames. */
void elecball_trail_task(void)
{
    ElecballTask *t = (ElecballTask *)&D_80162978[D_8015169C];

    if (battle_place_scaled(&t->pos, 0xD00, 0)->t[2] > 0) {
        elecball_trail.frame = t->frame;
        elecball_packet = battle_draw_sprite_set(&elecball_trail, D_801517C0->ot, 12, elecball_packet);
    }
    if (D_80062D98)
        return;
    if (++t->frame >= 5)
        t->state = -1;
}

/* The ball: flies along vel leaving a puff a frame, 8 frames. */
void elecball_ball_task(void)
{
    ElecballTask *t = (ElecballTask *)&D_80162978[D_8015169C];
    ElecballTask *n;

    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    n = (ElecballTask *)&D_80162978[battle_task_start(elecball_trail_task)];
    n->pos = t->pos;
    if (++t->frame >= 8)
        t->state = -1;
}

/* The flash on a target: fades in over 20 frames shrinking from 3 times, holds 20. */
void elecball_flash_task(void)
{
    ElecballTask *t = (ElecballTask *)&D_80162978[D_8015169C];
    int frame = t->frame;
    short scale = -(frame * 0x3000) / 40 + 0x3000;
    int f = frame;

    if (f < 20) {
        elecball_flash.r = elecball_flash.g = elecball_flash.b = f * 128 / 20;
    } else if ((f -= 20) < 20) {
        elecball_flash.r = elecball_flash.g = elecball_flash.b = 0x80;
    } else {
        t->state = -1;
        return;
    }
    if (battle_place_scaled(&t->pos, scale, t->dist)->t[2] > 0)
        elecball_packet = battle_draw_sprite(&elecball_flash, D_801517C0->ot, 12, elecball_packet);
    if (!D_80062D98)
        t->frame++;
}

/* A ring of 16 sparks round a target, turning: in over 5 frames, 15 held, out over 5. */
void elecball_ring_task(void)
{
    ElecballTask *t = (ElecballTask *)&D_80162978[D_8015169C];
    SVECTOR v, w; /* w unused: the game's frame has room for it */
    MATRIX m;
    int f = t->frame;
    int i;

    if (f < 5)
        elecball_spark.r = elecball_spark.g = elecball_spark.b = (f << 7) / 5;
    else if ((f -= 5) < 15)
        elecball_spark.r = elecball_spark.g = elecball_spark.b = 0x80;
    else if ((f -= 15) < 5)
        elecball_spark.r = elecball_spark.g = elecball_spark.b = -(f << 7) / 5 + 0x80;
    else {
        t->state = -1;
        return;
    }
    for (i = 0; i < 16; i++) {
        v.vx = (unsigned)(rsin(i * 256) * 125) >> 10;
        v.vy = (unsigned)(rcos(i * 256) * 125) >> 10;
        v.vz = 0;
        RotMatrixYXZ(&t->vel, &m);
        ApplyMatrixSV(&m, &v, &v);
        v.vx += t->pos.vx;
        v.vy += t->pos.vy;
        v.vz += t->pos.vz;
        battle_place_scaled(&v, 0x600, t->dist);
        elecball_packet = battle_draw_sprite(&elecball_spark, D_801517C0->ot, 12, elecball_packet);
    }
    if (D_80062D98)
        return;
    t->vel.vx += 0x50;
    t->vel.vy += 0x40;
    t->vel.vz += 0x50;
    t->frame++;
}

/* The crackle on a target, a 12-frame loop: in over 5 frames, 35 held, out over 5. */
void elecball_crackle_task(void)
{
    ElecballTask *t = (ElecballTask *)&D_80162978[D_8015169C];
    int f = t->frame;

    if (f < 5)
        elecball_crackle.r = elecball_crackle.g = elecball_crackle.b = (f << 7) / 5;
    else if ((f -= 5) < 35)
        elecball_crackle.r = elecball_crackle.g = elecball_crackle.b = 0x80;
    else if ((f -= 35) < 5)
        elecball_crackle.r = elecball_crackle.g = elecball_crackle.b = -(f << 7) / 5 + 0x80;
    else {
        t->state = -1;
        return;
    }
    elecball_crackle.frame = t->frame % 12;
    battle_place_scaled(&t->pos, 0x2000, t->dist);
    elecball_packet = battle_draw_sprite_set(&elecball_crackle, D_801517C0->ot, 12, elecball_packet);
    if (!D_80062D98)
        t->frame++;
}

/* A target's: the ball flies at it from the attacker; at frame 8 the flash, the rings, the crackle and the hit. */
void elecball_target_task(void)
{
    ElecballTask *t = (ElecballTask *)&D_80162978[D_8015169C];
    ElecballTask *n;
    SVECTOR v, w; /* w unused: the game's frame has room for it */

    if (D_80062D98)
        return;
    if (!t->frame) {
        n = (ElecballTask *)&D_80162978[battle_task_start(elecball_ball_task)];
        battle_bone_position(t->attacker, D_801518E4[t->attacker].bone[8], &n->pos);
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &v);
        n->vel.vx = (v.vx - n->pos.vx) / 8;
        n->vel.vy = (v.vy - n->pos.vy) / 8;
        n->vel.vz = (v.vz - n->pos.vz) / 8;
        battle_sound(0x20, battle_pan_of(&n->pos), 0x50);
    }
    if (t->frame == 8) {
        n = (ElecballTask *)&D_80162978[battle_task_start(elecball_flash_task)];
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &n->pos);
        n->dist = -D_801518E4[t->target].size;
        battle_sound(0x20, battle_pan_of(&n->pos), 0x4B);
        if (t->frame == 8) {
            battle_bone_position(t->target, D_801518E4[t->target].bone[0], &v);
            n = (ElecballTask *)&D_80162978[battle_task_start(elecball_ring_task)];
            n->pos = v;
            n->dist = -D_801518E4[t->target].size;
            n->vel.vx = n->vel.vy = n->vel.vz = 0;
            n = (ElecballTask *)&D_80162978[battle_task_start(elecball_ring_task)];
            n->pos = v;
            n->dist = -D_801518E4[t->target].size;
            n->vel.vx = 0;
            n->vel.vy = 0x400;
            n->vel.vz = 0;
            if (t->frame == 8) {
                n = (ElecballTask *)&D_80162978[battle_task_start(elecball_crackle_task)];
                battle_bone_position(t->target, D_801518E4[t->target].bone[0], &n->pos);
                n->dist = -D_801518E4[t->target].size;
                if (t->frame == 8)
                    battle_queue_target_hit(t->target);
            }
        }
    }
    if (t->frame >= 8)
        t->state = -1;
    t->frame++;
}

void elecball_target(int target, int attacker)
{
    ElecballTask *t = (ElecballTask *)&D_80162978[battle_task_start(elecball_target_task)];

    t->target = target;
    t->attacker = attacker;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void elecball_flip_task(void)
{
    ElecballTask *t = (ElecballTask *)&D_80162978[D_8015169C];

    elecball_packet = (POLY_FT4 *)elecball_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* The charge at the attacker, a 12-frame loop: in over 5 frames, 10 held, out over 5. */
void elecball_charge_task(void)
{
    ElecballTask *t = (ElecballTask *)&D_80162978[D_8015169C];
    int f = t->frame;

    if (f < 5)
        elecball_charge.r = elecball_charge.g = elecball_charge.b = (f << 7) / 5;
    else if ((f -= 5) < 10)
        elecball_charge.r = elecball_charge.g = elecball_charge.b = 0x80;
    else if ((f -= 10) < 5)
        elecball_charge.r = elecball_charge.g = elecball_charge.b = -(f << 7) / 5 + 0x80;
    else {
        t->state = -1;
        return;
    }
    elecball_charge.frame = t->frame % 12;
    battle_place_scaled(&t->pos, 0x1000, t->dist);
    elecball_packet = battle_draw_sprite_set(&elecball_charge, D_801517C0->ot, 12, elecball_packet);
    if (!D_80062D98)
        t->frame++;
}

/* The effect's run: the charge, then at frame 15 the targets' tasks. */
void elecball_main_task(void)
{
    ElecballTask *t = (ElecballTask *)&D_80162978[D_8015169C];
    ElecballTask *n;

    if (D_80062D98)
        return;
    if (!t->frame) {
        n = (ElecballTask *)&D_80162978[battle_task_start(elecball_charge_task)];
        battle_bone_position(t->attacker, D_801518E4[t->attacker].bone[8], &n->pos);
        n->dist = -D_801518E4[t->attacker].size;
        battle_sound(0x20, battle_pan_of(&n->pos), 0x13F);
    }
    if (t->frame == 15) {
        battle_each_target(t->target, t->attacker, 0, elecball_target);
        t->state = -1;
    }
    t->frame++;
}

void elecball_begin(int targets, int attacker)
{
    ElecballTask *t;

    battle_queue_tim(elecball_texture, 0, 0, 0);
    battle_task_start(elecball_flip_task);
    t = (ElecballTask *)&D_80162978[battle_task_start(elecball_main_task)];
    t->target = targets;
    t->attacker = attacker;
}
