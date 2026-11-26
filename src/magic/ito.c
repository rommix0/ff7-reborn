/* MAGIC/ITO.BIN: 0x801B0000-0x801B0E70, then its textures, sprites and packet buffers. From the attacker to each
 * target, 4 frames apart, 20 strands spiral out and leave fading lines behind them; a ring flashes at the attacker and
 * sparks burst on the target from frame 17 to 30, which is hit at frame 36. Sound 0x6A. GCC 2.6.3, ASPSX 2.21 with
 * --expand-div (the ring's divide carries break checks), -G0. */

#include "magic.h"

/* A flipbook as battle_draw_sprite_set draws it (BATTLE.X's). */
typedef struct {
    unsigned char *data; /* the frames from +8; +4 their count */
    unsigned int rgbc;
    unsigned short frame, clut;
} BattleSpriteSet;

/* A line a strand leaves: 10 frames. */
typedef struct {
    short active, frame;
    SVECTOR a, b;
} ItoLine;

typedef struct {
    short state, frame;
} ItoTask;

/* The ring at the attacker; rot is a scratch for its aim. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR rot;
} ItoRing;

/* A spark on the target: one of three flipbooks. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short padC[5];
    short kind;
} ItoSpark;

/* A strand: flies at d for 10 frames, swinging out to amp, then turns about pos at spin while rising; it draws from
 * pos at radius r and angle. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short dx, dy, dz;
    short pad12;
    short angle, spin;
    short r, amp;
} ItoStrand;

/* A task the target's task starts, seen as the kind it starts. */
typedef union {
    ItoRing ring;
    ItoStrand strand;
    ItoSpark spark;
} ItoKid;

/* A target's task: from the attacker's bone to the target's. */
typedef struct {
    short state, frame;
    SVECTOR from;
    SVECTOR to;
    short pad14[4];
    short target;
} ItoBeam;

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(int id, int actor, int pan); /* the game passes ints */
void battle_effect_at_bone(int actor, int effect);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, void *p);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
void AddPrim(void *ot, void *p);
int ratan2(int y, int x);
int rsin(int a);
int rcos(int a);

extern unsigned char D_800FA6D4; /* the attacker */

extern unsigned char ito_texture[], ito_texture2[]; /* the textures */
extern int ito_ring_frames;                           /* the ring's flipbook's frame count */
extern short ito_side;                         /* 1, or -1 when a target stands nearer than the attacker */
extern BattleSpriteSet ito_ring_sprite;               /* the ring */
extern BattleSpriteSet ito_spark_sprite;               /* the spark */
extern unsigned char *ito_spark_books[3];             /* the sparks' flipbooks */
extern unsigned char ito_packets[2][0xC000];      /* the packets of this frame and the last */
extern void *ito_packet;                         /* the next free packet */
extern ItoLine ito_lines[200];

void ito_begin(int targets, int attacker);

