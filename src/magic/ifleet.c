/* MAGIC/IFLEET.BIN: switch tables to 0x801B0040, the code to 0x801B3CF0, then its texture, models, sprites and camera
 * scripts to 0x801F02EC, then bss. A camera script runs (one of two, at random) while a model grows in front of the
 * targets, morphing through 9 shapes, and a water column rises with spray; a body of water sweeps in, whirls rise and
 * droplets burst off it, splashes fall, the screen ripples, and every target is hit; sounds 0x1AC-0x1B7. GCC 2.6.3,
 * ASPSX 2.34 (indexed loads fold into the symbol), --expand-div (the camera's divides carry break checks), -G0. */

#include "magic.h"

/* A file as loaded, LZS sections (BATTLE.X's): what the entry returns, the model file. */
typedef struct {
    int count;
    int offsets[0];
} BattleSections;

/* A flipbook as battle_draw_sprite_set draws it (BATTLE.X's). */
typedef struct {
    unsigned char *data; /* the frames from +8; +4 their count */
    unsigned int rgbc;
    unsigned short frame, clut;
} BattleSpriteSet;

/* libgpu's DR_MOVE: a VRAM copy from (sx, sy) to (dx, dy). */
typedef struct {
    unsigned int tag;
    unsigned int code[2];
    short sx, sy, dx, dy, w, h;
} DR_MOVE;

typedef struct {
    short state, frame;
} IfleetTask;

/* The camera script's task. */
typedef struct {
    short state, frame;
    short pad4[4];
    short *pc;
    MATRIX *space; /* what the points are placed under, or none */
    short actor;   /* word 6's actor 0 */
} IfleetCamera;

/* The eye or the point it looks at (ifleet_eye, ifleet_look), as the camera script drives it. */
typedef struct {
    short op;     /* the word running; 9 not driven */
    short frames; /* left of it */
    int dist, step; /* word 3: from the other point; word 5: the ease, 0-0x1000 */
    short actor, bone; /* hung on, -1 none */
    SVECTOR pos;
    SVECTOR base; /* word 4: the acceleration */
    SVECTOR vel;
    short curve; /* word 5's, as ifleet_ease takes it */
} IfleetCamPoint;

/* A spray drop: a dot flying at vel, slowing by an eighth, for its frame count down. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
} IfleetDrop;

/* A puff or a splash: pos, scaled by sx, sy. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short sx, sy;
} IfleetPuff;

/* A whirl: turned by rot, its height size and its width swelling with a sine. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR rot;
    short size;
} IfleetWhirl;

/* A droplet sprite: flies at vel in the scene's frame, slowing by a sixteenth and falling. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short scale;
} IfleetDroplet;

/* A task the timeline starts, seen as the kind it starts. */
typedef union {
    IfleetDrop drop;
    IfleetPuff puff;
    IfleetWhirl whirl;
    IfleetDroplet droplet;
} IfleetKid;

