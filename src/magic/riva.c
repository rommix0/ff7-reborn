/* MAGIC/RIVA.BIN, Leviathan: two jump tables, 0x801B0040-0x801B3268, then its texture, models, sprites and camera
 * scripts. The summon runs under one of two camera scripts (picked at random), the stage not drawn; sound 0x13 at the
 * start. For 45 frames drops gather on the summon's place while two water shells grow round it (from frame 15) and
 * then break into flying triangles; at frame 60, 300 drops burst out and fall, a pulsing water model goes over the
 * scene (behind everything from its frame 135) and the first hit request goes in; sounds 0xE and 0x11 at 105; at 150
 * a two-part model moves in along z (the second hit request at 208); at 210 a great wave, its 480 vertices morphing
 * through its shapes, rolls in; at 237 every target is hit and splashes rise round them for 20 frames; the summon
 * ends at 272. GCC 2.6.3, ASPSX 2.21, -G0, its divides checked (--expand-div). */

#include "magic.h"

/* battle_scene.c's */
typedef struct {
    unsigned char *data;
    unsigned int rgbc;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

typedef struct {
    unsigned int xy;
    unsigned int uvwh;
    unsigned char r, g, b, code;
    unsigned int tpage_clut;
} BattleSprite;

typedef struct {
    unsigned char *data;
    unsigned int flags;
    unsigned short uv, rgb, tpage, clut;
    void *offsets;
} BattleShards;

extern BattleVec D_80158D00, D_801031E8; /* the camera's eye and the point it looks at */
extern short D_80162084;                 /* the projection's distance */
extern unsigned char D_800F8380;         /* 8: the stage isn't drawn */
extern unsigned char D_800FA6D4;

int rsin(int a);
int rcos(int a);
int SquareRoot0(int a);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int VectorNormalS(VECTOR *v0, SVECTOR *v1);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
VECTOR *ApplyRotMatrix(SVECTOR *v0, VECTOR *v1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
void OuterProduct0(VECTOR *v0, VECTOR *v1, VECTOR *v2);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
POLY_FT4 *battle_draw_sprite(BattleSprite *s, unsigned int *ot, int shift, POLY_FT4 *p);
void *battle_draw_shards(BattleShards *s, unsigned int *ot, int shift, void *packet);
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
BattleHitRequest *battle_new_hit_request(int kind);

/* The camera script's task. */
typedef struct {
    short state, frame;
    short pad4[4];
    short *script;
    MATRIX *m;
    short actor;
} RivaScript;

/* A camera point the script moves (0x2C bytes): the eye (riva_camera_eye) or what it looks at (riva_camera_target). */
typedef struct {
    short op; /* the move under way: 2 at a speed, 3 round the other point, 4 speeding up, 5 eased, 9 not applied */
    short frames; /* left of it */
    int t, dt; /* op 3's distance from the other point, op 5's progress (0x1000 the whole way) */
    short actor, bone; /* -1 none */
    SVECTOR pos;
    SVECTOR a; /* op 3's centre, op 4's speed-up, op 5's start */
    SVECTOR v; /* its speed, or op 5's way */
    short curve; /* op 5's, as riva_ease takes it */
    short pad2A;
} RivaCam;

/* Every other task of the file. The summon's timeline: x1C D_800FA6D4's actor, x1E the attacker. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short pad14[4];
    short x1C, x1E;
} RivaTask;

/* A drop of the burst (0x14 bytes, 300 of them at riva_drops). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
} RivaDrop;

/* A polygon of the shells' model, after its vertices: a triangle (0x10 bytes) and a quad (0x14), their vertices as
 * byte offsets into the vertices. */
typedef struct {
    short v[3];
    short pad6[5];
} RivaTri;

typedef struct {
    short v[4];
    short pad8[6];
} RivaQuad;

/* The scratchpad as the two-part model uses it. */
typedef struct {
    MATRIX m, w;
} RivaPad;

extern unsigned char riva_texture[];       /* the texture */
extern int riva_shells_model;                   /* the shells' model: its vertices' size, */
extern SVECTOR riva_shells_vertices[];             /* its vertices, then its polygons */
extern unsigned char riva_wave_vertices[];       /* the great wave's vertices */
extern SVECTOR *riva_wave_shapes[];            /* by four frames: the shape the great wave morphs to */
extern int riva_splash_frames;                   /* the splashes' frames */
extern SVECTOR *riva_wave_speeds;              /* the great wave's vertices' speeds */
extern RivaDrop *riva_drops;             /* the drops */
extern SVECTOR riva_turn;               /* the summon's turn */
extern unsigned char riva_sections[];       /* what the entry returns */
extern short riva_script0[], riva_script1[]; /* the two camera scripts */
extern MATRIX riva_sprite_m;                /* a sprite's matrix */
extern SVECTOR riva_shell_rot0, riva_shell_rot1;   /* the two shells' turns */
extern BattleDraw riva_shell_draw;            /* the inner shell */
extern BattleShards riva_shell_shards;          /* the shells, broken */
extern BattleSprite riva_gather_sprite;          /* a gathering drop */
extern MATRIX riva_gather_m;                /* its matrix */
extern BattleSprite riva_drop_sprite;          /* a drop of the burst */
extern MATRIX riva_drop_m;                /* its matrix */
extern BattleDraw riva_water_draw;            /* the pulsing water model */
extern MATRIX riva_water_scale;                /* its scale */
extern BattleDraw riva_mover_draw0, riva_mover_draw1; /* the model moving in along z: its two parts */
extern SVECTOR riva_mover_rot0, riva_mover_rot1;   /* and their turns */
extern SVECTOR riva_mover_depth_point;               /* the point its depth is taken at */
extern BattleDraw riva_wave_draw;            /* the great wave */
extern SVECTOR riva_wave_rot;               /* its turn */
extern BattleSpriteSet riva_splash;       /* a splash */
extern SVECTOR riva_drop_turn;               /* the drops' turn, stepped for each */
extern SVECTOR riva_drop_offset;               /* a drop's offset before the turn */
extern RivaCam riva_camera_eye, riva_camera_target;   /* the camera's eye and the point it looks at */
extern RivaCam *riva_camera_point, *riva_camera_other; /* the point a script step moves, and the other */
extern BattleTask *riva_water_task_ptr;           /* the pulsing water model's task */
extern SVECTOR riva_shard_offsets[];             /* the shells' triangles' offsets as they fly */
extern SVECTOR riva_shard_speeds[];             /* and their speeds */
extern int riva_shard_count;                   /* the shells' triangles */
extern RivaTask *riva_mover_task_ptr;             /* the two-part model's task */
extern short riva_targets;                 /* the targets */
extern short riva_attacker, D_801F49B0;     /* the attacker; 3 */
extern BattleModel *riva_attacker_model, *riva_summon_model; /* the attacker's model; the summon's */
extern MATRIX riva_frame;                /* the summon's frame: turned to face the targets */
extern struct {
    int x0, x4;
    int z; /* the targets' middle's z, 5000 past them */
} riva_state;
extern MATRIX riva_camera_m;                /* the camera under the summon's frame */
extern short riva_script_vars[];               /* the camera script's variables: script value -1 is [0] */

void riva_begin(int targets, int attacker);
int riva_ease(int x, int curve);
void riva_drop_draw(RivaDrop *p);
void riva_gather_task(void);

unsigned char *riva_start(int targets, int attacker)
{
    riva_begin(targets, attacker);
    return riva_sections;
}

/* The camera script's next value: a number, or (negative) one of its variables. */
int riva_script_value(short **pc)
{
    int v = *(*pc)++;

    if (v < 0)
        v = riva_script_vars[-v - 1];
    return v;
}

/* Eases x (0-0x1000) along a curve: its high byte how many times through a quarter sine (negative: from the other
 * end), its low byte how much of that to take over x itself. */
#ifdef NON_MATCHING
/* One register: the game takes 0x1000 - x from a0, this C from x's copy in s3 (as catastro_ease; a few forms tried). */
int riva_ease(int x, int curve)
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
INCLUDE_ASM("asm/magic/riva/nonmatchings/riva", riva_ease);
#endif
/* Runs the camera script: each step (a word: the op, 0x40 for the eye) sets up a move of one point, read until both
 * points have frames to go; then moves them a frame and sets the battle camera from them. */
void riva_camera_task(void)
{
    RivaScript *t = (RivaScript *)&D_80162978[D_8015169C];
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
        riva_camera_target.actor = riva_camera_eye.actor = -1;
        riva_camera_eye.frames = 0;
        riva_camera_target.frames = 0;
        t->frame = 1;
    }
    while (!riva_camera_eye.frames || !riva_camera_target.frames) {
        op = *t->script++;
        if (op & 0x40) {
            riva_camera_point = &riva_camera_eye;
            riva_camera_other = &riva_camera_target;
        } else {
            riva_camera_point = &riva_camera_target;
            riva_camera_other = &riva_camera_eye;
        }
        riva_camera_point->op = op & 0xFF3F;
        switch ((short)(op & 0xFF3F)) {
        case 1:
            riva_camera_point->pos.vx = *t->script++;
            riva_camera_point->pos.vy = *t->script++;
            riva_camera_point->pos.vz = *t->script++;
            break;
        case 2:
            riva_camera_point->frames = riva_script_value(&t->script);
            riva_camera_point->v.vx = (*t->script++ - riva_camera_point->pos.vx) / riva_camera_point->frames;
            riva_camera_point->v.vy = (*t->script++ - riva_camera_point->pos.vy) / riva_camera_point->frames;
            riva_camera_point->v.vz = (*t->script++ - riva_camera_point->pos.vz) / riva_camera_point->frames;
            break;
        case 3:
            d->vx = riva_camera_other->pos.vx - riva_camera_point->pos.vx;
            d->vy = riva_camera_other->pos.vy - riva_camera_point->pos.vy;
            d->vz = riva_camera_other->pos.vz - riva_camera_point->pos.vz;
            riva_camera_point->t = SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz);
            riva_camera_point->a = riva_camera_point->pos;
            riva_camera_point->frames = riva_script_value(&t->script);
            d->vx = *t->script++;
            d->vy = *t->script++;
            d->vz = *t->script++;
            riva_camera_point->v.vx = (d->vx - riva_camera_point->pos.vx) / riva_camera_point->frames;
            riva_camera_point->v.vy = (d->vy - riva_camera_point->pos.vy) / riva_camera_point->frames;
            riva_camera_point->v.vz = (d->vz - riva_camera_point->pos.vz) / riva_camera_point->frames;
            if (riva_camera_other->op == 2) {
                p->vx = riva_camera_other->pos.vx + riva_camera_other->v.vx * riva_camera_other->frames;
                p->vy = riva_camera_other->pos.vy + riva_camera_other->v.vy * riva_camera_other->frames;
                p->vz = riva_camera_other->pos.vz + riva_camera_other->v.vz * riva_camera_other->frames;
            } else {
                p->vx = riva_camera_other->pos.vx;
                p->vy = riva_camera_other->pos.vy;
                p->vz = riva_camera_other->pos.vz;
            }
            d->vx -= p->vx;
            d->vy -= p->vy;
            d->vz -= p->vz;
            riva_camera_point->dt = (SquareRoot0(d->vx * d->vx + d->vy * d->vy + d->vz * d->vz) - riva_camera_point->t) /
                               riva_camera_point->frames;
            break;
        case 4:
            riva_camera_point->frames = riva_script_value(&t->script);
            d->vx = *t->script++ - riva_camera_point->pos.vx;
            d->vy = *t->script++ - riva_camera_point->pos.vy;
            d->vz = *t->script++ - riva_camera_point->pos.vz;
            riva_camera_point->a.vx = (d->vx - riva_camera_point->v.vx * riva_camera_point->frames) * 2 /
                                  (riva_camera_point->frames * riva_camera_point->frames);
            riva_camera_point->a.vy = (d->vy - riva_camera_point->v.vy * riva_camera_point->frames) * 2 /
                                  (riva_camera_point->frames * riva_camera_point->frames);
            riva_camera_point->a.vz = (d->vz - riva_camera_point->v.vz * riva_camera_point->frames) * 2 /
                                  (riva_camera_point->frames * riva_camera_point->frames);
            break;
        case 5:
            riva_camera_point->frames = riva_script_value(&t->script);
            riva_camera_point->curve = *t->script++;
            riva_camera_point->t = 0;
            riva_camera_point->a.vx = riva_camera_point->pos.vx;
            riva_camera_point->a.vy = riva_camera_point->pos.vy;
            riva_camera_point->a.vz = riva_camera_point->pos.vz;
            riva_camera_point->dt = 0x1000 / riva_camera_point->frames;
            riva_camera_point->v.vx = *t->script++ - riva_camera_point->pos.vx;
            riva_camera_point->v.vy = *t->script++ - riva_camera_point->pos.vy;
            riva_camera_point->v.vz = *t->script++ - riva_camera_point->pos.vz;
            break;
        case 6:
            if (!(riva_camera_point->actor = *t->script++))
                riva_camera_point->actor = t->actor;
            riva_camera_point->bone = *t->script++;
            break;
        case 7:
            riva_camera_point->actor = -1;
            break;
        case 0:
        case 9:
            riva_camera_point->frames = riva_script_value(&t->script);
            break;
        case 8:
            D_80162084 = *t->script++;
            break;
        default:
            t->state = -1;
            return;
        }
    }
    riva_camera_point = &riva_camera_eye;
    riva_camera_other = &riva_camera_target;
    for (i = 0; i < 2; i++) {
        switch (riva_camera_point->op) {
        case 4:
            riva_camera_point->v.vx += riva_camera_point->a.vx;
            riva_camera_point->v.vy += riva_camera_point->a.vy;
            riva_camera_point->v.vz += riva_camera_point->a.vz;
        case 2:
            riva_camera_point->pos.vx += riva_camera_point->v.vx;
            riva_camera_point->pos.vy += riva_camera_point->v.vy;
            riva_camera_point->pos.vz += riva_camera_point->v.vz;
            break;
        case 3:
            riva_camera_point->a.vx += riva_camera_point->v.vx;
            riva_camera_point->a.vy += riva_camera_point->v.vy;
            riva_camera_point->a.vz += riva_camera_point->v.vz;
            riva_camera_point->t += riva_camera_point->dt;
            v->vx = riva_camera_other->pos.vx - riva_camera_point->a.vx;
            v->vy = riva_camera_other->pos.vy - riva_camera_point->a.vy;
            v->vz = riva_camera_other->pos.vz - riva_camera_point->a.vz;
            VectorNormalS(v, d);
            riva_camera_point->pos.vx = riva_camera_other->pos.vx - (d->vx * riva_camera_point->t >> 12);
            riva_camera_point->pos.vy = riva_camera_other->pos.vy - (d->vy * riva_camera_point->t >> 12);
            riva_camera_point->pos.vz = riva_camera_other->pos.vz - (d->vz * riva_camera_point->t >> 12);
            break;
        case 5:
            s = riva_ease(riva_camera_point->t += riva_camera_point->dt, riva_camera_point->curve);
            riva_camera_point->pos.vx = riva_camera_point->a.vx + (riva_camera_point->v.vx * s >> 12);
            riva_camera_point->pos.vy = riva_camera_point->a.vy + (riva_camera_point->v.vy * s >> 12);
            riva_camera_point->pos.vz = riva_camera_point->a.vz + (riva_camera_point->v.vz * s >> 12);
            break;
        case 0:
        case 1:
            break;
        }
        riva_camera_point->frames--;
        riva_camera_point = &riva_camera_target;
        riva_camera_other = &riva_camera_eye;
    }
place:
    if (t->m) {
        if (riva_camera_eye.op != 9) {
            SetRotMatrix(t->m);
            SetTransMatrix(t->m);
            if (riva_camera_eye.actor == -1) {
                RotTrans(&riva_camera_eye.pos, v, &flag);
                D_80158D00.x = v->vx;
                D_80158D00.y = v->vy;
                D_80158D00.z = v->vz;
            } else {
                ApplyRotMatrix(&riva_camera_eye.pos, v);
                if (riva_camera_eye.bone != -1) {
                    battle_bone_position(riva_camera_eye.actor, riva_camera_eye.bone, d);
                } else {
                    d->vx = D_801518E4[riva_camera_eye.actor].node.pos.vx;
                    d->vy = D_801518E4[riva_camera_eye.actor].node.pos.vy;
                    d->vz = D_801518E4[riva_camera_eye.actor].node.pos.vz;
                }
                D_80158D00.x = v->vx + d->vx;
                D_80158D00.y = v->vy + d->vy;
                D_80158D00.z = v->vz + d->vz;
                SetRotMatrix(t->m);
                SetTransMatrix(t->m);
            }
        }
        if (riva_camera_target.op == 9)
            return;
        if (riva_camera_target.actor == -1) {
            RotTrans(&riva_camera_target.pos, v, &flag);
            D_801031E8.x = v->vx;
            D_801031E8.y = v->vy;
            D_801031E8.z = v->vz;
        } else {
            ApplyRotMatrix(&riva_camera_target.pos, v);
            if (riva_camera_target.bone != -1) {
                battle_bone_position(riva_camera_target.actor, riva_camera_target.bone, d);
            } else {
                d->vx = D_801518E4[riva_camera_target.actor].node.pos.vx;
                d->vy = D_801518E4[riva_camera_target.actor].node.pos.vy;
                d->vz = D_801518E4[riva_camera_target.actor].node.pos.vz;
            }
            D_801031E8.x = v->vx + d->vx;
            D_801031E8.y = v->vy + d->vy;
            D_801031E8.z = v->vz + d->vz;
        }
    } else {
        if (riva_camera_eye.op != 9)
            *(SVECTOR *)&D_80158D00 = riva_camera_eye.pos;
        if (riva_camera_target.op != 9)
            *(SVECTOR *)&D_801031E8 = riva_camera_target.pos;
    }
}

