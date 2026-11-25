/* MAGIC/CHI.BIN: the attacker leaps from target to target, up to ten blows on the frames of chi_blow_frames, each a
 * trail on its weapon bone, then a hit, a flash sprite at the target and sound 0x159; the screen dims meanwhile. */

#include "magic.h"

/* battle_scene.c's */
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned int rgbc;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;

extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72; /* the screen's far colour */
extern unsigned char D_801517F0[]; /* by hit: the actor */

int rsin(int a);
int rcos(int a);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_trail(int bone, int length, unsigned int rgb, int fade, int frames);
BattleHitRequest *battle_new_hit_request(int kind);
int battle_pan_of(SVECTOR *v);
void battle_ease_start(int to, int n);
void battle_queue_tim(void *tim, short page, short x, short y);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);

typedef struct {
    short state, frame;
    SVECTOR pos; /* a flash's */
    short pad[9];
    short attacker;
} ChiTask;

extern unsigned char chi_texture[]; /* the flash's texture */
extern int chi_flash_frames; /* the flash's frames */
extern unsigned char D_801B47E0[];
extern BattleSpriteSet chi_flash; /* the flash */
extern short chi_leap_frames[11]; /* the frame each leap starts on, and the end of the last */
extern short chi_blow_frames[10]; /* the frame each blow lands on */
extern short chi_blow; /* the blow */
extern short chi_blow_wait; /* frames to the blow */
extern SVECTOR chi_target_pos; /* the target's place */
extern SVECTOR chi_land_pos; /* where the attacker lands */
extern short chi_target; /* the target */
extern short chi_attacker; /* the attacker */
extern unsigned char chi_packets[2][0x8000];
extern unsigned int *chi_packet;
extern short chi_targets;
extern SVECTOR chi_targets_middle;

void chi_begin(int targets, int attacker);

/* an actor's place and turn, as the game reaches them */
#define POS(a) (&D_801518E4[a].node.pos)
#define ROT(a) (&D_801518E4[a].node.rot)

void *chi_start(int targets, int attacker)
{
    chi_begin(targets, attacker);
    return D_801B47E0;
}

void chi_flip_task(void)
{
    ChiTask *t = (ChiTask *)&D_80162978[D_8015169C];

    chi_packet = (unsigned int *)chi_packets[t->frame];
    t->frame ^= 1;
    if (D_80162080 < 2)
        t->state = -1;
}

void chi_flash_task(void)
{
    ChiTask *t = (ChiTask *)&D_80162978[D_8015169C];

    battle_place_scaled(&t->pos, 0x2000, 0);
    chi_flash.frame = t->frame;
    D_80163C74 = battle_draw_sprite_set(&chi_flash, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    if (++t->frame == chi_flash_frames)
        t->state = -1;
}

void chi_leap_task(void)
{
    ChiTask *t = (ChiTask *)&D_80162978[D_8015169C];
    BattleHitRequest *hit;
    short target, angle, dist;

    if (D_80062D98)
        return;
    if (chi_blow < 10 && t->frame == chi_leap_frames[chi_blow]) {
        chi_attacker = t->attacker;
        target = D_801517F0[chi_blow];
        chi_target_pos.vx = POS(target)->vx;
        chi_target_pos.vy = POS(target)->vy;
        chi_target_pos.vz = POS(target)->vz;
        chi_target = target;
        angle = rand() % 4096;
        dist = D_801518E4[chi_target].size + 1500;
        chi_land_pos.vx = chi_target_pos.vx += rsin(angle) * dist >> 12;
        chi_land_pos.vy = 0;
        chi_land_pos.vz = chi_target_pos.vz += rcos(angle) * dist >> 12;
        POS(t->attacker)->vx = chi_land_pos.vx;
        POS(t->attacker)->vy = chi_land_pos.vy;
        POS(t->attacker)->vz = chi_land_pos.vz;
        ROT(t->attacker)->vx = 0;
        ROT(t->attacker)->vy = angle;
        ROT(t->attacker)->vz = 0;
        chi_blow_wait = chi_blow_frames[chi_blow] - chi_leap_frames[chi_blow];
        battle_trail((int)&D_801518E4[chi_attacker].bones[D_801518E4[chi_attacker].bone[6]], 200, 0x208020, 4,
                     chi_leap_frames[chi_blow + 1] - chi_leap_frames[chi_blow]);
    }
    if (chi_blow_wait > 0 && !--chi_blow_wait) {
        hit = battle_new_hit_request(10);
        hit->actor = chi_target;
        hit->x10 = chi_blow;
        battle_bone_position(chi_target, D_801518E4[chi_target].bone[0],
                             &((ChiTask *)&D_80162978[battle_task_start(chi_flash_task)])->pos);
        snd_request.id = 0x21;
        snd_request.arg[0] = battle_pan_of(&chi_land_pos);
        snd_request.arg[1] = 0x159;
        snd_request.arg[2] = 0x142;
        snd_submit_request();
        chi_blow++;
    }
    if (++t->frame == 130) {
        battle_ease_start(0, 10);
        t->state = -1;
    }
}

void chi_begin(int targets, int attacker)
{
    battle_task_start(chi_flip_task);
    battle_queue_tim(chi_texture, 0, 0, 0);
    chi_targets = targets;
    battle_targets_middle(targets, &chi_targets_middle);
    ((ChiTask *)&D_80162978[battle_task_start(chi_leap_task)])->attacker = attacker;
    D_800F5B71 = 0;
    D_800F5B72 = 0;
    D_800F5B70 = 0x40;
    battle_ease_start(0x1000, 10);
}
