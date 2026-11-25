/* MAGIC/CHOCO0.BIN: switch tables 0x801B0000-0x801B0038, code to 0x801B2074, then its texture, sprites, the summon's
 * model and data, and past the file the camera's channels. From frame 5 the summon's model runs in along the effect's
 * frame (the targets' middle) for 60 frames, kicking up dust (sounds 0x24D-0x24F); at 0x41 a burst pulses on the
 * screen and dust sprays over the ground (sounds 0x250-0x252); at 0x54 it jumps nearer, turned a quarter; from 0x55 a
 * ring of sparkles turns in front and two sparkle at its bone 13; the targets are hit at 0x87. A script (one of two,
 * picked at random) drives the camera's eye and target. Needs ASPSX=2.34 and MASPSXFLAGS=--expand-div. */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* battle_scene.c's: a sprite as battle_draw_sprite draws it. */
typedef struct {
    unsigned int xy;
    unsigned int uvwh;
    unsigned int rgbc;
    unsigned int tpage_clut;
} BattleSprite;

/* A camera channel (the eye's or the target's), as the script moves it. */
typedef struct {
    short op; /* 0 hold, 2 move, 3 swing around the other, 4 accelerate, 5 ease */
    short frames; /* left of the op */
    int dist, step; /* op 3: the distance to the other; op 5: the ease's angle */
    short actor, bone; /* -1: pos is in the effect's frame, else from the actor (bone -1: its place) */
    SVECTOR pos;
    SVECTOR base; /* op 3: the swing's centre; op 4: the acceleration; op 5: the start */
    SVECTOR delta;
} ChocoCam;

/* The camera's task. */
typedef struct {
    short state, frame;
    int pad4[2];
    short *script;
    MATRIX *m; /* the effect's frame, or 0: the channels are the camera's own */
    short actor;
} ChocoCamTask;

/* The dust, sparkle and burst tasks. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short vx, vy, vz;
    short pad12;
    short scale;
} ChocoPuff;

/* The ring of sparkles. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC;
    short angle;
} ChocoRing;

typedef struct {
    short state, frame;
} ChocoTask;

void battle_queue_tim(void *tim, short page, short x, short y);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
POLY_FT4 *battle_draw_sprite(BattleSprite *s, unsigned int *ot, int shift, POLY_FT4 *p);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
BattleHitRequest *battle_new_hit_request(int kind);
void battle_queue_clear_image(RECT *rect);
int rsin(int a);
int rcos(int a);
int SquareRoot0(int a);
long ReadGeomScreen(void);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
VECTOR *ApplyRotMatrix(SVECTOR *v0, VECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int VectorNormalS(VECTOR *v0, SVECTOR *v1);

extern BattleVec D_80158D00, D_801031E8; /* the camera's eye and target */

extern unsigned char choco0_texture[]; /* the texture */
extern unsigned char *choco0_dust_frames[16]; /* the dust's flipbook */
extern unsigned char choco0_sections[]; /* sections: a count, then offsets; the entry hands it back to BATTLE.X */
extern SVECTOR choco0_turn; /* the summon's turn */
extern SVECTOR choco0_place; /* where the summon is, in the effect's frame */
extern short choco0_script_a[], choco0_script_b[]; /* the camera's two scripts */
extern MATRIX choco0_scaled; /* choco0_place_scaled's */
extern BattleSpriteSet choco0_dust; /* the dust */
extern BattleSprite choco0_burst; /* the burst */
extern MATRIX choco0_burst_matrix; /* the burst's, on the screen */
extern VECTOR *choco0_place_work; /* in the scratchpad */
extern BattleSpriteSet choco0_ring_sparkle; /* a sparkle of the ring */
extern SVECTOR *choco0_ring_work; /* in the scratchpad */
extern BattleSpriteSet choco0_spray; /* the spray */
extern SVECTOR choco0_sparkle1_at, choco0_sparkle2_at; /* the two sparkles at bone 13 */
extern MATRIX choco0_sparkle1_matrix, choco0_sparkle2_matrix;
extern BattleSpriteSet choco0_sparkle;
extern RECT choco0_clear_rect;
extern ChocoCam choco0_eye, choco0_target; /* the eye, the target */
extern ChocoCam *choco0_channel, *choco0_other; /* the channel the script step is for, and the other */
extern MATRIX choco0_frame; /* the effect's frame: the targets' middle, turned to face the attacker's side */
extern MATRIX choco0_frame_view; /* it, in the camera's frame */
extern int choco0_targets; /* the targets */
extern short choco0_vars[]; /* the script's variables, from [1] */

