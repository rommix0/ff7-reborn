/* MAGIC/TSOL.BIN: 0x801B0000-0x801B0760, then the summoned model's sections, a sprite, its tables, the two packet
 * buffers and its globals to 0x801CDC0C. The model stands 330 past the attacker, turned to the targets' middle, and
 * steps toward them from frame 26 to 38 (sound 0xCC on three of the steps); on frame 58 six flashes burst ahead of it
 * (sound 0x1C6) and on frame 60 the targets are hit. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* A sprite as battle_draw_sprite draws it (battle_scene.c's BattleSprite, its texture corner and size as bytes). */
typedef struct {
    unsigned int xy;
    unsigned char u, v, w, h;
    unsigned int rgbc;
    unsigned int tpage_clut;
} BattleSprite;

/* The model: where it stands (pos.pad its turn) and its step a frame. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short dx, padE;
    short dz;
} TsolModel;

MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
POLY_FT4 *battle_draw_sprite(BattleSprite *s, unsigned int *ot, int shift, POLY_FT4 *p);
BattleHitRequest *battle_new_hit_request(int kind);
void battle_effect_at_bone(int actor, int effect);
int battle_pan_of(SVECTOR *v);
int rand(void);
int ratan2(int y, int x);
int rsin(int a);
int rcos(int a);

typedef struct {
    int count;
    int offsets[0];
} BattleSections;

extern BattleSections tsol_model; /* the summoned model */
extern BattleSprite tsol_flash_sprite;   /* a flash */
extern int tsol_flash_state[6];         /* each flash: 0 done, 1 waiting, else its frame (<< 5) and frames shown */
extern int tsol_flash_x[6];         /* each flash's x, ahead of the model */
extern MATRIX tsol_flash_matrix;         /* a flash's place in the model's space */
extern unsigned char tsol_packets1[], tsol_packets2[]; /* the packets of the two frames */
extern void *tsol_packet;          /* the next free packet */
extern int *tsol_flip;           /* the flip task's record */
extern int tsol_targets;            /* the targets */
extern int tsol_attacker;            /* the attacker */
extern SVECTOR tsol_middle;        /* the targets' middle */
extern SVECTOR tsol_from;        /* the attacker's place */
extern MATRIX tsol_place;         /* the model's place and turn */
extern MATRIX tsol_place_view;         /* the same, in the camera's space */
extern SVECTOR D_80153D20;        /* BATTLE.X's: the summoned model's place */

void tsol_begin(int targets, int attacker);

/* Points the packets at the buffer of the frame being built; ends when it's the last task running. */
void tsol_flip_task(void)
{
    tsol_packet = !D_800F8368 ? tsol_packets1 : tsol_packets2;
    if (D_80162080 < 2)
        *tsol_flip = -1;
}

BattleSections *tsol_start(int targets, int attacker)
{
    tsol_begin(targets, attacker);
    return &tsol_model;
}

