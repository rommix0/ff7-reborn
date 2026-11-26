/* MAGIC/LASBOSS.BIN: the camera script's switch tables to 0x801B0040, the code to 0x801B2B88, then its texture (the
 * second packet buffer once it is in VRAM), models, sprites and camera script, and the first packet buffer. At the
 * attacker's bone 15 a glowing orb grows for 70 frames, throwing sparks and flares, while sprites spiral up round it;
 * at 70 the view flashes and a spinning model bursts there; at 110 a model stretches out along the ground towards the
 * targets, throwing up sparks; from 130 to 190 two waves every 10 frames roll over the targets amid sparks and flares,
 * the waves thinning from 170; the targets are hit at 180. A camera script runs the whole time, the camera shakes for
 * the first 70 frames. Sounds 0x13D, 0x182 and 0x241, 0x13E. GCC 2.6.3, ASPSX 2.21, -G0, divides checked
 * (--expand-div). */

#include "magic.h"

/* battle_scene.c's: a flipbook of sprites, battle_draw_sprite_set draws its frame. */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned int rgbc;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

/* Every task of the file but the camera's: what v and x14-x1A hold differs by task. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v; /* a speed, a turn, or (the timeline) the targets' middle */
    short x14; /* an angle */
    short x16;
    short x18; /* a scale or a radius */
    short x1A; /* a scale */
} LasbossTask;
#define TASK(i) ((LasbossTask *)&D_80162978[i])

/* The camera script's task: its words at pc. */
typedef struct {
    short state, frame;
    short pad4[4];
    short *pc;
    MATRIX *space; /* what the points are placed under, or none */
    short actor; /* word 6's actor 0 */
} LasbossCamera;

/* The eye or the point it looks at (lasboss_eye, lasboss_look), as the camera script drives it. */
typedef struct {
    short op; /* the word running; 9 not driven */
    short frames; /* left of it */
    int dist, step; /* word 3: from the other point; word 5: the ease, 0-0x1000 */
    short actor, bone; /* hung on, -1 none */
    SVECTOR pos;
    SVECTOR base; /* word 3: the swing's centre; word 4: the acceleration; word 5: the start */
    SVECTOR vel;
    short curve; /* word 5's, as lasboss_ease takes it */
    short pad2A;
} LasbossCamPoint;

MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *RotMatrixZYX(SVECTOR *r, MATRIX *m);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
SVECTOR *RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
VECTOR *ApplyRotMatrix(SVECTOR *v0, VECTOR *v1);
int VectorNormalS(VECTOR *v0, SVECTOR *v1);
int SquareRoot0(int a);
int rsin(int a);
int rcos(int a);
int rand(void);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, void *p);
void *battle_flash_view(int r, int g, int b); /* battle_scene.c says unsigned char: this file passes shorts */
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);

extern BattleVec D_80158D00, D_801031E8; /* the camera's eye and the point it looks at */
extern short D_80162084; /* the projection's distance */
extern unsigned char D_800FAFDC; /* set while the effect holds the battle's camera */

extern unsigned char lasboss_tim[]; /* the texture (a TIM), then the second packet buffer */
extern void *lasboss_packet_buffers[2]; /* the packet buffers */
extern void *lasboss_packet; /* the next free packet */
extern BattleSpriteSet lasboss_spark; /* a spark */
extern BattleSpriteSet lasboss_flare; /* a flare */
extern BattleSpriteSet lasboss_turned_flare; /* the spark thrown along a wave */
extern BattleSpriteSet lasboss_spiral; /* a spiralling sprite */
extern BattleSpriteSet lasboss_ground_spark; /* a spark off the ground */
extern int lasboss_flare_frames, lasboss_turned_flare_frames, lasboss_spiral_frames, lasboss_ground_spark_frames; /* their frames */
extern BattleDraw lasboss_orb; /* the orb */
extern SVECTOR lasboss_spark_speed; /* a spark's speed, before its turn */
extern VECTOR lasboss_burst_scale; /* the burst's scale */
extern BattleDraw lasboss_burst; /* the burst */
extern VECTOR lasboss_stretch_scale; /* the stretch's scale */
extern SVECTOR lasboss_stretch_turn; /* the stretch's turn */
extern BattleDraw lasboss_stretch; /* the stretch */
extern SVECTOR lasboss_wave_turn; /* a wave's turn */
extern BattleDraw lasboss_wave; /* a wave */
extern short lasboss_wave_width; /* the waves' width */
extern short lasboss_shake_size; /* the shake's size */
extern short lasboss_camera_script[]; /* the camera script */
extern SVECTOR lasboss_turn; /* the effect's frame's turn */
extern LasbossCamPoint lasboss_eye, lasboss_look; /* the eye, the point it looks at */
extern LasbossCamPoint *lasboss_cam_point, *lasboss_cam_other; /* the one a word drives, the other */
extern short lasboss_targets; /* the targets */
extern SVECTOR lasboss_targets_middle; /* the targets' middle */
extern MATRIX lasboss_frame; /* the effect's frame: turned, at the origin */
extern short lasboss_script_vars[]; /* the script's variables, from [1] */