void riva_camera_start(short *script, MATRIX *m, int actor)
{
    RivaScript *t = (RivaScript *)&D_80162978[battle_task_start(riva_camera_task)];

    t->script = script;
    t->m = m;
    t->actor = actor;
}

/* A matrix at pos under the camera, scaled, pushed push units away from the eye; set as the GTE's. */
MATRIX *riva_sprite_matrix(SVECTOR *pos, short scale, int push)
{
    VECTOR n;
    long flag;

    riva_sprite_m.m[0][0] = riva_sprite_m.m[1][1] = riva_sprite_m.m[2][2] = scale;
    SetRotMatrix(&riva_camera_m);
    SetTransMatrix(&riva_camera_m);
    RotTrans(pos, (VECTOR *)riva_sprite_m.t, &flag);
    if (push) {
        VectorNormal((VECTOR *)riva_sprite_m.t, &n);
        riva_sprite_m.t[0] += push * n.vx >> 12;
        riva_sprite_m.t[1] += push * n.vy >> 12;
        riva_sprite_m.t[2] += push * n.vz >> 12;
    }
    SetRotMatrix(&riva_sprite_m);
    SetTransMatrix(&riva_sprite_m);
    return &riva_sprite_m;
}

/* Places m at pos under the camera, pushed push units away from the eye; its rotation is the caller's. */
MATRIX *riva_place(SVECTOR *pos, int push, MATRIX *m)
{
    VECTOR n;
    long flag;

    SetRotMatrix(&riva_camera_m);
    SetTransMatrix(&riva_camera_m);
    RotTrans(pos, (VECTOR *)m->t, &flag);
    if (push) {
        VectorNormal((VECTOR *)m->t, &n);
        m->t[0] += push * n.vx >> 12;
        m->t[1] += push * n.vy >> 12;
        m->t[2] += push * n.vz >> 12;
    }
    return m;
}

