/* MAGIC/BIOGA2.BIN, Bio3 (all targets): 0x801B0000-0x801B0B50, then two TIMs, a big blob with 15 frames of vertices,
 * two flipbooks and their sets to 0x801E37E8. The screen eases dark and green; at the targets' middle the big blob
 * swells and churns, bubbles rise around it, splashes pop at each target for 25 frames; the hits land at frame 25.
 * Sound 0x52. GCC 2.6.3, ASPSX 2.21, -G0. */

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
} Bioga2Sprites;

/* The main task, a target's, the big blob, a bubble or a splash. */
typedef struct {
    short state;
    short frame;
    short target;
    short arg;
    SVECTOR pos;
    short scale;
    short rise; /* a bubble's, a frame */
} Bioga2Part;

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_ease_start(int to, int n);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(Bioga2Sprites *set, unsigned int *ot, int shift, void *p);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
int rsin(int a);

extern unsigned char D_801517BC; /* set on an action's later runs */
extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72;
extern unsigned char bioga2_tim1[]; /* the first TIM; once loaded, the packets of every other frame */
extern unsigned char bioga2_tim2[]; /* the second TIM */
extern SVECTOR bioga2_core_verts[746]; /* the big blob's vertices */
extern SVECTOR *bioga2_core_frames[15]; /* its frames of them */
extern BattleDraw bioga2_core_draw; /* the big blob; its shade pulses */
extern MATRIX bioga2_core_matrix; /* its place, growing */
extern Bioga2Sprites bioga2_bubble_sprites; /* the bubble */
extern Bioga2Sprites bioga2_splash_sprites; /* the splash */
extern SVECTOR bioga2_middle; /* past the file: the targets' middle */
extern int bioga2_targets; /* the targets */
extern unsigned char bioga2_packets[]; /* the packets of the other frames */
extern void *bioga2_packet; /* the next free packet */

void bioga2_begin(int targets);

void bioga2_start(int targets, int attacker)
{
    bioga2_begin(targets);
}

/* The big blob: grows for 20 frames, then fades over 10, its shade pulsing, through its 15 frames of vertices. */
void bioga2_core_task(void)
{
    Bioga2Part *t = (Bioga2Part *)&D_80162978[D_8015169C];
    MATRIX *m = (MATRIX *)0x1F800000; /* in the scratchpad */
    int f, i;
    SVECTOR *from, *to;
    short shade;

    bioga2_core_draw.shade = shade = ((rsin(((t->frame % 5) << 12) / 5) + 0x1000) * 159 >> 13) + 0x60;
    bioga2_core_matrix.m[0][0] = t->frame * 0x2500 / 30 + 0xB00;
    bioga2_core_matrix.m[1][1] = t->frame * 0x1A00 / 30 + 0xB00;
    bioga2_core_matrix.m[2][2] = t->frame * 0x2500 / 30 + 0xB00;
    f = t->frame;
    if (f < 20) {
    } else if ((f -= 20) < 10) {
        bioga2_core_draw.shade = shade * (10 - f) / 10;
    } else {
        t->state = -1;
        return;
    }
    from = bioga2_core_frames[t->frame % 15];
    to = bioga2_core_verts;
    for (i = 0; i < 746; i++)
        *to++ = *from++;
    bioga2_core_matrix.t[0] = t->pos.vx;
    bioga2_core_matrix.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &bioga2_core_matrix, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    bioga2_packet = battle_draw_part(&bioga2_core_draw, D_801517C0->ot, 12, bioga2_packet);
    if (D_80062D98)
        return;
    t->frame++;
}

/* A bubble: rises for 25 frames, through 7 frames of its flipbook over and over, fading over the last 15. */
void bioga2_bubble_task(void)
{
    Bioga2Part *t = (Bioga2Part *)&D_80162978[D_8015169C];
    int f = t->frame;

    if (f < 10) {
        bioga2_bubble_sprites.col.rgbc = 0x2C808080;
    } else if ((f -= 10) < 15) {
        bioga2_bubble_sprites.col.c.code = 0x2E;
        bioga2_bubble_sprites.col.c.r = bioga2_bubble_sprites.col.c.g = bioga2_bubble_sprites.col.c.b = -(f << 7) / 15 + 0x80;
    } else {
        t->state = -1;
        return;
    }
    bioga2_bubble_sprites.frame = t->frame % 7;
    battle_place_scaled(&t->pos, t->scale, 0);
    bioga2_packet = battle_draw_sprite_set(&bioga2_bubble_sprites, D_801517C0->ot, 12, bioga2_packet);
    if (!D_80062D98) {
        t->frame++;
        t->pos.vy -= t->rise;
    }
}

