/* MAGIC/VAHAMUT.BIN, the summon Bahamut: switch tables to 0x801B0040, the code to 0x801B3BF8, then its texture,
 * models, sprites and camera scripts to 0x801EF2FC, then bss. A camera script (one of two) runs over the summon's
 * place beyond the targets; the stage fades out, sparks fall while a model morphs (sounds 0x27C-0x27E), Bahamut comes
 * down (0x27F-0x281), its texture is swapped in, light gathers in its mouth (0x282-0x284), the mega flare's beam reaches the
 * targets in rings, explosions, fireballs and flashes go off with the camera shaking (0x285-0x287), the targets are
 * hit and the stage comes back. GCC 2.6.3, ASPSX 2.21, -G0, its divides checked (--expand-div). */

#include "magic.h"

/* A flipbook as battle_draw_sprite_set draws it (BATTLE.X's): its colour seen as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

#define SPRITE_PAD ((BattleSpriteSet *)0x1F800000) /* the sparks' flipbook, on the scratchpad */

/* A gouraud line's packet (libgpu's LINE_G2). */
typedef struct {
    unsigned int tag, rgbc0;
    long xy0;
    unsigned int rgbc1;
    long xy1;
} VahamutLine;

extern BattleVec D_80158D00, D_801031E8; /* the camera's eye and the point it looks at */
extern short D_80162084; /* the projection's distance */

