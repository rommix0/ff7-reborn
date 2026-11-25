/* MAGIC/BEAT.BIN: 0x801B0000-0x801B0E70, then its TIM, model, flipbooks and a table to 0x801BD540. At each
 * target a flash grows and fades, rings rise from its bones and 20 sparks burst out as the hit lands; sounds 0x15 and
 * 0x11E from the attacker. GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* battle_draw_sprite_set's set (battle_scene.c's BattleSpriteSet), its colour a byte at a time too. */
typedef struct {
    unsigned char *data; /* +4 the frames */
    union {
        unsigned int rgbc;
        struct {
            unsigned char r, g, b, code;
        } c;
    } col;
    unsigned short frame, clut;
} BeatSprites;

/* Scratchpad room for a ring's matrix. */
typedef struct {
    MATRIX m;
    SVECTOR rot;
    VECTOR scale;
} BeatRingWork;

/* Scratchpad room for a spark's direction. */
typedef struct {
    SVECTOR v;
    MATRIX m;
} BeatSparkWork;

/* A target's task: +0 is the target till the hit, then -1. */
typedef struct {
    short target;
    short frame;
    SVECTOR pos;
    short padC[5];
    short dist; /* -the target's size */
} BeatTarget;

/* The flash, a ring, a spark or a puff: a place, then the task's own. */
typedef struct {
    short state;
    short frame;
    SVECTOR pos;
    SVECTOR vel; /* a spark's; vel.vy a puff spiral's turn, vel.vz a ring's */
    short scale;
    short dist;
} BeatPart;

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_ease_start(int to, int n);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
MATRIX *battle_place_under_camera(SVECTOR *pos, int dist, MATRIX *m);
void *battle_draw_sprite_set(BeatSprites *set, unsigned int *ot, int shift, void *p);
int battle_pan_of(SVECTOR *v);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int rsin(int a);
int rcos(int a);

extern unsigned char beat_tim[]; /* the TIM */
extern unsigned char beat_spark_book[]; /* the spark's flipbook */
extern unsigned char beat_puff_book[], beat_puff_book2[]; /* the puffs' */
extern unsigned char beat_table[];
extern BattleDraw beat_flash_draw; /* the flash; its shade eases */
extern BeatSprites beat_ring_sprites; /* the ring */
extern BeatRingWork *beat_ring_work;
extern BeatSprites beat_spark_sprites; /* the spark */
extern BeatSprites beat_puff_sprites; /* a puff */
extern BeatSparkWork *beat_spark_work;
extern unsigned char beat_packets[2][0x10000]; /* past the file: the packets of this frame and the last */
extern void *beat_packet; /* the next free packet */

void beat_begin(int targets, int attacker);

/* The entry; it also hands back beat_table, a table of offsets (what BATTLE.X does with it isn't traced). */
void *beat_start(int targets, int attacker)
{
    beat_begin(targets, attacker);
    return beat_table;
}

/* The flash: darkens the screen while it grows to full, holds 25 frames, then fades back. */
void beat_flash_task(void)
{
    BeatPart *t = (BeatPart *)&D_80162978[D_8015169C];
    int f = t->frame;

    if (f < 15) {
        if (!f)
            battle_ease_start(0x800, 15);
        beat_flash_draw.shade = -(f << 11) / 15 + 0x1000;
    } else if ((f -= 15) < 25) {
        beat_flash_draw.shade = 0x800;
    } else if ((f -= 25) < 15) {
        if (!f)
            battle_ease_start(0, 15);
        beat_flash_draw.shade = (f << 11) / 15 + 0x800;
    } else {
        t->state = -1;
        return;
    }
    battle_place_scaled(&t->pos, 0x800, t->dist);
    SetFarColor(0, 0, 0);
    beat_packet = battle_draw_part(&beat_flash_draw, D_801517C0->ot, 12, beat_packet);
    if (D_80062D98)
        return;
    t->frame++;
}