void choco0_camera_task(void);
void choco0_begin(int targets, int attacker);

unsigned char *choco0_start(int targets, int attacker)
{
    choco0_begin(targets, attacker);
    return choco0_sections;
}

/* The script's next value: a negative one names a variable. */
int choco0_script_value(short **script)
{
    int v = *(*script)++;

    if (v < 0)
        v = choco0_vars[-v];
    return v;
}

/* Runs the camera's script: each step is an op for the eye's channel (0x40 set) or the target's, the frames it takes
 * from a value, and its arguments; steps are read until both channels have frames left, then both move a frame. */
void choco0_camera_task(void)
{
    ChocoCamTask *t = (ChocoCamTask *)&D_80162978[D_8015169C];
    SVECTOR *d = (SVECTOR *)0x1F800000;
    SVECTOR *c = (SVECTOR *)0x1F800008;
    VECTOR *v = (VECTOR *)0x1F800010;
    int op, i, s;
    long unused[64]; /* the game's frame has it */
    long flag;

    if (!D_80062D98) {
        if (!t->frame) {
            choco0_eye.actor = -1;
            choco0_target.actor = -1;
            choco0_eye.frames = 0;
            choco0_target.frames = 0;
            t->frame = 1;
        }
        while (!choco0_eye.frames || !choco0_target.frames) {
            op = *(unsigned short *)t->script++;
            if (op & 0x40) {
                choco0_channel = &choco0_eye;
                choco0_other = &choco0_target;
            } else {
                choco0_channel = &choco0_target;
                choco0_other = &choco0_eye;
            }
            switch (choco0_channel->op = op & 0xFF3F) {
            case 0:
                choco0_channel->frames = choco0_script_value(&t->script);
                break;
            case 1:
                choco0_channel->pos.vx = *t->script++;
                choco0_channel->pos.vy = *t->script++;
                choco0_channel->pos.vz = *t->script++;
                break;
            case 2:
                choco0_channel->frames = choco0_script_value(&t->script);
                choco0_channel->delta.vx = (*t->script++ - choco0_channel->pos.vx) / choco0_channel->frames;
                choco0_channel->delta.vy = (*t->script++ - choco0_channel->pos.vy) / choco0_channel->frames;
                choco0_channel->delta.vz = (*t->script++ - choco0_channel->pos.vz) / choco0_channel->frames;
                break;
            case 3:
                d->vx = choco0_other->pos.vx - choco0_channel->pos.vx;
                d->vy = choco0_other->pos.vy - choco0_channel->pos.vy;
                d->vz = choco0_other->pos.vz - choco0_channel->pos.vz;
                choco0_channel->dist = SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz);
                choco0_channel->base = choco0_channel->pos;
                choco0_channel->frames = choco0_script_value(&t->script);
                d->vx = *t->script++;
                d->vy = *t->script++;
                d->vz = *t->script++;
                choco0_channel->delta.vx = (d->vx - choco0_channel->pos.vx) / choco0_channel->frames;
                choco0_channel->delta.vy = (d->vy - choco0_channel->pos.vy) / choco0_channel->frames;
                choco0_channel->delta.vz = (d->vz - choco0_channel->pos.vz) / choco0_channel->frames;
                /* where the other will be when this ends */
                if (choco0_other->op == 2) {
                    c->vx = choco0_other->pos.vx + choco0_other->delta.vx * choco0_other->frames;
                    c->vy = choco0_other->pos.vy + choco0_other->delta.vy * choco0_other->frames;
                    c->vz = choco0_other->pos.vz + choco0_other->delta.vz * choco0_other->frames;
                } else {
                    c->vx = choco0_other->pos.vx;
                    c->vy = choco0_other->pos.vy;
                    c->vz = choco0_other->pos.vz;
                }
                d->vx -= c->vx;
                d->vy -= c->vy;
                d->vz -= c->vz;
                choco0_channel->step =
                    (SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz) - choco0_channel->dist) / choco0_channel->frames;
                break;
            case 4:
                choco0_channel->frames = choco0_script_value(&t->script);
                d->vx = *t->script++ - choco0_channel->pos.vx;
                d->vy = *t->script++ - choco0_channel->pos.vy;
                d->vz = *t->script++ - choco0_channel->pos.vz;
                choco0_channel->base.vx = (d->vx - choco0_channel->delta.vx * choco0_channel->frames) * 2 /
                                      (choco0_channel->frames * choco0_channel->frames);
                choco0_channel->base.vy = (d->vy - choco0_channel->delta.vy * choco0_channel->frames) * 2 /
                                      (choco0_channel->frames * choco0_channel->frames);
                choco0_channel->base.vz = (d->vz - choco0_channel->delta.vz * choco0_channel->frames) * 2 /
                                      (choco0_channel->frames * choco0_channel->frames);
                break;
            case 5:
                choco0_channel->frames = choco0_script_value(&t->script);
                choco0_channel->dist = 0;
                choco0_channel->base.vx = choco0_channel->pos.vx;
                choco0_channel->base.vy = choco0_channel->pos.vy;
                choco0_channel->base.vz = choco0_channel->pos.vz;
                choco0_channel->step = 0x1000 / choco0_channel->frames;
                choco0_channel->delta.vx = *t->script++ - choco0_channel->pos.vx;
                choco0_channel->delta.vy = *t->script++ - choco0_channel->pos.vy;
                choco0_channel->delta.vz = *t->script++ - choco0_channel->pos.vz;
                break;
            case 6:
                if (!(choco0_channel->actor = *t->script++))
                    choco0_channel->actor = t->actor;
                choco0_channel->bone = *t->script++;
                break;
            case 7:
                choco0_channel->actor = -1;
                break;
            default:
                t->state = -1;
                return;
            }
        }
        choco0_channel = &choco0_eye;
        choco0_other = &choco0_target;
        for (i = 0; i < 2; i++) {
            switch (choco0_channel->op) {
            case 0:
            case 1:
                break;
            case 4:
                choco0_channel->delta.vx += choco0_channel->base.vx;
                choco0_channel->delta.vy += choco0_channel->base.vy;
                choco0_channel->delta.vz += choco0_channel->base.vz;
                /* fall through */
            case 2:
                choco0_channel->pos.vx += choco0_channel->delta.vx;
                choco0_channel->pos.vy += choco0_channel->delta.vy;
                choco0_channel->pos.vz += choco0_channel->delta.vz;
                break;
            case 3:
                choco0_channel->base.vx += choco0_channel->delta.vx;
                choco0_channel->base.vy += choco0_channel->delta.vy;
                choco0_channel->base.vz += choco0_channel->delta.vz;
                choco0_channel->dist += choco0_channel->step;
                v->vx = choco0_other->pos.vx - choco0_channel->base.vx;
                v->vy = choco0_other->pos.vy - choco0_channel->base.vy;
                v->vz = choco0_other->pos.vz - choco0_channel->base.vz;
                VectorNormalS(v, d);
                choco0_channel->pos.vx = choco0_other->pos.vx - (d->vx * choco0_channel->dist >> 12);
                choco0_channel->pos.vy = choco0_other->pos.vy - (d->vy * choco0_channel->dist >> 12);
                choco0_channel->pos.vz = choco0_other->pos.vz - (d->vz * choco0_channel->dist >> 12);
                break;
            case 5:
                s = choco0_channel->dist += choco0_channel->step;
                s = rsin(rsin(s / 4) / 4);
                choco0_channel->pos.vx = choco0_channel->base.vx + (choco0_channel->delta.vx * s >> 12);
                choco0_channel->pos.vy = choco0_channel->base.vy + (choco0_channel->delta.vy * s >> 12);
                choco0_channel->pos.vz = choco0_channel->base.vz + (choco0_channel->delta.vz * s >> 12);
                break;
            }
            choco0_channel->frames--;
            choco0_channel = &choco0_target;
            choco0_other = &choco0_eye;
        }
    }
    if (t->m) {
        SetRotMatrix(t->m);
        SetTransMatrix(t->m);
        if (choco0_eye.actor == -1) {
            RotTrans(&choco0_eye.pos, v, &flag);
            D_80158D00.x = v->vx;
            D_80158D00.y = v->vy;
            D_80158D00.z = v->vz;
        } else {
            ApplyRotMatrix(&choco0_eye.pos, v);
            if (choco0_eye.bone != -1)
                battle_bone_position(choco0_eye.actor, choco0_eye.bone, d);
            else {
                d->vx = D_801518E4[choco0_eye.actor].node.pos.vx;
                d->vy = D_801518E4[choco0_eye.actor].node.pos.vy;
                d->vz = D_801518E4[choco0_eye.actor].node.pos.vz;
            }
            D_80158D00.x = v->vx + d->vx;
            D_80158D00.y = v->vy + d->vy;
            D_80158D00.z = v->vz + d->vz;
            SetRotMatrix(t->m);
            SetTransMatrix(t->m);
        }
        if (choco0_target.actor == -1) {
            RotTrans(&choco0_target.pos, v, &flag);
            D_801031E8.x = v->vx;
            D_801031E8.y = v->vy;
            D_801031E8.z = v->vz;
        } else {
            ApplyRotMatrix(&choco0_target.pos, v);
            if (choco0_target.bone != -1)
                battle_bone_position(choco0_target.actor, choco0_target.bone, d);
            else {
                d->vx = D_801518E4[choco0_target.actor].node.pos.vx;
                d->vy = D_801518E4[choco0_target.actor].node.pos.vy;
                d->vz = D_801518E4[choco0_target.actor].node.pos.vz;
            }
            D_801031E8.x = v->vx + d->vx;
            D_801031E8.y = v->vy + d->vy;
            D_801031E8.z = v->vz + d->vz;
        }
    } else {
        *(SVECTOR *)&D_80158D00 = choco0_eye.pos;
        *(SVECTOR *)&D_801031E8 = choco0_target.pos;
    }
}