/* The shells break: each triangle and quad of their model gets half its middle as its speed, and no offset yet. */
void riva_break_shells(void)
{
    SVECTOR *v = riva_shells_vertices;
    short *p;
    int i, n, count, a, b, c, d;

    p = (short *)((char *)v + riva_shells_model / 8 * 8);
    n = *p;
    p += 2;
    count = 0;
    for (i = 0; i < n; i++) {
        a = p[0] / 8;
        b = p[1] / 8;
        c = p[2] / 8;
        riva_shard_speeds[count].vx = (v[a].vx + v[b].vx + v[c].vx) / 6;
        riva_shard_speeds[count].vy = (v[a].vy + v[b].vy + v[c].vy) / 6;
        riva_shard_speeds[count].vz = (v[a].vz + v[b].vz + v[c].vz) / 6;
        riva_shard_offsets[count].vx = riva_shard_offsets[count].vy = riva_shard_offsets[count].vz = 0;
        p += 8;
        count++;
    }
    n = *p;
    p += 2;
    for (i = 0; i < n; i++) {
        a = p[0] / 8;
        b = p[1] / 8;
        c = p[2] / 8;
        d = p[3] / 8;
        p += 10;
        riva_shard_speeds[count].vx = (v[a].vx + v[b].vx + v[c].vx + v[d].vx) / 8;
        riva_shard_speeds[count].vy = (v[a].vy + v[b].vy + v[c].vy + v[d].vy) / 8;
        riva_shard_speeds[count].vz = (v[a].vz + v[b].vz + v[c].vz + v[d].vz) / 8;
        riva_shard_offsets[count].vx = riva_shard_offsets[count].vy = riva_shard_offsets[count].vz = 0;
        count++;
    }
    riva_shard_count = count;
}

