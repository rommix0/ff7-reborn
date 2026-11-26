/* MAGIC/GOSPEL.BIN: two jump tables and a constant as read-only data, then 0x801B0048-0x801B3A84, then its TIM,
 * models, morph keys, flipbooks and two camera scripts to 0x801E091C. A summon set in the attacker's frame (turned to
 * face away from it), one of two camera scripts running throughout: the screen darkens (sound 0x242) and streaks of
 * light rain down, splashing on the floor, while white starbursts flash; a ring of light opens and spreads, the rest
 * of the screen filled round it; a cone of light scrolls down; at frame 105 a spinning model, three twisting columns
 * that rise, sparks falling all round and five glowing shapes swell up; at 135 more sparks and, on each target, a
 * burst of coloured sparkles for 15 frames before its hit. GCC 2.6.3, ASPSX 2.21, -G0, divides checked
 * (--expand-div). */

#include "magic.h"

/* battle_draw_sprite_set's set (battle_scene.c's BattleSpriteSet), its colour a byte at a time. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} GospelSprites;

/* libgte's */
typedef struct {
    unsigned char r, g, b, cd;
} CVECTOR;

/* A task of the file: a falling spark, a glowing shape, a sparkle. */
typedef struct {
    short state; /* a sparkle's colour; a target's task's, the target */
    short frame;
    SVECTOR pos;
    SVECTOR v; /* a turn, or the way a shape swells */
    short scale;
} GospelTask;

/* A starburst: a fan of 16 triangles round a point on the screen. */
typedef struct {
    short state, frame;
    short x, y;
    short pad8[6];
    short radius;
} GospelBurst;

/* A twisting column: a morphing model on a circle round the middle, turning and rising. */
typedef struct {
    short state; /* its morph key */
    short frame;
    short radius, y, rise;
    short padA;
    SVECTOR turn;
    short pad14[2];
    short spin;
} GospelColumn;

/* The camera script's task: its words at pc. */
typedef struct {
    short state, frame;
    short pad4[4];
    short *pc;
    MATRIX *space; /* what the points are placed under, or none */
    short actor; /* word 6's actor 0 */
} GospelCamera;

/* The eye or the point it looks at, as the camera script drives it (0x2C bytes). */
typedef struct {
    short op; /* the word running; 8 not driven */
    short frames; /* left of it */
    int dist, step; /* word 3: from the other point; word 5: the ease, 0-0x1000 */
    short actor, bone; /* hung on, -1 none */
    SVECTOR pos;
    SVECTOR base; /* word 4: the acceleration */
    SVECTOR vel;
    short sines; /* word 5: how many times through a quarter sine */
    short pad2A;
} GospelCamPoint;

/* A record of the file's own pool (20 bytes, gospel_pool[300]; gospel_pool_add hands out the next, its function called
 * with it each frame): a streak of light or its splash. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
} GospelBit;

/* A streak's packet (a LINE_G2, its colours as words). */
typedef struct {
    unsigned int tag;
    unsigned int rgbc0;
    short x0, y0;
    unsigned int rgbc1;
    short x1, y1;
} GospelLine;

/* A starburst's packet (a POLY_G3, its colours as words). */
typedef struct {
    unsigned int tag;
    unsigned int rgbc0;
    short x0, y0;
    unsigned int rgbc1;
    short x1, y1;
    unsigned int rgbc2;
    short x2, y2;
} GospelG3;

/* The ring's packets: a POLY_G4 and POLY_F4s, colours as words. */
typedef struct {
    unsigned int tag;
    unsigned int rgbc0;
    short x0, y0;
    unsigned int rgbc1;
    short x1, y1;
    unsigned int rgbc2;
    short x2, y2;
    unsigned int rgbc3;
    short x3, y3;
} GospelG4;

typedef struct {
    unsigned int tag;
    unsigned int rgbc;
    short x0, y0;
    short x1, y1;
    short x2, y2;
    short x3, y3;
} GospelF4;

/* A streak's work on the scratchpad. */
typedef struct {
    SVECTOR next;
    long otz, p, flag;
} GospelStreakPad;

/* The ring's work on the scratchpad: its outer and inner edges, its scale and matrix. */
typedef struct {
    SVECTOR outer[32];
    SVECTOR inner[32];
    VECTOR scale;
    MATRIX m;
    long otz, p, flag;
} GospelRingPad;

/* A model's scale and matrix on the scratchpad. */
typedef struct {
    VECTOR scale;
    MATRIX m;
} GospelModelPad;

void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(GospelSprites *set, unsigned int *ot, int shift, void *p);
void battle_add_draw_mode(void *ot, unsigned short tpage);
void battle_ease_start(int to, int n);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
void battle_square_matrix(MATRIX *m);
void AddPrim(void *ot, void *p);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
VECTOR *ApplyRotMatrix(SVECTOR *v0, VECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int VectorNormalS(VECTOR *v0, SVECTOR *v1);
int SquareRoot0(int a);
long RotTransPers3(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, long *sxy0, long *sxy1, long *sxy2, long *p, long *flag);
long RotAverage4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                 long *p, long *flag);
void DpqColor(CVECTOR *v0, long p, CVECTOR *v1);
MATRIX *RotMatrixY(long r, MATRIX *m);
int rand(void);
int rsin(int a);
int rcos(int a);

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the stage's far colour */
extern unsigned char D_800F8380; /* 8: the stage isn't drawn */
extern unsigned char D_800FAFDC;
extern BattleVec D_80158D00, D_801031E8; /* the camera's eye and the point it looks at */

