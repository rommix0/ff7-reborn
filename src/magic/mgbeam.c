/* MAGIC/MGBEAM.BIN: 0x801B0000-0x801B0A30, then its shot model, two textures, flipbooks, draw records and the two
 * packet buffers. HARRIER's run with a beam: on each target (4 frames apart) a flash 500 ahead of the attacker's bone
 * 6, then for 15 frames three shots a frame spiral out of it toward the target's hit bone, sparks burst round the
 * target from frame 9 to 27, it is hit on 15. Effect 0x65 plays at the attacker. GCC 2.6.3, ASPSX 2.21, -G0, its
 * divide checked (--expand-div). */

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

/* Every task here: a target's (pos the attacker's bone 6, to the target's hit bone), a shot (moving by to), a spark
 * (drawn dist nearer the camera). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR to;
    short scale, dist;
    short pad18[2];
    short target;
} MgbeamTask;

SVECTOR *RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
int rand(void);
int rsin(int a);
int rcos(int a);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);

extern unsigned char D_800FA6D4; /* the actor acting */

extern unsigned char mgbeam_texture2[], mgbeam_texture[]; /* the textures */
extern BattleFlipbook mgbeam_spark_book;      /* the sparks */
extern BattleFlipbook mgbeam_flash_book;      /* the flash */
extern BattleSpriteSet mgbeam_flash_sprites;     /* the flash */
extern SVECTOR mgbeam_flash_rot;             /* the flash's turn */
extern VECTOR mgbeam_flash_scale;              /* the flash's scale */
extern BattleSpriteSet mgbeam_spark_sprites;     /* the sparks */
extern VECTOR mgbeam_shot_scale;              /* the shot's scale */
extern BattleDraw mgbeam_shot_draw;          /* the shot */
extern SVECTOR mgbeam_shot_rot;             /* the shot's turn */
extern unsigned char mgbeam_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *mgbeam_packet;               /* the next free packet */
extern MATRIX mgbeam_aim;              /* turned toward the last target, at the attacker's bone */

void mgbeam_begin(int targets, int attacker);

void mgbeam_start(int targets, int attacker)
{
    mgbeam_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void mgbeam_flip_task(void)
{
    MgbeamTask *t = (MgbeamTask *)&D_80162978[D_8015169C];

    mgbeam_packet = mgbeam_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* The flash ahead of the attacker's bone, 20 frames. */
void mgbeam_flash_task(void)
{
    MgbeamTask *t = (MgbeamTask *)&D_80162978[D_8015169C];
    MATRIX m;

    RotMatrixYXZ(&mgbeam_flash_rot, &m);
    MulMatrix0(&mgbeam_aim, &m, &m);
    ScaleMatrix(&m, &mgbeam_flash_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    mgbeam_flash_sprites.frame = t->frame % mgbeam_flash_book.frames;
    mgbeam_packet = battle_draw_sprite_set(&mgbeam_flash_sprites, D_801517C0->ot, 12, mgbeam_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 20)
        t->state = -1;
}

/* A spark at pos through its flipbook. */
void mgbeam_spark_task(void)
{
    MgbeamTask *t = (MgbeamTask *)&D_80162978[D_8015169C];
    int frames;

    battle_place_scaled(&t->pos, 0x1000, t->dist);
    mgbeam_spark_sprites.frame = t->frame;
    mgbeam_packet = battle_draw_sprite_set(&mgbeam_spark_sprites, D_801517C0->ot, 12, mgbeam_packet);
    if (D_80062D98)
        return;
    frames = mgbeam_spark_book.frames;
    if (++t->frame >= frames)
        t->state = -1;
}

/* A shot flying by to, 7 frames. */
void mgbeam_shot_task(void)
{
    MgbeamTask *t = (MgbeamTask *)&D_80162978[D_8015169C];
    MATRIX m, unused;

    RotMatrix(&mgbeam_shot_rot, &m);
    MulMatrix0(&mgbeam_aim, &m, &m);
    ScaleMatrix(&m, &mgbeam_shot_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    mgbeam_packet = battle_draw_part(&mgbeam_shot_draw, D_801517C0->ot, 12, mgbeam_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->to.vx;
    t->pos.vy += t->to.vy;
    t->pos.vz += t->to.vz;
    if (++t->frame == 7)
        t->state = -1;
}

/* A target's clock, 40 frames: the flash, the shots, the sparks, the hit on 15. */
void mgbeam_main_task(void)
{
    MgbeamTask *t = (MgbeamTask *)&D_80162978[D_8015169C];
    MgbeamTask *p;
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
        ahead.vz = 500;
        mgbeam_aim.t[0] = t->pos.vx;
        mgbeam_aim.t[1] = t->pos.vy;
        mgbeam_aim.t[2] = t->pos.vz;
        SetRotMatrix(&mgbeam_aim);
        SetTransMatrix(&mgbeam_aim);
        RotTransSV(&ahead, &t->pos, &flag);
        p = (MgbeamTask *)&D_80162978[battle_task_start(mgbeam_flash_task)];
        p->pos.vx = t->pos.vx;
        p->pos.vy = t->pos.vy;
        p->pos.vz = t->pos.vz;
    }
    if (t->frame < 15) {
        mgbeam_aim.t[0] = t->pos.vx;
        mgbeam_aim.t[1] = t->pos.vy;
        mgbeam_aim.t[2] = t->pos.vz;
        SetRotMatrix(&mgbeam_aim);
        SetTransMatrix(&mgbeam_aim);
        step.vx = (t->to.vx - t->pos.vx) / 8;
        step.vy = (t->to.vy - t->pos.vy) / 8;
        step.vz = (t->to.vz - t->pos.vz) / 8;
        for (i = 0; i < 3; i++) {
            p = (MgbeamTask *)&D_80162978[battle_task_start(mgbeam_shot_task)];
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
    if (t->frame >= 9 && t->frame < 28) {
        p = (MgbeamTask *)&D_80162978[battle_task_start(mgbeam_spark_task)];
        battle_bone_position(t->target, D_801518E4[D_800FA6D4].bone[0], &p->pos);
        p->pos.vx += rand() % 800 - 400;
        p->pos.vy += rand() % 800 - 400;
        p->pos.vz += rand() % 800 - 400;
        p->scale = 0x3000;
        p->dist = -D_801518E4[D_800FA6D4].size;
    }
    if (t->frame == 15)
        battle_queue_target_hit(t->target);
    if (++t->frame == 40)
        t->state = -1;
}

/* A target: its clock from the attacker's bone 6, aimed at the target's hit bone. */
void mgbeam_target(int target, int attacker)
{
    MgbeamTask *t = (MgbeamTask *)&D_80162978[battle_task_start(mgbeam_main_task)];
    SVECTOR d;

    battle_bone_position(attacker, D_801518E4[attacker].bone[6], &t->pos);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    t->target = target;
    d.vx = (t->to.vx - t->pos.vx) / 8;
    d.vy = (t->to.vy - t->pos.vy) / 8;
    d.vz = (t->to.vz - t->pos.vz) / 8;
    battle_look_matrix(&d, &mgbeam_aim);
}

void mgbeam_begin(int targets, int attacker)
{
    battle_task_start(mgbeam_flip_task);
    battle_queue_tim(mgbeam_texture, 0, 0, 0);
    battle_queue_tim(mgbeam_texture2, 0, 0, 0);
    battle_each_target(targets, attacker, 4, mgbeam_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x65, attacker, 0);
}
