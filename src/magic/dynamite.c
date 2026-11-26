/* MAGIC/DYNAMITE.BIN, Dynamite: 0x801B0000-0x801B1484, then its texture, models and sprites. From frame 17 the
 * attacker holds a stick of dynamite, its fuse spitting sparks from frame 25; effect 0x116 at 42; at 70 it is thrown
 * from the attacker's hand at the targets' middle, spinning and still sparking, landing at 90 in a growing shock ring
 * and 20 splashes thrown off the ground, effect 0xFA; the hits at 110. Needs MASPSXFLAGS=--expand-div (its divides
 * carry break checks). */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* Every task of the file sees its slot this way; the timeline keeps the targets' middle in vel. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    short ry;
    short spin;
    short pad18;
    short kind; /* a splash's flipbook frame */
    short pad1C;
    short attacker;
} DynamiteTask;

/* A two-colour line (libgpu's LINE_G2). */
typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char r1, g1, b1, pad;
    short x1, y1;
} DynamiteLine;

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
int rand(void);
int ratan2(int y, int x);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
void RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void RotMatrix(SVECTOR *r, MATRIX *m);
void RotMatrixY(int a, MATRIX *m);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
void SetLineG2(void *p);

extern unsigned char dynamite_tim[]; /* the texture (a TIM) */
extern unsigned char dynamite_result[]; /* what the entry hands back */
extern SVECTOR dynamite_fuse_tip; /* the fuse's tip on the stick */
extern SVECTOR dynamite_spark_reach; /* a spark's reach (vz set at random) */
extern VECTOR dynamite_thrown_scale; /* the thrown stick's scale */
extern BattleDraw dynamite_thrown_draw; /* the thrown stick */
extern SVECTOR dynamite_thrown_rot; /* its turn */
extern VECTOR dynamite_held_scale; /* the held stick's scale */
extern BattleDraw dynamite_held_draw; /* the held stick */
extern BattleSpriteSet dynamite_splash_sprites; /* the splash */
extern BattleDraw dynamite_ring_draw; /* the shock ring */
extern unsigned char dynamite_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *dynamite_packet; /* the next free packet */
extern short dynamite_targets; /* the targets */

void dynamite_begin(int targets, int attacker);

unsigned char *dynamite_start(int targets, int attacker)
{
    dynamite_begin(targets, attacker);
    return dynamite_result;
}

/* The middle of the targets' hit bones; nothing here calls it (the setup uses BATTLE.X's). */
void dynamite_targets_middle(short mask, SVECTOR *out)
{
    VECTOR sum;
    SVECTOR p;
    short i, n;

    n = 0;
    sum.vx = sum.vy = sum.vz = 0;
    for (i = 0; i < 10; i++) {
        if (mask >> i & 1) {
            battle_bone_position(i, D_801518E4[i].bone[0], &p);
            n++;
            sum.vx += p.vx;
            sum.vy += p.vy;
            sum.vz += p.vz;
        }
    }
    out->vx = sum.vx / n;
    out->vy = sum.vy / n;
    out->vz = sum.vz / n;
}

/* A vector of y base +- range, tipped a little at random: a splash's throw. */
void dynamite_tipped_vector(short base, short range, SVECTOR *out)
{
    SVECTOR v, r;
    MATRIX m;

    v.vx = v.vz = 0;
    v.vy = base + (rand() % range * 2 - range);
    r.vy = 0;
    r.vx = rand() % 800 - 400;
    r.vz = rand() % 800 - 400;
    RotMatrix(&r, &m);
    ApplyMatrixSV(&m, &v, out);
}

