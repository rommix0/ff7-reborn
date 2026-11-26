/* MAGIC/DEBUCHO.BIN: the camera script's switch tables to 0x801B0040, the code to 0x801B1E80, then its texture,
 * models, sprites, scripts and tables to 0x801C4248 (bss after); the entry gives back a model file. Probably the Fat
 * Chocobo: in the targets' middle, facing the attacker's side, one of two camera scripts runs; a flat model (its
 * shadow, by its x/z-only scale) spreads and darkens, actor 3 drops for 15 frames from frame 31 while the screen goes
 * black, then a second model swells and fades, dust bursts out and the camera shakes; actor 3 fades out from 76; hit
 * requests on 30 and 90, the targets' hits on 91. Sounds 0x1FB-0x1FD. GCC 2.6.3, ASPSX 2.21, -G0, divides checked
 * (--expand-div). */

#include "magic.h"

/* A flipbook as battle_draw_sprite_set draws it (BATTLE.X's). */
typedef struct {
    unsigned char *data;
    unsigned int rgbc;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

/* The camera script's task: its words at pc. */
typedef struct {
    short state, frame;
    short pad4[4];
    short *pc;
    MATRIX *space; /* what the points are placed under, or none */
    short actor; /* word 6's actor 0 */
} DebuchoCamera;

/* The eye or the point it looks at (debucho_eye, debucho_look), as the camera script drives it. */
typedef struct {
    short op; /* the word running; 8 not driven */
    short frames; /* left of it */
    int dist, step; /* word 3: from the other point; word 5: the ease, 0-0x1000 */
    short actor, bone; /* hung on, -1 none */
    SVECTOR pos;
    SVECTOR base; /* word 4: the acceleration */
    SVECTOR vel;
} DebuchoCamPoint;

/* A sprite bursting out: at pos, moving by vel, which slows across and speeds up and down. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short vx, vy, vz;
    short pad12;
    short scale;
} DebuchoSpark;

/* libgpu's TILE. */
typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    short w, h;
} DebuchoTile;

extern unsigned char debucho_tim[]; /* the texture (a TIM) */
extern unsigned char debucho_model_file[]; /* the model file the entry gives back */
extern MATRIX debucho_frame; /* the effect's frame: the targets' middle, turned to face the attacker's side */
extern SVECTOR debucho_turn; /* its turn */
extern MATRIX debucho_scaled; /* debucho_place_scaled's */
extern short debucho_script_a[], debucho_script_b[]; /* the camera's two scripts */
extern BattleDraw debucho_shadow; /* the first model */
extern MATRIX debucho_shadow_scale; /* its scale */
extern MATRIX *debucho_shadow_matrix; /* its matrix (the scratchpad) */
extern BattleDraw debucho_wave; /* the second model */
extern MATRIX debucho_wave_scale; /* its scale */
extern MATRIX *debucho_wave_matrix; /* its matrix (the scratchpad) */
extern unsigned char *debucho_dust_frames[16]; /* the sprite's frames */
extern BattleSpriteSet debucho_dust; /* the sprite */
extern DebuchoTile debucho_flash_tiles[2]; /* the flash, one a frame */
extern int debucho_flash_which; /* which */
extern DebuchoCamPoint debucho_eye, debucho_look; /* the eye, the point it looks at */
extern DebuchoCamPoint *debucho_cam_point, *debucho_cam_other; /* the one a word drives, the other */
extern MATRIX debucho_frame_view; /* the effect's frame, in the camera's */
extern int debucho_targets; /* the targets */
extern short debucho_script_vars[]; /* the script's variables, from [1] */

extern BattleVec D_80158D00, D_801031E8; /* the camera's eye and the point it looks at */
extern unsigned char D_800F8380; /* flag 8 is set while the effect runs */

MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int VectorNormalS(VECTOR *v0, SVECTOR *v1);
VECTOR *ApplyRotMatrix(SVECTOR *v0, VECTOR *v1);
int SquareRoot0(int a);
int rsin(int a);
int rcos(int a);
void AddPrim(void *ot, void *p);
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
BattleHitRequest *battle_new_hit_request(int kind);
void *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, void *p);

void debucho_camera_task(void);
void debucho_wave_task(void);
void debucho_begin(int targets, int attacker);

