/* MAGIC/TRIANGLE.BIN: 0x801B0000-0x801B13BC, then its texture, models, draw records, flipbooks and the two packet
 * buffers to 0x801EB1C4. Its texture is queued, the attacker plays effect 0xFF, and at each target, 4 frames apart: the
 * stage's far colour eases to a dark blue and a spinning triangle of three blades flies in from behind the field for
 * 15 frames, flashing, then turns faster, shrinks and rises; at 38 a whirl of two ring models opens on the target with
 * flames thrown up round it, at 59-62 splashes burst on the target, a ring grows at 60, and on 63 the target is hit
 * (its effect 0x95). The colour eases back at 80. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* The sprite sets battle_draw_sprite_set draws (battle_scene.c's), the colour as bytes. */
typedef struct {
    unsigned char *data; /* +4 the frame count */
    unsigned char r, g, b, code;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

/* A piece: the triangle (v its step a frame, turn and scale), a splash (kind its flipbook), a flame (a battle task: v
 * its turn, kind its flipbook), the ring, the whirl and the flames' source: pos. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v;
    short kind;
    short turn;
    short scale;
} TrianglePiece;

/* The effect at one target: from the attacker's bone to the target's. */
typedef struct {
    short state, frame;
    SVECTOR from;
    SVECTOR to;
    short pad14[4];
    short target;
} TriangleMain;

int rand(void);
int rsin(int a);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
int battle_task60_start(void (*fn)(void));
void battle_ease_start(int to, int n);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(int id, int actor, int pan);

extern short D_801590D4; /* the battle task running (D_801621F0) */
extern unsigned char D_800F5B70[3]; /* the stage's far colour */
extern unsigned char triangle_tim[];  /* the texture (a TIM) */
extern BattleSpriteSet triangle_splash_sprites;  /* a splash */
extern unsigned char *triangle_splash_books[5]; /* its flipbooks */
extern BattleDraw triangle_ring_draw;       /* the ring */
extern SVECTOR triangle_ring_rot;          /* its turn */
extern short triangle_level;            /* the triangle's level */
extern BattleDraw triangle_middle_draw, triangle_glow_draw, triangle_blade_draw; /* the triangle's middle, its glow and a blade */
extern void *triangle_middle_models[6];         /* the middle's models */
extern BattleSpriteSet triangle_flame_sprites;  /* a flame */
extern unsigned char *triangle_flame_books[2]; /* its flipbooks */
extern short triangle_whirl_level;            /* the whirl's level */
extern VECTOR triangle_whirl_scale;           /* the whirl's scale */
extern BattleDraw triangle_whirl_draw;       /* the whirl */
extern void *triangle_whirl_models[4];         /* its models */
extern BattleSpriteSet triangle_source_sprites;  /* the flames' source */
extern short triangle_flame_turns[12];        /* the flames' turns, by frame */
extern unsigned char triangle_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *triangle_packet;            /* the next free packet */

void triangle_begin(int targets, int attacker);

void triangle_start(int targets, int attacker)
{
    triangle_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void triangle_flip_task(void)
{
    TrianglePiece *t = (TrianglePiece *)&D_80162978[D_8015169C];

    triangle_packet = triangle_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A splash plays its flipbook once; kind 4 is drawn darker. */
void triangle_splash_task(void)
{
    TrianglePiece *t = (TrianglePiece *)&D_80162978[D_8015169C];
    unsigned char c;

    battle_place_scaled(&t->pos, 0x2000, 0);
    triangle_splash_sprites.frame = t->frame;
    c = t->kind == 4 ? 0x40 : 0x60;
    triangle_splash_sprites.r = triangle_splash_sprites.g = triangle_splash_sprites.b = c;
    triangle_splash_sprites.data = triangle_splash_books[t->kind];
    triangle_packet = battle_draw_sprite_set(&triangle_splash_sprites, D_801517C0->ot, 12, triangle_packet);
    if (D_80062D98)
        return;
    if (++t->frame == ((int *)triangle_splash_books[t->kind])[1])
        t->state = -1;
}

/* The ring on the target: grows for 16 frames, brightening. */
void triangle_ring_task(void)
{
    TrianglePiece *t = (TrianglePiece *)&D_80162978[D_8015169C];
    MATRIX m, r;
    long flag;
    short i;
    int shade;

    for (i = 0; i < 3; i++)
        m.m[0][i] = m.m[1][i] = m.m[2][i] = 0;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&t->pos, (VECTOR *)m.t, &flag);
    m.m[0][0] = m.m[1][1] = m.m[2][2] = t->frame * 600 + 0x800;
    RotMatrixYXZ(&triangle_ring_rot, &r);
    MulMatrix(&m, &r);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    shade = t->frame << 8;
    triangle_ring_draw.shade = shade;
    triangle_packet = battle_draw_part(&triangle_ring_draw, D_801517C0->ot, 12, triangle_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 16)
        t->state = -1;
}

/* The triangle: its middle, glow and three blades, flashing every other frame while it brightens for 15 frames; it
 * flies on its step for 5 frames, turning, then turns faster, shrinks, rises and dims to frame 40. */
void triangle_blades_task(void)
{
    TrianglePiece *t = (TrianglePiece *)&D_80162978[D_8015169C];
    MATRIX m, w, blade, unused; /* the game's frame has room for a matrix no code uses */
    VECTOR scale;
    SVECTOR rot, r;
    short i;

    if (t->frame >= 15 || t->frame % 2 == 0) {
        rot.vx = t->turn;
        rot.vy = t->turn + 0x800;
        rot.vz = 0;
        RotMatrixYXZ(&rot, &m);
        scale.vx = scale.vy = scale.vz = t->scale;
        ScaleMatrix(&m, &scale);
        m.t[0] = t->pos.vx;
        m.t[1] = t->pos.vy;
        m.t[2] = t->pos.vz;
        CompMatrix(&D_800FA63C.m, &m, &w);
        SetRotMatrix(&w);
        SetTransMatrix(&w);
        SetFarColor(0, 0, 0);
        triangle_middle_draw.shade = triangle_level;
        triangle_middle_draw.model = triangle_middle_models[t->frame % 6];
        triangle_packet = battle_draw_part(&triangle_middle_draw, D_801517C0->ot, 12, triangle_packet);
        triangle_glow_draw.shade = 0x1000 - (triangle_level << 5);
        triangle_packet = battle_draw_part(&triangle_glow_draw, D_801517C0->ot, 12, triangle_packet);
        triangle_blade_draw.shade = 0x1000 - (triangle_level << 5);
        triangle_packet = battle_draw_part(&triangle_blade_draw, D_801517C0->ot, 12, triangle_packet);
        rot.vx = t->turn;
        rot.vy = t->turn + 0x800;
        rot.vz = 0;
        RotMatrixYXZ(&rot, &m);
        for (i = 0; i < 3; i++) {
            r.vx = 0x4D8;
            r.vy = i * 1365;
            r.vz = 0;
            RotMatrixYXZ(&r, &w);
            MulMatrix0(&m, &w, &blade);
            ScaleMatrix(&blade, &scale);
            blade.t[0] = t->pos.vx;
            blade.t[1] = t->pos.vy;
            blade.t[2] = t->pos.vz;
            CompMatrix(&D_800FA63C.m, &blade, &blade);
            SetRotMatrix(&blade);
            SetTransMatrix(&blade);
            triangle_blade_draw.shade = 0x1000 - (triangle_level << 5);
            triangle_packet = battle_draw_part(&triangle_blade_draw, D_801517C0->ot, 12, triangle_packet);
        }
    }
    if (D_80062D98)
        return;
    if (t->frame < 15)
        triangle_level += 8;
    if (t->frame >= 15 && t->frame < 20) {
        t->pos.vx += t->v.vx;
        t->pos.vy += t->v.vy;
        t->pos.vz += t->v.vz;
        t->turn += 0x80;
    }
    if (t->frame >= 20 && t->frame < 25)
        t->turn += 0x80;
    if (t->frame >= 25) {
        t->turn += 0x100;
        t->scale -= 2000;
        t->pos.vy += 0x50;
        triangle_level -= 4;
    }
    if (++t->frame == 40)
        t->state = -1;
}

/* A flame thrown up from the whirl (a battle task): a flipbook turned by v, until its book ends. */
void triangle_flame_task(void)
{
    TrianglePiece *s = (TrianglePiece *)&D_801621F0[D_801590D4];
    MATRIX m, scale;
    SVECTOR unused; /* the game's frame has room for it */
    long flag;
    short i;

    for (i = 0; i < 3; i++)
        scale.m[0][i] = scale.m[1][i] = scale.m[2][i] = 0;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&s->pos, (VECTOR *)scale.t, &flag);
    scale.m[0][0] = scale.m[1][1] = scale.m[2][2] = 0x3000;
    RotMatrixYXZ(&s->v, &m);
    MulMatrix(&scale, &m);
    SetRotMatrix(&scale);
    SetTransMatrix(&scale);
    triangle_flame_sprites.frame = s->frame;
    triangle_flame_sprites.data = triangle_flame_books[s->kind];
    D_80163C74 = battle_draw_sprite_set(&triangle_flame_sprites, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++s->frame == ((int *)triangle_flame_books[s->kind])[1])
        s->state = -1;
}

/* The whirl on the target: two ring models turning opposite ways, brightening for 8 frames and dimming from 13; 20
 * frames. */
void triangle_whirl_task(void)
{
    TrianglePiece *t = (TrianglePiece *)&D_80162978[D_8015169C];
    MATRIX m;
    SVECTOR rot;

    rot.vy = t->frame << 6;
    rot.vx = rot.vz = 0;
    RotMatrix(&rot, &m);
    triangle_whirl_scale.vx = triangle_whirl_scale.vz = 0x1800;
    ScaleMatrix(&m, &triangle_whirl_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = 0;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    triangle_whirl_draw.shade = triangle_whirl_level * 6;
    triangle_whirl_draw.model = triangle_whirl_models[t->frame % 4];
    triangle_packet = battle_draw_part(&triangle_whirl_draw, D_801517C0->ot, 12, triangle_packet);
    rot.vy = -t->frame << 6;
    rot.vx = rot.vz = 0;
    RotMatrix(&rot, &m);
    triangle_whirl_scale.vx = triangle_whirl_scale.vz = 0x2800;
    ScaleMatrix(&m, &triangle_whirl_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = 0;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    triangle_whirl_draw.model = triangle_whirl_models[(t->frame + 2) % 4];
    triangle_packet = battle_draw_part(&triangle_whirl_draw, D_801517C0->ot, 12, triangle_packet);
    if (D_80062D98)
        return;
    if (t->frame < 8)
        triangle_whirl_level++;
    if (t->frame >= 13)
        triangle_whirl_level--;
    if (++t->frame == 20)
        t->state = -1;
}

/* The flames' source on the target: pulses, throwing a flame up each of its first 12 frames; 20 frames. */
void triangle_source_task(void)
{
    TrianglePiece *t = (TrianglePiece *)&D_80162978[D_8015169C];
    TrianglePiece *s;

    battle_place_scaled(&t->pos, (short)(rsin(t->frame * 102) << 2), 0);
    triangle_source_sprites.frame = t->frame % 2;
    triangle_packet = battle_draw_sprite_set(&triangle_source_sprites, D_801517C0->ot, 12, triangle_packet);
    if (D_80062D98)
        return;
    if (t->frame < 12) {
        s = (TrianglePiece *)&D_801621F0[battle_task60_start(triangle_flame_task)];
        s->pos.vx = t->pos.vx;
        s->pos.vy = t->pos.vy;
        s->pos.vz = t->pos.vz;
        s->v.vx = s->v.vy = 0;
        s->v.vz = triangle_flame_turns[t->frame] * 340 + rand() % 200 - 100;
        s->kind = rand() % 2;
    }
    if (++t->frame == 20)
        t->state = -1;
}

/* The effect at one target. */
void triangle_main_task(void)
{
    TriangleMain *t;
    TrianglePiece *p;
    MATRIX unused1; /* the game's frame has room for these */
    VECTOR unused2;
    short i;

    t = (TriangleMain *)&D_80162978[D_8015169C];
    if (D_80062D98)
        return;
    if (!t->frame) {
        p = (TrianglePiece *)&D_80162978[battle_task_start(triangle_blades_task)];
        p->pos.vy = -600;
        p->pos.vx = 0;
        p->pos.vz = -0x6A4;
        p->v.vx = (t->to.vx - p->pos.vx) / 5;
        p->v.vy = (-2000 - p->pos.vy) / 5;
        p->v.vz = (t->to.vz - p->pos.vz) / 5;
        p->turn = 0;
        p->scale = 0x6000;
        D_800F5B70[0] = 0x20;
        D_800F5B70[1] = D_800F5B70[2] = 8;
        battle_ease_start(0x1000, 20);
    }
    if (t->frame == 38) {
        p = (TrianglePiece *)&D_80162978[battle_task_start(triangle_whirl_task)];
        p->pos.vx = t->to.vx;
        p->pos.vy = t->to.vy;
        p->pos.vz = t->to.vz;
        p = (TrianglePiece *)&D_80162978[battle_task_start(triangle_source_task)];
        p->pos.vx = t->to.vx;
        p->pos.vy = t->to.vy;
        p->pos.vz = t->to.vz;
    }
    if (t->frame == 60) {
        p = (TrianglePiece *)&D_80162978[battle_task_start(triangle_ring_task)];
        p->pos.vx = t->to.vx;
        p->pos.vy = t->to.vy;
        p->pos.vz = t->to.vz;
    }
    if (t->frame == 63) {
        battle_queue_target_hit(t->target);
        battle_play_effect_at_actor(0x95, t->target, 0);
    }
    if (t->frame >= 59 && t->frame <= 62) {
        p = (TrianglePiece *)&D_80162978[battle_task_start(triangle_splash_task)];
        p->pos.vx = t->to.vx;
        p->pos.vy = t->to.vy;
        p->pos.vz = t->to.vz;
        p->pos.vx += rand() % 600 - 300;
        p->pos.vy += rand() % 600 - 300;
        p->pos.vz += rand() % 600 - 300;
        p->kind = rand() % 4;
        for (i = 0; i < 2; i++) {
            p = (TrianglePiece *)&D_80162978[battle_task_start(triangle_splash_task)];
            p->pos.vx = t->to.vx;
            p->pos.vy = t->to.vy;
            p->pos.vz = t->to.vz;
            p->pos.vx += rand() % 1600 - 800;
            p->pos.vy += rand() % 1600 - 800;
            p->pos.vz += rand() % 1600 - 800;
            p->kind = 4;
        }
    }
    if (++t->frame == 80) {
        battle_ease_start(0, 10);
        t->state = -1;
    }
}

void triangle_target(int target, int attacker)
{
    TriangleMain *t = (TriangleMain *)&D_80162978[battle_task_start(triangle_main_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[0], &t->from);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    t->target = target;
}

void triangle_begin(int targets, int attacker)
{
    battle_task_start(triangle_flip_task);
    battle_queue_tim(triangle_tim, 0, 0, 0);
    battle_each_target(targets, attacker, 4, triangle_target);
    battle_play_effect_at_actor(0xFF, attacker, 0);
}
