/* MAGIC/SFLEA.BIN: 0x801B0000-0x801B1E10, then its texture, models, sprites and tables, and the two packet buffers.
 * FLEA.BIN's cloud, bigger and in white: on the first target a cloud gathers, 18 sparks flying in, dust puffs from
 * frame 25; at 44 a flash quad and a puff burst out (FLEA.BIN's rings are left in, unused) and from 46 sparks scatter,
 * 44 along the table and 44 at random. Meanwhile the scene task dims every actor's fog and the screen to black behind a fogged backdrop, keeping
 * the actors' looks to put back at frame 93. Sounds 0x174 (at the start), 0x175, 0x176; at 65 a hit request (6 for a
 * target with its hit flag, else 9). GCC 2.6.3, ASPSX 2.21, -G0, --expand-div. */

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
} SfleaPiece;

/* A spark: flies in to the cloud (shrinking, 7 frames), or out of it (kind 1: fading, 14 frames). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short dx, dy, dz;
    short pad12;
    short lift;
    short size;
    short kind;
} SfleaSpark;

/* libgte's colour vector. */
typedef struct {
    unsigned char r, g, b, cd;
} CVECTOR;

/* An actor's look while the scene is dimmed: kept to put back. */
typedef struct {
    short fog, rock;
    unsigned char far[3];
    unsigned char pad7;
} SfleaKept;

#define DRAW ((BattleDraw *)0x1F800000)

MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
long RotAverage4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                 long *p, long *flag);
void DpqColor(CVECTOR *v0, long p, CVECTOR *v1);
int rand(void);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void battle_queue_tim(void *tim, short page, short x, short y);
int battle_pan_of(SVECTOR *v);
BattleHitRequest *battle_new_hit_request(int kind);

extern struct {
    unsigned char r, g, b;
} D_800F5B70; /* the fog's colour */
extern struct {
    short v;
} D_800F5B74; /* the fog's level */
extern unsigned char D_800F8380; /* 7: the scene fades */
extern short D_800F836C; /* actors with a hit flag bit, a bit each */

extern unsigned char sflea_tim[]; /* the texture (a TIM) */
extern unsigned char sflea_low_ring_model[]; /* the low ring */
extern unsigned char sflea_ring_model[]; /* the high rings */
extern short sflea_dust_cels[]; /* the dust's cel by frame */
extern BattleSpriteSet sflea_puff; /* the puff */
extern BattleSpriteSet sflea_flash; /* the flash */
extern BattleSpriteSet sflea_dust; /* the dust */
extern BattleSpriteSet sflea_spark; /* a spark */
extern short sflea_spark_dir_x[48]; /* the sparks' directions: x */
extern short sflea_spark_dir_y[48]; /* and y */
extern unsigned char sflea_packets0[0xC000], sflea_packets1[0xC000]; /* the packets of the two frames */
extern POLY_FT4 *sflea_packet; /* the next free packet */
extern int *sflea_flip; /* the flip task's record: ended by a word store */
extern int sflea_target_actor; /* the target */
extern struct {
    unsigned char r, g, b; /* the far colour while dimmed */
    unsigned char on; /* set while the backdrop is drawn */
} sflea_dim;
extern short sflea_backdrop_fog; /* the backdrop's fog */
extern SfleaKept sflea_kept[10]; /* by actor */

void sflea_begin(int targets, int arg);
void sflea_cloud_task(void);
void sflea_begin_task(void);
void sflea_scene_task(void);

/* Picks the frame's packet buffer; ends when it's the last task running. */
void sflea_flip_task(void)
{
    sflea_packet = (POLY_FT4 *)(!D_800F8368 ? sflea_packets0 : sflea_packets1);
    if (D_80162080 < 2)
        *sflea_flip = -1;
}

void sflea_start(int targets, int arg)
{
    sflea_begin(targets, arg);
}

