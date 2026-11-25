/* MAGIC/ANGERMAX.BIN: 0x801B0000-0x801B0C60, then its texture, models and sprites. Its texture is queued; on frames 8,
 * 10, ... (a table) each hit actor in turn gets two shapes in the attacker's hands drawn, then at a random point of
 * its body a flash, a flipbook burst and 15 sparks thrown away from the attacker, and its hit shown. Sound 0x111 on
 * frame 8, 0xF per hit. GCC 2.6.3, ASPSX 2.21, -G0, its divides checked (--expand-div). */

#include "magic.h"

/* libgte's colour vector. */
typedef struct {
    unsigned char r, g, b, cd;
} CVECTOR;

/* A flipbook as battle_draw_sprite_set draws it (battle_scene.c's BattleSpriteSet). */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned int rgbc;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

/* A piece of a hit: the flash and the burst (dist pulls them toward the camera) and the sparks (a tile flying from
 * pos at d, slowing by an eighth a frame and falling, its colour fading over 5 frames). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short dx, dy, dz;
    short pad12;
    CVECTOR color;
    short dist;
} AngerBit;

/* The effect's run: on the frames of angermax_hit_frames hits the next actor of the hit list (hits counts them; -1 ends). */
typedef struct {
    short hits, frame;
} AngerRun;

/* The scratchpad as angermax_spark_task (the projected depth) and angermax_hit (the hit point and a spark's turn) use it. */
typedef struct {
    long z, p, flag;
} AngerDepth;
typedef struct {
    SVECTOR pos;
    SVECTOR v;
    MATRIX m;
} AngerAim;
/* As angermax_quad_task uses it: the point before the attacker, then the camera relative to the attacker. */
typedef struct {
    SVECTOR pos;
    MATRIX m;
} AngerFront;

/* An actor's matrix (0x40 bytes a record). */
typedef struct {
    MATRIX m;
    unsigned char pad20[0x20];
} BattleActorMatrix;
extern BattleActorMatrix D_800FA6E0[];

extern unsigned char D_801517F0[]; /* by hit: the actor */

long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
long RotAverage4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3,
                 long *p, long *flag);