extern unsigned char gospel_tim[]; /* the TIM; once it's in VRAM, the packet buffers */
extern unsigned char gospel_column_vertices[]; /* the columns' vertices, a morph key copied in each frame */
extern unsigned char gospel_sparkle_book[]; /* the sparkle's flipbook: [0] its frames */
extern unsigned char gospel_splash_book[]; /* the splash's flipbook: [0] its frames */
extern unsigned char gospel_model[]; /* the summon's model sections */
extern MATRIX gospel_frame; /* the effect's frame: at the attacker, turned away from it */
extern SVECTOR gospel_turn; /* and its turn */
extern MATRIX gospel_scaled; /* gospel_place_scaled's */
extern short gospel_script_a[], gospel_script_b[]; /* the camera's two scripts */
extern int gospel_burst_count; /* the starbursts' count, in 256ths */
extern GospelSprites gospel_splash_sprites; /* the splash */
extern MATRIX gospel_splash_matrix; /* the splash's place */
extern MATRIX *gospel_splash_scratch;
extern GospelStreakPad *gospel_streak_scratch;
extern MATRIX gospel_ring_matrix; /* the ring's place */
extern GospelRingPad *gospel_ring_scratch;
extern BattleDraw gospel_cone_draw; /* the cone of light */
extern MATRIX gospel_cone_matrix; /* its place */
extern MATRIX *gospel_cone_scratch;
extern BattleDraw gospel_spinner_draw; /* the spinning model */
extern MATRIX gospel_spinner_matrix; /* its place */
extern MATRIX *gospel_spinner_scratch;
extern BattleDraw gospel_column_draw; /* a column */
extern void *gospel_column_keys[10]; /* the columns' morph keys */
extern GospelModelPad *gospel_column_scratch;
extern BattleDraw gospel_spark_draw; /* a falling spark */
extern GospelModelPad *gospel_spark_scratch;
extern BattleDraw gospel_shape_draw; /* a glowing shape */
extern MATRIX gospel_shape_matrix; /* its place */
extern BattleDraw gospel_spark2_draw; /* a falling spark of the second fall */
extern GospelModelPad *gospel_spark2_scratch;
extern GospelSprites gospel_sparkle_sprites; /* the sparkle */
extern CVECTOR gospel_sparkle_colour; /* its colour, before the fog */
extern CVECTOR gospel_sparkle_fogs[3]; /* the sparkles' three fog colours */
extern GospelCamPoint gospel_eye, gospel_look; /* the eye, the point the camera looks at */
extern GospelCamPoint *gospel_cam_point, *gospel_cam_other; /* the one a word drives, the other */
extern int gospel_spark2_turn; /* the second fall's turn */
extern int gospel_targets; /* the targets */
extern MATRIX gospel_view; /* the effect's frame under the camera, for the frame */
extern void *gospel_packet; /* the next free packet */
extern short gospel_script_vars[]; /* the camera script's variables, from 1 */
extern GospelBit gospel_pool[300];
extern void (*gospel_pool_fns[300])(GospelBit *b);

void gospel_begin(int targets, int attacker);

unsigned char *gospel_start(int targets, int attacker)
{
    gospel_begin(targets, attacker);
    return gospel_model;
}

/* A matrix at pos in the effect's frame, scaled, pushed dist units away from the eye; set as the GTE's. */
MATRIX *gospel_place_scaled(SVECTOR *pos, short scale, int dist)
{
    VECTOR n;
    long flag;

    gospel_scaled.m[0][0] = gospel_scaled.m[1][1] = gospel_scaled.m[2][2] = scale;
    SetRotMatrix(&gospel_view);
    SetTransMatrix(&gospel_view);
    RotTrans(pos, (VECTOR *)gospel_scaled.t, &flag);
    if (dist) {
        VectorNormal((VECTOR *)gospel_scaled.t, &n);
        gospel_scaled.t[0] += dist * n.vx >> 12;
        gospel_scaled.t[1] += dist * n.vy >> 12;
        gospel_scaled.t[2] += dist * n.vz >> 12;
    }
    SetRotMatrix(&gospel_scaled);
    SetTransMatrix(&gospel_scaled);
    return &gospel_scaled;
}

/* The script's next word: below zero, one of the variables. */
int gospel_script_word(short **pc)
{
    int v = *(*pc)++;

    if (v < 0)
        v = gospel_script_vars[-v];
    return v;
}

/* Runs the summon's camera script: the eye and the point it looks at each follow their own words (bit 0x40 picks the
 * eye), each word lasting its frames; with a frame of reference both are placed under it, else taken as they are.
 * Words: 0/8 wait, 1 place, 2 glide, 3 swing about the other point, 4 accelerate, 5 ease (through a quarter sine as
 * many times as it says), 6 hang on an actor's bone, 7 let go. */
