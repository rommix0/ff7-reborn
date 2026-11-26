/* MAGIC/DEBARIA.BIN, DeBarrier: 0x801B0000-0x801B136C, then its models and tables to 0x801CDB24. On each target, 3
 * frames apart, a flash, then a crystal that breaks into shards falling away while sound 0x7F plays. GCC 2.6.3,
 * ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* Runs calls on a stack at the top of the scratchpad, as the game does for its heavier per-frame work. */
#ifdef NATIVE
#define SetSpadStack(addr)
#define ResetSpadStack()
#else
#define SetSpadStack(addr)                                                                                             \
    __asm__ volatile("move $8, %0\nsw $29, 0($8)\naddiu $8, $8, -4\nmove $29, $8" : : "r"(addr) : "$2", "$8", "memory")
#define ResetSpadStack() __asm__ volatile("addiu $sp, $sp, 4\nlw $sp, 0($sp)" : : : "memory")
#endif

/* libgte's inline macros as the game has them: straight from the pointers' registers (_r), single moves and
 * commands; the NATIVE forms run them on the PC's GTE. */
#ifdef NATIVE
#define gte_SetRotMatrix_r(r) gte_SetRotMatrix(r)
#define gte_SetTransMatrix_r(r) gte_SetTransMatrix(r)
#define gte_ldclmv_r(m) gte_ldclmv(m)
#define gte_stclmv_r(m) gte_stclmv(m)
#define gte_ldlv0_r(v) gte_ldlv0(v)
#define gte_stlvl_r(v) gte_stlvl(v)
#define gte_ldv3(a, b, c)                                                                                              \
    (gte_write(0, ((unsigned int *)(a))[0]), gte_write(1, ((unsigned int *)(a))[1]),                                   \
     gte_write(2, ((unsigned int *)(b))[0]), gte_write(3, ((unsigned int *)(b))[1]),                                   \
     gte_write(4, ((unsigned int *)(c))[0]), gte_write(5, ((unsigned int *)(c))[1]))
#define gte_rtpt() gte_cmd(0x280030)
#define gte_nclip() gte_cmd(0x1400006)
#define gte_avsz3() gte_cmd(0x158002D)
#define gte_dpct() gte_cmd(0xF8002A)
#define gte_stopz(p) (*(int *)(p) = gte_read(24))
#define gte_stotz(p) (*(int *)(p) = gte_read(7))
#define gte_stsxy3(a, b, c)                                                                                            \
    (*(unsigned int *)(a) = gte_read(12), *(unsigned int *)(b) = gte_read(13), *(unsigned int *)(c) = gte_read(14))
#define gte_ldrgb(p) gte_write(6, *(unsigned int *)(p))
#define gte_ldrgb3(a, b, c)                                                                                            \
    (gte_write(20, *(unsigned int *)(a)), gte_write(21, *(unsigned int *)(b)), gte_write(22, *(unsigned int *)(c)))
#define gte_strgb3(a, b, c)                                                                                            \
    (*(unsigned int *)(a) = gte_read(20), *(unsigned int *)(b) = gte_read(21), *(unsigned int *)(c) = gte_read(22))
#define gte_lddp(v) gte_write(8, (v))
#else
#define gte_SetRotMatrix_r(r)                                                                                          \
    __asm__ volatile("lw $12, 0(%0)\nlw $13, 4(%0)\nctc2 $12, $0\nctc2 $13, $1\nlw $12, 8(%0)\nlw $13, 12(%0)\n"       \
                     "lw $14, 16(%0)\nctc2 $12, $2\nctc2 $13, $3\nctc2 $14, $4"                                        \
                     :                                                                                                 \
                     : "r"(r)                                                                                          \
                     : "$12", "$13", "$14")
