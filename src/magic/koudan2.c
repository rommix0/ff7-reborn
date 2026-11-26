/* MAGIC/KOUDAN2.BIN: a jump table, 0x801B0030-0x801B106C, then its texture, sprites and models. Every 3 frames a
 * trail of 12 glowing balls flies from the attacker to the target in 15 frames; from frame 19 sparks and stars burst
 * from the target and a ring spreads there at 25, the stage fading to black meanwhile. Sound 0x188 at the attacker,
 * 0x189 at the target, the hit at frame 20. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

typedef struct {
    unsigned char *data;
    unsigned int rgbc;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

extern struct {
    unsigned char r, g, b;
} D_800F5B70; /* the stage's fog colour */

int rsin(int a);
int rcos(int a);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
void RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);

void battle_queue_tim(void *tim, short page, short x, short y);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
void battle_ease_start(int to, int n);

/* A target's task: from the attacker's bone 8 to the target's bone 0, 50 frames. */
typedef struct {
    short state, frame;
    SVECTOR from, to;
    short pad14[4];
    short target;
} Koudan2Shot;

/* The other tasks: at pos, moving by vel a frame. */
typedef struct {
    short state, frame;
    SVECTOR pos, vel;
    short pad14[2];
    short size;
    short kind;
} Koudan2Part;

extern unsigned char koudan2_texture[]; /* the texture */
extern unsigned char koudan2_ball_sprites0[], koudan2_ball_sprites1[], koudan2_ball_sprites2[], koudan2_ball_sprites3[], koudan2_ball_sprites4[], koudan2_ball_sprites5[], koudan2_ball_sprites6[],
    koudan2_ball_sprites7[], koudan2_ball_sprites8[], koudan2_ball_sprites9[], koudan2_ball_sprites10[], koudan2_ball_sprites11[], koudan2_ball_sprites12[], koudan2_ball_sprites13[]; /* the balls */
extern BattleSpriteSet koudan2_star; /* the stars */
extern BattleSpriteSet koudan2_spark; /* the sparks */
extern unsigned char *koudan2_spark_kinds[3]; /* their kinds */
extern BattleSpriteSet koudan2_ball; /* the balls */
extern BattleDraw koudan2_ring_draw; /* the ring */
extern SVECTOR koudan2_ring_rot; /* its turn */
extern unsigned char koudan2_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *koudan2_packet; /* the next free packet */

void koudan2_begin(int targets, int attacker);

