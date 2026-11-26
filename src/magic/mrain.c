/* MAGIC/MRAIN.BIN: 0x801B0000-0x801B2928, then its texture, models, sprites and draw records, the dust pools and the
 * packet buffers. A rain of comets: a ring rises round the attacker (sound 0x21B), sparks fly up from it (0x29), a
 * flash (0x188); then for up to 8 hits a burning rock falls from the attacker onto a random spot near each target, a
 * few frames apart, shedding sparks; where it lands two shock rings and a burst (0xFA), and dust; a hit is queued every
 * 3rd frame from 50. The fog goes dark red meanwhile. The rising ring's texture strip is laid out once over its
 * model's quads by their angle round the up axis. The plane helpers and one dust task are left from shared code.
 * GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* Runs calls on a stack at the top of the scratchpad, as the game does for its heavier per-frame work. */
#ifdef NATIVE
#define SetSpadStack(addr)
#define ResetSpadStack()
#else
#define SetSpadStack(addr)                                                                                             \
    __asm__ volatile("move $8, %0\nsw $29, 0($8)\naddiu $8, $8, -4\nmove $29, $8" : : "r"(addr) : "$8", "memory")
#define ResetSpadStack() __asm__ volatile("addiu $sp, $sp, 4\nlw $sp, 0($sp)" : : : "memory")
#endif

/* A sprite as battle_draw_sprite draws it (battle_scene.c's BattleSprite, its texture corner and size as bytes). */
typedef struct {
    unsigned int xy;
    unsigned char u, v, w, h;
    unsigned int rgbc;
    unsigned int tpage_clut;
} BattleSprite;

/* A flipbook as battle_draw_sprite_set draws it (battle_scene.c's BattleSpriteSet). */
typedef struct {
    unsigned char *data;
    unsigned int rgbc;
    unsigned short frame, clut;
} BattleSpriteSet;

/* The main task: the hits queued so far. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short pad0C[8];
    short hit;
} MrainMain;

/* A hit's spot: its comet falls after wait counts up to delay; its rings and dust are sized by size. */
typedef struct {
    short state, frame;
    SVECTOR pos; /* pad: the delay */
    short hit, actor;
    short pad10[4];
    short size;
    short pad1A;
    short wait;
} MrainSpot;

/* A comet (size its scale) or a spark off it: flies by vel. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short pad14[4];
    short size;
} MrainComet;

/* A ring, burst or flash: turned rx (by spin a frame), scaled scale (by grow); the rising ring's x/z and y scales. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short rx, spin;
    short sx, dsx;
    short sy, dsy;
    short scale, grow;
} MrainRing;

/* A spark thrown up off the rising ring: rises by rise, slowing. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short pad0C[6];
    short scale, rise;
} MrainSpark;

/* A spot's dust: its pool is the hit's. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short pad0C[6];
    short size;
    short pad1A;
    short hit;
} MrainDust;

/* What the main task and a spot start. */
typedef union {
    MrainRing ring;
    MrainSpark spark;
    MrainSpot spot;
    MrainDust dust;
} MrainChild;

/* A puff of dust (a pool's entry). */
typedef struct {
    short on, frame;
    SVECTOR pos;
    short pad0C[5];
    short scale;
} MrainPuff;

/* A textured quad of a model's list: its corners' offsets into the vertices, then its texture corners. */
typedef struct {
    unsigned short corner[4];
    unsigned char u0, v0;
    unsigned short clut;
    unsigned char u1, v1, u2, v2, u3, v3;
    unsigned short tpage;
} MrainQuad;

/* A model's quad list: the count, then the quads. */
typedef struct {
    int count;
    MrainQuad quad[1];
} MrainQuads;

/* A quad's angle round the up axis, when laying out the ring's texture; swapped as a word. */
typedef union {
    int word;
    struct {
        short angle;
        unsigned char quad, pad;
    } e;
} MrainOrder;

/* What laying out the ring's texture keeps in the scratchpad. */
typedef struct {
    unsigned int *model;
    int pad4[2];
    int done;
    unsigned int tpage; /* the list's page, in the high half */
    int pad14[34];
    VECTOR up;
    VECTOR mid; /* a quad's middle, flattened and normalised */
    VECTOR axis;
} MrainLayout;

