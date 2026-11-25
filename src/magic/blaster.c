/* MAGIC/BLASTER.BIN: 0x801B0000-0x801B1A58, then its texture, models and sprites to 0x801E9A10 (two 32 KB packet
 * buffers at the end). A beam from the attacker's bone 9 to each target: rings gather at the mouth, the beam and its
 * shell shoot along the line from frame 30 with a white flash, a glow bursts at the target with the screen tinted, sparks
 * rise round it, a flash, the hit and a spray of sparks; sounds 0x78 and 0xFA. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* battle_scene.c's: a flipbook of sprites, battle_draw_sprite_set draws its frame. Here the colour is also set a
 * byte at a time. */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    union {
        unsigned int word;
        struct {
            unsigned char r, g, b, code;
        } c;
    } rgbc;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

/* A flipbook's head, as battle_draw_sprite_set reads it. */
typedef struct {
    unsigned char pad0[4];
    int frames;
} BattleFlipbook;

int rsin(int a);
int rcos(int a);
int SquareRoot0(int a);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
SVECTOR *RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
void *battle_flash_view(unsigned char a, unsigned char b, unsigned char c);
void battle_ease_start(int to, int n);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
/* The battle's far colour (battle_scene.c reaches it as three bytes). */
extern struct {
    unsigned char r, g, b;
} D_800F5B70;

/* Every task here: the beam's (pos the attacker's bone, to the target's) and the pieces it starts at either end;
 * a spark drifts by vel while kind is 0. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR to; /* a spark's vel */
    short pad14;
    short kind;
    short length; /* the beam's; the mouth's rings' scale */
    short pad1A;
    short target;
} BlasterTask;

extern unsigned char blaster_texture[]; /* the texture */
extern unsigned char D_801D1B38[], D_801D1CFC[], D_801D2070[], D_801D2814[], D_801D2FB8[], D_801D3F5C[],
    D_801D4F00[], D_801D52A8[], D_801D90E0[]; /* models */
extern BattleSpriteSet blaster_spark_sprites; /* the sparks */
extern BattleFlipbook *blaster_spark_books[2]; /* a rising spark, a falling one */
extern SVECTOR D_801D98B8;
extern BattleDraw blaster_gather_ring_draw; /* a ring gathering at the mouth */
extern short blaster_mouth_glow; /* the mouth's glow */
extern BattleDraw blaster_mouth_draw; /* the mouth's two shells */
extern BattleSpriteSet blaster_mouth_sprites; /* the mouth's glow */
extern BattleDraw blaster_hit_flash_draw; /* the flash at the target */
extern SVECTOR D_801D9900;
extern BattleDraw blaster_wake_draw; /* the beam's wake */
extern short blaster_beam_fade; /* the beam's fade */
extern BattleDraw blaster_beam_draw; /* the beam */
extern SVECTOR D_801D992C;
extern short blaster_head_fade; /* the beam's head's fade */
extern VECTOR blaster_head_scale; /* the beam's head's scale, 3 */
extern BattleDraw blaster_head_draw; /* the beam's head */
extern BattleSpriteSet blaster_head_sprites; /* the beam's head's glow */
extern SVECTOR D_801D9964;
extern BattleDraw blaster_glow_draw; /* the glow at the target */
extern unsigned char *blaster_glow_models[8]; /* its frames' models */
extern BattleSpriteSet blaster_glow_sprites;
extern SVECTOR D_801D99A8;
extern BattleDraw blaster_shell_draw; /* the shell along the beam */
extern VECTOR D_801D99C0;
extern VECTOR D_801D99D0;
extern SVECTOR blaster_head; /* the beam's head */
extern short blaster_spark_angle; /* the sparks' angle */
extern MATRIX blaster_beam_matrix; /* along the beam, from the attacker */
extern unsigned char blaster_packets[2][0x8000]; /* the packets of this frame and the last */
extern void *blaster_packet; /* the next free packet */

void blaster_begin(int targets, int attacker);

