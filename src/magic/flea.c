/* MAGIC/FLEA.BIN, Fleas: 0x801B0000-0x801B1698, then its texture, models, sprites and tables, and the two packet
 * buffers. On the first target a cloud gathers: 18 sparks fly in from a sphere round it, dust puffs from frame 25, at
 * frame 44 rings, a flash and a puff burst out and 44 more sparks scatter from frame 46. The fog goes red, sounds
 * 0x174 (at the start), 0x175 and 0x176, the hit at frame 58. GCC 2.6.3, ASPSX 2.21, -G0, --expand-div. */

#include "magic.h"

/* The sprite sets battle_draw_sprite_set draws (battle_scene.c's), the grey as bytes. */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned char rgbc[4];
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

/* A ring (a model turning spin a frame), the flash, the dust or the puff (its cel in count, from frame 5, lifted by
 * spin), grown by grow a frame; the cloud at the target, which counts its sparks. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short count;
    short angle, tilt, spin;
    short scale, grow;
} FleaPiece;

/* A spark: flies in to the cloud (shrinking, 7 frames), or out of it (kind 1: fading, 14 frames). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short dx, dy, dz;
    short pad12;
    short lift;
    short size;
    short kind;
} FleaSpark;

#define DRAW ((BattleDraw *)0x1F800000)

MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int rand(void);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void battle_queue_tim(void *tim, short page, short x, short y);
int battle_pan_of(SVECTOR *v);

extern struct {
    unsigned char r, g, b;
} D_800F5B70; /* the fog's colour */
extern struct {
    short v;
} D_800F5B74; /* the fog's level */

extern unsigned char flea_tim[]; /* the texture (a TIM) */
extern unsigned char flea_low_ring_model[]; /* the low ring */
extern unsigned char flea_ring_model[]; /* the high rings */
extern short flea_dust_cels[]; /* the dust's cel by frame */
extern BattleSpriteSet flea_puff; /* the puff */
extern BattleSpriteSet flea_flash; /* the flash */
extern BattleSpriteSet flea_dust; /* the dust */
extern BattleSpriteSet flea_spark; /* a spark */
extern short flea_spark_dir_x[48]; /* the sparks' directions: x */
extern short flea_spark_dir_y[48]; /* and y */
extern unsigned char flea_packets0[0xC000], flea_packets1[0xC000]; /* the packets of the two frames */
extern POLY_FT4 *flea_packet; /* the next free packet */
extern int *flea_flip; /* the flip task's record: ended by a word store */
extern int flea_target_actor; /* the target */

void flea_begin(int targets, int arg);
void flea_cloud_task(void);
void flea_begin_task(void);

/* Picks the frame's packet buffer; ends when it's the last task running. */
void flea_flip_task(void)
{
    flea_packet = (POLY_FT4 *)(!D_800F8368 ? flea_packets0 : flea_packets1);
    if (D_80162080 < 2)
        *flea_flip = -1;
}

void flea_start(int targets, int arg)
{
    flea_begin(targets, arg);
}

