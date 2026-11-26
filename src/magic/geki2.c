/* MAGIC/GEKI2.BIN: 0x801B0000-0x801B19F8, then its texture, models, flipbooks and draw records, and its packet buffers.
 * At the attacker's hit bone: from frame 5 a ring, a ripple and seven rising rings, then until frame 20 pulsing columns
 * every third frame and dust and sparks blown out along the ground; from frame 25 each target gets a column, sparks
 * and spinning sparks around it, and is hit at 26, while the camera shakes until 48. Sound 0x173, then 0xFA.
 * Needs MASPSXFLAGS=--expand-div (its divides carry break checks). */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

/* Every task of the file sees its slot this way. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v;      /* a turn, or (the dust) vy a speed */
    short spin;     /* the spark's turn per frame */
    short kind;     /* a flipbook frame */
    short scale;
    short grow;     /* the rising ring's growth, or the spark's distance */
} Geki2Task;
#define TASK(i) ((Geki2Task *)&D_80162978[i])

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
void battle_ease_start(int to, int n);
int battle_task60_start(void (*fn)(void));
int rand(void);
int rsin(int a);
int rcos(int a);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
void RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);

extern short D_801590D4; /* the battle task running */
extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the far colour */
extern BattleVec D_801031E8; /* the camera's target */
extern void *D_80163C74;

extern unsigned char geki2_texture[]; /* the texture */
extern int geki2_dust_frames; /* the dust flipbook's frames */
extern int geki2_spark_frames; /* the spark flipbook's frames */
extern BattleDraw geki2_ring_draw; /* the ring */
extern void *geki2_ring_models[4]; /* its models */
extern BattleSpriteSet geki2_dust; /* the dust */
extern BattleSpriteSet geki2_orbit_spark; /* the spinning spark */
extern SVECTOR geki2_orbit_offset; /* its offset from the target */
extern BattleSpriteSet geki2_spark; /* the spark */
extern SVECTOR geki2_column_rot;
extern BattleDraw geki2_column_draw; /* the pulsing column */
extern VECTOR geki2_rising_ring_scale;
extern SVECTOR geki2_rising_ring_rot;
extern BattleDraw geki2_rising_ring_draw; /* a rising ring */
extern VECTOR geki2_ripple_scale;
extern BattleDraw geki2_ripple_draw; /* the ripple */
extern void *geki2_ripple_models[4]; /* its models */
extern SVECTOR geki2_ripple_rot;
extern BattleSpriteSet geki2_blown_dust; /* the blown dust */
extern VECTOR geki2_target_column_scale;
extern BattleDraw geki2_target_column_draw; /* a target's column */
extern SVECTOR geki2_target_column_rot;
extern short geki2_rising_ring_sizes[7]; /* the rising rings' sizes */
extern short geki2_rising_ring_heights[7]; /* and heights */
extern VECTOR geki2_ring_scale;
extern SVECTOR geki2_orbit_pos;
extern VECTOR geki2_column_scale;
extern unsigned char geki2_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *geki2_packet; /* the next free packet */
extern short geki2_targets; /* the targets */

void geki2_begin(int targets, int attacker);

void geki2_start(int targets, int attacker)
{
    geki2_begin(targets, attacker);
}

/* The middle of the targets' hit bones; nothing here calls it. */
void geki2_targets_middle(short mask, SVECTOR *out)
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

