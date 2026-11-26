/* MAGIC/RAKUSEKI.BIN: 0x801B0000-0x801B10C4, then its models, sprites and textures. A boulder drops on each target
 * from above, 4 frames apart, and at frame 5 splits into two rocks, each of which bounces into two smaller ones; each
 * landing throws up 6 bits of grit and the hit shakes the screen. Dust puffs round the target at frame 4; effect 0xD6
 * at the attacker. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* The sprite sets battle_draw_sprite_set draws (battle_scene.c's), the colour as bytes. */
typedef struct {
    unsigned char *data; /* +4 the frame count */
    unsigned char r, g, b, code;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

/* A target's task: from the attacker's bone 5 to the target's bone 0. */
typedef struct {
    short state, frame;
    SVECTOR from, to;
    short pad14[3];
    short target;
} RakusekiTarget;

/* A boulder, rock, bit of grit or dust puff: falls by vel, turning by spin about z; kind its model or sprite frame. */
typedef struct {
    short state, frame;
    SVECTOR pos, vel;
    short kind, angle, spin;
} RakusekiRock;

int rand(void);
int rsin(int a);
int rcos(int a);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_add_draw_mode(void *ot, unsigned short tpage);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);

extern short D_801031EA; /* the camera's height: the shake moves it */

extern unsigned char rakuseki_texture[]; /* the texture */
extern int rakuseki_dust_frames; /* the dust's frame count, in its sprite file */
extern BattleSpriteSet rakuseki_grit; /* the grit */
extern BattleSpriteSet rakuseki_dust; /* the dust */
extern VECTOR rakuseki_rock_scale; /* the rock's scale */
extern BattleDraw rakuseki_rock_draw; /* the rock */
extern void *rakuseki_rock_models[4]; /* the rocks' models */
extern BattleSpriteSet rakuseki_shadow; /* a rock's shadow */
extern VECTOR rakuseki_half_scale; /* the half boulder's scale */
extern BattleDraw rakuseki_half_draw; /* the half boulder */
extern void *rakuseki_half_models[3]; /* the half boulders' models */
extern VECTOR rakuseki_boulder_scale; /* the boulder's scale */
extern BattleDraw rakuseki_boulder_draw; /* the boulder */
extern MATRIX rakuseki_place_matrix; /* the matrix rakuseki_place leaves */
extern unsigned char rakuseki_packets[2][0xC000]; /* the packets of this frame and the last */
extern POLY_FT4 *rakuseki_packet; /* the next free packet */

void rakuseki_begin(int targets, int attacker);

