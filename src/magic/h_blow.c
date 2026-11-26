/* MAGIC/H_BLOW.BIN: 0x801B0000-0x801B1224, then its texture, models and sprites to 0x801C34B8. On each target, from the
 * attacker's facing: on frame 15 a burst at the attacker's hit bone (sound 0x163), sparks flung up and three rings out
 * along its front; a target the action hits is knocked away (it flies off, turning and shrinking, its shadow with it,
 * and is put back after 20 frames), one it misses only shows the miss. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's: a flipbook of sprites, battle_draw_sprite_set draws its frame. */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned int rgbc;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

/* Every task of the file, its pos in the attacker's front's space (h_blow_front) but the target's: a timeline, the
 * burst (v its turn), the spark spawner and a spark (v its turn, scale), the ring spawner (state counts the rings) and
 * a ring (v its turn), the target knocked away (v its speed, off its hit bone from its root, scale its own). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v;
    SVECTOR off;
    short scale;
} HBlowTask;

/* The scratchpad as the burst and the rings use it. */
typedef struct {
    VECTOR scale;
    MATRIX m;
} HBlowScaled;

/* The scratchpad as a spark uses it. */
typedef struct {
    SVECTOR rot;
    VECTOR scale;
    MATRIX m;
} HBlowSpark;

/* The scratchpad as the target knocked away uses it. */
typedef struct {
    SVECTOR off;
    MATRIX m;
} HBlowBody;

extern short D_80161DE8; /* actors with a hit flag bit, a bit each */

int rand(void);
int rsin(int a);
int rcos(int a);
MATRIX *RotMatrixZ(long r, MATRIX *m);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
int battle_pan_of(SVECTOR *v);
void battle_actor_ready(unsigned char actor);

extern unsigned char h_blow_texture[];          /* the texture */
extern unsigned char h_blow_spark_sprites[];          /* the spark's sprites: their count at +4 */
extern unsigned char h_blow_sections[];          /* the models' sections, handed back to BATTLE.X */
extern BattleDraw h_blow_burst;               /* the burst */
extern HBlowScaled *h_blow_burst_scratch;             /* the scratchpad */
extern BattleDraw h_blow_ring;               /* a ring */
extern HBlowScaled *h_blow_ring_scratch;             /* the scratchpad */
extern BattleSpriteSet h_blow_spark;          /* a spark */
extern HBlowSpark *h_blow_spark_scratch;              /* the scratchpad */
extern BattleDraw h_blow_shadow;               /* the shadow */
extern MATRIX h_blow_shadow_matrix;                   /* the shadow's */
extern HBlowBody *h_blow_body_scratch;               /* the scratchpad */
extern SVECTOR *h_blow_bone_scratch;                 /* the scratchpad */
extern unsigned char h_blow_packets[2][0x10000]; /* the packets of this frame and the last */
extern POLY_FT4 *h_blow_packet;                /* the next free packet */
extern int h_blow_target_actor;                      /* the target */
extern int h_blow_attacker;                      /* the attacker */
extern SVECTOR h_blow_target_place;                  /* the target's place, put back after */
extern MATRIX h_blow_front;                   /* the attacker's front: its facing, at its hit bone on the ground */
extern MATRIX h_blow_front_view;                   /* the same seen from the camera */
extern unsigned char h_blow_target_flags;            /* the target's flags25, put back after */

void h_blow_begin(int targets, int attacker);

void *h_blow_start(int targets, int attacker)
{
    h_blow_begin(targets, attacker);
    return h_blow_sections;
}

