/* MAGIC/BRAND.BIN: a zero matrix (0x801B0000), the code to 0x801B0CD0, then its texture, sprites and models to
 * 0x801B6DFC. On each target three flashes on the ground, then sparks rising, a ring that widens and a column of
 * rings, then the hit; sounds 0x13A and 0x174 at the targets' middle. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's: a flipbook of sprites, battle_draw_sprite_set draws its frame. Here the colour is also set a
 * byte at a time. */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    union {
        unsigned int word;
        struct {
            unsigned char r, g, b, code;
        } c;
    } rgbc;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

int rsin(int a);
int rcos(int a);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
MATRIX *battle_place_under_camera(SVECTOR *pos, int dist, MATRIX *m);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
int battle_pan_of(SVECTOR *v);
void battle_fade_in(int n);
void battle_fade_out(int n);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);

/* The scratchpad's matrix. */
#define SCRATCH_MATRIX ((MATRIX *)0x1F800000)

/* Every task here: a target's (state holds the target), a flash (state its sprite, dir its turn), a spark (state
 * its sprite, dir.vy its rise), a ring of the column (scale), the ring and the sound at the targets' middle. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR dir;
    short dist; /* toward the camera */
    short scale;
} BrandTask;

extern unsigned char brand_texture[]; /* the sprites' texture */
extern unsigned char brand_spark_sprites_a[], brand_spark_sprites_b[]; /* the sparks' two flipbooks */
extern unsigned char brand_spark_frames; /* the first's frames */
extern unsigned char brand_sections[]; /* the models' sections, handed back to BATTLE.X */
extern BattleSpriteSet brand_flash_sprites; /* the flash */
extern VECTOR brand_flash_scale; /* the flash's scale, 3 */
extern BattleSpriteSet brand_spark_set; /* a spark */
extern BattleDraw brand_column_ring_draw; /* a ring of the column */
extern BattleDraw brand_ring_draw; /* the ring */
extern MATRIX brand_ring_matrix; /* the ring's */
extern unsigned char brand_packets[2][0x10000]; /* the packets of this frame and the last */
extern void *brand_packet; /* the next free packet */

void brand_begin(int targets, int attacker);

void *brand_start(int targets, int attacker)
{
    brand_begin(targets, attacker);
    return brand_sections;
}

void brand_flash_task(void)
{
    BrandTask *t = (BrandTask *)&D_80162978[D_8015169C];
    MATRIX *m = SCRATCH_MATRIX;
    int f = t->frame;

    if (f < 5) {
        brand_flash_sprites.rgbc.word = 0x2E808080;
    } else if ((f -= 5) < 5) {
        brand_flash_sprites.rgbc.c.code = 0x2E;
        brand_flash_sprites.rgbc.c.r = brand_flash_sprites.rgbc.c.g = brand_flash_sprites.rgbc.c.b = -(f * 128) / 5 + 128;
    } else {
        t->state = -1;
        return;
    }
    RotMatrixYXZ(&t->dir, m);
    ScaleMatrix(m, &brand_flash_scale);
    battle_place_under_camera(&t->pos, t->dist, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    brand_flash_sprites.frame = t->state;
    brand_packet = battle_draw_sprite_set(&brand_flash_sprites, D_801517C0->ot, 12, brand_packet);
    if (!D_80062D98)
        t->frame++;
}

void brand_spark_task(void)
{
    BrandTask *t = (BrandTask *)&D_80162978[D_8015169C];

    brand_spark_set.data = !t->state ? brand_spark_sprites_a : brand_spark_sprites_b;
    brand_spark_set.frame = t->frame;
    battle_place_scaled(&t->pos, 0x1800, t->dist);
    brand_packet = battle_draw_sprite_set(&brand_spark_set, D_801517C0->ot, 12, brand_packet);
    if (D_80062D98)
        return;
    t->pos.vy += t->dir.vy;
    if (++t->frame >= brand_spark_frames)
        t->state = -1;
}

void brand_column_ring_task(void)
{
    MATRIX m = {0};
    BrandTask *t = (BrandTask *)&D_80162978[D_8015169C];

    brand_column_ring_draw.shade = t->frame * 512;
    m.m[0][0] = m.m[1][1] = m.m[2][2] = t->scale;
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, SCRATCH_MATRIX);
    SetRotMatrix(SCRATCH_MATRIX);
    SetTransMatrix(SCRATCH_MATRIX);
    SetFarColor(0, 0, 0);
    brand_packet = battle_draw_part(&brand_column_ring_draw, D_801517C0->ot, 12, brand_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= 8)
        t->state = -1;
}

void brand_column_task(void)
{
    BrandTask *t = (BrandTask *)&D_80162978[D_8015169C];
    BrandTask *r;
    int i, a;

    if (D_80062D98)
        return;
    for (i = 0; i < 2; i++) {
        r = (BrandTask *)&D_80162978[battle_task_start(brand_column_ring_task)];
        a = ((t->frame * 2 + i) << 11) / 30;
        r->pos.vx = t->pos.vx;
        r->pos.vy = -((0x1000 - rcos(a)) * 500 >> 12);
        r->pos.vz = t->pos.vz;
        r->scale = (unsigned)(rsin(a) * 3) >> 4;
    }
    if (++t->frame >= 15)
        t->state = -1;
}

