/* MAGIC/BEAST.BIN: 0x801B0000-0x801B1488, then its texture and models. At frame 25 four beasts' heads (a model and a
 * smaller copy turned the other way, each under its own random turn) leap from the attacker's bone 10 towards the
 * targets' middle, bob, then swell as they fade in a far colour; the scene darkens, sound 0x14D at the attacker and
 * 0x175 at the targets, the hits at frame 62. GCC 2.6.3, ASPSX 2.21 with --expand-div (its divides by a variable
 * check), -G0. */

#include "magic.h"

typedef struct {
    unsigned char r, g, b, cd;
} CVECTOR;

/* Runs calls on a stack at the top of the scratchpad, as the game does for its heavier per-frame work. */
#ifdef NATIVE
#define SetSpadStack(addr)
#define ResetSpadStack()
#else
#define SetSpadStack(addr)                                                                                             \
    __asm__ volatile("move $8, %0\nsw $29, 0($8)\naddiu $8, $8, -4\nmove $29, $8" : : "r"(addr) : "$8", "memory")
#define ResetSpadStack() __asm__ volatile("addiu $sp, $sp, 4\nlw $sp, 0($sp)" : : : "memory")
#endif

extern struct {
    unsigned char r, g, b;
} D_800F5B70; /* the fog's colour */
extern struct {
    short v;
} D_800F5B74; /* the fog's level */

MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
int battle_pan_of(SVECTOR *v);
int rsin(int a);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix2(MATRIX *m0, MATRIX *m1);
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1);
long RotAverageNclip3(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, long *sxy0, long *sxy1, long *sxy2, long *p, long *otz,
                      long *flag);
void DpqColor(CVECTOR *v0, long p, CVECTOR *v1);

/* The scratchpad's work while a model is drawn. */
typedef struct {
    unsigned int *model; /* its vertices' size, the vertices, then the textured triangles */
    unsigned int *ot;
    int depth; /* the ordering table's, in bits */
    POLY_FT3 *packet;
    unsigned int tpage; /* the triangles' page, in the high half */
    int opz; /* nclip's */
    int pad18;
    int otz;
    int flag; /* the GTE's */
    unsigned char pad24[0x40];
    SVECTOR v[3]; /* a triangle's corners */
    unsigned char pad7C[0x50];
    int dp; /* how far rgb_in fades to far */
    int dp2; /* then how far that fades to black, 0 not */
    CVECTOR rgb; /* the triangles' */
    int padD8;
    CVECTOR rgb_in;
    CVECTOR far;
} BeastModel;
#define MODEL ((BeastModel *)0x1F800000)

/* A textured triangle of the model's list. */
typedef struct {
    unsigned short v[3]; /* into the vertices, bytes */
    unsigned short pad6;
    unsigned int uv0_clut;
    unsigned short uv1, uv2;
} BeastTri;

/* The main task: from frame 25 the heads leap from the attacker towards the targets' middle (pos), at most range
 * apart, up to rise apart in height. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short pad0C[6];
    short range, rise;
} BeastMain;

/* A head: from pos it leaps by vel for 6 frames (pos.pad picks its side), bobs until 20, then swells while it fades;
 * it waits delay frames first (wait counts them), turning by spin; ring is its place in the turns' ring. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    struct {
        short vx, vy, vz;
    } vel;
    short delay;
    short angle, spin;
    short size, grow;
    short wait;
    short ring;
} BeastHead;

/* A puff (unused): a model at pos sized by size x the frame's scale, after delay frames. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short pad0C[3];
    short delay;
    short pad14[2];
    short size;
    short pad1A;
    short wait;
} BeastPuff;

extern unsigned char beast_texture[]; /* the texture */
extern unsigned int beast_head_model[]; /* the head */
extern unsigned char beast_puff_model[]; /* the puff */
extern VECTOR beast_ahead; /* ahead */
extern int beast_puff_scales[]; /* the puff's scale by frame */
extern unsigned char beast_packets0[0xC000], beast_packets1[0xC000]; /* the packets of the two frames */
extern void *beast_packet; /* the next free packet */
extern int *beast_flip; /* the packet task's record: -1 into its first word ends it */
extern int beast_targets; /* the targets */
extern int beast_attacker; /* the attacker */
extern SVECTOR beast_from; /* the attacker's bone 10, the heads leap from */
extern int beast_ring_next; /* the ring's next */
extern struct {
    short rx, pad2, rz, pad6;
} beast_turns[16]; /* the heads' turns */
extern int beast_sound_started; /* sound 0x175 started */

