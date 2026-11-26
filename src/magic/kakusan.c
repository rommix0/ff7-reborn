/* MAGIC/KAKUSAN.BIN: 0x801B0000-0x801B1324, then its texture, flipbooks, sprites and models, and past the file its
 * packet buffers. From the attacker's bone 9 twenty flames rise in a fan pointed at the targets' middle, with a
 * stretched glow, a spinning ring and a glow on the ground, 40 frames, while the scene darkens; flipbook bursts flare
 * round each target over those frames, and each target is hit at frame 40 as its flipbook plays. Sounds 0x131 and
 * 0x95. Needs MASPSXFLAGS=--expand-div (its divides carry break checks). */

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
    SVECTOR rot;
    short step;   /* a flame's, into its frame table */
    short kind;   /* a flame's frame table and flipbook */
    short height; /* a flame's */
} KakusanTask;

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_ease_start(int to, int n);
void battle_start_actor_flipbook(int actor, int kind, int scale);
int rsin(int a);
int rcos(int a);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
int SquareRoot0(int a);
int ratan2(int y, int x);

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the far colour */
extern void *D_80163C74; /* BATTLE.X's packet pointer */

extern unsigned char kakusan_texture[];               /* the texture */
extern unsigned char kakusan_flame_book0[], kakusan_flame_book1[]; /* the flames' flipbooks */
extern int kakusan_beam_glow_frames;                           /* the stretched glow's flipbook's frames */
extern int kakusan_burst_frames;                           /* the burst's flipbook's frames */
extern BattleSpriteSet kakusan_burst;               /* the burst */
extern BattleSpriteSet kakusan_ground_glow;               /* the ground glow */
extern int kakusan_ground_glow_level;                           /* its level */
extern BattleSpriteSet kakusan_flame;               /* a flame */
extern VECTOR kakusan_flame_scale;                        /* its scale */
extern unsigned short *kakusan_flame_frames[2];            /* the flames' frame tables */
extern BattleSpriteSet kakusan_ring_glow;               /* the ring's glow */
extern BattleDraw kakusan_ring_draw;                    /* the ring */
extern void *kakusan_ring_models[4];                      /* its models */
extern short kakusan_ring_level;                         /* its level */
extern SVECTOR kakusan_ring_turn;                       /* its turn */
extern VECTOR kakusan_ring_scale;                        /* its scale */
extern BattleSpriteSet kakusan_beam_glow;               /* the stretched glow */
extern SVECTOR kakusan_beam_glow_turn;                       /* its turn */
extern unsigned char kakusan_packets[2][0xC000];      /* the packets of this frame and the last */
extern void *kakusan_packet;                         /* the next free packet */
extern short kakusan_targets;                         /* the targets */
extern SVECTOR kakusan_middle;                       /* their middle */
extern MATRIX kakusan_aim;                        /* turned from the attacker to them */
extern short kakusan_distance;                         /* how far they are */

void kakusan_begin(int targets, int attacker);

void kakusan_start(int targets, int attacker)
{
    kakusan_begin(targets, attacker);
}

/* The middle of the targets' hit bones. */
void kakusan_targets_middle(short mask, SVECTOR *out)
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
void kakusan_tipped_vector(short base, short range, SVECTOR *out)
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
void kakusan_set_gte(SVECTOR *pos, SVECTOR *rot, short scale, int dist)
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
void kakusan_flip_task(void)
{
    KakusanTask *t = (KakusanTask *)&D_80162978[D_8015169C];

    kakusan_packet = kakusan_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A burst by a target. */
void kakusan_burst_task(void)
{
    KakusanTask *t = (KakusanTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2800, 0);
    kakusan_burst.frame = t->frame;
    kakusan_packet = battle_draw_sprite_set(&kakusan_burst, D_801517C0->ot, 12, kakusan_packet);
    if (D_80062D98)
        return;
    if (++t->frame == kakusan_burst_frames)
        t->state = -1;
}

/* The glow on the ground under the attacker, turned to the targets; it dims from frame 33. */
void kakusan_ground_glow_task(void)
{
    MATRIX m, r;
    long flag;
    short i;
    KakusanTask *t = (KakusanTask *)&D_80162978[D_8015169C];

    for (i = 0; i < 3; i++)
        m.m[i][0] = m.m[i][1] = m.m[i][2] = 0;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&t->pos, (VECTOR *)m.t, &flag);
    m.m[0][0] = m.m[1][1] = m.m[2][2] = 0x2000;
    MulMatrix(&m, &D_800FA63C.m);
    RotMatrixYXZ(&t->rot, &r);
    MulMatrix(&m, &r);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    kakusan_ground_glow.r = kakusan_ground_glow.g = kakusan_ground_glow.b = kakusan_ground_glow_level << 4;
    kakusan_ground_glow.frame = t->frame % 3;
    kakusan_packet = battle_draw_sprite_set(&kakusan_ground_glow, D_801517C0->ot, 12, kakusan_packet);
    if (D_80062D98)
        return;
    if (t->frame > 32)
        kakusan_ground_glow_level--;
    if (++t->frame == 40)
        t->state = -1;
}

