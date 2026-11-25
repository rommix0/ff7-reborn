/* MAGIC/COMET.BIN: 0x801B0000-0x801B13E8, then its texture, models, sprites and draw records. Comet: for each target the
 * screen dims, a burning rock falls from high behind the attacker onto the target, shedding sparks; it lands in a flash
 * with rocks bouncing away and dust rising while the screen flashes white. GCC 2.6.3, ASPSX 2.21, -G0, divides checked
 * (--expand-div). */

#include "magic.h"

/* The effect's tasks: +4 a place, +0xC a speed; a rock's turn, spin, size and model after. */
typedef struct {
    short state, frame; /* a rock's state: how often it bounced; a target's: the target */
    SVECTOR pos;
    SVECTOR vel;
    unsigned char rx, ry, rz, pad17; /* in 16ths of the angle */
    unsigned char drx, dry, drz, pad1B;
    short size;
    short model; /* 0 or 1 */
} CometTask;

/* The comet's work space in the scratchpad. */
typedef struct {
    MATRIX look; /* turned along its flight, at its place */
    MATRIX world;
    MATRIX spin;
    SVECTOR spark;
    VECTOR at;
} CometScratch;

/* A flipbook as battle_draw_sprite_set draws it. */
typedef struct {
    unsigned char *data;
    unsigned int rgbc;
    unsigned short frame, clut;
} CometSprites;

#define SCRATCH ((CometScratch *)0x1F800000)