void choco0_camera(short *script, MATRIX *m, int actor)
{
    ChocoCamTask *t = (ChocoCamTask *)&D_80162978[battle_task_start(choco0_camera_task)];

    t->script = script;
    t->m = m;
    t->actor = actor;
}

/* battle_place_scaled in the effect's frame. */
MATRIX *choco0_place_scaled(SVECTOR *pos, short scale, int dist)
{
    VECTOR n;
    long flag;

    choco0_scaled.m[0][0] = choco0_scaled.m[1][1] = choco0_scaled.m[2][2] = scale;
    SetRotMatrix(&choco0_frame_view);
    SetTransMatrix(&choco0_frame_view);
    RotTrans(pos, (VECTOR *)choco0_scaled.t, &flag);
    if (dist) {
        VectorNormal((VECTOR *)choco0_scaled.t, &n);
        choco0_scaled.t[0] += dist * n.vx >> 12;
        choco0_scaled.t[1] += dist * n.vy >> 12;
        choco0_scaled.t[2] += dist * n.vz >> 12;
    }
    SetRotMatrix(&choco0_scaled);
    SetTransMatrix(&choco0_scaled);
    return &choco0_scaled;
}

void choco0_dust_task(void)
{
    ChocoPuff *t = (ChocoPuff *)&D_80162978[D_8015169C];

    choco0_place_scaled(&t->pos, t->scale, 0);
    choco0_dust.data = choco0_dust_frames[t->frame];
    D_80163C74 = battle_draw_sprite_set(&choco0_dust, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= 16) {
        t->state = -1;
        return;
    }
    t->pos.vx += t->vx;
    t->pos.vy += t->vy;
    t->pos.vz += t->vz;
    t->vx = t->vx * 7 >> 3;
    t->vz = t->vz * 7 >> 3;
}

