/* MAGIC/NETSU.BIN: 0x801B0000-0x801B0DCC, then its texture, models, flipbooks and draw records to 0x801D621C, and past
 * the file its packet buffers. One blast at the field's middle, 1200 above the ground, 50 frames: a growing ball
 * flickering through ten shapes with its glow, the camera shaking, fading from frame 15; a ring turning and growing
 * with a glow on the ground below it, throwing off rising sparks, debris and puffs for 20 frames; the screen flashing
 * from 12; every target hit at 35. GCC 2.6.3, ASPSX 2.21, -G0. */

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
    SVECTOR vel; /* the main task's: the targets' middle */
    short spin;  /* a piece of debris' turn about z */
    short kind;  /* a spark's flipbook frame; a piece of debris' model */
} NetsuTask;

void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void *battle_flash_view(unsigned char a, unsigned char b, unsigned char c);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
void battle_ease_start(int to, int n);
int rand(void);
int rsin(int a);
int rcos(int a);
void RotMatrix(SVECTOR *r, MATRIX *m);

extern BattleVec D_801031E8; /* the camera's target */

extern unsigned char netsu_texture[]; /* the texture */
extern unsigned char netsu_ball_glow_model[]; /* the ball's glow layer */
extern int netsu_puff_frames; /* the puff's frames */
extern short netsu_flash_level; /* the flash's level */
extern BattleDraw netsu_ball_draw; /* the ball */
extern unsigned char *netsu_ball_shapes[10]; /* the ball's shapes */
extern BattleSpriteSet netsu_ball_glow; /* the ball's glow */
extern short netsu_ball_fade; /* the ball's fade */
extern BattleSpriteSet netsu_puff; /* a puff */
extern VECTOR netsu_debris_scale; /* the debris' scale */
extern BattleDraw netsu_debris_draw; /* a piece of debris */
extern unsigned char *netsu_debris_models[4]; /* the debris' models */
extern BattleSpriteSet netsu_spark; /* a spark */
extern BattleDraw netsu_ring_draw; /* the ring */
extern BattleSpriteSet netsu_ground_glow; /* the glow on the ground */
extern VECTOR netsu_ball_scale; /* the ball's scale */
extern unsigned char netsu_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *netsu_packet; /* the next free packet */
extern short netsu_targets; /* the targets */

void netsu_begin(int targets, int attacker);