void DpqColor(CVECTOR *v0, long p, CVECTOR *v1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
BattleHitRequest *battle_new_hit_request(int kind);
void battle_matrix_relative(MATRIX *a, MATRIX *b, MATRIX *out);
void battle_queue_tim(void *tim, short page, short x, short y);
int battle_pan_of(SVECTOR *v);

extern unsigned char angermax_tim[]; /* the texture (a TIM) */
extern unsigned char angermax_burst_frames[]; /* the burst's flipbook: +4 its frames */
extern unsigned char angermax_result[];
extern BattleDraw angermax_flash_draw;      /* the flash */
extern BattleSpriteSet angermax_burst; /* the burst */
extern AngerDepth *angermax_depth;
extern AngerAim *angermax_aim;
extern SVECTOR angermax_quad_corners, D_801BDDF4, D_801BDDFC, D_801BDE04; /* the quad's corners */
extern MATRIX angermax_quad_matrix;
extern SVECTOR angermax_quad_turn; /* the quad's turn */
extern SVECTOR angermax_front_point; /* before the attacker */
extern AngerFront *angermax_front;
extern MATRIX angermax_hand_matrix0, angermax_hand_matrix1; /* the two shapes in the attacker's hands */
extern BattleDraw angermax_hand_draw0, angermax_hand_draw1;
extern MATRIX *angermax_matrix;
extern int angermax_actor; /* the actor being hit */
extern short angermax_hit_frames[]; /* the frame of each hit */
extern unsigned char angermax_packets[2][0x10000]; /* past the file: the packets of this frame and the last */
extern void *angermax_packet; /* the next free packet */
extern int angermax_targets;   /* the targets */
extern int angermax_attacker;   /* the attacker */

void angermax_begin(int targets, int attacker);

unsigned char *angermax_start(int targets, int attacker)
{
    angermax_begin(targets, attacker);
    return angermax_result;
}

void angermax_flash_task(void)
{
    AngerBit *t = (AngerBit *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x800, t->dist);
    angermax_packet = battle_draw_part(&angermax_flash_draw, D_801517C0->ot, 12, angermax_packet);
    if (!D_80062D98)
        t->state = -1;
}

void angermax_burst_task(void)
{
    AngerBit *t = (AngerBit *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2000, t->dist);
    angermax_burst.frame = t->frame;
    angermax_packet = battle_draw_sprite_set(&angermax_burst, D_801517C0->ot, 12, angermax_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= angermax_burst_frames[4])
        t->state = -1;
}

void angermax_spark_task(void)
{
    AngerBit *t = (AngerBit *)&D_80162978[D_8015169C];
    TILE *p = angermax_packet;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    angermax_depth->z = RotTransPers(&t->pos, (long *)&p->x0, &angermax_depth->p, &angermax_depth->flag);
    if (!(angermax_depth->flag & 0x60000)) {
        p->tag = 0x3000000;
        SetFarColor(0, 0, 0);
        DpqColor(&t->color, (t->frame << 12) / 5, (CVECTOR *)&p->r0);
        *(int *)&p->w = 0x20002;
        AddPrim(&D_801517C0->ot[angermax_depth->z >> 2], p);
        angermax_packet = p + 1;
    }
    if (D_80062D98)
        return;
    if (++t->frame >= 5) {
        t->state = -1;
        return;
    }
    t->pos.vx += t->dx;
    t->pos.vy += t->dy;
    t->pos.vz += t->dz;
    t->dx = t->dx * 7 >> 3;
    t->dy = (t->dy * 7 >> 3) + 10;
    t->dz = t->dz * 7 >> 3;
}

/* The hit on actor: a flash, a burst and 15 sparks at a random point within its size of its hit bone. */
void angermax_hit(int actor)
{
    AngerBit *s;
    int size, i;

    battle_bone_position(actor, D_801518E4[actor].bone[0], &angermax_aim->pos);
    size = D_801518E4[actor].size;
    angermax_aim->pos.vx += rand() % (size / 2 * 2) - size / 2;
    angermax_aim->pos.vy += rand() % (size / 2 * 2) - size / 2;
    angermax_aim->pos.vz += rand() % (size / 2 * 2) - size / 2;
    s = (AngerBit *)&D_80162978[battle_task_start(angermax_flash_task)];
    s->pos = angermax_aim->pos;
    s->dist = -size;
    s = (AngerBit *)&D_80162978[battle_task_start(angermax_burst_task)];
    s->pos = angermax_aim->pos;
    s->dist = -size;
    for (i = 0; i < 15; i++) {
        s = (AngerBit *)&D_80162978[battle_task_start(angermax_spark_task)];
        s->pos = angermax_aim->pos;
        s->color.r = 0xFF;
        s->color.g = rand();
        s->color.b = 0;
        s->color.cd = 0x62;
        angermax_aim->v.vx = rand() & 0xFFF;
        angermax_aim->v.vy = D_801518E4[angermax_attacker].node.rot.vy - 0x400;
        angermax_aim->v.vz = rand() % 256 + 0x300;
        RotMatrixYXZ(&angermax_aim->v, &angermax_aim->m);
        angermax_aim->v.vx = rand() % 200 + 300;
        angermax_aim->v.vy = 0;
        angermax_aim->v.vz = 0;
        ApplyMatrixSV(&angermax_aim->m, &angermax_aim->v, (SVECTOR *)&s->dx);
    }
}

/* A quad turned at random before the attacker, dimmed unless its state is 0. Nothing starts it. */
void angermax_quad_task(void)
{
    AngerRun *t = (AngerRun *)&D_80162978[D_8015169C];
    POLY_FT4 *p;
    MATRIX m;
    long z, pp, flag;

    battle_matrix_relative(&D_800FA63C.m, &D_800FA6E0[angermax_attacker].m, &angermax_front->m);
    ApplyMatrixSV(&angermax_front->m, &angermax_front_point, &angermax_front->pos);
    angermax_quad_turn.vy = rand() & 0x3FF;
    RotMatrixYXZ(&angermax_quad_turn, &angermax_quad_matrix);
    angermax_quad_matrix.t[0] = angermax_front->pos.vx + angermax_front->m.t[0];
    angermax_quad_matrix.t[2] = angermax_front->pos.vz + angermax_front->m.t[2];
    CompMatrix(&D_800FA63C.m, &angermax_quad_matrix, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    p = D_80163C74;
    z = RotAverage4(&angermax_quad_corners, &D_801BDDF4, &D_801BDDFC, &D_801BDE04, (long *)&p->x0, (long *)&p->x1,
                    (long *)&p->x2, (long *)&p->x3, &pp, &flag);
    if (z > 0) {
        p->tag = 0x9000000;
        if (!t->hits)
            *(int *)&p->r0 = 0x2E808080;
        else
            *(int *)&p->r0 = 0x2E202020;
        p->clut = 0x78C7;
        p->tpage = 0x3A;
        *(short *)&p->u0 = 0xC000;
        *(short *)&p->u1 = 0xC03F;
        *(short *)&p->u2 = 0xFF00;
        *(short *)&p->u3 = 0xFF3F;
        AddPrim(&D_801517C0->ot[z >> 2], p);
        D_80163C74 = p + 1;
    }
    t->hits = -1;
}

/* The two shapes in the attacker's hands, for a frame. */
void angermax_hands_task(void)
{
    AngerRun *t = (AngerRun *)&D_80162978[D_8015169C];

    CompMatrix(&D_800FA6E0[angermax_attacker].m, &angermax_hand_matrix0, angermax_matrix);
    SetRotMatrix(angermax_matrix);
    SetTransMatrix(angermax_matrix);
    angermax_packet = battle_draw_part(&angermax_hand_draw0, D_801517C0->ot, 12, angermax_packet);
    CompMatrix(&D_800FA6E0[angermax_attacker].m, &angermax_hand_matrix1, angermax_matrix);
    SetRotMatrix(angermax_matrix);
    SetTransMatrix(angermax_matrix);
    angermax_packet = battle_draw_part(&angermax_hand_draw1, D_801517C0->ot, 12, angermax_packet);
    t->hits = -1;
}

void angermax_run_task(void)
{
    AngerRun *t = (AngerRun *)&D_80162978[D_8015169C];
    BattleHitRequest *r;

    if (D_80062D98)
        return;
    if (t->frame == 8)
        battle_sound(0x28, battle_pan_of(&D_801518E4[angermax_attacker].node.pos), 0x111);
    if (t->frame == angermax_hit_frames[t->hits]) {
        angermax_actor = D_801517F0[t->hits];
        if (angermax_actor != 0xFF) {
            battle_task_start(angermax_hands_task);
            angermax_hit(angermax_actor);
            r = battle_new_hit_request(10);
            r->actor = angermax_actor;
            r->x10 = t->hits++;
            battle_sound(0x29, battle_pan_of(&D_801518E4[angermax_actor].node.pos), 0xF);
        } else {
            battle_sound(0x28, 0x40, 0);
            t->hits = -1;
        }
    }
    t->frame++;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void angermax_flip_task(void)
{
    AngerRun *t = (AngerRun *)&D_80162978[D_8015169C];

    angermax_packet = angermax_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->hits = -1;
}

void angermax_begin(int targets, int attacker)
{
    angermax_targets = targets;
    angermax_attacker = attacker;
    battle_queue_tim(angermax_tim, 0, 0, 0);
    battle_task_start(angermax_flip_task);
    ((AngerRun *)&D_80162978[battle_task_start(angermax_run_task)])->hits = 0;
}
