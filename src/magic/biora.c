/* MAGIC/BIORA.BIN, Bio2: 0x801B0000-0x801B0C00, then its TIM, four blob models (each with a copy of its vertices),
 * two flipbooks and their sets to 0x801CCC78. At each target (4 frames apart) four blobs swell and wobble over the
 * first 8 frames, splashes pop around it for 20, and bubbles rise from the floor; the hit lands at frame 20. Sound
 * 0x5A. GCC 2.6.3, ASPSX 2.21, -G0. */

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
} BioraSprites;

/* A target's task, a bubble or a splash. */
typedef struct {
    short state;
    short frame;
    short target;
    short arg;
    SVECTOR pos;
    short scale;
    short rise; /* a bubble's, a frame */
} BioraPart;

/* A blob: +0 is which of the four, then -1 once it ends. */
typedef struct {
    short which;
    short frame;
    short pad4[2];
    SVECTOR pos;
} BioraBlob;

void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
MATRIX *battle_place_under_camera(SVECTOR *pos, int dist, MATRIX *m);
void *battle_draw_sprite_set(BioraSprites *set, unsigned int *ot, int shift, void *p);
int rsin(int a);
int rcos(int a);

extern unsigned char biora_tim[]; /* the TIM */
extern BattleDraw biora_blob_draw; /* a blob */
extern int *biora_blob_models[4]; /* the blobs' models: a size in bytes, then the vertices */
extern int *biora_blob_verts[4]; /* their vertices as made */
extern MATRIX biora_blob_matrix; /* a blob's, its x and y scales wobbling */
extern BioraSprites biora_splash_sprites; /* the splash */
extern BioraSprites biora_bubble_sprites; /* the bubble */
extern unsigned char biora_packets[2][0x10000]; /* past the file: the packets of this frame and the last */
extern void *biora_packet; /* the next free packet */

void biora_begin(int targets, int attacker);

void biora_start(int targets, int attacker)
{
    biora_begin(targets, attacker);
}

/* A blob: grows over 5 frames, holds 20, shrinks over 5, wobbling all the while, its vertices swaying in x. */
void biora_blob_task(void)
{
    BioraBlob *t = (BioraBlob *)&D_80162978[D_8015169C];
    SVECTOR *v, *from;
    int i, n, f;

    biora_blob_matrix.m[0][0] = (rsin((t->frame + t->which * 3) * 273) * 80 >> 12) + 0x1000;
    biora_blob_matrix.m[1][1] = (rsin((t->frame + t->which * 3) * 409) * 80 >> 12) + 0x1000;
    f = t->frame;
    if (f < 5) {
        biora_blob_matrix.m[0][0] = biora_blob_matrix.m[0][0] * t->frame / 5;
        biora_blob_matrix.m[1][1] = biora_blob_matrix.m[1][1] * t->frame / 5;
    } else if ((f -= 5) < 20) {
    } else if ((f -= 20) < 5) {
        biora_blob_matrix.m[0][0] = biora_blob_matrix.m[0][0] * (5 - f) / 5;
        biora_blob_matrix.m[1][1] = biora_blob_matrix.m[1][1] * (5 - f) / 5;
    } else {
        t->which = -1;
        return;
    }
    v = (SVECTOR *)(biora_blob_models[t->which] + 1);
    from = (SVECTOR *)(biora_blob_verts[t->which] + 1);
    n = *biora_blob_models[t->which] / 8;
    for (i = 0; i < n; i++) {
        v[i].vx = from[i].vx + (rsin(i * 500 + t->frame * 300) * 50 >> 12);
        v[i].vy = from[i].vy + (rcos(0) * 0 >> 12); /* a sway in y too, of nothing */
    }
    battle_place_under_camera(&t->pos, 0, &biora_blob_matrix);
    SetRotMatrix(&biora_blob_matrix);
    SetTransMatrix(&biora_blob_matrix);
    biora_blob_draw.model = biora_blob_models[t->which];
    biora_packet = battle_draw_part(&biora_blob_draw, D_801517C0->ot, 12, biora_packet);
    if (D_80062D98)
        return;
    t->frame++;
}