/* The burst: grows to an eighth over 15 frames, fading out as it goes, turning. */
void h_blow_burst_task(void)
{
    HBlowTask *t = (HBlowTask *)&D_80162978[D_8015169C];
    int s;

    if (t->frame >= 0) {
        if (t->frame < 15) {
            h_blow_burst.shade = (t->frame << 12) / 15;
        } else {
            t->state = -1;
            return;
        }
    }
    if (t->frame < 15)
        s = ((t->frame << 12) / 15) * 0x200 >> 12;
    RotMatrixYXZ(&t->v, &h_blow_burst_scratch->m);
    h_blow_burst_scratch->m.t[0] = t->pos.vx;
    h_blow_burst_scratch->m.t[1] = t->pos.vy;
    h_blow_burst_scratch->m.t[2] = t->pos.vz;
    h_blow_burst_scratch->scale.vx = h_blow_burst_scratch->scale.vy = h_blow_burst_scratch->scale.vz = s;
    ScaleMatrix(&h_blow_burst_scratch->m, &h_blow_burst_scratch->scale);
    CompMatrix(&h_blow_front_view, &h_blow_burst_scratch->m, &h_blow_burst_scratch->m);
    SetRotMatrix(&h_blow_burst_scratch->m);
    SetTransMatrix(&h_blow_burst_scratch->m);
    SetFarColor(0, 0, 0);
    h_blow_packet = (POLY_FT4 *)battle_draw_part(&h_blow_burst, D_801517C0->ot, 12, (unsigned int *)h_blow_packet);
    if (D_80062D98)
        return;
    t->frame++;
    t->v.vz += 0x20;
}

/* A ring: grows over 10 frames (by a sine of a sine, an easing) to its scale, fading out. */
void h_blow_ring_task(void)
{
    HBlowTask *t = (HBlowTask *)&D_80162978[D_8015169C];
    int s, i, a;

    if (t->frame >= 0) {
        if (t->frame < 10) {
            h_blow_ring.shade = a = (t->frame << 12) / 10;
        } else {
            t->state = -1;
            return;
        }
    }
    if (t->frame < 10) {
        a = (t->frame << 12) / 10;
        for (i = 0; i < 2; i++)
            a = rsin(a / 4);
        s = t->scale * a >> 12;
    }
    RotMatrixYXZ(&t->v, &h_blow_ring_scratch->m);
    h_blow_ring_scratch->m.t[0] = t->pos.vx;
    h_blow_ring_scratch->m.t[1] = t->pos.vy;
    h_blow_ring_scratch->m.t[2] = t->pos.vz;
    h_blow_ring_scratch->scale.vx = h_blow_ring_scratch->scale.vy = h_blow_ring_scratch->scale.vz = s;
    ScaleMatrix(&h_blow_ring_scratch->m, &h_blow_ring_scratch->scale);
    CompMatrix(&h_blow_front_view, &h_blow_ring_scratch->m, &h_blow_ring_scratch->m);
    SetRotMatrix(&h_blow_ring_scratch->m);
    SetTransMatrix(&h_blow_ring_scratch->m);
    SetFarColor(0, 0, 0);
    h_blow_packet = (POLY_FT4 *)battle_draw_part(&h_blow_ring, D_801517C0->ot, 12, (unsigned int *)h_blow_packet);
    if (!D_80062D98)
        t->frame++;
}

/* Starts a ring every third frame, three of them, each farther out along the front. */
void h_blow_rings_task(void)
{
    HBlowTask *t = (HBlowTask *)&D_80162978[D_8015169C];
    HBlowTask *s;

    if (D_80062D98)
        return;
    if (!(short)(t->frame % 3)) {
        s = (HBlowTask *)&D_80162978[battle_task_start(h_blow_ring_task)];
        s->pos.vx = 0;
        s->pos.vy = -500;
        s->pos.vz = -(t->state * 300) - 500;
        s->v.vx = s->v.vy = s->v.vz = 0;
        s->scale = 0x200;
        if (++t->state >= 3)
            t->state = -1;
    }
    t->frame++;
}

/* A spark: its sprites once through, turned by v. */
void h_blow_spark_task(void)
{
    HBlowTask *t = (HBlowTask *)&D_80162978[D_8015169C];

    h_blow_spark_scratch->rot.vx = t->v.vx;
    h_blow_spark_scratch->rot.vy = 0;
    h_blow_spark_scratch->rot.vz = 0;
    RotMatrixYXZ(&h_blow_spark_scratch->rot, &h_blow_spark_scratch->m);
    RotMatrixZ(t->v.vz, &h_blow_spark_scratch->m);
    h_blow_spark_scratch->m.t[0] = t->pos.vx;
    h_blow_spark_scratch->m.t[1] = t->pos.vy;
    h_blow_spark_scratch->m.t[2] = t->pos.vz;
    h_blow_spark_scratch->scale.vx = h_blow_spark_scratch->scale.vy = h_blow_spark_scratch->scale.vz = t->scale;
    ScaleMatrix(&h_blow_spark_scratch->m, &h_blow_spark_scratch->scale);
    CompMatrix(&h_blow_front_view, &h_blow_spark_scratch->m, &h_blow_spark_scratch->m);
    SetRotMatrix(&h_blow_spark_scratch->m);
    SetTransMatrix(&h_blow_spark_scratch->m);
    h_blow_spark.frame = t->frame;
    h_blow_packet = battle_draw_sprite_set(&h_blow_spark, D_801517C0->ot, 12, h_blow_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= h_blow_spark_sprites[4])
        t->state = -1;
}