int rsin(int a);
int SquareRoot0(int a);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int VectorNormalS(VECTOR *v0, SVECTOR *v1);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
VECTOR *ApplyRotMatrix(SVECTOR *v0, VECTOR *v1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
MATRIX *RotMatrixX(long r, MATRIX *m);
MATRIX *RotMatrixY(long r, MATRIX *m);
MATRIX *RotMatrixZ(long r, MATRIX *m);
long RotTransPers3(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, long *sxy0, long *sxy1, long *sxy2, long *p, long *flag);
void AddPrim(void *ot, void *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
BattleHitRequest *battle_new_hit_request(int kind);
void battle_ease_start(int to, int n);
void battle_wait_flag(void);
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);

extern struct {
    unsigned char r, g, b;
} D_800F5B70; /* the stage's fog colour */
extern unsigned char D_800F8380; /* 8: the stage isn't drawn, 7: nor its parts */

/* The camera script's task. */
typedef struct {
    short state, frame;
    short pad4[4];
    short *script;
    MATRIX *m;
    short actor;
} VahamutScript;

/* A camera point the script moves (0x2C bytes): the eye (vahamut_camera_eye) or what it looks at (vahamut_camera_target). */
typedef struct {
    short op; /* the move under way: 2 at a speed, 3 round the other point, 4 speeding up, 5 eased, 9 not applied */
    short frames; /* left of it */
    int t, dt; /* op 3's distance from the other point, op 5's progress (0x1000 the whole way) */
    short actor, bone; /* -1 none */
    SVECTOR pos;
    SVECTOR a; /* op 3's centre, op 4's speed-up, op 5's start */
    SVECTOR v; /* its speed, or op 5's way */
    short curve; /* op 5's, as vahamut_ease takes it */
    short pad2A;
} VahamutCam;

/* The camera's shake. */
typedef struct {
    short state, frame;
    short size, in, hold, out;
} VahamutShake;

/* A task seen only for its frame. */
typedef struct {
    short state, frame;
} VahamutTask;

/* A sprite, spark or flash at pos, scaled. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC[4];
    short scale;
} VahamutSpark;

/* A model at pos turned by rot, scaled, its scale growing by dscale (the beam: rot its body's spin). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR rot;
    short scale, dscale;
} VahamutGrow;

/* A streak: its near end dist along x, moving by speed, turned by rot. */
typedef struct {
    short state, frame;
    short dist, speed;
    short pad8[2];
    SVECTOR rot;
} VahamutStreak;

/* A ring z back along the beam, whose matrix is m. */
typedef struct {
    short state, frame;
    short pad4[2];
    short z;
    short padA[7];
    MATRIX *m;
} VahamutRing;

/* The scratchpad as each part uses it. */
typedef struct {
    long pad0[2];
    VECTOR scale;
    MATRIX m;
} VahamutScalePad;
typedef struct {
    VECTOR scale;
    long pad10[2];
    MATRIX m;
} VahamutRingPad;
typedef struct {
    SVECTOR v[2];
    MATRIX m;
    long otz, p, flag;
} VahamutLinePad;
typedef struct {
    SVECTOR v;
    MATRIX a, b;
} VahamutBeamPad;

extern unsigned char vahamut_texture[]; /* the texture (a TIM) */
extern unsigned char vahamut_spark_book0[], vahamut_spark_book1[]; /* the sparks' two flipbooks */
extern SVECTOR vahamut_morph_verts[289]; /* the morphing model's vertices (its part at vahamut_morph_part) */
extern SVECTOR vahamut_morph_to[289]; /* what they morph to */
extern SVECTOR vahamut_mouth; /* the mouth, in the summon's place */
extern SVECTOR vahamut_place_turn; /* the summon's place: its turn */
extern MATRIX vahamut_place; /* and matrix */
extern short vahamut_script0[], vahamut_script1[]; /* the two camera scripts */
extern BattleDraw vahamut_morph_draw; /* the morphing model */
extern SVECTOR vahamut_morph_turn;
extern BattleDraw vahamut_flash_draw; /* a flash */
extern BattleDraw vahamut_burst_draw; /* a burst */
extern BattleDraw vahamut_fireball_draw; /* a fireball */
extern VahamutScalePad *vahamut_fireball_pad;
extern unsigned char *vahamut_explosion_frames[16]; /* the explosion's frames */
extern BattleSpriteSet vahamut_explosion_sprite; /* the explosion */
extern BattleDraw vahamut_glow_draw; /* the mouth's glow */
extern VahamutLinePad *vahamut_streak_pad;
extern BattleDraw vahamut_arrival_draw; /* Bahamut arriving */
extern BattleDraw vahamut_aura_draw; /* about it */
extern SVECTOR vahamut_arrival_turn;
extern MATRIX vahamut_aura_m;
extern VECTOR vahamut_stretch; /* Bahamut's stretch */
extern int vahamut_flicker; /* flickers */
extern BattleDraw vahamut_ring_draw; /* a ring of the beam */
extern MATRIX vahamut_ring_offset;
extern VahamutRingPad *vahamut_ring_pad;
extern BattleDraw vahamut_beam_head_draw, vahamut_beam_body_draw; /* the beam's head and body */
extern MATRIX vahamut_beam_way; /* the beam's way */
extern MATRIX vahamut_beam_head_m;
extern VECTOR vahamut_beam_head_scale, vahamut_beam_body_scale; /* the head's and body's scales */
extern VahamutBeamPad *vahamut_beam_pad;
extern SVECTOR vahamut_offset; /* Bahamut, off the summon's place */
extern SVECTOR *vahamut_place_pad;
extern BattleSpriteSet *vahamut_spark_set;
extern SVECTOR vahamut_morph_steps[289]; /* the morph's steps */
extern int vahamut_targets; /* the targets */

extern unsigned char vahamut_model[]; /* the model file */
extern MATRIX vahamut_sprite_m; /* a sprite's matrix */
extern MATRIX vahamut_camera_m; /* the camera's, for the frame */
extern short vahamut_script_vars[]; /* the camera script's variables, from 1 */
extern VahamutCam vahamut_camera_eye, vahamut_camera_target;
extern VahamutCam *vahamut_camera_point, *vahamut_camera_other; /* the point a script step moves, and the other */

void vahamut_begin(int targets, int attacker);
void vahamut_flash_task(void);
void vahamut_explosions_task(void);
void vahamut_streaks_task(void);
void vahamut_beam_task(void);
int vahamut_ease(int x, int curve);

void *vahamut_start(int targets, int attacker)
{
    vahamut_begin(targets, attacker);
    return vahamut_model;
}

/* A matrix at pos under the camera, scaled, pushed push units away from the eye; set as the GTE's. */
MATRIX *vahamut_sprite_matrix(SVECTOR *pos, short scale, int push)
{
    VECTOR n;
    long flag;

    vahamut_sprite_m.m[0][0] = vahamut_sprite_m.m[1][1] = vahamut_sprite_m.m[2][2] = scale;
    SetRotMatrix(&vahamut_camera_m);
    SetTransMatrix(&vahamut_camera_m);
    RotTrans(pos, (VECTOR *)vahamut_sprite_m.t, &flag);
    if (push) {
        VectorNormal((VECTOR *)vahamut_sprite_m.t, &n);
        vahamut_sprite_m.t[0] += push * n.vx >> 12;
        vahamut_sprite_m.t[1] += push * n.vy >> 12;
        vahamut_sprite_m.t[2] += push * n.vz >> 12;
    }
    SetRotMatrix(&vahamut_sprite_m);
    SetTransMatrix(&vahamut_sprite_m);
    return &vahamut_sprite_m;
}

/* The camera script's next value: a number, or (negative) one of its variables. */
int vahamut_script_value(short **pc)
{
    int v = *(*pc)++;

    if (v < 0)
        v = vahamut_script_vars[-v];
    return v;
}

/* Eases x (0-0x1000) along a curve: its high byte how many times through a quarter sine (negative: from the other
 * end), its low byte how much of that to take over x itself. */
#ifdef NON_MATCHING
/* One register: the game takes 0x1000 - x from a0, this C from x's copy (as kujata_ease, the same code). */
int vahamut_ease(int x, int curve)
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
INCLUDE_ASM("asm/magic/vahamut/nonmatchings/vahamut", vahamut_ease);
#endif

void vahamut_camera_task(void)
{
    VahamutScript *t = (VahamutScript *)&D_80162978[D_8015169C];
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
        vahamut_camera_target.actor = vahamut_camera_eye.actor = -1;
        vahamut_camera_eye.frames = 0;
        vahamut_camera_target.frames = 0;
        t->frame = 1;
    }
    while (!vahamut_camera_eye.frames || !vahamut_camera_target.frames) {
        op = *t->script++;
        if (op & 0x40) {
            vahamut_camera_point = &vahamut_camera_eye;
            vahamut_camera_other = &vahamut_camera_target;
        } else {
            vahamut_camera_point = &vahamut_camera_target;
            vahamut_camera_other = &vahamut_camera_eye;
        }
        vahamut_camera_point->op = op & 0xFF3F;
        switch ((short)(op & 0xFF3F)) {
        case 1:
            vahamut_camera_point->pos.vx = *t->script++;
            vahamut_camera_point->pos.vy = *t->script++;
            vahamut_camera_point->pos.vz = *t->script++;
            break;
        case 2:
            vahamut_camera_point->frames = vahamut_script_value(&t->script);
            vahamut_camera_point->v.vx = (*t->script++ - vahamut_camera_point->pos.vx) / vahamut_camera_point->frames;
            vahamut_camera_point->v.vy = (*t->script++ - vahamut_camera_point->pos.vy) / vahamut_camera_point->frames;
            vahamut_camera_point->v.vz = (*t->script++ - vahamut_camera_point->pos.vz) / vahamut_camera_point->frames;
            break;
        case 3:
            d->vx = vahamut_camera_other->pos.vx - vahamut_camera_point->pos.vx;
            d->vy = vahamut_camera_other->pos.vy - vahamut_camera_point->pos.vy;
            d->vz = vahamut_camera_other->pos.vz - vahamut_camera_point->pos.vz;
            vahamut_camera_point->t = SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz);
            vahamut_camera_point->a = vahamut_camera_point->pos;
            vahamut_camera_point->frames = vahamut_script_value(&t->script);
            d->vx = *t->script++;
            d->vy = *t->script++;
            d->vz = *t->script++;
            vahamut_camera_point->v.vx = (d->vx - vahamut_camera_point->pos.vx) / vahamut_camera_point->frames;
            vahamut_camera_point->v.vy = (d->vy - vahamut_camera_point->pos.vy) / vahamut_camera_point->frames;
            vahamut_camera_point->v.vz = (d->vz - vahamut_camera_point->pos.vz) / vahamut_camera_point->frames;
            if (vahamut_camera_other->op == 2) {
                p->vx = vahamut_camera_other->pos.vx + vahamut_camera_other->v.vx * vahamut_camera_other->frames;
                p->vy = vahamut_camera_other->pos.vy + vahamut_camera_other->v.vy * vahamut_camera_other->frames;
                p->vz = vahamut_camera_other->pos.vz + vahamut_camera_other->v.vz * vahamut_camera_other->frames;
            } else {
                p->vx = vahamut_camera_other->pos.vx;
                p->vy = vahamut_camera_other->pos.vy;
                p->vz = vahamut_camera_other->pos.vz;
            }
            d->vx -= p->vx;
            d->vy -= p->vy;
            d->vz -= p->vz;
            vahamut_camera_point->dt = (SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz) - vahamut_camera_point->t) /
                               vahamut_camera_point->frames;
            break;
        case 4:
            vahamut_camera_point->frames = vahamut_script_value(&t->script);
            d->vx = *t->script++ - vahamut_camera_point->pos.vx;
            d->vy = *t->script++ - vahamut_camera_point->pos.vy;
            d->vz = *t->script++ - vahamut_camera_point->pos.vz;
            vahamut_camera_point->a.vx = (d->vx - vahamut_camera_point->v.vx * vahamut_camera_point->frames) * 2 /
                                  (vahamut_camera_point->frames * vahamut_camera_point->frames);
            vahamut_camera_point->a.vy = (d->vy - vahamut_camera_point->v.vy * vahamut_camera_point->frames) * 2 /
                                  (vahamut_camera_point->frames * vahamut_camera_point->frames);
            vahamut_camera_point->a.vz = (d->vz - vahamut_camera_point->v.vz * vahamut_camera_point->frames) * 2 /
                                  (vahamut_camera_point->frames * vahamut_camera_point->frames);
            break;
        case 5:
            vahamut_camera_point->frames = vahamut_script_value(&t->script);
            vahamut_camera_point->curve = *t->script++;
            vahamut_camera_point->t = 0;
            vahamut_camera_point->a.vx = vahamut_camera_point->pos.vx;
            vahamut_camera_point->a.vy = vahamut_camera_point->pos.vy;
            vahamut_camera_point->a.vz = vahamut_camera_point->pos.vz;
            vahamut_camera_point->dt = 0x1000 / vahamut_camera_point->frames;
            vahamut_camera_point->v.vx = *t->script++ - vahamut_camera_point->pos.vx;
            vahamut_camera_point->v.vy = *t->script++ - vahamut_camera_point->pos.vy;
            vahamut_camera_point->v.vz = *t->script++ - vahamut_camera_point->pos.vz;
            break;
        case 6:
            if (!(vahamut_camera_point->actor = *t->script++))
                vahamut_camera_point->actor = t->actor;
            vahamut_camera_point->bone = *t->script++;
            break;
        case 7:
            vahamut_camera_point->actor = -1;
            break;
        case 0:
        case 9:
            vahamut_camera_point->frames = vahamut_script_value(&t->script);
            break;
        case 8:
            D_80162084 = *t->script++;
            break;
        default:
            t->state = -1;
            return;
        }
    }
    vahamut_camera_point = &vahamut_camera_eye;
    vahamut_camera_other = &vahamut_camera_target;
    for (i = 0; i < 2; i++) {
        switch (vahamut_camera_point->op) {
        case 4:
            vahamut_camera_point->v.vx += vahamut_camera_point->a.vx;
            vahamut_camera_point->v.vy += vahamut_camera_point->a.vy;
            vahamut_camera_point->v.vz += vahamut_camera_point->a.vz;
        case 2:
            vahamut_camera_point->pos.vx += vahamut_camera_point->v.vx;
            vahamut_camera_point->pos.vy += vahamut_camera_point->v.vy;
            vahamut_camera_point->pos.vz += vahamut_camera_point->v.vz;
            break;
        case 3:
            vahamut_camera_point->a.vx += vahamut_camera_point->v.vx;
            vahamut_camera_point->a.vy += vahamut_camera_point->v.vy;
            vahamut_camera_point->a.vz += vahamut_camera_point->v.vz;
            vahamut_camera_point->t += vahamut_camera_point->dt;
            v->vx = vahamut_camera_other->pos.vx - vahamut_camera_point->a.vx;
            v->vy = vahamut_camera_other->pos.vy - vahamut_camera_point->a.vy;
            v->vz = vahamut_camera_other->pos.vz - vahamut_camera_point->a.vz;
            VectorNormalS(v, d);
            vahamut_camera_point->pos.vx = vahamut_camera_other->pos.vx - (d->vx * vahamut_camera_point->t >> 12);
            vahamut_camera_point->pos.vy = vahamut_camera_other->pos.vy - (d->vy * vahamut_camera_point->t >> 12);
            vahamut_camera_point->pos.vz = vahamut_camera_other->pos.vz - (d->vz * vahamut_camera_point->t >> 12);
            break;
        case 5:
            s = vahamut_ease(vahamut_camera_point->t += vahamut_camera_point->dt, vahamut_camera_point->curve);
            vahamut_camera_point->pos.vx = vahamut_camera_point->a.vx + (vahamut_camera_point->v.vx * s >> 12);
            vahamut_camera_point->pos.vy = vahamut_camera_point->a.vy + (vahamut_camera_point->v.vy * s >> 12);
            vahamut_camera_point->pos.vz = vahamut_camera_point->a.vz + (vahamut_camera_point->v.vz * s >> 12);
            break;
        case 0:
        case 1:
            break;
        }
        vahamut_camera_point->frames--;
        vahamut_camera_point = &vahamut_camera_target;
        vahamut_camera_other = &vahamut_camera_eye;
    }