void blaster_start(int targets, int attacker)
{
    blaster_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void blaster_flip_task(void)
{
    BlasterTask *t = (BlasterTask *)&D_80162978[D_8015169C];

    blaster_packet = blaster_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void blaster_spark_task(void)
{
    BlasterTask *t = (BlasterTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, !t->kind ? 0x4000 : 0x5000, 0);
    blaster_spark_sprites.frame = t->frame;
    blaster_spark_sprites.data = (unsigned char *)blaster_spark_books[t->kind];
    blaster_packet = battle_draw_sprite_set(&blaster_spark_sprites, D_801517C0->ot, 12, blaster_packet);
    if (D_80062D98)
        return;
    if (!t->kind) {
        t->pos.vx += t->to.vx;
        t->pos.vz += t->to.vz;
        t->pos.vy -= 100;
    }
    if (++t->frame >= blaster_spark_books[t->kind]->frames)
        t->state = -1;
}

void blaster_gather_ring_task(void)
{
    BlasterTask *t = (BlasterTask *)&D_80162978[D_8015169C];
    MATRIX m2, m;

    RotMatrixYXZ(&D_801D98B8, &m);
    D_801D99C0.vx = D_801D99C0.vy = D_801D99C0.vz = 0x4000 - t->frame * 800;
    ScaleMatrix(&m, &D_801D99C0);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m2);
    SetRotMatrix(&m2);
    SetTransMatrix(&m2);
    blaster_gather_ring_draw.shade = t->frame * 6;
    blaster_packet = battle_draw_part(&blaster_gather_ring_draw, D_801517C0->ot, 12, blaster_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 20)
        t->state = -1;
}

void blaster_mouth_task(void)
{
    BlasterTask *t = (BlasterTask *)&D_80162978[D_8015169C];
    MATRIX m2, m;
    SVECTOR rot;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &m);
    D_801D99D0.vx = D_801D99D0.vy = D_801D99D0.vz = t->length;
    ScaleMatrix(&m, &D_801D99D0);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m2);
    SetRotMatrix(&m2);
    SetTransMatrix(&m2);
    blaster_mouth_draw.shade = 0x1000 - blaster_mouth_glow * 512;
    blaster_mouth_draw.model = D_801D2070;
    SetFarColor(0, 0, 0);
    blaster_packet = battle_draw_part(&blaster_mouth_draw, D_801517C0->ot, 12, blaster_packet);
    rot.vx = t->frame << 8;
    rot.vy = t->frame << 9;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &m);
    D_801D99D0.vx = D_801D99D0.vy = D_801D99D0.vz = t->length;
    ScaleMatrix(&m, &D_801D99D0);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m2);
    SetRotMatrix(&m2);
    SetTransMatrix(&m2);
    blaster_mouth_draw.model = D_801D2814;
    blaster_packet = battle_draw_part(&blaster_mouth_draw, D_801517C0->ot, 12, blaster_packet);
    battle_place_scaled(&t->pos, 0x2000, 0);
    blaster_mouth_sprites.rgbc.c.r = blaster_mouth_sprites.rgbc.c.g = blaster_mouth_sprites.rgbc.c.b = blaster_mouth_glow * 16;
    blaster_mouth_sprites.frame = t->frame % 2;
    blaster_packet = battle_draw_sprite_set(&blaster_mouth_sprites, D_801517C0->ot, 12, blaster_packet);
    if (D_80062D98)
        return;
    if (t->frame < 9)
        blaster_mouth_glow++;
    if (t->frame >= 23) {
        blaster_mouth_glow--;
        t->length -= 1300;
    } else {
        t->length += 500;
    }
    if (++t->frame == 30)
        t->state = -1;
}

void blaster_hit_flash_task(void)
{
    BlasterTask *t = (BlasterTask *)&D_80162978[D_8015169C];

    if (D_80062D98)
        return;
    if (t->frame == 2) {
        battle_place_scaled(&t->pos, 0x2000, 0);
        SetFarColor(0, 0, 0);
        blaster_hit_flash_draw.model = D_801D90E0;
        blaster_packet = battle_draw_part(&blaster_hit_flash_draw, D_801517C0->ot, 12, blaster_packet);
        blaster_hit_flash_draw.model = D_801D90E0;
        blaster_packet = battle_draw_part(&blaster_hit_flash_draw, D_801517C0->ot, 12, blaster_packet);
    }
    if (t->frame == 3) {
        D_80163C74 = battle_flash_view(0x80, 0x80, 0x80);
        t->state = -1;
    }
    t->frame++;
}

