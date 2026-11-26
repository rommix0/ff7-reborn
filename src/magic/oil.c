/* MAGIC/OIL.BIN: 0x801B0000-0x801B0B40, then its texture, models and sprites. A gush of oil at each target: two
 * splashes and a big one burst on it at frames 5-8, a stream model falls from the attacker to it, and at frame 15 a
 * puddle spreads under it (effect 0xA); the hit is at frame 40. Sound 0xD5. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's BattleSpriteSet, its colour as bytes. */
typedef struct {
    unsigned char *data; /* +4 the frame count */
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} BattleSpriteSet;

typedef struct {
    short state, frame;
} OilFlip;

/* A piece of the gush: a splash on the target (in the battle's task slots: pos, big the bigger flipbook), the stream
 * (from the attacker's bone along dir, len long) or the puddle (at pos). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR dir;
    short ry, pad16;
    short len;
    short big;
} OilPiece;

/* A target's task: from the attacker's hit bone to the target's. */
typedef struct {
    short state, frame;
    SVECTOR from;
    SVECTOR to;
    short pad14[4];
    short target;
} OilTarget;

int rand(void);
int ratan2(int y, int x);
int SquareRoot0(int a);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
int battle_task60_start(void (*fn)(void));
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
void battle_add_draw_mode(void *ot, unsigned short tpage);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);

extern short D_801590D4; /* the battle task running */
extern void *D_80163C74;
extern unsigned char oil_texture[];          /* the texture */
extern BattleSpriteSet oil_splash_sprite;          /* the splash */
extern unsigned char *oil_splash_books[2];        /* the splashes' flipbooks */
extern BattleDraw oil_stream_draw;               /* the stream */
extern VECTOR oil_stream_scale;                   /* its scale */
extern SVECTOR oil_stream_tilt;                  /* its tilt */
extern short oil_stream_growth;                    /* the stream's growth */
extern short oil_puddle_shade;                    /* the puddle's brightness */
extern BattleDraw oil_puddle_draw;               /* the puddle */
extern void *oil_puddle_models[8];                 /* its models, a frame each */
extern unsigned char oil_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *oil_packet;                    /* the next free packet */

void oil_begin(int targets, int attacker);