void netsu_start(int targets, int attacker)
{
    netsu_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void netsu_flip_task(void)
{
    NetsuTask *t = (NetsuTask *)&D_80162978[D_8015169C];

    netsu_packet = netsu_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* The screen's flash: up for 16 frames, down from 17, 32 frames. */
void netsu_flash_task(void)
{
    NetsuTask *t = (NetsuTask *)&D_80162978[D_8015169C];

    D_80163C74 = VIEW(battle_flash_view, void *(*)(int, int, int))(netsu_flash_level, 0, 0);
    if (D_80062D98)
        return;
    if (t->frame < 16)
        netsu_flash_level += 15;
    if (t->frame >= 17)
        netsu_flash_level -= 15;
    if (++t->frame == 32)
        t->state = -1;
}

/* The ball: its glow layer fading in, one of ten shapes, a glow; growing 30 frames, fading from 15. */
void netsu_ball_task(void)
{
    NetsuTask *t = (NetsuTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    SVECTOR r;

    r.vy = r.vx = r.vz = 0;
    RotMatrix(&r, &m);
    netsu_ball_scale.vx = netsu_ball_scale.vy = netsu_ball_scale.vz = t->frame << 10;
    ScaleMatrix(&m, &netsu_ball_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    netsu_ball_draw.model = netsu_ball_glow_model;
    netsu_ball_draw.flags = 0xA8;
    netsu_ball_draw.shade = 0x1000 - netsu_ball_fade * 128;
    netsu_packet = battle_draw_part(&netsu_ball_draw, D_801517C0->ot, 12, netsu_packet);
    netsu_ball_draw.model = netsu_ball_shapes[(short)(t->frame % 10)];
    netsu_ball_draw.flags = 0x28;
    netsu_ball_draw.shade = netsu_ball_fade * 8;
    netsu_packet = battle_draw_part(&netsu_ball_draw, D_801517C0->ot, 12, netsu_packet);
    battle_place_scaled(&t->pos, 0x2000, 0);
    netsu_ball_glow.r = netsu_ball_glow.g = netsu_ball_glow.b = netsu_ball_fade * 8;
    netsu_packet = battle_draw_sprite_set(&netsu_ball_glow, D_801517C0->ot, 12, netsu_packet);
    if (D_80062D98)
        return;
    D_801031E8.y -= (short)(t->frame % 2) * 64 - 32;
    if (t->frame >= 15)
        netsu_ball_fade--;
    if (++t->frame == 30)
        t->state = -1;
}

/* A puff, its flipbook at pos. */
void netsu_puff_task(void)
{
    NetsuTask *t = (NetsuTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2000, 0);
    netsu_puff.frame = t->frame;
    netsu_packet = battle_draw_sprite_set(&netsu_puff, D_801517C0->ot, 12, netsu_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= netsu_puff_frames)
        t->state = -1;
}

/* A piece of debris rising and turning, fading, 15 frames. */
void netsu_debris_task(void)
{
    NetsuTask *t = (NetsuTask *)&D_80162978[D_8015169C];
    MATRIX m, w;
    SVECTOR r;

    r.vx = r.vy = 0;
    r.vz = t->spin;
    RotMatrix(&r, &m);
    ScaleMatrix(&m, &netsu_debris_scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    netsu_debris_draw.shade = 0x80 - t->frame * 8;
    netsu_debris_draw.model = netsu_debris_models[t->kind];
    netsu_packet = battle_draw_part(&netsu_debris_draw, D_801517C0->ot, 12, netsu_packet);
    if (D_80062D98)
        return;
    t->pos.vy -= 100;
    t->spin += 0x100;
    if (++t->frame == 15)
        t->state = -1;
}

/* A spark rising fast, darkening, 15 frames. */
void netsu_spark_task(void)
{
    NetsuTask *t = (NetsuTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2000, 0);
    netsu_spark.frame = t->kind;
    netsu_spark.r = netsu_spark.g = netsu_spark.b = -0x80 - t->frame * 8;
    netsu_packet = battle_draw_sprite_set(&netsu_spark, D_801517C0->ot, 12, netsu_packet);
    if (D_80062D98)
        return;
    t->pos.vy -= 300;
    if (++t->frame == 15)
        t->state = -1;
}

/* The ring turning and growing, a glow on the ground under it; each frame 2 sparks, a piece of debris and 4 puffs
 * round it, farther out each frame; 20 frames. */
void netsu_ring_task(void)
{
    NetsuTask *t = (NetsuTask *)&D_80162978[D_8015169C];
    NetsuTask *n;
    VECTOR scale;
    SVECTOR r;
    MATRIX w, m;
    short i, a, d;

    r.vx = 0;
    r.vy = t->frame << 6;
    r.vz = 0;
    RotMatrixYXZ(&r, &m);
    scale.vx = scale.vy = scale.vz = t->frame * 2000;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    netsu_ring_draw.shade = 0x80 - t->frame * 6;
    netsu_packet = battle_draw_part(&netsu_ring_draw, D_801517C0->ot, 12, netsu_packet);
    r.vy = 0;
    r.vz = 0;
    r.vx = 0x400;
    RotMatrix(&r, &m);
    scale.vx = scale.vy = scale.vz = t->frame * 800;
    ScaleMatrix(&m, &scale);
    m.t[0] = t->pos.vx;
    m.t[1] = 0;
    m.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &w);
    SetRotMatrix(&w);
    SetTransMatrix(&w);
    netsu_ground_glow.r = netsu_ground_glow.g = netsu_ground_glow.b = -0x80 - t->frame * 6;
    netsu_packet = battle_draw_sprite_set(&netsu_ground_glow, D_801517C0->ot, 12, netsu_packet);
    if (D_80062D98)
        return;
    d = t->frame * 240;
    for (i = 0; i < 2; i++) {
        n = (NetsuTask *)&D_80162978[battle_task_start(netsu_spark_task)];
        a = rand() % 4096;
        n->pos.vx = rcos(a) * d >> 12;
        n->pos.vz = rsin(a) * d >> 12;
        n->pos.vy = 0;
        n->kind = rand() % 16;
    }
    n = (NetsuTask *)&D_80162978[battle_task_start(netsu_debris_task)];
    a = rand() % 4096;
    n->pos.vx = rcos(a) * d >> 12;
    n->pos.vz = rsin(a) * d >> 12;
    n->pos.vy = 0;
    n->kind = rand() % 4;
    n->spin = rand() % 4096;
    for (i = 0; i < 4; i++) {
        n = (NetsuTask *)&D_80162978[battle_task_start(netsu_puff_task)];
        a = rand() % 4096;
        n->pos.vx = rcos(a) * d >> 12;
        n->pos.vz = rsin(a) * d >> 12;
        n->pos.vy = 0;
    }
    if (++t->frame == 20)
        t->state = -1;
}

/* The run, 50 frames: the ball and the ring 1200 above the field's middle at once; the flash at 12; the camera eased
 * back at 28; every target hit at 35. */
void netsu_main_task(void)
{
    BattleTask *tasks = D_80162978;
    NetsuTask *t = (NetsuTask *)&tasks[D_8015169C];
    NetsuTask *n;
    MATRIX pad0; /* pad0, pad1 unused: the game's frame has room for them */
    VECTOR pad1;
    short i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        n = (NetsuTask *)&tasks[battle_task_start(netsu_ball_task)];
        n->pos.vx = 0;
        n->pos.vy = -1200;
        n->pos.vz = 0;
        n = (NetsuTask *)&tasks[battle_task_start(netsu_ring_task)];
        n->pos.vx = 0;
        n->pos.vy = -1200;
        n->pos.vz = 0;
    }
    if (t->frame == 12)
        battle_task_start(netsu_flash_task);
    if (t->frame == 28)
        battle_ease_start(0, 16);
    if (t->frame == 35) {
        for (i = 0; i < 10; i++) {
            if (netsu_targets >> i & 1)
                battle_queue_target_hit(i);
        }
    }
    if (++t->frame == 50)
        t->state = -1;
}

void netsu_begin(int targets, int attacker)
{
    NetsuTask *t;

    battle_task_start(netsu_flip_task);
    battle_queue_tim(netsu_texture, 0, 0, 0);
    netsu_targets = targets;
    t = (NetsuTask *)&D_80162978[battle_task_start(netsu_main_task)];
    battle_bone_position(attacker, D_801518E4[attacker].bone[9], &t->pos);
    battle_targets_middle(targets, &t->vel);
}