void gospel_camera_task(void)
{
    GospelCamera *t = (GospelCamera *)&D_80162978[D_8015169C];
    SVECTOR *d = (SVECTOR *)0x1F800000;
    SVECTOR *p = (SVECTOR *)0x1F800008;
    VECTOR *v = (VECTOR *)0x1F800010;
    long unused[64]; /* the game's frame has these 256 bytes, which nothing touches */
    long flag;
    unsigned short op;
    int i, k, s;

    if (D_80062D98)
        goto place;
    if (!t->frame) {
        gospel_look.actor = gospel_eye.actor = -1;
        gospel_eye.frames = 0;
        gospel_look.frames = 0;
        t->frame = 1;
    }
    while (!gospel_eye.frames || !gospel_look.frames) {
        op = *t->pc++;
        if (op & 0x40) {
            gospel_cam_point = &gospel_eye;
            gospel_cam_other = &gospel_look;
        } else {
            gospel_cam_point = &gospel_look;
            gospel_cam_other = &gospel_eye;
        }
        gospel_cam_point->op = op & 0xFF3F;
        switch ((short)(op & 0xFF3F)) {
        case 1:
            gospel_cam_point->pos.vx = *t->pc++;
            gospel_cam_point->pos.vy = *t->pc++;
            gospel_cam_point->pos.vz = *t->pc++;
            break;
        case 2:
            gospel_cam_point->frames = gospel_script_word(&t->pc);
            gospel_cam_point->vel.vx = (*t->pc++ - gospel_cam_point->pos.vx) / gospel_cam_point->frames;
            gospel_cam_point->vel.vy = (*t->pc++ - gospel_cam_point->pos.vy) / gospel_cam_point->frames;
            gospel_cam_point->vel.vz = (*t->pc++ - gospel_cam_point->pos.vz) / gospel_cam_point->frames;
            break;
        case 3:
            d->vx = gospel_cam_other->pos.vx - gospel_cam_point->pos.vx;
            d->vy = gospel_cam_other->pos.vy - gospel_cam_point->pos.vy;
            d->vz = gospel_cam_other->pos.vz - gospel_cam_point->pos.vz;
            gospel_cam_point->dist = SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz);
            gospel_cam_point->base = gospel_cam_point->pos;
            gospel_cam_point->frames = gospel_script_word(&t->pc);
            d->vx = *t->pc++;
            d->vy = *t->pc++;
            d->vz = *t->pc++;
            gospel_cam_point->vel.vx = (d->vx - gospel_cam_point->pos.vx) / gospel_cam_point->frames;
            gospel_cam_point->vel.vy = (d->vy - gospel_cam_point->pos.vy) / gospel_cam_point->frames;
            gospel_cam_point->vel.vz = (d->vz - gospel_cam_point->pos.vz) / gospel_cam_point->frames;
            if (gospel_cam_other->op == 2) {
                p->vx = gospel_cam_other->pos.vx + gospel_cam_other->vel.vx * gospel_cam_other->frames;
                p->vy = gospel_cam_other->pos.vy + gospel_cam_other->vel.vy * gospel_cam_other->frames;
                p->vz = gospel_cam_other->pos.vz + gospel_cam_other->vel.vz * gospel_cam_other->frames;
            } else {
                p->vx = gospel_cam_other->pos.vx;
                p->vy = gospel_cam_other->pos.vy;
                p->vz = gospel_cam_other->pos.vz;
            }
            d->vx -= p->vx;
            d->vy -= p->vy;
            d->vz -= p->vz;
            gospel_cam_point->step = (SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz) - gospel_cam_point->dist) /
                               gospel_cam_point->frames;
            break;
        case 4:
            gospel_cam_point->frames = gospel_script_word(&t->pc);
            d->vx = *t->pc++ - gospel_cam_point->pos.vx;
            d->vy = *t->pc++ - gospel_cam_point->pos.vy;
            d->vz = *t->pc++ - gospel_cam_point->pos.vz;
            gospel_cam_point->base.vx = (d->vx - gospel_cam_point->vel.vx * gospel_cam_point->frames) * 2 /
                                  (gospel_cam_point->frames * gospel_cam_point->frames);
            gospel_cam_point->base.vy = (d->vy - gospel_cam_point->vel.vy * gospel_cam_point->frames) * 2 /
                                  (gospel_cam_point->frames * gospel_cam_point->frames);
            gospel_cam_point->base.vz = (d->vz - gospel_cam_point->vel.vz * gospel_cam_point->frames) * 2 /
                                  (gospel_cam_point->frames * gospel_cam_point->frames);
            break;
        case 5:
            gospel_cam_point->frames = gospel_script_word(&t->pc);
            gospel_cam_point->sines = *t->pc++;
            gospel_cam_point->dist = 0;
            gospel_cam_point->base.vx = gospel_cam_point->pos.vx;
            gospel_cam_point->base.vy = gospel_cam_point->pos.vy;
            gospel_cam_point->base.vz = gospel_cam_point->pos.vz;
            gospel_cam_point->step = 0x1000 / gospel_cam_point->frames;
            gospel_cam_point->vel.vx = *t->pc++ - gospel_cam_point->pos.vx;
            gospel_cam_point->vel.vy = *t->pc++ - gospel_cam_point->pos.vy;
            gospel_cam_point->vel.vz = *t->pc++ - gospel_cam_point->pos.vz;
            break;
        case 6:
            if (!(gospel_cam_point->actor = *t->pc++))
                gospel_cam_point->actor = t->actor;
            gospel_cam_point->bone = *t->pc++;
            break;
        case 7:
            gospel_cam_point->actor = -1;
            break;
        case 0:
        case 8:
            gospel_cam_point->frames = gospel_script_word(&t->pc);
            break;
        default:
            t->state = -1;
            return;
        }
    }
    gospel_cam_point = &gospel_eye;
    gospel_cam_other = &gospel_look;
    for (i = 0; i < 2; i++) {
        switch (gospel_cam_point->op) {
        case 4:
            gospel_cam_point->vel.vx += gospel_cam_point->base.vx;
            gospel_cam_point->vel.vy += gospel_cam_point->base.vy;
            gospel_cam_point->vel.vz += gospel_cam_point->base.vz;
        case 2:
            gospel_cam_point->pos.vx += gospel_cam_point->vel.vx;
            gospel_cam_point->pos.vy += gospel_cam_point->vel.vy;
            gospel_cam_point->pos.vz += gospel_cam_point->vel.vz;
            break;
        case 3:
            gospel_cam_point->base.vx += gospel_cam_point->vel.vx;
            gospel_cam_point->base.vy += gospel_cam_point->vel.vy;
            gospel_cam_point->base.vz += gospel_cam_point->vel.vz;
            gospel_cam_point->dist += gospel_cam_point->step;
            v->vx = gospel_cam_other->pos.vx - gospel_cam_point->base.vx;
            v->vy = gospel_cam_other->pos.vy - gospel_cam_point->base.vy;
            v->vz = gospel_cam_other->pos.vz - gospel_cam_point->base.vz;
            VectorNormalS(v, d);
            gospel_cam_point->pos.vx = gospel_cam_other->pos.vx - (d->vx * gospel_cam_point->dist >> 12);
            gospel_cam_point->pos.vy = gospel_cam_other->pos.vy - (d->vy * gospel_cam_point->dist >> 12);
            gospel_cam_point->pos.vz = gospel_cam_other->pos.vz - (d->vz * gospel_cam_point->dist >> 12);
            break;
        case 5:
            s = gospel_cam_point->dist += gospel_cam_point->step;
            for (k = 0; k < gospel_cam_point->sines; k++)
                s = rsin(s / 4);
            gospel_cam_point->pos.vx = gospel_cam_point->base.vx + (gospel_cam_point->vel.vx * s >> 12);
            gospel_cam_point->pos.vy = gospel_cam_point->base.vy + (gospel_cam_point->vel.vy * s >> 12);
            gospel_cam_point->pos.vz = gospel_cam_point->base.vz + (gospel_cam_point->vel.vz * s >> 12);
            break;
        case 0:
        case 1:
            break;
        }
        gospel_cam_point->frames--;
        gospel_cam_point = &gospel_look;
        gospel_cam_other = &gospel_eye;
    }