/* The scratchpad as each part uses it, through the file's pointers to it. */
typedef struct {
    VECTOR v;
    long flag;
} IfleetPF;
typedef struct {
    MATRIX m;
    VECTOR scale;
} IfleetScalePad;
typedef struct {
    MATRIX m;
    VECTOR v;
    long flag;
} IfleetHandPad;
#define SCRATCH ((MATRIX *)0x1F800000)

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_queue_load_image(RECT *rect, void *p);
void *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, void *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
BattleHitRequest *battle_new_hit_request(int kind);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
void battle_matrix_relative(MATRIX *a, MATRIX *b, MATRIX *out);
void battle_add_draw_mode(void *ot, unsigned short tpage);
void battle_ease_start(int to, int n);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
VECTOR *ApplyRotMatrix(SVECTOR *v0, VECTOR *v1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
MATRIX *ScaleMatrixL(MATRIX *m, VECTOR *v);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int VectorNormalS(VECTOR *v0, SVECTOR *v1);
int SquareRoot0(int a);
void SetTile(TILE *p);
void SetDrawMove(DR_MOVE *p); /* this libgpu's: the header and the command only */
void AddPrim(void *ot, void *p);
int rsin(int a);

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the screen's fade colour */
extern unsigned char D_800F8380;                         /* 8: the stage isn't drawn */
extern short D_80162084;                                 /* the projection's distance */
extern BattleVec D_80158D00, D_801031E8;                 /* the camera's eye and the point it looks at */

extern unsigned char ifleet_texture[];       /* the texture; then the morph's steps, then the screen's strips */
extern unsigned char ifleet_morph_model[];       /* the morphing model */
extern SVECTOR ifleet_morph_verts[202];          /* its vertices */
extern SVECTOR ifleet_column_verts[];             /* the column's vertices */
extern BattleSections ifleet_model;        /* the model file */
extern SVECTOR *ifleet_morph_steps;              /* the morph's steps per vertex */
extern SVECTOR ifleet_turn;               /* the scene's turn: 0x800 when the targets stand nearer */
extern short ifleet_script_a[], ifleet_script_b[]; /* the two camera scripts */
extern MATRIX ifleet_sprite_m;                /* a sprite's, under the camera */
extern BattleDraw ifleet_morph_draw, ifleet_shadow_draw; /* the morphing model, its shadow */
extern MATRIX ifleet_morph_m;
extern SVECTOR *ifleet_morph_shapes[9];           /* the morph's shapes */
extern BattleDraw ifleet_wave_draw;            /* the wave */
extern MATRIX ifleet_wave_m;
extern BattleDraw ifleet_ring_draw;            /* the ring */
extern SVECTOR ifleet_ring_turn;
extern BattleDraw ifleet_puff_draw;            /* the puff */
extern MATRIX ifleet_puff_m;
extern BattleDraw ifleet_column_draw;            /* the column */
extern MATRIX ifleet_column_m;
extern BattleSpriteSet ifleet_splash_sprite;       /* the splash */
extern unsigned char *ifleet_splash_frames[9];     /* its frames */
extern MATRIX ifleet_splash_m;
extern unsigned char *ifleet_strips;        /* the screen's strips */
extern RECT ifleet_clut_rect;
extern unsigned short ifleet_clut[2];     /* a CLUT */
extern SVECTOR ifleet_summon_place;               /* the summon's place in the scene */
extern IfleetPF *ifleet_summon_pad;
extern BattleDraw ifleet_sweep_draw;            /* the sweeping water */
extern SVECTOR ifleet_sweep_turn;
extern VECTOR ifleet_sweep_scale;
extern MATRIX ifleet_sweep_m;
extern MATRIX *ifleet_sweep_pad;
extern BattleDraw ifleet_whirl_draw;            /* the whirl */
extern IfleetScalePad *ifleet_whirl_pad;
extern BattleSpriteSet ifleet_droplet_sprite;       /* the droplet */
extern SVECTOR *ifleet_droplet_pad;
extern SVECTOR ifleet_droplet_spread[2];            /* the droplets' spread, off the hand */
extern SVECTOR ifleet_hand;               /* the hand, off the summon's bone 5 */
extern IfleetHandPad *ifleet_hand_pad;
extern DR_MOVE ifleet_moves[2][3];         /* the screen's strips copied aside, per frame */
extern POLY_FT4 *ifleet_strip;
extern POLY_FT4 ifleet_dim_quads[2];           /* the screen laid back over itself */
extern IfleetCamPoint ifleet_eye, ifleet_look;     /* the eye, the point it looks at */
extern IfleetCamPoint *ifleet_cam_point, *ifleet_cam_other;   /* the one a word drives, the other */
extern MATRIX ifleet_place;                /* the scene: turned, at the targets */
extern MATRIX ifleet_camera_m;                /* the scene under the camera */
extern int ifleet_targets;                   /* the targets */
extern short ifleet_script_vars[];               /* the camera script's variables, by minus their number */

int ifleet_ease(int x, int curve);
void ifleet_camera_task(void);
void ifleet_drop_task(void);
void ifleet_morph_task(void);
void ifleet_wave_task(void);
void ifleet_ring_task(void);
void ifleet_puff_task(void);
void ifleet_column_task(void);
void ifleet_splash_task(void);
void ifleet_splashes_task(void);
void ifleet_ripple_task(void);
void ifleet_summon_task(void);
void ifleet_sweep_task(void);
void ifleet_whirl_task(void);
void ifleet_droplet_task(void);
void ifleet_timeline_task(void);
void ifleet_camera_start(short *pc, MATRIX *space, int actor);
void ifleet_begin(int targets, int attacker);

BattleSections *ifleet_start(int targets, int attacker)
{
    ifleet_begin(targets, attacker);
    return &ifleet_model;
}


/* The script's next word: below zero, one of the variables. */
int ifleet_script_word(short **pc)
{
    int v = *(*pc)++;

    if (v < 0)
        v = ifleet_script_vars[-v];
    return v;
}


#ifdef NON_MATCHING
/* Two registers: the game folds from x in a0 where the other way starts, this C from its copy x0 (as antlion_ease). */
/* x (0-0x1000) folded through a sine curve >> 8 times (the other way below zero), blended with x by the low byte. */
int ifleet_ease(int x, int curve)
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
INCLUDE_ASM("asm/magic/ifleet/nonmatchings/ifleet", ifleet_ease);
#endif

void ifleet_camera_task(void)
{
    IfleetCamera *t = (IfleetCamera *)&D_80162978[D_8015169C];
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
        ifleet_look.actor = ifleet_eye.actor = -1;
        ifleet_eye.frames = 0;
        ifleet_look.frames = 0;
        t->frame = 1;
    }
    while (!ifleet_eye.frames || !ifleet_look.frames) {
        op = *t->pc++;
        if (op & 0x40) {
            ifleet_cam_point = &ifleet_eye;
            ifleet_cam_other = &ifleet_look;
        } else {
            ifleet_cam_point = &ifleet_look;
            ifleet_cam_other = &ifleet_eye;
        }
        ifleet_cam_point->op = op & 0xFF3F;
        switch ((short)(op & 0xFF3F)) {
        case 1:
            ifleet_cam_point->pos.vx = *t->pc++;
            ifleet_cam_point->pos.vy = *t->pc++;
            ifleet_cam_point->pos.vz = *t->pc++;
            break;
        case 2:
            ifleet_cam_point->frames = ifleet_script_word(&t->pc);
            ifleet_cam_point->vel.vx = (*t->pc++ - ifleet_cam_point->pos.vx) / ifleet_cam_point->frames;
            ifleet_cam_point->vel.vy = (*t->pc++ - ifleet_cam_point->pos.vy) / ifleet_cam_point->frames;
            ifleet_cam_point->vel.vz = (*t->pc++ - ifleet_cam_point->pos.vz) / ifleet_cam_point->frames;
            break;
        case 3:
            d->vx = ifleet_cam_other->pos.vx - ifleet_cam_point->pos.vx;
            d->vy = ifleet_cam_other->pos.vy - ifleet_cam_point->pos.vy;
            d->vz = ifleet_cam_other->pos.vz - ifleet_cam_point->pos.vz;
            ifleet_cam_point->dist = SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz);
            ifleet_cam_point->base = ifleet_cam_point->pos;
            ifleet_cam_point->frames = ifleet_script_word(&t->pc);
            d->vx = *t->pc++;
            d->vy = *t->pc++;
            d->vz = *t->pc++;
            ifleet_cam_point->vel.vx = (d->vx - ifleet_cam_point->pos.vx) / ifleet_cam_point->frames;
            ifleet_cam_point->vel.vy = (d->vy - ifleet_cam_point->pos.vy) / ifleet_cam_point->frames;
            ifleet_cam_point->vel.vz = (d->vz - ifleet_cam_point->pos.vz) / ifleet_cam_point->frames;
            if (ifleet_cam_other->op == 2) {
                p->vx = ifleet_cam_other->pos.vx + ifleet_cam_other->vel.vx * ifleet_cam_other->frames;
                p->vy = ifleet_cam_other->pos.vy + ifleet_cam_other->vel.vy * ifleet_cam_other->frames;
                p->vz = ifleet_cam_other->pos.vz + ifleet_cam_other->vel.vz * ifleet_cam_other->frames;
            } else {
                p->vx = ifleet_cam_other->pos.vx;
                p->vy = ifleet_cam_other->pos.vy;
                p->vz = ifleet_cam_other->pos.vz;
            }
            d->vx -= p->vx;
            d->vy -= p->vy;
            d->vz -= p->vz;
            ifleet_cam_point->step = (SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz) - ifleet_cam_point->dist) /
                               ifleet_cam_point->frames;
            break;
        case 4:
            ifleet_cam_point->frames = ifleet_script_word(&t->pc);
            d->vx = *t->pc++ - ifleet_cam_point->pos.vx;
            d->vy = *t->pc++ - ifleet_cam_point->pos.vy;
            d->vz = *t->pc++ - ifleet_cam_point->pos.vz;
            ifleet_cam_point->base.vx = (d->vx - ifleet_cam_point->vel.vx * ifleet_cam_point->frames) * 2 /
                                  (ifleet_cam_point->frames * ifleet_cam_point->frames);
            ifleet_cam_point->base.vy = (d->vy - ifleet_cam_point->vel.vy * ifleet_cam_point->frames) * 2 /
                                  (ifleet_cam_point->frames * ifleet_cam_point->frames);
            ifleet_cam_point->base.vz = (d->vz - ifleet_cam_point->vel.vz * ifleet_cam_point->frames) * 2 /
                                  (ifleet_cam_point->frames * ifleet_cam_point->frames);
            break;
        case 5:
            ifleet_cam_point->frames = ifleet_script_word(&t->pc);
            ifleet_cam_point->curve = *t->pc++;
            ifleet_cam_point->dist = 0;
            ifleet_cam_point->base.vx = ifleet_cam_point->pos.vx;
            ifleet_cam_point->base.vy = ifleet_cam_point->pos.vy;
            ifleet_cam_point->base.vz = ifleet_cam_point->pos.vz;
            ifleet_cam_point->step = 0x1000 / ifleet_cam_point->frames;
            ifleet_cam_point->vel.vx = *t->pc++ - ifleet_cam_point->pos.vx;
            ifleet_cam_point->vel.vy = *t->pc++ - ifleet_cam_point->pos.vy;
            ifleet_cam_point->vel.vz = *t->pc++ - ifleet_cam_point->pos.vz;
            break;
        case 6:
            if (!(ifleet_cam_point->actor = *t->pc++))
                ifleet_cam_point->actor = t->actor;
            ifleet_cam_point->bone = *t->pc++;
            break;
        case 7:
            ifleet_cam_point->actor = -1;
            break;
        case 0:
        case 9:
            ifleet_cam_point->frames = ifleet_script_word(&t->pc);
            break;
        case 8:
            D_80162084 = *t->pc++;
            break;
        default:
            t->state = -1;
            return;
        }
    }
    ifleet_cam_point = &ifleet_eye;
    ifleet_cam_other = &ifleet_look;
    for (i = 0; i < 2; i++) {
        switch (ifleet_cam_point->op) {
        case 4:
            ifleet_cam_point->vel.vx += ifleet_cam_point->base.vx;
            ifleet_cam_point->vel.vy += ifleet_cam_point->base.vy;
            ifleet_cam_point->vel.vz += ifleet_cam_point->base.vz;
        case 2:
            ifleet_cam_point->pos.vx += ifleet_cam_point->vel.vx;
            ifleet_cam_point->pos.vy += ifleet_cam_point->vel.vy;
            ifleet_cam_point->pos.vz += ifleet_cam_point->vel.vz;
            break;
        case 3:
            ifleet_cam_point->base.vx += ifleet_cam_point->vel.vx;
            ifleet_cam_point->base.vy += ifleet_cam_point->vel.vy;
            ifleet_cam_point->base.vz += ifleet_cam_point->vel.vz;
            ifleet_cam_point->dist += ifleet_cam_point->step;
            v->vx = ifleet_cam_other->pos.vx - ifleet_cam_point->base.vx;
            v->vy = ifleet_cam_other->pos.vy - ifleet_cam_point->base.vy;
            v->vz = ifleet_cam_other->pos.vz - ifleet_cam_point->base.vz;
            VectorNormalS(v, d);
            ifleet_cam_point->pos.vx = ifleet_cam_other->pos.vx - (d->vx * ifleet_cam_point->dist >> 12);
            ifleet_cam_point->pos.vy = ifleet_cam_other->pos.vy - (d->vy * ifleet_cam_point->dist >> 12);
            ifleet_cam_point->pos.vz = ifleet_cam_other->pos.vz - (d->vz * ifleet_cam_point->dist >> 12);
            break;
        case 5:
            s = ifleet_cam_point->dist += ifleet_cam_point->step;
            s = ifleet_ease(s, ifleet_cam_point->curve);
            ifleet_cam_point->pos.vx = ifleet_cam_point->base.vx + (ifleet_cam_point->vel.vx * s >> 12);
            ifleet_cam_point->pos.vy = ifleet_cam_point->base.vy + (ifleet_cam_point->vel.vy * s >> 12);
            ifleet_cam_point->pos.vz = ifleet_cam_point->base.vz + (ifleet_cam_point->vel.vz * s >> 12);
            break;
        case 0:
        case 1:
            break;
        }
        ifleet_cam_point->frames--;
        ifleet_cam_point = &ifleet_look;
        ifleet_cam_other = &ifleet_eye;
    }
