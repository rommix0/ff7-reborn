/* MAGIC/KAEN2.BIN: 0x801B0000-0x801B1128, then its texture, flipbooks and models to 0x801D4140, its packet buffers to
 * the end. Kaen's puffs, more of them: on each target a puff every 4 frames to frame 12 from the attacker's bone 8
 * (sound 0x163 at the attacker each), 8 drops splash out at 14 (sound 0x7C), dust blows up and out 12-18, the hit at
 * 15; 40 frames. GCC 2.6.3, ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* A flipbook: +4 its frames. */
typedef struct {
    unsigned char pad0[4];
    int frames;
} Kaen2Flipbook;

/* battle_draw_sprite_set's flipbook, the packet's colour and code, the frame. */
typedef struct {
    Kaen2Flipbook *book;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} Kaen2Sprites;

/* A task's record. A puff: pos, v its step, 8 frames. A drop: pos, v its velocity, spin, kind its size. Dust: pos, v
 * its drift (kind 1), kind its flipbook. A target's: pos the attacker's bone 8, v the target's hit bone. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v;
    short spin, kind;
    short pad18[2];
    short target, attacker;
} Kaen2Task;

extern short D_801590D4; /* the battle task running (D_801621F0) */
extern unsigned char kaen2_texture[]; /* the texture */
extern Kaen2Sprites kaen2_dust; /* dust */
extern Kaen2Flipbook *kaen2_dust_books[3]; /* dust's flipbooks */
extern Kaen2Sprites kaen2_drop; /* a drop */
extern SVECTOR kaen2_cloud_rot; /* the cloud's turn */
extern VECTOR kaen2_cloud_scale; /* and its scale */
extern BattleDraw kaen2_cloud_draw; /* the cloud */
extern Kaen2Sprites kaen2_glow; /* the cloud's glow */
extern void *kaen2_cloud_models[8]; /* the cloud's models, a frame each */
extern unsigned char kaen2_packets[2][0xC000]; /* the packets of this frame and the last */
extern unsigned int *kaen2_packet; /* the next free packet */

int rand(void);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
int battle_task60_start(void (*fn)(void));
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(Kaen2Sprites *set, unsigned int *ot, int shift, void *p);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(int id, int actor, int pan); /* the game passes ints */

void kaen2_begin(int targets, int attacker);

void kaen2_start(int targets, int attacker)
{
    kaen2_begin(targets, attacker);
}

/* The middle of the targets' hit bones; nothing here calls it. */
void kaen2_targets_middle(short mask, SVECTOR *out)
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