/* The entry BATTLE.X calls: gives back the model file. */
unsigned char *debucho_start(int targets, int attacker)
{
    debucho_begin(targets, attacker);
    return debucho_model_file;
}

/* battle_place_scaled in the effect's frame. */
MATRIX *debucho_place_scaled(SVECTOR *pos, short scale, int dist)
{
    VECTOR n;
    long flag;

    debucho_scaled.m[0][0] = debucho_scaled.m[1][1] = debucho_scaled.m[2][2] = scale;
    SetRotMatrix(&debucho_frame_view);
    SetTransMatrix(&debucho_frame_view);
    RotTrans(pos, (VECTOR *)debucho_scaled.t, &flag);
    if (dist) {
        VectorNormal((VECTOR *)debucho_scaled.t, &n);
        debucho_scaled.t[0] += dist * n.vx >> 12;
        debucho_scaled.t[1] += dist * n.vy >> 12;
        debucho_scaled.t[2] += dist * n.vz >> 12;
    }
    SetRotMatrix(&debucho_scaled);
    SetTransMatrix(&debucho_scaled);
    return &debucho_scaled;
}

/* The script's next word: below zero, one of the variables. */
int debucho_script_word(short **pc)
{
    int v = *(*pc)++;

    if (v < 0)
        v = debucho_script_vars[-v];
    return v;
}

/* Runs the camera script: the eye and the point it looks at each follow their own words (bit 0x40 picks the eye), each
 * word lasting its frames; with a frame of reference (x10) both are placed under it, else taken as they are. Words:
 * 0/8 wait, 1 place, 2 glide, 3 swing about the other point, 4 accelerate, 5 ease (a double sine), 6 hang on an
 * actor's bone, 7 let go. */
