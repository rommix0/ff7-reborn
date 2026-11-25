/* BATTLE/BATTLE.X: the types and globals its three objects (battle.c, battle_scene.c, battle_menu.c) share. Named
 * battlex.h, not battle.h: batini.c and batres.c include include/battle.h from this directory. */

#ifndef BATTLEX_H
#define BATTLEX_H

#define BATTLE_X
#include "common.h"
#include "main.h"
#include "prims.h"
#include "gte.h"
#include "sound.h"
#include "battle.h"

/* A screen point (libgte's; field.c and others define it themselves). */
typedef struct DVECTOR {
    short vx, vy;
} DVECTOR;

/* A call the game makes without the callee's prototype in sight (other parameter or return types than its
 * definition's): the cast to the type it saw gives its code. The PC calls through the real prototype. */
#ifdef NATIVE
#define VIEW(f, ...) (f)
#else
#define VIEW(f, ...) ((__VA_ARGS__)f)
#endif
/* A call the game makes with more or fewer arguments than the callee takes (the callee reads what the registers
 * hold): cast on the PC too, where cdecl lets it read what the stack holds. */
#define VIEW_ARGS(f, ...) ((__VA_ARGS__)f)

int rand(void); /* libc's, the game's own on the PC (common.h) */
/* The end of an int function the game leaves without a return (a full pool, an id not found): its callers then
 * read whatever $v0 holds. The PC returns 0 there. */
#ifdef NATIVE
#define FALL_OFF return 0
#else
#define FALL_OFF
#endif

/* A request queued for the battle's loop (8 bytes): batini's BattleQueue a, b, c. */
typedef struct {
    unsigned char kind; /* 0xFF free */
    unsigned char serial; /* the kind's count when queued */
    signed char actor;
    signed char command; /* -1 the AI's turn */
    short attack, targets;
} BattleQueue;

/* The battle records (0x800F5BB8) and BATTLE.X's copy of the scene after them (battle.h's battle_data, 0x800F5F44),
 * then the battle's counters and masks: one object, as the code reaches one field's address from another's. */
extern struct {
    BattleSlot slots[10];
    BattleMember members[3];
    BattleExtra extra[3];
    struct {
        BattleEnemy enemies[3];
        BattleAttack attacks[32];
        unsigned short attack_ids[32];
        unsigned char names[32][32];
        BattleQueue cur; /* 0x800F692C, the request being run */
        BattleQueue queue[64]; /* 0x800F6934 */
        BattleQueue held[12]; /* 0x800F6B34, by actor: a request put off while the actor can't act */
        unsigned char served[7]; /* 0x800F6B94, by kind: the serial of the next to run */
        unsigned char issued[9]; /* 0x800F6B9B, by kind: the serial of the next queued */
        unsigned char setup_ai[0x200];
        unsigned char enemy_ai[0x1000];
        unsigned short x1E60;
        unsigned short speed; /* 0x800F7DA6: the ATB's base rate */
        unsigned short speed_div; /* what an actor's speed is shared over */
        unsigned short x1E66;
        unsigned short waiting; /* 0x800F7DAC: actors whose turn hasn't been queued, a bit each */
        unsigned short x1E6A, x1E6C, x1E6E, x1E70, x1E72, x1E74, x1E76;
        unsigned short setup_slots; /* the setup's AI slots (0-7) to run, a bit each */
        unsigned short text, text_time; /* a battle text shown (its ring entry + 0x100) and its frames */
        unsigned short ready; /* 0x800F7DC2: the members whose command is in */
        unsigned short x1E80;
        unsigned short mode; /* 0-3: how the statuses' timers run */
        unsigned short type; /* the battle type, from the setup's layout */
        unsigned short x1E86;
        unsigned short left; /* enemies that have left the battle, from bit 4 */
        unsigned short x1E8A;
        unsigned short x1E8C; /* a random u16 a frame */
        unsigned short given; /* members whose HP and MP res_store_party is given */
        unsigned char x1E90[4];
        unsigned short hit; /* 0x800F7DD8: the actors hit, a bit each */
        unsigned short x1E96[2];
        short last_kind; /* 0x800F7DDE, the kind last queued */
        unsigned short x1E9C; /* enemies, a bit each */
        unsigned short lucky; /* 0x800F7DE2: 7777s */
        unsigned char pad1EA0[4]; /* D_800F7DE4 */
        unsigned short x1EA4; /* 0x800F7DE8 */
    } data;
} units;
/* The previous action is done. In the record's tail, but the game's code reaches it as its own symbol (as a field
 * of units the battle_scene.c code that reads it compiles differently). */
extern unsigned char D_800F7DE4;

/* The scene's own records (0x8016360C), then a record per place and the masks the battle keeps: one object, as the
 * code reaches parts of it from one base. */