void h_blow_sparks_task(void);

/* Starts 2 sparks a frame for 5 frames, round the burst. */
#ifdef NON_MATCHING
/* The game keeps the loop's first test (0x200 >= 0x100), this C folds it away (for, while, a short counter tried). */
void h_blow_sparks_task(void)
{
    HBlowTask *t = (HBlowTask *)&D_80162978[D_8015169C];
    HBlowTask *s;
    int i, a;
    SVECTOR pad; /* an 8-byte slot the game's frame keeps unused */

    if (D_80062D98)
        return;
    for (i = 0x200; i >= 0x100; i -= 0x100) {
        s = (HBlowTask *)&D_80162978[battle_task_start(h_blow_spark_task)];
        a = rand() & 0xFFF;
        s->pos.vx = (unsigned)(rsin(a) * 25) >> 10;
        s->pos.vy = (rcos(a) * 100 >> 12) - 500;
        s->pos.vz = -500;
        s->v.vx = rand() % 128 - 0x240;
        s->scale = 0x2000;
        s->v.vy = 0;
        s->v.vz = a;
    }
    if (++t->frame >= 5)
        t->state = -1;
}
#else
INCLUDE_ASM("asm/magic/h_blow/nonmatchings/h_blow", h_blow_sparks_task);
#endif

/* The target knocked away: flies for 20 frames, falling, spinning and shrinking, then is put back. */
void h_blow_knock_task(void)
{
    HBlowTask *t = (HBlowTask *)&D_80162978[D_8015169C];

    if (!D_80062D98) {
        if (++t->frame >= 20) {
            D_801518E4[h_blow_target_actor].scale = t->scale;
            D_801518E4[h_blow_target_actor].node.pos = h_blow_target_place;
            D_801518E4[h_blow_target_actor].node.rot.vz = 0;
            D_801518E4[h_blow_target_actor].flags25 = h_blow_target_flags;
            battle_actor_ready(h_blow_target_actor);
            t->state = -1;
            return;
        }
        t->pos.vx += t->v.vx;
        t->pos.vy += t->v.vy;
        t->pos.vz += t->v.vz;
        t->v.vy += 30;
        D_801518E4[h_blow_target_actor].node.rot.vz += 0x200;
    }
    h_blow_body_scratch->off.vx = t->off.vx;
    h_blow_body_scratch->off.vy = t->off.vy;
    h_blow_body_scratch->off.vz = t->off.vz;
    RotMatrixYXZ(&D_801518E4[h_blow_target_actor].node.rot, &h_blow_body_scratch->m);
    ApplyMatrixSV(&h_blow_body_scratch->m, &h_blow_body_scratch->off, &h_blow_body_scratch->off);
    D_801518E4[h_blow_target_actor].node.pos.vx = t->pos.vx - h_blow_body_scratch->off.vx + t->off.vx;
    D_801518E4[h_blow_target_actor].node.pos.vy = t->pos.vy - h_blow_body_scratch->off.vy + t->off.vy;
    D_801518E4[h_blow_target_actor].node.pos.vz = t->pos.vz - h_blow_body_scratch->off.vz + t->off.vz;
    D_801518E4[h_blow_target_actor].scale = t->scale + -t->scale * t->frame / 20;
    h_blow_shadow_matrix.m[0][0] = D_801518E4[h_blow_target_actor].shadow_w * D_801518E4[h_blow_target_actor].scale >> 12;
    h_blow_shadow_matrix.m[2][2] = D_801518E4[h_blow_target_actor].shadow_l * D_801518E4[h_blow_target_actor].scale >> 12;
    h_blow_shadow_matrix.t[0] = t->pos.vx;
    h_blow_shadow_matrix.t[1] = 0;
    h_blow_shadow_matrix.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &h_blow_shadow_matrix, &h_blow_body_scratch->m);
    SetRotMatrix(&h_blow_body_scratch->m);
    SetTransMatrix(&h_blow_body_scratch->m);
    h_blow_packet = (POLY_FT4 *)battle_draw_part(&h_blow_shadow, &D_801517C0->tail[2], 0, (unsigned int *)h_blow_packet);
}