void koudan2_start(int targets, int attacker)
{
    koudan2_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void koudan2_flip_task(void)
{
    Koudan2Part *t = (Koudan2Part *)&D_80162978[D_8015169C];

    koudan2_packet = (POLY_FT4 *)koudan2_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A star, growing and pulsing, 16 frames. */
void koudan2_star_task(void)
{
    Koudan2Part *t = (Koudan2Part *)&D_80162978[D_8015169C];
    unsigned char grey;

    battle_place_scaled(&t->pos, t->size, 0);
    koudan2_star.frame = t->kind;
    grey = (unsigned)(rsin(t->frame << 7) * 5) >> 8;
    ((unsigned char *)&koudan2_star.rgbc)[0] = ((unsigned char *)&koudan2_star.rgbc)[1] =
        ((unsigned char *)&koudan2_star.rgbc)[2] = grey;
    koudan2_packet = battle_draw_sprite_set(&koudan2_star, D_801517C0->ot, 12, koudan2_packet);
    if (D_80062D98)
        return;
    t->size += 0x180;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    if (++t->frame == 16)
        t->state = -1;
}

/* A spark of one of three kinds: one run of its frames. */
void koudan2_spark_task(void)
{
    Koudan2Part *t = (Koudan2Part *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2000, 0);
    koudan2_spark.frame = t->frame;
    koudan2_spark.data = koudan2_spark_kinds[t->kind];
    koudan2_packet = battle_draw_sprite_set(&koudan2_spark, D_801517C0->ot, 12, koudan2_packet);
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    if (++t->frame >= ((int *)koudan2_spark_kinds[t->kind])[1])
        t->state = -1;
}

/* A trail of balls from pos back towards the attacker, the head pulsing, 15 frames. */
void koudan2_trail_task(void)
{
    Koudan2Part *t = (Koudan2Part *)&D_80162978[D_8015169C];
    SVECTOR p;
    short i;

    for (i = 0; i < 11; i++) {
        p.vx = t->pos.vx * (6 - i) / 6;
        p.vy = t->pos.vy * (6 - i) / 6;
        p.vz = t->pos.vz * (6 - i) / 6;
        switch (i) {
        case 0:
            koudan2_ball.data = koudan2_ball_sprites0;
            battle_place_scaled(&p, 0x1000, 0);
            koudan2_packet = battle_draw_sprite_set(&koudan2_ball, D_801517C0->ot, 12, koudan2_packet);
            break;
        case 1:
            koudan2_ball.data = koudan2_ball_sprites1;
            battle_place_scaled(&p, (short)((rsin(t->frame << 10) << 11 >> 12) + 0x2000), 0);
            koudan2_packet = battle_draw_sprite_set(&koudan2_ball, D_801517C0->ot, 12, koudan2_packet);
            koudan2_ball.data = koudan2_ball_sprites2;
            battle_place_scaled(&p, 0x1000, 0);
            koudan2_packet = battle_draw_sprite_set(&koudan2_ball, D_801517C0->ot, 12, koudan2_packet);
            koudan2_ball.data = koudan2_ball_sprites3;
            battle_place_scaled(&p, 0x1000, 0);
            koudan2_packet = battle_draw_sprite_set(&koudan2_ball, D_801517C0->ot, 12, koudan2_packet);
            break;
        case 2:
            koudan2_ball.data = koudan2_ball_sprites4;
            battle_place_scaled(&p, 0x1000, 0);
            koudan2_packet = battle_draw_sprite_set(&koudan2_ball, D_801517C0->ot, 12, koudan2_packet);
            break;
        case 3:
            koudan2_ball.data = koudan2_ball_sprites5;
            battle_place_scaled(&p, 0x1000, 0);
            koudan2_packet = battle_draw_sprite_set(&koudan2_ball, D_801517C0->ot, 12, koudan2_packet);
            break;
        case 4:
            koudan2_ball.data = koudan2_ball_sprites6;
            battle_place_scaled(&p, 0x1000, 0);
            koudan2_packet = battle_draw_sprite_set(&koudan2_ball, D_801517C0->ot, 12, koudan2_packet);
            break;
        case 5:
            koudan2_ball.data = koudan2_ball_sprites7;
            battle_place_scaled(&p, 0x1000, 0);
            koudan2_packet = battle_draw_sprite_set(&koudan2_ball, D_801517C0->ot, 12, koudan2_packet);
            break;
        case 6:
            koudan2_ball.data = koudan2_ball_sprites8;
            battle_place_scaled(&p, 0x1000, 0);
            koudan2_packet = battle_draw_sprite_set(&koudan2_ball, D_801517C0->ot, 12, koudan2_packet);
            break;
        case 7:
            koudan2_ball.data = koudan2_ball_sprites9;
            battle_place_scaled(&p, 0x1000, 0);
            koudan2_packet = battle_draw_sprite_set(&koudan2_ball, D_801517C0->ot, 12, koudan2_packet);
            break;
        case 8:
            koudan2_ball.data = koudan2_ball_sprites10;
            battle_place_scaled(&p, 0x1000, 0);
            koudan2_packet = battle_draw_sprite_set(&koudan2_ball, D_801517C0->ot, 12, koudan2_packet);
            break;
        case 9:
            koudan2_ball.data = koudan2_ball_sprites11;
            battle_place_scaled(&p, 0x1000, 0);
            koudan2_packet = battle_draw_sprite_set(&koudan2_ball, D_801517C0->ot, 12, koudan2_packet);
            break;
        case 10:
            koudan2_ball.data = koudan2_ball_sprites12;
            battle_place_scaled(&p, 0x1000, 0);
            koudan2_packet = battle_draw_sprite_set(&koudan2_ball, D_801517C0->ot, 12, koudan2_packet);
            break;
        case 11:
            koudan2_ball.data = koudan2_ball_sprites13;
            battle_place_scaled(&p, 0x1000, 0);
            koudan2_packet = battle_draw_sprite_set(&koudan2_ball, D_801517C0->ot, 12, koudan2_packet);
            break;
        }
    }
    if (D_80062D98)
        return;
    t->pos.vx += t->vel.vx;
    t->pos.vy += t->vel.vy;
    t->pos.vz += t->vel.vz;
    if (++t->frame == 15)
        t->state = -1;
}

/* The ring at the target, growing and fading, 15 frames. */
void koudan2_ring_task(void)
{
    Koudan2Part *t = (Koudan2Part *)&D_80162978[D_8015169C];
    MATRIX m, r;
    long flag;
    short i;

    for (i = 0; i < 3; i++)
        m.m[0][i] = m.m[1][i] = m.m[2][i] = 0;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&t->pos, (VECTOR *)m.t, &flag);
    m.m[0][0] = m.m[1][1] = m.m[2][2] = t->frame * 800 + 0x1000;
    RotMatrixYXZ(&koudan2_ring_rot, &r);
    MulMatrix(&m, &r);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    koudan2_ring_draw.shade = t->frame * 256;
    koudan2_packet = battle_draw_part(&koudan2_ring_draw, D_801517C0->ot, 12, koudan2_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 15)
        t->state = -1;
}

/* The effect's frames: the fade to black at 0, a trail every 3 frames to 8, sparks 19-37 and stars 19-27 at the
 * target, the hit at 20, the ring at 25, the fade back at 40. */
void koudan2_main_task(void)
{
    Koudan2Shot *t = (Koudan2Shot *)&D_80162978[D_8015169C];
    Koudan2Part *n;
    SVECTOR rot, unused, dir; /* the game's frame has 8 bytes between rot and dir */
    MATRIX m;
    long flag;
    short i, a;

    if (D_80062D98)
        return;
    if (!t->frame) {
        D_800F5B70.r = D_800F5B70.g = D_800F5B70.b = 0;
        battle_ease_start(0x1000, 10);
    }
    if (t->frame < 9 && !(t->frame % 3)) {
        n = (Koudan2Part *)&D_80162978[battle_task_start(koudan2_trail_task)];
        n->pos.vx = t->from.vx;
        n->pos.vy = t->from.vy;
        n->pos.vz = t->from.vz;
        n->vel.vx = (t->to.vx - t->from.vx) / 15;
        n->vel.vy = (t->to.vy - t->from.vy) / 15;
        n->vel.vz = (t->to.vz - t->from.vz) / 15;
    }
    if (t->frame == 20)
        battle_queue_target_hit(t->target);
    if (t->frame == 25) {
        n = (Koudan2Part *)&D_80162978[battle_task_start(koudan2_ring_task)];
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &n->pos);
        battle_play_effect_at_actor(0x189, t->target, 0x40);
    }
    if (t->frame >= 19 && t->frame < 38) {
        for (i = 0; i < 3; i++) {
            n = (Koudan2Part *)&D_80162978[battle_task_start(koudan2_spark_task)];
            battle_bone_position(t->target, D_801518E4[t->target].bone[0], &n->pos);
            n->pos.vx += rand() % 1600 - 800;
            n->pos.vy += rand() % 1600 - 800;
            n->pos.vz += rand() % 1600 - 800;
            n->kind = rand() % 3;
            a = rand() % 4096;
            dir.vx = (unsigned)(rcos(a) * 15) >> 9;
            dir.vy = (unsigned)(rsin(a) * 15) >> 9;
            dir.vz = 0;
            rot.vz = 0;
            rot.vx = 0;
            rot.vy = rand() % 4096;
            RotMatrixYXZ(&rot, &m);
            m.t[0] = m.t[1] = m.t[2] = 0;
            SetRotMatrix(&m);
            SetTransMatrix(&m);
            RotTransSV(&dir, &n->vel, &flag);
        }
    }
    if (t->frame >= 19 && t->frame < 28) {
        for (i = 0; i < 3; i++) {
            n = (Koudan2Part *)&D_80162978[battle_task_start(koudan2_star_task)];
            battle_bone_position(t->target, D_801518E4[t->target].bone[0], &n->pos);
            n->pos.vx += rand() % 1600 - 800;
            n->pos.vy += rand() % 1600 - 800;
            n->pos.vz += rand() % 1600 - 800;
            n->kind = rand() % 7;
            n->size = (rand() % 3 << 11) + 0x1000;
            a = rand() % 4096;
            dir.vx = (unsigned)(rcos(a) * 15) >> 10;
            dir.vy = (unsigned)(rsin(a) * 15) >> 10;
            dir.vz = 0;
            rot.vz = 0;
            rot.vx = 0;
            rot.vy = rand() % 4096;
            RotMatrixYXZ(&rot, &m);
            m.t[0] = m.t[1] = m.t[2] = 0;
            SetRotMatrix(&m);
            SetTransMatrix(&m);
            RotTransSV(&dir, &n->vel, &flag);
        }
    }
    if (t->frame == 40)
        battle_ease_start(0, 10);
    if (++t->frame == 50)
        t->state = -1;
}

void koudan2_target(int target, int attacker)
{
    Koudan2Shot *t = (Koudan2Shot *)&D_80162978[battle_task_start(koudan2_main_task)];

    battle_bone_position(attacker, D_801518E4[attacker].bone[8], &t->from);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    t->target = target;
}

void koudan2_begin(int targets, int attacker)
{
    battle_task_start(koudan2_flip_task);
    battle_queue_tim(koudan2_texture, 0, 0, 0);
    battle_each_target(targets, attacker, 4, koudan2_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x188, attacker, 0x40);
}
