/* MAGIC/THREAT.BIN: 0x801B0000-0x801B0410, then its texture and flipbook, and past the file its packet buffers. A
 * shot from the attacker's bone 8 to each target, 4 frames apart, flying 16 frames and leaving a flipbook a frame
 * along its way; at the target effect 0x32 and the hit. Sound 0x31 panned to the attacker. GCC 2.6.3, ASPSX 2.21,
 * -G0. */

#include "magic.h"

/* A flipbook: +4 its frames. */
typedef struct {
    unsigned char pad0[4];
    int frames;
} ThreatFlipbook;

/* battle_draw_sprite_set's flipbook, the packet's colour and code, the frame. */
typedef struct {
    ThreatFlipbook *book;
    unsigned char r, g, b, code;
    unsigned short frame, clut;
} ThreatSprites;

/* A task's record. A shot: pos, v its step, target. A trail: pos, size its scale. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    SVECTOR v;
    short size;
    short target;
} ThreatTask;

extern unsigned char threat_texture[];          /* the texture */
extern int threat_trail_frames;                      /* the trail's frames */
extern ThreatSprites threat_trail;            /* the trail */
extern unsigned char threat_packets[2][0x10000]; /* the packets of this frame and the last */
extern void *threat_packet;                    /* the next free packet */

MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void *battle_draw_sprite_set(ThreatSprites *set, unsigned int *ot, int shift, void *p);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_effect_at_bone(int actor, int effect);
int battle_pan_of(SVECTOR *v);

void threat_begin(int targets, int attacker);

void threat_start(int targets, int attacker)
{
    threat_begin(targets, attacker);
}

void threat_trail_task(void)
{
    ThreatTask *t = (ThreatTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, t->size, 0);
    threat_trail.frame = t->frame;
    threat_packet = battle_draw_sprite_set(&threat_trail, D_801517C0->ot, 12, threat_packet);
    if (D_80062D98)
        return;
    if (++t->frame >= threat_trail_frames)
        t->state = -1;
}

/* The shot: a step a frame, a trail at each; at frame 16 effect 0x32 on the target and the hit. */
void threat_shot_task(void)
{
    ThreatTask *t = (ThreatTask *)&D_80162978[D_8015169C];
    ThreatTask *n;

    if (D_80062D98)
        return;
    t->pos.vx += t->v.vx;
    t->pos.vy += t->v.vy;
    t->pos.vz += t->v.vz;
    n = (ThreatTask *)&D_80162978[battle_task_start(threat_trail_task)];
    n->pos = t->pos;
    n->size = 0x2000;
    if (++t->frame >= 16) {
        battle_effect_at_bone(t->target, 0x32);
        battle_queue_target_hit(t->target);
        t->state = -1;
    }
}

void threat_target(int target, int attacker)
{
    ThreatTask *t = (ThreatTask *)&D_80162978[battle_task_start(threat_shot_task)];
    SVECTOR to;

    battle_bone_position(attacker, D_801518E4[attacker].bone[8], &t->pos);
    battle_bone_position(target, D_801518E4[target].bone[0], &to);
    t->v.vx = (to.vx - t->pos.vx) / 16;
    t->v.vy = (to.vy - t->pos.vy) / 16;
    t->v.vz = (to.vz - t->pos.vz) / 16;
    t->target = target;
}

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void threat_flip_task(void)
{
    ThreatTask *t = (ThreatTask *)&D_80162978[D_8015169C];

    threat_packet = threat_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void threat_begin(int targets, int attacker)
{
    battle_queue_tim(threat_texture, 0, 0, 0);
    battle_task_start(threat_flip_task);
    battle_each_target(targets, attacker, 4, threat_target);
    battle_sound(0x20, battle_pan_of(&D_801518E4[attacker].node.pos), 0x31);
}
