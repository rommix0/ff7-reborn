/* MAGIC/HIWIND.BIN: 0x801B0000-0x801B0F2C, then its texture, sprite sets and their frame counts, the models' sections,
 * two models and their places, and past the file the packet buffers. The camera is held; from the attacker, high up,
 * rocks are thrown at the targets' middle (2 of every 3 frames over 60-89 and 102-131), each trailing a smoke puff a
 * frame and bursting at frame 10; a hit lands every 3 frames over 69-95 and 111-137; at 140 a ring grows over the
 * middle, the view flashes white and three sparkles a frame rise for 16 frames, and the targets are hit. Sounds 0x21B
 * at 53, 0x223 at 69 and 111, 0x7C at 140. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* Every task of the file: a rock's speed (vel.vy its rise, falling 60 a frame), a sparkle's turn. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
} HiwindTask;

void SetRotMatrix(MATRIX *m);
void SetTransMatrix(MATRIX *m);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
int rand(void);
int rsin(int a);
int rcos(int a);
void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void *battle_flash_view(int r, int g, int b); /* battle_scene.c says unsigned char: this file passes shorts unmasked */
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_square_matrix(MATRIX *m);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
BattleHitRequest *battle_new_hit_request(int kind);

extern void *D_80163C74; /* BATTLE.X's packet pointer */
extern unsigned char D_800FAFDC; /* set while the effect holds the battle's camera */
extern unsigned char D_801517F0[]; /* by hit: the actor */

extern unsigned char hiwind_tim[]; /* the texture (a TIM) */
extern int hiwind_smoke_frames; /* a smoke puff's frames */
extern int hiwind_sparkle_frames; /* a sparkle's frames */
extern int hiwind_burst_frames; /* a rock's burst's frames */
extern unsigned char hiwind_sections[]; /* the models' sections, handed back to BATTLE.X */
extern BattleSpriteSet hiwind_burst; /* a rock's burst */
extern short hiwind_flash_level; /* the flash's level */
extern BattleSpriteSet hiwind_sparkle; /* a sparkle */
extern VECTOR hiwind_sparkle_scale; /* a sparkle's scale */
extern BattleSpriteSet hiwind_smoke; /* a smoke puff */
extern VECTOR hiwind_rock_scale; /* a rock's scale */
extern BattleDraw hiwind_rock_draw; /* a rock */
extern SVECTOR hiwind_rock_rot; /* a rock's turn */
extern BattleDraw hiwind_ring_draw; /* the ring */
extern SVECTOR hiwind_ring_rot; /* the ring's turn */
extern VECTOR hiwind_ring_scale; /* the ring's scale */
extern short hiwind_next_hit; /* the next hit */
extern unsigned char hiwind_packets[2][0xC000]; /* the packets of this frame and the last */
extern POLY_FT4 *hiwind_packet; /* the next free packet */
extern short hiwind_targets; /* the targets */
extern SVECTOR hiwind_middle; /* their middle */

void hiwind_setup(int targets, int attacker);

