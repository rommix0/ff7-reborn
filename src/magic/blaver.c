/* MAGIC/BLAVER.BIN: 0x801B0000-0x801B07A0, then its texture, sprites and data to 0x801BE9D4. Braver: a flash at the
 * attacker's sword, its trail as it swings down, then a burst on each target with sound 0x1B, the hit and a white
 * flash. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's: a flipbook of sprites, battle_draw_sprite_set draws its frame. */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned int rgbc;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

/* battle_scene.c's: an actor's weapon (0x40 bytes), a skeleton like the body's with one part. */
typedef struct {
    int anim_pos;
    void *parts[1];
    BattleNode bones[1];
    short x3C;
    unsigned char part_flags[1];
    unsigned char pad3F;
} BattleWeapon;
extern BattleWeapon D_800FA6D8[10];

VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
long RotAverage4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                 long *p, long *flag);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_matrix_relative(MATRIX *a, MATRIX *b, MATRIX *out);
int battle_pan_of(SVECTOR *v);
void battle_fade_in(int n);
void battle_fade_out(int n);

/* A target's task, the sword's flash and trail (they read the attacker) and the burst on a target (its pos, pulled
 * toward the camera by dist, the target's size). The flash and the burst count their frames 8.8. */
typedef struct {
    short state, frame;
    short target, attacker;
    SVECTOR pos;
    short dist;
} BlaverTask;

/* A trail's edge: the sword's root and tip, in view space. */
typedef struct {
    SVECTOR root, tip;
} BlaverEdge;

extern unsigned char blaver_sections[]; /* the models' sections, handed back to BATTLE.X */
extern int blaver_trail_head; /* the trail's newest edge */
extern unsigned char blaver_texture[]; /* the sprites' texture */
extern int blaver_flash_frames; /* the flash's frames */
extern int blaver_burst_frames; /* the burst's frames */
extern BattleSpriteSet blaver_flash_sprites; /* the flash */
extern SVECTOR blaver_flash_offset; /* the flash, from the sword's root */
extern MATRIX blaver_flash_matrix; /* the flash's: 4 times as big */
extern SVECTOR blaver_sword_tip; /* the sword's tip */
extern BattleSpriteSet blaver_burst_sprites; /* the burst */
extern BlaverEdge blaver_trail[16];
extern unsigned char blaver_packets[2][0x10000]; /* the packets of this frame and the last */
extern POLY_FT4 *blaver_packet; /* the next free packet */

void blaver_begin(int targets, int attacker);

void *blaver_start(int targets, int attacker)
{
    blaver_begin(targets, attacker);
    return blaver_sections;
}

void blaver_flash_task(void)
{
    BlaverTask *t = (BlaverTask *)&D_80162978[D_8015169C];
    long flag;

    if ((blaver_flash_sprites.frame = t->frame >> 8) >= blaver_flash_frames) {
        t->state = -1;
        return;
    }
    SetRotMatrix(&D_800FA6D8[t->attacker].bones[0].m);
    SetTransMatrix(&D_800FA6D8[t->attacker].bones[0].m);
    RotTrans(&blaver_flash_offset, (VECTOR *)blaver_flash_matrix.t, &flag);
    SetRotMatrix(&blaver_flash_matrix);
    SetTransMatrix(&blaver_flash_matrix);
    blaver_packet = battle_draw_sprite_set(&blaver_flash_sprites, D_801517C0->ot, 12, blaver_packet);
    if (D_80062D98)
        return;
    t->frame += 0x100;
}

