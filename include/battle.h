/* BATTLE.X's globals that BATINI.X (the battle's setup) and BATRES.X (its results) both read, and the types BATTLE.X
 * itself uses for them (src/overlay/battlex.h). */

#ifndef BATTLE_H
#define BATTLE_H

#include "main.h"

/* An actor (0x68 bytes): the party's three, then the enemies. */
typedef struct {
    unsigned int status; /* 1 dead, 0x4001 out of the fight, 0x10 Sadness, 0x20 Fury */
    unsigned int flags4; /* 2 and 0x40 the side and row, 8 a party member, 0x10 no counters, 0x2000 hit this turn */
    signed char present; /* -1 for an empty place; a member's character id, an enemy's record */
    unsigned char level;
    unsigned char padA;
    unsigned char xB; /* the element affinity sub_800AE764 found, 3 none */
    unsigned char xC; /* an enemy's number among its kind */
    unsigned char attack, mattack, defense_pct;
    unsigned char x10, x11, x12, x13;
    unsigned char dex, luck, state16;
    unsigned char x17; /* the covered actor's xC, 0xFF none */
    unsigned short x18; /* the targets of an AI's last pick */
    unsigned short x1A, x1C, x1E; /* the bit of the actor that hit it last, by kind of hit */
    unsigned short defense, mdefense;
    unsigned short id; /* an enemy's ID */
    unsigned short x26; /* elements, ORed into affinity 6 */
    unsigned short mp, max_mp;
    unsigned int hp, max_hp;
    unsigned char pad34[0x10];
    unsigned int x44; /* the statuses as last seen by the status update */
    unsigned char pad48[4];
    unsigned char x4C, x4D, row, x4F;
    unsigned short x50, x52; /* the gil an enemy gives on death, the item (0xFFFF none) */
    unsigned short x54; /* elements, ORed into affinity 5 */
    unsigned char x56;
    unsigned char pad57;
    int gil, exp;
    unsigned char pad60[8];
} BattleActor;

/* BATTLE.X's state at 0x800F83A4, its actors from 0x3C. */
typedef struct {
    unsigned char x0, x1; /* the command and choice running */
    unsigned char x2, x3; /* x2 swapped with the save's D_8009D288[] */
    unsigned char layout;
    unsigned char pad5[2];
    unsigned char x7; /* Vincent's form */
    unsigned char pad8[2];
    unsigned short present; /* the places with an actor, a bit each */
    unsigned short xC, xE, x10, x12, x14, x16; /* the masks an AI script sees: itself, its side, the other side.. */
    unsigned short party; /* the members, a bit each */
    unsigned short enemies;
    unsigned short x1C; /* present & D_8016375A */
    unsigned char pad1E[4];
    unsigned short outcome; /* how the battle ended, read by res_finish */
    unsigned short x24;
    unsigned char pad26[2];
    unsigned short id; /* the battle */
    unsigned short x2A;
    unsigned short flags; /* 4 a battle in stages, 0x10 Cloud learns all his limits, 0x20 no results screens */
    unsigned short x2E; /* 4: hit kind 5, not 4 */
    unsigned short stage;
    unsigned char pad32[2];
    unsigned int x34; /* the text arguments' buffer */
    unsigned int x38; /* the gil, copied in for the AI */
    BattleActor actors[10];
} BattleState;
extern BattleState battle;

/* A place's battle record (0x44 bytes, 0x800F5BB8), then the members' and their extras. */
typedef struct {
    unsigned short x0; /* the ATB speed */
    unsigned short speed; /* added to atb each frame, 0 while stopped */
    unsigned short atb;
    short x6; /* HP per tick: + Regen, - Poison */
    unsigned short x8;
    unsigned short xA; /* the step 0x22/0x44/0x88 */
    unsigned char xC; /* the actor that replaced this one, 0xFF none */
    unsigned char special;
    unsigned char xE; /* bits 0-3 command kinds to re-check; 0x20/0x40/0x80 magic/summon/E.Skill unusable */
    unsigned char xF;
    unsigned char x10[16]; /* status timers; [2] 0xFF with the accessory that gives 0x200000 */
    signed char x20[8]; /* percentages added to stats, -100 to 100 */
    unsigned char reflects; /* reflections left before Reflect goes */
    unsigned char flags1; /* 2, 4 a counter, 8, 0x20 hit once; 0x11 drops nothing */
    unsigned char x2A; /* turn count */
    unsigned char x2B;
    int hp_change, mp_change; /* queued, negative to heal */
    unsigned int x34; /* statuses */
    struct BattleEnemy *enemy;
    unsigned short hp, mp;
    unsigned char pad40[4];
} BattleSlot;