/* The two water shells round the summon: growing and turning for 45 frames as they fade in, then broken into their
 * triangles flying apart and fading out to frame 65. */
void riva_shells_task(void)
{
    RivaTask *t = (RivaTask *)&D_80162978[D_8015169C];
    MATRIX m;
    VECTOR scale;
    short shade;
    int i;

    if (t->frame < 45) {
        shade = t->frame * 240 / 45;
        if (shade < 0)
            shade = 0;
        else if (shade >= 256)
            shade = 255;
        riva_shell_draw.shade = shade;
        RotMatrixYXZ(&riva_shell_rot0, &m);
        scale.vx = scale.vy = scale.vz = t->frame * 102 + 0x600;
        ScaleMatrix(&m, &scale);
        m.t[0] = t->pos.vx;
        m.t[1] = t->pos.vy;
        m.t[2] = t->pos.vz;
        CompMatrix(&riva_camera_m, &m, &m);
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        D_80163C74 = battle_draw_part(&riva_shell_draw, D_801517C0->ot, 12, D_80163C74);
        RotMatrixYXZ(&riva_shell_rot1, &m);
        scale.vx = scale.vy = scale.vz = t->frame * 136 + 0x800;
        ScaleMatrix(&m, &scale);
        CompMatrix(&riva_camera_m, &m, &m);
        SetRotMatrix(&m);
        D_80163C74 = battle_draw_part(&riva_shell_draw, D_801517C0->ot, 12, D_80163C74);
    } else {
        if (!D_80062D98) {
            for (i = 0; i < riva_shard_count; i++) {
                riva_shard_offsets[i].vx += riva_shard_speeds[i].vx;
                riva_shard_offsets[i].vy += riva_shard_speeds[i].vy;
                riva_shard_offsets[i].vz += riva_shard_speeds[i].vz;
            }
        }
        riva_shell_shards.rgb = 255 - (t->frame - 45) * 255 / 19;
        RotMatrixYXZ(&riva_shell_rot0, &m);
        scale.vx = scale.vy = scale.vz = 0x1800;
        ScaleMatrix(&m, &scale);
        m.t[0] = t->pos.vx;
        m.t[1] = t->pos.vy;
        m.t[2] = t->pos.vz;
        CompMatrix(&riva_camera_m, &m, &m);
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        D_80163C74 = battle_draw_shards(&riva_shell_shards, D_801517C0->ot, 12, D_80163C74);
        RotMatrixYXZ(&riva_shell_rot1, &m);
        scale.vx = scale.vy = scale.vz = 0x2000;
        ScaleMatrix(&m, &scale);
        CompMatrix(&riva_camera_m, &m, &m);
        SetRotMatrix(&m);
        D_80163C74 = battle_draw_shards(&riva_shell_shards, D_801517C0->ot, 12, D_80163C74);
    }
    if (D_80062D98)
        return;
    if (++t->frame < 65) {
        riva_shell_rot0.vx += 16;
        riva_shell_rot0.vy += 32;
        riva_shell_rot0.vz += 64;
        riva_shell_rot1.vx -= 16;
        riva_shell_rot1.vy -= 32;
        riva_shell_rot1.vz -= 64;
    }
    if (t->frame == 45)
        riva_break_shells();
    if (t->frame >= 65)
        t->state = -1;
}