/* A vector of y base +- range, tipped a little at random. */
void kaen2_tipped_vector(short base, short range, SVECTOR *out)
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
void kaen2_set_gte(SVECTOR *pos, SVECTOR *rot, short scale, int dist)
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
void kaen2_flip_task(void)
{
    Kaen2Task *t = (Kaen2Task *)&D_80162978[D_8015169C];

    kaen2_packet = (unsigned int *)kaen2_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* Dust: a flipbook; kind 1 drifts, slowing. */
void kaen2_dust_task(void)
{
    Kaen2Task *s = (Kaen2Task *)&D_801621F0[D_801590D4];

    battle_place_scaled(&s->pos, s->kind == 2 ? 0x2000 : 0x3000, 0);
    kaen2_dust.book = kaen2_dust_books[s->kind];
    kaen2_dust.frame = s->frame;
    D_80163C74 = battle_draw_sprite_set(&kaen2_dust, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (s->kind == 1) {
        s->pos.vx += s->v.vx;
        s->pos.vy += s->v.vy;
        s->pos.vz += s->v.vz;
        s->v.vx -= s->v.vx / 8;
        s->v.vy -= s->v.vy / 8;
        s->v.vz -= s->v.vz / 8;
    }
    if (++s->frame == kaen2_dust_books[s->kind]->frames)
        s->state = -1;
}

/* A drop: bounces off the ground, spinning, dimming from its 12th frame; 20 frames. */
void kaen2_drop_task(void)
{
    Kaen2Task *s = (Kaen2Task *)&D_80162978[D_8015169C];
    MATRIX m, scale;
    SVECTOR rot;
    long flag;
    short i, shade;
    int size;

    for (i = 0; i < 3; i++)
        scale.m[0][i] = scale.m[1][i] = scale.m[2][i] = 0;
    shade = 8;
    if (s->frame >= 12)
        shade = 20 - s->frame;
    rot.vx = rot.vy = 0;
    rot.vz = s->spin;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&s->pos, (VECTOR *)scale.t, &flag);
    size = 0x2000;
    if (s->kind < 4)
        size = 0x1400;
    scale.m[2][2] = size;
    scale.m[1][1] = size;
    scale.m[0][0] = size;
    RotMatrixYXZ(&rot, &m);
    MulMatrix(&scale, &m);
    SetRotMatrix(&scale);
    SetTransMatrix(&scale);
    kaen2_drop.frame = s->kind;
    kaen2_drop.code = shade == 8 ? 0x2C : 0x2E;
    kaen2_drop.r = kaen2_drop.g = kaen2_drop.b = shade << 4;
    D_80163C74 = battle_draw_sprite_set(&kaen2_drop, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    s->pos.vx += s->v.vx;
    s->pos.vy += s->v.vy;
    s->pos.vz += s->v.vz;
    if (s->pos.vy > 0) {
        s->pos.vy = 0;
        s->v.vy *= -1;
    }
    s->v.vy += 20;
    s->spin += 0x200;
    if (++s->frame == 20)
        s->state = -1;
}

/* A puff: a cloud turned along its way, and a glow; it leaves dust where it ends. */
void kaen2_puff_task(void)
{
    Kaen2Task *t = (Kaen2Task *)&D_80162978[D_8015169C];
    Kaen2Task *s;
    MATRIX look, m, world;
    SVECTOR unused; /* the game's frame has room for it */

    battle_look_matrix(&t->v, &look);
    RotMatrixYXZ(&kaen2_cloud_rot, &m);
    MulMatrix0(&look, &m, &m);
    ScaleMatrix(&m, &kaen2_cloud_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &world);
    SetRotMatrix(&world);
    SetTransMatrix(&world);
    kaen2_cloud_draw.model = kaen2_cloud_models[t->frame % 8];
    kaen2_packet = battle_draw_part(&kaen2_cloud_draw, D_801517C0->ot, 12, kaen2_packet);
    battle_place_scaled(&t->pos, 0x1000, 0);
    D_80163C74 = battle_draw_sprite_set(&kaen2_glow, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->pos.vx += t->v.vx;
    t->pos.vy += t->v.vy;
    t->pos.vz += t->v.vz;
    if (++t->frame == 8) {
        s = (Kaen2Task *)&D_801621F0[battle_task60_start(kaen2_dust_task)];
        s->pos.vx = t->pos.vx + rand() % 800 - 400;
        s->pos.vy = t->pos.vy + rand() % 800 - 400;
        s->pos.vz = t->pos.vz + rand() % 800 - 400;
        s->kind = 0;
        t->state = -1;
    }
}

/* A target's: a puff every 4 frames to frame 12 (sound 0x163 at the attacker), 8 drops at 14 (sound 0x7C), dust
 * blown up and out 12-18, the hit at 15; 40 frames. */
void kaen2_target_task(void)
{
    BattleTask *tasks = D_80162978;
    Kaen2Task *t = (Kaen2Task *)&tasks[D_8015169C];
    Kaen2Task *s;
    SVECTOR up, rot;
    MATRIX m;
    short i;

    if (D_80062D98)
        return;
    if (t->frame < 12 && !(t->frame % 4)) {
        s = (Kaen2Task *)&D_801621F0[battle_task60_start(kaen2_dust_task)];
        s->pos.vx = t->pos.vx;
        s->pos.vy = t->pos.vy;
        s->pos.vz = t->pos.vz;
        s->kind = 2;
        s = (Kaen2Task *)&tasks[battle_task_start(kaen2_puff_task)];
        s->pos.vx = t->pos.vx;
        s->pos.vy = t->pos.vy;
        s->pos.vz = t->pos.vz;
        s->v.vx = (t->v.vx - t->pos.vx) / 8;
        s->v.vy = (t->v.vy - t->pos.vy) / 8;
        s->v.vz = (t->v.vz - t->pos.vz) / 8;
        battle_play_effect_at_actor(0x163, t->attacker, 0);
    }
    if (t->frame == 14) {
        for (i = 0; i < 8; i++) {
            s = (Kaen2Task *)&D_80162978[battle_task_start(kaen2_drop_task)];
            s->pos.vx = t->v.vx + rand() % 400 - 200;
            s->pos.vz = t->v.vz + rand() % 400 - 200;
            s->pos.vy = 0;
            kaen2_tipped_vector(-250, 100, &s->v);
            s->kind = rand() % 20;
        }
        battle_play_effect_at_actor(0x7C, t->target, 0);
    }
    if (t->frame >= 12 && t->frame < 19) {
        for (i = 0; i < 2; i++) {
            s = (Kaen2Task *)&D_801621F0[battle_task60_start(kaen2_dust_task)];
            s->pos.vx = t->v.vx + rand() % 1200 - 600;
            s->pos.vy = t->v.vy + rand() % 1200 - 600;
            s->pos.vz = t->v.vz + rand() % 1200 - 600;
            rot.vx = rand() % 1200 - 600;
            rot.vy = 0;
            rot.vz = rand() % 1200 - 600;
            up.vx = 0;
            up.vy = -160;
            up.vz = 0;
            RotMatrixYXZ(&rot, &m);
            ApplyMatrixSV(&m, &up, &s->v);
            s->kind = 1;
        }
    }
    if (t->frame == 15)
        battle_queue_target_hit(t->target);
    if (++t->frame == 40)
        t->state = -1;
}

void kaen2_target(int target, int attacker)
{
    Kaen2Task *t = (Kaen2Task *)&D_80162978[battle_task_start(kaen2_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[8], &t->pos);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->v);
    t->target = target;
    t->attacker = attacker;
}

void kaen2_begin(int targets, int attacker)
{
    battle_task_start(kaen2_flip_task);
    battle_queue_tim(kaen2_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, kaen2_target);
}