extern struct {
    short enemy_ids[4];
    BattleSetup setup;
    BattleCamera cameras[4];
    BattleFormation formation[6];
    BattlePlace places[10]; /* 0x801636B8 */
    unsigned short active; /* 0x80163758: actors with flags4 & 8, a bit each */
    unsigned short targets; /* 0x8016375A */
    unsigned short uncovered; /* the active ones no nearer row covers */
    unsigned short active2;
    unsigned short x154;
    unsigned short limits; /* 0x80163762: members whose limit is ready */
    unsigned short x158;
    unsigned short dead; /* 0x80163766 */
    unsigned short x15C; /* flags4 & 0x10 */
    unsigned short x15E; /* 0x8016376A: the setup's flags (0x40 battles in a row) */
    unsigned short in_row; /* 0x8016376C: battles fought in a row */
    unsigned short sides[3]; /* 0x8016376E: the places on each side */
    unsigned char dice[4]; /* 0x80163774: thrown, a nibble each, 0xF none; the slots' reels */
    unsigned char x16C[7]; /* 0x80163778 */
    unsigned char pad173;
    unsigned short x174; /* 0x80163780 */
} scene;

/* The action being worked out, in the scratchpad (D_80063014 points to it, 0x400 bytes, cleared for each). */
typedef struct {
    int attacker;
    int x4; /* the attacker's level */
    int x8; /* an enemy attacker's record, else -1 */
    int command;
    int choice;
    int index; /* the choice's place in the member's list, -1 none */
    int targets; /* a bit per place */
    int x1C;
    int script; /* -1 nothing to do */
    int x24; /* the effect */
    int kind; /* the command, W-commands as their single one: 2 magic, 3 summon, 0xD E.Skill, 0x14 limit, 0x20 item */
    int attack; /* the attack's id: 0x48 up the enemy skills */
    int x30; /* the attacker's bit */
    int pad34;
    int mp_cost;
    int x3C;
    int formula; /* the damage formula: calculation in the high nibble, modifiers in the low */
    unsigned int x44; /* elements */
    int power;
    int x4C; /* the attack stat */
    unsigned int x50; /* how it targets: 0 itself, 2 the other side, 4 one, 8 random, 0x10 the side, 0x40 all */
    int x54[3];
    int x60, x64; /* the cameras: one target, several */
    int x68;
    unsigned int x6C; /* 1 HP not MP, 4 magic, 0x2000.. */
    int pad70[2];
    unsigned int x78, x7C;
    unsigned int x80[3]; /* statuses to inflict, remove, toggle */
    int hit; /* the hit chance, percent */
    unsigned int flags; /* 0x80, 0x40, 4, 0x800 from the command's byte, 0x200 all targets */
    int x94; /* the first targets */
    int x98;
    int pad9C;
    int calc; /* formula >> 4 */
    int modifier; /* formula & 0xF */
    unsigned int xA8;
    int xAC; /* split/quadra count */
    int xB0; /* repeats left */
    int xB4; /* hits left */
    int target_count;
    int xBC; /* the attack's special kind, -1 none */
    int xC0; /* Vincent's form */
    int xC4;
    unsigned int xC8; /* support flags; the attacker's status */
    int xCC;
    unsigned char xD0[8]; /* attacks to chain, 0xFF none; 0x80 keeps x6C's 0x2000 */
    int xD8;
    int xDC; /* a message, -1 none */
    int xE0;
    int xE4;
    int xE8; /* percent bonus */
    unsigned int xEC;
    int xF0;
    int xF4;
    int xF8;
    int xFC;
    int pad100[0x40];
    BattleSlot *slot;
    BattleMember *member; /* -1 for enemies */
    int target;
    int x20C;
    int x210; /* the target's defence, at most 0x200 */
    int damage;
    unsigned int x218; /* 1 miss, 2 no damage, 0x20 covered, 0x4000 Barrier, 0x8000 MBarrier, 0x800000 no change */
    int x21C;
    unsigned int x220; /* 1 heal, 2 critical, 4 MP */
    int x224; /* reaction */
    unsigned int x228; /* the target's statuses */
    int x22C;
    unsigned int x230; /* affinity flags */
    int x234; /* bit 0 from behind, bit 1 the target turns */
    unsigned int x238[3]; /* the statuses this target gets: inflict, remove, toggle */
    int x244;
    int x248;
    int x24C;
    int x250; /* the number shown; -1 none */
    int x254; /* the target's level */
    int x258; /* HP */
    int x25C; /* MP */
    int x260; /* the hit chance */
    int pad264[0x67];
} BattleCalc;
extern BattleCalc *D_80063014;