#define ABS(x) ((x) < 0 ? -(x) : (x))

/* A gathering drop: flying in for 15 frames, swaying across its way, brightening. */
#ifdef NON_MATCHING
/* The colour's stores: the game keeps the three bytes' addresses in registers from before the frame test (a few
 * forms of the test and the stores tried). */
void riva_gather_task(void)
{
    RivaTask *t = (RivaTask *)&D_80162978[D_8015169C];
    SVECTOR p;
    VECTOR v, up, n;

    if (!D_80062D98) {
        if (++t->frame >= 15) {
            t->state = -1;
            return;
        }
        t->pos.vx += t->vel.vx;
        t->pos.vy += t->vel.vy;
        t->pos.vz += t->vel.vz;
    }
    v.vx = t->vel.vx;
    v.vy = t->vel.vy;
    v.vz = t->vel.vz;
    up.vx = 0;
    up.vy = 0;
    up.vz = 0x1000;
    OuterProduct0(&v, &up, &n);
    while ((ABS(n.vx) > 0x4000) | (ABS(n.vy) > 0x4000) | (ABS(n.vz) > 0x4000)) {
        n.vx /= 2;
        n.vy /= 2;
        n.vz /= 2;
    }
    VectorNormal(&n, &n);
    p.vx = t->pos.vx + (rsin(t->frame * 136) * n.vx >> 14);
    p.vy = t->pos.vy + (rsin(t->frame * 136) * n.vy >> 14);
    p.vz = t->pos.vz + (rsin(t->frame * 136) * n.vz >> 14);
    if (t->frame < 7)
        riva_gather_sprite.r = riva_gather_sprite.g = riva_gather_sprite.b = t->frame * 18;
    else
        riva_gather_sprite.r = riva_gather_sprite.g = riva_gather_sprite.b = 0x80;
    riva_gather_m.m[0][0] = rsin(t->frame * 500 & 0xFFC) / 16 + 0x800;
    riva_gather_m.m[1][1] = rcos(t->frame * 500 & 0xFFC) / 16 + 0x800;
    riva_place(&p, 0, &riva_gather_m);
    SetRotMatrix(&riva_gather_m);
    SetTransMatrix(&riva_gather_m);
    D_80163C74 = battle_draw_sprite(&riva_gather_sprite, D_801517C0->ot, 12, D_80163C74);
}
#else
INCLUDE_ASM("asm/magic/riva/nonmatchings/riva", riva_gather_task);
#endif