void blaver_trail_task(void)
{
    BlaverTask *t = (BlaverTask *)&D_80162978[D_8015169C];
    MATRIX m;
    VECTOR tip;
    long flag, p;
    int z, head, last;
    POLY_FT4 *poly;

    battle_matrix_relative(&D_800FA63C.m, &D_800FA6D8[t->attacker].bones[0].m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    blaver_trail[blaver_trail_head].root.vx = m.t[0];
    blaver_trail[blaver_trail_head].root.vy = m.t[1];
    blaver_trail[blaver_trail_head].root.vz = m.t[2];
    RotTrans(&blaver_sword_tip, &tip, &flag);
    blaver_trail[blaver_trail_head].tip.vx = tip.vx;
    blaver_trail[blaver_trail_head].tip.vy = tip.vy;
    blaver_trail[blaver_trail_head].tip.vz = tip.vz;
    if (t->frame < 20) {
        if (t->frame > 0) {
            head = blaver_trail_head & 0xF;
            last = (blaver_trail_head - 1) & 0xF;
            poly = blaver_packet;
            SetRotMatrix(&D_800FA63C.m);
            SetTransMatrix(&D_800FA63C.m);
            z = RotAverage4(&blaver_trail[head].root, &blaver_trail[head].tip, &blaver_trail[last].root,
                            &blaver_trail[last].tip, (long *)&poly->x0, (long *)&poly->x1, (long *)&poly->x2,
                            (long *)&poly->x3, &p, &flag);
            if (!(flag & 0x60000)) {
                poly->tag = 0x09000000;
                *(unsigned short *)&poly->u0 = 0x5080;
                *(unsigned short *)&poly->u1 = 0x50C0;
                *(unsigned short *)&poly->u2 = 0x80;
                *(unsigned short *)&poly->u3 = 0xC0;
                poly->clut = 0x7888;
                *(unsigned int *)&poly->r0 = 0x2E808080;
                poly->tpage = 0x2D;
                AddPrim(&D_801517C0->ot[z >> 2], poly);
                blaver_packet = poly + 1;
            }
        }
    } else {
        t->state = -1;
    }
    if (D_80062D98)
        return;
    blaver_trail_head = (blaver_trail_head + 1) & 0xF;
    t->frame++;
}

void blaver_burst_task(void)
{
    BlaverTask *b = (BlaverTask *)&D_80162978[D_8015169C];
    int f = b->frame >> 8;

    if (f < blaver_burst_frames) {
        blaver_burst_sprites.frame = f;
    } else {
        b->state = -1;
        return;
    }
    battle_place_scaled(&b->pos, 0x1000, b->dist);
    blaver_packet = battle_draw_sprite_set(&blaver_burst_sprites, D_801517C0->ot, 12, blaver_packet);
    if (!D_80062D98)
        b->frame += 0x100;
}

void blaver_target_task(void)
{
    BlaverTask *t = (BlaverTask *)&D_80162978[D_8015169C];
    BlaverTask *s;

    if (D_80062D98)
        return;
    if (t->frame == 10) {
        s = (BlaverTask *)&D_80162978[battle_task_start(blaver_flash_task)];
        s->attacker = t->attacker;
    }
    if (t->frame == 0x11) {
        s = (BlaverTask *)&D_80162978[battle_task_start(blaver_trail_task)];
        s->attacker = t->attacker;
    }
    if (t->frame == 0x1A) {
        s = (BlaverTask *)&D_80162978[battle_task_start(blaver_burst_task)];
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &s->pos);
        s->dist = -D_801518E4[t->target].size;
        battle_sound(0x20, battle_pan_of(&s->pos), 0x1B);
        battle_queue_target_hit(t->target);
        battle_fade_in(1);
    }
    if (t->frame == 0x1B) {
        battle_fade_out(1);
        if (t->frame == 0x1B)
            t->state = -1;
    }
    t->frame++;
}

void blaver_target(int target, int attacker)
{
    BlaverTask *t = (BlaverTask *)&D_80162978[battle_task_start(blaver_target_task)];

    t->target = target;
    t->attacker = attacker;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void blaver_flip_task(void)
{
    BlaverTask *t = (BlaverTask *)&D_80162978[D_8015169C];

    blaver_packet = (POLY_FT4 *)blaver_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void blaver_begin(int targets, int attacker)
{
    battle_queue_tim(blaver_texture, 0, 0, 0);
    battle_task_start(blaver_flip_task);
    battle_each_target(targets, attacker, 0, blaver_target);
}