place:
    if (t->space) {
        if (ifleet_eye.op != 9) {
            SetRotMatrix(t->space);
            SetTransMatrix(t->space);
            if (ifleet_eye.actor == -1) {
                RotTrans(&ifleet_eye.pos, v, &flag);
                D_80158D00.x = v->vx;
                D_80158D00.y = v->vy;
                D_80158D00.z = v->vz;
            } else {
                ApplyRotMatrix(&ifleet_eye.pos, v);
                if (ifleet_eye.bone != -1) {
                    battle_bone_position(ifleet_eye.actor, ifleet_eye.bone, d);
                } else {
                    d->vx = D_801518E4[ifleet_eye.actor].node.pos.vx;
                    d->vy = D_801518E4[ifleet_eye.actor].node.pos.vy;
                    d->vz = D_801518E4[ifleet_eye.actor].node.pos.vz;
                }
                D_80158D00.x = v->vx + d->vx;
                D_80158D00.y = v->vy + d->vy;
                D_80158D00.z = v->vz + d->vz;
                SetRotMatrix(t->space);
                SetTransMatrix(t->space);
            }
        }
        if (ifleet_look.op == 9)
            return;
        if (ifleet_look.actor == -1) {
            RotTrans(&ifleet_look.pos, v, &flag);
            D_801031E8.x = v->vx;
            D_801031E8.y = v->vy;
            D_801031E8.z = v->vz;
        } else {
            ApplyRotMatrix(&ifleet_look.pos, v);
            if (ifleet_look.bone != -1) {
                battle_bone_position(ifleet_look.actor, ifleet_look.bone, d);
            } else {
                d->vx = D_801518E4[ifleet_look.actor].node.pos.vx;
                d->vy = D_801518E4[ifleet_look.actor].node.pos.vy;
                d->vz = D_801518E4[ifleet_look.actor].node.pos.vz;
            }
            D_801031E8.x = v->vx + d->vx;
            D_801031E8.y = v->vy + d->vy;
            D_801031E8.z = v->vz + d->vz;
        }
    } else {
        if (ifleet_eye.op != 9)
            *(SVECTOR *)&D_80158D00 = ifleet_eye.pos;
        if (ifleet_look.op != 9)
            *(SVECTOR *)&D_801031E8 = ifleet_look.pos;
    }
}