place:
    if (t->m) {
        if (vahamut_camera_eye.op != 9) {
            SetRotMatrix(t->m);
            SetTransMatrix(t->m);
            if (vahamut_camera_eye.actor == -1) {
                RotTrans(&vahamut_camera_eye.pos, v, &flag);
                D_80158D00.x = v->vx;
                D_80158D00.y = v->vy;
                D_80158D00.z = v->vz;
            } else {
                ApplyRotMatrix(&vahamut_camera_eye.pos, v);
                if (vahamut_camera_eye.bone != -1) {
                    battle_bone_position(vahamut_camera_eye.actor, vahamut_camera_eye.bone, d);
                } else {
                    d->vx = D_801518E4[vahamut_camera_eye.actor].node.pos.vx;
                    d->vy = D_801518E4[vahamut_camera_eye.actor].node.pos.vy;
                    d->vz = D_801518E4[vahamut_camera_eye.actor].node.pos.vz;
                }
                D_80158D00.x = v->vx + d->vx;
                D_80158D00.y = v->vy + d->vy;
                D_80158D00.z = v->vz + d->vz;
                SetRotMatrix(t->m);
                SetTransMatrix(t->m);
            }
        }
        if (vahamut_camera_target.op == 9)
            return;
        if (vahamut_camera_target.actor == -1) {
            RotTrans(&vahamut_camera_target.pos, v, &flag);
            D_801031E8.x = v->vx;
            D_801031E8.y = v->vy;
            D_801031E8.z = v->vz;
        } else {
            ApplyRotMatrix(&vahamut_camera_target.pos, v);
            if (vahamut_camera_target.bone != -1) {
                battle_bone_position(vahamut_camera_target.actor, vahamut_camera_target.bone, d);
            } else {
                d->vx = D_801518E4[vahamut_camera_target.actor].node.pos.vx;
                d->vy = D_801518E4[vahamut_camera_target.actor].node.pos.vy;
                d->vz = D_801518E4[vahamut_camera_target.actor].node.pos.vz;
            }
            D_801031E8.x = v->vx + d->vx;
            D_801031E8.y = v->vy + d->vy;
            D_801031E8.z = v->vz + d->vz;
        }
    } else {
        if (vahamut_camera_eye.op != 9)
            *(SVECTOR *)&D_80158D00 = vahamut_camera_eye.pos;
        if (vahamut_camera_target.op != 9)
            *(SVECTOR *)&D_801031E8 = vahamut_camera_target.pos;
    }
}

