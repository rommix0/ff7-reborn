/* MAGIC/KOUDAN1.BIN: a shell flies from the attacker's bone 8 to each target in 20 frames, its body drawn as a trail
 * of 11 sprites shrinking back toward the attacker; it bursts at the target, which is hit, and puffs of smoke spray
 * round it. The scene darkens meanwhile and lights again once the last target's task ends. Sound 0x188 at the
 * attacker, 0x189 at each target. */

#include "magic.h"

typedef struct {
    unsigned char *data;
    unsigned int rgbc;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

/* Every task of this file. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR to;     /* a target's: its hit bone; the shell's: its step */
    short pad14[3];
    short kind;     /* a puff's: which sprite */
    short target;
    short pad1E;
} Koudan1Task;
#define TASK(i) ((Koudan1Task *)&D_80162978[i])

extern struct {
    unsigned char r, g, b;
} D_800F5B70; /* the stage's fog colour */

void battle_queue_tim(void *tim, short page, short x, short y);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_play_effect_at_actor(int id, int actor, int pan); /* the file's own prototype: no narrowing */
void battle_ease_start(int to, int n);
int rsin(int a);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);

extern unsigned char koudan1_tim[]; /* the TIM */
/* the shell's sprites, head to tail; 1 has a glow and a core over it */
extern unsigned char koudan1_shell_sprite0[], koudan1_shell_glow[], koudan1_shell_core[], koudan1_shell_sprite1[], koudan1_shell_sprite2[], koudan1_shell_sprite3[], koudan1_shell_sprite4[],
    koudan1_shell_sprite5[], koudan1_shell_sprite6[], koudan1_shell_sprite7[], koudan1_shell_sprite8[], koudan1_shell_sprite9[], koudan1_shell_sprite10[], koudan1_shell_sprite11[];
extern BattleSpriteSet koudan1_puff_set; /* the puffs */
extern unsigned char *koudan1_puff_kinds[]; /* their kinds */
extern BattleSpriteSet koudan1_shell_set; /* the shell */
extern BattleDraw koudan1_burst_draw; /* the burst */
extern SVECTOR koudan1_burst_rot; /* its turn */
extern unsigned char koudan1_packets[2][0xC000]; /* the packets of this frame and the last */
extern void *koudan1_packet; /* the next free packet */
extern short koudan1_running; /* the targets' tasks running */

void koudan1_begin(int targets, int attacker);

