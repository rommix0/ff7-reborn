/* MAGIC/LAMU.BIN, Ramuh: the camera script's switch tables to 0x801B0038, the code to 0x801B3A9C, then its texture,
 * models, sprites and camera scripts to 0x801E7DC0 (bss after); the entry gives back the summon's model file. The
 * summon stands 5000 in front of the targets' middle, turned to face them; one of two camera scripts runs. Bolts
 * crackle round its hand and sparks fall (sounds 0x13A-0x13C), then a storm of bolts (0x13D-0x13F) while its model
 * morphs through four keys, shedding fragments and dust, the camera shaking harder; the view fades, a hit request
 * goes out (0x140-0x142, 0x143-0x145), the hand is followed for 30 frames, then a flash and a glowing disc burst from
 * it (0x146-0x148), eight arcs fan out and sparks rain; a second hit request, the targets shake, and each is struck by
 * a flare as it is hit. GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* battle_scene.c's sprite set (battle_draw_sprite_set), its colour as bytes. */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned char r, g, b, code;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

/* battle_scene.c's: a sprite as battle_draw_sprite draws it, u a byte. */
typedef struct {
    unsigned int xy;
    unsigned char u, v, w, h;
    unsigned int rgbc;
    unsigned int tpage_clut;
} BattleSprite;

/* A frame of a sprite set as lamu_draw_sprites reads it: its sprites follow. */
typedef struct {
    short pad0;
    short count;
} LamuFrame;

/* One of those sprites (20 bytes). */
typedef struct {
    short flags; /* 1 mirror u, 2 mirror v, 0x200 the size from the high bytes */
    short pad2;
    short x, y;
    unsigned char u, pad9, v, padB;
    unsigned short tpage, clut;
    unsigned short w, h;
} LamuSprite;

/* A packet's link: libgpu's P_TAG. */
typedef struct {
    unsigned addr : 24;
    unsigned len : 8;
} LamuTag;

/* POLY_G3 as the disc writes it. */
typedef struct {
    unsigned int tag;
    unsigned int rgbc0;
    long xy0;
    unsigned int rgb1;
    long xy1;
    unsigned int rgb2;
    long xy2;
} LamuTriangle;

/* Every task of the file but the camera's: what v and the rest hold differs by task. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v; /* a speed or a turn */
    unsigned char rot[3], pad17; /* a fragment's turn */
    signed char spin[3], pad1B; /* and how it turns a frame */
    short scale;
    short pad1E;
} LamuTask;
#define TASK(i) ((LamuTask *)&D_80162978[i])

/* The camera's task. */
typedef struct {
    short state, frame;
    int pad4[2];
    short *script;
    MATRIX *m; /* the effect's frame, or 0: the channels are the camera's own */
    short actor;
} LamuCamTask;

/* A camera channel (the eye's or the target's), as the script moves it. */
typedef struct {
    short op; /* 0 hold, 2 move, 3 swing around the other, 4 accelerate, 5 ease */
    short frames; /* left of the op */
    int dist, step; /* op 3: the distance to the other; op 5: the ease's angle */
    short actor, bone; /* -1: pos is in the effect's frame, else from the actor (bone -1: its place) */
    SVECTOR pos;
    SVECTOR base; /* op 3: the swing's centre; op 4: the acceleration; op 5: the start */
    SVECTOR delta;
} LamuCam;