void vahamut_camera_start(short *script, MATRIX *m, int actor)
{
    VahamutScript *t = (VahamutScript *)&D_80162978[battle_task_start(vahamut_camera_task)];

    t->script = script;
    t->m = m;
    t->actor = actor;
}

/* Shakes the camera up and down, swapping each frame: in, hold and out frames, size at the top. */
void vahamut_shake_task(void)
{
    VahamutShake *t = (VahamutShake *)&D_80162978[D_8015169C];
    int f, q, y;

    if (D_80062D98)
        return;
    f = t->frame;
    if (f < t->in) {
        q = (f << 12) / t->in;
        y = t->size * q >> 12;
    } else if ((f -= t->in) < t->hold)
        y = t->size;
    else if ((f -= t->hold) < t->out) {
        q = (f << 12) / t->out;
        y = t->size * (0x1000 - q) >> 12;
    } else {
        t->state = -1;
        D_800FA63C.pos.vy = 0;
        return;
    }
    D_800FA63C.pos.vy = t->frame & 1 ? y : -y;
    t->frame++;
}

void vahamut_shake(int size, int in, int hold, int out)
{
    VahamutShake *t = (VahamutShake *)&D_80162978[battle_task_start(vahamut_shake_task)];

    t->size = size;
    t->in = in;
    t->hold = hold;
    t->out = out;
}