/* Kicks up 3 puffs of dust a frame behind the summon for 60 frames. */
void choco0_dust_spawn_task(void)
{
    ChocoTask *t = (ChocoTask *)&D_80162978[D_8015169C];
    ChocoPuff *p;
    int i, r, a;

    if (D_80062D98)
        return;
    for (i = 0; i < 3; i++) {
        p = (ChocoPuff *)&D_80162978[battle_task_start(choco0_dust_task)];
        p->pos.vx = choco0_place.vx;
        p->pos.vy = choco0_place.vy;
        p->pos.vz = choco0_place.vz;
        r = rand() % 100 + 100;
        a = rand() & 0x7FF;
        p->vx = rcos(a) * r >> 12;
        p->vy = -(rand() % 30 + 20);
        p->vz = -rsin(a) * r >> 12;
        p->scale = rand() % 0x800 + 0x1000;
    }
    if (++t->frame >= 60)
        t->state = -1;
}

/* The burst on the screen, pulsing every 7 frames; 20 frames. */
void choco0_burst_task(void)
{
    ChocoTask *t = (ChocoTask *)&D_80162978[D_8015169C];
    int f = (short)(t->frame % 7);

    /* Grows a third for 3 frames, shrinks back over 4. */
    if (f < 3)
        choco0_burst_matrix.m[0][0] = choco0_burst_matrix.m[1][1] = (f << 12) / 3 + 0x1000;
    else
        choco0_burst_matrix.m[0][0] = choco0_burst_matrix.m[1][1] = -((f -= 3) << 12) / 4 + 0x2000;
    choco0_burst_matrix.t[2] = ReadGeomScreen() << 3;
    SetRotMatrix(&choco0_burst_matrix);
    SetTransMatrix(&choco0_burst_matrix);
    D_80163C74 = battle_draw_sprite(&choco0_burst, &D_801517C0->tail[5], 0, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= 20)
        t->state = -1;
}

