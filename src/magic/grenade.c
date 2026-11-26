/* MAGIC/GRENADE.BIN, Grenade: 0x801B0000-0x801B0FDC, then its texture, models and sprites to 0x801D4EA8. At the targets'
 * middle: a white flash (sound 0xFA) on frame 40, then on frame 43 the blast, a ball growing and turning, a
 * shock wave, 7 flaming pieces flung up and 4 puffs of smoke a frame for 15 frames; every target is hit on frame 65.
 * GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's: a flipbook of sprites, battle_draw_sprite_set draws its frame. */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned char r, g, b, code;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

/* Every task of the file: the timeline (pos the targets' middle), the ball (v its turn), the blast's flash and shock
 * wave, a piece (v its speed, turning by spin, state its sprite) and a puff (v its way out, scaled by the ball's
 * growth). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v;
    unsigned char rot[4];
    unsigned char spin[4];
    short scale;
} GrenadeTask;

int rand(void);
int rsin(int a);
int rcos(int a);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
int battle_pan_of(SVECTOR *v);
void battle_fade_in(int n);
void battle_fade_out(int n);

extern unsigned char grenade_sections[];          /* the models' sections, handed back to BATTLE.X */
extern unsigned char grenade_texture[];          /* the texture */
extern unsigned char grenade_puff_sprites[];          /* the puff's sprites: their count at +4 */
extern BattleDraw grenade_ball_inner, grenade_ball_middle;   /* the ball's two layers */
extern BattleDraw grenade_ball_outer;               /* the ball's outer layer */
extern VECTOR grenade_outer_scale;                   /* the outer layer's scale on the ball's */
extern BattleDraw grenade_wave;               /* the shock wave */
extern MATRIX grenade_wave_matrix;                   /* its matrix */
extern BattleSpriteSet grenade_piece;          /* a piece */
extern BattleSpriteSet grenade_puff;          /* a puff */
extern BattleDraw grenade_flash;               /* the flash */
extern MATRIX grenade_flash_matrix;                   /* its matrix */
extern int grenade_targets;                      /* the targets */
extern unsigned char grenade_packets[2][0x8000]; /* the packets of this frame and the last */
extern POLY_FT4 *grenade_packet;                /* the next free packet */
extern int grenade_ball_scale;                      /* the ball's scale */

void grenade_begin(int targets, int attacker);

void *grenade_start(int targets, int attacker)
{
    grenade_begin(targets, attacker);
    return grenade_sections;
}

