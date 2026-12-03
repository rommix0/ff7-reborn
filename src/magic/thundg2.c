/* MAGIC/THUNDG2.BIN: 0x801B0000-0x801B0FDC, then its TIM, models and flipbooks. One task for all the targets: the
 * screen darkens, then every 4th frame from 6 to 25 a bolt strikes the floor near the targets' middle, throwing up three
 * rocks and a flash, sparks rising round it; smoke rises at each target, a glow covers the screen from frame 36 and the
 * hits land at frame 40. Sound 0x56. GCC 2.6.3, ASPSX 2.21, -G0. */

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
} Thundg2Sprites;

/* The effect's task, a bolt, a puff of smoke or a flash. */
typedef struct {
    short state;
    short frame; /* a puff's flipbook frame in its high byte */
    short attacker;
    short arg;
    SVECTOR pos;
} Thundg2Part;

/* A rock: bounces on the floor (state counts the bounces) and fades after the first. */
typedef struct {
    short state;
    short frame;
    SVECTOR pos;
    SVECTOR vel;
    unsigned char rot[4];
    unsigned char spin[4];
    short scale;
} Thundg2Rock;

void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
MATRIX *battle_place_under_camera(SVECTOR *pos, int dist, MATRIX *m);
void *battle_draw_sprite_set(Thundg2Sprites *set, unsigned int *ot, int shift, void *p);
void battle_ease_start(int to, int n);
void battle_start_sprite(SVECTOR *pos, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
long ReadGeomScreen(void);

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the stage's far colour */
extern unsigned char D_800FA6D4; /* the attacker */
extern unsigned char D_801517BC; /* set on an action's later runs */
extern unsigned char thundg2_tim[]; /* the TIM; once loaded, the packets of every other frame */
extern unsigned char thundg2_bolt_flipbook[]; /* the bolt's flipbook */
extern int thundg2_smoke_frames; /* how many frames the smoke's flipbook has */
extern unsigned char thundg2_glow_flipbook0[], thundg2_glow_flipbook1[]; /* the glow's two flipbooks */
extern MATRIX thundg2_bolt_matrix; /* the bolt's place; [0][0] its size */
extern BattleDraw thundg2_rock_draw; /* a rock */
extern BattleDraw thundg2_shadow_draw; /* a rock's shadow */
extern MATRIX thundg2_shadow_matrix; /* the shadow's place */
extern Thundg2Sprites thundg2_glow_sprites; /* the glow */
extern MATRIX thundg2_glow_matrix; /* its place, on the screen */
extern Thundg2Sprites thundg2_smoke_sprites; /* the smoke */
extern BattleDraw thundg2_flash_draw; /* the flash */
extern MATRIX thundg2_flash_matrix; /* the flash's place */
extern int thundg2_targets; /* the targets */
extern SVECTOR thundg2_middle; /* their middle */
extern unsigned char thundg2_packets[]; /* past the file: the packets of the other frames */
extern void *thundg2_packet; /* the next free packet */

void thundg2_begin(int targets, int arg);

void thundg2_start(int targets, int arg)
{
    thundg2_begin(targets, arg);
}

/* A bolt: a frame thin, then 4 frames wide and fading, sparks rising round it. */
void thundg2_bolt_task(void)
{
    Thundg2Sprites bolt = { thundg2_bolt_flipbook, 0x2E808080, 0, 0 };
    Thundg2Part *t = (Thundg2Part *)&D_80162978[D_8015169C];
    SVECTOR pos;
    int f = t->frame;
    int i;

    if (f < 0) {
        thundg2_bolt_matrix.m[0][0] = 0;
    } else if (f <= 0) {
        thundg2_bolt_matrix.m[0][0] = 0x2500;
    } else if ((f -= 1) < 4) {
        thundg2_bolt_matrix.m[0][0] = 0x2500;
        bolt.col.c.r = bolt.col.c.g = bolt.col.c.b = 0x80 - (f << 5);
    } else {
        t->state = -1;
        return;
    }
    battle_place_under_camera(&t->pos, -500, &thundg2_bolt_matrix);
    SetRotMatrix(&thundg2_bolt_matrix);
    SetTransMatrix(&thundg2_bolt_matrix);
    thundg2_packet = battle_draw_sprite_set(&bolt, D_801517C0->ot, 12, thundg2_packet);
    if (D_80062D98)
        return;
    for (i = 0; i < 3; i++) {
        pos.vx = t->pos.vx + rand() % 1600 - 800;
        pos.vy = 0;
        pos.vz = t->pos.vz + rand() % 1600 - 800;
        battle_start_sprite(&pos, 0x3000, 0x3000);
    }
    t->frame++;
}

/* A rock and its shadow. */
void thundg2_rock_task(void)
{
    Thundg2Rock *t = (Thundg2Rock *)&D_80162978[D_8015169C];
    MATRIX m;
    VECTOR scale;
    SVECTOR rot;

    if (t->state <= 0) {
        thundg2_rock_draw.flags = 0x80;
        thundg2_rock_draw.shade = 0;
    } else {
        thundg2_rock_draw.flags = 0x88;
        thundg2_rock_draw.shade = t->frame * 1024;
    }
    rot.vx = t->rot[0] << 4;
    rot.vy = t->rot[1] << 4;
    rot.vz = t->rot[2] << 4;
    RotMatrixYXZ(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    thundg2_packet = battle_draw_part(&thundg2_rock_draw, D_801517C0->ot, 12, thundg2_packet);
    thundg2_shadow_matrix.t[0] = t->pos.vx;
    thundg2_shadow_matrix.t[1] = 0;
    thundg2_shadow_matrix.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &thundg2_shadow_matrix, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    thundg2_shadow_draw.shade = thundg2_rock_draw.shade;
    thundg2_packet = battle_draw_part(&thundg2_shadow_draw, &D_801517C0->tail[2], 1, thundg2_packet);
    if (D_80062D98)
        return;
    if (t->state > 0 && ++t->frame >= 4) {
        t->state = -1;
        return;
    }
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    t->vel.vy += 30;
    if (t->pos.vy > 0) {
        t->pos.vy = -t->pos.vy;
        t->vel.vy = -t->vel.vy / 4;
        t->vel.vx >>= 1;
        t->vel.vz >>= 1;
        t->state++;
        t->spin[0] >>= 1;
        t->spin[1] >>= 1;
        t->spin[2] >>= 1;
    }
    t->rot[0] += t->spin[0];
    t->rot[1] += t->spin[1];
    t->rot[2] += t->spin[2];
}

/* The glow over the screen: two flipbooks of two frames, flipped side to side every 4 frames; fades in over 4
 * frames, holds 15, fades out over 4. */
void thundg2_glow_task(void)
{
    Thundg2Part *t = (Thundg2Part *)&D_80162978[D_8015169C];
    int f;

    f = t->frame & 7;
    if (f < 4) {
        thundg2_glow_matrix.m[0][0] = 0x1800;
    } else {
        f -= 4;
        thundg2_glow_matrix.m[0][0] = -0x1800;
    }
    if (f < 2)
        thundg2_glow_sprites.data = thundg2_glow_flipbook0;
    else
        thundg2_glow_sprites.data = thundg2_glow_flipbook1;
    thundg2_glow_sprites.frame = f & 1;
    f = t->frame;
    if (f < 4) {
        thundg2_glow_sprites.col.c.r = thundg2_glow_sprites.col.c.g = thundg2_glow_sprites.col.c.b = f << 5;
    } else if ((f -= 4) < 15) {
        thundg2_glow_sprites.col.c.r = thundg2_glow_sprites.col.c.g = thundg2_glow_sprites.col.c.b = 0x80;
    } else if ((f -= 15) < 4) {
        thundg2_glow_sprites.col.c.r = thundg2_glow_sprites.col.c.g = thundg2_glow_sprites.col.c.b = -(f << 7) / 4 + 0x80;
    } else {
        t->state = -1;
        return;
    }
    thundg2_glow_matrix.t[2] = ReadGeomScreen() * 8;
    SetRotMatrix(&thundg2_glow_matrix);
    SetTransMatrix(&thundg2_glow_matrix);
    thundg2_packet = battle_draw_sprite_set(&thundg2_glow_sprites, &D_801517C0->tail[5], 3, thundg2_packet);
    if (!D_80062D98)
        t->frame++;
}

/* A puff of smoke: its flipbook once through, a frame every 256th of the frame count. */
void thundg2_smoke_task(void)
{
    Thundg2Part *t = (Thundg2Part *)&D_80162978[D_8015169C];

    thundg2_smoke_sprites.frame = t->frame >> 8;
    battle_place_scaled(&t->pos, 0x3000, 0);
    thundg2_packet = battle_draw_sprite_set(&thundg2_smoke_sprites, D_801517C0->ot, 12, thundg2_packet);
    if (D_80062D98)
        return;
    t->frame += 0x100;
    if (t->frame >> 8 >= thundg2_smoke_frames)
        t->state = -1;
}

/* The flash at the floor: grows, holds 8 frames, fades over 8. */
void thundg2_flash_task(void)
{
    Thundg2Part *t = (Thundg2Part *)&D_80162978[D_8015169C];
    MATRIX m;
    int f = t->frame;
    int size;

    if (f < 8) {
        thundg2_flash_draw.shade = 0x80;
    } else if ((f -= 8) < 8) {
        thundg2_flash_draw.shade = -(f << 7) / 8 + 0x80;
    } else {
        t->state = -1;
        return;
    }
    size = t->frame * 9 << 7;
    thundg2_flash_matrix.m[0][0] = thundg2_flash_matrix.m[2][1] = size;
    thundg2_flash_matrix.m[1][2] = -size;
    thundg2_flash_matrix.t[0] = t->pos.vx;
    thundg2_flash_matrix.t[1] = t->pos.vy;
    thundg2_flash_matrix.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &thundg2_flash_matrix, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    thundg2_packet = battle_draw_part(&thundg2_flash_draw, D_801517C0->ot, 12, thundg2_packet);
    if (!D_80062D98)
        t->frame++;
}

/* Darkens the screen; every 4th frame from 6 to 25 a bolt with three rocks and a flash; the hits at 40; smoke at
 * each target from 24 to 27; the glow at 36; back at 68. */
void thundg2_main_task(void)
{
    Thundg2Part *t = (Thundg2Part *)&D_80162978[D_8015169C];
    Thundg2Part *p;
    Thundg2Rock *r;
    MATRIX unused_m; /* declared and never used: the game's frame has room for them */
    VECTOR unused_v;
    int i, j;

    if (D_80062D98)
        return;
    if (!t->frame) {
        D_800F5B70 = 0;
        D_800F5B71 = 0;
        D_800F5B72 = 0;
        battle_ease_start(0x800, 4);
    }
    if (t->frame >= 6 && t->frame < 26 && !((t->frame - 6) & 3)) {
        p = (Thundg2Part *)&D_80162978[battle_task_start(thundg2_bolt_task)];
        p->pos.vx = thundg2_middle.vx + rand() % 3000 * 2 - 3000;
        p->pos.vy = 0;
        p->pos.vz = thundg2_middle.vz + rand() % 1500 * 2 - 1500;
        for (i = 0; i < 3; i++) {
            r = (Thundg2Rock *)&D_80162978[battle_task_start(thundg2_rock_task)];
            r->pos = p->pos;
            r->vel.vx = rand() % 200 - 100;
            r->vel.vy = -(rand() % 200 + 200);
            r->vel.vz = rand() % 200 - 100;
            r->spin[0] = rand() % 10 - 5;
            r->spin[1] = rand() % 20 - 10;
            r->spin[2] = rand() % 40 - 20;
            r->scale = rand() % 9216 + 0x400;
            r->state = 0;
        }
        ((Thundg2Part *)&D_80162978[battle_task_start(thundg2_flash_task)])->pos = p->pos;
    }
    if (t->frame == 40) {
        for (i = 0; i < 10; i++) {
            if (thundg2_targets >> i & 1)
                battle_queue_target_hit(i);
        }
    }
    if (t->frame >= 24 && t->frame < 28) {
        for (i = 0; i < 1; i++) {
            for (j = 0; j < 10; j++) {
                if (!(thundg2_targets >> j & 1))
                    continue;
                p = (Thundg2Part *)&D_80162978[battle_task_start(thundg2_smoke_task)];
                battle_bone_position(j, D_801518E4[j].bone[0], &p->pos);
                p->pos.vx += rand() % 2400 - 1200;
                p->pos.vy += rand() % 2400 - 1200;
                p->pos.vz += rand() % 2400 - 1200;
            }
        }
    }
    if (t->frame == 36)
        battle_task_start(thundg2_glow_task);
    if (t->frame == 68) {
        battle_ease_start(0, 4);
        if (t->frame == 68)
            t->state = -1;
    }
    t->frame++;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void thundg2_flip_task(void)
{
    Thundg2Part *t = (Thundg2Part *)&D_80162978[D_8015169C];

    thundg2_packet = !t->frame ? thundg2_packets : thundg2_tim;
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void thundg2_begin(int targets, int arg)
{
    Thundg2Part *t;

    if (!D_801517BC)
        battle_queue_tim(thundg2_tim, 0, 0, 0);
    battle_task_start(thundg2_flip_task);
    thundg2_targets = targets;
    battle_targets_middle(targets, &thundg2_middle);
    t = (Thundg2Part *)&D_80162978[battle_task_start(thundg2_main_task)];
    t->attacker = D_800FA6D4;
    t->arg = arg;
    battle_sound(0x20, 0x40, 0x56);
}