/* Moves the summon: in for 60 frames, a quarter turn at 79, gone at 130. */
void choco0_run_task(void)
{
    ChocoTask *t = (ChocoTask *)&D_80162978[D_8015169C];
    int f;

    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 60)
        choco0_place.vz = f * 250 - 15000;
    else if ((f -= 60) < 20) {
        if (f == 19) {
            choco0_place.vz = -5000;
            choco0_place.vx = -750;
            D_801518E4[3].node.rot.vy += 0x400;
        }
    } else if ((f -= 20) >= 50) {
        t->state = -1;
        return;
    }
    SetRotMatrix(&choco0_frame);
    SetTransMatrix(&choco0_frame);
    RotTrans(&choco0_place, choco0_place_work, (long *)(choco0_place_work + 1));
    D_801518E4[3].node.pos.vx = choco0_place_work->vx;
    D_801518E4[3].node.pos.vy = choco0_place_work->vy;
    D_801518E4[3].node.pos.vz = choco0_place_work->vz;
    t->frame++;
}

/* 4 sparkles turning around pos; 35 frames. */
void choco0_ring_task(void)
{
    ChocoRing *t = (ChocoRing *)&D_80162978[D_8015169C];
    int i;
    int a = t->angle;

    for (i = 0; i < 4; i++) {
        choco0_ring_work->vx = t->pos.vx + (rsin(a) * 150 >> 12);
        choco0_ring_work->vy = t->pos.vy;
        choco0_ring_work->vz = t->pos.vz + (rcos(a) * 150 >> 12);
        a += 0x400;
        choco0_place_scaled(choco0_ring_work, 0x500, 0);
        D_80163C74 = battle_draw_sprite_set(&choco0_ring_sparkle, D_801517C0->ot, 12, D_80163C74);
    }
    if (D_80062D98)
        return;
    if (++t->frame >= 35) {
        t->state = -1;
        return;
    }
    t->angle += 0x40;
}

void choco0_spray_task(void)
{
    ChocoPuff *t = (ChocoPuff *)&D_80162978[D_8015169C];

    choco0_place_scaled(&t->pos, t->scale, 0);
    choco0_spray.data = choco0_dust_frames[t->frame];
    D_80163C74 = battle_draw_sprite_set(&choco0_spray, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= 16) {
        t->state = -1;
        return;
    }
    t->pos.vy += t->vy;
}

/* Sprays 3 rising puffs a frame over the ground for 50 frames. */
void choco0_spray_spawn_task(void)
{
    ChocoTask *t = (ChocoTask *)&D_80162978[D_8015169C];
    ChocoPuff *p;
    int i;

    if (D_80062D98)
        return;
    for (i = 0; i < 3; i++) {
        p = (ChocoPuff *)&D_80162978[battle_task_start(choco0_spray_task)];
        p->pos.vx = rand() % 4000 - 2000;
        p->pos.vy = 0;
        p->pos.vz = rand() % 3000 - 3000;
        p->vx = 0;
        p->vy = -(rand() % 30 + 20);
        p->vz = 0;
        p->scale = rand() % 0x2000 + 0x1000;
    }
    if (++t->frame >= 50)
        t->state = -1;
}