/* A spark of the fall: brightening over 4 frames, then fading over 4. Its state picks one of two flipbooks. */
void vahamut_spark_task(void)
{
    VahamutSpark *t = (VahamutSpark *)&D_80162978[D_8015169C];
    int f, c;

    vahamut_spark_set = (BattleSpriteSet *)0x1F800000;
    f = t->frame;
    if (f < 4) {
        c = f << 5;
        SPRITE_PAD->r = SPRITE_PAD->g = SPRITE_PAD->b = c;
    } else if ((f -= 4) < 4) {
        c = -(f << 7) / 4 - 0x80;
        SPRITE_PAD->r = SPRITE_PAD->g = SPRITE_PAD->b = c;
    } else {
        t->state = -1;
        return;
    }
    vahamut_spark_set->data = !t->state ? vahamut_spark_book0 : vahamut_spark_book1;
    vahamut_spark_set->code = 0x2E;
    vahamut_spark_set->frame = 0;
    battle_place_scaled(&t->pos, t->scale, 0);
    D_80163C74 = battle_draw_sprite_set(vahamut_spark_set, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->frame++;
}

/* For 40 frames, two sparks a frame at random high above the summon's place. */
void vahamut_sparks_task(void)
{
    VahamutTask *t = (VahamutTask *)&D_80162978[D_8015169C];
    SVECTOR *v;
    VECTOR *out;
    long *flag;
    VahamutSpark *s;
    int i;

    if (D_80062D98)
        return;
    v = (SVECTOR *)0x1F800000;
    out = (VECTOR *)0x1F800008;
    flag = (long *)0x1F800018;
    SetRotMatrix(&vahamut_place);
    SetTransMatrix(&vahamut_place);
    for (i = 0; i < 2; i++) {
        s = (VahamutSpark *)&D_80162978[battle_task_start(vahamut_spark_task)];
        v->vx = rand() % 2000 - 1000;
        v->vy = -20000;
        v->vz = rand() % 2000 - 1000;
        RotTrans(v, out, flag);
        s->pos.vx = out->vx;
        s->pos.vy = out->vy;
        s->pos.vz = out->vz;
        s->scale = rand() % 0x1000 + 0x1000;
    }
    if (++t->frame > 40)
        t->state = -1;
}

/* Each vertex's step from the morph's start to its end over 40 frames. */
void vahamut_morph_prepare(void)
{
    SVECTOR *v = vahamut_morph_verts;
    int i;

    for (i = 0; i < 289; i++) {
        vahamut_morph_steps[i].vx = (vahamut_morph_to[i].vx - v[i].vx) / 40;
        vahamut_morph_steps[i].vy = (vahamut_morph_to[i].vy - v[i].vy) / 40;
        vahamut_morph_steps[i].vz = (vahamut_morph_to[i].vz - v[i].vz) / 40;
    }
}

/* The morphing model, drawn twice: turning one way behind everything, the other way in the scene; it comes out of the
 * fog over frames 10-35, morphs over 35-65 and goes back into it over 85-145. */
void vahamut_morph_task(void)
{
    VahamutTask *t = (VahamutTask *)&D_80162978[D_8015169C];
    MATRIX *m = (MATRIX *)0x1F800000;
    MATRIX *out = (MATRIX *)0x1F800020;
    VECTOR *scale = (VECTOR *)0x1F800040;
    SVECTOR *v;
    int f, i;

    if (!t->frame)
        vahamut_morph_prepare();
    f = t->frame;
    if (f < 10)
        vahamut_morph_draw.shade = 0x1000;
    else if ((f -= 10) < 25)
        vahamut_morph_draw.shade = -(f << 12) / 25 + 0x1000;
    else if ((f -= 25) < 50)
        vahamut_morph_draw.shade = 0;
    else if ((f -= 50) < 60)
        vahamut_morph_draw.shade = (f << 12) / 60;
    else {
        t->state = -1;
        return;
    }
    m->t[0] = 0;
    m->t[1] = -20100;
    m->t[2] = 0;
    vahamut_morph_turn.vy = t->frame * 16;
    RotMatrixYXZ(&vahamut_morph_turn, m);
    scale->vx = scale->vy = scale->vz = 0x2000;
    ScaleMatrix(m, scale);
    CompMatrix(&vahamut_place, m, out);
    CompMatrix(&D_800FA63C.m, out, out);
    SetRotMatrix(out);
    SetTransMatrix(out);
    vahamut_morph_draw.flags = 0xA0;
    D_80163C74 = battle_draw_part(&vahamut_morph_draw, &D_801517C0->ot[4095], 0, D_80163C74);
    m->t[1] = -20000;
    vahamut_morph_turn.vy = -(t->frame * 16);
    RotMatrixYXZ(&vahamut_morph_turn, m);
    scale->vx = scale->vy = scale->vz = 0x2000;
    ScaleMatrix(m, scale);
    CompMatrix(&vahamut_camera_m, m, out);
    SetRotMatrix(out);
    SetTransMatrix(out);
    vahamut_morph_draw.flags = 0xA8;
    D_80163C74 = battle_draw_part(&vahamut_morph_draw, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    f = t->frame;
    if (f >= 35 && (f -= 35) < 30) {
        v = vahamut_morph_verts;
        for (i = 0; i < 289; i++) {
            v[i].vx += vahamut_morph_steps[i].vx;
            v[i].vy += vahamut_morph_steps[i].vy;
            v[i].vz += vahamut_morph_steps[i].vz;
        }
    }
    t->frame++;
}

/* A flash at pos: grows over 4 frames, then holds and fades over 4. */
void vahamut_flash_task(void)
{
    VahamutSpark *t = (VahamutSpark *)&D_80162978[D_8015169C];
    int f, s;

    f = t->frame;
    if (f < 4) {
        s = f * 0x580 + 0x200;
        vahamut_flash_draw.shade = 0;
    } else if ((f -= 4) < 4) {
        s = 0x1800;
        vahamut_flash_draw.shade = f << 10;
    } else {
        t->state = -1;
        goto end;
    }
    vahamut_sprite_matrix(&t->pos, s * t->scale >> 12, 0);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&vahamut_flash_draw, D_801517C0->tail + 5, 0, D_80163C74);
    if (!D_80062D98)
        t->frame++;
end:;
}

/* A matrix turned by r: about y, then x, then z. */
void vahamut_turn_matrix(SVECTOR *r, MATRIX *m)
{
    SVECTOR y;

    y.vx = 0;
    y.vy = r->vy;
    y.vz = 0;
    RotMatrixYXZ(&y, m);
    RotMatrixX(r->vx, m);
    RotMatrixZ(r->vz, m);
}

/* A burst at pos in the summon's place: grows ever slower, fading out over frames 10-15. */
void vahamut_burst_task(void)
{
    VahamutGrow *t = (VahamutGrow *)&D_80162978[D_8015169C];
    VECTOR *scale = (VECTOR *)0x1F800020;
    MATRIX *m = (MATRIX *)0x1F800000;
    int f;

    f = t->frame;
    if (f < 10)
        vahamut_burst_draw.shade = 0;
    else if ((f -= 10) < 5)
        vahamut_burst_draw.shade = (f << 12) / 5;
    else {
        t->state = -1;
        goto end;
    }
    scale->vx = scale->vy = scale->vz = t->scale;
    vahamut_turn_matrix(&t->rot, m);
    m->t[0] = t->pos.vx;
    m->t[1] = t->pos.vy;
    m->t[2] = t->pos.vz;
    ScaleMatrix(m, scale);
    CompMatrix(&vahamut_place, m, m);
    CompMatrix(&D_800FA63C.m, m, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&vahamut_burst_draw, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98) {
        t->scale += t->dscale;
        t->dscale = t->dscale * 15 >> 4;
        t->frame++;
    }
end:;
}

/* A fireball at pos in the summon's place: orange fading out over 15 frames, then black fading in over 10; grows ever
 * slower and spins. */
void vahamut_fireball_task(void)
{
    VahamutGrow *t = (VahamutGrow *)&D_80162978[D_8015169C];
    int f;

    f = t->frame;
    if (f < 15) {
        SetFarColor(0xFF, 0x80, 0);
        vahamut_fireball_draw.shade = -(f << 12) / 15 + 0x1000;
    } else if ((f -= 15) < 10) {
        SetFarColor(0, 0, 0);
        vahamut_fireball_draw.shade = (f << 12) / 10;
    } else {
        t->state = -1;
        goto end;
    }
    vahamut_turn_matrix(&t->rot, &vahamut_fireball_pad->m);
    vahamut_fireball_pad->m.t[0] = t->pos.vx;
    vahamut_fireball_pad->m.t[1] = t->pos.vy;
    vahamut_fireball_pad->m.t[2] = t->pos.vz;
    vahamut_fireball_pad->scale.vx = vahamut_fireball_pad->scale.vy = vahamut_fireball_pad->scale.vz = t->scale;
    ScaleMatrix(&vahamut_fireball_pad->m, &vahamut_fireball_pad->scale);
    CompMatrix(&vahamut_camera_m, &vahamut_fireball_pad->m, &vahamut_fireball_pad->m);
    SetRotMatrix(&vahamut_fireball_pad->m);
    SetTransMatrix(&vahamut_fireball_pad->m);
    D_80163C74 = battle_draw_part(&vahamut_fireball_draw, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98) {
        t->scale += t->dscale;
        t->dscale = t->dscale * 15 >> 4;
        t->frame++;
        t->rot.vy += 0x40;
    }
end:;
}

/* An explosion's flipbook, 16 frames. */
void vahamut_explosion_task(void)
{
    VahamutSpark *t = (VahamutSpark *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, t->scale, -0x100);
    vahamut_explosion_sprite.data = vahamut_explosion_frames[t->frame];
    D_80163C74 = battle_draw_sprite_set(&vahamut_explosion_sprite, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= 16)
        t->state = -1;
}

#ifdef NON_MATCHING
/* The loop: the game tests 0x200 >= 0x100 before its first pass, this C has GCC fold it away (a dozen loop forms
 * tried); the 8 unused bytes of its frame are the game's. */
/* For 15 frames, two explosions a frame at random about the summon's place. */
void vahamut_explosions_task(void)
{
    VahamutTask *t = (VahamutTask *)&D_80162978[D_8015169C];
    SVECTOR *v;
    VECTOR *out;
    long *flag;
    VahamutSpark *s;
    SVECTOR unused; /* the game's frame has these 8 bytes, which nothing touches */
    int i;

    if (D_80062D98)
        return;
    v = (SVECTOR *)0x1F800000;
    out = (VECTOR *)0x1F800008;
    flag = (long *)0x1F800018;
    SetRotMatrix(&vahamut_place);
    SetTransMatrix(&vahamut_place);
    for (i = 0x200; i >= 0x100; i -= 0x100) {
        s = (VahamutSpark *)&D_80162978[battle_task_start(vahamut_explosion_task)];
        v->vx = rand() % 8000 - 4000;
        v->vy = rand() % 4000 - 4000;
        v->vz = rand() % 10000 + 5000;
        RotTrans(v, out, flag);
        s->pos.vx = out->vx;
        s->pos.vy = out->vy;
        s->pos.vz = out->vz;
        s->scale = rand() % 0x3800 + 0x3000;
    }
    if (++t->frame >= 15)
        t->state = -1;
}
#else
INCLUDE_ASM("asm/magic/vahamut/nonmatchings/vahamut", vahamut_explosions_task);
#endif

/* The glow in Bahamut's mouth: grows over 25 frames, holds 5, swells away over 5. */
void vahamut_glow_task(void)
{
    VahamutTask *t = (VahamutTask *)&D_80162978[D_8015169C];
    int f, s;

    f = t->frame;
    if (f < 25) {
        vahamut_glow_draw.shade = 0;
        s = f * 0x180 / 25;
    } else if ((f -= 25) < 5) {
        vahamut_glow_draw.shade = 0;
        s = 0x180;
    } else if ((f -= 5) < 5) {
        s = f * 0xE80 / 5 + 0x180;
        vahamut_glow_draw.shade = (f << 12) / 5;
    } else {
        t->state = -1;
        goto end;
    }
    vahamut_sprite_matrix(&vahamut_mouth, s, 0);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&vahamut_glow_draw, D_801517C0->tail + 5, 0, D_80163C74);
    if (!D_80062D98)
        t->frame++;
end:;
}