void debucho_camera_task(void)
{
    DebuchoCamera *t = (DebuchoCamera *)&D_80162978[D_8015169C];
    SVECTOR *d = (SVECTOR *)0x1F800000;
    SVECTOR *p = (SVECTOR *)0x1F800008;
    VECTOR *v = (VECTOR *)0x1F800010;
    long unused[64]; /* the game's frame has these 256 bytes, which nothing touches */
    long flag;
    unsigned short op;
    int i, s;

    if (D_80062D98)
        goto place;
    if (!t->frame) {
        debucho_look.actor = debucho_eye.actor = -1;
        debucho_eye.frames = 0;
        debucho_look.frames = 0;
        t->frame = 1;
    }
    while (!debucho_eye.frames || !debucho_look.frames) {
        op = *t->pc++;
        if (op & 0x40) {
            debucho_cam_point = &debucho_eye;
            debucho_cam_other = &debucho_look;
        } else {
            debucho_cam_point = &debucho_look;
            debucho_cam_other = &debucho_eye;
        }
        debucho_cam_point->op = op & 0xFF3F;
        switch ((short)(op & 0xFF3F)) {
        case 1:
            debucho_cam_point->pos.vx = *t->pc++;
            debucho_cam_point->pos.vy = *t->pc++;
            debucho_cam_point->pos.vz = *t->pc++;
            break;
        case 2:
            debucho_cam_point->frames = debucho_script_word(&t->pc);
            debucho_cam_point->vel.vx = (*t->pc++ - debucho_cam_point->pos.vx) / debucho_cam_point->frames;
            debucho_cam_point->vel.vy = (*t->pc++ - debucho_cam_point->pos.vy) / debucho_cam_point->frames;
            debucho_cam_point->vel.vz = (*t->pc++ - debucho_cam_point->pos.vz) / debucho_cam_point->frames;
            break;
        case 3:
            d->vx = debucho_cam_other->pos.vx - debucho_cam_point->pos.vx;
            d->vy = debucho_cam_other->pos.vy - debucho_cam_point->pos.vy;
            d->vz = debucho_cam_other->pos.vz - debucho_cam_point->pos.vz;
            debucho_cam_point->dist = SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz);
            debucho_cam_point->base = debucho_cam_point->pos;
            debucho_cam_point->frames = debucho_script_word(&t->pc);
            d->vx = *t->pc++;
            d->vy = *t->pc++;
            d->vz = *t->pc++;
            debucho_cam_point->vel.vx = (d->vx - debucho_cam_point->pos.vx) / debucho_cam_point->frames;
            debucho_cam_point->vel.vy = (d->vy - debucho_cam_point->pos.vy) / debucho_cam_point->frames;
            debucho_cam_point->vel.vz = (d->vz - debucho_cam_point->pos.vz) / debucho_cam_point->frames;
            if (debucho_cam_other->op == 2) {
                p->vx = debucho_cam_other->pos.vx + debucho_cam_other->vel.vx * debucho_cam_other->frames;
                p->vy = debucho_cam_other->pos.vy + debucho_cam_other->vel.vy * debucho_cam_other->frames;
                p->vz = debucho_cam_other->pos.vz + debucho_cam_other->vel.vz * debucho_cam_other->frames;
            } else {
                p->vx = debucho_cam_other->pos.vx;
                p->vy = debucho_cam_other->pos.vy;
                p->vz = debucho_cam_other->pos.vz;
            }
            d->vx -= p->vx;
            d->vy -= p->vy;
            d->vz -= p->vz;
            debucho_cam_point->step = (SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz) - debucho_cam_point->dist) /
                               debucho_cam_point->frames;
            break;
        case 4:
            debucho_cam_point->frames = debucho_script_word(&t->pc);
            d->vx = *t->pc++ - debucho_cam_point->pos.vx;
            d->vy = *t->pc++ - debucho_cam_point->pos.vy;
            d->vz = *t->pc++ - debucho_cam_point->pos.vz;
            debucho_cam_point->base.vx = (d->vx - debucho_cam_point->vel.vx * debucho_cam_point->frames) * 2 /
                                  (debucho_cam_point->frames * debucho_cam_point->frames);
            debucho_cam_point->base.vy = (d->vy - debucho_cam_point->vel.vy * debucho_cam_point->frames) * 2 /
                                  (debucho_cam_point->frames * debucho_cam_point->frames);
            debucho_cam_point->base.vz = (d->vz - debucho_cam_point->vel.vz * debucho_cam_point->frames) * 2 /
                                  (debucho_cam_point->frames * debucho_cam_point->frames);
            break;
        case 5:
            debucho_cam_point->frames = debucho_script_word(&t->pc);
            debucho_cam_point->dist = 0;
            debucho_cam_point->base.vx = debucho_cam_point->pos.vx;
            debucho_cam_point->base.vy = debucho_cam_point->pos.vy;
            debucho_cam_point->base.vz = debucho_cam_point->pos.vz;
            debucho_cam_point->step = 0x1000 / debucho_cam_point->frames;
            debucho_cam_point->vel.vx = *t->pc++ - debucho_cam_point->pos.vx;
            debucho_cam_point->vel.vy = *t->pc++ - debucho_cam_point->pos.vy;
            debucho_cam_point->vel.vz = *t->pc++ - debucho_cam_point->pos.vz;
            break;
        case 6:
            if (!(debucho_cam_point->actor = *t->pc++))
                debucho_cam_point->actor = t->actor;
            debucho_cam_point->bone = *t->pc++;
            break;
        case 7:
            debucho_cam_point->actor = -1;
            break;
        case 0:
        case 8:
            debucho_cam_point->frames = debucho_script_word(&t->pc);
            break;
        default:
            t->state = -1;
            return;
        }
    }
    debucho_cam_point = &debucho_eye;
    debucho_cam_other = &debucho_look;
    for (i = 0; i < 2; i++) {
        switch (debucho_cam_point->op) {
        case 4:
            debucho_cam_point->vel.vx += debucho_cam_point->base.vx;
            debucho_cam_point->vel.vy += debucho_cam_point->base.vy;
            debucho_cam_point->vel.vz += debucho_cam_point->base.vz;
        case 2:
            debucho_cam_point->pos.vx += debucho_cam_point->vel.vx;
            debucho_cam_point->pos.vy += debucho_cam_point->vel.vy;
            debucho_cam_point->pos.vz += debucho_cam_point->vel.vz;
            break;
        case 3:
            debucho_cam_point->base.vx += debucho_cam_point->vel.vx;
            debucho_cam_point->base.vy += debucho_cam_point->vel.vy;
            debucho_cam_point->base.vz += debucho_cam_point->vel.vz;
            debucho_cam_point->dist += debucho_cam_point->step;
            v->vx = debucho_cam_other->pos.vx - debucho_cam_point->base.vx;
            v->vy = debucho_cam_other->pos.vy - debucho_cam_point->base.vy;
            v->vz = debucho_cam_other->pos.vz - debucho_cam_point->base.vz;
            VectorNormalS(v, d);
            debucho_cam_point->pos.vx = debucho_cam_other->pos.vx - (d->vx * debucho_cam_point->dist >> 12);
            debucho_cam_point->pos.vy = debucho_cam_other->pos.vy - (d->vy * debucho_cam_point->dist >> 12);
            debucho_cam_point->pos.vz = debucho_cam_other->pos.vz - (d->vz * debucho_cam_point->dist >> 12);
            break;
        case 5:
            s = debucho_cam_point->dist += debucho_cam_point->step;
            s = rsin(rsin(s / 4) / 4);
            debucho_cam_point->pos.vx = debucho_cam_point->base.vx + (debucho_cam_point->vel.vx * s >> 12);
            debucho_cam_point->pos.vy = debucho_cam_point->base.vy + (debucho_cam_point->vel.vy * s >> 12);
            debucho_cam_point->pos.vz = debucho_cam_point->base.vz + (debucho_cam_point->vel.vz * s >> 12);
            break;
        case 0:
        case 1:
            break;
        }
        debucho_cam_point->frames--;
        debucho_cam_point = &debucho_look;
        debucho_cam_other = &debucho_eye;
    }