/* A ring: fades in over 5 frames, holds 20 rising and turning, then shrinks and fades over 5. */
void beat_ring_task(void)
{
    BeatPart *t = (BeatPart *)&D_80162978[D_8015169C];
    int f = t->frame;
    int s;

    if (f < 5) {
        beat_ring_sprites.col.c.r = beat_ring_sprites.col.c.g = beat_ring_sprites.col.c.b = (f << 7) / 5;
        s = t->scale;
    } else if ((f -= 5) < 20) {
        s = t->scale;
        beat_ring_sprites.col.rgbc = 0x2E808080;
    } else if ((f -= 20) < 5) {
        beat_ring_sprites.col.c.r = beat_ring_sprites.col.c.g = beat_ring_sprites.col.c.b = -(f << 7) / 5 + 0x80;
        s = t->scale + -t->scale * f / 5;
    } else {
        t->state = -1;
        return;
    }
    beat_ring_work->rot.vx = 0;
    beat_ring_work->rot.vy = 0;
    beat_ring_work->rot.vz = t->vel.vz;
    RotMatrixYXZ(&beat_ring_work->rot, &beat_ring_work->m);
    beat_ring_work->scale.vx = beat_ring_work->scale.vy = beat_ring_work->scale.vz = s;
    ScaleMatrix(&beat_ring_work->m, &beat_ring_work->scale);
    battle_place_under_camera(&t->pos, t->dist, &beat_ring_work->m);
    SetRotMatrix(&beat_ring_work->m);
    SetTransMatrix(&beat_ring_work->m);
    beat_packet = battle_draw_sprite_set(&beat_ring_sprites, D_801517C0->ot, 12, beat_packet);
    if (!D_80062D98) {
        if (t->frame < 25) {
            t->pos.vy += 75;
            t->vel.vz += 0x80;
        }
        t->frame++;
    }
}

/* For 10 frames, a ring a frame on a random bone of the target. */
void beat_rings_task(void)
{
    BeatTarget *t = (BeatTarget *)&D_80162978[D_8015169C];
    BeatPart *r;
    int i;

    if (D_80062D98)
        return;
    for (i = 0; i < 1; i++) {
        r = (BeatPart *)&D_80162978[battle_task_start(beat_ring_task)];
        r->state = 10 - t->frame;
        battle_bone_position(t->target, rand() % D_801518E4[t->target].bone_count, &r->pos);
        r->pos.vx += rand() % 200 - 100;
        r->pos.vy += rand() % 200 - 1975;
        r->pos.vz += rand() % 200 - 100;
        r->vel.vz = rand() & 0xFFF;
        r->scale = rand() % 1024 + 0x400;
        r->dist = t->dist;
    }
    if (++t->frame >= 10)
        t->target = -1;
}

/* A spark: flies out slowing, falling, through its flipbook at half speed. */
void beat_spark_task(void)
{
    BeatPart *t = (BeatPart *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x1000, -0x100);
    beat_spark_sprites.frame = t->frame / 2;
    beat_packet = battle_draw_sprite_set(&beat_spark_sprites, D_801517C0->ot, 12, beat_packet);
    if (D_80062D98)
        return;
    if (++t->frame / 2 >= beat_spark_book[4]) {
        t->state = -1;
        return;
    }
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    t->vel.vx = t->vel.vx * 3 >> 2;
    t->vel.vy = (t->vel.vy * 7 >> 3) + 30;
    t->vel.vz = t->vel.vz * 3 >> 2;
}

/* A puff, one of two flipbooks by +0. */
void beat_puff_task(void)
{
    BeatPart *t = (BeatPart *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, t->scale, t->dist);
    beat_puff_sprites.data = !t->state ? beat_puff_book : beat_puff_book2;
    beat_puff_sprites.frame = t->frame;
    beat_packet = battle_draw_sprite_set(&beat_puff_sprites, D_801517C0->ot, 12, beat_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= beat_puff_sprites.data[4])
        t->state = -1;
}