typedef struct {
    Character *character;
    unsigned char uses; /* of the limit level's limits */
    unsigned char limit_level; /* 0-3, 0xFF none */
    unsigned char x6; /* the enemy the member manipulates, 0 none */
    unsigned char kills;
    unsigned short limit_bar, limit_bar2;
    unsigned short mp, hp;
    unsigned short max_mp, max_hp;
    unsigned short mp_cap, hp_cap;
    unsigned short pending[2]; /* an action run with the next command, 0xFFFF none */
    unsigned int limit_need;
    unsigned int statuses; /* from the accessory */
    unsigned int materia, materia2; /* res_finish ORs their difference into kind 7 materia */
    unsigned char pad2C[8];
} BattleMember;

typedef struct {
    unsigned char weapon0, weapon1, weapon2, hit, crit;
    unsigned char weapon7; /* the crit bonus */
    unsigned char pad6[2];
    unsigned short x8[3];
    unsigned short elements, x10, x12;
    unsigned int statuses;
} BattleExtra;

/* A scene's enemy record as BATTLE.X keeps it (0xB8 bytes). */
typedef struct BattleEnemy {
    unsigned char pad0[0x20];
    unsigned char level, dex, luck, defense_pct, attack, defense, mattack, mdefense;
    unsigned char elements[8], element_rates[8]; /* element 0xFF none; the affinity each has */
    unsigned char pad38[0x50];
    unsigned char rates[4]; /* steal (0x80) or drop (0), and a chance in 64 */
    unsigned short items[4];
    unsigned short attacks[3];
    unsigned short x9A; /* bit 0: Berserk doesn't take over */
    unsigned short mp;
    unsigned short ap;
    unsigned short morph; /* the item Morph turns it into, 0xFFFF none */
    unsigned char xA2;
    unsigned char padA3;
    unsigned int hp;
    int exp, gil;
    unsigned int immune;
    unsigned char padB4[4];
} BattleEnemy;

/* An attack's record (0x1C bytes): the scene's, KERNEL.BIN's and the limits'. */
typedef struct {
    unsigned char x0, x1, x2, x3;
    unsigned short mp;
    short x6;
    unsigned short camera[2]; /* one target, all */
    unsigned char targets;
    unsigned char xD, xE, xF;
    unsigned char x10, x11, x12, x13;
    unsigned int x14;
    unsigned short x18, x1A;
} BattleAttack;

/* The scene's own records as SCENE.BIN has them (0x8016360C), and after them a record per place (0x801636B8). */
typedef struct {
    short x, y, z;
} BattleVec;

/* A camera: where it is and what it looks at. */
typedef struct {
    BattleVec eye, target;
} BattleCamera;

typedef struct {
    unsigned short area, next, escape;
    unsigned char pad6[2];
    unsigned short battles[4];
    unsigned short flags;
    unsigned char layout, camera;
} BattleSetup;

typedef struct {
    short id; /* -1 for none */
    short x, y, z;
    short row; /* an index into the enemies */
    unsigned short cover;
    unsigned int flags;
} BattleFormation;

typedef struct {
    signed char id;
    unsigned char x1; /* the actor's idle script */
    unsigned char x2, x3; /* counters a status sets (0xFF none) */
    unsigned char x4, x5;
    unsigned short x6; /* 1 the back row */
    unsigned int x8, xC; /* x8 statuses */
} BattlePlace;

/* BATTLE.X reaches the records and its copy of the scene, and the scene and the places, as one object each
 * (src/overlay/battlex.h); the other overlays see them apart. */
#ifndef BATTLE_X
extern struct {
    BattleSlot slots[10];
    BattleMember members[3];
    BattleExtra extra[3];
} units;

/* BATTLE.X's copy of the scene at 0x800F5F44, and what follows it. */
extern struct {
    BattleEnemy enemies[3];
    BattleAttack attacks[32];
    unsigned short attack_ids[32];
    unsigned char names[32][32];
    unsigned char pad9E8[0x278];
    unsigned char setup_ai[0x200];
    unsigned char enemy_ai[0x1000];
    unsigned char pad1E60[0x24];
    unsigned short type; /* the battle type, from the setup's layout */
    unsigned char pad1E86[2];
    unsigned short left; /* enemies that have left the battle, from bit 4 */
    unsigned char pad1E8A[4];
    unsigned short given; /* members whose HP and MP res_store_party is given */
} battle_data;

extern struct {
    short enemy_ids[4];
    BattleSetup setup;
    BattleCamera cameras[4];
    BattleFormation formation[6];
} scene;

extern BattlePlace places[10];
#endif

/* The enemies' HP kept between the stages of a battle. */
extern struct {
    unsigned int dead; /* enemies killed in earlier stages, six bits a stage */
    int stage;
    unsigned int hp[4][6];
} stage_hp;

/* The battle's copy of the inventory's items. */
typedef struct {
    unsigned short id;
    unsigned char count, kind, targets, pad5;
} BattleItem;
extern BattleItem battle_items[320];

#endif
