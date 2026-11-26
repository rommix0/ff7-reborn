/* MAGIC/HATENA.BIN: 0x801B0000-0x801B1128, then its texture, the "?" model and a sprite set, and past the file the packet
 * buffers. A "?" rises over the first target, drawn by the file's own copy of the model drawer (four polygon lists,
 * semi-transparent, on the scratchpad's stack), while sparkles burst out at the target's feet; the hit at frame 18.
 * Sounds 0x85, then 0xA6. GCC 2.6.3, ASPSX 2.21, -G0. */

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

/* libgte's inline macros as this file has them: straight from pointers' registers, single GTE moves and commands;
 * the NATIVE forms run them on the PC's GTE. */
#ifdef NATIVE
unsigned int gte_read_ctrl(int reg);
#define gte_SetRotMatrix_r(r) gte_SetRotMatrix(r)
#define gte_SetTransMatrix_r(r) gte_SetTransMatrix(r)
#define gte_ldv0_r(v) gte_ldv0(v)
#define gte_stlvnl_r(v) gte_stlvnl(v)
#define gte_ldv3(a, b, c)                                                                                              \
    (gte_ldv0(a), gte_write(2, ((unsigned int *)(b))[0]), gte_write(3, ((unsigned int *)(b))[1]),                      \
     gte_write(4, ((unsigned int *)(c))[0]), gte_write(5, ((unsigned int *)(c))[1]))
#define gte_rtpt() gte_cmd(0x280030)
#define gte_rtps() gte_cmd(0x180001)
#define gte_nclip() gte_cmd(0x1400006)
#define gte_avsz3() gte_cmd(0x158002D)
#define gte_avsz4() gte_cmd(0x168002E)
#define gte_dpcs() gte_cmd(0x780010)
#define gte_dpct() gte_cmd(0xF8002A)
#define gte_stopz(p) (*(int *)(p) = gte_read(24))
#define gte_stotz(p) (*(int *)(p) = gte_read(7))
#define gte_stsxy(p) (*(int *)(p) = gte_read(14))
#define gte_stsxy3(a, b, c) (*(int *)(a) = gte_read(12), *(int *)(b) = gte_read(13), *(int *)(c) = gte_read(14))
#define gte_ldrgb(p) gte_write(6, *(unsigned int *)(p))
#define gte_ldrgb3(a, b, c)                                                                                            \
    (gte_write(20, *(unsigned int *)(a)), gte_write(21, *(unsigned int *)(b)), gte_write(22, *(unsigned int *)(c)),    \
     gte_write(6, *(unsigned int *)(c)))
#define gte_lddp(v) gte_write(8, (v))
#define gte_strgb(p) (*(unsigned int *)(p) = gte_read(22))
#define gte_strgb3(a, b, c)                                                                                            \
    (*(unsigned int *)(a) = gte_read(20), *(unsigned int *)(b) = gte_read(21), *(unsigned int *)(c) = gte_read(22))
#define gte_stflg(p) (*(int *)(p) = gte_read_ctrl(31))
#define gte_SetFarColor(r, g, b) (gte_write_ctrl(21, (r) << 4), gte_write_ctrl(22, (g) << 4), gte_write_ctrl(23, (b) << 4))
#else
#define gte_SetRotMatrix_r(r)                                                                                          \
    __asm__ volatile("lw $12, 0(%0)\nlw $13, 4(%0)\nctc2 $12, $0\nctc2 $13, $1\nlw $12, 8(%0)\nlw $13, 12(%0)\n"       \
                     "lw $14, 16(%0)\nctc2 $12, $2\nctc2 $13, $3\nctc2 $14, $4"                                         \
                     :                                                                                                 \
                     : "r"(r)                                                                                          \
                     : "$12", "$13", "$14")
#define gte_SetTransMatrix_r(r)                                                                                        \
    __asm__ volatile("lw $12, 20(%0)\nlw $13, 24(%0)\nctc2 $12, $5\nlw $14, 28(%0)\nctc2 $13, $6\nctc2 $14, $7"         \
                     :                                                                                                 \
                     : "r"(r)                                                                                          \
                     : "$12", "$13", "$14")
