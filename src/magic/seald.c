/* MAGIC/SEALD.BIN: 0x801B0000-0x801B0F64, then its texture, two models, the two packet buffers and the shards'
 * records. On the first target only: a seal (a model) at the hit bone, sized by the target, its triangles scattered
 * round it when the effect starts; from frame 1 they fly home over 12 frames, fading in, and the whole seal shows for
 * two; the screen flashes at 14-16, at 15 a second model spins at the bone, fading out. The target is hit at 32.
 * Sound 0x16D. GCC 2.6.3, ASPSX 2.21, -G0. */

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

/* libgte's inline macros as dethper.c has them; the NATIVE forms run them on the PC's GTE. */
#ifdef NATIVE
#define gte_ldv3(a, b, c)                                                                                              \
    (gte_write(0, ((unsigned int *)(a))[0]), gte_write(1, ((unsigned int *)(a))[1]),                                   \
     gte_write(2, ((unsigned int *)(b))[0]), gte_write(3, ((unsigned int *)(b))[1]),                                   \
     gte_write(4, ((unsigned int *)(c))[0]), gte_write(5, ((unsigned int *)(c))[1]))
#define gte_rtpt() gte_cmd(0x280030)
#define gte_nclip() gte_cmd(0x1400006)
#define gte_avsz3() gte_cmd(0x158002D)
#define gte_stopz(p) (*(int *)(p) = gte_read(24))
#define gte_stotz(p) (*(int *)(p) = gte_read(7))
#define gte_stsxy3(a, b, c) (*(int *)(a) = gte_read(12), *(int *)(b) = gte_read(13), *(int *)(c) = gte_read(14))
#else
#define gte_ldv3(a, b, c)                                                                                              \
    __asm__ volatile("lwc2 $0, 0(%0)\nlwc2 $1, 4(%0)\nlwc2 $2, 0(%1)\nlwc2 $3, 4(%1)\nlwc2 $4, 0(%2)\nlwc2 $5, 4(%2)" \
                     :                                                                                                 \
                     : "r"(a), "r"(b), "r"(c))
#define gte_rtpt() __asm__ volatile("nop\nnop\n.word 0x4A280030")
#define gte_nclip() __asm__ volatile("nop\nnop\n.word 0x4B400006")
#define gte_avsz3() __asm__ volatile("nop\nnop\n.word 0x4B58002D")
#define gte_stopz(p) __asm__ volatile("swc2 $24, 0(%0)" : : "r"(p) : "memory")
#define gte_stotz(p) __asm__ volatile("swc2 $7, 0(%0)" : : "r"(p) : "memory")
#define gte_stsxy3(a, b, c)                                                                                            \
    __asm__ volatile("swc2 $12, 0(%0)\nswc2 $13, 0(%1)\nswc2 $14, 0(%2)" : : "r"(a), "r"(b), "r"(c) : "memory")
#endif

/* A model's textured triangles as the shard code reads them: corners (byte offsets into the vertices), then the
 * texture's corners (the first with the CLUT, the second gets the page). */
typedef struct {
    unsigned short v[3], pad;
    unsigned int uv0;
    unsigned short uv1, uv2;
} SealdTexTri;

/* A shard: one triangle of the seal, how far it is from home and its step back each frame. */
typedef struct {
    short pad[4];
    SVECTOR pos;
    SVECTOR vel;
} SealdShard;

/* The scratchpad's work while the seal is broken into shards or drawn as them (dethper.c's DethperJob). */
typedef struct {
    int *model;
    unsigned int *ot;
    int depth; /* the ordering table's, in bits */
    void *packet;
    int tpage; /* the polygon lists' header, its high half */
    int clip;  /* nclip's result */
    int pad18;
    int otz;
    int pad20;
    int shard; /* the next */
    int pad28[22];
    VECTOR a, b, n;
    int padB0[2];
    SVECTOR v[3];
} SealdJob;
#define JOB ((SealdJob *)0x1F800000)
#define DRAW ((BattleDraw *)0x1F800000)

/* Every task of the file sees its slot this way. */
typedef struct {
    short state, frame;
    SVECTOR pos; /* the target's hit bone */
    short rx, drx, ry, dry, rz, drz; /* the spinning model's turn and its spin */
    short size;
    short size2; /* the spinning model's */
} SealdTask;

int OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
int VectorNormal(VECTOR *v0, VECTOR *v1);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
int rand(void);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_fade_in(int n);
void battle_fade_out(int n);

extern volatile int D_800F8368; /* which frame's buffers */

extern unsigned char seald_tim[]; /* the texture (a TIM) */
extern int seald_seal_model[];           /* the seal */
extern unsigned char seald_spin_model[]; /* the spinning model */
extern unsigned char seald_packets0[0xC000], seald_packets1[0xC000]; /* the packets of the two frames */
extern void *seald_packet;           /* the next free packet */
extern int *seald_flip;            /* the flip task's record: ended by a word store */
extern int seald_target;             /* the target */
extern SealdShard seald_shards[];    /* the shards */