/* The comet's work space in the scratchpad. */
typedef struct {
    MATRIX look; /* turned along its flight, at its place */
    MATRIX world;
    MATRIX spin;
    SVECTOR spark;
    VECTOR at;
} MrainScratch;

#define SCRATCH ((MrainScratch *)0x1F800000)
#define LAYOUT ((MrainLayout *)0x1F800000)
#define DRAW ((BattleDraw *)0x1F800000)

int rsin(int a);
int rcos(int a);
int ratan2(int y, int x);
int SquareRoot12(int a);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
void SetTile1(void *p);
void AddPrim(void *ot, void *p);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
VECTOR *ApplyRotMatrix(SVECTOR *v0, VECTOR *v1);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
int battle_pan_of(SVECTOR *v);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite(BattleSprite *s, unsigned int *ot, int shift, POLY_FT4 *p);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
BattleHitRequest *battle_new_hit_request(int kind);

extern struct {
    unsigned char r, g, b;
} D_800F5B70; /* the fog's colour */
extern struct {
    short v;
} D_800F5B74; /* and how far it fogs */
extern unsigned char D_801517F0[]; /* by hit: the actor, 0xFF none */

extern unsigned char mrain_tim[]; /* the texture (a TIM) */
extern int mrain_puff_frames; /* the dust's frame count, in its sprite file */
extern unsigned int mrain_rise_model[]; /* the rising ring's model */
extern unsigned char mrain_ring1_model[], mrain_ring2_model[]; /* the shock rings */
extern unsigned char mrain_burst_model[]; /* the burst */
extern unsigned char mrain_flash_model[]; /* the flash */
extern unsigned char mrain_sections[]; /* the models' sections, handed back to BATTLE.X */
extern BattleDraw mrain_rock_draw; /* the comet's rock */
extern BattleDraw mrain_flame_draw; /* its flames; the uv flips each frame */
extern SVECTOR mrain_spin; /* the rock's turn */
extern VECTOR mrain_comet_size; /* the comet's size */
extern MATRIX mrain_shadow_matrix; /* places its shadow */
extern BattleDraw mrain_shadow_draw; /* the shadow */
extern BattleSpriteSet mrain_puff; /* a puff of dust (unused) */
extern BattleSpriteSet mrain_dust; /* a spot's dust */
extern BattleSprite mrain_spark; /* a spark */
extern unsigned char mrain_packets0[0xC000], mrain_packets1[0xC000]; /* the packets of the two frames */
extern void *mrain_packet; /* the next free packet */
extern int *mrain_flip; /* the flip task's record: ended by a word store */
extern int mrain_targets; /* the targets */
extern int mrain_attacker; /* the attacker */
extern SVECTOR mrain_attacker_pos; /* the attacker's bone 0; pad its size */
extern MrainPuff mrain_dust_pools[8][64]; /* the dust, a pool by hit */
extern MrainOrder mrain_order[]; /* the ring's quads by angle */

void mrain_axis_matrix(int angle, MATRIX *m, VECTOR *axis);
void mrain_begin(int targets, int attacker);

/* Picks the frame's packet buffer; ends when it's the last task running. */
void mrain_flip_task(void)
{
    mrain_packet = !D_800F8368 ? mrain_packets0 : mrain_packets1;
    if (D_80162080 < 2)
        *mrain_flip = -1;
}

void *mrain_start(int targets, int attacker)
{
    mrain_begin(targets, attacker);
    return mrain_sections;
}

/* The turn from a to b: their cross product, normalised into axis, and the angle between them. */
int mrain_turn_between(VECTOR *a, VECTOR *b, VECTOR *axis)
{
    VECTOR unused; /* the game's frame has room for one */
    int dot = (a->vx * b->vx + a->vy * b->vy + a->vz * b->vz) >> 12;
    int angle;

    OuterProduct12(a, b, axis);
    angle = ratan2(SquareRoot12((axis->vx * axis->vx + axis->vy * axis->vy + axis->vz * axis->vz) >> 12), dot);
    VectorNormal(axis, axis);
    return angle;
}