#define gte_ldv0_r(v) __asm__ volatile("lwc2 $0, 0(%0)\nlwc2 $1, 4(%0)" : : "r"(v))
#define gte_stlvnl_r(v) __asm__ volatile("swc2 $25, 0(%0)\nswc2 $26, 4(%0)\nswc2 $27, 8(%0)" : : "r"(v) : "memory")
#define gte_ldv3(a, b, c)                                                                                              \
    __asm__ volatile("lwc2 $0, 0(%0)\nlwc2 $1, 4(%0)\nlwc2 $2, 0(%1)\nlwc2 $3, 4(%1)\nlwc2 $4, 0(%2)\nlwc2 $5, 4(%2)" \
                     :                                                                                                 \
                     : "r"(a), "r"(b), "r"(c))
#define gte_rtpt() __asm__ volatile("nop\nnop\n.word 0x4A280030")
#define gte_rtps() __asm__ volatile("nop\nnop\n.word 0x4A180001")
#define gte_nclip() __asm__ volatile("nop\nnop\n.word 0x4B400006")
#define gte_avsz3() __asm__ volatile("nop\nnop\n.word 0x4B58002D")
#define gte_avsz4() __asm__ volatile("nop\nnop\n.word 0x4B68002E")
#define gte_dpcs() __asm__ volatile("nop\nnop\n.word 0x4A780010")
#define gte_dpct() __asm__ volatile("nop\nnop\n.word 0x4AF8002A")
#define gte_stopz(p) __asm__ volatile("swc2 $24, 0(%0)" : : "r"(p) : "memory")
#define gte_stotz(p) __asm__ volatile("swc2 $7, 0(%0)" : : "r"(p) : "memory")
#define gte_stsxy(p) __asm__ volatile("swc2 $14, 0(%0)" : : "r"(p) : "memory")
#define gte_stsxy3(a, b, c)                                                                                            \
    __asm__ volatile("swc2 $12, 0(%0)\nswc2 $13, 0(%1)\nswc2 $14, 0(%2)" : : "r"(a), "r"(b), "r"(c) : "memory")
#define gte_ldrgb(p) __asm__ volatile("lwc2 $6, 0(%0)" : : "r"(p))
#define gte_ldrgb3(a, b, c)                                                                                            \
    __asm__ volatile("lwc2 $20, 0(%0)\nlwc2 $21, 0(%1)\nlwc2 $22, 0(%2)\nlwc2 $6, 0(%2)" : : "r"(a), "r"(b), "r"(c))
#define gte_lddp(v) __asm__ volatile("mtc2 %0, $8" : : "r"(v))
#define gte_strgb(p) __asm__ volatile("swc2 $22, 0(%0)" : : "r"(p) : "memory")
#define gte_strgb3(a, b, c)                                                                                            \
    __asm__ volatile("swc2 $20, 0(%0)\nswc2 $21, 0(%1)\nswc2 $22, 0(%2)" : : "r"(a), "r"(b), "r"(c) : "memory")
#define gte_stflg(p) __asm__ volatile("cfc2 $12, $31\nnop\nsw $12, 0(%0)" : : "r"(p) : "$12", "memory")
#define gte_SetFarColor(r, g, b)                                                                                       \
    __asm__ volatile("sll $12, %0, 4\nsll $13, %1, 4\nsll $14, %2, 4\nctc2 $12, $21\nctc2 $13, $22\nctc2 $14, $23"     \
                     :                                                                                                 \
                     : "r"(r), "r"(g), "r"(b)                                                                          \
                     : "$12", "$13", "$14")
#endif


/* A model's polygons as the drawers read them: corners (byte offsets into the vertices), then for the textured ones
 * the texture's corners (the first with the CLUT, the second gets the page), for the shaded ones each corner's colour
 * and code. */
typedef struct {
    unsigned short v[3];
    unsigned short pad6;
    unsigned int uv0;
    unsigned short uv1, uv2;
} HatenaTexTri;
typedef struct {
    unsigned short v[4];
    unsigned int uv0;
    unsigned short uv1, uv2, uv3;
    unsigned short pad12;
} HatenaTexQuad;
typedef struct {
    unsigned short v[3], pad;
    unsigned int c[3];
} HatenaTri;
typedef struct {
    unsigned short v[4];
    unsigned int c[4];
} HatenaQuad;