/* A vector of y base +- range, tipped a little at random; nothing here calls it. */
void geki2_tipped_vector(short base, short range, SVECTOR *out)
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
void geki2_set_gte(SVECTOR *pos, SVECTOR *rot, short scale, int dist)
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
void geki2_flip_task(void)
{
    Geki2Task *t = TASK(D_8015169C);

    geki2_packet = geki2_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* The ring at the attacker, growing, two of its four models a frame, 15 frames. */
void geki2_ring_task(void)
{
    Geki2Task *t = TASK(D_8015169C);
    MATRIX m, w;
    SVECTOR rot;

    rot.vy = rot.vx = rot.vz = 0;
    RotMatrix(&rot, &m);
    geki2_ring_scale.vx = geki2_ring_scale.vy = geki2_ring_scale.vz = t->frame * 640;
    ScaleMatrix(&m, &geki2_ring_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    geki2_ring_draw.model = geki2_ring_models[(short)(t->frame % 4)];
    geki2_ring_draw.flags = 0x28;
    geki2_ring_draw.shade = (unsigned)rcos(t->frame * 68) >> 5;
    geki2_packet = battle_draw_part(&geki2_ring_draw, D_801517C0->ot, 12, geki2_packet);
    geki2_ring_draw.model = geki2_ring_models[(t->frame + 1) % 4];
    geki2_ring_draw.shade = (unsigned)(rcos(t->frame * 68) * 3) >> 7;
    geki2_packet = battle_draw_part(&geki2_ring_draw, D_801517C0->ot, 12, geki2_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 15)
        t->state = -1;
}

/* Dust blown out along the ground, its speed up dying away; its flipbook once through. */
void geki2_dust_task(void)
{
    Geki2Task *t = TASK(D_8015169C);

    battle_place_scaled(&t->pos, 0x1800, 0);
    geki2_dust.frame = t->frame;
    geki2_packet = battle_draw_sprite_set(&geki2_dust, D_801517C0->ot, 12, geki2_packet);
    if (D_80062D98)
        return;
    t->v.vy -= t->v.vy / 4;
    t->pos.vy += t->v.vy;
    if (++t->frame == geki2_dust_frames)
        t->state = -1;
}

/* A spark spinning about a target at distance grow, its spin dying away; the dust flipbook at half speed. */
void geki2_orbit_spark_task(void)
{
    Geki2Task *t = TASK(D_8015169C);
    MATRIX m;
    long flag;

    geki2_orbit_offset.vy = t->grow;
    RotMatrixYXZ(&t->v, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    RotTransSV(&geki2_orbit_offset, &geki2_orbit_pos, &flag);
    battle_place_scaled(&geki2_orbit_pos, 0x1200, 0);
    geki2_orbit_spark.frame = t->frame >> 1;
    geki2_packet = battle_draw_sprite_set(&geki2_orbit_spark, D_801517C0->ot, 12, geki2_packet);
    if (D_80062D98)
        return;
    t->v.vx += t->spin;
    t->spin -= t->spin / 4;
    if (++t->frame == geki2_dust_frames * 2)
        t->state = -1;
}

/* A spark at a target; its flipbook once through. */
void geki2_spark_task(void)
{
    Geki2Task *t = TASK(D_8015169C);

    battle_place_scaled(&t->pos, 0x2800, 0);
    geki2_spark.frame = t->frame;
    geki2_packet = battle_draw_sprite_set(&geki2_spark, D_801517C0->ot, 12, geki2_packet);
    if (D_80062D98)
        return;
    if (++t->frame == geki2_spark_frames)
        t->state = -1;
}

/* A column at the attacker, pulsing wide and tall and fading, 15 frames. */
void geki2_column_task(void)
{
    Geki2Task *t = TASK(D_8015169C);
    MATRIX w, m;

    RotMatrixYXZ(&geki2_column_rot, &m);
    geki2_column_scale.vx = geki2_column_scale.vz = rsin(t->frame * 68) * 0x8000 >> 12;
    geki2_column_scale.vy = rcos(t->frame * 68) * 0x800 >> 12;
    ScaleMatrix(&m, &geki2_column_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    geki2_column_draw.shade = (unsigned)rcos(t->frame * 68) >> 5;
    geki2_packet = battle_draw_part(&geki2_column_draw, D_801517C0->ot, 12, geki2_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 15)
        t->state = -1;
}

/* A ring rising at the attacker, its growth slowing, 20 frames. */
void geki2_rising_ring_task(void)
{
    Geki2Task *t = TASK(D_8015169C);
    MATRIX w, m;

    RotMatrixYXZ(&geki2_rising_ring_rot, &m);
    geki2_rising_ring_scale.vx = geki2_rising_ring_scale.vz = t->scale;
    ScaleMatrix(&m, &geki2_rising_ring_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    SetFarColor(0, 0, 0);
    geki2_rising_ring_draw.shade = rsin(t->frame * 51);
    geki2_packet = battle_draw_part(&geki2_rising_ring_draw, D_801517C0->ot, 12, geki2_packet);
    if (D_80062D98)
        return;
    t->grow -= t->grow / 16;
    t->scale += t->grow;
    if (++t->frame == 20)
        t->state = -1;
}

/* The ripple on the ground at the attacker, spreading and fading through its four models, 15 frames. */
void geki2_ripple_task(void)
{
    Geki2Task *t = TASK(D_8015169C);
    MATRIX w, m;

    RotMatrixYXZ(&geki2_ripple_rot, &m);
    geki2_ripple_scale.vx = geki2_ripple_scale.vz = t->frame << 9;
    ScaleMatrix(&m, &geki2_ripple_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    geki2_ripple_draw.shade = 0x80 - t->frame * 6;
    geki2_ripple_draw.model = geki2_ripple_models[(short)(t->frame % 4)];
    geki2_packet = battle_draw_part(&geki2_ripple_draw, D_801517C0->ot, 12, geki2_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 15)
        t->state = -1;
}

/* Dust blown up off the ground (a battle task), fading, 16 frames. */
void geki2_blown_dust_task(void)
{
    Geki2Task *t = (Geki2Task *)&D_801621F0[D_801590D4];

    battle_place_scaled(&t->pos, 0x2000, 0);
    geki2_blown_dust.frame = t->kind;
    geki2_blown_dust.r = geki2_blown_dust.g = geki2_blown_dust.b = (unsigned)rcos(t->frame << 6) >> 5;
    D_80163C74 = battle_draw_sprite_set(&geki2_blown_dust, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->pos.vy -= 300;
    if (++t->frame == 16)
        t->state = -1;
}

/* A column on a target, widening and pulsing tall and fading, 15 frames. */
void geki2_target_column_task(void)
{
    Geki2Task *t = TASK(D_8015169C);
    MATRIX w, m;

    RotMatrixYXZ(&geki2_target_column_rot, &m);
    geki2_target_column_scale.vx = geki2_target_column_scale.vz = t->frame * 400 + 0x800;
    geki2_target_column_scale.vy = (rcos(t->frame * 68) * 0x400 >> 12) + 0x400;
    ScaleMatrix(&m, &geki2_target_column_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    geki2_target_column_draw.shade = (unsigned)rcos(t->frame * 68) >> 5;
    geki2_packet = battle_draw_part(&geki2_target_column_draw, D_801517C0->ot, 12, geki2_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 15)
        t->state = -1;
}

/* The effect's run, 55 frames. */
void geki2_main_task(void)
{
    Geki2Task *t = TASK(D_8015169C);
    Geki2Task *n;
    MATRIX unused_m; /* these take 48 bytes of the game's frame */
    SVECTOR unused_v, unused_w;
    short i, j, a, r;

    if (D_80062D98)
        return;
    if (t->frame == 5) {
        n = TASK(battle_task_start(geki2_ring_task));
        n->pos.vz = n->pos.vy = n->pos.vx = 0;
        n = TASK(battle_task_start(geki2_ripple_task));
        n->pos.vz = n->pos.vy = n->pos.vx = 0;
        for (i = 0; i < 7; i++) {
            n = TASK(battle_task_start(geki2_rising_ring_task));
            n->pos.vx = 0;
            n->pos.vy = geki2_rising_ring_heights[i];
            n->pos.vz = 0;
            n->scale = geki2_rising_ring_sizes[i];
            n->grow = geki2_rising_ring_sizes[i] / 3;
        }
    }
    if (t->frame >= 5 && t->frame < 20) {
        if (!(t->frame % 3)) {
            n = TASK(battle_task_start(geki2_column_task));
            n->pos.vz = n->pos.vy = n->pos.vx = 0;
        }
    }
    if (t->frame >= 5 && t->frame < 20) {
        r = t->frame * 360;
        for (i = 0; i < 2; i++) {
            n = (Geki2Task *)&D_801621F0[battle_task60_start(geki2_blown_dust_task)];
            a = rand() % 4096;
            n->pos.vx = rcos(a) * r >> 12;
            n->pos.vz = rsin(a) * r >> 12;
            n->pos.vy = 0;
            n->kind = rand() % 6;
        }
        for (i = 0; i < 8; i++) {
            n = TASK(battle_task_start(geki2_dust_task));
            a = rand() % 4096;
            n->pos.vx = rcos(a) * r >> 12;
            n->pos.vz = rsin(a) * r >> 12;
            n->pos.vy = 0;
            n->v.vx = 0;
            n->v.vy = -200;
            n->v.vz = 0;
        }
    }
    if (t->frame == 0x19)
        battle_play_effect_at_actor(0xFA, -1, 0x40);
    if (t->frame >= 0x19 && t->frame < 0x1D && !(t->frame % 2)) {
        for (i = 0; i < 10; i++) {
            if (geki2_targets >> i & 1) {
                n = TASK(battle_task_start(geki2_target_column_task));
                battle_bone_position(i, D_801518E4[i].bone[0], &n->pos);
                n->pos.vy = 0;
            }
        }
    }
    if (t->frame >= 0x1A && t->frame < 0x1E) {
        for (i = 0; i < 10; i++) {
            for (j = 0; j < 2; j++) {
                if (geki2_targets >> i & 1) {
                    n = TASK(battle_task_start(geki2_spark_task));
                    battle_bone_position(i, D_801518E4[i].bone[0], &n->pos);
                    n->pos.vx += rand() % 1200 - 600;
                    n->pos.vy += rand() % 1200 - 600;
                    n->pos.vz += rand() % 1200 - 600;
                }
            }
        }
    }
    if (t->frame >= 0x1A && t->frame < 0x25) {
        for (i = 0; i < 10; i++) {
            if (geki2_targets >> i & 1) {
                for (j = 0; j < 2; j++) {
                    n = TASK(battle_task_start(geki2_orbit_spark_task));
                    battle_bone_position(i, D_801518E4[i].bone[0], &n->pos);
                    n->pos.vy = -(n->grow = rand() % 200 + 500) - 200;
                    n->spin = 0x140;
                    n->v.vx = 0;
                    n->v.vy = rand();
                    n->v.vz = 0;
                }
            }
        }
    }
    if (t->frame == 0x1A) {
        for (i = 0; i < 10; i++) {
            if (geki2_targets >> i & 1)
                battle_queue_target_hit(i);
        }
    }
    if (t->frame < 0x30)
        D_801031E8.y += 0x20 - (short)(t->frame % 2) * 64;
    if (t->frame == 0x27)
        battle_ease_start(0, 0x10);
    if (++t->frame == 0x37)
        t->state = -1;
}

void geki2_begin(int targets, int attacker)
{
    Geki2Task *t;

    battle_task_start(geki2_flip_task);
    battle_queue_tim(geki2_texture, 0, 0, 0);
    geki2_targets = targets;
    t = TASK(battle_task_start(geki2_main_task));
    battle_bone_position(attacker, D_801518E4[attacker].bone[0], &t->pos);
    battle_targets_middle(targets, &t->v);
    snd_request.id = 0x21;
    snd_request.arg[0] = 0x40;
    snd_request.arg[1] = 0x173;
    snd_request.arg[2] = 0x7C;
    snd_submit_request();
    D_800F5B70 = D_800F5B71 = D_800F5B72 = 0;
    battle_ease_start(0x1000, 0x10);
}