int lasboss_ease(int x, int curve);
void lasboss_camera_task(void);
void lasboss_flip_task(void);
void lasboss_flash_task(void);
void lasboss_spark_task(void);
void lasboss_flare_task(void);
void lasboss_turned_flare_task(void);
void lasboss_orb_task(void);
void lasboss_spiral_task(void);
void lasboss_ground_spark_task(void);
void lasboss_burst_task(void);
void lasboss_ground_sparks_task(void);
void lasboss_stretch_task(void);
void lasboss_wave_task(void);
void lasboss_shake_task(void);
void lasboss_timeline_task(void);
void lasboss_begin(int targets, int attacker);

void lasboss_start(int targets, int attacker)
{
    lasboss_begin(targets, attacker);
}

/* The script's next word: below zero, one of the variables. */
int lasboss_script_value(short **pc)
{
    int v = *(*pc)++;

    if (v < 0)
        v = lasboss_script_vars[-v];
    return v;
}

/* Eases x (0-0x1000) along a curve: the high byte how many times through a quarter sine (negative: from the other
 * end), the low byte (+1) how much of that to take over x itself. */
#ifdef NON_MATCHING
/* One register: the game computes 0x1000 - x from x in a0, this C from its copy in s3 (a dozen forms tried). */
int lasboss_ease(int x, int curve)
{
    int x0 = x, n, i;

    if (curve > 0) {
        n = curve >> 8;
        for (i = 0; i < n; i++)
            x = rsin(x / 4);
    } else {
        curve = -curve;
        n = curve >> 8;
        x = 0x1000 - x;
        for (i = 0; i < n; i++)
            x = rsin(x / 4);
        x = 0x1000 - x;
    }
    n = (curve & 0xFF) + 1;
    return (x * n + x0 * (0x100 - n)) >> 8;
}
#else
INCLUDE_ASM("asm/magic/lasboss/nonmatchings/lasboss", lasboss_ease);
#endif

/* Runs the camera script: the eye and the point it looks at each follow their own words (bit 0x40 picks the eye), each
 * word lasting its frames; with a frame of reference (x10) both are placed under it, else taken as they are. Words:
 * 0/9 wait, 1 place, 2 glide, 3 swing about the other point, 4 accelerate, 5 ease (lasboss_ease's curve), 6 hang on an
 * actor's bone, 7 let go, 8 set the projection's distance. */
