/* MAGIC/COMETEO.BIN: 0x801B0000-0x801B154C, then its texture, models, sprites and draw records. Comet2: Comet's rock,
 * flash, rocks and dust, smaller, raining six times around the targets' middle while the targets are hit one by one.
 * GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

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
BattleHitRequest *battle_new_hit_request(int kind);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);

extern unsigned char D_801517BC; /* set while the effect's texture is still in VRAM */
extern unsigned char D_800F5B70[3]; /* the screen's fade colour */
extern unsigned char D_801517F0[0x4E]; /* by hit: the actor */

extern unsigned char cometeo_tim[]; /* the texture (a TIM); once loaded, one of the packet buffers */
extern unsigned char cometeo_flash_model[], cometeo_flash2_model[]; /* the flash */
extern unsigned char cometeo_rock1_model[], cometeo_rock2_model[]; /* the rocks */
extern int cometeo_dust_frames; /* the dust's frame count */
extern BattleDraw cometeo_rock_draw; /* the comet's rock */
extern BattleDraw cometeo_flame_draw; /* its flames; the uv flips each frame */
extern SVECTOR cometeo_spin; /* the rock's turn */
extern VECTOR cometeo_size; /* the comet's size */
extern MATRIX cometeo_shadow_matrix; /* places the comet's shadow */
extern BattleDraw cometeo_shadow_draw; /* the shadow */
extern BattleDraw cometeo_flash_draw; /* the flash */
extern MATRIX cometeo_flash_matrix; /* places the flash */
extern BattleDraw cometeo_piece_draw; /* a rock */
extern MATRIX cometeo_piece_shadow_matrix; /* places a rock's shadow */
extern BattleDraw cometeo_piece_shadow_draw; /* a rock's shadow */
extern CometSprites cometeo_dust; /* the dust */
extern int cometeo_attacker; /* the attacker */
extern int cometeo_targets; /* the targets */
extern SVECTOR cometeo_middle; /* the targets' middle */
extern unsigned char cometeo_packets[]; /* past the file: the other packet buffer */
extern unsigned int *cometeo_packet; /* the next free packet */

void cometeo_setup(int targets, int attacker);

void cometeo_start(int targets, int attacker)
{
    cometeo_setup(targets, attacker);
}

/* A spark off the comet: a dot for 8 frames, flying its first 6. */
void cometeo_spark_task(void)
{
    TILE_1 *p = (TILE_1 *)cometeo_packet;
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
        cometeo_packet = (unsigned int *)(p + 1);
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

/* The comet: a spinning rock in flames turned along its flight, its shadow on the ground, 3 sparks a frame; 10 frames. */
void cometeo_comet_task(void)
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
    ScaleMatrix(&SCRATCH->look, &cometeo_size);
    CompMatrix(&D_800FA63C.m, &SCRATCH->look, &SCRATCH->world);
    SetRotMatrix(&SCRATCH->world);
    SetTransMatrix(&SCRATCH->world);
    cometeo_packet = battle_draw_part(&cometeo_flame_draw, D_801517C0->ot, 12, cometeo_packet);
    RotMatrixYXZ(&cometeo_spin, &SCRATCH->spin);
    CompMatrix(&SCRATCH->world, &SCRATCH->spin, &SCRATCH->spin);
    SetRotMatrix(&SCRATCH->spin);
    cometeo_packet = battle_draw_part(&cometeo_rock_draw, D_801517C0->ot, 12, cometeo_packet);
    cometeo_shadow_matrix.t[0] = t->pos.vx;
    cometeo_shadow_matrix.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &cometeo_shadow_matrix, &SCRATCH->world);
    SetRotMatrix(&SCRATCH->world);
    SetTransMatrix(&SCRATCH->world);
    cometeo_packet = battle_draw_part(&cometeo_shadow_draw, D_801517C0->tail + 2, 1, cometeo_packet);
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
        c = (CometTask *)&D_80162978[battle_task_start(cometeo_spark_task)];
        c->pos.vx = at->vx;
        c->pos.vy = at->vy;
        c->pos.vz = at->vz;
        spark->vz = 0;
        ApplyRotMatrix(spark, at);
        c->vel.vx = -at->vx / 6;
        c->vel.vy = -at->vy / 6;
        c->vel.vz = -at->vz / 6;
    }
    cometeo_flame_draw.uv ^= 0x80;
    cometeo_spin.vx += 0x80;
    cometeo_spin.vy += 0x100;
    cometeo_spin.vz += 0x180;
    if (++t->frame >= 10)
        t->state = -1;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
}