/* The matrix turning by angle round axis; nothing here calls it. */
#ifdef NON_MATCHING
/* Register allocation only: x and the constant 0x1000 swap t4 and t5 (brizag2_axis_matrix's twin). */
void mrain_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
{
    int s = rsin(angle);
    int c = rcos(angle);
    int x = axis->vx;
    int y = axis->vy;
    int z = axis->vz;
    int xx = x * x >> 12;
    int yy = y * y >> 12;
    int zz = z * z >> 12;
    m->m[0][0] = xx + ((0x1000 - xx) * c >> 12);
    m->m[0][1] = ((x * y >> 12) * (0x1000 - c) >> 12) - (z * s >> 12);
    m->m[0][2] = ((x * z >> 12) * (0x1000 - c) >> 12) + (y * s >> 12);
    m->m[1][0] = ((x * y >> 12) * (0x1000 - c) >> 12) + (z * s >> 12);
    m->m[1][1] = yy + ((0x1000 - yy) * c >> 12);
    m->m[1][2] = ((y * z >> 12) * (0x1000 - c) >> 12) - (x * s >> 12);
    m->m[2][0] = ((x * z >> 12) * (0x1000 - c) >> 12) - (y * s >> 12);
    m->m[2][1] = ((y * z >> 12) * (0x1000 - c) >> 12) + (x * s >> 12);
    m->m[2][2] = zz + ((0x1000 - zz) * c >> 12);
}
#else
INCLUDE_ASM("asm/magic/mrain/nonmatchings/mrain", mrain_axis_matrix);
#endif

/* Moves p onto the plane through o with normal n; nothing here calls it. */
void mrain_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
{
    VECTOR d;
    int dot;

    d.vx = p->vx - o->vx;
    d.vy = p->vy - o->vy;
    d.vz = p->vz - o->vz;
    dot = (n->vx * d.vx + n->vy * d.vy + n->vz * d.vz) >> 12;
    p->vx -= dot * n->vx >> 12;
    p->vy -= dot * n->vy >> 12;
    p->vz -= dot * n->vz >> 12;
}

/* How far below a, along up, the plane through b with normal n is; nothing here calls it. */
short mrain_plane_drop(SVECTOR *a, SVECTOR *b, VECTOR *n)
{
    VECTOR up;
    int da, db;

    up.vx = 0;
    up.vy = -0x1000;
    up.vz = 0;
    da = a->vx * n->vx + a->vy * n->vy + a->vz * n->vz;
    db = b->vx * n->vx + b->vy * n->vy + b->vz * n->vz;
    return (db - da) / ((up.vx * n->vx + up.vy * n->vy + up.vz * n->vz) >> 12);
}

/* Lays the texture strip over the quads by their angle round up: each gets an even share of the 256 texels across,
 * the last ones a texel less where 256 doesn't divide. */
MrainQuad *mrain_lay_strip(MrainLayout *w, unsigned char *verts, MrainQuads *list);