void rakuseki_start(int targets, int attacker)
{
    rakuseki_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void rakuseki_flip_task(void)
{
    RakusekiRock *t = (RakusekiRock *)&D_80162978[D_8015169C];

    rakuseki_packet = (POLY_FT4 *)rakuseki_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* Sets the GTE to draw at pos under the camera, turned by rot and scaled; the matrix is kept for the caller. */
MATRIX *rakuseki_place(SVECTOR *pos, SVECTOR *rot, short scale)
{
    MATRIX m = {0};
    long flag;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(pos, (VECTOR *)m.t, &flag);
    m.m[0][0] = m.m[1][1] = m.m[2][2] = scale;
    MulMatrix(&m, &D_800FA63C.m);
    RotMatrixYXZ(rot, &rakuseki_place_matrix);
    MulMatrix(&m, &rakuseki_place_matrix);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    rakuseki_place_matrix.t[0] = m.t[0];
    rakuseki_place_matrix.t[1] = m.t[1];
    rakuseki_place_matrix.t[2] = m.t[2];
    return &rakuseki_place_matrix;
}

/* A bit of grit spinning, bouncing off the floor, 15 frames. */
void rakuseki_grit_task(void)
{
    RakusekiRock *t = (RakusekiRock *)&D_80162978[D_8015169C];
    SVECTOR rot;

    rot.vx = rot.vy = 0;
    rot.vz = t->frame << 8;
    rakuseki_place(&t->pos, &rot, 0x1800);
    rakuseki_grit.frame = t->kind;
    rakuseki_packet = battle_draw_sprite_set(&rakuseki_grit, D_801517C0->ot, 12, rakuseki_packet);
    if (D_80062D98)
        return;
    t->vel.vy += 40;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    if (t->pos.vy > 0) {
        t->pos.vy = -t->pos.vy;
        t->vel.vy = -t->vel.vy;
    }
    if (++t->frame == 15)
        t->state = -1;
}

/* Six bits of grit thrown out from where a rock lands, rising at vy. */
void rakuseki_throw_grit(RakusekiRock *from, short vy)
{
    RakusekiRock *n;
    short i, r, a;

    for (i = 0; i < 6; i++) {
        n = (RakusekiRock *)&D_80162978[battle_task_start(rakuseki_grit_task)];
        n->pos.vx = from->pos.vx;
        n->pos.vy = from->pos.vy;
        n->pos.vz = from->pos.vz;
        r = rand() % 100 + 100;
        a = rand() % 4096;
        n->vel.vx = rcos(a) * r >> 12;
        n->vel.vz = rsin(a) * r >> 12;
        n->vel.vy = vy;
        n->kind = rand() % 16;
    }
}

/* A dust puff through its flipbook. */
void rakuseki_dust_task(void)
{
    RakusekiRock *t = (RakusekiRock *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x1800, 0);
    rakuseki_dust.frame = t->frame;
    rakuseki_packet = battle_draw_sprite_set(&rakuseki_dust, D_801517C0->ot, 12, rakuseki_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= rakuseki_dust_frames)
        t->state = -1;
}

/* A rock bouncing off the floor, 20 frames, fading out over the last 8, its shadow under it greyer the higher. */
void rakuseki_rock_task(void);

#ifdef NON_MATCHING
/* One instruction: the game loads the frame signed and copies it before the step ("++t->frame" in several forms). */
void rakuseki_rock_task(void)
{
    RakusekiRock *t = (RakusekiRock *)&D_80162978[D_8015169C];
    MATRIX m, unused; /* room the game's frame keeps */
    SVECTOR rot, v, unused2;
    MATRIX *s;
    short fade;
    int grey;

    fade = t->frame < 12 ? 8 : 20 - t->frame;
    rot.vx = rot.vy = 0;
    rot.vz = t->angle;
    RotMatrixYXZ(&rot, &m);
    ScaleMatrix(&m, &rakuseki_rock_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    rakuseki_rock_draw.flags = fade == 8 ? 0 : 8;
    rakuseki_rock_draw.shade = fade << 4;
    rakuseki_rock_draw.model = rakuseki_rock_models[t->kind];
    rakuseki_packet = (POLY_FT4 *)battle_draw_part(&rakuseki_rock_draw, D_801517C0->ot, 12, (unsigned int *)rakuseki_packet);
    grey = 0x80 - (-t->pos.vy >> 4);
    if (grey > 0) {
        rot.vx = 0x400;
        rot.vy = rot.vz = 0;
        v.vx = t->pos.vx;
        v.vz = t->pos.vz;
        v.vy = 0;
        s = rakuseki_place(&v, &rot, 0x2000);
        if (s->t[2] > 0) {
            /* the game hands the mode the OT entry's link, not the entry's address */
            battle_add_draw_mode((void *)D_801517C0->ot[s->t[2] >> 4], 0x20);
            rakuseki_shadow.r = rakuseki_shadow.g = rakuseki_shadow.b = grey * fade >> 3;
            rakuseki_packet = battle_draw_sprite_set(&rakuseki_shadow, D_801517C0->ot, 12, rakuseki_packet);
        }
    }
    if (D_80062D98)
        return;
    t->vel.vy += 80;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    if (t->pos.vy > -100) {
        t->pos.vy = -100;
        t->vel.vy = -t->vel.vy;
    }
    t->angle += t->spin;
    if (++t->frame == 20)
        t->state = -1;
}
#else
INCLUDE_ASM("asm/magic/rakuseki/nonmatchings/rakuseki", rakuseki_rock_task);
#endif

/* Half the boulder flying apart, 10 frames; then it breaks into two rocks and throws up grit. */
void rakuseki_half_task(void)
{
    RakusekiRock *t = (RakusekiRock *)&D_80162978[D_8015169C];
    RakusekiRock *n;
    MATRIX m, unused; /* room the game's frame keeps */
    SVECTOR rot;
    short i;

    rot.vx = rot.vy = 0;
    rot.vz = t->angle;
    RotMatrixYXZ(&rot, &m);
    ScaleMatrix(&m, &rakuseki_half_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    rakuseki_half_draw.model = rakuseki_half_models[t->kind];
    rakuseki_packet = (POLY_FT4 *)battle_draw_part(&rakuseki_half_draw, D_801517C0->ot, 12, (unsigned int *)rakuseki_packet);
    if (D_80062D98)
        return;
    t->vel.vy += 10;
    t->pos.vx += t->vel.vx;
    t->pos.vz += t->vel.vz;
    t->angle += t->spin;
    t->pos.vy += t->vel.vy;
    if (++t->frame != 10)
        return;
    t->state = -1;
    for (i = 0; i < 2; i++) {
        n = (RakusekiRock *)&D_80162978[battle_task_start(rakuseki_rock_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        n->vel.vx = t->vel.vx + (i ? -40 : 40);
        n->vel.vy = t->vel.vy;
        n->vel.vz = rand() % 200 - 100;
        n->angle = t->angle;
        n->spin = i ? -100 : 100;
        n->kind = i + t->kind * 2;
    }
    rakuseki_throw_grit(t, t->vel.vy);
}

/* The boulder falling, 5 frames; then it splits in two and throws up grit. */
void rakuseki_boulder_task(void)
{
    RakusekiRock *t = (RakusekiRock *)&D_80162978[D_8015169C];
    RakusekiRock *n;
    MATRIX m, unused; /* room the game's frame keeps */
    SVECTOR rot;
    short i;

    rot.vx = rot.vy = rot.vz = 0;
    RotMatrixYXZ(&rot, &m);
    ScaleMatrix(&m, &rakuseki_boulder_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    rakuseki_packet = (POLY_FT4 *)battle_draw_part(&rakuseki_boulder_draw, D_801517C0->ot, 12, (unsigned int *)rakuseki_packet);
    if (D_80062D98)
        return;
    t->vel.vy += 30;
    t->pos.vy += t->vel.vy;
    if (++t->frame != 5)
        return;
    t->state = -1;
    for (i = 0; i < 2; i++) {
        n = (RakusekiRock *)&D_80162978[battle_task_start(rakuseki_half_task)];
        n->pos.vx = t->pos.vx;
        n->pos.vy = t->pos.vy;
        n->pos.vz = t->pos.vz;
        n->vel.vx = i ? -50 : 50;
        n->vel.vy = -140;
        n->vel.vz = rand() % 200 - 100;
        n->angle = 0;
        n->spin = i ? -100 : 100;
        n->kind = i;
    }
    rakuseki_throw_grit(t, -140);
}

/* Shakes the camera up and down, dying away over 6 frames. */
void rakuseki_shake_task(void)
{
    RakusekiRock *t = (RakusekiRock *)&D_80162978[D_8015169C];
    short *y;
    short r;
    int s, d;

    if (D_80062D98)
        return;
    d = 6 - t->frame;
    r = t->frame % 2;
    s = (1 - r * 2) * 5;
    y = &D_801031EA;
    *y += d * s;
    if (++t->frame == 6)
        t->state = -1;
}

/* A target's task: the boulder at once, dust round the target at frame 4, the shake at 5 and 20, the hit at 5. */
void rakuseki_target_task(void)
{
    RakusekiTarget *t = (RakusekiTarget *)&D_80162978[D_8015169C];
    RakusekiRock *n;
    MATRIX unused[2]; /* the game's frame has room for locals it never uses */
    short i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        n = (RakusekiRock *)&D_80162978[battle_task_start(rakuseki_boulder_task)];
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &n->pos);
        n->pos.vy = -2000;
        n->vel.vy = 100;
    }
    if (t->frame == 4) {
        for (i = 0; i < 5; i++) {
            n = (RakusekiRock *)&D_80162978[battle_task_start(rakuseki_dust_task)];
            battle_bone_position(t->target, D_801518E4[t->target].bone[0], &n->pos);
            n->pos.vx += rand() % 800 - 400;
            n->pos.vy += rand() % 400 - 800;
            n->pos.vz += rand() % 800 - 400;
        }
    }
    if (t->frame == 5 || t->frame == 20)
        battle_task_start(rakuseki_shake_task);
    if (t->frame == 5)
        battle_queue_target_hit(t->target);
    if (++t->frame == 50)
        t->state = -1;
}

void rakuseki_target(int target, int attacker)
{
    RakusekiTarget *t = (RakusekiTarget *)&D_80162978[battle_task_start(rakuseki_target_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[5], &t->from);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    t->target = target;
}

void rakuseki_begin(int targets, int attacker)
{
    battle_task_start(rakuseki_flip_task);
    battle_queue_tim(rakuseki_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, rakuseki_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0xD6, attacker, 0x40);
}