void lasboss_camera_task(void)
{
    LasbossCamera *t = (LasbossCamera *)&D_80162978[D_8015169C];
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
        lasboss_look.actor = lasboss_eye.actor = -1;
        lasboss_eye.frames = 0;
        lasboss_look.frames = 0;
        t->frame = 1;
    }
    while (!lasboss_eye.frames || !lasboss_look.frames) {
        op = *t->pc++;
        if (op & 0x40) {
            lasboss_cam_point = &lasboss_eye;
            lasboss_cam_other = &lasboss_look;
        } else {
            lasboss_cam_point = &lasboss_look;
            lasboss_cam_other = &lasboss_eye;
        }
        lasboss_cam_point->op = op & 0xFF3F;
        switch ((short)(op & 0xFF3F)) {
        case 1:
            lasboss_cam_point->pos.vx = *t->pc++;
            lasboss_cam_point->pos.vy = *t->pc++;
            lasboss_cam_point->pos.vz = *t->pc++;
            break;
        case 2:
            lasboss_cam_point->frames = lasboss_script_value(&t->pc);
            lasboss_cam_point->vel.vx = (*t->pc++ - lasboss_cam_point->pos.vx) / lasboss_cam_point->frames;
            lasboss_cam_point->vel.vy = (*t->pc++ - lasboss_cam_point->pos.vy) / lasboss_cam_point->frames;
            lasboss_cam_point->vel.vz = (*t->pc++ - lasboss_cam_point->pos.vz) / lasboss_cam_point->frames;
            break;
        case 3:
            d->vx = lasboss_cam_other->pos.vx - lasboss_cam_point->pos.vx;
            d->vy = lasboss_cam_other->pos.vy - lasboss_cam_point->pos.vy;
            d->vz = lasboss_cam_other->pos.vz - lasboss_cam_point->pos.vz;
            lasboss_cam_point->dist = SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz);
            lasboss_cam_point->base = lasboss_cam_point->pos;
            lasboss_cam_point->frames = lasboss_script_value(&t->pc);
            d->vx = *t->pc++;
            d->vy = *t->pc++;
            d->vz = *t->pc++;
            lasboss_cam_point->vel.vx = (d->vx - lasboss_cam_point->pos.vx) / lasboss_cam_point->frames;
            lasboss_cam_point->vel.vy = (d->vy - lasboss_cam_point->pos.vy) / lasboss_cam_point->frames;
            lasboss_cam_point->vel.vz = (d->vz - lasboss_cam_point->pos.vz) / lasboss_cam_point->frames;
            if (lasboss_cam_other->op == 2) {
                p->vx = lasboss_cam_other->pos.vx + lasboss_cam_other->vel.vx * lasboss_cam_other->frames;
                p->vy = lasboss_cam_other->pos.vy + lasboss_cam_other->vel.vy * lasboss_cam_other->frames;
                p->vz = lasboss_cam_other->pos.vz + lasboss_cam_other->vel.vz * lasboss_cam_other->frames;
            } else {
                p->vx = lasboss_cam_other->pos.vx;
                p->vy = lasboss_cam_other->pos.vy;
                p->vz = lasboss_cam_other->pos.vz;
            }
            d->vx -= p->vx;
            d->vy -= p->vy;
            d->vz -= p->vz;
            lasboss_cam_point->step = (SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz) - lasboss_cam_point->dist) /
                               lasboss_cam_point->frames;
            break;
        case 4:
            lasboss_cam_point->frames = lasboss_script_value(&t->pc);
            d->vx = *t->pc++ - lasboss_cam_point->pos.vx;
            d->vy = *t->pc++ - lasboss_cam_point->pos.vy;
            d->vz = *t->pc++ - lasboss_cam_point->pos.vz;
            lasboss_cam_point->base.vx = (d->vx - lasboss_cam_point->vel.vx * lasboss_cam_point->frames) * 2 /
                                  (lasboss_cam_point->frames * lasboss_cam_point->frames);
            lasboss_cam_point->base.vy = (d->vy - lasboss_cam_point->vel.vy * lasboss_cam_point->frames) * 2 /
                                  (lasboss_cam_point->frames * lasboss_cam_point->frames);
            lasboss_cam_point->base.vz = (d->vz - lasboss_cam_point->vel.vz * lasboss_cam_point->frames) * 2 /
                                  (lasboss_cam_point->frames * lasboss_cam_point->frames);
            break;
        case 5:
            lasboss_cam_point->frames = lasboss_script_value(&t->pc);
            lasboss_cam_point->curve = *t->pc++;
            lasboss_cam_point->dist = 0;
            lasboss_cam_point->base.vx = lasboss_cam_point->pos.vx;
            lasboss_cam_point->base.vy = lasboss_cam_point->pos.vy;
            lasboss_cam_point->base.vz = lasboss_cam_point->pos.vz;
            lasboss_cam_point->step = 0x1000 / lasboss_cam_point->frames;
            lasboss_cam_point->vel.vx = *t->pc++ - lasboss_cam_point->pos.vx;
            lasboss_cam_point->vel.vy = *t->pc++ - lasboss_cam_point->pos.vy;
            lasboss_cam_point->vel.vz = *t->pc++ - lasboss_cam_point->pos.vz;
            break;
        case 6:
            if (!(lasboss_cam_point->actor = *t->pc++))
                lasboss_cam_point->actor = t->actor;
            lasboss_cam_point->bone = *t->pc++;
            break;
        case 7:
            lasboss_cam_point->actor = -1;
            break;
        case 0:
        case 9:
            lasboss_cam_point->frames = lasboss_script_value(&t->pc);
            break;
        case 8:
            D_80162084 = *t->pc++;
            break;
        default:
            t->state = -1;
            return;
        }
    }
    lasboss_cam_point = &lasboss_eye;
    lasboss_cam_other = &lasboss_look;
    for (i = 0; i < 2; i++) {
        switch (lasboss_cam_point->op) {
        case 4:
            lasboss_cam_point->vel.vx += lasboss_cam_point->base.vx;
            lasboss_cam_point->vel.vy += lasboss_cam_point->base.vy;
            lasboss_cam_point->vel.vz += lasboss_cam_point->base.vz;
        case 2:
            lasboss_cam_point->pos.vx += lasboss_cam_point->vel.vx;
            lasboss_cam_point->pos.vy += lasboss_cam_point->vel.vy;
            lasboss_cam_point->pos.vz += lasboss_cam_point->vel.vz;
            break;
        case 3:
            lasboss_cam_point->base.vx += lasboss_cam_point->vel.vx;
            lasboss_cam_point->base.vy += lasboss_cam_point->vel.vy;
            lasboss_cam_point->base.vz += lasboss_cam_point->vel.vz;
            lasboss_cam_point->dist += lasboss_cam_point->step;
            v->vx = lasboss_cam_other->pos.vx - lasboss_cam_point->base.vx;
            v->vy = lasboss_cam_other->pos.vy - lasboss_cam_point->base.vy;
            v->vz = lasboss_cam_other->pos.vz - lasboss_cam_point->base.vz;
            VectorNormalS(v, d);
            lasboss_cam_point->pos.vx = lasboss_cam_other->pos.vx - (d->vx * lasboss_cam_point->dist >> 12);
            lasboss_cam_point->pos.vy = lasboss_cam_other->pos.vy - (d->vy * lasboss_cam_point->dist >> 12);
            lasboss_cam_point->pos.vz = lasboss_cam_other->pos.vz - (d->vz * lasboss_cam_point->dist >> 12);
            break;
        case 5:
            s = lasboss_ease(lasboss_cam_point->dist += lasboss_cam_point->step, lasboss_cam_point->curve);
            lasboss_cam_point->pos.vx = lasboss_cam_point->base.vx + (lasboss_cam_point->vel.vx * s >> 12);
            lasboss_cam_point->pos.vy = lasboss_cam_point->base.vy + (lasboss_cam_point->vel.vy * s >> 12);
            lasboss_cam_point->pos.vz = lasboss_cam_point->base.vz + (lasboss_cam_point->vel.vz * s >> 12);
            break;
        case 0:
        case 1:
            break;
        }
        lasboss_cam_point->frames--;
        lasboss_cam_point = &lasboss_look;
        lasboss_cam_other = &lasboss_eye;
    }
