/* BATTLE/BATTLE.X, code 0x800B30E4-0x800D84F8, rodata 0x800A05BC-0x800A0DD4. */

#include "common.h"
#include "main.h"
#include "prims.h"
#include "battlex.h"
#ifdef NATIVE
#include <stdarg.h>
#endif

/* The party's model files, read one after another: the first one's file, then each member's slot and the next
 * one's file. */
typedef struct {
    short slot;
    short next; /* 0xC8: none */
} BattleMemberLoad;

/* A 12-byte record per enemy (D_800F7DF4.enemy). */
typedef struct {
    short model; /* which of the enemy models, into D_800F8384 */
    short x, y, z;
    unsigned int flags; /* 1, 4 */
} BattleEnemyModel;

/* The model files (the party's three, the enemies' three, the shared one, ...). */
extern BattleModelFile *D_800F8384[10];

/* The enemies' models: how many, their files (enemy id + 0x14, -1 none), and each enemy's. */
extern struct {
    unsigned char count;
    int ids[3];
    unsigned char enemies; /* 0x800F7E04 */
    BattleEnemyModel enemy[6]; /* 0x800F7E08 */
} D_800F7DF4;

/* The camera: its matrix, its eye (rot) and the point it looks at (pos). */
extern BattleNode D_800FA63C;

/* An 8-byte record per actor hit (D_80163CC0, D_800F9774 of them): its place, its flags and a value for its record. */
typedef struct {
    unsigned char place;
    unsigned char x1;
    unsigned short flags;
    int x4;
} BattleActorFlags;
extern BattleActorFlags D_80163CC0[78];


/* A file as loaded, LZS sections: a count, then each section's offset from the file's start (the stage
 * D_801590E4, the effect module at 0x801B0000; bit 31 of an offset draws that section semi-transparent). */
typedef struct {
    int count;
    int offsets[0];
} BattleSections;
extern BattleSections D_801590E4;

/* An actor's weapon (0x40 bytes, D_800FA6D8): its animation's place, and a skeleton like the body's with one part. */
typedef struct {
    int anim_pos;
    void *parts[1];
    BattleNode bones[1];
    short x3C; /* the animation's argument; the bones, indexed up to it */
    unsigned char part_flags[1];
    unsigned char pad3F;
} BattleWeapon;
extern BattleWeapon D_800FA6D8[10];

extern short D_80163B44[2]; /* counters */

/* The camera's eye and the point it looks at. */
extern BattleVec D_80158D00, D_801031E8;

extern short D_80162080; /* the effect tasks running */

/* The battle's message queue (64 entries of 6 bytes; id -1 free). */
typedef struct {
    short id;
    short sound; /* set: play 0x2D7 as it shows */
    unsigned char delay, frames;
} BattleMessage;
extern BattleMessage D_800F9DA8[64];


/* The models the effects draw. */
extern BattleDraw D_800F14D0, D_800F1698, D_800F1904, D_800F197C;


/* The party's model files, read one after another: the first one's file, then each member's slot and the next
 * one's file (0xC8 none). */
typedef struct {
    short first;
    BattleMemberLoad m[3];
} BattlePartyLoad;
extern BattlePartyLoad D_800FA9C4;

extern short D_801516A0;
extern unsigned int D_800F9F28[4]; /* the statuses shown */
extern BattleNode D_800F8158[10]; /* the stage's entries; [0] the camera's root */
extern BattleVec D_80163C80[10]; /* the actors' home places */
extern unsigned char D_80163784[10]; /* the actors' idle scripts */
extern unsigned char D_801517F0[0x4E]; /* by hit: the actor */

/* By hit (12 bytes): what the hit task shows. */
typedef struct {
    unsigned short x0, x2;
    short x4, x6;
    unsigned short x8;
    short xA;
} BattleTaskInit;
extern BattleTaskInit D_800F99EC[];

extern short D_80151774; /* the targets, a bit each */
extern short D_800F836C, D_80161DE8, D_80163608, D_800FA69C; /* actors with a hit flag bit, a bit each */
extern unsigned char D_80062D99;
extern short D_800F198C;
extern short D_80151778[3]; /* the targets' middle */
extern unsigned char D_80166F68[];
extern short D_80166F70, D_80166F60, D_80166F5C; /* the menu's dim colour */
extern unsigned short D_800F8CF4[][3][16]; /* the palettes as loaded */
extern unsigned short D_80158D0C[][3][16]; /* faded */
/* A value an ease task moves (the game reloads it after storing it, as a struct's field: likely a member of a bigger
 * struct). */
extern struct {
    short v;
} D_800F5B74;

extern int D_801031E4;
extern short D_80162084;
extern unsigned char D_800F9F34;
extern unsigned char D_800FA670;
extern unsigned char D_800FA6A0;
extern volatile short D_80095DD4;
extern unsigned char D_80163C7C; /* the setup's step */
extern unsigned char D_801635FC;
extern unsigned char D_801518DC;
extern unsigned char D_80166F64;
extern unsigned char D_80163F30;
extern unsigned char D_801590E0;
extern unsigned char D_800F7ED4;
extern unsigned char D_800F9D9C;
extern unsigned char D_800F9D98;
extern unsigned char D_80162094;
extern DiscFile D_800E7D50[]; /* the attack cameras, CAMDAT0..2 */
extern DiscFile D_800E7D98[]; /* the stages, by location */
extern unsigned char D_800FA6D0;
extern DiscFile D_800E8050[]; /* the enemies' model files, by enemy id */
extern int D_800F7DF8;
extern int D_800F7E00;
extern int D_800F7DFC;
extern unsigned char D_80130200[];
extern DiscFile D_800E8068[];
extern unsigned char D_80103200[];
extern unsigned char D_800EA50C[];
extern unsigned char D_800F9D94;
extern unsigned char D_80162974;
extern unsigned char D_800F837C;
extern unsigned char D_801031E0;
extern unsigned char D_801620A0;
extern unsigned char D_80163B38;
extern unsigned char D_801590CC;
extern unsigned char D_800FA6D4;
extern unsigned char D_801517C4;
extern unsigned char D_801620A4;
extern unsigned char D_800FAFDC;
extern unsigned char D_801590D8;
extern unsigned char D_80166F58;
extern unsigned char D_800F8380;
extern unsigned char D_800F8374;
extern unsigned char D_80163B3C;
extern short D_80163B46;
extern unsigned char D_800F5B70;
extern unsigned char D_800F5B71;
extern unsigned char D_800F5B72;
extern unsigned char D_800F5B73;
extern BattleVec D_800E8E84[][3]; /* the party's scene.places, by layout */
extern short D_800E8F94[][3]; /* and facings */
extern struct {
    unsigned short x0; /* 0x3D6: the party faces straight ahead */
} D_800707BC;
extern BattleVec D_800E8F28[][2]; /* two members */
extern short D_800E8FCC[][2]; /* and their facings */
extern unsigned char D_800F9980; /* the party's size */
extern unsigned char D_80163F34[3][0x100C]; /* the party's weapon models */
extern unsigned char D_80163788[6];
typedef struct {
    short count;
    unsigned char x2[0x3E];
} Battle40;
extern Battle40 D_800FA714[10];
extern short D_801590D0; /* the task running */

/* Starts the tasks an actor's flags ask for: 2 fades its colour out, 4 back in. */
#define TASK (*(int *)0x1F800000)
/* The actor a task works on, kept in the scratchpad. */
#define ACTOR (*(int *)0x1F800008)
extern unsigned char D_800F9774;
extern unsigned char D_801517BC;
extern unsigned char D_800FAFE0;
extern unsigned char D_800F99E8;
extern unsigned char D_80161EEC;
extern unsigned char D_801031F0;
extern unsigned char D_80162090;
extern unsigned short D_801517B4;
extern unsigned short D_80162088;
extern unsigned char D_80062D98;
extern unsigned char D_801516F4;
extern volatile unsigned int D_8009D268; /* the countdown (main.c's), drawn while scene.x15E has bit 2 */
extern int D_800FA9B8;
extern int D_80158D08;
extern unsigned short D_80151694;
extern short D_800F8370;
extern MATRIX D_800FA958; /* the camera's matrix */
extern unsigned short D_800FA6B8;
extern unsigned short D_80163B80;
extern unsigned char D_800F8CF0;
extern unsigned char D_800F8378;
extern unsigned char D_800F8364;
extern unsigned short D_800FAFE8;
extern DiscFile D_800E8C90[];
extern BattleNode D_80163A9C[3];
extern SVECTOR D_800E7D08; /* the origin */
extern void *D_8016209C;                                 /* the stage's section 1 */

#define SECTION1 ((char *)&D_801590E4 + (D_801590E4.offsets[1] & 0x7FFFFFFF))
#define DRAW_ARGS ((BattleDraw *)0x1F800320)
/* Single GTE steps straight from a pointer's register (field.c's), the NATIVE forms on the PC's GTE. */
#ifdef NATIVE
#define gte_SetRotMatrix_r(r) gte_SetRotMatrix(r)
#define gte_SetTransMatrix_r(r) gte_SetTransMatrix(r)
#define gte_ldv0_r(v) gte_ldv0(v)
#define gte_ldclmv_r(m) gte_ldclmv(m)
#define gte_stclmv_r(m) gte_stclmv(m)
#define gte_stlvnl_r(v) gte_stlvnl(v)
#else
#define gte_SetRotMatrix_r(r)                                                                                          \
    __asm__ volatile("lw $12, 0(%0)\n"                                                                                 \
                     "lw $13, 4(%0)\n"                                                                                 \
                     "ctc2 $12, $0\n"                                                                                  \
                     "ctc2 $13, $1\n"                                                                                  \
                     "lw $12, 8(%0)\n"                                                                                 \
                     "lw $13, 12(%0)\n"                                                                                \
                     "lw $14, 16(%0)\n"                                                                                \
                     "ctc2 $12, $2\n"                                                                                  \
                     "ctc2 $13, $3\n"                                                                                  \
                     "ctc2 $14, $4"                                                                                    \
                     :                                                                                                 \
                     : "r"(r)                                                                                          \
                     : "$12", "$13", "$14")
#define gte_SetTransMatrix_r(r)                                                                                        \
    __asm__ volatile("lw $12, 20(%0)\n"                                                                                \
                     "lw $13, 24(%0)\n"                                                                                \
                     "ctc2 $12, $5\n"                                                                                  \
                     "lw $14, 28(%0)\n"                                                                                \
                     "ctc2 $13, $6\n"                                                                                  \
                     "ctc2 $14, $7"                                                                                    \
                     :                                                                                                 \
                     : "r"(r)                                                                                          \
                     : "$12", "$13", "$14")
#define gte_ldv0_r(v) __asm__ volatile("lwc2 $0, 0(%0)\nlwc2 $1, 4(%0)" : : "r"(v))
#define gte_ldclmv_r(m)                                                                                                \
    __asm__ volatile("lhu $12, 0(%0)\n"                                                                                \
                     "lhu $13, 6(%0)\n"                                                                                \
                     "lhu $14, 12(%0)\n"                                                                               \
                     "mtc2 $12, $9\n"                                                                                  \
                     "mtc2 $13, $10\n"                                                                                 \
                     "mtc2 $14, $11"                                                                                   \
                     :                                                                                                 \
                     : "r"(m)                                                                                          \
                     : "$12", "$13", "$14")
#define gte_stclmv_r(m)                                                                                                \
    __asm__ volatile("mfc2 $12, $9\n"                                                                                  \
                     "mfc2 $13, $10\n"                                                                                 \
                     "mfc2 $14, $11\n"                                                                                 \
                     "sh $12, 0(%0)\n"                                                                                 \
                     "sh $13, 6(%0)\n"                                                                                 \
                     "sh $14, 12(%0)"                                                                                  \
                     :                                                                                                 \
                     : "r"(m)                                                                                          \
                     : "$12", "$13", "$14", "memory")
#define gte_stlvnl_r(v) __asm__ volatile("swc2 $25, 0(%0)\nswc2 $26, 4(%0)\nswc2 $27, 8(%0)" : : "r"(v) : "memory")
#endif
/* The scratchpad's scale vector for battle_scale_set_matrix, its words one by one. */
#define SCALE ((VECTOR *)0x1F800000)
#define SCALE_X (*(int *)0x1F800000)
#define SCALE_Y (*(int *)0x1F800004)
#define SCALE_Z (*(int *)0x1F800008)
#define SCALE_PAD (*(int *)0x1F80000C)
extern unsigned char D_800EA294[]; /* the shadow's model */
/* The scratchpad's parent and its copy, as battle_node_under_parent has them. */
typedef struct {
    MATRIX *parent;
    MATRIX m;
} BattleNodeScratch;
#define NODE_SCRATCH ((BattleNodeScratch *)0x1F800020)
extern int D_800E8DF8[34];                  /* the offsets of the Ultima Weapon's colour triples in it */
extern unsigned short D_800E8E80;
extern unsigned short D_800E8E82;

/* A colour word made grey from its blue, then tinted by mask. */
#define GREY(c, mask) (((c) & 0xFFFF0000 | ((c) & 0xFF0000) >> 8 | ((c) & 0xFF0000) >> 16) & (mask))
#define EFFECT_FILE ((BattleSections *)0x801B0000) /* the effect module */
extern unsigned char D_801590DC;
extern short D_8015184C[4][7];
extern short D_801518AC[4][7];
extern SVECTOR D_800E7D10;
extern VECTOR D_800E7D20; /* the camera node's scale */
extern int D_80083338;
extern SoundCommand D_800F4AD0;
/* A 0x18-byte record (D_800FA9D0). */
typedef struct {
    unsigned char x0, x1, x2, x3;
    short x4;
    unsigned char pad6[6];
    signed char xC;
    unsigned char padD[0xB];
} BattleRec18;
extern void *D_800F4AF4;
extern void *D_800F4AF8;
extern void (*D_80161EF0[100])(void);
extern short D_8015169C;
extern void (*D_80163B48[10])(void);
extern unsigned short D_80163B7C;
extern void (*D_80163B84[60])(void);
extern unsigned short D_80163C78;
extern short D_801590D4;
/* A camera task (40 bytes, 16 at D_800F7ED8, the one running D_800F8360): an ease of a channel from a point to
 * another over n frames, or a channel following an actor's bone for n frames. */
typedef union {
    struct {
        short state; /* -1 ended */
        short phase; /* 0 not started */
        short n;     /* frames left */
        short to[3], from[3];
        short ch;
        short step[3]; /* a straight ease's step a frame, in 16ths */
        short total;
        short x1C;
        short frame;
    } e;
    struct {
        short state, phase, n;
        short dz, actor, bone, ch, dx;
        int dy; /* the script stores a word, the task reads its low half */
        short x14, x16;
        unsigned char turn; /* the offset turns with the actor */
    } f;
    struct {
        short state, phase, n;
        short dy, step, radius, angle, grow;
        short x10[4];
        unsigned char ch;
    } c; /* circling the target */
    unsigned char size[40];
} CamTask;
extern void (*D_800FA978[16])(void);
extern CamTask D_800F7ED8[];
extern unsigned short D_800FA9BC;
extern short D_800F8360;
/* A camera channel's script state (14 bytes): the eye's three at D_80151844, the target's at D_801518A4. */
typedef struct {
    short x, y, z;
    short x6;
    unsigned short pc;
    unsigned short xA; /* a wait */
    unsigned char xC; /* the eye's offsets turn with the actor; the target eases in a straight line */
    unsigned char xD; /* the eye eases in a straight line */
} CamChannel;
extern CamChannel D_80151844[];
extern CamChannel D_801518A4[];

/* The scratchpad words the camera code uses, as scalars: the game reads them as such (struct refs would make GCC
 * reload them after stores to the channels). */
#define CAM_X (*(int *)0x1F800000)
#define CAM_Y (*(int *)0x1F800004)
#define CAM_Z (*(int *)0x1F800008)
#define CAM_W (*(int *)0x1F80000C) /* an actor or a frame count */
#define CAM_BONE (*(int *)0x1F800014)
#define CAM_CH (*(int *)0x1F800018)
extern unsigned char D_800F4B00;
#define CAM_ACTOR (*(int *)0x1F800010)
#define CAM_ACTOR2 (*(int *)0x1F80001C)
/* A camera script's run, in the scratchpad. */
typedef struct {
    unsigned char running;
    unsigned char op;
    unsigned char pad2[2];
    unsigned char *script;
    short x8; /* the target script's task, the eye's distance */
    short xA; /* the eye's angle */
} CamRun;
#define CAM_RUN ((CamRun *)0x1F800020)
extern unsigned char **D_801A0000; /* the attack cameras' file: the eye scripts */
extern unsigned char **D_801A0004; /* the target scripts */
extern unsigned char **D_801A0008; /* camera -3's eye scripts */
extern unsigned char **D_801A000C; /* camera -3's target scripts */
extern unsigned char *D_800E9E5C[]; /* the openings' eye scripts */
extern unsigned char *D_800E9FF8[]; /* the openings' target scripts */
extern unsigned char D_800EA194[]; /* the held camera's eye script */
extern unsigned char D_800EA198[]; /* the held camera's target script */
extern short D_800F3896;
/* The next byte of channel ch's eye script. */
#define EYE_BYTE(ch) (run->script[D_80151844[ch].pc++])
/* The next byte of channel ch's target script. */
#define TARGET_BYTE(ch) (run->script[D_801518A4[ch].pc++])
#define RENDER_ARGS ((BattleDraw *)0x1F800020)
/* The scratchpad as the 2D marks use it. */
typedef struct {
    long p;   /* RotAverage4's p, then a temporary */
    long pad4;
    long flag;
    long padC;
    int clip_x, clip_y; /* set when a mark was widened to its least size */
} MarkScratch;
#define MARK_SCRATCH ((MarkScratch *)0x1F800000)
extern unsigned char D_800EA470[];
extern unsigned char D_800F38A0;
extern unsigned char D_80158CFC;
extern struct {
    unsigned char turn, x28, x29, x2A;
} D_800EA19C[];
extern MATRIX D_800E7D30; /* the identity, its translation (D_800E7D44) set to the mark's place */
extern SVECTOR D_800EA1C8[4];
extern short *D_800F4B04;
extern unsigned char D_800EA1E8[4];
extern unsigned short D_800EA1EC;
extern short *D_800F4B08;
extern short D_800F4B0C[4];
extern unsigned char D_800F4B10;
extern unsigned char D_800F4B12;
extern SVECTOR D_800EA1F0[2][4];
extern unsigned char D_800EA230[];
/* The scratchpad as battle_popup_task uses it. */
typedef struct {
    int bone;
    short sx, sy;
    long p, flag;
    long z;
} PopScratch;
#define POP_SCRATCH ((PopScratch *)0x1F800000)
extern short D_800F4B14[4];
extern short D_800EA23A[];
extern unsigned char D_800EA258[4];
extern unsigned char D_800EA25C[4];
extern unsigned char D_800EA260[4];
extern struct {
    BattleNode stars[256];
    unsigned char pad3400[0x400];
    unsigned char x3800[256][2];
} D_8015E1E8;
extern SVECTOR D_800EA264[4];
typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char r1, g1, b1, p1;
    short x1, y1;
} LINE_G2;
extern SVECTOR D_800EA284[2];
extern unsigned short D_800F9DA4;
extern unsigned char D_8009D7BD;
typedef struct TIM_IMAGE {
    unsigned int mode;
    RECT *crect;
    unsigned int *caddr;
    RECT *prect;
    unsigned int *paddr;
} TIM_IMAGE;
extern RECT D_800F4B1C;
extern RECT D_800F4B24;
/* The scratchpad as the fade uses it. */
typedef struct {
    unsigned char in[4];
    unsigned char out[4];
    short stp;
    unsigned char padA[2];
    int p;
} FadeScratch;

#ifdef NATIVE
#define gte_ldrgb_r(p) gte_write(6, *(unsigned int *)(p))
#define gte_lddp_m(x) gte_write(8, (x))
#define gte_dpcs() gte_cmd(0x780010)
#define gte_strgb2_r(p) (*(unsigned int *)(p) = gte_read(22))
#else
#define gte_ldrgb_r(p) __asm__ volatile("lwc2 $6, 0(%0)" : : "r"(p))
#define gte_lddp_m(x) __asm__ volatile("lw $12, %0\nnop\nmtc2 $12, $8" : : "m"(x) : "$12")
#define gte_dpcs() __asm__ volatile("nop\nnop\n.word 0x4A780010")
#define gte_strgb2_r(p) __asm__ volatile("swc2 $22, 0(%0)" : : "r"(p) : "memory")
#endif
extern unsigned char D_80151780[10];
extern unsigned char D_80162098;
extern BattleSections *D_800F57D0; /* actor 3's model */
extern unsigned char D_8009CBDC[];
extern unsigned short D_8015177A;
extern unsigned short D_8015177C;
extern unsigned char D_80163787;
extern short D_800EA4F4[12];
/* A skeleton as its file has it: a u16 count, a u16, then count + 1 of these. */
typedef struct {
    short parent;
    short length;
    int part; /* its part's offset in the section, bit 31: semi-transparent; 0 none */
} BattleSkelBone;
#define SKEL_I (*(int *)0x1F800000) /* the bone, kept in the scratchpad */
extern unsigned char D_800FA9C0;
extern short D_800EEB28[][8]; /* height curves, a step a frame */
/* What D_800F8384 points to for each actor: its model's animations as offsets from the record. */
typedef struct {
    unsigned char pad0[0xBC];
    int anims[52];
    int weapon_anims[52];
} BattleAnims;
extern int D_800F9984[10][8];
extern int D_801679BC[10][8];
extern void (*D_800EF9D8[])(int targets, unsigned char attacker); /* thrown items' effects */
extern void (*D_800EFFE0[])(int targets, unsigned char attacker);
extern signed char D_800FA9E8;
extern unsigned char D_80163A98;
/* The effects' entries by kind of action, each called with the targets and the attacker. */
typedef void (*BattleEffect)(int targets, unsigned char attacker);
extern BattleEffect D_800EFAF0[]; /* magic (2) */
extern BattleEffect D_800EFBC8[]; /* kind 13 */
extern BattleEffect D_800EFC28[]; /* kind 32 */
extern int *(*D_800EFEA0[])(int targets, unsigned char attacker); /* kind 20: hands back a set of animations */
#define ANIMS (*(int **)0x1F800000)
extern DiscFile D_800EEBB8[];
extern short D_800EF63C[];
extern short D_800EF6D8[];
extern short D_800EF5B0[];
extern short D_800EF8D8[];
extern short D_800EF6A8[];
extern short D_800EF838[];
extern short D_800EF6FC[];

#define LOAD(n) battle_read_module(D_800EEBB8[n].lba, D_800EEBB8[n].size)
/* A VRAM transfer the battle queues for the next frame (0x14 bytes): 0 LoadImage, 1 StoreImage, 2 MoveImage, 3
 * ClearImage to black. */
typedef struct {
    int kind;
    RECT *rect;
    void *p;
    int x, y;
} VramOp;
extern VramOp *D_800F01DC; /* the next free */
extern VramOp D_800F4BAC[];
extern int D_800F01E0;
extern RECT D_800F4B2C[8]; /* the palettes' rectangles, used in turn */
extern int D_800F01E4;
extern RECT D_800F4B6C[8]; /* the images' rectangles, used in turn */
/* A model battle_draw_sprite draws: +4 its brightness. */
typedef struct {
    unsigned char pad0[4];
    unsigned char x4;
} BattleSpriteRef;
extern BattleSpriteRef D_800F01E8;
extern MATRIX D_800F01F8;
extern BattleSpriteRef D_800F0218;
extern MATRIX D_800F0228;
/* A flipbook sprite as battle_draw_sprite_set draws it: +4 its frames. */
typedef struct {
    unsigned char pad0[4];
    int frames;
} BattleFlipbook;
extern BattleFlipbook *D_800F0B14[];
/* What battle_draw_sprite_set reads, in the scratchpad: the flipbook, the packet's code and colour, the frame, then a turn. */
typedef struct {
    BattleFlipbook *book;
    unsigned int code;
    unsigned short frame, x1A;
    MATRIX m;
} FlipbookJob;
#define FLIPBOOK ((FlipbookJob *)0x1F800000)
extern MATRIX D_800F10B8;
extern signed char *D_800F0C44[];
extern signed char *D_800F0F98[];

/* Single GTE moves and commands for the hand-written drawers' C; the NATIVE forms run them on the PC's GTE. */
#ifdef NATIVE
unsigned int gte_read_ctrl(int reg);
#define gte_mtc2(reg, v) gte_write(reg, (v))
#define gte_mfc2(reg) ((int)gte_read(reg))
#define gte_cfc2(reg) ((int)gte_read_ctrl(reg))
#define gte_rtpt() gte_cmd(0x280030)
#define gte_rtps() gte_cmd(0x180001)
#else
#define gte_mtc2(reg, v) __asm__ volatile("mtc2 %z0, $" #reg : : "rJ"(v))
#define gte_mfc2(reg)                                                                                                  \
    ({                                                                                                                 \
        int _v;                                                                                                        \
        __asm__ volatile("mfc2 %0, $" #reg "\nnop" : "=r"(_v));                                                        \
        _v;                                                                                                            \
    })
#define gte_cfc2(reg)                                                                                                  \
    ({                                                                                                                 \
        int _v;                                                                                                        \
        __asm__ volatile("cfc2 %0, $" #reg "\nnop" : "=r"(_v));                                                        \
        _v;                                                                                                            \
    })
#define gte_rtpt() __asm__ volatile("nop\nnop\n.word 0x4A280030")
#define gte_rtps() __asm__ volatile("nop\nnop\n.word 0x4A180001")
#endif
#ifdef NATIVE
#define gte_nclip() gte_cmd(0x1400006)
#define gte_avsz3() gte_cmd(0x158002D)
#define gte_avsz4() gte_cmd(0x168002E)
#define gte_dpcs() gte_cmd(0x780010)
#else
#define gte_nclip() __asm__ volatile("nop\nnop\n.word 0x4B400006")
#define gte_avsz3() __asm__ volatile("nop\nnop\n.word 0x4B58002D")
#define gte_avsz4() __asm__ volatile("nop\nnop\n.word 0x4B68002E")
#define gte_dpcs() __asm__ volatile("nop\nnop\n.word 0x4A780010")
#endif
/* A sprite of a set (20 bytes): flags (1 and 2 flip u and v, 0x100 semi-transparent, 0x200 the texture's size from
 * wh's high bytes), its corner (x and y, 13 bits each, in eighths), its texture's corner (u bits 0-7, v 16-23), the
 * page and CLUT, its size (w bits 0-7, h 16-23). */
typedef struct {
    unsigned int flags;
    unsigned int xy;
    unsigned int uv;
    unsigned int tpage_clut;
    unsigned int wh;
} BattleSetSprite;
/* A sprite as battle_draw_sprite draws it: its corner (x and y, 13 bits each, in eighths), its texture's corner and
 * size (u, v, w, h a byte each), the colour word and the CLUT and page. */
typedef struct {
    unsigned int xy;
    unsigned int uvwh;
    unsigned int rgbc;
    unsigned int tpage_clut;
} BattleSprite;
/* A set's frames, each a count and its sprites, one after another. */
typedef struct {
    short pad0;
    short count;
} BattleSpriteFrame;
typedef struct {
    unsigned char *data; /* the frames from +8 */
    unsigned int rgbc;
    unsigned short frame; /* 0x8000: add clut to the sprites' CLUTs */
    unsigned short clut;
} BattleSpriteSet;
extern int D_800F10D8;
extern int D_800F10DC;
extern int D_800F4CEC[16];
extern BattleTask *D_800F10E0; /* the music's fade */
extern BattleTask *D_800F10E4;
extern int D_800F10E8; /* which of D_800F4E6C's two the next frame's ends go in */
extern struct {
    SVECTOR a, b;
} D_800F4E6C[2]; /* the ends a frame and two frames ago */
extern unsigned char D_800F10EC[];
extern unsigned char D_800F11E8[];
extern unsigned char D_800F1304[];
extern MATRIX D_800F16A8;
extern MATRIX *D_800F16C8;
extern unsigned char D_800F15AC[]; /* the model */
extern MATRIX D_800F16CC;
extern MATRIX *D_800F16EC;
extern unsigned char D_800F14E0[]; /* the model */
extern MATRIX D_800F16F0;
extern MATRIX *D_800F1710;
extern BattleSpriteSet D_800F1714; /* the spark */
extern unsigned short D_800F1720[5]; /* its CLUTs */
extern SVECTOR D_800F1914;
extern SVECTOR D_800F191C;
extern SVECTOR D_800F1924;
extern SVECTOR D_800F192C;
extern MATRIX D_800F1934;
extern SVECTOR D_800F1954; /* its turn */
extern MATRIX D_800F195C; /* t[2] the offset from the bone */
/* What battle_draw_shards draws: a model's data, flags (8 semi-transparent, 0x10 no depth cue, 0x20 both faces, 0x40 each
 * polygon's own texture page, 0x80 each its own grey, 0x100 its high bits into the colour word, 0x200 v mirrored), what
 * is added to the texture coordinates, the colour (or the depth cue's factor), the texture page and the CLUT, and an
 * offset for each polygon in turn. */
typedef struct {
    unsigned char *data;
    unsigned int flags;
    unsigned short uv, rgb, tpage, clut;
    int (*offsets)[2];
} BattleShards;
/* A triangle (16 bytes) and a quad (20) of the model: its vertices as byte offsets from the vertex list, a colour (low
 * byte) and page (high), the texture coordinates with the CLUT. */
typedef struct {
    short v[3];
    short attr;
    unsigned int uv0;
    unsigned short uv1, uv2;
} BattleTri;
typedef struct {
    short v[4];
    unsigned int uv0;
    unsigned short uv1, uv2, uv3;
    short attr;
} BattleQuad;

/* The other frame's buffers, as the game reaches them: by D_800F8368 at each use. */
#define OTHER_FRAME(f) D_800FAFF4[D_800F8368 == 0].f
#define LINK(f) ((unsigned int)(!D_800F8368 ? &D_800FAFF4[1].f : &D_800FAFF4[0].f) & 0xFFFFFF)
extern struct {
    short x, y;
} D_800F3898; /* the cursor's place on screen */
extern struct {
    unsigned short held, prev, pressed, repeat;
} field_pad1; /* menu.h's PadState */
/* The script's scratch, 0x1F800020 (the ints at 0x1F800000 are SI). */
typedef struct {
    unsigned char running;
    unsigned char op;
    unsigned char pad2[2];
    unsigned char *script;
    short angle;  /* 0x28 */
    short x2A;    /* a distance, a task slot, an operand */
    short x2C;    /* a height, an operand */
    short x2E;    /* an actor, an operand */
    short frames; /* 0x30 */
    short dist;   /* 0x32 */
    unsigned char slot;
    unsigned char x35;
    short mid[3]; /* the middle of the targets */
} BattleScratch;
#define SI ((int *)0x1F800000)
typedef struct {
    unsigned char pad0[0x24];
    int x24[17];
    unsigned char *scripts[74];
} ModelSettings;
typedef struct {
    unsigned char pad0[8];
    ModelSettings *settings; /* section 1 */
} BattleModelSet;
extern struct {
    short camera;
    unsigned char pad2[10];
} D_801637A0[];
extern DiscFile D_800EEA48[]; /* the effect files */
extern unsigned short D_800EEA80[];
extern short D_800F8E74[][16];
extern unsigned char D_800EEAA0[];
extern unsigned char D_800EEAB0[];
extern unsigned char D_800EEAB8[];
extern unsigned char D_800EEAE0[];
extern unsigned char D_800EEAEC[];
extern unsigned char D_800EEAD8[];
extern unsigned char D_800EEB1C[];
extern unsigned char D_800EEB10[];
extern unsigned char D_800EEB04[];
extern unsigned char D_800EEAF8[];
extern unsigned char D_800EEAD0[];
extern unsigned char D_800EEAC8[];
extern unsigned char D_800EEACC[];
extern unsigned char D_800FAFD8;
extern unsigned char D_800EEB24;
void battle_proc_flash(), battle_proc_xform_script(), battle_fade_white_task(), battle_move_turn(), battle_move_rise(), battle_move_run(), battle_move_slide();
void battle_tumble_task(), battle_move_jump(), battle_leap_step(), battle_move_curve(), battle_task_hit(), battle_bone_effect_task(), battle_actor_effect_task();
void battle_proc_sound(), battle_task_wait_effect(), battle_name_window_task(), battle_proc_end_flag();

#define SCRIPT_BYTE() (sc->script[D_801518E4[actor].pc++])

void SetDispMask(int mask);
void battle_load_stage(void);
void battle_reset_stage_transforms(void);
void battle_init_projection(void);
void battle_reset_state(void);
void battle_start_camera(void);
int battle_task60_start(void (*fn)(void));
void battle_closing_bands_task(void);
void battle_frame(void);
void battle_start_frames(void);
void battle_read_enemy_model0(void);
void battle_read_shared_model(void);
void battle_setup_enemy_models(void);
void battle_setup_enemy_actors(void);
void battle_setup_party_actors(void);
void battle_load_place_palettes(void);
void battle_unpause(void);
void battle_setup_formation(void);
void battle_reset_actor_place(unsigned char i);
void battle_run_action_script(short actor, unsigned char **scripts, void *a2, void *a3);
void battle_init_screen(int w, int h, int proj, unsigned char r, unsigned char g, unsigned char b);
void battle_set_vsync(unsigned char n);
void battle_menu_init(void);
void battle_window_open(short x, short y, short win);
int cd_read_lzs_wait(unsigned int lba, unsigned int size, void *dest, void (*callback)(void));
void func_8001C3CC(void *dest, void *src, unsigned int bytes);
void battle_load_effect_tim(void);
int cd_read_lzs(unsigned int lba, unsigned int size, void *dest, void (*callback)(void));
void battle_enemy_model0_read(void);
void battle_cd_step(void);
void battle_load_enemy_tim(int enemy);
int battle_copy_enemy_model(int enemy);
void battle_enemy_model2_read(void);
void battle_enemy_model1_read(void);
void battle_load_member_tim(int slot);
void battle_copy_member_model(int slot);
void battle_member1_read(void);
void battle_member2_read(void);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_member0_read(void);
void battle_sort_party_places(void);
void battle_shared_model_read(void);
void battle_set_enemy_pages(void);
void battle_reset_actors(int first, int end);
void battle_stagger_enemy_scripts(void);
void battle_setup_party_models(void);
void battle_tasks_clear(void);
void battle_clear_messages(void);
int battle_formation_uses(int id);
void battle_set_parent(MATRIX *parent, BattleNode *node);
void battle_init_stars(void);
void battle_anims_save(unsigned char actor);
void battle_setup_member_model(unsigned char actor);
void battle_parts_call(short actor, int x);
void battle_back_row_places(void);
void battle_party_facings(void);
void battle_hang_actor(short actor, int x, int which);
void battle_load_weapon_skeleton(short *count, unsigned short *skel, short n);
void battle_setup_enemy_model(unsigned char actor);
void battle_copy_tim_clut(unsigned int *tim, unsigned char n);
void battle_start_fades(short i);
int battle_move_task_start(void (*fn)(void));
void battle_fade_out_task(void);
void battle_fade_in_task(void);
void battle_mark_actor_parts(short i);
void battle_fade_white_task(void);
void battle_queue_message(short id, unsigned char delay, unsigned char frames, short sound);
int battle_task_start(void (*fn)(void));
void battle_lift_effect_task(void);
void battle_start_action(void);
void battle_add_action_target(void);
void battle_gather_actor_masks(void);
void battle_clear_hits(void);
void SetGeomScreen(int h);
void func_80043938(int mode);
void func_8004418C(unsigned int *ot, int n);
void func_80044244(unsigned int *ot, int n);
void battle_cd_wait(void);
void battle_link_shadow_mode(int abr);
void battle_frame_update(void);
void battle_keep_screen_points(void);
void battle_loop_frame(void);
void battle_run_messages(void);
void battle_flush_vram_queue(void);
int battle_end_frame(void);
void battle_draw_help(unsigned int *ot);
void battle_draw_clock(void *ot, int x, int y, int time);
void battle_start_effect(unsigned char actor);
void func_80044A68(void *p, int dfe, int dtd, int tpage, RECT *tw);
void battle_draw_party(void);
void battle_draw_enemies(void);
void SetFarColor(int r, int g, int b);
void battle_enter_effect(int start);
void battle_take_idle_scripts(void);
void battle_draw_actors(void);
void battle_check_end_cameras(void);
void battle_handle_messages(void);
void battle_step_party_scripts(void);
void battle_step_enemy_scripts(void);
void battle_project_actors(void);
void battle_draw_stage(void);
void battle_update_camera(BattleNode *node, MATRIX *camera, short *eye, short *target);
void battle_tasks_run(void);
void battle_move_tasks_run(void);
void battle_task60_run(void);
void battle_camera_update(short cam, short x);
void battle_camera_choose(short cam);
void battle_fade_all_palettes(void);
void battle_read_fanfare(void);
void battle_load_end_music(void);
short battle_find_id(int id);
void battle_fill_actor_task(int n, int slot);
void battle_task_hit2(void);
int battle_take_hit(BattleHitRequest **hit);
void battle_start_actor_task(int id);
void battle_start_actor_task2(int id, int actor);
void battle_task_actor3(void);
void battle_actor_model2(int actor);
void battle_start_fades_s(short a);
void battle_step_enemy_script(int actor, int unused_a, int unused_b);
void RotMatrixYXZ(SVECTOR *r, MATRIX *m);
void SetRotMatrix(MATRIX *m);
void SetTransMatrix(MATRIX *m);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
void battle_node_under_parent(BattleNode *node);
void battle_train_jolt(void);
void battle_elevator_bob(int n);
void battle_draw_stage_section(int section, unsigned int *ot, int shift, int flags);
void battle_train_scenery(unsigned char n, short step, short start, short end);
void battle_draw_stars(void);
unsigned int *battle_draw_part(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p);
void battle_actor_status_frame(unsigned char i);
void battle_draw_actor(short actor);
void battle_paint_ultima_weapon(unsigned char actor);
void battle_draw_weapon(short actor);
void battle_scale_set_matrix(MATRIX *m, VECTOR *scale);
void battle_pose_bones(int actor);
void battle_draw_actor_marks(unsigned char i);
MATRIX *MulMatrix2(MATRIX *m0, MATRIX *m1);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
MATRIX *ScaleMatrix(MATRIX *m, VECTOR *v);
int snd_run_command(SoundCommand *cmd);
int battle_cloud_hp_fraction(void);
void battle_part_add_tpage(int *part, int tpage);
void battle_load_skeleton(short *count, unsigned short *skel, short n);
void battle_task16_clear(void);
void battle_look_at(MATRIX *m, SVECTOR *eye, SVECTOR *at, VECTOR *up);
MATRIX *TransMatrix(MATRIX *m, VECTOR *v);
void battle_play_loaded_music(void);
void battle_sound_a0(void);
void PadStop(void);
void StopCallback(void);
void SystemError(int c, int code);
void battle_camera_ease_back(void);
void battle_camera_take_channel(short ch);
void battle_run_target_script(unsigned char ch, short unused, short cam);
void battle_run_eye_script(unsigned char ch, short unused, short cam);
void battle_task16_run(void);
void battle_bone_position(int actor, int bone, SVECTOR *out);
SVECTOR *battle_targets_middle(int mask, SVECTOR *mid);
void battle_camera_scale_offset(short actor, unsigned char ch, unsigned char turn);
int battle_actor_raise_y(int y, unsigned char actor);
int battle_task16_start(void (*fn)(void));
short battle_eye_read16(unsigned char *script, unsigned char ch);
short battle_target_read16(unsigned char *script, unsigned char ch);
void battle_offset_add_bone(short actor, short bone, unsigned char ch, unsigned char turn);
void battle_offset_add_bone_raised(short actor, short bone);
void battle_eye_ease_task(void);
void battle_target_ease_task(void);
int rsin(int a);
int rcos(int a);
int SquareRoot0(int a);
int ratan2(int y, int x);
void battle_camera_return(void);
void battle_camera_from_setup(void);
void battle_eye_at_bone(short actor, short bone, short ch, unsigned char turn);
void battle_eye_ease_to_bone(short actor, unsigned char ch, unsigned char *script, unsigned char turn);
void battle_camera_circle_task(void);
void battle_eye_follow_task(void);
void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan);
void *battle_flash_view(unsigned char a, unsigned char b, unsigned char c);
void battle_set_flag_bit0(void);
void battle_target_at_bone(short actor, short bone, short ch);
void battle_target_ease_to_bone(short actor, unsigned char ch, unsigned char *script);
void battle_target_follow_task(void);
void battle_eye_ease_start(short i);
void battle_eye_ease_step(short i);
short battle_distance1(short a, short b);
int battle_copy_sign(int sign, int v);
int battle_ease(int a, int b, int n, int f);
void battle_target_ease_start(short i);
void battle_target_ease_step(short i);
unsigned short battle_rand_u16(void);
void battle_draw_status_mark(unsigned char i, short y);
void battle_draw_number_mark(unsigned char i, unsigned char n);
void battle_draw_actor_extra(unsigned char i);
int battle_window_state(short win);
void battle_status_0x800_pose(unsigned char i);
void battle_status_0x1000_lift(unsigned char i);
int battle_status_pose(unsigned char i);
void battle_set_status_tint(int i, int k);
long RotAverage4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3, long *p, long *flag);
void *battle_draw_mark(unsigned int **ot, SVECTOR *pos, int u, int v);
void battle_digits(short n, short *digits);
void *battle_draw_number(unsigned int **ot, SVECTOR *pos, unsigned char d1, unsigned char d2);
void SetSprt(void *p);
void *battle_draw_menu_sprite(unsigned int *ot, short x, short y, int u, unsigned short v, unsigned short w, unsigned short h, int alt);
void battle_draw_popup_number(short x, short y, short n, unsigned char rise, short kind);
unsigned char battle_digit_glyphs(short n, short *digits);
void battle_play_actor_sound(unsigned char i, short arg, unsigned char play);
void battle_spin_task_step(unsigned char k);
void battle_turn_task_step(unsigned char k);
void battle_tumble_task_step(unsigned char k);
void battle_stretch_task_step(unsigned char k);
void battle_rock_end_step(unsigned char k);
void battle_rock_task(void);
void battle_flatten_task_step(unsigned char k);
void battle_flatten2_task_step(unsigned char k);
void *battle_flash_screen(unsigned char a, unsigned char b, unsigned char c);
void *battle_draw_band(short x, short y, short w, short h, unsigned char *colours);
void battle_draw_closing_bands(short k);
void *battle_draw_view_rect(unsigned char r, unsigned char g, unsigned char b, int mode, unsigned int *ot);
void SetPolyF4(void *p);
void battle_anims_restore(unsigned char actor);
void battle_lift_task(void);
void *battle_draw_star_streak(unsigned int **ot);
void *battle_draw_star_twinkle(unsigned int *ot, int u);
long RotTransPers4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2, long *sxy3, long *p, long *flag);
void SetLineG2(void *p);
int battle_get_x(void);
void battle_play_effect(unsigned short id);
void battle_show_message(short a);
void OpenTIM(void *tim);
TIM_IMAGE *ReadTIM(TIM_IMAGE *t);
void battle_queue_load_image(RECT *rect, void *p);
void battle_fade_palettes(unsigned char n);
void battle_summon_entrance(void);
BattleSections *summon07_801B0040(short targets, unsigned char attacker);
BattleSections *summon05_801B0040(short targets, unsigned char attacker);
BattleSections *summon17_801B0040(short targets, unsigned char attacker);
BattleSections *summon12_801B0040(short targets, unsigned char attacker);
BattleSections *summon00_801B0038(short targets, unsigned char attacker);
BattleSections *summon04_801B0040(short targets, unsigned char attacker);
BattleSections *summon06_801B0040(short targets, unsigned char attacker);
BattleSections *summon01_801B0054(short targets, unsigned char attacker);
BattleSections *summon02_801B0040(short targets, unsigned char attacker);
BattleSections *summon03_801B0038(short targets, unsigned char attacker);
BattleSections *summon10_801B0040(short targets, unsigned char attacker);
BattleSections *summon08_801B0040(short targets, unsigned char attacker);
BattleSections *summon13_801B0040(short targets, unsigned char attacker);
BattleSections *summon09_801B0040(short targets, unsigned char attacker);
BattleSections *summon11_801B0040(short targets, unsigned char attacker);
BattleSections *summon14_801B0060(short targets, unsigned char attacker);
BattleSections *summon16_801B0040(short targets, unsigned char attacker);
void summon15_801B0050(short targets, unsigned char attacker);
void battle_hide_enemies(void);
void battle_setup_actor3(void);
BattleSections *effect20_3D_801B0054(short targets, unsigned char attacker);
BattleSections *effect20_3A_801B0054(short targets, unsigned char attacker);
BattleSections *effect20_39_801B0054(short targets, unsigned char attacker);
BattleSections *effect13_14_801B0054(short targets, unsigned char attacker);
BattleSections *effect13_15_801B0084(short targets, unsigned char attacker);
BattleSections *effect13_12_801B04C0(short targets, unsigned char attacker);
BattleSections *effect13_05_801B00B4(short targets, unsigned char attacker);
BattleSections *effect32_32_801B0054(short targets, unsigned char attacker);
BattleSections *effect32_90_801B00E8(short targets, unsigned char attacker);
BattleSections *effect02_07_801B0054(short targets, unsigned char attacker);
BattleSections *effect02_08_801B0084(short targets, unsigned char attacker);
BattleSections *effect02_18_801B0054(short targets, unsigned char attacker);
BattleSections *effect02_0C_801B0498(short targets, unsigned char attacker);
BattleSections *effect04_18_801B0054(short targets, unsigned char attacker);
void battle_hide_enemies2(void);
void battle_run_actor3_script(void);
void battle_proc_party_hide(void);
void battle_proc_actor3_show(void);
int battle_anim_step(BattleNode *bone, int pos, short count, unsigned char *anim);
int battle_step_animation(short n, short anim, int d);
void battle_step_weapon_animation(short n, short anim, int d);
void battle_floor_effect(int actor, int kind);
void battle_effect_at_bone(int actor, int effect);
void battle_hits(int mask, int start, int every);
void battle_reset_scale(short n);
void battle_turn_task(void);
void battle_flatten2_task(void);
void battle_tumble_task(void);
void battle_stretch_task(void);
void battle_spin_task(void);
void battle_rock_task_start(void);
void battle_flatten_task(void);
void battle_ring_restore(int unused, short n);
void battle_actor_model1(int actor);
void battle_actor_model0(int actor);
void battle_task_hurt_sound(void);
void battle_popup_task(void);
void battle_proc_delayed_call(void);
void battle_task_hit_end(void);
void battle_proc_hurt(void);
void battle_start_hit_motion_place(short actor, int x);
void battle_move_walk(void);
void battle_show_name_window(short a, short b);
void func_801B0040(int targets, unsigned char actor);
void battle_delayed_sound_task(void);
void battle_sound_c1(void);
void func_801B037C(int targets, unsigned char attacker);
void battle_wait_nops(void);
void func_801B0000(void);
void D_801B0000(int targets, unsigned char attacker);
void func_801B000C(int targets, unsigned char attacker);
void func_801B0054(int targets, unsigned char attacker);
void func_801B0084(int targets, unsigned char attacker);
void battle_start_summon(void);
void battle_anims_from_file(unsigned char actor, int *file);
void battle_read_module(unsigned int lba, unsigned int size);
void func_80044000(void *rect, unsigned int *data);
void func_80044064(RECT *r, void *p);
void MoveImage(RECT *rect, int x, int y);
void battle_queue_tim_clut(void *tim, int x, int y);
void battle_queue_tim_image(void *tim, int n);
int battle_anim_read_bits(unsigned char *bits, int *pos, int n);
int battle_anim_read_move(unsigned char *bits, int *pos);
short battle_anim_read_turn(unsigned char *bits, int *pos, int shift);
MATRIX *TransposeMatrix(MATRIX *m0, MATRIX *m1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
MATRIX *battle_place_under_camera(SVECTOR *pos, int dist, MATRIX *m);
POLY_FT4 *battle_draw_sprite(BattleSprite *s, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_floor_sprite_task(void);
void battle_bone_sprites_task(void);
void battle_sprite_task(void);
void battle_delayed_sprite_task(void);
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
MATRIX *RotMatrixZ(long r, MATRIX *m);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_flipbook_task(void);
void battle_start_flipbook(signed char *ev, SVECTOR *pos, BattleTask *parent);
void battle_flipbook_script_task(void);
void battle_start_flipbook_script(SVECTOR *pos, int kind, int scale, int dist);
void battle_start_actor_flipbook(int actor, int kind, int scale);
void battle_fade_task(void);
void battle_ease_task(void);
void battle_each_target_task(void);
int battle_pan_of(SVECTOR *v);
BattleHitRequest *battle_new_hit_request(int kind);
void battle_hits_task(void);
void battle_hit_list_task(void);
void battle_matrix_relative(MATRIX *a, MATRIX *b, MATRIX *out);
void battle_trail_segment(void);
void battle_trail_task(void);
int battle_rgb_div(int rgb, int d);
void PushMatrix(void);
void PopMatrix(void);
MATRIX *CompMatrix(MATRIX *m0, MATRIX *m1, MATRIX *m2);
void battle_draw_mirrored(void *model, int xA);
void battle_actor_model_task(void);
void battle_actor_model(int actor, int kind);
void battle_draw_mirrored4(MATRIX *m);
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
void battle_spark_task(void);
void battle_floor_repeat_task(void);
void battle_floor_effect0(void);
void battle_floor_effect1(void);
void battle_floor_effect2(void);
void battle_sparks_task(void);
void battle_fade_in(int n);
void battle_fade_out(int n);
void battle_flash_task(void);
void battle_start_sprite(SVECTOR *pos, short x, short y);
void battle_splash_task(void);
void battle_matrix_position(MATRIX *src, SVECTOR *out);
void battle_weapon_flash_task(void);
void battle_debris_task(void);
void battle_weapon_rocks_task(void);
void battle_weapon_rocks(int x4, int actor, MATRIX *bone, int y, int start, int count);
int battle_offscreen_tri(int xy0, int xy1, int xy2);
int battle_offscreen_quad(int xy0, int xy1, int xy2, int xy3);
void battle_reset_script(short n);
void battle_animate_actor(short n, int *anims, int base);
short battle_script_read16(short n, unsigned char *code);
void battle_start_move_home(short actor, short frames, unsigned char delay);
void battle_start_move_to_target(short actor, int unused, short d, void (*fn)(void), short frames, short *place);
void battle_place_before_target(unsigned char a, unsigned char b, short d, short y);
void battle_trail(int bone, int length, unsigned int rgb, int fade, int frames);
void battle_go_home(unsigned char n);
void battle_hit_list(int start, int every);
void battle_weapon_rocks1(int x4, int actor, int start, int count);
void battle_weapon_rocks2(int x4, int actor, int start, int count);
void battle_start_bone_sprites(int actor);
void battle_start_delayed_sprite(int actor, SVECTOR *pos, int delay, int x, unsigned short y);
void battle_load_effect(unsigned char actor);
void battle_start_item_effect(unsigned char actor);
void battle_start_hit_motion(short actor, unsigned char kind, int x);
void func_801B00B0(short mask, int attacker);
void func_801B00D0(short mask, int attacker);
void func_801B00F0(short mask, int attacker);
void func_801B0110(short mask, int attacker);
void func_801B0130(short mask, int attacker);
void func_801B0150(short mask, int attacker);
void func_801B0170(short mask, int attacker);
void battle_setup(void);
void battle_next_stage(void);
void battle_run_action_queue(void);
void battle_actor_ready(unsigned char actor);
void battle_sound_stop(void);
void battle_sound_30_now(unsigned short x);
void battle_sound_2b(unsigned short id);
void battle_fill_test_queue(void);
void battle_check_packet_overflow(void);
void battle_draw_enemy_marker(unsigned char i);
void battle_wait_flag(void);
void battle_load_action_model(void);
void battle_proc_end_flag(void);
void battle_proc_sound(void);
void battle_hit_effect(int a, short actor);
void battle_proc_flash(void);
void battle_proc_xform_script(void);
void battle_task_hit(void);
void battle_move_rise(void);
void battle_move_turn(void);
void battle_move_slide(void);
void battle_move_run(void);
void battle_move_curve(void);
void battle_move_jump(void);
void battle_leap_step(void);
void battle_bone_effect_task(void);
void battle_actor_effect_task(void);
void battle_task_wait_effect(void);
void battle_name_window_task(void);
void battle_nothing_0A44(void);
void battle_start_module_40(void);
void battle_queue_store_image(RECT *rect, void *p);
void battle_queue_move_image(RECT *rect, int x, int y);
void battle_queue_clear_image(RECT *rect);
void battle_reset_vram_queue(void);
int battle_tri_offscreen(int a, int b, int c);
int battle_quad_offscreen(int a, int b, int c, int d);
void battle_mirror_x(void);
void battle_mirror_y(void);
void battle_mirror_z(void);
void battle_add_draw_mode(void *ot, unsigned short tpage);
void battle_look_matrix(SVECTOR *dir, MATRIX *m);
void battle_square_matrix(MATRIX *m);
void battle_effect_at_point(SVECTOR *at, int effect, int y);
void battle_ease_start(int to, int n);
void battle_each_target(int mask, int arg, int every, void (*fn)(int target, int arg));
int battle_count_targets(int mask);
int battle_effect_size(int actor);
void battle_sound(int first, ...);
int battle_pan_of_targets(int mask);
void battle_queue_target_hit(int target);
void battle_flash(void);
void battle_splash(SVECTOR *pos);
void battle_weapon_rocks_both(int x4, int actor, int start, int count);
void *battle_draw_shards(BattleShards *s, unsigned int *ot, int shift, void *packet);
void battle_copy_matrix(MATRIX *dst, MATRIX *src);

/* The renderer's two counters (polygons seen, packets drawn), in the word after its code (MAGIC/SDUST reads
 * 0x800D3546). */
#define DRAW_COUNTS ((unsigned short *)0x800D3544)

#ifndef BT_GTE
#define BT_GTE
/* The GTE as the hand-written renderer drives it: registers by number, commands by their words. */
#ifdef NATIVE
unsigned int gte_read_ctrl(int reg);
#define bt_mtc2(reg, v) gte_write(reg, v)
#define bt_mfc2(reg) gte_read(reg)
#define bt_cfc2(reg) gte_read_ctrl(reg)
#define bt_ctc2(reg, v) gte_write_ctrl(reg, v)
#define bt_cop2(op) gte_cmd((op) & 0x1FFFFFF)
#else
#define bt_mtc2(reg, v) __asm__ volatile("mtc2 %0, $" #reg "\nnop\nnop" : : "r"(v))
#define bt_mfc2(reg)                                                                                                   \
    ({                                                                                                                 \
        unsigned int _v;                                                                                               \
        __asm__ volatile("mfc2 %0, $" #reg "\nnop" : "=r"(_v));                                                        \
        _v;                                                                                                            \
    })
#define bt_cfc2(reg)                                                                                                   \
    ({                                                                                                                 \
        unsigned int _v;                                                                                               \
        __asm__ volatile("cfc2 %0, $" #reg "\nnop" : "=r"(_v));                                                        \
        _v;                                                                                                            \
    })
#define bt_ctc2(reg, v) __asm__ volatile("ctc2 %0, $" #reg "\nnop\nnop" : : "r"(v))
#define bt_cop2(op) __asm__ volatile("nop\nnop\n.word " #op)
#endif
#endif

/* end of declarations */

void battle_setup(void)
{
    unsigned char *enemies;
    int i;

    D_801517C0 = D_800FAFF4;
    D_801031E4 = 0;
    D_800F8368 = 0;
    D_80162084 = 0x200;
    battle_load_stage();
    battle_reset_stage_transforms();
    VSync(0);
    SetDispMask(0);
    D_800F9F34 = 0;
    D_800FA670 = 0;
    D_800FA6A0 = 0;
    battle_init_projection();
    battle_reset_state();
    battle_start_camera();
    battle_task60_start(battle_closing_bands_task);
    battle_frame();
    battle_frame();
    while (D_80095DD4)
        ;
    battle_start_frames();
    SetDispMask(1);
    for (;;) {
        switch (D_80163C7C) {
        case 0:
            D_801635FC = 0x3D;
            battle_read_enemy_model0();
            battle_frame();
            D_80163C7C = 1;
            break;
        case 1:
            battle_frame();
            if (D_800F7DF4.count == D_80166F64 && !D_801518DC) {
                battle_read_shared_model();
                battle_setup_enemy_models();
                D_80163C7C = 6;
            }
            break;
        case 6:
            battle_frame();
            battle_setup_enemy_actors();
            enemies = &D_800F7DF4.enemies;
            for (i = 4; i < *enemies + 4; i++)
                D_801518E4[i].flags3E |= 4;
            D_80163C7C = 2;
            break;
        case 2:
            battle_frame();
            if (D_80166F64 == 3 && !D_801518DC) {
                battle_setup_party_actors();
                D_80163C7C = 3;
                D_801518E4[0].flags3E |= 4;
                D_801518E4[1].flags3E |= 4;
                D_801518E4[2].flags3E |= 4;
            }
            break;
        case 3:
            battle_frame();
            if (!D_801635FC) {
                D_80163C7C = 4;
                battle_load_place_palettes();
            }
            break;
        default:
            return;
        }
    }
}

void battle_next_stage(void)
{
    volatile int busy;
    unsigned char *enemies;
    int i;

    D_80163C7C = 5;
    for (i = 4; i < 10; i++)
        D_801518E4[i].flags25 = (D_801518E4[i].flags25 | 0x40) & 0x7F;
    battle_unpause();
    battle_setup_formation();
    D_80163F30 = 0x54;
    D_80163798[D_801590E0].camera = -2;
    battle_start_camera();
    busy = 1;
    D_800F7ED4 = 0;
    D_800F9D9C = 0;
    D_800F9D98 = 0;
    while (busy) {
        busy = 1;
        if (!(D_80151200[4].flagsC & 0x20) && !(D_80151200[5].flagsC & 0x20) && !(D_80151200[6].flagsC & 0x20) &&
            !(D_80151200[7].flagsC & 0x20) && !(D_80151200[8].flagsC & 0x20) && !(D_80151200[9].flagsC & 0x20))
            busy = 0;
        battle_frame();
    }
    for (i = 4; i < 10; i++)
        battle_reset_actor_place(i);
    D_80163C7C = 7;
    for (;;) {
        switch (D_80163C7C) {
        case 7:
            D_801635FC = 0x1E;
            battle_read_enemy_model0();
            battle_frame();
            D_80163C7C = 8;
            break;
        case 8:
            battle_frame();
            if (D_800F7DF4.count == D_80166F64 && !D_801518DC) {
                battle_setup_enemy_models();
                D_80163C7C = 9;
            }
            break;
        case 9:
            battle_frame();
            battle_setup_enemy_actors();
            enemies = &D_800F7DF4.enemies;
            for (i = 4; i < *enemies + 4; i++)
                D_801518E4[i].flags3E |= 4;
            D_80163C7C = 10;
            break;
        case 10:
            battle_frame();
            if (!D_801635FC)
                D_80163C7C = 4;
            break;
        default:
            return;
        }
    }
}

void battle_stagger_enemy_scripts(void)
{
    BattleModelFile *f;
    int i, j, e, n;

    if (scene.setup.flags & 2)
        return;
    /* each enemy after the first starts its idle script 4 frames further on than the one before */
    for (n = 4, i = 5, e = 1; i < D_800F7DF4.enemies + 4; n += 4, e++, i++) {
        for (j = 0; j < n; j++) {
            f = D_800F8384[D_800F7DF4.enemy[e].model];
            VIEW(battle_run_action_script, void (*)(int, unsigned char *, unsigned char **, BattleModelFile *))(i, (unsigned char **)(f->settings + 0x68), f->anims, f);
        }
    }
}

void battle_init_projection(void)
{
    VIEW(battle_init_screen, void (*)(int, int, int, int, int, int))(0x140, 0xF0, D_80162084, D_800FA6A0, D_800FA670, D_800F9F34);
}

void battle_start_frames(void)
{
    D_80162094 = 4;
    VIEW(battle_set_vsync, void (*)(int))(4);
    battle_menu_init();
    VIEW(battle_window_open, void (*)(int, int, int))(-1, -1, 0);
    D_80095DD4 = 2;
}

void battle_load_stage(void)
{
    battle_setup_formation();
    cd_read_lzs_wait(DISC_FILE(D_800E7D50[D_800FA6D0]), (void *)0x801A0000, 0);
    cd_read_lzs_wait(DISC_FILE(D_800E7D98[scene.setup.area]), (void *)0x801B0000, 0);
    battle_load_effect_tim();
    func_8001C3CC(((unsigned char *)&D_801590E4), (void *)0x801B0000, 0x8D04);
    DrawSync(0);
}

void battle_read_enemy_model0(void)
{
    cd_read_lzs(DISC_FILE(D_800E8050[D_800F7DF8]), (void *)0x801B0000, battle_enemy_model0_read);
    battle_cd_step();
}

void battle_enemy_model2_read(void)
{
    battle_load_enemy_tim(2);
    battle_copy_enemy_model(2);
    D_80166F64 = 3;
}

void battle_enemy_model1_read(void)
{
    battle_load_enemy_tim(1);
    ((unsigned char * *)D_800F8384)[5] = battle_copy_enemy_model(1) + ((unsigned char * *)D_800F8384)[4];
    D_80166F64 = 2;
    if (D_800F7DF4.count < 3)
        return;
    cd_read_lzs(DISC_FILE(D_800E8050[D_800F7E00]), (void *)0x801B0000, battle_enemy_model2_read);
    battle_cd_step();
}

void battle_enemy_model0_read(void)
{
    ((unsigned char * *)D_800F8384)[3] = D_80130200;
    battle_load_enemy_tim(0);
    ((unsigned char * *)D_800F8384)[4] = battle_copy_enemy_model(0) + ((unsigned char * *)D_800F8384)[3];
    D_80166F64 = 1;
    if (D_800F7DF4.count < 2)
        return;
    cd_read_lzs(DISC_FILE(D_800E8050[D_800F7DFC]), (void *)0x801B0000, battle_enemy_model1_read);
    battle_cd_step();
}

void battle_member0_read(void)
{
    BattleMemberLoad *m = &D_800FA9C4.m[0];

    ((unsigned char * *)D_800F8384)[m->slot] = D_80103200 + m->slot * 0xF000;
    battle_load_member_tim(m->slot);
    battle_copy_member_model(m->slot);
    if (D_800FA9C4.m[0].next != 0xC8) {
        cd_read_lzs(DISC_FILE(D_800E8068[D_800FA9C4.m[0].next]), (void *)0x801B0000, battle_member1_read);
        battle_cd_step();
    } else
        D_80166F64 = 3;
}

void battle_member1_read(void)
{
    BattleMemberLoad *m = &D_800FA9C4.m[1];

    ((unsigned char * *)D_800F8384)[m->slot] = D_80103200 + m->slot * 0xF000;
    battle_load_member_tim(m->slot);
    battle_copy_member_model(m->slot);
    if (D_800FA9C4.m[1].next != 0xC8) {
        cd_read_lzs(DISC_FILE(D_800E8068[D_800FA9C4.m[1].next]), (void *)0x801B0000, battle_member2_read);
        battle_cd_step();
    } else
        D_80166F64 = 3;
}

void battle_member2_read(void)
{
    BattleMemberLoad *m = &D_800FA9C4.m[2];

    ((unsigned char * *)D_800F8384)[m->slot] = D_80103200 + m->slot * 0xF000;
    battle_load_member_tim(m->slot);
    battle_copy_member_model(m->slot);
    D_80166F64 = 3;
}

void battle_shared_model_read(void)
{
    VIEW(battle_queue_tim, void (*)(void *, int, int, int))((void *)0x801B0000, 0, 0, 0);
    cd_read_lzs(DISC_FILE(D_800E8068[D_800FA9C4.first]), (void *)0x801B0000, battle_member0_read);
    battle_cd_step();
}

void battle_read_shared_model(void)
{
    battle_sort_party_places();
    ((unsigned char * *)D_800F8384)[6] = D_800EA50C;
    cd_read_lzs(0x755E, 0xA800, (void *)0x801B0000, battle_shared_model_read);
    battle_cd_step();
}

void battle_setup_enemy_actors(void)
{
    battle_set_enemy_pages();
    battle_reset_actors(4, 10);
    battle_stagger_enemy_scripts();
}

void battle_setup_party_actors(void)
{
    int i;

    battle_setup_party_models();
    battle_reset_actors(0, 3);
    battle_reset_actors(3, 3);
    if (scene.setup.area != 0x39)
        return;
    for (i = 0; i < 10; i++)
        D_801518E4[i].flags25 |= 0x10;
}

void battle_reset_state(void)
{
    int i;

    D_80163C7C = 0;
    D_800F9D94 = 0;
    D_80162974 = 0;
    D_800F7DE4 = 1;
    D_800F837C = 0;
    D_801031E0 = 1;
    D_801590E0 = 0;
    D_801620A0 = 0;
    D_80163B38 = 0;
    D_801590CC = 0;
    D_800FA6D4 = 0;
    D_801517C4 = 0;
    D_801620A4 = 0;
    D_800FAFDC = 0;
    D_800F7ED4 = 0;
    D_800F9D9C = 0;
    D_800F9D98 = 0;
    D_801590D8 = 0;
    D_80166F58 = 0;
    D_801516A0 = 0;
    D_800F8380 = 0;
    for (i = 0; i < 10; i++)
        D_801518E4[i].x26 = 1;
    for (i = 0; i < 3; i++)
        D_800F9F28[i] = 0;
    D_801518E4[D_801590CC].effect = 0;
    D_800F8374 = 0xE;
    D_80163798[D_801590E0].camera = -2;
    battle_tasks_clear();
    battle_clear_messages();
}

int battle_formation_uses(int id)
{
    unsigned char *count = &D_800F7DF4.count;
    int i;

    for (i = 0; i < 6; i++) {
        if (scene.formation[i].id == id) {
            (*count)++;
            return 0;
        }
    }
    return -1;
}

#ifdef NON_MATCHING
/* Frame is 0x38 against 0x40; s1/s2 and a0/v1 register swaps. */
void battle_setup_formation(void)
{
    BattleEnemyModel *e;
    unsigned char *n;
    int i, id;

    D_80163B3C = 0;
    D_800F7DF4.count = 0;
    D_800FA6D0 = scene.setup.layout;
    D_80163F30 = scene.setup.camera;
    for (i = 0; i < 3; i++) {
        id = battle_formation_uses(i);
        if (id != -1)
            id = scene.enemy_ids[i] + 0x14;
        D_800F7DF4.ids[i] = id;
    }
    n = &D_800F7DF4.enemies;
    *n = 0;
    for (i = 0; i < 6; i++) {
        if (scene.formation[i].id != -1)
            (*n)++;
    }
    for (i = 0; i < 6; i++) {
        D_800F7DF4.enemy[i].model = scene.formation[i].id;
        D_800F7DF4.enemy[i].x = scene.formation[i].x;
        D_800F7DF4.enemy[i].y = scene.formation[i].y;
        D_800F7DF4.enemy[i].z = scene.formation[i].z;
        D_800F7DF4.enemy[i].flags = scene.formation[i].flags;
    }
    /* close up the models the formation doesn't use */
    if (D_800F7DF4.ids[0] == -1) {
        for (i = 0, e = D_800F7DF4.enemy; i < 6; i++, e++) {
            if (e->model != -1)
                e->model--;
        }
    }
    if (D_800F7DF4.ids[1] == -1) {
        for (i = 0, e = D_800F7DF4.enemy; i < 6; i++, e++) {
            if (e->model != -1) {
                if (e->model)
                    e->model--;
            }
        }
    }
    for (i = 0; i < 3; i++) {
        id = D_800F7DF4.ids[0];
        if (id == -1) {
            D_800F7DF4.ids[0] = D_800F7DF4.ids[1];
            D_800F7DF4.ids[1] = D_800F7DF4.ids[2];
            D_800F7DF4.ids[2] = id;
        }
    }
    for (i = 0; i < 2; i++) {
        id = D_800F7DF4.ids[1];
        if (id == -1) {
            D_800F7DF4.ids[1] = D_800F7DF4.ids[2];
            D_800F7DF4.ids[2] = id;
        }
    }
    /* the party's three come first */
    for (i = 0, e = D_800F7DF4.enemy; i < 6; i++, e++) {
        if (e->model != -1)
            e->model += 3;
    }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_setup_formation);
#endif

#ifdef NON_MATCHING
/* Operands of one addu swapped (stage type pointer). */
void battle_reset_stage_transforms(void)
{
    unsigned char *s;
    int i;

    D_80163B44[0] = 0;
    D_80163B46 = 0x10;
    D_800FA63C.pos.vx = D_800FA63C.pos.vy = D_800FA63C.pos.vz = 0;
    D_800FA63C.rot.vx = D_800FA63C.rot.vy = D_800FA63C.rot.vz = 0;
    for (i = 0; i < 10; i++) {
        D_800F8158[i].rot.vx = D_800F8158[i].rot.vy = D_800F8158[i].rot.vz = 0;
        D_800F8158[i].pos.vx = D_800F8158[i].pos.vy = D_800F8158[i].pos.vz = 0;
    }
    battle_set_parent(&D_800FA63C.m, &D_800F8158[0]);
    s = (unsigned char *)&((unsigned int *)&D_801590E4)[1];
    s += *(unsigned int *)s;
    switch (s[-4]) {
    case 2:
        battle_set_parent(&D_800FA63C.m, &D_800F8158[1]);
        battle_set_parent(&D_800FA63C.m, &D_800F8158[2]);
        battle_set_parent(&D_800FA63C.m, &D_800F8158[3]);
        battle_set_parent(&D_800FA63C.m, &D_800F8158[4]);
        D_800F8158[4].pos.vy = 12500;
        break;
    case 0:
        for (i = 0; i < 10; i++)
            battle_set_parent(&D_800FA63C.m, &D_800F8158[i]);
        D_800F8158[2].pos.vz = 30000;
        D_800F8158[3].pos.vz = 20000;
        D_800F8158[4].pos.vz = 10000;
        D_800F8158[6].pos.vz = -10000;
        D_800F8158[7].pos.vz = -20000;
        D_800F8158[5].pos.vz = 0;
        D_800F8158[8].pos.vz = 25536;
        break;
    case 4:
        battle_set_parent(&D_800FA63C.m, &D_800F8158[6]);
        battle_set_parent(&D_800FA63C.m, &D_800F8158[5]);
        battle_set_parent(&D_800FA63C.m, &D_800F8158[4]);
    case 3:
        battle_set_parent(&D_800FA63C.m, &D_800F8158[1]);
        battle_set_parent(&D_800FA63C.m, &D_800F8158[2]);
        battle_set_parent(&D_800FA63C.m, &D_800F8158[3]);
        break;
    }
    for (i = 0; i < 10; i++) {
        D_801518E4[i].node.pos.vx = D_801518E4[i].node.pos.vy = D_801518E4[i].node.pos.vz = 0;
        D_80151200[i].x34 = 0;
    }
    D_800F5B73 = 0x1F;
    D_800F5B70 = D_800F5B71 = D_800F5B72 = 0;
    D_800F5B74.v = 0;
    if (scene.setup.area == 0x3A)
        battle_init_stars();
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_reset_stage_transforms);
#endif

void battle_back_row_places(void)
{
    int i;

    for (i = 0; i < 3; i++) {
        if (scene.places[i].x6 & 1) {
            if (!D_800E8F94[D_800FA6D0][i])
                D_800E8E84[D_800FA6D0][i].z += 0x204;
            else
                D_800E8E84[D_800FA6D0][i].z -= 0x204;
        }
    }

}

#ifdef NON_MATCHING
/* Which stores go through a model pointer and which are indexed. */
void battle_party_facings(void)
{
    BattleModel *m = D_801518E4;
    int i;

    for (i = 0; i < 3; i++, m++) {
        D_801518E4[i].home_facing = D_800E8F94[D_800FA6D0][i];
        if (D_800FA6D0 == 2) {
            D_801518E4[i].node.rot.vy = 0;
            m->node.rot.vz = 0;
        } else if (D_800707BC.x0 == 0x3D6) {
            m->node.rot.vy = 0;
            D_801518E4[i].home_facing = 0;
            m->node.rot.vz = 0;
        } else {
            D_801518E4[i].node.rot.vy = D_800E8F94[D_800FA6D0][i];
            m->node.rot.vz = 0;
        }
        D_801518E4[i].node.rot.vx = 0;
    }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_party_facings);
#endif

void battle_setup_party_models(void)
{
    unsigned int *p;
    int i, j, k;

    for (i = 0; i < 3; i++)
        D_80151200[i].model = i;
    D_800F8384[6]->settings += (int)D_800F8384[6];
    p = (unsigned int *)D_800F8384[6]->settings;
    for (j = 0; j < 0x4A; j++)
        p[0x1A + j] += (int)D_800F8384[6]->settings;
    for (j = 0; j < 8; j++)
        p[9 + j] += (int)D_800F8384[6]->settings;
    D_800F9980 = 0;
    for (i = 0; i < 3; i++) {
        if (scene.places[i].id != -1) {
            D_800F9980++;
            D_800F8384[i]->settings += (int)D_800F8384[i];
        }
    }
    for (i = 0; i < 3; i++) {
        if (scene.places[i].id == -1)
            continue;
        p = (unsigned int *)D_800F8384[i]->settings;
        for (j = 0; j < 0x4A; j++)
            p[0x1A + j] += (int)D_800F8384[i]->settings;
        for (j = 0; j < 8; j++)
            p[9 + j] += (int)D_800F8384[i]->settings;
        battle_anims_save(i);
    }
    battle_setup_member_model(0);
    battle_setup_member_model(1);
    battle_setup_member_model(2);
    VIEW(battle_parts_call, void (*)(short, short))(0, 0);
    VIEW(battle_parts_call, void (*)(short, short))(1, 0x10);
    VIEW(battle_parts_call, void (*)(short, short))(2, 0x11);
    switch (D_800F9980) {
    case 1:
        battle_back_row_places();
        for (i = 0; i < 3; i++) {
            D_80163C80[i].x = 0;
            D_80163C80[i].y = D_800E8E84[D_800FA6D0][i].y;
            D_80163C80[i].z = D_800E8E84[D_800FA6D0][i].z;
        }
        battle_party_facings();
        break;
    case 2:
        for (i = 0, k = 0; i < 3; i++) {
            if (scene.places[i].id == -1)
                continue;
            if (scene.places[i].x6 & 1) {
                if (!D_800E8FCC[D_800FA6D0][k])
                    D_800E8F28[D_800FA6D0][k].z += 0x204;
                else
                    D_800E8F28[D_800FA6D0][k].z -= 0x204;
            }
            k++;
        }
        for (i = 0, k = 0; i < 3; i++) {
            if (scene.places[i].id == -1)
                continue;
            D_80163C80[i].x = D_800E8F28[D_800FA6D0][k].x;
            D_80163C80[i].y = D_800E8F28[D_800FA6D0][k].y;
            D_80163C80[i].z = D_800E8F28[D_800FA6D0][k].z;
            k++;
        }
        for (i = 0, k = 0; i < 3; i++) {
            if (scene.places[i].id == -1)
                continue;
            D_801518E4[i].home_facing = D_800E8FCC[D_800FA6D0][k];
            if (D_800FA6D0 == 2)
                D_801518E4[i].node.rot.vy = 0;
            else
                D_801518E4[i].node.rot.vy = D_800E8FCC[D_800FA6D0][k];
            k++;
            D_801518E4[i].node.rot.vz = 0;
            D_801518E4[i].node.rot.vx = 0;
        }
        break;
    default:
        battle_back_row_places();
        for (i = 0; i < 3; i++) {
            D_80163C80[i].x = D_800E8E84[D_800FA6D0][i].x;
            D_80163C80[i].y = D_800E8E84[D_800FA6D0][i].y;
            D_80163C80[i].z = D_800E8E84[D_800FA6D0][i].z;
        }
        battle_party_facings();
        break;
    }
    for (i = 0; i < 3; i++)
        D_80163784[i] = scene.places[i].x1;
    for (i = 0; i < 3; i++) {
        D_801518E4[i].node.pos.vx = D_80163C80[i].x;
        D_801518E4[i].node.pos.vy = D_80163C80[i].y;
        D_801518E4[i].node.pos.vz = D_80163C80[i].z;
    }
}

#ifdef NON_MATCHING
/* Repeated `andi` of the (K&R) char parameter; two addu operand orders. */
void battle_setup_member_model(i)
unsigned char i;
{
    int k;
    unsigned char *settings;
    int j;

    if (scene.places[i].id == -1)
        return;
    k = D_80151200[i].model;
    VIEW(battle_hang_actor, void (*)(unsigned char, void *, int))(i, (int)(D_800F8384[k]->skeleton + (unsigned char *)D_800F8384[k]), 0);
    settings = D_800F8384[k]->settings;
    D_801518E4[i].weapon = settings[2];
    D_801518E4[i].size = *(short *)(settings + 4);
    D_801518E4[i].shadow_w = *(short *)(settings + 6);
    D_801518E4[i].shadow_l = *(short *)(settings + 8);
    D_801518E4[i].shadow_z = *(short *)(settings + 0xA);
    D_801518E4[i].model = *(short *)settings;
    D_80151200[i].x26 = *(short *)(settings + 0xC);
    D_80151200[i].x28 = *(short *)(settings + 0xE);
    D_80151200[i].x2A = *(short *)(settings + 0x10);
    D_80151200[i].x2E = 0;
    D_80151200[i].x30 = *(short *)(settings + 0x64);
    for (j = 0; j < 4; j++)
        D_80151200[i].scale4[j] = ((short *)(settings + 0x44))[j];
    for (j = 0; j < 6; j++) {
        (&D_80151200[i].points[0].eye.x)[j] = ((short *)(settings + 0x4C))[j];
        (&D_80151200[i].points[1].eye.x)[j] = ((short *)(settings + 0x58))[j];
    }
    if (D_801518E4[i].weapon & 0x80) {
        battle_set_parent(&D_801518E4[i].node.m, &D_800FA6D8[i].bones[0]);
        VIEW(battle_load_weapon_skeleton, void (*)(void *, void *, int))(&D_800FA6D8[i].x3C, (unsigned short *)D_80163F34[i], i);
    }
    for (k = 0; k < 16; k++)
        D_801518E4[i].bone[k] = settings[0x12 + k];
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_setup_member_model);
#endif

#ifdef NON_MATCHING
/* GCC hoists the jump table address out of the loop into a register; branch order of the facing cases. */
void battle_setup_enemy_models(void)
{
    BattleModelFile *f;
    int i, j;

    for (i = 4; i < D_800F7DF4.enemies + 4; i++)
        D_80151200[i].model = 0;
    for (i = 3; i < D_800F7DF4.count + 3; i++)
        D_800F8384[i]->settings += (int)D_800F8384[i];
    for (i = 3; i < D_800F7DF4.count + 3; i++) {
        unsigned int *p = (unsigned int *)D_800F8384[i]->settings;

        for (j = 0; j < 8; j++)
            p[9 + j] += (int)D_800F8384[i]->settings;
    }
    for (i = 3; i < D_800F7DF4.count + 3; i++) {
        unsigned int *p = (unsigned int *)D_800F8384[i]->settings;

        for (j = 0; j < 32; j++)
            p[0x1A + j] += (int)D_800F8384[i]->settings;
    }
    for (i = 4; i < D_800F7DF4.enemies + 4; i++)
        battle_setup_enemy_model(i);
    for (i = 4; i < D_800F7DF4.enemies + 4; i++) {
        D_80163788[i - 4] = scene.places[i].x1;
        D_80163C80[i].x = D_800F7DF4.enemy[i - 4].x;
        D_80163C80[i].y = D_800F7DF4.enemy[i - 4].y;
        D_80163C80[i].z = D_800F7DF4.enemy[i - 4].z;
        D_801518E4[i].node.rot.vz = 0;
        D_801518E4[i].node.rot.vx = 0;
        switch (D_800FA6D0) {
        case 1:
            D_801518E4[i].home_facing = 0x800;
            D_801518E4[i].node.rot.vy = 0;
            break;
        case 3:
        case 5:
        case 6:
        case 7:
            if (D_80163C80[i].z >= 0) {
                D_801518E4[i].node.rot.vy = 0x800;
                D_801518E4[i].home_facing = 0x800;
            } else {
                D_801518E4[i].node.rot.vy = 0;
                D_801518E4[i].home_facing = 0;
            }
            break;
        case 2:
        case 4:
        default:
            if (D_80163C80[i].z < 0) {
                D_801518E4[i].node.rot.vy = 0x800;
                D_801518E4[i].home_facing = 0x800;
            } else {
                D_801518E4[i].node.rot.vy = 0;
                D_801518E4[i].home_facing = 0;
            }
            break;
        }
    }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_setup_enemy_models);
#endif

#ifdef NON_MATCHING
/* Same char-parameter `andi` pattern; register allocation. */
void battle_setup_enemy_model(i)
unsigned char i;
{
    unsigned char *settings;
    int j, k;

    if (D_80151200[i].model == 6)
        k = 6;
    else
        k = D_800F7DF4.enemy[i - 4].model;
    VIEW(battle_hang_actor, void (*)(unsigned char, void *, int))(i, (int)(D_800F8384[k]->skeleton + (unsigned char *)D_800F8384[k]), 1);
    settings = D_800F8384[k]->settings;
    D_801518E4[i].weapon = settings[2];
    D_801518E4[i].size = *(short *)(settings + 4);
    D_801518E4[i].shadow_w = *(short *)(settings + 6);
    D_801518E4[i].shadow_l = *(short *)(settings + 8);
    D_801518E4[i].shadow_z = *(short *)(settings + 0xA);
    D_801518E4[i].far[0] = D_801518E4[i].far[1] = D_801518E4[i].far[2] = 0;
    D_801518E4[i].model = D_800F7DF4.ids[k - 3];
    if (*(short *)settings)
        D_801518E4[i].weapon |= 0x40;
    D_80151200[i].x26 = *(short *)(settings + 0xC);
    D_80151200[i].x28 = *(short *)(settings + 0xE);
    D_80151200[i].x2E = 0;
    D_80151200[i].x2A = *(short *)(settings + 0xC) - 900;
    D_80151200[i].x30 = *(short *)(settings + 0x64);
    for (j = 0; j < 4; j++)
        D_80151200[i].scale4[j] = ((short *)(settings + 0x44))[j];
    for (j = 0; j < 6; j++) {
        (&D_80151200[i].points[0].eye.x)[j] = ((short *)(settings + 0x4C))[j];
        (&D_80151200[i].points[1].eye.x)[j] = ((short *)(settings + 0x58))[j];
    }
    scene.places[i].x4 = D_801518E4[i].weapon & 0x3F;
    if (D_801518E4[i].weapon & 0x80) {
        battle_set_parent(&D_801518E4[i].node.m, &D_800FA6D8[i].bones[0]);
        /* the weapon, the section before the TIM */
        VIEW(battle_load_weapon_skeleton, void (*)(void *, void *, int))(&D_800FA6D8[i].x3C,
                     (unsigned short *)(((unsigned int *)D_800F8384[k])[D_800F8384[k]->count - 1] + (unsigned char *)D_800F8384[k]), i);
    }
    for (k = 0; k < 16; k++)
        D_801518E4[i].bone[k] = settings[0x12 + k];
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_setup_enemy_model);
#endif

void battle_set_enemy_pages(void)
{
    int i, j;

    for (i = 0; i < D_800F7DF4.count; i++) {
        for (j = 4; j < 10; j++) {
            if (D_801518E4[j].model == D_800F7DF4.ids[i]) {
                if (scene.setup.area == 0x4E)
                    VIEW(battle_parts_call, void (*)(short, short))(j, i + 0x13);
                else
                    VIEW(battle_parts_call, void (*)(short, short))(j, i + 0x12);
                break;
            }
        }
    }
    D_801518E4[3].x16 = 0x240;
    if (scene.setup.area == 0x4E)
        D_801518E4[4].x16 = 0;
    else
        D_801518E4[4].x16 = 0x300;
    D_801518E4[5].x16 = 0x3C0;
    D_801518E4[6].x16 = 0x480;
    D_801518E4[7].x16 = 0x540;
    D_801518E4[8].x16 = 0x600;
    D_801518E4[9].x16 = 0x6C0;
    for (i = 4; i < 10; i++) {
        battle_set_parent(&D_801518E4[i].node.m, &D_801518E4[i].bones[49]);
        D_801518E4[i].node.pos.vx = D_80163C80[i].x;
        D_801518E4[i].node.pos.vy = D_80163C80[i].y;
        D_801518E4[i].node.pos.vz = D_80163C80[i].z;
    }
}

void battle_reset_actor_place(i)
unsigned char i;
{
    int j;

    D_801518E4[i].node.pos.vx = D_80163C80[i].x;
    D_801518E4[i].node.pos.vy = D_80163C80[i].y;
    D_801518E4[i].node.pos.vz = D_80163C80[i].z;
    D_801518E4[i].scale = 0x1000;
    D_80151200[i].scale[0] = D_80151200[i].scale[1] = D_80151200[i].scale[2] = 0x1000;
    D_80151200[i].flagsC = 0;
    D_80151200[i].flags = 0;
    for (j = 0; j < D_801518E4[i].bone_count; j++)
        D_801518E4[i].bones[j].pos.vy = 0;
}

#ifdef NON_MATCHING
/* v0/v1 swapped in the weapon index. */
void battle_copy_member_model(int slot)
{
    unsigned int *file = (unsigned int *)0x801B0000;
    PartyMember *m;

    func_8001C3CC(D_80103200 + slot * 0xF000, (void *)0x801B0000, file[file[0] - 16]);
    m = party_member(slot);
    func_8001C3CC(D_80163F34[slot], (unsigned char *)file + file[file[0] + (m->weapon.pad9[0] & 0xF) - 15], 0x1000);
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_copy_member_model);
#endif

int battle_copy_enemy_model(int enemy)
{
    unsigned int *file = (unsigned int *)0x801B0000;

    func_8001C3CC(((unsigned char * *)D_800F8384)[enemy + 3], (void *)0x801B0000, file[file[0]]);
    return file[file[0]];
}

#ifdef NON_MATCHING
/* Operand order of one addu in the loop. */
void battle_load_enemy_tim(int enemy)
{
    unsigned int *file = (unsigned int *)0x801B0000;
    int i;

    if (scene.setup.area == 0x4E)
        battle_queue_tim((unsigned char *)file + file[file[0]], enemy + 0x13, 0, 0);
    else
        battle_queue_tim((unsigned char *)file + file[file[0]], enemy + 0x12, 0, (enemy + 3) * 3);
    for (i = 4; i < D_800F7DF4.enemies + 4; i++) {
        if (D_800F7DF4.enemy[i - 4].model == enemy + 3)
            VIEW(battle_copy_tim_clut, void (*)(void *, int))((unsigned int *)((unsigned char *)file + file[file[0]]), i);
    }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_load_enemy_tim);
#endif

void battle_load_member_tim(int slot)
{
    unsigned int *file;
    int page, palette, size;

    switch (slot) {
    case 0:
        page = 0;
        palette = 0;
        size = 0;
        break;
    case 1:
        page = 0x10;
        palette = 1;
        size = 0xC0;
        break;
    case 2:
        page = 0x11;
        palette = 2;
        size = 0x180;
        break;
    }
    if (scene.places[slot].id == -1)
        return;
    file = (unsigned int *)0x801B0000;
    battle_queue_tim((unsigned char *)file + file[file[0] - 16], page, 0, slot * 3);
    VIEW(battle_copy_tim_clut, void (*)(void *, int))((unsigned int *)((unsigned char *)file + file[file[0] - 16]), palette);
    D_801518E4[slot].x16 = size;
    battle_set_parent(&D_801518E4[slot].node.m, &D_801518E4[slot].bones[49]);
}

void battle_start_fades_s(short a)
{
    battle_start_fades(a);
}

void battle_mark_actor_parts(short i)
{
    int j;

    for (j = 0; j < D_801518E4[i].bone_count; j++)
        D_801518E4[i].part_flags[j] |= 8;
    for (j = 0; j < D_800FA714[i].count; j++)
        D_800FA714[i].x2[j] |= 8;
}

void battle_start_fades(short i)
{
    if (D_801518E4[i].flags3E & 2) {
        D_801518E4[i].flags3E &= ~2;
        TASK = battle_move_task_start(battle_fade_out_task);
        D_801620AC[TASK].t.x6 = i;
        D_801620AC[TASK].t.x4 = D_800F8374;
        D_801518E4[i].x14 = 0;
        D_801620AC[TASK].t.x8 = D_801518E4[i].far[0] / D_800F8374;
        D_801620AC[TASK].t.xA = D_801518E4[i].far[1] / D_800F8374;
        D_801620AC[TASK].t.xC = D_801518E4[i].far[2] / D_800F8374;
        D_801620AC[TASK].t.xE = 0x1000 / D_800F8374;
        battle_mark_actor_parts(i);
    }
    if (D_801518E4[i].flags3E & 4) {
        D_801518E4[i].flags3E &= ~4;
        TASK = battle_move_task_start(battle_fade_in_task);
        D_801620AC[TASK].t.x6 = i;
        D_801620AC[TASK].t.x4 = D_800F8374;
        D_801518E4[i].x14 = 0x1000;
        D_801620AC[TASK].t.x8 = D_801518E4[i].far[0] / D_800F8374;
        D_801620AC[TASK].t.xA = D_801518E4[i].far[1] / D_800F8374;
        D_801620AC[TASK].t.xC = D_801518E4[i].far[2] / D_800F8374;
        D_801620AC[TASK].t.xE = 0x1000 / D_800F8374;
        if (i == 3) {
            D_801518E4[i].flags25 &= ~4;
            battle_mark_actor_parts(3);
        }
        if (i < 4 || (D_800F7DF4.enemy[i - 4].flags & 1))
            D_801518E4[i].flags25 &= ~4;
        battle_mark_actor_parts(i);
    }
}

void battle_fade_out_task(void)
{

    ACTOR = D_801620AC[D_801590D0].t.x6;
    if (!D_801620AC[D_801590D0].t.x4) {
        D_801518E4[ACTOR].x14 = 0;
        D_801518E4[ACTOR].flags25 |= 4;
        D_801620AC[D_801590D0].t.state = -1;
        D_80151200[ACTOR].x35 = 0;
        return;
    }
    D_801518E4[ACTOR].x14 += D_801620AC[D_801590D0].t.xE;
    D_801518E4[ACTOR].far[0] -= D_801620AC[D_801590D0].t.x8;
    D_801518E4[ACTOR].far[1] -= D_801620AC[D_801590D0].t.xA;
    D_801518E4[ACTOR].far[2] -= D_801620AC[D_801590D0].t.xC;
    D_80151200[ACTOR].x35 = 1;
    D_801620AC[D_801590D0].t.x4--;
}

void battle_fade_in_task(void)
{
    int j;

    ACTOR = D_801620AC[D_801590D0].t.x6;
    if (!D_801620AC[D_801590D0].t.x4) {
        D_801518E4[ACTOR].x14 = 0;
        for (j = 0; j < D_801518E4[ACTOR].bone_count; j++)
            D_801518E4[ACTOR].part_flags[j] &= ~8;
        for (j = 0; j < D_800FA714[ACTOR].count; j++)
            D_800FA714[ACTOR].x2[j] &= ~8;
        D_801620AC[D_801590D0].t.state = -1;
        D_80151200[ACTOR].x35 = 0;
        D_801518E4[ACTOR].flags3E |= 0x20;
        return;
    }
    D_801518E4[ACTOR].x14 -= D_801620AC[D_801590D0].t.xE;
    D_801518E4[ACTOR].far[0] += D_801620AC[D_801590D0].t.x8;
    D_801518E4[ACTOR].far[1] += D_801620AC[D_801590D0].t.xA;
    D_801518E4[ACTOR].far[2] += D_801620AC[D_801590D0].t.xC;
    D_80151200[ACTOR].x35 = 1;
    D_801620AC[D_801590D0].t.x4--;
}

#ifdef NON_MATCHING
/* x3E's store goes through its own pointer, which shifts register allocation (mostly renames). */
void battle_reset_actors(int first, int end)
{
    int i;

    for (i = first; i < end; i++) {
        D_801518E4[i].x24 = 0x1F;
        D_801518E4[i].flags25 = 0x80;
        D_801518E4[i].x14 = 0;
        D_801518E4[i].far[0] = 0;
        D_801518E4[i].far[1] = 0;
        D_801518E4[i].far[2] = 0;
        if (i >= 4) {
            if (!(D_800F7DF4.enemy[i - 4].flags & 4))
                D_801518E4[i].flags25 = 0;
            if (!(D_800F7DF4.enemy[i - 4].flags & 1))
                D_801518E4[i].flags25 |= 4;
        }
        D_801518E4[i].script = 0;
        D_801518E4[i].scale = 0x1000;
        D_80151200[i].scale[0] = D_80151200[i].scale[1] = D_80151200[i].scale[2] = 0x1000;
        D_801518E4[i].x26 = D_801518E4[i].flags3E = 1;
        D_80151200[i].step_mode = 0;
    }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_reset_actors);
#endif

void battle_run_action_queue(void)
{
    int t;

    while (D_80163798[D_801590E0].attacker != -1) {
        switch (D_80163798[D_801590E0].kind) {
        case 5:
            D_801518E4[D_80163798[D_801590E0].attacker].flags3E |= 0x20;
            D_80151200[D_80163798[D_801590E0].attacker].flags = scene.places[D_80163798[D_801590E0].attacker].x8;
            if (D_80151200[D_80163798[D_801590E0].attacker].flags != 0x10 &&
                D_80151200[D_80163798[D_801590E0].attacker].flags != 0x20)
                D_801518E4[D_80163798[D_801590E0].attacker].node.rot.vy =
                    D_801518E4[D_80163798[D_801590E0].attacker].home_facing;
            battle_frame();
            D_801590E0++;
            break;
        case 0:
            battle_task60_start(battle_fade_white_task);
            battle_frame();
            D_801590E0++;
            break;
        case 2:
            VIEW(battle_queue_message, void (*)(short, unsigned char, unsigned char, unsigned char))(D_80163798[D_801590E0].x6, D_80163798[D_801590E0].script,
                         D_80163798[D_801590E0].command, D_80163798[D_801590E0].effect);
            battle_frame();
            D_801590E0++;
            break;
        case 4:
            if (D_800F7DE4) {
                D_800F7DE4 = 0;
                *(int *)0x1F800004 = D_80163798[D_801590E0].script << 8;
                *(int *)0x1F800008 = D_801518E4[D_80163798[D_801590E0].attacker].scale;
                t = battle_task_start(battle_lift_effect_task);
                if (*(int *)0x1F800004 < *(int *)0x1F800008)
                    D_80162978[t].t.x2 = (*(int *)0x1F800008 - *(int *)0x1F800004) / D_80163798[D_801590E0].x6;
                else
                    D_80162978[t].t.x2 = (*(int *)0x1F800004 - *(int *)0x1F800008) / D_80163798[D_801590E0].x6;
                D_801518E4[D_80163798[D_801590E0].attacker].x26 = 0;
                D_80162978[t].t.x6 = D_80163798[D_801590E0].attacker;
                D_80162978[t].t.x4 = D_80163798[D_801590E0].x6;
                D_80163798[D_801590E0].camera = -1;
            }
            battle_frame();
            if (D_800F7DE4)
                D_801590E0++;
            break;
        case 3:
            if (D_800F7DE4) {
                D_800F7DE4 = 0;
                battle_start_camera();
                D_801590CC = D_800FA9D0[D_80163798[D_801590E0].xA].x1;
                D_801518E4[D_801590CC].x26 = 1;
                battle_start_action();
                D_800F9774 = 0;
                while (D_800FA9D0[D_80163798[D_801590E0].xA].actor != -1) {
                    battle_add_action_target();
                    D_80163798[D_801590E0].xA++;
                }
                D_801517BC = 1;
                battle_gather_actor_masks();
            }
            battle_frame();
            if (D_800F7DE4)
                D_801590E0++;
            break;
        case 1:
            if (D_800F7DE4) {
                D_800F7DE4 = 0;
                battle_start_camera();
                D_801590CC = D_80163798[D_801590E0].attacker;
                D_801518E4[D_801590CC].flags3E |= 1;
                D_801518E4[D_801590CC].x26 = 0;
                battle_start_action();
                D_800F9774 = 0;
                while (D_800FA9D0[D_80163798[D_801590E0].xA].actor != -1) {
                    D_800FAFE0 = D_800FA9D0[D_80163798[D_801590E0].xA].x1;
                    battle_add_action_target();
                    if (D_800F9774 == 1) {
                        D_80161EEC = D_800F99E8 = D_800FA6D4 = D_800FA9D0[D_80163798[D_801590E0].xA].actor;
                        if (D_800FA9D0[D_80163798[D_801590E0].xA].x2 == 9)
                            D_800F99E8 = D_800FA9D0[D_80163798[D_801590E0].xA].x1;
                        D_801031F0 = 0;
                    } else {
                        D_800F99E8 = D_80161EEC = D_800FA6D4 = 0xF;
                        D_801031F0 = 1;
                    }
                    D_80163798[D_801590E0].xA++;
                }
                battle_gather_actor_masks();
            }
            D_801517BC = 0;
            battle_frame();
            if (D_800F7DE4)
                D_801590E0++;
            break;
        }
    }
    D_801590E0 = 0;
    battle_frame();
}

void battle_start_action(void)
{
    if (D_800FA6D0 == 2 && D_801590CC < 4) {
        D_801518E4[D_801590CC].home_facing = 0x800;
        D_801518E4[D_801590CC].node.rot.vy = 0x800;
    }
    if (D_800FA6D0 == 1 && D_801590CC >= 4) {
        D_801518E4[D_801590CC].home_facing = 0x800;
        D_801518E4[D_801590CC].node.rot.vy = 0x800;
    }
    D_801518E4[D_801590CC].script = D_80163798[D_801590E0].script;
    D_801518E4[D_801590CC].effect = D_80163798[D_801590E0].effect;
    D_801518E4[D_801590CC].kind = D_80163798[D_801590E0].command;
    D_80163B38 = 0;
    D_80162090 = 0;
    D_80151200[D_801590CC].x3E = D_80163798[D_801590E0].x6;
    battle_clear_hits();
}

void battle_clear_hits(void)
{
    int i;

    for (i = 0; i < 0x4E; i++) {
        D_801517F0[i] = 0xFF;
        D_80163CC0[i].place = 0;
        D_80163CC0[i].flags = 0;
        D_80163CC0[i].x4 = 0;
    }
}

void battle_add_action_target(void)
{
    D_801517F0[D_800F9774] = D_80163CC0[D_800F9774].place = D_800FA9D0[D_80163798[D_801590E0].xA].actor;
    D_80163CC0[D_800F9774].flags = D_800FA9D0[D_80163798[D_801590E0].xA].flags;
    D_80163CC0[D_800F9774].x4 = D_800FA9D0[D_80163798[D_801590E0].xA].status;
    D_801518E4[D_80163CC0[D_800F9774].place].idle_script = D_800FA9D0[D_80163798[D_801590E0].xA].x2;
    D_800F99EC[D_800F9774].x0 = D_800F9F3C[D_800FA9D0[D_80163798[D_801590E0].xA].x3].damage;
    D_800F99EC[D_800F9774].x2 = D_800F9F3C[D_800FA9D0[D_80163798[D_801590E0].xA].x3].flags;
    D_800F99EC[D_800F9774].x8 = D_800FA9D0[D_80163798[D_801590E0].xA].x3;
    D_800F99EC[D_800F9774].xA = D_80163798[D_801590E0].xA;
    if (D_800FA9D0[D_80163798[D_801590E0].xA].x3 == -1) {
        D_800F99EC[D_800F9774].x4 = -1;
        D_800F99EC[D_800F9774].x6 = -1;
    } else {
        D_800F99EC[D_800F9774].x4 = D_800F9F3C[D_800FA9D0[D_80163798[D_801590E0].xA].x3].xA;
        D_800F99EC[D_800F9774].x6 = D_800F9F3C[D_800FA9D0[D_80163798[D_801590E0].xA].x3].xC;
    }
    D_800F9774++;
}

void battle_gather_actor_masks(void)
{
    int i;

    D_800FA69C = 0;
    D_80163608 = 0;
    D_80162088 = 0;
    D_80161DE8 = 0;
    D_800F836C = 0;
    D_801517B4 = 0;
    D_80151774 = 0;
    for (i = 0; i < D_800F9774; i++) {
        D_80151774 = 1 << D_80163CC0[i].place | D_80151774;
        if (D_80163CC0[i].flags & 1) {
            D_801517B4 = 1 << D_80163CC0[i].place | D_801517B4;
        }
        if (D_80163CC0[i].flags & 2) {
            D_800F836C = 1 << D_80163CC0[i].place | D_800F836C;
        }
        if (D_80163CC0[i].flags & 4) {
            D_80161DE8 = 1 << D_80163CC0[i].place | D_80161DE8;
        }
        if (D_80163CC0[i].flags & 8) {
            D_80162088 = 1 << D_80163CC0[i].place | D_80162088;
        }
        if (D_80163CC0[i].flags & 0x10) {
            D_80163608 = 1 << D_80163CC0[i].place | D_80163608;
        }
        if (D_80163CC0[i].flags & 0x20) {
            D_800FA69C = 1 << D_80163CC0[i].place | D_800FA69C;
        }
    }
}

void battle_cd_wait(void)
{
    char unused[8]; /* the game's frame has 8 bytes of locals no code reaches */

    while (D_80062D99) {
        battle_cd_step();
    }
    D_80062D98 = 0;
}

void battle_cd_step(void)
{
    D_801518DC = cd_step();
}

void battle_frame(void)
{
    int i;

    battle_cd_step();
    func_80044244(&D_801517C0->tail[13], 16);
    func_8004418C(D_801517C0->tail, 2);
    func_8004418C(&D_801517C0->tail[2], 2);
    func_80044244(D_801517C0->ot, 0x1000);
    func_80044244(&D_801517C0->tail[4], 9);
    func_8004418C(&D_801517C0->tail[29], 2);
    func_8004418C(&D_801517C0->tail[31], 2);
    D_80163C74 = !D_800F8368 ? (void *)0x80168000 : (void *)0x80184000;
    battle_link_shadow_mode(1);
    battle_run_messages();
    battle_frame_update();
    for (i = 0; i < 10; i++) {
        if (!D_801518E4[i].x26) {
            D_800F7DE4 = 0;
            break;
        }
        if (!D_80162080) {
            D_800F7DE4 = 1;
        } else {
            D_800F7DE4 = 0;
        }
    }
    battle_loop_frame();
    battle_link_shadow_mode(2);
    battle_draw_help(&D_801517C0->tail[29]);
    if (!D_800F9D94) {
        func_80043938(1);
        D_800F9D94 = 1;
    }
    if (scene.x15E & 2) {
        battle_draw_clock(&D_801517C0->tail[29], 16, 16, *&D_8009D268); /* through its address, as the game reads it */
    }
    D_800FA9B8 = VSync(1);
    battle_flush_vram_queue();
    battle_cd_step();
    D_80158D08 = battle_end_frame();
    SetGeomScreen(D_80162084);
    D_801516F4++;
    battle_cd_wait();
    battle_keep_screen_points();
    D_801516A0 = D_800F198C;
}

void battle_enter_effect(int start)
{
    if (start) {
        VIEW(battle_start_effect, void (*)(int))(D_801590CC);
        D_801517BC = 0;
    }
}

void battle_take_idle_scripts(void)
{
    int i;

    for (i = 0; i < 10; i++) {
        D_80163784[i] = scene.places[i].x1;
        if (!(D_80151200[i].flagsC & 8) && D_801518E4[i].script != D_80163784[i] && D_801518E4[i].x26 == 1) {
            D_801518E4[i].flags3E |= 1;
            D_801518E4[i].script = D_80163784[i];
        }
    }
    D_80163784[3] = 0;
}

void battle_link_shadow_mode(int abr)
{
    DR_MODE *p;

    func_80044A68(D_80163C74, 1, 1, (abr & 3) << 5, 0);
    p = D_80163C74;
    D_80163C74 = p + 1;
    AddPrim(&D_801517C0->tail[2], p);
}

void battle_draw_actors(void)
{
    int i;

    for (i = 0; i < 3; i++) {
        if (D_80151200[i].flagsC & 1) {
            battle_draw_enemies();
            battle_draw_party();
            return;
        }
    }
    battle_draw_party();
    battle_draw_enemies();
}

void battle_frame_update(void)
{
    battle_draw_stage();
    if (D_801635FC) {
        D_801635FC--;
    }
    switch (D_80163C7C) {
    case 0:
    case 1:
    case 6:
        break;
    case 2:
        battle_step_enemy_scripts();
        battle_move_tasks_run();
        battle_draw_enemies();
        break;
    case 3:
    case 4:
    case 5:
    default:
        battle_step_party_scripts();
        battle_step_enemy_scripts();
        battle_enter_effect(D_801517BC);
        battle_move_tasks_run();
        battle_cd_step();
        battle_draw_actors();
        battle_handle_messages();
        break;
    }
    battle_cd_step();
    battle_project_actors();
    D_80151694 = scene.targets;
    battle_check_end_cameras();
    VIEW(battle_camera_update, void (*)(int, int))(D_800F8370, D_801518E4[D_801590CC].effect);
    VIEW(battle_camera_choose, void (*)(int))(D_800F8370);
    battle_take_idle_scripts();
    SetFarColor(0, 0, 0);
    battle_task60_run();
    battle_tasks_run();
    battle_update_camera(&D_800FA63C, &D_800FA958, (short *)&D_80158D00, (short *)&D_801031E8);
    battle_fade_all_palettes();
}

void battle_check_end_cameras(void)
{
    int i;

    if (D_800F7ED4 != 100 && D_800FA6B8) {
        battle_read_fanfare();
        D_80163C7C = 5;
        battle_unpause();
        D_800F7ED4 = 100;
        D_80163798[D_801590E0].camera = -3;
        battle_start_camera();
        for (i = 0; i < 3; i++) {
            D_801518E4[i].flags3E |= 0x20;
            D_80151200[i].flags = scene.places[i].x8;
        }
    }
    if (D_800F9D98 != 100 && (D_800707BE & 1)) {
        D_80163C7C = 5;
        battle_unpause();
        D_800F9D98 = 100;
        D_80163798[D_801590E0].camera = -1;
        battle_start_camera();
    }
    if (!D_801590D8 && D_80163B80) {
        battle_load_end_music();
        D_801590D8 = 1;
    }
    if (D_800F9D9C != 100 && (D_800707BE & 8)) {
        for (i = 0; i < 3; i++) {
            D_801518E4[i].flags3E |= 1;
            D_801518E4[i].script = scene.places[i].x1;
            D_801518E4[i].flags3E |= 0x20;
            D_80151200[i].flags = scene.places[i].x8;
        }
        D_800F9D9C = 100;
        D_80163C7C = 5;
        battle_unpause();
        D_80163798[D_801590E0].camera = -1;
        battle_start_camera();
    }
}

short battle_find_id(int id)
{
    int i;

    for (i = 0; i < 0x4E; i++) {
        if (id == D_801517F0[i]) {
            return i;
        }
    }
#ifdef NON_MATCHING
    return 0; /* the game falls off with the loop's last test, 0, in v0 */
#endif
    FALL_OFF;
}

void battle_start_actor_task(int id)
{
    int slot = battle_task_start(battle_task_hit2);

    D_80162978[slot].t.x4 = 0;
    D_80162978[slot].t.x8 = id;
    battle_fill_actor_task(battle_find_id(id), slot);
}

void battle_start_actor_task2(int id, int actor)
{
    int slot = battle_task_start(battle_task_hit2);

    D_80162978[slot].t.x4 = 0;
    D_80162978[slot].t.x8 = id;
    battle_fill_actor_task(actor, slot);
    if (D_80163CC0[actor].flags & 4) {
        D_80151200[id].flagsC |= 0x10;
    } else {
        D_80151200[id].flagsC &= ~0x10;
    }
}

void battle_fill_actor_task(int n, int slot)
{
    D_80162978[slot].t.xA = D_800F99EC[n].x0;
    D_80162978[slot].t.xE = D_800F99EC[n].x2;
    D_80162978[slot].t.xC = D_801590CC;
    D_80162978[slot].t.x10 = D_800F99EC[n].x4;
    D_80162978[slot].t.x14 = D_800F99EC[n].x6;
    D_80162978[slot].t.x6 = D_800F99EC[n].x8;
    D_80162978[slot].t.x18 = D_800F8CF0;
    D_80162978[slot].t.x19 = D_800F99EC[n].xA;
}

void battle_handle_messages(void)
{
    BattleHitRequest *msg;
    int actor;
    int kind;

    while ((kind = battle_take_hit(&msg))) {
        switch (kind) {
        case 4:
        case 5:
            actor = msg->actor;
            D_800F8378 = 0;
            battle_start_actor_task(actor);
            D_801518E4[actor].flags3E |= 0x20;
            D_80151200[actor].flags = D_80163CC0[battle_find_id(actor)].x4;
            break;
        case 9:
            D_800F8378 = 0;
            battle_start_actor_task(msg->actor);
            break;
        case 10:
            D_800F8378 = 1;
            actor = msg->actor;
            battle_start_actor_task2(actor, msg->x10);
            D_801518E4[actor].flags3E |= 0x20;
            D_80151200[actor].flags = D_80163CC0[battle_find_id(actor)].x4;
            D_80163B38++;
            break;
        case 1:
            D_80151778[0] = msg->x4;
            D_80151778[1] = msg->x6;
            D_80151778[2] = msg->x8;
            D_800FAFE8 = msg->x10;
            battle_task_start(battle_task_actor3);
            D_800F8364 = 0;
            break;
        case 2:
            D_800F8364 = 0xFF;
            break;
        case 6:
            actor = msg->actor;
            battle_actor_model2(actor);
            D_801518E4[actor].x26 = 1;
            break;
        case 7:
            cd_read_lzs(D_800E8C90[msg->x10].lba, D_800E8C90[msg->x10].size, msg->dest, 0);
            battle_cd_step();
            break;
        case 3:
        case 8:
            break;
        }
    }
}

void battle_actor_ready(unsigned char actor)
{
    D_801518E4[actor].x26 = 1;
    D_801518E4[actor].flags25 &= 0x7F;
    D_80151200[actor].flagsC &= ~0x20;
}

void battle_step_party_scripts(void)
{
    BattleModelFile *model;
    int i;

    for (i = 0; i < 3; i++) {
        if (scene.places[i].id == -1) {
            continue;
        }
        battle_start_fades_s(i);
        if (!(D_801518E4[i].flags25 & 2)) {
            model = D_800F8384[D_80151200[i].model];
            VIEW(battle_run_action_script, void (*)(int, unsigned char **, int *, BattleModelFile *))(i, (unsigned char **)(model->settings + 0x68), &model->anims[0], model);
        }
    }
}

void battle_step_enemy_script(int actor, int unused_a, int unused_b)
{
    BattleModelFile *model;
    int m;

    if (D_80151200[actor].model == 6) {
        m = 6;
    } else {
        m = D_800F7DF4.enemy[actor - 4].model;
    }
    model = D_800F8384[m];
    VIEW(battle_run_action_script, void (*)(int, unsigned char **, int *, BattleModelFile *))(actor, (unsigned char **)(model->settings + 0x68), &model->anims[0], model);
}

void battle_step_enemy_scripts(void)
{
    int unset_a, unset_b; /* never given values: the game passes garbage registers */
    int i;

    for (i = 4; i < D_800F7DF4.enemies + 4; i++) {
        battle_start_fades_s(i);
        if (!(D_801518E4[i].flags25 & 0x40) && !(D_801518E4[i].flags25 & 2)) {
            battle_step_enemy_script(i, unset_a, unset_b);
        }
    }
    for (i = 4; i < D_800F7DF4.enemies + 4; i++) {
        if (!(D_801518E4[i].flags25 & 0x40) && !(D_801518E4[i].flags25 & 2) && (D_801518E4[i].flags3E & 1) &&
            (D_80151200[i].flagsC & 4)) {
            battle_step_enemy_script(i, unset_a, unset_b);
        }
    }
}

void battle_project_actors(void)
{
    long sxy, p, flag;
    int i;

    if ((config & 0x300) == 0x100) {
        for (i = 0; i < 3; i++) {
            D_80163A9C[i].parent = D_801518E4[i].node.parent;
            D_80163A9C[i].pos.vx = D_801518E4[i].node.pos.vx;
            D_80163A9C[i].pos.vy = -500;
            D_80163A9C[i].pos.vz = D_801518E4[i].node.pos.vz;
            D_80163A9C[i].rot.vx = D_801518E4[i].node.rot.vx;
            D_80163A9C[i].rot.vy = D_801518E4[i].node.rot.vy;
            D_80163A9C[i].rot.vz = D_801518E4[i].node.rot.vz;
            RotMatrixYXZ(&D_80163A9C[i].rot, &D_80163A9C[i].m);
            battle_node_under_parent(&D_80163A9C[i]);
            RotTransPers(&D_800E7D08, &sxy, &p, &flag);
            D_801516FC[i].x = sxy;
            D_801516FC[i].y = sxy >> 16;
        }
        for (i = 4; i < 10; i++) {
            SetRotMatrix(&D_801518E4[i].bones[D_801518E4[i].bone[0]].m);
            SetTransMatrix(&D_801518E4[i].bones[D_801518E4[i].bone[0]].m);
            RotTransPers(&D_800E7D08, &sxy, &p, &flag);
            D_801516FC[i].x = sxy;
            D_801516FC[i].y = sxy >> 16;
        }
    } else {
        for (i = 0; i < 10; i++) {
            SetRotMatrix(&D_801518E4[i].bones[D_801518E4[i].bone[0]].m);
            SetTransMatrix(&D_801518E4[i].bones[D_801518E4[i].bone[0]].m);
            RotTransPers(&D_800E7D08, &sxy, &p, &flag);
            D_801516FC[i].x = sxy;
            D_801516FC[i].y = sxy >> 16;
        }
    }
}

void battle_keep_screen_points(void)
{
    int i;

    for (i = 0; i < 10; i++) {
        D_801516FC[i].x0 = D_801516FC[i].x;
        D_801516FC[i].y0 = D_801516FC[i].y;
    }
}

void battle_draw_stage(void)
{
    unsigned char *header;
    int i;

    if (!(D_800F8380 & 8) && scene.setup.area == 0x3A) {
        battle_draw_stars();
    }
    SetFarColor(D_800F5B70, D_800F5B71, D_800F5B72);
    RotMatrixYXZ(&D_800F8158[0].rot, &D_800F8158[0].m);
    battle_node_under_parent(&D_800F8158[0]);
    header = (unsigned char *)D_801590E4.offsets + D_801590E4.offsets[0] - 4;
    switch (header[0]) {
    case 0: /* a train */
        if (!(D_800F8380 & 2)) {
            battle_train_jolt();
            battle_draw_stage_section(1, D_801517C0->ot, 12, 0);
            battle_draw_stage_section(5, D_801517C0->ot, 12, 0);
            battle_draw_stage_section(6, D_801517C0->ot, 12, 0);
            battle_draw_stage_section(7, D_801517C0->ot, 12, 0);
            battle_draw_stage_section(11, D_801517C0->ot, 12, 0);
        }
        D_8016209C = SECTION1;
        if (D_800F8380 & 1) {
            break;
        }
        if (!(D_800F8380 & 4)) {
            RotMatrixYXZ(&D_800F8158[1].rot, &D_800F8158[1].m);
            battle_node_under_parent(&D_800F8158[1]);
            battle_draw_stage_section(4, &D_801517C0->tail[13], 4, 0);
            battle_draw_stage_section(3, &D_801517C0->tail[13], 4, 0);
            battle_draw_stage_section(2, &D_801517C0->tail[13], 4, 0);
        }
        battle_train_scenery(2, 1000, 30000, (short)40000);
        battle_train_scenery(3, 1000, 20000, 30000);
        battle_train_scenery(4, 1000, 10000, 20000);
        battle_train_scenery(5, 1000, 0, 10000);
        battle_train_scenery(6, 1000, -10000, 0);
        battle_train_scenery(7, 1000, -20000, -10000);
        battle_train_scenery(8, 1000, -30000, -20000);
        battle_train_scenery(9, 1000, (short)-40000, -30000);
        break;
    case 3: /* three parts turning */
        if (!(D_800F8380 & 2)) {
            battle_draw_stage_section(1, D_801517C0->tail, 0, 0);
        }
        if (!(D_800F8380 & 1)) {
            if (!(D_800F8380 & 4)) {
                battle_draw_stage_section(2, &D_801517C0->tail[13], 4, 0);
                battle_draw_stage_section(3, &D_801517C0->tail[13], 4, 0);
                battle_draw_stage_section(4, &D_801517C0->tail[13], 4, 0);
            }
            D_800F8158[1].rot.vy += 1;
            RotMatrixYXZ(&D_800F8158[1].rot, &D_800F8158[1].m);
            battle_node_under_parent(&D_800F8158[1]);
            battle_draw_stage_section(5, D_801517C0->ot, 12, 0);
            D_800F8158[2].rot.vy += 2;
            RotMatrixYXZ(&D_800F8158[2].rot, &D_800F8158[2].m);
            battle_node_under_parent(&D_800F8158[2]);
            battle_draw_stage_section(6, D_801517C0->ot, 12, 0);
            D_800F8158[3].rot.vy += 4;
            RotMatrixYXZ(&D_800F8158[3].rot, &D_800F8158[3].m);
            battle_node_under_parent(&D_800F8158[3]);
            battle_draw_stage_section(7, D_801517C0->ot, 12, 0);
        }
        D_8016209C = SECTION1;
        break;
    case 1: /* still */
        if (!(D_800F8380 & 2)) {
            battle_draw_stage_section(1, D_801517C0->tail, 0, 0);
            for (i = 5; i < header[1]; i++) {
                battle_draw_stage_section(i, D_801517C0->tail, 0, 0);
            }
        }
        D_8016209C = SECTION1;
        if (D_800F8380 & 1) {
            break;
        }
        if (!(D_800F8380 & 4)) {
            battle_draw_stage_section(2, &D_801517C0->tail[13], 4, 0);
            battle_draw_stage_section(3, &D_801517C0->tail[13], 4, 0);
            battle_draw_stage_section(4, &D_801517C0->tail[13], 4, 0);
        }
        for (i = header[1]; i < D_801590E4.count - 1; i++) {
            battle_draw_stage_section(i, D_801517C0->ot, 12, 0);
        }
        break;
    case 2: /* an elevator shaft */
        D_8016209C = SECTION1;
        if (D_800F8380 & 1) {
            break;
        }
        battle_draw_stage_section(1, D_801517C0->ot, 12, 0);
        battle_draw_stage_section(7, D_801517C0->ot, 12, 0);
        RotMatrixYXZ(&D_800F8158[1].rot, &D_800F8158[1].m);
        battle_node_under_parent(&D_800F8158[1]);
        battle_draw_stage_section(2, D_801517C0->ot, 12, 0);
        battle_draw_stage_section(8, D_801517C0->ot, 12, 0);
        RotMatrixYXZ(&D_800F8158[2].rot, &D_800F8158[2].m);
        battle_node_under_parent(&D_800F8158[2]);
        if (D_800F8158[2].pos.vy == -12500) {
            D_800F8158[2].pos.vy = 0;
        }
        D_800F8158[2].pos.vy -= 100;
        for (i = 3; i < 6; i++) {
            battle_draw_stage_section(i, D_801517C0->ot, 12, 0);
        }
        for (i = 9; i < 11; i++) {
            battle_draw_stage_section(i, D_801517C0->ot, 12, 0);
        }
        RotMatrixYXZ(&D_800F8158[4].rot, &D_800F8158[4].m);
        battle_node_under_parent(&D_800F8158[4]);
        if (!D_800F8158[4].pos.vy) {
            D_800F8158[4].pos.vy = 12500;
        }
        D_800F8158[4].pos.vy -= 100;
        for (i = 3; i < 6; i++) {
            battle_draw_stage_section(i, D_801517C0->ot, 12, 0);
        }
        for (i = 9; i < 11; i++) {
            battle_draw_stage_section(i, D_801517C0->ot, 12, 0);
        }
        RotMatrixYXZ(&D_800F8158[3].rot, &D_800F8158[3].m);
        battle_node_under_parent(&D_800F8158[3]);
        battle_draw_stage_section(6, D_801517C0->ot, 12, 0);
        battle_elevator_bob(0);
        battle_elevator_bob(1);
        break;
    case 4: /* three rings */
        if (!(D_800F8380 & 2)) {
            battle_draw_stage_section(1, &D_801517C0->tail[13], 3, 0);
            battle_draw_stage_section(5, &D_801517C0->tail[13], 3, 0);
        }
        D_8016209C = SECTION1;
        if (D_800F8380 & 1) {
            break;
        }
        if (!(D_800F8380 & 4)) {
            battle_draw_stage_section(2, &D_801517C0->tail[13], 4, 0);
            RotMatrixYXZ(&D_800F8158[4].rot, &D_800F8158[4].m);
            battle_node_under_parent(&D_800F8158[4]);
            battle_draw_stage_section(3, &D_801517C0->tail[13], 4, 0);
            battle_draw_stage_section(4, &D_801517C0->tail[13], 4, 0);
        }
        D_800F8158[1].rot.vz += 8;
        D_800F8158[1].pos.vy = -2500;
        RotMatrixYXZ(&D_800F8158[1].rot, &D_800F8158[1].m);
        battle_node_under_parent(&D_800F8158[1]);
        battle_draw_stage_section(6, D_801517C0->tail, 0, 0);
        D_800F8158[2].rot.vz += 6;
        D_800F8158[2].pos.vy = -2500;
        RotMatrixYXZ(&D_800F8158[2].rot, &D_800F8158[2].m);
        battle_node_under_parent(&D_800F8158[2]);
        battle_draw_stage_section(7, D_801517C0->tail, 0, 0);
        D_800F8158[3].rot.vz += 4;
        D_800F8158[3].pos.vy = -2500;
        RotMatrixYXZ(&D_800F8158[3].rot, &D_800F8158[3].m);
        battle_node_under_parent(&D_800F8158[3]);
        battle_draw_stage_section(8, D_801517C0->tail, 0, 0);
        break;
    case 5: /* type 1 with the backdrop on the main table */
        if (!(D_800F8380 & 2)) {
            battle_draw_stage_section(1, D_801517C0->ot, 12, 0);
            for (i = 5; i < header[1]; i++) {
                battle_draw_stage_section(i, D_801517C0->ot, 12, 0);
            }
        }
        D_8016209C = SECTION1;
        if (D_800F8380 & 1) {
            break;
        }
        if (!(D_800F8380 & 4)) {
            battle_draw_stage_section(2, &D_801517C0->tail[13], 4, 0);
            battle_draw_stage_section(3, &D_801517C0->tail[13], 4, 0);
            battle_draw_stage_section(4, &D_801517C0->tail[13], 4, 0);
        }
        for (i = header[1]; i < D_801590E4.count - 1; i++) {
            battle_draw_stage_section(i, D_801517C0->ot, 12, 0);
        }
        break;
    }
}

void battle_train_scenery(n, step, start, end)
unsigned char n;
short step, start, end;
{
    RotMatrixYXZ(&D_800F8158[n].rot, &D_800F8158[n].m);
    battle_node_under_parent(&D_800F8158[n]);
    if (D_800F8158[n].pos.vz == end) {
        D_800F8158[n].pos.vz = start;
    }
    D_800F8158[n].pos.vz = step + D_800F8158[n].pos.vz;
    battle_draw_stage_section(8, D_801517C0->ot, 12, 0);
    battle_draw_stage_section(9, D_801517C0->ot, 12, 0);
    battle_draw_stage_section(10, D_801517C0->ot, 12, 0);
}

void battle_train_jolt(void)
{
    D_800F8158[0].pos.vy = 0;
    if (!D_80163B44[0]) {
        D_800F8158[0].pos.vy = -40;
    }
    if (!D_80163B44[1]) {
        D_800F8158[0].pos.vy -= 80;
    }
    D_80163B44[0] = (D_80163B44[0] - 1) & 3;
    D_80163B44[1] = (D_80163B44[1] - 1) & 0x1F;
}

void battle_elevator_bob(int n)
{
    if (D_80163B44[n] < 16) {
        D_800F8158[n].pos.vy -= 25;
    } else {
        D_800F8158[n].pos.vy += 25;
    }
    D_80163B44[n] = (D_80163B44[n] - 1) & 0x1F;
}

#ifdef NON_MATCHING
/* The semi-transparency bit: the game has slti/sll before the stores, GCC gives srl or a branch (several forms
 * tried). */
void battle_draw_stage_section(int section, unsigned int *ot, int shift, int flags)
{
    int offset = D_801590E4.offsets[section];

    DRAW_ARGS->tpage = 0x20;
    DRAW_ARGS->clut = 0;
    DRAW_ARGS->uv = 0;
    DRAW_ARGS->model = (char *)&D_801590E4 + (offset & 0x7FFFFFFF);
    DRAW_ARGS->flags = (offset >> 31 & 1) << 3 | (flags | 0x180);
    DRAW_ARGS->shade = D_800F5B74.v;
    D_80163C74 = battle_draw_part(DRAW_ARGS, ot, shift, D_80163C74);
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_draw_stage_section);
#endif

void battle_draw_party(void)
{
    int i;

    for (i = 0; i < 3; i++) {
        if (D_801518E4[i].flags25 & 2) {
            continue;
        }
        battle_actor_status_frame(i);
        battle_draw_actor(i);
        if (D_801518E4[i].weapon & 0x80) {
            battle_paint_ultima_weapon(i);
            battle_draw_weapon(i);
        }
    }
}

void battle_draw_enemies(void)
{
    int i;

    for (i = 4; i < D_800F7DF4.enemies + 4; i++) {
        if ((D_801518E4[i].flags25 & 0x80) && !(D_801518E4[i].flags25 & 2)) {
            battle_actor_status_frame(i);
            battle_draw_actor(i);
            if (D_801518E4[i].weapon & 0x80) {
                battle_draw_weapon(i);
            }
        }
    }
}

void battle_draw_actor(actor)
short actor;
{
    BattleNode *shadow = (BattleNode *)0x1F800220; /* and the root's pose kept at shadow + 1 */
    BattleDraw *args = (BattleDraw *)0x1F800320;
    int i;

    SCALE_PAD = 0;
    if (D_80151200[actor].flagsC & 0x20) {
        SCALE_X = D_80151200[actor].scale[0] * D_801518E4[actor].scale >> 12;
        SCALE_Y = D_80151200[actor].scale[1] * D_801518E4[actor].scale >> 12;
        SCALE_Z = D_80151200[actor].scale[2] * D_801518E4[actor].scale >> 12;
    } else {
        SCALE_X = SCALE_Y = SCALE_Z = D_801518E4[actor].scale;
    }
    RotMatrixYXZ(&D_801518E4[actor].node.rot, &D_801518E4[actor].node.m);
    battle_node_under_parent(&D_801518E4[actor].node);
    battle_scale_set_matrix(&D_801518E4[actor].node.m, SCALE);
    SetFarColor(D_801518E4[actor].far[0], D_801518E4[actor].far[1], D_801518E4[actor].far[2]);
    battle_draw_actor_marks(actor);
    for (i = 0; i < D_801518E4[actor].bone_count; i++) {
        RotMatrixYXZ(&D_801518E4[actor].bones[i].rot, &D_801518E4[actor].bones[i].m);
    }
    battle_pose_bones(actor);
    for (i = 0; i < D_801518E4[actor].bone_count; i++) {
        if (!D_801518E4[actor].parts[i]) {
            continue;
        }
        gte_SetRotMatrix_r(&D_801518E4[actor].bones[i].m);
        gte_SetTransMatrix_r(&D_801518E4[actor].bones[i].m);
        if (D_801518E4[actor].model == 0x9E) {
            args->flags = D_801518E4[actor].part_flags[i] | 0x1B8;
        } else {
            args->flags = D_801518E4[actor].part_flags[i] | 0x190;
        }
        args->model = D_801518E4[actor].parts[i];
        args->uv = D_80151200[actor].x2E;
        args->shade = D_801518E4[actor].x14;
        args->tpage = 0x20;
        args->clut = D_801518E4[actor].x16;
        if (!(D_801518E4[actor].flags25 & 4)) {
            D_80163C74 = battle_draw_part(args, D_801517C0->ot, 12, D_80163C74);
        }
    }
    if ((D_801518E4[actor].flags25 & 4) || (D_801518E4[actor].flags25 & 0x10)) {
        return;
    }
    if (!((scene.targets >> actor) & 1)) {
        SetFarColor(D_801518E4[actor].far[0] >> 2, D_801518E4[actor].far[0] >> 2, D_801518E4[actor].far[0] >> 2);
    } else {
        SetFarColor(0, 0, 0);
    }
    func_8001C3CC(shadow + 1, &D_801518E4[actor].node, sizeof(BattleNode));
    shadow->parent = &D_801518E4[actor].node.m;
    shadow->rot.vz = 0;
    shadow->rot.vy = 0;
    shadow->rot.vx = 0;
    SCALE_PAD = 0;
    if (D_801518E4[actor].shadow_z == -1) {
        shadow->pos.vy = 0;
        D_801518E4[actor].node.pos.vy = 0;
        shadow->pos.vx = 0;
        shadow->pos.vz = 0;
    } else {
        shadow->pos.vy = 0;
        D_801518E4[actor].node.pos.vy = 0;
        shadow->pos.vx = D_801518E4[actor].bones[0].pos.vx;
        shadow->pos.vz = D_801518E4[actor].bones[0].pos.vz + D_801518E4[actor].shadow_z;
    }
    SCALE_X = SCALE_Y = SCALE_Z = D_801518E4[actor].scale;
    RotMatrixYXZ(&D_801518E4[actor].node.rot, &D_801518E4[actor].node.m);
    battle_node_under_parent(&D_801518E4[actor].node);
    battle_scale_set_matrix(&D_801518E4[actor].node.m, SCALE);
    SCALE_X = D_801518E4[actor].shadow_w;
    SCALE_Y = 0x1000;
    SCALE_Z = D_801518E4[actor].shadow_l;
    RotMatrixYXZ(&shadow->rot, &shadow->m);
    battle_node_under_parent(shadow);
    battle_scale_set_matrix(&shadow->m, SCALE);
    args->model = D_800EA294;
    args->flags = 0x190;
    args->clut = 0;
    args->uv = 0;
    args->shade = D_801518E4[actor].x14;
    args->tpage = 0x20;
    D_80163C74 = battle_draw_part(args, &D_801517C0->tail[2], 0, D_80163C74);
    func_8001C3CC(&D_801518E4[actor].node, shadow + 1, sizeof(BattleNode));
}

void battle_pose_bones(int actor)
{
    BattleNodeScratch *scratch = (BattleNodeScratch *)0x1F800020;
    MATRIX *m;
    MATRIX *parent;
    BattleNode *bone;
    int i;

    for (i = 0; i < D_801518E4[actor].bone_count; i++) {
        bone = &D_801518E4[actor].bones[i];
        m = &scratch->m;
        parent = bone->parent;
        scratch->parent = parent;
        scratch->m = *parent;
        gte_SetRotMatrix_r(m);
        gte_ldclmv_r(&bone->m);
        gte_rtir();
        gte_stclmv_r(&bone->m);
        gte_ldclmv_r((char *)&bone->m + 2);
        gte_rtir();
        gte_stclmv_r((char *)&bone->m + 2);
        gte_ldclmv_r((char *)&bone->m + 4);
        gte_rtir();
        gte_stclmv_r((char *)&bone->m + 4);
        gte_SetRotMatrix_r(m);
        gte_SetTransMatrix_r(m);
        gte_ldv0_r(&bone->pos);
        gte_rt();
        gte_stlvnl_r(bone->m.t);
    }
}

void battle_node_under_parent(BattleNode *node)
{
    MATRIX *parent = node->parent;
    long flag;

    NODE_SCRATCH->parent = parent;
    NODE_SCRATCH->m = *parent;
    MulMatrix2(&NODE_SCRATCH->m, &node->m);
    SetRotMatrix(&NODE_SCRATCH->m);
    SetTransMatrix(&NODE_SCRATCH->m);
    RotTrans(&node->pos, (VECTOR *)node->m.t, &flag);
    SetRotMatrix(&node->m);
    SetTransMatrix(&node->m);
}

void battle_scale_set_matrix(MATRIX *m, VECTOR *scale)
{
    ScaleMatrix(m, scale);
    SetRotMatrix(m);
    SetTransMatrix(m);
}

#ifdef NON_MATCHING
/* Register allocation: GCC hoists base-4 of the part pointers into $fp; the game recomputes it in the loop. */
void battle_draw_weapon(actor)
short actor;
{
    BattleDraw *args = (BattleDraw *)0x1F800020;
    int i;

    SetFarColor(D_801518E4[actor].far[0], D_801518E4[actor].far[1], D_801518E4[actor].far[2]);
    SetRotMatrix(&D_801518E4[actor].node.m);
    SetTransMatrix(&D_801518E4[actor].node.m);
    for (i = 0; i < D_800FA6D8[actor].x3C; i++) {
        RotMatrixYXZ(&D_800FA6D8[actor].bones[i].rot, &D_800FA6D8[actor].bones[i].m);
    }
    for (i = 0; i < D_800FA6D8[actor].x3C; i++) {
        battle_node_under_parent(&D_800FA6D8[actor].bones[i]);
        if (!D_800FA6D8[actor].parts[i]) {
            continue;
        }
        args->model = D_800FA6D8[actor].parts[i];
        args->uv = 0;
        args->flags = D_800FA6D8[actor].part_flags[i] | 0x180;
        args->tpage = 0x20;
        args->shade = D_801518E4[actor].x14;
        args->clut = D_801518E4[actor].x16;
        if (!(D_801518E4[actor].flags25 & 4)) {
            D_80163C74 = battle_draw_part(args, D_801517C0->ot, 12, D_80163C74);
        }
    }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_draw_weapon);
#endif

void battle_paint_ultima_weapon(unsigned char actor)
{
    unsigned int mask;
    unsigned int *c;
    int i;

    if (D_801518E4[actor].model) {
        return;
    }
    if ((party_member(actor)->weapon.pad9[0] & 0xF) != 0xF) {
        return;
    }
    D_800E8E80 = VIEW(battle_cloud_hp_fraction, unsigned short (*)(void))();
    if (D_800E8E80 != D_800E8E82) {
        mask = D_800E8E80 >> 8;
        mask = mask * 0x101 | 0xFFFF0000;
        for (i = 0; i < 34; i++) {
            c = (unsigned int *)(D_80163F34[actor] + D_800E8DF8[i]);
            c[0] = GREY(c[0], mask);
            c[1] = GREY(c[1], mask);
            c[2] = GREY(c[2], mask);
        }
    }
    D_800E8E82 = D_800E8E80;
}

void battle_parts_call(short actor, int x)
{
    int i;

    for (i = 0; i < D_801518E4[actor].bone_count; i++) {
        if (D_801518E4[actor].parts[i]) {
            VIEW(battle_part_add_tpage, void (*)(void *, short))(D_801518E4[actor].parts[i], x);
        }
    }
}

void battle_load_effect_tim(void)
{
    VIEW(battle_queue_tim, void (*)(void *, int, int, int))((char *)EFFECT_FILE + EFFECT_FILE->offsets[EFFECT_FILE->count - 1], 0, 0, 0);
}

#ifdef NON_MATCHING
/* v0/v1 swapped in the stage-type load at the top. */
void battle_hang_actor(actor, x, which)
short actor;
int x;
int which;
{
    int *offsets = D_801590E4.offsets;

    /* section 0 starts with the stage's type; the offsets count from the file's start, a word before them */
    if (((unsigned char *)offsets)[*offsets - 4] == 2) {
        if (!which) {
            battle_set_parent(&D_800F8158[0].m, &D_801518E4[actor].node);
        } else {
            battle_set_parent(&D_800F8158[1].m, &D_801518E4[actor].node);
        }
    } else if (actor == 3) {
        battle_set_parent(&D_800FA63C.m, &D_801518E4[3].node);
    } else {
        battle_set_parent(&D_800F8158[0].m, &D_801518E4[actor].node);
    }
    battle_set_parent(&D_801518E4[actor].node.m, &D_801518E4[actor].bones[0]);
    VIEW(battle_load_skeleton, void (*)(short *, int, short))(&D_801518E4[actor].bone_count, (unsigned short *)x, actor);
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_hang_actor);
#endif

void battle_set_parent(MATRIX *parent, BattleNode *node)
{
    node->parent = parent;
}

void battle_start_camera(void)
{
    short camera = D_80163798[D_801590E0].camera;

    if (camera == -4) {
        return;
    }
    D_800F8370 = camera;
    D_801590DC = 0;
    D_8015184C[0][0] = D_8015184C[1][0] = D_8015184C[2][0] = D_8015184C[3][0] = D_801518AC[0][0] = D_801518AC[1][0] =
        D_801518AC[2][0] = D_801518AC[3][0] = 0xFF;
    battle_task16_clear();
    if (D_800F837C != 3 && (D_801516F4 & 3) != 3) {
        D_800F837C = D_801516F4 & 3;
    }
}

void battle_update_camera(BattleNode *node, MATRIX *camera, short *eye, short *target)
{
    long flag;

    battle_look_at(camera, (SVECTOR *)eye, (SVECTOR *)target, (VECTOR *)&D_800E7D10);
    RotMatrixYXZ(&node->rot, &node->m);
    TransMatrix(&node->m, (VECTOR *)&node->pos);
    MulMatrix2(camera, &node->m);
    SetRotMatrix(camera);
    SetTransMatrix(camera);
    RotTrans(&node->pos, (VECTOR *)node->m.t, &flag);
    battle_scale_set_matrix(&node->m, &D_800E7D20);
}

void battle_read_fanfare(void)
{
    if (!(scene.x15E & 0x20)) {
        cd_read(0x77E7, 0x1000, (void *)0x801D0000, battle_play_loaded_music);
        battle_cd_step();
    } else {
        D_80163B80 = 0;
        D_800FA6B8 = 0;
    }
}

void battle_load_end_music(void)
{
    cd_read(0x77E6, 0x800, (void *)0x801D0000, battle_play_loaded_music);
    battle_cd_step();
}

void battle_play_loaded_music(void)
{
    D_80163B80 = 0;
    D_800FA6B8 = 0;
    snd_request.id = (scene.x15E & 0x10) || D_80083338 ? 0x10 : 0x14;
    snd_request.arg[0] = 0x801D0000;
    snd_submit_request();
}

void battle_sound_a0(void)
{
    snd_request.id = 0xA0;
    snd_request.arg[0] = 0x7F;
    snd_submit_request();
}

void battle_sound_stop(void)
{
    battle_sound_a0();
    snd_request.id = 0xF1;
    snd_submit_request();
}

void battle_sound_c1(void)
{
    snd_request.id = 0xC1;
    snd_request.arg[0] = 300;
    snd_request.arg[1] = 0;
    snd_submit_request();
}

void battle_sound_30_now(unsigned short x)
{
    D_800F4AD0.id = 0x30;
    D_800F4AD0.arg[0] = x;
    D_800F4AD0.arg[1] = x;
    snd_run_command(&D_800F4AD0);
}

void battle_sound_2b(unsigned short id)
{
    snd_request.id = 0x2B;
    snd_request.arg[0] = 0x40;
    snd_request.arg[1] = id;
    snd_submit_request();
}

void battle_play_effect(unsigned short id)
{
    snd_request.id = 0x20;
    snd_request.arg[0] = 0x40;
    snd_request.arg[1] = id;
    snd_submit_request();
}

void battle_play_effect_at_actor(unsigned short id, short actor, unsigned char pan)
{
    if (actor == -1) {
        snd_request.arg[0] = pan;
    } else {
        snd_request.arg[0] = D_801516FC[actor].x0 / 5 * 2 & 0x7E;
    }
    snd_request.id = 0x20;
    snd_request.arg[1] = id;
    snd_submit_request();
}

#ifdef NON_MATCHING
/* The game reaches D_80163798 through one base register (Q+1) in the second block; GCC uses %hi/%lo there. */
void battle_fill_test_queue(void)
{
    D_80163798[0].kind = 1;
    D_80163798[1].kind = 1;
    D_80163798[2].kind = 1;
    D_80163798[3].kind = 1;
    D_80163798[4].kind = 1;
    D_80163798[5].kind = 1;
    if (D_80163798[0].attacker != 1) {
        return;
    }
    D_80163798[1].xA = 2;
    D_80163798[2].xA = 4;
    D_80163798[3].xA = 6;
    D_80163798[4].xA = 8;
    D_80163798[5].xA = 10;
    D_80163798[0].script = 0x3C;
    D_80163798[1].script = 0x3D;
    D_80163798[2].script = 0x3E;
    D_80163798[3].script = 0x3F;
    D_80163798[4].script = 0x40;
    D_80163798[5].script = 0x47;
    D_80163798[0].command = 0x14;
    D_80163798[1].command = 0x14;
    D_80163798[2].command = 0x14;
    D_80163798[3].command = 0x14;
    D_80163798[4].command = 0x14;
    D_80163798[5].command = 0x14;
    D_80163798[0].effect = 0x1E;
    D_80163798[1].effect = 0x1E;
    D_80163798[2].effect = 0x1E;
    D_80163798[3].effect = 0x1E;
    D_80163798[4].effect = 0x1E;
    D_80163798[5].effect = 0x1E;
    D_80163798[0].attacker = 1;
    D_80163798[1].attacker = 1;
    D_80163798[2].attacker = 1;
    D_80163798[3].attacker = 1;
    D_80163798[4].attacker = 1;
    D_80163798[5].attacker = 1;
    D_80163798[6].attacker = -1;
    D_80163798[0].xA = 0;
    D_80163798[0].camera = 0;
    D_80163798[1].camera = -4;
    D_80163798[2].camera = -4;
    D_80163798[3].camera = -4;
    D_80163798[4].camera = -4;
    D_80163798[5].camera = -4;
    D_800F9F3C[0].damage = 100;
    D_800F9F3C[1].damage = 200;
    D_800F9F3C[2].damage = 300;
    D_800F9F3C[3].damage = 400;
    D_800F9F3C[0].xA = -1;
    D_800F9F3C[0].xC = -1;
    D_800F9F3C[1].xA = -1;
    D_800F9F3C[1].xC = -1;
    D_800F9F3C[2].xA = -1;
    D_800F9F3C[2].xC = -1;
    D_800F9F3C[3].xA = -1;
    D_800F9F3C[3].xC = -1;
    D_800F9F3C[4].xA = -1;
    D_800F9F3C[4].xC = -1;
    D_800F9F3C[4].damage = 500;
    D_800F9F3C[0].flags = 0;
    D_800F9F3C[1].flags = 0;
    D_800F9F3C[2].flags = 0;
    D_800F9F3C[3].flags = 0;
    D_800F9F3C[4].flags = 0;
    ((BattleRec18 *)D_800FA9D0)[0].x0 = 4;
    ((BattleRec18 *)D_800FA9D0)[0].x2 = 1;
    ((BattleRec18 *)D_800FA9D0)[0].x3 = 0;
    ((BattleRec18 *)D_800FA9D0)[0].x4 = 0;
    ((BattleRec18 *)D_800FA9D0)[0].xC = -1;
    ((BattleRec18 *)D_800FA9D0)[1].x0 = 5;
    ((BattleRec18 *)D_800FA9D0)[1].x2 = 1;
    ((BattleRec18 *)D_800FA9D0)[1].x3 = 1;
    ((BattleRec18 *)D_800FA9D0)[1].x4 = 0;
    ((BattleRec18 *)D_800FA9D0)[1].xC = -1;
    ((BattleRec18 *)D_800FA9D0)[2].x0 = 4;
    ((BattleRec18 *)D_800FA9D0)[3].x0 = 6;
    ((BattleRec18 *)D_800FA9D0)[2].x2 = 1;
    ((BattleRec18 *)D_800FA9D0)[2].x3 = 2;
    ((BattleRec18 *)D_800FA9D0)[2].x4 = 0;
    ((BattleRec18 *)D_800FA9D0)[2].xC = -1;
    ((BattleRec18 *)D_800FA9D0)[3].x2 = 1;
    ((BattleRec18 *)D_800FA9D0)[3].x3 = 3;
    ((BattleRec18 *)D_800FA9D0)[3].x4 = 0;
    ((BattleRec18 *)D_800FA9D0)[3].xC = -1;
    ((BattleRec18 *)D_800FA9D0)[4].x0 = 4;
    ((BattleRec18 *)D_800FA9D0)[4].x2 = 1;
    ((BattleRec18 *)D_800FA9D0)[4].x3 = 4;
    ((BattleRec18 *)D_800FA9D0)[4].x4 = 0;
    ((BattleRec18 *)D_800FA9D0)[4].xC = -1;
    ((BattleRec18 *)D_800FA9D0)[5].x0 = 2;
    ((BattleRec18 *)D_800FA9D0)[5].x2 = 0;
    ((BattleRec18 *)D_800FA9D0)[5].x3 = 0;
    ((BattleRec18 *)D_800FA9D0)[5].x4 = 0;
    ((BattleRec18 *)D_800FA9D0)[5].xC = -1;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_fill_test_queue);
#endif

void battle_check_packet_overflow(void)
{
    if (!D_800F8368) {
        D_800F4AF4 = D_80163C74;
        if ((unsigned int)D_80163C74 > 0x80184000) {
            PadStop();
            func_80043938(1);
            StopCallback();
            SystemError(0x62, 0);
        }
    } else {
        D_800F4AF8 = D_80163C74;
        if ((unsigned int)D_80163C74 > 0x801A0000) {
            PadStop();
            func_80043938(1);
            StopCallback();
            SystemError(0x62, 1);
        }
    }
}

int battle_task_start(void (*fn)(void))
{
    short i;

    for (i = 0; i < 100; i++) {
        if (!D_80161EF0[i] && i >= D_8015169C) {
            D_80161EF0[i] = fn;
            D_80162978[i].t.state = D_8015169C;
            D_80162080++;
            return i;
        }
    }
    PadStop();
    func_80043938(1);
    StopCallback();
    SystemError(0x61, 1);
    FALL_OFF;
}

int battle_move_task_start(void (*fn)(void))
{
    short i;

    for (i = 0; i < 10; i++) {
        if (!D_80163B48[i] && i >= D_801590D0) {
            D_80163B48[i] = fn;
            D_801620AC[i].t.state = D_801590D0;
            D_80163B7C++;
            return i;
        }
    }
    PadStop();
    func_80043938(1);
    StopCallback();
    SystemError(0x61, 2);
    FALL_OFF;
}

int battle_task60_start(void (*fn)(void))
{
    short i;

    for (i = 0; i < 60; i++) {
        if (!D_80163B84[i] && i >= D_801590D4) {
            D_80163B84[i] = fn;
            D_801621F0[i].t.state = D_801590D4;
            D_80163C78++;
            return i;
        }
    }
    PadStop();
    func_80043938(1);
    StopCallback();
    SystemError(0x61, 4);
    FALL_OFF;
}

int battle_task16_start(void (*fn)(void))
{
    short i;

    for (i = 0; i < 16; i++) {
        if (!D_800FA978[i]) {
            D_800FA978[i] = fn;
            D_800F7ED8[i].e.state = D_800F8360;
            D_800FA9BC++;
            return i;
        }
    }
    PadStop();
    func_80043938(1);
    StopCallback();
    SystemError(0x61, 3);
    FALL_OFF;
}

void battle_tasks_clear(void)
{
    BattleTask *task;
    int i;

    D_80163C78 = 0;
    D_80163B7C = 0;
    D_80162080 = 0;
    for (i = 0; i < 100; i++) {
        D_80161EF0[i] = 0;
        task = &D_80162978[i];
        task->t.x2 = 0;
        D_80162978[i].t.state = 0;
    }
    for (i = 0; i < 10; i++) {
        D_80163B48[i] = 0;
        task = &D_801620AC[i];
        task->t.x2 = 0;
        D_801620AC[i].t.state = 0;
    }
    for (i = 0; i < 60; i++) {
        D_80163B84[i] = 0;
        task = &D_801621F0[i];
        task->t.x2 = 0;
        D_801621F0[i].t.state = 0;
    }
    battle_task16_clear();
}

void battle_task16_clear(void)
{
    int i;

    D_800FA9BC = 0;
    for (i = 0; i < 16; i++) {
        D_800FA978[i] = 0;
        D_800F7ED8[i].e.state = 0;
        D_800F7ED8[i].e.phase = 0;
    }
}

void battle_tasks_run(void)
{
    void (**fns)(void) = D_80161EF0;

    for (D_8015169C = 0; D_8015169C < 100; D_8015169C++) {
        if (!fns[D_8015169C]) {
            continue;
        }
        fns[D_8015169C]();
        if (D_80162978[D_8015169C].t.state == -1) {
            D_80162978[D_8015169C].t.state = 0;
            D_80162978[D_8015169C].t.x2 = 0;
            fns[D_8015169C] = 0;
            D_80162080--;
        }
    }
    D_8015169C = 0;
}

void battle_move_tasks_run(void)
{
    void (**fns)(void) = D_80163B48;

    for (D_801590D0 = 0; D_801590D0 < 10; D_801590D0++) {
        if (!fns[D_801590D0]) {
            continue;
        }
        fns[D_801590D0]();
        if (D_801620AC[D_801590D0].t.state == -1) {
            D_801620AC[D_801590D0].t.state = 0;
            D_801620AC[D_801590D0].t.x2 = 0;
            fns[D_801590D0] = 0;
            D_80163B7C--;
        }
    }
    D_801590D0 = 0;
}

void battle_task60_run(void)
{
    void (**fns)(void) = D_80163B84;

    for (D_801590D4 = 0; D_801590D4 < 60; D_801590D4++) {
        if (!fns[D_801590D4]) {
            continue;
        }
        fns[D_801590D4]();
        if (D_801621F0[D_801590D4].t.state == -1) {
            D_801621F0[D_801590D4].t.state = 0;
            D_801621F0[D_801590D4].t.x2 = 0;
            fns[D_801590D4] = 0;
            D_80163C78--;
        }
    }
    D_801590D4 = 0;
}

void battle_task16_run(void)
{
    void (**fns)(void) = D_800FA978;

    for (D_800F8360 = 0; D_800F8360 < 16; D_800F8360++) {
        if (!fns[D_800F8360]) {
            continue;
        }
        fns[D_800F8360]();
        if (D_800F7ED8[D_800F8360].e.state == -1) {
            D_800F7ED8[D_800F8360].e.state = 0;
            D_800F7ED8[D_800F8360].e.phase = 0;
            fns[D_800F8360] = 0;
            D_800FA9BC--;
        }
    }
    D_800F8360 = 0;
}

void battle_camera_return(void)
{
    battle_camera_ease_back();
    VIEW(battle_camera_take_channel, void (*)(int))(3);
}

void battle_camera_from_setup(void)
{
    D_80158D00.x = scene.cameras[D_80163B3C].eye.x;
    D_80158D00.y = scene.cameras[D_80163B3C].eye.y;
    D_80158D00.z = scene.cameras[D_80163B3C].eye.z;
    D_801031E8.x = scene.cameras[D_80163B3C].target.x;
    D_801031E8.y = scene.cameras[D_80163B3C].target.y;
    D_801031E8.z = scene.cameras[D_80163B3C].target.z;
}

void battle_camera_update(short cam, short x)
{
    int i;

    if (D_801590DC)
        return;
    for (i = 0; i < 3; i++) {
        battle_run_target_script(i, x, cam);
        battle_run_eye_script(i, x, cam);
    }
    battle_task16_run();
}

#ifdef NON_MATCHING
/* GCC keeps the location (D_80163614) and 0x4E in registers from the first test to the last. The game reloads it
 * there. The register numbers at the top follow from that. config's clear is written through a pointer (`cfg`),
 * which matched the game's addiu'd address. */
void battle_camera_choose(short cam)
{
    unsigned short *cfg = &config;

    if (scene.setup.area == 0x4E)
        *cfg &= ~0x300;
    if (D_800F7ED4 == 100) {
        if ((config & 0x300) == 0x100)
            goto fixed;
        goto scripted;
    }
    if (!D_800F3896 && !D_800FAFDC)
        goto other;
    if (cam == -2)
        goto scripted;
    if (cam == -1) {
        if ((config & 0x300) == 0x100)
            goto fixed;
        goto other;
    }
    if ((config & 0x300) == 0x100) {
        if (cam == 0x3B || cam == 0x3C || cam == 0x45 || cam == 0x59 || cam == 0x6D || cam == 0x77 || cam == 0xCB) {
            if (D_800F7DE4 == 1)
                goto other;
            goto scripted;
        }
    fixed:
        battle_camera_from_setup();
        return;
    }
    if (D_800F7DE4 == 1 && scene.setup.area != 0x4E) {
    other:
        battle_camera_return();
        return;
    }
scripted:
    D_801031E0 = 1;
    battle_camera_take_channel(D_800F837C);
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_camera_choose);
#endif

void battle_camera_take_channel(short ch)
{
    D_80158D00.x = D_80151844[ch].x;
    D_80158D00.y = D_80151844[ch].y;
    D_80158D00.z = D_80151844[ch].z;
    D_801031E8.x = D_801518A4[ch].x;
    D_801031E8.y = D_801518A4[ch].y;
    D_801031E8.z = D_801518A4[ch].z;
}

#ifdef NON_MATCHING
/* (a) the prologue: the game loads D_801A0000 before the `running = 1` store and swaps v0/v1 in the -3 case. (b)
 * case F8: the task index and index*40 swap s0/s1. Everything else matches, including the case layout and the
 * hoisted channel pointer. */
void battle_run_eye_script(unsigned char ch, short unused, short cam)
{
    CamRun *run = CAM_RUN;
    CamTask *t;
    CamChannel *c;
    int i;

    run->running = 1;
    run->script = D_801A0000[cam * 3 + ch];
    if (cam == -3)
        run->script = D_801A0008[ch];
    if (cam == -1)
        run->script = D_800EA194;
    if (cam == -2)
        run->script = D_800E9E5C[D_80163F30];
    if (D_80151844[ch].pc == 0xFF) {
        D_80151844[ch].xC = 0;
        D_80151844[ch].pc = 0;
        D_80151844[ch].xA = 0;
        D_80151844[ch].xD = 0;
    }
    while (run->running) {
        c = &D_80151844[ch];
        run->op = EYE_BYTE(ch);
        switch (run->op) {
        case 0xFE: /* FE C0: back to the start once no wait is left */
            if (D_80151844[ch].xA)
                break;
            run->op = run->script[D_80151844[ch].pc];
            if (run->op != 0xC0)
                break;
            c->pc = 0;
            D_80151844[ch].xA = 0;
            break;
        case 0xD7:
            CAM_X = EYE_BYTE(ch);
            CAM_Y = EYE_BYTE(ch);
            D_80166F68[CAM_X] = CAM_Y;
            battle_set_flag_bit0();
            break;
        case 0xD5:
            VIEW(battle_play_effect_at_actor, void (*)(short, short, short))(CAM_X = battle_eye_read16(run->script, ch), -1, 0x40);
            break;
        case 0xD6:
            VIEW(battle_play_effect_at_actor, void (*)(short, short, short))(0x10C, -1, 0x40);
            D_80163C74 = VIEW(battle_flash_view, int (*)(int, int, int))(0xFA, 0xFA, 0xFA);
            break;
        case 0xD9: /* the camera's eye */
            D_80151844[ch].x = D_80158D00.x;
            D_80151844[ch].y = D_80158D00.y;
            D_80151844[ch].z = D_80158D00.z;
            break;
        case 0xE1: /* the setup camera's eye */
            D_80151844[ch].x = scene.cameras[D_80163B3C].eye.x;
            D_80151844[ch].y = scene.cameras[D_80163B3C].eye.y;
            D_80151844[ch].z = scene.cameras[D_80163B3C].eye.z;
            break;
        case 0xDD: /* choose a setup camera */
            D_80163B3C = EYE_BYTE(ch);
            break;
        case 0xE2: /* ease to the setup camera's eye over n */
            t = &D_800F7ED8[battle_task16_start(battle_eye_ease_task)];
            t->e.to[0] = scene.cameras[D_80163B3C].eye.x;
            t->e.to[1] = scene.cameras[D_80163B3C].eye.y;
            t->e.to[2] = scene.cameras[D_80163B3C].eye.z;
            t->e.n = EYE_BYTE(ch);
            t->e.from[0] = D_80151844[ch].x;
            t->e.from[1] = D_80151844[ch].y;
            t->e.from[2] = D_80151844[ch].z;
            t->e.ch = ch;
            break;
        case 0xDA: /* eases along rcos's curve */
            D_80151844[ch].xD = 0;
            break;
        case 0xDB: /* eases in a straight line */
            D_80151844[ch].xD = 1;
            break;
        case 0xDE:
            if (EYE_BYTE(ch))
                D_80161EEC = 3;
            break;
        case 0xF9: /* the point x y z */
            D_80151844[ch].x = battle_eye_read16(run->script, ch);
            D_80151844[ch].y = battle_eye_read16(run->script, ch);
            D_80151844[ch].z = battle_eye_read16(run->script, ch);
            break;
        case 0xF8: /* circle the target: step, radius, angle, growth, rise, frames */
            i = battle_task16_start(battle_camera_circle_task);
            D_800F7ED8[i].c.step = battle_eye_read16(run->script, ch);
            D_800F7ED8[i].c.radius = battle_eye_read16(run->script, ch);
            D_800F7ED8[i].c.angle = battle_eye_read16(run->script, ch);
            D_800F7ED8[i].c.grow = battle_eye_read16(run->script, ch);
            D_800F7ED8[i].c.dy = battle_eye_read16(run->script, ch);
            D_800F7ED8[i].c.n = battle_eye_read16(run->script, ch);
            D_800F7ED8[i].c.ch = ch;
            break;
        case 0xF5: /* a wait of n */
            D_80151844[ch].xA = EYE_BYTE(ch);
            break;
        case 0xF4: /* wait it out */
            if (!D_80151844[ch].xA)
                break;
            D_80151844[ch].xA--;
            D_80151844[ch].pc--;
            run->running = 0;
            break;
        case 0xDC: /* offsets turn with the actor */
            D_80151844[ch].xC = 1;
            break;
        case 0xF1:
            D_80151844[ch].xC = 0;
            break;
        case 0xDF:
            D_80161EEC = 0xF;
            break;
        case 0xF3: /* stand round the target: a shift, an angle, a height */
            CAM_W = EYE_BYTE(ch);
            CAM_Z = battle_eye_read16(run->script, ch);
            run->xA = (short)(CAM_Z + 0x800) - D_801518E4[D_80161EEC].node.rot.vy;
            run->x8 = (D_801518E4[D_801590CC].size * D_801518E4[D_801590CC].scale >> 12) +
                      (D_801518E4[D_80161EEC].size * D_801518E4[D_80161EEC].scale >> 12);
            D_80151844[ch].x = D_801518E4[D_80161EEC].node.pos.vx - ((rsin(run->xA) * run->x8 / 4096) << CAM_W);
            D_80151844[ch].z = D_801518E4[D_80161EEC].node.pos.vz + ((rcos(run->xA) * run->x8 / 4096) << CAM_W);
            D_80151844[ch].y = D_801518A4[ch].y - battle_eye_read16(run->script, ch);
            break;
        case 0xF2: /* stand round the attacker */
            CAM_W = EYE_BYTE(ch);
            CAM_Z = battle_eye_read16(run->script, ch);
            run->xA = (short)(CAM_Z + 0x800) - D_801518E4[D_801590CC].node.rot.vy;
            run->x8 = (D_801518E4[D_801590CC].size * D_801518E4[D_801590CC].scale >> 12) +
                      (D_801518E4[D_80161EEC].size * D_801518E4[D_80161EEC].scale >> 12);
            D_80151844[ch].x = D_801518E4[D_801590CC].node.pos.vx - ((rsin(run->xA) * run->x8 / 4096) << CAM_W);
            D_80151844[ch].z = D_801518E4[D_801590CC].node.pos.vz + ((rcos(run->xA) * run->x8 / 4096) << CAM_W);
            D_80151844[ch].y = D_801518A4[ch].y - battle_eye_read16(run->script, ch);
            break;
        case 0xEF: /* an actor's bone plus x y z, now */
            CAM_W = EYE_BYTE(ch);
            CAM_BONE = D_801518E4[CAM_W].bone[EYE_BYTE(ch)];
            CAM_X = battle_eye_read16(run->script, ch);
            CAM_Y = battle_eye_read16(run->script, ch);
            CAM_Z = battle_eye_read16(run->script, ch);
            battle_eye_at_bone(CAM_W, CAM_BONE, ch, 0);
            run->running = 0;
            break;
        case 0xF7: /* the target's bone, turning with it */
            CAM_BONE = D_801518E4[D_80161EEC].bone[EYE_BYTE(ch)];
            CAM_X = battle_eye_read16(run->script, ch);
            CAM_Y = battle_eye_read16(run->script, ch);
            CAM_Z = battle_eye_read16(run->script, ch);
            battle_eye_at_bone(D_80161EEC, CAM_BONE, ch, 1);
            run->running = 0;
            break;
        case 0xF0: /* the attacker's bone */
            CAM_BONE = D_801518E4[D_801590CC].bone[EYE_BYTE(ch)];
            CAM_X = battle_eye_read16(run->script, ch);
            CAM_Y = battle_eye_read16(run->script, ch);
            CAM_Z = battle_eye_read16(run->script, ch);
            battle_eye_at_bone(D_801590CC, CAM_BONE, ch, 0);
            run->running = 0;
            break;
        case 0xEB: /* follow an actor's bone plus x y z, n frames */
            run->x8 = battle_task16_start(battle_eye_follow_task);
            CAM_W = D_800F7ED8[run->x8].f.actor = EYE_BYTE(ch);
            D_800F7ED8[run->x8].f.bone = D_801518E4[CAM_W].bone[EYE_BYTE(ch)];
            goto follow;
        case 0xE9: /* follow the target's bone, turning with it */
            run->x8 = battle_task16_start(battle_eye_follow_task);
            D_800F7ED8[run->x8].f.actor = D_80161EEC;
            D_800F7ED8[run->x8].f.bone = D_801518E4[D_80161EEC].bone[EYE_BYTE(ch)];
            D_800F7ED8[run->x8].f.dx = battle_eye_read16(run->script, ch);
            D_800F7ED8[run->x8].f.dy = battle_eye_read16(run->script, ch);
            D_800F7ED8[run->x8].f.dz = battle_eye_read16(run->script, ch);
            D_800F7ED8[run->x8].f.n = EYE_BYTE(ch);
            D_800F7ED8[run->x8].f.ch = ch;
            D_800F7ED8[run->x8].f.turn = 1;
            break;
        case 0xE7: /* follow the attacker's bone */
            run->x8 = battle_task16_start(battle_eye_follow_task);
            D_800F7ED8[run->x8].f.actor = D_801590CC;
            D_800F7ED8[run->x8].f.bone = D_801518E4[D_801590CC].bone[EYE_BYTE(ch)];
        follow:
            D_800F7ED8[run->x8].f.dx = battle_eye_read16(run->script, ch);
            D_800F7ED8[run->x8].f.dy = battle_eye_read16(run->script, ch);
            D_800F7ED8[run->x8].f.dz = battle_eye_read16(run->script, ch);
            D_800F7ED8[run->x8].f.n = EYE_BYTE(ch);
            D_800F7ED8[run->x8].f.ch = ch;
            D_800F7ED8[run->x8].f.turn = 0;
            break;
        case 0xE6: /* ease to x y z over n */
            t = &D_800F7ED8[battle_task16_start(battle_eye_ease_task)];
            t->e.to[0] = battle_eye_read16(run->script, ch);
            t->e.to[1] = battle_eye_read16(run->script, ch);
            t->e.to[2] = battle_eye_read16(run->script, ch);
            t->e.n = EYE_BYTE(ch);
            t->e.from[0] = D_80151844[ch].x;
            t->e.from[1] = D_80151844[ch].y;
            t->e.from[2] = D_80151844[ch].z;
            t->e.ch = ch;
            break;
        case 0xE0: /* ease to the target's camera point p over n */
            CAM_BONE = EYE_BYTE(ch);
            CAM_W = EYE_BYTE(ch);
            CAM_X = D_80151200[D_80161EEC].points[CAM_BONE].eye.x + D_801518E4[D_80161EEC].node.pos.vx;
            CAM_Z = D_80151200[D_80161EEC].points[CAM_BONE].eye.z + D_801518E4[D_80161EEC].node.pos.vz;
            if (!CAM_BONE)
                CAM_Y = D_80151200[D_80161EEC].points[0].eye.y;
            else
                CAM_Y = D_80151200[D_80161EEC].points[CAM_BONE].eye.y + D_801518E4[D_80161EEC].node.pos.vy;
            t = &D_800F7ED8[battle_task16_start(battle_eye_ease_task)];
            t->e.to[0] = CAM_X;
            t->e.to[1] = CAM_Y;
            t->e.to[2] = CAM_Z;
            t->e.n = CAM_W;
            t->e.from[0] = D_80151844[ch].x;
            t->e.from[1] = D_80151844[ch].y;
            t->e.from[2] = D_80151844[ch].z;
            t->e.ch = ch;
            break;
        case 0xD8: /* ease to the bone of the actor in slot s, turning with it */
            CAM_ACTOR2 = D_801517F0[EYE_BYTE(ch)];
            CAM_BONE = D_801518E4[CAM_ACTOR2].bone[EYE_BYTE(ch)];
            battle_eye_ease_to_bone(CAM_ACTOR2, ch, run->script, 1);
            break;
        case 0xE5: /* ease to the target's bone, turning with it */
            CAM_BONE = D_801518E4[D_80161EEC].bone[EYE_BYTE(ch)];
            battle_eye_ease_to_bone(D_80161EEC, ch, run->script, 1);
            break;
        case 0xE4: /* ease to the attacker's bone */
            CAM_BONE = D_801518E4[D_801590CC].bone[EYE_BYTE(ch)];
            battle_eye_ease_to_bone(D_801590CC, ch, run->script, 0);
            break;
        case 0xE3: /* ease to an actor's bone */
            CAM_ACTOR = EYE_BYTE(ch);
            CAM_BONE = D_801518E4[CAM_ACTOR].bone[EYE_BYTE(ch)];
            battle_eye_ease_to_bone(CAM_ACTOR, ch, run->script, 0);
            break;
        case 0xFF: /* the end, held */
            D_80151844[ch].pc--;
            run->running = 0;
            break;
        default:
            run->running = 0;
            break;
        }
    }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_run_eye_script);
#endif

void battle_camera_circle_task(void)
{
    int i = D_800F8360;
    unsigned char ch = D_800F7ED8[i].c.ch;

    if (D_800F7ED8[i].c.n == 1)
        D_800F7ED8[i].c.state = -1;
    D_800F7ED8[i].c.angle += D_800F7ED8[i].c.step;
    D_80151844[ch].x = (rsin(D_800F7ED8[i].c.angle) * D_800F7ED8[i].c.radius >> 9) + D_801518A4[ch].x;
    D_80151844[ch].z = (rcos(D_800F7ED8[i].c.angle) * D_800F7ED8[i].c.radius >> 9) + D_801518A4[ch].z;
    D_80151844[ch].y += D_800F7ED8[i].c.dy;
    D_800F7ED8[i].c.radius += D_800F7ED8[i].c.grow;
    D_800F7ED8[i].c.n--;
}

void battle_eye_ease_to_bone(short actor, unsigned char ch, unsigned char *script, unsigned char turn)
{
    CamTask *t;

    CAM_X = battle_eye_read16(script, ch);
    CAM_Y = battle_eye_read16(script, ch);
    CAM_Z = battle_eye_read16(script, ch);
    CAM_W = script[D_80151844[ch].pc++];
    battle_offset_add_bone(actor, CAM_BONE, ch, turn);
    t = &D_800F7ED8[battle_task16_start(battle_eye_ease_task)];
    t->e.to[0] = CAM_X;
    t->e.to[1] = CAM_Y;
    t->e.to[2] = CAM_Z;
    t->e.n = CAM_W;
    t->e.from[0] = D_80151844[ch].x;
    t->e.from[1] = D_80151844[ch].y;
    t->e.from[2] = D_80151844[ch].z;
    t->e.ch = ch;
}

void battle_target_ease_to_bone(short actor, unsigned char ch, unsigned char *script)
{
    CamTask *t;

    CAM_X = battle_target_read16(script, ch);
    CAM_Y = battle_target_read16(script, ch);
    CAM_Z = battle_target_read16(script, ch);
    CAM_W = script[D_801518A4[ch].pc++];
    battle_offset_add_bone_raised(actor, CAM_BONE);
    t = &D_800F7ED8[battle_task16_start(battle_target_ease_task)];
    t->e.to[0] = CAM_X;
    if (D_800F4B00)
        t->e.to[1] = 0;
    else
        t->e.to[1] = CAM_Y;
    t->e.to[2] = CAM_Z;
    t->e.n = CAM_W;
    t->e.from[0] = D_801518A4[ch].x;
    t->e.from[1] = D_801518A4[ch].y;
    t->e.from[2] = D_801518A4[ch].z;
    t->e.ch = ch;
}

#ifdef NON_MATCHING
/* s1 and s2 (the scratchpad run pointer and the channel offset ch*14) are swapped throughout, plus the same
 * prologue load order as BCB1C. With s1/s2 swapped back, only the prologue differs. */
void battle_run_target_script(unsigned char ch, short unused, short cam)
{
    CamRun *run = CAM_RUN;
    CamTask *t;
    CamChannel *c;

    run->running = 1;
    run->script = D_801A0004[cam * 3 + ch];
    if (cam == -3)
        run->script = D_801A000C[ch];
    if (cam == -1)
        run->script = D_800EA198;
    if (cam == -2)
        run->script = D_800E9FF8[D_80163F30];
    if (D_801518A4[ch].pc == 0xFF) {
        D_801518A4[ch].pc = 0;
        D_801518A4[ch].xA = 0;
        D_801518A4[ch].xC = 0;
        D_800F4B00 = 0;
    }
    while (run->running) {
        c = &D_801518A4[ch];
        run->op = TARGET_BYTE(ch);
        switch (run->op) {
        case 0xFE: /* FE C0: back to the start once no wait is left */
            if (D_801518A4[ch].xA)
                break;
            run->op = run->script[D_801518A4[ch].pc];
            if (run->op != 0xC0)
                break;
            c->pc = 0;
            D_801518A4[ch].xA = 0;
            break;
        case 0xFA: /* the point x y z */
            D_801518A4[ch].x = battle_target_read16(run->script, ch);
            D_801518A4[ch].y = battle_target_read16(run->script, ch);
            D_801518A4[ch].z = battle_target_read16(run->script, ch);
            break;
        case 0xF5: /* a wait of n */
            D_801518A4[ch].xA = TARGET_BYTE(ch);
            break;
        case 0xF4: /* wait it out */
            if (!D_801518A4[ch].xA)
                break;
            D_801518A4[ch].xA--;
            D_801518A4[ch].pc--;
            run->running = 0;
            break;
        case 0xDB:
            D_801518A4[ch].xC = 0;
            break;
        case 0xDC:
            D_801518A4[ch].xC = 1;
            break;
        case 0xF0: /* an actor's bone plus x y z, now */
            CAM_W = TARGET_BYTE(ch);
            CAM_BONE = D_801518E4[CAM_W].bone[TARGET_BYTE(ch)];
            CAM_X = battle_target_read16(run->script, ch);
            CAM_Y = battle_target_read16(run->script, ch);
            CAM_Z = battle_target_read16(run->script, ch);
            battle_target_at_bone(CAM_W, CAM_BONE, ch);
            run->running = 0;
            break;
        case 0xF8: /* the target's bone plus x y z, now */
            CAM_BONE = D_801518E4[D_80161EEC].bone[TARGET_BYTE(ch)];
            CAM_X = battle_target_read16(run->script, ch);
            CAM_Y = battle_target_read16(run->script, ch);
            CAM_Z = battle_target_read16(run->script, ch);
            battle_target_at_bone(D_80161EEC, CAM_BONE, ch);
            run->running = 0;
            break;
        case 0xF9: /* the attacker's bone plus x y z, now */
            CAM_BONE = D_801518E4[D_801590CC].bone[TARGET_BYTE(ch)];
            CAM_X = battle_target_read16(run->script, ch);
            CAM_Y = battle_target_read16(run->script, ch);
            CAM_Z = battle_target_read16(run->script, ch);
            battle_target_at_bone(D_801590CC, CAM_BONE, ch);
            run->running = 0;
            break;
        case 0xDE:
            if (TARGET_BYTE(ch))
                D_80161EEC = 3;
            break;
        case 0xDF:
            D_80161EEC = 0xF;
            break;
        case 0xEC: /* follow an actor's bone plus x y z, n frames */
            run->x8 = battle_task16_start(battle_target_follow_task);
            CAM_W = D_800F7ED8[run->x8].f.actor = TARGET_BYTE(ch);
            D_800F7ED8[run->x8].f.bone = D_801518E4[CAM_W].bone[TARGET_BYTE(ch)];
            goto follow;
        case 0xEA: /* follow the target's bone */
            run->x8 = battle_task16_start(battle_target_follow_task);
            D_800F7ED8[run->x8].f.actor = D_80161EEC;
            D_800F7ED8[run->x8].f.bone = D_801518E4[D_80161EEC].bone[TARGET_BYTE(ch)];
            goto follow;
        case 0xE8: /* follow the attacker's bone */
            run->x8 = battle_task16_start(battle_target_follow_task);
            D_800F7ED8[run->x8].f.actor = D_801590CC;
            D_800F7ED8[run->x8].f.bone = D_801518E4[D_801590CC].bone[TARGET_BYTE(ch)];
        follow:
            D_800F7ED8[run->x8].f.dx = battle_target_read16(run->script, ch);
            D_800F7ED8[run->x8].f.dy = battle_target_read16(run->script, ch);
            D_800F7ED8[run->x8].f.dz = battle_target_read16(run->script, ch);
            D_800F7ED8[run->x8].f.n = TARGET_BYTE(ch);
            D_800F7ED8[run->x8].f.ch = ch;
            break;
        case 0xD9: /* the camera's target */
            D_801518A4[ch].x = D_801031E8.x;
            D_801518A4[ch].y = D_801031E8.y;
            D_801518A4[ch].z = D_801031E8.z;
            break;
        case 0xDD: /* choose a setup camera */
            D_80163B3C = TARGET_BYTE(ch);
            break;
        case 0xE1: /* the setup camera's target */
            D_801518A4[ch].x = scene.cameras[D_80163B3C].target.x;
            D_801518A4[ch].y = scene.cameras[D_80163B3C].target.y;
            D_801518A4[ch].z = scene.cameras[D_80163B3C].target.z;
            break;
        case 0xE2: /* ease to the setup camera's target over n */
            t = &D_800F7ED8[battle_task16_start(battle_target_ease_task)];
            t->e.to[0] = scene.cameras[D_80163B3C].target.x;
            t->e.to[1] = scene.cameras[D_80163B3C].target.y;
            t->e.to[2] = scene.cameras[D_80163B3C].target.z;
            t->e.n = TARGET_BYTE(ch);
            t->e.from[0] = D_801518A4[ch].x;
            t->e.from[1] = D_801518A4[ch].y;
            t->e.from[2] = D_801518A4[ch].z;
            t->e.ch = ch;
            break;
        case 0xE6: /* ease to x y z over n */
            t = &D_800F7ED8[battle_task16_start(battle_target_ease_task)];
            t->e.to[0] = battle_target_read16(run->script, ch);
            t->e.to[1] = battle_target_read16(run->script, ch);
            t->e.to[2] = battle_target_read16(run->script, ch);
            t->e.n = TARGET_BYTE(ch);
            t->e.from[0] = D_801518A4[ch].x;
            t->e.from[1] = D_801518A4[ch].y;
            t->e.from[2] = D_801518A4[ch].z;
            t->e.ch = ch;
            break;
        case 0xE0: /* ease to the target's camera point p over n */
            CAM_BONE = TARGET_BYTE(ch);
            CAM_W = TARGET_BYTE(ch);
            CAM_X = D_80151200[D_80161EEC].points[CAM_BONE].target.x + D_801518E4[D_80161EEC].node.pos.vx;
            CAM_Z = D_80151200[D_80161EEC].points[CAM_BONE].target.z + D_801518E4[D_80161EEC].node.pos.vz;
            if (!CAM_BONE)
                CAM_Y = D_80151200[D_80161EEC].points[0].target.y;
            else
                CAM_Y = D_80151200[D_80161EEC].points[CAM_BONE].target.y + D_801518E4[D_80161EEC].node.pos.vy;
            t = &D_800F7ED8[battle_task16_start(battle_target_ease_task)];
            t->e.to[0] = CAM_X;
            t->e.to[1] = CAM_Y;
            t->e.to[2] = CAM_Z;
            t->e.n = CAM_W;
            t->e.from[0] = D_801518A4[ch].x;
            t->e.from[1] = D_801518A4[ch].y;
            t->e.from[2] = D_801518A4[ch].z;
            t->e.ch = ch;
            break;
        case 0xD8: /* ease to the bone of the actor in slot s */
            D_800F4B00 = 1;
            CAM_ACTOR2 = D_801517F0[TARGET_BYTE(ch)];
            CAM_BONE = D_801518E4[CAM_ACTOR2].bone[TARGET_BYTE(ch)];
            battle_target_ease_to_bone(CAM_ACTOR2, ch, run->script);
            break;
        case 0xE5: /* ease to the target's bone */
            CAM_BONE = D_801518E4[D_80161EEC].bone[TARGET_BYTE(ch)];
            battle_target_ease_to_bone(D_80161EEC, ch, run->script);
            break;
        case 0xE4: /* ease to the attacker's bone */
            CAM_BONE = D_801518E4[D_801590CC].bone[TARGET_BYTE(ch)];
            battle_target_ease_to_bone(D_801590CC, ch, run->script);
            break;
        case 0xE3: /* ease to an actor's bone */
            CAM_ACTOR = TARGET_BYTE(ch);
            CAM_BONE = D_801518E4[CAM_ACTOR].bone[TARGET_BYTE(ch)];
            battle_target_ease_to_bone(CAM_ACTOR, ch, run->script);
            break;
        case 0xFF: /* the end, held */
            D_801518A4[ch].pc--;
            run->running = 0;
            break;
        default:
            run->running = 0;
            break;
        }
    }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_run_target_script);
#endif

short battle_eye_read16(unsigned char *script, unsigned char ch)
{
    int lo = script[D_80151844[ch].pc++];
    int hi = script[D_80151844[ch].pc++] << 8;
    return hi + lo;
}

short battle_target_read16(unsigned char *script, unsigned char ch)
{
    int lo = script[D_801518A4[ch].pc++];
    int hi = script[D_801518A4[ch].pc++] << 8;
    return hi + lo;
}

void battle_eye_follow_task(void)
{
    SVECTOR v;

    if (D_800F7ED8[D_800F8360].f.n == 1)
        D_800F7ED8[D_800F8360].f.state = -1;
    VIEW(battle_bone_position, void (*)(short, short, SVECTOR *))(CAM_W = D_800F7ED8[D_800F8360].f.actor, CAM_BONE = D_800F7ED8[D_800F8360].f.bone, (CAM_CH = D_800F7ED8[D_800F8360].f.ch, &v));
    CAM_X = D_800F7ED8[D_800F8360].f.dx;
    CAM_Y = (short)D_800F7ED8[D_800F8360].f.dy;
    CAM_Z = D_800F7ED8[D_800F8360].f.dz;
    battle_camera_scale_offset(CAM_W, D_800F7ED8[D_800F8360].f.ch, D_800F7ED8[D_800F8360].f.turn);
    D_80151844[CAM_CH].x = v.vx + CAM_X;
    D_80151844[CAM_CH].y = v.vy + CAM_Y;
    D_80151844[CAM_CH].z = v.vz + CAM_Z;
    D_800F7ED8[D_800F8360].f.n--;
}

void battle_target_follow_task(void)
{
    SVECTOR v;

    if (D_800F7ED8[D_800F8360].f.n == 1)
        D_800F7ED8[D_800F8360].f.state = -1;
    VIEW(battle_bone_position, void (*)(short, short, SVECTOR *))(CAM_W = D_800F7ED8[D_800F8360].f.actor, CAM_BONE = D_800F7ED8[D_800F8360].f.bone, (CAM_CH = D_800F7ED8[D_800F8360].f.ch, &v));
    CAM_Y = battle_actor_raise_y(CAM_Y, CAM_W);
    CAM_X = D_800F7ED8[D_800F8360].f.dx;
    CAM_Y = (short)D_800F7ED8[D_800F8360].f.dy;
    CAM_Z = D_800F7ED8[D_800F8360].f.dz;
    D_801518A4[CAM_CH].x = v.vx + CAM_X;
    D_801518A4[CAM_CH].y = v.vy + CAM_Y;
    D_801518A4[CAM_CH].z = v.vz + CAM_Z;
    D_800F7ED8[D_800F8360].f.n--;
}

void battle_eye_at_bone(short actor, short bone, short ch, unsigned char turn)
{
    SVECTOR v;

    if (actor == 15) {
        VIEW(battle_targets_middle, void (*)(short, SVECTOR *))(D_80151774, &v);
    } else {
        VIEW(battle_bone_position, void (*)(short, short, SVECTOR *))(actor, bone, &v);
        battle_camera_scale_offset(actor, ch, turn);
    }
    D_80151844[ch].x = v.vx + CAM_X;
    D_80151844[ch].y = v.vy + CAM_Y;
    D_80151844[ch].z = v.vz + CAM_Z;
}

void battle_target_at_bone(short actor, short bone, short ch)
{
    SVECTOR v;

    if (actor == 15) {
        VIEW(battle_targets_middle, void (*)(short, SVECTOR *))(D_80151774, &v);
    } else {
        VIEW(battle_bone_position, void (*)(short, short, SVECTOR *))(actor, bone, &v);
        CAM_Y = battle_actor_raise_y(CAM_Y, actor);
    }
    D_801518A4[ch].x = v.vx + CAM_X;
    D_801518A4[ch].y = v.vy + CAM_Y;
    D_801518A4[ch].z = v.vz + CAM_Z;
}

void battle_offset_add_bone(short actor, short bone, unsigned char ch, unsigned char turn)
{
    SVECTOR v;

    if (actor == 15) {
        VIEW(battle_targets_middle, void (*)(short, SVECTOR *))(D_80151774, &v);
    } else {
        VIEW(battle_bone_position, void (*)(short, short, SVECTOR *))(actor, bone, &v);
        battle_camera_scale_offset(actor, ch, turn);
    }
    CAM_X += v.vx;
    CAM_Y += v.vy;
    CAM_Z += v.vz;
}

void battle_offset_add_bone_raised(short actor, short bone)
{
    SVECTOR v;

    if (actor == 15) {
        VIEW(battle_targets_middle, void (*)(short, SVECTOR *))(D_80151774, &v);
    } else {
        VIEW(battle_bone_position, void (*)(short, short, SVECTOR *))(actor, bone, &v);
        CAM_Y = battle_actor_raise_y(CAM_Y, actor);
    }
    CAM_X += v.vx;
    CAM_Y += v.vy;
    CAM_Z += v.vz;
}

int battle_actor_raise_y(int y, unsigned char actor)
{
    if (D_801518E4[actor].script == 1 && D_80151200[actor].x30 > 0)
        return y;
    return y + D_80151200[actor].x30;
}

short battle_distance1(short a, short b)
{
    int d = a - b;
    return SquareRoot0(d * d);
}

int battle_copy_sign(int sign, int v)
{
    if (sign < 0)
        v = -v;
    return v;
}

void battle_eye_ease_task(void)
{
    switch (D_800F7ED8[D_800F8360].e.phase) {
    case 0:
        battle_eye_ease_start(D_800F8360);
        battle_eye_ease_step(D_800F8360);
        break;
    case 1:
        battle_eye_ease_step(D_800F8360);
        break;
    }
}

void battle_eye_ease_start(short i)
{
    CamTask *t = &D_800F7ED8[i];

    t->e.phase++;
    if (!D_80151844[t->e.ch].xD) {
        t->e.frame = 0;
        t->e.total = t->e.n;
        return;
    }
    t->e.step[0] = ((battle_copy_sign(t->e.to[0] - t->e.from[0], battle_distance1(t->e.to[0], t->e.from[0])) + 1) << 4) / t->e.n;
    t->e.step[1] = ((battle_copy_sign(t->e.to[1] - t->e.from[1], battle_distance1(t->e.to[1], t->e.from[1])) + 1) << 4) / t->e.n;
    t->e.step[2] = ((battle_copy_sign(t->e.to[2] - t->e.from[2], battle_distance1(t->e.to[2], t->e.from[2])) + 1) << 4) / t->e.n;
}

void battle_eye_ease_step(short i)
{
    CamTask *t = &D_800F7ED8[i];

    if (t->e.n == 1) {
        t->e.state = -1;
        D_80151844[t->e.ch].x = t->e.to[0];
        D_80151844[t->e.ch].y = t->e.to[1];
        D_80151844[t->e.ch].z = t->e.to[2];
        return;
    }
    if (!D_80151844[t->e.ch].xD) {
        D_80151844[t->e.ch].x = VIEW(battle_ease, short (*)(short, short, short, short))(t->e.from[0], t->e.to[0], t->e.total, t->e.frame);
        D_80151844[t->e.ch].y = VIEW(battle_ease, short (*)(short, short, short, short))(t->e.from[1], t->e.to[1], t->e.total, t->e.frame);
        D_80151844[t->e.ch].z = VIEW(battle_ease, short (*)(short, short, short, short))(t->e.from[2], t->e.to[2], t->e.total, t->e.frame);
        t->e.frame++;
    } else {
        CAM_X = D_80151844[t->e.ch].x << 4;
        CAM_Y = D_80151844[t->e.ch].y << 4;
        CAM_Z = D_80151844[t->e.ch].z << 4;
        D_80151844[t->e.ch].x = (t->e.step[0] + CAM_X) >> 4;
        D_80151844[t->e.ch].y = (t->e.step[1] + CAM_Y) >> 4;
        D_80151844[t->e.ch].z = (t->e.step[2] + CAM_Z) >> 4;
    }
    t->e.n--;
}

void battle_target_ease_task(void)
{
    switch (D_800F7ED8[D_800F8360].e.phase) {
    case 0:
        battle_target_ease_start(D_800F8360);
        battle_target_ease_step(D_800F8360);
        break;
    case 1:
        battle_target_ease_step(D_800F8360);
        break;
    }
}

void battle_target_ease_start(short i)
{
    CamTask *t = &D_800F7ED8[i];

    t->e.phase++;
    if (!D_801518A4[t->e.ch].xC) {
        t->e.frame = 0;
        t->e.total = t->e.n;
        return;
    }
    t->e.step[0] = ((battle_copy_sign(t->e.to[0] - t->e.from[0], battle_distance1(t->e.to[0], t->e.from[0])) + 1) << 4) / t->e.n;
    t->e.step[1] = ((battle_copy_sign(t->e.to[1] - t->e.from[1], battle_distance1(t->e.to[1], t->e.from[1])) + 1) << 4) / t->e.n;
    t->e.step[2] = ((battle_copy_sign(t->e.to[2] - t->e.from[2], battle_distance1(t->e.to[2], t->e.from[2])) + 1) << 4) / t->e.n;
}

void battle_target_ease_step(short i)
{
    CamTask *t = &D_800F7ED8[i];

    if (t->e.n == 1) {
        t->e.state = -1;
        D_801518A4[t->e.ch].x = t->e.to[0];
        D_801518A4[t->e.ch].y = t->e.to[1];
        D_801518A4[t->e.ch].z = t->e.to[2];
        return;
    }
    if (!D_801518A4[t->e.ch].xC) {
        D_801518A4[t->e.ch].x = VIEW(battle_ease, short (*)(short, short, short, short))(t->e.from[0], t->e.to[0], t->e.total, t->e.frame);
        D_801518A4[t->e.ch].y = VIEW(battle_ease, short (*)(short, short, short, short))(t->e.from[1], t->e.to[1], t->e.total, t->e.frame);
        D_801518A4[t->e.ch].z = VIEW(battle_ease, short (*)(short, short, short, short))(t->e.from[2], t->e.to[2], t->e.total, t->e.frame);
    } else {
        CAM_X = D_801518A4[t->e.ch].x << 4;
        CAM_Y = D_801518A4[t->e.ch].y << 4;
        CAM_Z = D_801518A4[t->e.ch].z << 4;
        D_801518A4[t->e.ch].x = (t->e.step[0] + CAM_X) >> 4;
        D_801518A4[t->e.ch].y = (t->e.step[1] + CAM_Y) >> 4;
        D_801518A4[t->e.ch].z = (t->e.step[2] + CAM_Z) >> 4;
    }
    t->e.frame++;
    t->e.n--;
}

void battle_camera_scale_offset(short actor, unsigned char ch, unsigned char turn)
{
    unsigned int scale;
    int r, a;

    scale = D_80151200[actor].scale4[0];
    if (D_801518E4[actor].scale < 0x1000) {
        scale >>= 1;
        if ((int)scale < 0x100)
            scale = 0x100;
    }
    CAM_X = (int)scale * CAM_X >> 8;
    scale = D_80151200[actor].scale4[1];
    if (D_801518E4[actor].scale < 0x1000) {
        scale >>= 1;
        if ((int)scale < 0x100)
            scale = 0x100;
    }
    CAM_Y = (int)scale * CAM_Y >> 8;
    scale = D_80151200[actor].scale4[2];
    if (D_801518E4[actor].scale < 0x1000) {
        scale >>= 1;
        if ((int)scale < 0x100)
            scale = 0x100;
    }
    CAM_Z = (int)scale * CAM_Z >> 8;
    if (!D_80151844[ch].xC)
        return;
    r = SquareRoot0(CAM_X * CAM_X + CAM_Z * CAM_Z);
    if (turn)
        a = ratan2(CAM_X, CAM_Z) + D_80151200[actor].toward;
    else
        a = ratan2(CAM_X, CAM_Z) + D_801518E4[actor].node.rot.vy;
    CAM_X = rsin(a) * r >> 12;
    CAM_Z = rcos(a) * r >> 12;
}

void battle_camera_ease_back(void)
{
    short ex = D_80158D00.x, ey = D_80158D00.y, ez = D_80158D00.z;
    short tx, ty, tz;
    int dex, dey, dez, dtx, dty, dtz;

    tx = D_801031E8.x;
    ty = D_801031E8.y;
    tz = D_801031E8.z;
    D_80151844[3].x = ex;
    D_80151844[3].y = ey;
    D_80151844[3].z = ez;
    D_801518A4[3].x = tx;
    D_801518A4[3].y = ty;
    D_801518A4[3].z = tz;
    if (!D_801031E0)
        return;
    dex = (scene.cameras[D_80163B3C].eye.x - ex) / 2;
    D_80151844[3].x = ex + dex;
    dey = (scene.cameras[D_80163B3C].eye.y - ey) / 2;
    D_80151844[3].y = ey + dey;
    dez = (scene.cameras[D_80163B3C].eye.z - ez) / 2;
    D_80151844[3].z = ez + dez;
    dtx = (scene.cameras[D_80163B3C].target.x - tx) / 2;
    D_801518A4[3].x = tx + dtx;
    dty = (scene.cameras[D_80163B3C].target.y - ty) / 2;
    D_801518A4[3].y = ty + dty;
    dtz = (scene.cameras[D_80163B3C].target.z - tz) / 2;
    D_801518A4[3].z = tz + dtz;
    if (!dex && !dey && !dez && !dtx && !dty && !dtz)
        D_801031E0 = 0;
}

int battle_ease(int a, int b, int n, int f)
{
    int d = b - a;

    return a + (rcos((short)((f << 11) / n + 0x800)) + 0x1000) * d / 8192;
}

void battle_draw_actor_extra(unsigned char i)
{
    D_801518E4[i].bones[49].pos.vy = D_80151200[i].x26;
    D_801518E4[i].bones[49].rot.vy += 0x80;
    RotMatrixYXZ(&D_801518E4[i].bones[49].rot, &D_801518E4[i].bones[49].m);
    battle_node_under_parent(&D_801518E4[i].bones[49]);
    RENDER_ARGS->model = D_800EA470;
    RENDER_ARGS->flags = 0x90;
    RENDER_ARGS->uv = RENDER_ARGS->shade = RENDER_ARGS->clut = 0;
    RENDER_ARGS->tpage = 0x20;
    D_80163C74 = battle_draw_part(RENDER_ARGS, D_801517C0->ot, 0xC, D_80163C74);
}

void battle_draw_actor_marks(unsigned char i)
{
    if (i == 3)
        return;
    if (!(D_801518E4[i].flags25 & 4)) {
        if (scene.places[i].xC & 0x200000)
            battle_draw_number_mark(i, scene.places[i].x2);
        else if (scene.places[i].xC & 0x2000)
            battle_draw_number_mark(i, scene.places[i].x3);
        else if (D_80151200[i].flags & 4)
            battle_draw_status_mark(i, 0xE0);
        else if (D_80151200[i].flags & 0x80)
            battle_draw_status_mark(i, 0xEF);
    }
    if (D_801518E4[i].flags25 & 1)
        return;
    if (VIEW(battle_window_state, short (*)(int))(1) == 2 && D_800F38A0 == i)
        battle_draw_actor_extra(i);
    if (VIEW(battle_window_state, short (*)(int))(0x13) == 2 && D_80158CFC + 4 == i)
        battle_draw_actor_extra(i);
}

int battle_status_pose(unsigned char i)
{
    unsigned int status;

    D_801518E4[i].flags25 |= 8;
    status = D_80151200[i].flags;
    if (status & 0x2000)
        return 10;
    if (status & 0x4000)
        return 5;
    if (status & 8)
        return 1;
    if (status & 0x800000)
        return 3;
    if (status & 0x1000000)
        return 6;
    if (status & 0x4000000)
        return 8;
    if (status & 0x8000)
        return 9;
    if (status & 0x400000)
        return 7;
    D_801518E4[i].flags25 &= ~8;
    return 0;
}

void battle_set_status_tint(int i, int k)
{
    switch (D_800EA19C[k].turn) {
    case 0:
        D_801518E4[i].x14 = 0;
        break;
    case 1:
        D_801518E4[i].x14 = 0x800;
        break;
    case 2:
        D_801518E4[i].x14 = 0xC00;
        break;
    }
    D_801518E4[i].far[0] = D_800EA19C[k].x28;
    D_801518E4[i].far[1] = D_800EA19C[k].x29;
    D_801518E4[i].far[2] = D_800EA19C[k].x2A;
    D_801518E4[i].x24 = 0;
}

void battle_actor_status_frame(unsigned char i)
{
    if (D_801518E4[i].flags3E & 0x20) {
        if (i < 4)
            D_800F9F28[i] = scene.places[i].x8;
        battle_status_0x800_pose(i);
        battle_status_0x1000_lift(i);
        battle_set_status_tint(i, battle_status_pose(i));
        D_801518E4[i].flags3E &= ~0x20;
    }
    if (D_80151200[i].x35)
        return;
    if (D_80151200[i].flags & 0x4000) {
        D_80151200[i].step_mode = 3;
        return;
    }
    D_80151200[i].step_mode = 0;
    if (D_80151200[i].flags & 0x100)
        D_80151200[i].step_mode = 1;
    if (D_80151200[i].flags & 0x200)
        D_80151200[i].step_mode = 2;
    if (D_80151200[i].flags & 0x400)
        D_80151200[i].step_mode = 3;
    if (D_80151200[i].flags & 0x2000000)
        D_80151200[i].step_mode = 3;
    if ((D_80151200[i].flags & 0x40) && D_801518E4[i].script == D_80163784[i])
        D_801518E4[i].node.rot.vy += 0x100;
    if ((D_80151200[i].flags & 0x400000) && D_801518E4[i].script == D_80163784[i]) {
        if (!D_801518E4[i].home_facing)
            D_801518E4[i].node.rot.vy = 0x800;
        else
            D_801518E4[i].node.rot.vy = 0;
    }
    if (D_801518E4[i].flags25 & 8) {
        if (D_801518E4[i].x24 < 16)
            D_801518E4[i].x14 += 0x80;
        else
            D_801518E4[i].x14 -= 0x80;
        D_801518E4[i].x24--;
        D_801518E4[i].x24 &= 0x1F;
    }
}

#ifdef NON_MATCHING
/* Register allocation (u/v params s3/s2 swapped) and the UV branch: the game stores u2 inside both branches via a
 * copy of u. */
void *battle_draw_mark(unsigned int **ot, SVECTOR *pos, int u, int v)
{
    POLY_FT4 *ft4 = D_80163C74;
    int *clip_x = &MARK_SCRATCH->clip_x;
    int *clip_y = &MARK_SCRATCH->clip_y;
    int z;

    SetPolyFT4(ft4);
    ft4->tpage = 0x3F;
    ft4->clut = GetClut(0x100, 0x1E1);
    ft4->r0 = 0x80;
    ft4->g0 = 0x80;
    ft4->b0 = 0x80;
    RotTrans(pos, (VECTOR *)D_800E7D30.t, &MARK_SCRATCH->flag);
    SetRotMatrix(&D_800E7D30);
    SetTransMatrix(&D_800E7D30);
    *clip_y = 0;
    *clip_x = 0;
    z = RotAverage4(&D_800EA1C8[0], &D_800EA1C8[1], &D_800EA1C8[2], &D_800EA1C8[3], (long *)&ft4->x0,
                    (long *)&ft4->x1, (long *)&ft4->x2, (long *)&ft4->x3, &MARK_SCRATCH->p, &MARK_SCRATCH->flag);
    MARK_SCRATCH->p = ft4->x1 - ft4->x0;
    if (MARK_SCRATCH->p < 16) {
        ft4->x0 = ft4->x1 - 15;
        ft4->x2 = ft4->x3 - 15;
        *clip_x = 1;
    }
    MARK_SCRATCH->p = ft4->y2 - ft4->y0;
    if (MARK_SCRATCH->p < 16) {
        ft4->y0 = ft4->y1 = ft4->y2 - 16;
        *clip_y = 1;
    }
    if (*clip_x == 1 && *clip_y == 1) {
        ft4->u0 = u;
        ft4->v0 = v;
        ft4->u1 = u + 15;
        ft4->v1 = v;
        ft4->u2 = u;
        ft4->v2 = v + 16;
        ft4->u3 = u + 15;
        ft4->v3 = v + 16;
    } else {
        ft4->u0 = u;
        ft4->v0 = v;
        ft4->u1 = u + 15;
        ft4->v1 = v;
        ft4->u2 = u;
        ft4->v2 = v + 15;
        ft4->u3 = u + 15;
        ft4->v3 = v + 15;
    }
    z >>= 2;
    z = z < 2 ? 2 : z > 0x1000 ? 0x1000 : z;
    addPrim(ot[z], ft4);
    return ft4 + 1;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_draw_mark);
#endif

void battle_draw_status_mark(unsigned char i, short y)
{
    short *pos = D_800F4B04;

    pos[0] = D_801518E4[i].bones[0].pos.vx;
    pos[1] = D_80151200[i].x2A;
    pos[2] = D_801518E4[i].bones[0].pos.vz;
    D_80163C74 = VIEW(battle_draw_mark, void * (*)(unsigned int **, short *, int, short))((unsigned int **)D_801517C0->ot, (SVECTOR *)pos, D_800EA1E8[(D_800EA1EC >> 3) & 3], y);
    D_800EA1EC++;
}

void battle_digits(short n, short *digits)
{
    int i;

    for (i = 0; i < 4; i++) {
        digits[3 - i] = n % 10;
        n /= 10;
    }
}

void battle_draw_number_mark(unsigned char i, unsigned char n)
{
    short *pos = D_800F4B08;

    pos[0] = D_801518E4[i].bones[0].pos.vx;
    pos[1] = D_80151200[i].x2A;
    pos[2] = D_801518E4[i].bones[0].pos.vz;
    if (n == 0xFF)
        return;
    battle_digits(n, D_800F4B0C);
    D_80163C74 = VIEW(battle_draw_number, void * (*)(unsigned int **, short *, int, int))((unsigned int **)D_801517C0->ot, (SVECTOR *)D_800F4B08, D_800F4B10, D_800F4B12);
}

void *battle_draw_number(unsigned int **ot, SVECTOR *pos, unsigned char d1, unsigned char d2)
{
    POLY_FT4 *ft4[2];
    int i;
    int z;
    int u;
    short y2;
    POLY_FT4 *f;

    ft4[0] = D_80163C74;
    /* sizeof(POLY_FT4) counted in POLY_FT4s, as in battle_draw_menu_sprite. */
    ft4[1] = ft4[0] + 40;
    for (i = 0; i < 2; i++) {
        SetPolyFT4(ft4[i]);
        ft4[i]->tpage = 0x3F;
        ft4[i]->clut = GetClut(0x100, 0x1E7);
        ft4[i]->r0 = 0x80;
        ft4[i]->g0 = 0x80;
        ft4[i]->b0 = 0x80;
    }
    RotTrans(pos, (VECTOR *)D_800E7D30.t, &MARK_SCRATCH->flag);
    SetRotMatrix(&D_800E7D30);
    SetTransMatrix(&D_800E7D30);
    MARK_SCRATCH->clip_y = 0;
    MARK_SCRATCH->clip_x = 0;
    for (i = 0; i < 2; i++) {
        z = RotAverage4(&D_800EA1F0[i][0], &D_800EA1F0[i][1], &D_800EA1F0[i][2], &D_800EA1F0[i][3],
                        (long *)&ft4[i]->x0, (long *)&ft4[i]->x1, (long *)&ft4[i]->x2, (long *)&ft4[i]->x3,
                        &MARK_SCRATCH->p, &MARK_SCRATCH->flag);
        MARK_SCRATCH->p = ft4[i]->x1 - ft4[i]->x0;
        if (MARK_SCRATCH->p < 8) {
            if (!i) {
                ft4[0]->x0 = ft4[0]->x1 - 7;
                ft4[0]->x2 = ft4[0]->x3 - 7;
            } else {
                ft4[i]->x1 = ft4[i]->x0 + 7;
                ft4[i]->x3 = ft4[i]->x2 + 7;
            }
            MARK_SCRATCH->clip_x = 1;
        }
        MARK_SCRATCH->p = ft4[i]->y2 - ft4[i]->y0;
        if (MARK_SCRATCH->p < 8) {
            f = ft4[i];
            y2 = f->y2;
            MARK_SCRATCH->clip_y = 1;
            f->y0 = f->y1 = y2 - 8;
        }
    }
    if (MARK_SCRATCH->clip_x == 1 && MARK_SCRATCH->clip_y == 1) {
        u = (d1 + 0x11) * 8;
        ft4[0]->u0 = u;
        ft4[0]->v0 = 0;
        ft4[0]->u1 = u + 7;
        ft4[0]->v1 = 0;
        ft4[0]->u2 = u;
        ft4[0]->v2 = 8;
        ft4[0]->u3 = u + 7;
        ft4[0]->v3 = 8;
        u = (d2 + 0x11) * 8;
        ft4[1]->u0 = u;
        ft4[1]->v0 = 0;
        ft4[1]->u1 = u + 7;
        ft4[1]->v1 = 0;
        ft4[1]->u2 = u;
        ft4[1]->v2 = 8;
        ft4[1]->u3 = u + 7;
        ft4[1]->v3 = 8;
    } else {
        u = (d1 + 0x11) * 8;
        ft4[0]->u0 = u;
        ft4[0]->v0 = 0;
        ft4[0]->u1 = u + 7;
        ft4[0]->v1 = 0;
        ft4[0]->u2 = u;
        ft4[0]->v2 = 7;
        ft4[0]->u3 = u + 7;
        ft4[0]->v3 = 7;
        u = (d2 + 0x11) * 8;
        ft4[1]->u0 = u;
        ft4[1]->v0 = 0;
        ft4[1]->u1 = u + 7;
        ft4[1]->v1 = 0;
        ft4[1]->u2 = u;
        ft4[1]->v2 = 7;
        ft4[1]->u3 = u + 7;
        ft4[1]->v3 = 7;
    }
    z >>= 2;
    z = z < 2 ? 2 : z > 0x1000 ? 0x1000 : z;
    addPrim(ot[z], ft4[1]);
    addPrim(ot[z], ft4[0]);
    return ++ft4[1];
}

#ifdef NON_MATCHING
/* Instruction scheduling only (two prologue moves and one addiu placed differently). */
void *battle_draw_menu_sprite(unsigned int *ot, short x, short y, int u, unsigned short v, unsigned short w, unsigned short h,
                   int alt)
{
    DR_MODE *dr = D_80163C74;
    SPRT *s = (SPRT *)(dr + 20);

    func_80044A68(dr, 1, 0, 0x1F, 0);
    SetSprt(s);
    if (!(alt & 1)) s->clut = GetClut(0x100, 0x1E7); else s->clut = GetClut(0x100, 0x1E4);
    s->r0 = 0x80;
    s->g0 = 0x80;
    s->b0 = 0x80;
    s->u0 = u;
    s->v0 = v;
    s->w = w;
    s->h = h;
    s->x0 = x;
    s->y0 = y;
    addPrim(ot, s);
    addPrim(ot, dr);
    return s + 1;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_draw_menu_sprite);
#endif

void battle_draw_enemy_marker(unsigned char i)
{
    if (D_80163C7C != 4 || D_800FAFDC || D_801620A4)
        return;
    D_80163C74 = VIEW(battle_draw_menu_sprite, void * (*)(unsigned int *, short, short, int, int, int, int, int))(&D_801517C0->tail[5], D_801516FC[i].x + 3, D_801516FC[i].y - 14, 0, 0xD0, 0x30, 0x10, 0);
}

#ifdef NON_MATCHING
/* After RotTransPers the game reads sx/sy through a register holding 0x1F800004 (lui/ori), ours through lui+offset;
 * rest same. */
void battle_popup_task(void)
{
    BattleTask *t = &D_801621F0[D_801590D4];
    short *sxy;
    long z;
    int i;
    int y;

    switch (D_801621F0[D_801590D4].p.x2) {
    case 0:
        t->p.x2 = 1;
        i = t->p.x10;
        t->p.x4 = 0xB;
        t->p.xC = 0;
        POP_SCRATCH->bone = D_801518E4[t->p.x10].bone[0];
        battle_bone_position(i, POP_SCRATCH->bone, &D_80151200[i].anchor.pos);
        D_80151200[t->p.x10].anchor.rot.vx = D_80151200[t->p.x10].anchor.rot.vy = D_80151200[t->p.x10].anchor.rot.vz = 0;
        D_80151200[t->p.x10].anchor.parent = &D_800F8158[0].m;
        break;
    case 1:
        if (!t->p.x4) {
            t->p.state = -1;
            break;
        }
        RotMatrixYXZ(&D_80151200[t->p.x10].anchor.rot, &D_80151200[t->p.x10].anchor.m);
        battle_node_under_parent(&D_80151200[t->p.x10].anchor);
        sxy = &POP_SCRATCH->sx;
        z = RotTransPers(&D_800E7D08, (long *)sxy, &POP_SCRATCH->p, &POP_SCRATCH->flag);
        t->p.x6 = sxy[0];
        y = sxy[1];
        POP_SCRATCH->z = z;
        t->p.xA = y;
        t->p.x8 = y - D_800EA230[t->p.xC];
        if (t->p.x6 < 0x18)
            t->p.x6 = 0x18;
        if (t->p.x6 > 0x128)
            t->p.x6 = 0x128;
        if (t->p.x8 < 0x10)
            t->p.x8 = 0x10;
        if (t->p.x8 > 0x96)
            t->p.x8 = 0x96;
        battle_draw_popup_number(t->p.x6, t->p.x8, t->p.xE, D_800EA230[t->p.xC++], t->p.x14);
        D_801621F0[D_801590D4].p.x4--;
        break;
    }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_popup_task);
#endif

void battle_draw_popup_number(short x, short y, short n, unsigned char rise, short kind)
{
    BattleTask *t = &D_801621F0[D_801590D4];
    int w;
    int i;

    *(int *)0x1F800008 = battle_digit_glyphs(n, D_800F4B14);
    switch (n) {
    case -1:
        D_80163C74 = battle_draw_menu_sprite(&D_801517C0->tail[5], t->p.x6 - 0xC, t->p.x8, 0x80, 0x88, 0x18, 0xB, kind);
        return;
    case -2:
        D_80163C74 = battle_draw_menu_sprite(&D_801517C0->tail[5], t->p.x6 - 0x10, t->p.x8, 0x20, 0xE0, 0x20, 0xA, kind);
        return;
    case -3:
        D_80163C74 = battle_draw_menu_sprite(&D_801517C0->tail[5], t->p.x6 - 0x18, t->p.x8, 0x20, 0xEA, 0x20, 0xA, kind);
        D_80163C74 = battle_draw_menu_sprite(&D_801517C0->tail[5], t->p.x6 + 8, t->p.x8, 0x20, 0xF4, 0x12, 0xA, kind);
    }
    w = *(int *)0x1F800008 * 4;
    if (kind & 4)
        D_80163C74 = battle_draw_menu_sprite(&D_801517C0->tail[5], t->p.x6 + w + 1, t->p.x8 + 6, 0x80, 0x93, 0xF, 5, kind);
    for (i = 0; i < *(int *)0x1F800008; i++) {
        int x = w - 8;

        w -= 9;
        D_80163C74 = battle_draw_menu_sprite(&D_801517C0->tail[5], t->p.x6 + x, t->p.x8, D_800F4B14[3 - i], 0x88, 8, 0xB, kind);
    }
}

#ifdef NON_MATCHING
/* The `li t2,3` constant is hoisted after, not before, the 0x66666667 constant (loop-invariant order). */
unsigned char battle_digit_glyphs(short n, short *digits)
{
    int i;
    int m;

    for (i = 0; i < 4; i++) {
        m = n; n = m / 10; digits[3 - i] = m % 10 * 8 + 0x98;
    }
    for (i = 0; i < 3; i++) {
        if (digits[i] != 0x98)
            return 4 - i;
        digits[i] = 0;
    }
    return 1;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_digit_glyphs);
#endif

void battle_play_actor_sound(unsigned char i, short arg, unsigned char play)
{
    if (!play)
        return;
    snd_request.id = 0x2A;
    snd_request.arg[0] = (D_801516FC[i].x0 / 5 * 2) & 0x7E;
    snd_request.arg[1] = arg;
    snd_submit_request();
}

void battle_spin_task_step(unsigned char k)
{
    int a = D_80162978[k].t.x8;
    int i;

    if (!D_80162978[k].t.x4) {
        D_80162978[k].t.state = -1;
        D_801518E4[a].flags25 &= 0x7F;
        D_80151200[a].flagsC &= ~0x20;
        D_801518E4[a].x26 = 1;
        D_80151200[a].step_mode = 0;
        battle_reset_actor_place(a);
        return;
    }
    D_801518E4[a].x14 += 0x80;
    D_801518E4[a].far[0] -= 16;
    for (i = 0; i < D_801518E4[a].bone_count; i++)
        D_801518E4[a].bones[i].rot.vy += 0x40;
    D_80162978[k].t.x4--;
}

void battle_spin_task(void)
{
    int k = D_8015169C;
    int a;

    switch (D_80162978[k].t.x2) {
    case 0:
        D_80162978[k].t.x4 = 0xE;
        D_80162978[k].t.x2++;
        a = D_80162978[k].t.x8;
        battle_play_actor_sound(a, 0x16, D_80162978[k].t.x6);
        D_80151200[a].step_mode = 3;
        D_801518E4[a].far[0] = 0xF8;
        D_801518E4[a].far[1] = 0;
        D_801518E4[a].far[2] = 0;
        D_801518E4[a].x14 = 0x800;
        VIEW(battle_mark_actor_parts, void (*)(int))(a);
    case 1:
        battle_spin_task_step(D_8015169C);
    }
}

void battle_turn_task_step(unsigned char k)
{
    int a = D_80162978[k].t.x8;

    if (!D_80162978[k].t.x4) {
        D_80162978[k].t.state = -1;
        D_801518E4[a].flags25 &= 0x7F;
        D_80151200[a].flagsC &= ~0x20;
        D_801518E4[a].x26 = 1;
        battle_reset_actor_place(a);
        return;
    }
    D_801518E4[a].x14 += 0x80;
    D_801518E4[a].far[0] -= 16;
    D_80162978[k].t.x4--;
}

void battle_turn_task(void)
{
    int k = D_8015169C;
    int a;

    switch (D_80162978[k].t.x2) {
    case 0:
        D_80162978[k].t.x4 = 0xE;
        D_80162978[k].t.x2++;
        a = D_80162978[k].t.x8;
        battle_play_actor_sound(a, 0x16, D_80162978[k].t.x6);
        D_801518E4[a].far[0] = 0xF8;
        D_801518E4[a].far[1] = 0;
        D_801518E4[a].far[2] = 0;
        D_801518E4[a].x14 = 0x800;
        VIEW(battle_mark_actor_parts, void (*)(int))(a);
    case 1:
        battle_turn_task_step(D_8015169C);
    }
}

void battle_tumble_task_step(unsigned char k)
{
    int a = D_801620AC[k].t.x8;
    int i;

    if (!D_801620AC[k].t.x4) {
        D_801620AC[k].t.state = -1;
        D_801518E4[a].flags25 &= 0x7F;
        D_80151200[a].flagsC &= ~0x20;
        D_801518E4[a].x26 = 1;
        battle_reset_actor_place(a);
        return;
    }
    D_801518E4[a].x14 += 0x80;
    if (D_801518E4[a].far[0])
        D_801518E4[a].far[0] -= 16;
    for (i = 0; i < D_801518E4[a].bone_count; i++) {
        D_801518E4[a].bones[i].pos.vy += D_800EA23A[D_801620AC[k].t.x4];
        D_801518E4[a].bones[i].rot.vx += 0x100;
        D_801518E4[a].bones[i].rot.vy += 0x100;
        D_801518E4[a].bones[i].rot.vz += 0x100;
    }
    D_801620AC[k].t.x4--;
}

void battle_tumble_task(void)
{
    int k = D_801590D0;
    int a;

    switch (D_801620AC[k].t.x2) {
    case 0:
        D_801620AC[k].t.x4 = 0xE;
        D_801620AC[k].t.x2++;
        a = D_801620AC[k].t.x8;
        battle_play_actor_sound(a, 0x16, D_801620AC[k].t.x6);
        D_801518E4[a].x14 = 0x800;
        D_801518E4[a].far[0] = D_801620AC[D_801590D0].t.xA;
        D_801518E4[a].far[1] = 0;
        D_801518E4[a].far[2] = 0;
        VIEW(battle_mark_actor_parts, void (*)(int))(a);
    case 1:
        battle_tumble_task_step(D_801590D0);
    }
}

void battle_stretch_task_step(unsigned char k)
{
    int a = D_80162978[k].t.x8;

    if (!D_80162978[k].t.x4) {
        D_80162978[k].t.state = -1;
        D_801518E4[a].flags25 &= 0x7F;
        D_80151200[a].flagsC &= ~0x20;
        D_801518E4[a].x26 = 1;
        battle_reset_actor_place(a);
        return;
    }
    D_801518E4[a].x14 += 0x80;
    D_801518E4[a].far[0] -= 16;
    D_80151200[a].scale[0] += 0x100;
    D_80151200[a].scale[1] -= 0x100;
    D_80151200[a].scale[2] += 0x100;
    D_80162978[k].t.x4--;
}

void battle_stretch_task(void)
{
    int k = D_8015169C;
    int a;

    switch (D_80162978[k].t.x2) {
    case 0:
        D_80162978[k].t.x4 = 0xE;
        D_80162978[k].t.x2++;
        a = D_80162978[k].t.x8;
        battle_play_actor_sound(a, 0x16, D_80162978[k].t.x6);
        D_801518E4[a].far[0] = 0xF8;
        D_801518E4[a].far[1] = 0;
        D_801518E4[a].far[2] = 0;
        D_801518E4[a].x14 = 0x800;
        VIEW(battle_mark_actor_parts, void (*)(int))(a);
    case 1:
        battle_stretch_task_step(D_8015169C);
    }
}

#ifdef NON_MATCHING
/* Only the frame size (0x28 vs 0x20): `short k` gives the game's code but GCC 2.6.3 reserves 8 more stack bytes;
 * `int k` gives the frame but a different register for k. */
void battle_rock_task(void)
{
    short k = D_801590D4;
    int a = D_801621F0[k].p.x8;

    if (!D_801621F0[k].p.x4) {
        D_801621F0[k].p.state = -1;
        return;
    }
    if (D_801621F0[k].p.x4 == 0x3A || D_801621F0[k].p.x4 == 0x40)
        D_80163C74 = battle_flash_view(0xFA, 0xFA, 0xFA);
    if (D_801621F0[k].p.x4 & 1)
        D_801518E4[a].node.pos.vz = D_801621F0[k].p.xA + 0x40;
    else
        D_801518E4[a].node.pos.vz = D_801621F0[k].p.xA - 0x40;
    D_801621F0[k].p.x4--;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_rock_task);
#endif

void battle_rock_end_step(unsigned char k)
{
    int a = D_80162978[k].t.x8;

    if (D_80162978[k].t.x4 == 1) {
        D_80162978[k].t.state = -1;
        D_801518E4[a].flags25 &= 0x7F;
        D_80151200[a].flagsC &= ~0x20;
        D_801518E4[a].x26 = 1;
        D_801518E4[a].far[0] = 0;
        D_801518E4[a].x14 = 0x1000;
        battle_reset_actor_place(a);
        return;
    }
    D_801518E4[a].x14 += 0x20;
    D_801518E4[a].far[0] -= 4;
    D_80162978[k].t.x4--;
}

void battle_rock_task_start(void)
{
    int k = D_8015169C;
    int a;
    int n;

    switch (D_80162978[k].t.x2) {
    case 0:
        D_80162978[k].t.x4 = 0x40;
        D_80162978[k].t.x2++;
        a = D_80162978[k].t.x8;
        battle_play_actor_sound(a, 0x1C0, D_80162978[k].t.x6);
        n = battle_task60_start(battle_rock_task);
        D_801621F0[n].p.x8 = a;
        D_801621F0[n].p.x4 = 0x40;
        D_801621F0[n].p.xA = D_801518E4[a].node.pos.vz;
        D_801518E4[a].far[0] = 0xFF;
        D_801518E4[a].far[1] = 0;
        D_801518E4[a].far[2] = 0;
        D_801518E4[a].x14 = 0x800;
        VIEW(battle_mark_actor_parts, void (*)(int))(a);
    case 1:
        battle_rock_end_step(D_8015169C);
    }
}

void battle_flatten_task_step(unsigned char k)
{
    int a = D_80162978[k].t.x8;

    if (!D_80162978[k].t.x4) {
        D_80162978[k].t.state = -1;
        D_801518E4[a].flags25 &= 0x7F;
        D_80151200[a].flagsC &= ~0x20;
        D_801518E4[a].x26 = 1;
        return;
    }
    D_801518E4[a].x14 += 0x80;
    D_801518E4[a].far[0] -= 8;
    D_801518E4[a].far[1] -= 8;
    D_801518E4[a].far[2] -= 8;
    D_80151200[a].scale[0] = 0;
    D_80151200[a].scale[1] = 0x1000;
    D_80151200[a].scale[2] = 0x1000;
    D_801518E4[a].node.rot.vy += 0x100;
    D_80162978[k].t.x4--;
}

void battle_flatten_task(void)
{
    int k = D_8015169C;
    int a;

    switch (D_80162978[k].t.x2) {
    case 0:
        D_80162978[k].t.x4 = 0x10;
        D_80162978[k].t.x2++;
        a = D_80162978[k].t.x8;
        battle_play_actor_sound(a, 0x16, D_80162978[k].t.x6);
        D_801518E4[a].far[0] = 0x80;
        D_801518E4[a].far[1] = 0x80;
        D_801518E4[a].far[2] = 0x80;
        D_801518E4[a].x14 = 0;
        VIEW(battle_mark_actor_parts, void (*)(int))(a);
    case 1:
        battle_flatten_task_step(D_8015169C);
    }
}

void battle_flatten2_task_step(unsigned char k)
{
    int a = D_80162978[k].t.x8;

    if (!D_80162978[k].t.x4) {
        D_80162978[k].t.state = -1;
        D_801518E4[a].flags25 &= 0x7F;
        D_80151200[a].flagsC &= ~0x20;
        D_801518E4[a].x26 = 1;
        return;
    }
    D_801518E4[a].x14 += 0x80;
    D_801518E4[a].far[0] -= 8;
    D_801518E4[a].far[1] -= 8;
    D_801518E4[a].far[2] -= 8;
    D_80151200[a].scale[0] = 0x1000;
    D_80151200[a].scale[1] = 0x1000;
    D_80151200[a].scale[2] = 0;
    D_801518E4[a].node.pos.vy -= 0x80;
    D_80162978[k].t.x4--;
}

void battle_flatten2_task(void)
{
    int k = D_8015169C;
    int a;

    switch (D_80162978[k].t.x2) {
    case 0:
        D_80162978[k].t.x4 = 0x10;
        D_80162978[k].t.x2++;
        a = D_80162978[k].t.x8;
        battle_play_actor_sound(a, 0x16, D_80162978[k].t.x6);
        D_801518E4[a].far[0] = 0x80;
        D_801518E4[a].far[1] = 0x80;
        D_801518E4[a].far[2] = 0x80;
        D_801518E4[a].x14 = 0;
        VIEW(battle_mark_actor_parts, void (*)(int))(a);
    case 1:
        battle_flatten2_task_step(D_8015169C);
    }
}

void battle_fade_white_task(void)
{
    switch (D_801621F0[D_801590D4].p.x2) {
    case 0:
        D_80166F70 = 0;
        D_80166F60 = 0;
        D_80166F5C = 0;
        D_801621F0[D_801590D4].p.x2 = 1;
        D_801621F0[D_801590D4].p.x4 = 0xF;
        D_801621F0[D_801590D4].p.x8 = 0x10;
        D_80162974 = 1;
        D_80163C74 = battle_flash_screen(D_80166F70, D_80166F60, D_80166F5C);
        D_80166F70 += D_801621F0[D_801590D4].p.x8;
        D_80166F5C = D_80166F70;
        D_80166F60 = D_80166F70;
        D_801621F0[D_801590D4].p.x4--;
        break;
    case 1:
        if (!D_801621F0[D_801590D4].p.x4) {
            D_80166F70 = 0xFF;
            D_80166F60 = 0xFF;
            D_80166F5C = 0xFF;
            D_801621F0[D_801590D4].p.x2 = 2;
            D_80163C74 = battle_flash_screen(D_80166F70, D_80166F60, D_80166F5C);
            SetDispMask(0);
        } else {
            D_80163C74 = battle_flash_screen(D_80166F70, D_80166F60, D_80166F5C);
            D_80166F70 += D_801621F0[D_801590D4].p.x8;
            D_80166F5C = D_80166F70;
            D_80166F60 = D_80166F70;
            D_801621F0[D_801590D4].p.x4--;
        }
        break;
    case 2:
        D_80163C74 = battle_flash_screen(D_80166F70, D_80166F60, D_80166F5C);
        SetDispMask(0);
        break;
    }
}

void battle_draw_closing_bands(short k)
{
    if (!D_801621F0[k].p.x4) {
        D_801621F0[k].p.state = -1;
        return;
    }
    D_80163C74 = battle_draw_band(0, D_801621F0[k].p.xA, 0x140, 0x2F, D_800EA25C);
    D_80163C74 = battle_draw_band(0, D_801621F0[k].p.xA + 0x2F, 0x140, 0x20, D_800EA258);
    D_80163C74 = battle_draw_band(0, D_801621F0[k].p.x8, 0x140, 0x20, D_800EA260);
    D_80163C74 = battle_draw_band(0, D_801621F0[k].p.x8 + 0x20, 0x140, 0x2F, D_800EA25C);
    D_801621F0[k].p.x8 += 4;
    D_801621F0[k].p.xA -= 4;
    D_801621F0[k].p.x4--;
}

void battle_closing_bands_task(void)
{
    int k = D_801590D4;

    switch (D_801621F0[k].p.x2) {
    case 0:
        D_801621F0[k].p.x4 = 0x15;
        D_801621F0[k].p.x8 = 0x57;
        D_801621F0[k].p.xA = 8;
        D_801621F0[k].p.x2++;
    case 1:
        battle_draw_closing_bands(k);
    }
}

#ifdef NON_MATCHING
/* Register allocation only (g4 vs x/y in s2/s3/s4). */
void *battle_draw_band(short x, short y, short w, short h, unsigned char *colours)
{
    DR_MODE *dr = D_80163C74;
    /* The packets sit sizeof()s counted in DR_MODEs apart, as in battle_draw_menu_sprite. */
    DR_MODE *dr2 = dr + 12;
    POLY_G4 *g4 = (POLY_G4 *)(dr + 72);
    unsigned int *ot;

    func_80044A68(dr, 1, 0, 0x40, 0);
    func_80044A68(dr2, 1, 0, 0x20, 0);
    SetPolyG4(g4);
    func_80046848(g4, 1);
    g4->r0 = colours[0];
    g4->g0 = colours[0];
    g4->b0 = colours[0];
    g4->r1 = colours[0];
    g4->g1 = colours[0];
    g4->b1 = colours[0];
    g4->r2 = colours[1];
    g4->g2 = colours[1];
    g4->b2 = colours[1];
    g4->r3 = colours[1];
    g4->g3 = colours[1];
    g4->b3 = colours[1];
    g4->x0 = x;
    g4->y0 = y;
    g4->x1 = x + w;
    g4->y1 = y;
    g4->x2 = x;
    g4->y2 = y + h;
    g4->x3 = x + w;
    g4->y3 = y + h;
    ot = &D_801517C0->tail[31];
    addPrim(ot, dr2);
    addPrim(ot, g4);
    addPrim(ot, dr);
    return g4 + 1;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_draw_band);
#endif

void *battle_flash_view(unsigned char a, unsigned char b, unsigned char c)
{
    return battle_draw_view_rect(a, b, c, 1, &D_801517C0->tail[5]);
}

void *battle_flash_screen(unsigned char a, unsigned char b, unsigned char c)
{
    return battle_draw_view_rect(a, b, c, 2, &D_801517C0->tail[31]);
}

void *battle_draw_view_rect(unsigned char r, unsigned char g, unsigned char b, int mode, unsigned int *ot)
{
    DR_MODE *dr = D_80163C74;
    /* sizeof(POLY_F4) counted in DR_MODEs, as in battle_draw_menu_sprite. */
    POLY_F4 *f4 = (POLY_F4 *)(dr + 24);

    func_80044A68(dr, 1, 0, (mode & 3) << 5, 0);
    SetPolyF4(f4);
    func_80046848(f4, 1);
    f4->r0 = r;
    f4->g0 = g;
    f4->b0 = b;
    f4->x0 = 0;
    f4->y0 = 8;
    f4->x1 = 0x140;
    f4->y1 = 8;
    f4->x2 = 0;
    f4->y2 = 0xA6;
    f4->x3 = 0x140;
    f4->y3 = 0xA6;
    addPrim(ot, f4);
    addPrim(ot, dr);
    return f4 + 1;
}

void battle_status_0x800_pose(unsigned char i)
{
    int k;
    int b;

    if (D_80151200[i].flags & 0x800) {
        if (D_80151200[i].flagsC & 0x40)
            return;
        D_80151200[i].flagsC |= 0x40;
        D_80151200[i].model = 6;
        D_801518E4[i].script = 5;
    } else {
        if (!(D_80151200[i].flagsC & 0x40))
            return;
        D_80151200[i].flagsC &= ~0x40;
        if (i < 4) {
            D_80151200[i].model = i;
            VIEW_ARGS(battle_anims_restore, void (*)(void))();
        } else {
            D_80151200[i].model = 0;
            D_801518E4[i].x26 = 1;
        }
    }
    D_801518E4[i].flags3E |= 1;
    if (i < 4) {
        battle_setup_member_model(i);
        if (i == D_801590CC) {
            if (D_801518E4[i].script == 0x1D || D_801518E4[i].script == 0x1E || D_801518E4[i].script == 0x1F ||
                D_801518E4[i].script == 0x20 || D_801518E4[i].script == 0x21) {
                D_801518E4[i].x26 = 0;
                D_801518E4[i].script = 0x10;
            }
        }
        k = D_80151200[i].model;
        VIEW(battle_run_action_script, void (*)(unsigned char, int, void *, void *))(i, (unsigned char **)(((int * *)D_800F8384)[k][2] + 0x68), ((int * *)D_800F8384)[k] + 3, ((int * *)D_800F8384)[k]);
        return;
    }
    battle_setup_enemy_model(i);
    /* k and b are never set on this path: the game passes whatever its registers hold. */
    VIEW(battle_step_enemy_script, void (*)(unsigned char, int, int))(i, k, b);
}

void battle_status_0x1000_lift(unsigned char i)
{
    int n;

    if (D_80151200[i].flags & 0x1000) {
        if (D_80151200[i].flagsC & 0x80)
            return;
        D_80151200[i].flagsC |= 0x80;
        n = battle_task60_start(battle_lift_task);
        D_801621F0[n].p.x6 = i;
        D_801621F0[n].p.x4 = 16;
        D_801621F0[n].p.x2 = -0x80;
    } else {
        if (!(D_80151200[i].flagsC & 0x80))
            return;
        D_80151200[i].flagsC &= ~0x80;
        n = battle_task60_start(battle_lift_task);
        D_801621F0[n].p.x6 = i;
        D_801621F0[n].p.x4 = 16;
        D_801621F0[n].p.x2 = 0x80;
    }
}

void battle_lift_task(void)
{
    int k = D_801590D4;

    if (!D_801621F0[k].p.x4) {
        D_801621F0[k].p.state = -1;
        return;
    }
    D_801518E4[D_801621F0[k].p.x6].scale += D_801621F0[k].p.x2;
    D_801621F0[k].p.x4--;
}

void battle_lift_effect_task(void)
{
    int k = D_8015169C;

    if (!D_80162978[k].t.x4) {
        D_80162978[k].t.state = -1;
        D_801518E4[D_80162978[k].t.x6].x26 = 1;
        return;
    }
    D_801518E4[D_80162978[k].t.x6].scale += D_80162978[k].t.x2;
    D_80162978[k].t.x4--;
}

void battle_init_stars(void)
{
    BattleNode *b = D_8015E1E8.stars;
    unsigned char *p = D_8015E1E8.x3800[0];
    int i;

    for (i = 0; i < 256; i++) {
        b->pos.vx = (VIEW(battle_rand_u16, int (*)(void))() & 0x3FFF) - 0x2000;
        b->pos.vy = -10000 - VIEW(battle_rand_u16, int (*)(void))() / 2;
        b->pos.vz = (VIEW(battle_rand_u16, int (*)(void))() & 0x3FFF) - 0x2000;
        b->rot.vx = 0;
        b->rot.vy = 0;
        b->rot.vz = 0;
        b->parent = &D_800FA63C.m;
        b++;
        p[0] = 0;
        p[1] = 0;
        p += 2;
    }
}

void battle_draw_stars(void)
{
    BattleNode *b = D_8015E1E8.stars;
    unsigned char *p = D_8015E1E8.x3800[0];
    int i;

    for (i = 0; i < 256; i++) {
        switch (p[0]) {
        case 0:
            if (b->pos.vy > 0)
                p[0] = 1;
            else
                b->pos.vy += 400;
            break;
        case 8:
            p[0] = 0;
            b->pos.vy = -10000 - VIEW(battle_rand_u16, int (*)(void))() / 2;
            break;
        default:
            b->pos.vy = 0;
        }
        RotMatrixYXZ(&b->rot, &b->m);
        battle_node_under_parent(b);
        if (!p[0]) {
            D_80163C74 = battle_draw_star_streak((unsigned int **)D_801517C0->ot);
        } else {
            p[0]++;
            p[1] += 0x20;
            D_80163C74 = battle_draw_star_twinkle(&D_801517C0->tail[2], p[1]);
        }
        b++;
        p += 2;
    }
}

#ifdef NON_MATCHING
/* One sb (u0) scheduled later. */
void *battle_draw_star_twinkle(unsigned int *ot, int u)
{
    POLY_FT4 *ft4 = D_80163C74;

    SetPolyFT4(ft4);
    ft4->tpage = 0x28A;
    ft4->clut = GetClut(0x140, 0x1FE);
    ft4->r0 = 0x80;
    ft4->g0 = 0x80;
    ft4->b0 = 0x80;
    RotTransPers4(&D_800EA264[0], &D_800EA264[1], &D_800EA264[2], &D_800EA264[3], (long *)&ft4->x0,
                  (long *)&ft4->x1, (long *)&ft4->x2, (long *)&ft4->x3, (long *)0x1F800000, (long *)0x1F800008);
    ft4->u0 = u;
    ft4->v0 = 0xA0;
    ft4->u1 = u + 0x20;
    ft4->v1 = 0xA0;
    ft4->u2 = u;
    ft4->v2 = 0xC0;
    ft4->u3 = u + 0x20;
    ft4->v3 = 0xC0;
    addPrim(ot, ft4);
    return ft4 + 1;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_draw_star_twinkle);
#endif

void *battle_draw_star_streak(unsigned int **ot)
{
    LINE_G2 *l = D_80163C74;
    long p, flag;
    int z;

    SetLineG2(l);
    RotTransPers(&D_800EA284[0], (long *)&l->x0, &p, &flag);
    z = RotTransPers(&D_800EA284[1], (long *)&l->x1, &p, &flag) >> 2;
    l->r1 = 0x80;
    l->g1 = 0x80;
    l->b1 = 0x80;
    l->r0 = 1;
    l->g0 = 1;
    l->b0 = 1;
    z = z < 2 ? 2 : z > 0x1000 ? 0x1000 : z;
    addPrim(ot[z], l);
    return l + 1;
}

void battle_clear_messages(void)
{
    int i;
    short none = -1;

    for (i = 0x17A; i >= 0; i -= 6)
        *(short *)(((char *)D_800F9DA8) + i) = none;
}

void battle_queue_message(short id, unsigned char delay, unsigned char frames, short sound)
{
    int i;

    for (i = 0; i < 64; i++) {
        if (D_800F9DA8[i].id == -1) {
            D_800F9DA8[i].id = id;
            D_800F9DA8[i].delay = delay - 1;
            D_800F9DA8[i].sound = sound;
            if (!frames)
                D_800F9DA8[i].frames = VIEW(battle_get_x, unsigned char (*)(void))();
            else
                D_800F9DA8[i].frames = frames;
            return;
        }
    }
}

#ifdef NON_MATCHING
/* The game reaches frames through the base register s0 and copies it to t0 for the compaction loop; ours folds to
 * constant addresses (2 more instructions). */
void battle_run_messages(void)
{
    BattleMessage *q = D_800F9DA8;
    int i, j;

    D_800F9DA4 |= 2;
    if (q->id != -1) {
        if (!D_800F9DA8[0].delay) {
            if (D_800F9DA8[0].sound) {
                VIEW(battle_play_effect, void (*)(int))(0x2D7);
                D_800F9DA8[0].sound = 0;
            }
            if (!q->frames) {
                q->id = -1;
                for (i = 0; i < 64; i++) {
                    if (q->id == -1) {
                        for (j = 0; j < 63; j++) {
                            D_800F9DA8[j].id = D_800F9DA8[j + 1].id;
                            D_800F9DA8[j].delay = D_800F9DA8[j + 1].delay;
                            D_800F9DA8[j].frames = D_800F9DA8[j + 1].frames;
                            D_800F9DA8[j].sound = D_800F9DA8[j + 1].sound;
                        }
                        q[63].id = -1;
                    }
                }
                return;
            }
            VIEW(battle_show_message, void (*)(int))(q->id);
            q->frames--;
            return;
        }
        D_800F9DA8[0].delay--;
    }
    VIEW(battle_show_message, void (*)(int))(-1);
    D_800F9DA4 &= ~2;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_run_messages);
#endif

#ifdef NON_MATCHING
/* The place switch: the game tests -1, 1, 7 in a line, GCC builds a balanced tree from the switch (and an if-chain
 * lays it out differently); 0x20 gets hoisted into an s-register. */
void battle_sort_party_places(void)
{
    int i, j, pass;
    short key, place;

    for (i = 0; i < 3; i++) {
        if (scene.places[i].id == -1)
            key = 200;
        else if (scene.places[i].id == 1) {
            /* the weapon model byte: WeaponData's +9 */
            switch (party_member(i)->weapon.pad9[0] & 0xF0) {
            case 0x10:
                key = 11;
                break;
            case 0x20:
                key = 12;
                break;
            case 0x30:
                key = 13;
                break;
            default:
                ((struct { short key; short place; } *)&D_800FA9C4)[i].key = 1;
                goto next;
            }
        } else if (scene.places[i].id == 7) {
            switch (party_member(i)->weapon.pad9[0] & 0xF0) {
            case 0x10:
                key = 14;
                break;
            case 0x20:
                key = 15;
                break;
            default:
                key = 7;
                break;
            }
        } else if (scene.setup.area == 0x4E && !scene.places[i].id) {
            ((struct { short key; short place; } *)&D_800FA9C4)[i].key = 16;
            goto next;
        } else
            key = scene.places[i].id;
        ((struct { short key; short place; } *)&D_800FA9C4)[i].key = key;
    next:
        ((struct { short key; short place; } *)&D_800FA9C4)[i].place = i;
    }
    for (pass = 0; pass < 2; pass++) {
        for (j = 0; j < 2; j++) {
            if (((struct { short key; short place; } *)&D_800FA9C4)[j + 1].key < ((struct { short key; short place; } *)&D_800FA9C4)[j].key) {
                key = ((struct { short key; short place; } *)&D_800FA9C4)[j].key;
                ((struct { short key; short place; } *)&D_800FA9C4)[j].key = ((struct { short key; short place; } *)&D_800FA9C4)[j + 1].key;
                ((struct { short key; short place; } *)&D_800FA9C4)[j + 1].key = key;
                place = ((struct { short key; short place; } *)&D_800FA9C4)[j].place;
                ((struct { short key; short place; } *)&D_800FA9C4)[j].place = ((struct { short key; short place; } *)&D_800FA9C4)[j + 1].place;
                ((struct { short key; short place; } *)&D_800FA9C4)[j + 1].place = place;
            }
        }
    }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_sort_party_places);
#endif

int battle_get_x(void)
{
    return (D_8009D7BD >> 2) + 4;
}

void battle_wait_flag(void)
{
    while (D_801518DC)
        battle_cd_step();
}

void battle_copy_tim_clut(unsigned int *tim, unsigned char n)
{
    TIM_IMAGE image;
    unsigned int *dest = ((unsigned int (*)[24])D_800F8CF4)[n];
    int i;

    OpenTIM(tim);
    ReadTIM(&image);
    for (i = 0; i < 24; i++)
        *dest++ = *image.caddr++;
}

void battle_load_place_palettes(void)
{
    int i;

    for (i = 0; i < 3; i++) {
        if (scene.places[i].id != 6)
            continue;
        D_800F4B1C.x = 16;
        D_800F4B1C.y = 0x1E0;
        D_800F4B1C.w = 16;
        D_800F4B1C.h = 3;
        battle_queue_load_image(&D_800F4B1C, ((unsigned char (*)[0x60])D_800F8CF4)[i]);
    }
}

void battle_fade_all_palettes(void)
{
    int i;

    for (i = 0; i < 10; i++)
        battle_fade_palettes(i);
    D_800F4B24.x = 0;
    D_800F4B24.y = 0x1E0;
    D_800F4B24.w = 16;
    D_800F4B24.h = 30;
    battle_queue_load_image(&D_800F4B24, ((unsigned char *)D_80158D0C));
}

#ifdef NON_MATCHING
/* Compiled C with single GTE steps (splat takes it for hand-written); one load and store pair differs. */
void battle_fade_palettes(unsigned char n)
{
    FadeScratch *s = (FadeScratch *)0x1F800020;
    short i, j;
    unsigned short c;

    SetFarColor(D_801518E4[n].far[0], D_801518E4[n].far[1], D_801518E4[n].far[2]);
    ((FadeScratch *)0x1F800020)->p = D_801518E4[n].x14;
    for (i = 0; i < 3; i++) {
        for (j = 1; j < 16; j++) {
            c = D_800F8CF4[n][i][j];
            s->stp = 0x8000;
            s->in[2] = (c & 0x7C00) >> 7;
            s->in[1] = (c & 0x3E0) >> 2;
            s->in[0] = (c & 0x1F) << 3;
            gte_ldrgb_r(s->in);
            gte_lddp_m(s->p);
            gte_dpcs();
            gte_strgb2_r(s->out);
            s->out[2] >>= 3;
            s->out[1] >>= 3;
            s->out[0] >>= 3;
            D_80158D0C[n][i][j] = (unsigned short)s->stp + (s->out[2] << 10) + (s->out[1] << 5) + s->out[0];
        }
    }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_fade_palettes);
#endif

void battle_start_summon(void)
{
    battle_task_start(battle_summon_entrance);
}

void battle_hide_enemies(void)
{
    int i, j;

    for (i = 4; i < 10; i++) {
        D_80151780[i] = D_801518E4[i].flags25;
        D_801518E4[i].flags3E |= 2;
    }
    for (i = 4; i < 10; i++) {
        if (D_80151780[i] & 4)
            D_801518E4[i].flags3E &= ~2;
        if (!(D_80151774 >> i & 1))
            continue;
        for (j = 4; j < 10; j++) {
            if (D_80163C80[i].x == D_80163C80[j].x && D_80163C80[i].z == D_80163C80[j].z)
                D_801518E4[j].flags3E &= ~2;
        }
    }
}

void battle_hide_enemies2(void)
{
    int i, j;

    for (i = 4; i < 10; i++) {
        if (D_80151774 >> i & 1 || D_80151780[i] & 4)
            continue;
        D_801518E4[i].flags3E |= 4;
        D_801518E4[i].flags25 &= ~4;
    }
    for (i = 4; i < 10; i++) {
        if (!(D_80151774 >> i & 1))
            continue;
        for (j = 4; j < 10; j++) {
            if (i != j && D_80163C80[i].x == D_80163C80[j].x && D_80163C80[i].z == D_80163C80[j].z) {
                D_801518E4[j].flags3E &= ~4;
                D_801518E4[j].flags25 &= ~4;
            }
        }
    }
}

void battle_summon_entrance(void)
{
    int i;

    D_80162098 = 0;
    switch (D_80162978[D_8015169C].t.x2) {
    case 0:
        D_80162978[D_8015169C].t.x2++;
        D_80162978[D_8015169C].t.x4 = 0xE;
        D_800F8374 = 0xE;
        VIEW(battle_play_effect, void (*)(int))(0x29);
        for (i = 0; i < 3; i++)
            D_801518E4[i].flags3E |= 2;
        if (D_800FA6D0 == 4)
            battle_hide_enemies();
        break;
    case 1:
        if (!D_80162978[D_8015169C].t.x4) {
            D_800FAFDC = 1;
            D_801518E4[0].flags25 |= 2;
            D_801518E4[1].flags25 |= 2;
            D_801518E4[2].flags25 |= 2;
            D_80162978[D_8015169C].t.x4 = 0x2D;
            D_80162978[D_8015169C].t.x2++;
            switch (D_801518E4[D_801590CC].effect) {
            case 7:
                D_800F57D0 = summon07_801B0040(D_80151774, D_801590CC);
                break;
            case 5:
                D_800F57D0 = summon05_801B0040(D_80151774, D_801590CC);
                break;
            case 17:
                D_800F57D0 = summon17_801B0040(D_80151774, D_801590CC);
                break;
            case 12:
                D_800F57D0 = summon12_801B0040(D_80151774, D_801590CC);
                break;
            case 0:
                D_800F57D0 = summon00_801B0038(D_80151774, D_801590CC);
                break;
            case 4:
                D_800F57D0 = summon04_801B0040(D_80151774, D_801590CC);
                break;
            case 6:
                D_800F57D0 = summon06_801B0040(D_80151774, D_801590CC);
                break;
            case 1:
                D_800F57D0 = summon01_801B0054(D_80151774, D_801590CC);
                break;
            case 2:
                D_800F57D0 = summon02_801B0040(D_80151774, D_801590CC);
                break;
            case 3:
                D_800F57D0 = summon03_801B0038(D_80151774, D_801590CC);
                break;
            case 10:
                D_800F57D0 = summon10_801B0040(D_80151774, D_801590CC);
                break;
            case 8:
                D_800F57D0 = summon08_801B0040(D_80151774, D_801590CC);
                break;
            case 13:
                D_800F57D0 = summon13_801B0040(D_80151774, D_801590CC);
                break;
            case 9:
                D_800F57D0 = summon09_801B0040(D_80151774, D_801590CC);
                break;
            case 11:
                D_800F57D0 = summon11_801B0040(D_80151774, D_801590CC);
                break;
            case 14:
                D_800F57D0 = summon14_801B0060(D_80151774, D_801590CC);
                break;
            case 16:
                D_800F57D0 = summon16_801B0040(D_80151774, D_801590CC);
                break;
            case 15:
                summon15_801B0050(D_80151774, D_801590CC);
                D_80162978[D_8015169C].t.state = -1;
                return;
            }
            battle_setup_actor3();
            D_801518E4[3].flags25 |= 0x10;
            D_80162978[D_8015169C].t.state = -1;
        } else
            D_80162978[D_8015169C].t.x4--;
        break;
    }
}

void battle_load_action_model(void)
{
    D_80162098 = 1;
    switch (D_801518E4[D_801590CC].kind) {
    case 20:
        switch (D_801518E4[D_801590CC].effect) {
        case 0x3D:
            D_800F57D0 = effect20_3D_801B0054(D_80151774, D_801590CC);
            break;
        case 0x3A:
            D_800F57D0 = effect20_3A_801B0054(D_80151774, D_801590CC);
            break;
        case 0x39:
            D_800F57D0 = effect20_39_801B0054(D_80151774, D_801590CC);
            break;
        }
        break;
    case 13:
        switch (D_801518E4[D_801590CC].effect) {
        case 0x14:
            D_800F57D0 = effect13_14_801B0054(D_80151774, D_801590CC);
            break;
        case 0x15:
            D_800F57D0 = effect13_15_801B0084(D_80151774, D_801590CC);
            break;
        case 0x12:
            D_800F57D0 = effect13_12_801B04C0(D_80151774, D_801590CC);
            break;
        case 0x05:
            D_800F57D0 = effect13_05_801B00B4(D_80151774, D_801590CC);
            break;
        }
        break;
    case 32:
        switch (D_801518E4[D_801590CC].effect) {
        case 0x32:
            D_800F57D0 = effect32_32_801B0054(D_80151774, D_801590CC);
            break;
        case 0x90:
            D_800F57D0 = effect32_90_801B00E8(D_80151774, D_801590CC);
            break;
        }
        break;
    case 2:
        switch (D_801518E4[D_801590CC].effect) {
        case 0x07:
            D_800F57D0 = effect02_07_801B0054(D_80151774, D_801590CC);
            break;
        case 0x08:
            D_800F57D0 = effect02_08_801B0084(D_80151774, D_801590CC);
            break;
        case 0x18:
            D_800F57D0 = effect02_18_801B0054(D_80151774, D_801590CC);
            break;
        case 0x0C:
            D_800F57D0 = effect02_0C_801B0498(D_80151774, D_801590CC);
            break;
        }
        break;
    case 4:
        switch (D_801518E4[D_801590CC].effect) {
        case 0x18:
            D_800F57D0 = effect04_18_801B0054(D_80151774, D_801590CC);
            break;
        case 0x1D:
            D_800F57D0 = effect02_0C_801B0498(D_80151774, D_801590CC);
            break;
        }
        break;
    }
    D_801518E4[3].x26 = 0;
    battle_setup_actor3();
    D_801518E4[3].flags25 |= 0x10;
}

#ifdef NON_MATCHING
/* The x4-- and x4=0xE stores: the index and the counter swap registers (a0/v1). */
void battle_proc_party_hide(void)
{
    int i;

    if (!D_801621F0[D_801590D4].t.x2) {
        if (D_80162080)
            return;
        for (i = 0; i < 3; i++) {
            D_801518E4[i].flags3E |= 4;
            if (D_8009CBDC[i] != 0xFF)
                D_801518E4[i].flags25 &= ~2;
        }
        if (D_800FA6D0 == 4)
            battle_hide_enemies2();
        D_800F8374 = 0xE;
        D_801621F0[D_801590D4].t.x2 = 1;
        D_801621F0[D_801590D4].t.x4 = 0xE;
    } else if (D_801621F0[D_801590D4].t.x4)
        D_801621F0[D_801590D4].t.x4--;
    else {
        D_801621F0[D_801590D4].t.state = -1;
        D_800FAFDC = 0;
        D_801518E4[3].x26 = 1;
    }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_proc_party_hide);
#endif

void battle_proc_actor3_show(void)
{
    if (!D_801621F0[D_801590D4].t.x2) {
        D_800F8374 = 0xE;
        D_801518E4[3].flags3E |= 2;
        D_801621F0[D_801590D4].t.x2 = 1;
        D_801621F0[D_801590D4].t.x4 = 0xE;
    } else if (!D_801621F0[D_801590D4].t.x4) {
        D_801518E4[3].flags25 = (D_801518E4[3].flags25 | 2) & ~0x10;
        D_801621F0[D_801590D4].t.state = -1;
        D_801518E4[3].x26 = 1;
        return;
    } else
        D_801621F0[D_801590D4].t.x4--;
    VIEW(battle_start_fades, void (*)(int))(3);
    battle_run_actor3_script();
    if (!(D_801518E4[3].flags25 & 2))
        VIEW(battle_draw_actor, void (*)(int))(3);
}

void battle_task_actor3(void)
{
    if (D_800F8364 == 0xFF) {
        D_80162978[D_8015169C].t.state = -1;
        if (!D_80162098)
            battle_task60_start(battle_proc_party_hide);
        else
            battle_task60_start(battle_proc_actor3_show);
    }
    if (!D_800F8364) {
        D_800F8364 = 1;
        D_801031E0 = 1;
        D_801518E4[3].node.pos.vx = D_80151778[0];
        D_801518E4[3].node.pos.vy = D_8015177A;
        D_801518E4[3].node.pos.vz = D_8015177C;
        D_801518E4[3].node.rot.vy = D_800FAFE8;
    }
    VIEW(battle_start_fades, void (*)(int))(3);
    battle_run_actor3_script();
    if (D_80162098 && !D_80162978[D_8015169C].t.x2) {
        D_80162978[D_8015169C].t.x2 = 1;
        return;
    }
    if (!(D_801518E4[3].flags25 & 2))
        VIEW(battle_draw_actor, void (*)(int))(3);
}

void battle_run_actor3_script(void)
{
    BattleSections *f;

    if (D_801518E4[3].flags25 & 2)
        return;
    f = D_800F57D0;
    VIEW(battle_run_action_script, void (*)(int, int, int *, BattleSections *))(3, (unsigned char **)f->offsets[1], &f->offsets[2], f);
}

#ifdef NON_MATCHING
/* The fog/x16 stores: GCC stores fog through the loop's base register one store early. */
void battle_setup_actor3(void)
{
    BattleSections *f = D_800F57D0;
    int *p;
    unsigned char *p8;
    int i;

    if (!D_801517BC) {
        p = (int *)(f->offsets[1] = f->offsets[1] + (int)f);
        for (i = 0; i < 8; i++)
            *p++ += f->offsets[1];
        VIEW(battle_hang_actor, void (*)(int, void *, int))(3, (int)((char *)D_800F57D0 + f->offsets[0]), 0);
        D_801518E4[3].shadow_w = 0;
        D_801518E4[3].shadow_l = 0;
        D_801518E4[3].weapon = 0;
        D_801518E4[3].scale = 0x1000;
        D_80151200[3].step_mode = 0;
        D_80151200[3].x30 = 0;
        D_80151200[3].scale4[0] = 0x1C0;
        D_80151200[3].scale4[1] = 0x200;
        D_80151200[3].scale4[2] = 0x1C0;
        D_80151200[3].scale4[3] = 0;
        for (i = 0; i < 6; i++) {
            (&D_80151200[3].points[0].eye.x)[i] = D_800EA4F4[i];
            (&D_80151200[3].points[1].eye.x)[i] = D_800EA4F4[i + 6];
        }
        D_801518E4[3].x14 = 0;
        D_801518E4[3].x16 = 0;
        D_80151200[3].x2E = 0;
        D_801518E4[3].node.pos.vz = 0;
        D_801518E4[3].node.pos.vy = 0;
        D_801518E4[3].node.pos.vx = 0;
        D_801518E4[3].node.rot.vz = 0;
        D_801518E4[3].node.rot.vx = 0;
        D_801518E4[3].node.rot.vy = 0;
        p8 = D_801518E4[3].bone;
        for (i = 15; i >= 0; i--)
            p8[i] = 0;
        VIEW(battle_queue_tim, void (*)(void *, int, int, int))((char *)D_800F57D0 + f->offsets[f->count - 1], 0, 0, 0);
    }
    D_801518E4[3].flags25 = 0x80;
    D_801518E4[3].flags3E = 1;
    D_80163787 = 0;
    D_801518E4[3].script = 0;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_setup_actor3);
#endif

void battle_load_skeleton(short *count, unsigned short *skel, short n)
{
    D_801518E4[n].bones[0].pos.vx = D_801518E4[n].bones[0].pos.vy = D_801518E4[n].bones[0].pos.vz = 0;
    *count = skel[0] + 1;
    SKEL_I = 0;
    skel += 2;
    for (; SKEL_I < *count; SKEL_I++) {
        D_801518E4[n].part_flags[SKEL_I] = 0;
        if (((BattleSkelBone *)skel)[SKEL_I].part) {
            if (((BattleSkelBone *)skel)[SKEL_I].part < 0) {
                D_801518E4[n].part_flags[SKEL_I] = 1;
                D_801518E4[n].parts[SKEL_I] =
                    (char *)skel + ((((BattleSkelBone *)skel)[SKEL_I].part & 0x7FFFFFFF) - 4);
            } else
                D_801518E4[n].parts[SKEL_I] = (char *)skel + (((BattleSkelBone *)skel)[SKEL_I].part - 4);
        } else
            D_801518E4[n].parts[SKEL_I] = 0;
        if (SKEL_I) {
            battle_set_parent(&D_801518E4[n].bones[((BattleSkelBone *)skel)[SKEL_I].parent].m, &D_801518E4[n].bones[SKEL_I]);
            D_801518E4[n].bones[SKEL_I].pos.vx = D_801518E4[n].bones[SKEL_I].pos.vy = 0;
            D_801518E4[n].bones[SKEL_I].pos.vz = ((BattleSkelBone *)skel)[((BattleSkelBone *)skel)[SKEL_I].parent].length;
        }
    }
}

void battle_load_weapon_skeleton(short *count, unsigned short *skel, short n)
{
    D_800FA6D8[n].bones[0].pos.vx = D_800FA6D8[n].bones[0].pos.vy = D_800FA6D8[n].bones[0].pos.vz = 0;
    *count = skel[0] + 1;
    SKEL_I = 0;
    skel += 2;
    for (; SKEL_I < *count; SKEL_I++) {
        D_800FA6D8[n].part_flags[SKEL_I] = 0;
        if (((BattleSkelBone *)skel)[SKEL_I].part) {
            if (((BattleSkelBone *)skel)[SKEL_I].part < 0) {
                D_800FA6D8[n].part_flags[SKEL_I] = 1;
                D_800FA6D8[n].parts[SKEL_I] =
                    (char *)skel + ((((BattleSkelBone *)skel)[SKEL_I].part & 0x7FFFFFFF) - 4);
            } else
                D_800FA6D8[n].parts[SKEL_I] = (char *)skel + (((BattleSkelBone *)skel)[SKEL_I].part - 4);
        } else
            D_800FA6D8[n].parts[SKEL_I] = 0;
        if (SKEL_I) {
            battle_set_parent(&D_800FA6D8[n].bones[((BattleSkelBone *)skel)[SKEL_I].parent].m, &D_800FA6D8[n].bones[SKEL_I]);
            D_800FA6D8[n].bones[SKEL_I].pos.vx = D_800FA6D8[n].bones[SKEL_I].pos.vy = 0;
            D_800FA6D8[n].bones[SKEL_I].pos.vz = ((BattleSkelBone *)skel)[((BattleSkelBone *)skel)[SKEL_I].parent].length;
        }
    }
}

int battle_step_animation(short n, short anim, int d)
{
    int r = VIEW(battle_anim_step, int (*)(void *, int, short, int))(D_801518E4[n].bones, D_801518E4[n].anim_pos, anim, (unsigned char *)d);

    D_801518E4[n].anim_pos = r;
    return r == 0;
}

void battle_step_weapon_animation(short n, short anim, int d)
{
    D_800FA6D8[n].anim_pos = VIEW(battle_anim_step, int (*)(void *, int, short, int))(D_800FA6D8[n].bones, D_800FA6D8[n].anim_pos, anim, (unsigned char *)d);
}

void battle_run_action_script(short actor, unsigned char **scripts, void *a2, void *a3)
{
    BattleScratch *sc = (BattleScratch *)0x1F800020;
    short s;
    int k;
    int i, t;

    sc->running = 1;
    sc->script = scripts[D_801518E4[actor].script];
    switch (D_801518E4[actor].script) {
    case 0x2E: sc->script = D_800EEAA0; break;
    case 0x2F: sc->script = D_800EEAB0; break;
    case 0x30: sc->script = D_800EEAB8; break;
    case 0x31: sc->script = D_800EEAE0; break;
    case 0x32: sc->script = D_800EEAEC; break;
    case 0x34: sc->script = D_800EEAD8; break;
    case 0x35: sc->script = D_800EEB1C; break;
    case 0x36: sc->script = D_800EEB10; break;
    case 0x37: sc->script = D_800EEB04; break;
    case 0x38: sc->script = D_800EEAF8; break;
    case 0x39:
        D_801518E4[actor].flags25 |= 0x80;
        sc->script = D_800EEAD0;
        break;
    case 0x3A: sc->script = D_800EEAC8; break;
    case 0x3B: sc->script = D_800EEACC; break;
    }
    if (D_801518E4[actor].flags3E & 1) {
        battle_reset_script(actor);
        D_801518E4[actor].flags3E &= ~1;
    }
    if (D_801518E4[actor].anim_end) {
        while (sc->running) {
            sc->op = SCRIPT_BYTE();
            switch (sc->op) {
            case 0xFE:
                if (D_801518E4[actor].wait)
                    break;
                sc->op = sc->script[D_801518E4[actor].pc];
                if (sc->op != 0xC0)
                    break;
                D_801518E4[actor].pc = 0;
                D_800FA6D8[actor].anim_pos = 0;
                D_80151200[actor].frames = 0;
                (&D_801518E4[actor])->anim_pos = 0; /* through its address, as the game has it */
                D_801518E4[actor].wait = 0;
                D_801518E4[actor].anim = sc->script[0];
                D_801518E4[actor].script = D_80163784[actor];
                sc->script = scripts[D_801518E4[actor].script];
                battle_reset_script(actor);
                break;
            case 0x91:
                SI[0] = SCRIPT_BYTE();
                sc->slot = battle_task60_start(battle_proc_flash);
                D_801621F0[sc->slot].t.x4 = SI[0];
                break;
            case 0x9C:
                battle_sound_a0();
                break;
            case 0xF8: {
                ModelSettings *set;
                SI[0] = SCRIPT_BYTE();
                sc->x2A = battle_task60_start(battle_proc_xform_script);
                if (actor < 4) {
                    set = ((BattleModelSet * *)D_800F8384)[actor]->settings;
                    SI[2] = actor;
                } else {
                    set = ((BattleModelSet * *)D_800F8384)[D_800F7DF4.enemy[actor - 4].model]->settings;
                    SI[2] = D_800F7DF4.enemy[actor - 4].model;
                }
                D_801621F0[sc->x2A].t.x10 = set->x24[SI[0]];
                D_801621F0[sc->x2A].t.x6 = actor;
                D_801621F0[sc->x2A].t.x18 = 0;
                D_801621F0[sc->x2A].t.x4 = 0;
                D_80151200[actor].x34++;
                D_801621F0[sc->x2A].t.x2 = D_80151200[actor].x34;
                break;
            }
            case 0xA9: /* its first operand is skipped; the animation starts 0-15 frames in */
                D_801518E4[actor].pc++;
                D_801518E4[actor].anim = SCRIPT_BYTE();
                D_801518E4[actor].anim_pos = 0;
                D_80151200[actor].frames = 0;
                D_800FA6D8[actor].anim_pos = 0;
                D_800FAFD8 += 3;
                SI[0] = D_800FAFD8 & 0xF;
                for (i = 0; i < SI[0]; i++) {
                    D_80151200[actor].frames++;
                    VIEW(battle_animate_actor, void (*)(int, void *, void *))(actor, (int *)a2, (int)a3);
                }
                sc->running = 0;
                break;
            case 0x8F:
                D_801620A4 = 0;
                break;
            case 0x8E:
                if (!D_801517C4) {
                    D_801620A4 = 1;
                    D_801517C4 = 1;
                }
                break;
            case 0x92:
                D_800FAFDC = 1;
                break;
            case 0x93:
                battle_task60_start(battle_fade_white_task);
                break;
            case 0xB9:
                D_80163F30 = SCRIPT_BYTE();
                D_801637A0[D_801590E0].camera = -2;
                battle_start_camera();
                break;
            case 0xBC:
                D_80163B3C = SCRIPT_BYTE();
                break;
            case 0xFD:
                D_801518E4[actor].node.pos.vx = battle_script_read16(actor, sc->script);
                D_801518E4[actor].node.pos.vy = battle_script_read16(actor, sc->script);
                D_801518E4[actor].node.pos.vz = battle_script_read16(actor, sc->script);
                break;
            case 0x94:
                SI[0] = battle_script_read16(actor, sc->script);
                SI[1] = battle_script_read16(actor, sc->script);
                SI[2] = SCRIPT_BYTE();
                sc->slot = battle_move_task_start(battle_move_turn);
                D_801620AC[sc->slot].t.x8 = actor;
                D_801620AC[sc->slot].t.xA = SI[0];
                D_801620AC[sc->slot].t.xC = SI[1];
                D_801620AC[sc->slot].t.xE = (SI[1] - SI[0]) / SI[2];
                D_801620AC[sc->slot].t.x4 = SI[2];
                break;
            case 0xBA:
                D_801518E4[actor].node.rot.vy = D_801518E4[actor].home_facing;
                D_801518E4[actor].node.rot.vy += battle_script_read16(actor, sc->script);
                /* falls into B4 in the game too, which turns it back: BA only skips its operand */
            case 0xB4:
                switch (D_800FA6D0) {
                case 2:
                    D_801518E4[actor].home_facing = 0x800;
                    break;
                case 4:
                    D_801518E4[actor].home_facing = 0;
                    break;
                }
                D_801518E4[actor].node.rot.vy = D_801518E4[actor].home_facing;
                break;
            case 0x95:
                if (D_800FA6D0 == 2 && actor < 4)
                    D_801518E4[actor].home_facing = 0x800;
                D_801518E4[actor].node.rot.vy = D_801518E4[actor].home_facing;
                break;
            case 0xE5: /* the battle facing again, by layout */
                switch (D_800FA6D0) {
                case 4:
                    if (actor >= 4)
                        break;
                    if (actor == D_800FA6D4 && actor == D_801590CC)
                        break;
                    if (D_801031F0)
                        break;
                    if (actor == D_801590CC) {
                        if (D_801518E4[D_800FA6D4].home_facing)
                            D_801518E4[actor].home_facing = 0;
                        else
                            D_801518E4[actor].home_facing = 0x800;
                    } else {
                        if (D_801518E4[D_801590CC].home_facing)
                            D_801518E4[actor].home_facing = 0;
                        else
                            D_801518E4[actor].home_facing = 0x800;
                    }
                    break;
                case 3:
                case 5:
                case 6:
                    if (actor < 4)
                        break;
                    if (actor == D_801590CC) {
                        if (D_801518E4[D_800FA6D4].home_facing)
                            D_801518E4[actor].home_facing = 0;
                        else
                            D_801518E4[actor].home_facing = 0x800;
                    } else {
                        if (!D_801518E4[D_801590CC].home_facing)
                            D_801518E4[actor].home_facing = 0x800;
                        else
                            D_801518E4[actor].home_facing = 0;
                    }
                    break;
                case 1:
                    if (actor >= 4)
                        D_801518E4[actor].home_facing = 0x800;
                    break;
                case 2:
                    if (actor < 4)
                        D_801518E4[actor].home_facing = 0x800;
                    break;
                }
                D_801518E4[actor].node.rot.vy = D_801518E4[actor].home_facing;
                break;
            case 0xC7: /* starts script n on the enemy actor + d, facing as this one */
                sc->x2E = actor + battle_script_read16(actor, sc->script);
                sc->frames = SCRIPT_BYTE();
                if (sc->x2E < 4 || sc->x2E >= 10)
                    break;
                if (!(D_80151200[actor].flagsC & 4)) {
                    if (!(D_801518E4[sc->x2E].flags25 & 0x80))
                        break;
                    D_801518E4[sc->x2E].node.rot.vy = D_801518E4[sc->x2E].home_facing = D_801518E4[actor].home_facing;
                    D_801518E4[sc->x2E].script = sc->frames;
                } else {
                    if (!(D_80151200[actor].flagsC & 8))
                        break;
                    if (D_801031F0 && D_800FA9C0 != actor)
                        break;
                    if (!(D_801518E4[sc->x2E].flags25 & 0x80))
                        break;
                    D_801518E4[sc->x2E].script = sc->frames;
                }
                D_801518E4[sc->x2E].flags3E |= 1;
                D_801518E4[sc->x2E].x26 = 0;
                D_80151200[sc->x2E].flagsC |= 4;
                break;
            case 0xF9:
                D_801518E4[actor].node.rot.vy = D_801518E4[actor].home_facing;
                break;
            case 0xE3: /* the attacker's home is where it stands */
                D_80163C80[D_801590CC].x = D_801518E4[D_801590CC].node.pos.vx;
                D_80163C80[D_801590CC].z = D_801518E4[D_801590CC].node.pos.vz;
                break;
            case 0xD4:
                sc->dist = battle_script_read16(actor, sc->script);
                sc->frames = SCRIPT_BYTE();
                SI[0] = sc->dist / sc->frames;
                sc->slot = battle_move_task_start(battle_move_rise);
                D_801620AC[sc->slot].t.x8 = actor;
                D_801620AC[sc->slot].t.xA = SI[0];
                D_801620AC[sc->slot].t.x4 = sc->frames;
                break;
            case 0xDF: /* faces the middle of the targets */
                VIEW(battle_targets_middle, void (*)(short, short *))(D_80151774, (void *)sc->mid);
                D_801518E4[actor].node.rot.vy = ratan2(sc->mid[0] - D_801518E4[actor].node.pos.vx,
                                                       sc->mid[2] - D_801518E4[actor].node.pos.vz) + 0x800;
                break;
            case 0xFC: /* faces the target */
                if (D_801031F0) {
                    switch (D_800FA6D0) {
                    case 3:
                    case 5 ... 7:
                        for (i = 4; i < 10; i++) {
                            if (!D_801518E4[actor].home_facing)
                                D_801518E4[i].home_facing = 0x800;
                            else
                                D_801518E4[i].home_facing = 0;
                        }
                        break;
                    case 4:
                        if (scene.sides[0] & D_80151774)
                            D_801518E4[actor].node.rot.vy = 0;
                        if (scene.sides[2] & D_80151774)
                            D_801518E4[actor].node.rot.vy = 0x800;
                        break;
                    }
                    break;
                }
                if (D_801518E4[actor].effect == 0x15 && D_801518E4[actor].kind == 0xD)
                    break;
                if (D_801590CC == D_800F99E8)
                    break;
                D_801518E4[actor].node.rot.vy =
                    ratan2(D_801518E4[D_800F99E8].node.pos.vx - D_801518E4[actor].node.pos.vx,
                           D_801518E4[D_800F99E8].node.pos.vz - D_801518E4[actor].node.pos.vz) + 0x800;
                D_80151200[D_800F99E8].toward =
                    ratan2(D_801518E4[D_800F99E8].node.pos.vx - D_801518E4[actor].node.pos.vx,
                           D_801518E4[D_800F99E8].node.pos.vz - D_801518E4[actor].node.pos.vz);
                break;
            case 0x9A:
            case 0xFB: /* d y: d plus the target's size short of the target */
                sc->dist = battle_script_read16(actor, sc->script);
                sc->x2C = battle_script_read16(actor, sc->script);
                sc->angle = 0x800 - D_80151200[D_800F99E8].toward;
                sc->x2A = ((sc->dist * D_801518E4[actor].scale) >> 12) +
                          ((D_801518E4[D_800F99E8].size * D_801518E4[D_800F99E8].scale) >> 12);
                D_801518E4[actor].node.pos.vx =
                    D_801518E4[D_800F99E8].node.pos.vx - ((rsin(sc->angle) * sc->x2A) >> 12);
                D_801518E4[actor].node.pos.vz =
                    D_801518E4[D_800F99E8].node.pos.vz + ((rcos(sc->angle) * sc->x2A) >> 12);
                D_801518E4[actor].node.pos.vy = sc->x2C;
                break;
            case 0xA8:
                SI[0] = SCRIPT_BYTE();
                SI[1] = SCRIPT_BYTE();
                VIEW(battle_start_move_home, void (*)(short, short, short))(actor, SI[1], SI[0]);
                break;
            case 0xE9:
                sc->dist = battle_script_read16(actor, sc->script);
                sc->frames = SCRIPT_BYTE();
                SI[0] = D_80151200[actor].x28;
                battle_start_move_to_target(actor, (int)sc->script, sc->dist, battle_move_run, sc->frames,
                             (short *)&D_801518E4[D_800F99E8].node.pos);
                break;
            case 0x99:
                D_80166F58 = SCRIPT_BYTE();
                sc->dist = battle_script_read16(actor, sc->script);
                SI[0] = battle_script_read16(actor, sc->script);
                sc->frames = SCRIPT_BYTE();
                if (!D_801031F0) {
                    battle_start_move_to_target(actor, (int)sc->script, sc->dist, battle_move_run, sc->frames,
                                 (short *)&D_801518E4[D_800F99E8].node.pos);
                } else {
                    VIEW(battle_targets_middle, void (*)(short, short *))(D_80151774, (void *)sc->mid);
                    battle_start_move_to_target(actor, (int)sc->script, sc->dist, battle_move_run, sc->frames, sc->mid);
                }
                break;
            case 0xD1: /* d h n: runs at the target over n frames */
                sc->dist = battle_script_read16(actor, sc->script);
                SI[0] = battle_script_read16(actor, sc->script);
                sc->frames = SCRIPT_BYTE();
                if (!D_801031F0) {
                    battle_start_move_to_target(actor, (int)sc->script, sc->dist, battle_move_run, sc->frames,
                                 (short *)&D_801518E4[D_800F99E8].node.pos);
                } else {
                    VIEW(battle_targets_middle, void (*)(short, short *))(D_80151774, (void *)sc->mid);
                    battle_start_move_to_target(actor, (int)sc->script, sc->dist, battle_move_run, sc->frames, sc->mid);
                }
                break;
            case 0xC8: /* dx dz n: slides */
                SI[0] = battle_script_read16(actor, sc->script);
                SI[1] = battle_script_read16(actor, sc->script);
                SI[2] = SCRIPT_BYTE();
                SI[3] = battle_move_task_start(battle_move_slide);
                D_801620AC[SI[3]].t.x8 = actor;
                D_801620AC[SI[3]].t.xA = SI[0];
                D_801620AC[SI[3]].t.xC = SI[1];
                D_801620AC[SI[3]].t.x4 = SI[2];
                break;
            case 0xC3:
                D_801518E4[actor].x26 = 1;
                battle_reset_scale(actor);
                sc->slot = battle_move_task_start(battle_tumble_task);
                D_801620AC[sc->slot].t.x8 = actor;
                D_801620AC[sc->slot].t.xA = 0;
                D_801620AC[sc->slot].t.x6 = 1;
                break;
            case 0xB8:
                D_801518E4[actor].flags25 = (D_801518E4[actor].flags25 & 0x7F) | 4;
                break;
            case 0xB7:
                VIEW(battle_start_hit_motion_place, void (*)(int, int))(actor, 1);
                break;
            case 0xC4:
                if (!D_800EEB24) {
                    VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x185, -1, 0x40);
                    D_800EEB24 = 1;
                }
                SI[1] = battle_script_read16(actor, sc->script);
                SI[2] = SCRIPT_BYTE();
                SI[3] = battle_move_task_start(battle_move_slide);
                D_801620AC[SI[3]].t.x8 = actor;
                D_801620AC[SI[3]].t.xA = 0;
                D_801620AC[SI[3]].t.x4 = SI[2];
                switch (D_800FA6D0) {
                case 3:
                case 5:
                case 6:
                case 7:
                    if (D_801518E4[actor].home_facing)
                        SI[4] = -SI[1];
                    else
                        SI[4] = SI[1];
                    break;
                case 0:
                case 1:
                case 8:
                    SI[4] = SI[1];
                    break;
                case 2:
                    SI[4] = -SI[1];
                    break;
                case 4:
                    if (scene.x174) {
                        D_801518E4[actor].node.rot.vy = 0;
                        SI[4] = SI[1];
                    } else {
                        D_801518E4[actor].node.rot.vy = 0x800;
                        SI[4] = -SI[1];
                    }
                    break;
                }
                D_801620AC[SI[3]].t.xC = SI[4];
                break;
            case 0xBD:
                D_80162090 = 1;
                sc->dist = battle_script_read16(actor, sc->script);
                sc->x2C = battle_script_read16(actor, sc->script);
                battle_place_before_target(actor, D_800F99E8, sc->dist, sc->x2C);
                break;
            case 0xA6:
                D_801518E4[D_800FAFE0].node.pos.vx = D_80163C80[D_800FAFE0].x;
                D_801518E4[D_800FAFE0].node.pos.vy = D_80163C80[D_800FAFE0].y;
                D_801518E4[D_800FAFE0].node.pos.vz = D_80163C80[D_800FAFE0].z;
                break;
            case 0xAB: /* to D_800FAFE0's home, then puts that one d in front of this one */
                SI[0] = battle_script_read16(actor, sc->script);
                sc->dist = 0;
                sc->x2C = battle_script_read16(actor, sc->script);
                D_801518E4[actor].node.pos.vx = D_80163C80[D_800FAFE0].x;
                D_801518E4[actor].node.pos.vy = D_80163C80[D_800FAFE0].y;
                D_801518E4[actor].node.pos.vz = D_80163C80[D_800FAFE0].z;
                D_801518E4[actor].node.rot.vy = D_801518E4[D_800FAFE0].home_facing;
                sc->x2C = 0;
                sc->dist = SI[0];
                sc->angle = 0x800 - D_801518E4[D_801590CC].node.rot.vy;
                sc->x2A = ((sc->dist * D_801518E4[D_800FAFE0].scale) >> 12) +
                          ((D_801518E4[actor].size * D_801518E4[actor].scale) >> 12);
                D_801518E4[D_800FAFE0].node.pos.vx =
                    D_801518E4[actor].node.pos.vx - ((rsin(sc->angle) * sc->x2A) >> 12);
                D_801518E4[D_800FAFE0].node.pos.vz =
                    D_801518E4[actor].node.pos.vz + ((rcos(sc->angle) * sc->x2A) >> 12);
                D_801518E4[D_800FAFE0].node.pos.vy = sc->x2C;
                break;
            case 0xCC: /* n: runs at the middle of the targets, twice as far out */
                sc->dist = 0;
                SI[0] = 0;
                sc->frames = SCRIPT_BYTE();
                VIEW(battle_targets_middle, void (*)(short, short *))(D_80151774, (void *)sc->mid);
                sc->mid[0] = sc->mid[0] * 2;
                sc->mid[2] = sc->mid[2] * 2;
                battle_start_move_to_target(actor, (int)sc->script, sc->dist, battle_move_run, sc->frames, sc->mid);
                break;
            case 0xA3:
                s = SCRIPT_BYTE();
                snd_request.id = 0xA4;
                snd_request.arg[1] = 0;
                snd_request.arg[0] = s;
                snd_submit_request();
                break;
            case 0xCB:
                SI[0] = SCRIPT_BYTE();
                SI[1] = battle_script_read16(actor, sc->script);
                SI[2] = SCRIPT_BYTE();
                SI[6] = SCRIPT_BYTE();
                SI[7] = SCRIPT_BYTE();
                SI[3] = SCRIPT_BYTE();
                SI[4] = SCRIPT_BYTE();
                SI[5] = (unsigned char)SI[2] << 10 | (unsigned char)SI[6] << 5 | (unsigned char)SI[7];
                if (SI[0] == 0xFF)
                    VIEW(battle_trail, void (*)(BattleNode *, int, int, int, int))((int)&D_801518E4[actor].node, SI[1], SI[5], SI[3], SI[4]);
                else
                    VIEW(battle_trail, void (*)(BattleNode *, int, int, int, int))((int)&D_801518E4[actor].bones[SI[0]], SI[1], SI[5], SI[3], SI[4]);
                break;
            case 0xD5:
                sc->dist = battle_script_read16(actor, sc->script);
                SI[1] = battle_script_read16(actor, sc->script);
                SI[0] = battle_script_read16(actor, sc->script);
                SI[2] = SCRIPT_BYTE();
                SI[3] = SCRIPT_BYTE();
                sc->frames = SI[3];
                battle_start_move_to_target(actor, (int)sc->script, sc->dist, battle_move_jump, sc->frames, (short *)&D_801518E4[D_800F99E8].node.pos);
                break;
            case 0xCF:
                sc->dist = battle_script_read16(actor, sc->script);
                SI[1] = battle_script_read16(actor, sc->script);
                SI[0] = battle_script_read16(actor, sc->script);
                SI[2] = SCRIPT_BYTE();
                SI[3] = SCRIPT_BYTE();
                sc->frames = SI[3];
                battle_start_move_to_target(actor, (int)sc->script, sc->dist, battle_leap_step, sc->frames, (short *)&D_801518E4[D_800F99E8].node.pos);
                break;
            case 0xE7:
                SI[2] = SCRIPT_BYTE();
                if (!SI[2])
                    D_801518E4[actor].flags25 |= 4;
                else
                    D_801518E4[actor].flags25 &= ~4;
                break;
            case 0xF5: /* n: the enemy's model becomes n + 3 */
                SI[3] = SCRIPT_BYTE();
                D_800F7DF4.enemy[actor - 4].model = SI[3] + 3;
                VIEW(battle_setup_enemy_model, void (*)(int))(actor);
                D_801518E4[actor].flags3E |= 1;
                break;
            case 0xD0:
                sc->dist = battle_script_read16(actor, sc->script);
                SI[0] = SCRIPT_BYTE();
                switch (SI[0]) {
                case 0 ... 3:
                    sc->frames = 5;
                    break;
                case 4 ... 7:
                    sc->frames = 8;
                    break;
                }
                if (!D_801031F0) {
                    battle_start_move_to_target(actor, (int)sc->script, sc->dist, battle_move_curve, sc->frames,
                                 (short *)&D_801518E4[D_800F99E8].node.pos);
                } else {
                    VIEW(battle_targets_middle, void (*)(short, short *))(D_80151774, (void *)sc->mid);
                    battle_start_move_to_target(actor, (int)sc->script, sc->dist, battle_move_curve, sc->frames, sc->mid);
                }
                break;
            case 0xF3: /* waits out F4's count, the animation held */
                if (!D_801518E4[actor].wait)
                    break;
                D_801518E4[actor].wait--;
                D_801518E4[actor].pc--;
                sc->running = 0;
                return;
            case 0xF4:
                D_801518E4[actor].wait = SCRIPT_BYTE();
                break;
            case 0xC5:
                D_801518E4[actor].wait = D_800F8374;
                break;
            case 0xFA:
                battle_go_home(actor);
                break;
            case 0xC2:
                SI[0] = SCRIPT_BYTE();
                SI[1] = battle_task_start(battle_task_hit);
                D_80162978[SI[1]].t.x8 = D_800FA6D4;
                i = (short)VIEW(battle_find_id, int (*)(int))(D_800FA6D4);
                D_80162978[SI[1]].t.xA = D_800F99EC[i].x0;
                D_80162978[SI[1]].t.xE = D_800F99EC[i].x2;
                D_80162978[SI[1]].t.x6 = D_800F99EC[i].x8;
                D_80162978[SI[1]].t.x19 = D_800F99EC[i].xA;
                D_80162978[SI[1]].t.x4 = SI[0];
                break;
            case 0xF7: /* n: the hit lands on the targets after n frames */
                D_800F8CF0 = 0;
                SI[0] = SCRIPT_BYTE();
                VIEW(battle_hits, void (*)(short, int, int))(D_80151774, SI[0], 1);
                break;
            case 0xA1:
                D_800F8CF0 = 0;
                SI[0] = SCRIPT_BYTE();
                SI[1] = SCRIPT_BYTE();
                battle_hit_list(SI[0], SI[1]);
                break;
            case 0xBE:
                D_800F8CF0 = 1;
                SI[0] = SCRIPT_BYTE();
                if (scene.places[D_801590CC].id == 2 && SI[0] == 8 && (scene.places[D_800FA6D4].x8 & 0x800))
                    break;
                VIEW(battle_hits, void (*)(short, int, int))(D_80151774, SI[0], 1);
                break;
            case 0xF6: {
                int a = actor, hit;
                if (!D_800F8378)
                    hit = (D_80161DE8 >> a) & 1;
                else
                    hit = D_80151200[a].flagsC & 0x10;
                if (hit)
                    VIEW(battle_start_hit_motion_place, void (*)(int, int))(a, 1);
                break;
            }
            case 0xCE: /* the enemies skip to past CD */
                if (actor >= 4)
                    while (SCRIPT_BYTE() != 0xCD)
                        ;
                break;
            case 0xB3:
                if (D_80151200[actor].flags & 0x1000)
                    while (SCRIPT_BYTE() != 0xB2)
                        ;
                break;
            case 0xBF:
                SI[0] = SCRIPT_BYTE();
                SI[1] = SCRIPT_BYTE();
                D_80166F68[SI[0]] = SI[1];
                battle_set_flag_bit0();
                break;
            case 0xC1: /* jumps past the first C9 */
                D_801518E4[actor].pc = 0;
                while (SCRIPT_BYTE() != 0xC9)
                    ;
                break;
            case 0xCA:
                if (D_801518DC) {
                    D_801518E4[actor].pc = 0;
                    while (SCRIPT_BYTE() != 0xC9)
                        ;
                }
                break;
            case 0xED: /* steps 516 forward */
                SI[0] = D_801518E4[actor].node.rot.vy;
                D_801518E4[actor].node.pos.vx -= (rsin(SI[0]) * 516) >> 12;
                D_801518E4[actor].node.pos.vz -= (rcos(SI[0]) * 516) >> 12;
                break;
            case 0xE4:
                SI[0] = D_801518E4[actor].node.rot.vy + 0x800;
                D_801518E4[actor].node.pos.vx -= (rsin(SI[0]) * 516) >> 12;
                D_801518E4[actor].node.pos.vz -= (rcos(SI[0]) * 516) >> 12;
                break;
            case 0xB1:
                SI[0] = D_801518E4[actor].node.rot.vy;
                D_801518E4[actor].node.pos.vx -= (rsin(SI[0]) * 258) >> 12;
                D_801518E4[actor].node.pos.vz -= (rcos(SI[0]) * 258) >> 12;
                break;
            case 0xB0:
                SI[0] = D_801518E4[actor].node.rot.vy + 0x800;
                D_801518E4[actor].node.pos.vx -= (rsin(SI[0]) * 258) >> 12;
                D_801518E4[actor].node.pos.vz -= (rcos(SI[0]) * 258) >> 12;
                break;
            case 0xD7:
                SI[0] = SCRIPT_BYTE();
                SI[1] = SCRIPT_BYTE();
                sc->x2A = battle_task60_start(battle_bone_effect_task);
                D_801621F0[sc->x2A].t.x4 = SI[0];
                D_801621F0[sc->x2A].t.x6 = SI[1];
                D_801621F0[sc->x2A].t.x8 = actor;
                break;
            case 0xD8: /* delay id: a sound */
                SI[0] = SCRIPT_BYTE();
                SI[1] = battle_script_read16(actor, sc->script);
                sc->x2A = battle_task60_start(battle_actor_effect_task);
                D_801621F0[sc->x2A].t.x4 = SI[0];
                D_801621F0[sc->x2A].t.x6 = SI[1];
                break;
            case 0x9E: /* waits for the effect's tasks, the animation held */
                if (actor == D_800FA6D4) {
                    if (!D_80162080) {
                        D_801518E4[actor].x26 = 1;
                        return;
                    }
                    D_801518E4[actor].pc--;
                    return;
                }
                if (D_801518E4[D_800FA6D4].x26 == 1 && !D_80162080) {
                    D_801518E4[actor].x26 = 1;
                    return;
                }
                D_801518E4[actor].pc--;
                return;
            case 0xEE:
            case 0xFF: /* back to the idle script */
                D_80151200[actor].flagsC &= ~4;
                D_801518E4[actor].x26 = 1;
                D_80151200[actor].flagsC &= ~8;
                D_80163784[actor] = scene.places[actor].x1;
                D_801518E4[actor].script = D_80163784[actor];
                sc->script = scripts[D_801518E4[actor].script];
                battle_reset_script(actor);
                break;
            case 0xF1: /* parks */
                D_80151200[actor].flagsC &= ~4;
                D_801518E4[actor].x26 = 1;
                D_80151200[actor].flagsC &= ~8;
                D_801518E4[actor].pc--;
                return;
            case 0xA0: /* b: hangs the target on bone b */
                D_80151200[D_800F99E8].flagsC |= 1;
                SI[0] = SCRIPT_BYTE();
                battle_set_parent(&D_801518E4[actor].bones[SI[0]].m, &D_801518E4[D_800F99E8].node);
                D_801518E4[D_800F99E8].node.pos.vx = D_801518E4[D_800F99E8].node.pos.vy =
                    D_801518E4[D_800F99E8].node.pos.vz = D_801518E4[D_800F99E8].node.rot.vx =
                        D_801518E4[D_800F99E8].node.rot.vy = 0;
                D_801518E4[D_800F99E8].node.rot.vz = 0x800;
                D_801518E4[D_800F99E8].flags25 |= 0x10;
                break;
            case 0xAF:
                D_80151200[D_800F99E8].flagsC |= 1;
                SI[0] = SCRIPT_BYTE();
                battle_set_parent(&D_801518E4[actor].bones[SI[0]].m, &D_801518E4[D_800F99E8].node);
                D_801518E4[D_800F99E8].node.pos.vx = D_801518E4[D_800F99E8].node.pos.vy =
                    D_801518E4[D_800F99E8].node.pos.vz = D_801518E4[D_800F99E8].node.rot.vx =
                        D_801518E4[D_800F99E8].node.rot.vy = D_801518E4[D_800F99E8].node.rot.vz = 0;
                D_801518E4[D_800F99E8].flags25 |= 0x10;
                break;
            case 0xAE: /* the target back on the camera's node, at home */
                D_80151200[D_800F99E8].flagsC &= ~1;
                battle_set_parent(&D_800F8158[0].m, &D_801518E4[D_800F99E8].node);
                D_801518E4[D_800F99E8].node.pos.vx = D_80163C80[D_800F99E8].x;
                D_801518E4[D_800F99E8].node.pos.vy = D_80163C80[D_800F99E8].y;
                D_801518E4[D_800F99E8].node.pos.vz = D_80163C80[D_800F99E8].z;
                D_801518E4[D_800F99E8].node.rot.vx = D_801518E4[D_800F99E8].node.rot.vy =
                    D_801518E4[D_800F99E8].node.rot.vz = 0;
                D_801518E4[D_800F99E8].flags25 &= ~0x10;
                break;
            case 0x9D: /* n: calls the loaded effect's entry n */
                SI[0] = SCRIPT_BYTE();
                switch (SI[0]) {
                case 0: func_801B00B0(D_80151774, D_801590CC); break;
                case 1: func_801B00D0(D_80151774, D_801590CC); break;
                case 2: func_801B00F0(D_80151774, D_801590CC); break;
                case 3: func_801B0110(D_80151774, D_801590CC); break;
                case 4: func_801B0130(D_80151774, D_801590CC); break;
                case 5: func_801B0150(D_80151774, D_801590CC); break;
                case 6: func_801B0170(D_80151774, D_801590CC); break;
                }
                break;
            case 0xDA:
                t = SCRIPT_BYTE();
                D_801518E4[actor].kind = 2;
                D_801518E4[actor].effect = t;
                break;
            case 0x96:
                sc->x2A = SCRIPT_BYTE();
                sc->x2C = SCRIPT_BYTE();
                sc->x2E = D_800EEA80[party_member(actor)->weapon.pad9[0] & 0xF];
                VIEW(battle_weapon_rocks, void (*)(int, short, void *, short, short, short))(D_800FA6D4, actor, (void *)D_800FA6D8[actor].bones, sc->x2E, sc->x2A, sc->x2C);
                break;
            case 0xDC:
                sc->x2A = SCRIPT_BYTE();
                D_801518E4[actor].x1A[sc->x2A] = (battle_script_read16(actor, sc->script) * D_801518E4[actor].scale) >> 12;
                break;
            case 0xDE:
                sc->x2A = SCRIPT_BYTE();
                sc->x2C = SCRIPT_BYTE();
                VIEW(battle_weapon_rocks1, void (*)(int, short, short, short))(D_800FA6D4, actor, sc->x2A, sc->x2C);
                break;
            case 0xDD:
                sc->x2A = SCRIPT_BYTE();
                sc->x2C = SCRIPT_BYTE();
                VIEW(battle_weapon_rocks2, void (*)(int, short, short, short))(D_800FA6D4, actor, sc->x2A, sc->x2C);
                break;
            case 0xAD:
                sc->frames = SCRIPT_BYTE();
                sc->x2E = battle_script_read16(actor, sc->script);
                sc->x2A = SCRIPT_BYTE();
                sc->x2C = SCRIPT_BYTE();
                VIEW(battle_weapon_rocks, void (*)(int, short, void *, short, short, short))(D_800FA6D4, actor, (void *)&D_801518E4[actor].bones[D_801518E4[actor].bone[sc->frames]],
                             sc->x2E, sc->x2A, sc->x2C);
                break;
            case 0xDB:
                sc->x2E = battle_script_read16(actor, sc->script);
                sc->x2A = SCRIPT_BYTE();
                sc->x2C = SCRIPT_BYTE();
                VIEW(battle_weapon_rocks, void (*)(int, short, void *, short, short, short))(D_800FA6D4, actor, (void *)D_800FA6D8[actor].bones, sc->x2E, sc->x2A, sc->x2C);
                break;
            case 0xF0:
                VIEW(battle_start_bone_sprites, void (*)(short))(actor);
                break;
            case 0xB5:
                sc->mid[0] = battle_script_read16(actor, sc->script);
                sc->mid[1] = battle_script_read16(actor, sc->script);
                sc->mid[2] = battle_script_read16(actor, sc->script);
                sc->x2A = SCRIPT_BYTE();
                sc->x2C = battle_script_read16(actor, sc->script);
                sc->x2E = battle_script_read16(actor, sc->script);
                VIEW(battle_start_delayed_sprite, void (*)(short, short *, short, short, short))(actor, (void *)sc->mid, sc->x2A, sc->x2C, sc->x2E);
                break;
            case 0xA4:
                t = battle_task60_start(battle_proc_sound);
                D_801621F0[t].t.x2 = 2;
                D_801621F0[t].t.x4 = 0x1F0;
                break;
            case 0xA5:
                t = battle_task60_start(battle_proc_sound);
                D_801621F0[t].t.x2 = 3;
                D_801621F0[t].t.x4 = 0x1E9;
                break;
            case 0xE6:
                t = battle_task60_start(battle_proc_sound);
                D_801621F0[t].t.x2 = 0;
                D_801621F0[t].t.x4 = 0xD;
                break;
            case 0xE0:
                t = battle_task60_start(battle_proc_sound);
                D_801621F0[t].t.x2 = 1;
                D_801621F0[t].t.x4 = 0x24;
                break;
            case 0x90: /* n: a word for enemies 6-9 */
                sc->x35 = SCRIPT_BYTE();
                switch (actor) {
                case 6:
                    SI[0] = 0;
                    SI[1] = sc->x35;
                    break;
                case 7:
                    SI[0] = 0;
                    SI[1] = sc->x35 + 8;
                    break;
                case 8:
                    SI[0] = 1;
                    SI[1] = sc->x35;
                    break;
                case 9:
                    SI[0] = 1;
                    SI[1] = sc->x35 + 8;
                    break;
                }
                D_800F8E74[SI[0]][SI[1]] = battle_script_read16(actor, sc->script);
                break;
            case 0x9B:
                D_80162090 = 1;
                break;
            case 0x9F:
                D_80162090 = 0;
                break;
            case 0xC6:
                D_800F8374 = SCRIPT_BYTE();
                break;
            case 0xE2:
                D_801518E4[actor].flags3E |= 2;
                break;
            case 0xE1:
                D_801518E4[actor].flags3E |= 4;
                break;
            case 0xE8:
                battle_load_effect(actor);
                break;
            case 0xAC: /* n: reads effect file n to 0x801B0000 (10: by the weapon) */
                D_801518E4[actor].flags3E |= 0x20;
                D_80151200[actor].flags = scene.places[actor].x8;
                D_801518E4[actor].node.rot.vy = D_801518E4[actor].home_facing;
                sc->x2A = SCRIPT_BYTE();
                if (sc->x2A == 10) {
                    sc->x2C = party_member(actor)->weapon.pad9[0] & 0xF0;
                    switch (sc->x2C) {
                    case 0x10:
                        sc->x2E = 5;
                        break;
                    case 0x20:
                        sc->x2E = 6;
                        break;
                    case 0:
                    default:
                        sc->x2E = 4;
                        break;
                    }
                    cd_read_lzs(DISC_FILE(D_800EEA48[sc->x2E]), (void *)0x801B0000, 0);
                } else {
                    cd_read_lzs(DISC_FILE(D_800EEA48[sc->x2A]), (void *)0x801B0000, 0);
                }
                break;
            case 0xA2: { /* n: swaps the party member's model for the one loaded, starting script n */
                ModelSettings *set;
                sc->x2E = SCRIPT_BYTE();
                ((BattleModelSet * *)D_800F8384)[actor] = (BattleModelSet *)(D_80103200 + actor * 0xF000);
                battle_load_member_tim(actor);
                battle_copy_member_model(actor);
                ((BattleModelSet * *)D_800F8384)[actor]->settings =
                    (ModelSettings *)((unsigned char *)((BattleModelSet * *)D_800F8384)[actor]->settings + (int)((BattleModelSet * *)D_800F8384)[actor]);
                /* the section's script pointers become addresses */
                set = ((BattleModelSet * *)D_800F8384)[actor]->settings;
                for (i = 0; i < 74; i++)
                    set->scripts[i] += (int)((BattleModelSet * *)D_800F8384)[actor]->settings;
                battle_setup_member_model(actor);
                D_80163784[actor] = scene.places[actor].x1 = D_801518E4[actor].script = sc->x2E;
                D_801518E4[actor].flags3E |= 5;
                D_801518E4[actor].flags25 &= ~2;
                VIEW(battle_play_effect_at_actor, void (*)(int, int, int))(0x2D9, actor, 0);
                return;
            }
            case 0xD6:
                sc->x2A = SCRIPT_BYTE();
                sc->x2C = battle_task60_start(battle_task_wait_effect);
                D_801621F0[sc->x2C].t.x6 = actor;
                D_801621F0[sc->x2C].t.x4 = sc->x2A;
                break;
            case 0xEC: /* into the loaded effect, unless D_801518DC holds it */
                if (!D_801518DC) {
                    battle_start_effect(actor);
                    break;
                }
                D_801518E4[actor].pc--;
                sc->running = 0;
                break;
            case 0x97:
                SI[0] = SCRIPT_BYTE();
                SI[1] = SCRIPT_BYTE();
                VIEW(battle_start_hit_motion, void (*)(short, unsigned char, unsigned char))(actor, SI[0], SI[1]);
                break;
            case 0x98:
                SI[0] = SCRIPT_BYTE();
                sc->slot = battle_task_start(battle_name_window_task);
                D_80162978[sc->slot].t.x4 = battle_get_x();
                D_80162978[sc->slot].t.x6 = SI[0];
                break;
            case 0xEA:
                sc->slot = battle_task_start(battle_name_window_task);
                D_80162978[sc->slot].t.x4 = battle_get_x();
                D_80162978[sc->slot].t.x6 = 0;
                break;
            case 0xEB:
                if (!D_801518DC) {
                    battle_start_item_effect(actor);
                    break;
                }
                D_801518E4[actor].pc--;
                sc->running = 0;
                break;
            case 0xAA:
                D_801590DC = 0;
                break;
            case 0xA7: /* another animation, as far in as the last had gone */
                D_801518E4[actor].anim = SCRIPT_BYTE();
                D_801518E4[actor].anim_pos = 0;
                D_800FA6D8[actor].anim_pos = 0;
                if (D_80151200[actor].frames)
                    for (i = 0; i < D_80151200[actor].frames; i++)
                        VIEW(battle_animate_actor, void (*)(int, void *, void *))(actor, (int *)a2, (int)a3);
                sc->running = 0;
                break;
            case 0xB6:
                battle_task60_start(battle_proc_end_flag);
                D_801518E4[actor].anim = SCRIPT_BYTE();
                D_801518E4[actor].anim_pos = 0;
                D_800FA6D8[actor].anim_pos = 0;
                if (D_80151200[actor].frames)
                    for (i = 0; i < D_80151200[actor].frames; i++)
                        VIEW(battle_animate_actor, void (*)(int, void *, void *))(actor, (int *)a2, (int)a3);
                sc->running = 0;
                break;
            case 0xB2:
            case 0xC9:
            case 0xF2:
                break;
            default: /* below 0x8E and BB C0 CD D2 D3 D9 EF: plays that animation */
                D_801518E4[actor].anim = sc->op;
                D_801518E4[actor].anim_pos = 0;
                D_80151200[actor].frames = 0;
                D_800FA6D8[actor].anim_pos = 0;
                sc->running = 0;
                break;
            }
        }
    }
    /* the animation steps a frame, at the idle script's own pace */
    k = actor;
    if (D_80151200[k].flagsC & 2)
        return;
    D_80151200[k].frames++;
    if (D_801518E4[k].script != D_80163784[k]) {
        VIEW(battle_animate_actor, void (*)(int, void *, void *))(k, (int *)a2, (int)a3);
        return;
    }
    switch (D_80151200[k].step_mode) {
    case 0:
    default:
        VIEW(battle_animate_actor, void (*)(int, void *, void *))(k, (int *)a2, (int)a3);
        return;
    case 1:
        VIEW(battle_animate_actor, void (*)(int, void *, void *))(k, (int *)a2, (int)a3);
        VIEW(battle_animate_actor, void (*)(int, void *, void *))(k, (int *)a2, (int)a3);
        return;
    case 2:
        if (D_801516F4 & 1)
            VIEW(battle_animate_actor, void (*)(int, void *, void *))(k, (int *)a2, (int)a3);
        return;
    case 3:
        D_801518E4[k].anim_pos = 0;
        D_800FA6D8[k].anim_pos = 0;
        VIEW(battle_animate_actor, void (*)(int, void *, void *))(k, (int *)a2, (int)a3);
        return;
    }
}

void battle_animate_actor(short n, int *anims, int base)
{
    D_801518E4[n].anim_end = battle_step_animation(n, D_801518E4[n].bone_count, base + anims[D_801518E4[n].anim]);
    if (n < 4) {
        if (D_801518E4[n].weapon & 0x80)
            battle_step_weapon_animation(n, D_800FA6D8[n].x3C, base + anims[D_801518E4[n].anim + 52]);
    } else if (D_801518E4[n].weapon & 0x80)
        battle_step_weapon_animation(n, D_800FA6D8[n].x3C, base + anims[D_801518E4[n].anim + 16]);
}

short battle_script_read16(short n, unsigned char *code)
{
    int lo = code[D_801518E4[n].pc++];
    int hi = code[D_801518E4[n].pc++];

    return (hi << 8) + lo;
}

void battle_place_before_target(unsigned char a, unsigned char b, short d, short y)
{
    *(int *)0x1F800000 = 0x800 - D_801518E4[b].home_facing;
    *(int *)0x1F800004 = (d * D_801518E4[a].scale >> 12) + (D_801518E4[b].size * D_801518E4[b].scale >> 12);
    D_801518E4[a].node.pos.vx = D_801518E4[b].node.pos.vx - (rsin(*(int *)0x1F800000) * *(int *)0x1F800004 >> 12);
    D_801518E4[a].node.pos.vz = D_801518E4[b].node.pos.vz + (rcos(*(int *)0x1F800000) * *(int *)0x1F800004 >> 12);
    D_801518E4[a].node.pos.vy = y;
    D_801518E4[a].node.rot.vy = *(int *)0x1F800000;
}

void battle_go_home(unsigned char n)
{
    D_801518E4[n].node.pos.vx = D_80163C80[n].x;
    D_801518E4[n].node.pos.vy = D_80163C80[n].y;
    D_801518E4[n].node.pos.vz = D_80163C80[n].z;
}

void battle_proc_end_flag(void)
{
    D_801590DC = 1;
    D_801621F0[D_801590D4].t.state = -1;
}

void battle_start_move_to_target(short actor, int unused, short d, void (*fn)(void), short frames, short *place)
{
    short angle, dist;
    short x, z;
    int i, facing;
    short size, scale;
    unsigned char count;
    int curve, x14;

    if (!D_801031F0) {
        angle = 0x800 - D_80151200[D_800F99E8].toward;
        dist = (d * D_801518E4[actor].scale >> 12) +
               (D_801518E4[D_800F99E8].size * D_801518E4[D_800F99E8].scale >> 12);
    } else {
        facing = 0;
        count = 0;
        scale = 0;
        size = 0;
        for (i = 0; i < 10; i++) {
            if (D_80151774 >> i & 1) {
                count++;
                facing += D_801518E4[i].home_facing;
                size += D_801518E4[i].size;
                scale += D_801518E4[i].scale;
            }
        }
        facing /= count;
        size /= count;
        scale /= count;
        angle = 0x800 - facing;
        dist = (d * D_801518E4[actor].scale >> 12) + (size * scale >> 12);
    }
    x = place[0] - (rsin(angle) * dist >> 12);
    z = place[2] + (rcos(angle) * dist >> 12);
    count = battle_move_task_start(fn);
    D_801620AC[count].t.xA = D_800F99E8;
    D_801620AC[count].t.x8 = actor;
    if (D_800F99E8 == actor) {
        D_801620AC[count].t.xC = 0;
        D_801620AC[count].t.xE = 0;
    } else {
        D_801620AC[count].t.xC = (x - D_801518E4[actor].node.pos.vx) / frames;
        D_801620AC[count].t.xE = (z - D_801518E4[actor].node.pos.vz) / frames;
    }
    curve = *(int *)0x1F800000;
    x14 = *(int *)0x1F800004;
    D_801620AC[count].t.x19 = *(unsigned char *)0x1F800008;
    D_801620AC[count].t.x1A = *(unsigned char *)0x1F80000C;
    D_801620AC[count].t.x4 = frames;
    D_801620AC[count].t.x10 = curve;
    D_801620AC[count].t.x14 = x14;
    D_801620AC[count].t.x18 = D_80166F58;
}

void battle_reset_script(short n)
{
    D_801518E4[n].anim_end = 1;
    D_801518E4[n].pc = 0;
    D_801518E4[n].wait = 0;
}

void battle_set_flag_bit0(void)
{
    if (D_80166F68[0])
        D_800F9DA4 |= 1;
    else
        D_800F9DA4 &= ~1;
}

void battle_proc_sound(void)
{
    VIEW(battle_play_effect_at_actor, void (*)(int, short, unsigned char))((unsigned short)D_801621F0[D_801590D4].t.x4, D_801590CC, 0);
    battle_floor_effect(D_801590CC, D_801621F0[D_801590D4].t.x2);
    D_801621F0[D_801590D4].t.state = -1;
}

void battle_proc_hurt(void)
{
    if (D_801516FC[D_801590CC].x0 < D_801516FC[D_801621F0[D_801590D4].t.x8].x0)
        D_801621F0[D_801590D4].t.x14 |= 0x100;
    battle_effect_at_bone(D_801621F0[D_801590D4].t.x8, D_801621F0[D_801590D4].t.x14);
    D_801621F0[D_801590D4].t.state = -1;
}

void battle_hit_effect(int a, short actor)
{
    VIEW(battle_play_effect_at_actor, void (*)(int, short, unsigned char))(0x14, actor, 0);
    battle_hits(a, 1, 1);
    battle_effect_at_bone(D_800FA6D4, 0x2C);
}

void battle_proc_flash(void)
{
    if (!D_801621F0[D_801590D4].t.x4) {
        D_80163C74 = VIEW(battle_flash_view, int (*)(int, int, int))(0xFA, 0xFA, 0xFA);
        D_801621F0[D_801590D4].t.state = -1;
    } else
        D_801621F0[D_801590D4].t.x4--;
}

void battle_reset_scale(short n)
{
    D_80151200[n].scale[0] = D_80151200[n].scale[1] = D_80151200[n].scale[2] = 0x1000;
    D_80151200[n].flagsC |= 0x20;
}

#ifdef NON_MATCHING
/* Prologue scheduling only: `move s0,a1` and `sw s2` order. */
void battle_start_hit_motion(short actor, unsigned char kind, int x)
{
    void (*fn)(void);
    int t;

    battle_reset_scale(actor);
    switch (kind) {
    case 0:
        fn = battle_turn_task;
        break;
    case 8:
        fn = battle_flatten2_task;
        break;
    case 1:
    case 10:
        t = battle_move_task_start(battle_tumble_task);
        D_801620AC[t].t.x6 = (unsigned char)x;
        D_801620AC[t].t.x8 = actor;
        D_801620AC[t].t.xA = 0xF8;
        return;
    case 2:
        fn = battle_stretch_task;
        break;
    case 3:
        fn = battle_spin_task;
        break;
    case 17:
    case 18:
        fn = battle_rock_task_start;
        break;
    case 7:
        fn = battle_flatten_task;
        break;
    default:
        return;
    }
    t = battle_task_start(fn);
    D_80162978[t].t.x8 = actor;
    D_80162978[t].t.x6 = (unsigned char)x;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_start_hit_motion);
#endif

#ifdef NON_MATCHING
/* Prologue scheduling only, as sub_800CE0C8. */
void battle_start_hit_motion_place(short actor, int x)
{
    void (*fn)(void);
    int t;

    battle_reset_scale(actor);
    switch (scene.places[actor].x4) {
    case 0:
        fn = battle_turn_task;
        break;
    case 8:
        fn = battle_flatten2_task;
        break;
    case 1:
    case 10:
        t = battle_move_task_start(battle_tumble_task);
        D_801620AC[t].t.x6 = (unsigned char)x;
        D_801620AC[t].t.x8 = actor;
        D_801620AC[t].t.xA = 0xF8;
        return;
    case 2:
        fn = battle_stretch_task;
        break;
    case 3:
        fn = battle_spin_task;
        break;
    case 17:
    case 18:
        fn = battle_rock_task_start;
        break;
    case 7:
        fn = battle_flatten_task;
        break;
    default:
        return;
    }
    t = battle_task_start(fn);
    D_80162978[t].t.x8 = actor;
    D_80162978[t].t.x6 = (unsigned char)x;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_start_hit_motion_place);
#endif

void battle_proc_xform_script(void)
{
    unsigned char *code;
    unsigned char more;
    int lo, hi;

    if (D_80151200[D_801621F0[D_801590D4].t.x6].x34 != D_801621F0[D_801590D4].t.x2) {
        D_801621F0[D_801590D4].t.state = -1;
        return;
    }
    if (D_801621F0[D_801590D4].t.x4) {
        D_801621F0[D_801590D4].t.x4--;
        return;
    }
    more = 1;
    do {
        code = (unsigned char *)D_801621F0[D_801590D4].t.x10;
        switch (code[D_801621F0[D_801590D4].t.x18++]) {
        case 0xFD:
            more = 0;
            lo = code[D_801621F0[D_801590D4].t.x18++];
            hi = code[D_801621F0[D_801590D4].t.x18++] << 8;
            D_801621F0[D_801590D4].t.x4 = code[D_801621F0[D_801590D4].t.x18++];
            D_80151200[D_801621F0[D_801590D4].t.x6].x2E = lo | hi;
            break;
        case 0xFE:
            D_801621F0[D_801590D4].t.x18 = 0;
            break;
        case 0xFF:
            D_801621F0[D_801590D4].t.state = -1;
            more = 0;
            break;
        default:
            more = 0;
            break;
        }
    } while (more);
}

void battle_proc_delayed_call(void)
{
    switch (D_801621F0[D_801590D4].t.x2) {
    case 0:
        D_801621F0[D_801590D4].t.x4 = 3;
        D_801621F0[D_801590D4].t.x2++;
    case 1:
        if (!D_801621F0[D_801590D4].t.x4) {
            D_801621F0[D_801590D4].t.state = -1;
            VIEW(battle_ring_restore, void (*)(int, int))(D_801621F0[D_801590D4].t.xA, D_801621F0[D_801590D4].t.x8);
        }
        D_801621F0[D_801590D4].t.x4--;
    }
}

void battle_task_hurt_sound(void)
{
    int actor;

    if (D_800FA69C >> (actor = D_80162978[D_8015169C].t.x8) & 1)
        battle_actor_model1(actor);
    else if (D_80163608 >> actor & 1)
        battle_actor_model0(actor);
}

void battle_task_hit(void)
{
    int p;

    if (!D_80162978[D_8015169C].t.x4) {
        if (D_80162978[D_8015169C].t.x6 != -1) {
            battle_task_hurt_sound();
            p = battle_task60_start(battle_popup_task);
            D_801621F0[p].t.x14 = D_80162978[D_8015169C].t.xE;
            D_801621F0[p].t.xE = D_80162978[D_8015169C].t.xA;
            D_801621F0[p].t.x10 = D_80162978[D_8015169C].t.x8;
            p = battle_task60_start(battle_proc_delayed_call);
            D_801621F0[p].t.xA = D_80162978[D_8015169C].t.x19;
            D_801621F0[p].t.x8 = D_80162978[D_8015169C].t.x6;
        }
        D_80162978[D_8015169C].t.state = -1;
    } else
        D_80162978[D_8015169C].t.x4--;
}

void battle_task_hit2(void)
{
    int p;

    if (!D_80162978[D_8015169C].t.x4) {
        if (D_80162978[D_8015169C].t.xE & 2)
            D_80163C74 = VIEW(battle_flash_view, int (*)(int, int, int))(0xFA, 0xFA, 0xFA);
        if (D_80162978[D_8015169C].t.x6 != -1 && D_80162978[D_8015169C].t.x18 != 1) {
            battle_task_hurt_sound();
            p = battle_task60_start(battle_popup_task);
            D_801621F0[p].t.x14 = D_80162978[D_8015169C].t.xE;
            D_801621F0[p].t.xE = D_80162978[D_8015169C].t.xA;
            D_801621F0[p].t.x10 = D_80162978[D_8015169C].t.x8;
            p = battle_task60_start(battle_proc_delayed_call);
            D_801621F0[p].t.xA = D_80162978[D_8015169C].t.x19;
            D_801621F0[p].t.x8 = D_80162978[D_8015169C].t.x6;
        }
        battle_task_hit_end();
    } else
        D_80162978[D_8015169C].t.x4--;
}

void battle_task_hit_end(void)
{
    int actor, hitter, p, hit;

    if (D_80162978[D_8015169C].t.x10 != -1) {
        if (D_80162978[D_8015169C].t.xA == -1 && D_80162978[D_8015169C].t.xC >= 4)
            VIEW(battle_play_effect_at_actor, void (*)(int, short, unsigned char))(5, D_80162978[D_8015169C].t.x8, 0);
        else
            VIEW(battle_play_effect_at_actor, void (*)(int, short, unsigned char))((unsigned short)D_80162978[D_8015169C].t.x10, D_80162978[D_8015169C].t.x8, 0);
    }
    if ((unsigned char)D_80162978[D_8015169C].t.x14 != 0xFF) {
        p = battle_task60_start(battle_proc_hurt);
        D_801621F0[p].t.x8 = D_80162978[D_8015169C].t.x8;
        *(int *)0x1F800000 = p;
        D_801621F0[p].t.x14 = D_80162978[D_8015169C].t.x14;
    }
    hitter = D_80162978[D_8015169C].t.xC;
    actor = D_80162978[D_8015169C].t.x8;
    if (hitter != actor) {
        if (D_801518E4[actor].idle_script == 0x33) {
            if (actor >= 4) {
                if (!D_800F8378)
                    hit = D_80161DE8 >> actor & 1;
                else
                    hit = D_80151200[actor].flagsC & 0x10;
                if (hit)
                    battle_start_hit_motion_place(actor, 1);
            } else
                D_801518E4[actor].x26 = 1;
        } else {
            D_801518E4[actor].x26 = 0;
            if (scene.setup.area == 0x4E &&
                ((D_80163B38 == 0xF && D_801518E4[D_801590CC].effect == 6 && D_801518E4[D_801590CC].kind == 0x14) ||
                 D_800FA6D4 == 4)) {
                D_801518E4[D_80162978[D_8015169C].t.x8].script = 1;
                scene.places[4].x1 = 5;
            } else
                D_801518E4[D_80162978[D_8015169C].t.x8].script =
                    D_801518E4[D_80162978[D_8015169C].t.x8].idle_script;
            D_80151200[D_80162978[D_8015169C].t.x8].flagsC |= 8;
            D_801518E4[D_80162978[D_8015169C].t.x8].flags3E |= 1;
            D_800FA9C0 = D_80162978[D_8015169C].t.x8;
            if (D_801518E4[D_801590CC].effect != 0x15 || D_801518E4[D_801590CC].kind != 0xD) {
                if (!(D_801518E4[D_800FA6D4].weapon & 0x40) && !D_801031F0 &&
                    !(D_80151200[D_800FA6D4].flags & 0x4000) && !(D_80151200[D_800FA6D4].flags & 0x400) &&
                    !D_80162090)
                    D_801518E4[D_800FA6D4].node.rot.vy = D_80151200[D_800FA6D4].toward;
            }
        }
    } else if (D_80161DE8 >> hitter & 1) {
        if (hitter >= 4) {
            D_801518E4[hitter].script = D_801518E4[hitter].idle_script;
            D_801518E4[D_80162978[D_8015169C].t.x8].flags3E |= 1;
            D_80151200[D_80162978[D_8015169C].t.x8].flagsC |= 8;
            D_800FA9C0 = D_80162978[D_8015169C].t.x8;
        }
    } else if (D_80163798[D_801590E0].kind == 3)
        D_801518E4[hitter].x26 = 1;
    D_80162978[D_8015169C].t.state = -1;
}

void battle_move_rise(void)
{
    int actor;

    if (!D_801620AC[D_801590D0].t.x4) {
        D_801620AC[D_801590D0].t.state = -1;
        return;
    }
    actor = D_801620AC[D_801590D0].t.x8;
    D_801518E4[actor].node.pos.vy += D_801620AC[D_801590D0].t.xA;
    *(int *)0x1F80000C = actor;
    D_801620AC[D_801590D0].t.x4--;
}

void battle_move_turn(void)
{
    int actor = D_801620AC[D_801590D0].t.x8;

    *(int *)0x1F80000C = actor;
    if (!D_801620AC[D_801590D0].t.x4) {
        D_801620AC[D_801590D0].t.state = -1;
        return;
    }
    D_801518E4[actor].node.rot.vy += D_801620AC[D_801590D0].t.xE;
    D_801620AC[D_801590D0].t.x4--;
}

void battle_move_slide(void)
{
    int actor;

    if (!D_801620AC[D_801590D0].t.x4) {
        D_801620AC[D_801590D0].t.state = -1;
        return;
    }
    actor = D_801620AC[D_801590D0].t.x8;
    D_801518E4[actor].node.pos.vx += D_801620AC[D_801590D0].t.xA;
    D_801518E4[actor].node.pos.vz += D_801620AC[D_801590D0].t.xC;
    *(int *)0x1F80000C = actor;
    D_801620AC[D_801590D0].t.x4--;
}

#ifdef NON_MATCHING
/* Branch layout of the actor >= 4 && !D_801031F0 test (and that form puts the actor in a different register). */
void battle_move_run(void)
{
    short actor = D_801620AC[D_801590D0].t.x8;
    int target = D_801620AC[D_801590D0].t.xA;

    *(int *)0x1F80000C = actor;
    *(int *)0x1F800008 = target;
    if (!D_801620AC[D_801590D0].t.x2) {
        D_801620AC[D_801590D0].t.x2 = 1;
        if (actor < 4 || D_801031F0)
            D_801620AC[D_801590D0].t.x6 = 0;
        else
            D_801620AC[D_801590D0].t.x6 = ((D_801518E4[target].node.pos.vy * D_801518E4[target].scale >> 12) -
                                         (D_801518E4[actor].node.pos.vy * D_801518E4[actor].scale >> 12)) /
                                        D_801620AC[D_801590D0].t.x4;
    }
    if (!D_801620AC[D_801590D0].t.x18) {
        D_80166F58 = 0;
        if (!D_801620AC[D_801590D0].t.x4) {
            D_801620AC[D_801590D0].t.state = -1;
            return;
        }
        target = *(int *)0x1F80000C;
        D_801518E4[target].node.pos.vx += D_801620AC[D_801590D0].t.xC;
        D_801518E4[target].node.pos.vz += D_801620AC[D_801590D0].t.xE;
        D_801518E4[target].node.pos.vy += D_801620AC[D_801590D0].t.x6;
        D_801620AC[D_801590D0].t.x4--;
    } else
        D_801620AC[D_801590D0].t.x18--;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_move_run);
#endif

void battle_start_move_home(short actor, short frames, unsigned char delay)
{
    unsigned char t = battle_move_task_start(battle_move_walk);

    D_801620AC[t].t.x8 = actor;
    D_801620AC[t].t.x4 = frames;
    D_801620AC[t].t.xA = D_800F99E8;
    D_801620AC[t].t.x18 = delay;
    if (D_800F99E8 == actor) {
        D_801620AC[t].t.xC = 0;
        D_801620AC[t].t.xE = 0;
        D_801620AC[t].t.x6 = 0;
    } else {
        D_801620AC[t].t.xC = (D_80163C80[actor].x - D_801518E4[actor].node.pos.vx) / frames;
        D_801620AC[t].t.xE = (D_80163C80[actor].z - D_801518E4[actor].node.pos.vz) / frames;
        D_801620AC[t].t.x6 = (D_80163C80[actor].y - D_801518E4[actor].node.pos.vy) / frames;
    }
}

void battle_move_walk(void)
{
    int actor = D_801620AC[D_801590D0].t.x8;

    *(int *)0x1F80000C = actor;
    *(int *)0x1F800008 = D_801620AC[D_801590D0].t.xA;
    if (!D_801620AC[D_801590D0].t.x18) {
        if (!D_801620AC[D_801590D0].t.x4) {
            D_801620AC[D_801590D0].t.state = -1;
            return;
        }
        D_801518E4[actor].node.pos.vx += D_801620AC[D_801590D0].t.xC;
        D_801518E4[actor].node.pos.vz += D_801620AC[D_801590D0].t.xE;
        D_801518E4[actor].node.pos.vy += D_801620AC[D_801590D0].t.x6;
        D_801620AC[D_801590D0].t.x4--;
    } else
        D_801620AC[D_801590D0].t.x18--;
}

void battle_move_curve(void)
{
    int actor, target, curve;

    if (!D_801620AC[D_801590D0].t.x4) {
        D_801620AC[D_801590D0].t.state = -1;
        return;
    }
    actor = D_801620AC[D_801590D0].t.x8;
    target = D_801620AC[D_801590D0].t.xA;
    curve = D_801620AC[D_801590D0].t.x10;
    D_801518E4[actor].node.pos.vx += D_801620AC[D_801590D0].t.xC;
    D_801518E4[actor].node.pos.vz += D_801620AC[D_801590D0].t.xE;
    *(int *)0x1F80000C = actor;
    *(int *)0x1F800008 = target;
    *(int *)0x1F800010 = curve;
    D_801518E4[actor].node.pos.vy += D_800EEB28[curve][D_801620AC[D_801590D0].t.x18++];
    D_801620AC[D_801590D0].t.x4--;
}

void battle_move_jump(void)
{
    int actor = D_801620AC[D_801590D0].t.x8;
    int target = D_801620AC[D_801590D0].t.xA;

    *(int *)0x1F80000C = actor;
    *(int *)0x1F800008 = target;
    switch (D_801620AC[D_801590D0].t.x2) {
    case 0:
        D_801620AC[D_801590D0].t.x2 = 1;
        D_801620AC[D_801590D0].t.x4 = D_801620AC[D_801590D0].t.x19;
        break;
    case 1:
        if (!D_801620AC[D_801590D0].t.x4) {
            D_801620AC[D_801590D0].t.x2 = 2;
            D_801620AC[D_801590D0].t.x4 = D_801620AC[D_801590D0].t.x1A;
            D_801620AC[D_801590D0].t.x6 =
                ((D_801518E4[actor].node.pos.vy - D_801620AC[D_801590D0].t.x10) * D_801518E4[target].scale >> 12) /
                D_801620AC[D_801590D0].t.x1A;
            break;
        }
        D_801518E4[actor].node.pos.vy += D_801620AC[D_801590D0].t.x14;
        D_801620AC[D_801590D0].t.x4--;
        break;
    case 2:
        if (!D_801620AC[D_801590D0].t.x4) {
            D_801620AC[D_801590D0].t.state = -1;
            break;
        }
        D_801518E4[actor].node.pos.vx += D_801620AC[D_801590D0].t.xC;
        D_801518E4[actor].node.pos.vz += D_801620AC[D_801590D0].t.xE;
        D_801518E4[actor].node.pos.vy -= D_801620AC[D_801590D0].t.x6;
        D_801620AC[D_801590D0].t.x4--;
        break;
    }
}

void battle_leap_step(void)
{
    int i = D_801590D0;
    int actor;
    short step;

    actor = D_801620AC[i].t.x8;
    ((int *)0x1F800000)[2] = D_801620AC[i].t.xA;
    ((int *)0x1F800000)[3] = actor;
    switch (D_801620AC[i].t.x2) {
    case 0:
        D_801620AC[i].t.x4 = D_801620AC[i].t.x1A;
        step = (D_801620AC[i].t.x14 - D_801518E4[actor].node.pos.vy) / D_801620AC[i].t.x1A;
        D_801620AC[i].t.x2 = 1;
        D_801620AC[i].t.x6 = step;
        break;
    case 1:
        if (!D_801620AC[i].t.x4) {
            D_801620AC[i].t.x4 = D_801620AC[i].t.x19;
            step = ((D_801620AC[i].t.x14 - D_801620AC[i].t.x10) * D_801518E4[D_801620AC[i].t.xA].scale >> 12) /
                   D_801620AC[i].t.x19;
            D_801620AC[i].t.x2 = 2;
            D_801620AC[i].t.x6 = step;
            break;
        }
        D_801518E4[actor].node.pos.vx += D_801620AC[i].t.xC;
        D_801518E4[actor].node.pos.vz += D_801620AC[i].t.xE;
        D_801518E4[actor].node.pos.vy += D_801620AC[i].t.x6;
        D_801620AC[i].t.x4--;
        break;
    case 2:
        if (!D_801620AC[i].t.x4) {
            D_801620AC[i].t.state = -1;
            break;
        }
        D_801518E4[actor].node.pos.vy -= D_801620AC[i].t.x6;
        D_801620AC[i].t.x4--;
        break;
    }
}

void battle_bone_effect_task(void)
{
    if (!D_801621F0[D_801590D4].s.x4) {
        battle_effect_at_bone(D_801621F0[D_801590D4].s.x8, D_801621F0[D_801590D4].s.x6);
        D_801621F0[D_801590D4].s.state = -1;
    } else
        D_801621F0[D_801590D4].s.x4--;
}

void battle_actor_effect_task(void)
{
    if (!D_801621F0[D_801590D4].s.x4) {
        VIEW(battle_play_effect_at_actor, void (*)(unsigned short, unsigned char, int))(D_801621F0[D_801590D4].s.x6, D_801590CC, 0);
        D_801621F0[D_801590D4].s.state = -1;
    } else
        D_801621F0[D_801590D4].s.x4--;
}

void battle_task_wait_effect(void)
{
    if (!D_801621F0[D_801590D4].s.x4) {
        if (!D_801518DC) {
            battle_start_effect(D_801621F0[D_801590D4].s.x6);
            D_801621F0[D_801590D4].s.state = -1;
        }
    } else
        D_801621F0[D_801590D4].s.x4--;
}

void battle_name_window_task(void)
{
    if (!D_80162978[D_8015169C].s.x6) {
        if (!D_80162978[D_8015169C].s.x4)
            D_80162978[D_8015169C].s.state = -1;
        else {
            VIEW(battle_show_name_window, void (*)(int, int))(D_801518E4[D_801590CC].kind, D_80151200[D_801590CC].x3E);
            D_80162978[D_8015169C].s.x4--;
        }
    } else
        D_80162978[D_8015169C].s.x6--;
}

void battle_read_module(unsigned int lba, unsigned int size)
{
    cd_read(lba, size, (void *)0x801B0000, 0);
    battle_cd_step();
}

#ifdef NON_MATCHING
/* `addu` operand order of p + i*4 (p first in the game) in both loops. */
void battle_anims_from_file(unsigned char actor, int *file)
{
    int i;

    if (!file)
        return;
    for (i = 0; i < 8; i++)
        ((BattleAnims * *)D_800F8384)[actor]->anims[i] = (int)file + file[i + 1] - (int)((BattleAnims * *)D_800F8384)[actor];
    for (i = 0; i < 8; i++)
        ((BattleAnims * *)D_800F8384)[actor]->weapon_anims[i] = (int)file + file[i + 9] - (int)((BattleAnims * *)D_800F8384)[actor];
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_anims_from_file);
#endif

#ifdef NON_MATCHING
/* Same addu operand order. */
void battle_anims_save(unsigned char actor)
{
    int i;

    for (i = 0; i < 8; i++) {
        D_800F9984[actor][i] = ((BattleAnims * *)D_800F8384)[actor]->anims[i];
        D_801679BC[actor][i] = ((BattleAnims * *)D_800F8384)[actor]->weapon_anims[i];
    }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_anims_save);
#endif

#ifdef NON_MATCHING
/* Same addu order, so registers and the last store's slot. */
void battle_anims_restore(unsigned char actor)
{
    int i;

    for (i = 0; i < 8; i++) {
        ((BattleAnims * *)D_800F8384)[actor]->anims[i] = D_800F9984[actor][i];
        ((BattleAnims * *)D_800F8384)[actor]->weapon_anims[i] = D_801679BC[actor][i];
    }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_anims_restore);
#endif

void battle_nothing_0A44(void)
{
}

void battle_start_module_40(void)
{
    int i;
    int task;

    for (i = 0; i < 3; i++)
        D_801518E4[i].flags25 |= 1;
    func_801B0040(D_80151774, D_801590CC);
    task = battle_task60_start(battle_delayed_sound_task);
    *(int *)0x1F800000 = task;
    D_801621F0[task].s.x4 = 2;
}

void battle_delayed_sound_task(void)
{
    if (!D_801621F0[D_801590D4].s.x4) {
        D_801621F0[D_801590D4].s.state = -1;
        battle_sound_c1();
    } else
        D_801621F0[D_801590D4].s.x4--;
}

void battle_start_item_effect(unsigned char actor)
{
    D_800F8CF0 = 0;
    battle_wait_nops();
    switch (D_801518E4[actor].kind) {
    case 4:
        D_800EF9D8[D_801518E4[actor].effect](D_80151774, D_801590CC);
        break;
    case 7:
        func_801B037C(D_80151774, D_801590CC);
        break;
    case 8:
        D_800EFFE0[D_801518E4[actor].effect](D_80151774, D_801590CC);
        break;
    }
}

void battle_start_effect(unsigned char actor)
{
    D_800F8CF0 = 0;
    battle_wait_nops();
    switch (D_801518E4[actor].kind) {
    case 2:
        if (!D_801031F0) {
            if (D_801518E4[actor].effect == 0x19) {
                D_801518E4[0].x26 = 1;
                D_801518E4[1].x26 = 1;
                D_801518E4[2].x26 = 1;
            }
            D_800EFAF0[D_801518E4[actor].effect](D_80151774, D_801590CC);
            break;
        }
        switch (D_801518E4[actor].effect) {
        case 0x29:
            VIEW_ARGS(func_801B0000, void (*)(int, unsigned char))(D_80151774, D_801590CC);
            break;
        case 0x2C:
            D_801B0000(D_80151774, D_801590CC);
            break;
        case 0x23:
            func_801B000C(D_80151774, D_801590CC);
            break;
        case 0x20:
            func_801B0054(D_80151774, D_801590CC);
            break;
        case 0x1D:
            func_801B0084(D_80151774, D_801590CC);
            break;
        default:
            D_800EFAF0[D_801518E4[actor].effect](D_80151774, D_801590CC);
            break;
        }
        break;
    case 13:
        D_800EFBC8[D_801518E4[actor].effect](D_80151774, D_801590CC);
        break;
    case 20:
        if (D_801518E4[actor].effect == 2) {
            if (D_801590CC == D_800FA9E8)
                D_80163A98 = 0;
            else
                D_80163A98 = 1;
        }
        ANIMS = D_800EFEA0[D_801518E4[actor].effect](D_80151774, D_801590CC);
        switch (D_801518E4[actor].effect) {
        case 0x2D ... 0x30:
        case 0x38 ... 0x4D:
        case 0x4F:
            ANIMS = 0;
        }
        battle_anims_from_file(actor, ANIMS);
        break;
    case 32:
        D_800EFC28[D_801518E4[actor].effect](D_80151774, D_801590CC);
        break;
    case 3:
        battle_start_summon();
        break;
    }
}

void battle_load_effect(unsigned char actor)
{
    switch (D_801518E4[actor].kind) {
    case 2:
        if (!D_801031F0) {
            LOAD(D_800EF63C[D_801518E4[actor].effect]);
            break;
        }
        switch (D_801518E4[actor].effect) {
        case 0x1D:
            LOAD(77);
            break;
        case 0x29:
            LOAD(32);
            break;
        case 0x2C:
            LOAD(26);
            break;
        case 0x20:
            LOAD(255);
            break;
        case 0x23:
            LOAD(6);
            break;
        default:
            LOAD(D_800EF63C[D_801518E4[actor].effect]);
            break;
        }
        break;
    case 7:
        LOAD(221);
        break;
    case 8:
        LOAD(D_800EF8D8[D_801518E4[actor].effect]);
        break;
    case 13:
        LOAD(D_800EF6A8[D_801518E4[actor].effect]);
        break;
    case 20:
        LOAD(D_800EF838[D_801518E4[actor].effect]);
        break;
    case 4:
        LOAD(D_800EF5B0[D_801518E4[actor].effect]);
        break;
    case 32:
        LOAD(D_800EF6FC[D_801518E4[actor].effect]);
        break;
    case 3:
        LOAD(D_800EF6D8[D_801518E4[actor].effect]);
        break;
    }
}

void battle_wait_nops(void)
{
#ifndef NATIVE
    __asm__ volatile(".rept 1024\nnop\n.endr");
#endif
}

void battle_queue_load_image(RECT *rect, void *p)
{
    VramOp *op = D_800F01DC;

    op->kind = 0;
    op->rect = rect;
    op->p = p;
    D_800F01DC = op + 1;
}

void battle_queue_store_image(RECT *rect, void *p)
{
    VramOp *op = D_800F01DC;

    op->kind = 1;
    op->rect = rect;
    op->p = p;
    D_800F01DC = op + 1;
}

void battle_queue_move_image(RECT *rect, int x, int y)
{
    VramOp *op = D_800F01DC;

    op->kind = 2;
    op->rect = rect;
    op->x = x;
    op->y = y;
    D_800F01DC = op + 1;
}

void battle_queue_clear_image(RECT *rect)
{
    VramOp *op = D_800F01DC;

    op->kind = 3;
    op->rect = rect;
    D_800F01DC = op + 1;
}

void battle_flush_vram_queue(void)
{
    VramOp *op;

    for (op = D_800F4BAC; op < D_800F01DC; op++) {
        switch (op->kind) {
        case 0:
            func_80044000(op->rect, op->p);
            break;
        case 1:
            func_80044064(op->rect, op->p);
            break;
        case 2:
            MoveImage(op->rect, op->x, op->y);
            break;
        case 3:
            ClearImage(op->rect, 0, 0, 0);
            break;
        }
    }
    D_800F01DC = D_800F4BAC;
}

void battle_reset_vram_queue(void)
{
    D_800F01DC = D_800F4BAC;
}

void battle_queue_tim_clut(void *tim, int x, int y)
{
    TIM_IMAGE t;

    OpenTIM(tim);
    ReadTIM(&t);
    if (!t.crect || !t.caddr)
        return;
    D_800F4B2C[D_800F01E0] = *t.crect;
    D_800F4B2C[D_800F01E0].x += x & ~0xF;
    D_800F4B2C[D_800F01E0].y = y + D_800F4B2C[D_800F01E0].y;
    battle_queue_load_image(&D_800F4B2C[D_800F01E0], t.caddr);
    D_800F01E0 = (D_800F01E0 + 1) & 7;
}

void battle_queue_tim_image(void *tim, int n)
{
    TIM_IMAGE t;
    int page, dest, x, y;

    OpenTIM(tim);
    ReadTIM(&t);
    if (!t.prect || !t.paddr)
        return;
    D_800F4B6C[D_800F01E4] = *t.prect;
    page = (t.prect->y & 0x300) >> 4 | (t.prect->x & 0x3FF) >> 6;
    dest = page + n;
    x = (page & 0xF) << 6;
    y = (page & 0x30) << 4;
    D_800F4B6C[D_800F01E4].x = ((dest & 0xF) << 6) + (D_800F4B6C[D_800F01E4].x - x) & 0x3FF;
    D_800F4B6C[D_800F01E4].y = ((dest & 0x30) << 4) + (D_800F4B6C[D_800F01E4].y - y) & 0x1FF;
    battle_queue_load_image(&D_800F4B6C[D_800F01E4], t.paddr);
    D_800F01E4 = (D_800F01E4 + 1) & 7;
}

void battle_queue_tim(void *tim, short page, short x, short y)
{
    battle_queue_tim_clut(tim, x, y);
    battle_queue_tim_image(tim, page);
}

#ifdef NON_MATCHING
/* Hand-written in the game (no compiler output looks like it): this C does the same work. */
unsigned int *battle_draw_part(BattleDraw *d, unsigned int *ot, int depth, unsigned int *p)
{
    unsigned int flags = d->flags;
    unsigned int uv = d->uv;
    unsigned int shade = d->shade;
    unsigned int tpage = d->tpage;
    unsigned int clut = d->clut << 16;
    int shift = 14 - depth;
    unsigned int seen = DRAW_COUNTS[0];
    unsigned int drawn = DRAW_COUNTS[1];
    unsigned char *verts = (unsigned char *)((unsigned int *)d->model + 1);
    unsigned char *poly = verts + ((unsigned int *)d->model)[0];
    int mirror = 0;
    int n, opz;
    unsigned int s0, s1, s2, s3, w, code, col, fog, *slot;
    short *c;

    if (!(flags & 0x80))
        shade = shade | shade << 8 | shade << 16;
    shade |= (flags & 8) << 22;
    fog = shade & 0xFFFF;
    if (flags & 1) {
        battle_mirror_x();
        mirror = ~mirror;
    }
    if (flags & 2) {
        battle_mirror_y();
        mirror = ~mirror;
    }
    if (flags & 4) {
        battle_mirror_z();
        mirror = ~mirror;
    }
    if (!(flags & 0x40))
        tpage += *(short *)(poly + 2) & 0x19F;

    /* Textured triangles (16 bytes): 3 corners, the grey and code byte, UV and palette, 2 UVs. */
    n = *(short *)poly;
    poly += 4;
    seen += n;
    for (; n; n--, poly += 16) {
        c = (short *)poly;
        bt_mtc2(0, *(unsigned int *)(verts + c[0]));
        bt_mtc2(1, *(unsigned int *)(verts + c[0] + 4));
        bt_mtc2(2, *(unsigned int *)(verts + c[1]));
        bt_mtc2(3, *(unsigned int *)(verts + c[1] + 4));
        bt_mtc2(4, *(unsigned int *)(verts + c[2]));
        bt_mtc2(5, *(unsigned int *)(verts + c[2] + 4));
        bt_cop2(0x4A280030); /* rtpt */
        if (bt_cfc2(31) & 0x60000)
            continue;
        bt_cop2(0x4B400006); /* nclip */
        if (!(flags & 0x20)) {
            opz = bt_mfc2(24);
            if (!opz || (opz ^ mirror) < 0)
                continue;
        }
        s0 = bt_mfc2(12);
        s1 = bt_mfc2(13);
        s2 = bt_mfc2(14);
        if (battle_tri_offscreen(s0, s1, s2))
            continue;
        p[2] = s0;
        p[4] = s1;
        p[6] = s2;
        bt_cop2(0x4B58002D); /* avsz3 */
        slot = ot + ((int)bt_mfc2(7) >> shift);
        p[0] = (*slot & 0xFFFFFF) | 0x07000000;
        *slot = (unsigned int)p & 0xFFFFFF;
        p[3] = *(unsigned int *)(poly + 8) + clut + uv;
        ((short *)p)[10] = *(short *)(poly + 12) + uv;
        ((short *)p)[14] = *(short *)(poly + 14) + uv;
        w = *(short *)(poly + 6);
        if (flags & 0x40) {
            ((short *)p)[11] = ((w >> 8) & 0x19F) + tpage;
            code = 0;
        } else {
            ((short *)p)[11] = tpage;
            code = flags & 0x100 ? (w & 0xFF00) << 16 : 0;
        }
        if (flags & 0x80) {
            col = (shade & 0xFF000000) | 0x24000000 | (w & 0xFF) | (w & 0xFF) << 8 | (w & 0xFF) << 16;
            if (!(flags & 0x10) && fog) {
                bt_mtc2(8, fog);
                bt_mtc2(6, col);
                bt_cop2(0x4A780010); /* dpcs */
                p[1] = bt_mfc2(22) | (shade >> 16 << 16) | code;
            } else
                p[1] = col | code;
        } else
            p[1] = 0x24000000 | shade | code;
        p += 8;
        drawn++;
    }

    /* Textured quads (20 bytes): 4 corners, UV and palette, 3 UVs, the grey and code byte. */
    n = *(int *)poly;
    poly += 4;
    seen += n * 2;
    for (; n; n--, poly += 20) {
        c = (short *)poly;
        bt_mtc2(0, *(unsigned int *)(verts + c[0]));
        bt_mtc2(1, *(unsigned int *)(verts + c[0] + 4));
        bt_mtc2(2, *(unsigned int *)(verts + c[1]));
        bt_mtc2(3, *(unsigned int *)(verts + c[1] + 4));
        bt_mtc2(4, *(unsigned int *)(verts + c[2]));
        bt_mtc2(5, *(unsigned int *)(verts + c[2] + 4));
        bt_cop2(0x4A280030); /* rtpt */
        if (bt_cfc2(31) & 0x60000)
            continue;
        bt_cop2(0x4B400006); /* nclip */
        if (!(flags & 0x20)) {
            opz = bt_mfc2(24);
            if (opz && (opz ^ mirror) < 0)
                continue;
        }
        s0 = bt_mfc2(12);
        s1 = bt_mfc2(13);
        s2 = bt_mfc2(14);
        bt_mtc2(0, *(unsigned int *)(verts + c[3]));
        bt_mtc2(1, *(unsigned int *)(verts + c[3] + 4));
        bt_cop2(0x4A180001); /* rtps */
        s3 = bt_mfc2(14);
        if (battle_quad_offscreen(s0, s1, s2, s3))
            continue;
        p[2] = s0;
        p[4] = s1;
        p[6] = s2;
        p[8] = s3;
        bt_cop2(0x4B68002E); /* avsz4 */
        slot = ot + ((int)bt_mfc2(7) >> shift);
        p[0] = (*slot & 0xFFFFFF) | 0x09000000;
        *slot = (unsigned int)p & 0xFFFFFF;
        p[3] = *(unsigned int *)(poly + 8) + clut + uv;
        ((short *)p)[10] = *(short *)(poly + 12) + uv;
        ((short *)p)[14] = *(short *)(poly + 14) + uv;
        ((short *)p)[18] = *(short *)(poly + 16) + uv;
        w = *(short *)(poly + 18);
        if (flags & 0x40) {
            ((short *)p)[11] = ((w >> 8) & 0x19F) + tpage;
            code = 0;
        } else {
            ((short *)p)[11] = tpage;
            code = flags & 0x100 ? (w & 0xFF00) << 16 : 0;
        }
        if (flags & 0x80) {
            col = (shade & 0xFF000000) | 0x2C000000 | (w & 0xFF) | (w & 0xFF) << 8 | (w & 0xFF) << 16;
            if (!(flags & 0x10) && fog) {
                bt_mtc2(8, fog);
                bt_mtc2(6, col);
                bt_cop2(0x4A780010); /* dpcs */
                /* The game ORs the UV offset's high half here (always 0) where the triangles OR the shade's. */
                p[1] = bt_mfc2(22) | (uv >> 16 << 16) | code;
            } else
                p[1] = col | code;
        } else
            p[1] = 0x2C000000 | shade | code;
        p += 10;
        drawn += 2;
    }

    /* Gouraud triangles (20 bytes): 3 corners, an unread s16, 3 colour words. */
    n = *(short *)poly;
    poly += 4;
    seen += n;
    for (; n; n--, poly += 20) {
        c = (short *)poly;
        bt_mtc2(0, *(unsigned int *)(verts + c[0]));
        bt_mtc2(1, *(unsigned int *)(verts + c[0] + 4));
        bt_mtc2(2, *(unsigned int *)(verts + c[1]));
        bt_mtc2(3, *(unsigned int *)(verts + c[1] + 4));
        bt_mtc2(4, *(unsigned int *)(verts + c[2]));
        bt_mtc2(5, *(unsigned int *)(verts + c[2] + 4));
        bt_cop2(0x4A280030); /* rtpt */
        if (bt_cfc2(31) & 0x60000)
            continue;
        bt_cop2(0x4B400006); /* nclip */
        if (!(flags & 0x20)) {
            opz = bt_mfc2(24);
            if (!opz || (opz ^ mirror) < 0)
                continue;
        }
        s0 = bt_mfc2(12);
        s1 = bt_mfc2(13);
        s2 = bt_mfc2(14);
        if (battle_tri_offscreen(s0, s1, s2))
            continue;
        p[2] = s0;
        p[4] = s1;
        p[6] = s2;
        bt_cop2(0x4B58002D); /* avsz3 */
        slot = ot + ((int)bt_mfc2(7) >> shift);
        p[0] = (*slot & 0xFFFFFF) | 0x06000000;
        *slot = (unsigned int)p & 0xFFFFFF;
        if (fog) {
            /* dpct takes RGB0-2 in turn, so the colours go in last first. */
            col = *(unsigned int *)(poly + 8);
            bt_mtc2(21, *(unsigned int *)(poly + 12));
            bt_mtc2(20, *(unsigned int *)(poly + 16));
            bt_mtc2(22, col);
            bt_mtc2(6, col);
            bt_mtc2(8, fog);
            bt_cop2(0x4AF8002A); /* dpct */
            p[1] = bt_mfc2(22) | (shade >> 16 << 16);
            p[5] = bt_mfc2(20);
            p[3] = bt_mfc2(21);
        } else {
            p[1] = *(unsigned int *)(poly + 8) | shade;
            p[3] = *(unsigned int *)(poly + 12);
            p[5] = *(unsigned int *)(poly + 16);
        }
        p += 7;
        drawn++;
    }

    /* Gouraud quads (24 bytes): 4 corners, 4 colour words. */
    n = *(int *)poly;
    poly += 4;
    seen += n * 2;
    for (; n; n--, poly += 24) {
        c = (short *)poly;
        bt_mtc2(0, *(unsigned int *)(verts + c[0]));
        bt_mtc2(1, *(unsigned int *)(verts + c[0] + 4));
        bt_mtc2(2, *(unsigned int *)(verts + c[1]));
        bt_mtc2(3, *(unsigned int *)(verts + c[1] + 4));
        bt_mtc2(4, *(unsigned int *)(verts + c[2]));
        bt_mtc2(5, *(unsigned int *)(verts + c[2] + 4));
        bt_cop2(0x4A280030); /* rtpt */
        if (bt_cfc2(31) & 0x60000)
            continue;
        bt_cop2(0x4B400006); /* nclip */
        if (!(flags & 0x20)) {
            opz = bt_mfc2(24);
            if (opz && (opz ^ mirror) < 0)
                continue;
        }
        s0 = bt_mfc2(12);
        s1 = bt_mfc2(13);
        s2 = bt_mfc2(14);
        bt_mtc2(0, *(unsigned int *)(verts + c[3]));
        bt_mtc2(1, *(unsigned int *)(verts + c[3] + 4));
        bt_cop2(0x4A180001); /* rtps */
        s3 = bt_mfc2(14);
        if (battle_quad_offscreen(s0, s1, s2, s3))
            continue;
        p[2] = s0;
        p[4] = s1;
        p[6] = s2;
        p[8] = s3;
        bt_cop2(0x4B68002E); /* avsz4 */
        slot = ot + ((int)bt_mfc2(7) >> shift);
        p[0] = (*slot & 0xFFFFFF) | 0x08000000;
        *slot = (unsigned int)p & 0xFFFFFF;
        if (fog) {
            col = *(unsigned int *)(poly + 8);
            bt_mtc2(21, *(unsigned int *)(poly + 12));
            bt_mtc2(20, *(unsigned int *)(poly + 16));
            bt_mtc2(22, col);
            bt_mtc2(6, col);
            bt_mtc2(8, fog);
            bt_cop2(0x4AF8002A); /* dpct */
            p[1] = bt_mfc2(22) | (shade >> 16 << 16);
            p[5] = bt_mfc2(20);
            p[3] = bt_mfc2(21);
            bt_mtc2(6, *(unsigned int *)(poly + 20));
            bt_mtc2(8, fog);
            bt_cop2(0x4A780010); /* dpcs */
            p[7] = bt_mfc2(22);
        } else {
            p[1] = *(unsigned int *)(poly + 8) | shade;
            p[3] = *(unsigned int *)(poly + 12);
            p[5] = *(unsigned int *)(poly + 16);
            p[7] = *(unsigned int *)(poly + 20);
        }
        p += 9;
        drawn += 2;
    }
    DRAW_COUNTS[0] = seen;
    DRAW_COUNTS[1] = drawn;
    return p;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_draw_part);
#endif

#ifdef NON_MATCHING
/* Hand-written in the game (no compiler output looks like it): this C does the same work. */
int battle_tri_offscreen(int a, int b, int c)
{
    if ((short)a < 0 && (short)b < 0 && (short)c < 0)
        return 1;
    if ((short)a >= 320 && (short)b >= 320 && (short)c >= 320)
        return 1;
    if (a >> 16 < 0 && b >> 16 < 0 && c >> 16 < 0)
        return 1;
    return a >> 16 >= 166 && b >> 16 >= 166 && c >> 16 >= 166;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_tri_offscreen);
#endif

#ifdef NON_MATCHING
/* Hand-written in the game (no compiler output looks like it): this C does the same work. */
int battle_quad_offscreen(int a, int b, int c, int d)
{
    if ((short)a < 0 && (short)b < 0 && (short)c < 0 && (short)d < 0)
        return 1;
    if ((short)a >= 320 && (short)b >= 320 && (short)c >= 320 && (short)d >= 320)
        return 1;
    if (a >> 16 < 0 && b >> 16 < 0 && c >> 16 < 0 && d >> 16 < 0)
        return 1;
    return a >> 16 >= 166 && b >> 16 >= 166 && c >> 16 >= 166 && d >> 16 >= 166;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_quad_offscreen);
#endif

#ifdef NON_MATCHING
/* Hand-written in the game (no compiler output looks like it): this C does the same work. */
void battle_mirror_x(void)
{
    unsigned int w;

    w = bt_cfc2(0);
    bt_ctc2(0, (w & 0xFFFF0000) | (-w & 0xFFFF));
    w = bt_cfc2(1);
    bt_ctc2(1, (w & 0xFFFF) | -(w & 0xFFFF0000));
    w = bt_cfc2(3);
    bt_ctc2(3, (w & 0xFFFF0000) | (-w & 0xFFFF));
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_mirror_x);
#endif

#ifdef NON_MATCHING
/* Hand-written in the game (no compiler output looks like it): this C does the same work. */
void battle_mirror_y(void)
{
    unsigned int w;

    w = bt_cfc2(0);
    bt_ctc2(0, (w & 0xFFFF) | -(w & 0xFFFF0000));
    w = bt_cfc2(2);
    bt_ctc2(2, (w & 0xFFFF0000) | (-w & 0xFFFF));
    w = bt_cfc2(3);
    bt_ctc2(3, (w & 0xFFFF) | -(w & 0xFFFF0000));
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_mirror_y);
#endif

#ifdef NON_MATCHING
/* Hand-written in the game (no compiler output looks like it): this C does the same work. */
void battle_mirror_z(void)
{
    unsigned int w;

    w = bt_cfc2(1);
    bt_ctc2(1, (w & 0xFFFF0000) | (-w & 0xFFFF));
    w = bt_cfc2(2);
    bt_ctc2(2, (w & 0xFFFF) | -(w & 0xFFFF0000));
    w = bt_cfc2(4);
    bt_ctc2(4, (w & 0xFFFF0000) | (-w & 0xFFFF));
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_mirror_z);
#endif

#ifdef NON_MATCHING
/* Hand-written in the game (no compiler output looks like it): this C does the same work. */
void battle_part_add_tpage(int *part, int tpage)
{
    short *tris = (short *)((char *)(part + 1) + *part);

    tris[1] += tpage;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_part_add_tpage);
#endif

int battle_anim_read_move(unsigned char *bits, int *pos)
{
    int p = *pos;
    unsigned char *b = bits + p / 8;
    int bit = p & 7;
    unsigned int w = b[0] << 8 | b[1];
    int v;

    if (w & 1 << (15 - bit)) {
        w = w << 8 | b[2];
        *pos = p + 17;
        v = (int)(w << (bit + 1) << 8) >> 16;
    } else {
        *pos = p + 8;
        v = (int)(w << (bit + 1) << 16) >> 25;
    }
    return v;
}

int battle_anim_read_bits(unsigned char *bits, int *pos, int n)
{
    int i, v = 0;

    for (i = 0; i < n; i++) {
        v <<= 1;
        if (bits[*pos / 8] >> (7 - (*pos & 7)) & 1)
            v++;
        (*pos)++;
    }
    v <<= 32 - n;
    return v >> (32 - n);
}

short battle_anim_read_turn(unsigned char *bits, int *pos, int shift)
{
    int k, v;

    if (!battle_anim_read_bits(bits, pos, 1))
        return 0;
    k = battle_anim_read_bits(bits, pos, 3) & 7;
    switch (k) {
    case 0:
        return -1 << shift;
    case 1 ... 6:
        v = battle_anim_read_bits(bits, pos, k);
        if (v >= 0)
            v += 1 << (k - 1);
        else
            v -= 1 << (k - 1);
        return v << shift;
    case 7:
        return battle_anim_read_bits(bits, pos, 12 - shift) << shift;
    }
    FALL_OFF;
}

int battle_anim_step(BattleNode *bone, int pos, short count, unsigned char *anim)
{
    unsigned short size;
    int shift;
    int i;

    size = *(unsigned short *)(anim + 2);
    shift = anim[4];
    anim += 5;

    if (!pos) {
        bone->pos.vx = battle_anim_read_bits(anim, &pos, 16);
        bone->pos.vy = battle_anim_read_bits(anim, &pos, 16);
        bone->pos.vz = battle_anim_read_bits(anim, &pos, 16);
        for (i = 0; i < count; i++) {
            bone[i].rot.vx = battle_anim_read_bits(anim, &pos, 12 - shift) << shift;
            bone[i].rot.vy = battle_anim_read_bits(anim, &pos, 12 - shift) << shift;
            bone[i].rot.vz = battle_anim_read_bits(anim, &pos, 12 - shift) << shift;
        }
    } else {
        bone->pos.vx += battle_anim_read_move(anim, &pos);
        bone->pos.vy += battle_anim_read_move(anim, &pos);
        bone->pos.vz += battle_anim_read_move(anim, &pos);
        for (i = 0; i < count; i++) {
            bone[i].rot.vx += battle_anim_read_turn(anim, &pos, shift);
            bone[i].rot.vy += battle_anim_read_turn(anim, &pos, shift);
            bone[i].rot.vz += battle_anim_read_turn(anim, &pos, shift);
        }
    }
    return (unsigned short)((pos + 7) / 8) < size ? pos : 0;
}

void battle_bone_position(int actor, int bone, SVECTOR *out)
{
    MATRIX m;

    out->vx = D_801518E4[actor].bones[bone].m.t[0] - D_800FA63C.m.t[0];
    out->vy = D_801518E4[actor].bones[bone].m.t[1] - D_800FA63C.m.t[1];
    out->vz = D_801518E4[actor].bones[bone].m.t[2] - D_800FA63C.m.t[2];
    TransposeMatrix(&D_800FA63C.m, &m);
    ApplyMatrixSV(&m, out, out);
}

void battle_matrix_position(MATRIX *src, SVECTOR *out)
{
    MATRIX m;

    out->vx = src->t[0] - D_800FA63C.m.t[0];
    out->vy = src->t[1] - D_800FA63C.m.t[1];
    out->vz = src->t[2] - D_800FA63C.m.t[2];
    TransposeMatrix(&D_800FA63C.m, &m);
    ApplyMatrixSV(&m, out, out);
}

void battle_sprite_task(void)
{
    BattleTask *t = &D_801621F0[D_801590D4];

    D_800F01E8.x4 = t->s.x2 * 32;
    D_800F01F8.m[0][0] = t->s.xE;
    D_800F01F8.m[1][1] = t->s.x10;
    battle_place_under_camera((SVECTOR *)&t->s.x4, -t->s.xE >> 4, &D_800F01F8);
    SetRotMatrix(&D_800F01F8);
    SetTransMatrix(&D_800F01F8);
    D_80163C74 = battle_draw_sprite((BattleSprite *)&D_800F01E8, ((unsigned int *)D_801517C0) + 0x1C, 12, D_80163C74);
    if (!D_80062D98 && t->s.x2++ >= 7)
        t->s.state = -1;
}

void battle_floor_sprite_task(void)
{
    MATRIX m = { { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0x1000 } }, { 0, 0, 0 } };
    long flag;
    BattleTask *t = &D_801621F0[D_801590D4];

    D_800F0218.x4 = t->s.x2 * 32;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans((SVECTOR *)&t->s.x4, (VECTOR *)m.t, &flag);
    m.t[2] -= t->s.x10 >> 4;
    m.m[0][0] = t->s.xE + (t->s.xE * t->s.x2 >> 3);
    m.m[1][1] = t->s.x10 + (t->s.x10 * t->s.x2 >> 3);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    D_80163C74 = battle_draw_sprite((BattleSprite *)&D_800F0218, ((unsigned int *)D_801517C0) + 0x1C, 12, D_80163C74);
    if (!D_80062D98 && t->s.x2++ >= 7)
        t->s.state = -1;
}

#ifdef NON_MATCHING
/* The byte index sums actor*0xB9C + (x2 & 1) before adding the symbol in the game; ours adds the symbol first. */
void battle_bone_sprites_task(void)
{
    BattleTask *t = &D_801621F0[D_801590D4];
    int actor = t->s.state;
    int bone = D_801518E4[actor].bone[11 + (t->s.x2 & 1)];
    BattleTask *u;

    if (bone != 0xFF) {
        u = &D_801621F0[battle_task60_start(battle_floor_sprite_task)];
        battle_bone_position(actor, bone, (SVECTOR *)&u->s.x4);
        u->s.x6 = 0;
        u->s.xE = t->s.xE;
        u->s.x10 = t->s.x10;
    }
    if (++t->s.x2 == 4)
        t->s.state = -1;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_bone_sprites_task);
#endif

void battle_start_bone_sprites(int actor)
{
    BattleTask *t = &D_801621F0[battle_task60_start(battle_bone_sprites_task)];

    t->s.state = actor;
    t->s.xE = t->s.x10 = D_801518E4[actor].scale;
}

void battle_start_sprite(SVECTOR *pos, short x, short y)
{
    BattleTask *t = &D_801621F0[battle_task60_start(battle_sprite_task)];

    *(SVECTOR *)&t->s.x4 = *pos;
    t->s.xE = x;
    t->s.x10 = y;
}

void battle_delayed_sprite_task(void)
{
    BattleTask *t = &D_801621F0[D_801590D4];
    BattleTask *u;

    if (D_80062D98 || --t->s.xC != -1)
        return;
    u = &D_801621F0[battle_task60_start(battle_sprite_task)];
    RotMatrixYXZ(&D_801518E4[t->s.x12].node.rot, (MATRIX *)0x1F800008);
    ApplyMatrixSV((MATRIX *)0x1F800008, (SVECTOR *)&t->s.x4, (SVECTOR *)0x1F800000);
    u->s.x4 = D_801518E4[t->s.x12].node.pos.vx + ((SVECTOR *)0x1F800000)->vx;
    u->s.x6 = D_801518E4[t->s.x12].node.pos.vy + ((SVECTOR *)0x1F800000)->vy;
    u->s.x8 = D_801518E4[t->s.x12].node.pos.vz + ((SVECTOR *)0x1F800000)->vz;
    u->s.xE = t->s.xE;
    u->s.x10 = t->s.x10;
    t->s.state = -1;
}

void battle_start_delayed_sprite(int actor, SVECTOR *pos, int delay, int x, unsigned short y)
{
    BattleTask *t = &D_801621F0[battle_task60_start(battle_delayed_sprite_task)];

    t->s.x12 = actor;
    *(SVECTOR *)&t->s.x4 = *pos;
    t->s.xC = delay;
    t->s.xE = x;
    t->s.x10 = y;
}

void battle_matrix_relative(MATRIX *a, MATRIX *b, MATRIX *out)
{
    out->t[0] = b->t[0] - a->t[0];
    out->t[1] = b->t[1] - a->t[1];
    out->t[2] = b->t[2] - a->t[2];
    TransposeMatrix(a, out);
    ApplyMatrixLV(out, (VECTOR *)out->t, (VECTOR *)out->t);
    MulMatrix(out, b);
}

MATRIX *battle_place_under_camera(SVECTOR *pos, int dist, MATRIX *m)
{
    VECTOR n;
    long flag;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(pos, (VECTOR *)m->t, &flag);
    if (dist) {
        VectorNormal((VECTOR *)m->t, &n);
        m->t[0] += dist * n.vx >> 12;
        m->t[1] += dist * n.vy >> 12;
        m->t[2] += dist * n.vz >> 12;
    }
    return m;
}

MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist)
{
    VECTOR n;
    long flag;

    D_800F0228.m[0][0] = D_800F0228.m[1][1] = D_800F0228.m[2][2] = scale;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(pos, (VECTOR *)D_800F0228.t, &flag);
    if (dist) {
        VectorNormal((VECTOR *)D_800F0228.t, &n);
        D_800F0228.t[0] += dist * n.vx >> 12;
        D_800F0228.t[1] += dist * n.vy >> 12;
        D_800F0228.t[2] += dist * n.vz >> 12;
    }
    SetRotMatrix(&D_800F0228);
    SetTransMatrix(&D_800F0228);
    return &D_800F0228;
}

void battle_add_draw_mode(void *ot, unsigned short tpage)
{
    void *p = D_80163C74;

    func_80044A68(p, 0, 1, tpage, 0);
    AddPrim(ot, p);
    D_80163C74 = (char *)p + 12;
}

void battle_look_matrix(SVECTOR *dir, MATRIX *m)
{
    VECTOR x;
    VECTOR y = { 0, -4096, 0 };
    VECTOR z;

    z.vx = dir->vx;
    z.vy = dir->vy;
    z.vz = dir->vz;
    VectorNormal(&z, &z);
    x.vx = z.vz;
    x.vy = 0;
    x.vz = -z.vx;
    VectorNormal(&x, &x);
    OuterProduct12(&z, &x, &y);
    VectorNormal(&y, &y);
    m->m[0][0] = x.vx;
    m->m[1][0] = x.vy;
    m->m[2][0] = x.vz;
    m->m[0][1] = y.vx;
    m->m[1][1] = y.vy;
    m->m[2][1] = y.vz;
    m->m[0][2] = z.vx;
    m->m[1][2] = z.vy;
    m->m[2][2] = z.vz;
}

void battle_square_matrix(MATRIX *m)
{
    VECTOR x, y, z;

    y.vx = m->m[0][1];
    y.vy = m->m[1][1];
    y.vz = m->m[2][1];
    VectorNormal(&y, &y);
    m->m[0][1] = y.vx;
    m->m[1][1] = y.vy;
    m->m[2][1] = y.vz;
    x.vx = y.vy;
    x.vy = -y.vx;
    x.vz = 0;
    VectorNormal(&x, &x);
    m->m[0][0] = x.vx;
    m->m[1][0] = x.vy;
    m->m[2][0] = x.vz;
    OuterProduct12(&x, &y, &z);
    VectorNormal(&z, &z);
    m->m[0][2] = z.vx;
    m->m[1][2] = z.vy;
    m->m[2][2] = z.vz;
}

void battle_flipbook_task(void)
{
    BattleTask *t = &D_801621F0[D_801590D4];
    FlipbookJob *job = FLIPBOOK;
    MATRIX *m;

    job->frame = t->s.x2 | 0x8000;
    job->x1A = t->s.x1A;
    D_800F10B8.m[0][0] = D_800F10B8.m[1][1] = D_800F10B8.m[2][2] = t->s.x12;
    job->code = 0x2C808080;
    if ((unsigned char)t->s.state != 8) {
        job->book = D_800F0B14[(unsigned char)t->s.state];
        m = &D_800F10B8;
    } else {
        job->book = D_800F0B14[5];
        m = &FLIPBOOK->m;
        *m = D_800F10B8;
        RotMatrixZ(0x200, m);
    }
    if (t->s.state & 0x100) {
        m->m[0][0] = -m->m[0][0];
        m->m[0][1] = -m->m[0][1];
        m->m[0][2] = -m->m[0][2];
    }
    battle_place_under_camera((SVECTOR *)&t->s.x4, t->s.x18, m);
    m->t[0] += t->s.x14;
    m->t[1] += t->s.x16;
    SetRotMatrix(m);
    SetTransMatrix(m);
    D_80163C74 = battle_draw_sprite_set((BattleSpriteSet *)job, ((unsigned int *)D_801517C0) + 0x1C, 12, D_80163C74);
    if (!D_80062D98 && ++t->s.x2 >= job->book->frames)
        t->s.state = -1;
}

void battle_start_flipbook(signed char *ev, SVECTOR *pos, BattleTask *parent)
{
    BattleTask *t = &D_801621F0[battle_task60_start(battle_flipbook_task)];
    int size;

    *(SVECTOR *)&t->s.x4 = *pos;
    t->s.state = (*ev++ - 1) | parent->s.state;
    if (parent->s.state & 0x100)
        t->s.x14 = -(*ev++ << 3) * parent->s.x12 >> 12;
    else
        t->s.x14 = (*ev++ << 3) * parent->s.x12 >> 12;
    t->s.x16 = (*ev++ << 3) * parent->s.x12 >> 12;
    t->s.x18 = parent->s.x18;
    size = (*ev++ << 8) * parent->s.x12 >> 12;
    if (size > 0x7FFF)
        size = 0x7FFF;
    t->s.x12 = size;
    t->s.x1A = *ev << 6;
}

void battle_flipbook_script_task(void)
{
    BattleTask *t = &D_801621F0[D_801590D4];
    signed char *p, *q;
    signed char frame, at;
    int more;

    if (D_80062D98)
        return;
    more = 0;
    p = *(signed char **)&t->s.xC;
    for (frame = *p++; frame != -1; frame = *p++) {
        if (*p != -2) {
            if (frame == t->s.x2)
                battle_start_flipbook(p, (SVECTOR *)&t->s.x4, t);
            else if (t->s.x2 < frame)
                more = 1;
            p += 5;
        } else {
            q = D_800F0C44[p[1]];
            p += 2;
            for (at = *q++; at != -1; at = *q++) {
                if (frame + at == t->s.x2)
                    battle_start_flipbook(q, (SVECTOR *)&t->s.x4, t);
                else if (t->s.x2 < frame + at)
                    more = 1;
                q += 5;
            }
        }
    }
    if (!more)
        t->s.state = -1;
    t->s.x2++;
}

void battle_start_flipbook_script(SVECTOR *pos, int kind, int scale, int dist)
{
    BattleTask *t = &D_801621F0[battle_task60_start(battle_flipbook_script_task)];

    t->s.state = kind & 0xFF00;
    *(signed char **)&t->s.xC = D_800F0F98[kind & 0xFF];
    *(SVECTOR *)&t->s.x4 = *pos;
    t->s.x12 = scale;
    t->s.x18 = dist;
}

void battle_start_actor_flipbook(int actor, int kind, int scale)
{
    SVECTOR v;

    battle_bone_position(actor, D_801518E4[actor].bone[0], &v);
    battle_start_flipbook_script(&v, kind, scale, -D_801518E4[actor].size);
}

void battle_effect_at_bone(int actor, int effect)
{
    battle_start_actor_flipbook(actor, effect, 0x1000);
}

void battle_effect_at_point(SVECTOR *at, int effect, int y)
{
    battle_start_flipbook_script(at, effect, 0x1000, y);
}

#ifdef NON_MATCHING
/* Hand-written in the game (no compiler output looks like it): this C does the same work. */
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p)
{
    BattleSpriteFrame *f;
    BattleSetSprite *s;
    int frame = set->frame, clut = 0, count, z;
    unsigned int xy, wh, xy1, xy2, xy3, uv0, uv1;
    unsigned char u0, u1, v0, v1, flip;

    if (frame & 0x8000) {
        frame &= 0x7FFF;
        clut = set->clut;
    }
    f = (BattleSpriteFrame *)(set->data + 8);
    while (--frame >= 0)
        f = (BattleSpriteFrame *)((unsigned char *)(f + 1) + f->count * sizeof(BattleSetSprite));
    count = f->count;
    s = (BattleSetSprite *)(f + 1);
    if (count <= 0)
        return p;
    z = gte_cfc2(7);
    if (z <= 0)
        return p;
    ot += z >> (16 - shift);
    for (; count > 0; count--, s++, p++) {
        xy = (s->xy & 0x1FFF1FFF) << 3;
        xy1 = ((s->wh & 0xFF) << 3) + xy;
        xy3 = xy1 + ((s->wh & 0xFF0000) << 3);
        xy2 = ((s->wh & 0xFF0000) << 3) + xy;
        xy1 &= 0xFFF8FFF8;
        xy2 &= 0xFFF8FFF8;
        xy3 &= 0xFFF8FFF8;
        gte_mtc2(0, xy);
        gte_mtc2(1, 0);
        gte_mtc2(2, xy1);
        gte_mtc2(3, 0);
        gte_mtc2(4, xy2);
        gte_mtc2(5, 0);
        gte_rtpt();
        p->tag = (*ot & 0xFFFFFF) | 0x09000000;
        *ot = (unsigned int)p & 0xFFFFFF;
        *(int *)&p->x0 = gte_mfc2(12);
        *(int *)&p->x1 = gte_mfc2(13);
        *(int *)&p->x2 = gte_mfc2(14);
        gte_mtc2(0, xy3);
        gte_mtc2(1, 0);
        gte_rtps();
        *(int *)&p->x3 = gte_mfc2(14);
        uv0 = s->uv;
        wh = s->flags & 0x200 ? s->wh >> 8 : s->wh;
        uv1 = uv0 + (wh & 0xFF00FF);
        u0 = uv0;
        u1 = uv1;
        v0 = uv0 >> 16;
        v1 = uv1 >> 16;
        if (s->flags & 1) {
            flip = u0;
            u0 = u1 - 1;
            u1 = flip;
        }
        if (s->flags & 2) {
            flip = v0;
            v0 = v1 - 1;
            v1 = flip;
        }
        p->u0 = p->u2 = u0;
        p->v0 = p->v1 = v0;
        p->u1 = p->u3 = u1;
        p->v2 = p->v3 = v1;
        *(unsigned int *)&p->r0 = s->flags & 0x100 ? set->rgbc | 0x02000000 : set->rgbc;
        p->tpage = s->tpage_clut;
        p->clut = (s->tpage_clut >> 16) + clut;
    }
    return p;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_draw_sprite_set);
#endif

BattleHitRequest *battle_new_hit_request(int kind)
{
    int head = D_800F10D8;

    D_800F4CEC[head] = kind;
    D_800F10D8 = (head + 1) & 0xF;
    return &D_800F4D2C[head];
}

int battle_take_hit(BattleHitRequest **hit)
{
    int kind;

    if (D_800F10D8 == D_800F10DC) {
        *hit = &D_800F4D2C[(D_800F10D8 - 1) & 0xF];
        return 0;
    }
    kind = D_800F4CEC[D_800F10DC];
    *hit = &D_800F4D2C[D_800F10DC];
    D_800F10DC = (D_800F10DC + 1) & 0xF;
    return kind;
}

void battle_fade_task(void)
{
    BattleTask *t = &D_80162978[D_8015169C];

    if (!D_80062D98 && t->fade.step) {
        t->fade.level.i += t->fade.step;
        if (t->fade.level.i <= 0) {
            t->fade.state = -1;
            D_800F10E0 = 0;
            return;
        }
        if (t->fade.level.i > 0xFFFF) {
            t->fade.level.i = 0xFFFF;
            t->fade.step = 0;
        }
    }
    D_80163C74 = VIEW(battle_flash_view, int (*)(int, int, int))(t->fade.level.b[1], t->fade.level.b[1], t->fade.level.b[1]);
}

void battle_fade_in(int n)
{
    if (!D_800F10E0)
        D_800F10E0 = &D_80162978[battle_task_start(battle_fade_task)];
    D_800F10E0->fade.level.i = 0;
    D_800F10E0->fade.step = 0x10000 / n;
}

void battle_fade_out(int n)
{
    if (D_800F10E0)
        D_800F10E0->fade.step = -D_800F10E0->fade.level.i / n;
}

void battle_ease_task(void)
{
    BattleTask *t = &D_80162978[D_8015169C];

    if (!D_80062D98) {
        D_800F5B74.v = (t->ease.value += t->ease.step) >> 16;
        if (!--t->ease.left) {
            D_800F10E4 = 0;
            t->ease.state = -1;
        }
    }
}

void battle_ease_start(int to, int n)
{
    BattleTask *t;
    int from, step;

    if (D_800F10E4)
        return;
    t = &D_80162978[battle_task_start(battle_ease_task)];
    from = D_800F5B74.v << 16;
    step = ((to << 16) - from) / n;
    D_800F10E4 = t;
    t->ease.left = n;
    t->ease.value = from;
    t->ease.step = step;
}

void battle_each_target_task(void)
{
    BattleTask *t = &D_80162978[D_8015169C];

    if (D_80062D98)
        return;
    if (!t->each.frame) {
        do {
            while (!((t->each.mask >> t->each.bit) & 1))
                t->each.bit++;
            t->each.fn(t->each.bit, t->each.arg);
            if (t->each.mask < 1 << ++t->each.bit) {
                t->each.bit = -1;
                return;
            }
        } while (!t->each.every);
    }
    if (++t->each.frame >= t->each.every)
        t->each.frame = 0;
}

void battle_each_target(int mask, int arg, int every, void (*fn)(int target, int arg))
{
    BattleTask *t = &D_80162978[battle_task_start(battle_each_target_task)];

    t->each.bit = 0;
    t->each.mask = mask;
    t->each.arg = arg;
    t->each.every = every;
    t->each.fn = fn;
}

int battle_count_targets(int mask)
{
    int n = 0, i;

    for (i = 0; i < 10;)
        if ((mask >> i++) & 1)
            n++;
    return n;
}

SVECTOR *battle_targets_middle(int mask, SVECTOR *mid)
{
    BattleNode *n;
    int minx = 0x7FFF, minz = 0x7FFF, maxx = -0x8000, maxz = -0x8000;
    int i;

    for (i = 0; i < 10; i++) {
        n = &D_801518E4[i].node;
        if ((mask >> i) & 1) {
            if (n->pos.vx < minx)
                minx = n->pos.vx;
            if (maxx < n->pos.vx)
                maxx = n->pos.vx;
            if (n->pos.vz < minz)
                minz = n->pos.vz;
            if (maxz < n->pos.vz)
                maxz = n->pos.vz;
        }
    }
    mid->vx = (minx + maxx) / 2;
    mid->vz = (minz + maxz) / 2;
    mid->vy = 0;
    return mid;
}

int battle_effect_size(int actor)
{
    int size = D_801518E4[actor].size * (D_801518E4[actor].scale << 4);

    return size >> 12;
}

void battle_sound(int first, ...)
{
    int *arg = &first;
    unsigned short request = *(unsigned short *)arg;
    int n, i;

    snd_request.id = request;
    switch (request) {
    case 0x21:
        n = 3;
        break;
    case 0x22:
        n = 4;
        break;
    case 0x23:
        n = 5;
        break;
    default:
        n = 2;
        break;
    }
#ifdef NATIVE
    /* The game reads its arguments from their home slots on the stack; the PC's are va_args. */
    {
        va_list ap;

        va_start(ap, first);
        for (i = 1; i <= n; i++)
            snd_request.arg[i - 1] = va_arg(ap, int);
        va_end(ap);
    }
#else
    for (i = 1; i <= n; i++)
        snd_request.arg[i - 1] = arg[i];
#endif
    snd_submit_request();
}

int battle_pan_of(SVECTOR *v)
{
    DVECTOR sxy;
    long p, flag;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTransPers(v, (long *)&sxy, &p, &flag);
    if (sxy.vx < 0)
        sxy.vx = 0;
    else if (sxy.vx >= 320)
        sxy.vx = 319;
    return (sxy.vx << 7) / 320;
}

int battle_pan_of_targets(int mask)
{
    SVECTOR mid;

    battle_targets_middle(mask, &mid);
    return battle_pan_of(&mid);
}

void battle_queue_target_hit(int target)
{
    BattleHitRequest *hit;

    if ((D_800F836C >> target) & 1)
        hit = battle_new_hit_request(6);
    else
        hit = battle_new_hit_request(4);
    hit->actor = target;
}

void battle_hits_task(void)
{
    BattleTask *t = &D_80162978[D_8015169C];

    if (D_80062D98)
        return;
    if (t->hits.frame >= t->hits.start && !((t->hits.frame - t->hits.start) % t->hits.every)) {
        while (!((t->hits.mask >> t->hits.bit) & 1))
            t->hits.bit++;
        battle_new_hit_request(4)->actor = t->hits.bit;
        if (!(t->hits.mask &= ~(1 << t->hits.bit)))
            t->hits.bit = -1;
    }
    t->hits.frame++;
}

void battle_hits(int mask, int start, int every)
{
    BattleTask *t = &D_80162978[battle_task_start(battle_hits_task)];

    t->hits.bit = 0;
    t->hits.mask = mask;
    t->hits.every = every;
    t->hits.start = start;
}

void battle_hit_list_task(void)
{
    BattleTask *t = &D_80162978[D_8015169C];
    BattleHitRequest *hit;
    int target;

    if (D_80062D98)
        return;
    if (t->hits.frame >= t->hits.start && !((t->hits.frame - t->hits.start) % t->hits.every)) {
        target = D_801517F0[t->hits.bit];
        if (target == 0xFF)
            t->hits.bit = -1;
        else {
            hit = battle_new_hit_request(10);
            hit->actor = target;
            hit->x10 = t->hits.bit;
            if (D_801517F0[++t->hits.bit] == 0xFF)
                t->hits.bit = -1;
        }
    }
    t->hits.frame++;
}

void battle_hit_list(int start, int every)
{
    BattleTask *t = &D_80162978[battle_task_start(battle_hit_list_task)];

    t->hits.bit = 0;
    t->hits.every = every;
    t->hits.start = start;
}

int battle_rgb_div(int rgb, int d)
{
    return ((rgb & 0xFF0000) / d & 0xFF0000) | ((rgb & 0xFF00) / d & 0xFF00) | ((rgb & 0xFF) / d & 0xFF);
}

void battle_trail_segment(void)
{
    BattleTask *t = &D_801621F0[D_801590D4];
    BattleTask *next = t->seg.next;
    POLY_G4 *p;
    long z, depth, flag;
    int rgb;

    if (next) {
        p = ((POLY_G4 *)D_80163C74);
        SetRotMatrix(&D_800FA63C.m);
        SetTransMatrix(&D_800FA63C.m);
        z = RotAverage4(&t->seg.a, &t->seg.b, &next->seg.a, &next->seg.b, (long *)&p->x0, (long *)&p->x1,
                        (long *)&p->x2, (long *)&p->x3, &depth, &flag);
        if (!(flag & 0x60000)) {
            p->tag = 0x08000000;
            *(int *)&p->r0 = *(int *)&p->r1 = t->seg.rgb;
            *(int *)&p->r2 = *(int *)&p->r3 = next->seg.rgb;
            AddPrim(&D_801517C0->ot[z >> 2], p);
            D_80163C74 = p + 1;
        }
    }
    if (D_80062D98)
        return;
    if (!(t->seg.rgb & 0xFFFFFF))
        t->seg.state = -1;
    rgb = t->seg.rgb & 0xFFFFFF;
    rgb -= t->seg.fade;
    if (rgb < 0)
        rgb = 0;
    t->seg.rgb = rgb | 0x3A000000;
    t->seg.a.vx += (t->seg.b.vx - t->seg.a.vx) >> 3;
    t->seg.a.vy += (t->seg.b.vy - t->seg.a.vy) >> 3;
    t->seg.a.vz += (t->seg.b.vz - t->seg.a.vz) >> 3;
}

void battle_trail_task(void)
{
    MATRIX *m = (MATRIX *)0x1F800000;
    VECTOR *v = (VECTOR *)0x1F800020;
    SVECTOR *a = (SVECTOR *)0x1F800030; /* the bone's place, a[1] the point `length` along it */
    SVECTOR *b;
    BattleTask *effects = D_801621F0;
    BattleTask *t = &effects[D_801590D4];
    BattleTask *seg;
    long flag;
    int i;

    if (D_80062D98)
        return;
    VIEW(battle_matrix_relative, void (*)(MATRIX *, int, MATRIX *))(&D_800FA63C.m, (MATRIX *)t->trail.bone, m);
    SetRotMatrix(m);
    SetTransMatrix(m);
    a[1].vx = 0;
    a[1].vy = 0;
    a->vx = m->t[0];
    a->vy = m->t[1];
    a->vz = m->t[2];
    a[1].vz = t->trail.length;
    b = &a[1];
    RotTrans(b, v, &flag);
    b->vx = v->vx;
    b->vy = v->vy;
    b->vz = v->vz;
    if (!t->trail.smooth && t->trail.frame >= 2) {
        seg = &effects[battle_task60_start(battle_trail_segment)];
        i = D_800F10E8;
        seg->seg.a.vx = (a->vx - D_800F4E6C[i].a.vx) / 4 + D_800F4E6C[i ^ 1].a.vx;
        seg->seg.a.vy = (a->vy - D_800F4E6C[i].a.vy) / 4 + D_800F4E6C[i ^ 1].a.vy;
        seg->seg.a.vz = (a->vz - D_800F4E6C[i].a.vz) / 4 + D_800F4E6C[i ^ 1].a.vz;
        seg->seg.b.vx = (b->vx - D_800F4E6C[i].b.vx) / 4 + D_800F4E6C[i ^ 1].b.vx;
        seg->seg.b.vy = (b->vy - D_800F4E6C[i].b.vy) / 4 + D_800F4E6C[i ^ 1].b.vy;
        seg->seg.b.vz = (b->vz - D_800F4E6C[i].b.vz) / 4 + D_800F4E6C[i ^ 1].b.vz;
        seg->seg.rgb = t->trail.rgb;
        seg->seg.fade = t->trail.fade;
        seg->seg.next = 0;
        if (t->trail.last)
            t->trail.last->seg.next = seg;
        t->trail.last = seg;
    }
    seg = &D_801621F0[battle_task60_start(battle_trail_segment)];
    seg->seg.a = *a;
    seg->seg.b = a[1];
    D_800F4E6C[D_800F10E8].a = *a;
    D_800F4E6C[D_800F10E8].b = a[1];
    seg->seg.rgb = t->trail.rgb;
    seg->seg.fade = t->trail.fade;
    seg->seg.next = 0;
    D_800F10E8 ^= 1;
    if (t->trail.last)
        t->trail.last->seg.next = seg;
    t->trail.last = seg;
    if (++t->trail.frame >= t->trail.frames)
        t->trail.smooth = -1;
}

void battle_trail(int bone, int length, unsigned int rgb, int fade, int frames)
{
    BattleTask *t = &D_801621F0[battle_task60_start(battle_trail_task)];

    t->trail.smooth = rgb >> 24;
    t->trail.bone = bone;
    t->trail.length = -length;
    t->trail.last = 0;
    t->trail.rgb = (rgb & 0xFFFFFF) | 0x3A000000;
    t->trail.fade = battle_rgb_div(rgb, fade);
    t->trail.frames = frames;
}

#ifdef NON_MATCHING
/* Hand-written in the game (no compiler output looks like it): this C does the same work. */
POLY_FT4 *battle_draw_sprite(BattleSprite *s, unsigned int *ot, int shift, POLY_FT4 *p)
{
    unsigned int uvwh = s->uvwh, wh;
    int xy = (s->xy & 0x1FFF1FFF) << 3;
    int w = (uvwh & 0xFF0000) >> 13;
    int h = (uvwh & 0xFF000000) >> 5;
    int z, xy0, xy1, xy2;

    gte_mtc2(0, xy);
    gte_mtc2(1, 0);
    gte_mtc2(2, xy + w);
    gte_mtc2(3, 0);
    gte_mtc2(4, xy + h);
    gte_mtc2(5, 0);
    gte_rtpt();
    z = gte_cfc2(7);
    if (z <= 0)
        return p;
    ot += z >> (16 - shift);
    p->tag = (*ot & 0xFFFFFF) | 0x09000000;
    *ot = (unsigned int)p & 0xFFFFFF;
    xy0 = gte_mfc2(12);
    xy1 = gte_mfc2(13);
    xy2 = gte_mfc2(14);
    if (xy0 == xy1)
        xy1++;
    if (xy0 == xy2)
        xy2 += 0x10000;
    *(int *)&p->x0 = xy0;
    *(int *)&p->x1 = xy1;
    *(int *)&p->x2 = xy2;
    gte_mtc2(0, xy + w + h);
    gte_mtc2(1, 0);
    gte_rtps();
    *(int *)&p->x3 = gte_mfc2(14);
    wh = uvwh >> 16;
    *(unsigned short *)&p->u0 = uvwh;
    *(unsigned short *)&p->u1 = uvwh + (wh & 0xFF);
    *(unsigned short *)&p->u2 = uvwh + (wh & 0xFF00);
    *(unsigned short *)&p->u3 = uvwh + wh;
    *(unsigned int *)&p->r0 = s->rgbc;
    p->tpage = s->tpage_clut;
    p->clut = s->tpage_clut >> 16;
    return p + 1;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_draw_sprite);
#endif

void battle_draw_mirrored(void *model, int xA)
{
    BattleDraw *d = &D_800F14D0;

    d->model = model;
    D_800F14D0.shade = xA;
    SetFarColor(0, 0, 0);
    PushMatrix();
    D_80163C74 = battle_draw_part(d, D_801517C0->ot, 12, D_80163C74);
    PopMatrix();
    PushMatrix();
    D_800F14D0.flags |= 1;
    D_80163C74 = battle_draw_part(d, D_801517C0->ot, 12, D_80163C74);
    PopMatrix();
    PushMatrix();
    D_800F14D0.flags |= 2;
    D_80163C74 = battle_draw_part(d, D_801517C0->ot, 12, D_80163C74);
    PopMatrix();
    D_800F14D0.flags &= ~1;
    D_80163C74 = battle_draw_part(d, D_801517C0->ot, 12, D_80163C74);
    D_800F14D0.flags &= ~2;
}

void battle_actor_model_task(void)
{
    BattleTask *t = &D_801621F0[D_801590D4];
    BattleModel *a;
    SVECTOR at;
    MATRIX m;
    VECTOR scale;
    int frame;
    short fade;

    a = &D_801518E4[t->model.actor];
    RotMatrixYXZ(&a->node.rot, &m);
    scale.vx = scale.vy = scale.vz = a->scale;
    ScaleMatrix(&m, &scale);
    battle_bone_position(t->model.actor, a->bone[0], &at);
    at.vx -= rsin(a->node.rot.vy) * (a->size + 100) >> 12;
    at.vz -= rcos(a->node.rot.vy) * (a->size + 100) >> 12;
    m.t[0] = at.vx * a->scale >> 12;
    m.t[1] = at.vy * a->scale >> 12;
    m.t[2] = at.vz * a->scale >> 12;
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    frame = t->model.frame;
    if (frame < 4)
        fade = 0x1000 - (frame << 12) / 4;
    else if ((frame -= 4) < 8)
        fade = 0;
    else if ((frame -= 8) < 4)
        fade = (frame << 12) / 4;
    else {
        t->model.state = -1;
        return;
    }
    if (!D_80062D98)
        t->model.frame++;
    VIEW(battle_draw_mirrored, void (*)(void *, short))(t->model.model, fade);
}

void battle_actor_model(int actor, int kind)
{
    void *models[3] = {D_800F10EC, D_800F11E8, D_800F1304};
    BattleTask *t = &D_801621F0[battle_task60_start(battle_actor_model_task)];

    t->model.actor = actor;
    t->model.model = models[kind];
}

void battle_actor_model0(int actor)
{
    D_800F14D0.flags = 0x88;
    battle_actor_model(actor, 0);
}

void battle_actor_model1(int actor)
{
    D_800F14D0.flags = 0xA8;
    battle_actor_model(actor, 1);
}

void battle_actor_model2(int actor)
{
    D_800F14D0.flags = 0x88;
    battle_actor_model(actor, 2);
}

void battle_draw_mirrored4(MATRIX *m)
{
    SetFarColor(0, 0, 0);
    SetRotMatrix(m);
    SetTransMatrix(m);
    D_800F1698.flags &= ~5;
    D_80163C74 = battle_draw_part(&D_800F1698, D_801517C0->ot, 12, D_80163C74);
    SetRotMatrix(m);
    D_800F1698.flags |= 1;
    D_80163C74 = battle_draw_part(&D_800F1698, D_801517C0->ot, 12, D_80163C74);
    SetRotMatrix(m);
    D_800F1698.flags |= 4;
    D_80163C74 = battle_draw_part(&D_800F1698, D_801517C0->ot, 12, D_80163C74);
    SetRotMatrix(m);
    D_800F1698.flags &= ~1;
    D_80163C74 = battle_draw_part(&D_800F1698, D_801517C0->ot, 12, D_80163C74);
    D_800F1698.uv = 0;
    D_800F1698.clut = 0;
}

void battle_floor_effect0(void)
{
    BattleTask *t = &D_801621F0[D_801590D4];

    D_800F16A8.m[1][1] = rsin(t->at.frame << 7) + 0x1000;
    D_800F16A8.m[0][0] = D_800F16A8.m[2][2] = t->at.frame * 1024;
    if (t->at.frame < 8)
        D_800F1698.shade = 0;
    else
        D_800F1698.shade = (t->at.frame - 8) * 512;
    D_800F16A8.t[0] = t->at.x;
    D_800F16A8.t[1] = 0;
    D_800F16A8.t[2] = t->at.z;
    CompMatrix(&D_800FA63C.m, &D_800F16A8, D_800F16C8);
    D_800F1698.model = D_800F15AC;
    battle_draw_mirrored4(D_800F16C8);
    if (!D_80062D98 && ++t->at.frame == 16)
        t->at.state = -1;
}

void battle_floor_effect1(void)
{
    BattleTask *t = &D_801621F0[D_801590D4];

    D_800F16CC.m[0][0] = D_800F16CC.m[2][2] = t->at.frame * 1536;
    if (t->at.frame < 8) {
        D_800F16CC.m[1][1] = t->at.frame * 3072;
        D_800F1698.shade = 0;
    } else if (t->at.frame < 16) {
        D_800F16CC.m[1][1] = 0x6000;
        D_800F1698.shade = (t->at.frame - 8) << 9;
    }
    D_800F16CC.t[0] = t->at.x;
    D_800F16CC.t[1] = 0;
    D_800F16CC.t[2] = t->at.z;
    CompMatrix(&D_800FA63C.m, &D_800F16CC, D_800F16EC);
    D_800F1698.model = D_800F14E0;
    battle_draw_mirrored4(D_800F16EC);
    if (!D_80062D98 && ++t->at.frame == 16)
        t->at.state = -1;
}

void battle_floor_effect2(void)
{
    BattleTask *t = &D_801621F0[D_801590D4];

    D_800F16F0.m[1][1] = rsin((14 - t->at.frame) * 128) + 0x1000;
    D_800F16F0.m[0][0] = D_800F16F0.m[2][2] = (14 - t->at.frame) * 1024;
    if (t->at.frame < 8)
        D_800F1698.shade = -(t->at.frame * 4096) / 8 + 0x1000;
    else
        D_800F1698.shade = (t->at.frame - 8) * 512;
    D_800F16F0.t[0] = t->at.x;
    D_800F16F0.t[1] = 0;
    D_800F16F0.t[2] = t->at.z;
    CompMatrix(&D_800FA63C.m, &D_800F16F0, D_800F1710);
    D_800F1698.model = D_800F15AC;
    D_800F1698.clut = D_800F1698.uv = 0x80;
    battle_draw_mirrored4(D_800F1710);
    if (!D_80062D98 && ++t->at.frame == 16)
        t->at.state = -1;
}

void battle_spark_task(void)
{
    BattleTask *t = &D_801621F0[D_801590D4];
    VECTOR v;
    long flag;
    MATRIX *m;
    int s, wobble;

    s = 0x1000 - (t->spark.frame << 12) / 8;
    wobble = rsin(s / 2);
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    RotTrans(&t->spark.pos, &v, &flag);
    m = VIEW(battle_place_scaled, MATRIX * (*)(SVECTOR *, short, int))(&t->spark.pos, (-(s * 1280) >> 12) + 0xA00, (0x200 - v.vz) * s >> 12);
    m->t[0] += (t->spark.dx * s >> 12) + (t->spark.wx * wobble >> 11);
    m->t[1] += (t->spark.dy * s >> 12) + (t->spark.wy * wobble >> 11);
    SetTransMatrix(m);
    D_800F1714.clut = D_800F1720[t->spark.state];
    D_80163C74 = battle_draw_sprite_set(&D_800F1714, D_801517C0->ot, 12, D_80163C74);
    if (!D_80062D98 && ++t->spark.frame >= 8)
        t->spark.state = -1;
}

void battle_sparks_task(void)
{
    BattleTask *effects = D_801621F0;
    BattleTask *t = &effects[D_801590D4];
    BattleTask *p;
    int n; /* never set: the game adds whatever its register held */
    int a;
    MATRIX unused_m; /* unused, but the game's frame has 0x50 bytes of locals */
    VECTOR unused_v[3];

    if (D_80062D98)
        return;
#ifdef NATIVE
    n = 0; /* the PC has no such register: a stack word could make the state negative */
#endif
    p = &effects[battle_task60_start(battle_spark_task)];
    p->spark.state = (t->spark.frame + n) % 5;
    p->spark.pos = t->spark.pos;
    a = rand() & 0xFFF;
    p->spark.dx = rsin(a) * 200 >> 12;
    p->spark.dy = rcos(a) * 200 >> 12;
    p->spark.wx = p->spark.dy;
    p->spark.wy = -p->spark.dx;
    if (++t->spark.frame >= 23)
        t->spark.state = -1;
}

void battle_floor_repeat_task(void)
{
    BattleTask *effects = D_801621F0;
    BattleTask *t = &effects[D_801590D4];

    if (D_80062D98)
        return;
    if (!(t->spawn.frame & 3))
        effects[battle_task60_start(t->spawn.fn)].spawn.pos = t->spawn.pos;
    if (++t->spawn.frame == 13)
        t->spawn.state = -1;
}

#ifdef NON_MATCHING
/* `sll v0,v0,5` scheduled after the array base's lui/addiu instead of before. */
void battle_floor_effect(int actor, int kind)
{
    BattleTask *effects;
    BattleTask *t = &(effects = D_801621F0)[battle_task60_start(battle_floor_repeat_task)];

    battle_bone_position(actor, D_801518E4[actor].bone[0], &t->spawn.pos);
    switch (kind) {
    case 0:
        t->spawn.fn = battle_floor_effect0;
        break;
    case 1:
        t->spawn.fn = battle_floor_effect1;
        break;
    case 2:
        t->spawn.fn = battle_floor_effect2;
        break;
    case 3:
        t->spawn.fn = battle_floor_effect0;
        effects[battle_task60_start(battle_sparks_task)].spawn.pos = t->spawn.pos;
        break;
    }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_floor_effect);
#endif

void battle_flash_task(void)
{
    BattleTask *t = &D_801621F0[D_801590D4];

    if (D_80062D98)
        return;
    if (!t->spawn.frame)
        battle_fade_in(1);
    if (t->spawn.frame == 2) {
        battle_fade_out(1);
        t->spawn.state = -1;
    }
    t->spawn.frame++;
}

void battle_flash(void)
{
    battle_task_start(battle_flash_task);
}

void battle_debris_task(void)
{
    BattleTask *t = &D_801621F0[D_801590D4];
    MATRIX m;
    SVECTOR rot;

    rot.vz = 0;
    rot.vx = 0;
    rot.vy = t->debris.ry;
    RotMatrixYXZ(&rot, &m);
    m.t[0] = t->debris.pos.vx;
    m.t[1] = t->debris.pos.vy;
    m.t[2] = t->debris.pos.vz;
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    D_80163C74 = battle_draw_part(&D_800F1904, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    t->debris.pos.vx += t->debris.vel.vx;
    t->debris.pos.vy += t->debris.vel.vy;
    t->debris.pos.vz += t->debris.vel.vz;
    t->debris.vel.vy += 30;
    if (t->debris.pos.vy < 0)
        return;
    t->debris.vel.vy = (-t->debris.vel.vy >> 2) - (rand() & 0x1F);
    t->debris.pos.vy = -t->debris.pos.vy >> 2;
    t->debris.vel.vx = (t->debris.vel.vx >> 2) + (rand() & 0x1F) - 16;
    t->debris.vel.vz = (t->debris.vel.vz >> 2) + (rand() & 0x1F) - 16;
    if (++t->debris.state == 2)
        t->debris.state = -1;
    VIEW(battle_start_sprite, void (*)(SVECTOR *, int, int))(&t->debris.pos, 0x200, 0x400);
}

void battle_splash_task(void)
{
    BattleTask *t = &D_801621F0[D_801590D4];
    MATRIX m;
    POLY_FT4 *p;
    long z, depth, flag;

    D_800F1954.vy = rand() & 0x3FF;
    RotMatrixYXZ(&D_800F1954, &D_800F1934);
    D_800F1934.t[0] = t->debris.pos.vx;
    D_800F1934.t[2] = t->debris.pos.vz;
    CompMatrix(&D_800FA63C.m, &D_800F1934, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    p = ((POLY_FT4 *)D_80163C74);
    z = RotAverage4(&D_800F1914, &D_800F191C, &D_800F1924, &D_800F192C, (long *)&p->x0, (long *)&p->x1,
                    (long *)&p->x2, (long *)&p->x3, &depth, &flag);
    if (z > 0) {
        p->tag = 0x09000000;
        if (!t->debris.state)
            *(int *)&p->r0 = 0x2E808080;
        else
            *(int *)&p->r0 = 0x2E202020;
        p->clut = 0x78C7;
        p->tpage = 0x3A;
        *(short *)&p->u0 = -0x4000; /* the texture from (0, 0xC0) to (0x3F, 0xFF), as halfwords */
        *(short *)&p->u1 = -0x3FC1;
        *(short *)&p->u2 = -0x100;
        *(short *)&p->u3 = -0xC1;
        AddPrim(&D_801517C0->ot[z >> 2], p);
        D_80163C74 = p + 1;
    }
    t->debris.state = -1;
}

void battle_splash(SVECTOR *pos)
{
    BattleTask *t = &D_801621F0[battle_task60_start(battle_splash_task)];

    t->debris.pos = *pos;
    t->debris.state = 1;
}

void battle_weapon_flash_task(void)
{
    BattleTask *t = &D_801621F0[D_801590D4];
    BattleTask *p;
    MATRIX m;

    if (!D_80062D98 && t->rocks.frame) {
        t->rocks.state = -1;
        return;
    }
    D_800F195C.t[2] = -t->rocks.y;
    CompMatrix(t->rocks.bone, &D_800F195C, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    D_80163C74 = battle_draw_part(&D_800F197C, D_801517C0->ot, 12, D_80163C74);
    if (D_80062D98)
        return;
    p = &D_801621F0[battle_task60_start(battle_splash_task)];
    p->debris.pos.vx = m.t[0] - D_800FA63C.m.t[0];
    p->debris.pos.vy = m.t[1] - D_800FA63C.m.t[1];
    p->debris.pos.vz = m.t[2] - D_800FA63C.m.t[2];
    TransposeMatrix(&D_800FA63C.m, &m);
    ApplyMatrixSV(&m, &p->debris.pos, &p->debris.pos);
    p->debris.state = 0;
    t->rocks.frame++;
}

void battle_weapon_rocks_task(void)
{
    BattleTask *effects = D_801621F0;
    BattleTask *t = &effects[D_801590D4];
    BattleTask *p;
    MATRIX m;
    SVECTOR v;
    int f;

    if (D_80062D98)
        return;
    f = t->rocks.frame;
    if (f >= t->rocks.start) {
        f -= t->rocks.start;
        if (f < (short)(t->rocks.count & ~0x80)) {
            if (!(f & 1)) {
                p = &effects[battle_task60_start(battle_weapon_flash_task)];
                p->rocks.actor = t->rocks.actor;
                p->rocks.x4 = t->rocks.x4;
                p->rocks.bone = t->rocks.bone;
                p->rocks.y = t->rocks.y;
                if (!(t->rocks.count & 0x80)) {
                    p = &effects[battle_task60_start(battle_debris_task)];
                    battle_matrix_position(t->rocks.bone, &p->debris.pos);
                    v.vx = -60 - (rand() & 0xF);
                    v.vy = (rand() & 0x1F) - 150;
                    v.vz = (rand() & 0xF) + 20;
                    RotMatrixYXZ(&D_801518E4[t->rocks.actor].node.rot, &m);
                    ApplyMatrixSV(&m, &v, &p->debris.vel);
                    p->debris.actor = t->rocks.actor;
                    p->debris.state = 0;
                    p->debris.ry = D_801518E4[t->rocks.actor].node.rot.vy;
                    VIEW(battle_start_sprite, void (*)(SVECTOR *, int, int))(&p->debris.pos, 0x400, 0x800);
                }
            }
        } else
            t->rocks.state = -1;
    }
    t->rocks.frame++;
}

void battle_weapon_rocks(int x4, int actor, MATRIX *bone, int y, int start, int count)
{
    BattleTask *t = &D_801621F0[battle_task60_start(battle_weapon_rocks_task)];

    t->rocks.x4 = x4;
    t->rocks.actor = actor;
    t->rocks.bone = bone;
    t->rocks.y = y;
    t->rocks.start = start;
    t->rocks.count = count;
}

void battle_weapon_rocks1(int x4, int actor, int start, int count)
{
    battle_weapon_rocks(x4, actor, &D_801518E4[actor].bones[D_801518E4[actor].bone[6 + (0)]].m, D_801518E4[actor].x1A[0], start,
                 count);
}

void battle_weapon_rocks2(int x4, int actor, int start, int count)
{
    battle_weapon_rocks(x4, actor, &D_801518E4[actor].bones[D_801518E4[actor].bone[6 + (1)]].m, D_801518E4[actor].x1A[1], start,
                 count);
}

void battle_weapon_rocks_both(int x4, int actor, int start, int count)
{
    battle_weapon_rocks(x4, actor, &D_801518E4[actor].bones[D_801518E4[actor].bone[6 + (0)]].m, D_801518E4[actor].x1A[0], start,
                 count);
    battle_weapon_rocks(x4, actor, &D_801518E4[actor].bones[D_801518E4[actor].bone[6 + (1)]].m, D_801518E4[actor].x1A[1], start,
                 count);
}

#ifdef NON_MATCHING
/* Hand-written in the game (no compiler output looks like it): this C does the same work. */
void *battle_draw_shards(BattleShards *s, unsigned int *ot, int shift, void *packet)
{
    unsigned int flags = s->flags;
    unsigned int uv = s->uv, rgb = s->rgb, tpage = s->tpage, clut = s->clut << 16;
    int(*off)[2] = s->offsets;
    unsigned char *verts = s->data + 4;
    unsigned char *polys = verts + *(int *)s->data;
    unsigned int *v, uv0, uv1, uv2, uv3, hi, c, xy0, xy1, xy2, xy3;
    int n, attr, z;
    BattleTri *t;
    BattleQuad *q;
    POLY_FT3 *p3;
    POLY_FT4 *p4;

    if (!(flags & 0x80)) {
        c = rgb << 8;
        rgb |= c;
        rgb |= c << 8;
    }
    shift = 14 - shift;
    rgb |= (flags & 8) << 22;
    if (!(flags & 0x40))
        tpage += ((short *)polys)[1] & 0x19F;
    n = ((short *)polys)[0];
    t = (BattleTri *)(polys + 4);
    for (; n > 0; n--, t++, off++) {
        v = (unsigned int *)(verts + t->v[0]);
        gte_mtc2(0, v[0] + (*off)[0]);
        gte_mtc2(1, v[1] + (*off)[1]);
        v = (unsigned int *)(verts + t->v[1]);
        gte_mtc2(2, v[0] + (*off)[0]);
        gte_mtc2(3, v[1] + (*off)[1]);
        v = (unsigned int *)(verts + t->v[2]);
        gte_mtc2(4, v[0] + (*off)[0]);
        gte_mtc2(5, v[1] + (*off)[1]);
        gte_rtpt();
        if (gte_cfc2(31) & 0x60000)
            continue;
        gte_nclip();
        if (!(flags & 0x20) && gte_mfc2(24) <= 0)
            continue;
        xy0 = gte_mfc2(12);
        xy1 = gte_mfc2(13);
        xy2 = gte_mfc2(14);
        if (!battle_offscreen_tri(xy0, xy1, xy2))
            continue;
        p3 = packet;
        *(int *)&p3->x0 = xy0;
        *(int *)&p3->x1 = xy1;
        *(int *)&p3->x2 = xy2;
        gte_avsz3();
        z = gte_mfc2(7) >> shift;
        p3->tag = (ot[z] & 0xFFFFFF) | 0x07000000;
        ot[z] = (unsigned int)p3 & 0xFFFFFF;
        uv0 = t->uv0 + clut + uv;
        uv1 = t->uv1 + uv;
        uv2 = t->uv2 + uv;
        if (flags & 0x200) {
            uv0 ^= 0xFF00;
            uv1 ^= 0xFF00;
            uv2 ^= 0xFF00;
        }
        *(unsigned int *)&p3->u0 = uv0;
        *(unsigned short *)&p3->u1 = uv1;
        *(unsigned short *)&p3->u2 = uv2;
        attr = t->attr;
        hi = 0;
        if (flags & 0x40)
            p3->tpage = (((unsigned int)attr >> 8) & 0x19F) + tpage;
        else {
            p3->tpage = tpage;
            if (flags & 0x100)
                hi = (attr & 0xFF00) << 16;
        }
        if (!(flags & 0x80))
            c = 0x24000000 | rgb;
        else {
            c = (rgb & 0xFF000000) | 0x24000000 | (attr & 0xFF) | (attr & 0xFF) << 8 | (attr & 0xFF) << 16;
            if (!(flags & 0x10) && (rgb & 0xFFFF)) {
                gte_mtc2(8, rgb & 0xFFFF);
                gte_mtc2(6, c);
                gte_dpcs();
                c = gte_mfc2(22) | rgb >> 16 << 16;
            }
        }
        *(unsigned int *)&p3->r0 = c | hi;
        packet = p3 + 1;
    }
    n = *(int *)t;
    q = (BattleQuad *)((int *)t + 1);
    for (; n > 0; n--, q++, off++) {
        v = (unsigned int *)(verts + q->v[0]);
        gte_mtc2(0, v[0] + (*off)[0]);
        gte_mtc2(1, v[1] + (*off)[1]);
        v = (unsigned int *)(verts + q->v[1]);
        gte_mtc2(2, v[0] + (*off)[0]);
        gte_mtc2(3, v[1] + (*off)[1]);
        v = (unsigned int *)(verts + q->v[2]);
        gte_mtc2(4, v[0] + (*off)[0]);
        gte_mtc2(5, v[1] + (*off)[1]);
        gte_rtpt();
        if (gte_cfc2(31) & 0x60000)
            continue;
        gte_nclip();
        if (!(flags & 0x20) && gte_mfc2(24) < 0) /* unlike a triangle, a quad seen edge on is kept */
            continue;
        v = (unsigned int *)(verts + q->v[3]);
        gte_mtc2(0, v[0] + (*off)[0]);
        gte_mtc2(1, v[1] + (*off)[1]);
        xy0 = gte_mfc2(12);
        xy1 = gte_mfc2(13);
        xy2 = gte_mfc2(14);
        gte_rtps();
        xy3 = gte_mfc2(14);
        if (!battle_offscreen_quad(xy0, xy1, xy2, xy3))
            continue;
        p4 = packet;
        *(int *)&p4->x0 = xy0;
        *(int *)&p4->x1 = xy1;
        *(int *)&p4->x2 = xy2;
        *(int *)&p4->x3 = xy3;
        gte_avsz4();
        z = gte_mfc2(7) >> shift;
        p4->tag = (ot[z] & 0xFFFFFF) | 0x09000000;
        ot[z] = (unsigned int)p4 & 0xFFFFFF;
        uv0 = q->uv0 + clut + uv;
        uv1 = q->uv1 + uv;
        uv2 = q->uv2 + uv;
        uv3 = q->uv3 + uv;
        if (flags & 0x200) {
            uv0 ^= 0xFF00;
            uv1 ^= 0xFF00;
            uv2 ^= 0xFF00;
            uv3 ^= 0xFF00;
        }
        *(unsigned int *)&p4->u0 = uv0;
        *(unsigned short *)&p4->u1 = uv1;
        *(unsigned short *)&p4->u2 = uv2;
        *(unsigned short *)&p4->u3 = uv3;
        attr = q->attr;
        hi = 0;
        if (flags & 0x40)
            p4->tpage = (((unsigned int)attr >> 8) & 0x19F) + tpage;
        else {
            p4->tpage = tpage;
            if (flags & 0x100)
                hi = (attr & 0xFF00) << 16;
        }
        if (!(flags & 0x80))
            c = 0x2C000000 | rgb;
        else {
            c = (rgb & 0xFF000000) | 0x2C000000 | (attr & 0xFF) | (attr & 0xFF) << 8 | (attr & 0xFF) << 16;
            if (!(flags & 0x10) && (rgb & 0xFFFF)) {
                gte_mtc2(8, rgb & 0xFFFF);
                gte_mtc2(6, c);
                gte_dpcs();
                c = gte_mfc2(22) | uv >> 16 << 16; /* the game takes uv's high half here (always 0), not rgb's */
            }
        }
        *(unsigned int *)&p4->r0 = c | hi;
        packet = p4 + 1;
    }
    return packet;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_draw_shards);
#endif

#ifdef NON_MATCHING
/* Hand-written in the game (no compiler output looks like it): this C does the same work. */
int battle_offscreen_tri(int xy0, int xy1, int xy2)
{
    if ((short)xy0 >= 0) {
        if ((short)xy0 >= 320 && (short)xy1 >= 320 && (short)xy2 >= 320)
            return 0;
    } else if ((short)xy1 < 0 && (short)xy2 < 0)
        return 0;
    if (xy0 >= 0)
        return xy0 < 0xA60000 || xy1 < 0xA60000 || xy2 < 0xA60000;
    return xy1 >= 0 || xy2 >= 0;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_offscreen_tri);
#endif

#ifdef NON_MATCHING
/* Hand-written in the game (no compiler output looks like it): this C does the same work. */
int battle_offscreen_quad(int xy0, int xy1, int xy2, int xy3)
{
    if ((short)xy0 >= 0) {
        if ((short)xy0 >= 320 && (short)xy1 >= 320 && (short)xy2 >= 320 && (short)xy3 >= 320)
            return 0;
    } else if ((short)xy1 < 0 && (short)xy2 < 0 && (short)xy3 < 0)
        return 0;
    if (xy0 >= 0)
        return xy0 < 0xA60000 || xy1 < 0xA60000 || xy2 < 0xA60000 || xy3 < 0xA60000;
    return xy1 >= 0 || xy2 >= 0 || xy3 >= 0;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_scene", battle_offscreen_quad);
#endif

void battle_copy_matrix(MATRIX *dst, MATRIX *src)
{
    dst->m[0][0] = src->m[0][0];
    dst->m[1][0] = src->m[1][0];
    dst->m[2][0] = src->m[2][0];
    dst->m[0][1] = src->m[0][1];
    dst->m[1][1] = src->m[1][1];
    dst->m[2][1] = src->m[2][1];
    dst->m[0][2] = src->m[0][2];
    dst->m[1][2] = src->m[1][2];
    dst->m[2][2] = src->m[2][2];
    dst->t[0] = src->t[0];
    dst->t[1] = src->t[1];
    dst->t[2] = src->t[2];
}