/* Nothing starts it: 20 frames of puffs spiralling up around +4. */
void beat_puffs_task(void)
{
    BeatPart *t = (BeatPart *)&D_80162978[D_8015169C];
    BeatPart *p;

    if (D_80062D98)
        return;
    p = (BeatPart *)&D_80162978[battle_task_start(beat_puff_task)];
    p->state = t->frame & 1;
    p->pos.vx = t->pos.vx + (rsin(t->vel.vy) * t->dist >> 12);
    p->pos.vy = t->pos.vy + rand() % 100 - 50;
    p->pos.vz = t->pos.vz + (rcos(t->vel.vy) * t->dist >> 12);
    p->scale = rand() % 4096 + 0x1000;
    p->dist = -(p->scale * 16) >> 9;
    t->pos.vy -= 40;
    t->vel.vy += 0x280;
    if (++t->frame >= 20)
        t->state = -1;
}

/* At frame 56 the flash and the rings start, at 97 the sparks burst and the hit lands. */
void beat_target_task(void)
{
    BeatTarget *t = (BeatTarget *)&D_80162978[D_8015169C];
    BeatPart *p;
    int i;

    if (D_80062D98)
        return;
    if (t->frame == 56) {
        p = (BeatPart *)&D_80162978[battle_task_start(beat_flash_task)];
        p->pos.vx = t->pos.vx;
        p->pos.vy = 0;
        p->pos.vz = t->pos.vz;
        p->dist = t->dist;
    }
    if (t->frame == 56) {
        p = (BeatPart *)&D_80162978[battle_task_start(beat_rings_task)];
        p->state = t->target; /* the rings' task keeps the target there */
        p->dist = t->dist;
    }
    if (t->frame == 97) {
        for (i = 0; i < 20; i++) {
            p = (BeatPart *)&D_80162978[battle_task_start(beat_spark_task)];
            p->pos = t->pos;
            beat_spark_work->v.vx = 0;
            beat_spark_work->v.vy = rand() & 0xFFF;
            beat_spark_work->v.vz = -(rand() % 256 + 0x200);
            RotMatrixYXZ(&beat_spark_work->v, &beat_spark_work->m);
            beat_spark_work->v.vx = rand() % 200 + 300;
            beat_spark_work->v.vy = 0;
            beat_spark_work->v.vz = 0;
            ApplyMatrixSV(&beat_spark_work->m, &beat_spark_work->v, &p->vel);
        }
        battle_queue_target_hit(t->target);
        t->target = -1;
    }
    t->frame++;
}

void beat_target(int target, int arg)
{
    BeatTarget *t = (BeatTarget *)&D_80162978[battle_task_start(beat_target_task)];

    t->target = target;
    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
    t->dist = -D_801518E4[target].size;
}

/* The attacker's sounds. */
void beat_sound_task(void)
{
    BeatPart *t = (BeatPart *)&D_80162978[D_8015169C];

    if (D_80062D98)
        return;
    if (t->frame == 5) {
        battle_sound(0x20, battle_pan_of(&t->pos), 0x15);
    } else if (t->frame == 56) {
        battle_sound(0x20, battle_pan_of(&t->pos), 0x11E);
        t->state = -1;
    }
    t->frame++;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void beat_flip_task(void)
{
    BeatPart *t = (BeatPart *)&D_80162978[D_8015169C];

    beat_packet = beat_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void beat_begin(int targets, int attacker)
{
    battle_queue_tim(beat_tim, 0, 0, 0);
    battle_task_start(beat_flip_task);
    battle_each_target(targets, attacker, 0, beat_target);
    battle_bone_position(attacker, D_801518E4[attacker].bone[0],
                         &((BeatPart *)&D_80162978[battle_task_start(beat_sound_task)])->pos);
}