void ito_start(int targets, int attacker)
{
    ito_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void ito_flip_task(void)
{
    ItoTask *t = (ItoTask *)&D_80162978[D_8015169C];

    ito_packet = ito_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void ito_ring_task(void)
{
    ItoRing *t = (ItoRing *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x3000, 0);
    ito_ring_sprite.frame = t->frame % ito_ring_frames;
    ito_packet = battle_draw_sprite_set(&ito_ring_sprite, D_801517C0->ot, 12, ito_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 10)
        t->state = -1;
}

void ito_spark_task(void)
{
    ItoSpark *t = (ItoSpark *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2000, 0);
    ito_spark_sprite.frame = t->frame;
    ito_spark_sprite.data = ito_spark_books[t->kind];
    ito_packet = battle_draw_sprite_set(&ito_spark_sprite, D_801517C0->ot, 12, ito_packet);
    if (D_80062D98)
        return;
    if (++t->frame == ((int *)ito_spark_books[t->kind])[1])
        t->state = -1;
}

ItoLine *ito_new_line(void)
{
    short i;

    for (i = 0; i < 200; i++) {
        if (!ito_lines[i].active) {
            ito_lines[i].active = 1;
            ito_lines[i].frame = 0;
            return &ito_lines[i];
        }
    }
    return 0;
}

void ito_draw_lines(short shade)
{
    LINE_F2 *p;
    long z, flag, otz;
    short i;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    for (i = 0; i < 200; i++) {
        if (!ito_lines[i].active)
            continue;
        p = ito_packet;
        SetLineF2(p);
        p->code = 0x42;
        RotTransPers(&ito_lines[i].a, (long *)&p->x0, &z, &flag);
        otz = RotTransPers(&ito_lines[i].b, (long *)&p->x1, &z, &flag);
        if (otz > 0) {
            p->r0 = p->g0 = p->b0 = shade >> 1;
            AddPrim(D_801517C0->ot + (otz >> 2), p);
            ito_packet = p + 1;
        }
    }
}

void ito_lines_task(void);

#ifdef NON_MATCHING
/* Draws the lines, fading over the last 8 of its 40 frames, and ages them. One move differs: the game loads the frame
 * into v0 and copies it to v1 for the fade, this C loads it into v1 (a dozen ways of writing the fade tried). */
void ito_lines_task(void)
{
    ItoTask *t = (ItoTask *)&D_80162978[D_8015169C];
    short i;
    SVECTOR unused; /* the game's frame has room for it; nothing touches it */
    int shade;

    if (t->frame >= 32)
        shade = (40 - t->frame) * 16;
    else
        shade = 0x80;
    ito_draw_lines(shade);
    if (D_80062D98)
        return;
    for (i = 0; i < 200; i++) {
        if (ito_lines[i].active && ++ito_lines[i].frame == 10)
            ito_lines[i].active = 0;
    }
    if (++t->frame == 40)
        t->state = -1;
}
#else
INCLUDE_ASM("asm/magic/ito/nonmatchings/ito", ito_lines_task);
#endif

void ito_strand_point(ItoStrand *t, SVECTOR *out)
{
    out->vx = t->pos.vx + (rcos(t->angle) * t->r >> 12);
    out->vy = t->pos.vy;
    out->vz = t->pos.vz + (rsin(t->angle) * t->r >> 12);
}

void ito_strand_task(void)
{
    ItoStrand *t = (ItoStrand *)&D_80162978[D_8015169C];
    ItoLine *line;
    SVECTOR unused[2]; /* the game's frame has room for it; nothing touches it */

    if (D_80062D98)
        return;
    line = ito_new_line();
    if (line)
        ito_strand_point(t, &line->a);
    if (t->frame < 10) {
        t->pos.vx += t->dx;
        t->pos.vy += t->dy;
        t->pos.vz += t->dz;
        t->r = rsin(t->frame * 200) * t->amp >> 12;
    } else {
        t->angle += t->spin;
        t->pos.vy -= 5;
    }
    if (t->frame > 20)
        t->r += t->r / 64;
    if (line)
        ito_strand_point(t, &line->b);
    if (++t->frame == 40)
        t->state = -1;
}

void ito_target_task(void)
{
    ItoBeam *t = (ItoBeam *)&D_80162978[D_8015169C];
    ItoKid *k;
    SVECTOR unused, v, top; /* the game's frame has room for unused; nothing touches it */
    MATRIX m;
    short i, y;

    if (D_80062D98)
        return;
    if (!t->frame) {
        k = (ItoKid *)&D_80162978[battle_task_start(ito_ring_task)];
        k->ring.rot.vx = k->ring.rot.vy = 0;
        k->ring.rot.vy = ratan2(t->to.vx - t->from.vx, t->to.vz - t->from.vz);
        v.vx = v.vy = 0;
        v.vz = 400;
        RotMatrixYXZ(&k->ring.rot, &m);
        ApplyMatrixSV(&m, &v, &v);
        k->ring.pos.vx = t->from.vx += v.vx;
        k->ring.pos.vy = t->from.vy += v.vy;
        k->ring.pos.vz = t->from.vz += v.vz;
        battle_bone_position(t->target, D_801518E4[D_800FA6D4].bone[10], &top);
        y = top.vy - 200;
        for (i = 0; i < 20; i++) {
            k = (ItoKid *)&D_80162978[battle_task_start(ito_strand_task)];
            k->strand.pos.vx = t->from.vx;
            k->strand.pos.vy = t->from.vy;
            k->strand.pos.vz = t->from.vz;
            k->strand.dx = (t->to.vx - k->strand.pos.vx) / 10;
            k->strand.dy = ((short)(y / 20) * i - k->strand.pos.vy) / 10;
            k->strand.dz = (t->to.vz - k->strand.pos.vz) / 10;
            if (!(i & 1)) {
                k->strand.angle = rand() % 512 - 256;
                k->strand.spin = ito_side * 384;
            } else {
                k->strand.angle = rand() % 512 + 0x700;
                k->strand.spin = -(ito_side * 384);
            }
            k->strand.r = 0;
            k->strand.amp = (rsin(i * 102) * 600 >> 12) + 600 + (rsin(i * 800) * 200 >> 12);
        }
    }
    if (t->frame == 36) {
        battle_effect_at_bone(t->target, 0x33);
        battle_queue_target_hit(t->target);
    }
    if (t->frame >= 17 && t->frame <= 30) {
        k = (ItoKid *)&D_80162978[battle_task_start(ito_spark_task)];
        battle_bone_position(t->target, D_801518E4[D_800FA6D4].bone[0], &k->spark.pos);
        k->spark.pos.vx += rand() % 1000 - 500;
        k->spark.pos.vy += rand() % 1000 - 500;
        k->spark.pos.vz += rand() % 1000 - 500;
        k->spark.kind = rand() % 2;
    }
    if (++t->frame == 50)
        t->state = -1;
}

void ito_target(int target, int attacker)
{
    ItoBeam *t = (ItoBeam *)&D_80162978[battle_task_start(ito_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[8], &t->from);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    t->target = target;
    if (t->from.vz > t->to.vz)
        ito_side = -1;
    battle_task_start(ito_lines_task);
}

void ito_begin(int targets, int attacker)
{
    short i;

    battle_task_start(ito_flip_task);
    battle_queue_tim(ito_texture2, 0, 0, 0);
    battle_queue_tim(ito_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, ito_target);
    battle_play_effect_at_actor(0x6A, attacker, 0x40);
    for (i = 0; i < 200; i++)
        ito_lines[i].active = 0;
}