place:
    if (t->space) {
        if (gospel_eye.op != 8) {
            SetRotMatrix(t->space);
            SetTransMatrix(t->space);
            if (gospel_eye.actor == -1) {
                RotTrans(&gospel_eye.pos, v, &flag);
                D_80158D00.x = v->vx;
                D_80158D00.y = v->vy;
                D_80158D00.z = v->vz;
            } else {
                ApplyRotMatrix(&gospel_eye.pos, v);
                if (gospel_eye.bone != -1) {
                    battle_bone_position(gospel_eye.actor, gospel_eye.bone, d);
                } else {
                    d->vx = D_801518E4[gospel_eye.actor].node.pos.vx;
                    d->vy = D_801518E4[gospel_eye.actor].node.pos.vy;
                    d->vz = D_801518E4[gospel_eye.actor].node.pos.vz;
                }
                D_80158D00.x = v->vx + d->vx;
                D_80158D00.y = v->vy + d->vy;
                D_80158D00.z = v->vz + d->vz;
                SetRotMatrix(t->space);
                SetTransMatrix(t->space);
            }
        }
        if (gospel_look.op == 8)
            return;
        if (gospel_look.actor == -1) {
            RotTrans(&gospel_look.pos, v, &flag);
            D_801031E8.x = v->vx;
            D_801031E8.y = v->vy;
            D_801031E8.z = v->vz;
        } else {
            ApplyRotMatrix(&gospel_look.pos, v);
            if (gospel_look.bone != -1) {
                battle_bone_position(gospel_look.actor, gospel_look.bone, d);
            } else {
                d->vx = D_801518E4[gospel_look.actor].node.pos.vx;
                d->vy = D_801518E4[gospel_look.actor].node.pos.vy;
                d->vz = D_801518E4[gospel_look.actor].node.pos.vz;
            }
            D_801031E8.x = v->vx + d->vx;
            D_801031E8.y = v->vy + d->vy;
            D_801031E8.z = v->vz + d->vz;
        }
    } else {
        if (gospel_eye.op != 8)
            *(SVECTOR *)&D_80158D00 = gospel_eye.pos;
        if (gospel_look.op != 8)
            *(SVECTOR *)&D_801031E8 = gospel_look.pos;
    }
}

void gospel_camera_start(short *pc, MATRIX *space, int actor)
{
    GospelCamera *t = (GospelCamera *)&D_80162978[battle_task_start(gospel_camera_task)];

    t->pc = pc;
    t->space = space;
    t->actor = actor;
}

void gospel_pool_clear(void)
{
    int i;

    for (i = 0; i < 300; i++)
        gospel_pool_fns[i] = 0;
}

GospelBit *gospel_pool_add(void (*fn)(GospelBit *b))
{
    int i;

    for (i = 0; i < 300; i++) {
        if (!gospel_pool_fns[i]) {
            gospel_pool_fns[i] = fn;
            gospel_pool[i].state = 0;
            gospel_pool[i].frame = 0;
            return &gospel_pool[i];
        }
    }
    return 0;
}

/* Runs the pool; ends once it's empty and the last task. */
void gospel_pool_task(void)
{
    GospelTask *t = (GospelTask *)&D_80162978[D_8015169C];
    int i, live = 0;

    for (i = 0; i < 300; i++) {
        if (!gospel_pool_fns[i])
            continue;
        gospel_pool_fns[i](&gospel_pool[i]);
        if (gospel_pool[i].state == -1)
            gospel_pool_fns[i] = 0;
        else
            live++;
    }
    if (!live && D_80162080 < 2)
        t->state = -1;
}

/* A starburst: a white fan of 16 triangles fading to black at its rim, grows over 2 frames and shrinks over 2. */
void gospel_burst_task(void)
{
    GospelBurst *t = (GospelBurst *)&D_80162978[D_8015169C];
    GospelG3 *p;
    VECTOR unused; /* declared and never used: the game's frame has room for it */
    int f = t->frame;
    int r, i, k;

    if (f < 2) {
        k = f << 11;
        r = t->radius * k >> 12;
    } else if ((f -= 2) < 2) {
        k = (f << 12) >> 1;
        r = t->radius * (0x1000 - k) >> 12;
    } else {
        t->state = -1;
        return;
    }
    p = gospel_packet;
    for (i = 0; i < 16; i++) {
        p->tag = 0x06000000;
        p->rgbc0 = 0x32FFFFFF;
        p->rgbc1 = 0;
        p->rgbc2 = 0;
        p->x0 = t->x;
        p->y0 = t->y;
        p->x1 = t->x + (r * rsin(i << 8) >> 12);
        p->y1 = t->y + (r * rcos(i << 8) >> 12);
        p->x2 = t->x + (r * rsin((i + 1) << 8) >> 12);
        p->y2 = t->y + (r * rcos((i + 1) << 8) >> 12);
        AddPrim(&D_801517C0->tail[5], p++);
    }
    gospel_packet = p;
    if (!D_80062D98)
        t->frame++;
}

/* The starbursts: for 22 frames a few each frame (a quarter to one), at random on the right of the screen. */
void gospel_bursts_task(void)
{
    GospelTask *t = (GospelTask *)&D_80162978[D_8015169C];
    GospelBurst *b;

    if (D_80062D98)
        return;
    while (gospel_burst_count >= 0x100) {
        b = (GospelBurst *)&D_80162978[battle_task_start(gospel_burst_task)];
        b->x = rand() % 120 + 200;
        b->y = rand() % 60 - 30;
        b->radius = rand() % 100 + 100;
        gospel_burst_count -= 0x100;
    }
    gospel_burst_count += rand() % 192 + 64;
    if (++t->frame >= 22)
        t->state = -1;
}

/* A streak's splash on the floor: its flipbook. */
void gospel_splash(GospelBit *b)
{
    gospel_splash_matrix.t[0] = b->pos.vx;
    gospel_splash_matrix.t[2] = b->pos.vz;
    CompMatrix(&gospel_view, &gospel_splash_matrix, gospel_splash_scratch);
    SetRotMatrix(gospel_splash_scratch);
    SetTransMatrix(gospel_splash_scratch);
    gospel_splash_sprites.frame = b->frame;
    gospel_packet = battle_draw_sprite_set(&gospel_splash_sprites, D_801517C0->ot, 12, gospel_packet);
    if (D_80062D98)
        return;
    if (++b->frame >= gospel_splash_book[0])
        b->state = -1;
}

