/* MAGIC/GRAVIRA.BIN, Demi2: 0x801B0000-0x801B0C80, then its texture and sprites to 0x801D0F40. On each target, 8
 * frames apart: a ball flies from the attacker to the target leaving a trail (sound 0x50), then on the target a
 * shrinking glow, two rings of 16 sprites turning and a dark sphere (sound 0x4B) and the hit. GCC 2.6.3, ASPSX 2.21,
 * -G0. */

#include "magic.h"

/* battle_scene.c's: a flipbook of sprites, battle_draw_sprite_set draws its frame. */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned char r, g, b, code;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

/* A sprite as battle_draw_sprite draws it (battle_scene.c's BattleSprite, its texture corner and size as bytes). */
typedef struct {
    unsigned int xy;
    unsigned char u, v, w, h;
    unsigned char r, g, b, code;
    unsigned int tpage_clut;
} BattleSprite;

int rsin(int a);
int rcos(int a);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
POLY_FT4 *battle_draw_sprite(BattleSprite *s, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_add_draw_mode(void *ot, unsigned short tpage);
void battle_queue_tim(void *tim, short page, short x, short y);
int battle_pan_of(SVECTOR *v);

/* Every task of the file: a target's (target, attacker), the ball (pos, its speed v), its trail, the glow, a ring (v
 * its turn) and the sphere (pos, pulled toward the camera by dist, the target's size). */
typedef struct {
    short state, frame;
    short target, attacker;
    SVECTOR pos;
    SVECTOR v;
    short dist;
} GraviraTask;

extern unsigned char gravira_texture[];          /* the texture */
extern BattleSpriteSet gravira_trail;           /* the trail */
extern BattleSprite gravira_glow;              /* the glow */
extern BattleSprite gravira_ring_sprite;              /* a ring's sprite */
extern BattleSpriteSet gravira_sphere;           /* the sphere */
extern unsigned char gravira_packets[2][0xF000]; /* past the file: the packets of this frame and the last */
extern POLY_FT4 *gravira_packet;                 /* the next free packet */

void gravira_begin(int targets, int attacker);

void gravira_start(int targets, int attacker)
{
    gravira_begin(targets, attacker);
}

/* The ball's trail: a puff left where it was, 5 frames. */
void gravira_trail_task(void)
{
    GraviraTask *t = (GraviraTask *)&D_80162978[D_8015169C];
    MATRIX *m = battle_place_scaled(&t->pos, 0xD00, 0);

    if (m->t[2] > 0) {
        battle_add_draw_mode(&D_801517C0->ot[m->t[2] >> 4], 0x20);
        gravira_trail.frame = t->frame;
        gravira_packet = battle_draw_sprite_set(&gravira_trail, D_801517C0->ot, 12, gravira_packet);
    }
    if (D_80062D98)
        return;
    if (++t->frame >= 5)
        t->state = -1;
}

/* The ball: 8 steps from the attacker to the target, a puff of trail each. */
void gravira_ball_task(void)
{
    GraviraTask *t = (GraviraTask *)&D_80162978[D_8015169C];

    if (D_80062D98)
        return;
    t->pos.vx += t->v.vx;
    t->pos.vy += t->v.vy;
    t->pos.vz += t->v.vz;
    ((GraviraTask *)&D_80162978[battle_task_start(gravira_trail_task)])->pos = t->pos;
    if (++t->frame >= 8)
        t->state = -1;
}

/* The glow: shrinks from 3 to 1.5 the target's size over 40 frames, fading in over the first 20. */
void gravira_glow_task(void)
{
    GraviraTask *t = (GraviraTask *)&D_80162978[D_8015169C];
    short scale = -(t->frame * 0x3000) / 40 + 0x3000;
    int f = t->frame;
    MATRIX *m;

    if (f < 20) {
        gravira_glow.r = gravira_glow.g = gravira_glow.b = (f << 7) / 20;
    } else if ((f -= 20) < 20) {
        gravira_glow.r = gravira_glow.g = gravira_glow.b = 0x80;
    } else {
        t->state = -1;
        return;
    }
    m = battle_place_scaled(&t->pos, scale, t->dist);
    if (m->t[2] > 0) {
        battle_add_draw_mode(&D_801517C0->ot[m->t[2] >> 4], 0x20);
        gravira_packet = battle_draw_sprite(&gravira_glow, D_801517C0->ot, 12, gravira_packet);
    }
    if (!D_80062D98)
        t->frame++;
}

/* A ring of 16 sprites round the target, turning; fades in over 5 frames, holds 15, fades out over 5. */
void gravira_ring_task(void)
{
    GraviraTask *t = (GraviraTask *)&D_80162978[D_8015169C];
    int f = t->frame;
    SVECTOR v, pad; /* pad: an 8-byte slot the game's frame keeps unused */
    MATRIX m;
    int i;

    if (f < 5) {
        gravira_ring_sprite.r = gravira_ring_sprite.g = gravira_ring_sprite.b = (f << 7) / 5;
    } else if ((f -= 5) < 15) {
        gravira_ring_sprite.r = gravira_ring_sprite.g = gravira_ring_sprite.b = 0x80;
    } else if ((f -= 15) < 5) {
        gravira_ring_sprite.r = gravira_ring_sprite.g = gravira_ring_sprite.b = -(f << 7) / 5 + 0x80;
    } else {
        t->state = -1;
        return;
    }
    for (i = 0; i < 16; i++) {
        v.vx = (unsigned)(rsin(i << 8) * 125) >> 10;
        v.vy = (unsigned)(rcos(i << 8) * 125) >> 10;
        v.vz = 0;
        RotMatrixYXZ(&t->v, &m);
        ApplyMatrixSV(&m, &v, &v);
        v.vx += t->pos.vx;
        v.vy += t->pos.vy;
        v.vz += t->pos.vz;
        battle_place_scaled(&v, 0x600, t->dist);
        gravira_packet = battle_draw_sprite(&gravira_ring_sprite, D_801517C0->ot, 12, gravira_packet);
    }
    if (D_80062D98)
        return;
    t->v.vx += 0x50;
    t->v.vy += 0x40;
    t->v.vz += 0x50;
    t->frame++;
}

/* The dark sphere: 12 frames looping; fades in over 5 frames, holds 35, fades out over 5. */
void gravira_sphere_task(void)
{
    GraviraTask *t = (GraviraTask *)&D_80162978[D_8015169C];
    int f = t->frame;

    if (f < 5) {
        gravira_sphere.r = gravira_sphere.g = gravira_sphere.b = (f << 7) / 5;
    } else if ((f -= 5) < 35) {
        gravira_sphere.r = gravira_sphere.g = gravira_sphere.b = 0x80;
    } else if ((f -= 35) < 5) {
        gravira_sphere.r = gravira_sphere.g = gravira_sphere.b = -(f << 7) / 5 + 0x80;
    } else {
        t->state = -1;
        return;
    }
    gravira_sphere.frame = t->frame % 12;
    battle_place_scaled(&t->pos, 0x2000, t->dist);
    gravira_packet = battle_draw_sprite_set(&gravira_sphere, D_801517C0->ot, 12, gravira_packet);
    if (!D_80062D98)
        t->frame++;
}

/* A target's task: the ball on frame 0, the rest when it lands on frame 8. */
void gravira_target_task(void)
{
    GraviraTask *t = (GraviraTask *)&D_80162978[D_8015169C];
    GraviraTask *s;
    SVECTOR to, pad; /* pad: an 8-byte slot the game's frame keeps unused */

    if (D_80062D98)
        return;
    if (!t->frame) {
        s = (GraviraTask *)&D_80162978[battle_task_start(gravira_ball_task)];
        battle_bone_position(t->attacker, D_801518E4[t->attacker].bone[0], &s->pos);
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &to);
        s->v.vx = (to.vx - s->pos.vx) / 8;
        s->v.vy = (to.vy - s->pos.vy) / 8;
        s->v.vz = (to.vz - s->pos.vz) / 8;
        battle_sound(0x20, battle_pan_of(&s->pos), 0x50);
    }
    if (t->frame == 8) {
        s = (GraviraTask *)&D_80162978[battle_task_start(gravira_glow_task)];
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &s->pos);
        s->dist = -D_801518E4[t->target].size;
        battle_sound(0x20, battle_pan_of(&s->pos), 0x4B);
    }
    if (t->frame == 8) {
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &to);
        s = (GraviraTask *)&D_80162978[battle_task_start(gravira_ring_task)];
        s->pos = to;
        s->dist = -D_801518E4[t->target].size;
        s->v.vx = s->v.vy = s->v.vz = 0;
        s = (GraviraTask *)&D_80162978[battle_task_start(gravira_ring_task)];
        s->pos = to;
        s->dist = -D_801518E4[t->target].size;
        s->v.vx = 0;
        s->v.vy = 0x400;
        s->v.vz = 0;
    }
    if (t->frame == 8) {
        s = (GraviraTask *)&D_80162978[battle_task_start(gravira_sphere_task)];
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &s->pos);
        s->dist = -D_801518E4[t->target].size;
    }
    if (t->frame == 8)
        battle_queue_target_hit(t->target);
    if (t->frame >= 8)
        t->state = -1;
    t->frame++;
}

void gravira_target(int target, int attacker)
{
    GraviraTask *t = (GraviraTask *)&D_80162978[battle_task_start(gravira_target_task)];

    t->target = target;
    t->attacker = attacker;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void gravira_flip_task(void)
{
    GraviraTask *t = (GraviraTask *)&D_80162978[D_8015169C];

    gravira_packet = (POLY_FT4 *)gravira_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void gravira_begin(int targets, int attacker)
{
    battle_queue_tim(gravira_texture, 0, 0, 0);
    battle_task_start(gravira_flip_task);
    battle_each_target(targets, attacker, 8, gravira_target);
}
