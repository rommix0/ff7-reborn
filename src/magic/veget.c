/* MAGIC/VEGET.BIN: 0x801B0000-0x801B09B0, then its TIM, eight models (one per entry) and draw records to 0x801C4618;
 * past the file the model picked and the packet buffers. The attacker lobs the model at each target: it flies from
 * the attacker's bone 0 for 15 frames, falling to just short of the target, bounces once with five puffs round it
 * (sound 0xCC), lands with five more, sits 10 frames, then fades over 10 and the hit lands. Its shadow
 * (BATTLE.X's model at 0x800EA294, a quarter size) follows it on the ground. GCC 2.6.3, ASPSX 2.21, -G0. */

#include "magic.h"

/* A thrown model; state is the target till it ends. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel;
    SVECTOR rot;
    short fall; /* added to vel.vy a frame while it flies */
} VegetTask;

/* The scratchpad as the main task sees it: a puff's place and the model's matrix. */
typedef struct {
    SVECTOR v;
    MATRIX m;
} VegetScratch;

/* The scratchpad as a target's task sees it: where the throw starts and where it lands. */
typedef struct {
    SVECTOR from, to;
} VegetPath;

void battle_queue_tim(void *tim, short page, short x, short y);
void battle_start_sprite(SVECTOR *pos, short x, short y);
int battle_pan_of(SVECTOR *v);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
int rand(void);
int rsin(int a);
int rcos(int a);

extern unsigned char veget_tim[]; /* the TIM */
extern unsigned char veget_model0[], veget_model1[], veget_model2[], veget_model3[], veget_model4[], veget_model5[], veget_model6[],
    veget_model7[]; /* the models */
extern BattleDraw veget_draw; /* the model */
extern BattleDraw veget_shadow_draw; /* its shadow */
extern MATRIX veget_shadow_matrix; /* the shadow's: a quarter size, on the ground under the model */
extern VegetScratch *veget_pad; /* the scratchpad */
extern VegetPath *veget_path_pad; /* the scratchpad */
extern unsigned char *veget_model; /* past the file: the model thrown */
extern unsigned char veget_packets[2][0x10000]; /* the packets of this frame and the last */
extern void *veget_packet; /* the next free packet */

void veget_begin(int targets, int attacker);

void veget_start(int targets, int attacker)
{
    veget_model = veget_model0;
    veget_begin(targets, attacker);
}

void veget_start1(int targets, int attacker)
{
    veget_model = veget_model1;
    veget_begin(targets, attacker);
}

void veget_start2(int targets, int attacker)
{
    veget_model = veget_model2;
    veget_begin(targets, attacker);
}

void veget_start3(int targets, int attacker)
{
    veget_model = veget_model3;
    veget_begin(targets, attacker);
}

void veget_start4(int targets, int attacker)
{
    veget_model = veget_model4;
    veget_begin(targets, attacker);
}

void veget_start5(int targets, int attacker)
{
    veget_model = veget_model5;
    veget_begin(targets, attacker);
}

void veget_start6(int targets, int attacker)
{
    veget_model = veget_model6;
    veget_begin(targets, attacker);
}

void veget_start7(int targets, int attacker)
{
    veget_model = veget_model7;
    veget_begin(targets, attacker);
}