#define gte_SetTransMatrix_r(r)                                                                                        \
    __asm__ volatile("lw $12, 20(%0)\nlw $13, 24(%0)\nctc2 $12, $5\nlw $14, 28(%0)\nctc2 $13, $6\nctc2 $14, $7"        \
                     :                                                                                                 \
                     : "r"(r)                                                                                          \
                     : "$12", "$13", "$14")
#define gte_ldclmv_r(m)                                                                                                \
    __asm__ volatile("lhu $12, 0(%0)\nlhu $13, 6(%0)\nlhu $14, 12(%0)\nmtc2 $12, $9\nmtc2 $13, $10\nmtc2 $14, $11"     \
                     :                                                                                                 \
                     : "r"(m)                                                                                          \
                     : "$12", "$13", "$14")
#define gte_stclmv_r(m)                                                                                                \
    __asm__ volatile("mfc2 $12, $9\nmfc2 $13, $10\nmfc2 $14, $11\nsh $12, 0(%0)\nsh $13, 6(%0)\nsh $14, 12(%0)"        \
                     :                                                                                                 \
                     : "r"(m)                                                                                          \
                     : "$12", "$13", "$14", "memory")
#define gte_ldlv0_r(v)                                                                                                 \
    __asm__ volatile("lhu $13, 4(%0)\nlhu $12, 0(%0)\nsll $13, $13, 16\nor $12, $12, $13\n"                           \
                     "mtc2 $12, $0\nlwc2 $1, 8(%0)"                                                                    \
                     :                                                                                                 \
                     : "r"(v)                                                                                          \
                     : "$12", "$13")
#define gte_stlvl_r(v) __asm__ volatile("swc2 $9, 0(%0)\nswc2 $10, 4(%0)\nswc2 $11, 8(%0)" : : "r"(v) : "memory")
#define gte_ldv3(a, b, c)                                                                                              \
    __asm__ volatile("lwc2 $0, 0(%0)\nlwc2 $1, 4(%0)\nlwc2 $2, 0(%1)\nlwc2 $3, 4(%1)\nlwc2 $4, 0(%2)\nlwc2 $5, 4(%2)"  \
                     :                                                                                                 \
                     : "r"(a), "r"(b), "r"(c))
#define gte_rtpt() __asm__ volatile("nop\nnop\n.word 0x4A280030")
#define gte_nclip() __asm__ volatile("nop\nnop\n.word 0x4B400006")
#define gte_avsz3() __asm__ volatile("nop\nnop\n.word 0x4B58002D")
#define gte_dpct() __asm__ volatile("nop\nnop\n.word 0x4AF8002A")
#define gte_stopz(p) __asm__ volatile("swc2 $24, 0(%0)" : : "r"(p) : "memory")
#define gte_stotz(p) __asm__ volatile("swc2 $7, 0(%0)" : : "r"(p) : "memory")
#define gte_stsxy3(a, b, c)                                                                                            \
    __asm__ volatile("swc2 $12, 0(%0)\nswc2 $13, 0(%1)\nswc2 $14, 0(%2)" : : "r"(a), "r"(b), "r"(c) : "memory")
#define gte_ldrgb(p) __asm__ volatile("lwc2 $6, 0(%0)" : : "r"(p))
#define gte_ldrgb3(a, b, c)                                                                                            \
    __asm__ volatile("lwc2 $20, 0(%0)\nlwc2 $21, 0(%1)\nlwc2 $22, 0(%2)" : : "r"(a), "r"(b), "r"(c))
#define gte_strgb3(a, b, c)                                                                                            \
    __asm__ volatile("swc2 $20, 0(%0)\nswc2 $21, 0(%1)\nswc2 $22, 0(%2)" : : "r"(a), "r"(b), "r"(c) : "memory")
#define gte_lddp(v) __asm__ volatile("mtc2 %0, $8" : : "r"(v))
#endif

/* The flash and the crystal on a target: at pos, pushed dist back along the turn ry, scaled. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short ry, dist;
    short scale;
    short target; /* the crystal's */
    short group; /* the crystal's: its shards' set in debaria_shards */
} DebariaCrystal;