/* A streak of light falling: a line from where it is to where it will be; on the floor, a splash. */
void gospel_streak(GospelBit *b)
{
    GospelBit *splash;
    GospelLine *p;

    gospel_streak_scratch->next.vx = b->pos.vx + b->vel.vx;
    gospel_streak_scratch->next.vy = b->pos.vy + b->vel.vy;
    gospel_streak_scratch->next.vz = b->pos.vz + b->vel.vz;
    if (gospel_streak_scratch->next.vy > 0) {
        splash = gospel_pool_add(gospel_splash);
        splash->pos.vx = gospel_streak_scratch->next.vx;
        splash->pos.vy = 0;
        splash->pos.vz = gospel_streak_scratch->next.vz;
        b->state = -1;
        return;
    }
    SetRotMatrix(&gospel_view);
    SetTransMatrix(&gospel_view);
    p = gospel_packet;
    gospel_streak_scratch->otz = RotTransPers3(&b->pos, &gospel_streak_scratch->next, &gospel_streak_scratch->next, (long *)&p->x0, (long *)&p->x1,
                                    (long *)&p->x1, &gospel_streak_scratch->p, &gospel_streak_scratch->flag);
    if (!(gospel_streak_scratch->flag & 0x60000)) {
        p->tag = 0x04000000;
        p->rgbc0 = 0x52202020;
        p->rgbc1 = 0x606060;
        AddPrim(&D_801517C0->ot[gospel_streak_scratch->otz >> 2], p);
        gospel_packet = p + 1;
    }
    if (D_80062D98)
        return;
    b->pos.vx = gospel_streak_scratch->next.vx;
    b->pos.vy = gospel_streak_scratch->next.vy;
    b->pos.vz = gospel_streak_scratch->next.vz;
}

/* The streaks: more and more over 22 frames, a steady rain for 18, then fewer over 20, gathered in to half the
 * spread. */
void gospel_rain_task(void)
{
    GospelTask *t = (GospelTask *)&D_80162978[D_8015169C];
    GospelBit *b;
    int f, n, narrow, k;

    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 22) {
        narrow = 0;
        k = (f << 12) / 22;
        n = 0x1000 * k >> 12;
    } else if ((f -= 22) < 18) {
        n = 0x1000;
        narrow = 0;
    } else if ((f -= 18) < 20) {
        narrow = 1;
        k = (f << 12) / 20;
        n = 0x1000 * (0x1000 - k) >> 12;
    } else {
        t->state = -1;
        return;
    }    for (n += (n * t->frame) & 0xFF; n >= 0x100;) {
        b = gospel_pool_add(gospel_streak);
        n -= 0x100;
        b->pos.vx = (rand() % 4000 - 2000) >> narrow;
        b->pos.vy = rand() % 500 - 5000;
        b->pos.vz = (rand() % 4000 - 2000) >> narrow;
        b->vel.vy = 500;
        b->vel.vz = -50;
        b->vel.vx = 0;
    }
    t->frame++;
}

/* The ring of light at gospel_ring_matrix, scaled: a band from colour (inner) to black (outer), and over the rest of the
 * screen, round its far half and outside its near half, flat quads of the colour. */
void gospel_ring_draw(unsigned int col, int scale)
{
    unsigned int *ot1;
    unsigned int *ot;
    GospelG4 *p;
    GospelF4 *q;
    unsigned int g4col, f4col;
    long otz;
    int i, a;

    CompMatrix(&gospel_view, &gospel_ring_matrix, &gospel_ring_scratch->m);
    battle_square_matrix(&gospel_ring_scratch->m);
    gospel_ring_scratch->scale.vx = gospel_ring_scratch->scale.vy = gospel_ring_scratch->scale.vz = scale;
    ScaleMatrix(&gospel_ring_scratch->m, &gospel_ring_scratch->scale);
    SetRotMatrix(&gospel_ring_scratch->m);
    SetTransMatrix(&gospel_ring_scratch->m);
    for (i = 0; i < 32; i++) {
        a = i << 7;
        gospel_ring_scratch->outer[i].vx = rcos(a) * 800 >> 12;
        gospel_ring_scratch->outer[i].vy = 0;
        gospel_ring_scratch->outer[i].vz = rsin(a) * 800 >> 12;
        gospel_ring_scratch->inner[i].vx = rcos(a) * 1000 >> 12;
        gospel_ring_scratch->inner[i].vy = 0;
        gospel_ring_scratch->inner[i].vz = rsin(a) * 1000 >> 12;
    }
    ot1 = &D_801517C0->ot[1];
    battle_add_draw_mode(ot1, 0x20);
    g4col = col | 0x3A000000;
    f4col = col | 0x2A000000;
    p = gospel_packet;
    for (i = 0; i < 16; i++) {
        otz = RotAverage4(&gospel_ring_scratch->inner[i], &gospel_ring_scratch->inner[i + 1], &gospel_ring_scratch->outer[i],
                          &gospel_ring_scratch->outer[i + 1], (long *)&p->x0, (long *)&p->x1, (long *)&p->x2, (long *)&p->x3,
                          &gospel_ring_scratch->p, &gospel_ring_scratch->flag);
        gospel_ring_scratch->otz = otz;
        if (gospel_ring_scratch->flag & 0x60000)
            continue;
        ot = &D_801517C0->ot[otz >> 2];
        battle_add_draw_mode(ot, 0x20);
        p->tag = 0x08000000;
        p->rgbc0 = p->rgbc1 = g4col;
        p->rgbc2 = p->rgbc3 = 0;
        AddPrim(ot, p);
        q = (GospelF4 *)(p + 1);
        q->tag = 0x05000000;
        q->rgbc = f4col;
        q->y0 = q->y1 = 0;
        q->x0 = q->x2 = p->x0;
        q->x1 = q->x3 = p->x1;
        q->y2 = p->y0;
        q->y3 = p->y1;
        AddPrim(ot, q);
        battle_add_draw_mode(ot, 0x40);
        if (i == 0) {
            q++;
            q->tag = 0x05000000;
            q->rgbc = f4col;
            q->x1 = q->x3 = 320;
            q->y0 = q->y1 = 0;
            q->x0 = q->x2 = p->x0;
            q->y2 = q->y3 = p->y0;
            AddPrim(ot1, q);
            q++;
            q->tag = 0x05000000;
            q->rgbc = f4col;
            q->x1 = q->x3 = 320;
            q->x0 = p->x0;
            q->x2 = p->x2;
            q->y0 = q->y1 = p->y0;
            q->y2 = q->y3 = p->y2;
            AddPrim(ot1, q);
        } else if (i == 15) {
            q++;
            q->tag = 0x05000000;
            q->rgbc = f4col;
            q->x0 = q->x2 = 0;
            q->y0 = q->y1 = 0;
            q->x1 = q->x3 = p->x1;
            q->y2 = q->y3 = p->y1;
            AddPrim(ot1, q);
            q++;
            q->tag = 0x05000000;
            q->rgbc = f4col;
            q->x0 = q->x2 = 0;
            q->x1 = p->x1;
            q->x3 = p->x3;
            q->y0 = q->y1 = p->y1;
            q->y2 = q->y3 = p->y3;
            AddPrim(ot1, q);
        }
        p = (GospelG4 *)(q + 1);
    }
    for (i = 16; i < 32; i++) {
        otz = RotAverage4(&gospel_ring_scratch->outer[i], &gospel_ring_scratch->outer[(i + 1) % 32], &gospel_ring_scratch->inner[i],
                          &gospel_ring_scratch->inner[(i + 1) % 32], (long *)&p->x0, (long *)&p->x1, (long *)&p->x2,
                          (long *)&p->x3, &gospel_ring_scratch->p, &gospel_ring_scratch->flag);
        gospel_ring_scratch->otz = otz;
        if (gospel_ring_scratch->flag & 0x60000)
            continue;
        p->tag = 0x08000000;
        p->rgbc0 = p->rgbc1 = 0x3A000000;
        p->rgbc2 = p->rgbc3 = col;
        AddPrim(ot1, p);
        q = (GospelF4 *)(p + 1);
        q->tag = 0x05000000;
        q->rgbc = (col | 0x2A000000);
        q->y2 = q->y3 = 166;
        q->x0 = q->x2 = p->x2;
        q->x1 = q->x3 = p->x3;
        q->y0 = p->y2;
        q->y1 = p->y3;
        AddPrim(ot1, q);
        if (i == 16) {
            q++;
            q->tag = 0x05000000;
            q->rgbc = (col | 0x2A000000);
            q->x0 = q->x2 = 0;
            q->x1 = p->x0;
            q->x3 = p->x2;
            q->y0 = q->y1 = p->y0;
            q->y2 = q->y3 = p->y2;
            AddPrim(ot1, q);
            q++;
            q->tag = 0x05000000;
            q->rgbc = (col | 0x2A000000);
            q->x0 = q->x2 = 0;
            q->y2 = q->y3 = 166;
            q->x1 = q->x3 = p->x2;
            q->y0 = q->y1 = p->y2;
            AddPrim(ot1, q);
        } else if (i == 31) {
            q++;
            q->tag = 0x05000000;
            q->rgbc = (col | 0x2A000000);
            q->x1 = q->x3 = 320;
            q->x0 = p->x1;
            q->x2 = p->x3;
            q->y0 = q->y1 = p->y1;
            q->y2 = q->y3 = p->y3;
            AddPrim(ot1, q);
            q++;
            q->tag = 0x05000000;
            q->rgbc = (col | 0x2A000000);
            q->x1 = q->x3 = 320;
            q->y2 = q->y3 = 166;
            q->x0 = q->x2 = p->x3;
            q->y0 = q->y1 = p->y3;
            AddPrim(ot1, q);
        }
        p = (GospelG4 *)(q + 1);
    }
    battle_add_draw_mode(ot1, 0x40);
    gospel_packet = p;
}