void koudan1_start(int targets, int attacker)
{
    koudan1_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void koudan1_flip_task(void)
{
    Koudan1Task *t = TASK(D_8015169C);

    koudan1_packet = koudan1_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

/* A puff: its sprite's frames once through. */
void koudan1_puff_task(void)
{
    Koudan1Task *t = TASK(D_8015169C);

    battle_place_scaled(&t->pos, 0x2000, 0);
    koudan1_puff_set.frame = t->frame;
    koudan1_puff_set.data = koudan1_puff_kinds[t->kind];
    koudan1_packet = battle_draw_sprite_set(&koudan1_puff_set, D_801517C0->ot, 12, koudan1_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= ((int *)koudan1_puff_kinds[t->kind])[1])
        t->state = -1;
}

/* The shell: 11 sprites from pos back toward the origin, a 6th of the way apart; it steps for 20 frames. */
void koudan1_shell_task(void)
{
    Koudan1Task *t = TASK(D_8015169C);
    SVECTOR p;
    short i;

    for (i = 0; i < 11; i++) {
        p.vx = t->pos.vx * (6 - i) / 6;
        p.vy = t->pos.vy * (6 - i) / 6;
        p.vz = t->pos.vz * (6 - i) / 6;
        switch (i) {
        case 0:
            koudan1_shell_set.data = koudan1_shell_sprite0;
            battle_place_scaled(&p, 0x1000, 0);
            koudan1_packet = battle_draw_sprite_set(&koudan1_shell_set, D_801517C0->ot, 12, koudan1_packet);
            break;
        case 1:
            koudan1_shell_set.data = koudan1_shell_glow;
            battle_place_scaled(&p, (short)((rsin(t->frame << 10) * 2048 >> 12) + 0x2000), 0);
            koudan1_packet = battle_draw_sprite_set(&koudan1_shell_set, D_801517C0->ot, 12, koudan1_packet);
            koudan1_shell_set.data = koudan1_shell_core;
            battle_place_scaled(&p, 0x1000, 0);
            koudan1_packet = battle_draw_sprite_set(&koudan1_shell_set, D_801517C0->ot, 12, koudan1_packet);
            koudan1_shell_set.data = koudan1_shell_sprite1;
            battle_place_scaled(&p, 0x1000, 0);
            koudan1_packet = battle_draw_sprite_set(&koudan1_shell_set, D_801517C0->ot, 12, koudan1_packet);
            break;
        case 2:
            koudan1_shell_set.data = koudan1_shell_sprite2;
            battle_place_scaled(&p, 0x1000, 0);
            koudan1_packet = battle_draw_sprite_set(&koudan1_shell_set, D_801517C0->ot, 12, koudan1_packet);
            break;
        case 3:
            koudan1_shell_set.data = koudan1_shell_sprite3;
            battle_place_scaled(&p, 0x1000, 0);
            koudan1_packet = battle_draw_sprite_set(&koudan1_shell_set, D_801517C0->ot, 12, koudan1_packet);
            break;
        case 4:
            koudan1_shell_set.data = koudan1_shell_sprite4;
            battle_place_scaled(&p, 0x1000, 0);
            koudan1_packet = battle_draw_sprite_set(&koudan1_shell_set, D_801517C0->ot, 12, koudan1_packet);
            break;
        case 5:
            koudan1_shell_set.data = koudan1_shell_sprite5;
            battle_place_scaled(&p, 0x1000, 0);
            koudan1_packet = battle_draw_sprite_set(&koudan1_shell_set, D_801517C0->ot, 12, koudan1_packet);
            break;
        case 6:
            koudan1_shell_set.data = koudan1_shell_sprite6;
            battle_place_scaled(&p, 0x1000, 0);
            koudan1_packet = battle_draw_sprite_set(&koudan1_shell_set, D_801517C0->ot, 12, koudan1_packet);
            break;
        case 7:
            koudan1_shell_set.data = koudan1_shell_sprite7;
            battle_place_scaled(&p, 0x1000, 0);
            koudan1_packet = battle_draw_sprite_set(&koudan1_shell_set, D_801517C0->ot, 12, koudan1_packet);
            break;
        case 8:
            koudan1_shell_set.data = koudan1_shell_sprite8;
            battle_place_scaled(&p, 0x1000, 0);
            koudan1_packet = battle_draw_sprite_set(&koudan1_shell_set, D_801517C0->ot, 12, koudan1_packet);
            break;
        case 9:
            koudan1_shell_set.data = koudan1_shell_sprite9;
            battle_place_scaled(&p, 0x1000, 0);
            koudan1_packet = battle_draw_sprite_set(&koudan1_shell_set, D_801517C0->ot, 12, koudan1_packet);
            break;
        case 10:
            koudan1_shell_set.data = koudan1_shell_sprite10;
            battle_place_scaled(&p, 0x1000, 0);
            koudan1_packet = battle_draw_sprite_set(&koudan1_shell_set, D_801517C0->ot, 12, koudan1_packet);
            break;
        case 11:
            koudan1_shell_set.data = koudan1_shell_sprite11;
            battle_place_scaled(&p, 0x1000, 0);
            koudan1_packet = battle_draw_sprite_set(&koudan1_shell_set, D_801517C0->ot, 12, koudan1_packet);
            break;
        }
    }
    if (D_80062D98)
        return;
    t->pos.vx += t->to.vx;
    t->pos.vy += t->to.vy;
    t->pos.vz += t->to.vz;
    if (++t->frame == 20)
        t->state = -1;
}

/* The burst at the target: grows and darkens for 15 frames. */
void koudan1_burst_task(void)
{
    Koudan1Task *t = TASK(D_8015169C);
    MATRIX m, turn;
    long flag;
    short i;

    for (i = 0; i < 3; i++)
        m.m[0][i] = m.m[1][i] = m.m[2][i] = 0;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&t->pos, (VECTOR *)m.t, &flag);
    m.m[0][0] = m.m[1][1] = m.m[2][2] = t->frame * 800 + 0x1000;
    RotMatrixYXZ(&koudan1_burst_rot, &turn);
    MulMatrix(&m, &turn);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    SetFarColor(0, 0, 0);
    koudan1_burst_draw.shade = t->frame * 256;
    koudan1_packet = battle_draw_part(&koudan1_burst_draw, D_801517C0->ot, 12, koudan1_packet);
    if (D_80062D98)
        return;
    if (++t->frame == 15)
        t->state = -1;
}

/* A target's task: fires the shell at once, bursts and hits at 20, puffs from 19 to 27; at 40 it ends, the last one
 * lighting the scene again. */
void koudan1_target_task(void)
{
    Koudan1Task *t = TASK(D_8015169C);
    Koudan1Task *s;
    MATRIX unused0; /* the game's frame has room for these */
    VECTOR unused1;
    SVECTOR unused2;
    short i;

    if (D_80062D98)
        return;
    if (!t->frame) {
        s = TASK(battle_task_start(koudan1_shell_task));
        s->pos.vx = t->pos.vx;
        s->pos.vy = t->pos.vy;
        s->pos.vz = t->pos.vz;
        s->to.vx = (t->to.vx - t->pos.vx) / 20;
        s->to.vy = (t->to.vy - t->pos.vy) / 20;
        s->to.vz = (t->to.vz - t->pos.vz) / 20;
    }
    if (t->frame == 20) {
        battle_queue_target_hit(t->target);
        s = TASK(battle_task_start(koudan1_burst_task));
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &s->pos);
        battle_play_effect_at_actor(0x189, t->target, 0x40);
    }
    if (t->frame >= 19 && t->frame < 28) {
        for (i = 0; i < 3; i++) {
            s = TASK(battle_task_start(koudan1_puff_task));
            battle_bone_position(t->target, D_801518E4[t->target].bone[0], &s->pos);
            s->pos.vx += rand() % 1600 - 800;
            s->pos.vy += rand() % 1600 - 800;
            s->pos.vz += rand() % 1600 - 800;
            s->kind = i;
        }
    }
    if (++t->frame == 40) {
        if (!--koudan1_running)
            battle_ease_start(0, 10);
        t->state = -1;
    }
}

void koudan1_target(int target, int attacker)
{
    Koudan1Task *t = TASK(battle_task_start(koudan1_target_task));

    battle_bone_position(attacker, D_801518E4[attacker].bone[8], &t->pos);
    battle_bone_position(target, D_801518E4[target].bone[0], &t->to);
    t->target = target;
    koudan1_running++;
}

void koudan1_begin(int targets, int attacker)
{
    battle_task_start(koudan1_flip_task);
    battle_queue_tim(koudan1_tim, 0, 0, 0);
    battle_each_target(targets, attacker, 4, koudan1_target);
    battle_play_effect_at_actor(0x188, attacker, 0x40);
    koudan1_running = 0;
    D_800F5B70.r = D_800F5B70.g = D_800F5B70.b = 0;
    battle_ease_start(0xC00, 10);
}