/* A splash: its flipbook's 6 frames. */
void biora_splash_task(void)
{
    BioraPart *t = (BioraPart *)&D_80162978[D_8015169C];

    biora_splash_sprites.frame = t->frame;
    battle_place_scaled(&t->pos, t->scale, 0);
    biora_packet = battle_draw_sprite_set(&biora_splash_sprites, D_801517C0->ot, 12, biora_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= 6)
        t->state = -1;
}

/* A bubble: rises for 20 frames, through 7 frames of its flipbook over and over, fading over the last 10. */
void biora_bubble_task(void)
{
    BioraPart *t = (BioraPart *)&D_80162978[D_8015169C];
    int f = t->frame;

    if (f < 10) {
        biora_bubble_sprites.col.rgbc = 0x2C808080;
    } else if ((f -= 10) < 10) {
        biora_bubble_sprites.col.c.code = 0x2E;
        biora_bubble_sprites.col.c.r = biora_bubble_sprites.col.c.g = biora_bubble_sprites.col.c.b = -(f << 7) / 10 + 0x80;
    } else {
        t->state = -1;
        return;
    }
    biora_bubble_sprites.frame = t->frame % 7;
    battle_place_scaled(&t->pos, t->scale, 0);
    biora_packet = battle_draw_sprite_set(&biora_bubble_sprites, D_801517C0->ot, 12, biora_packet);
    if (!D_80062D98) {
        t->frame++;
        t->pos.vy -= t->rise;
    }
}

/* For 20 frames a bubble every 4th near the target. */
void biora_bubbles_task(void)
{
    BioraPart *t = (BioraPart *)&D_80162978[D_8015169C];
    BioraPart *p;

    if (D_80062D98)
        return;
    if (!(t->frame & 3)) {
        p = (BioraPart *)&D_80162978[battle_task_start(biora_bubble_task)];
        p->pos.vx = t->pos.vx + rand() % 2000 - 1000;
        p->pos.vy = 0;
        p->pos.vz = t->pos.vz + rand() % 2000 - 1000;
        p->scale = rand() % 1280 + 0x1000;
        p->rise = rand() % 50 + 50;
    }
    if (++t->frame >= 20)
        t->state = -1;
}

/* The blobs every 2nd frame of the first 8, a splash every 2nd of 20, the bubbles' task; then the hit. */
void biora_target_task(void)
{
    BioraPart *t = (BioraPart *)&D_80162978[D_8015169C];
    BioraPart *p;
    SVECTOR unused; /* declared and never used: the game's frame has room for it */

    if (D_80062D98)
        return;
    if ((unsigned short)t->frame < 8 && !(t->frame & 1)) {
        p = (BioraPart *)&D_80162978[battle_task_start(biora_blob_task)];
        p->state = t->frame / 2;
        p->pos.vx = t->pos.vx + rand() % 1600 - 800;
        p->pos.vy = t->pos.vy + rand() % 1600 - 800;
        p->pos.vz = t->pos.vz + rand() % 1600 - 800;
    }
    if ((unsigned short)t->frame < 20 && !(t->frame & 1)) {
        p = (BioraPart *)&D_80162978[battle_task_start(biora_splash_task)];
        p->pos.vx = t->pos.vx + rand() % 1200 - 600;
        p->pos.vy = t->pos.vy + rand() % 1200 - 600;
        p->pos.vz = t->pos.vz + rand() % 1200 - 600;
        p->scale = rand() % 4096 + 0x1000;
    }
    if (!t->frame)
        ((BioraPart *)&D_80162978[battle_task_start(biora_bubbles_task)])->pos = t->pos;
    if (t->frame == 20) {
        battle_queue_target_hit(t->target);
        if (t->frame == 20)
            t->state = -1;
    }
    t->frame++;
}

void biora_target(int target, int arg)
{
    BioraPart *t = (BioraPart *)&D_80162978[battle_task_start(biora_target_task)];

    t->target = target;
    t->arg = arg;
    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
    battle_sound(0x20, 0x40, 0x5A);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void biora_flip_task(void)
{
    BioraPart *t = (BioraPart *)&D_80162978[D_8015169C];

    biora_packet = biora_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void biora_begin(int targets, int attacker)
{
    battle_queue_tim(biora_tim, 0, 0, 0);
    battle_task_start(biora_flip_task);
    battle_each_target(targets, attacker, 4, biora_target);
}