void oil_start(int targets, int attacker)
{
    oil_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void oil_flip_task(void)
{
    OilFlip *t = (OilFlip *)&D_80162978[D_8015169C];

    oil_packet = oil_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A splash plays its flipbook once, drawn additive. */
void oil_splash_task(void)
{
    OilPiece *t = (OilPiece *)&D_801621F0[D_801590D4];
    MATRIX *m = battle_place_scaled(&t->pos, !t->big ? 0x1800 : 0x2000, 0);
    unsigned char c;

    oil_splash_sprite.frame = t->frame;
    c = t->big == 4 ? 0x40 : 0x60;
    oil_splash_sprite.r = oil_splash_sprite.g = oil_splash_sprite.b = c;
    oil_splash_sprite.data = oil_splash_books[t->big];
    if (m->t[2] > 0) {
        /* the game hands the mode the OT entry's link, not the entry's address */
        battle_add_draw_mode((void *)D_801517C0->ot[m->t[2] >> 4], 0x20);
        D_80163C74 = battle_draw_sprite_set(&oil_splash_sprite, D_801517C0->ot, 12, D_80163C74);
    }
    if (D_80062D98)
        return;
    if (++t->frame == ((int *)oil_splash_books[t->big])[1])
        t->state = -1;
}

/* The stream falls from the attacker: 4 frames growing, then 4 thinning. */
void oil_stream_task(void)
{
    OilPiece *t = (OilPiece *)&D_80162978[D_8015169C];
    MATRIX m, look, out;

    battle_look_matrix(&t->dir, &look);
    RotMatrix(&oil_stream_tilt, &m);
    MulMatrix0(&look, &m, &m);
    oil_stream_scale.vy = t->len * oil_stream_growth / 4;
    ScaleMatrix(&m, &oil_stream_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &out);
    SetRotMatrix(&out);
    SetTransMatrix(&out);
    SetFarColor(0, 0, 0);
    oil_packet = battle_draw_part(&oil_stream_draw, D_801517C0->ot, 12, oil_packet);
    if (D_80062D98)
        return;
    if (t->frame < 4)
        oil_stream_growth++;
    else {
        oil_stream_scale.vx -= 0x800;
        oil_stream_scale.vz -= 0x800;
    }
    if (++t->frame == 8)
        t->state = -1;
}

/* The puddle: an 8-frame model loop, brightening over 8 frames and fading from frame 13. */
void oil_puddle_task(void)
{
    OilPiece *t = (OilPiece *)&D_80162978[D_8015169C];
    MATRIX out;
    VECTOR scale;
    SVECTOR unused; /* the game's frame has 8 bytes nothing uses */
    SVECTOR rot;
    MATRIX m;

    rot.vx = 0x400;
    rot.vy = rot.vz = 0;
    RotMatrixYXZ(&rot, &m);
    scale.vx = scale.vy = scale.vz = 0x2800;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &out);
    oil_puddle_draw.model = oil_puddle_models[(short)(t->frame % 8)];
    oil_puddle_draw.shade = oil_puddle_shade * 12;
    SetRotMatrix(&out);
    SetTransMatrix(&out);
    oil_packet = battle_draw_part(&oil_puddle_draw, D_801517C0->ot, 12, oil_packet);
    if (D_80062D98)
        return;
    if (t->frame < 8)
        oil_puddle_shade++;
    if (t->frame >= 13)
        oil_puddle_shade--;
    if (++t->frame == 20)
        t->state = -1;
}

void oil_target_task(void)
{
    OilTarget *t = (OilTarget *)&D_80162978[D_8015169C];
    OilPiece *s;
    SVECTOR unused0; /* the game's frame has these two nothing uses */
    SVECTOR d;
    MATRIX unused1;
    short len, i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        s = (OilPiece *)&D_80162978[battle_task_start(oil_stream_task)];
        s->ry = ratan2(t->to.vx - t->from.vx, t->to.vz - t->from.vz);
        s->pos.vx = t->from.vx;
        s->pos.vy = t->from.vy;
        s->pos.vz = t->from.vz;
        d.vx = s->dir.vx = t->to.vx - t->from.vx;
        d.vy = s->dir.vy = t->to.vy - t->from.vy;
        d.vz = s->dir.vz = t->to.vz - t->from.vz;
        len = SquareRoot0(d.vx * d.vx + d.vy * d.vy + d.vz * d.vz);
        s->len = (len << 12) / 2800;
    }
    if (t->frame == 15) {
        s = (OilPiece *)&D_80162978[battle_task_start(oil_puddle_task)];
        s->pos.vx = t->to.vx;
        s->pos.vy = 0;
        s->pos.vz = t->to.vz;
        VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0xA, t->target, 0);
    }
    if (t->frame == 40)
        battle_queue_target_hit(t->target);
    if (t->frame >= 5 && t->frame < 9) {
        for (i = 0; i < 2; i++) {
            s = (OilPiece *)&D_801621F0[battle_task60_start(oil_splash_task)];
            battle_bone_position(t->target, D_801518E4[t->target].bone[0], &s->pos);
            s->pos.vx += rand() % 1200 - 600;
            s->pos.vy += rand() % 1200 - 600;
            s->pos.vz += rand() % 1200 - 600;
            s->big = 0;
        }
        s = (OilPiece *)&D_801621F0[battle_task60_start(oil_splash_task)];
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &s->pos);
        s->pos.vx += rand() % 600 - 300;
        s->pos.vy += rand() % 600 - 300;
        s->pos.vz += rand() % 600 - 300;
        s->big = 1;
    }
    if (++t->frame == 50)
        t->state = -1;
}

void oil_target(int target, int attacker)
{
    OilTarget *t = (OilTarget *)&D_80162978[battle_task_start(oil_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[0], &t->from);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    t->target = target;
}

void oil_begin(int targets, int attacker)
{
    battle_task_start(oil_flip_task);
    battle_queue_tim(oil_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, oil_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0xD5, attacker, 0);
}
