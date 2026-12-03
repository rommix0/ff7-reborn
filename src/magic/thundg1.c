/* MAGIC/THUNDG1.BIN: 0x801B0000-0x801B0F80, then its TIM, models and flipbooks. At each target the screen darkens,
 * a bolt flashes down, sparks and smoke rise from the floor, ten rocks fly up and bounce, and a blast ring spreads
 * along the floor; the hit lands at frame 8. Sound 0x46. GCC 2.6.3, ASPSX 2.21, -G0. */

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
} Thundg1Sprites;

/* A target's task, the bolt, a puff of smoke, the blast ring or the flash. */
typedef struct {
    short state;
    short frame; /* a puff's flipbook frame in its high byte */
    short target;
    short arg;
    SVECTOR pos;
    SVECTOR rot; /* the ring's */
    short dist; /* the bolt's, toward the camera */
} Thundg1Part;

/* A rock: bounces on the floor (state counts the bounces) and fades after the first. */
typedef struct {
    short state;
    short frame;
    SVECTOR pos;
    SVECTOR vel;
    unsigned char rot[4];
    unsigned char spin[4];
    short scale;
} Thundg1Rock;

void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
MATRIX *battle_place_under_camera(SVECTOR *pos, int dist, MATRIX *m);
void *battle_draw_sprite_set(Thundg1Sprites *set, unsigned int *ot, int shift, void *p);
void battle_ease_start(int to, int n);
void battle_start_sprite(SVECTOR *pos, short x, short y);

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the stage's far colour */
extern unsigned char thundg1_tim[]; /* the TIM */
extern unsigned char thundg1_bolt_flipbook[]; /* the bolt's flipbook */
extern int thundg1_smoke_frames; /* how many frames the smoke's flipbook has */
extern void *thundg1_packet; /* the next free packet */
extern MATRIX thundg1_bolt_matrix; /* the bolt's place; [0][0] its size */
extern BattleDraw thundg1_rock_draw; /* a rock */
extern BattleDraw thundg1_shadow_draw; /* a rock's shadow */
extern MATRIX thundg1_shadow_matrix; /* the shadow's place */
extern Thundg1Sprites thundg1_smoke_sprites; /* the smoke */
extern BattleDraw thundg1_ring_draw; /* the blast ring */
extern BattleDraw thundg1_flash_draw; /* the flash */
extern MATRIX thundg1_flash_matrix; /* the flash's place */
extern unsigned char thundg1_packets[2][0xE000]; /* the packets of this frame and the last */

void thundg1_begin(int targets, int arg);
void thundg1_ring_task(void);

void thundg1_start(int targets, int arg)
{
    thundg1_begin(targets, arg);
}

/* The bolt: a frame thin, then 8 frames wide and fading. */
void thundg1_bolt_task(void)
{
    Thundg1Sprites bolt = { thundg1_bolt_flipbook, 0x2E808080, 0, 0 };
    Thundg1Part *t = (Thundg1Part *)&D_80162978[D_8015169C];
    int f = t->frame;

    if (f < 0) {
        thundg1_bolt_matrix.m[0][0] = 0x100;
    } else if (f <= 0) {
        thundg1_bolt_matrix.m[0][0] = 0x2500;
    } else if ((f -= 1) < 8) {
        thundg1_bolt_matrix.m[0][0] = 0x2500;
        bolt.col.c.r = bolt.col.c.g = bolt.col.c.b = 0x80 - (f << 4);
    } else {
        t->state = -1;
        goto end;
    }
    battle_place_under_camera(&t->pos, t->dist, &thundg1_bolt_matrix);
    SetRotMatrix(&thundg1_bolt_matrix);
    SetTransMatrix(&thundg1_bolt_matrix);
    thundg1_packet = battle_draw_sprite_set(&bolt, D_801517C0->ot, 12, thundg1_packet);
    if (!D_80062D98)
        t->frame++;
end:;
}