/* The backdrop: 30 flat strips of 6 lines in the colour over the whole screen, at the back of the order table. */
void sflea_backdrop(unsigned char r, unsigned char g, unsigned char b)
{
    POLY_F4 *p = (POLY_F4 *)sflea_packet;
    int i, n, left, right, step, rgb;

    n = 30;
    left = 0;
    right = 319;
    step = 6 << 16;
    rgb = r | g << 8 | b << 16;
    for (i = 0; i < n; i++) {
        *(int *)&p->x2 = left;
        left += step;
        *(int *)&p->x3 = right;
        right += step;
        *(int *)&p->x0 = left;
        *(int *)&p->x1 = right;
        *(int *)&p->r0 = rgb;
        setlen(p, 5);
        p->code = 0x28;
        addPrim(&D_801517C0->ot[4095], p);
        p++;
    }
    sflea_packet = (POLY_FT4 *)p;
}

/* FLEA.BIN's rings and flash sprite, left in: nothing here starts them. */
void sflea_low_ring_task(void)
{
    SfleaPiece *t = (SfleaPiece *)&D_80162978[D_8015169C];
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
    DRAW->model = sflea_low_ring_model;
    DRAW->flags = 8;
    DRAW->uv = 0;
    DRAW->shade = shade = 0x80;
    DRAW->tpage = 0x40;
    DRAW->clut = 0;
    if (t->frame >= 22)
        DRAW->shade = shade - (t->frame - 22) * 16;
    sflea_packet = (POLY_FT4 *)battle_draw_part(DRAW, D_801517C0->ot, 12, (unsigned int *)sflea_packet);
    if (t->frame >= 30)
        t->state = -1;
    if (D_80062D98)
        return;
    t->scale += t->grow;
    if (t->scale < 0)
        t->scale = 0x7000;
    t->angle += t->spin;
    t->frame++;
}

