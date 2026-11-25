/* MAGIC/BIOGA1.BIN, Bio3 (one target): 0x801B0000-0x801B0DA4, then its TIM, a big blob with 16 frames of vertices,
 * four small blobs (each with a copy of its vertices), a flipbook and its set to 0x801E1CF4. At each target, scaled
 * by its size, the big blob swells and churns for 40 frames, four small blobs wobble around it and bubbles rise
 * for 30 frames; the hit lands at frame 30. The first run builds 15 palettes shifting the TIM's (none uses them here).
 * Sound 0x5A. GCC 2.6.3, ASPSX 2.21, -G0. */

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
} Bioga1Sprites;

/* A target's task, the big blob or a bubble. */
typedef struct {
    short state;
    short frame;
    short target;
    short arg;
    SVECTOR pos;
    short size; /* the target's; a bubble's scale */
    short rise; /* a bubble's, a frame */
} Bioga1Part;

/* A small blob: +0 is which of the four, then -1 once it ends. */
typedef struct {
    short which;
    short frame;
    short pad4[2];
    SVECTOR pos;
    short size;
} Bioga1Blob;


void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
MATRIX *battle_place_under_camera(SVECTOR *pos, int dist, MATRIX *m);
void *battle_draw_sprite_set(Bioga1Sprites *set, unsigned int *ot, int shift, void *p);
int rsin(int a);
int rcos(int a);

extern unsigned char D_801517BC; /* set on an action's later runs */
extern unsigned char bioga1_tim[]; /* the TIM; once loaded, the packets of every other frame */
extern unsigned short bioga1_palette[16]; /* its palette */
extern SVECTOR bioga1_core_verts[326]; /* the big blob's vertices */
extern SVECTOR *bioga1_core_frames[16]; /* its frames of them */
extern BattleDraw bioga1_blob_draw; /* a small blob */
extern int *bioga1_blob_models[4]; /* the small blobs' models: a size in bytes, then the vertices */
extern int *bioga1_blob_verts[4]; /* their vertices as made */
extern MATRIX bioga1_blob_matrix; /* a small blob's, its x and y scales wobbling */
extern BattleDraw bioga1_core_draw; /* the big blob */
extern MATRIX bioga1_core_matrix; /* its place */
extern Bioga1Sprites bioga1_bubble_sprites; /* the bubble */
extern unsigned short bioga1_palettes[16][16]; /* past the file: the palettes */
extern unsigned char bioga1_packets[]; /* past the file: the packets of the other frames */
extern void *bioga1_packet; /* the next free packet */

void bioga1_begin(int targets, int attacker);

void bioga1_start(int targets, int attacker)
{
    bioga1_begin(targets, attacker);
}