void brand_ring_task(void)
{
    BrandTask *t = (BrandTask *)&D_80162978[D_8015169C];
    MATRIX *m = SCRATCH_MATRIX;
    int f = t->frame;

    if (f < 5) {
        brand_ring_draw.shade = 0;
    } else if ((f -= 5) < 10) {
        brand_ring_draw.shade = (f << 12) / 10;
    } else {
        t->state = -1;
        return;
    }
    brand_ring_matrix.m[0][0] = brand_ring_matrix.m[1][1] = brand_ring_matrix.m[2][2] = (t->frame << 12) / 15;
    brand_ring_matrix.t[0] = t->pos.vx;
    brand_ring_matrix.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &brand_ring_matrix, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    SetFarColor(0, 0, 0);
    brand_packet = battle_draw_part(&brand_ring_draw, D_801517C0->ot, 12, brand_packet);
    if (!D_80062D98)
        t->frame++;
}

void brand_target_task(void)
{
    BrandTask *t = (BrandTask *)&D_80162978[D_8015169C];
    BrandTask *s;
    int i, a;

    if (D_80062D98)
        return;
    if (t->frame == 0x37) {
        s = (BrandTask *)&D_80162978[battle_task_start(brand_flash_task)];
        s->state = 0;
        s->pos.vx = t->pos.vx;
        s->pos.vy = 0;
        s->pos.vz = t->pos.vz;
        s->dir.vx = 0;
        s->dir.vy = 0;
        s->dir.vz = -0x100;
        s->dist = t->dist;
        battle_fade_in(1);
    }
    if (t->frame == 0x38)
        battle_fade_out(1);
    if (t->frame == 0x39) {
        s = (BrandTask *)&D_80162978[battle_task_start(brand_flash_task)];
        s->state = 0;
        s->pos.vx = t->pos.vx;
        s->pos.vy = 0;
        s->pos.vz = t->pos.vz;
        s->dir.vx = 0;
        s->dir.vy = 0;
        s->dir.vz = 0x100;
        s->dist = t->dist;
        battle_fade_in(1);
    }
    if (t->frame == 0x3A)
        battle_fade_out(1);
    if (t->frame == 0x3B) {
        s = (BrandTask *)&D_80162978[battle_task_start(brand_flash_task)];
        s->state = 1;
        s->pos.vx = t->pos.vx;
        s->pos.vy = 0;
        s->pos.vz = t->pos.vz;
        s->dir.vx = 0;
        s->dir.vy = 0;
        s->dir.vz = 0;
        s->dist = t->dist;
        battle_fade_in(1);
    }
    if (t->frame == 0x3C)
        battle_fade_out(1);
    if (t->frame >= 0x41 && t->frame < 0x46) {
        for (i = 0; i < 3; i++) {
            s = (BrandTask *)&D_80162978[battle_task_start(brand_spark_task)];
            s->state = rand() & 1;
            a = rand() & 0xFFF;
            s->pos.vx = t->pos.vx + (rsin(a) * 400 >> 12);
            s->pos.vy = -(rand() % 1000);
            s->pos.vz = t->pos.vz + (rcos(a) * 400 >> 12);
            s->dir.vy = -(rand() % 50 + 50);
            s->dist = 0;
        }
    }
    if (t->frame == 0x4B) {
        s = (BrandTask *)&D_80162978[battle_task_start(brand_column_task)];
        s->pos = t->pos;
    }
    if (t->frame == 0x4B) {
        s = (BrandTask *)&D_80162978[battle_task_start(brand_ring_task)];
        s->pos.vx = t->pos.vx;
        s->pos.vz = t->pos.vz;
    }
    if (t->frame == 0x55) {
        battle_queue_target_hit(t->state);
        if (t->frame == 0x55)
            t->state = -1;
    }
    t->frame++;
}

void brand_target(int target, int attacker)
{
    BrandTask *t = (BrandTask *)&D_80162978[battle_task_start(brand_target_task)];

    t->state = target;
    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
    t->dist = -D_801518E4[target].size;
}

void brand_sound_task(void)
{
    BrandTask *t = (BrandTask *)&D_80162978[D_8015169C];

    if (D_80062D98)
        return;
    if (t->frame == 0x37) {
        battle_sound(0x20, battle_pan_of(&t->pos), 0x13A);
    } else if (t->frame == 0x4B) {
        battle_sound(0x20, battle_pan_of(&t->pos), 0x174);
        t->state = -1;
    }
    t->frame++;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void brand_flip_task(void)
{
    BrandTask *t = (BrandTask *)&D_80162978[D_8015169C];

    brand_packet = brand_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void brand_begin(int targets, int attacker)
{
    battle_queue_tim(brand_texture, 0, 0, 0);
    battle_task_start(brand_flip_task);
    battle_each_target(targets, attacker, 0, brand_target);
    battle_targets_middle(targets, &((BrandTask *)&D_80162978[battle_task_start(brand_sound_task)])->pos);
}