#ifdef NON_MATCHING
/* The game sums the corners' y too and drops it (a dead sum no C form here kept), and its loops step other pointers. */
MrainQuad *mrain_lay_strip(MrainLayout *w, unsigned char *verts, MrainQuads *list)
{
    MrainQuad *quads, *q;
    SVECTOR *v;
    int n, i, j, x, y, z, angle, rest, u, next, swap;

    w->up.vx = 0;
    w->up.vy = 0;
    w->up.vz = -0x1000;
    n = list->count;
    quads = list->quad;
    for (i = 0; i < n; i++) {
        q = &quads[i];
        v = (SVECTOR *)(verts + q->corner[0]);
        x = v->vx;
        y = v->vy;
        z = v->vz;
        v = (SVECTOR *)(verts + q->corner[1]);
        x += v->vx;
        y += v->vy;
        z += v->vz;
        v = (SVECTOR *)(verts + q->corner[2]);
        x += v->vx;
        y += v->vy;
        z += v->vz;
        v = (SVECTOR *)(verts + q->corner[3]);
        x += v->vx;
        y += v->vy;
        z += v->vz;
        q->u0 = q->u1 = q->u2 = q->u3 = 0;
        w->mid.vx = x / 4;
        w->mid.vy = 0;
        w->mid.vz = z / 4;
        VectorNormal(&w->mid, &w->mid);
        angle = mrain_turn_between(&w->up, &w->mid, &w->axis);
        if (w->axis.vy > 0)
            angle = 0x1000 - angle;
        mrain_order[i].e.angle = angle;
        mrain_order[i].e.quad = i;
        mrain_order[i].e.pad = 0;
    }
    for (i = 0; i < n - 1; i++) {
        for (j = i + 1; j < n; j++) {
            if (mrain_order[i].e.angle > mrain_order[j].e.angle) {
                swap = mrain_order[i].word;
                mrain_order[i].word = mrain_order[j].word;
                mrain_order[j].word = swap;
            }
        }
    }
    u = 0xFF;
    rest = 256 % n;
    quads = list->quad;
    for (i = 0; i < n; i++) {
        q = &quads[mrain_order[i].e.quad];
        if (i < n - rest)
            next = u - 256 / n;
        else {
            next = u - 256 / n - 1;
            if (next < 0)
                next = 0;
        }
        q->u0 = q->u1 = u;
        u = next;
        q->u2 = q->u3 = u;
        q->v0 = q->v2 = 0xFF;
        q->v1 = q->v3 = 0x80;
    }
    return quads;
}
#else
INCLUDE_ASM("asm/magic/mrain/nonmatchings/mrain", mrain_lay_strip);
#endif

/* Lays out the texture of w's model on the scratchpad's stack. */
int mrain_layout(MrainLayout *w)
{
    unsigned int *model = w->model;
    unsigned char *verts = (unsigned char *)(model + 1);
    unsigned int *list = (unsigned int *)(verts + *model);

    w->tpage = *list & 0xFFFF0000;
    SetSpadStack(0x1F8003FC);
    mrain_lay_strip(w, verts, (MrainQuads *)(list + 1));
    ResetSpadStack();
    return w->done;
}

/* A spark off the comet: a dot for 5 frames, flying its first 3. */
void mrain_spark_task(void)
{
    TILE_1 *p = (TILE_1 *)mrain_packet;
    MrainComet *t = (MrainComet *)&D_80162978[D_8015169C];
    long depth, flag, z;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    z = RotTransPers(&t->pos, (long *)&p->x0, &depth, &flag);
    if (!(flag & 0x60000)) {
        SetTile1(p);
        p->r0 = 0xFF;
        p->g0 = rand();
        p->b0 = 0;
        AddPrim(&D_801517C0->ot[z >> 2], p);
        mrain_packet = p + 1;
    }
    if (D_80062D98)
        return;
    if (t->frame < 3) {
        t->pos.vx += t->vel.vx;
        t->pos.vy += t->vel.vy;
        t->pos.vz += t->vel.vz;
    }
    if (++t->frame >= 5)
        t->state = -1;
}