void blaster_wake_task(void)
{
    BlasterTask *t = (BlasterTask *)&D_80162978[D_8015169C];
    MATRIX m, m2;
    VECTOR scale;

    if (t->frame >= 2) {
        RotMatrixYXZ(&D_801D9900, &m);
        MulMatrix0(&blaster_beam_matrix, &m, &m);
        scale.vx = scale.vy = scale.vz = 0x2000 - t->frame * 800;
        ScaleMatrix(&m, &scale);
        m.t[0] = t->pos.vx;
        m.t[1] = t->pos.vy;
        m.t[2] = t->pos.vz;
        CompMatrix(&D_800FA63C.m, &m, &m2);
        SetRotMatrix(&m2);
        SetTransMatrix(&m2);
        SetFarColor(0, 0, 0);
        blaster_wake_draw.shade = t->frame * 400;
        blaster_packet = battle_draw_part(&blaster_wake_draw, D_801517C0->ot, 12, blaster_packet);
    }
    if (D_80062D98)
        return;
    if (++t->frame == 10)
        t->state = -1;
}

void blaster_beam_task(void);

/* Registers only: the game keeps the clamped frame in s1 and the task in fp, this C the other way round (a dozen
 * forms of the clamp and the locals tried). */
#ifdef NON_MATCHING
void blaster_beam_task(void)
{
    BlasterTask *t = (BlasterTask *)&D_80162978[D_8015169C];
    MATRIX m, m2;
    VECTOR scale;
    int f = t->frame;

    if (f > 6)
        f = 6;
    RotMatrixYXZ(&D_801D992C, &m);
    MulMatrix0(&blaster_beam_matrix, &m, &m);
    scale.vx = scale.vz = 0x4000 - (f << 10);
    scale.vy = t->length * f / 6;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m2);
    SetRotMatrix(&m2);
    SetTransMatrix(&m2);
    SetFarColor(0, 0, 0);
    blaster_beam_draw.shade = 0x1000 - blaster_beam_fade * 128;
    blaster_packet = battle_draw_part(&blaster_beam_draw, D_801517C0->ot, 12, blaster_packet);
    RotMatrixYXZ(&D_801D992C, &m);
    MulMatrix0(&blaster_beam_matrix, &m, &m);
    scale.vx = scale.vz = 0x2000 - (f << 9);
    scale.vy = t->length * f / 6;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m2);
    SetRotMatrix(&m2);
    SetTransMatrix(&m2);
    blaster_packet = battle_draw_part(&blaster_beam_draw, D_801517C0->ot, 12, blaster_packet);
    if (D_80062D98)
        return;
    if (t->frame >= 7)
        blaster_beam_fade -= 2;
    if (++t->frame == 10)
        t->state = -1;
}
#else
INCLUDE_ASM("asm/magic/blaster/nonmatchings/blaster", blaster_beam_task);
#endif