/* A small blob: grows over 5 frames, holds 20, shrinks over 10, wobbling all the while, its vertices swaying in x. */
void bioga1_blob_task(void)
{
    Bioga1Blob *t = (Bioga1Blob *)&D_80162978[D_8015169C];
    SVECTOR *v, *from;
    int i, n, f, s;

    bioga1_blob_matrix.m[0][0] = (rsin((t->frame + t->which * 3) * 273) * 512 >> 12) + 0x1200;
    bioga1_blob_matrix.m[1][1] = (rsin((t->frame + t->which * 3) * 409) * 512 >> 12) + 0x1200;
    f = t->frame;
    if (f < 5) {
        bioga1_blob_matrix.m[0][0] = bioga1_blob_matrix.m[0][0] * t->frame / 5;
        bioga1_blob_matrix.m[1][1] = bioga1_blob_matrix.m[1][1] * t->frame / 5;
    } else if ((f -= 5) < 20) {
    } else if ((f -= 20) < 10) {
        bioga1_blob_matrix.m[0][0] = bioga1_blob_matrix.m[0][0] * (10 - f) / 10;
        bioga1_blob_matrix.m[1][1] = bioga1_blob_matrix.m[1][1] * (10 - f) / 10;
    } else {
        t->which = -1;
        return;
    }
    s = bioga1_blob_matrix.m[0][0] * t->size >> 12;
    bioga1_blob_matrix.m[0][0] = s > 0x7FFF ? 0x7FFF : s;
    s = bioga1_blob_matrix.m[1][1] * t->size >> 12;
    bioga1_blob_matrix.m[1][1] = s > 0x7FFF ? 0x7FFF : s;
    v = (SVECTOR *)(bioga1_blob_models[t->which] + 1);
    from = (SVECTOR *)(bioga1_blob_verts[t->which] + 1);
    n = *bioga1_blob_models[t->which] / 8;
    for (i = 0; i < n; i++) {
        v[i].vx = from[i].vx + (rsin(i * 500 + t->frame * 300) * 50 >> 12);
        v[i].vy = from[i].vy + (rcos(0) * 0 >> 12); /* a sway in y too, of nothing */
    }
    battle_place_under_camera(&t->pos, 0, &bioga1_blob_matrix);
    SetRotMatrix(&bioga1_blob_matrix);
    SetTransMatrix(&bioga1_blob_matrix);
    bioga1_blob_draw.model = bioga1_blob_models[t->which];
    bioga1_packet = battle_draw_part(&bioga1_blob_draw, D_801517C0->ot, 12, bioga1_packet);
    if (D_80062D98)
        return;
    t->frame++;
}

/* The big blob: grows over 10 frames, holds 20, shrinks over 10, pulsing, through its 16 frames of vertices. */
void bioga1_core_task(void);

#ifdef NON_MATCHING
/* The game also works out frame * 4 / 15 before the step and drops it (a lone mult left), and has 8 more bytes of
 * stack. */
void bioga1_core_task(void)
{
    Bioga1Part *t = (Bioga1Part *)&D_80162978[D_8015169C];
    VECTOR *scale = (VECTOR *)0x1F800020; /* in the scratchpad */
    MATRIX *m = (MATRIX *)0x1F800000;
    SVECTOR *from;
    int i, a, g, s, f;

    a = (rsin(t->frame * 273) * 256 >> 13) + 0xE80;
    f = t->frame;
    if (f < 10) {
        g = (f << 12) / 10;
    } else if ((f -= 10) < 20) {
        g = 0x1000;
    } else if ((f -= 20) < 10) {
        g = -(f << 12) / 10 + 0x1000;
    } else {
        t->state = -1;
        return;
    }
    s = (a * g >> 12) * t->size >> 12;
    if (s > 0x7FFF)
        s = 0x7FFF;
    scale->vx = scale->vy = scale->vz = s;
    if (!D_80062D98) {
        from = bioga1_core_frames[t->frame & 15];
        for (i = 0; i < 326; i++)
            bioga1_core_verts[i] = from[i];
    }
    bioga1_core_matrix.t[0] = t->pos.vx;
    bioga1_core_matrix.t[1] = t->pos.vy;
    bioga1_core_matrix.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &bioga1_core_matrix, m);
    ScaleMatrix(m, scale);
    SetRotMatrix(m);
    SetTransMatrix(m);
    bioga1_packet = battle_draw_part(&bioga1_core_draw, D_801517C0->ot, 12, bioga1_packet);
    if (D_80062D98)
        return;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/bioga1/nonmatchings/bioga1", bioga1_core_task);
#endif

/* A bubble: rises for 20 frames, through 7 frames of its flipbook over and over, fading over the last 10. */
void bioga1_bubble_task(void)
{
    Bioga1Part *t = (Bioga1Part *)&D_80162978[D_8015169C];
    int f = t->frame;

    if (f < 10) {
        bioga1_bubble_sprites.col.rgbc = 0x2C808080;
    } else if ((f -= 10) < 10) {
        bioga1_bubble_sprites.col.c.code = 0x2E;
        bioga1_bubble_sprites.col.c.r = bioga1_bubble_sprites.col.c.g = bioga1_bubble_sprites.col.c.b = -(f << 7) / 10 + 0x80;
    } else {
        t->state = -1;
        return;
    }
    bioga1_bubble_sprites.frame = t->frame % 7;
    battle_place_scaled(&t->pos, t->size, 0);
    bioga1_packet = battle_draw_sprite_set(&bioga1_bubble_sprites, D_801517C0->ot, 12, bioga1_packet);
    if (!D_80062D98) {
        t->frame++;
        t->pos.vy -= t->rise;
    }
}