/* A streak of light drawn into the mouth: a line turned by rot, its near end sliding in, its far end eased in after. */
void vahamut_streak_task(void)
{
    VahamutStreak *t = (VahamutStreak *)&D_80162978[D_8015169C];
    VahamutLine *p;
    int e;

    if (!D_80062D98)
        t->dist += t->speed;
    RotMatrixYXZ(&t->rot, &vahamut_streak_pad->m);
    vahamut_streak_pad->m.t[0] = vahamut_mouth.vx;
    vahamut_streak_pad->m.t[1] = vahamut_mouth.vy;
    vahamut_streak_pad->m.t[2] = vahamut_mouth.vz;
    CompMatrix(&vahamut_camera_m, &vahamut_streak_pad->m, &vahamut_streak_pad->m);
    SetRotMatrix(&vahamut_streak_pad->m);
    SetTransMatrix(&vahamut_streak_pad->m);
    p = D_80163C74;
    e = vahamut_ease((t->frame << 12) / 10, 0x1FF);
    vahamut_streak_pad->v[0].vx = t->dist;
    vahamut_streak_pad->v[0].vy = 0;
    vahamut_streak_pad->v[0].vz = 0;
    vahamut_streak_pad->v[1].vx = t->dist + ((0x1000 - e) * 500 >> 12);
    vahamut_streak_pad->v[1].vy = vahamut_streak_pad->v[1].vz = 0;
    vahamut_streak_pad->otz = RotTransPers3(&vahamut_streak_pad->v[0], &vahamut_streak_pad->v[1], &vahamut_streak_pad->v[1], &p->xy0, &p->xy1, &p->xy1,
                                    &vahamut_streak_pad->p, &vahamut_streak_pad->flag);
    if (!(vahamut_streak_pad->flag & 0x60000)) {
        p->tag = 0x4000000;
        p->rgbc0 = 0x5200FFFF;
        p->rgbc1 = 0x2008080;
        AddPrim(&D_801517C0->ot[vahamut_streak_pad->otz >> 2], p);
        D_80163C74 = p + 1;
    }
    if (D_80062D98)
        return;
    if (++t->frame >= 10)
        t->state = -1;
}

#ifdef NON_MATCHING
/* The loop: the game tests 0x400 >= 0x100 before its first pass, this C has GCC fold it away (as vahamut_explosions_task). */
/* For 30 frames, four streaks a frame from all round. */
void vahamut_streaks_task(void)
{
    VahamutTask *t = (VahamutTask *)&D_80162978[D_8015169C];
    VahamutStreak *s;
    SVECTOR unused; /* the game's frame has these 8 bytes, which nothing touches */
    int i;

    if (D_80062D98)
        return;
    for (i = 0x400; i >= 0x100; i -= 0x100) {
        s = (VahamutStreak *)&D_80162978[battle_task_start(vahamut_streak_task)];
        s->rot.vx = rand() & 0xFFF;
        s->rot.vy = -0x400;
        s->rot.vz = rand() % 0x800 - 0x400;
        s->dist = rand() % 500 + 1000;
        s->speed = -s->dist / 10;
    }
    if (++t->frame >= 30)
        t->state = -1;
}
#else
INCLUDE_ASM("asm/magic/vahamut/nonmatchings/vahamut", vahamut_streaks_task);
#endif

/* Bahamut's arrival: a model fading in over 55 frames at Bahamut (actor 3), stretched by how far it has come down,
 * and a second one about it, flickering, its matrix turning each frame. */
void vahamut_arrival_task(void)
{
    VahamutGrow *t = (VahamutGrow *)&D_80162978[D_8015169C];
    MATRIX *m = (MATRIX *)0x1F800000;
    int shade, s;

    shade = (t->frame << 12) / 55;
    s = ((D_801518E4[3].node.pos.vy + 27500) << 12) / 2000;
    vahamut_stretch.vy = s = s > 0x7FFF ? 0x7FFF : s;
    vahamut_arrival_turn.vy = t->frame * 128;
    RotMatrixYXZ(&vahamut_arrival_turn, m);
    ScaleMatrix(m, &vahamut_stretch);
    m->t[0] = D_801518E4[3].node.pos.vx;
    m->t[1] = D_801518E4[3].node.pos.vy + 2000;
    m->t[2] = D_801518E4[3].node.pos.vz;
    CompMatrix(&D_800FA63C.m, m, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    SetFarColor(0, 0, 0);
    vahamut_arrival_draw.shade = shade;
    D_80163C74 = battle_draw_part(&vahamut_arrival_draw, D_801517C0->ot, 12, D_80163C74);
    MulMatrix0(&vahamut_camera_m, &vahamut_aura_m, m);
    SetRotMatrix(m);
    if (vahamut_flicker)
        vahamut_aura_draw.shade = shade;
    else
        vahamut_aura_draw.shade = shade + ((0x1000 - shade) << 8 >> 12);
    vahamut_flicker ^= 1;
    D_80163C74 = battle_draw_part(&vahamut_aura_draw, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= 55)
        t->state = -1;
    t->pos.vy += t->rot.vy;
    RotMatrixY(-0xA0, &vahamut_aura_m);
}

/* A ring of the beam: placed along it (z back), eased out to 0x2400 over 10 frames, fading over frames 5-10. */
void vahamut_ring_task(void)
{
    VahamutRing *t = (VahamutRing *)&D_80162978[D_8015169C];
    int f, s;

    f = t->frame;
    if (f < 5)
        vahamut_ring_draw.shade = 0;
    else if ((f -= 5) < 5)
        vahamut_ring_draw.shade = (f << 12) / 5;
    else {
        t->state = -1;
        goto end;
    }
    CompMatrix(&vahamut_camera_m, t->m, &vahamut_ring_pad->m);
    vahamut_ring_offset.t[2] = -t->z;
    CompMatrix(&vahamut_ring_pad->m, &vahamut_ring_offset, &vahamut_ring_pad->m);
    s = vahamut_ease((t->frame << 12) / 10, 0x3FF) * 0x1200 >> 12;
    vahamut_ring_pad->scale.vx = vahamut_ring_pad->scale.vy = vahamut_ring_pad->scale.vz = s;
    ScaleMatrix(&vahamut_ring_pad->m, &vahamut_ring_pad->scale);
    SetRotMatrix(&vahamut_ring_pad->m);
    SetTransMatrix(&vahamut_ring_pad->m);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&vahamut_ring_draw, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98)
        t->frame++;
end:;
}