/* Two sparkles at the summon's bone 13, on the screen; 50 frames. */
void choco0_sparkle_task(void)
{
    ChocoTask *t = (ChocoTask *)&D_80162978[D_8015169C];
    long flag;

    SetRotMatrix(&D_801518E4[3].bones[13].m);
    SetTransMatrix(&D_801518E4[3].bones[13].m);
    RotTrans(&choco0_sparkle1_at, (VECTOR *)choco0_sparkle1_matrix.t, &flag);
    RotTrans(&choco0_sparkle2_at, (VECTOR *)choco0_sparkle2_matrix.t, &flag);
    choco0_sparkle.frame = t->frame & 7;
    SetRotMatrix(&choco0_sparkle1_matrix);
    SetTransMatrix(&choco0_sparkle1_matrix);
    D_80163C74 = battle_draw_sprite_set(&choco0_sparkle, &D_801517C0->tail[5], 0, D_80163C74);
    SetRotMatrix(&choco0_sparkle2_matrix);
    SetTransMatrix(&choco0_sparkle2_matrix);
    D_80163C74 = battle_draw_sprite_set(&choco0_sparkle, &D_801517C0->tail[5], 0, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= 50)
        t->state = -1;
}

void choco0_main_task(void)
{
    ChocoTask *t = (ChocoTask *)&D_80162978[D_8015169C];
    BattleHitRequest *r;
    ChocoRing *ring;
    int f, i;

    CompMatrix(&D_800FA63C.m, &choco0_frame, &choco0_frame_view);
    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 5) {
        if (f == 4) {
            r = battle_new_hit_request(1);
            r->x4 = 0;
            r->x6 = 0;
            r->x8 = choco0_frame.t[2] - 15000;
            r->x10 = choco0_turn.vy + 0x800;
        }
    } else if ((f -= 5) < 20) {
        if (!f) {
            battle_task_start(choco0_dust_spawn_task);
            battle_task_start(choco0_run_task);
            battle_sound(0x22, 0x40, 0x24D, 0x24E, 0x24F);
        }
    } else if ((f -= 20) < 20) {
    } else if ((f -= 20) < 20) {
    } else if ((f -= 20) < 20) {
        if (!f) {
            battle_task_start(choco0_burst_task);
            battle_task_start(choco0_spray_spawn_task);
        }
        if (f == 19)
            VIEW_ARGS(battle_queue_clear_image, void (*)(RECT *, int, int, int))(&choco0_clear_rect, 0, 0, 0);
        if (!f)
            battle_sound(0x22, 0x40, 0x250, 0x251, 0x252);
    } else if ((f -= 20) < 25) {
        if (!f) {
            ring = (ChocoRing *)&D_80162978[battle_task_start(choco0_ring_task)];
            ring->pos.vx = 50;
            ring->pos.vy = -500;
            ring->pos.vz = -5000;
            battle_task_start(choco0_sparkle_task);
        }
    } else if ((f -= 25) < 5) {
    } else if ((f -= 5) < 20) {
        if (f == 18)
            battle_new_hit_request(2);
    } else if ((f -= 20) < 15) {
        if (!f) {
            for (i = 0; i < 10; i++) {
                if (choco0_targets >> i & 1)
                    battle_queue_target_hit(i);
            }
        }
    } else
        t->state = -1;
    t->frame++;
}

void choco0_begin(int targets, int attacker)
{
    SVECTOR mid;

    battle_queue_tim(choco0_texture, 0, 0, 0);
    choco0_targets = targets;
    battle_targets_middle(targets, &mid);
    choco0_frame.t[0] = choco0_frame.t[1] = 0;
    choco0_frame.t[2] = mid.vz;
    if (mid.vz < D_801518E4[attacker].node.pos.vz)
        choco0_turn.vy = 0x800;
    RotMatrixYXZ(&choco0_turn, &choco0_frame);
    battle_task_start(choco0_main_task);
    if (rand() & 0x100)
        choco0_camera(choco0_script_a, &choco0_frame, attacker);
    else
        choco0_camera(choco0_script_b, &choco0_frame, attacker);
}
