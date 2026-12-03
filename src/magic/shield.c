/* MAGIC/SHIELD.BIN: 0x801B0000-0x801B08E4 (a scale vector, then the code), then its two fist models to 0x801B0F2C and
 * two 48 KB packet buffers to 0x801C8F58. PUNCH.BIN's effect function for function: a fist (two from the 0x801B0010
 * entry, one from each weapon bone) flies from the attacker to each target in shield_flight frames, trailing copies of
 * itself that fade; on arrival the screen flashes cyan and shakes, the target plays flipbook 0x46, the hit, sound 0x14;
 * sound 0x142 at the start. GCC 2.6.3, ASPSX 2.21, -G0, MASPSXFLAGS=--expand-div. */

#include "magic.h"

MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
void *battle_flash_view(unsigned char a, unsigned char b, unsigned char c);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_effect_at_point(SVECTOR *at, int effect, int y);
void battle_start_actor_flipbook(int actor, int kind, int scale);
extern BattleVec D_801031E8; /* the point the camera looks at */

/* A target's task: 30 frames; the fists leave on the first, arrive on frame shield_flight. */
typedef struct {
    short state, frame;
    short pad4[4];
    SVECTOR pos; /* the target's bone */
    short pad14[4];
    short target, attacker;
} ShieldTarget;

/* A fist: flying (it moves by vel and leaves a copy each frame) or a copy (fades over 4 frames). */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR vel; /* also the direction it faces */
    short pad14;
    short hand; /* 0 the right fist's model, 1 the left's */
} ShieldFist;

/* The cyan flash: 4 frames of the screen shaking. */
typedef struct {
    short state, frame;
} ShieldFlash;

extern short shield_both_fists; /* 1: both fists */
extern short shield_flash_level; /* the flash's green and blue, /16 */
extern SVECTOR shield_fist_rot; /* the fist's turn */
extern BattleDraw shield_fist_draw;
extern void *shield_fist_models[2]; /* the fists' models */
extern unsigned char shield_packets[2][0xC000]; /* the packets of this frame and the last */
extern unsigned int *shield_packet; /* the next free packet */
extern short shield_flight; /* the fists' flight, frames */

void shield_begin(int targets, int attacker);

void shield_start(int targets, int attacker)
{
    shield_flight = 6;
    shield_both_fists = 1;
    shield_begin(targets, attacker);
}

void shield_start_one(int targets, int attacker)
{
    shield_flight = 6;
    shield_begin(targets, attacker);
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void shield_flip_task(void)
{
    ShieldFlash *t = (ShieldFlash *)&D_80162978[D_8015169C];

    shield_packet = (unsigned int *)shield_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void shield_flash_task(void)
{
    ShieldFlash *t = (ShieldFlash *)&D_80162978[D_8015169C];
    int left, sign;

    D_80163C74 = VIEW(battle_flash_view, void *(*)(int, int, int))(0, shield_flash_level << 4, shield_flash_level << 4);
    if (D_80062D98)
        return;
    /* the shake swings up and down, smaller each frame */
    left = 4 - t->frame;
    sign = (1 - t->frame % 2 * 2) * 20;
    D_801031E8.y += left * sign;
    shield_flash_level -= 2;
    if (++t->frame == 4)
        t->state = -1;
}

void shield_fist_draw_task(void)
{
    MATRIX look, m, view;
    SVECTOR unused; /* stack the game reserves and never uses */
    VECTOR scale = {0x1000, 0x1000, 0x1000};
    ShieldFist *f = (ShieldFist *)&D_80162978[D_8015169C];

    battle_look_matrix(&f->vel, &look);
    RotMatrixYXZ(&shield_fist_rot, &m);
    MulMatrix0(&look, &m, &m);
    ScaleMatrix(&m, &scale);
    m.t[0] = f->pos.vx;
    m.t[1] = f->pos.vy;
    m.t[2] = f->pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    shield_fist_draw.flags = 0x80;
    shield_fist_draw.flags = f->frame ? 0x88 : 0x80;
    shield_fist_draw.shade = f->frame * 0x300;
    shield_fist_draw.model = shield_fist_models[f->hand];
    shield_packet = battle_draw_part(&shield_fist_draw, D_801517C0->ot, 12, shield_packet);
    if (D_80062D98)
        return;
    if (++f->frame == 4)
        f->state = -1;
}

void shield_fist_task(void)
{
    ShieldFist *f = (ShieldFist *)&D_80162978[D_8015169C];
    ShieldFist *c;

    if (D_80062D98)
        return;
    f->pos.vx += f->vel.vx;
    f->pos.vy += f->vel.vy;
    f->pos.vz += f->vel.vz;
    c = (ShieldFist *)&D_80162978[battle_task_start(shield_fist_draw_task)];
    c->pos.vx = f->pos.vx;
    c->pos.vy = f->pos.vy;
    c->pos.vz = f->pos.vz;
    c->vel.vx = f->vel.vx;
    c->vel.vy = f->vel.vy;
    c->vel.vz = f->vel.vz;
    c->hand = f->hand;
    if (++f->frame == shield_flight)
        f->state = -1;
}

void shield_target_task(void)
{
    MATRIX unused; /* stack the game reserves and never uses */
    SVECTOR unused2;
    ShieldTarget *t = (ShieldTarget *)&D_80162978[D_8015169C];
    ShieldFist *f;

    if (D_80062D98)
        return;
    if (!t->frame) {
        f = (ShieldFist *)&D_80162978[battle_task_start(shield_fist_task)];
        battle_bone_position(t->attacker, D_801518E4[t->attacker].bone[6], &f->pos);
        f->vel.vx = (t->pos.vx - f->pos.vx) / shield_flight;
        f->vel.vy = (t->pos.vy - f->pos.vy) / shield_flight;
        f->vel.vz = (t->pos.vz - f->pos.vz) / shield_flight;
        f->hand = 0;
        battle_effect_at_point(&f->pos, 0x27, 0);
        if (shield_both_fists == 1) {
            f = (ShieldFist *)&D_80162978[battle_task_start(shield_fist_task)];
            battle_bone_position(t->attacker, D_801518E4[t->attacker].bone[7], &f->pos);
            f->vel.vx = (t->pos.vx - f->pos.vx) / shield_flight;
            f->vel.vy = (t->pos.vy - f->pos.vy) / shield_flight;
            f->vel.vz = (t->pos.vz - f->pos.vz) / shield_flight;
            f->hand = 1;
            battle_effect_at_point(&f->pos, 0x27, 0);
        }
    }
    if (t->frame == shield_flight) {
        battle_task_start(shield_flash_task);
        battle_start_actor_flipbook(t->target, 0x46, 0x1000);
        battle_queue_target_hit(t->target);
        VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x14, t->target, 0);
    }
    if (++t->frame == 30)
        t->state = -1;
}

void shield_target(int target, int attacker)
{
    ShieldTarget *t = (ShieldTarget *)&D_80162978[battle_task_start(shield_target_task)];

    battle_bone_position(target, D_801518E4[target].bone[0], &t->pos);
    t->attacker = attacker;
    t->target = target;
}

void shield_begin(int targets, int attacker)
{
    battle_task_start(shield_flip_task);
    battle_each_target(targets, attacker, 4, shield_target);
    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x142, attacker, 0);
}