/* Sets the GTE to draw at pos turned by rot and scaled, pushed dist away from the eye; nothing here calls it. */
void dynamite_set_gte(SVECTOR *pos, SVECTOR *rot, short scale, int dist)
{
    MATRIX m, r;
    VECTOR n;
    long flag;
    short i;

    for (i = 0; i < 3; i++)
        m.m[0][i] = m.m[1][i] = m.m[2][i] = 0;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(pos, (VECTOR *)m.t, &flag);
    if (dist) {
        VectorNormal((VECTOR *)m.t, &n);
        m.t[0] += dist * n.vx >> 12;
        m.t[1] += dist * n.vy >> 12;
        m.t[2] += dist * n.vz >> 12;
    }
    m.m[0][0] = m.m[1][1] = m.m[2][2] = scale;
    RotMatrixYXZ(rot, &r);
    MulMatrix(&m, &r);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void dynamite_flip_task(void)
{
    DynamiteTask *t = (DynamiteTask *)&D_80162978[D_8015169C];

    dynamite_packet = dynamite_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* The fuse's sparks: 10 a frame from its tip on a stick at pos turned by rot then ry, each a line out at random and a
 * dot at another reach. */
void dynamite_sparks(SVECTOR *pos, SVECTOR *rot, short ry)
{
    SVECTOR r, tip, end;
    MATRIX m;
    long flag, p;
    DynamiteLine *line;
    TILE_1 *dot;
    long z;
    short i;

    RotMatrix(rot, &m);
    RotMatrixY(ry, &m);
    m.t[0] = pos->vx;
    m.t[1] = pos->vy;
    m.t[2] = pos->vz;
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    RotTransSV(&dynamite_fuse_tip, &tip, &flag);
    for (i = 0; i < 10; i++) {
        r.vx = rand() % 4096;
        r.vy = rand() % 4096;
        r.vz = 0;
        RotMatrixYXZ(&r, &m);
        m.t[0] = tip.vx;
        m.t[1] = tip.vy;
        m.t[2] = tip.vz;
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        dynamite_spark_reach.vz = rand() % 100 + 100;
        RotTransSV(&dynamite_spark_reach, &end, &flag);
        SetRotMatrix(&D_800FA63C.m);
        SetTransMatrix(&D_800FA63C.m);
        line = dynamite_packet;
        SetLineG2(line);
        func_80046848(line, 1);
        z = RotTransPers(&tip, (long *)&line->x0, &p, &flag);
        if (z > 0) {
            line->g1 = 0x40;
            line->b1 = 0;
            line->r0 = line->g0 = line->b0 = 0;
            line->r1 = 0x80;
            RotTransPers(&end, (long *)&line->x1, &p, &flag);
            AddPrim(&D_801517C0->ot[z >> 2], line);
            dynamite_packet = line + 1;
        }
        r.vx = rand() % 4096;
        r.vy = rand() % 4096;
        r.vz = 0;
        RotMatrixYXZ(&r, &m);
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        dynamite_spark_reach.vz = rand() % 100 + 100;
        RotTransSV(&dynamite_spark_reach, &end, &flag);
        SetRotMatrix(&D_800FA63C.m);
        SetTransMatrix(&D_800FA63C.m);
        dot = dynamite_packet;
        SetTile1(dot);
        func_80046848(dot, 1);
        z = RotTransPers(&end, (long *)&dot->x0, &p, &flag);
        if (z > 0) {
            dot->r0 = 0x80;
            dot->g0 = 0x40;
            dot->b0 = 0;
            AddPrim(&D_801517C0->ot[z >> 2], dot);
            dynamite_packet = dot + 1;
        }
    }
}

/* The thrown stick: flies at its speed, falling, turning end over end, its fuse sparking; 20 frames. */
void dynamite_thrown_task(void)
{
    DynamiteTask *t = (DynamiteTask *)&D_80162978[D_8015169C];
    MATRIX unused, m, w;

    dynamite_thrown_rot.vz = -t->frame * 512;
    dynamite_thrown_rot.vy = t->ry + 0x400;
    RotMatrix(&dynamite_thrown_rot, &m);
    ScaleMatrix(&m, &dynamite_thrown_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    dynamite_packet = battle_draw_part(&dynamite_thrown_draw, D_801517C0->ot, 12, dynamite_packet);
    dynamite_sparks(&t->pos, &dynamite_thrown_rot, 0);
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    t->vel.vy += 20;
    if (++t->frame == 20)
        t->state = -1;
}

/* The stick in the attacker's hand (bone 6), sparking from frame 25; done at 53. */
void dynamite_held_task(void);

#ifdef NON_MATCHING
/* Stack only: the game's flag sits at sp+0x88 with 16 more bytes after it; any layout tried puts the 16 first. */
void dynamite_held_task(void)
{
    DynamiteTask *t = (DynamiteTask *)&D_80162978[D_8015169C];
    MATRIX unused, m, w;
    SVECTOR rot, at, off;
    long flag;
    VECTOR unused2;
    short ry;

    battle_bone_position(t->attacker, D_801518E4[t->attacker].bone[6], &at);
    rot.vx = D_801518E4[t->attacker].bones[D_801518E4[t->attacker].bone[6]].rot.vx;
    rot.vy = D_801518E4[t->attacker].bones[D_801518E4[t->attacker].bone[6]].rot.vy;
    rot.vz = D_801518E4[t->attacker].bones[D_801518E4[t->attacker].bone[6]].rot.vz;
    ry = D_801518E4[t->attacker].node.rot.vy;
    RotMatrix(&rot, &m);
    RotMatrixY(ry, &m);
    off.vx = 20;
    off.vy = -50;
    off.vz = -30;
    m.t[0] = at.vx;
    m.t[1] = at.vy;
    m.t[2] = at.vz;
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    RotTransSV(&off, &at, &flag);
    rot.vx -= 600;
    rot.vz -= 400;
    RotMatrix(&rot, &m);
    RotMatrixY(ry, &m);
    ScaleMatrix(&m, &dynamite_held_scale);
    m.t[0] = at.vx;
    m.t[1] = at.vy;
    m.t[2] = at.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    dynamite_packet = battle_draw_part(&dynamite_held_draw, D_801517C0->ot, 12, dynamite_packet);
    if (t->frame >= 25)
        dynamite_sparks(&at, &rot, ry);
    if (D_80062D98)
        return;
    if (++t->frame == 53)
        t->state = -1;
}
#else
INCLUDE_ASM("asm/magic/dynamite/nonmatchings/dynamite", dynamite_held_task);
#endif

/* A splash thrown off the ground, bouncing, 30 frames, fading from 22. */
void dynamite_splash_task(void)
{
    DynamiteTask *t = (DynamiteTask *)&D_80162978[D_8015169C];
    MATRIX r, m;
    SVECTOR rot;
    long flag;
    short i, grey;

    for (i = 0; i < 3; i++)
        m.m[0][i] = m.m[1][i] = m.m[2][i] = 0;
    if (t->frame < 22)
        grey = 8;
    else
        grey = 30 - t->frame;
    rot.vx = rot.vy = 0;
    rot.vz = t->spin;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&t->pos, (VECTOR *)m.t, &flag);
    m.m[0][0] = m.m[1][1] = m.m[2][2] = 0x800;
    RotMatrixYXZ(&rot, &r);
    MulMatrix(&m, &r);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    dynamite_splash_sprites.frame = t->kind;
    dynamite_splash_sprites.code = grey == 8 ? 0x2C : 0x2E;
    dynamite_splash_sprites.r = dynamite_splash_sprites.g = dynamite_splash_sprites.b = grey << 4;
    D_80163C74 = battle_draw_sprite_set(&dynamite_splash_sprites, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    if (t->pos.vy > 0) {
        t->pos.vy = 0;
        t->vel.vy *= -1;
    }
    t->vel.vy += 20;
    t->spin += 0x200;
    if (++t->frame == 30)
        t->state = -1;
}

/* The shock ring where the stick lands: turns, grows and fades out over 30 frames. */
void dynamite_ring_task(void)
{
    DynamiteTask *t = (DynamiteTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    SVECTOR rot, unused[3];
    VECTOR scale;

    rot.vy = t->frame * 32;
    rot.vx = rot.vz = 0;
    RotMatrix(&rot, &m);
    scale.vx = scale.vy = scale.vz = t->frame * 200 + 0x400;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    dynamite_ring_draw.shade = t->frame * 120;
    dynamite_packet = battle_draw_part(&dynamite_ring_draw, D_801517C0->ot, 12, dynamite_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 30)
        t->state = -1;
}

/* The timeline: the held stick at 17, effect 0x116 at 42, the throw from the attacker's bone 9 at 70, the landing at
 * 90, the hits at 110; done at 120. */
void dynamite_timeline_task(void)
{
    DynamiteTask *t = (DynamiteTask *)&D_80162978[D_8015169C];
    DynamiteTask *c;
    short i;

    if (D_80062D98)
        return;
    if (t->frame == 17) {
        c = (DynamiteTask *)&D_80162978[battle_task_start(dynamite_held_task)];
        c->attacker = t->attacker;
    }
    if (t->frame == 42)
        VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x116, t->attacker, 0x40);
    if (t->frame == 70) {
        c = (DynamiteTask *)&D_80162978[battle_task_start(dynamite_thrown_task)];
        battle_bone_position(t->attacker, D_801518E4[t->attacker].bone[9], &c->pos);
        c->ry = ratan2(t->vel.vx - c->pos.vx, t->vel.vz - c->pos.vz);
        c->vel.vx = (t->vel.vx - c->pos.vx) / 20;
        c->vel.vy = -200;
        c->vel.vz = (t->vel.vz - c->pos.vz) / 20;
    }
    if (t->frame == 110) {
        for (i = 0; i < 10; i++) {
            if (dynamite_targets >> i & 1)
                battle_queue_target_hit(i);
        }
    }
    if (t->frame == 90) {
        c = (DynamiteTask *)&D_80162978[battle_task_start(dynamite_ring_task)];
        c->pos.vx = t->vel.vx;
        c->pos.vy = 0;
        c->pos.vz = t->vel.vz;
        for (i = 0; i < 20; i++) {
            c = (DynamiteTask *)&D_80162978[battle_task_start(dynamite_splash_task)];
            c->pos.vx = t->vel.vx;
            c->pos.vz = t->vel.vz;
            c->pos.vy = 0;
            dynamite_tipped_vector(-300, 50, &c->vel);
            c->kind = rand() % 3;
        }
        VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0xFA, -1, 0x40);
    }
    if (++t->frame == 120)
        t->state = -1;
}

void dynamite_begin(int targets, int attacker)
{
    DynamiteTask *t;

    battle_task_start(dynamite_flip_task);
    dynamite_targets = targets;
    battle_queue_tim(dynamite_tim, 0, 0, 0);
    t = (DynamiteTask *)&D_80162978[battle_task_start(dynamite_timeline_task)];
    battle_targets_middle(targets, &t->vel);
    t->attacker = attacker;
}