#ifdef NON_MATCHING
/* One instruction: the game sets end = 15000 early in the 30-35 branch, this C at its end, where it fills a delay slot
 * (the statements' order, types and forms tried). */
/* The mega flare's beam: for 30 frames it reaches out to 15000 (a ring every 5 frames), then over 5 its tail catches
 * up, fading, and a flash goes off where it ends. Its head is drawn at its start, its body (spinning) along it. */
void vahamut_beam_task(void)
{
    VahamutGrow *t = (VahamutGrow *)&D_80162978[D_8015169C];
    BattleTask *kid;
    int f, q, len, end, z, s;

    CompMatrix(&vahamut_camera_m, &vahamut_beam_way, &vahamut_beam_pad->a);
    if (!t->frame) {
        vahamut_beam_pad->v.vx = 0x630;
        vahamut_beam_pad->v.vy = 0;
        vahamut_beam_pad->v.vz = 0;
        RotMatrixYXZ(&vahamut_beam_pad->v, &vahamut_beam_way);
    }
    f = t->frame;
    if (f < 30) {
        vahamut_beam_head_draw.shade = vahamut_beam_body_draw.shade = 0;
        q = (f << 12) / 30;
        len = end = q * 15000 >> 12;
        if (!D_80062D98 && f % 5 == 0) {
            kid = &D_80162978[battle_task_start(vahamut_ring_task)];
            ((VahamutRing *)kid)->m = &vahamut_beam_way;
            ((VahamutRing *)kid)->z = len;
        }
    } else if ((f -= 30) < 5) {
        end = 15000;
        q = (f << 12) / 5;
        len = (-(q * 15000) >> 12) + 15000;
        vahamut_beam_head_draw.shade = vahamut_beam_body_draw.shade = q;
        if (!D_80062D98 && !f) {
            kid = &D_80162978[battle_task_start(vahamut_flash_task)];
            vahamut_beam_pad->v.vx = 0;
            vahamut_beam_pad->v.vy = 0;
            vahamut_beam_pad->v.vz = -15000;
            ApplyMatrixSV(&vahamut_beam_pad->a, &vahamut_beam_pad->v, &vahamut_beam_pad->v);
            ((VahamutSpark *)kid)->pos.vx = vahamut_beam_pad->v.vx + vahamut_beam_pad->a.t[0];
            ((VahamutSpark *)kid)->pos.vy = vahamut_beam_pad->v.vy + vahamut_beam_pad->a.t[1];
            ((VahamutSpark *)kid)->pos.vz = vahamut_beam_pad->v.vz + vahamut_beam_pad->a.t[2];
            ((VahamutSpark *)kid)->scale = 0x2000;
        }
    } else {
        t->state = -1;
        return;
    }
    z = -end;
    vahamut_beam_head_m.t[2] = z + 1000;
    CompMatrix(&vahamut_beam_pad->a, &vahamut_beam_head_m, &vahamut_beam_pad->b);
    ScaleMatrix(&vahamut_beam_pad->b, &vahamut_beam_head_scale);
    SetRotMatrix(&vahamut_beam_head_m);
    SetTransMatrix(&vahamut_beam_pad->b);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&vahamut_beam_head_draw, D_801517C0->ot, 12, D_80163C74);
    RotMatrixYXZ(&t->rot, &vahamut_beam_pad->b);
    vahamut_beam_pad->b.t[0] = 0;
    vahamut_beam_pad->b.t[1] = 0;
    vahamut_beam_pad->b.t[2] = z;
    CompMatrix(&vahamut_beam_pad->a, &vahamut_beam_pad->b, &vahamut_beam_pad->b);
    s = (len << 12) / 1800;
    vahamut_beam_body_scale.vz = s = s > 0x7FFF ? 0x7FFF : s;
    ScaleMatrix(&vahamut_beam_pad->b, &vahamut_beam_body_scale);
    SetRotMatrix(&vahamut_beam_pad->b);
    SetTransMatrix(&vahamut_beam_pad->b);
    D_80163C74 = battle_draw_part(&vahamut_beam_body_draw, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->frame++;
    t->rot.vz += 0x80;
}
#else
INCLUDE_ASM("asm/magic/vahamut/nonmatchings/vahamut", vahamut_beam_task);
#endif

/* The summon's timeline: the camera over the summon's place; the stage fades and goes, sparks fall and the model
 * morphs (sounds 0x27C-0x27E), Bahamut arrives, its texture is swapped, the mouth glows and streaks gather (0x282-0x284),
 * the beam, the explosions with fireballs, bursts and flashes, the camera shaking (0x285-0x287), the targets hit, the
 * stage back. */