place:
    if (t->space) {
        if (debucho_eye.op != 8) {
            SetRotMatrix(t->space);
            SetTransMatrix(t->space);
            if (debucho_eye.actor == -1) {
                RotTrans(&debucho_eye.pos, v, &flag);
                D_80158D00.x = v->vx;
                D_80158D00.y = v->vy;
                D_80158D00.z = v->vz;
            } else {
                ApplyRotMatrix(&debucho_eye.pos, v);
                if (debucho_eye.bone != -1) {
                    battle_bone_position(debucho_eye.actor, debucho_eye.bone, d);
                } else {
                    d->vx = D_801518E4[debucho_eye.actor].node.pos.vx;
                    d->vy = D_801518E4[debucho_eye.actor].node.pos.vy;
                    d->vz = D_801518E4[debucho_eye.actor].node.pos.vz;
                }
                D_80158D00.x = v->vx + d->vx;
                D_80158D00.y = v->vy + d->vy;
                D_80158D00.z = v->vz + d->vz;
                SetRotMatrix(t->space);
                SetTransMatrix(t->space);
            }
        }
        if (debucho_look.op == 8)
            return;
        if (debucho_look.actor == -1) {
            RotTrans(&debucho_look.pos, v, &flag);
            D_801031E8.x = v->vx;
            D_801031E8.y = v->vy;
            D_801031E8.z = v->vz;
        } else {
            ApplyRotMatrix(&debucho_look.pos, v);
            if (debucho_look.bone != -1) {
                battle_bone_position(debucho_look.actor, debucho_look.bone, d);
            } else {
                d->vx = D_801518E4[debucho_look.actor].node.pos.vx;
                d->vy = D_801518E4[debucho_look.actor].node.pos.vy;
                d->vz = D_801518E4[debucho_look.actor].node.pos.vz;
            }
            D_801031E8.x = v->vx + d->vx;
            D_801031E8.y = v->vy + d->vy;
            D_801031E8.z = v->vz + d->vz;
        }
    } else {
        if (debucho_eye.op != 8)
            *(SVECTOR *)&D_80158D00 = debucho_eye.pos;
        if (debucho_look.op != 8)
            *(SVECTOR *)&D_801031E8 = debucho_look.pos;
    }
}

void debucho_camera_start(short *pc, MATRIX *space, int actor)
{
    DebuchoCamera *t = (DebuchoCamera *)&D_80162978[battle_task_start(debucho_camera_task)];

    t->pc = pc;
    t->space = space;
    t->actor = actor;
}