/* The comet: a spinning rock in flames turned along its flight, its shadow on the ground, a spark a frame; 6 frames. */
void mrain_comet_task(void)
{
    MrainComet *t = (MrainComet *)&D_80162978[D_8015169C];
    MrainComet *c;
    SVECTOR *spark = &SCRATCH->spark;
    VECTOR *at = &SCRATCH->at;
    SVECTOR dir;
    long flag;
    int i, a;

    mrain_comet_size.vx = mrain_comet_size.vy = mrain_comet_size.vz = t->size;
    mrain_shadow_matrix.m[0][0] = mrain_shadow_matrix.m[1][1] = mrain_shadow_matrix.m[2][2] = (t->size << 12) / 2560;
    dir.vx = -t->vel.vx;
    dir.vy = -t->vel.vy;
    dir.vz = -t->vel.vz;
    battle_look_matrix(&dir, &SCRATCH->look);
    SCRATCH->look.t[0] = t->pos.vx;
    SCRATCH->look.t[1] = t->pos.vy;
    SCRATCH->look.t[2] = t->pos.vz;
    ScaleMatrix(&SCRATCH->look, &mrain_comet_size);
    CompMatrix(&D_800FA63C.m, &SCRATCH->look, &SCRATCH->world);
    SetRotMatrix(&SCRATCH->world);
    SetTransMatrix(&SCRATCH->world);
    mrain_packet = battle_draw_part(&mrain_flame_draw, D_801517C0->ot, 12, mrain_packet);
    RotMatrixYXZ(&mrain_spin, &SCRATCH->spin);
    CompMatrix(&SCRATCH->world, &SCRATCH->spin, &SCRATCH->spin);
    SetRotMatrix(&SCRATCH->spin);
    mrain_packet = battle_draw_part(&mrain_rock_draw, D_801517C0->ot, 12, mrain_packet);
    mrain_shadow_matrix.t[0] = t->pos.vx;
    mrain_shadow_matrix.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &mrain_shadow_matrix, &SCRATCH->world);
    SetRotMatrix(&SCRATCH->world);
    SetTransMatrix(&SCRATCH->world);
    mrain_packet = battle_draw_part(&mrain_shadow_draw, D_801517C0->tail + 2, 1, mrain_packet);
    if (D_80062D98)
        return;
    SetRotMatrix(&SCRATCH->look);
    SetTransMatrix(&SCRATCH->look);
    for (i = 0; i < 1; i++) {
        a = (i << 12) + rand() % 4096;
        spark->vx = rsin(a) * 1000 >> 12;
        spark->vy = rcos(a) * 1000 >> 12;
        spark->vz = rand() % 1000;
        RotTrans(spark, at, &flag);
        c = (MrainComet *)&D_80162978[battle_task_start(mrain_spark_task)];
        c->pos.vx = at->vx;
        c->pos.vy = at->vy;
        c->pos.vz = at->vz;
        spark->vz = 0;
        ApplyRotMatrix(spark, at);
        c->vel.vx = -at->vx / 3;
        c->vel.vy = -at->vy / 3;
        c->vel.vz = -at->vz / 3;
    }
    mrain_flame_draw.uv ^= 0x80;
    mrain_spin.vx += 0x80;
    mrain_spin.vy += 0x100;
    mrain_spin.vz += 0x180;
    if (++t->frame >= 6)
        t->state = -1;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
}

/* A puff of dust: its flipbook once through; nothing here starts it. */
void mrain_puff_task(void)
{
    MrainComet *t = (MrainComet *)&D_80162978[D_8015169C];

    mrain_puff.frame = t->frame;
    battle_place_scaled(&t->pos, 0x2500, 0);
    mrain_packet = battle_draw_sprite_set(&mrain_puff, D_801517C0->ot, 12, mrain_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= mrain_puff_frames)
        t->state = -1;
}

/* A spot's dust: draws its pool's puffs (8 frames each); for 6 frames throws 2 new ones a frame; 16 frames. */
void mrain_dust_task(void)
{
    MrainDust *t = (MrainDust *)&D_80162978[D_8015169C];
    MrainPuff *pool = mrain_dust_pools[t->hit];
    MrainPuff *p;
    int i, n, size, width;

    for (i = 0; i < 64; i++) {
        p = &pool[i];
        if (!p->on)
            continue;
        mrain_dust.frame = p->frame;
        battle_place_scaled(&p->pos, p->scale, -(p->scale >> 3));
        mrain_packet = battle_draw_sprite_set(&mrain_dust, D_801517C0->ot, 12, mrain_packet);
        if (D_80062D98)
            continue;
        if (p->frame >= 7)
            p->on = 0;
        p->frame++;
    }
    if (D_80062D98)
        return;
    if (t->frame >= 16)
        t->state = -1;
    if (t->frame < 6) {
        size = t->size;
        width = size * 2;
        for (i = 0; i < 2; i++) {
            for (n = 0; n < 64; n++) {
                if (!pool[n].on)
                    break;
            }
            if (n >= 64)
                break;
            pool[n].on = 1;
            pool[n].frame = 0;
            pool[n].pos.vx = t->pos.vx + (rand() % width - size);
            pool[n].pos.vy = t->pos.vy - rand() % size;
            pool[n].pos.vz = t->pos.vz + (rand() % width - size);
            pool[n].scale = rand() % 2048 + 0x2000;
        }
    }
    t->frame++;
}