/* The scratchpad's work while the model is drawn. */
typedef struct {
    unsigned int *model; /* a part: its vertices' size, the vertices, then four polygon lists */
    unsigned int *ot;
    int depth; /* the ordering table's, in bits */
    unsigned int *packet;
    unsigned int tpage; /* the first list's page, in the high half */
    int opz; /* nclip's */
    int pad18;
    int otz;
    int pad20;
    int index; /* the polygon being drawn, counted over the lists */
    SVECTOR v[4]; /* its corners */
} HatenaModel;
#define WORK ((HatenaModel *)0x1F800000)

/* The model's task (size its scale, rise its height, climbing by climb a frame to frame 6), and a sparkle's (size,
 * and its speed on the ground). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short size;
    short pad0E;
    short rise, climb;
} HatenaTask;

/* battle_scene.c's BattleSpriteSet. */
typedef struct {
    unsigned char *data;
    unsigned int rgbc;
    unsigned short frame, clut;
} BattleSpriteSet;

int rand(void);
int VectorNormal(VECTOR *v0, VECTOR *v1);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
void battle_queue_tim(void *tim, short page, short x, short y);
int battle_pan_of(SVECTOR *v);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);

extern unsigned char hatena_tim[]; /* the texture (a TIM) */
extern unsigned int hatena_mark_model[]; /* the model */
extern BattleSpriteSet hatena_sparkle; /* a sparkle */
extern unsigned char hatena_packets0[0xC000], hatena_packets1[0xC000]; /* the packets of this frame and the last */
extern unsigned int *hatena_packet; /* the next free packet */
extern int *hatena_flip; /* the flip task's record */
extern int hatena_target; /* the first target */

void hatena_setup(int targets, int attacker);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void hatena_flip_task(void)
{
    hatena_packet = !D_800F8368 ? (unsigned int *)hatena_packets0 : (unsigned int *)hatena_packets1;
    if (D_80162080 < 2)
        *hatena_flip = -1;
}

void hatena_start(int targets, int attacker)
{
    hatena_setup(targets, attacker);
}

/* Draws the model's textured triangles, semi-transparent, grey 0x80. */
unsigned short *hatena_draw_ft3(HatenaModel *m, unsigned char *verts, unsigned short *list)
{
    unsigned int rgbc = 0x26808080; /* semi-transparent, grey 0x80 */
    HatenaTexTri *t = (HatenaTexTri *)(list + 2);
    int count = list[0];
    int index = m->index;
    POLY_FT3 *poly = (POLY_FT3 *)m->packet;
    int shift = 14 - m->depth;
    int i;

    for (i = 0; i < count; i++, index++, t++) {
        m->v[0] = *(SVECTOR *)(verts + t->v[0]);
        m->v[1] = *(SVECTOR *)(verts + t->v[1]);
        m->v[2] = *(SVECTOR *)(verts + t->v[2]);
        gte_ldv3(&m->v[0], &m->v[1], &m->v[2]);
        gte_rtpt();
        setlen(poly, 7);
        *(unsigned int *)&poly->r0 = rgbc;
        *(unsigned int *)&poly->u1 = t->uv1 | m->tpage;
        *(unsigned int *)&poly->u0 = t->uv0;
        gte_nclip();
        *(unsigned short *)&poly->u2 = t->uv2;
        gte_stopz(&m->opz);
        if (m->opz <= 0)
            continue;
        gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
        gte_avsz3();
        gte_stotz(&m->otz);
        addPrim(m->ot + (m->otz >> shift), poly);
        poly++;
    }
    m->index = index;
    m->packet = (unsigned int *)poly;
    return (unsigned short *)t;
}

/* The same for the textured quads. */
unsigned short *hatena_draw_ft4(HatenaModel *m, unsigned char *verts, unsigned short *list)
{
    unsigned int rgbc = 0x2E808080; /* semi-transparent, grey 0x80 */
    HatenaTexQuad *t = (HatenaTexQuad *)(list + 2);
    int count = list[0];
    int index = m->index;
    POLY_FT4 *poly = (POLY_FT4 *)m->packet;
    int shift = 14 - m->depth;
    int i;

    for (i = 0; i < count; i++, index++, t++) {
        m->v[0] = *(SVECTOR *)(verts + t->v[0]);
        m->v[1] = *(SVECTOR *)(verts + t->v[1]);
        m->v[2] = *(SVECTOR *)(verts + t->v[2]);
        m->v[3] = *(SVECTOR *)(verts + t->v[3]);
        gte_ldv3(&m->v[0], &m->v[1], &m->v[2]);
        gte_rtpt();
        setlen(poly, 9);
        *(unsigned int *)&poly->r0 = rgbc;
        *(unsigned int *)&poly->u1 = t->uv1 | m->tpage;
        *(unsigned int *)&poly->u0 = t->uv0;
        gte_nclip();
        *(unsigned short *)&poly->u2 = t->uv2;
        *(unsigned short *)&poly->u3 = t->uv3;
        gte_stopz(&m->opz);
        if (m->opz <= 0)
            continue;
        gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
        gte_ldv0_r(&m->v[3]);
        gte_rtps();
        gte_stsxy(&poly->x3);
        gte_avsz4();
        gte_stotz(&m->otz);
        addPrim(m->ot + (m->otz >> shift), poly);
        poly++;
    }
    m->index = index;
    m->packet = (unsigned int *)poly;
    return (unsigned short *)t;
}