place:
    if (t->space) {
        if (lasboss_eye.op != 9) {
            SetRotMatrix(t->space);
            SetTransMatrix(t->space);
            if (lasboss_eye.actor == -1) {
                RotTrans(&lasboss_eye.pos, v, &flag);
                D_80158D00.x = v->vx;
                D_80158D00.y = v->vy;
                D_80158D00.z = v->vz;
            } else {
                ApplyRotMatrix(&lasboss_eye.pos, v);
                if (lasboss_eye.bone != -1) {
                    battle_bone_position(lasboss_eye.actor, lasboss_eye.bone, d);
                } else {
                    d->vx = D_801518E4[lasboss_eye.actor].node.pos.vx;
                    d->vy = D_801518E4[lasboss_eye.actor].node.pos.vy;
                    d->vz = D_801518E4[lasboss_eye.actor].node.pos.vz;
                }
                D_80158D00.x = v->vx + d->vx;
                D_80158D00.y = v->vy + d->vy;
                D_80158D00.z = v->vz + d->vz;
                SetRotMatrix(t->space);
                SetTransMatrix(t->space);
            }
        }
        if (lasboss_look.op == 9)
            return;
        if (lasboss_look.actor == -1) {
            RotTrans(&lasboss_look.pos, v, &flag);
            D_801031E8.x = v->vx;
            D_801031E8.y = v->vy;
            D_801031E8.z = v->vz;
        } else {
            ApplyRotMatrix(&lasboss_look.pos, v);
            if (lasboss_look.bone != -1) {
                battle_bone_position(lasboss_look.actor, lasboss_look.bone, d);
            } else {
                d->vx = D_801518E4[lasboss_look.actor].node.pos.vx;
                d->vy = D_801518E4[lasboss_look.actor].node.pos.vy;
                d->vz = D_801518E4[lasboss_look.actor].node.pos.vz;
            }
            D_801031E8.x = v->vx + d->vx;
            D_801031E8.y = v->vy + d->vy;
            D_801031E8.z = v->vz + d->vz;
        }
    } else {
        if (lasboss_eye.op != 9)
            *(SVECTOR *)&D_80158D00 = lasboss_eye.pos;
        if (lasboss_look.op != 9)
            *(SVECTOR *)&D_801031E8 = lasboss_look.pos;
    }
}