/* A flame: turned by rot in the fan's frame, stretched to its height, looping the last 4 frames of its table; it
 * fades over its last 8 frames. */
void kakusan_flame_task(void)
{
    VECTOR unused0;
    MATRIX m, unused1, w;
    KakusanTask *t = (KakusanTask *)&D_80162978[D_8015169C];
    short fade, limit;

    fade = 8;
    if (t->frame >= 32)
        fade = 40 - t->frame;
    RotMatrix(&t->rot, &m);
    MulMatrix0(&kakusan_aim, &m, &m);
    kakusan_flame_scale.vy = t->height;
    kakusan_flame_scale.vx = kakusan_flame_scale.vz = 0x3000;
    ScaleMatrix(&m, &kakusan_flame_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    kakusan_flame.data = !t->kind ? kakusan_flame_book0 : kakusan_flame_book1;
    kakusan_flame.frame = kakusan_flame_frames[t->kind][t->step];
    /* fade << 4 into a byte, as the game shifts it */
    kakusan_flame.r = kakusan_flame.g = kakusan_flame.b = (unsigned)(fade << 16) >> 12;
    D_80163C74 = battle_draw_sprite_set(&kakusan_flame, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    limit = !t->kind ? 20 : 12;
    if (++t->step == limit)
        t->step -= 4;
    if (++t->frame == 40)
        t->state = -1;
}

/* The ring at the attacker, spinning through its four models, and its glow; both dim from frame 33. */
void kakusan_ring_task(void)
{
    MATRIX w, m;
    KakusanTask *t = (KakusanTask *)&D_80162978[D_8015169C];

    RotMatrixYXZ(&kakusan_ring_turn, &m);
    ScaleMatrix(&m, &kakusan_ring_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    kakusan_ring_draw.shade = kakusan_ring_level << 4;
    kakusan_ring_draw.model = kakusan_ring_models[t->frame % 4];
    kakusan_packet = battle_draw_part(&kakusan_ring_draw, D_801517C0->ot, 12, kakusan_packet);
    battle_place_scaled(&t->pos, 0x2000, 0);
    kakusan_ring_glow.r = kakusan_ring_glow.g = kakusan_ring_glow.b = kakusan_ring_level << 4;
    kakusan_ring_glow.frame = t->frame % 2;
    kakusan_packet = battle_draw_sprite_set(&kakusan_ring_glow, D_801517C0->ot, 12, kakusan_packet);
    if (D_80062D98)
        return;
    if (t->frame > 32)
        kakusan_ring_level--;
    if (++t->frame == 40)
        t->state = -1;
}

/* A glow stretched along the way to the targets, as long as it. */
void kakusan_beam_glow_task(void)
{
    MATRIX m, w;
    VECTOR scale;
    KakusanTask *t = (KakusanTask *)&D_80162978[D_8015169C];

    RotMatrix(&kakusan_beam_glow_turn, &m);
    MulMatrix0(&kakusan_aim, &m, &m);
    scale.vy = scale.vz = 0x4000;
    scale.vx = (kakusan_distance << 12) / 2000;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    kakusan_beam_glow.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&kakusan_beam_glow, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame == kakusan_beam_glow_frames)
        t->state = -1;
}

void kakusan_main_task(void)
{
    MATRIX m;
    SVECTOR v, rot;
    KakusanTask *t = (KakusanTask *)&D_80162978[D_8015169C];
    KakusanTask *p;
    short i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        for (i = 0; i < 20; i++) {
            p = (KakusanTask *)&D_80162978[battle_task_start(kakusan_flame_task)];
            p->pos.vx = t->pos.vx;
            p->pos.vy = t->pos.vy;
            p->pos.vz = t->pos.vz;
            p->height = kakusan_distance * 0x1800 / 2000;
            p->rot.vx = rand() % 400 - 200;
            p->rot.vy = rand() % 400 + 0x338;
            p->rot.vz = 0x400;
            p->step = rand() % 8;
            p->kind = i % 2;
        }
        p = (KakusanTask *)&D_80162978[battle_task_start(kakusan_beam_glow_task)];
        p->pos.vx = t->pos.vx;
        p->pos.vy = t->pos.vy;
        p->pos.vz = t->pos.vz;
        p = (KakusanTask *)&D_80162978[battle_task_start(kakusan_ring_task)];
        p->pos.vx = t->pos.vx;
        p->pos.vy = t->pos.vy;
        p->pos.vz = t->pos.vz;
        p = (KakusanTask *)&D_80162978[battle_task_start(kakusan_ground_glow_task)];
        p->pos.vx = t->pos.vx;
        p->pos.vy = t->pos.vy;
        p->pos.vz = t->pos.vz;
        p->pos.vx = t->pos.vx;
        p->pos.vy = 0;
        p->pos.vz = t->pos.vz;
        p->rot.vx = 0x400;
        p->rot.vy = ratan2(kakusan_middle.vx - t->pos.vx, kakusan_middle.vz - t->pos.vz);
        p->rot.vz = 0;
    }
    if (t->frame < 40) {
        for (i = 0; i < 10; i++) {
            if (kakusan_targets >> i & 1) {
                p = (KakusanTask *)&D_80162978[battle_task_start(kakusan_burst_task)];
                battle_bone_position(i, D_801518E4[i].bone[0], &p->pos);
                v.vx = 0;
                v.vy = 0;
                v.vz = rand() % 400 + 400;
                rot.vx = rand() % 4096;
                rot.vy = rand() % 4096;
                rot.vz = 0;
                RotMatrix(&rot, &m);
                ApplyMatrixSV(&m, &v, &v);
                p->pos.vx += v.vx;
                p->pos.vy += v.vy;
                p->pos.vz += v.vz;
                p->kind = 1;
            }
        }
    }
    if (t->frame == 40) {
        for (i = 0; i < 10; i++) {
            if (kakusan_targets >> i & 1) {
                battle_start_actor_flipbook(i, 0x3A, 0x1000);
                battle_queue_target_hit(i);
            }
        }
        VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x95, -1, 0x40);
    }
    if (++t->frame == 50) {
        battle_ease_start(0, 20);
        t->state = -1;
    }
}

void kakusan_begin(int targets, int attacker)
{
    KakusanTask *t;
    SVECTOR d;

    battle_task_start(kakusan_flip_task);
    battle_queue_tim(kakusan_texture, 0, 0, 0);
    kakusan_targets = targets;
    t = (KakusanTask *)&D_80162978[battle_task_start(kakusan_main_task)];
    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &t->pos);
    kakusan_targets_middle(targets, &kakusan_middle);
    d.vx = kakusan_middle.vx - t->pos.vx;
    d.vy = kakusan_middle.vy - t->pos.vy;
    d.vz = kakusan_middle.vz - t->pos.vz;
    battle_look_matrix(&d, &kakusan_aim);
    kakusan_distance = SquareRoot0(d.vx * d.vx + d.vy * d.vy + d.vz * d.vz);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x131, attacker, 0);
    D_800F5B70 = D_800F5B71 = D_800F5B72 = 0;
    battle_ease_start(0xC00, 10);
}
