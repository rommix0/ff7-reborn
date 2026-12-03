/* MAGIC/*.BIN: what the effect files use of BATTLE.X, which is loaded while they run. Each file is loaded at 0x801B0000;
 * BATTLE.X calls its entry with the targets (a bit each) and the attacker. An effect is tasks: battle_task_start puts a
 * function in one of the 100 slots of D_80162978, each runs once a battle frame (D_8015169C the one running) and ends by
 * setting its record's state to -1. Each file sees a slot's other 30 bytes through its own struct. */

#ifndef MAGIC_H
#define MAGIC_H

#include "../overlay/battlex.h"

extern short D_8015169C;       /* the effect task running */
extern short D_80162080;       /* how many effect tasks run */
extern volatile unsigned char D_80062D98; /* set while the battle is paused: tasks hold still */
extern BattleNode D_800FA63C;  /* the camera */
extern short D_80151774;       /* the action's targets, a bit each */
/* The stage's far colour: fog and fades go to it. BATTLE.X's three bytes; files the game addressed from one base view
 * them as a record (FOG in their heads); club2, trainn and triangle index them as a real array (through a cast GCC
 * schedules their stores differently) and say FAR_COLOUR_ARRAY. */
#ifdef FAR_COLOUR_ARRAY
extern unsigned char D_800F5B70[3];
#else
extern unsigned char D_800F5B70, D_800F5B71, D_800F5B72;
#endif
extern struct {
    short v;
} D_800F5B74;                  /* how far the stage fades to it (a struct: the game reloads it after a store) */

/* the exe's libraries (libgte, libgpu, libc) */
int rand(void);
int rsin(int a);
int rcos(int a);
int ratan2(int y, int x);
int SquareRoot0(int a);
int SquareRoot12(int a);
void SetFarColor(int r, int g, int b);
void SetGeomOffset(int x, int y);
void ReadGeomOffset(long *x, long *y);
long ReadGeomScreen(void);
void SetRotMatrix(MATRIX *m);
void SetTransMatrix(MATRIX *m);
void RotMatrixYXZ(SVECTOR *r, MATRIX *m);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *RotMatrixZYX(SVECTOR *r, MATRIX *m);
MATRIX *RotMatrixX(long r, MATRIX *m);
MATRIX *RotMatrixY(long r, MATRIX *m);
MATRIX *RotMatrixZ(long r, MATRIX *m);
MATRIX *ScaleMatrix(MATRIX *m, VECTOR *v);
MATRIX *TransposeMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *CompMatrix(MATRIX *m0, MATRIX *m1, MATRIX *m2);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
MATRIX *MulMatrix2(MATRIX *m0, MATRIX *m1);
VECTOR *ApplyMatrix(MATRIX *m, SVECTOR *v0, VECTOR *v1);
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
VECTOR *ApplyRotMatrix(SVECTOR *v0, VECTOR *v1);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
SVECTOR *RotTransSV(SVECTOR *v0, SVECTOR *v1, long *flag);
long RotTransPers(SVECTOR *v0, long *sxy, long *p, long *flag);
long RotTransPers3(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, long *sxy0, long *sxy1, long *sxy2, long *p, long *flag);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int VectorNormalS(VECTOR *v0, SVECTOR *v1);
void VectorNormalSS(SVECTOR *v0, SVECTOR *v1);
void OuterProduct0(VECTOR *v0, VECTOR *v1, VECTOR *v2);
void OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
void DpqColor(void *v0, long p, void *v1);
void gteMIMefunc(SVECTOR *otp, SVECTOR *dfp, long n, long p);
unsigned short GetClut(int x, int y);
void AddPrims(void *ot, void *p0, void *p1);
void CatPrim(void *p0, void *p1);
void SetTile1(void *p);
void SetLineG2(void *p);

/* BATTLE.X. Sprite sets and sprites go by void *: each file views their records its own way (a colour word or bytes). */
int battle_task_start(void (*fn)(void));
int battle_task60_start(void (*fn)(void));
void battle_wait_flag(void);
unsigned int *battle_draw_part(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p);
void *battle_draw_sprite_set(void *set, unsigned int *ot, int shift, void *p);
void *battle_draw_sprite(void *s, unsigned int *ot, int shift, void *p);
void battle_start_sprite(SVECTOR *pos, short x, short y);
void battle_add_draw_mode(void *ot, unsigned short tpage);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_queue_load_image(RECT *rect, void *p);
unsigned int gte_read_ctrl(int reg);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
MATRIX *battle_place_under_camera(SVECTOR *pos, int dist, MATRIX *m);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_matrix_relative(MATRIX *a, MATRIX *b, MATRIX *out);
void battle_square_matrix(MATRIX *m);
void battle_bone_position(int actor, int bone, SVECTOR *out);
void battle_each_target(int mask, int arg, int every, void (*fn)(int target, int arg));
int battle_count_targets(int mask);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
int battle_effect_size(int actor);
void battle_actor_ready(unsigned char actor);
void battle_start_actor_flipbook(int actor, int kind, int scale);
void battle_effect_at_bone(int actor, int effect);
void battle_effect_at_point(SVECTOR *at, int effect, int y);
void battle_play_effect_at_actor(int id, int actor, int pan);
void battle_trail(int bone, int length, unsigned int rgb, int fade, int frames);
void battle_ease_start(int to, int n);
void battle_fade_in(int n);
void battle_fade_out(int n);
void *battle_flash_view(int r, int g, int b);
void battle_sound(int first, ...);
int battle_pan_of(SVECTOR *v);
int battle_pan_of_targets(int mask);
void battle_queue_target_hit(int target);

#endif