void seald_begin(int targets, int arg);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void seald_flip_task(void)
{
    seald_packet = !D_800F8368 ? seald_packets0 : seald_packets1;
    if (D_80162080 < 2)
        *seald_flip = -1;
}

void seald_start(int targets, int arg)
{
    seald_begin(targets, arg);
}

/* Makes a shard of each triangle, 1000-4999 out along its face's normal (the first 128 flipped), coming home at a
 * twelfth of that a frame; gives back the list's end. */
unsigned short *seald_make_tris(SealdJob *job, unsigned char *verts, unsigned short *list)
{
    int i;
    int k = job->shard;
    int n = *list;
    SealdTexTri *p = (SealdTexTri *)(list + 2);
    SVECTOR *a, *b, *c;
    int far, step;

    for (i = 0; i < n; i++) {
        b = (SVECTOR *)(verts + p->v[1]);
        c = (SVECTOR *)(verts + p->v[2]);
        a = (SVECTOR *)(verts + p->v[0]);
        job->a.vx = b->vx - c->vx;
        job->a.vy = b->vy - c->vy;
        job->a.vz = b->vz - c->vz;
        job->b.vx = a->vx - b->vx;
        job->b.vy = a->vy - b->vy;
        job->b.vz = a->vz - b->vz;
        far = rand() % 4000 + 1000;
        step = far / 12;
        OuterProduct12(&job->a, &job->b, &job->n);
        VectorNormal(&job->n, &job->n);
        if (i < 128) {
            job->n.vx = -job->n.vx;
            job->n.vy = -job->n.vy;
            job->n.vz = -job->n.vz;
        }
        seald_shards[k].pos.vx = far * job->n.vx >> 12;
        seald_shards[k].pos.vy = far * job->n.vy >> 12;
        seald_shards[k].pos.vz = far * job->n.vz >> 12;
        seald_shards[k].vel.vx = step * job->n.vx >> 12;
        seald_shards[k].vel.vy = step * job->n.vy >> 12;
        seald_shards[k].vel.vz = step * job->n.vz >> 12;
        k++;
        p++;
    }
    job->shard = k;
    return (unsigned short *)p;
}

/* Makes the model's shards, on the scratchpad's stack. */
void seald_make_shards(SealdJob *job)
{
    int *model = job->model;
    unsigned char *verts = (unsigned char *)(model + 1);
    unsigned short *list = (unsigned short *)(verts + *model);

    job->shard = 0;
    SetSpadStack(0x1F8003FC);
    seald_make_tris(job, verts, list);
    ResetSpadStack();
}

/* Draws the triangles as shards, each moved out by how far it is from home (which shrinks by its step), fading in
 * over 8 frames; gives back the list's end. */
unsigned short *seald_draw_tris(SealdJob *job, unsigned char *verts, unsigned short *list, int frame)
{
    int shift, rgbc;
    int k = job->shard;
    int n = *list;
    int i, x, y, z;
    SealdTexTri *p;
    POLY_FT3 *packet;

    shift = 14 - job->depth;
    if (frame < 8) {
        rgbc = frame * 0xF0F0F;
        rgbc |= 0x26000000;
    } else
        rgbc = 0x26808080;
    p = (SealdTexTri *)(list + 2);
    packet = job->packet;
    for (i = 0; i < n; i++, k++, p++) {
        job->v[0] = *(SVECTOR *)(verts + p->v[0]);
        job->v[1] = *(SVECTOR *)(verts + p->v[1]);
        job->v[2] = *(SVECTOR *)(verts + p->v[2]);
        x = seald_shards[k].pos.vx;
        y = seald_shards[k].pos.vy;
        z = seald_shards[k].pos.vz;
        if (!D_80062D98) {
            seald_shards[k].pos.vx -= seald_shards[k].vel.vx;
            seald_shards[k].pos.vy -= seald_shards[k].vel.vy;
            seald_shards[k].pos.vz -= seald_shards[k].vel.vz;
        }
        job->v[0].vx += x;
        job->v[0].vy += y;
        job->v[0].vz += z;
        job->v[1].vx += x;
        job->v[1].vy += y;
        job->v[1].vz += z;
        job->v[2].vx += x;
        job->v[2].vy += y;
        job->v[2].vz += z;
        gte_ldv3(&job->v[0], &job->v[1], &job->v[2]);
        gte_rtpt();
        setlen(packet, 7);
        setcode(packet, 0x24);
        *(int *)&packet->r0 = rgbc;
        *(int *)&packet->u1 = p->uv1 | job->tpage;
        *(int *)&packet->u0 = p->uv0;
        gte_nclip();
        *(unsigned short *)&packet->u2 = p->uv2;
        gte_stopz(&job->clip);
        gte_stsxy3(&packet->x0, &packet->x1, &packet->x2);
        gte_avsz3();
        gte_stotz(&job->otz);
        addPrim(job->ot + (job->otz >> shift), packet);
        packet++;
    }
    job->shard = k;
    job->packet = packet;
    return (unsigned short *)p;
}

