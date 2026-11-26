/* MAGIC/KAEN.BIN: 0x801B0000-0x801B0FE8 (a constant first), then its texture, flipbooks and models to 0x801D3F30, its
 * packet buffers to the end. Gas.bin's flame: on each target a puff flies from the attacker's bone 8 to the target's
 * hit bone in 8 frames, a turning cloud with a glow, leaving dust where it ends; at the target 8 drops splash out
 * (sound 0xFA), dust rises, then the hit; 30 frames. Sound 0x163 at the attacker once. GCC 2.6.3, ASPSX 2.21, -G0,
 * divides checked (--expand-div). */

#include "magic.h"

/* A flipbook: +4 its frames. */
typedef struct {
    unsigned char pad0[4];
    int frames;
} KaenFlipbook;

/* battle_draw_sprite_set's flipbook, the packet's colour and code, the frame. */
typedef struct {
    KaenFlipbook *book;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} KaenSprites;

/* A task's record. The puff: pos, v its step, 8 frames. A drop: pos, v its velocity, spin, kind its size. A dust
 * sprite: pos, kind its flipbook. A target's: pos the attacker's bone, v the target's bone, 30 frames, the splash at
 * 8, dust 12-18, the hit at 15. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v;
    short spin, kind;
    short pad18[2];
    short target;
} KaenTask;

extern short D_801590D4; /* the battle task running (D_801621F0) */
extern unsigned char kaen_texture[]; /* the texture */
extern KaenSprites kaen_dust; /* dust */
extern KaenFlipbook *kaen_dust_books[3]; /* dust's flipbooks */
extern KaenSprites kaen_drop; /* a drop */
extern SVECTOR kaen_cloud_rot; /* the cloud's turn */
extern BattleDraw kaen_cloud_draw; /* the cloud */
extern KaenSprites kaen_glow; /* the cloud's glow */
extern void *kaen_cloud_models[8]; /* the cloud's models, a frame each */
extern unsigned char kaen_packets[2][0xC000]; /* the packets of this frame and the last */
extern unsigned int *kaen_packet; /* the next free packet */

int rand(void);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
int battle_task60_start(void (*fn)(void));
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(KaenSprites *set, unsigned int *ot, int shift, void *p);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(int id, int actor, int pan); /* the game passes ints */

void kaen_begin(int targets, int attacker);

void kaen_start(int targets, int attacker)
{
    kaen_begin(targets, attacker);
}

