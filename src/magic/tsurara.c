/* MAGIC/TSURARA.BIN: 0x801B0000-0x801B0CDC, then its texture, flipbooks, models, draw records and the two packet
 * buffers to 0x801E9B50. Its texture is queued, the attacker plays effect 0x16E, the stage's far colour eases to blue,
 * and at each target, 4 frames apart: five icicles fall round the target from 3000-5000 up, one of three models each,
 * and tip over once they reach the ground; at 10 a ring spreads on the ground and for 4 frames shards burst outward
 * and ice chips fly up and fall; the target is hit on frame 30. The colour eases back when the last task ends. GCC
 * 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* The sprite sets battle_draw_sprite_set draws (battle_scene.c's), the colour as bytes. */
typedef struct {
    unsigned char *data; /* +4 the frame count */
    unsigned char r, g, b, code;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

/* A piece: an icicle (v.vy its fall, kind its model, turn its heading and tilt as it tips), a shard (v its drift), a
 * chip (a battle task: v its flight, kind its flipbook), the ring: pos. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v;
    short kind;
    short turn, tilt;
} TsuraraPiece;

/* The effect at one target: from the attacker's bone to the target's. */
typedef struct {
    short state, frame;
    SVECTOR from;
    SVECTOR to;
    short pad14[3];
    short target;
} TsuraraMain;

int rand(void);
int rsin(int a);
int rcos(int a);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
int battle_task60_start(void (*fn)(void));
void battle_ease_start(int to, int n);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(int id, int actor, int pan);

extern short D_801590D4; /* the battle task running (D_801621F0) */
extern unsigned char D_800F5B70[3]; /* the stage's far colour */
extern unsigned char tsurara_tim[];  /* the texture (a TIM) */
extern int tsurara_shard_frames;              /* the shard's frames (its flipbook's count) */
extern BattleSpriteSet tsurara_chip_sprites;  /* a chip */
extern unsigned char *tsurara_chip_books[2]; /* its flipbooks */
extern BattleSpriteSet tsurara_shard_sprites;  /* a shard */
extern VECTOR tsurara_icicle_scale;           /* an icicle's scale */
extern BattleDraw tsurara_icicle_draw;       /* an icicle */
extern void *tsurara_icicle_models[3];         /* its models */
extern MATRIX tsurara_ring_matrix;           /* the ring's place and scale */
extern BattleDraw tsurara_ring_draw;       /* the ring */
extern MATRIX tsurara_place_matrix;           /* tsurara_place's */
extern unsigned char tsurara_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *tsurara_packet;            /* the next free packet */

void tsurara_begin(int targets, int attacker);

void tsurara_start(int targets, int attacker)
{
    tsurara_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; when it's the last task running, eases the far colour back and ends. */
void tsurara_flip_task(void)
{
    TsuraraPiece *t = (TsuraraPiece *)&D_80162978[D_8015169C];

    tsurara_packet = tsurara_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2) {
        battle_ease_start(0, 10);
        t->state = -1;
    }
}

/* Sets the GTE to draw at pos turned by rot (the scale set first is overwritten by the turn). */
MATRIX *tsurara_place(SVECTOR *pos, SVECTOR *rot, short scale)
{
    long flag;
    short i;

    for (i = 0; i < 3; i++)
        tsurara_place_matrix.m[0][i] = tsurara_place_matrix.m[1][i] = tsurara_place_matrix.m[2][i] = 0;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(pos, (VECTOR *)tsurara_place_matrix.t, &flag);
    tsurara_place_matrix.m[0][0] = tsurara_place_matrix.m[1][1] = tsurara_place_matrix.m[2][2] = scale;
    RotMatrixYXZ(rot, &tsurara_place_matrix);
    SetRotMatrix(&tsurara_place_matrix);
    SetTransMatrix(&tsurara_place_matrix);
    return &tsurara_place_matrix;
}

/* A chip (a battle task): spins as it flies up and falls, fading from frame 12; 20 frames. */
void tsurara_chip_task(void)
{
    TsuraraPiece *s = (TsuraraPiece *)&D_801621F0[D_801590D4];
    SVECTOR rot;

    rot.vx = rot.vy = 0;
    rot.vz = s->frame << 8;
    tsurara_place(&s->pos, &rot, 0x1800);
    tsurara_chip_sprites.data = tsurara_chip_books[s->kind];
    tsurara_chip_sprites.r = tsurara_chip_sprites.g = tsurara_chip_sprites.b = s->frame < 12 ? 0x80 : (20 - s->frame) << 4;
    D_80163C74 = battle_draw_sprite_set(&tsurara_chip_sprites, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    s->v.vy += 40;
    s->pos.vx += s->v.vx;
    s->pos.vy += s->v.vy;
    s->pos.vz += s->v.vz;
    if (++s->frame == 20)
        s->state = -1;
}

/* A shard: its flipbook drifting along v. */
void tsurara_shard_task(void)
{
    TsuraraPiece *t = (TsuraraPiece *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2000, 0);
    tsurara_shard_sprites.frame = t->frame;
    tsurara_packet = battle_draw_sprite_set(&tsurara_shard_sprites, D_801517C0->ot, 12, tsurara_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->v.vx;
    t->pos.vy += t->v.vy;
    t->pos.vz += t->v.vz;
    if (++t->frame >= tsurara_shard_frames)
        t->state = -1;
}

/* An icicle: falls faster and faster to the ground, then tips over, fading from frame 17; 25 frames. */
void tsurara_icicle_task(void)
{
    TsuraraPiece *t = (TsuraraPiece *)&D_80162978[D_8015169C];
    MATRIX m, unused; /* the game's frame has room for a matrix no code uses */
    SVECTOR rot;

    rot.vx = t->tilt;
    rot.vy = t->turn;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &m);
    ScaleMatrix(&m, &tsurara_icicle_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    tsurara_icicle_draw.model = tsurara_icicle_models[t->kind];
    tsurara_icicle_draw.shade = t->frame <= 16 ? 0x80 : (25 - t->frame) << 4;
    tsurara_packet = battle_draw_part(&tsurara_icicle_draw, D_801517C0->ot, 12, tsurara_packet);
    if (D_80062D98)
        return;
    if (t->pos.vy < 100) {
        t->v.vy += 50;
        t->pos.vy += t->v.vy;
    } else
        t->tilt += 0x40;
    if (++t->frame == 25)
        t->state = -1;
}

/* The ring on the ground: spreads and brightens for 15 frames. */
void tsurara_ring_task(void)
{
    TsuraraPiece *t = (TsuraraPiece *)&D_80162978[D_8015169C];
    MATRIX m;

    tsurara_ring_matrix.m[0][0] = tsurara_ring_matrix.m[1][1] = tsurara_ring_matrix.m[2][2] = t->frame * 2000;
    tsurara_ring_matrix.t[0] = t->pos.vx;
    tsurara_ring_matrix.t[1] = t->pos.vy;
    tsurara_ring_matrix.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &tsurara_ring_matrix, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    tsurara_ring_draw.shade = t->frame * 273;
    tsurara_packet = battle_draw_part(&tsurara_ring_draw, D_801517C0->ot, 12, tsurara_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 15)
        t->state = -1;
}

/* The effect at one target: the icicles at once, round it 720-920 apart; the ring at 10, shards and chips at 10-13,
 * the hit at 30; 45 frames. */
void tsurara_main_task(void)
{
    TsuraraMain *t = (TsuraraMain *)&D_80162978[D_8015169C];
    TsuraraPiece *p;
    MATRIX unused[2]; /* the game's frame has room for two matrices no code uses */
    short i, a;

    if (D_80062D98)
        return;
    if (!t->frame) {
        a = rand() % 4096;
        for (i = 0; i < 5; i++) {
            p = (TsuraraPiece *)&D_80162978[battle_task_start(tsurara_icicle_task)];
            p->pos.vx = t->to.vx + (rcos(a) * 500 >> 12);
            p->pos.vz = t->to.vz + (rsin(a) * 500 >> 12);
            p->pos.vy = -3000 - rand() % 2000;
            p->v.vy = 100;
            p->turn = a;
            p->tilt = 0;
            p->kind = rand() % 3;
            a += 720 + rand() % 200;
        }
    }
    if (t->frame == 10) {
        p = (TsuraraPiece *)&D_80162978[battle_task_start(tsurara_ring_task)];
        p->pos.vx = t->to.vx;
        p->pos.vz = t->to.vz;
        p->pos.vy = 0;
    }
    if (t->frame >= 10 && t->frame <= 13) {
        for (i = 0; i < 2; i++) {
            a = rand() % 4096;
            p = (TsuraraPiece *)&D_80162978[battle_task_start(tsurara_shard_task)];
            p->v.vx = (unsigned)(rcos(a) * 25) >> 10;
            p->v.vz = (unsigned)(rsin(a) * 25) >> 10;
            p->v.vy = -rand() % 100;
            p->pos.vx = t->to.vx + p->v.vx * 4;
            p->pos.vz = t->to.vz + p->v.vz * 4;
            p->pos.vy = 0;
        }
        for (i = 0; i < 2; i++) {
            a = rand() % 4096;
            p = (TsuraraPiece *)&D_801621F0[battle_task60_start(tsurara_chip_task)];
            p->v.vx = (unsigned)(rcos(a) * 25) >> 10;
            p->v.vz = (unsigned)(rsin(a) * 25) >> 10;
            p->v.vy = -300 - rand() % 200;
            p->pos.vx = t->to.vx + p->v.vx * 4;
            p->pos.vz = t->to.vz + p->v.vz * 4;
            p->kind = i;
            p->pos.vy = 0;
        }
    }
    if (t->frame == 30)
        battle_queue_target_hit(t->target);
    if (++t->frame == 45)
        t->state = -1;
}

void tsurara_target(int target, int attacker)
{
    TsuraraMain *t = (TsuraraMain *)&D_80162978[battle_task_start(tsurara_main_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[0], &t->from);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    t->target = target;
}

void tsurara_begin(int targets, int attacker)
{
    battle_task_start(tsurara_flip_task);
    battle_queue_tim(tsurara_tim, 0, 0, 0);
    battle_each_target(targets, attacker, 4, tsurara_target);
    battle_play_effect_at_actor(0x16E, attacker, 0x40);
    D_800F5B70[0] = D_800F5B70[1] = 0;
    D_800F5B70[2] = 0x40;
    battle_ease_start(0x1000, 10);
}