/* The flashes: each waits a random frame or two, then shows a random one of 6 frames for 2 frames. */
void tsol_flash_task(void)
{
    TsolModel *t = (TsolModel *)&D_80162978[D_8015169C];
    MATRIX m;
    int i, r;

    CompMatrix(&D_800FA63C.m, &tsol_place, &tsol_place_view);
    for (i = 0; i < 6; i++) {
        if (!tsol_flash_state[i])
            continue;
        if (tsol_flash_state[i] == 1) {
            r = rand();
            if (r == r / 2 * 2 && t->frame < 3)
                continue;
            tsol_flash_state[i] = (rand() % 6 + 1) << 5;
            continue;
        }
        tsol_flash_sprite.u = tsol_flash_state[i] & 0xF0;
        tsol_flash_matrix.t[0] = tsol_flash_x[i];
        tsol_flash_matrix.t[1] = -50;
        tsol_flash_matrix.t[2] = -110;
        CompMatrix(&tsol_place_view, &tsol_flash_matrix, &m);
        SetRotMatrix(&tsol_flash_matrix);
        SetTransMatrix(&m);
        tsol_packet = battle_draw_sprite(&tsol_flash_sprite, D_801517C0->ot, 12, tsol_packet);
        if (!D_80062D98)
            tsol_flash_state[i]++;
        if ((tsol_flash_state[i] & 0xF) >= 2)
            tsol_flash_state[i] = 0;
    }
    if (t->frame >= 4)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

/* The model's steps, sounds and hits. */
void tsol_model_task(void)
{
    TsolModel *t;
    BattleHitRequest *r;
    int i, bit;

    if (D_80062D98)
        return;
    t = (TsolModel *)&D_80162978[D_8015169C];
    if (t->frame == 4) {
        r = battle_new_hit_request(1);
        *(SVECTOR *)&r->x4 = t->pos;
        r->x10 = t->pos.pad;
    }
    if (t->frame >= 26 && t->frame <= 38) {
        D_80153D20.vx += t->dx;
        D_80153D20.vz += t->dz;
        tsol_place.t[0] = D_80153D20.vx;
        tsol_place.t[1] = 0;
        tsol_place.t[2] = D_80153D20.vz;
    }
    if (t->frame == 28 || t->frame == 33 || t->frame == 38)
        battle_sound(0x20, battle_pan_of(&D_80153D20), 0xCC);
    if (t->frame == 58) {
        battle_task_start(tsol_flash_task);
        battle_sound(0x20, battle_pan_of(&D_80153D20), 0x1C6);
    }
    if (t->frame == 70)
        battle_new_hit_request(2);
    if (t->frame == 60)
        for (i = 0; i < 10; i++) {
            bit = 1;
            if (tsol_targets & bit << i) {
                battle_queue_target_hit(i);
                battle_effect_at_bone(i, rand() % 2 << 8 | 0x29);
            }
        }
    if (t->frame >= 75)
        t->state = -1;
    t->frame++;
}

void tsol_setup_task(void);

/* Places the model 330 past the attacker, turned to the targets' middle, and its step; ends on its first frame. */
#ifdef NON_MATCHING
/* Two registers: the game keeps the attacker's place in s2 and the angle in s1, this C the other way round. */
void tsol_setup_task(void)
{
    BattleTask *tasks;
    TsolModel *t;
    SVECTOR rot;
    VECTOR scale;
    int a;

    D_80162978[D_8015169C].rocks.state = -1;
    battle_bone_position(tsol_attacker, D_801518E4[tsol_attacker].bone[0], &tsol_from);
    battle_targets_middle(tsol_targets, &tsol_middle);
    a = 0x800 - ratan2(tsol_from.vx - tsol_middle.vx, tsol_from.vz - tsol_middle.vz);
    tasks = D_80162978;
    t = (TsolModel *)&tasks[battle_task_start(tsol_model_task)];
    t->pos = tsol_from;
    t->pos.vx -= rsin(a) * 330 >> 12;
    t->pos.vy = 0;
    t->pos.vz += rcos(a) * 330 >> 12;
    t->pos.pad = 0x800 - a;
    t->dx = -(rsin(a) * 45 >> 12);
    t->dz = rcos(a) * 45 >> 12;
    rot.vx = 0;
    rot.vy = 0x800 - a;
    rot.vz = 0;
    RotMatrix(&rot, &tsol_place);
    scale.vx = scale.vy = scale.vz = 0x4000;
    ScaleMatrix(&tsol_place, &scale);
}
#else
INCLUDE_ASM("asm/magic/tsol/nonmatchings/tsol", tsol_setup_task);
#endif

void tsol_begin(int targets, int attacker)
{
    tsol_flip = (int *)&D_80162978[battle_task_start(tsol_flip_task)];
    battle_task_start(tsol_setup_task);
    tsol_targets = targets;
    tsol_attacker = attacker;
}