/* A rock and its shadow. */
void thundg1_rock_task(void)
{
    Thundg1Rock *t = (Thundg1Rock *)&D_80162978[D_8015169C];
    MATRIX m;
    VECTOR scale;
    SVECTOR rot;

    if (t->state <= 0) {
        thundg1_rock_draw.flags = 0x80;
        thundg1_rock_draw.shade = 0;
    } else {
        thundg1_rock_draw.flags = 0x88;
        thundg1_rock_draw.shade = t->frame * 512;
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
    thundg1_packet = battle_draw_part(&thundg1_rock_draw, D_801517C0->ot, 12, thundg1_packet);
    thundg1_shadow_matrix.t[0] = t->pos.vx;
    thundg1_shadow_matrix.t[1] = 0;
    thundg1_shadow_matrix.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &thundg1_shadow_matrix, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    thundg1_shadow_draw.shade = thundg1_rock_draw.shade;
    thundg1_packet = battle_draw_part(&thundg1_shadow_draw, &D_801517C0->tail[2], 1, thundg1_packet);
    if (D_80062D98)
        return;
    if (t->state > 0 && ++t->frame >= 8) {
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

/* A puff of smoke: its flipbook once through, a frame every 256th of the frame count. */
void thundg1_smoke_task(void)
{
    Thundg1Part *t = (Thundg1Part *)&D_80162978[D_8015169C];

    thundg1_smoke_sprites.frame = t->frame >> 8;
    battle_place_scaled(&t->pos, 0x2000, 0);
    thundg1_packet = battle_draw_sprite_set(&thundg1_smoke_sprites, D_801517C0->ot, 12, thundg1_packet);
    if (D_80062D98)
        return;
    t->frame += 0x100;
    if (t->frame >> 8 >= thundg1_smoke_frames)
        t->state = -1;
}

/* The blast ring: grows for 23 frames through 16 frames of its texture, fading over the last 8. */
/* The texture's frame: the game masks it once and takes bit 0 of the masked copy, this C of the frame itself (4 lines). */
#ifdef NON_MATCHING
void thundg1_ring_task(void)
{
    Thundg1Part *t = (Thundg1Part *)&D_80162978[D_8015169C];
    MATRIX m;
    VECTOR scale;
    SVECTOR spin;
    short tex;
    int f;

    tex = t->frame & 0xF;
    thundg1_ring_draw.uv = (tex & 1) << 7 | (tex >> 1 & 3) << 14;
    thundg1_ring_draw.tpage = tex >> 3 | 0x20;
    scale.vx = scale.vy = scale.vz = t->frame * 5 * 2048 / 23;
    f = t->frame;
    if (f < 15) {
        thundg1_ring_draw.shade = 0x80;
    } else if ((f -= 15) < 8) {
        thundg1_ring_draw.shade = -(f << 7) / 8 + 0x80;
    } else {
        t->state = -1;
        return;
    }
    RotMatrixYXZ(&t->rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    thundg1_packet = battle_draw_part(&thundg1_ring_draw, D_801517C0->ot, 12, thundg1_packet);
    if (D_80062D98)
        return;
    t->rot.vx += 0;
    t->rot.vy += 0;
    t->rot.vz += 0;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/thundg1/nonmatchings/thundg1", thundg1_ring_task);
#endif

/* The flash at the floor: grows, holds 8 frames, fades over 8. */
void thundg1_flash_task(void)
{
    Thundg1Part *t = (Thundg1Part *)&D_80162978[D_8015169C];
    MATRIX m;
    int f = t->frame;
    int size;

    if (f < 8) {
        thundg1_flash_draw.shade = 0x80;
    } else if ((f -= 8) < 8) {
        thundg1_flash_draw.shade = -(f << 7) / 8 + 0x80;
    } else {
        t->state = -1;
        return;
    }
    size = t->frame * 3 << 9;
    thundg1_flash_matrix.m[0][0] = thundg1_flash_matrix.m[2][1] = size;
    thundg1_flash_matrix.m[1][2] = -size;
    thundg1_flash_matrix.t[0] = t->pos.vx;
    thundg1_flash_matrix.t[1] = t->pos.vy;
    thundg1_flash_matrix.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &thundg1_flash_matrix, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    thundg1_packet = battle_draw_part(&thundg1_flash_draw, D_801517C0->ot, 12, thundg1_packet);
    if (!D_80062D98)
        t->frame++;
}

/* A target: darkens the screen, then from frame 4 the bolt, rocks, smoke and the ring; the hit at 8, back at 34. */
void thundg1_target_task(void)
{
    Thundg1Part *t = (Thundg1Part *)&D_80162978[D_8015169C];
    Thundg1Part *p;
    Thundg1Rock *r;
    SVECTOR pos;
    int f, i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        battle_ease_start(0x800, 4);
        D_800F5B70 = 0;
        D_800F5B71 = 0;
        D_800F5B72 = 0;
    }
    f = t->frame - 4;
    if (f == 0) {
        p = (Thundg1Part *)&D_80162978[battle_task_start(thundg1_bolt_task)];
        p->pos.vx = t->pos.vx;
        p->pos.vy = 0;
        p->pos.vz = t->pos.vz;
        p->dist = -D_801518E4[t->target].size;
    }
    if (f == 4)
        battle_queue_target_hit(t->target);
    if (f == 2) {
        for (i = 0; i < 10; i++) {
            r = (Thundg1Rock *)&D_80162978[battle_task_start(thundg1_rock_task)];
            r->pos.vx = t->pos.vx;
            r->pos.vy = 0;
            r->pos.vz = t->pos.vz;
            r->vel.vx = rand() % 200 - 100;
            r->vel.vy = -(rand() % 200 + 200);
            r->vel.vz = rand() % 200 - 100;
            r->spin[0] = rand() % 40 - 20;
            r->spin[1] = rand() % 20 - 10;
            r->spin[2] = rand() % 10 - 5;
            r->scale = rand() % 7680 + 0x200;
            r->state = 0;
        }
    }
    if (f >= 0 && f < 16) {
        for (i = 0; i < 3; i++) {
            pos.vx = t->pos.vx + rand() % 1600 - 800;
            pos.vy = 0;
            pos.vz = t->pos.vz + rand() % 1600 - 800;
            battle_start_sprite(&pos, 0x3000, 0x3000);
        }
    }
    if (f > 0 && f < 16) {
        for (i = 0; i < 1; i++) {
            p = (Thundg1Part *)&D_80162978[battle_task_start(thundg1_smoke_task)];
            p->pos.vx = t->pos.vx + rand() % 2000 - 1000;
            p->pos.vy = t->pos.vy + rand() % 2000 - 1000;
            p->pos.vz = t->pos.vz + rand() % 2000 - 1000;
        }
    }
    if (f == 2) {
        p = (Thundg1Part *)&D_80162978[battle_task_start(thundg1_ring_task)];
        p->pos = t->pos;
        p->rot.vx = p->rot.vy = p->rot.vz = 0;
        p = (Thundg1Part *)&D_80162978[battle_task_start(thundg1_flash_task)];
        p->pos.vx = t->pos.vx;
        p->pos.vy = 0;
        p->pos.vz = t->pos.vz;
    }
    if (f == 30) {
        battle_ease_start(0, 4);
        t->state = -1;
    }
    t->frame++;
}

void thundg1_target(int target, int arg)
{
    Thundg1Part *t = (Thundg1Part *)&D_80162978[battle_task_start(thundg1_target_task)];

    t->target = target;
    t->arg = arg;
    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void thundg1_flip_task(void)
{
    Thundg1Part *t = (Thundg1Part *)&D_80162978[D_8015169C];

    thundg1_packet = thundg1_packets[t->frame];
    if (D_80162080 < 2)
        t->state = -1;
    t->frame ^= 1;
}

void thundg1_begin(int targets, int arg)
{
    battle_queue_tim(thundg1_tim, 0, 0, 0);
    battle_task_start(thundg1_flip_task);
    battle_each_target(targets, arg, 0, thundg1_target);
    battle_sound(0x20, 0x40, 0x46);
}