/* A shock ring: turning and slowing, growing ever slower, fading from frame 8; 16 frames. */
void mrain_ring1_task(void)
{
    MrainRing *t = (MrainRing *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = t->rx;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = mrain_ring1_model;
    DRAW->flags = 8;
    DRAW->shade = 0x80;
    DRAW->uv = 0;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    if (t->frame >= 8)
        DRAW->shade = 0x80 - (t->frame - 8) * 16;
    mrain_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, mrain_packet);
    if (t->frame >= 16)
        t->state = -1;
    if (D_80062D98)
        return;
    t->rx += t->spin;
    t->spin -= t->spin / 5;
    t->scale += t->grow;
    t->grow -= t->grow >> 2;
    t->frame++;
}

/* The other shock ring, turning the other way. */
void mrain_ring2_task(void)
{
    MrainRing *t = (MrainRing *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = t->rx;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = mrain_ring2_model;
    DRAW->flags = 8;
    DRAW->shade = 0x80;
    DRAW->uv = 0;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    if (t->frame >= 8)
        DRAW->shade = 0x80 - (t->frame - 8) * 16;
    mrain_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, mrain_packet);
    if (t->frame >= 16)
        t->state = -1;
    if (D_80062D98)
        return;
    t->rx += t->spin;
    t->spin -= t->spin / 5;
    t->scale += t->grow;
    t->grow -= t->grow >> 2;
    t->frame++;
}

/* The landing's burst: grows, darkening from frame 4; 12 frames. */
void mrain_burst_task(void)
{
    MrainRing *t = (MrainRing *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = mrain_burst_model;
    DRAW->flags = 0x88;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    if (t->frame >= 4)
        DRAW->shade = (t->frame - 4) * 512;
    SetFarColor(0, 0, 0);
    mrain_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, mrain_packet);
    if (t->frame >= 12)
        t->state = -1;
    if (D_80062D98)
        return;
    t->scale += t->grow;
    t->frame++;
}

/* The flash at the attacker: shrinking for 8 frames, brightening in over 6, darkening out from 17; 27 frames. */
void mrain_flash_task(void)
{
    MrainRing *t = (MrainRing *)&D_80162978[D_8015169C];
    BattleDraw *d = DRAW;
    SVECTOR rot; /* rot, m and scale unused: the frame holds them */
    MATRIX m;
    VECTOR scale;

    battle_place_scaled(&t->pos, t->scale, -0x240);
    d->model = mrain_flash_model;
    DRAW->flags = 0x88;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    if (t->frame < 6)
        DRAW->shade = 0x1000 - t->frame * 682;
    else if (t->frame >= 17)
        DRAW->shade = (t->frame - 17) * 409;
    else
        DRAW->shade = 0;
    SetFarColor(0, 0, 0);
    mrain_packet = battle_draw_part(d, D_801517C0->ot, 12, mrain_packet);
    if (t->frame >= 27)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame < 8)
        t->scale -= t->grow;
    t->frame++;
}

/* The ring rising round the attacker: turning, widening, rising for 9 frames, fading from frame 12; 20 frames. */
void mrain_rise_task(void)
{
    MrainRing *t = (MrainRing *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = t->rx;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vz = t->sx;
    scale.vy = t->sy;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = mrain_rise_model;
    DRAW->flags = 0x28;
    DRAW->uv = 0;
    DRAW->shade = 0x80;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    if (t->frame >= 12)
        DRAW->shade -= (t->frame - 12) * 16;
    mrain_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, mrain_packet);
    if (t->frame >= 20)
        t->state = -1;
    if (D_80062D98)
        return;
    t->rx += t->spin;
    t->spin -= t->spin >> 6;
    t->sx += t->dsx;
    if (t->frame < 9)
        t->sy += t->dsy;
    t->frame++;
}