void vahamut_timeline_task(void)
{
    VahamutTask *t = (VahamutTask *)&D_80162978[D_8015169C];
    VahamutGrow *ball, *g;
    BattleHitRequest *h;
    int f, i;

    CompMatrix(&D_800FA63C.m, &vahamut_place, &vahamut_camera_m);
    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 10) {
        if (!f) {
            D_800F5B70.r = D_800F5B70.g = D_800F5B70.b = 0;
            battle_ease_start(0x1000, 5);
        }
        if (f == 9)
            D_800F8380 |= 7;
    } else if ((f -= 10) < 45) {
        if (!f) {
            battle_task_start(vahamut_sparks_task);
            battle_task_start(vahamut_morph_task);
            battle_sound(0x22, 0x40, 0x27C, 0x27D, 0x27E);
        }
    } else if ((f -= 45) < 30) {
    } else if ((f -= 30) < 10) {
        if (!f)
            battle_task_start(vahamut_arrival_task);
    } else if ((f -= 10) < 60) {
        if (f == 50)
            battle_sound(0x22, 0x40, 0x27F, 0x280, 0x281);
    } else if ((f -= 60) < 55) {
        if (!f) {
            h = battle_new_hit_request(7);
            h->x10 = 0;
            h->dest = vahamut_texture;
        }
        if (f == 54) {
            battle_wait_flag();
            battle_queue_tim(vahamut_texture, 0, 0, 0);
        }
        if (!f) {
            D_800F8380 &= ~7;
            battle_ease_start(0x800, 55);
            D_800F5B70.r = 0;
            D_800F5B70.g = 0;
            D_800F5B70.b = 0;
        }
    } else if ((f -= 55) < 35) {
    } else if ((f -= 35) < 40) {
        if (f == 10)
            battle_task_start(vahamut_glow_task);
        if (f == 5)
            battle_task_start(vahamut_streaks_task);
        if (f == 10)
            battle_sound(0x22, 0x40, 0x282, 0x283, 0x284);
    } else if ((f -= 40) < 5) {
        if (!f) {
            ball = (VahamutGrow *)&D_80162978[battle_task_start(vahamut_beam_task)];
            ball->rot.vx = ball->rot.vy = ball->rot.vz = 0;
        }
    } else if ((f -= 5) < 15) {
    } else if ((f -= 15) < 10) {
    } else if ((f -= 10) < 15) {
        if (!f) {
            battle_task_start(vahamut_explosions_task);
            vahamut_shake(100, 0, 15, 30);
        }
        if (f < 10 && !(f & 1)) {
            ball = (VahamutGrow *)&D_80162978[battle_task_start(vahamut_fireball_task)];
            ball->pos.vx = rand() % 6000 - 3000;
            ball->pos.vy = rand() % 5000 - 5000;
            ball->pos.vz = rand() % 6000 + 7000;
            ball->rot.vx = rand() & 0xFFF;
            ball->rot.vy = rand() & 0xFFF;
            ball->rot.vz = rand() & 0xFFF;
            ball->scale = ball->dscale = rand() % 128 + 0x100;
            g = (VahamutGrow *)&D_80162978[battle_task_start(vahamut_burst_task)];
            g->pos = ball->pos;
            g->rot = ball->rot;
            g->scale = g->dscale = rand() % 512 + 0x400;
            g = (VahamutGrow *)&D_80162978[battle_task_start(vahamut_flash_task)];
            g->pos = ball->pos;
            g->scale = 0x1000;
        }
        if (!f)
            battle_sound(0x22, 0x40, 0x285, 0x286, 0x287);
    } else if ((f -= 15) < 30) {
        if (!f) {
            for (i = 0; i < 10; i++) {
                if (vahamut_targets >> i & 1)
                    battle_queue_target_hit(i);
            }
        }
    } else {
        battle_ease_start(0, 5);
        D_800F8380 = 0;
        t->state = -1;
    }
    t->frame++;
}

/* Bahamut (actor 3) placed off the summon's place each frame: from frame 84 it comes down from 27500 up to 4000
 * over 60 frames (hit request 1 first puts it there), rises to 7000 over 65, and at frame 313 hit request 2 ends it. */
void vahamut_place_task(void)
{
    VahamutTask *t = (VahamutTask *)&D_80162978[D_8015169C];
    BattleModel *bahamut = &D_801518E4[3];
    BattleHitRequest *h;
    int f, e;

    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 84) {
    } else if ((f -= 84) < 60) {
        if (!f) {
            h = battle_new_hit_request(1);
            ApplyMatrixSV(&vahamut_place, &vahamut_offset, vahamut_place_pad);
            h->x4 = vahamut_place_pad->vx + vahamut_place.t[0];
            h->x6 = vahamut_place_pad->vy + vahamut_place.t[1];
            h->x8 = vahamut_place_pad->vz + vahamut_place.t[2];
            h->x10 = vahamut_place_turn.vy + 0x800;
            D_801518E4[3].scale = 0xC00;
        }
        e = vahamut_ease((f << 12) / 60, 0x280);
        vahamut_offset.vy = (e * 23500 >> 12) - 27500;
    } else if ((f -= 60) < 65) {
        e = vahamut_ease((f << 12) / 65, -0x1FF);
        vahamut_offset.vy = (-(e * 3000) >> 12) - 4000;
    } else if ((f -= 65) < 105) {
        if (!f)
            vahamut_offset.vy = -7000;
        if (f == 104) {
            battle_new_hit_request(2);
            t->state = -1;
        }
    }
    ApplyMatrixSV(&vahamut_place, &vahamut_offset, vahamut_place_pad);
    bahamut->node.pos.vx = vahamut_place_pad->vx + vahamut_place.t[0];
    bahamut->node.pos.vy = vahamut_place_pad->vy + vahamut_place.t[1];
    bahamut->node.pos.vz = vahamut_place_pad->vz + vahamut_place.t[2];
    t->frame++;
}

/* Queues the texture, places the summon 10000 beyond the targets' middle (turned round if the attacker stands
 * behind it), starts Bahamut's placing, the timeline and one of the two camera scripts, and hides the stage. */
void vahamut_begin(int targets, int attacker)
{
    SVECTOR mid;

    battle_queue_tim(vahamut_texture, 0, 0, 0);
    vahamut_targets = targets;
    battle_targets_middle(targets, &mid);
    if (mid.vz < D_801518E4[attacker].node.pos.vz) {
        vahamut_place.t[2] = mid.vz + 10000;
        vahamut_place_turn.vy = 0x800;
    } else
        vahamut_place.t[2] = mid.vz - 10000;
    RotMatrixYXZ(&vahamut_place_turn, &vahamut_place);
    battle_task_start(vahamut_place_task);
    battle_task_start(vahamut_timeline_task);
    if (rand() & 0x100)
        vahamut_camera_start(vahamut_script0, &vahamut_place, attacker);
    else
        vahamut_camera_start(vahamut_script1, &vahamut_place, attacker);
    D_800F8380 |= 8;
}