/* A splash: its flipbook's 6 frames. */
void bioga2_splash_task(void)
{
    Bioga2Part *t = (Bioga2Part *)&D_80162978[D_8015169C];

    bioga2_splash_sprites.frame = t->frame;
    battle_place_scaled(&t->pos, t->scale, 0);
    bioga2_packet = battle_draw_sprite_set(&bioga2_splash_sprites, D_801517C0->ot, 12, bioga2_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= 6)
        t->state = -1;
}

/* A target's: a splash on it every 2nd frame for 25 frames. */
void bioga2_target_task(void)
{
    Bioga2Part *t = (Bioga2Part *)&D_80162978[D_8015169C];
    Bioga2Part *p;
    int f;

    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 25) {
        if (!(f & 1)) {
            p = (Bioga2Part *)&D_80162978[battle_task_start(bioga2_splash_task)];
            battle_bone_position(t->target, D_801518E4[t->target].bone[0], &p->pos);
            p->pos.vx += rand() % 1000 - 500;
            p->pos.vy += rand() % 1000 - 500;
            p->pos.vz += rand() % 1000 - 500;
            p->scale = rand() % 4096 + 0x1000;
        }
    } else {
        t->state = -1;
        return;
    }
    t->frame++;
}

void bioga2_main_task(void);

/* Darkens and tints the screen, then from frame 5 the big blob, bubbles every 2nd frame for 15, the targets' tasks;
 * the hits at 25, ends at 35 easing back. */
#ifdef NON_MATCHING
/* The game tests f == 0 again before starting the blob (GCC drops the second test, knowing f), so a test short. */
void bioga2_main_task(void)
{
    Bioga2Part *t = (Bioga2Part *)&D_80162978[D_8015169C];
    Bioga2Part *p;
    int f, i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        battle_ease_start(0x800, 5);
        D_800F5B70 = 0;
        D_800F5B71 = 0x50;
        D_800F5B72 = 0;
    }
    f = t->frame - 5;
    if (f == 0)
        battle_sound(0x20, battle_pan_of_targets(bioga2_targets), 0x52);
    if (!f) {
        p = (Bioga2Part *)&D_80162978[battle_task_start(bioga2_core_task)];
        p->pos = bioga2_middle;
    }
    if (f >= 0 && f < 15 && !(f & 1)) {
        p = (Bioga2Part *)&D_80162978[battle_task_start(bioga2_bubble_task)];
        p->pos.vx = bioga2_middle.vx + (rand() % 4000 - 2000);
        p->pos.vy = 0;
        p->pos.vz = bioga2_middle.vz + (rand() % 4000 - 2000);
        p->scale = rand() % 6912 + 0x1500;
        p->rise = rand() % 50 + 50;
    }
    if (!f) {
        for (i = 0; i < 10; i++) {
            if (bioga2_targets & (1 << i))
            {
                p = (Bioga2Part *)&D_80162978[battle_task_start(bioga2_target_task)];
                p->target = i;
            }
        }
    }
    if (f == 20) {
        for (i = 0; i < 10; i++) {
            if (bioga2_targets & (1 << i))
                battle_queue_target_hit(i);
        }
    }
    if (f == 30) {
        battle_ease_start(0, 5);
        t->state = -1;
    }
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/bioga2/nonmatchings/bioga2", bioga2_main_task);
#endif

/* Points the packets at the buffer of this frame or the other; ends when it's the last task running. */
void bioga2_flip_task(void)
{
    Bioga2Part *t = (Bioga2Part *)&D_80162978[D_8015169C];

    bioga2_packet = !t->frame ? bioga2_packets : bioga2_tim1;
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void bioga2_begin(int targets)
{
    if (!D_801517BC) {
        battle_queue_tim(bioga2_tim1, 0, 0, 0);
        battle_queue_tim(bioga2_tim2, 0, 0, 0);
    }
    battle_task_start(bioga2_flip_task);
    bioga2_targets = targets;
    battle_targets_middle(targets, &bioga2_middle);
    battle_task_start(bioga2_main_task);
}