/* The timeline: everything on frame 15, from the attacker's front. */
void h_blow_target_task(void)
{
    HBlowTask *t = (HBlowTask *)&D_80162978[D_8015169C];
    HBlowTask *s;
    SVECTOR bone;

    CompMatrix(&D_800FA63C.m, &h_blow_front, &h_blow_front_view);
    if (D_80062D98)
        return;
    if (t->frame == 15) {
        RotMatrixYXZ(&D_801518E4[h_blow_attacker].node.rot, &h_blow_front);
        battle_bone_position(h_blow_attacker, D_801518E4[h_blow_attacker].bone[0], h_blow_bone_scratch);
        h_blow_front.t[0] = h_blow_bone_scratch->vx;
        h_blow_front.t[1] = 0;
        h_blow_front.t[2] = h_blow_bone_scratch->vz;
        s = (HBlowTask *)&D_80162978[battle_task_start(h_blow_burst_task)];
        s->pos.vx = 0;
        s->pos.vy = -500;
        s->pos.vz = -500;
        s->v.vx = s->v.vy = s->v.vz = 0;
        battle_sound(0x20, battle_pan_of(h_blow_bone_scratch), 0x163);
    }
    if (t->frame == 15)
        battle_task_start(h_blow_sparks_task);
    if (t->frame == 15) {
        s = (HBlowTask *)&D_80162978[battle_task_start(h_blow_rings_task)];
        s->state = 0;
    }
    if (t->frame == 15) {
        if (D_80161DE8 >> h_blow_target_actor & 1) {
            battle_bone_position(h_blow_target_actor, D_801518E4[h_blow_target_actor].bone[0], &bone);
            h_blow_target_place = D_801518E4[h_blow_target_actor].node.pos;
            s = (HBlowTask *)&D_80162978[battle_task_start(h_blow_knock_task)];
            s->pos = D_801518E4[h_blow_target_actor].node.pos;
            s->v.vx = -(rsin(D_801518E4[h_blow_attacker].node.rot.vy) * 500) >> 12;
            s->v.vy = -500;
            s->v.vz = -(rcos(D_801518E4[h_blow_attacker].node.rot.vy) * 500) >> 12;
            s->off.vx = rsin(D_801518E4[h_blow_target_actor].node.rot.vy) * (bone.vx - D_801518E4[h_blow_target_actor].node.pos.vx) >> 12;
            s->off.vy = bone.vy - D_801518E4[h_blow_target_actor].node.pos.vy;
            s->off.vz = rcos(D_801518E4[h_blow_target_actor].node.rot.vy) * (bone.vz - D_801518E4[h_blow_target_actor].node.pos.vz) >> 12;
            s->scale = D_801518E4[h_blow_target_actor].scale;
            h_blow_target_flags = D_801518E4[h_blow_target_actor].flags25;
            D_801518E4[h_blow_target_actor].flags25 |= 0x10;
        } else {
            battle_queue_target_hit(h_blow_target_actor);
        }
    }
    if (t->frame == 60)
        t->state = -1;
    t->frame++;
}

void h_blow_target(int target, int attacker)
{
    h_blow_target_actor = target;
    h_blow_attacker = attacker;
    battle_task_start(h_blow_target_task);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void h_blow_flip_task(void)
{
    HBlowTask *t = (HBlowTask *)&D_80162978[D_8015169C];

    h_blow_packet = (POLY_FT4 *)h_blow_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void h_blow_begin(int targets, int attacker)
{
    battle_queue_tim(h_blow_texture, 0, 0, 0);
    battle_task_start(h_blow_flip_task);
    battle_each_target(targets, attacker, 0, h_blow_target);
}