/* The flash where it lands: grows, fading white in over 10 frames and dark out over 10. */
void cometeo_flash_task(void)
{
    CometTask *t = (CometTask *)&D_80162978[D_8015169C];
    MATRIX *m = &SCRATCH->look;
    int frame = t->frame, n;

    if (frame < 10) {
        cometeo_flash_draw.flags = 0x88;
        cometeo_flash_draw.shade = 0x1000 + -(frame << 12) / 10;
        SetFarColor(0xFF, 0xFF, 0xFF);
    } else if ((n = frame - 10) < 0) {
        cometeo_flash_draw.flags = 0x88;
        cometeo_flash_draw.shade = 0;
    } else if (n < 10) {
        cometeo_flash_draw.flags = 0x88;
        cometeo_flash_draw.shade = (n << 12) / 10;
        SetFarColor(0, 0, 0);
    } else {
        t->state = -1;
        return;
    }
    cometeo_flash_matrix.m[0][0] = cometeo_flash_matrix.m[1][1] = cometeo_flash_matrix.m[2][2] = t->frame * 4608 / 10 + 0x800;
    cometeo_flash_matrix.t[0] = t->pos.vx;
    cometeo_flash_matrix.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &cometeo_flash_matrix, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    cometeo_flash_draw.model = cometeo_flash_model;
    cometeo_packet = battle_draw_part(&cometeo_flash_draw, D_801517C0->ot, 12, cometeo_packet);
    cometeo_flash_draw.model = cometeo_flash2_model;
    cometeo_flash_draw.flags = 0x88;
    cometeo_packet = battle_draw_part(&cometeo_flash_draw, D_801517C0->ot, 12, cometeo_packet);
    if (!D_80062D98)
        t->frame++;
}