void beast_begin(int targets, int attacker);

/* Points at this frame's packets; ends when it's the last task running. */
void beast_flip_task(void)
{
    beast_packet = !D_800F8368 ? beast_packets0 : beast_packets1;
    if (D_80162080 < 2)
        *beast_flip = -1;
}

int beast_start(int targets, int attacker)
{
    beast_begin(targets, attacker);
    return 0;
}

/* Draws the model's textured triangles, depth-cued to far by dp, then to black by dp2; past the list. Hand-written
 * (it reads the GTE's flag with cfc2): the C does the same work through libgte. */
#ifdef NON_MATCHING
BeastTri *beast_draw_tris(BeastModel *m, unsigned char *verts, unsigned short *list)
{
    BeastTri *tri = (BeastTri *)(list + 2);
    POLY_FT3 *p = m->packet;
    int shift = 14 - m->depth;
    int n = list[0], i;

    for (i = 0; i < n; i++, tri++) {
        m->v[0] = *(SVECTOR *)(verts + tri->v[0]);
        m->v[1] = *(SVECTOR *)(verts + tri->v[1]);
        m->v[2] = *(SVECTOR *)(verts + tri->v[2]);
        ((unsigned char *)p)[3] = 7;
        *(unsigned int *)&p->u1 = tri->uv1 | m->tpage;
        *(unsigned int *)&p->u0 = tri->uv0_clut;
        m->opz = RotAverageNclip3(&m->v[0], &m->v[1], &m->v[2], (long *)&p->x0, (long *)&p->x1, (long *)&p->x2,
                                  (long *)&m->pad18, (long *)&m->otz, (long *)&m->flag);
        if (m->flag & 0x60000)
            continue;
        *(unsigned short *)&p->u2 = tri->uv2;
        if (m->opz <= 0)
            continue;
        SetFarColor(m->far.r, m->far.g, m->far.b);
        DpqColor(&m->rgb_in, m->dp, &m->rgb);
        if (m->dp2) {
            SetFarColor(0, 0, 0);
            DpqColor(&m->rgb, m->dp2, (CVECTOR *)&p->r0);
        } else {
            *(CVECTOR *)&p->r0 = m->rgb;
        }
        p->code = 0x26;
        p->tag = (p->tag & 0xFF000000) | (m->ot[m->otz >> shift] & 0xFFFFFF);
        m->ot[m->otz >> shift] = (m->ot[m->otz >> shift] & 0xFF000000) | ((unsigned int)p & 0xFFFFFF);
        p++;
    }
    m->packet = p;
    return tri;
}
#else
BeastTri *beast_draw_tris(BeastModel *m, unsigned char *verts, unsigned short *list);
INCLUDE_ASM("asm/magic/beast/nonmatchings/beast", beast_draw_tris);
#endif

/* Draws the model at the scratchpad's model record, on the scratchpad's stack; the next free packet. */
POLY_FT3 *beast_draw_model(BeastModel *m)
{
    unsigned char *verts = (unsigned char *)(m->model + 1);
    unsigned short *list = (unsigned short *)(verts + m->model[0]);

    m->tpage = *(unsigned int *)list & 0xFFFF0000;
    SetSpadStack(0x1F8003FC);
    beast_draw_tris(m, verts, list);
    ResetSpadStack();
    return m->packet;
}