void blaster_head_task(void)
{
    BlasterTask *t = (BlasterTask *)&D_80162978[D_8015169C];
    BlasterTask *w;
    MATRIX m, m2;
    long flag;
    int f = t->frame;

    if (f > 6)
        f = 6;
    blaster_head.vx = 0;
    blaster_head.vy = 0;
    blaster_head.vz = t->length * f / 6;
    blaster_beam_matrix.t[0] = t->pos.vx;
    blaster_beam_matrix.t[1] = t->pos.vy;
    blaster_beam_matrix.t[2] = t->pos.vz;
    SetRotMatrix(&blaster_beam_matrix);
    SetTransMatrix(&blaster_beam_matrix);
    RotTransSV(&blaster_head, &blaster_head, &flag);
    RotMatrixYXZ(&D_801D9964, &m);
    MulMatrix0(&blaster_beam_matrix, &m, &m);
    ScaleMatrix(&m, &blaster_head_scale);
    m.t[0] = blaster_head.vx;
    m.t[1] = blaster_head.vy;
    m.t[2] = blaster_head.vz;
    CompMatrix(&D_800FA63C.m, &m, &m2);
    SetRotMatrix(&m2);
    SetTransMatrix(&m2);
    blaster_head_draw.shade = 0x1000 - blaster_head_fade * 512;
    SetFarColor(0, 0, 0);
    blaster_head_draw.model = D_801D2FB8;
    blaster_packet = battle_draw_part(&blaster_head_draw, D_801517C0->ot, 12, blaster_packet);
    blaster_head_draw.model = D_801D3F5C;
    blaster_packet = battle_draw_part(&blaster_head_draw, D_801517C0->ot, 12, blaster_packet);
    blaster_head_draw.model = D_801D4F00;
    blaster_packet = battle_draw_part(&blaster_head_draw, D_801517C0->ot, 12, blaster_packet);
    battle_place_scaled(&blaster_head, 0x3000, 0);
    blaster_head_sprites.rgbc.c.r = blaster_head_sprites.rgbc.c.g = blaster_head_sprites.rgbc.c.b = blaster_head_fade * 20;
    blaster_head_sprites.frame = t->frame % 2;
    blaster_packet = battle_draw_sprite_set(&blaster_head_sprites, D_801517C0->ot, 12, blaster_packet);
    if (D_80062D98)
        return;
    if (t->frame < 5) {
        w = (BlasterTask *)&D_80162978[battle_task_start(blaster_wake_task)];
        w->pos.vx = blaster_head.vx;
        w->pos.vy = blaster_head.vy;
        w->pos.vz = blaster_head.vz;
    }
    if (t->frame >= 7)
        blaster_head_fade -= 2;
    if (++t->frame == 10)
        t->state = -1;
}

void blaster_glow_task(void)
{
    BlasterTask *t = (BlasterTask *)&D_80162978[D_8015169C];
    MATRIX m, m2;
    SVECTOR rot;
    VECTOR scale;
    short i;

    rot.vx = rot.vy = rot.vz = 0;
    RotMatrixYXZ(&rot, &m);
    scale.vx = scale.vy = scale.vz = rsin(t->frame * 51) * 0x3000 >> 12;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m2);
    SetRotMatrix(&m2);
    SetTransMatrix(&m2);
    SetFarColor(0, 0, 0);
    blaster_glow_draw.model = D_801D52A8;
    blaster_packet = battle_draw_part(&blaster_glow_draw, D_801517C0->ot, 12, blaster_packet);
    i = t->frame % 8;
    blaster_glow_draw.model = blaster_glow_models[i];
    blaster_packet = battle_draw_part(&blaster_glow_draw, D_801517C0->ot, 12, blaster_packet);
    battle_place_scaled(&t->pos, 0x3000, 0);
    blaster_glow_sprites.frame = t->frame % 2;
    blaster_packet = battle_draw_sprite_set(&blaster_glow_sprites, D_801517C0->ot, 12, blaster_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 40)
        t->state = -1;
}

void blaster_shell_task(void)
{
    BlasterTask *t = (BlasterTask *)&D_80162978[D_8015169C];
    MATRIX m, m2;
    VECTOR scale;

    RotMatrixYXZ(&D_801D99A8, &m);
    MulMatrix0(&blaster_beam_matrix, &m, &m);
    scale.vx = scale.vy = scale.vz = t->frame * 1500;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m2);
    SetRotMatrix(&m2);
    SetTransMatrix(&m2);
    SetFarColor(0, 0, 0);
    blaster_shell_draw.shade = t->frame * 256;
    blaster_packet = battle_draw_part(&blaster_shell_draw, D_801517C0->ot, 12, blaster_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 20)
        t->state = -1;
}