/* For 30 frames a bubble a frame around the target, spread and sized by the target's size. */
void bioga1_bubbles_task(void)
{
    Bioga1Part *t = (Bioga1Part *)&D_80162978[D_8015169C];
    Bioga1Part *p;
    int s;

    if (D_80062D98)
        return;
    p = (Bioga1Part *)&D_80162978[battle_task_start(bioga1_bubble_task)];
    p->pos.vx = t->pos.vx + ((rand() % 2000 - 1000) * t->size >> 12);
    p->pos.vy = 0;
    p->pos.vz = t->pos.vz + ((rand() % 2000 - 1000) * t->size >> 12);
    s = (rand() % 2560 + 0x1000) * t->size >> 12;
    if (s > 0x7FFF)
        s = 0x7FFF;
    p->size = s;
    p->rise = rand() % 140 + 10;
    if (++t->frame >= 30)
        t->state = -1;
}

/* Starts the big blob and the bubbles, a small blob every 2nd frame of the first 8; then the hit. */
void bioga1_target_task(void)
{
    Bioga1Part *t = (Bioga1Part *)&D_80162978[D_8015169C];
    Bioga1Part *p;

    if (D_80062D98)
        return;
    if (!t->frame) {
        p = (Bioga1Part *)&D_80162978[battle_task_start(bioga1_core_task)];
        p->pos = t->pos;
        p->size = t->size;
    }
    if ((unsigned short)t->frame < 8 && !(t->frame & 1)) {
        p = (Bioga1Part *)&D_80162978[battle_task_start(bioga1_blob_task)];
        p->state = t->frame / 2;
        p->pos.vx = t->pos.vx + rand() % 2048 - 1024;
        p->pos.vy = t->pos.vy + rand() % 2048 - 1024;
        p->pos.vz = t->pos.vz + rand() % 2048 - 1024;
        p->size = t->size;
    }
    if (!t->frame) {
        p = (Bioga1Part *)&D_80162978[battle_task_start(bioga1_bubbles_task)];
        p->pos = t->pos;
        p->size = t->size;
    }
    if (t->frame == 30) {
        battle_queue_target_hit(t->target);
        if (t->frame == 30)
            t->state = -1;
    }
    t->frame++;
}

void bioga1_target(int target, int arg)
{
    Bioga1Part *t = (Bioga1Part *)&D_80162978[battle_task_start(bioga1_target_task)];

    t->target = target;
    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
    t->size = battle_effect_size(target);
}

/* Points the packets at the buffer of this frame or the other; ends when it's the last task running. */
void bioga1_flip_task(void)
{
    Bioga1Part *t = (Bioga1Part *)&D_80162978[D_8015169C];

    bioga1_packet = !t->frame ? bioga1_packets : bioga1_tim;
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void bioga1_begin(int targets, int attacker)
{
    unsigned short *pal;
    int i, j;

    battle_task_start(bioga1_flip_task);
    if (!D_801517BC) {
        pal = bioga1_palette;
        for (i = 0; i < 15; i++) {
            bioga1_palettes[i][0] = 0;
            for (j = 1; j < 16; j++)
                bioga1_palettes[i][j] = j - i >= 2 ? pal[j - i] : pal[1];
        }
        battle_queue_tim(bioga1_tim, 0, 0, 0);
    }
    battle_each_target(targets, attacker, 0, bioga1_target);
    battle_sound(0x20, battle_pan_of_targets(targets), 0x5A);
}