int rsin(int a);
int rcos(int a);
int rand(void);
void SetTile1(void *p);
void AddPrim(void *ot, void *p);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
VECTOR *ApplyRotMatrix(SVECTOR *v0, VECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
unsigned int *battle_draw_sprite_set(void *set, unsigned int *ot, int shift, unsigned int *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void battle_ease_start(int to, int n);
void battle_fade_in(int n);
void battle_fade_out(int n);

extern unsigned char D_801517BC; /* set while the effect's texture is still in VRAM */
extern unsigned char D_800F5B70[3]; /* the screen's fade colour */

extern unsigned char comet_tim[]; /* the texture (a TIM); once loaded, one of the packet buffers */
extern unsigned char comet_flash_model[], comet_flash2_model[]; /* the flash */
extern unsigned char comet_rock1_model[], comet_rock2_model[]; /* the rocks */
extern int comet_dust_frames; /* the dust's frame count */
extern BattleDraw comet_rock_draw; /* the comet's rock */
extern BattleDraw comet_flame_draw; /* its flames; the uv flips each frame */
extern SVECTOR comet_spin; /* the rock's turn */
extern VECTOR comet_size; /* the comet's size */
extern MATRIX comet_shadow_matrix; /* places the comet's shadow */
extern BattleDraw comet_shadow_draw; /* the shadow */
extern BattleDraw comet_flash_draw; /* the flash */
extern MATRIX comet_flash_matrix; /* places the flash */
extern BattleDraw comet_piece_draw; /* a rock */
extern MATRIX comet_piece_shadow_matrix; /* places a rock's shadow */
extern BattleDraw comet_piece_shadow_draw; /* a rock's shadow */
extern CometSprites comet_dust; /* the dust */
extern int comet_attacker; /* the attacker */
extern unsigned char comet_packets[]; /* past the file: the other packet buffer */
extern unsigned int *comet_packet; /* the next free packet */

void comet_setup(int targets, int attacker);

void comet_start(int targets, int attacker)
{
    comet_setup(targets, attacker);
}

/* A spark off the comet: a dot for 8 frames, flying its first 6. */
void comet_spark_task(void)
{
    TILE_1 *p = (TILE_1 *)comet_packet;
    CometTask *t = (CometTask *)&D_80162978[D_8015169C];
    long depth, flag, z;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    z = RotTransPers(&t->pos, (long *)&p->x0, &depth, &flag);
    if (!(flag & 0x60000)) {
        SetTile1(p);
        p->r0 = 0xFF;
        p->g0 = rand();
        p->b0 = 0;
        AddPrim(&D_801517C0->ot[z >> 2], p);
        comet_packet = (unsigned int *)(p + 1);
    }
    if (D_80062D98)
        return;
    if (t->frame < 6) {
        t->pos.vx += t->vel.vx;
        t->pos.vy += t->vel.vy;
        t->pos.vz += t->vel.vz;
    }
    if (++t->frame >= 8)
        t->state = -1;
}

/* The comet: a spinning rock in flames turned along its flight, its shadow on the ground, 3 sparks a frame; 15 frames. */
void comet_task(void)
{
    CometTask *t = (CometTask *)&D_80162978[D_8015169C];
    CometTask *c;
    SVECTOR *spark = &SCRATCH->spark;
    VECTOR *at = &SCRATCH->at;
    SVECTOR dir;
    long flag;
    int i, a;

    dir.vx = -t->vel.vx;
    dir.vy = -t->vel.vy;
    dir.vz = -t->vel.vz;
    battle_look_matrix(&dir, &SCRATCH->look);
    SCRATCH->look.t[0] = t->pos.vx;
    SCRATCH->look.t[1] = t->pos.vy;
    SCRATCH->look.t[2] = t->pos.vz;
    ScaleMatrix(&SCRATCH->look, &comet_size);
    CompMatrix(&D_800FA63C.m, &SCRATCH->look, &SCRATCH->world);
    SetRotMatrix(&SCRATCH->world);
    SetTransMatrix(&SCRATCH->world);
    comet_packet = battle_draw_part(&comet_flame_draw, D_801517C0->ot, 12, comet_packet);
    RotMatrixYXZ(&comet_spin, &SCRATCH->spin);
    CompMatrix(&SCRATCH->world, &SCRATCH->spin, &SCRATCH->spin);
    SetRotMatrix(&SCRATCH->spin);
    comet_packet = battle_draw_part(&comet_rock_draw, D_801517C0->ot, 12, comet_packet);
    comet_shadow_matrix.t[0] = t->pos.vx;
    comet_shadow_matrix.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &comet_shadow_matrix, &SCRATCH->world);
    SetRotMatrix(&SCRATCH->world);
    SetTransMatrix(&SCRATCH->world);
    comet_packet = battle_draw_part(&comet_shadow_draw, D_801517C0->tail + 2, 1, comet_packet);
    if (D_80062D98)
        return;
    SetRotMatrix(&SCRATCH->look);
    SetTransMatrix(&SCRATCH->look);
    for (i = 0; i < 3; i++) {
        a = (i << 12) / 3 + rand() % 1365;
        spark->vx = rsin(a) * 1000 >> 12;
        spark->vy = rcos(a) * 1000 >> 12;
        spark->vz = rand() % 1000;
        RotTrans(spark, at, &flag);
        c = (CometTask *)&D_80162978[battle_task_start(comet_spark_task)];
        c->pos.vx = at->vx;
        c->pos.vy = at->vy;
        c->pos.vz = at->vz;
        spark->vz = 0;
        ApplyRotMatrix(spark, at);
        c->vel.vx = -at->vx / 6;
        c->vel.vy = -at->vy / 6;
        c->vel.vz = -at->vz / 6;
    }
    comet_flame_draw.uv ^= 0x80;
    comet_spin.vx += 0x80;
    comet_spin.vy += 0x100;
    comet_spin.vz += 0x180;
    if (++t->frame >= 15)
        t->state = -1;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
}

/* The flash where it lands: grows, fading white in over 10 frames and dark out over 15. */
void comet_flash_task(void)
{
    CometTask *t = (CometTask *)&D_80162978[D_8015169C];
    MATRIX *m = &SCRATCH->look;
    int frame = t->frame, n;

    if (frame < 10) {
        comet_flash_draw.flags = 0x88;
        comet_flash_draw.shade = 0x1000 + -(frame << 12) / 10;
        SetFarColor(0xFF, 0xFF, 0xFF);
    } else if ((n = frame - 10) < 0) {
        comet_flash_draw.flags = 0x88;
        comet_flash_draw.shade = 0;
    } else if (n < 15) {
        comet_flash_draw.flags = 0x88;
        comet_flash_draw.shade = (n << 12) / 15;
        SetFarColor(0, 0, 0);
    } else {
        t->state = -1;
        return;
    }
    comet_flash_matrix.m[0][0] = comet_flash_matrix.m[1][1] = comet_flash_matrix.m[2][2] = t->frame * 5632 / 25 + 0xA00;
    comet_flash_matrix.t[0] = t->pos.vx;
    comet_flash_matrix.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &comet_flash_matrix, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    comet_flash_draw.model = comet_flash_model;
    comet_packet = battle_draw_part(&comet_flash_draw, D_801517C0->ot, 12, comet_packet);
    comet_flash_draw.model = comet_flash2_model;
    comet_flash_draw.flags = 0x88;
    comet_packet = battle_draw_part(&comet_flash_draw, D_801517C0->ot, 12, comet_packet);
    if (!D_80062D98)
        t->frame++;
}

/* A rock thrown up by the landing: falls, bounces twice at half speed, then fades over 8 frames. */
void comet_rock_task(void)
{
    CometTask *t = (CometTask *)&D_80162978[D_8015169C];
    MATRIX m;
    VECTOR scale;
    SVECTOR rot;

    if (!t->model)
        comet_piece_draw.model = comet_rock1_model;
    else
        comet_piece_draw.model = comet_rock2_model;
    if (t->state < 2) {
        comet_piece_draw.flags = 0x80;
        comet_piece_draw.shade = 0;
    } else {
        comet_piece_draw.flags = 0x88;
        comet_piece_draw.shade = t->frame * 512;
    }
    rot.vx = t->rx << 4;
    rot.vy = t->ry << 4;
    rot.vz = t->rz << 4;
    RotMatrixYXZ(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->size;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    comet_packet = battle_draw_part(&comet_piece_draw, D_801517C0->ot, 12, comet_packet);
    comet_piece_shadow_matrix.t[0] = t->pos.vx;
    comet_piece_shadow_matrix.t[1] = 0;
    comet_piece_shadow_matrix.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &comet_piece_shadow_matrix, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    comet_packet = battle_draw_part(&comet_piece_shadow_draw, D_801517C0->tail + 2, 1, comet_packet);
    if (D_80062D98)
        return;
    if (t->state >= 2 && ++t->frame >= 8) {
        t->state = -1;
        return;
    }
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    t->vel.vy += 50;
    if (t->pos.vy > 0) {
        t->pos.vy = -t->pos.vy;
        t->vel.vy = -t->vel.vy / 4;
        t->vel.vx >>= 1;
        t->vel.vz >>= 1;
        t->state++;
        t->drx >>= 1;
        t->dry >>= 1;
        t->drz >>= 1;
    }
    t->rx += t->drx;
    t->ry += t->dry;
    t->rz += t->drz;
}

/* A puff of dust: its flipbook once through. */
void comet_dust_task(void)
{
    CometTask *t = (CometTask *)&D_80162978[D_8015169C];

    comet_dust.frame = t->frame;
    battle_place_scaled(&t->pos, 0x2800, 0);
    comet_packet = battle_draw_sprite_set(&comet_dust, D_801517C0->ot, 12, comet_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= comet_dust_frames)
        t->state = -1;
}

/* A target's timeline: the screen dims; the comet at frame 4 from behind the attacker; at 19 it lands (the flash, 10
 * rocks, the hit, the screen flashing white); dust to frame 38; done at 39. */
void comet_target_task(void)
{
    CometTask *t = (CometTask *)&D_80162978[D_8015169C];
    CometTask *c;
    VECTOR dir;
    int frame, i;

    if (D_80062D98)
        return;
    frame = t->frame;
    if (!frame) {
        battle_ease_start(0x800, 4);
        D_800F5B70[0] = D_800F5B70[1] = D_800F5B70[2] = 0;
    }
    frame -= 4; /* from here on counted from the comet */
    if (!frame) {
        c = (CometTask *)&D_80162978[battle_task_start(comet_task)];
        c->pos.vx = D_801518E4[comet_attacker].node.pos.vx + (rsin(D_801518E4[comet_attacker].node.rot.vy) * 2000 >> 12);
        c->pos.vy = -5000;
        c->pos.vz = D_801518E4[comet_attacker].node.pos.vz + (rcos(D_801518E4[comet_attacker].node.rot.vy) * 2000 >> 12);
        dir.vx = c->vel.vx = (t->pos.vx - c->pos.vx) / 15;
        dir.vy = c->vel.vy = -c->pos.vy / 15;
        dir.vz = c->vel.vz = (t->pos.vz - c->pos.vz) / 15;
        VectorNormal(&dir, &dir);
        c->pos.vx -= dir.vx * 300 >> 12;
        c->pos.vy -= dir.vy * 300 >> 12;
        c->pos.vz -= dir.vz * 300 >> 12;
        battle_sound(0x21, 0x40, 0x4C, 0x4D);
    }
    if (frame == 15) {
        c = (CometTask *)&D_80162978[battle_task_start(comet_flash_task)];
        c->pos.vx = t->pos.vx;
        c->pos.vy = 0;
        c->pos.vz = t->pos.vz;
        for (i = 0; i < 10; i++) {
            c = (CometTask *)&D_80162978[battle_task_start(comet_rock_task)];
            c->pos = t->pos;
            c->pos.vy = 0;
            c->vel.vx = rand() % 500 - 250;
            c->vel.vy = -(rand() % 200 + 300);
            c->vel.vz = rand() % 500 - 250;
            c->drx = (rand() & 0x3F) - 32;
            c->dry = (rand() & 0x3F) - 32;
            c->drz = (rand() & 0x3F) - 32;
            c->size = rand() % 3072 + 0x200;
            c->state = 0;
            c->model = rand() & 1;
        }
        battle_fade_in(1);
    }
    if (frame == 16)
        battle_fade_out(8);
    if (frame == 15)
        battle_queue_target_hit(t->state);
    if (frame >= 15 && frame < 35) {
        for (i = 0; i < 1; i++) {
            c = (CometTask *)&D_80162978[battle_task_start(comet_dust_task)];
            c->pos.vx = t->pos.vx + (rand() % 2000 - 1000);
            c->pos.vy = -(rand() % 1000);
            c->pos.vz = t->pos.vz + (rand() % 2000 - 1000);
        }
    }
    if (frame == 35)
        t->state = -1;
    t->frame++;
}

/* A target's timeline at its bone; +0 holds the target. */
void comet_target(int target, int arg)
{
    CometTask *t = (CometTask *)&D_80162978[battle_task_start(comet_target_task)];

    t->state = target;
    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
}

/* Swaps the packet buffers each frame; when it's the last task running, lifts the dimming and ends. */
void comet_flip_task(void)
{
    CometTask *t = (CometTask *)&D_80162978[D_8015169C];

    comet_packet = !t->frame ? (unsigned int *)comet_packets : (unsigned int *)comet_tim;
    t->frame ^= 1;
    if (D_80162080 < 2) {
        battle_ease_start(0, 4);
        t->state = -1;
    }
}

void comet_setup(int targets, int attacker)
{
    battle_task_start(comet_flip_task);
    comet_attacker = attacker;
    if (!D_801517BC)
        battle_queue_tim(comet_tim, 0, 0, 0);
    battle_each_target(targets, attacker, 0, comet_target);
}