/* A rock thrown up by the landing: falls, bounces twice at half speed, then fades over 8 frames. */
void cometeo_rock_task(void)
{
    CometTask *t = (CometTask *)&D_80162978[D_8015169C];
    MATRIX m;
    VECTOR scale;
    SVECTOR rot;

    if (!t->model)
        cometeo_piece_draw.model = cometeo_rock1_model;
    else
        cometeo_piece_draw.model = cometeo_rock2_model;
    if (t->state < 2) {
        cometeo_piece_draw.flags = 0x80;
        cometeo_piece_draw.shade = 0;
    } else {
        cometeo_piece_draw.flags = 0x88;
        cometeo_piece_draw.shade = t->frame * 512;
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
    cometeo_packet = battle_draw_part(&cometeo_piece_draw, D_801517C0->ot, 12, cometeo_packet);
    cometeo_piece_shadow_matrix.t[0] = t->pos.vx;
    cometeo_piece_shadow_matrix.t[1] = 0;
    cometeo_piece_shadow_matrix.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &cometeo_piece_shadow_matrix, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    cometeo_packet = battle_draw_part(&cometeo_piece_shadow_draw, D_801517C0->tail + 2, 1, cometeo_packet);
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
void cometeo_dust_task(void)
{
    CometTask *t = (CometTask *)&D_80162978[D_8015169C];

    cometeo_dust.frame = t->frame;
    battle_place_scaled(&t->pos, 0x2500, 0);
    cometeo_packet = battle_draw_sprite_set(&cometeo_dust, D_801517C0->ot, 12, cometeo_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= cometeo_dust_frames)
        t->state = -1;
}

/* A comet's timeline at its spot: the comet from behind the attacker; at frame 9 it lands (the flash, 5 rocks); dust to
 * frame 24; done at 25. */
void cometeo_spot_task(void)
{
    CometTask *t = (CometTask *)&D_80162978[D_8015169C];
    CometTask *c;
    VECTOR dir;
    int i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        c = (CometTask *)&D_80162978[battle_task_start(cometeo_comet_task)];
        c->pos.vx = D_801518E4[cometeo_attacker].node.pos.vx + (rsin(D_801518E4[cometeo_attacker].node.rot.vy) * 3000 >> 12);
        c->pos.vy = -6000;
        c->pos.vz = D_801518E4[cometeo_attacker].node.pos.vz + (rcos(D_801518E4[cometeo_attacker].node.rot.vy) * 3000 >> 12);
        dir.vx = c->vel.vx = (t->pos.vx - c->pos.vx) / 10;
        dir.vy = c->vel.vy = (t->pos.vy - c->pos.vy) / 10;
        dir.vz = c->vel.vz = (t->pos.vz - c->pos.vz) / 10;
        VectorNormal(&dir, &dir);
        c->pos.vx -= dir.vx * 500 >> 12;
        c->pos.vy -= dir.vy * 500 >> 12;
        c->pos.vz -= dir.vz * 500 >> 12;
    }
    if (t->frame == 9) {
        c = (CometTask *)&D_80162978[battle_task_start(cometeo_flash_task)];
        c->pos = t->pos;
        for (i = 0; i < 5; i++) {
            c = (CometTask *)&D_80162978[battle_task_start(cometeo_rock_task)];
            c->pos = t->pos;
            c->pos.vy = 0;
            c->vel.vx = rand() % 500 - 250;
            c->vel.vy = -(rand() % 200 + 300);
            c->vel.vz = rand() % 500 - 250;
            c->drx = (rand() & 0x3F) - 32;
            c->dry = (rand() & 0x3F) - 32;
            c->drz = (rand() & 0x3F) - 32;
            c->size = rand() % 3584 + 0x200;
            c->state = 0;
            c->model = rand() & 1;
        }
    }
    if (t->frame >= 10 && t->frame < 25) {
        for (i = 0; i < 1; i++) {
            c = (CometTask *)&D_80162978[battle_task_start(cometeo_dust_task)];
            c->pos.vx = t->pos.vx + (rand() % 2560 - 0x500);
            c->pos.vy = t->pos.vy - rand() % 1280;
            c->pos.vz = t->pos.vz + (rand() % 2560 - 0x500);
        }
    }
    if (t->frame == 25)
        t->state = -1;
    t->frame++;
}

/* The rain: the screen dims; from frame 8 a comet every 10 frames for 60 at random around the targets' middle, and from
 * frame 28 every 8 frames a hit on the next target hit; +0 counts the hits. */
void cometeo_rain_task(void)
{
    CometTask *t = (CometTask *)&D_80162978[D_8015169C];
    CometTask *c;
    BattleHitRequest *r;
    int frame, actor;

    if (D_80062D98)
        return;
    frame = t->frame;
    if (!frame) {
        battle_ease_start(0x800, 8);
        D_800F5B70[0] = D_800F5B70[1] = D_800F5B70[2] = 0;
    } else if ((frame -= 8) >= 0) {
        if (frame - 20 >= 0 && !((frame - 20) & 7) && (actor = D_801517F0[t->state]) != 0xFF) {
            r = battle_new_hit_request(10);
            r->actor = actor;
            r->x10 = t->state;
            t->state++;
        }
        if (frame < 60) {
            if (frame % 10 == 0) {
                c = (CometTask *)&D_80162978[battle_task_start(cometeo_spot_task)];
                c->pos.vx = cometeo_middle.vx + rand() % 6000 - 3000;
                c->pos.vy = 0;
                c->pos.vz = cometeo_middle.vz + rand() % 6000 - 3000;
            }
        } else
            t->state = -1;
    }
    t->frame++;
}

/* Swaps the packet buffers each frame; when it's the last task running, lifts the dimming and ends. */
void cometeo_flip_task(void)
{
    CometTask *t = (CometTask *)&D_80162978[D_8015169C];

    cometeo_packet = !t->frame ? (unsigned int *)cometeo_packets : (unsigned int *)cometeo_tim;
    t->frame ^= 1;
    if (D_80162080 < 2) {
        battle_ease_start(0, 4);
        t->state = -1;
    }
}

void cometeo_setup(int targets, int attacker)
{
    battle_task_start(cometeo_flip_task);
    cometeo_targets = targets;
    cometeo_attacker = attacker;
    battle_targets_middle(targets, &cometeo_middle);
    if (!D_801517BC)
        battle_queue_tim(cometeo_tim, 0, 0, 0);
    D_80162978[battle_task_start(cometeo_rain_task)].t.state = 0;
    battle_sound(0x21, battle_pan_of_targets(targets), 0x94, 0x19C);
}