long RotAverage4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                 long *p, long *flag);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
VECTOR *ApplyRotMatrix(SVECTOR *v0, VECTOR *v1);
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1);
MATRIX *TransposeMatrix(MATRIX *m0, MATRIX *m1);
int VectorNormalS(VECTOR *v0, SVECTOR *v1);
int SquareRoot0(int a);
int rsin(int a);
int rcos(int a);
int rand(void);
void AddPrim(void *ot, void *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
POLY_FT4 *battle_draw_sprite(BattleSprite *s, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
BattleHitRequest *battle_new_hit_request(int kind);
void battle_matrix_relative(MATRIX *a, MATRIX *b, MATRIX *out);
void battle_square_matrix(MATRIX *m);
void battle_ease_start(int to, int n);
void battle_fade_in(int n);
void battle_fade_out(int n);

extern BattleVec D_80158D00, D_801031E8; /* the camera's eye and target */
extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the screen's far colour */
extern unsigned char D_800F8380; /* flag 8 is set while the effect runs */

extern unsigned char lamu_tim[]; /* the texture (a TIM) */
extern unsigned char lamu_model_file[]; /* the summon's model file, handed back to BATTLE.X */
extern SVECTOR lamu_turn; /* the effect's frame's turn: faces the targets */
extern SVECTOR *lamu_hand; /* the hand: where the bolts gather */
extern SVECTOR lamu_hand_followed; /* the hand as last followed, in the effect's frame */
extern short lamu_camera_script_a[], lamu_camera_script_b[]; /* the camera's two scripts */
extern LamuTask *lamu_shaker; /* the camera shake's task */
extern BattleSprite lamu_spark; /* a falling spark */
extern BattleSpriteSet lamu_bolt; /* a bolt */
extern VECTOR lamu_bolt_scale; /* a bolt's scale */
extern BattleDraw lamu_fragment; /* a fragment */
extern BattleSpriteSet lamu_dust; /* the dust */
extern unsigned char lamu_dust_frames[]; /* [0]: its frames */
extern BattleDraw lamu_model; /* the summon's morphing model */
extern MATRIX lamu_model_place; /* its place in the effect's frame */
extern SVECTOR lamu_vertices[136]; /* its vertices, morphed in place */
extern SVECTOR *lamu_morph_keys[4]; /* the morph's keys */
extern short lamu_morph_frames[8]; /* the morph's steps: frames, a move to the next key on even steps */
extern SVECTOR lamu_morph_deltas[136]; /* the morph's step a frame */
extern BattleSpriteSet lamu_flash; /* the flash */
extern unsigned char lamu_flash_frames; /* its frames */
extern BattleSpriteSet lamu_arc; /* an arc */
extern unsigned char lamu_arc_sprites_a[], lamu_arc_sprites_b[]; /* the arc's two flipbooks */
extern BattleSprite lamu_arc_tip; /* the arc's tip */
extern MATRIX lamu_arc_tip_matrix; /* the arc tip's */
extern BattleSpriteSet lamu_flare; /* a target's flare */
extern BattleSpriteSet lamu_rain; /* a raining spark */
extern unsigned char lamu_rain_frames[]; /* [0]: its frames */
extern MATRIX lamu_rain_matrix; /* a raining spark's scale */
extern SVECTOR lamu_hand_offset; /* the hand, from the summon's bone */
extern LamuTask *lamu_target_shaker; /* the targets' shake's task */
extern LamuCam lamu_eye, lamu_target; /* the eye, the target */
extern LamuCam *lamu_channel, *lamu_other; /* the channel the script step is for, and the other */
extern MATRIX lamu_frame; /* the effect's frame: the summon's place, facing the targets */
extern int lamu_targets; /* the targets */
extern SVECTOR lamu_target_places[10]; /* by actor: its place before the shake */
extern short lamu_script_vars[]; /* the script's variables, from [1] */

void lamu_camera_task(void);
POLY_FT4 *lamu_draw_sprites(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
POLY_FT4 *lamu_draw_sprites_large(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void lamu_shake_task(void);
void lamu_spark_task(void);
void lamu_bolt_task(void);
void lamu_storm_task(void);
void lamu_fragment_task(void);
void lamu_dust_task(void);
void lamu_model_task(void);
void lamu_draw_disc(unsigned int rgbc);
void lamu_flash_task(void);
void lamu_disc_task(void);
void lamu_arc_task(void);
void lamu_arcs_task(void);
void lamu_flare_task(void);
void lamu_rain_task(void);
void lamu_rains_task(void);
void lamu_target_shake_task(void);
void lamu_timeline_task(void);
void lamu_begin(int targets, int attacker);

unsigned char *lamu_start(int targets, int attacker)
{
    lamu_begin(targets, attacker);
    return lamu_model_file;
}

/* The script's next value: a negative one names a variable. */
int lamu_script_value(short **script)
{
    int v = *(*script)++;

    if (v < 0)
        v = lamu_script_vars[-v];
    return v;
}

/* Runs the camera's script: each step is an op for the eye's channel (0x40 set) or the target's, the frames it takes
 * from a value, and its arguments; steps are read until both channels have frames left, then both move a frame. */
void lamu_camera_task(void)
{
    LamuCamTask *t = (LamuCamTask *)&D_80162978[D_8015169C];
    SVECTOR *d = (SVECTOR *)0x1F800000;
    SVECTOR *c = (SVECTOR *)0x1F800008;
    VECTOR *v = (VECTOR *)0x1F800010;
    int op, i, s;
    long unused[64]; /* the game's frame has it */
    long flag;

    if (D_80062D98)
        return;
    if (!t->frame) {
        lamu_eye.actor = -1;
        lamu_target.actor = -1;
        lamu_eye.frames = 0;
        lamu_target.frames = 0;
        t->frame = 1;
    }
    while (!lamu_eye.frames || !lamu_target.frames) {
        op = *(unsigned short *)t->script++;
        if (op & 0x40) {
            lamu_channel = &lamu_eye;
            lamu_other = &lamu_target;
        } else {
            lamu_channel = &lamu_target;
            lamu_other = &lamu_eye;
        }
        switch (lamu_channel->op = op & 0xFF3F) {
        case 0:
            lamu_channel->frames = lamu_script_value(&t->script);
            break;
        case 1:
            lamu_channel->pos.vx = *t->script++;
            lamu_channel->pos.vy = *t->script++;
            lamu_channel->pos.vz = *t->script++;
            break;
        case 2:
            lamu_channel->frames = lamu_script_value(&t->script);
            lamu_channel->delta.vx = (*t->script++ - lamu_channel->pos.vx) / lamu_channel->frames;
            lamu_channel->delta.vy = (*t->script++ - lamu_channel->pos.vy) / lamu_channel->frames;
            lamu_channel->delta.vz = (*t->script++ - lamu_channel->pos.vz) / lamu_channel->frames;
            break;
        case 3:
            d->vx = lamu_other->pos.vx - lamu_channel->pos.vx;
            d->vy = lamu_other->pos.vy - lamu_channel->pos.vy;
            d->vz = lamu_other->pos.vz - lamu_channel->pos.vz;
            lamu_channel->dist = SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz);
            lamu_channel->base = lamu_channel->pos;
            lamu_channel->frames = lamu_script_value(&t->script);
            d->vx = *t->script++;
            d->vy = *t->script++;
            d->vz = *t->script++;
            lamu_channel->delta.vx = (d->vx - lamu_channel->pos.vx) / lamu_channel->frames;
            lamu_channel->delta.vy = (d->vy - lamu_channel->pos.vy) / lamu_channel->frames;
            lamu_channel->delta.vz = (d->vz - lamu_channel->pos.vz) / lamu_channel->frames;
            /* where the other will be when this ends */
            if (lamu_other->op == 2) {
                c->vx = lamu_other->pos.vx + lamu_other->delta.vx * lamu_other->frames;
                c->vy = lamu_other->pos.vy + lamu_other->delta.vy * lamu_other->frames;
                c->vz = lamu_other->pos.vz + lamu_other->delta.vz * lamu_other->frames;
            } else {
                c->vx = lamu_other->pos.vx;
                c->vy = lamu_other->pos.vy;
                c->vz = lamu_other->pos.vz;
            }
            d->vx -= c->vx;
            d->vy -= c->vy;
            d->vz -= c->vz;
            lamu_channel->step =
                (SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz) - lamu_channel->dist) / lamu_channel->frames;
            break;
        case 4:
            lamu_channel->frames = lamu_script_value(&t->script);
            d->vx = *t->script++ - lamu_channel->pos.vx;
            d->vy = *t->script++ - lamu_channel->pos.vy;
            d->vz = *t->script++ - lamu_channel->pos.vz;
            lamu_channel->base.vx = (d->vx - lamu_channel->delta.vx * lamu_channel->frames) * 2 /
                                  (lamu_channel->frames * lamu_channel->frames);
            lamu_channel->base.vy = (d->vy - lamu_channel->delta.vy * lamu_channel->frames) * 2 /
                                  (lamu_channel->frames * lamu_channel->frames);
            lamu_channel->base.vz = (d->vz - lamu_channel->delta.vz * lamu_channel->frames) * 2 /
                                  (lamu_channel->frames * lamu_channel->frames);
            break;
        case 5:
            lamu_channel->frames = lamu_script_value(&t->script);
            lamu_channel->dist = 0;
            lamu_channel->base.vx = lamu_channel->pos.vx;
            lamu_channel->base.vy = lamu_channel->pos.vy;
            lamu_channel->base.vz = lamu_channel->pos.vz;
            lamu_channel->step = 0x1000 / lamu_channel->frames;
            lamu_channel->delta.vx = *t->script++ - lamu_channel->pos.vx;
            lamu_channel->delta.vy = *t->script++ - lamu_channel->pos.vy;
            lamu_channel->delta.vz = *t->script++ - lamu_channel->pos.vz;
            break;
        case 6:
            if (!(lamu_channel->actor = *t->script++))
                lamu_channel->actor = t->actor;
            lamu_channel->bone = *t->script++;
            break;
        case 7:
            lamu_channel->actor = -1;
            break;
        default:
            t->state = -1;
            return;
        }
    }
    lamu_channel = &lamu_eye;
    lamu_other = &lamu_target;
    for (i = 0; i < 2; i++) {
        switch (lamu_channel->op) {
        case 0:
        case 1:
            break;
        case 4:
            lamu_channel->delta.vx += lamu_channel->base.vx;
            lamu_channel->delta.vy += lamu_channel->base.vy;
            lamu_channel->delta.vz += lamu_channel->base.vz;
            /* fall through */
        case 2:
            lamu_channel->pos.vx += lamu_channel->delta.vx;
            lamu_channel->pos.vy += lamu_channel->delta.vy;
            lamu_channel->pos.vz += lamu_channel->delta.vz;
            break;
        case 3:
            lamu_channel->base.vx += lamu_channel->delta.vx;
            lamu_channel->base.vy += lamu_channel->delta.vy;
            lamu_channel->base.vz += lamu_channel->delta.vz;
            lamu_channel->dist += lamu_channel->step;
            v->vx = lamu_other->pos.vx - lamu_channel->base.vx;
            v->vy = lamu_other->pos.vy - lamu_channel->base.vy;
            v->vz = lamu_other->pos.vz - lamu_channel->base.vz;
            VectorNormalS(v, d);
            lamu_channel->pos.vx = lamu_other->pos.vx - (d->vx * lamu_channel->dist >> 12);
            lamu_channel->pos.vy = lamu_other->pos.vy - (d->vy * lamu_channel->dist >> 12);
            lamu_channel->pos.vz = lamu_other->pos.vz - (d->vz * lamu_channel->dist >> 12);
            break;
        case 5:
            s = lamu_channel->dist += lamu_channel->step;
            s = rsin(rsin(s / 4) / 4);
            lamu_channel->pos.vx = lamu_channel->base.vx + (lamu_channel->delta.vx * s >> 12);
            lamu_channel->pos.vy = lamu_channel->base.vy + (lamu_channel->delta.vy * s >> 12);
            lamu_channel->pos.vz = lamu_channel->base.vz + (lamu_channel->delta.vz * s >> 12);
            break;
        }
        lamu_channel->frames--;
        lamu_channel = &lamu_target;
        lamu_other = &lamu_eye;
    }
    if (t->m) {
        SetRotMatrix(t->m);
        SetTransMatrix(t->m);
        if (lamu_eye.actor == -1) {
            RotTrans(&lamu_eye.pos, v, &flag);
            D_80158D00.x = v->vx;
            D_80158D00.y = v->vy;
            D_80158D00.z = v->vz;
        } else {
            ApplyRotMatrix(&lamu_eye.pos, v);
            if (lamu_eye.bone != -1)
                battle_bone_position(lamu_eye.actor, lamu_eye.bone, d);
            else {
                d->vx = D_801518E4[lamu_eye.actor].node.pos.vx;
                d->vy = D_801518E4[lamu_eye.actor].node.pos.vy;
                d->vz = D_801518E4[lamu_eye.actor].node.pos.vz;
            }
            D_80158D00.x = v->vx + d->vx;
            D_80158D00.y = v->vy + d->vy;
            D_80158D00.z = v->vz + d->vz;
            SetRotMatrix(t->m);
            SetTransMatrix(t->m);
        }
        if (lamu_target.actor == -1) {
            RotTrans(&lamu_target.pos, v, &flag);
            D_801031E8.x = v->vx;
            D_801031E8.y = v->vy;
            D_801031E8.z = v->vz;
        } else {
            ApplyRotMatrix(&lamu_target.pos, v);
            if (lamu_target.bone != -1)
                battle_bone_position(lamu_target.actor, lamu_target.bone, d);
            else {
                d->vx = D_801518E4[lamu_target.actor].node.pos.vx;
                d->vy = D_801518E4[lamu_target.actor].node.pos.vy;
                d->vz = D_801518E4[lamu_target.actor].node.pos.vz;
            }
            D_801031E8.x = v->vx + d->vx;
            D_801031E8.y = v->vy + d->vy;
            D_801031E8.z = v->vz + d->vz;
        }
    } else {
        *(SVECTOR *)&D_80158D00 = lamu_eye.pos;
        *(SVECTOR *)&D_801031E8 = lamu_target.pos;
    }
}

void lamu_camera_start(short *script, MATRIX *m, int actor)
{
    LamuCamTask *t = (LamuCamTask *)&D_80162978[battle_task_start(lamu_camera_task)];

    t->script = script;
    t->m = m;
    t->actor = actor;
}

/* battle_draw_sprite_set with the corners through RotAverage4: drops the sprites the GTE flags off the screen, always
 * links into the frame's own table (ot is not read). A sprite's x and y are in eighths. */
#ifdef NON_MATCHING
/* Registers: the game loads a sprite's w and h into temporaries and copies them to s6/s7 at their first use, this
 * C straight into s6/s7 (and sets RotAverage4's a0 earlier); a dozen forms of w and h tried. */
POLY_FT4 *lamu_draw_sprites(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p)
{
    SVECTOR *c = (SVECTOR *)0x1F800300;
    LamuSprite *s;
    long z, depth, flag;
    int i, count;
    unsigned char w, h;

    s = (LamuSprite *)(set->data + 8);
    for (i = 0; i < set->frame; i++)
        s = (LamuSprite *)((unsigned char *)s + (((LamuFrame *)s)->count * 20 + 4));
    count = ((LamuFrame *)s)->count;
    s = (LamuSprite *)((LamuFrame *)s + 1);
    for (i = 0; i < count; i++, s++) {
        w = s->w & 0xFF;
        h = s->h & 0xFF;
        c[0].vx = c[2].vx = s->x << 3;
        c[1].vx = c[3].vx = (w + s->x) << 3;
        c[0].vy = c[1].vy = s->y << 3;
        c[0].vz = c[1].vz = c[2].vz = c[3].vz = 0;
        c[2].vy = c[3].vy = (h + s->y) << 3;
        z = RotAverage4(&c[0], &c[1], &c[2], &c[3], (long *)&p->x0, (long *)&p->x1, (long *)&p->x2, (long *)&p->x3,
                        &depth, &flag);
        if (flag & 0x60000)
            continue;
        p->tag = 0x09000000;
        *(unsigned int *)&p->r0 = *(unsigned int *)&set->r;
        p->clut = s->clut;
        p->tpage = s->tpage;
        flag = s->flags;
        if (flag & 0x200) {
            w = s->w >> 8;
            h = s->h >> 8;
        }
        if (flag & 1) {
            p->u0 = p->u2 = w + s->u - 1;
            p->u1 = p->u3 = s->u;
        } else {
            p->u0 = p->u2 = s->u;
            p->u1 = p->u3 = s->u + w;
        }
        if (flag & 2) {
            p->v0 = p->v1 = h + s->v - 1;
            p->v2 = p->v3 = s->v;
        } else {
            p->v0 = p->v1 = s->v;
            p->v2 = p->v3 = s->v + h;
        }
        ((LamuTag *)p)->addr = ((LamuTag *)&D_801517C0->ot[z >> (14 - shift)])->addr;
        ((LamuTag *)&D_801517C0->ot[z >> (14 - shift)])->addr = (unsigned int)p;
        p++;
    }
    return p;
}
#else
INCLUDE_ASM("asm/magic/lamu/nonmatchings/lamu", lamu_draw_sprites);
#endif

/* lamu_draw_sprites with x and y in halves. */
#ifdef NON_MATCHING
/* As lamu_draw_sprites: w and h's temporaries. */
POLY_FT4 *lamu_draw_sprites_large(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p)
{
    SVECTOR *c = (SVECTOR *)0x1F800300;
    LamuSprite *s;
    long z, depth, flag;
    int i, count;
    unsigned char w, h;

    s = (LamuSprite *)(set->data + 8);
    for (i = 0; i < set->frame; i++)
        s = (LamuSprite *)((unsigned char *)s + (((LamuFrame *)s)->count * 20 + 4));
    count = ((LamuFrame *)s)->count;
    s = (LamuSprite *)((LamuFrame *)s + 1);
    for (i = 0; i < count; i++, s++) {
        w = s->w & 0xFF;
        h = s->h & 0xFF;
        c[0].vx = c[2].vx = s->x << 5;
        c[1].vx = c[3].vx = (w + s->x) << 5;
        c[0].vy = c[1].vy = s->y << 5;
        c[0].vz = c[1].vz = c[2].vz = c[3].vz = 0;
        c[2].vy = c[3].vy = (h + s->y) << 5;
        z = RotAverage4(&c[0], &c[1], &c[2], &c[3], (long *)&p->x0, (long *)&p->x1, (long *)&p->x2, (long *)&p->x3,
                        &depth, &flag);
        if (flag & 0x60000)
            continue;
        p->tag = 0x09000000;
        *(unsigned int *)&p->r0 = *(unsigned int *)&set->r;
        p->clut = s->clut;
        p->tpage = s->tpage;
        flag = s->flags;
        if (flag & 0x200) {
            w = s->w >> 8;
            h = s->h >> 8;
        }
        if (flag & 1) {
            p->u0 = p->u2 = w + s->u - 1;
            p->u1 = p->u3 = s->u;
        } else {
            p->u0 = p->u2 = s->u;
            p->u1 = p->u3 = s->u + w;
        }
        if (flag & 2) {
            p->v0 = p->v1 = h + s->v - 1;
            p->v2 = p->v3 = s->v;
        } else {
            p->v0 = p->v1 = s->v;
            p->v2 = p->v3 = s->v + h;
        }
        ((LamuTag *)p)->addr = ((LamuTag *)&D_801517C0->ot[z >> (14 - shift)])->addr;
        ((LamuTag *)&D_801517C0->ot[z >> (14 - shift)])->addr = (unsigned int)p;
        p++;
    }
    return p;
}
#else
INCLUDE_ASM("asm/magic/lamu/nonmatchings/lamu", lamu_draw_sprites_large);
#endif

/* Shakes the camera sideways by state (its size) every other frame. */
void lamu_shake_task(void)
{
    LamuTask *t = TASK(D_8015169C);

    if (t->frame & 1) {
        D_80158D00.x += t->state;
        D_801031E8.x += t->state;
    } else {
        D_80158D00.x -= t->state;
        D_801031E8.x -= t->state;
    }
    if (!D_80062D98)
        t->frame++;
}

/* Sets the camera shake's size, starting it; 0 ends it. */
void lamu_shake(int size)
{
    if (size) {
        if (!lamu_shaker)
            lamu_shaker = TASK(battle_task_start(lamu_shake_task));
        lamu_shaker->state = size;
    } else if (lamu_shaker) {
        lamu_shaker->state = -1;
    }
}

/* A spark falling at the hand's height: 8 frames of its strip. */
void lamu_spark_task(void)
{
    LamuTask *t = TASK(D_8015169C);

    t->pos.vy = lamu_hand->vy;
    lamu_spark.u = t->frame * 32;
    battle_place_scaled(&t->pos, 0x4000, -128);
    D_80163C74 = battle_draw_sprite(&lamu_spark, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= 8)
        t->state = -1;
}

/* A bolt at the hand, turned by v, for frame frames. */
void lamu_bolt_task(void)
{
    LamuTask *t = TASK(D_8015169C);
    MATRIX *m = (MATRIX *)0x1F800000;

    RotMatrixYXZ(&t->v, m);
    m->t[0] = lamu_hand->vx;
    m->t[1] = lamu_hand->vy;
    m->t[2] = lamu_hand->vz;
    CompMatrix(&lamu_frame, m, m);
    CompMatrix(&D_800FA63C.m, m, m);
    battle_square_matrix(m);
    ScaleMatrix(m, &lamu_bolt_scale);
    SetRotMatrix(m);
    SetTransMatrix(m);
    lamu_bolt.frame = 3 - (t->frame & 3);
    D_80163C74 = lamu_draw_sprites(&lamu_bolt, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (!--t->frame)
        t->state = -1;
}

/* The storm at the hand: a bolt every frame, a falling spark every 4, for 157 frames. */
void lamu_storm_task(void)
{
    LamuTask *t = TASK(D_8015169C);
    LamuTask *n;
    SVECTOR *at = (SVECTOR *)0x1F800000;
    VECTOR *w = (VECTOR *)0x1F800008;
    long flag;

    if (D_80062D98)
        return;
    n = TASK(battle_task_start(lamu_bolt_task));
    n->pos.vx = n->pos.vy = n->pos.vz = 0;
    n->v.vx = (rand() & 0x3FF) - 0x200;
    n->v.vy = 0;
    n->v.vz = (rand() & 0x3FF) - 0x200;
    n->frame = 3;
    if (!(t->frame & 3)) {
        n = TASK(battle_task_start(lamu_spark_task));
        at->vx = lamu_hand->vx + rand() % 100 - 50;
        at->vy = lamu_hand->vy;
        at->vz = lamu_hand->vz + rand() % 100 - 50;
        SetRotMatrix(&lamu_frame);
        SetTransMatrix(&lamu_frame);
        RotTrans(at, w, &flag);
        n->pos.vx = w->vx;
        n->pos.vy = w->vy;
        n->pos.vz = w->vz;
    }
    if (++t->frame >= 157)
        t->state = -1;
}

/* A fragment off the morphing model: flies and tumbles 8 frames, then fades over 4. */
#ifdef NON_MATCHING
/* Block order: the game keeps the fade's test falling into its own branch and the end after it, this C inverts
 * the test and puts the end first (two jumps fewer); the forms that fixed lamu_flare_task don't apply. */
void lamu_fragment_task(void)
{
    LamuTask *t = TASK(D_8015169C);
    MATRIX *m = (MATRIX *)0x1F800000;
    SVECTOR *rot = (SVECTOR *)0x1F800020;
    VECTOR *scale = (VECTOR *)0x1F800028;
    int f = t->frame;

    if (f < 8) {
        lamu_fragment.flags = 0x80;
        lamu_fragment.shade = 0;
    } else if ((f -= 8) < 4) {
        lamu_fragment.flags = 0x88;
        lamu_fragment.shade = f << 10;
    } else {
        t->state = -1;
        return;
    }
    rot->vx = t->rot[0] << 4;
    rot->vy = t->rot[1] << 4;
    rot->vz = t->rot[2] << 4;
    RotMatrixYXZ(rot, m);
    scale->vx = scale->vy = scale->vz = t->scale;
    ScaleMatrix(m, scale);
    m->t[0] = t->pos.vx;
    m->t[1] = t->pos.vy;
    m->t[2] = t->pos.vz;
    CompMatrix(&lamu_frame, m, m);
    CompMatrix(&D_800FA63C.m, m, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    D_80163C74 = battle_draw_part(&lamu_fragment, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->frame++;
    t->pos.vx += t->v.vx;
    t->pos.vy += t->v.vy;
    t->pos.vz += t->v.vz;
    t->rot[0] += t->spin[0];
    t->rot[1] += t->spin[1];
    t->rot[2] += t->spin[2];
}
#else
INCLUDE_ASM("asm/magic/lamu/nonmatchings/lamu", lamu_fragment_task);
#endif

/* A puff of dust at the summon's feet, scaled by scale. */
void lamu_dust_task(void)
{
    LamuTask *t = TASK(D_8015169C);

    battle_place_scaled(&t->pos, t->scale, -1000);
    lamu_dust.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&lamu_dust, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= lamu_dust_frames[0])
        t->state = -1;
}

/* The steps of the morph from vertices from to key to over n frames. */
void lamu_morph_start(SVECTOR *from, SVECTOR *to, SVECTOR *step, int n)
{
    int i;

    for (i = 0; i < 136; i++) {
        step->vx = (to->vx - from->vx) / n;
        step->vy = (to->vy - from->vy) / n;
        step->vz = (to->vz - from->vz) / n;
        from++;
        to++;
        step++;
    }
}

/* A frame of the morph. */
void lamu_morph_frame(SVECTOR *v, SVECTOR *step)
{
    int i;

    for (i = 0; i < 136; i++) {
        v->vx += step->vx;
        v->vy += step->vy;
        v->vz += step->vz;
        v++;
        step++;
    }
}

/* The summon's model, morphing: state counts the morph's steps (8 of them), frame the frames left of one; while it
 * runs, three fragments break off and three puffs of dust rise each frame. */
void lamu_model_task(void)
{
    LamuTask *t = TASK(D_8015169C);
    LamuTask *n;
    SVECTOR *v;
    MATRIX *m = (MATRIX *)0x1F800000;
    SVECTOR *at = (SVECTOR *)0x1F800020;
    VECTOR *w = (VECTOR *)0x1F800028;
    long flag;
    int i, a;

    CompMatrix(&lamu_frame, &lamu_model_place, m);
    CompMatrix(&D_800FA63C.m, m, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    D_80163C74 = battle_draw_part(&lamu_model, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (!t->frame) {
        do {
            if (t->state == 8) {
                t->state = -1;
                return;
            }
            if ((t->frame = lamu_morph_frames[t->state]) && !(t->state & 1))
                lamu_morph_start(lamu_vertices, lamu_morph_keys[t->state >> 1], lamu_morph_deltas, lamu_morph_frames[t->state]);
            t->state++;
        } while (!t->frame);
    }
    if (t->state & 1)
        lamu_morph_frame(lamu_vertices, lamu_morph_deltas);
    t->frame--;
    if (t->state >= 8)
        return;
    for (i = 0; i < 3; i++) {
        v = &lamu_vertices[rand() % 136];
        n = TASK(battle_task_start(lamu_fragment_task));
        n->pos.vx = v->vx;
        n->pos.vy = v->vy;
        n->pos.vz = v->vz;
        a = rand() % 256;
        n->v.vx = v->vx * a >> 12;
        n->v.vy = -(rand() % 100 + 200);
        n->v.vz = v->vz * a >> 12;
        n->spin[0] = (rand() & 0xF) - 8;
        n->spin[1] = (rand() & 0xF) - 8;
        n->spin[2] = (rand() & 0xF) - 8;
        n->scale = rand() % 4096 + 4096;
    }
    SetRotMatrix(&lamu_frame);
    SetTransMatrix(&lamu_frame);
    for (i = 0; i < 3; i++) {
        n = TASK(battle_task_start(lamu_dust_task));
        a = rand() & 0xFFF;
        at->vx = (unsigned)(rsin(a) * 625) >> 10;
        at->vy = 0;
        at->vz = rcos(a) * 2500 >> 12;
        RotTrans(at, w, &flag);
        n->pos.vx = w->vx;
        n->pos.vy = w->vy;
        n->pos.vz = w->vz;
        n->scale = rand() % 12288 + 4096;
    }
}

/* A glowing disc at the current matrix: 16 triangles of colour rgbc fading to black at the rim. */
#ifdef NON_MATCHING
/* Loop: the game steps the angle at the loop's foot (added once before, taken off after), this C at its head. */
void lamu_draw_disc(unsigned int rgbc)
{
    SVECTOR *v = (SVECTOR *)0x1F800000;
    long *centre = (long *)0x1F800008;
    long *rim = (long *)0x1F80000C;
    LamuTriangle *p;
    long depth, flag;
    int i, a = 0;

    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
    RotTransPers(v, centre, &depth, &flag);
    v->vy = 1600;
    RotTransPers(v, rim, &depth, &flag);
    p = D_80163C74;
    for (i = 0; i < 16; i++) {
        a += 0x100;
        p->tag = 0x06000000;
        p->rgbc0 = rgbc;
        p->rgb2 = 0;
        p->rgb1 = 0;
        p->xy0 = *centre;
        p->xy1 = *rim;
        v->vx = (unsigned)(rsin(a) * 25) >> 6;
        v->vy = rcos(a) * 1600 >> 12;
        RotTransPers(v, rim, &depth, &flag);
        p->xy2 = *rim;
        AddPrim(&D_801517C0->tail[5], p);
        p++;
    }
    D_80163C74 = p;
}
#else
INCLUDE_ASM("asm/magic/lamu/nonmatchings/lamu", lamu_draw_disc);
#endif

/* The flash at the hand: grows for 5 frames. */
void lamu_flash_task(void)
{
    LamuTask *t = TASK(D_8015169C);
    short s;

    if (t->frame < 5) {
        s = (t->frame << 11) / 5;
    } else {
        t->state = -1;
        return;
    }
    battle_place_scaled(&t->pos, s, 0);
    lamu_flash.frame = t->frame % lamu_flash_frames;
    D_80163C74 = lamu_draw_sprites_large(&lamu_flash, &D_801517C0->tail[5], 0, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}

/* The disc at the hand: grows for 10 frames, then fades over 5. */
void lamu_disc_task(void)
{
    LamuTask *t = TASK(D_8015169C);
    int f = t->frame;
    short s;
    unsigned int rgbc, k;

    if (f < 10) {
        s = (f << 11) / 5;
        rgbc = 0x3200FFFF;
    } else if ((f -= 10) < 5) {
        s = 0x2000;
        rgbc = (int)(f - (f << 8)) / 5 + 255;
        rgbc = rgbc << 8 | (k = rgbc | 0x32000000);
    } else {
        t->state = -1;
        return;
    }
    battle_place_scaled(&t->pos, s, 0);
    lamu_draw_disc(rgbc);
    if (!D_80062D98)
        t->frame++;
}

/* An arc from the hand, turned by v (its swing grows): grows for 2 frames, holds, fades over 5 from 40; a flipbook
 * of 8 frames from two sets, and a spark at its tip. */
#ifdef NON_MATCHING
/* Block order, as lamu_fragment_task: the game puts the end after the fade's branch, this C before it. */
void lamu_arc_task(void)
{
    LamuTask *t = TASK(D_8015169C);
    MATRIX *m = (MATRIX *)0x1F800000;
    VECTOR *scale = (VECTOR *)0x1F800020;
    SVECTOR *tip = (SVECTOR *)0x1F800030;
    long flag;
    int f = t->frame, k;

    if (f < 2) {
        scale->vx = scale->vy = scale->vz = f * 0x3800;
        lamu_arc.r = lamu_arc.g = lamu_arc.b = 0x80;
    } else if ((f -= 2) < 38) {
        scale->vx = scale->vy = scale->vz = 0x7000;
        lamu_arc.r = lamu_arc.g = lamu_arc.b = 0x80;
    } else if ((f -= 38) < 5) {
        scale->vx = scale->vy = scale->vz = 0x7000;
        lamu_arc.r = lamu_arc.g = lamu_arc.b = -(f << 7) / 5 - 0x80;
    } else {
        t->state = -1;
        return;
    }
    RotMatrixYXZ(&t->v, m);
    m->t[0] = lamu_hand->vx;
    m->t[1] = lamu_hand->vy;
    m->t[2] = lamu_hand->vz;
    CompMatrix(&lamu_frame, m, m);
    CompMatrix(&D_800FA63C.m, m, m);
    battle_square_matrix(m);
    ScaleMatrix(m, scale);
    SetRotMatrix(m);
    SetTransMatrix(m);
    k = t->frame & 7;
    if ((lamu_arc.frame = k) < 4) {
        lamu_arc.data = lamu_arc_sprites_a;
    } else {
        lamu_arc.data = lamu_arc_sprites_b;
        lamu_arc.frame = k - 4;
    }
    D_80163C74 = lamu_draw_sprites(&lamu_arc, D_801517C0->ot, 12, D_80163C74);
    tip->vx = 0;
    tip->vy = -1984;
    tip->vz = 0;
    RotTrans(tip, (VECTOR *)lamu_arc_tip_matrix.t, &flag);
    SetRotMatrix(&lamu_arc_tip_matrix);
    SetTransMatrix(&lamu_arc_tip_matrix);
    D_80163C74 = battle_draw_sprite(&lamu_arc_tip, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->v.vy += 80;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/lamu/nonmatchings/lamu", lamu_arc_task);
#endif

/* Fans out eight arcs, an eighth of a turn apart. */
void lamu_arcs_task(void)
{
    LamuTask *t = TASK(D_8015169C);
    LamuTask *n;
    int i;

    if (D_80062D98)
        return;
    for (i = 0; i < 8; i++) {
        n = TASK(battle_task_start(lamu_arc_task));
        n->pos.vx = n->pos.vy = n->pos.vz = 0;
        n->v.vx = rand() % 432 - 0x600;
        n->v.vy = (i << 9) + rand() % 256;
        n->v.vz = 0;
    }
    t->state = -1;
}

/* A flare on a target as it is hit: fades over 20 frames. */
void lamu_flare_task(void)
{
    LamuTask *t = TASK(D_8015169C);

    if (t->frame < 0) {
        lamu_flare.r = lamu_flare.g = lamu_flare.b = 0x80;
    } else if (t->frame < 20) {
        lamu_flare.r = lamu_flare.g = lamu_flare.b = -(t->frame << 7) / 20 - 0x80;
    } else {
        t->state = -1;
        return;
    }
    battle_place_scaled(&t->pos, 0x4000, -500);
    lamu_flare.frame = t->frame % lamu_flash_frames;
    D_80163C74 = battle_draw_sprite_set(&lamu_flare, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}

/* A raining spark, flat on the screen, scaled by scale. */
void lamu_rain_task(void)
{
    LamuTask *t = TASK(D_8015169C);

    lamu_rain_matrix.m[0][0] = lamu_rain_matrix.m[1][1] = t->scale;
    lamu_rain_matrix.t[0] = t->pos.vx;
    lamu_rain_matrix.t[1] = t->pos.vy;
    lamu_rain_matrix.t[2] = t->pos.vz;
    SetRotMatrix(&lamu_rain_matrix);
    SetTransMatrix(&lamu_rain_matrix);
    lamu_rain.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&lamu_rain, &D_801517C0->tail[5], 0, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= lamu_rain_frames[0])
        t->state = -1;
}

/* Rains two sparks a frame over the screen for 45 frames. */
void lamu_rains_task(void)
{
    LamuTask *t = TASK(D_8015169C);
    LamuTask *n;
    int i;

    if (D_80062D98)
        return;
    for (i = 0; i < 2; i++) {
        n = TASK(battle_task_start(lamu_rain_task));
        n->pos.vx = rand() % 2560 - 1280;
        n->pos.vy = rand() % 1920 - 960;
        n->pos.vz = 0x1000;
        n->scale = rand() % 3072 + 1024;
    }
    if (++t->frame >= 45)
        t->state = -1;
}

/* Follows the hand: where the summon's bone puts it, in the effect's frame. */
void lamu_follow_hand(void)
{
    VECTOR v;
    MATRIX m;
    long flag;

    battle_matrix_relative(&D_800FA63C.m, &D_801518E4[3].bones[45].m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    RotTrans(&lamu_hand_offset, &v, &flag);
    v.vx -= lamu_frame.t[0];
    v.vy -= lamu_frame.t[1];
    v.vz -= lamu_frame.t[2];
    TransposeMatrix(&lamu_frame, &m);
    ApplyMatrixLV(&m, &v, &v);
    lamu_hand_followed.vx = v.vx;
    lamu_hand_followed.vy = v.vy;
    lamu_hand_followed.vz = v.vz;
}

/* Shakes the targets sideways by state (its size) every other frame. */
void lamu_target_shake_task(void)
{
    LamuTask *t = TASK(D_8015169C);
    int i;

    for (i = 0; i < 10; i++) {
        if (lamu_targets >> i & 1) {
            if (t->frame & 1)
                D_801518E4[i].node.pos.vx += t->state;
            else
                D_801518E4[i].node.pos.vx -= t->state;
        }
    }
    if (!D_80062D98)
        t->frame++;
}

/* Sets the targets' shake's size, starting it; 0 ends it. */
void lamu_target_shake(int size)
{
    if (size) {
        if (!lamu_target_shaker)
            lamu_target_shaker = TASK(battle_task_start(lamu_target_shake_task));
        lamu_target_shaker->state = size;
    } else if (lamu_target_shaker) {
        lamu_target_shaker->state = -1;
        lamu_target_shaker = 0;
    }
}

/* The effect's timeline. */
void lamu_timeline_task(void)
{
    LamuTask *t = TASK(D_8015169C);
    LamuTask *n;
    BattleHitRequest *h;
    SVECTOR *at;
    VECTOR *w;
    long flag;
    int f, i;

    if (D_80062D98)
        return;
    at = (SVECTOR *)0x1F800000;
    w = (VECTOR *)0x1F800008;
    if ((f = t->frame) < 4) {
        if (!f) {
            battle_ease_start(0x800, 4);
            D_800F5B70 = 0;
            D_800F5B71 = 0;
            D_800F5B72 = 0;
        }
    } else if ((f -= 4) < 15) {
        if (!f) {
            n = TASK(battle_task_start(lamu_bolt_task));
            n->frame = 15;
            n->pos.vx = n->pos.vy = n->pos.vz = 0;
            n->v.vx = n->v.vy = n->v.vz = 0;
            battle_sound(0x22, 0x40, 0x13A, 0x13B, 0x13C);
        }
        if (!(f & 3)) {
            n = TASK(battle_task_start(lamu_spark_task));
            at->vx = lamu_hand->vx + rand() % 100 - 50;
            at->vy = lamu_hand->vy;
            at->vz = lamu_hand->vz + rand() % 100 - 50;
            SetRotMatrix(&lamu_frame);
            SetTransMatrix(&lamu_frame);
            RotTrans(at, w, &flag);
            n->pos.vx = w->vx;
            n->pos.vy = w->vy;
            n->pos.vz = w->vz;
        }
    } else if ((f -= 15) < 5) {
    } else if ((f -= 5) < 10) {
        if (!f) {
            battle_task_start(lamu_storm_task);
            battle_sound(0x22, 0x40, 0x13D, 0x13E, 0x13F);
        }
    } else if ((f -= 10) < 10) {
        if (!f) {
            n = TASK(battle_task_start(lamu_model_task));
            n->state = 0;
            lamu_shake(50);
        }
    } else if ((f -= 10) < 45) {
        if (!f)
            lamu_shake(30);
    } else if ((f -= 45) < 15) {
        if (!f)
            lamu_shake(10);
        if (f == 14)
            battle_fade_in(1);
    } else if ((f -= 15) < 50) {
        if (!f) {
            lamu_shake(0);
            battle_fade_out(10);
            h = battle_new_hit_request(1);
            h->x4 = lamu_frame.t[0];
            h->x6 = lamu_hand->vy;
            h->x8 = lamu_frame.t[2];
            h->x10 = lamu_turn.vy ^ 0x800;
            battle_sound(0x22, 0x40, 0x140, 0x141, 0x142);
        }
        if (f == 10)
            battle_sound(0x22, 0x40, 0x143, 0x144, 0x145);
    } else if ((f -= 50) < 30) {
        if (!f)
            lamu_hand = &lamu_hand_followed;
        lamu_follow_hand();
    } else if ((f -= 30) < 10) {
        lamu_follow_hand();
        if (!f) {
            n = TASK(battle_task_start(lamu_flash_task));
            at->vx = lamu_hand_followed.vx;
            at->vy = lamu_hand_followed.vy;
            at->vz = lamu_hand_followed.vz;
            SetRotMatrix(&lamu_frame);
            SetTransMatrix(&lamu_frame);
            RotTrans(at, w, &flag);
            n->pos.vx = w->vx;
            n->pos.vy = w->vy;
            n->pos.vz = w->vz;
            n = TASK(battle_task_start(lamu_disc_task));
            n->pos.vx = w->vx;
            n->pos.vy = w->vy;
            n->pos.vz = w->vz;
            battle_sound(0x22, 0x40, 0x146, 0x147, 0x148);
        }
    } else if ((f -= 10) < 15) {
        if (!f) {
            battle_task_start(lamu_arcs_task);
            battle_task_start(lamu_rains_task);
        }
    } else if ((f -= 15) < 30) {
        if (!f) {
            battle_new_hit_request(2);
            lamu_target_shake(50);
        }
    } else if ((f -= 30) < 20) {
        if (!f) {
            lamu_target_shake(0);
            for (i = 0; i < 10; i++) {
                if (lamu_targets >> i & 1) {
                    n = TASK(battle_task_start(lamu_flare_task));
                    battle_bone_position(i, D_801518E4[i].bone[0], &n->pos);
                    battle_queue_target_hit(i);
                    D_801518E4[i].node.pos = lamu_target_places[i];
                }
            }
        }
    } else {
        battle_ease_start(0, 4);
        D_800F8380 = 0;
        t->state = -1;
    }
    t->frame++;
}

void lamu_begin(int targets, int attacker)
{
    SVECTOR *mid = (SVECTOR *)0x1F800000;
    int i;

    battle_queue_tim(lamu_tim, 0, 0, 0);
    lamu_frame.t[1] = 0;
    lamu_frame.t[0] = 0;
    lamu_targets = targets;
    battle_targets_middle(targets, mid);
    if (mid->vz < D_801518E4[attacker].node.pos.vz) {
        lamu_frame.t[2] = mid->vz + 5000;
        lamu_turn.vy = 0x800;
    } else {
        lamu_frame.t[2] = mid->vz - 5000;
        lamu_turn.vy = 0;
    }
    RotMatrixYXZ(&lamu_turn, &lamu_frame);
    for (i = 0; i < 10; i++)
        if (lamu_targets >> i & 1)
            lamu_target_places[i] = D_801518E4[i].node.pos;
    battle_task_start(lamu_timeline_task);
    if (rand() & 0x100)
        lamu_camera_start(lamu_camera_script_a, &lamu_frame, attacker);
    else
        lamu_camera_start(lamu_camera_script_b, &lamu_frame, attacker);
    D_800F8380 |= 8;
}