/* The ball: grows for 20 frames, turning, and darkens over the last 10. */
void grenade_ball_task(void)
{
    GrenadeTask *t = (GrenadeTask *)&D_80162978[D_8015169C];
    MATRIX *m = (MATRIX *)0x1F800000; /* the scratchpad */
    VECTOR *scale = (VECTOR *)0x1F800020;
    int f = t->frame;

    if (f < 10) {
        grenade_ball_inner.shade = grenade_ball_middle.shade = grenade_ball_outer.shade = 0;
    } else if ((f -= 10) < 10) {
        grenade_ball_inner.shade = grenade_ball_middle.shade = grenade_ball_outer.shade = (f << 12) / 10;
    } else {
        t->state = -1;
        return;
    }
    RotMatrix(&t->v, m);
    m->t[0] = t->pos.vx;
    m->t[1] = t->pos.vy;
    m->t[2] = t->pos.vz;
    grenade_ball_scale = scale->vx = scale->vy = scale->vz = (t->frame << 9) / 20;
    ScaleMatrix(m, scale);
    CompMatrix(&D_800FA63C.m, m, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    SetFarColor(0, 0, 0);
    grenade_packet = (POLY_FT4 *)battle_draw_part(&grenade_ball_inner, D_801517C0->ot, 12, (unsigned int *)grenade_packet);
    grenade_packet = (POLY_FT4 *)battle_draw_part(&grenade_ball_middle, D_801517C0->ot, 12, (unsigned int *)grenade_packet);
    ScaleMatrix(m, &grenade_outer_scale);
    SetRotMatrix(m);
    grenade_packet = (POLY_FT4 *)battle_draw_part(&grenade_ball_outer, D_801517C0->ot, 12, (unsigned int *)grenade_packet);
    if (!D_80062D98) {
        t->frame++;
        t->v.vy -= 0x40;
    }
}

/* The shock wave: grows for 20 frames, fading over the last 10. */
void grenade_wave_task(void)
{
    GrenadeTask *t = (GrenadeTask *)&D_80162978[D_8015169C];
    MATRIX *m = (MATRIX *)0x1F800000;
    int f = t->frame;

    if (f < 10) {
        grenade_wave.shade = 0x800;
    } else if ((f -= 10) < 10) {
        grenade_wave.shade = (f << 11) / 10 + 0x800;
    } else {
        t->state = -1;
        return;
    }
    grenade_wave_matrix.m[0][0] = grenade_wave_matrix.m[1][1] = grenade_wave_matrix.m[2][2] = (t->frame << 10) / 20;
    grenade_wave_matrix.t[0] = t->pos.vx;
    grenade_wave_matrix.t[1] = t->pos.vy;
    grenade_wave_matrix.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &grenade_wave_matrix, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    grenade_packet = (POLY_FT4 *)battle_draw_part(&grenade_wave, D_801517C0->ot, 12, (unsigned int *)grenade_packet);
    if (!D_80062D98)
        t->frame++;
}

/* A flaming piece: flies, slowing and falling, turning; fades out after 10 frames. */
void grenade_piece_task(void)
{
    GrenadeTask *t = (GrenadeTask *)&D_80162978[D_8015169C];
    SVECTOR *rot = (SVECTOR *)0x1F800000;
    MATRIX *m = (MATRIX *)0x1F800008;
    VECTOR *scale = (VECTOR *)0x1F800028;
    int f = t->frame;

    if (f < 10) {
        *(unsigned int *)&grenade_piece.r = 0x2C808080;
    } else if ((f -= 10) < 5) {
        grenade_piece.code = 0x2E;
        grenade_piece.r = grenade_piece.g = grenade_piece.b = -(f << 7) / 5 + 0x80;
    } else {
        t->state = -1;
        return;
    }
    rot->vx = t->rot[0] << 4;
    rot->vy = t->rot[1] << 4;
    rot->vz = t->rot[2] << 4;
    RotMatrixYXZ(rot, m);
    m->t[0] = t->pos.vx;
    m->t[1] = t->pos.vy;
    m->t[2] = t->pos.vz;
    scale->vx = scale->vy = scale->vz = t->scale;
    ScaleMatrix(m, scale);
    CompMatrix(&D_800FA63C.m, m, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    grenade_piece.frame = t->state;
    grenade_packet = battle_draw_sprite_set(&grenade_piece, D_801517C0->ot, 12, grenade_packet);
    if (!D_80062D98) {
        t->frame++;
        t->pos.vx += t->v.vx;
        t->pos.vy += t->v.vy;
        t->pos.vz += t->v.vz;
        t->v.vx = t->v.vx * 15 >> 4;
        t->v.vy = (t->v.vy * 15 >> 4) + 50;
        t->v.vz = t->v.vz * 15 >> 4;
        t->rot[0] += t->spin[0];
        t->rot[1] += t->spin[1];
        t->rot[2] += t->spin[2];
    }
}

/* Flings 7 pieces a frame for 6 frames, up and out at random. */
void grenade_pieces_task(void)
{
    GrenadeTask *t = (GrenadeTask *)&D_80162978[D_8015169C];
    GrenadeTask *s;
    SVECTOR *v;
    MATRIX *m;
    int i;

    if (D_80062D98)
        return;
    v = (SVECTOR *)0x1F800000;
    m = (MATRIX *)0x1F800008;
    for (i = 0; i < 7; i++) {
        s = (GrenadeTask *)&D_80162978[battle_task_start(grenade_piece_task)];
        s->pos = t->pos;
        v->vx = 0;
        v->vy = rand() & 0xFFF;
        v->vz = rand() % 0x600 - 0x300;
        RotMatrixYXZ(v, m);
        v->vx = 0;
        v->vy = -(rand() % 500 + 500);
        v->vz = 0;
        ApplyMatrixSV(m, v, &s->v);
        s->rot[0] = s->rot[1] = s->rot[2] = 0;
        s->spin[0] = rand() - 0x80;
        s->spin[1] = rand() - 0x80;
        s->spin[2] = rand() - 0x80;
        s->scale = rand() % 0x1000 + 0x1000;
        s->state = rand() % 3;
    }
    if (++t->frame >= 6)
        t->state = -1;
}

/* A puff of smoke, carried out as the ball grows. */
void grenade_puff_task(void)
{
    GrenadeTask *t = (GrenadeTask *)&D_80162978[D_8015169C];
    SVECTOR *pos = (SVECTOR *)0x1F800000;

    pos->vx = t->pos.vx + (t->v.vx * grenade_ball_scale >> 12);
    pos->vy = t->pos.vy;
    pos->vz = t->pos.vz + (t->v.vz * grenade_ball_scale >> 12);
    battle_place_scaled(pos, t->scale, 0);
    grenade_puff.frame = t->frame;
    grenade_packet = battle_draw_sprite_set(&grenade_puff, D_801517C0->ot, 12, grenade_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= grenade_puff_sprites[4])
        t->state = -1;
}

/* Starts 4 puffs a frame for 15 frames, each its own way round. */
void grenade_puffs_task(void)
{
    GrenadeTask *t = (GrenadeTask *)&D_80162978[D_8015169C];
    GrenadeTask *s;
    int i, a;

    if (D_80062D98)
        return;
    for (i = 0; i < 4; i++) {
        s = (GrenadeTask *)&D_80162978[battle_task_start(grenade_puff_task)];
        s->pos = t->pos;
        a = rand() & 0xFFF;
        s->v.vx = (unsigned)(rsin(a) * 1125) >> 8;
        s->v.vy = 0;
        s->v.vz = (unsigned)(rcos(a) * 1125) >> 8;
        s->scale = rand() % 0x800 + 0x1000;
    }
    if (++t->frame >= 15)
        t->state = -1;
}

/* The flash: grows and fades over 10 frames. */
void grenade_flash_task(void)
{
    GrenadeTask *t = (GrenadeTask *)&D_80162978[D_8015169C];

    grenade_flash.shade = (t->frame << 12) / 10;
    grenade_flash_matrix.m[0][0] = grenade_flash_matrix.m[1][1] = grenade_flash_matrix.m[2][2] = (t->frame << 13) / 10;
    grenade_flash_matrix.t[0] = t->pos.vx;
    grenade_flash_matrix.t[1] = t->pos.vy;
    grenade_flash_matrix.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &grenade_flash_matrix, (MATRIX *)0x1F800000);
    SetRotMatrix((MATRIX *)0x1F800000);
    SetTransMatrix((MATRIX *)0x1F800000);
    SetFarColor(0, 0, 0);
    grenade_packet = (POLY_FT4 *)battle_draw_part(&grenade_flash, D_801517C0->ot, 12, (unsigned int *)grenade_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= 10)
        t->state = -1;
}

/* The timeline: the flash on frame 40, the blast on 43, the hits on 65. */
void grenade_timeline_task(void)
{
    GrenadeTask *t = (GrenadeTask *)&D_80162978[D_8015169C];
    GrenadeTask *s;
    int i;

    if (D_80062D98)
        return;
    if (t->frame == 40) {
        battle_fade_in(1);
        battle_sound(0x20, battle_pan_of(&t->pos), 0xFA);
    }
    if (t->frame == 41)
        battle_fade_out(3);
    if (t->frame == 40) {
        s = (GrenadeTask *)&D_80162978[battle_task_start(grenade_flash_task)];
        s->pos = t->pos;
    }
    if (t->frame == 43) {
        s = (GrenadeTask *)&D_80162978[battle_task_start(grenade_ball_task)];
        s->pos = t->pos;
        s->v.vx = 0;
        s->v.vy = 0;
        s->v.vz = 0;
    }
    if (t->frame == 43) {
        s = (GrenadeTask *)&D_80162978[battle_task_start(grenade_wave_task)];
        s->pos = t->pos;
    }
    if (t->frame == 43) {
        s = (GrenadeTask *)&D_80162978[battle_task_start(grenade_pieces_task)];
        s->pos = t->pos;
    }
    if (t->frame == 43) {
        s = (GrenadeTask *)&D_80162978[battle_task_start(grenade_puffs_task)];
        s->pos = t->pos;
    }
    if (t->frame == 65) {
        for (i = 0; i < 10; i++) {
            if (grenade_targets >> i & 1) {
                battle_queue_target_hit(i);
                D_80151200[i].step_mode = 3;
            }
        }
        if (t->frame == 65)
            t->state = -1;
    }
    t->frame++;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void grenade_flip_task(void)
{
    GrenadeTask *t = (GrenadeTask *)&D_80162978[D_8015169C];

    grenade_packet = (POLY_FT4 *)grenade_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void grenade_begin(int targets, int attacker)
{
    GrenadeTask *t;

    battle_queue_tim(grenade_texture, 0, 0, 0);
    battle_task_start(grenade_flip_task);
    t = (GrenadeTask *)&D_80162978[battle_task_start(grenade_timeline_task)];
    grenade_targets = targets;
    battle_targets_middle(targets, &t->pos);
}
