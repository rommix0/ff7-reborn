/* WORLD/WORLD.BIN, the world map: what its two objects share. world.c sets up, poses and draws the models through
 * world_figure.c's model code (FIELD.BIN's, field.c has the same types). */

#ifndef WORLD_H
#define WORLD_H

#include "common.h"
#include "main.h"
#include "prims.h"
#include "gte.h"

/* A figure (0x24 bytes): whether it is drawn, its handler (x01; the world map's 12 cuts it at the water), its bones,
 * parts and animations (at base + parts and base + anims), where it stands, how it turns, its face and scale, and
 * work, the bones' matrices (bone 0 the root). */
typedef struct Figure {
    unsigned char on;
    signed char x01;
    unsigned char nbones, nparts;
    unsigned char nanims;
    unsigned char rx, ry, rz;
    int x, y, z;
    unsigned char bcx;
    unsigned char face;
    short scale;
    unsigned short parts;
    unsigned short anims;
    char *base;
    char *work;
} Figure;
/* A figure's part (0x20 bytes): whether it is shown, its bone, its vertices' count (they follow a flag word at base),
 * how many primitives of each kind, its tables' offsets from base, and the primitives it builds (two buffers of size
 * bytes each). */
typedef struct Part {
    unsigned char visible, bone, nverts, x03;
    unsigned char n_gt4, n_gt3, n_ft4, n_ft3, n_f3, n_f4, n_g3, n_g4;
    short x0C;
    unsigned short polys, uvs, texinfo, flags, size;
    char *base;
    char *prims;
} Part;
/* A figure's animation (0x10 bytes): nframes frames of `groups` groups of `count` shorts at base + ofs_a, and n_b
 * shorts at base + ofs_b (fixed), after a flag word at base. */
typedef struct Anim {
    unsigned short nframes;
    char x02;
    unsigned char groups, n_b;
    char x05;
    unsigned short ofs_a, ofs_b;
    unsigned short x0A;
    char *base;
} Anim;

/* [0]: which of the parts' two primitive buffers is built (FIELD's D_800DF114); [1] set to 12 each frame. An array:
 * world_tint_model keeps its address in a register, as a scalar it doesn't match. */
extern unsigned char D_800C752C[2];
extern unsigned int *D_800C7530; /* the ordering table the figures go in (D_800DF118) */

char *world_setup_figure_prims(Figure *m, char *work, int variant);
char *world_setup_part_prims(Part *p, char *prims, int relocate, int variant);
void world_load_tex_images(char *block);
void world_draw_figure(Figure *m);
void world_project_part(Part *p);
void world_pose_figure(Figure *m, MATRIX *root, int anim, int frame);
void world_scale_figure(Figure *m, short scale, int force);
void world_scale_part(Part *p, short scale, int force);
void world_scale_anim(Anim *q, short scale, int force);
int world_tint_figure(Figure *m, unsigned char *b);
void world_tint_part(Part *p, short x, short y, short z);
int world_bake_figure_light(Figure *m, unsigned char *b);
void world_bake_part_light(Part *p, int force);
void world_set_part_semitrans(Part *part, int on);
int world_fx_reflect(Figure *model, unsigned char *cmd);
void world_draw_part_reflected(Part *part, SVECTOR *plane, MATRIX *turn, MATRIX *view);
int world_light_figure(Figure *m, unsigned char *b);
void world_light_part_prims(Part *p);
int world_figure_work_size(Figure *m);

#endif