void flea_low_ring_task(void)
{
    FleaPiece *t = (FleaPiece *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    int shade;

    rot.vx = 0;
    rot.vy = t->angle + t->tilt;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = flea_low_ring_model;
    DRAW->flags = 8;
    DRAW->uv = 0;
    DRAW->shade = shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    if (t->frame >= 16)
        DRAW->shade = shade - (t->frame - 16) * 16;
    flea_packet = (POLY_FT4 *)battle_draw_part(DRAW, D_801517C0->ot, 12, (unsigned int *)flea_packet);
    if (t->frame >= 24)
        t->state = -1;
    if (D_80062D98)
        return;
    t->scale += t->grow;
    if (t->scale < 0)
        t->scale = 0x7000;
    t->angle += t->spin;
    t->frame++;
}

void flea_ring_task(void)
{
    FleaPiece *t = (FleaPiece *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    int shade;

    rot.vx = 0;
    rot.vy = t->angle;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = flea_ring_model;
    DRAW->flags = 8;
    DRAW->uv = 0;
    DRAW->shade = shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    if (t->frame >= 16)
        DRAW->shade = shade - (t->frame - 16) * 16;
    flea_packet = (POLY_FT4 *)battle_draw_part(DRAW, D_801517C0->ot, 12, (unsigned int *)flea_packet);
    if (t->frame >= 24)
        t->state = -1;
    if (D_80062D98)
        return;
    t->scale += t->grow;
    if (t->scale < 0)
        t->scale = 0x7000;
    t->angle += t->spin;
    t->frame++;
}

/* The second high ring: two frames later. */
void flea_ring2_task(void)
{
    FleaPiece *t = (FleaPiece *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    int shade;

    rot.vx = 0;
    rot.vy = t->angle;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = flea_ring_model;
    DRAW->flags = 8;
    DRAW->uv = 0;
    DRAW->shade = shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    if (t->frame >= 18)
        DRAW->shade = shade - (t->frame - 18) * 16;
    flea_packet = (POLY_FT4 *)battle_draw_part(DRAW, D_801517C0->ot, 12, (unsigned int *)flea_packet);
    if (t->frame >= 26)
        t->state = -1;
    if (D_80062D98)
        return;
    t->scale += t->grow;
    if (t->scale < 0)
        t->scale = 0x7000;
    t->angle += t->spin;
    t->frame++;
}

void flea_puff_task(void)
{
    FleaPiece *t = (FleaPiece *)&D_80162978[D_8015169C];
    SVECTOR unused_rot; /* a ring task's locals, left over */
    MATRIX unused_m;
    VECTOR unused_scale;
    unsigned char grey;

    battle_place_scaled(&t->pos, t->scale, -t->spin);
    grey = 0x80;
    if (t->frame >= 16)
        grey -= (t->frame - 16) * 16;
    flea_puff.rgbc[0] = flea_puff.rgbc[1] = flea_puff.rgbc[2] = grey;
    flea_puff.frame = t->count;
    flea_packet = battle_draw_sprite_set(&flea_puff, D_801517C0->ot, 12, flea_packet);
    if (t->frame >= 24)
        t->state = -1;
    if (D_80062D98)
        return;
    t->scale += t->grow;
    if (t->scale < 0)
        t->scale = 0x7000;
    if (t->frame >= 5)
        t->count++;
    if (t->count >= 16)
        t->count = 15;
    t->frame++;
}

void flea_flash_task(void)
{
    FleaPiece *t = (FleaPiece *)&D_80162978[D_8015169C];
    SVECTOR rot;
    VECTOR scale;
    MATRIX m;
    unsigned char grey;

    rot.vx = 0x400;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    grey = 0x80;
    if (t->frame >= 16)
        grey -= (t->frame - 16) * 16;
    flea_flash.rgbc[0] = flea_flash.rgbc[1] = flea_flash.rgbc[2] = grey;
    flea_flash.frame = 0;
    flea_packet = battle_draw_sprite_set(&flea_flash, D_801517C0->ot, 12, flea_packet);
    if (t->frame >= 24)
        t->state = -1;
    if (D_80062D98)
        return;
    t->scale += t->grow;
    if (t->scale < 0)
        t->scale = 0x7000;
    t->frame++;
}

void flea_dust_task(void)
{
    FleaPiece *t = (FleaPiece *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x1800, 0);
    flea_dust.frame = flea_dust_cels[t->frame];
    flea_packet = battle_draw_sprite_set(&flea_dust, D_801517C0->ot, 12, flea_packet);
    if (t->frame >= 11)
        t->state = -1;
    if (D_80062D98)
        return;
    t->frame++;
}

void flea_spark_task(void)
{
    FleaSpark *t = (FleaSpark *)&D_80162978[D_8015169C];
    SVECTOR unused;
    short scale;
    int v, frames; /* v: the grey, or the frame */

    if (t->kind) {
        frames = 14;
        scale = t->size;
        flea_spark.frame = 7 - (t->frame >> 1);
        v = 0x80;
        if (t->frame >= 8)
            v = 0x80 - (t->frame - 8) * 21;
        flea_spark.rgbc[0] = flea_spark.rgbc[1] = flea_spark.rgbc[2] = v;
    } else {
        frames = 7;
        v = t->frame;
        scale = 0x2000 - (v << 9);
        flea_spark.frame = v;
    }
    battle_place_scaled(&t->pos, scale, t->lift);
    flea_packet = battle_draw_sprite_set(&flea_spark, D_801517C0->ot, 12, flea_packet);
    if (t->frame >= frames)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->dx;
    t->pos.vy += t->dy;
    t->pos.vz += t->dz;
    t->frame++;
}

/* At frame 44 the burst: the flash, two high rings, two low ones and the puff, sized by the cloud. */
void flea_burst_task(void)
{
    FleaPiece *t, *n, *r;

    if (D_80062D98)
        return;
    t = (FleaPiece *)&D_80162978[D_8015169C];
    if (t->frame == 44) {
        n = (FleaPiece *)&D_80162978[battle_task_start(flea_flash_task)];
        n->pos = t->pos;
        n->pos.vy = 0;
        n->scale = 0;
        n->grow = (t->scale << 12) / 6912;
        r = (FleaPiece *)&D_80162978[battle_task_start(flea_ring_task)];
        r->pos = n->pos;
        r->angle = 0;
        r->tilt = 0;
        r->spin = -0x80;
        r->scale = 0;
        r->grow = (t->scale << 12) / 17200;
        r = (FleaPiece *)&D_80162978[battle_task_start(flea_ring2_task)];
        r->pos = n->pos;
        r->angle = 0;
        r->tilt = 0;
        r->spin = -0x40;
        r->scale = 0;
        r->grow = (t->scale << 12) / 23600;
        r = (FleaPiece *)&D_80162978[battle_task_start(flea_low_ring_task)];
        r->pos = n->pos;
        r->pos.vy = -(t->scale >> 1);
        r->angle = 0;
        r->tilt = 0;
        r->spin = -0x80;
        r->scale = 0;
        r->grow = (t->scale << 12) / 18000;
        r = (FleaPiece *)&D_80162978[battle_task_start(flea_low_ring_task)];
        r->pos = n->pos;
        r->pos.vy = -(t->scale >> 1);
        r->angle = 0;
        r->tilt = 0x200;
        r->spin = -0x40;
        r->scale = 0;
        r->grow = (t->scale << 12) / 19200;
        r = (FleaPiece *)&D_80162978[battle_task_start(flea_puff_task)];
        r->pos = n->pos;
        r->pos.vy = -(t->scale >> 1);
        r->count = 0;
        r->spin = t->scale >> 3;
        r->scale = 0;
        r->grow = (t->scale << 12) / 9216;
        t->state = -1;
    }
    t->frame++;
}

/* Registers: the game keeps the cloud in s2 and the second spark loop's index in s1, this C the cloud in s1. */
#ifdef NON_MATCHING
/* The cloud at the target: 70 frames. */
void flea_cloud_task(void)
{
    FleaPiece *t, *d;
    FleaSpark *n;
    SVECTOR rot, v;
    MATRIX m;
    int i, k, spread, half;
    short fade;

    if (D_80062D98)
        return;
    t = (FleaPiece *)&D_80162978[D_8015169C];
    if (t->count < 18) {
        n = (FleaSpark *)&D_80162978[battle_task_start(flea_spark_task)];
        rot.vx = flea_spark_dir_x[t->count];
        rot.vy = flea_spark_dir_y[t->count];
        rot.vz = 0;
        RotMatrix(&rot, &m);
        v.vx = 0x1450;
        v.vy = 0;
        v.vz = 0;
        ApplyMatrixSV(&m, &v, &v);
        v.vx += t->pos.vx;
        v.vy += t->pos.vy;
        v.vz += t->pos.vz;
        n->pos = v;
        n->dx = (t->pos.vx - v.vx) / 8;
        n->dy = (t->pos.vy - v.vy) / 8;
        n->dz = (t->pos.vz - v.vz) / 8;
        n->lift = -(t->scale >> 2);
        n->kind = 0;
        t->count++;
    }
    if (t->frame >= 25 && t->frame < 37) {
        spread = 2600;
        half = 1300;
        for (i = 0; i < 2; i++) {
            d = (FleaPiece *)&D_80162978[battle_task_start(flea_dust_task)];
            d->pos.vx = t->pos.vx + rand() % spread - half;
            d->pos.vy = t->pos.vy + rand() % spread - half;
            d->pos.vz = t->pos.vz + rand() % spread - half;
        }
    }
    if (t->count < 62 && t->frame >= 46) {
        for (i = 0; i < 4; i++) {
            k = t->count - 18;
            n = (FleaSpark *)&D_80162978[battle_task_start(flea_spark_task)];
            rot.vx = flea_spark_dir_x[k];
            rot.vy = flea_spark_dir_y[k];
            rot.vz = 0;
            RotMatrix(&rot, &m);
            v.vx = 0x1450;
            v.vy = 0;
            v.vz = 0;
            ApplyMatrixSV(&m, &v, &v);
            v.vx += t->pos.vx;
            v.vy += t->pos.vy;
            v.vz += t->pos.vz;
            n->pos = t->pos;
            n->dx = (v.vx - t->pos.vx) / 21;
            n->dy = (v.vy - t->pos.vy) / 21;
            n->dz = (v.vz - t->pos.vz) / 21;
            n->lift = 0;
            n->kind = 1;
            n->size = rand() % 7168 + 0x400;
            t->count++;
        }
    }
    if (t->frame == 24)
        battle_sound(0x20, battle_pan_of(&t->pos), 0x175);
    else if (t->frame == 45)
        battle_sound(0x20, battle_pan_of(&t->pos), 0x176);
    if (t->frame < 10) {
        D_800F5B70.r = 0x20;
        D_800F5B70.g = D_800F5B70.b = 0;
        fade = t->frame * 358;
    } else {
        fade = 0xE00;
        if (t->frame >= 64) {
            fade = 0xE00 - (t->frame - 64) * 597;
            if (fade < 0)
                fade = 0;
        }
    }
    if (t->frame == 58)
        battle_queue_target_hit(flea_target_actor);
    if (t->frame >= 70) {
        fade = 0;
        D_800F5B70.r = 0;
        t->state = -1;
    }
    D_800F5B74.v = fade;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/flea/nonmatchings/flea", flea_cloud_task);
#endif

/* Scheduling: the game loads the task array's address before shifting the new slot's index, this C after. */
#ifdef NON_MATCHING
/* Starts the cloud at the target's hit bone, lifted by its size, and the burst. */
void flea_begin_task(void)
{
    FleaPiece *t, *n;

    D_80162978[D_8015169C].t.state = -1;
    t = (FleaPiece *)&D_80162978[battle_task_start(flea_cloud_task)];
    battle_bone_position(flea_target_actor, D_801518E4[flea_target_actor].bone[0], &t->pos);
    t->count = 0;
    t->scale = D_801518E4[flea_target_actor].size + 0x200;
    if (t->scale > 0x76C)
        t->scale = 0x76C;
    t->pos.vy = -t->scale;
    n = (FleaPiece *)&D_80162978[battle_task_start(flea_burst_task)];
    n->pos = t->pos;
    n->scale = t->scale << 1;
}
#else
INCLUDE_ASM("asm/magic/flea/nonmatchings/flea", flea_begin_task);
#endif

void flea_begin(int targets, int arg)
{
    int i, n;

    flea_flip = (int *)&D_80162978[battle_task_start(flea_flip_task)];
    battle_queue_tim(flea_tim, 0, 0, 0);
    for (i = 0, n = 0; i < 10; i++)
        if (targets >> i & 1 && ++n == 1)
            flea_target_actor = i;
    battle_task_start(flea_begin_task);
    battle_sound(0x20, battle_pan_of_targets(targets), 0x174);
}