void veget_thrown_task(void)
{
    VegetTask *t = (VegetTask *)&D_80162978[D_8015169C];
    int f, i, a;

    if (!t->frame) {
        veget_draw.flags = 0x180;
        veget_draw.shade = 0;
        veget_shadow_draw.shade = 0;
        veget_draw.model = veget_model;
    }
    RotMatrix(&t->rot, &veget_pad->m);
    veget_pad->m.t[0] = veget_shadow_matrix.t[0] = t->pos.vx;
    veget_pad->m.t[1] = t->pos.vy;
    veget_pad->m.t[2] = veget_shadow_matrix.t[2] = t->pos.vz;
    CompMatrix(&D_800FA63C.m, &veget_pad->m, &veget_pad->m);
    SetRotMatrix(&veget_pad->m);
    SetTransMatrix(&veget_pad->m);
    SetFarColor(0, 0, 0);
    veget_packet = battle_draw_part(&veget_draw, D_801517C0->ot, 12, veget_packet);
    veget_shadow_matrix.t[1] = 0;
    CompMatrix(&D_800FA63C.m, &veget_shadow_matrix, &veget_pad->m);
    SetRotMatrix(&veget_pad->m);
    SetTransMatrix(&veget_pad->m);
    veget_packet = battle_draw_part(&veget_shadow_draw, &D_801517C0->tail[2], 0, veget_packet);
    if (D_80062D98)
        return;
    f = t->frame;
    if (f < 15) {
        t->pos.vx += t->vel.vx;
        t->pos.vy += t->vel.vy;
        t->pos.vz += t->vel.vz;
        t->vel.vy += t->fall;
    } else if ((f -= 15) < 4) {
        if (!f) {
            t->vel.vx /= 4;
            t->vel.vy = -60;
            t->vel.vz /= 4;
            for (i = 0; i < 5; i++) {
                a = (i << 12) / 5 + rand() % 819;
                veget_pad->v.vx = t->pos.vx + (rsin(a) * 100 >> 12);
                veget_pad->v.vy = 0;
                veget_pad->v.vz = t->pos.vz + (rcos(a) * 100 >> 12);
                battle_start_sprite(&veget_pad->v, 0x1000, 0x1000);
            }
            battle_sound(0x20, battle_pan_of(&t->pos), 0xCC);
        }
        t->pos.vx += t->vel.vx;
        t->pos.vy += t->vel.vy;
        t->pos.vz += t->vel.vz;
        t->vel.vy += 30;
    } else if ((f -= 4) < 10) {
        if (!f) {
            for (i = 0; i < 5; i++) {
                a = (i << 12) / 5 + rand() % 819;
                veget_pad->v.vx = t->pos.vx + (rsin(a) * 100 >> 12);
                veget_pad->v.vy = 0;
                veget_pad->v.vz = t->pos.vz + (rcos(a) * 100 >> 12);
                battle_start_sprite(&veget_pad->v, 0x1000, 0x1000);
            }
            t->pos.vy = 0;
        }
    } else if ((f -= 10) < 10) {
        if (!f)
            veget_draw.flags |= 8;
        veget_draw.shade = veget_shadow_draw.shade = (f << 12) / 10;
    } else {
        battle_queue_target_hit(t->state);
        t->state = -1;
        return;
    }
    t->frame++;
}

/* A target's task: thrown from the attacker's bone 0 to just in front of the target, landing at frame 15. */
void veget_target(int target, int attacker)
{
    VegetTask *t = (VegetTask *)&D_80162978[battle_task_start(veget_thrown_task)];

    t->state = target;
    battle_bone_position(attacker, D_801518E4[attacker].bone[0], &veget_path_pad->from);
    t->pos = veget_path_pad->from;
    veget_path_pad->to.vx = D_801518E4[target].node.pos.vx - (rsin(D_801518E4[target].node.rot.vy) * (D_801518E4[target].size + 300) >> 12);
    veget_path_pad->to.vy = 0;
    veget_path_pad->to.vz = D_801518E4[target].node.pos.vz - (rcos(D_801518E4[target].node.rot.vy) * (D_801518E4[target].size + 300) >> 12);
    t->vel.vx = (veget_path_pad->to.vx - veget_path_pad->from.vx) / 16;
    t->vel.vy = -200;
    t->vel.vz = (veget_path_pad->to.vz - veget_path_pad->from.vz) / 16;
    t->fall = (2800 - veget_path_pad->from.vy) / 98;
    t->rot.vx = t->rot.vy = t->rot.vz = 0;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void veget_flip_task(void)
{
    VegetTask *t = (VegetTask *)&D_80162978[D_8015169C];

    veget_packet = veget_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void veget_begin(int targets, int attacker)
{
    battle_queue_tim(veget_tim, 0, 0, 0);
    battle_task_start(veget_flip_task);
    battle_each_target(targets, attacker, 0, veget_target);
}