/* The actions queued for the actors (D_80163798, 12 bytes; battle_new_action hands out the next). */
typedef struct {
    signed char attacker; /* -1 ends */
    signed char kind; /* 0-5 */
    unsigned char effect, command, x4;
    signed char script;
    short x6; /* frames, an argument */
    short camera;
    short xA; /* into D_800FA9D0, stepped per hit */
} BattleAction;
extern BattleAction D_80163798[64];

/* A hit queued for showing (D_800FA9D0, 12 bytes, 128; battle_new_record hands out the next). */
typedef struct {
    signed char actor; /* -1 ends a list */
    unsigned char x1;
    signed char x2; /* the reaction; 9 special */
    signed char x3; /* into D_800F9F3C, -1 none */
    unsigned short flags; /* 1 hit, 2 reflected, 4 dead, 8 statuses, 0x10/0x20 barriers */
    short x6;
    unsigned int status;
} BattleHit;
extern BattleHit D_800FA9D0[128];

/* The numbers a hit shows (D_800F9F3C, 14 bytes, 128). */
typedef struct {
    short actor, damage, flags;
    unsigned short hp, mp;
    short xA, xC;
} BattleShown;
extern BattleShown D_800F9F3C[128];

/* A node of a model's skeleton, or a model's own (0x34 bytes): its matrix, its turn (rot.vy the facing) and its
 * place from the parent, and the parent's matrix. */
typedef struct {
    MATRIX m;
    SVECTOR rot;
    SVECTOR pos;
    MATRIX *parent;
} BattleNode;

/* An actor's model record (0xB9C bytes, D_801518E4[10]; [3] is also the summon's or the effect's). */
typedef struct {
    short model; /* the model's file (settings +0); 0x9E blends 3 */
    short script; /* the action script running */
    short idle_script;
    short scale; /* 0x1000 = 1 */
    unsigned short shadow_w, shadow_l;
    short shadow_z; /* -1 none */
    short anim;
    short bone_count; /* the skeleton's from here */
    short size;
    short x14; /* the depth cue (fog) */
    short x16;
    short home_facing; /* in battle */
    short x1A[4]; /* [0], [1] offsets along the weapon bones */
    unsigned char effect;
    unsigned char kind; /* of action */
    unsigned char x24; /* a rocking counter */
    unsigned char flags25; /* 1 no marks, 2 not posed, 4 not drawn, 8 rocking, 0x10 hung on a bone/no shadow, 0x80 shown */
    unsigned char x26; /* 1 once the action is over */
    unsigned char weapon; /* 0x80 holds one, 0x40 can't turn */
    unsigned char far[3]; /* a colour fade */
    unsigned char bone[16]; /* the bones effects, cameras ([0]..) and weapons ([6], [7]) hang on */
    unsigned char anim_end;
    unsigned char pc; /* into the script */
    unsigned char wait;
    unsigned char flags3E; /* 1 restart the script, 2 fade out, 4 fade in, 0x20 refresh */
    unsigned char part_flags[0x35]; /* 1: a semi-transparent part */
    int anim_pos; /* the animation's bit position */
    void *parts[50];
    BattleNode node; /* the actor's own */
    BattleNode bones[50];
} BattleModel;
extern BattleModel D_801518E4[10];

/* An actor's pose and motion state (0x74 bytes, D_80151200[10]). */
typedef struct {
    unsigned int flags; /* 0x400, 0x1000 B3 skips to B2, 0x4000; the place's flags copied */
    unsigned short scale4[4]; /* offset scales, 256 = 1 */
    unsigned short flagsC; /* 1 hung on a bone, 2 no step this frame, 4/8 scripts may be sent, 0x10, 0x20 scaled */
    BattleCamera points[2]; /* camera points by the actor (setup +0x4C, +0x58) */
    short x26;
    short x28;
    short x2A; /* screen y; the enemy's height less 900 */
    short toward; /* the angle on the target */
    short x2E;
    short x30; /* a height adjust */
    unsigned char model; /* into D_800F8384 */
    unsigned char step_mode; /* 1 two steps a frame, 2 every other frame, 3 restart */
    unsigned char x34;
    unsigned char x35; /* fading */
    unsigned char frames; /* since the animation began */
    unsigned char pad37;
    short scale[3];
    short x3E;
    BattleNode anchor; /* where marks hang */
} BattleActorState;
extern BattleActorState D_80151200[10];

/* A task's 32-byte record: the effect tasks D_80162978[100] (battle_task_start starts one, D_8015169C the one running),
 * the actor tasks D_801620AC[10] (battle_move_task_start, D_801590D0) and the battle's D_801621F0[60] (battle_task60_start,
 * D_801590D4). +0 is the slot that was running when it started, -1 once it ends; the rest is the task's own: each
 * kind of task sees it through its own member. */