/* The same for the shaded triangles, their colours as they are. */
unsigned short *hatena_draw_g3(HatenaModel *m, unsigned char *verts, unsigned short *list)
{
    HatenaTri *t = (HatenaTri *)(list + 2);
    int count = *(int *)list;
    int index = m->index;
    POLY_G3 *poly = (POLY_G3 *)m->packet;
    int shift = 14 - m->depth;
    int i;

    for (i = 0; i < count; i++, index++, t++) {
        m->v[0] = *(SVECTOR *)(verts + t->v[0]);
        m->v[1] = *(SVECTOR *)(verts + t->v[1]);
        m->v[2] = *(SVECTOR *)(verts + t->v[2]);
        gte_ldv3(&m->v[0], &m->v[1], &m->v[2]);
        gte_rtpt();
        *(unsigned int *)&poly->r0 = t->c[0];
        *(unsigned int *)&poly->r1 = t->c[1];
        *(unsigned int *)&poly->r2 = t->c[2];
        setlen(poly, 6);
        poly->code = 0x30;
        gte_nclip();
        gte_stopz(&m->opz);
        if (m->opz <= 0)
            continue;
        gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
        gte_avsz3();
        gte_stotz(&m->otz);
        addPrim(m->ot + (m->otz >> shift), poly);
        poly++;
    }
    m->index = index;
    m->packet = (unsigned int *)poly;
    return (unsigned short *)t;
}

/* The same for the shaded quads. */
unsigned short *hatena_draw_g4(HatenaModel *m, unsigned char *verts, unsigned short *list)
{
    HatenaQuad *t = (HatenaQuad *)(list + 2);
    int count = list[0];
    int index = m->index;
    POLY_G4 *poly = (POLY_G4 *)m->packet;
    int shift = 14 - m->depth;
    int i;

    for (i = 0; i < count; i++, index++, t++) {
        m->v[0] = *(SVECTOR *)(verts + t->v[0]);
        m->v[1] = *(SVECTOR *)(verts + t->v[1]);
        m->v[2] = *(SVECTOR *)(verts + t->v[2]);
        m->v[3] = *(SVECTOR *)(verts + t->v[3]);
        gte_ldv3(&m->v[0], &m->v[1], &m->v[2]);
        gte_rtpt();
        *(unsigned int *)&poly->r0 = t->c[0];
        *(unsigned int *)&poly->r1 = t->c[1];
        *(unsigned int *)&poly->r2 = t->c[2];
        *(unsigned int *)&poly->r3 = t->c[3];
        setlen(poly, 8);
        poly->code = 0x38;
        gte_nclip();
        gte_stopz(&m->opz);
        if (m->opz <= 0)
            continue;
        gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
        gte_ldv0_r(&m->v[3]);
        gte_rtps();
        gte_stsxy(&poly->x3);
        gte_avsz4();
        gte_stotz(&m->otz);
        addPrim(m->ot + (m->otz >> shift), poly);
        poly++;
    }
    m->index = index;
    m->packet = (unsigned int *)poly;
    return (unsigned short *)t;
}

/* Draws the model whole, its four lists on the scratchpad's stack; the next free packet. */
unsigned int *hatena_draw_model(HatenaModel *m)
{
    unsigned char *verts = (unsigned char *)(m->model + 1);
    unsigned short *p = (unsigned short *)(verts + m->model[0]);

    m->tpage = *(unsigned int *)p & 0xFFFF0000;
    m->index = 0;
    SetSpadStack(0x1F8003FC);
    p = hatena_draw_ft3(m, verts, p);
    p = hatena_draw_ft4(m, verts, p);
    p = hatena_draw_g3(m, verts, p);
    hatena_draw_g4(m, verts, p);
    ResetSpadStack();
    return m->packet;
}

