/* MAGIC/HARRIER.BIN: 0x801B0000-0x801B0DD4, then its two shot models, texture, flipbooks and draw records, and the
 * two packet buffers. On each target (4 frames apart) a flash at the attacker's bone 6, then for 15 frames three
 * shots a frame spiral out of it toward the target's hit bone, explosions burst round the target from frame 5 to
 * 14, it is hit on 15, and debris is thrown up on 16 to 18. Effect 0x65 plays at the attacker.
 * GCC 2.6.3, ASPSX 2.21, -G0, its divide checked (--expand-div). */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    void *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* A flipbook's head, as battle_draw_sprite_set reads it. */
typedef struct {
    unsigned char pad0[4];
    int frames;
} BattleFlipbook;

/* Every task here: a target's (pos the attacker's bone 6, to the target's hit bone), a shot (moving by to), a burst
 * of kind (0 debris, moving by to; 1, 2 explosions). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR to;
    short pad14[3];
    short kind;
    short target;
} HarrierTask;

SVECTOR *RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
int rsin(int a);
int rcos(int a);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);

extern unsigned char D_800FA6D4; /* the actor acting */

extern unsigned char harrier_shot_model0[], harrier_shot_model1[]; /* the shot's two models */
extern unsigned char harrier_texture[]; /* the texture */
extern BattleFlipbook harrier_flash_book; /* the flash */
extern BattleSpriteSet harrier_flash_sprites;
extern SVECTOR harrier_flash_rot;
extern VECTOR harrier_flash_scale;
extern BattleSpriteSet harrier_burst_sprites; /* the bursts */
extern BattleFlipbook *harrier_burst_books[3]; /* their flipbooks, by kind */
extern short harrier_burst_scales[3]; /* their scales */
extern VECTOR harrier_shot_scale;
extern BattleDraw harrier_shot_draw; /* the shot */
extern SVECTOR harrier_shot_rot;
extern short harrier_debris_heading; /* a debris' heading */
extern unsigned char harrier_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *harrier_packet; /* the next free packet */
extern MATRIX harrier_aim; /* turned toward the last target, at the attacker's bone */

void harrier_begin(int targets, int attacker);