/* A drop of the burst: falling, slowed, wobbling; it ends at the ground. */
void riva_drop_draw(RivaDrop *p)
{
    if (!D_80062D98) {
        p->pos.vx += p->vel.vx;
        p->pos.vy += p->vel.vy;
        p->pos.vz += p->vel.vz;
        if (p->pos.vy >= 0) {
            p->state = -1;
            return;
        }
    }
    p->vel.vy += 12;
    p->vel.vx -= p->vel.vx >> 3;
    p->vel.vz -= p->vel.vz >> 3;
    riva_drop_m.m[0][0] = rsin(p->frame * 500 & 0xFFC) / 16 + 0x600;
    riva_drop_m.m[1][1] = rcos(p->frame * 500 & 0xFFC) / 16 + 0x600;
    riva_place(&p->pos, 0, &riva_drop_m);
    SetRotMatrix(&riva_drop_m);
    SetTransMatrix(&riva_drop_m);
    D_80163C74 = battle_draw_sprite(&riva_drop_sprite, D_801517C0->ot, 12, D_80163C74);
}

/* Runs the drops; ends once they're all down. */
void riva_drops_task(void)
{
    RivaTask *t = (RivaTask *)&D_80162978[D_8015169C];
    int i, n;

    n = 0;
    for (i = 0; i < 300; i++) {
        if (riva_drops[i].state != -1) {
            riva_drop_draw(&riva_drops[i]);
            n++;
        }
    }
    if (!n)
        t->state = -1;
}

/* The water model over the scene under the summon's frame, pulsing; from frame 135 drawn behind everything, ending
 * at 182. */