void lasboss_camera_start(short *pc, MATRIX *space, int actor)
{
    LasbossCamera *t = (LasbossCamera *)&D_80162978[battle_task_start(lasboss_camera_task)];

    t->pc = pc;
    t->space = space;
    t->actor = actor;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void lasboss_flip_task(void)
{
    LasbossTask *t = TASK(D_8015169C);

    lasboss_packet = lasboss_packet_buffers[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* The flash: the view goes white and fades over 60 frames, red lasting longest. */
void lasboss_flash_task(void)
{
    LasbossTask *t = TASK(D_8015169C);
    short r, gb;

    r = (60 - t->frame) * 4;
    gb = (60 - t->frame * 3) * 4;
    if (gb < 0)
        gb = 0;
    D_80163C74 = battle_flash_view(r, gb, gb);
    if (D_80062D98)
        return;
    if (++t->frame == 60)
        t->state = -1;
}

/* A spark off the orb: flies 10 frames. */
void lasboss_spark_task(void)
{
    LasbossTask *t = TASK(D_8015169C);

    battle_place_scaled(&t->pos, 0x1000, 0);
    lasboss_packet = battle_draw_sprite_set(&lasboss_spark, D_801517C0->ot, 12, lasboss_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->v.vx;
    t->pos.vy += t->v.vy;
    t->pos.vz += t->v.vz;
    if (++t->frame == 10)
        t->state = -1;
}

/* A flare's flipbook, standing still. */
void lasboss_flare_task(void)
{
    LasbossTask *t = TASK(D_8015169C);

    battle_place_scaled(&t->pos, 0x2000, 0);
    lasboss_flare.frame = t->frame;
    lasboss_packet = battle_draw_sprite_set(&lasboss_flare, D_801517C0->ot, 12, lasboss_packet);
    if (D_80062D98)
        return;
    if (++t->frame == lasboss_flare_frames)
        t->state = -1;
}

/* A flare's flipbook, turned by v and three times the size. */
void lasboss_turned_flare_task(void)
{
    LasbossTask *t = TASK(D_8015169C);
    MATRIX m, s;
    SVECTOR unused; /* the game's frame has it */
    long flag;
    short i;

    for (i = 0; i < 3; i++)
        s.m[0][i] = s.m[1][i] = s.m[2][i] = 0;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&t->pos, (VECTOR *)s.t, &flag);
    s.m[0][0] = s.m[1][1] = s.m[2][2] = 0x3000;
    RotMatrixYXZ(&t->v, &m);
    MulMatrix(&s, &m);
    SetRotMatrix(&s);
    SetTransMatrix(&s);
    lasboss_turned_flare.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&lasboss_turned_flare, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame == lasboss_turned_flare_frames)
        t->state = -1;
}

/* The orb at the hand: grows (x18) for 70 frames, then shrinks; for 60 it throws two sparks a frame and, now and then,
 * a flare at its rim. */
void lasboss_orb_task(void)
{
    LasbossTask *t = TASK(D_8015169C);
    LasbossTask *n;
    SVECTOR rot, at;
    MATRIX m;
    long flag;
    short i, a, r;

    battle_place_scaled(&t->pos, t->x18, -400);
    SetFarColor(0, 0, 0);
    lasboss_packet = battle_draw_part(&lasboss_orb, D_801517C0->ot, 12, lasboss_packet);
    if (D_80062D98)
        return;
    if (t->frame < 60) {
        for (i = 0; i < 2; i++) {
            n = TASK(battle_task_start(lasboss_spark_task));
            n->pos.vx = t->pos.vx;
            n->pos.vy = t->pos.vy;
            n->pos.vz = t->pos.vz;
            rot.vx = rand() % 1600 - 800;
            rot.vy = rand() % 1600 - 800;
            rot.vz = 0;
            RotMatrixZYX(&rot, &m);
            m.t[0] = m.t[1] = m.t[2] = 0;
            SetRotMatrix(&m);
            SetTransMatrix(&m);
            RotTransSV(&lasboss_spark_speed, &n->v, &flag);
            n->pos.vx += -n->v.vx * 10;
            n->pos.vy += -n->v.vy * 10;
            n->pos.vz += -n->v.vz * 10;
        }
        if (!(rand() & 3)) {
            a = rand() % 4096;
            r = t->x18 / 5 + 200;
            at.vx = t->pos.vx + (rcos(a) * r >> 12);
            at.vy = t->pos.vy + (rsin(a) * r >> 12);
            at.vz = t->pos.vz;
            n = TASK(battle_task_start(lasboss_turned_flare_task));
            n->pos.vx = at.vx;
            n->pos.vy = at.vy;
            n->pos.vz = at.vz;
            n->v.vx = 0;
            n->v.vy = 0;
            n->v.vz = rand() % 800 + 1648;
            n = TASK(battle_task_start(lasboss_flare_task));
            n->pos.vx = at.vx;
            n->pos.vy = at.vy;
            n->pos.vz = at.vz;
        }
    }
    if (t->frame < 70)
        t->x18 += 80;
    else
        t->x18 -= 40;
    if (++t->frame == 110)
        t->state = -1;
}

/* A sprite spiralling up round pos: the angle x14 turns, the radius x18 widens, it climbs faster. */
void lasboss_spiral_task(void)
{
    LasbossTask *t = TASK(D_8015169C);
    SVECTOR at;

    at.vx = t->pos.vx + (rsin(t->x14) * t->x18 >> 12);
    at.vz = t->pos.vz + (rcos(t->x14) * t->x18 >> 12);
    at.vy = t->pos.vy;
    battle_place_scaled(&at, t->x1A, 0);
    lasboss_spiral.frame = t->frame;
    lasboss_packet = battle_draw_sprite_set(&lasboss_spiral, D_801517C0->ot, 12, lasboss_packet);
    if (D_80062D98)
        return;
    t->pos.vy += t->v.vy;
    t->x14 -= 64;
    t->x18 += 40;
    t->v.vy -= 40;
    if (++t->frame == lasboss_spiral_frames)
        t->state = -1;
}

/* A spark off the ground: flies, rising faster. */
void lasboss_ground_spark_task(void)
{
    LasbossTask *t = TASK(D_8015169C);

    battle_place_scaled(&t->pos, 0x2000, 0);
    lasboss_ground_spark.frame = t->frame;
    lasboss_packet = battle_draw_sprite_set(&lasboss_ground_spark, D_801517C0->ot, 12, lasboss_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->v.vx;
    t->pos.vy += t->v.vy;
    t->pos.vz += t->v.vz;
    t->v.vy -= 50;
    if (++t->frame == lasboss_ground_spark_frames)
        t->state = -1;
}

/* The burst: its model spins at pos for 60 frames. */
void lasboss_burst_task(void)
{
    LasbossTask *t = TASK(D_8015169C);
    MATRIX m, w;
    SVECTOR rot;

    rot.vx = t->frame << 8;
    rot.vy = t->frame << 8;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &m);
    ScaleMatrix(&m, &lasboss_burst_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    lasboss_packet = battle_draw_part(&lasboss_burst, D_801517C0->ot, 12, lasboss_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 60)
        t->state = -1;
}

/* Throws a spark off the ground every other frame for 10. */
void lasboss_ground_sparks_task(void)
{
    LasbossTask *t = TASK(D_8015169C);
    LasbossTask *n;

    if (D_80062D98)
        return;
    if (!(t->frame & 1)) {
        n = TASK(battle_task_start(lasboss_ground_spark_task));
        n->pos.vx = t->pos.vx;
        n->pos.vz = t->pos.vz + rand() % 800 - 400;
        n->pos.vy = -rand() % 400;
        n->v.vx = 100;
        n->v.vy = -400;
        n->v.vz = -400 - rand() % 200;
    }
    if (++t->frame == 10)
        t->state = -1;
}

/* The stretch: its model lengthens over 20 frames, its tip throwing sparks for 15. */
void lasboss_stretch_task(void)
{
    LasbossTask *t = TASK(D_8015169C);
    LasbossTask *n;
    MATRIX m, w;

    RotMatrixYXZ(&lasboss_stretch_turn, &m);
    lasboss_stretch_scale.vy = t->frame * 1600;
    ScaleMatrix(&m, &lasboss_stretch_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    lasboss_packet = battle_draw_part(&lasboss_stretch, D_801517C0->ot, 12, lasboss_packet);
    if (D_80062D98)
        return;
    if (t->frame < 15) {
        n = TASK(battle_task_start(lasboss_ground_sparks_task));
        n->pos.vx = 2000;
        n->pos.vz = t->pos.vz + t->frame * 800;
        n->pos.vy = 0;
    }
    if (++t->frame == 20)
        t->state = -1;
}

/* A wave: its model rolls forward 10 frames. */
void lasboss_wave_task(void)
{
    LasbossTask *t = TASK(D_8015169C);
    MATRIX m, w;
    VECTOR s;

    RotMatrixYXZ(&lasboss_wave_turn, &m);
    s.vy = 0x5000;
    s.vx = s.vz = lasboss_wave_width;
    ScaleMatrix(&m, &s);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    lasboss_packet = battle_draw_part(&lasboss_wave, D_801517C0->ot, 12, lasboss_packet);
    if (D_80062D98)
        return;
    t->pos.vz += 698;
    if (++t->frame == 10)
        t->state = -1;
}

/* Shakes the camera up and down for 70 frames, harder each frame. */
void lasboss_shake_task(void)
{
    LasbossTask *t = TASK(D_8015169C);
    int unused; /* the game's frame has it */

    if (D_80062D98)
        return;
    if (t->frame < 70)
        lasboss_shake_size++;
    D_801031E8.y += -lasboss_shake_size / 2 + t->frame % 2 * lasboss_shake_size;
    D_80158D00.y += -lasboss_shake_size / 2 + t->frame % 2 * lasboss_shake_size;
    if (++t->frame == 70)
        t->state = -1;
}

/* The effect's timeline, at the attacker's bone 15 (pos). */
void lasboss_timeline_task(void)
{
    LasbossTask *t = TASK(D_8015169C);
    LasbossTask *n;
    long unused[14]; /* the game's frame has these 56 bytes, which nothing touches */
    short i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        n = TASK(battle_task_start(lasboss_orb_task));
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        n->x18 = 0;
        snd_request.id = 0x28;
        snd_request.arg[0] = 0x40;
        snd_request.arg[1] = 0x13D;
        snd_submit_request();
    }
    if (t->frame < 70) {
        if (t->frame < 40) {
            n = TASK(battle_task_start(lasboss_spiral_task));
            n->pos.vx = t->pos.vx;
            n->pos.vy = -400;
            n->pos.vz = t->pos.vz;
            n->v.vy = -50;
            n->x14 = rand() % 2048 - 1024;
            n->x18 = rand() % 1000 + 500;
            n->x1A = 0x3000;
        } else {
            for (i = 0; i < 2; i++) {
                n = TASK(battle_task_start(lasboss_spiral_task));
                n->pos.vx = t->pos.vx;
                n->pos.vy = -400;
                n->pos.vz = t->pos.vz;
                n->v.vy = -50;
                n->x14 = rand() % 2048 - 1024;
                n->x18 = rand() % 3000 + 1000;
                n->x1A = 0x4000;
            }
        }
    }
    if (t->frame == 70) {
        battle_task_start(lasboss_flash_task);
        n = TASK(battle_task_start(lasboss_burst_task));
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        snd_request.id = 0x28;
        snd_request.arg[0] = 0x40;
        snd_request.arg[1] = 0x182;
        snd_submit_request();
        snd_request.id = 0x29;
        snd_request.arg[0] = 0x40;
        snd_request.arg[1] = 0x241;
        snd_submit_request();
    }
    if (t->frame == 110) {
        n = TASK(battle_task_start(lasboss_stretch_task));
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
    }
    if (t->frame == 130) {
        snd_request.id = 0x2A;
        snd_request.arg[0] = 0x40;
        snd_request.arg[1] = 0x13E;
        snd_submit_request();
    }
    if (t->frame >= 130 && t->frame < 190) {
        if (!(t->frame % 10)) {
            n = TASK(battle_task_start(lasboss_wave_task));
            n->pos.vx = t->pos.vx;
            n->pos.vy = t->pos.vy;
            n->pos.vz = t->pos.vz;
            n = TASK(battle_task_start(lasboss_wave_task));
            n->pos.vx = t->pos.vx;
            n->pos.vy = t->pos.vy;
            n->pos.vz = t->pos.vz - 6995;
        }
        if (!(rand() & 1)) {
            n = TASK(battle_task_start(lasboss_turned_flare_task));
            n->pos.vx = 1000;
            n->pos.vy = t->pos.vy + rand() % 1000 - 500;
            n->pos.vz = rand() % 4000 - 2000;
            n->v.vx = 0;
            n->v.vy = 0;
            n->v.vz = rand() % 1024 - 1536;
        }
        for (i = 0; i < 3; i++) {
            n = TASK(battle_task_start(lasboss_ground_spark_task));
            n->pos.vx = rand() % 600 + 1600;
            n->pos.vz = rand() % 4000 - 1000;
            n->pos.vy = -rand() % 400;
            n->v.vx = 0;
            n->v.vy = -200;
            n->v.vz = rand() % 100 + 400;
        }
        if (t->frame >= 170)
            lasboss_wave_width -= 600;
    }
    if (t->frame == 180) {
        for (i = 0; i < 10; i++)
            if (lasboss_targets >> i & 1)
                battle_queue_target_hit(i);
    }
    if (++t->frame == 200) {
        snd_request.id = 0x28;
        snd_request.arg[0] = 0x40;
        snd_request.arg[1] = 0;
        snd_submit_request();
        D_800FAFDC = 0;
        t->state = -1;
    }
}

void lasboss_begin(int targets, int attacker)
{
    LasbossTask *t;

    battle_task_start(lasboss_flip_task);
    battle_queue_tim(lasboss_tim, 0, 0, 0);
    lasboss_targets = targets;
    battle_targets_middle(targets, &lasboss_targets_middle);
    t = TASK(battle_task_start(lasboss_timeline_task));
    battle_bone_position(attacker, D_801518E4[attacker].bone[15], &t->pos);
    battle_targets_middle(lasboss_targets, &t->v);
    lasboss_frame.t[0] = lasboss_frame.t[1] = 0;
    lasboss_frame.t[2] = 0;
    RotMatrixYXZ(&lasboss_turn, &lasboss_frame);
    lasboss_camera_start(lasboss_camera_script, &lasboss_frame, attacker);
    battle_task_start(lasboss_shake_task);
    D_800FAFDC = 1;
}