/* A shard: a triangle of the crystal, turning about its middle. pos its middle (pad the frame it starts to fall), rot
 * its turn (pad its frames fallen), spin the turn's step (vy how far it has fallen, pad its pull). */
typedef struct {
    SVECTOR pos, rot, spin;
} DebariaShard;

/* A triangle of a model: its corners (byte offsets into the vertices) and their colours. */
typedef struct {
    unsigned short v[3], pad;
    unsigned int rgb[3];
} DebariaTri;

/* The scratchpad's work while the crystal is broken into shards. */
typedef struct {
    int *model;
    unsigned int *ot;
    int depth; /* the ordering table's, in bits */
    POLY_G3 *packet;
    int x10; /* the triangle list's header, its high half */
    int nclip;
    int pad18;
    int otz;
    int pad20;
    int shard; /* the next */
    int pad28;
    int group;
    MATRIX camera;
    MATRIX m;
    VECTOR scale;
    int pad80[6];
    SVECTOR v[3];
    int padB0[2];
    SVECTOR center;
} DebariaJob;

#define JOB ((DebariaJob *)0x1F800000)
#define DRAW ((BattleDraw *)0x1F800000)

extern int debaria_crystal_model[]; /* the crystal's model */
extern unsigned char debaria_flash_model[]; /* the flash's */
extern short debaria_sine[]; /* sine, a quarter turn */
extern short debaria_fade[18]; /* a falling shard's fade by its frames fallen */
extern unsigned char debaria_packets0[0xC000], debaria_packets1[0xC000]; /* the packets of this frame and the last */
extern void *debaria_packet; /* the next free packet */
extern int *debaria_flip; /* the flipping task's record */
extern int debaria_crystals; /* the crystals started */
extern DebariaShard debaria_shards[][64];

MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
VECTOR *ApplyMatrix(MATRIX *m, SVECTOR *v0, VECTOR *v1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
int battle_pan_of(SVECTOR *v);
void battle_fade_in(int n);
void battle_fade_out(int n);

int *debaria_make_shards(DebariaJob *job, unsigned char *verts, int *tris);
int *debaria_draw_shards(DebariaJob *job, unsigned char *verts, int *tris, int frame);
void debaria_rot_matrix(SVECTOR *r, MATRIX *m, VECTOR *s);
void debaria_target(int target, int attacker);
void debaria_begin(int targets, int attacker);

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void debaria_flip_task(void)
{
    debaria_packet = !D_800F8368 ? debaria_packets0 : debaria_packets1;
    if (D_80162080 < 2)
        *debaria_flip = -1;
}

/* Makes a shard of each triangle at its middle: the farther back it is, the later it falls. */
int *debaria_make_shards(DebariaJob *job, unsigned char *verts, int *tris)
{
    int i, x, y, z, r;
    DebariaTri *p = (DebariaTri *)(tris + 1);
    int k = job->shard;
    int n = *tris;
    int group = job->group;
    int spread = 25000;
    SVECTOR *v;

    for (i = 0; i < n; i++) {
        v = (SVECTOR *)(verts + p->v[0]);
        x = v->vx;
        y = v->vy;
        z = v->vz;
        v = (SVECTOR *)(verts + p->v[1]);
        x += v->vx;
        y += v->vy;
        z += v->vz;
        v = (SVECTOR *)(verts + p->v[2]);
        x += v->vx;
        y += v->vy;
        z += v->vz;
        x /= 3;
        y /= 3;
        z /= 3;
        debaria_shards[group][k].pos.vz = z;
        z = z * z / spread;
        debaria_shards[group][k].pos.vx = x;
        debaria_shards[group][k].pos.vy = y;
        debaria_shards[group][k].pos.pad = 10 - z;
        debaria_shards[group][k].rot.vx = debaria_shards[group][k].rot.vy = debaria_shards[group][k].rot.vz =
            debaria_shards[group][k].rot.pad = 0;
        r = rand();
        if (r & 0x800)
            debaria_shards[group][k].spin.vx = (r & 7) * 12;
        else
            debaria_shards[group][k].spin.vx = -((r & 7) * 12);
        debaria_shards[group][k].spin.vy = 0;
        if (r & 0x204080)
            debaria_shards[group][k].spin.vz = (r >> 3 & 7) * 12;
        else
            debaria_shards[group][k].spin.vz = -((r >> 3 & 7) * 12);
        debaria_shards[group][k].spin.pad = (z + 8) * ((r & 3) + 8);
        k++;
        p++;
    }
    job->shard = k;
    return (int *)p;
}

/* Breaks the model into shards, on the scratchpad's stack. */
void debaria_shatter(DebariaJob *job)
{
    int *model = job->model;
    unsigned char *verts = (unsigned char *)(model + 1);
    int *tris = (int *)(verts + *model);

    job->shard = 0;
    SetSpadStack(0x1F8003FC);
    debaria_make_shards(job, verts, tris + 2);
    ResetSpadStack();
}

/* Draws the shards: each turns about its middle and falls away once its frame comes, fading as it falls. */
#ifdef NON_MATCHING
/* Registers: the game keeps p, &p->rgb[2] and the packet's code byte in s4, s5, s3; this C in s5, s3, s4 (as
 * brizag_draw_falling). */
int *debaria_draw_shards(DebariaJob *job, unsigned char *verts, int *tris, int frame)
{
    DebariaTri *p = (DebariaTri *)(tris + 1);
    int i, dq;
    int shift = 14 - job->depth;
    int k = job->shard;
    POLY_G3 *packet = job->packet;
    int n = *tris;
    int group = job->group;

    for (i = 0; i < n; i++, k++, p++) {
        if (debaria_shards[group][k].rot.pad < 18 && debaria_shards[group][k].pos.pad < frame) {
            job->center = debaria_shards[group][k].pos;
            job->v[0] = *(SVECTOR *)(verts + p->v[0]);
            job->v[0].vx -= job->center.vx;
            job->v[0].vy -= job->center.vy;
            job->v[0].vz -= job->center.vz;
            job->v[1] = *(SVECTOR *)(verts + p->v[1]);
            job->v[1].vx -= job->center.vx;
            job->v[1].vy -= job->center.vy;
            job->v[1].vz -= job->center.vz;
            job->v[2] = *(SVECTOR *)(verts + p->v[2]);
            job->v[2].vx -= job->center.vx;
            job->v[2].vy -= job->center.vy;
            job->v[2].vz -= job->center.vz;
            job->m.t[0] = job->center.vx;
            job->m.t[1] = job->center.vy;
            job->m.t[2] = job->center.vz;
            if (debaria_shards[group][k].pos.pad < frame) {
                job->m.t[2] += debaria_shards[group][k].spin.vy;
                if (!D_80062D98) {
                    debaria_shards[group][k].rot.vx += debaria_shards[group][k].spin.vx;
                    debaria_shards[group][k].rot.vz += debaria_shards[group][k].spin.vz;
                    debaria_shards[group][k].spin.vy += debaria_shards[group][k].spin.pad;
                    debaria_shards[group][k].rot.pad++;
                }
            }
            debaria_rot_matrix(&debaria_shards[group][k].rot, &job->m, &job->scale);
            gte_SetRotMatrix_r(&job->camera);
            gte_ldclmv_r(&job->m);
            gte_rtir();
            gte_stclmv_r(&job->m);
            gte_ldclmv_r(&job->m.m[0][1]);
            gte_rtir();
            gte_stclmv_r(&job->m.m[0][1]);
            gte_ldclmv_r(&job->m.m[0][2]);
            gte_rtir();
            gte_stclmv_r(&job->m.m[0][2]);
            gte_SetTransMatrix_r(&job->camera);
            gte_ldlv0_r(job->m.t);
            gte_rt();
            gte_stlvl_r(job->m.t);
            gte_SetRotMatrix_r(&job->m);
            gte_SetTransMatrix_r(&job->m);
            gte_ldv3(&job->v[0], &job->v[1], &job->v[2]);
            gte_rtpt();
            setlen(packet, 6);
            setcode(packet, 0x30);
            dq = debaria_fade[debaria_shards[group][k].rot.pad];
            gte_nclip();
            gte_stopz(&job->nclip);
            gte_stsxy3(&packet->x0, &packet->x1, &packet->x2);
            gte_avsz3();
            gte_stotz(&job->otz);
            gte_ldrgb3(&p->rgb[0], &p->rgb[1], &p->rgb[2]);
            gte_ldrgb(&p->rgb[2]);
            gte_lddp(dq);
            gte_dpct();
            gte_strgb3(&packet->r0, &packet->r1, &packet->r2);
            setcode(packet, 0x32);
            addPrim(job->ot + (job->otz >> shift), packet);
            packet++;
        }
    }
    job->shard = k;
    job->packet = packet;
    return (int *)p;
}
#else
INCLUDE_ASM("asm/magic/debaria/nonmatchings/debaria", debaria_draw_shards);
#endif

/* Sine of a 4096-step turn, from the quarter table. */
int debaria_sin(int a)
{
    int r;

    a &= 0xFFF;
    if (a < 0x800) {
        if (a < 0x400)
            r = debaria_sine[a];
        else
            r = debaria_sine[0x800 - a];
    } else if (a < 0xC00)
        r = -debaria_sine[a - 0x800];
    else
        r = -debaria_sine[0x1000 - a];
    return r;
}

/* Cosine, from the same table. */
int debaria_cos(int a)
{
    int r;

    a &= 0xFFF;
    if (a < 0x800) {
        if (a < 0x400)
            r = debaria_sine[0x400 - a];
        else
            r = -debaria_sine[a - 0x400];
    } else if (a < 0xC00)
        r = -debaria_sine[0xC00 - a];
    else
        r = debaria_sine[a - 0xC00];
    return r;
}

/* m = the turn r, from the file's own sine table (RotMatrix); s is passed but not used. */
void debaria_rot_matrix(SVECTOR *r, MATRIX *m, VECTOR *s)
{
    int cx = debaria_cos(r->vx);
    int cy = debaria_cos(r->vy);
    int cz = debaria_cos(r->vz);
    int sx = debaria_sin(r->vx);
    int sy = debaria_sin(r->vy);
    int sz = debaria_sin(r->vz);
    int czsy = cz * -sy >> 12;
    int szsy = sz * -sy >> 12;

    m->m[0][0] = cz * cy >> 12;
    m->m[1][0] = (sz * cx >> 12) - (czsy * sx >> 12);
    m->m[2][0] = (sz * sx >> 12) + (czsy * cx >> 12);
    m->m[0][1] = -sz * cy >> 12;
    m->m[1][1] = (cz * cx >> 12) + (szsy * sx >> 12);
    m->m[2][1] = (cz * sx >> 12) - (szsy * cx >> 12);
    m->m[0][2] = sy;
    m->m[1][2] = -cy * sx >> 12;
    m->m[2][2] = cy * cx >> 12;
}

/* Draws the shards on the scratchpad's stack; gives back the next free packet. */
void *debaria_fall(DebariaJob *job, int frame)
{
    int *model = job->model;
    unsigned char *verts = (unsigned char *)(model + 1);
    int *tris = (int *)(verts + *model);

    job->x10 = *tris & 0xFFFF0000;
    job->shard = 0;
    SetSpadStack(0x1F8003FC);
    debaria_draw_shards(job, verts, tris + 2, frame);
    ResetSpadStack();
    return job->packet;
}

/* The entry BATTLE.X calls. */
void debaria_start(int targets, int attacker)
{
    debaria_begin(targets, attacker);
}

/* The crystal: its shards fall for 30 frames; the target is hit on frame 22. */
void debaria_crystal_task(void)
{
    DebariaCrystal *t = (DebariaCrystal *)&D_80162978[D_8015169C];
    SVECTOR rot, v;
    MATRIX m;
    VECTOR unused; /* the game's frame has room for it */

    SetFarColor(0, 0, 0);
    JOB->model = debaria_crystal_model;
    JOB->depth = 12;
    JOB->ot = D_801517C0->ot;
    JOB->packet = debaria_packet;
    JOB->group = t->group;
    rot.vx = 0;
    rot.vy = t->ry;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    v.vx = 0;
    v.vy = 0;
    v.vz = -t->dist;
    ApplyMatrix(&m, &v, (VECTOR *)m.t);
    m.t[0] += t->pos.vx;
    m.t[1] += t->pos.vy;
    m.t[2] += t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &JOB->camera);
    JOB->scale.vx = JOB->scale.vy = JOB->scale.vz = t->scale;
    ScaleMatrix(&JOB->camera, &JOB->scale);
    debaria_packet = debaria_fall(JOB, t->frame);
    if (t->frame >= 30)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame == 22)
        battle_queue_target_hit(t->target);
    t->frame++;
}