/* The ring: brightens to white over 25 frames, holds 10, spreads out over 30. */
void gospel_ring_task(void)
{
    GospelTask *t = (GospelTask *)&D_80162978[D_8015169C];
    int f = t->frame;
    int k, col, scale;

    if (f < 25) {
        k = (f << 12) / 25;
        col = 255 * k >> 12;
        col = col | col << 8 | col << 16;
        scale = 0xA00;
    } else if ((f -= 25) < 10) {
        col = 0xFFFFFF;
        scale = 0xA00;
    } else if ((f -= 10) < 30) {
        col = 0xFFFFFF;
        k = (f << 12) / 30;
        scale = (0x3E00 * k >> 12) + 0xA00;
    } else {
        t->state = -1;
        return;
    }
    gospel_ring_draw(col, scale);
    if (!D_80062D98)
        t->frame++;
}

/* The cone of light: its texture scrolls down for 40 frames. */
void gospel_cone_task(void)
{
    GospelTask *t = (GospelTask *)&D_80162978[D_8015169C];

    if (t->frame < 40) {
        gospel_cone_draw.uv = ((t->frame << 12) / 40) * 256 >> 16;
    } else {
        t->state = -1;
        return;
    }
    CompMatrix(&gospel_view, &gospel_cone_matrix, gospel_cone_scratch);
    SetRotMatrix(gospel_cone_scratch);
    SetTransMatrix(gospel_cone_scratch);
    gospel_packet = battle_draw_part(&gospel_cone_draw, &D_801517C0->ot[4095], 0, gospel_packet);
    if (!D_80062D98)
        t->frame++;
}

/* The spinning model: 30 frames. */
void gospel_spinner_task(void)
{
    GospelTask *t = (GospelTask *)&D_80162978[D_8015169C];

    CompMatrix(&gospel_view, &gospel_spinner_matrix, gospel_spinner_scratch);
    SetRotMatrix(gospel_spinner_scratch);
    SetTransMatrix(gospel_spinner_scratch);
    gospel_packet = battle_draw_part(&gospel_spinner_draw, &D_801517C0->ot[4095], 0, gospel_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= 30) {
        t->state = -1;
        return;
    }
    RotMatrixY(-4, &gospel_spinner_matrix);
}

/* A twisting column: its morph key of the frame, on its circle, turning and rising; 30 frames. */
void gospel_column_task(void)
{
    GospelColumn *t = (GospelColumn *)&D_80162978[D_8015169C];
    SVECTOR unused = {0, 0, 0}; /* initialised and never used */
    SVECTOR *from, *to;
    int i;

    to = (SVECTOR *)gospel_column_vertices;
    from = gospel_column_keys[t->state];
    for (i = 0; i < 259; i++)
        *to++ = *from++;
    RotMatrixYXZ(&t->turn, &gospel_column_scratch->m);
    gospel_column_scratch->m.t[0] = t->radius * rsin(t->turn.vy) >> 12;
    gospel_column_scratch->m.t[1] = t->y;
    gospel_column_scratch->m.t[2] = t->radius * rcos(t->turn.vy) >> 12;
    gospel_column_scratch->scale.vx = gospel_column_scratch->scale.vy = gospel_column_scratch->scale.vz = 0x100;
    ScaleMatrix(&gospel_column_scratch->m, &gospel_column_scratch->scale);
    CompMatrix(&gospel_view, &gospel_column_scratch->m, &gospel_column_scratch->m);
    SetRotMatrix(&gospel_column_scratch->m);
    SetTransMatrix(&gospel_column_scratch->m);
    gospel_packet = battle_draw_part(&gospel_column_draw, D_801517C0->ot, 12, gospel_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= 30) {
        t->state = -1;
        return;
    }
    t->y += t->rise;
    t->turn.vy += t->spin;
    t->state = (t->state + 1) % 10;
}