/* Draws the model as its shards, frame frames into their flight, on the scratchpad's stack; gives back the next
 * free packet. */
void *seald_draw_shards(SealdJob *job, int frame)
{
    int *model = job->model;
    unsigned char *verts = (unsigned char *)(model + 1);
    unsigned short *list = (unsigned short *)(verts + *model);

    job->tpage = *(int *)list & 0xFFFF0000;
    job->shard = 0;
    SetSpadStack(0x1F8003FC);
    seald_draw_tris(job, verts, list, frame);
    ResetSpadStack();
    return job->packet;
}

/* The second model, spinning at the hit bone, fading out from frame 12, 24 frames. */
void seald_spin_task(void)
{
    SealdTask *t = (SealdTask *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    rot.vx = t->rx;
    rot.vy = t->ry;
    rot.vz = t->rz;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->size;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = seald_spin_model;
    DRAW->flags = 0x88;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    if (t->frame >= 12)
        DRAW->shade = (t->frame - 12) * 341;
    SetFarColor(0, 0, 0);
    seald_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, seald_packet);
    if (t->frame >= 24)
        t->state = -1;
    if (D_80062D98)
        return;
    t->rx += t->drx;
    t->ry += t->dry;
    t->rz += t->drz;
    t->frame++;
}

/* The seal at the hit bone: its shards flying home for 12 frames, then whole to 14. */
void seald_seal_task(void)
{
    SealdTask *t = (SealdTask *)&D_80162978[D_8015169C];
    SVECTOR rot, unused;
    MATRIX m;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->size;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    if (t->frame >= 12) {
        DRAW->model = seald_seal_model;
        DRAW->flags = 8;
        DRAW->uv = 0;
        DRAW->shade = 0x80;
        DRAW->tpage = 0x20;
        DRAW->clut = 0;
        seald_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, seald_packet);
    } else {
        JOB->model = seald_seal_model;
        JOB->depth = 12;
        JOB->ot = D_801517C0->ot;
        JOB->packet = seald_packet;
        seald_packet = seald_draw_shards(JOB, t->frame);
    }
    if (t->frame >= 14)
        t->state = -1;
    if (D_80062D98)
        return;
    t->frame++;
}

/* The effect's clock, 45 frames: the seal at 1, the flash at 14-16, the spinning model at 15, the hit at 32. */
void seald_main_task(void)
{
    BattleTask *tasks = D_80162978;
    SealdTask *t = (SealdTask *)&tasks[D_8015169C];
    SealdTask *p;

    if (D_80062D98)
        return;
    if (t->frame == 1) {
        p = (SealdTask *)&tasks[battle_task_start(seald_seal_task)];
        p->pos = t->pos;
        p->size = t->size;
    }
    if (t->frame == 14)
        battle_fade_in(1);
    if (t->frame == 16)
        battle_fade_out(3);
    if (t->frame == 15) {
        p = (SealdTask *)&tasks[battle_task_start(seald_spin_task)];
        p->pos = t->pos;
        p->rx = 0;
        p->drx = rand() % 16 + 42;
        p->ry = 16;
        p->dry = rand() % 8 + 8;
        p->rz = 4;
        p->drz = rand() % 24 + 32;
        p->size = t->size2;
    }
    if (t->frame == 32)
        battle_queue_target_hit(seald_target);
    if (t->frame >= 44)
        t->state = -1;
    t->frame++;
}

/* Starts the clock at the target's hit bone, the seal and the spinning model sized by the target, and makes the
 * seal's shards; then ends. */
void seald_begin_task(void)
{
    BattleTask *tasks;
    SealdTask *t;
    int size;

    t = (SealdTask *)&D_80162978[D_8015169C];
    t->state = -1;
    tasks = D_80162978;
    t = (SealdTask *)&tasks[battle_task_start(seald_main_task)];
    battle_bone_position(seald_target, D_801518E4[seald_target].bone[0], &t->pos);
    size = D_801518E4[seald_target].size + 0x120;
    if (size > 0x76C)
        size = 0x76C;
    t->size = (size << 12) / 1000;
    size += 0x240;
    t->size2 = (size << 12) / 425;
    JOB->model = seald_seal_model;
    seald_make_shards(JOB);
}

/* The first of the targets takes it. */
void seald_begin(int targets, int arg)
{
    int i, n;

    seald_flip = (int *)&D_80162978[battle_task_start(seald_flip_task)];
    battle_queue_tim(seald_tim, 0, 0, 0);
    for (i = 0, n = 0; i < 10; i++)
        if (targets >> i & 1)
            if (++n == 1)
                seald_target = i;
    battle_task_start(seald_begin_task);
    battle_sound(0x20, battle_pan_of_targets(targets), 0x16D);
}