/* The first model: grows wide over 45 frames as it fades in, holds 30, then fades out over 15. */
void debucho_shadow_task(void)
{
    BattleTask *t = &D_80162978[D_8015169C];
    int f;

    f = t->s.x2;
    if (f < 45) {
        f = (f << 12) / 45;
        debucho_shadow_scale.m[0][0] = debucho_shadow_scale.m[2][2] = (f * 0x6000 >> 12) + 0x1000;
        debucho_shadow.shade = 0x1000 - f;
    } else if ((f -= 45) < 30) {
        debucho_shadow_scale.m[0][0] = debucho_shadow_scale.m[2][2] = 0x6000;
        debucho_shadow.shade = 0;
    } else if ((f -= 30) < 15) {
        debucho_shadow_scale.m[0][0] = debucho_shadow_scale.m[2][2] = 0x6000;
        f = (f << 12) / 15;
        debucho_shadow.shade = f;
    } else {
        t->s.state = -1;
        return;
    }
    CompMatrix(&debucho_frame_view, &debucho_shadow_scale, debucho_shadow_matrix);
    SetRotMatrix(debucho_shadow_matrix);
    SetTransMatrix(debucho_shadow_matrix);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&debucho_shadow, &D_801517C0->tail[2], 0, D_80163C74);
    if (!D_80062D98)
        t->s.x2++;
}

/* The second model: grows over 15 frames, fading out from frame 10. */
#ifdef NON_MATCHING
/* Scheduling only: the game leaves the mult shadow empty; this C fills it with CompMatrix's arguments. */
void debucho_wave_task(void)
{
    BattleTask *t = &D_80162978[D_8015169C];
    int f;

    f = t->s.x2;
    if (f < 10)
        debucho_wave.shade = 0;
    else if ((f -= 10) >= 5) {
        t->s.state = -1;
        return;
    } else
        debucho_wave.shade = (f << 12) / 5;
    f = (t->s.x2 << 12) / 15;
    debucho_wave_scale.m[0][0] = debucho_wave_scale.m[1][1] = debucho_wave_scale.m[2][2] = (f * 0x5000 >> 12) + 0x1000;
    CompMatrix(&debucho_frame_view, &debucho_wave_scale, debucho_wave_matrix);
    SetRotMatrix(debucho_wave_matrix);
    SetTransMatrix(debucho_wave_matrix);
    D_80163C74 = battle_draw_part(&debucho_wave, &D_801517C0->ot[4095], 0, D_80163C74);
    if (!D_80062D98)
        t->s.x2++;
}
#else
INCLUDE_ASM("asm/magic/debucho/nonmatchings/debucho", debucho_wave_task);
#endif

/* A sprite bursting out for 16 frames. */
void debucho_dust_task(void)
{
    DebuchoSpark *t = (DebuchoSpark *)&D_80162978[D_8015169C];

    debucho_place_scaled(&t->pos, t->scale, 0);
    debucho_dust.data = debucho_dust_frames[t->frame];
    D_80163C74 = battle_draw_sprite_set(&debucho_dust, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= 16) {
        t->state = -1;
        return;
    }
    t->pos.vx += t->vx;
    t->pos.vy += t->vy;
    t->pos.vz += t->vz;
    t->vx = t->vx * 15 >> 4;
    t->vy = t->vy * 17 >> 4;
    t->vz = t->vz * 15 >> 4;
}

/* 15 sprites a frame for 6 frames, flung out round the middle and up. */
void debucho_dust_burst_task(void)
{
    BattleTask *t = &D_80162978[D_8015169C];
    DebuchoSpark *s;
    int i, a, r;

    if (D_80062D98)
        return;
    for (i = 0; i < 15; i++) {
        s = (DebuchoSpark *)&D_80162978[battle_task_start(debucho_dust_task)];
        a = rand() & 0xFFF;
        r = rand() % 200 + 100;
        s->pos.vx = (unsigned int)(rsin(a) * 875) >> 10;
        s->pos.vy = 0;
        s->pos.vz = (unsigned int)(rcos(a) * 875) >> 10;
        s->vx = r * rsin(a) >> 12;
        s->vy = -(rand() % 100 + 50);
        s->vz = r * rcos(a) >> 12;
        s->scale = rand() % 0x4000 + 0x4000;
    }
    if (++t->s.x2 >= 6)
        t->s.state = -1;
}