/* A falling spark: stretches in over 5 frames, then fades over 5. */
void gospel_spark_task(void)
{
    GospelTask *t = (GospelTask *)&D_80162978[D_8015169C];
    int f;

    gospel_spark_scratch->scale.vy = gospel_spark_scratch->scale.vz = 0x1000;
    f = t->frame;
    if (f < 5) {
        gospel_spark_scratch->scale.vx = ((f << 12) / 5) * 0x1000 >> 12;
        gospel_spark_draw.shade = 0;
    } else if ((f -= 5) < 5) {
        gospel_spark_scratch->scale.vx = 0x1000;
        gospel_spark_draw.shade = (f << 12) / 5;
    } else {
        t->state = -1;
        return;
    }
    RotMatrixYXZ(&t->v, &gospel_spark_scratch->m);
    gospel_spark_scratch->m.t[0] = t->pos.vx;
    gospel_spark_scratch->m.t[1] = t->pos.vy;
    gospel_spark_scratch->m.t[2] = t->pos.vz;
    ScaleMatrix(&gospel_spark_scratch->m, &gospel_spark_scratch->scale);
    CompMatrix(&gospel_view, &gospel_spark_scratch->m, &gospel_spark_scratch->m);
    SetRotMatrix(&gospel_spark_scratch->m);
    SetTransMatrix(&gospel_spark_scratch->m);
    SetFarColor(0, 0, 0);
    gospel_packet = battle_draw_part(&gospel_spark_draw, D_801517C0->ot, 12, gospel_packet);
    if (!D_80062D98)
        t->frame++;
}

/* The falling sparks: one a frame for 20 frames, at random round the middle, high up. */
void gospel_sparks_task(void)
{
    GospelTask *t = (GospelTask *)&D_80162978[D_8015169C];
    GospelTask *p;
    int i, a;

    if (D_80062D98)
        return;
    for (i = 0; i < 1; i++) {
        p = (GospelTask *)&D_80162978[battle_task_start(gospel_spark_task)];
        a = rand() & 0xFFF;
        p->pos.vx = rsin(a) * 500 >> 12;
        p->pos.vy = -10000;
        p->pos.vz = rcos(a) * 500 >> 12;
        p->v.vx = 0x200;
        p->v.vy = a;
        p->v.vz = 0;
    }
    if (++t->frame >= 20)
        t->state = -1;
}

/* A glowing shape: swells along its way over 10 frames, then fades over 5. */
void gospel_shape_task(void)
{
    GospelTask *t = (GospelTask *)&D_80162978[D_8015169C];
    int f = t->frame;
    int k;

    if (f < 10) {
        k = (f << 12) / 10;
        gospel_shape_matrix.t[0] = t->pos.vx + (t->v.vx * k >> 12);
        gospel_shape_matrix.t[1] = t->pos.vy + (t->v.vy * k >> 12);
        gospel_shape_matrix.t[2] = t->pos.vz + (t->v.vz * k >> 12);
        gospel_shape_draw.shade = 0;
    } else if ((f -= 10) < 5) {
        k = (f << 12) / 5;
        gospel_shape_matrix.t[0] = t->pos.vx + t->v.vx;
        gospel_shape_matrix.t[1] = t->pos.vy + t->v.vy;
        gospel_shape_matrix.t[2] = t->pos.vz + t->v.vz;
        gospel_shape_draw.shade = k;
    } else {
        t->state = -1;
        return;
    }
    gospel_shape_matrix.m[0][0] = gospel_shape_matrix.m[1][1] = gospel_shape_matrix.m[2][2] = t->scale;
    SetRotMatrix(&gospel_shape_matrix);
    SetTransMatrix(&gospel_shape_matrix);
    SetFarColor(0, 0, 0);
    gospel_packet = battle_draw_part(&gospel_shape_draw, &D_801517C0->tail[5], 0, gospel_packet);
    if (!D_80062D98)
        t->frame++;
}

/* A spark of the second fall: stretches in over 5 frames, then fades over 10. */
void gospel_spark2_task(void)
{
    GospelTask *t = (GospelTask *)&D_80162978[D_8015169C];
    int f, k;

    gospel_spark2_scratch->scale.vy = gospel_spark2_scratch->scale.vz = 0x2000;
    f = t->frame;
    if (f < 5) {
        k = (f << 12) / 5;
        gospel_spark2_scratch->scale.vx = 0x3000 * k >> 12;
        gospel_spark2_draw.shade = 0;
    } else if ((f -= 5) < 10) {
        k = (f << 12) / 10;
        gospel_spark2_scratch->scale.vx = 0x3000;
        gospel_spark2_draw.shade = k;
    } else {
        t->state = -1;
        return;
    }
    RotMatrixYXZ(&t->v, &gospel_spark2_scratch->m);
    gospel_spark2_scratch->m.t[0] = t->pos.vx;
    gospel_spark2_scratch->m.t[1] = t->pos.vy;
    gospel_spark2_scratch->m.t[2] = t->pos.vz;
    ScaleMatrix(&gospel_spark2_scratch->m, &gospel_spark2_scratch->scale);
    CompMatrix(&gospel_view, &gospel_spark2_scratch->m, &gospel_spark2_scratch->m);
    SetRotMatrix(&gospel_spark2_scratch->m);
    SetTransMatrix(&gospel_spark2_scratch->m);
    SetFarColor(0, 0, 0);
    gospel_packet = battle_draw_part(&gospel_spark2_draw, D_801517C0->ot, 12, gospel_packet);
    if (!D_80062D98)
        t->frame++;
}

/* The second fall: a spark a frame for 15 frames, each a quarter to three quarters of a turn on from the last. */
void gospel_sparks2_task(void)
{
    GospelTask *t = (GospelTask *)&D_80162978[D_8015169C];
    GospelTask *p;
    int n;

    if (D_80062D98)
        return;
    n = 0x100;
    for (n += (n * t->frame) & 0xFF; n >= 0x100;) {
        p = (GospelTask *)&D_80162978[battle_task_start(gospel_spark2_task)];
        n -= 0x100;
        gospel_spark2_turn += 0x400 + (rand() & 0x7FF);
        p->pos.vx = rsin(gospel_spark2_turn) * 500 >> 12;
        p->pos.vy = -7500;
        p->pos.vz = rcos(gospel_spark2_turn) * 500 >> 12;
        p->v.vx = 0xC0;
        p->v.vz = 0;
        p->v.vy = gospel_spark2_turn;
    }
    if (++t->frame >= 15)
        t->state = -1;
}