void riva_water_task(void)
{
    RivaTask *t = (RivaTask *)&D_80162978[D_8015169C];
    MATRIX m;

    riva_water_scale.m[0][0] = riva_water_scale.m[1][1] = riva_water_scale.m[2][2] = (rsin(t->frame * 64 & 0xFC0) >> 5) + 0x1000;
    CompMatrix(&riva_camera_m, &riva_water_scale, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    if (t->frame - 135 < 0) {
        riva_water_draw.flags = 0;
        riva_water_draw.shade = 0x80;
        D_80163C74 = battle_draw_part(&riva_water_draw, D_801517C0->ot, 12, D_80163C74);
    } else {
        if (t->frame - 182 < 0) {
            riva_water_draw.flags = 0;
            riva_water_draw.shade = 0x80;
        } else {
            t->state = -1;
            goto end;
        }
        D_80163C74 = battle_draw_part(&riva_water_draw, &D_801517C0->ot[4095], 0, D_80163C74);
    }
    if (!D_80062D98)
        t->frame++;
end:;
}

/* A model of two parts moving in along z over 45 frames, the first turning, the second sinking; both sorted at the
 * depth of one point. */
void riva_mover_task(void)
{
    RivaTask *t = (RivaTask *)&D_80162978[D_8015169C];
    RivaPad *pad = (RivaPad *)0x1F800000;
    long sxy, z;

    SetRotMatrix(&riva_camera_m);
    SetTransMatrix(&riva_camera_m);
    RotMatrixYXZ(&riva_mover_rot0, &pad->m);
    pad->m.t[0] = t->pos.vx;
    pad->m.t[1] = 0x1000 - t->frame * 93;
    pad->m.t[2] = t->pos.vz;
    CompMatrix(&riva_camera_m, &pad->m, &pad->w);
    SetRotMatrix(&pad->w);
    SetTransMatrix(&pad->w);
    z = RotTransPers(&riva_mover_depth_point, &sxy, &sxy, &sxy) >> 2;
    D_80163C74 = battle_draw_part(&riva_mover_draw0, &D_801517C0->ot[z + 1], 0, D_80163C74);
    RotMatrixYXZ(&riva_mover_rot1, &pad->m);
    pad->m.t[1] -= t->frame * 100 / 45;
    CompMatrix(&riva_camera_m, &pad->m, &pad->w);
    SetRotMatrix(&pad->w);
    SetTransMatrix(&pad->w);
    D_80163C74 = battle_draw_part(&riva_mover_draw1, &D_801517C0->ot[z], 0, D_80163C74);
    if (D_80062D98)
        return;
    riva_mover_rot0.vx -= 0x40;
    t->pos.vz += t->vel.vz;
    if (++t->frame >= 45)
        t->state = -1;
}

/* speed[i] = (to[i] - from[i]) / frames, for count vertices. */
void riva_morph_speeds(SVECTOR *from, SVECTOR *to, SVECTOR *speed, int frames, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        speed->vx = (to->vx - from->vx) / frames;
        speed->vy = (to->vy - from->vy) / frames;
        speed->vz = (to->vz - from->vz) / frames;
        from++;
        to++;
        speed++;
    }
}

/* v[i] += speed[i], for count vertices. */
void riva_morph_step(SVECTOR *v, SVECTOR *speed, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        v->vx += speed->vx;
        v->vy += speed->vy;
        v->vz += speed->vz;
        v++;
        speed++;
    }
}

/* The great wave rolling in along z: its 480 vertices morph to the next of its shapes every 4 frames to frame 27;
 * from 47 it fades out, ending at 62. */