/* Shakes the camera up and down every other frame for 30 frames, less and less. */
void debucho_shake_task(void)
{
    BattleTask *t = &D_80162978[D_8015169C];
    int d;

    if (D_80062D98)
        return;
    if (!(t->s.x2 & 1)) {
        d = -(t->s.x2 * 500) / 30 + 500;
        D_801031E8.y -= d;
        D_80158D00.y -= d;
    }
    if (++t->s.x2 >= 30)
        t->s.state = -1;
}

/* Moves actor 3 (the model) down 666 a frame for 15 frames. */
void debucho_drop_task(void)
{
    BattleTask *t = &D_80162978[D_8015169C];

    if (D_80062D98)
        return;
    D_801518E4[3].node.pos.vy += 666;
    if (++t->s.x2 >= 15)
        t->s.state = -1;
}

/* Flashes the screen black for 12 frames: a tile at the back of the ordering table. */
void debucho_flash_task(void)
{
    BattleTask *t = &D_80162978[D_8015169C];

    AddPrim(&D_801517C0->ot[4095], &debucho_flash_tiles[debucho_flash_which]);
    debucho_flash_which ^= 1;
    if (D_80062D98)
        return;
    if (++t->s.x2 >= 12)
        t->s.state = -1;
}

/* The effect: the first model and the sounds on frame 1, the first hit request on 30, actor 3's drop and the flash
 * on 31, the second model, dust and shake on 46, actor 3 fading out from 76, a second hit request on 90, then the
 * targets' hits and the end. */
void debucho_main_task(void)
{
    BattleTask *t = &D_80162978[D_8015169C];
    BattleHitRequest *r;
    int f, i;

    CompMatrix(&D_800FA63C.m, &debucho_frame, &debucho_frame_view);
    if (D_80062D98)
        return;
    f = t->s.x2;
    if (f <= 0)
        ;
    else if ((f -= 1) < 15) {
        if (!f) {
            battle_task_start(debucho_shadow_task);
            battle_sound(0x22, 0x40, 0x1FB, 0x1FC, 0x1FD);
        }
    } else if ((f -= 15) < 15) {
        if (f == 14) {
            r = battle_new_hit_request(1);
            ((SVECTOR *)&r->x4)->vx = 0;
            ((SVECTOR *)&r->x4)->vy = -10000;
            ((SVECTOR *)&r->x4)->vz = debucho_frame.t[2];
            r->x10 = debucho_turn.vy;
        }
    } else if ((f -= 15) < 12) {
        if (!f) {
            battle_task_start(debucho_drop_task);
            battle_task_start(debucho_flash_task);
        }
    } else if ((f -= 12) < 48) {
        if (f < 3)
            ;
        else if ((f -= 3) < 30) {
            if (!f) {
                battle_task_start(debucho_wave_task);
                battle_task_start(debucho_dust_burst_task);
                battle_task_start(debucho_shake_task);
            }
        } else if ((f -= 30) < 15) {
            if (!f) {
                D_801518E4[3].far[0] = D_801518E4[3].far[1] = D_801518E4[3].far[2] = 0;
                for (i = 0; i < D_801518E4[3].bone_count; i++)
                    D_801518E4[3].part_flags[i] |= 8;
            }
            D_801518E4[3].x14 = (f << 12) / 15;
            if (f == 14)
                battle_new_hit_request(2);
        }
    } else {
        for (i = 0; i < 10; i++)
            if (debucho_targets >> i & 1)
                battle_queue_target_hit(i);
        D_800F8380 = 0;
        t->s.state = -1;
    }
    t->s.x2++;
}

/* Sets up: the texture, the effect's frame in the targets' middle (turned round when the attacker stands nearer),
 * the effect's task, one of the two camera scripts; sets D_800F8380's flag 8. */
void debucho_begin(int targets, int attacker)
{
    SVECTOR mid;

    battle_queue_tim(debucho_tim, 0, 0, 0);
    debucho_targets = targets;
    battle_targets_middle(targets, &mid);
    if (mid.vz < D_801518E4[attacker].node.pos.vz)
        debucho_turn.vy = 0x800;
    debucho_frame.t[2] = mid.vz;
    RotMatrix(&debucho_turn, &debucho_frame);
    battle_task_start(debucho_main_task);
    if (rand() & 0x100)
        debucho_camera_start(debucho_script_a, &debucho_frame, attacker);
    else
        debucho_camera_start(debucho_script_b, &debucho_frame, attacker);
    D_800F8380 |= 8;
}