void beast_puff_task(void)
{
    BeastPuff *t = (BeastPuff *)&D_80162978[D_8015169C];
    int s;

    if (t->wait < t->delay) {
        if (!D_80062D98)
            t->wait++;
        return;
    }
    s = t->size * beast_puff_scales[t->frame] >> 12;
    battle_place_scaled(&t->pos, (short)s, -(s >> 2));
    ((BattleDraw *)0x1F800000)->model = beast_puff_model;
    ((BattleDraw *)0x1F800000)->flags = 0x88;
    ((BattleDraw *)0x1F800000)->uv = 0;
    ((BattleDraw *)0x1F800000)->shade = 0;
    ((BattleDraw *)0x1F800000)->tpage = 0;
    ((BattleDraw *)0x1F800000)->clut = 0;
    beast_packet = battle_draw_part((BattleDraw *)0x1F800000, D_801517C0->ot, 12, beast_packet);
    if (t->frame >= 4)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

void beast_head_task(void)
{
    BeastHead *t = (BeastHead *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m, turn, m2;
    VECTOR scale;
    BeastModel *model;
    int s, r;

    if (t->wait < t->delay) {
        if (!D_80062D98)
            t->wait++;
        return;
    }
    rot.vx = 0;
    rot.vy = t->angle;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    rot.vx = 0;
    rot.vy = -(t->angle >> 1) - 0x400;
    rot.vz = 0;
    RotMatrix(&rot, &m2);
    m2.t[0] = t->pos.vx;
    m2.t[1] = t->pos.vy;
    m2.t[2] = t->pos.vz;
    rot.vx = beast_turns[t->ring].rx;
    rot.vy = 0;
    rot.vz = beast_turns[t->ring].rz;
    RotMatrix(&rot, &turn);
    MulMatrix2(&turn, &m);
    MulMatrix2(&turn, &m2);
    scale.vx = scale.vy = scale.vz = t->size;
    ScaleMatrix(&m, &scale);
    scale.vx = scale.vy = scale.vz = t->size / 3 * 2;
    ScaleMatrix(&m2, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    model = MODEL;
    model->model = beast_head_model;
    model->depth = 12;
    model->ot = D_801517C0->ot;
    model->packet = beast_packet;
    if (t->frame >= 20) {
        model->rgb_in.r = model->rgb_in.g = model->rgb_in.b = 0x80;
        model->far.r = 0xC0;
        model->far.g = model->far.b = 0x40;
        model->dp = (t->frame - 20) * 186;
        if (t->frame >= 26)
            model->dp2 = (t->frame - 26) << 8;
        else
            model->dp2 = 0;
    } else {
        model->rgb_in.r = model->rgb_in.g = model->rgb_in.b = 0x80;
        model->dp = model->dp2 = 0;
    }
    beast_packet = beast_draw_model(model);
    CompMatrix(&D_800FA63C.m, &m2, &m2);
    SetRotMatrix(&m2);
    SetTransMatrix(&m2);
    if (t->frame >= 20) {
        model->rgb_in.r = model->rgb_in.g = model->rgb_in.b = 0x60;
        model->far.r = 0x50;
        model->far.g = model->far.b = 0x28;
    }
    beast_packet = beast_draw_model(model);
    if (t->frame >= 42)
        t->state = -1;
    if (D_80062D98)
        return;
    t->angle += t->spin;
    if (t->frame < 6) {
        t->pos.vx += t->vel.vx;
        t->pos.vy += t->vel.vy;
        t->pos.vz += t->vel.vz;
        t->vel.vx -= t->vel.vx >> 2;
        t->vel.vz -= t->vel.vz >> 2;
    } else if (t->frame < 20) {
        s = rsin(t->pos.pad);
        r = rand();
        t->pos.vy += s * 80 >> 12;
        t->pos.pad += 150 + r % 44;
    } else {
        t->spin -= t->spin >> 3;
        t->size += t->grow;
        t->grow -= t->grow / 5;
        if (t->grow < 0)
            t->grow = 0;
    }
    if (t->frame == 20 && !beast_sound_started) {
        battle_sound(0x20, battle_pan_of_targets(beast_targets), 0x175);
        beast_sound_started = 1;
    }
    t->frame++;
}

/* Unused: starts 5 or 6 puffs round pos, two frames apart. */
void beast_puffs_task(void)
{
    BeastPuff *t;
    BeastPuff *k;
    int n, range, size, i, width;

    if (D_80062D98)
        return;
    t = (BeastPuff *)&D_80162978[D_8015169C];
    if (!t->frame) {
        n = rand() % 2 + 5;
        range = t->size + 0xE0;
        if (range > 0x4F2)
            range = 0x4F2;
        width = range * 2;
        size = (t->size << 12) / 1300;
        for (i = 0; i < n; i++) {
            k = (BeastPuff *)&D_80162978[battle_task_start(beast_puff_task)];
            k->pos = t->pos;
            k->pos.vx += rand() % width - range;
            k->pos.vy += rand() % width - range;
            k->pos.vz += rand() % width - range;
            k->delay = rand() % 4 + i * 2;
            k->size = size * (rand() % 3072 + 0xE00) >> 12;
            k->wait = 0;
        }
    }
    if (t->frame >= 16)
        t->state = -1;
    t->frame++;
}

void beast_main_task(void)
{
    BeastMain *t;
    BeastHead *h;
    SVECTOR rot, p;
    MATRIX m;
    VECTOR v;
    int angle, i, d, level, one;

    if (D_80062D98)
        return;
    t = (BeastMain *)&D_80162978[D_8015169C];
    if (t->frame == 25) {
        battle_bone_position(beast_attacker, D_801518E4[beast_attacker].bone[10], &beast_from);
        angle = rand() % 4096;
        rot.vx = rot.vz = 0;
        for (i = 0; i < 4; i++) {
            angle += 0x200 + rand() % 512;
            rot.vy = angle;
            RotMatrix(&rot, &m);
            ApplyMatrixLV(&m, &beast_ahead, &v);
            d = t->range + rand() % (t->range >> 1);
            p.vx = t->pos.vx + (d * v.vx >> 12);
            p.vy = t->pos.vy + rand() % t->rise - (t->rise >> 1);
            p.vz = t->pos.vz + (d * v.vz >> 12);
            h = (BeastHead *)&D_80162978[battle_task_start(beast_head_task)];
            h->pos = beast_from;
            h->pos.pad = (rand() % 2) << 11;
            h->vel.vx = (p.vx - beast_from.vx) / 6 * 2;
            h->vel.vy = (p.vy - beast_from.vy) / 6;
            h->vel.vz = (p.vz - beast_from.vz) / 6 * 2;
            h->delay = rand() % 7 + i;
            h->angle = rand() % 4096;
            h->spin = rand() % 320 + 0x100;
            h->size = 0x1A00;
            d = rand() % 1280 + 0xD00;
            h->wait = 0;
            h->ring = beast_ring_next;
            h->size = (h->size * d >> 12) / 20;
            h->grow = h->size * 6;
            beast_turns[beast_ring_next].rx = rand() % 4096;
            beast_turns[beast_ring_next].rz = rand() % 4096;
            beast_ring_next++;
        }
        battle_sound(0x20, battle_pan_of(&beast_from), 0x14D);
    }
    level = 0;
    if (t->frame < 8)
        D_800F5B70.r = D_800F5B70.g = D_800F5B70.b = 0;
    else if (t->frame < 16)
        level = (t->frame - 8) * 384;
    else if (t->frame < 66)
        level = 0xC00;
    else
        level = 0xC00 - (t->frame - 66) * 384;
    if (t->frame == 62) {
        for (i = 0, one = 1; i < 10; i++) {
            if (beast_targets & one << i)
                battle_queue_target_hit(i);
        }
    }
    if (t->frame >= 74) {
        level = 0;
        t->state = -1;
    }
    D_800F5B74.v = level;
    t->frame++;
}

void beast_aim_task(void)
{
    BattleTask *tasks = D_80162978;
    BeastMain *t;

    D_80162978[D_8015169C].t.state = -1;
    battle_bone_position(beast_attacker, D_801518E4[beast_attacker].bone[0], &beast_from);
    t = (BeastMain *)&tasks[battle_task_start(beast_main_task)];
    battle_targets_middle(beast_targets, &t->pos);
    t->pos.vy = -0x380;
    t->range = 0x700;
    t->rise = 0x1C0;
}

void beast_begin(int targets, int attacker)
{
    beast_flip = (int *)&D_80162978[battle_task_start(beast_flip_task)];
    battle_queue_tim(beast_texture, 0, 0, 0);
    battle_task_start(beast_aim_task);
    beast_targets = targets;
    beast_attacker = attacker;
    beast_ring_next = 0;
    beast_sound_started = 0;
}