typedef union BattleTask {
    struct {
        short state;
        short x2, x4, x6, x8, xA, xC, xE;
        int x10, x14;
        unsigned char x18, x19, x1A, x1B;
        int x1C;
    } t;
    struct {
        short state;
        short x2, x4, x6, x8, xA, xC, xE, x10, x12, x14, x16, x18, x1A, x1C, x1E;
    } s;
    struct {
        short state;
        short x2, x4, x6, x8, xA, xC, xE;
        int x10; /* an actor */
        short x14, x16, x18, x1A, x1C, x1E;
    } p;
    struct {
        short state;
        short pad2;
        union {
            int i;
            unsigned char b[4];
        } level; /* 16.16, 0-0xFFFF */
        int pad8;
        int step;
    } fade;
    struct {
        short state;
        short pad2;
        int value; /* 16.16 */
        int step;
        int left;
    } ease;
    struct {
        short bit; /* the next target */
        short frame;
        short mask, arg;
        short every; /* frames between targets, 0 all at once */
        short padA;
        void (*fn)(int target, int arg);
    } each;
    struct {
        short bit;
        short frame;
        short start, every;
        short mask;
    } hits;
    struct {
        short smooth; /* 0: a segment between each two, -1 ends */
        short frame;
        int bone;
        union BattleTask *last; /* the newest segment */
        int rgb, fade;
        short length, frames;
    } trail;
    struct {
        short state;
        short frame;
        SVECTOR a, b; /* the bone's ends */
        int rgb, fade;
        union BattleTask *next; /* the segment after, which the quad reaches to */
    } seg;
    struct {
        short state;
        short frame;
        void *model;
        short actor;
    } model;
    struct {
        short state;
        short frame;
        short x, pad6, z;
    } at;
    struct {
        short state; /* a spark's colour, 0-4 */
        short frame;
        SVECTOR pos;
        short dx, dy; /* its drift */
        int pad10;
        short wx, wy; /* its wobble */
    } spark;
    struct {
        short state;
        short frame;
        SVECTOR pos;
        int pad[4];
        void (*fn)(void);
    } spawn;
    struct {
        short state;
        short pad2;
        short pad4, actor;
        SVECTOR pos;
        SVECTOR vel;
        short ry;
    } debris;
    struct {
        short state;
        short frame;
        short x4, actor;
        short start, count; /* count's 0x80: no rocks */
        unsigned char padC[0xE];
        short y;
        MATRIX *bone;
    } rocks;
} BattleTask;
extern BattleTask D_80162978[100];
extern BattleTask D_801620AC[10];
extern BattleTask D_801621F0[60];

/* A model file as loaded (D_800F8384 points at each): the skeleton, section 1 (the settings, with the action
 * scripts' table at +0x68), then the animations. */
typedef struct {
    unsigned int count;
    unsigned int skeleton;
    unsigned char *settings;
    unsigned char *anims[1]; /* as many as the file has */
} BattleModelFile;

/* A frame's buffers (0x40F4 bytes, two at D_800FAFF4; D_801517C0 the one being built): its environments, its
 * ordering table, and after it the tags and packets that join the frame's lists. */
typedef struct {
    DRAWENV draw;
    DISPENV disp;
    unsigned int ot[4096];
    unsigned int tail[33];
} BattleFrame;
extern BattleFrame *D_801517C0;

/* What the renderer (battle_draw_part) draws: a part (a u32 size, the vertices, four polygon lists), flags 1, 2, 4 mirror
 * x, y, z, 8 semi-transparent, 0x10 no fog, 0x20 both faces, 0x40 each polygon's own page, 0x80 the polygons' greys
 * and shade the fog, 0x100 the code byte into the packet; then what is added to every UV, the grey or fog, the page
 * and the palette. */
typedef struct {
    void *model;
    unsigned int flags;
    unsigned short uv, shade, tpage, clut;
} BattleDraw;

/* The next free packet in the frame's packet buffer. */
extern void *D_80163C74;

/* An actor's two screen points (D_801516FC, 8 bytes each): the last frame's and this one's. */
typedef struct {
    short x0, y0, x, y;
} BattleScreenPos;
extern BattleScreenPos D_801516FC[10];

/* The two frames' buffers; the one being built (D_801517C0) and which (D_800F8368: the game reloads it every use). */
extern BattleFrame D_800FAFF4[2];
extern volatile int D_800F8368;

/* A request to the hit queue (20 bytes, D_800F4D2C[16]; battle_take_hit and battle_new_hit_request hand out the next). */
typedef struct {
    short actor;
    unsigned char pad2[2];
    unsigned short x4, x6, x8;
    unsigned char padA[2];
    void *dest;
    short x10;
    unsigned char pad12[2];
} BattleHitRequest;
extern BattleHitRequest D_800F4D2C[16];

#endif