/* The flash: 4 frames, half size on the first and last, while the scene fades in and out. */
void debaria_flash_task(void)
{
    DebariaCrystal *t = (DebariaCrystal *)&D_80162978[D_8015169C];
    SVECTOR rot, unused, v;
    MATRIX m, unused2; /* the game's frame has room for them */
    short s;

    rot.vx = 0;
    rot.vy = t->ry;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    v.vx = 0;
    v.vy = 0;
    v.vz = -t->dist;
    ApplyMatrixSV(&m, &v, &v);
    v.vx += t->pos.vx;
    v.vy += t->pos.vy;
    v.vz += t->pos.vz;
    switch (t->frame) {
    case 1:
    case 2:
        s = t->scale;
        break;
    case 0:
    case 3:
        s = t->scale >> 1;
        break;
    default:
        s = 0;
    }
    battle_place_scaled(&v, s, 0);
    DRAW->model = debaria_flash_model;
    DRAW->flags = 0x88;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    debaria_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, debaria_packet);
    if (t->frame >= 3)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame == 1)
        battle_fade_in(1);
    if (t->frame == 2)
        battle_fade_out(1);
    t->frame++;
}

/* A target: the flash and the crystal at its hit bone, in front of it by its size, and the crystal broken. */
void debaria_target(int target, int attacker)
{
    DebariaCrystal *f = (DebariaCrystal *)&D_80162978[battle_task_start(debaria_flash_task)];
    DebariaCrystal *c = (DebariaCrystal *)&D_80162978[battle_task_start(debaria_crystal_task)];
    int d;

    battle_bone_position(target, D_801518E4[target].bone[0], &f->pos);
    c->pos = f->pos;
    f->ry = c->ry = D_801518E4[target].node.rot.vy;
    d = D_801518E4[target].size + 224;
    if (d > 1900)
        d = 1900;
    c->dist = d;
    f->dist = d + 250;
    if (d > 1266)
        d = 1266;
    f->scale = (d << 12) / 375;
    c->target = target;
    c->group = debaria_crystals;
    c->scale = (d << 12) / 500;
    JOB->model = debaria_crystal_model;
    debaria_crystals++;
    JOB->group = c->group;
    debaria_shatter(JOB);
    battle_sound(0x20, battle_pan_of(&f->pos), 0x7F);
}

void debaria_begin(int targets, int attacker)
{
    debaria_flip = (int *)&D_80162978[battle_task_start(debaria_flip_task)];
    battle_each_target(targets, attacker, 3, debaria_target);
    debaria_crystals = 0;
}
