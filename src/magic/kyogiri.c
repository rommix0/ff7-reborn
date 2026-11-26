/* MAGIC/KYOGIRI.BIN: 0x801B0000-0x801B0714, then a table, its TIM and three sprite sets. At each target three slashes
 * (frames 5, 15 and 26) flash in, hold and break into 8 spinning, growing, fading copies; sounds 0x12, 0x12, 0x1B and
 * 0x21 at the hit (frame 37), panned to the target. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* The sprite sets battle_draw_sprite_set draws (battle_scene.c's), the colour a byte at a time. */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned char r, g, b, code;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} KyogiriSprites;

/* A target, a slash or a copy: the slash's +0 is the target's frame it started at, the copy's its number (0-7). */
typedef struct {
    short state;
    short frame;
    short target;
    short pad6;
    SVECTOR pos;
    unsigned char *data; /* the slash's sprite set */
    short dist; /* -the target's size */
} KyogiriPart;

void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
MATRIX *battle_place_under_camera(SVECTOR *pos, int dist, MATRIX *m);
void *battle_draw_sprite_set(KyogiriSprites *set, unsigned int *ot, int shift, void *p);
int battle_pan_of(SVECTOR *v);

extern unsigned char kyogiri_table[]; /* a table handed back to BATTLE.X */
extern unsigned char kyogiri_tim[]; /* the TIM */
extern unsigned char kyogiri_slash0[], kyogiri_slash1[], kyogiri_slash2[]; /* the three slashes */
extern unsigned char kyogiri_packets[2][0x10000]; /* past the file: the packets of this frame and the last */
extern void *kyogiri_packet; /* the next free packet */

void kyogiri_slash_task(void);

/* A copy: 8 frames turning by its number, growing and fading. */
void kyogiri_copy_task(void)
{
    KyogiriPart *t = (KyogiriPart *)&D_80162978[D_8015169C];
    KyogiriSprites set;
    VECTOR scale;
    MATRIX m;
    SVECTOR rot;

    set.data = t->data;
    set.frame = 0;
    set.r = set.g = set.b = -(t->frame << 7) / 8 + 0x80;
    set.code = 0x2E;
    scale.vx = scale.vy = scale.vz = t->state * 0x6FFF / 8 + 0x1000;
    rot.vx = rot.vy = 0;
    rot.vz = t->state * 256;
    RotMatrixYXZ(&rot, &m);
    ScaleMatrix(&m, &scale);
    battle_place_under_camera(&t->pos, t->dist, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    kyogiri_packet = battle_draw_sprite_set(&set, D_801517C0->ot, 12, kyogiri_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= 8)
        t->state = -1;
}

/* A slash: shrinks in over 4 frames, holds to the target's frame 37, then a copy a frame for 8. */
#ifdef NON_MATCHING
/* One jump: when paused, the game's copy branch goes to the frame count's check, this C's straight past it. */
void kyogiri_slash_task(void)
{
    KyogiriPart *t = (KyogiriPart *)&D_80162978[D_8015169C];
    KyogiriPart *c;
    KyogiriSprites set;
    VECTOR scale;
    MATRIX m;
    SVECTOR rot;
    int fr, f;

    set.data = t->data;
    set.frame = 0;
    if ((fr = t->frame) < 4) {
        set.r = set.g = set.b = fr << 5;
        set.code = 0x2E;
        battle_place_scaled(&t->pos, (short)(-(t->frame * 3 << 12) / 4 + 0x4000), t->dist);
        kyogiri_packet = battle_draw_sprite_set(&set, D_801517C0->ot, 12, kyogiri_packet);
    } else if ((f = fr + t->state) < 37) {
        set.r = set.g = set.b = 0x80;
        set.code = 0x2E;
        battle_place_scaled(&t->pos, 0x1000, t->dist);
        kyogiri_packet = battle_draw_sprite_set(&set, D_801517C0->ot, 12, kyogiri_packet);
    } else if ((f -= 37) < 8) {
        if (!D_80062D98) {
            c = (KyogiriPart *)&D_80162978[battle_task_start(kyogiri_copy_task)];
            c->frame = f * 3 / 4;
            c->pos = t->pos;
            c->data = t->data;
            c->state = f;
            c->dist = t->dist;
        }
    } else {
        t->state = -1;
        return;
    }
    if (D_80062D98)
        return;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/kyogiri/nonmatchings/kyogiri", kyogiri_slash_task);
#endif

void kyogiri_target_task(void)
{
    KyogiriPart *t = (KyogiriPart *)&D_80162978[D_8015169C];
    KyogiriPart *p;

    if (D_80062D98)
        return;
    if (t->frame == 5) {
        p = (KyogiriPart *)&D_80162978[battle_task_start(kyogiri_slash_task)];
        p->data = kyogiri_slash0;
        p->state = t->frame;
        p->pos = t->pos;
        p->dist = t->dist;
    }
    if (t->frame == 9)
        battle_sound(0x20, battle_pan_of(&t->pos), 0x12);
    if (t->frame == 15) {
        p = (KyogiriPart *)&D_80162978[battle_task_start(kyogiri_slash_task)];
        p->data = kyogiri_slash1;
        p->state = t->frame;
        p->pos = t->pos;
        p->dist = t->dist;
    }
    if (t->frame == 19)
        battle_sound(0x20, battle_pan_of(&t->pos), 0x12);
    if (t->frame == 26) {
        p = (KyogiriPart *)&D_80162978[battle_task_start(kyogiri_slash_task)];
        p->data = kyogiri_slash2;
        p->state = t->frame;
        p->pos = t->pos;
        p->dist = t->dist;
    }
    if (t->frame == 30)
        battle_sound(0x20, battle_pan_of(&t->pos), 0x1B);
    if (t->frame == 37) {
        battle_queue_target_hit(t->target);
        battle_sound(0x20, battle_pan_of(&t->pos), 0x21);
        t->state = -1;
    }
    t->frame++;
}

void kyogiri_target(int target, int arg)
{
    KyogiriPart *t = (KyogiriPart *)&D_80162978[battle_task_start(kyogiri_target_task)];

    t->target = target;
    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
    t->dist = -D_801518E4[target].size;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void kyogiri_flip_task(void)
{
    KyogiriPart *t = (KyogiriPart *)&D_80162978[D_8015169C];

    kyogiri_packet = kyogiri_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* The entry; it hands back the table at kyogiri_table (what BATTLE.X does with it isn't traced). */
void *kyogiri_start(int targets, int attacker)
{
    battle_queue_tim(kyogiri_tim, 0, 0, 0);
    battle_task_start(kyogiri_flip_task);
    battle_each_target(targets, attacker, 0, kyogiri_target);
    return kyogiri_table;
}