/* A spark off the rising ring: its 8 frames of animation, rising ever slower. */
void mrain_rise_spark_task(void)
{
    MrainSpark *t = (MrainSpark *)&D_80162978[D_8015169C];
    int cel = t->frame;

    mrain_spark.u = cel << 5;
    battle_place_scaled(&t->pos, t->scale, -(t->scale >> 3));
    mrain_packet = battle_draw_sprite(&mrain_spark, D_801517C0->ot, 12, mrain_packet);
    if (t->frame >= 7)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vy += t->rise;
    t->rise -= t->rise >> 4;
    t->frame++;
}

/* A hit's spot: after its delay the comet falls on it from the attacker for 5 frames; then the rings, burst and dust. */
void mrain_spot_task(void)
{
    MrainSpot *t;
    MrainComet *c;
    MrainChild *k;
    int size, grow;

    if (D_80062D98)
        return;
    t = (MrainSpot *)&D_80162978[D_8015169C];
    if (t->wait < t->pos.pad) {
        t->wait++;
        return;
    }
    if (!t->frame) {
        c = (MrainComet *)&D_80162978[battle_task_start(mrain_comet_task)];
        c->pos = mrain_attacker_pos;
        c->vel.vx = (t->pos.vx - c->pos.vx) / 6;
        c->vel.vy = (t->pos.vy - c->pos.vy) / 6;
        c->vel.vz = (t->pos.vz - c->pos.vz) / 6;
        c->size = t->size;
    }
    if (t->frame == 5) {
        size = t->size * 700 / 2560;
        size += size >> 1;
        k = (MrainChild *)&D_80162978[battle_task_start(mrain_ring1_task)];
        k->ring.pos = t->pos;
        k->ring.rx = rand() % 4096;
        k->ring.spin = rand() % 240 + 300;
        k->ring.scale = 0;
        k->ring.grow = grow = (size << 12) / 1200;
        k = (MrainChild *)&D_80162978[battle_task_start(mrain_ring2_task)];
        k->ring.pos = t->pos;
        k->ring.rx = rand() % 4096;
        k->ring.spin = -(rand() % 240 + 300);
        k->ring.scale = 0;
        k->ring.grow = grow;
        k = (MrainChild *)&D_80162978[battle_task_start(mrain_burst_task)];
        k->ring.pos = t->pos;
        k->ring.scale = k->ring.grow = (size << 12) / 2100;
        battle_sound(0x20, battle_pan_of(&t->pos), 0xFA);
    }
    if (t->frame == 7) {
        k = (MrainChild *)&D_80162978[battle_task_start(mrain_dust_task)];
        k->dust.pos = t->pos;
        k->dust.size = t->size / 2;
        k->dust.hit = t->hit;
    }
    if (t->frame >= t->hit * 3 + 20)
        t->state = -1;
    t->frame++;
}

/* The main task: the rising ring at frame 1, its sparks at 25, the flash at 28, the spots at 40, a hit every 3rd
 * frame from 50; the fog darkens over 16 frames and clears from 67; 75 frames. */