void riva_wave_task(void)
{
    RivaTask *t = (RivaTask *)&D_80162978[D_8015169C];
    MATRIX m, w;

    if (!D_80062D98 && t->frame < 27) {
        if (!(t->frame % 4))
            riva_morph_speeds((SVECTOR *)riva_wave_vertices, riva_wave_shapes[t->frame / 4], riva_wave_speeds, 4, 480);
        riva_morph_step((SVECTOR *)riva_wave_vertices, riva_wave_speeds, 480);
    }
    RotMatrixYXZ(&riva_wave_rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&riva_camera_m, &m, &w);
    if (t->frame >= 47) {
        SetFarColor(0, 0, 0);
        riva_wave_draw.flags = 200;
        riva_wave_draw.shade = ((t->frame - 47) << 12) / 15;
    } else {
        riva_wave_draw.flags = 0xC0;
        riva_wave_draw.shade = 0;
    }
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    D_80163C74 = battle_draw_part(&riva_wave_draw, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->pos.vz += t->vel.vz;
    if (++t->frame >= 62)
        t->state = -1;
}

/* A splash rising round a target: its flipbook once through. */
void riva_splash_task(void)
{
    RivaTask *t = (RivaTask *)&D_80162978[D_8015169C];

    riva_splash.frame = t->frame;
    battle_place_scaled(&t->pos, 0x2000, -500);
    D_80163C74 = battle_draw_sprite_set(&riva_splash, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame >= riva_splash_frames)
        t->state = -1;
}

/* The summon's timeline (the frames of each step: 60, 15, 20, 10, 30, 15, 30, 15, 27, 35). */
void riva_main_task(void)
{
    RivaTask *t = (RivaTask *)&D_80162978[D_8015169C];
    RivaTask *n;
    BattleHitRequest *h;
    MATRIX m;
    SVECTOR d;
    int k, i, a, r;

    CompMatrix(&D_800FA63C.m, &riva_frame, &riva_camera_m);
    if (D_80062D98)
        return;
    k = t->frame;
    if (k < 60) {
        if (!k)
            battle_sound(0x2A, 0x40, 0x13);
        if (t->frame == 15) {
            n = (RivaTask *)&D_80162978[battle_task_start(riva_shells_task)];
            n->pos = t->pos;
        }
        if (t->frame < 45) {
            for (i = 0; i < 2; i++) {
                n = (RivaTask *)&D_80162978[battle_task_start(riva_gather_task)];
                riva_drop_turn.vx += 0x456;
                riva_drop_turn.vy += 0x567;
                riva_drop_turn.vz += 0x678;
                RotMatrixYXZ(&riva_drop_turn, &m);
                riva_drop_offset.vx = ((k * 0x1800 / 45 + 0x600) * 1000 >> 12) + 3000;
                ApplyMatrixSV(&m, &riva_drop_offset, &d);
                n->pos.vx = t->pos.vx + d.vx;
                n->pos.vy = t->pos.vy + d.vy;
                n->pos.vz = t->pos.vz + d.vz;
                n->vel.vx = -d.vx / 15;
                n->vel.vy = -d.vy / 15;
                n->vel.vz = -d.vz / 15;
            }
        }
    } else if ((k -= 60) < 15) {
        if (!k) {
            for (i = 0; i < 300; i++) {
                riva_drops[i].state = 0;
                riva_drop_turn.vx += 0x456;
                riva_drop_turn.vy += 0x567;
                riva_drop_turn.vz += 0x678;
                RotMatrixYXZ(&riva_drop_turn, &m);
                riva_drop_offset.vx = 1500;
                ApplyMatrixSV(&m, &riva_drop_offset, &d);
                riva_drops[i].pos.vx = t->pos.vx + d.vx;
                riva_drops[i].pos.vy = t->pos.vy + d.vy;
                riva_drops[i].pos.vz = t->pos.vz + d.vz;
                riva_drops[i].vel.vx = d.vx >> 2;
                riva_drops[i].vel.vy = d.vy >> 2;
                riva_drops[i].vel.vz = d.vz >> 2;
            }
            battle_task_start(riva_drops_task);
            riva_water_task_ptr = &D_80162978[battle_task_start(riva_water_task)];
            h = battle_new_hit_request(1);
            h->x4 = 0;
            h->x6 = 0;
            h->x8 = riva_state.z;
            h->x10 = riva_turn.vy + 0x800;
        }
    } else if ((k -= 15) < 20) {
    } else if ((k -= 20) < 10) {
    } else if ((k -= 10) < 30) {
        if (!k) {
            battle_sound(0x28, 0x40, 0xE);
            battle_sound(0x29, 0x40, 0x11);
        }
    } else if ((k -= 30) < 15) {
    } else if ((k -= 15) < 30) {
        if (!k) {
            n = (RivaTask *)&D_80162978[battle_task_start(riva_mover_task)];
            n->pos.vz = -5000;
            n->pos.vx = 0;
            n->pos.vy = 0;
            n->vel.vx = 0;
            n->vel.vz = 80;
            n->x1C = t->x1C;
            n->x1E = t->x1E;
            riva_mover_task_ptr = n;
        }
    } else if ((k -= 30) < 15) {
        if (k == 13)
            battle_new_hit_request(2);
    } else if ((k -= 15) < 27) {
        if (!k) {
            n = (RivaTask *)&D_80162978[battle_task_start(riva_wave_task)];
            n->pos.vy = -200;
            n->pos.vz = -15000;
            n->pos.vx = 0;
            n->vel.vx = 0;
            n->vel.vy = 0;
            n->vel.vz = 500;
        }
    } else if ((k -= 27) < 35) {
        if (!k)
            for (i = 0; i < 10; i++)
                if (riva_targets >> i & 1)
                    battle_queue_target_hit(i);
        if (k < 20) {
            for (i = 0; i < 10; i++) {
                if (riva_targets >> i & 1) {
                    n = (RivaTask *)&D_80162978[battle_task_start(riva_splash_task)];
                    battle_bone_position(i, D_801518E4[i].bone[0], &n->pos);
                    r = (rand() & 0x3FF) + 0x600;
                    a = (riva_attacker_model->node.rot.vy + r) & 0xFFF;
                    n->pos.vx += rsin(a) * D_801518E4[i].size >> 12;
                    n->pos.vy = -800;
                    n->pos.vz -= rcos(a) * D_801518E4[i].size >> 12;
                }
            }
        }
    } else {
        D_800F8380 = 0;
        t->state = -1;
    }
    t->frame++;
}

void riva_begin(int targets, int attacker)
{
    RivaTask *n;
    SVECTOR mid;

    battle_queue_tim(riva_texture, 0, 0, 0);
    riva_state.x0 = 0;
    riva_state.x4 = 0;
    riva_targets = targets;
    battle_targets_middle(riva_targets, &mid);
    if (mid.vz > D_801518E4[attacker].node.pos.vz) {
        riva_state.z = mid.vz - 5000;
    } else {
        riva_turn.vy = 0x800;
        riva_state.z = mid.vz + 5000;
    }
    RotMatrixYXZ(&riva_turn, &riva_frame);
    riva_targets = targets;
    riva_attacker_model = &D_801518E4[riva_attacker = attacker];
    D_801F49B0 = 3;
    riva_summon_model = &D_801518E4[3];
    n = (RivaTask *)&D_80162978[battle_task_start(riva_main_task)];
    n->pos.vx = 0;
    n->pos.vy = -2000;
    n->pos.vz = 0;
    n->x1E = attacker;
    n->x1C = D_800FA6D4;
    if (rand() & 0x100)
        riva_camera_start(riva_script0, &riva_frame, attacker);
    else
        riva_camera_start(riva_script1, &riva_frame, attacker);
    D_800F8380 |= 8;
}
