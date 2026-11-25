/* MAGIC/*.BIN: what the effect files use of BATTLE.X, which is loaded while they run. Each file is loaded at 0x801B0000;
 * BATTLE.X calls its entry with the targets (a bit each) and the attacker. An effect is tasks: battle_task_start puts a
 * function in one of the 100 slots of D_80162978, each runs once a battle frame (D_8015169C the one running) and ends by
 * setting its record's state to -1. Each file sees a slot's other 30 bytes through its own struct. */

#ifndef MAGIC_H
#define MAGIC_H

#include "../overlay/battlex.h"

extern short D_8015169C;       /* the effect task running */
extern short D_80162080;       /* how many effect tasks run */
extern unsigned char D_80062D98; /* set while the battle is paused: tasks hold still */
extern BattleNode D_800FA63C;  /* the camera */
extern short D_80151774;       /* the action's targets, a bit each */

void SetFarColor(int r, int g, int b);
void RotMatrixYXZ(SVECTOR *r, MATRIX *m);
void SetRotMatrix(MATRIX *m);
void SetTransMatrix(MATRIX *m);
MATRIX *ScaleMatrix(MATRIX *m, VECTOR *v);
MATRIX *CompMatrix(MATRIX *m0, MATRIX *m1, MATRIX *m2);

int battle_task_start(void (*fn)(void));
unsigned int *battle_draw_part(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p);
void battle_bone_position(int actor, int bone, SVECTOR *out);
void battle_each_target(int mask, int arg, int every, void (*fn)(int target, int arg));
int battle_effect_size(int actor);
void battle_sound(int first, ...);
int battle_pan_of_targets(int mask);
void battle_queue_target_hit(int target);

#endif
