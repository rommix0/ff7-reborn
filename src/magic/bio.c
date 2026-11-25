/* MAGIC/BIO.BIN, Bio: 0x801B0000-0x801B06C8, then its TIM, two flipbooks and their sets to 0x801B7888. For 15 frames
 * at each target, every 4th frame a bubble rises from the floor near it and fades, every 2nd frame a splash pops
 * around it; the hit lands at frame 15. Sound 0x3F. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_draw_sprite_set's set (battle_scene.c's BattleSpriteSet), its colour a byte at a time too. */
typedef struct {
    unsigned char *data;
    union {
        unsigned int rgbc;
        struct {
            unsigned char r, g, b, code;
        } c;
    } col;
    unsigned short frame, clut;
} BioSprites;

/* A target's task, a bubble or a splash. */
typedef struct {
    short state;
    short frame;
    short target;
    short arg;
    SVECTOR pos;
    short scale;
    short rise; /* a bubble's, a frame */
} BioPart;

void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(BioSprites *set, unsigned int *ot, int shift, void *p);

extern unsigned char bio_tim[]; /* the TIM */
extern BioSprites bio_bubble_sprites; /* the bubble */
extern BioSprites bio_splash_sprites; /* the splash */
extern unsigned char bio_packets[2][0x10000]; /* past the file: the packets of this frame and the last */
extern void *bio_packet; /* the next free packet */

/* A bubble: rises for 20 frames, through 7 frames of its flipbook over and over, fading over the last 10. */
void bio_bubble_task(void)
{
    BioPart *t = (BioPart *)&D_80162978[D_8015169C];
    int f = t->frame;

    if (f < 10) {
        bio_bubble_sprites.col.rgbc = 0x2C808080;
    } else if ((f -= 10) < 10) {
        bio_bubble_sprites.col.c.code = 0x2E;
        bio_bubble_sprites.col.c.r = bio_bubble_sprites.col.c.g = bio_bubble_sprites.col.c.b = -(f << 7) / 10 + 0x80;
    } else {
        t->state = -1;
        return;
    }
    bio_bubble_sprites.frame = t->frame % 7;
    battle_place_scaled(&t->pos, t->scale, 0);
    bio_packet = battle_draw_sprite_set(&bio_bubble_sprites, D_801517C0->ot, 12, bio_packet);
    if (!D_80062D98) {
        t->frame++;
        t->pos.vy -= t->rise;
    }
}

/* A splash: its flipbook's 6 frames. */
void bio_splash_task(void)
{
    BioPart *t = (BioPart *)&D_80162978[D_8015169C];

    bio_splash_sprites.frame = t->frame;
    battle_place_scaled(&t->pos, t->scale, 0);
    bio_packet = battle_draw_sprite_set(&bio_splash_sprites, D_801517C0->ot, 12, bio_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= 6)
        t->state = -1;
}

/* For 15 frames a bubble every 4th, a splash every 2nd; then the hit. */
void bio_target_task(void)
{
    BioPart *t = (BioPart *)&D_80162978[D_8015169C];
    BioPart *p;

    if (D_80062D98)
        return;
    if ((unsigned short)t->frame < 15 && !(t->frame & 3)) {
        p = (BioPart *)&D_80162978[battle_task_start(bio_bubble_task)];
        p->pos.vx = t->pos.vx + (rand() % 1000 - 500);
        p->pos.vy = 0;
        p->pos.vz = t->pos.vz + (rand() % 1000 - 500);
        p->scale = rand() % 1280 + 0x1000;
        p->rise = rand() % 90 + 60;
    }
    if ((unsigned short)t->frame < 15 && !(t->frame & 1)) {
        p = (BioPart *)&D_80162978[battle_task_start(bio_splash_task)];
        p->pos.vx = t->pos.vx + rand() % 800 - 400;
        p->pos.vy = t->pos.vy + rand() % 800 - 400;
        p->pos.vz = t->pos.vz + rand() % 800 - 400;
        p->scale = rand() % 2304 + 0x700;
    }
    if (t->frame == 15) {
        battle_queue_target_hit(t->target);
        if (t->frame == 15)
            t->state = -1;
    }
    t->frame++;
}

void bio_target(int target, int arg)
{
    BioPart *t = (BioPart *)&D_80162978[battle_task_start(bio_target_task)];

    t->target = target;
    t->arg = arg;
    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void bio_flip_task(void)
{
    BioPart *t = (BioPart *)&D_80162978[D_8015169C];

    bio_packet = bio_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void bio_start(int targets, int attacker)
{
    battle_queue_tim(bio_tim, 0, 0, 0);
    battle_task_start(bio_flip_task);
    battle_each_target(targets, attacker, 0, bio_target);
    battle_sound(0x20, battle_pan_of_targets(targets), 0x3F);
}