void harrier_start(int targets, int attacker)
{
    harrier_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void harrier_flip_task(void)
{
    HarrierTask *t = (HarrierTask *)&D_80162978[D_8015169C];

    harrier_packet = harrier_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* The flash at the attacker's bone, 20 frames. */
void harrier_flash_task(void)
{
    HarrierTask *t = (HarrierTask *)&D_80162978[D_8015169C];
    MATRIX m;

    RotMatrixYXZ(&harrier_flash_rot, &m);
    MulMatrix0(&harrier_aim, &m, &m);
    ScaleMatrix(&m, &harrier_flash_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    harrier_flash_sprites.frame = t->frame % harrier_flash_book.frames;
    harrier_packet = battle_draw_sprite_set(&harrier_flash_sprites, D_801517C0->ot, 12, harrier_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 20)
        t->state = -1;
}

/* A burst at pos through its flipbook; debris drifts by to. */
void harrier_burst_task(void)
{
    HarrierTask *t = (HarrierTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, harrier_burst_scales[t->kind], 0);
    harrier_burst_sprites.data = harrier_burst_books[t->kind];
    harrier_burst_sprites.frame = t->frame;
    harrier_packet = battle_draw_sprite_set(&harrier_burst_sprites, D_801517C0->ot, 12, harrier_packet);
    if (D_80062D98)
        return;
    if (!t->kind) {
        t->pos.vx += t->to.vx;
        t->pos.vy += t->to.vy;
        t->pos.vz += t->to.vz;
    }
    if (++t->frame >= harrier_burst_books[t->kind]->frames)
        t->state = -1;
}

/* A shot flying by to, 8 frames. */
void harrier_shot_task(void)
{
    HarrierTask *t = (HarrierTask *)&D_80162978[D_8015169C];
    MATRIX m, unused;

    RotMatrix(&harrier_shot_rot, &m);
    MulMatrix0(&harrier_aim, &m, &m);
    ScaleMatrix(&m, &harrier_shot_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    harrier_shot_draw.model = harrier_shot_model0;
    harrier_packet = battle_draw_part(&harrier_shot_draw, D_801517C0->ot, 12, harrier_packet);
    harrier_shot_draw.model = harrier_shot_model1;
    harrier_packet = battle_draw_part(&harrier_shot_draw, D_801517C0->ot, 12, harrier_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->to.vx;
    t->pos.vy += t->to.vy;
    t->pos.vz += t->to.vz;
    if (++t->frame == 8)
        t->state = -1;
}

/* A target's clock, 40 frames: the flash, the shots, the explosions, the hit on 15 and the debris. */
void harrier_main_task(void)
{
    HarrierTask *t = (HarrierTask *)&D_80162978[D_8015169C];
    HarrierTask *p;
    SVECTOR unused0, off, step, ahead;
    MATRIX unused;
    long flag;
    short i;
    int a;

    if (D_80062D98)
        return;
    if (!t->frame) {
        ahead.vx = 0;
        ahead.vy = 0;
        ahead.vz = 200;
        harrier_aim.t[0] = t->pos.vx;
        harrier_aim.t[1] = t->pos.vy;
        harrier_aim.t[2] = t->pos.vz;
        SetRotMatrix(&harrier_aim);
        SetTransMatrix(&harrier_aim);
        RotTransSV(&ahead, &t->pos, &flag);
        p = (HarrierTask *)&D_80162978[battle_task_start(harrier_flash_task)];
        p->pos.vx = t->pos.vx;
        p->pos.vy = t->pos.vy;
        p->pos.vz = t->pos.vz;
    }
    if (t->frame < 15) {
        harrier_aim.t[0] = t->pos.vx;
        harrier_aim.t[1] = t->pos.vy;
        harrier_aim.t[2] = t->pos.vz;
        SetRotMatrix(&harrier_aim);
        SetTransMatrix(&harrier_aim);
        step.vx = (t->to.vx - t->pos.vx) / 8;
        step.vy = (t->to.vy - t->pos.vy) / 8;
        step.vz = (t->to.vz - t->pos.vz) / 8;
        for (i = 0; i < 3; i++) {
            p = (HarrierTask *)&D_80162978[battle_task_start(harrier_shot_task)];
            a = i * 1365;
            off.vx = rcos(t->frame * 512 + a) >> 5;
            off.vy = rsin(t->frame * 512 + a) >> 5;
            off.vz = rand() % 100 - 50;
            RotTransSV(&off, &p->pos, &flag);
            p->to.vx = step.vx;
            p->to.vy = step.vy;
            p->to.vz = step.vz;
        }
    }
    if (t->frame >= 5 && t->frame < 15) {
        p = (HarrierTask *)&D_80162978[battle_task_start(harrier_burst_task)];
        battle_bone_position(t->target, D_801518E4[D_800FA6D4].bone[0], &p->pos);
        p->pos.vx += rand() % 800 - 400;
        p->pos.vy += rand() % 800 - 400;
        p->pos.vz += rand() % 800 - 400;
        p->kind = 1;
        p = (HarrierTask *)&D_80162978[battle_task_start(harrier_burst_task)];
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &p->pos);
        p->pos.vx += rand() % 800 - 400;
        p->pos.vy += rand() % 800 - 400;
        p->pos.vz += rand() % 800 - 400;
        p->kind = 2;
    }
    if (t->frame >= 16 && t->frame < 19) {
        for (i = 0; i < 2; i++) {
            p = (HarrierTask *)&D_80162978[battle_task_start(harrier_burst_task)];
            battle_bone_position(t->target, D_801518E4[t->target].bone[0], &p->pos);
            p->pos.vx += rand() % 800 - 400;
            p->pos.vy += rand() % 800 - 400;
            p->pos.vz += rand() % 800 - 400;
            harrier_debris_heading = rand() % 4096;
            p->to.vx = (unsigned)(rcos(harrier_debris_heading) * 25) >> 11;
            p->to.vz = (unsigned)(rsin(harrier_debris_heading) * 25) >> 11;
            p->to.vy = -rand() % 100;
            p->kind = 0;
        }
    }
    if (t->frame == 15)
        battle_queue_target_hit(t->target);
    if (++t->frame == 40)
        t->state = -1;
}

/* A target: its clock from the attacker's bone 6, aimed at the target's hit bone. */
void harrier_target(int target, int attacker)
{
    HarrierTask *t = (HarrierTask *)&D_80162978[battle_task_start(harrier_main_task)];
    SVECTOR d;

    battle_bone_position(attacker, D_801518E4[attacker].bone[6], &t->pos);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    t->target = target;
    d.vx = (t->to.vx - t->pos.vx) / 8;
    d.vy = (t->to.vy - t->pos.vy) / 8;
    d.vz = (t->to.vz - t->pos.vz) / 8;
    battle_look_matrix(&d, &harrier_aim);
}

void harrier_begin(int targets, int attacker)
{
    battle_task_start(harrier_flip_task);
    battle_queue_tim(harrier_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, harrier_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x65, attacker, 0x40);
}