void ifleet_camera_start(short *pc, MATRIX *space, int actor)
{
    IfleetCamera *t = (IfleetCamera *)&D_80162978[battle_task_start(ifleet_camera_task)];

    t->pc = pc;
    t->space = space;
    t->actor = actor;
}


/* A matrix at pos under the camera, scaled, pushed push units away from the eye; set as the GTE's. */
MATRIX *ifleet_sprite_matrix(SVECTOR *pos, short scale, int push)
{
    VECTOR n;
    long flag;

    ifleet_sprite_m.m[0][0] = ifleet_sprite_m.m[1][1] = ifleet_sprite_m.m[2][2] = scale;
    SetRotMatrix(&ifleet_camera_m);
    SetTransMatrix(&ifleet_camera_m);
    RotTrans(pos, (VECTOR *)ifleet_sprite_m.t, &flag);
    if (push) {
        VectorNormal((VECTOR *)ifleet_sprite_m.t, &n);
        ifleet_sprite_m.t[0] += push * n.vx >> 12;
        ifleet_sprite_m.t[1] += push * n.vy >> 12;
        ifleet_sprite_m.t[2] += push * n.vz >> 12;
    }
    SetRotMatrix(&ifleet_sprite_m);
    SetTransMatrix(&ifleet_sprite_m);
    return &ifleet_sprite_m;
}


void ifleet_drop_task(void)
{
    IfleetDrop *t = (IfleetDrop *)&D_80162978[D_8015169C];
    TILE *p = D_80163C74;
    long z, flag, otz;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    otz = RotTransPers(&t->pos, (long *)&p->x0, &z, &flag);
    if ((unsigned short)p->x0 < 320 && (unsigned short)p->y0 < 166) {
        if (!(flag & 0x60000)) {
            SetTile(p);
            p->r0 = 0xFF;
            p->g0 = rand();
            p->b0 = 0;
            p->h = p->w = 2;
            AddPrim(D_801517C0->ot + (otz >> 2), p);
            D_80163C74 = p + 1;
        }
        if (D_80062D98)
            return;
        t->pos.vx += t->vel.vx;
        t->pos.vy += t->vel.vy;
        t->pos.vz += t->vel.vz;
        t->vel.vx = t->vel.vx * 7 >> 3;
        t->vel.vy = t->vel.vy * 7 >> 3;
        t->vel.vz = t->vel.vz * 7 >> 3;
        if (--t->frame)
            return;
    }
    t->state = -1;
}