void blaster_beam_main_task(void)
{
    BlasterTask *t = (BlasterTask *)&D_80162978[D_8015169C];
    BlasterTask *s;
    SVECTOR dir, off, spare;
    short i;
    int len;

    if (D_80062D98)
        return;
    if ((unsigned short)t->frame < 11 && !(t->frame & 3)) {
        s = (BlasterTask *)&D_80162978[battle_task_start(blaster_gather_ring_task)];
        s->pos.vx = t->pos.vx;
        s->pos.vy = t->pos.vy;
        s->pos.vz = t->pos.vz;
    }
    if (t->frame == 0) {
        s = (BlasterTask *)&D_80162978[battle_task_start(blaster_mouth_task)];
        s->pos.vx = t->pos.vx;
        s->pos.vy = t->pos.vy;
        s->pos.vz = t->pos.vz;
        s->length = 0;
    }
    if (t->frame == 30) {
        s = (BlasterTask *)&D_80162978[battle_task_start(blaster_beam_task)];
        s->pos.vx = t->pos.vx;
        s->pos.vy = t->pos.vy;
        s->pos.vz = t->pos.vz;
        dir.vx = t->to.vx - s->pos.vx;
        dir.vy = t->to.vy - s->pos.vy;
        dir.vz = t->to.vz - s->pos.vz;
        len = SquareRoot0(dir.vx * dir.vx + dir.vy * dir.vy + dir.vz * dir.vz);
        s->length = (short)len * 4608 / 3000;
        s->pad1A = 0;
        s = (BlasterTask *)&D_80162978[battle_task_start(blaster_head_task)];
        s->pos.vx = t->pos.vx;
        s->pos.vy = t->pos.vy;
        s->pos.vz = t->pos.vz;
        s->length = len;
        s->pad1A = 0;
        s = (BlasterTask *)&D_80162978[battle_task_start(blaster_shell_task)];
        s->pos.vx = t->pos.vx;
        s->pos.vy = t->pos.vy;
        s->pos.vz = t->pos.vz;
        D_80163C74 = battle_flash_view(0x80, 0x80, 0x80);
    }
    if (t->frame == 0x24) {
        s = (BlasterTask *)&D_80162978[battle_task_start(blaster_glow_task)];
        s->pos.vx = t->to.vx;
        s->pos.vy = t->to.vy;
        s->pos.vz = t->to.vz;
        D_800F5B70.g = 0;
        D_800F5B70.b = 0;
        D_800F5B70.r = 0x20;
        battle_ease_start(0x1000, 10);
    }
    if (t->frame >= 0x33 && t->frame < 0x42) {
        for (i = 0; i < 2; i++) {
            s = (BlasterTask *)&D_80162978[battle_task_start(blaster_spark_task)];
            blaster_spark_angle = t->frame << 9;
            off.vx = (unsigned)(rsin(blaster_spark_angle) * 25) >> 7;
            off.vz = (unsigned)(rcos(blaster_spark_angle) * 25) >> 7;
            s->pos.vx = t->to.vx + off.vx;
            s->pos.vy = t->to.vy + rand() % 800;
            s->pos.vz = t->to.vz + off.vz;
            s->to.vx = off.vx >> 2;
            s->to.vz = off.vz >> 2;
            s->kind = 0;
        }
    }
    if (t->frame == 0x43) {
        s = (BlasterTask *)&D_80162978[battle_task_start(blaster_hit_flash_task)];
        s->pos.vx = t->to.vx;
        s->pos.vy = t->to.vy;
        s->pos.vz = t->to.vz;
    }
    if (t->frame == 0x48) {
        battle_queue_target_hit(t->target);
        for (i = 0; i < 4; i++) {
            s = (BlasterTask *)&D_80162978[battle_task_start(blaster_spark_task)];
            s->pos.vx = t->to.vx;
            s->pos.vy = t->to.vy;
            s->pos.vz = t->to.vz;
            s->pos.vx += rand() % 1200 - 600;
            s->pos.vy += rand() % 1200 - 600;
            s->pos.vz += rand() % 1200 - 600;
            s->kind = 1;
        }
        battle_play_effect_at_actor(0xFA, t->target, 0x40);
    }
    if (++t->frame == 0x50) {
        battle_ease_start(0, 10);
        t->state = -1;
    }
}

void blaster_target(int target, int attacker)
{
    BlasterTask *t = (BlasterTask *)&D_80162978[battle_task_start(blaster_beam_main_task)];
    SVECTOR dir;

    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &t->pos);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    dir.vx = t->to.vx - t->pos.vx;
    dir.vy = t->to.vy - t->pos.vy;
    dir.vz = t->to.vz - t->pos.vz;
    battle_look_matrix(&dir, &blaster_beam_matrix);
    t->target = target;
}

void blaster_begin(int targets, int attacker)
{
    battle_task_start(blaster_flip_task);
    battle_queue_tim(blaster_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, blaster_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x78, attacker, 0x40);
}