/* A sparkle: its flipbook, fogged into its colour as it goes, rising. */
void gospel_sparkle_task(void)
{
    GospelTask *t = (GospelTask *)&D_80162978[D_8015169C];
    unsigned short f = t->frame;
    int k;

    k = (f << 12) / gospel_sparkle_book[0];
    gospel_sparkle_sprites.frame = f;
    SetFarColor(gospel_sparkle_fogs[t->state].r, gospel_sparkle_fogs[t->state].g, gospel_sparkle_fogs[t->state].b);
    DpqColor(&gospel_sparkle_colour, k, (CVECTOR *)&gospel_sparkle_sprites.r);
    gospel_sparkle_sprites.code = 0x2E;
    battle_place_scaled(&t->pos, t->scale, -500);
    gospel_packet = battle_draw_sprite_set(&gospel_sparkle_sprites, D_801517C0->ot, 12, gospel_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= gospel_sparkle_book[0]) {
        t->state = -1;
        return;
    }
    t->pos.vy -= 20;
}

/* A target's task: a sparkle a frame round its bone for 15 frames, then the hit. */
void gospel_target_task(void)
{
    GospelTask *t = (GospelTask *)&D_80162978[D_8015169C];
    GospelTask *p;
    int i;

    if (D_80062D98)
        return;
    for (i = 0; i < 1; i++) {
        p = (GospelTask *)&D_80162978[battle_task_start(gospel_sparkle_task)];
        p->state = rand() % 3;
        p->pos.vx = t->pos.vx + (rand() % 1600 - 800);
        p->pos.vy = t->pos.vy + (rand() % 1600 - 800);
        p->pos.vz = t->pos.vz + (rand() % 1600 - 800);
        p->scale = rand() % 2048 + 0x1800;
    }
    if (++t->frame >= 15) {
        battle_queue_target_hit(t->state);
        t->state = -1;
    }
}

void gospel_target(int target, int arg)
{
    GospelTask *t = (GospelTask *)&D_80162978[battle_task_start(gospel_target_task)];

    t->state = target;
    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
}

/* The timeline: the dark and the rain, the ring, the cone, the model, columns, sparks and shapes, the second fall and
 * the targets' sparkles; the stage back on at frame 165. */
void gospel_timeline_task(void)
{
    GospelTask *t = (GospelTask *)&D_80162978[D_8015169C];
    GospelTask *p; /* a column's too: one pointer for both, as the game's registers have it */
    int f, i, a;

    CompMatrix(&D_800FA63C.m, &gospel_frame, &gospel_view);
    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 14) {
        if (!f) {
            D_800F5B70 = 0;
            D_800F5B71 = 0;
            D_800F5B72 = 0;
            battle_ease_start(0x800, 10);
            battle_task_start(gospel_rain_task);
            battle_sound(0x20, 0x40, 0x242);
        }
    } else if ((f -= 14) < 8) {
    } else if ((f -= 8) < 8) {
    } else if ((f -= 8) < 10) {
    } else if ((f -= 10) < 25) {
        if (!f) {
            battle_task_start(gospel_ring_task);
            battle_ease_start(0, 25);
        }
    } else if ((f -= 25) < 10) {
        if (!f)
            battle_task_start(gospel_cone_task);
    } else if ((f -= 10) < 5) {
    } else if ((f -= 5) < 5) {
    } else if ((f -= 5) < 20) {
    } else if ((f -= 20) < 10) {
        if (!f) {
            battle_task_start(gospel_spinner_task);
            for (i = 0; i < 3; i++) {
                p = (GospelTask *)&D_80162978[battle_task_start(gospel_column_task)];
                ((GospelColumn *)p)->state = rand() % 10;
                a = (i << 12) / 3 + rand() % 341;
                ((GospelColumn *)p)->radius = rand() % 100 + 400;
                ((GospelColumn *)p)->y = rand() % 1500 - 10000;
                ((GospelColumn *)p)->rise = rand() % 40 - 20;
                ((GospelColumn *)p)->turn.vx = 0x200;
                ((GospelColumn *)p)->turn.vy = a;
                ((GospelColumn *)p)->turn.vz = 0;
                ((GospelColumn *)p)->spin = rand() % 64 - 32;
            }
            battle_task_start(gospel_sparks_task);
            for (i = 0; i < 5; i++) {
                p = (GospelTask *)&D_80162978[battle_task_start(gospel_shape_task)];
                p->pos.vy = -600;
                p->pos.vx = 0;
                p->pos.vz = 0x1000;
                p->v.vx = i * 200;
                p->v.vy = i * 240;

                p->v.vz = 0;
                p->scale = rand() % 768 + 256;
            }
        }
    } else if ((f -= 10) < 20) {
    } else if ((f -= 20) < 30) {
        if (!f) {
            battle_task_start(gospel_sparks2_task);
            battle_each_target(gospel_targets, 0, 0, gospel_target);
        }
    } else {
        D_800F8380 = 0;
        t->state = -1;
    }
    t->frame++;
}

/* Swaps the packet buffers (the TIM's room, now it's in VRAM) each frame; ends when it and the pool are the last. */
void gospel_flip_task(void)
{
    GospelTask *t = (GospelTask *)&D_80162978[D_8015169C];
    unsigned char *p = gospel_tim;

    if (!t->frame)
        p += 0x8000;
    gospel_packet = p;
    t->frame ^= 1;
    if (D_80162080 < 3) {
        t->state = -1;
        D_800FAFDC = 0;
    }
}

void gospel_begin(int targets, int attacker)
{
    SVECTOR mid;

    battle_queue_tim(gospel_tim, 0, 0, 0);
    battle_task_start(gospel_flip_task);
    gospel_targets = targets;
    battle_targets_middle(targets, &mid);
    gospel_turn.vy = D_801518E4[attacker].node.rot.vy + 0x800;
    RotMatrixYXZ(&gospel_turn, &gospel_frame);
    gospel_frame.t[0] = D_801518E4[attacker].node.pos.vx;
    gospel_frame.t[2] = D_801518E4[attacker].node.pos.vz;
    gospel_pool_clear();
    battle_task_start(gospel_pool_task);
    if (rand() & 0x100)
        gospel_camera_start(gospel_script_a, &gospel_frame, attacker);
    else
        gospel_camera_start(gospel_script_b, &gospel_frame, attacker);
    battle_task_start(gospel_timeline_task);
    D_800FAFDC = 1;
    D_800F8380 |= 8;
}