void sflea_ring_task(void)
{
    SfleaPiece *t = (SfleaPiece *)&D_80162978[D_8015169C];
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
    DRAW->model = sflea_ring_model;
    DRAW->flags = 8;
    DRAW->uv = 0;
    DRAW->shade = shade = 0x80;
    DRAW->tpage = 0x40;
    DRAW->clut = 0;
    if (t->frame >= 22)
        DRAW->shade = shade - (t->frame - 22) * 16;
    sflea_packet = (POLY_FT4 *)battle_draw_part(DRAW, D_801517C0->ot, 12, (unsigned int *)sflea_packet);
    if (t->frame >= 30)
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
void sflea_ring2_task(void)
{
    SfleaPiece *t = (SfleaPiece *)&D_80162978[D_8015169C];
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
    DRAW->model = sflea_ring_model;
    DRAW->flags = 8;
    DRAW->uv = 0;
    DRAW->shade = shade = 0x80;
    DRAW->tpage = 0x40;
    DRAW->clut = 0;
    if (t->frame >= 24)
        DRAW->shade = shade - (t->frame - 24) * 16;
    sflea_packet = (POLY_FT4 *)battle_draw_part(DRAW, D_801517C0->ot, 12, (unsigned int *)sflea_packet);
    if (t->frame >= 32)
        t->state = -1;
    if (D_80062D98)
        return;
    t->scale += t->grow;
    if (t->scale < 0)
        t->scale = 0x7000;
    t->angle += t->spin;
    t->frame++;
}

void sflea_puff_task(void)
{
    SfleaPiece *t = (SfleaPiece *)&D_80162978[D_8015169C];
    SVECTOR unused_rot; /* a ring task's locals, left over */
    MATRIX unused_m;
    VECTOR unused_scale;
    unsigned char grey;

    battle_place_scaled(&t->pos, t->scale, -t->spin);
    grey = 0x80;
    if (t->frame >= 22)
        grey -= (t->frame - 22) * 16;
    sflea_puff.rgbc[0] = sflea_puff.rgbc[1] = sflea_puff.rgbc[2] = grey;
    sflea_puff.frame = t->count;
    sflea_packet = battle_draw_sprite_set(&sflea_puff, D_801517C0->ot, 12, sflea_packet);
    if (t->frame >= 30)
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

/* The flash as a quad of its own: a textured square laid flat, fading from frame 22; 30 frames. */
void sflea_flash_quad_task(void)
{
    SfleaPiece *t = (SfleaPiece *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    SVECTOR v[4];
    long p, flag;
    POLY_FT4 *q;
    int grey;
    long z;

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
    v[0].vx = -0x120;
    v[0].vy = -0x120;
    v[0].vz = 0;
    v[1].vx = 0x120;
    v[1].vy = -0x120;
    v[1].vz = 0;
    v[2].vx = -0x120;
    v[2].vy = 0x120;
    v[2].vz = 0;
    v[3].vx = 0x120;
    v[3].vy = 0x120;
    v[3].vz = 0;
    q = sflea_packet;
    grey = 0x80;
    if (t->frame >= 22)
        grey -= (t->frame - 22) * 16;
    grey = grey | grey << 8 | grey << 16;
    z = RotAverage4(&v[0], &v[1], &v[2], &v[3], (long *)&q->x0, (long *)&q->x1, (long *)&q->x2, (long *)&q->x3, &p,
                    &flag);
    setlen(q, 9);
    q->code = 0x2C;
    *(int *)&q->r0 = grey | 0x2E000000;
    q->tpage = 0x4F;
    q->clut = 0x7908;
    *(unsigned short *)&q->u0 = 0x8000;
    *(unsigned short *)&q->u1 = 0x8080;
    *(unsigned short *)&q->u2 = 0xFF00;
    *(unsigned short *)&q->u3 = 0xFF80;
    addPrim(&D_801517C0->ot[z >> 2], q);
    sflea_packet = ++q;
    if (t->frame >= 30)
        t->state = -1;
    if (D_80062D98)
        return;
    t->scale += t->grow;
    if (t->scale < 0)
        t->scale = 0x7000;
    t->frame++;
}

void sflea_flash_task(void)
{
    SfleaPiece *t = (SfleaPiece *)&D_80162978[D_8015169C];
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
    if (t->frame >= 22)
        grey -= (t->frame - 22) * 16;
    sflea_flash.rgbc[0] = sflea_flash.rgbc[1] = sflea_flash.rgbc[2] = grey;
    sflea_flash.frame = 0;
    sflea_packet = battle_draw_sprite_set(&sflea_flash, D_801517C0->ot, 12, sflea_packet);
    if (t->frame >= 30)
        t->state = -1;
    if (D_80062D98)
        return;
    t->scale += t->grow;
    if (t->scale < 0)
        t->scale = 0x7000;
    t->frame++;
}

void sflea_dust_task(void)
{
    SfleaPiece *t = (SfleaPiece *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x1800, 0);
    sflea_dust.frame = sflea_dust_cels[t->frame];
    sflea_packet = battle_draw_sprite_set(&sflea_dust, D_801517C0->ot, 12, sflea_packet);
    if (t->frame >= 11)
        t->state = -1;
    if (D_80062D98)
        return;
    t->frame++;
}

void sflea_spark_task(void)
{
    SfleaSpark *t = (SfleaSpark *)&D_80162978[D_8015169C];
    SVECTOR unused;
    short scale;
    int v, frames; /* v: the grey, or the frame */

    if (t->kind) {
        frames = 14;
        scale = t->size;
        sflea_spark.frame = 7 - (t->frame >> 1);
        v = 0x80;
        if (t->frame >= 8)
            v = 0x80 - (t->frame - 8) * 21;
        sflea_spark.rgbc[0] = sflea_spark.rgbc[1] = sflea_spark.rgbc[2] = v;
    } else {
        frames = 7;
        v = t->frame;
        scale = 0x2000 - (v << 9);
        sflea_spark.frame = v;
    }
    battle_place_scaled(&t->pos, scale, t->lift);
    sflea_packet = battle_draw_sprite_set(&sflea_spark, D_801517C0->ot, 12, sflea_packet);
    if (t->frame >= frames)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->dx;
    t->pos.vy += t->dy;
    t->pos.vz += t->dz;
    t->frame++;
}

/* At frame 44 the burst: the flash quad and the puff, sized by the cloud. */
void sflea_burst_task(void)
{
    SfleaPiece *t, *n, *r;

    if (D_80062D98)
        return;
    t = (SfleaPiece *)&D_80162978[D_8015169C];
    if (t->frame == 44) {
        n = (SfleaPiece *)&D_80162978[battle_task_start(sflea_flash_quad_task)];
        n->pos = t->pos;
        n->pos.vy = 0;
        n->scale = 0;
        n->grow = (t->scale << 12) / 6912;
        r = (SfleaPiece *)&D_80162978[battle_task_start(sflea_puff_task)];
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

/* Registers: the game keeps the cloud in s3, the spark in s4 and &m in s1 (copied to s6 for the random sparks), this
 * C the cloud in s1 (FLEA.BIN's twin is parked the same way). */
#ifdef NON_MATCHING
/* The cloud at the target: 77 frames. */
void sflea_cloud_task(void)
{
    SfleaPiece *t, *d;
    SfleaSpark *n;
    SVECTOR rot, v;
    MATRIX m;
    BattleHitRequest *hit;
    int i, k, spread, half, ax, ay;
    short fade;

    if (D_80062D98)
        return;
    t = (SfleaPiece *)&D_80162978[D_8015169C];
    if (t->count < 18) {
        n = (SfleaSpark *)&D_80162978[battle_task_start(sflea_spark_task)];
        rot.vx = sflea_spark_dir_x[t->count];
        rot.vy = sflea_spark_dir_y[t->count];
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
            d = (SfleaPiece *)&D_80162978[battle_task_start(sflea_dust_task)];
            d->pos.vx = t->pos.vx + rand() % spread - half;
            d->pos.vy = t->pos.vy + rand() % spread - half;
            d->pos.vz = t->pos.vz + rand() % spread - half;
        }
    }
    if (t->count < 62 && t->frame >= 46) {
        for (i = 0; i < 4; i++) {
            k = t->count - 18;
            n = (SfleaSpark *)&D_80162978[battle_task_start(sflea_spark_task)];
            rot.vx = sflea_spark_dir_x[k];
            rot.vy = sflea_spark_dir_y[k];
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
        for (i = 0; i < 4; i++) {
            n = (SfleaSpark *)&D_80162978[battle_task_start(sflea_spark_task)];
            ax = rand() % 4096;
            ay = rand() % 4096;
            rot.vx = ax;
            rot.vy = ay;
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
        }
    }
    if (t->frame == 24)
        battle_sound(0x20, battle_pan_of(&t->pos), 0x175);
    else if (t->frame == 45)
        battle_sound(0x20, battle_pan_of(&t->pos), 0x176);
    if (t->frame < 10) {
        sflea_dim.r = sflea_dim.g = sflea_dim.b = 0xFF;
        sflea_dim.on = 1;
        fade = t->frame * 409;
    } else {
        fade = 0x1000;
        if (t->frame >= 71) {
            fade = 0x1000 - (t->frame - 71) * 682;
            if (fade < 0)
                fade = 0;
        }
    }
    if (t->frame == 65) {
        hit = battle_new_hit_request(D_800F836C >> sflea_target_actor & 1 ? 6 : 9);
        hit->actor = sflea_target_actor;
    }
    if (t->frame >= 77) {
        sflea_dim.on = 0;
        t->state = -1;
    }
    sflea_backdrop_fog = fade;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/sflea/nonmatchings/sflea", sflea_cloud_task);
#endif

/* Registers: the game keeps the task array in s1 and &t->pos in s2, this C the other way round (a handful of forms
 * tried). */
#ifdef NON_MATCHING
/* Starts the cloud at the target's hit bone, lifted by its size, and the burst; sound 0x174. */
void sflea_begin_task(void)
{
    BattleTask *tasks;
    SfleaPiece *t, *n;

    D_80162978[D_8015169C].t.state = -1;
    tasks = D_80162978;
    t = (SfleaPiece *)&tasks[battle_task_start(sflea_cloud_task)];
    battle_bone_position(sflea_target_actor, D_801518E4[sflea_target_actor].bone[0], &t->pos);
    t->count = 0;
    t->scale = D_801518E4[sflea_target_actor].size + 0x200;
    if (t->scale > 0x76C)
        t->scale = 0x76C;
    t->pos.vy = -t->scale;
    n = (SfleaPiece *)&tasks[battle_task_start(sflea_burst_task)];
    n->pos = t->pos;
    n->scale = t->scale << 1;
    battle_sound(0x20, battle_pan_of(&t->pos), 0x174);
}
#else
INCLUDE_ASM("asm/magic/sflea/nonmatchings/sflea", sflea_begin_task);
#endif

/* Stack: this C reserves 8 bytes more (a spill slot, as RAISE.BIN's twin), and copies the frame into a0 before the
 * fade; the two 9-to-0 loops match only written over the byte offset (j from 9 * sizeof(BattleModel) down). */
#ifdef NON_MATCHING
/* The scene: draws the backdrop while it's set; keeps the actors' looks, fogs them and the screen to black over 8
 * frames, starts the cloud at 8, clears from 85 and puts the looks back at 93. */
void sflea_scene_task(void)
{
    SfleaPiece *t;
    CVECTOR c;
    int i, j, k, v;
    short fade;

    if (sflea_dim.on) {
        SetFarColor(sflea_dim.r, sflea_dim.g, sflea_dim.b);
        c.r = c.g = c.b = 0;
        DpqColor(&c, sflea_backdrop_fog, &c);
        sflea_dim.on = 1;
        sflea_backdrop(c.r, c.g, c.b);
        D_800F8380 |= 7;
    } else
        D_800F8380 &= ~7;
    if (D_80062D98)
        return;
    t = (SfleaPiece *)&D_80162978[D_8015169C];
    if (!t->frame) {
        for (i = 0; i < 10; i++) {
            sflea_kept[i].fog = D_801518E4[i].x14;
            sflea_kept[i].rock = D_801518E4[i].x24;
            sflea_kept[i].far[0] = D_801518E4[i].far[0];
            sflea_kept[i].far[1] = D_801518E4[i].far[1];
            sflea_kept[i].far[2] = D_801518E4[i].far[2];
            D_801518E4[i].flags25 |= 1;
            D_801518E4[i].x14 = 0;
            D_801518E4[i].far[0] = D_801518E4[i].far[1] = D_801518E4[i].far[2] = 0;
        }
    }
    if (t->frame < 8) {
        v = t->frame << 9;
        for (j = 9; j >= 0; j--)
            D_801518E4[j].x14 = v;
    } else if (t->frame >= 85) {
        v = 0x1000 - ((t->frame - 85) << 9);
        if (v < 0)
            v = 0;
        for (k = 9; k >= 0; k--)
            D_801518E4[k].x14 = v;
    }
    if (t->frame < 8) {
        fade = t->frame << 9;
        if (fade > 0x1000)
            fade = 0x1000;
    } else if (t->frame >= 85) {
        fade = 0x1000 - ((t->frame - 85) << 9);
        if (fade < 0)
            fade = 0;
    } else
        fade = 0x1000;
    if (t->frame == 8)
        battle_task_start(sflea_begin_task);
    if (t->frame >= 93) {
        for (i = 0; i < 10; i++) {
            D_801518E4[i].flags25 &= ~1;
            D_801518E4[i].x14 = sflea_kept[i].fog;
            D_801518E4[i].x24 = sflea_kept[i].rock;
            D_801518E4[i].far[0] = sflea_kept[i].far[0];
            D_801518E4[i].far[1] = sflea_kept[i].far[1];
            D_801518E4[i].far[2] = sflea_kept[i].far[2];
        }
        fade = 0;
        t->state = -1;
    }
    D_800F5B74.v = fade;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/sflea/nonmatchings/sflea", sflea_scene_task);
#endif

void sflea_begin(int targets, int arg)
{
    int i, n;

    sflea_flip = (int *)&D_80162978[battle_task_start(sflea_flip_task)];
    battle_queue_tim(sflea_tim, 0, 0, 0);
    for (i = 0, n = 0; i < 10; i++)
        if (targets >> i & 1 && ++n == 1)
            sflea_target_actor = i;
    battle_task_start(sflea_scene_task);
    D_800F5B70.r = D_800F5B70.g = D_800F5B70.b = 0;
    sflea_dim.on = 0;
}