void mrain_main_task(void)
{
    MrainMain *t;
    MrainChild *c;
    BattleHitRequest *h;
    int i, n, size, width; /* n: an actor, or 8 x the flash's size */
    short scale;
    int fade;

    if (D_80062D98)
        return;
    t = (MrainMain *)&D_80162978[D_8015169C];
    if (t->frame == 1) {
        i = mrain_attacker_pos.pad + 0x120;
        c = (MrainChild *)&D_80162978[battle_task_start(mrain_rise_task)];
        scale = (i << 12) / 750;
        c->ring.pos = mrain_attacker_pos;
        c->ring.sx = scale;
        c->ring.pos.vy = 0;
        c->ring.rx = 0;
        c->ring.sy = 0;
        c->ring.spin = -0x120;
        c->ring.dsx = scale / 9;
        c->ring.dsy = (short)(c->ring.sx / 9) * 2;
        battle_sound(0x20, battle_pan_of(&t->pos), 0x21B);
    }
    if (t->frame == 25) {
        battle_bone_position(mrain_attacker, D_801518E4[mrain_attacker].bone[0], &mrain_attacker_pos);
        for (i = 0; i < 8; i++) {
            c = (MrainChild *)&D_80162978[battle_task_start(mrain_rise_spark_task)];
            c->spark.pos = mrain_attacker_pos;
            c->spark.pos.vx += rand() % 400 - 200;
            c->spark.pos.vz += rand() % 400 - 200;
            mrain_attacker_pos.vy += rand() % 60 + (short)(i * 4 + 150);
            c->spark.scale = 0x2000 - i * 512;
            c->spark.rise = rand() % 30 + (short)(i + 80);
        }
        battle_sound(0x29, battle_pan_of(&t->pos), 0x30);
    }
    if (t->frame == 28) {
        i = mrain_attacker_pos.pad + 0x240;
        c = (MrainChild *)&D_80162978[battle_task_start(mrain_flash_task)];
        battle_bone_position(mrain_attacker, D_801518E4[mrain_attacker].bone[0], &c->ring.pos);
        c->ring.scale = (i << 15) / 1000;
        n = i * 8;
        c->ring.grow = ((n - i) << 12) / 8000;
        battle_sound(0x20, battle_pan_of(&t->pos), 0x188);
    }
    if (t->frame == 40) {
        battle_bone_position(mrain_attacker, D_801518E4[mrain_attacker].bone[0], &mrain_attacker_pos);
        for (i = 0; i < 8; i++) {
            n = D_801517F0[i];
            if (n == 0xFF)
                break;
            c = (MrainChild *)&D_80162978[battle_task_start(mrain_spot_task)];
            battle_bone_position(n, D_801518E4[n].bone[0], &c->spot.pos);
            size = D_801518E4[n].size + 0x120;
            if (size > 0x76C)
                size = 0x76C;
            width = size * 2;
            c->spot.pos.vx += rand() % width - size;
            c->spot.pos.vy = 0;
            c->spot.pos.vz += rand() % width - size;
            c->spot.pos.pad = rand() % 9 + (i >> 1) + 1;
            c->spot.hit = i;
            c->spot.actor = n;
            c->spot.size = rand() % 768 + 0x500;
            c->spot.wait = 0;
        }
    }
    if (t->frame < 16) {
        D_800F5B70.r = 0x54;
        D_800F5B70.g = 0x1C;
        D_800F5B70.b = 4;
        fade = t->frame * 144;
    } else if (t->frame >= 67)
        fade = 0x900 - (t->frame - 67) * 288;
    else
        fade = 0x900;
    if (t->frame >= 50 && !(t->frame % 3)) {
        i = D_801517F0[t->hit];
        if (i != 0xFF) {
            h = battle_new_hit_request(10);
            h->actor = i;
            h->x10 = t->hit;
            t->hit++;
        }
    }
    if (t->frame >= 75) {
        fade = 0;
        t->state = -1;
    }
    D_800F5B74.v = fade;
    t->frame++;
}

/* The begin task, one frame: finds the attacker's bone and size, starts the main task and lays out the ring's
 * texture. */
void mrain_begin_task(void)
{
    ((MrainMain *)&D_80162978[D_8015169C])->state = -1;
    battle_bone_position(mrain_attacker, D_801518E4[mrain_attacker].bone[0], &mrain_attacker_pos);
    mrain_attacker_pos.pad = D_801518E4[mrain_attacker].size;
    ((MrainMain *)&D_80162978[battle_task_start(mrain_main_task)])->hit = 0;
    LAYOUT->model = mrain_rise_model;
    mrain_layout(LAYOUT);
}

void mrain_begin(int targets, int attacker)
{
    mrain_flip = (int *)&D_80162978[battle_task_start(mrain_flip_task)];
    battle_queue_tim(mrain_tim, 0, 0, 0);
    battle_task_start(mrain_begin_task);
    mrain_targets = targets;
    mrain_attacker = attacker;
}