/* The "?" over the target: rises for 6 frames, the hit at 18; 24 frames. Sound 0xA6 at frame 6. */
void hatena_mark_task(void)
{
    HatenaTask *t = (HatenaTask *)&D_80162978[D_8015169C];
    SVECTOR r;
    MATRIX m;
    VECTOR scale;

    r.vx = 0;
    r.vy = 0xABE;
    r.vz = 0;
    RotMatrix(&r, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy + t->rise;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->size;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    WORK->model = hatena_mark_model;
    WORK->depth = 12;
    WORK->ot = D_801517C0->ot;
    WORK->packet = hatena_packet;
    hatena_packet = hatena_draw_model(WORK);
    if (t->frame >= 24)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame == 18)
        battle_queue_target_hit(hatena_target);
    if (t->frame < 6)
        t->rise += t->climb;
    if (t->frame == 6)
        battle_sound(0x20, battle_pan_of(&t->pos), 0xA6);
    t->frame++;
}

/* A sparkle flying out along the ground; 11 frames. */
void hatena_sparkle_task(void)
{
    HatenaTask *t = (HatenaTask *)&D_80162978[D_8015169C];

    hatena_sparkle.frame = t->frame;
    battle_place_scaled(&t->pos, t->size, 0);
    hatena_packet = (unsigned int *)battle_draw_sprite_set(&hatena_sparkle, D_801517C0->ot, 12, (POLY_FT4 *)hatena_packet);
    if (t->frame >= 11)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->rise;
    t->pos.vz += t->climb;
    t->frame++;
}

/* 20 sparkles a frame burst out round the target's feet over frames 6-9; 24 frames. */
void hatena_burst_task(void)
{
    HatenaTask *t = (HatenaTask *)&D_80162978[D_8015169C];
    HatenaTask *s;
    VECTOR dir;
    int i, speed, slow;

    if (D_80062D98)
        return;
    if (t->frame >= 6 && t->frame < 10) {
        for (i = 0; i < 20; i++) {
            s = (HatenaTask *)&D_80162978[battle_task_start(hatena_sparkle_task)];
            dir.vx = rand() % 1800 - 900;
            dir.vy = 0;
            dir.vz = rand() % 1800 - 900;
            VectorNormal(&dir, &dir);
            speed = rand() % 400 + 600;
            s->pos.vx = t->pos.vx + (speed * dir.vx >> 12);
            s->pos.vy = 0;
            s->pos.vz = t->pos.vz + (speed * dir.vz >> 12);
            s->size = t->size;
            slow = rand() % 32 + 100;
            s->rise = slow * dir.vx >> 12;
            s->climb = slow * dir.vz >> 12;
        }
    }
    if (t->frame >= 24)
        t->state = -1;
    t->frame++;
}

/* Runs once: the "?" over the first target, and the sparkles at its feet. */
void hatena_begin_task(void)
{
    BattleTask *tasks;
    HatenaTask *t, *s;

    D_80162978[D_8015169C].t.state = -1;
    tasks = D_80162978;
    t = (HatenaTask *)&tasks[battle_task_start(hatena_mark_task)];
    battle_bone_position(hatena_target, D_801518E4[hatena_target].bone[0], &t->pos);
    t->size = 0xDB6;
    t->rise = -0xDAC;
    t->pos.vy = 0;
    t->climb = 0x247;
    s = (HatenaTask *)&tasks[battle_task_start(hatena_burst_task)];
    s->pos = t->pos;
    s->size = 0x1B6D;
}

/* The first of the targets takes it. */
void hatena_setup(int targets, int attacker)
{
    int i, n;

    hatena_flip = (int *)&D_80162978[battle_task_start(hatena_flip_task)];
    battle_queue_tim(hatena_tim, 0, 0, 0);
    for (i = 0, n = 0; i < 10; i++)
        if (targets >> i & 1)
            if (++n == 1)
                hatena_target = i;
    battle_task_start(hatena_begin_task);
    battle_sound(0x20, battle_pan_of_targets(targets), 0x85);
}