void *hiwind_start(int targets, int attacker)
{
    hiwind_setup(targets, attacker);
    return hiwind_sections;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void hiwind_flip_task(void)
{
    HiwindTask *t = (HiwindTask *)&D_80162978[D_8015169C];

    hiwind_packet = (POLY_FT4 *)hiwind_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A rock's burst. */
void hiwind_burst_task(void)
{
    HiwindTask *s = (HiwindTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&s->pos, 0x3000, 0);
    hiwind_burst.frame = s->frame;
    hiwind_packet = battle_draw_sprite_set(&hiwind_burst, D_801517C0->ot, 12, hiwind_packet);
    if (D_80062D98)
        return;
    if (++s->frame >= hiwind_burst_frames)
        s->state = -1;
}

/* The view flashed white, fading 15 a frame; 16 frames. */
void hiwind_flash_task(void)
{
    HiwindTask *t = (HiwindTask *)&D_80162978[D_8015169C];

    D_80163C74 = battle_flash_view(hiwind_flash_level, hiwind_flash_level, hiwind_flash_level);
    if (D_80062D98)
        return;
    hiwind_flash_level -= 15;
    if (++t->frame == 16)
        t->state = -1;
}

/* A sparkle rising from the middle, square to the camera. */
void hiwind_sparkle_task(void)
{
    HiwindTask *t = (HiwindTask *)&D_80162978[D_8015169C];
    MATRIX m, out;

    RotMatrixYXZ(&t->vel, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &out);
    battle_square_matrix(&out);
    ScaleMatrix(&out, &hiwind_sparkle_scale);
    SetRotMatrix(&out);
    SetTransMatrix(&out);
    hiwind_sparkle.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&hiwind_sparkle, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame == hiwind_sparkle_frames)
        t->state = -1;
}

/* Three sparkles a frame round the middle, 1000 out, for 16 frames. */
void hiwind_sparkles_task(void)
{
    HiwindTask *t = (HiwindTask *)&D_80162978[D_8015169C];
    HiwindTask *s;
    short i, a;

    if (D_80062D98)
        return;
    for (i = 0; i < 3; i++) {
        a = rand() % 4096;
        s = (HiwindTask *)&D_80162978[battle_task_start(hiwind_sparkle_task)];
        s->pos.vx = hiwind_middle.vx;
        s->pos.vy = hiwind_middle.vy;
        s->pos.vz = hiwind_middle.vz;
        s->pos.vx += rsin(a) * 1000 >> 12;
        s->pos.vz += rcos(a) * 1000 >> 12;
        s->vel.vx = -500 - rand() % 500;
        s->vel.vy = a;
        s->vel.vz = 0;
    }
    if (++t->frame == 16)
        t->state = -1;
}

/* A smoke puff a rock leaves, from its frame 2: bright, then dim. */
void hiwind_smoke_task(void)
{
    HiwindTask *t = (HiwindTask *)&D_80162978[D_8015169C];
    unsigned char grey;

    if (t->frame >= 2) {
        battle_place_scaled(&t->pos, 0x1C00, 0);
        hiwind_smoke.frame = t->frame - 2;
        grey = 0x20;
        if (t->frame == 2)
            grey = 0x80;
        hiwind_smoke.r = hiwind_smoke.g = hiwind_smoke.b = grey;
        hiwind_packet = battle_draw_sprite_set(&hiwind_smoke, D_801517C0->ot, 12, hiwind_packet);
    }
    if (D_80062D98)
        return;
    if (++t->frame == hiwind_smoke_frames + 2)
        t->state = -1;
}

/* A rock flying along vel, falling, a smoke puff a frame; it bursts at frame 10. */
void hiwind_rock_task(void)
{
    HiwindTask *t = (HiwindTask *)&D_80162978[D_8015169C];
    HiwindTask *s;
    MATRIX m, look, out;

    battle_look_matrix(&t->vel, &look);
    RotMatrixYXZ(&hiwind_rock_rot, &m);
    MulMatrix0(&look, &m, &m);
    ScaleMatrix(&m, &hiwind_rock_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &out);
    SetRotMatrix(&out);
    SetTransMatrix(&out);
    SetFarColor(0, 0, 0);
    hiwind_packet = (POLY_FT4 *)battle_draw_part(&hiwind_rock_draw, D_801517C0->ot, 12, (unsigned int *)hiwind_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    t->vel.vy -= 60;
    s = (HiwindTask *)&D_80162978[battle_task_start(hiwind_smoke_task)];
    s->pos.vx = t->pos.vx;
    s->pos.vy = t->pos.vy;
    s->pos.vz = t->pos.vz;
    if (++t->frame == 10) {
        s = (HiwindTask *)&D_80162978[battle_task_start(hiwind_burst_task)];
        s->pos.vx = t->pos.vx;
        s->pos.vy = t->pos.vy;
        s->pos.vz = t->pos.vz;
        t->state = -1;
    }
}

/* The ring over the middle, shrinking from 20 times to nothing over 20 frames. */
void hiwind_ring_task(void)
{
    HiwindTask *t = (HiwindTask *)&D_80162978[D_8015169C];
    MATRIX m, out;

    RotMatrix(&hiwind_ring_rot, &m);
    hiwind_ring_scale.vx = hiwind_ring_scale.vz = (20 - t->frame) * 1600;
    ScaleMatrix(&m, &hiwind_ring_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &out);
    SetRotMatrix(&out);
    SetTransMatrix(&out);
    SetFarColor(0, 0, 0);
    hiwind_packet = (POLY_FT4 *)battle_draw_part(&hiwind_ring_draw, D_801517C0->ot, 12, (unsigned int *)hiwind_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 20)
        t->state = -1;
}

/* The effect's clock, 170 frames, from high over the attacker. */
void hiwind_clock_task(void)
{
    HiwindTask *t = (HiwindTask *)&D_80162978[D_8015169C];
    HiwindTask *s;
    BattleHitRequest *r;
    SVECTOR unused0, at;
    MATRIX unused1;
    short a, i;

    if (D_80062D98)
        return;
    if (t->frame == 53) {
        snd_request.id = 0x29;
        snd_request.arg[0] = 0x40;
        snd_request.arg[1] = 0x21B;
        snd_submit_request();
    }
    if (t->frame == 69 || t->frame == 111) {
        snd_request.id = 0x28;
        snd_request.arg[0] = 0x40;
        snd_request.arg[1] = 0x223;
        snd_submit_request();
    }
    if ((t->frame >= 60 && t->frame < 90) || (t->frame >= 102 && t->frame < 132)) {
        if (t->frame % 3) {
            s = (HiwindTask *)&D_80162978[battle_task_start(hiwind_rock_task)];
            s->pos.vx = t->pos.vx;
            s->pos.vy = t->pos.vy;
            s->pos.vz = t->pos.vz;
            a = rand() % 4096;
            s->pos.vx += rsin(a) * 1000 >> 12;
            s->pos.vz += rcos(a) * 1000 >> 12;
            at.vx = hiwind_middle.vx;
            at.vy = hiwind_middle.vy;
            at.vz = hiwind_middle.vz;
            if (!(rand() % 3)) {
                a = rand() % 4096;
                at.vx += rsin(a) * 4000 >> 12;
                at.vz += rcos(a) * 4000 >> 12;
            } else {
                at.vx += rand() % 3000 - 1500;
                at.vz += rand() % 3000 - 1500;
            }
            s->vel.vx = (at.vx - s->pos.vx) / 10;
            s->vel.vy = 600;
            s->vel.vz = (at.vz - s->pos.vz) / 10;
        }
    }
    if ((t->frame >= 69 && t->frame < 96) || (t->frame >= 111 && t->frame < 138)) {
        if (!(t->frame % 3)) {
            r = battle_new_hit_request(10);
            r->actor = D_801517F0[hiwind_next_hit];
            r->x10 = hiwind_next_hit;
            hiwind_next_hit++;
        }
    }
    if (t->frame == 140) {
        s = (HiwindTask *)&D_80162978[battle_task_start(hiwind_ring_task)];
        s->pos.vx = hiwind_middle.vx;
        s->pos.vy = hiwind_middle.vy;
        s->pos.vz = hiwind_middle.vz;
        battle_task_start(hiwind_flash_task);
        battle_task_start(hiwind_sparkles_task);
        snd_request.id = 0x28;
        snd_request.arg[0] = 0x40;
        snd_request.arg[1] = 0x7C;
        snd_submit_request();
    }
    if (t->frame == 140) {
        for (i = 0; i < 10; i++)
            if (hiwind_targets >> i & 1)
                battle_queue_target_hit(i);
    }
    if (++t->frame == 170) {
        D_800FAFDC = 0;
        t->state = -1;
    }
}

/* Holds the camera; the clock starts 4000 up over the attacker, the targets' middle found. */
#ifdef NON_MATCHING
/* Addressing: the game folds the attacker's position into one base register and loads x, y, z off it; this C
 * builds each address on its own (pointer, field and struct-copy forms tried). */
void hiwind_setup(int targets, int attacker)
{
    HiwindTask *t;

    battle_task_start(hiwind_flip_task);
    battle_queue_tim(hiwind_tim, 0, 0, 0);
    hiwind_targets = targets;
    t = (HiwindTask *)&D_80162978[battle_task_start(hiwind_clock_task)];
    battle_targets_middle(targets, &hiwind_middle);
    t->pos.vx = D_801518E4[attacker].node.pos.vx;
    t->pos.vy = D_801518E4[attacker].node.pos.vy;
    t->pos.vz = D_801518E4[attacker].node.pos.vz;
    D_800FAFDC = 1;
    t->pos.vy = -4000;
}
#else
INCLUDE_ASM("asm/magic/hiwind/nonmatchings/hiwind", hiwind_setup);
#endif