#ifdef NON_MATCHING
/* The game's frame has no 8-byte slot and keeps the frame in v1; this C spills a slot in the morph loops. */
/* The model: grows over 10 frames, holds 30; every 4 frames to 36 it starts towards its next shape. */
void ifleet_morph_task(void)
{
    IfleetTask *t = (IfleetTask *)&D_80162978[D_8015169C];
    MATRIX *m = SCRATCH;
    SVECTOR *to, *v, *d;
    int f, i, s;

    f = t->frame;
    if (f < 10) {
        s = (f << 12) / 10;
    } else if ((f -= 10) < 30) {
        s = 0x1000;
    } else {
        t->state = -1;
        return;
    }
    ifleet_morph_m.m[0][0] = ifleet_morph_m.m[1][1] = ifleet_morph_m.m[2][2] = s;
    CompMatrix(&ifleet_place, &ifleet_morph_m, m);
    CompMatrix(&D_800FA63C.m, m, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    D_80163C74 = battle_draw_part(&ifleet_morph_draw, D_801517C0->ot, 12, D_80163C74);
    D_80163C74 = battle_draw_part(&ifleet_shadow_draw, &D_801517C0->ot[4095], 0, D_80163C74);
    battle_add_draw_mode(&D_801517C0->ot[4095], 0x40);
    if (D_80062D98)
        return;
    if (t->frame < 36) {
        if (!(t->frame & 3)) {
            to = ifleet_morph_shapes[t->frame / 4];
            v = ifleet_morph_verts;
            d = ifleet_morph_steps;
            for (i = 0; i < 202; i++) {
                d[i].vx = (to->vx - v->vx) / 4;
                d[i].vy = (to->vy - v->vy) / 4;
                d[i].vz = (to->vz - v->vz) / 4;
                to++;
                v++;
            }
        }
        v = ifleet_morph_verts;
        d = ifleet_morph_steps;
        for (i = 0; i < 202; i++, v++) {
            v->vx += d[i].vx;
            v->vy += d[i].vy;
            v->vz += d[i].vz;
        }
    }
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/ifleet/nonmatchings/ifleet", ifleet_morph_task);
#endif

/* The wave: stretches up over 10 frames, then fades in over 5 at full size. */
void ifleet_wave_task(void)
{
    IfleetTask *t = (IfleetTask *)&D_80162978[D_8015169C];
    MATRIX *m = SCRATCH;
    int f = t->frame;

    if (f < 10) {
        ifleet_wave_draw.shade = 0;
        ifleet_wave_m.m[0][0] = ifleet_wave_m.m[2][2] = (f << 11) / 10 + 0x2000;
        ifleet_wave_m.m[1][1] = (f * 3 << 12) / 10;
    } else if ((f -= 10) < 5) {
        ifleet_wave_m.m[0][0] = ifleet_wave_m.m[2][2] = 0x2800;
        ifleet_wave_m.m[1][1] = 0x3000;
        ifleet_wave_draw.shade = (f << 12) / 5;
    } else {
        t->state = -1;
        return;
    }
    CompMatrix(&ifleet_place, &ifleet_wave_m, m);
    CompMatrix(&D_800FA63C.m, m, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&ifleet_wave_draw, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}


/* The ring, twice at two sizes, turning: sinks over 30 frames, then widens and fades over 50. */
void ifleet_ring_task(void)
{
    IfleetTask *t = (IfleetTask *)&D_80162978[D_8015169C];
    MATRIX *m = (MATRIX *)0x1F800000;
    VECTOR *s1 = (VECTOR *)0x1F800020; /* the scales */
    VECTOR *s2 = (VECTOR *)0x1F800030;
    int f = t->frame, a, y;

    if (f < 30) {
        s1->vx = s1->vy = s1->vz = 0x1A00;
        s2->vx = s2->vy = s2->vz = 0x1C00;
        ifleet_ring_draw.shade = 0;
        y = -(f * 2000) / 30 - 1200;
    } else if ((f -= 30) < 50) {
        s1->vy = ((f * 5 << 12) / 50 + 0x1000) * 13 << 9 >> 12;
        s2->vx = ((f * 5 << 12) / 50 + 0x1000) * 7 << 10 >> 12;
        a = (f << 12) / 50;
        s1->vx = s1->vz = (a + 0x1000) * 13 << 9 >> 12;
        s2->vy = s2->vz = (a + 0x1000) * 7 << 10 >> 12;
        ifleet_ring_draw.shade = a;
        y = -3200;
    } else {
        t->state = -1;
        return;
    }
    SetFarColor(0, 0, 0);
    ifleet_ring_turn.vy = t->frame * 64;
    RotMatrixYXZ(&ifleet_ring_turn, m);
    ScaleMatrixL(m, s1);
    m->t[0] = 0;
    m->t[1] = y;
    m->t[2] = 0;
    CompMatrix(&ifleet_camera_m, m, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    D_80163C74 = battle_draw_part(&ifleet_ring_draw, D_801517C0->ot, 12, D_80163C74);
    ifleet_ring_turn.vy = t->frame * 64;
    RotMatrixYXZ(&ifleet_ring_turn, m);
    ScaleMatrixL(m, s2);
    m->t[0] = 0;
    m->t[1] = y;
    m->t[2] = 0;
    CompMatrix(&ifleet_camera_m, m, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    D_80163C74 = battle_draw_part(&ifleet_ring_draw, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}


/* A puff: grows from 0x300 to its size over 10 frames, fading in over the last 5. */
void ifleet_puff_task(void)
{
    IfleetPuff *t = (IfleetPuff *)&D_80162978[D_8015169C];
    MATRIX *m = SCRATCH;
    int f = t->frame;

    if (f < 5) {
        ifleet_puff_draw.shade = 0;
    } else if ((f -= 5) < 5) {
        ifleet_puff_draw.shade = (f << 12) / 5;
    } else {
        t->state = -1;
        return;
    }
    ifleet_puff_m.m[0][0] = ifleet_puff_m.m[1][1] = (t->sx - 0x300) * t->frame / 10 + 0x300;
    ifleet_puff_m.m[2][2] = (t->sy - 0x300) * t->frame / 10 + 0x300;
    ifleet_puff_m.t[0] = t->pos.vx;
    ifleet_puff_m.t[1] = t->pos.vy;
    ifleet_puff_m.t[2] = t->pos.vz;
    CompMatrix(&ifleet_camera_m, &ifleet_puff_m, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&ifleet_puff_draw, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98)
        t->frame++;
}


/* The column: 20 frames rising and growing, a puff every other frame at its foot, 15 spray drops a frame off it. */
void ifleet_column_task(void)
{
    IfleetTask *t = (IfleetTask *)&D_80162978[D_8015169C];
    MATRIX *m = (MATRIX *)0x1F800000;
    SVECTOR *v = (SVECTOR *)0x1F800040;
    VECTOR *w = (VECTOR *)0x1F800048;
    IfleetKid *k;
    SVECTOR *p;
    long flag;
    int f = t->frame, i;

    if (f >= 20) {
        t->state = -1;
        return;
    }
    ifleet_column_m.m[2][2] = -((f * 21 << 8) / 20 + 0x300);
    ifleet_column_m.t[2] = f * 1500 - 5000;
    CompMatrix(&ifleet_place, &ifleet_column_m, m);
    CompMatrix(&D_800FA63C.m, m, (MATRIX *)0x1F800020);
    SetRotMatrix((MATRIX *)0x1F800020);
    SetTransMatrix((MATRIX *)0x1F800020);
    D_80163C74 = battle_draw_part(&ifleet_column_draw, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (!(t->frame & 1)) {
        k = (IfleetKid *)&D_80162978[battle_task_start(ifleet_puff_task)];
        k->puff.pos.vx = ifleet_column_m.t[0];
        k->puff.pos.vy = ifleet_column_m.t[1];
        k->puff.pos.vz = ifleet_column_m.t[2] - 1000;
        k->puff.sx = rand() % 256 + 0x300;
        k->puff.sy = rand() % 512 + 0x400;
    }
    SetRotMatrix(m);
    SetTransMatrix(m);
    for (i = 0; i < 15; i++) {
        k = (IfleetKid *)&D_80162978[battle_task_start(ifleet_drop_task)];
        p = ifleet_column_verts;
        p += rand() % 137;
        RotTrans(p, w, &flag);
        k->drop.pos.vx = w->vx;
        k->drop.pos.vy = w->vy;
        k->drop.pos.vz = w->vz;
        v->vx = p->vx / 2;
        v->vy = p->vy / 2;
        v->vz = rand() % 50;
        ApplyRotMatrix(v, w);
        k->drop.vel.vx = w->vx;
        k->drop.vel.vy = w->vy;
        k->drop.vel.vz = w->vz;
        k->drop.frame = 15;
    }
    t->frame++;
}


/* A splash: 9 frames of its flipbook, stood up at pos. */
void ifleet_splash_task(void)
{
    IfleetPuff *t = (IfleetPuff *)&D_80162978[D_8015169C];

    ifleet_splash_m.t[0] = t->pos.vx;
    ifleet_splash_m.t[1] = 0;
    ifleet_splash_m.t[2] = t->pos.vz;
    ifleet_splash_m.m[2][0] = t->sx;
    ifleet_splash_m.m[1][1] = t->sy;
    CompMatrix(&ifleet_camera_m, &ifleet_splash_m, SCRATCH);
    SetRotMatrix(SCRATCH);
    SetTransMatrix(SCRATCH);
    ifleet_splash_sprite.data = ifleet_splash_frames[t->frame % 9];
    D_80163C74 = battle_draw_sprite_set(&ifleet_splash_sprite, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= 9)
        t->state = -1;
}


/* 3 splashes a frame for 6 frames, about the scene. */
void ifleet_splashes_task(void)
{
    IfleetTask *t = (IfleetTask *)&D_80162978[D_8015169C];
    IfleetPuff *k;
    int i;

    if (D_80062D98)
        return;
    for (i = 0; i < 3; i++) {
        k = (IfleetPuff *)&D_80162978[battle_task_start(ifleet_splash_task)];
        k->pos.vx = rand() % 6000 - 3000;
        k->pos.vz = rand() % 10000;
        k->sx = rand() % 4096 + 0x1800;
        k->sy = rand() % 4096 + 0x1800;
    }
    if (++t->frame >= 6)
        t->state = -1;
}


#ifdef NON_MATCHING
/* Register allocation: the game keeps 0x10C, 0x41 and the strips' offset in s3, s2, s5; this C in others (3 instructions short). */
/* The screen ripples for 10 frames: three strips of it are copied aside each frame (DR_MOVE) and laid back as quads
 * 8 lines high, each shifted along by a sine, over a quad that dims the screen. */
void ifleet_ripple_task(void)
{
    IfleetTask *t = (IfleetTask *)&D_80162978[D_8015169C];
    int i, j, y0, y1, x, shade;

    if (!t->frame) {
        battle_queue_load_image(&ifleet_clut_rect, ifleet_clut);
        for (i = 0; i < 2; i++) {
            ifleet_strip = (POLY_FT4 *)(ifleet_strips + i * 21 * 2 * sizeof(POLY_FT4));
            for (j = 0; j < 21; j++) {
                y0 = j * 8;
                y1 = j < 20 ? (j + 1) * 8 : 166;
                *(unsigned int *)&ifleet_strip->r0 = 0x2E8080FF;
                ifleet_strip->tag = 0x09000000;
                ifleet_strip->tpage = 0x10C;
                ifleet_strip->u0 = ifleet_strip->u2 = 0;
                ifleet_strip->u1 = ifleet_strip->u3 = 0xFF;
                ifleet_strip->v0 = ifleet_strip->v1 = y0;
                ifleet_strip->v2 = ifleet_strip->v3 = y1;
                ifleet_strip->y0 = ifleet_strip->y1 = y0;
                ifleet_strip->y2 = ifleet_strip->y3 = y1;
                ifleet_strip++;
            }
            for (j = 0; j < 11; j++) {
                y0 = j * 8;
                y1 = (j + 1) * 8;
                *(unsigned int *)&ifleet_strip->r0 = 0x2E8080FF;
                ifleet_strip->tag = 0x09000000;
                ifleet_strip->tpage = 0x10C;
                ifleet_strip->u0 = ifleet_strip->u2 = 0;
                ifleet_strip->u1 = ifleet_strip->u3 = 0x41;
                ifleet_strip->v0 = ifleet_strip->v1 = y0 - 90;
                ifleet_strip->v2 = ifleet_strip->v3 = y1 - 90;
                ifleet_strip->y0 = ifleet_strip->y1 = y0;
                ifleet_strip->y2 = ifleet_strip->y3 = y1;
                ifleet_strip++;
            }
            for (j = 0; j < 10; j++) {
                y0 = j * 8;
                y1 = j < 9 ? (j + 1) * 8 : 78;
                *(unsigned int *)&ifleet_strip->r0 = 0x2E8080FF;
                ifleet_strip->tag = 0x09000000;
                ifleet_strip->tpage = 0x10C;
                ifleet_strip->u0 = ifleet_strip->u2 = 0x41;
                ifleet_strip->u1 = ifleet_strip->u3 = 0x82;
                ifleet_strip->v0 = ifleet_strip->v1 = y0 - 90;
                ifleet_strip->v2 = ifleet_strip->v3 = y1 - 90;
                ifleet_strip->y0 = ifleet_strip->y1 = y0 + 88;
                ifleet_strip->y2 = ifleet_strip->y3 = y1 + 88;
                ifleet_strip++;
            }
            ifleet_moves[i][0].dx = 0x300;
            ifleet_moves[i][0].dy = 0;
            ifleet_moves[i][0].w = 0x100;
            ifleet_moves[i][0].h = 166;
            ifleet_moves[i][1].sx = 0xFF;
            ifleet_moves[i][1].dx = 0x300;
            ifleet_moves[i][1].dy = 166;
            ifleet_moves[i][1].w = 0x41;
            ifleet_moves[i][1].h = 88;
            ifleet_moves[i][2].sx = 0xFF;
            ifleet_moves[i][2].dx = 0x341;
            ifleet_moves[i][2].dy = 166;
            ifleet_moves[i][2].w = 0x41;
            ifleet_moves[i][2].h = 78;
            ifleet_dim_quads[i].tag = 0x09000000;
            *(unsigned int *)&ifleet_dim_quads[i].r0 = 0x2E000000;
            ifleet_dim_quads[i].tpage = 0x12C;
            ifleet_dim_quads[i].u0 = ifleet_dim_quads[i].u1 = ifleet_dim_quads[i].u2 = ifleet_dim_quads[i].u3 = 0xFF;
            ifleet_dim_quads[i].v0 = ifleet_dim_quads[i].v1 = ifleet_dim_quads[i].v2 = ifleet_dim_quads[i].v3 = 0xFF;
            ifleet_dim_quads[i].x0 = ifleet_dim_quads[i].x2 = 0;
            ifleet_dim_quads[i].x1 = ifleet_dim_quads[i].x3 = 320;
            ifleet_dim_quads[i].y0 = ifleet_dim_quads[i].y1 = 0;
            ifleet_dim_quads[i].y2 = ifleet_dim_quads[i].y3 = 166;
        }
    }
    if (t->frame < 5) {
        shade = t->frame * 127 / 5 - 128;
    } else if (t->frame - 5 < 5) {
        shade = (t->frame - 5) * -127 / 5 - 1;
    } else {
        t->state = -1;
        return;
    }
    SetDrawMove(&ifleet_moves[D_800F8368][0]);
    ifleet_moves[D_800F8368][0].sx = 0;
    ifleet_moves[D_800F8368][0].sy = (D_800F8368 ^ 1) * 240;
    AddPrim(&D_801517C0->tail[5], &ifleet_moves[D_800F8368][0]);
    SetDrawMove(&ifleet_moves[D_800F8368][1]);
    ifleet_moves[D_800F8368][1].sy = (D_800F8368 ^ 1) * 240;
    AddPrim(&D_801517C0->tail[5], &ifleet_moves[D_800F8368][1]);
    SetDrawMove(&ifleet_moves[D_800F8368][2]);
    ifleet_moves[D_800F8368][2].sy = (D_800F8368 ^ 1) * 240 + 88;
    AddPrim(&D_801517C0->tail[5], &ifleet_moves[D_800F8368][2]);
    AddPrim(&D_801517C0->tail[5], &ifleet_dim_quads[D_800F8368]);
    if (t->frame) {
        ifleet_strip = (POLY_FT4 *)(ifleet_strips + D_800F8368 * 21 * 2 * sizeof(POLY_FT4));
        for (i = 0; i < 21; i++) {
            y0 = i * 8;
            y1 = i < 20 ? (i + 1) * 8 : 166;
            ifleet_strip->r0 = shade;
            x = (rsin((y0 + t->frame * 8) << 6) + 0x200) >> 10;
            ifleet_strip->x0 = x;
            ifleet_strip->x1 = x + 0xFF;
            x = (rsin((y1 + t->frame * 8) << 6) + 0x200) >> 10;
            ifleet_strip->x2 = x;
            ifleet_strip->x3 = x + 0xFF;
            AddPrim(&D_801517C0->tail[5], ifleet_strip);
            ifleet_strip++;
        }
        for (i = 0; i < 11; i++) {
            ifleet_strip->r0 = shade;
            x = (rsin((t->frame + i) << 9) + 0x200) >> 10;
            ifleet_strip->x0 = x + 0xFF;
            ifleet_strip->x1 = x + 320;
            x = (rsin(((i + 1) * 8 + t->frame * 8) << 6) + 0x200) >> 10;
            ifleet_strip->x2 = x + 0xFF;
            ifleet_strip->x3 = x + 320;
            AddPrim(&D_801517C0->tail[5], ifleet_strip);
            ifleet_strip++;
        }
        for (i = 0; i < 10; i++) {
            y1 = i < 9 ? (i + 1) * 8 + 88 : 166;
            ifleet_strip->r0 = shade;
            x = (rsin((i * 8 + 88 + t->frame * 8) << 6) + 0x200) >> 10;
            ifleet_strip->x0 = x + 0xFF;
            ifleet_strip->x1 = x + 320;
            x = (rsin((y1 + t->frame * 8) << 6) + 0x200) >> 10;
            ifleet_strip->x2 = x + 0xFF;
            ifleet_strip->x3 = x + 320;
            AddPrim(&D_801517C0->tail[5], ifleet_strip);
            ifleet_strip++;
        }
    }
    if (!D_80062D98)
        t->frame++;
}
#else
INCLUDE_ASM("asm/magic/ifleet/nonmatchings/ifleet", ifleet_ripple_task);
#endif

/* Moves the summon: up over 30 frames, holds 100, back and down 15, forward 3, then sweeps in over 20. */
void ifleet_summon_task(void)
{
    IfleetTask *t = (IfleetTask *)&D_80162978[D_8015169C];
    int f;

    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 30) {
        ifleet_summon_place.vy = -(f * 2000) / 30;
    } else if ((f -= 30) < 100) {
    } else if ((f -= 100) < 15) {
        ifleet_summon_place.vx += 0;
        ifleet_summon_place.vy -= 10;
        ifleet_summon_place.vz -= 20;
    } else if ((f -= 15) < 3) {
        ifleet_summon_place.vx += 0;
        ifleet_summon_place.vy += 1000;
        ifleet_summon_place.vz += 2000;
    } else if ((f -= 3) < 20) {
        ifleet_summon_place.vy = 500;
        ifleet_summon_place.vx = 0;
        ifleet_summon_place.vz = f * 1500 - 5000;
    } else {
        t->state = -1;
        return;
    }
    SetRotMatrix(&ifleet_place);
    SetTransMatrix(&ifleet_place);
    RotTrans(&ifleet_summon_place, &ifleet_summon_pad->v, &ifleet_summon_pad->flag);
    D_801518E4[3].node.pos.vx = ifleet_summon_pad->v.vx;
    D_801518E4[3].node.pos.vy = ifleet_summon_pad->v.vy;
    D_801518E4[3].node.pos.vz = ifleet_summon_pad->v.vz;
    t->frame++;
}


/* The sweeping water, flickering for 15 frames as it goes back and down, then forward 3; it turns and lengthens. */
void ifleet_sweep_task(void)
{
    IfleetTask *t = (IfleetTask *)&D_80162978[D_8015169C];
    int shade = (t->frame & 1) ? 0 : 0x800, f = t->frame;

    if (f < 15) {
        shade = (shade - 0x1000) * f / 15 + 0x1000;
        if (!D_80062D98) {
            ifleet_sweep_m.t[0] += 0;
            ifleet_sweep_m.t[1] -= 10;
            ifleet_sweep_m.t[2] -= 20;
        }
    } else if ((f -= 15) < 3) {
        shade = 0;
        if (!D_80062D98) {
            ifleet_sweep_m.t[0] += 0;
            ifleet_sweep_m.t[1] += 1000;
            ifleet_sweep_m.t[2] += 2000;
        }
    } else {
        t->state = -1;
        return;
    }
    RotMatrixYXZ(&ifleet_sweep_turn, &ifleet_sweep_m);
    ScaleMatrix(&ifleet_sweep_m, &ifleet_sweep_scale);
    CompMatrix(&ifleet_camera_m, &ifleet_sweep_m, ifleet_sweep_pad);
    SetRotMatrix(ifleet_sweep_pad);
    SetTransMatrix(ifleet_sweep_pad);
    SetFarColor(0, 0, 0);
    ifleet_sweep_draw.shade = shade;
    D_80163C74 = battle_draw_part(&ifleet_sweep_draw, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->frame++;
    ifleet_sweep_turn.vz += 16 + t->frame * 48 / 18;
    ifleet_sweep_scale.vz = t->frame * 1792 / 15 + 0x100;
}


#ifdef NON_MATCHING
/* The game stores the shade in both branches; GCC here merges the two stores (cross-jumping) and reorders the blocks. */
/* A whirl: fades in over 10 frames and out over 10, turning, its width swelling. */
void ifleet_whirl_task(void)
{
    IfleetWhirl *t = (IfleetWhirl *)&D_80162978[D_8015169C];
    int f = t->frame;

    if (f < 10) {
        ifleet_whirl_draw.shade = -(f << 12) / 10 + 0x1000;
    } else if ((f -= 10) < 10) {
        ifleet_whirl_draw.shade = (f << 12) / 10;
    } else {
        t->state = -1;
        return;
    }
    f = (t->frame << 12) / 20;
    ifleet_whirl_pad->scale.vx = ifleet_whirl_pad->scale.vz = t->size * ((rsin(f / 4) * 0x3000 >> 12) + 0x1000) >> 12;
    ifleet_whirl_pad->scale.vy = t->size;
    RotMatrixYXZ(&t->rot, &ifleet_whirl_pad->m);
    ifleet_whirl_pad->m.t[0] = t->pos.vx;
    ifleet_whirl_pad->m.t[1] = t->pos.vy;
    ifleet_whirl_pad->m.t[2] = t->pos.vz;
    ScaleMatrix(&ifleet_whirl_pad->m, &ifleet_whirl_pad->scale);
    CompMatrix(&ifleet_camera_m, &ifleet_whirl_pad->m, &ifleet_whirl_pad->m);
    SetRotMatrix(&ifleet_whirl_pad->m);
    SetTransMatrix(&ifleet_whirl_pad->m);
    SetFarColor(0, 0, 0);
    D_80163C74 = battle_draw_part(&ifleet_whirl_draw, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->frame++;
    t->rot.vy += 0x80;
}
#else
INCLUDE_ASM("asm/magic/ifleet/nonmatchings/ifleet", ifleet_whirl_task);
#endif

void ifleet_droplet_task(void)
{
    IfleetDroplet *t = (IfleetDroplet *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, t->scale, 0);
    ifleet_droplet_sprite.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&ifleet_droplet_sprite, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= 16) {
        t->state = -1;
        return;
    }
    ApplyMatrixSV(&ifleet_place, &t->vel, ifleet_droplet_pad);
    t->pos.vx -= ifleet_droplet_pad->vx;
    t->pos.vy += ifleet_droplet_pad->vy;
    t->pos.vz -= ifleet_droplet_pad->vz;
    t->vel.vx = t->vel.vx * 15 >> 4;
    t->vel.vy = t->vel.vy * 15 >> 4;
    t->vel.vz = (t->vel.vz * 15 >> 4) + 5;
}


/* The timeline. */
void ifleet_timeline_task(void)
{
    IfleetTask *t = (IfleetTask *)&D_80162978[D_8015169C];
    IfleetKid *k;
    BattleHitRequest *h;
    int f, i;

    CompMatrix(&D_800FA63C.m, &ifleet_place, &ifleet_camera_m);
    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 4) {
        if (!f) {
            battle_ease_start(0x400, 4);
            D_800F5B70 = 0x80;
            D_800F5B71 = 0;
            D_800F5B72 = 0;
        }
    } else if ((f -= 4) < 10) {
        if (!f) {
            battle_task_start(ifleet_morph_task);
            battle_sound(0x22, 0x40, 0x1AC, 0x1AD, 0x1AE);
        }
    } else if ((f -= 10) < 10) {
        if (!f) {
            h = battle_new_hit_request(1);
            h->x4 = ifleet_place.t[0];
            h->x6 = ifleet_place.t[1];
            h->x8 = ifleet_place.t[2];
            h->x10 = ifleet_turn.vy ^ 0x800;
            battle_task_start(ifleet_wave_task);
            battle_task_start(ifleet_ring_task);
            battle_task_start(ifleet_summon_task);
        }
    } else if ((f -= 10) < 20) {
    } else if ((f -= 20) < 50) {
        if (!f)
            battle_sound(0x22, 0x40, 0x1AF, 0x1B0, 0x1B1);
        if (f < 5) {
            k = (IfleetKid *)&D_80162978[battle_task_start(ifleet_whirl_task)];
            k->whirl.pos.vx = 0;
            k->whirl.pos.vy = rand() % 1000 - 3500;
            k->whirl.pos.vz = 0;
            k->whirl.rot.vx = 0;
            k->whirl.rot.vy = rand() & 0xFFF;
            k->whirl.rot.vz = 0;
            k->whirl.size = rand() % 128 + 0x180;
        }
    } else if ((f -= 50) < 21) {
        if (!f)
            battle_sound(0x22, 0x40, 0x1B2, 0x1B3, 0x1B4);
    } else if ((f -= 21) < 29) {
        battle_matrix_relative(&D_800FA63C.m, &D_801518E4[3].bones[5].m, &ifleet_hand_pad->m);
        SetRotMatrix(&ifleet_hand_pad->m);
        SetTransMatrix(&ifleet_hand_pad->m);
        RotTrans(&ifleet_hand, &ifleet_hand_pad->v, &ifleet_hand_pad->flag);
        for (i = 0; i < 2; i++) {
            k = (IfleetKid *)&D_80162978[battle_task_start(ifleet_droplet_task)];
            k->droplet.pos.vx = ifleet_hand_pad->v.vx;
            k->droplet.pos.vy = ifleet_hand_pad->v.vy;
            k->droplet.pos.vz = ifleet_hand_pad->v.vz;
            k->droplet.vel.vx = ifleet_droplet_spread[i].vx + rand() % 10 - 5;
            k->droplet.vel.vy = ifleet_droplet_spread[i].vy + rand() % 10 - 5;
            k->droplet.vel.vz = ifleet_droplet_spread[i].vz + rand() % 10 - 5;
            k->droplet.scale = rand() % 512 + 0x200;
        }
    } else if ((f -= 29) < 18) {
        if (!f)
            battle_task_start(ifleet_sweep_task);
    } else if ((f -= 18) < 20) {
        if (!f) {
            battle_task_start(ifleet_column_task);
            battle_sound(0x22, 0x40, 0x1B5, 0x1B6, 0x1B7);
        }
    } else if ((f -= 20) < 15) {
        if (!f) {
            battle_task_start(ifleet_splashes_task);
            battle_new_hit_request(2);
        }
    } else if ((f -= 15) < 15) {
        if (!f) {
            for (i = 0; i < 10; i++) {
                if ((ifleet_targets >> i) & 1)
                    battle_queue_target_hit(i);
            }
            battle_task_start(ifleet_ripple_task);
        }
    } else {
        battle_ease_start(0, 4);
        D_800F8380 = 0;
        t->state = -1;
    }
    t->frame++;
}


void ifleet_begin(int targets, int attacker)
{
    SVECTOR *mid = (SVECTOR *)0x1F800000;

    battle_queue_tim(ifleet_texture, 0, 0, 0);
    ifleet_place.t[0] = ifleet_place.t[1] = 0;
    ifleet_targets = targets;
    battle_targets_middle(targets, mid);
    if (mid->vz < D_801518E4[attacker].node.pos.vz) {
        ifleet_place.t[2] = mid->vz + 5000;
        ifleet_turn.vy = 0x800;
    } else {
        ifleet_place.t[2] = mid->vz - 5000;
    }
    RotMatrixYXZ(&ifleet_turn, &ifleet_place);
    battle_task_start(ifleet_timeline_task);
    if (rand() & 0x100)
        ifleet_camera_start(ifleet_script_a, &ifleet_place, attacker);
    else
        ifleet_camera_start(ifleet_script_b, &ifleet_place, attacker);
    D_800F8380 |= 8;
}