/* The middle of the targets' hit bones; nothing here calls it. */
void kaen_targets_middle(short mask, SVECTOR *out)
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
void kaen_tipped_vector(short base, short range, SVECTOR *out)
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
void kaen_set_gte(SVECTOR *pos, SVECTOR *rot, short scale, int dist)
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
void kaen_flip_task(void)
{
    KaenTask *t = (KaenTask *)&D_80162978[D_8015169C];

    kaen_packet = (unsigned int *)kaen_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void kaen_dust_task(void)
{
    KaenTask *s = (KaenTask *)&D_801621F0[D_801590D4];

    battle_place_scaled(&s->pos, s->kind == 2 ? 0x2000 : 0x3000, 0);
    kaen_dust.book = kaen_dust_books[s->kind];
    kaen_dust.frame = s->frame;
    D_80163C74 = battle_draw_sprite_set(&kaen_dust, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++s->frame == kaen_dust_books[s->kind]->frames)
        s->state = -1;
}

/* A drop: bounces off the ground, spinning, dimming from its 12th frame; 20 frames. */
void kaen_drop_task(void)
{
    KaenTask *s = (KaenTask *)&D_80162978[D_8015169C];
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
    kaen_drop.frame = s->kind;
    kaen_drop.code = shade == 8 ? 0x2C : 0x2E;
    kaen_drop.r = kaen_drop.g = kaen_drop.b = shade << 4;
    D_80163C74 = battle_draw_sprite_set(&kaen_drop, D_801517C0->ot, 12, D_80163C74);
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

/* The puff: a cloud turned along its way, and a glow; it leaves dust where it ends. */
void kaen_puff_task(void)
{
    KaenTask *t = (KaenTask *)&D_80162978[D_8015169C];
    KaenTask *s;
    MATRIX look, m, world;
    SVECTOR unused; /* the game's frame has room for it */
    VECTOR scale = {0x800, 0xC00, 0x800};

    battle_look_matrix(&t->v, &look);
    RotMatrixYXZ(&kaen_cloud_rot, &m);
    MulMatrix0(&look, &m, &m);
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &world);
    SetRotMatrix(&world);
    SetTransMatrix(&world);
    kaen_cloud_draw.model = kaen_cloud_models[t->frame % 8];
    kaen_packet = battle_draw_part(&kaen_cloud_draw, D_801517C0->ot, 12, kaen_packet);
    battle_place_scaled(&t->pos, 0x1000, 0);
    D_80163C74 = battle_draw_sprite_set(&kaen_glow, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->pos.vx += t->v.vx;
    t->pos.vy += t->v.vy;
    t->pos.vz += t->v.vz;
    if (++t->frame == 8) {
        s = (KaenTask *)&D_801621F0[battle_task60_start(kaen_dust_task)];
        s->pos.vx = t->pos.vx + rand() % 800 - 400;
        s->pos.vy = t->pos.vy + rand() % 800 - 400;
        s->pos.vz = t->pos.vz + rand() % 800 - 400;
        s->kind = 0;
        t->state = -1;
    }
}

void kaen_target_task(void)
{
    KaenTask *t = (KaenTask *)&D_80162978[D_8015169C];
    KaenTask *s;
    MATRIX unused_m; /* the game's frame has room for these */
    VECTOR unused_v;
    short i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        s = (KaenTask *)&D_801621F0[battle_task60_start(kaen_dust_task)];
        s->pos.vx = t->pos.vx;
        s->pos.vy = t->pos.vy;
        s->pos.vz = t->pos.vz;
        s->kind = 2;
        s = (KaenTask *)&D_80162978[battle_task_start(kaen_puff_task)];
        s->pos.vx = t->pos.vx;
        s->pos.vy = t->pos.vy;
        s->pos.vz = t->pos.vz;
        s->v.vx = (t->v.vx - t->pos.vx) / 8;
        s->v.vy = (t->v.vy - t->pos.vy) / 8;
        s->v.vz = (t->v.vz - t->pos.vz) / 8;
    }
    if (t->frame == 8) {
        for (i = 0; i < 8; i++) {
            s = (KaenTask *)&D_80162978[battle_task_start(kaen_drop_task)];
            s->pos.vx = t->v.vx + rand() % 400 - 200;
            s->pos.vz = t->v.vz + rand() % 400 - 200;
            s->pos.vy = 0;
            kaen_tipped_vector(-250, 100, &s->v);
            s->kind = rand() % 20;
        }
        battle_play_effect_at_actor(0xFA, t->target, 0);
    }
    if (t->frame >= 12 && t->frame < 19) {
        s = (KaenTask *)&D_801621F0[battle_task60_start(kaen_dust_task)];
        s->pos.vx = t->v.vx + rand() % 1200 - 600;
        s->pos.vy = t->v.vy + rand() % 1200 - 600;
        s->pos.vz = t->v.vz + rand() % 1200 - 600;
        s->kind = 1;
    }
    if (t->frame == 15)
        battle_queue_target_hit(t->target);
    if (++t->frame == 30)
        t->state = -1;
}

void kaen_target(int target, int attacker)
{
    KaenTask *t = (KaenTask *)&D_80162978[battle_task_start(kaen_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[8], &t->pos);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->v);
    t->target = target;
}

void kaen_begin(int targets, int attacker)
{
    battle_task_start(kaen_flip_task);
    battle_queue_tim(kaen_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, kaen_target);
    battle_play_effect_at_actor(0x163, attacker, 0);
}
