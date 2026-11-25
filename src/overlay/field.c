/* FIELD/FIELD.BIN, the field engine: 0x800A1368-0x800DA5B8 (its data follows to 0x800E0748, then bss). One object:
 * GCC 2.6.3 -O2 -G0 (no -fforce-addr: a global used twice is reached by %hi/%lo at each use), ASPSX 2.21 with its
 * divide checks (an indexed global load becomes `addiu $at, %lo` and a load at 0). Its jump tables sit at 0 or 4 mod 8
 * by stretches of the rodata (the Makefile's JTBL_ALIGN). */

#include "common.h"
#include "main.h"
#include "prims.h"
#include "sound.h"
#include "gte.h"

/* The exe's functions the field calls (libgte, libgpu, the CD layer, the menus' party code). */
int VSync(int mode);
int rsin(int a);
int rcos(int a);
int SquareRoot0(int a);
int SquareRoot12(int a);
int VectorNormal(VECTOR *v0, VECTOR *v1);
int VectorNormalSS(SVECTOR *v0, SVECTOR *v1);
void OuterProduct0(VECTOR *v0, VECTOR *v1, VECTOR *v2);
MATRIX *TransposeMatrix(MATRIX *m0, MATRIX *m1);
void PushMatrix(void);
void PopMatrix(void);
void SetRotMatrix(MATRIX *m);
void SetTransMatrix(MATRIX *m);
void SetGeomOffset(int x, int y);
void SetGeomScreen(int h);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
void SetDispMask(int mask);
void PutDrawEnv(DRAWENV *env);
int LoadTPage(unsigned int *pix, int tp, int abr, int x, int y, int w, int h);
void SetSprt(void *p);
void SetSprt16(void *p);
int func_80043CC0(void);                                                /* GetGraphType */
void func_80043814(DRAWENV *env, int x, int y, int w, int h);          /* SetDefDrawEnv */
void func_80043938(int mode);
void func_80044000(RECT *r, void *p);                                   /* LoadImage */
void func_80044064(RECT *r, void *p);                                   /* StoreImage */
void func_8004418C(unsigned int *ot, int n);                            /* ClearOTag */
void func_80044244(unsigned int *ot, int n);                            /* ClearOTagR */
void func_8004433C(unsigned int *ot);                                   /* DrawOTag */
void func_800444AC(DISPENV *env);                                       /* PutDispEnv */
void func_80044A68(DR_MODE *p, int dfe, int dtd, int tpage, RECT *tw); /* SetDrawMode */
void func_80044AC0(DR_ENV *dr, DRAWENV *env);                          /* SetDrawEnv */
void *memcpy(void *dst, const void *src, unsigned long n);
void SystemError(int c, int code);
int cd_read_lzs(unsigned int lba, unsigned int size, void *dest, void (*callback)(void));
void cd_cancel(void);
void lzs_decode(void *src, void *dest);
void copy_frame(void);
char *movie_open(char *buf, int id);
int movie_start(void);
void movie_stop(void);
void play_effect_alone(unsigned short id);
void func_800128B8(void);
void func_800138EC(void);
unsigned int func_8001C808(void); /* the pads' buttons */
unsigned int func_8001C8D4(void);
struct Window; /* text_draw.c's */
void func_8001F1BC(struct Window *windows, int count, void *ot, int buf); /* text_draw.c's windows */
void func_80020058(int slot);
unsigned short func_80025288(unsigned short item);
unsigned short func_80025310(unsigned short item);
void func_80025380(unsigned short item);
int func_8002542C(int materia); /* adds a materia to the stock; -1 when it found room */
int func_80025648(int materia, int count); /* empty in this version */
int func_80025650(int materia, int count); /* empty in this version: the script gets whatever is in v0 */
unsigned char *func_800257CC(int id);      /* a character's name */
void func_80025800(int slot, int n);       /* a member's HP down by n */
void func_800258BC(int slot, int n);       /* HP up */
void func_80025988(int slot, int n);       /* MP down */
void func_80025A44(int slot, int n);       /* MP up */
unsigned int func_80025B10(unsigned int n); /* takes gil */
void func_80025B48(unsigned int n);         /* gives gil */
unsigned int func_80025B7C(void);           /* the gil */
void func_800262D8(void);
void func_80033A90(void);
/* menu.h's member_update takes an unsigned char, but the field passes the int (no andi), so menu.h isn't included. */
void member_update(int slot);
void party_effects_sum(void);
extern unsigned char D_80049208[12]; /* the window's four corner colours (as menu.h has it) */

typedef struct DVECTOR {
    short vx, vy;
} DVECTOR;

#define getTPage(tp, abr, x, y)                                                                                        \
    (func_80043CC0() == 1 || func_80043CC0() == 2                                                                      \
         ? (((tp) & 3) << 9) | (((abr) & 3) << 7) | (((y) & 0x300) >> 3) | (((x) & 0x3FF) >> 6)                        \
         : (((tp) & 3) << 7) | (((abr) & 3) << 5) | (((y) & 0x100) >> 4) | (((x) & 0x3FF) >> 6) | (((y) & 0x200) << 2))
#define getClut(x, y) (((y) << 6) | (((x) >> 4) & 0x3F))
#define setSemiTrans(p, abe) ((abe) ? setcode(p, (p)->code | 2) : setcode(p, (p)->code & ~2))

/* libgte's inline macros as the field has them: straight from a pointer's register (_r), single GTE moves and
 * commands; the NATIVE forms run them on the PC's GTE. */
#ifdef NATIVE
unsigned int gte_read_ctrl(int reg);
#define gte_mtc2(reg, v) gte_write(reg, (v))
#else
#define gte_mtc2(reg, v) __asm__ volatile("mtc2 %z0, $" #reg : : "rJ"(v))
#endif
#ifdef NATIVE
#define gte_SetRotMatrix_r(r) gte_SetRotMatrix(r)
#define gte_SetTransMatrix_r(r) gte_SetTransMatrix(r)
#define gte_ldv0_r(v) gte_ldv0(v)
#define gte_mfc2_nop(reg) ((int)gte_read(reg))
#define gte_rtps() gte_cmd(0x180001)
#define gte_gpl0() gte_cmd(0x1A0003E)
#define gte_op(cmd) gte_cmd((cmd) & 0x1FFFFFF)
#define gte_stlvnl_r(v) gte_stlvnl(v)
#define gte_stsv_r(v)                                                                                                  \
    (((short *)(v))[0] = gte_read(9), ((short *)(v))[1] = gte_read(10), ((short *)(v))[2] = gte_read(11))
#define gte_SetBackColor(r, g, b)                                                                                      \
    (gte_write_ctrl(13, (r) << 4), gte_write_ctrl(14, (g) << 4), gte_write_ctrl(15, (b) << 4))
#define gte_SetColorMatrix_r(r)                                                                                        \
    (gte_write_ctrl(16, ((unsigned int *)(r))[0]), gte_write_ctrl(17, ((unsigned int *)(r))[1]),                       \
     gte_write_ctrl(18, ((unsigned int *)(r))[2]), gte_write_ctrl(19, ((unsigned int *)(r))[3]),                       \
     gte_write_ctrl(20, ((unsigned int *)(r))[4]))
#define gte_SetLightMatrix_r(r)                                                                                        \
    (gte_write_ctrl(8, ((unsigned int *)(r))[0]), gte_write_ctrl(9, ((unsigned int *)(r))[1]),                         \
     gte_write_ctrl(10, ((unsigned int *)(r))[2]), gte_write_ctrl(11, ((unsigned int *)(r))[3]),                       \
     gte_write_ctrl(12, ((unsigned int *)(r))[4]))
#define gte_ldclmv_r(m) gte_ldclmv(m)
#define gte_ldlv0_r(v) gte_ldlv0(v)
#define gte_stclmv_r(m) gte_stclmv(m)
#define gte_stlvl_r(v) gte_stlvl(v)
#define gte_ldrgb_r(p) gte_write(6, *(unsigned int *)(p))
#define gte_nccs() gte_cmd(0x108041B)
#define gte_strgb(reg, p) (*(unsigned int *)(p) = gte_read(reg))
#define gte_ldir0(v) gte_write(8, (v))
#define gte_ldmac(r, g, b) (gte_write(25, (r)), gte_write(26, (g)), gte_write(27, (b)))
#define gte_SetRotTrans(r) (gte_SetRotMatrix(r), gte_SetTransMatrix(r))
#define gte_strgb2_r(p) (*(unsigned int *)(p) = gte_read(22))
#define gte_stsxy_r(p) (*(int *)(p) = gte_read(14))
#define gte_stsz_r(p) (*(int *)(p) = gte_read(19))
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
#define gte_mfc2_nop(reg)                                                                                              \
    ({                                                                                                                 \
        int _v;                                                                                                        \
        __asm__ volatile("mfc2 %0, $" #reg "\nnop" : "=r"(_v));                                                        \
        _v;                                                                                                            \
    })
#define gte_rtps() __asm__ volatile("nop\nnop\n.word 0x4A180001")
#define gte_gpl0() __asm__ volatile("nop\nnop\n.word 0x4BA0003E")
#define gte_op(cmd) __asm__ volatile("nop\nnop\n.word " #cmd)
#define gte_stlvnl_r(v) __asm__ volatile("swc2 $25, 0(%0)\nswc2 $26, 4(%0)\nswc2 $27, 8(%0)" : : "r"(v) : "memory")
#define gte_stsv_r(v)                                                                                                  \
    __asm__ volatile("mfc2 $12, $9\nmfc2 $13, $10\nmfc2 $14, $11\nsh $12, 0(%0)\nsh $13, 2(%0)\nsh $14, 4(%0)"        \
                     :                                                                                                 \
                     : "r"(v)                                                                                          \
                     : "$12", "$13", "$14", "memory")
#define gte_SetBackColor(r, g, b)                                                                                      \
    __asm__ volatile("sll $12, %0, 4\n"                                                                                \
                     "sll $13, %1, 4\n"                                                                                \
                     "sll $14, %2, 4\n"                                                                                \
                     "ctc2 $12, $13\n"                                                                                 \
                     "ctc2 $13, $14\n"                                                                                 \
                     "ctc2 $14, $15"                                                                                   \
                     :                                                                                                 \
                     : "r"(r), "r"(g), "r"(b)                                                                          \
                     : "$12", "$13", "$14")
#define gte_SetColorMatrix_r(r)                                                                                        \
    __asm__ volatile("lw $12, 0(%0)\n"                                                                                 \
                     "lw $13, 4(%0)\n"                                                                                 \
                     "ctc2 $12, $16\n"                                                                                 \
                     "ctc2 $13, $17\n"                                                                                 \
                     "lw $12, 8(%0)\n"                                                                                 \
                     "lw $13, 12(%0)\n"                                                                                \
                     "lw $14, 16(%0)\n"                                                                                \
                     "ctc2 $12, $18\n"                                                                                 \
                     "ctc2 $13, $19\n"                                                                                 \
                     "ctc2 $14, $20"                                                                                   \
                     :                                                                                                 \
                     : "r"(r)                                                                                          \
                     : "$12", "$13", "$14")
#define gte_SetLightMatrix_r(r)                                                                                        \
    __asm__ volatile("lw $12, 0(%0)\n"                                                                                 \
                     "lw $13, 4(%0)\n"                                                                                 \
                     "ctc2 $12, $8\n"                                                                                  \
                     "ctc2 $13, $9\n"                                                                                  \
                     "lw $12, 8(%0)\n"                                                                                 \
                     "lw $13, 12(%0)\n"                                                                                \
                     "lw $14, 16(%0)\n"                                                                                \
                     "ctc2 $12, $10\n"                                                                                 \
                     "ctc2 $13, $11\n"                                                                                 \
                     "ctc2 $14, $12"                                                                                   \
                     :                                                                                                 \
                     : "r"(r)                                                                                          \
                     : "$12", "$13", "$14")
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
#define gte_ldlv0_r(v)                                                                                                 \
    __asm__ volatile("lhu $13, 4(%0)\n"                                                                                \
                     "lhu $12, 0(%0)\n"                                                                                \
                     "sll $13, $13, 16\n"                                                                              \
                     "or $12, $12, $13\n"                                                                              \
                     "mtc2 $12, $0\n"                                                                                  \
                     "lwc2 $1, 8(%0)"                                                                                  \
                     :                                                                                                 \
                     : "r"(v)                                                                                          \
                     : "$12", "$13")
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
#define gte_stlvl_r(v) __asm__ volatile("swc2 $9, 0(%0)\nswc2 $10, 4(%0)\nswc2 $11, 8(%0)" : : "r"(v) : "memory")
#define gte_ldrgb_r(p) __asm__ volatile("lwc2 $6, 0(%0)" : : "r"(p))
#define gte_nccs() __asm__ volatile("nop\nnop\n.word 0x4B08041B")
#define gte_strgb(reg, p) __asm__ volatile("swc2 $" #reg ", 0(%0)" : : "r"(p) : "memory")
#define gte_ldir0(v) __asm__ volatile("mtc2 %0, $8" : : "r"(v))
#define gte_ldmac(r, g, b) __asm__ volatile("mtc2 %0, $25\nmtc2 %1, $26\nmtc2 %2, $27" : : "r"(r), "r"(g), "r"(b))
#define gte_SetRotTrans(r)                                                                                             \
    __asm__ volatile("lw $12, 0(%0)\n"                                                                                 \
                     "lw $13, 4(%0)\n"                                                                                 \
                     "ctc2 $12, $0\n"                                                                                  \
                     "ctc2 $13, $1\n"                                                                                  \
                     "lw $12, 8(%0)\n"                                                                                 \
                     "lw $13, 12(%0)\n"                                                                                \
                     "lw $14, 16(%0)\n"                                                                                \
                     "ctc2 $12, $2\n"                                                                                  \
                     "ctc2 $13, $3\n"                                                                                  \
                     "ctc2 $14, $4\n"                                                                                  \
                     "lw $12, 20(%0)\n"                                                                                \
                     "lw $13, 24(%0)\n"                                                                                \
                     "ctc2 $12, $5\n"                                                                                  \
                     "lw $14, 28(%0)\n"                                                                                \
                     "ctc2 $13, $6\n"                                                                                  \
                     "ctc2 $14, $7"                                                                                    \
                     :                                                                                                 \
                     : "r"(r)                                                                                          \
                     : "$12", "$13", "$14")
#define gte_strgb2_r(p) __asm__ volatile("swc2 $22, 0(%0)" : : "r"(p) : "memory")
#define gte_stsxy_r(p) __asm__ volatile("swc2 $14, 0(%0)" : : "r"(p) : "memory")
#define gte_stsz_r(p) __asm__ volatile("swc2 $19, 0(%0)" : : "r"(p) : "memory")
#endif
#define COPY_ANIM(d, s)                                                                                                \
    {                                                                                                                  \
        ((int *)(d))[0] = ((int *)(s))[0];                                                                             \
        ((int *)(d))[1] = ((int *)(s))[1];                                                                             \
        ((int *)(d))[2] = ((int *)(s))[2];                                                                             \
        ((int *)(d))[3] = ((int *)(s))[3];                                                                             \
    }
#define MIRROR_V ((short *)0x1F8003F0)
/* r3 = r1 * r2 (libgte's CompMatrix, inline), each step straight from the pointers' registers. */
#define gte_CompMatrix_r(r1, r2, r3)                                                                                   \
    {                                                                                                                  \
        gte_SetRotMatrix_r(r1);                                                                                        \
        gte_ldclmv_r(r2);                                                                                              \
        gte_rtir();                                                                                                    \
        gte_stclmv_r(r3);                                                                                              \
        gte_ldclmv_r((char *)(r2) + 2);                                                                                \
        gte_rtir();                                                                                                    \
        gte_stclmv_r((char *)(r3) + 2);                                                                                \
        gte_ldclmv_r((char *)(r2) + 4);                                                                                \
        gte_rtir();                                                                                                    \
        gte_stclmv_r((char *)(r3) + 4);                                                                                \
        gte_SetTransMatrix_r(r1);                                                                                      \
        gte_ldlv0_r((r2)->t);                                                                              \
        gte_rt();                                                                                                      \
        gte_stlvl_r((r3)->t);                                                                              \
    }

/* The map table: where each map's files lie on the disc. */
typedef struct FieldMapFiles {
    DiscFile dat, mim, bsx;
} FieldMapFiles;

/* One of the shake's two swings (x, y): a value eased back and forth by an amplitude table. */
typedef struct FieldSwing {
    unsigned char mode, phase, index;
    signed char value;
    short amplitude, from, to, frames, step;
} FieldSwing;

/* The field's state (0x8009ABF4, the exe's; D_8009C6E0 points at it). */
typedef struct FieldState {
    unsigned char buffer;       /* 0x00: the one being drawn */
    unsigned char request;      /* 0x01: what the field asks of main: 1 a map, 2 a battle, 3 and 4 a movie, 9 a menu,
                                 * 0xC a mini-game, 0xD a disc, 0x1A game over */
    short map;                  /* 0x02: the request's map (battle, movie, mini-game) */
    short arrival_x, arrival_y; /* 0x04: where the map change lands; x 0x7FFF: the triangle's middle */
    unsigned char pad08[2];
    short scroll_x, scroll_y; /* 0x0A: where the scroll ops send the camera */
    unsigned char pad0E[2];
    short scale;                                 /* 0x10: the map's unit, 512 = 1 */
    unsigned char view_frames, view_frame, view_ease; /* 0x12: the focus height's easing: 1 linear, 2 smooth, 3 done */
    unsigned char pad15;
    short view_offset;        /* 0x16: the camera's height offset */
    short view_from, view_to; /* 0x18 */
    unsigned char pad1C;
    unsigned char scroll_mode;  /* 0x1D: 0 follow the model, 1-3 to a model, 4 at once, 5 linear, 6 smooth */
    unsigned char scroll_model; /* 0x1E */
    unsigned char scroll_state; /* 0x1F: 0 not applied yet, 2 done */
    short scroll_frames;        /* 0x20 */
    unsigned short arrival_triangle; /* 0x22 */
    unsigned short arrival_facing;   /* 0x24 */
    short result;                    /* 0x26: main's answer to request: 1 busy, 2 done */
    short models;                    /* 0x28: how many */
    short player;                    /* 0x2A: the player's model */
    unsigned short player_anim[3];   /* 0x2C: standing, walking, running (ccanm) */
    unsigned char player_locked;     /* 0x32: uc; join, split and ask set it too */
    unsigned char frozen;            /* 0x33: animations and walk-to stop */
    unsigned char menu_off;          /* 0x34 */
    unsigned char x35;
    unsigned char exits_off;      /* 0x36: mpjpo */
    unsigned char scroll_off;     /* 0x37: scrlo */
    unsigned char map_shown;      /* 0x38: mpdsp */
    unsigned char move_cam;       /* 0x39: mvcam */
    unsigned char bg_movie;       /* 0x3A: bgmovie */
    unsigned char battle_off;     /* 0x3B: btlon (no random battles) */
    unsigned char battle_table;   /* 0x3C: btltb, which of the map's two encounter tables */
    unsigned char battle_mode_hi; /* 0x3D: btlmd's second byte, btmd2's third */
    unsigned short battle_mode;   /* 0x3E */
    short x40;
    unsigned char pad42[2];
    unsigned char *battle_music; /* 0x44: the music blocks (in section 1) bmusc and fmusc set */
    unsigned char *music;        /* 0x48 */
    /* the fade, which the frame code runs: volatile, as the game rereads them */
    volatile short fade_type;  /* 0x4C */
    volatile short fade_level; /* 0x4E */
    volatile short fade_end;   /* 0x50 */
    short fade_r, fade_g, fade_b;
    unsigned char pad58[6];
    short nfade_r, nfade_g, nfade_b; /* 0x5E */
    short last_tri;                  /* 0x64: lstmp's */
    unsigned char pad66[2];
    unsigned int keys[4];     /* 0x68: the pad: held, previous, pressed, released */
    unsigned int keys_alt[4]; /* 0x78: the same for the other mapping */
    short movie_frame;        /* 0x88 */
    FieldSwing shake_x, shake_y; /* 0x8A */
    short bg_scroll[4];           /* 0xA6: layers 3 and 4's x and y per frame (bgscr) */
    unsigned short bg_depth[2];   /* 0xAE: layers 4 and 3's slots in the ordering table (bgdph) */
    unsigned char locked_tris[64]; /* 0xB2: a bit per walkmesh triangle (idlck) */
    unsigned char bg_groups[64];   /* 0xF2: the state bits each background group shows in; [0] also mgame's game */
} FieldState;

/* A line on the walkmesh: two ends. */
typedef struct FieldLine {
    short x0, y0, z0, x1, y1, z1;
} FieldLine;

/* A script's line (24 bytes, 32 at D_8007E7AC): where it is, whether it is on, its entity, and what the player did to
 * it this frame (the events its scripts run on: Touch, Across, Push, Talk, TouchON, TouchOFF). */
typedef struct FieldLineEvent {
    FieldLine line;
    unsigned char on;       /* 0x0C: linon */
    unsigned char entity;   /* 0x0D: the script that set it */
    unsigned char inside;   /* 0x0E: the player is on it */
    unsigned char crossed;  /* 0x0F */
    unsigned char near;     /* 0x10 */
    unsigned char talk;     /* 0x11 */
    unsigned char entered;  /* 0x12 */
    unsigned char left;     /* 0x13 */
    unsigned char facing;   /* 0x14: the player faces it, to talk */
    unsigned char talkable; /* 0x15 */
    unsigned char solid;    /* 0x16: slip */
    unsigned char pad17;
} FieldLineEvent;

/* Section 5 of a map's .DAT (740 bytes): its header, exits, triggers, arrows and markers. */
typedef struct FieldExit {
    FieldLine line;
    short x, y; /* arrival */
    unsigned short triangle;
    unsigned short map; /* 0x7FFF: unused */
    unsigned char facing;
    unsigned char pad15[3];
} FieldExit;
typedef struct FieldTrigger {
    FieldLine line;
    unsigned char group; /* 0xFF: unused */
    unsigned char bit;
    unsigned char kind; /* even kinds set the group's bit, odd clear it */
    unsigned char sound;
} FieldTrigger;
typedef struct FieldMarker {
    int x, y, z;
    int kind; /* 0 off, 2 the palette at (256, 488), others the default */
} FieldMarker;
typedef struct FieldMap {
    char name[8];
    unsigned char pad08;
    unsigned char turn; /* added to the direction pressed */
    short focus;        /* added to the player's z */
    short scroll_min_x, scroll_min_y, scroll_max_x, scroll_max_y;
    unsigned char scroll_mode; /* 1, 2: along a diagonal of the box */
    unsigned char pad15[3];
    short wrap[2][2]; /* layers 3 and 4 */
    short start[2][2];
    short parallax[2][2]; /* 8.8 */
    unsigned char pad30[8];
    FieldExit exits[12];
    FieldTrigger triggers[12];
    unsigned char arrows[12]; /* an exit's arrow shown */
    FieldMarker markers[12];
} FieldMap;

/* Section 3 of a map's .DAT, the background: four offsets from its start, then the run lists (s16 y, first tile's
 * index, count; 0x7FFE picks the next page, 0x7FFF ends a layer's list). */
typedef struct BgHeader {
    unsigned int layer1;  /* BgTile16[] */
    unsigned int pages;   /* u16 texture pages for 0x7FFE */
    unsigned int layer2;  /* BgTile16Ex[] */
    unsigned int layer34; /* BgTile32[] */
} BgHeader;
typedef struct BgTile16 {
    short x, y;
    unsigned char u, v;
    unsigned short clut;
} BgTile16;
typedef struct BgTile16Ex {
    short x, y;
    unsigned char u, v;
    unsigned short clut;
    unsigned short tpage;
    unsigned short depth; /* its slot in the ordering table */
    unsigned char flags;  /* bit 7 blended, bits 0-5 a group */
    unsigned char bits;   /* the state bits it shows in */
} BgTile16Ex;
typedef struct BgTile32 {
    short x, y;
    unsigned char u, v;
    unsigned short clut;
    unsigned char flags;
    unsigned char bits;
} BgTile32;

/* One of the field's two drawing buffers (D_800E4DF0[2], 0x1789C bytes each). */
typedef struct FieldBuffer {
    unsigned int ot[0x1000];   /* 0x00000 */
    SPRT_16 arrows[24];        /* 0x04000: the exits' arrows, then the markers */
    DR_MODE arrow_mode;        /* 0x04180 */
    unsigned int ot_last;      /* 0x0418C: drawn after the main table */
    unsigned int ot_first;     /* 0x04190: drawn before it */
    DR_ENV frame_env;          /* 0x04194: draw_env[buffer], linked first in ot_last */
    DR_ENV env[5];             /* 0x041D4: the screen's area, layers 3 and 4's ends, layers 3 and 4's starts */
    unsigned char pad4314[0x600];
    SPRT_16 spr16[2500];          /* 0x04914: layers 1 and 2 */
    SPRT spr32[512];              /* 0x0E554: layers 3 and 4 */
    unsigned char state[3012][2]; /* 0x10D54: each tile's flags and state bits */
    DR_MODE modes[1700];          /* 0x124DC: page switches and layer 2's tiles' pages */
    unsigned int ot2;             /* 0x1748C */
    DR_MODE rain_mode;            /* 0x17490 */
    LINE_F2 rain[64];             /* 0x1749C */
} FieldBuffer;

/* Section 4 of a map's .DAT, the camera (or a movie's). */
typedef struct FieldCamera {
    MATRIX m;
    short ofs_x, ofs_y; /* the screen offset */
    short h;            /* the projection distance */
} FieldCamera;

/* The view's corner for culling: the camera's, layer 3's and layer 4's. */
typedef struct FieldView {
    short x, y;
} FieldView;

/* A block of the map's .MIM as the field keeps it. */
typedef struct MimImage {
    unsigned int *pixels;
    unsigned int length; /* the block's, with its 12-byte head */
    short x, y;
    unsigned short w, h;
    short tpage;
} MimImage;
/* A page of it (D_800E4DA4[2], 0x30 apart; the palettes' block, D_800E4D90, is a MimImage alone). */
typedef struct MimPage {
    MimImage image;
    unsigned char unknown14[0x1C];
} MimPage;

/* A field model (0x84 bytes; D_80074EA4[], which D_8009C544 points at; an entity's is D_8007EB98[entity]). */
typedef struct FieldModel {
    short kawai_state;       /* 0x00: 1 while a kawai runs */
    short kawai_step;        /* 0x02 */
    unsigned char *kawai_op; /* 0x04: the kawai's operands */
    unsigned char blink_off; /* 0x08: blink's switch */
    unsigned char blink;     /* 0x09: frames to the next blink */
    unsigned char pad0A[2];
    int x, y, z;                /* 0x0C: 20.12 */
    int from_x, from_y, from_z; /* 0x18: where the step started */
    unsigned char pad24[8];
    int jump_speed;          /* 0x2C */
    short steps, step;       /* 0x30: a jump's */
    unsigned char pad34;
    unsigned char turn;        /* 0x35: the pad's turn, added to dir */
    unsigned char dir;         /* 0x36: the direction it moves */
    unsigned char keep_facing; /* 0x37: fcfix; cmove sets it while it moves */
    unsigned char facing;      /* 0x38: 256 a turn */
    unsigned char turn_frames; /* 0x39 */
    unsigned char turn_frame;  /* 0x3A */
    unsigned char turn_ease;   /* 0x3B: 0 none, 1 linear, 2 smooth, 3 done */
    short turn_from, turn_to;  /* 0x3C: the end may be off by 256, to go the short way */
    struct {
        short cur, from, to;
    } ofs[3];                  /* 0x40: the drawn offset from the position, per axis (ofstd) */
    unsigned short ofs_frames; /* 0x52 */
    unsigned short ofs_frame;  /* 0x54 */
    unsigned char ofs_ease;    /* 0x56: 0 at once, 1 linear, 2 smooth, 3 done */
    unsigned char entity;      /* 0x57: its entity */
    unsigned char touched;     /* 0x58: the player ran into it */
    unsigned char solid_off;   /* 0x59 */
    unsigned char talked;      /* 0x5A: the player talks to it */
    unsigned char talk_off;    /* 0x5B */
    unsigned char visible;     /* 0x5C */
    unsigned char move_mode;   /* 0x5D: 0 the pad, 1 walk to, 3 jump, 4 climb, 5 climb sideways */
    unsigned char anim;        /* 0x5E: the animation playing */
    unsigned char pad5F;
    short anim_speed;          /* 0x60 */
    short frame, last_frame;   /* 0x62: 12.4 */
    unsigned short character;  /* 0x66: char */
    short reach;               /* 0x68: a walk-to's reach; a climb's pad sense */
    short move_state;          /* 0x6A: 0 start, 1 under way, 2 arrived */
    unsigned short radius;      /* 0x6C: for collisions (slidR) */
    unsigned short talk_radius; /* 0x6E */
    unsigned short speed;       /* 0x70 */
    unsigned short triangle;    /* 0x72: the walkmesh triangle it stands on */
    short to_triangle;          /* 0x74 */
    unsigned char pad76[2];
    int to_x, to_y, to_z; /* 0x78: where a move goes, 20.12 */
} FieldModel;

/* A walkmesh triangle: its three vertices (D_800E4274). */
typedef struct Triangle {
    SVECTOR v[3];
} Triangle;
/* A walkmesh place as the walk reads it: a model's +0x72 or a caller's copy. Read through a struct, the game lets the
 * loads of it pass stores to globals (GCC's MEM_IN_STRUCT); a plain unsigned short * schedules them later. */
typedef struct WalkPos {
    unsigned short triangle;
} WalkPos;
/* The walk's working vectors, in the scratchpad: the triangle's three edges, then the point. */
typedef struct WalkScratch {
    VECTOR edge[3];
    VECTOR p;
} WalkScratch;
/* A step's working vectors, in the scratchpad from 0x1F800040. */
typedef struct MoveScratch {
    VECTOR edge0, edge1; /* the triangle's edges, then the walls hit */
    VECTOR normal;
    VECTOR to;    /* where the model steps to */
    VECTOR probe; /* a point ahead of it, its radius out */
    VECTOR step;
} MoveScratch;
/* field_load_face's arguments, in the scratchpad while the models load: the two eye images and the mouth image (by the
 * face's lists) and the VRAM slot they go to. */
typedef struct FaceArgs {
    unsigned char left_eye, right_eye, mouth, slot;
} FaceArgs;
/* D_800DF120: a direction's sine and cosine (4.12), 256 to a turn. */
typedef struct SinCos {
    short sin, cos;
} SinCos;

/* The models as the exe loads them (HIGHWAY.BIN's figures). A figure (0x24 bytes): whether it is drawn, its handler
 * (x01), its bones, parts and animations (at base + parts and base + anims), where it stands, how it turns, its face
 * and scale, and work, the bones' matrices (bone 0 the root). */
typedef struct Figure {
    unsigned char on;
    signed char x01; /* the handler D_800DF11C runs (-1 none); a kawai's code */
    unsigned char nbones, nparts;
    unsigned char nanims;
    unsigned char rx, ry, rz;
    int x, y, z;
    unsigned char bcx;  /* the .BCX it comes from */
    unsigned char face; /* its id in the face tables, below 33 for a face of its own */
    short scale;
    unsigned short parts;
    unsigned short anims;
    char *base;
    char *work;
} Figure;
/* D_8004A62C: the figures, after a 12-byte header. */
typedef struct FigureFile {
    unsigned char count;
    unsigned char x01;
    unsigned short x02;
    Figure *figures;
    int x08;
} FigureFile;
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
/* A bone as the effects read it (base of a figure): its length, and whether its effect shows. */
typedef struct FieldBone {
    short length;
    unsigned char pad2;
    signed char shown;
} FieldBone;
typedef struct Short3 {
    short x, y, z;
} Short3;
/* A polygon's colours in a part's polygon list: a word, then RGB(pad) per corner. */
typedef struct PolyRGB {
    int x00;
    unsigned char c[4][4];
} PolyRGB;
/* A projected vertex in the scratchpad: its screen position and depth. */
typedef struct ProjVert {
    int sxy, sz;
} ProjVert;
/* The scratchpad as the pose code uses it: what to do, the two tables of the current animation (shorts each frame,
 * fixed shorts), and the root's and the bones' matrices. */
typedef struct PoseScratch {
    int flags; /* 1: translations from the animation; 2: place the root from the figure's position and angles */
    int pad04[2];
    short *frame_values;
    short *fixed_values;
    int pad14[3];
    MATRIX m[1]; /* the root, then each bone */
} PoseScratch;

/* Section 7, the models: a size and count, then an entry per model of the .BSX. */
typedef struct ModelList {
    unsigned short size, count;
} ModelList;
typedef struct ModelEntry {
    unsigned char face, nbones, nparts, nanims;
    unsigned char slot;   /* its figure in D_8004A62C (the loader fills it in), 0xFF none */
    unsigned char load;   /* 1: load it */
    unsigned char loaded; /* its .BCX is in */
    signed char bcx;      /* 1-9, 0: in the .BSX */
} ModelEntry;
/* The scratchpad as the model loader uses it: where the nine .BCX and FIELD.TDB are on the disc. */
typedef struct ModelLoadScratch {
    DiscFile *bcx;
    DiscFile *tdb;
} ModelLoadScratch;

/* The .BSX header, at the offset in the file's second word: the models (from 0x10), the texture block's offset, and
 * where the models' work area goes. */
typedef struct BsxHeader {
    int x00;
    unsigned int count;
    int tex;
    int work;
} BsxHeader;
/* A light of a .BSX model (12 bytes): its direction and colour, and (by the light's place) the bones, parts or
 * animations the model's block adds to its figure: how many, from which. */
typedef struct BsxLight {
    unsigned short v[3];
    signed char first;
    unsigned char pad13;
    unsigned char rgb[3];
    unsigned char count;
} BsxLight;
/* A .BSX model (0x30 bytes). */
typedef struct BsxModel {
    unsigned char face, bcx;
    unsigned short scale;
    int data; /* its block, from this entry: the bones, parts and animations it adds */
    unsigned char ambient[3];
    unsigned char pad0B;
    BsxLight lights[3]; /* lights 0, 1, 2 count the bones, parts and animations added */
} BsxModel;
/* The lights as field_bake_figure_light takes them, in the scratchpad (not aligned for the shorts). */
typedef struct LightScratch {
    unsigned char ambient[3];
    unsigned char rgb[3][3];
    unsigned char v[3][6];
    unsigned char x1E;
} LightScratch;
/* A .BSX texture block's image (12 bytes): its place in VRAM and its pixels' offset from the block. */
typedef struct TexImage {
    short w, h, x, y;
    int offset;
} TexImage;
/* A patch in a .BSX texture block (0x14 bytes): data at offset from the block, and where it goes. */
typedef struct TexPatch {
    unsigned int kind; /* 0 bytes into RAM, 1 a FIELD.TDB image, 2 a FIELD.TDB palette, 3 a VRAM rectangle */
    int offset;
    int size;
    union {
        void *dest;
        unsigned int index;
        RECT rect;
    } to;
} TexPatch;
/* FIELD.TDB as loaded: its images (32x32 4-bit, 512 bytes each) and palettes, from the offsets here. */
typedef struct Tdb {
    int x00;
    unsigned short nimages, npalettes;
    int images;
    int palettes;
} Tdb;
typedef struct TdbImage {
    unsigned char b[0x200];
} TdbImage;
typedef struct TdbPalette {
    unsigned char b[0x20];
} TdbPalette;

/* A rain streak (0x18 bytes): a line from a to b, falling from z over 8 frames from a random place by the player. */
typedef struct RainDrop {
    SVECTOR a, b;
    short timer;
    short seed; /* its place in the random table */
    short z;
    short on; /* 1: drawn */
} RainDrop;

/* A random encounter table of the map's section 6 (24 bytes). A battle word is its chance (top 6 bits, out of 64)
 * and its battle (low 10). */
typedef struct EncounterTable {
    unsigned short rate;       /* bit 0: on; high byte: steps per unit of danger */
    unsigned short battles[6]; /* the last takes the chance the others leave */
    unsigned short special[4]; /* tried first */
    unsigned short pad16;
} EncounterTable;

/* The effects' state: a pair per model (the count first), the message the model handlers get, and an effect slot per
 * model. The game reaches all three from one address. */
typedef struct FieldMirrorPlane {
    short v[8];
} FieldMirrorPlane;
typedef union FieldFxSlot {
    struct {
        short cur[3], end[3], step[3];
        unsigned char arg, done;
    } move3;
    struct {
        short cur[4], end[4], step[4];
        unsigned char arg, done;
    } move4;
    struct {
        unsigned char b[12];
        short h[9];
    } raw;
    struct {
        short level, v[3];
        short frame, tick;
        unsigned char arg;
    } bones; /* field_fx_bone_glow's sprites along the bones */
    struct {
        short normal_in[3]; /* as given */
        short dist;         /* along the normal */
        short normal[3];    /* unit (4.12) */
        short point[3];     /* the plane's point on an axis */
        short rot[3][3];    /* turns the plane's normal onto z */
    } plane;
    struct {
        FieldMirrorPlane plane;
        unsigned short flags; /* set as a byte */
    } mirror;
    /* field_model_glow's light circling a model: it waits, sweeps its phase up to 0x120, waits and sweeps again */
    struct {
        short phase;
        short timer;
        short state;
        short step;
        short color[3];
        short wait;
        short radius;
        short shift_x, shift_y, shift_z; /* the circle's size, as shifts of the sine table */
        short phase_shift;               /* z's phase runs this much slower */
        short lift;
    } glow;
    unsigned char bytes[0x3C];
} FieldFxSlot;
typedef struct FieldFx {
    unsigned char pairs[16][2]; /* [0][0] the count, then by model: whether it waits on its handler, its index */
    unsigned char args[0x20];   /* what the effect drawers get (the message) */
    FieldFxSlot slots[16];
} FieldFx;
/* The mirror's settings, in the scratchpad while its parts are drawn. */
typedef struct FieldMirror {
    int flags;
    FieldMirrorPlane plane;
} FieldMirror;
/* A sprite an effect draws where a bone crosses a level: a quad per buffer, where it goes and whether it shows. */
typedef struct FieldBoneSprite {
    POLY_FT4 quad[2];
    short x, y, z, pad56;
    short tip; /* minus the bone's length */
    short shown;
} FieldBoneSprite;
/* A vertex once turned (by the part's bone) and projected. */
typedef struct FieldVert {
    int sxy;
    unsigned int sz;
    short x, y, z, pad;
} FieldVert;
/* A vertex against the mirror's plane, in the scratchpad: past it or not, and how far (4.12 of the fade range). */
typedef struct FieldPlaneVert {
    int past;
    int depth;
} FieldPlaneVert;

/* Section 1, the scripts: its head (the entity names, the music offsets and each entity's 32 script offsets
 * follow from +0x20). */
typedef struct ScriptHeader {
    unsigned char version[2]; /* 2, 5 */
    unsigned char entities;
    unsigned char models;
    unsigned short text;   /* the dialogue's offset */
    unsigned short musics; /* music blocks */
    unsigned short x08;    /* kept in FieldState.scale */
    unsigned char pad0A[6];
    char author[8]; /* 0x10 */
    char name[8];   /* 0x18: the map's */
} ScriptHeader;

/* A dialogue window (0x30 bytes, four at D_80083274). */
typedef struct FieldWindow {
    unsigned char *text;  /* its own copy of the string, D_800E4944 + window * 256 */
    short x, y;           /* 0x04 */
    short w, h;           /* 0x08: the size it opens to */
    short open_w, open_h; /* 0x0C: the size while it opens or closes (a quarter a frame, 8 at least) */
    short scroll;         /* 0x10: the text moved up, 16 a line */
    short chars;          /* 0x12: characters shown */
    short len;            /* 0x14: bytes in the line buffer */
    short lines;          /* 0x16 */
    unsigned char pad18;
    unsigned char x19;
    unsigned char x1A;     /* toggled each frame while it waits to close; ask sets it */
    unsigned char special; /* 0x1B: wspcl: 1 a clock, 2 a number */
    unsigned char x1C;
    unsigned char digits; /* 0x1D: wnumb */
    unsigned char pad1E[2];
    int number;               /* 0x20: wnumb */
    short cursor_x, cursor_y; /* 0x24: ask's pointer */
    short special_x, special_y;
    short state;          /* 0x2C: 0 closed, 1 opening ... 7 closing */
    unsigned short flags; /* 0x2E: bit 0 keeps it open, bit 1 the text all at once */
} FieldWindow;

/* A debug menu (0x17A bytes, six at D_800E0748): a box of 24 lines of 13 characters. */
typedef struct DebugMenu {
    short x, y, w, h;
    unsigned char r, g, b;
    unsigned char padB;
    short cursor; /* 0x0C */
    short mark;   /* 0x0E: the marked line, 1-based, 0 none */
    char lines[24][14];         /* 0x10 */
    unsigned char line_attr[24]; /* 0x160: the palette */
    unsigned char hidden;        /* 0x178: 0 shown, 1 closed, 2 put away with its text */
} DebugMenu;

/* The game clock (main.c's, volatile there): the play time and the countdown, in seconds, and their fractions. */
typedef struct GameClock {
    unsigned int play;
    unsigned int countdown;
    unsigned int play_frac;
    unsigned int countdown_frac;
} GameClock;

/* The save from its party on (the save starts at 0x8009C6E4, menu.h's save_data), D_8009CBDC: the clock, and the
 * field's variable banks (bank 1/2 at 0, 3/4 at 0x100, 11/12 at 0x200, 13/14 at 0x300, 15 at 0x400). Bank 1 0x10-0x17
 * is the clock as the scripts see it, bank 3 9-11 the party as they see it. */
typedef struct FieldSave {
    unsigned char party[4]; /* 0x8009CBDC: character ids, 0xFF none */
    unsigned char pad4[0x684];
    volatile GameClock clock; /* 0x8009D264 */
    unsigned char pad698[0x14];
    unsigned char banks[0x500]; /* 0x8009D288 */
    unsigned short locked;      /* 0x8009D788: bit n, character n can't be swapped out (mmblk, mmbuk) */
    unsigned short joined;      /* 0x8009D78A: bit n, character n has joined */
    unsigned char padBB0[0x44];
    unsigned char message_speed; /* 0x8009D7D0: the text speed setting, inverted */
} FieldSave;

/* The exe's draw and display environments by buffer, its frame counter (volatile: the VSync callback steps it) and
 * the movie player's. */
extern DRAWENV draw_env[2];
extern DISPENV disp_env[2];
extern volatile short frame;
extern FieldCamera *movie_camera_ptr; /* the movie's camera, while one plays */
extern DISPENV *movie_target, *movie_display;
/* libpress's STR sector header, the movie frame being decoded. */
typedef struct StHEADER {
    unsigned short id, type, secCount, nSectors;
    unsigned int frameCount, frameSize;
} StHEADER;
extern StHEADER *movie_header;

/* Where each word of the map's .DAT header is (it unpacks to 0x80114FE4): the offsets of its sections. */
extern ScriptHeader **D_8007EB64;  /* 1, the scripts */
extern unsigned char **D_8009A044; /* 2, the walkmesh: a triangle count, the triangles, then their neighbours */
extern BgHeader **D_8009D848;      /* 3, the background */
extern FieldCamera **D_80083578;   /* 4, the camera */
extern FieldMap **D_8009AD28;      /* 5, the exits, triggers, arrows and markers */
extern EncounterTable **D_8009C55C; /* 6, the encounter tables */
extern ModelList **D_80070784;     /* 7, the models */

extern unsigned char D_80049208[12]; /* the window's four corner colours */
extern FigureFile *D_8004A62C; /* the exe's loaded figures */
extern unsigned char D_8004A630; /* randm's step (rdmsd sets it) */
extern unsigned char D_80062F19; /* party_effects[1]: the encounter rate */
extern unsigned char D_80062F1B; /* party_effects[3]: bit 7 halves the special battles' chances, bits 0-6 the chance of D_800716D0 being 4 */
extern unsigned char D_800716D0;
extern unsigned char D_80070788;
extern unsigned char D_8007078C[];
extern FieldMap *D_800716C4;
extern unsigned char D_800716C8; /* the entity shown */
extern unsigned char D_800716CC; /* movies off: the movie ops pass at once */
extern unsigned char D_800716D4;
extern unsigned short D_800716DC[]; /* per entity: wait's frames left */
extern short D_8007173C;
extern unsigned short D_80071748[][8]; /* the position a script left at, by its priority */
extern FieldView D_80071A48[3];
extern EncounterTable *D_80071A54; /* section 6: two tables */
extern unsigned char D_80071A58;
extern short D_80071A5C;
extern unsigned char D_80071A88[][8];
extern unsigned char D_80071C08;
extern unsigned char D_80071C0C;
extern unsigned char D_80071C1C;
extern unsigned char D_80071C20;
extern unsigned char D_80071E24; /* debug: bits 0-1 show each entity's name as its script starts */
extern unsigned char D_80071E2C;
extern unsigned char D_80071E30; /* btlck */
extern unsigned char D_80071E34; /* the party changed */
extern short D_80071E38;
extern short D_80071E3C;
extern FieldCamera *D_80071E40;
extern unsigned char D_800722C4; /* the entity whose script runs */
extern FieldModel D_80074EA4[16]; /* the models (D_8009C544 points here) */
extern unsigned char D_800756E8[]; /* each model's animation mode */
extern short D_80075CF8;
extern char *D_80075E10; /* the heap's top */
extern short D_80075E14;
extern short D_80075E18;
extern short D_80075E1C;
extern short D_80075E20;
extern unsigned char D_80075E24[256]; /* the map's scratch bank (banks 5, 6) */
extern short D_8007E768;
extern ModelList *D_8007E770; /* section 7 */
extern short D_8007E774; /* the last random battle */
extern unsigned int D_8007E7A0[2];
extern unsigned char *D_8007E7A8; /* the map's dialogue, 0 for none */
extern FieldLineEvent D_8007E7AC[32]; /* the scripts' lines */
extern int D_8007EB90; /* the screen's centre */
extern int D_8007EB94;
extern unsigned char D_8007EB98[]; /* each entity's model, 0xFF none */
extern unsigned char D_8007EBC8;
extern unsigned char D_8007EBCC;
extern BgTile32 *D_8007EBD4;
extern unsigned char D_8007EBDC;
extern unsigned char D_8007EBE0;
extern unsigned char D_80081D90[];
extern unsigned char D_80081DC4;
extern unsigned short D_80082248[]; /* each model's animation speed */
extern unsigned short D_800831FC[]; /* each entity's script position */
extern unsigned char D_8008325C[]; /* each model's animation asked for */
extern unsigned char D_8008326C[]; /* each window's owner entity, 0xFF free */
extern FieldWindow D_80083274[4];
extern unsigned char D_800833F8[][8]; /* each entity's requests waiting, by priority */
extern ModelEntry *D_8008357C; /* section 7's entries */
extern short D_80095D84;
extern unsigned char D_80095DC8; /* randm's place in the random table */
extern unsigned char D_80095DCC;
extern short D_80095DD0; /* the nearest exit's map */
extern volatile short D_80095DD4;
extern unsigned short D_80095DE0[][16]; /* The field's palettes as the palette ops keep them in RAM, 16 colours a row (a run longer than 16 goes on into the
 * next rows). In VRAM they are the rows from y 480. */
extern short D_800965E0; /* the player's model, this frame */
extern int D_800965E4;
extern short D_800965E8;
extern volatile short D_800965EC; /* how the map was entered */
extern unsigned char D_80099FFC; /* 5: the scripts run a step at a time */
extern signed char D_8009A048[16];
extern unsigned char D_8009A058; /* the op being run */
extern short D_8009A05C;
extern int D_8009A060;
extern int D_8009A064;
extern short D_8009A100;
extern unsigned char D_8009A1C4[]; /* each entity's running priority (7 idle) */
extern FieldState D_8009ABF4;
/* D_8009ABF4.keys and keys_alt as field_read_pads writes them: variables of their own (the game reaches each
 * by its own %hi/%lo) */
extern unsigned int D_8009AC5C;
extern unsigned int D_8009AC60;
extern unsigned int D_8009AC64;
extern unsigned int D_8009AC68;
extern unsigned int D_8009AC6C;
extern unsigned int D_8009AC70;
extern unsigned int D_8009AC74;
extern unsigned int D_8009AC78;
extern unsigned char D_8009AD2C; /* the random table offset, moved on each wrap */
extern unsigned char D_8009AD30[9]; /* each character's entity, 0xFF none */
extern unsigned char D_8009C540; /* the random index */
extern FieldModel *D_8009C544;
extern short D_8009C558;
extern unsigned char D_8009C6C4;
extern unsigned char D_8009C6D8; /* steps, by 32 */
extern unsigned char *D_8009C6DC; /* the scripts section */
extern FieldState *D_8009C6E0;
extern FieldSave D_8009CBDC;
extern unsigned char D_8009D7D0; /* the message speed, inverted */
extern unsigned char D_8009D820; /* debug: bits 0-1 trace the ops */
extern unsigned char D_8009D824; /* the debug menus changed: rebuild their prims */
extern short D_8009D828[];
extern unsigned char D_8009FE8C; /* the screen forced on */
extern FieldMapFiles D_800DA5B8[];
extern DiscFile D_800DEF80;
extern unsigned short D_800DEF88[]; /* an arcsine, 0..0x20 for 0..128 */
extern char D_800DF08C[];
extern char D_800DF0D4[];
extern unsigned char D_800DF114; /* which of the parts' two primitive buffers is built */
extern unsigned int *D_800DF118; /* the ordering table the figures go in */
extern int (**D_800DF11C)(Figure *m, unsigned char *b); /* the model handlers, by the model's x01 */
extern SinCos D_800DF120[256];
extern SVECTOR D_800DF520[]; /* the normals a colour's fourth byte picks, unit vectors at 4096 */
extern Tdb *D_800DFCA0; /* FIELD.TDB */
extern unsigned char D_800DFCA4[][7]; /* by face id: the FIELD.TDB images of its eyes */
extern unsigned char D_800DFD94[][3]; /* by face id: the FIELD.TDB images of its mouth */
extern FieldFx D_800DFDFC;
extern FieldVert *D_800E01FC;
extern FieldBoneSprite *D_800E0200; /* 30 per model */
extern char *D_800E0204; /* the free pointer for the map's models */
extern unsigned char D_800E0208[]; /* the digits */
extern int (*field_ops[])(void); /* the op handlers: nonzero yields */
extern char D_800E0628[]; /* its prefix */
extern char D_800E0630[]; /* the trace line's prefix */
extern unsigned char D_800E0638[];
extern unsigned char D_800E0738[]; /* the digits in the game's text */
extern DebugMenu D_800E0748[];
extern short D_800E1024; /* the buffer drawn into */
extern SPRT_8 D_800E1028[2][344]; /* the characters */
extern LINE_F3 D_800E3B28[2][24]; /* the frames */
extern TILE D_800E3FA8[2][12]; /* the boxes */
extern DR_MODE D_800E4128[2][6];
extern short D_800E41B8;
extern short D_800E41BC;
extern short D_800E41C0;
extern short D_800E41C4;
extern unsigned int D_800E41C8[2][7];
extern unsigned short D_800E4200[8]; /* the font's palettes */
extern short D_800E4210; /* the debug menus' box blending: 1 on, 2 off, else no box */
extern unsigned char D_800E4214[][8];
extern unsigned char *D_800E4234[]; /* each window's place in its string */
extern short D_800E424C[];
extern char D_800E4254[]; /* the trace line */
extern SVECTOR *D_800E4274; /* the walkmesh's vertices, three per triangle */
extern short D_800E4278[];
extern short D_800E4280[];
extern char D_800E4288[]; /* the trace's text */
extern unsigned short D_800E42A8[]; /* each model's walk frames before the last setmove */
extern RainDrop D_800E42D8[64];
extern unsigned char D_800E48D8;
extern unsigned char *D_800E48E0;
extern DVECTOR D_800E48E4;
extern int D_800E48EC;
extern unsigned char D_800E48F0;
extern POLY_FT4 D_800E48F4[2]; /* the debug screen's two backdrops */
extern unsigned char D_800E4944[][256]; /* each window's text */
extern volatile short D_800E4D44;
extern unsigned short D_800E4D48[][8];
extern MimImage D_800E4D90; /* the palettes */
extern MimPage D_800E4DA4[2]; /* the 8-bit pages; the second one has length 0 if none */
extern FieldBuffer D_800E4DF0[2];
extern unsigned short D_80113F28; /* the triangle whose edge stopped the walk, or -1 */
extern DRAWENV D_80113F2C[2]; /* The draw areas by buffer: the screen, layer 3, layer 4, and the screen twice more. */
extern DRAWENV D_80113FE4[2];
extern DRAWENV D_8011409C[2];
extern DRAWENV D_80114154[2];
extern DRAWENV D_8011420C[2];
extern short D_801142C8;
extern short D_801142CC[]; /* each window's page */
extern unsigned char D_801142D4[][8]; /* the script slot each priority runs */
extern unsigned int D_80114454; /* the second pad's buttons */
extern unsigned short *D_80114458; /* the walkmesh's neighbours, three per triangle */
extern short D_8011445C[]; /* per window */
extern short D_80114464;
extern short D_80114468;
extern volatile unsigned short D_8011446C; /* the arrows' animation (volatile: the game reloads it at full width) */
extern short D_80114470[];
extern int D_80114478;
extern int D_8011447C;
extern short D_80114480[];
extern volatile unsigned short D_80114488; /* a movie plays */
extern short D_8011448C; /* layer 1's tiles less its page switches */
extern unsigned char D_80114490;
extern unsigned char D_80114498[]; /* each entity traced */
extern short D_801144C8; /* layers 1 and 2's tiles */
extern short D_801144CC; /* which of its edges */
extern short D_801144D0; /* layer 2's tiles */
extern short D_801144D4; /* the movie frame counted while movies are off */
extern unsigned char D_801144D8; /* the next of D_800E0638 to take */
extern unsigned char D_801144DC[][16]; /* a variable spelt out */
extern short D_8011451C[];

/* The shared rodata, defined in place below. */
static const int D_800A0270;
static const char D_800A0274[3];
static const char D_800A0278[4];
static const char D_800A027C[10];
static const char D_800A0288[3];
static const char D_800A028C[4];
static const char D_800A0290[10];
static const char D_800A029C[10];
static const char D_800A02A8[10];
static const char D_800A02B4[3];
static const char D_800A02B8[2];
static const char D_800A02BC[2];
static const char D_800A02C0[2];
static const char D_800A02C4[2];
static const char D_800A02C8[2];
static const char D_800A02CC[4];
static const char D_800A02D0[2];
static const char D_800A02D4[2];
static const char D_800A02D8[2];
static const char D_800A02DC[2];
static const char D_800A02E0[2];
static const char D_800A02E4[2];
static const char D_800A02E8[2];
static const char D_800A02EC[2];
static const char D_800A02F0[2];
static const char D_800A02F4[2];
static const char D_800A06B0[4];
static const char D_800A06B4[9];
static const char D_800A06C0[10];
static const char D_800A06CC[5];
static const char D_800A06D4[10];
static const char D_800A06E0[11];
#if !defined(NATIVE) || defined(NON_MATCHING)
static const char D_800A0810[5];
#endif
static const char D_800A0848[9];
static const char D_800A0854[6];
static const char D_800A08B0[8];
static const char D_800A08D0[12];
static const char D_800A0BE0[6];
static const char D_800A0C68[6];
#if !defined(NATIVE) || defined(NON_MATCHING)
static const char D_800A0C70[6];
#endif
static const char D_800A0C78[6];
static const char D_800A0C80[6];
static const char D_800A0F38[5];
static const char D_800A10DC[13];
static const char D_800A10EC[10];

/* The running script: its entity's position, the op's address, byte k of the op (the pointer added first, as the
 * game does), and the op trace. */
#define SCRIPT_POS D_800831FC[D_800722C4]
#define SCRIPT (D_8009C6DC + SCRIPT_POS)
#define OP(k) (D_8009C6DC + D_800831FC[D_800722C4])[k]
#define MODEL(entity) (&D_8009C544[D_8007EB98[entity]])
/* A call the game makes without the callee's prototype in sight (other parameter or return types than its
 * definition's): the cast to the type it saw gives its code. The PC calls through the real prototype. */
#ifdef NATIVE
#define VIEW(f, ...) (f)
#else
#define VIEW(f, ...) ((__VA_ARGS__)f)
#endif
/* An int function the game leaves by a bare return somewhere (its callers don't read the value then, or read whatever
 * $v0 holds): the PC returns 0 there. */
#ifdef NATIVE
#define RETURN_VOID return 0
#else
#define RETURN_VOID return
#endif
#define TRACE(name, len)                                                                                               \
    if (D_8009D820 & 3)                                                                                                \
    field_trace_op(name, len)

int field_run(void);
void field_load_mim(int unused, unsigned int *mim);
unsigned int field_read_pads();
void field_build_bg(SPRT_16 *spr16, SPRT *spr32, unsigned char *state, DR_MODE *mode);
void field_link_bg(FieldBuffer *buf);
void field_swing(FieldSwing *s);
void field_camera_mode_start(void);
void field_scroll_diagonal(FieldMap *map, DVECTOR *cam);
void field_camera_move(void);
void field_set_view(FieldBuffer *buf);
void field_place_player(void);
void field_models_update(int pad);
void field_pick_talk_target(void);
int field_dir_y(unsigned char i);
unsigned char field_direction_to(VECTOR *from, VECTOR *to, int *dist);
int field_walk_to_step(FieldModel *m, short reach);
int field_walk_mesh(WalkPos *tri, VECTOR *pos, VECTOR *move, VECTOR *wall);
void field_vec_sub(VECTOR *out, SVECTOR *a, SVECTOR *b);
int field_plane_height(VECTOR *a, VECTOR *b, VECTOR *p, SVECTOR *v);
int field_model_step(short i);
int field_model_bump(short i, VECTOR *p);
int field_check_lines(FieldModel *m, FieldLineEvent *e, VECTOR *last);
void field_check_line_talk(FieldModel *m, FieldLineEvent *e);
void field_lines_clear_talkable(FieldLineEvent *r);
void field_check_exits(FieldModel *m, FieldExit *e, VECTOR *last);
void field_check_triggers();
void field_triggers_reset(FieldTrigger *t);
void field_load_models(void);
void field_models_draw(unsigned int *ot);
void field_nothing(void);
void field_set_camera(void);
void field_step_movie(void);
void field_init_rain(FieldBuffer *buf);
void field_draw_rain(unsigned int *ot, LINE_F2 *line, MATRIX *camera, DR_MODE *mode);
void field_update_rain(void);
void field_step_encounter(void);
void field_init_arrows(SPRT_16 *s, DR_MODE *mode);
void field_draw_arrows(FieldBuffer *buf, MATRIX *camera, FieldExit *exits);
BsxModel *field_setup_bsx_models(ModelList *list, FigureFile *file, unsigned char *from_disc, char *bsx);
char *field_setup_figure_prims(Figure *m, char *work, int variant);
char *field_setup_part_prims(Part *p, char *prims, int relocate, int variant);
void field_load_tex_images(char *block);
void field_apply_tex_patches(int *block);
char *field_assign_model_slots(ModelList *list, char *data);
char *field_load_bcx_models(ModelList *list, FigureFile *file, char *dest, int tdb);
char *field_load_bcx(ModelList *list, FigureFile *file, char *dest, int i);
void field_draw_figure(Figure *m);
void field_project_part(Part *p);
void field_pose_figure(Figure *m, MATRIX *root, int anim, int frame);
void field_scale_figure(Figure *m, short scale, int force);
void field_scale_part(Part *p, short scale, int force);
void field_scale_anim(Anim *q, short scale, int force);
void field_clear_model_slots(void);
int field_run_model_handler(Figure *m, unsigned char *b, int idx, MATRIX *mat);
int field_light_figure(Figure *m, unsigned char *b);
void field_light_part_prims(Part *p);
int field_tint_figure(Figure *m, unsigned char *b);
void field_tint_part(Part *p, short x, short y, short z);
int field_load_face(Figure *m, unsigned char *b);
int field_bake_figure_light(Figure *m, unsigned char *b);
void field_bake_part_light(Part *p, int force);
int field_fade_figure(Figure *m, unsigned char *b);
void field_fade_part(Part *p, short x, short y, short z);
int field_fx_point_light(Figure *model, unsigned char *cmd);
void field_part_point_light(Part *part, SVECTOR *light);
void field_fx_bone_glow_init(Figure *model, int idx);
void field_draw_part_reflected(Part *part, SVECTOR *plane, MATRIX *turn, MATRIX *view);
void field_mirror_fade_part(Part *part);
void field_scripts_start(FieldState *state, FieldModel *models, ScriptHeader *scripts);
void field_scripts_frame(void *ot);
void field_reset_entities(void);
void field_run_init_scripts(void);
void field_mark_party_models(void);
void field_run_scripts(void);
void field_step_animations(void);
int field_request_event(short entity, short priority, short slot);
void field_init_debug_cursor(void);
void field_debug_cursor_toggle(void *ot);
void field_draw_debug_cursor(void *ot);
void field_debug_screen(short page, short entity);
void field_trace_value(const char *name, int value, int kind);
int field_compare_byte(void);
int field_compare_word(void);
int field_compare_u16(void);
int field_key_jump(unsigned short keys);
int field_request_script(int wait, int entity, int priority, int slot);
void field_clear_sound_request(void);
int field_send_music(void);
unsigned int field_music_offset(short n);
int field_move_to_entity(unsigned char target);
int field_face_entity(short target);
int field_turn_to_entity(short target);
int field_op_wsize(void);
void field_rect_clear(RECT *r);
void field_party_set(unsigned char *list);
void field_party_to_save(int unused);
void field_party_drop(unsigned char *party, unsigned char *dropped);
void field_party_fill(unsigned char *party, unsigned char *added);
short field_join_step(short entity, short speed);
short field_split_step(short entity, short x, short y, unsigned char direction, short speed);
void field_member_walk_start(short entity, short x, short y, short speed, unsigned short from_leader);
int field_model_end_move(short entity);
void field_model_set_turn(int entity, int from, int to);
int field_model_end_turn(short entity);
void field_debug_log(char *line);
void field_debug_message(const char *text);
void field_dialogue_init(void);
void field_window_reset(short w);
int field_window_close(short w);
void field_window_set_x19(short w, unsigned char x19, short flags);
void field_windows_clear(void);
void field_window_size(short w, short x, short y, short width, short height);
void field_window_move(short w, int dx, int dy);
void field_window_set_height(short w, short h);
int field_message(int w, int str);
int field_ask(int w, int str, int first, int last, short * choice);
void field_play_cursor_sound(void);
int field_message_open(short w, short str);
void field_win_open_step(short win);
void field_win_text_step(short win);
void field_win_scroll_step(short win);
void field_win_page_scroll_step(short win);
void field_win_text_clear(short win);
int field_win_close_step(short win);
int field_win_text_var(short win);
void field_text_decimal(unsigned short v, unsigned char *out);
void field_text_decimal_padded(unsigned short v, unsigned char *out);
void field_text_hex(unsigned short v, unsigned char *out);
int field_dialogue_to_string(short idx);
void field_set_char_name(short id, short idx);
void field_debug_menus_init(void);
void field_debug_menus_setup(void);
void field_debug_menu_place(short m, short x, short y, short w, short h);
void field_debug_menu_set_rect(short m, short x, short y, short w, short h);
void field_debug_menu_clear(short m);
void field_debug_menu_build(short m);
void field_debug_text(short m, short line, unsigned char *s, int x, int y);
int field_debug_menu_add(short m, const char *s);
int field_debug_menu_set_line(short m, short line, const char *s);
int field_debug_menu_set_colour(short m, short line, char attr);
void field_debug_menu_mark(short m, short v);
void field_debug_menu_set_rgb(short m, char r, char g, char b);
void field_debug_menu_put_away(short m);
void field_strcpy(char *dst, const char *src);
void field_strcat(char *dst, const char *src);
void field_hex1(int v, char *out);
void field_hex2(int v, char *out);
void field_hex4(int v, char *out);

/* end of declarations */

void field_load_map(void)
{
    if (!D_800965E8) {
        cd_read_lzs(DISC_FILE(D_800DA5B8[D_8009A05C].mim), (void *)0x80128000, 0);
        while (cd_step())
            ;
    } else {
        /* the .MIM was read ahead, packed (field_read_ahead) */
        while (cd_step())
            ;
        lzs_decode((void *)0x801B0000, (void *)0x80128000);
    }
    cd_read_lzs(DISC_FILE(D_800DA5B8[D_8009A05C].dat), (void *)0x80114FE4, 0);
    while (cd_step())
        ;
    D_800716C4 = *D_8009AD28;
    D_80071A54 = *D_8009C55C;
    D_8007E770 = *D_80070784;
    D_8008357C = (ModelEntry *)(D_8007E770 + 1);
}

void field_cancel_read_ahead(void)
{
    if (D_800965E8 == 1)
        cd_cancel();
    D_80071A5C = 0;
    D_800965E8 = 0;
}

/* Starts reading the nearest exit's background (.MIM) ahead, to 0x801B0000, unless leaving now or the read is on. */
void field_read_ahead(FieldModel *player, FieldExit *exits)
{
    int *pos = (int *)0x1F800000; /* the scratchpad */
    int nearest = 0x7FFFFFFF;
    int i, d;

    pos[0] = player->x >> 12;
    pos[1] = player->y >> 12;
    pos[2] = player->z >> 12;
    if (!D_8009ABF4.player_locked) {
        for (i = 0; i < 12; i++, exits++) {
            if (exits->map == 0x7FFF)
                continue;
            d = (exits->line.x0 - pos[0]) * (exits->line.x0 - pos[0]) +
                (exits->line.y0 - pos[1]) * (exits->line.y0 - pos[1]);
            if (d < nearest) {
                nearest = d;
                D_80095DD0 = exits->map;
            }
        }
    }
    if (D_8009ABF4.request == 3 || D_800E4D44 == 1 || D_8009ABF4.request == 2) {
        field_cancel_read_ahead();
        return;
    }
    if (D_80071A5C != D_80095DD0 && *&D_800DA5B8[D_80095DD0].mim.size <= 0x4DFFF) {
        field_cancel_read_ahead();
        D_80071A5C = D_80095DD0;
        if (D_80071A5C > 0x40)
            cd_read(DISC_FILE(D_800DA5B8[D_80071A5C].mim), (void *)0x801B0000, 0);
        else
            cd_read(DISC_FILE(D_800DEF80), (void *)0x801B0000, 0);
        D_800965E8 = 1;
    }
}

/* The field: sets up both buffers' draw environments, then loads each map (unless it is already in memory), sets it
 * up and runs it (field_run) until the game leaves the field. */
#ifdef NON_MATCHING
/* Which state fields GCC reaches by base register and which by %hi/%lo, the 0xFF fill loop not strength-reduced, and
 * D_800E48D8's branch layout. */
void field_main(void)
{
    RECT screen = {0, 0, 480, 472};
    int i;

    func_80044244(&D_800E4DF0[0].ot_last, 1);
    func_80044244(&D_800E4DF0[1].ot_last, 1);
    func_80044AC0(&D_800E4DF0[0].frame_env, &draw_env[0]);
    func_80044AC0(&D_800E4DF0[1].frame_env, &draw_env[1]);
    addPrim(&D_800E4DF0[0].ot_last, &D_800E4DF0[0].frame_env);
    addPrim(&D_800E4DF0[1].ot_last, &D_800E4DF0[1].frame_env);
    func_80043814(&D_80113F2C[0], 0, 8, 320, 224);
    func_80043814(&D_80113F2C[1], 0, 240, 320, 224);
    func_80043814(&D_80114154[0], 0, 8, 320, 224);
    func_80043814(&D_80114154[1], 0, 240, 320, 224);
    func_80043814(&D_8011420C[0], 0, 8, 320, 224);
    func_80043814(&D_8011420C[1], 0, 240, 320, 224);
    D_80113F2C[0].dtd = 1;
    D_80113F2C[1].dtd = 1;
    D_80114154[0].dtd = 1;
    D_80114154[1].dtd = 1;
    D_8011420C[0].dtd = 1;
    D_8011420C[1].dtd = 1;
    D_80113F2C[0].isbg = 0;
    D_80113F2C[1].isbg = 0;
    D_80114154[0].isbg = 0;
    D_80114154[1].isbg = 0;
    D_8011420C[0].isbg = 0;
    D_8011420C[1].isbg = 0;
    func_80044244(&D_800E4DF0[0].ot_first, 1);
    func_80044244(&D_800E4DF0[1].ot_first, 1);
    func_80044AC0(&D_800E4DF0[0].env[0], &D_80113F2C[0]);
    func_80044AC0(&D_800E4DF0[1].env[0], &D_80113F2C[1]);
    addPrim(&D_800E4DF0[0].ot_first, &D_800E4DF0[0].env[0]);
    addPrim(&D_800E4DF0[1].ot_first, &D_800E4DF0[1].env[0]);
    func_80043814(&D_80113FE4[0], 0, 8, 320, 224);
    func_80043814(&D_80113FE4[1], 0, 240, 320, 224);
    D_80113FE4[0].isbg = 0;
    D_80113FE4[1].isbg = 0;
    D_80113FE4[0].dtd = 1;
    D_80113FE4[1].dtd = 1;
    func_80043814(&D_8011409C[0], 0, 8, 320, 224);
    func_80043814(&D_8011409C[1], 0, 240, 320, 224);
    D_8011409C[0].isbg = 0;
    D_8011409C[1].isbg = 0;
    D_8011409C[0].dtd = 1;
    D_8011409C[1].dtd = 1;
    func_800128B8();
    D_8009ABF4.fade_type = 0;
    if (D_800965EC != 1 && D_800965EC != 2 && D_800965EC != 3 && D_800965EC != 5 && D_800965EC != 13)
        ClearImage(&screen, 0, 0, 0);

    do {
        field_nothing();
        D_80071A5C = 0;
        D_80095DD0 = 0;
        if ((D_800965EC == 1 || D_800965EC == 3) && !D_8009ABF4.fade_type) {
            copy_frame();
            D_8009ABF4.fade_type = 3;
            D_80071A58 = 3;
            D_8009ABF4.fade_level = 0;
            D_8007E768 = 0;
            D_80095DD4 = 1;
        }
        if (D_800965EC != 5 && D_800965EC != 13) {
            D_8007EB64 = (ScriptHeader **)0x80114FE4;
            D_8009A044 = (unsigned char **)0x80114FE8;
            D_8009D848 = (BgHeader **)0x80114FEC;
            D_80083578 = (FieldCamera **)0x80114FF0;
            D_8009AD28 = (FieldMap **)0x80114FF4;
            D_8009C55C = (EncounterTable **)0x80114FF8;
            D_80070784 = (ModelList **)0x80114FFC;
            field_load_map();
        }
        if (D_800965EC == 2) {
            D_8007EBE0 = 1;
            if (D_8007EBC8 == 1) {
                D_8007EBC8 = 0;
                D_8009C6D8 = 0;
                D_8007173C = 0;
                D_8009ABF4.request = 0;
            }
        }
        while (D_80095DD4)
            ;
        while (DrawSync(1))
            ;
        if (D_800965EC != 13) {
            D_8009ABF4.fade_type = 1;
            D_8009ABF4.fade_end = 16;
            D_8009ABF4.fade_level = 256;
            D_8009ABF4.fade_r = 0;
            D_8009ABF4.fade_g = 0;
            D_8009ABF4.fade_b = 0;
        }
        if (!D_800965EC || D_800965EC == 1 || D_800965EC == 3 || D_800965EC == 6 || D_800965EC == 8 ||
            D_800965EC == 7 || D_800965EC == 9 || D_800965EC == 11 || D_800965EC == 10) {
            D_8009ABF4.bg_scroll[0] = 0;
            D_8009ABF4.bg_scroll[1] = 0;
            D_8009ABF4.bg_scroll[2] = 0;
            D_8009ABF4.bg_scroll[3] = 0;
            D_8009ABF4.bg_depth[0] = 1;
            D_8009ABF4.bg_depth[1] = 0xFFF;
            D_8009A100 = 0;
            D_80071E38 = 0;
            D_80071E3C = 0;
            D_8009ABF4.view_offset = D_800716C4->focus;
            field_scripts_start(&D_8009ABF4, D_80074EA4, *D_8007EB64);
            D_80074EA4[(short)D_8009ABF4.player].facing = D_8009ABF4.arrival_facing;
            if (!(D_8009CBDC.banks[0x483] & 0x80))
                D_800E48D8 = 0;
            else
                D_800E48D8 = 0xFF;
            for (i = 15; i >= 0; i--)
                D_8009A048[i] = -1;
            field_triggers_reset(D_800716C4->triggers);
        } else {
            D_8009ABF4.result = 2;
        }
        field_mark_party_models();
        field_lines_clear_talkable(D_8007E7AC);
        D_800716D0 = 0;
        field_init_arrows(D_800E4DF0[0].arrows, &D_800E4DF0[0].arrow_mode);
        field_init_arrows(D_800E4DF0[1].arrows, &D_800E4DF0[1].arrow_mode);
        if (D_800965EC != 5 && D_800965EC != 13)
            field_load_mim(0, (unsigned int *)0x80128000);
        if (D_800965EC == 2) {
            snd_request.id = 0xF5;
            snd_submit_request();
            snd_request.id = 0x18;
            snd_request.arg[1] = 4;
            snd_request.arg[0] = (int)D_8009ABF4.music;
            snd_submit_request();
        }
        field_run();
        while (DrawSync(1))
            ;
        VSync(1);
        disp_env[0].isrgb24 = 0;
        disp_env[1].isrgb24 = 0;
        func_800444AC(&disp_env[frame]);
        PutDrawEnv(&draw_env[frame]);
        D_800965EC = 1;
        if (D_8009ABF4.request == 10 || D_8009ABF4.request == 26 || D_8009ABF4.request == 5)
            break;
        if (D_8009ABF4.request == 1) {
            D_8009ABF4.last_tri = D_8009A05C;
            D_8009A05C = D_8009ABF4.map;
            if (D_8009A05C != D_80071A5C)
                field_cancel_read_ahead();
            if (D_8009A05C >= 1 && D_8009A05C <= 64) {
                /* the world map */
                game_mode = 3;
                copy_frame();
                D_8009ABF4.fade_type = 3;
                D_80071A58 = 3;
                goto faded;
            }
        }
        if (D_8009ABF4.request == 12) {
            D_8009ABF4.last_tri = D_8009A05C;
            D_8009A05C = D_8009ABF4.map;
            /* a mini-game, by groups[0] */
            switch (D_8009ABF4.bg_groups[0]) {
            case 0:
                game_mode = 6;
                break;
            case 1:
                game_mode = 7;
                break;
            case 2:
                game_mode = 8;
                break;
            case 3:
                game_mode = 9;
                break;
            case 4:
                game_mode = 10;
                break;
            case 5:
                game_mode = 11;
                break;
            case 6:
                game_mode = 14;
                break;
            }
            break;
        }
        if (D_8009ABF4.request == 2 || D_8009ABF4.request == 13)
            break;
        if (game_mode == 5) {
            copy_frame();
            D_8009ABF4.fade_type = 13;
            D_80071A58 = 13;
        faded:
            D_8009ABF4.fade_level = 0;
            D_8007E768 = 0;
            D_80095DD4 = 1;
            break;
        }
    } while (game_mode != 13 && game_mode != 16);
    VSync(0);
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_main);
#endif

/* The field's frame loop: builds both buffers' backgrounds, then each frame reads the pads, runs the scripts, moves
 * the camera and the models, links and draws the buffer, and flips, until the field is left (a soft reset, a map
 * change, the menu, a battle, ...). Returns nothing: int only as the game declared it (implicit int), which keeps
 * $v0 live at the returns. */
int field_run(void)
{
    RECT clear24a = {0, 0, 480, 8};
    RECT clear24b = {0, 232, 480, 8};
    RECT clear24c = {0, 464, 480, 8};
    RECT clear16a = {0, 0, 320, 8};
    RECT clear16b = {0, 232, 320, 8};
    RECT clear16c = {0, 464, 320, 8};
    FieldBuffer *buf;
    short show;
    short mode;

    D_8007EB90 = 160;
    D_8007EB94 = 120;
    if (D_800965EC != 5 && D_800965EC != 13)
        field_load_models();
    D_800E4274 = (SVECTOR *)(*D_8009A044 + 4);
    D_80114458 = (unsigned short *)((unsigned char *)D_800E4274 + *(unsigned short *)*D_8009A044 * 24);
    if (D_800965EC != 5 && D_800965EC != 2 && D_800965EC != 13)
        field_place_player();
    field_build_bg(D_800E4DF0[0].spr16, D_800E4DF0[0].spr32, D_800E4DF0[0].state[0], D_800E4DF0[0].modes);
    field_build_bg(D_800E4DF0[1].spr16, D_800E4DF0[1].spr32, D_800E4DF0[1].state[0], D_800E4DF0[1].modes);
    show = 1;
    field_init_rain(&D_800E4DF0[0]);
    field_init_rain(&D_800E4DF0[1]);
    D_80114488 = 0;
    D_801142C8 = 0;
    D_800E4D44 = 0;
    D_80071C0C = 0;
    D_800965E8 = 0;
    for (;;) {
        if (!show)
            frame++;
        frame &= 1;
        D_8009ABF4.buffer = frame;
        buf = &D_800E4DF0[frame];
        func_80044244(buf->ot, 0x1000);
        func_80044244(&buf->ot2, 1);
        field_set_camera();
        D_80114454 = field_read_pads(&D_80071E38, &D_80071E3C);
        D_8009ABF4.movie_frame = movie_header->frameCount;
        field_scripts_frame(&buf->ot2);
        D_800965E0 = D_8009ABF4.player;
        field_camera_mode_start();
        field_camera_move();
        field_swing(&D_8009ABF4.shake_x);
        field_swing(&D_8009ABF4.shake_y);
        field_set_view(buf);
        field_read_ahead(&D_80074EA4[D_800965E0], D_800716C4->exits);
        if ((D_8009ABF4.keys[0] & 0x90F) == 0x90F) {
            /* L1 L2 R1 R2 Start Select: a soft reset */
            D_8009ABF4.request = 10;
            movie_stop();
        leave:
            field_cancel_read_ahead();
            RETURN_VOID;
        }
        if (D_8009ABF4.request == 1)
            RETURN_VOID;
        if (D_8009ABF4.request == 12)
            goto leave;
        if (D_8009ABF4.request == 13) {
            field_cancel_read_ahead();
            game_mode = 12;
            RETURN_VOID;
        }
        if (D_8009ABF4.request == 25) {
            mode = 16;
            goto set_mode;
        }
        if (D_8009ABF4.request == 15 || D_8009ABF4.request == 16 || D_8009ABF4.request == 17 || D_8009ABF4.request == 21 ||
            D_8009ABF4.request == 22 || D_8009ABF4.request == 23 || D_8009ABF4.request == 24) {
            mode = 13;
            goto set_mode;
        }
        if (D_8009ABF4.request == 6 || D_8009ABF4.request == 7 || D_8009ABF4.request == 9 || D_8009ABF4.request == 14 ||
            D_8009ABF4.request == 8 || D_8009ABF4.request == 18 || D_8009ABF4.request == 19) {
            mode = 5;
        set_mode:
            game_mode = mode;
            goto leave;
        }
        if ((D_80114454 & 0x10) && !D_8009ABF4.menu_off && !D_800E4D44 && !D_80114488) {
            /* triangle: the menu */
            game_mode = 5;
            D_8009ABF4.request = 9;
            D_8009ABF4.map = 0;
            goto leave;
        }
        if (D_8009ABF4.request == 5 || D_8009ABF4.request == 26)
            goto leave;
        if (D_8009ABF4.request == 2) {
            D_8009ABF4.arrival_x = D_80074EA4[D_800965E0].x / 4096;
            D_8009ABF4.arrival_y = D_80074EA4[D_800965E0].y / 4096;
            game_mode = 2;
            D_8009ABF4.arrival_triangle = D_80074EA4[D_800965E0].triangle;
            goto leave;
        }
        field_models_update(D_80114454);
        field_check_line_talk(&D_80074EA4[D_800965E0], D_8007E7AC);
        field_pick_talk_target();
        if (!D_80114488 || D_8009A060 == 1)
            field_link_bg(buf);
        field_models_draw(buf->ot);
        field_update_rain();
        field_draw_rain(buf->ot, buf->rain, &D_80071E40->m, &buf->rain_mode);
        field_draw_arrows(buf, &D_80071E40->m, D_800716C4->exits);
        func_800138EC();
        D_80114478 = VSync(1);
        while (DrawSync(1))
            ;
        D_8011447C = VSync(1);
        VSync(D_80114488 && D_800965E4 != 1 ? 3 : 2);
        if (show && !--show)
            SetDispMask(1);
        func_80043938(1);
        if (!D_80114488) {
            if (!D_801142C8)
                disp_env[frame].isrgb24 = 0;
            else
                D_801142C8 = 0;
        }
        func_800444AC(&disp_env[frame]);
        PutDrawEnv(&draw_env[frame]);
        if (!D_80114488) {
            ClearImage(&draw_env[frame].clip, 0, 0, 0);
        } else if (!disp_env[frame].isrgb24) {
            ClearImage(&clear16a, 0, 0, 0);
            ClearImage(&clear16b, 0, 0, 0);
            ClearImage(&clear16c, 0, 0, 0);
        } else {
            ClearImage(&clear24a, 0, 0, 0);
            ClearImage(&clear24b, 0, 0, 0);
            ClearImage(&clear24c, 0, 0, 0);
        }
        movie_display = &disp_env[frame];
        movie_target = (DISPENV *)&D_80113F2C[frame];
        field_step_movie();
        if (!D_8009ABF4.map_shown) {
            func_8004433C(&buf->ot_first);
            func_8004433C(&buf->ot[0xFFF]);
            func_8004433C(&buf->ot_last);
            if (D_8009ABF4.fade_type)
                func_8004433C(&D_8007E7A0[frame]);
        }
        func_8004433C(&buf->ot2);
    }
}

/* Uploads the map's .MIM: the palettes at (0, 480) and one or two 8-bit texture pages. */
#ifdef NON_MATCHING
/* GCC keeps &D_800E4DA4[0].length in a register (related-address CSE) where the game uses %hi/%lo at each access. */
void field_load_mim(int unused, unsigned int *mim)
{
    RECT clut[6];

    D_800E4D90.length = mim[0];
    D_800E4D90.x = ((unsigned short *)mim)[2];
    D_800E4D90.y = ((unsigned short *)mim)[3];
    D_800E4D90.w = ((unsigned short *)mim)[4];
    D_800E4D90.h = ((unsigned short *)mim)[5];
    mim += 3;
    D_800E4D90.pixels = mim;
    mim += D_800E4D90.length / 4 - 3;

    D_800E4DA4[0].image.length = *mim++;
    D_800E4DA4[0].image.x = ((unsigned short *)mim)[0];
    D_800E4DA4[0].image.y = ((unsigned short *)mim)[1];
    mim++;
    D_800E4DA4[0].image.w = ((unsigned short *)mim)[0] * 2;
    D_800E4DA4[0].image.h = ((unsigned short *)mim)[1];
    mim++;
    D_800E4DA4[0].image.pixels = mim;
    mim += D_800E4DA4[0].image.length / 4 - 3;

    D_800E4DA4[1].image.length = *mim++;
    D_800E4DA4[1].image.x = ((unsigned short *)mim)[0];
    D_800E4DA4[1].image.y = ((unsigned short *)mim)[1];
    mim++;
    D_800E4DA4[1].image.w = ((unsigned short *)mim)[0] * 2;
    D_800E4DA4[1].image.h = ((unsigned short *)mim)[1];
    mim++;
    D_800E4DA4[1].image.pixels = mim;

    clut[0].x = 0;
    clut[0].y = 480;
    clut[0].w = 256;
    clut[0].h = 16;
    DrawSync(0);
    func_80044000(clut, D_800E4D90.pixels);
    DrawSync(0);
    D_800E4DA4[0].image.tpage = LoadTPage(D_800E4DA4[0].image.pixels, 1, 0, D_800E4DA4[0].image.x, D_800E4DA4[0].image.y, D_800E4DA4[0].image.w, D_800E4DA4[0].image.h);
    if (D_800E4DA4[1].image.length) {
        DrawSync(0);
        D_800E4DA4[1].image.tpage = LoadTPage(D_800E4DA4[1].image.pixels, 1, 0, D_800E4DA4[1].image.x, D_800E4DA4[1].image.y, D_800E4DA4[1].image.w, D_800E4DA4[1].image.h);
    }
    DrawSync(0);
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_load_mim);
#endif

unsigned int field_read_pads(void)
{
    unsigned int prev;

    D_80114454 = func_8001C808();
    prev = D_8009AC5C;
    D_8009AC5C = D_80114454;
    D_8009AC60 = prev;
    D_8009AC64 = (D_8009AC5C ^ D_8009AC60) & D_8009AC5C;
    D_8009AC68 = (D_8009AC5C ^ D_8009AC60) & ~D_8009AC5C;
    D_80114454 = func_8001C8D4();
    prev = D_8009AC6C;
    D_8009AC6C = D_80114454;
    D_8009AC70 = prev;
    D_8009AC74 = (D_8009AC6C ^ D_8009AC70) & D_8009AC6C;
    D_8009AC78 = (D_8009AC6C ^ D_8009AC70) & ~D_8009AC6C;
    return D_80114454;
}

/* Builds the background's sprites (one buffer's): layers 1 and 2 as 16x16 sprites, 3 and 4 as 32x32 ones, with a
 * draw mode per page switch and per layer 2 tile, and each tile's flags and state bits into `state`. Layer 2's depth
 * is kept in its sprite's red and green. Layers 3 and 4's runs get their first tile's index. */
#ifdef NON_MATCHING
/* Scheduling of the two spilled counters (sp+0x20/0x28) and where mode++ and n-- go. */
void field_build_bg(SPRT_16 *spr16, SPRT *spr32, unsigned char *state, DR_MODE *mode)
{
    BgHeader *bg;
    short *run;
    BgTile16 *t16;
    BgTile16Ex *tex;
    unsigned short *page;
    short n, count16, count32;

    count16 = 0;
    count32 = 0;
    D_8011448C = 0;
    D_801144D0 = 0;
    bg = *D_8009D848;
    run = (short *)(bg + 1);
    t16 = (BgTile16 *)((char *)bg + bg->layer1);
    page = (unsigned short *)((char *)bg + bg->pages);
    while (1) {
        if (run[0] == 0x7FFF) {
            run++;
            break;
        }
        if (run[0] == 0x7FFE) {
            func_80044A68(mode, 0, 1, *page++, 0);
            D_8011448C++;
            mode++;
        } else {
            for (n = run[2]; n; n--) {
                SetSprt16(spr16);
                func_80046870(spr16, 1);
                func_80046848(spr16, 0);
                spr16->r0 = 0x80;
                spr16->g0 = 0x80;
                spr16->b0 = 0x80;
                spr16->x0 = t16->x;
                spr16->y0 = t16->y;
                spr16->u0 = t16->u;
                spr16->v0 = t16->v;
                spr16->clut = t16->clut;
                t16++;
                spr16++;
                state += 2;
                count16++;
            }
        }
        run += 3;
    }
    D_8011448C = count16 - D_8011448C;

    tex = (BgTile16Ex *)((char *)*D_8009D848 + (*D_8009D848)->layer2);
    while (1) {
        if (run[0] == 0x7FFF) {
            run++;
            break;
        }
        for (n = run[2]; n; n--) {
            func_80044A68(mode, 0, 1, tex->tpage, 0);
            D_801144D0++;
            SetSprt16(spr16);
            func_80046870(spr16, 1);
            mode++;
            if (!(tex->flags & 0x80))
                func_80046848(spr16, 0);
            else
                func_80046848(spr16, 1);
            spr16->r0 = tex->depth;
            spr16->g0 = tex->depth >> 8;
            spr16->b0 = 0x80;
            spr16->x0 = tex->x;
            spr16->y0 = tex->y;
            spr16->u0 = tex->u;
            spr16->v0 = tex->v;
            spr16->clut = tex->clut;
            state[0] = tex->flags;
            state[1] = tex->bits;
            tex++;
            spr16++;
            state += 2;
            count16++;
        }
        run += 3;
    }
    D_801144C8 = count16;

    D_8007EBD4 = (BgTile32 *)((char *)*D_8009D848 + (*D_8009D848)->layer34);
    while (1) {
        if (run[0] == 0x7FFF) {
            run++;
            break;
        }
        if (run[0] == 0x7FFE) {
            func_80044A68(mode++, 0, 1, *page++, 0);
        } else {
            run[1] = count32;
            for (n = run[2]; n; n--) {
                SetSprt(spr32);
                func_80046870(spr32, 1);
                if (!(D_8007EBD4->flags & 0x80))
                    func_80046848(spr32, 0);
                else
                    func_80046848(spr32, 1);
                spr32->r0 = 0x80;
                spr32->g0 = 0x80;
                spr32->b0 = 0x80;
                spr32->x0 = D_8007EBD4->x;
                spr32->y0 = D_8007EBD4->y;
                spr32->u0 = D_8007EBD4->u;
                spr32->v0 = D_8007EBD4->v;
                spr32->w = 32;
                spr32->h = 32;
                spr32->clut = D_8007EBD4->clut;
                state[0] = D_8007EBD4->flags;
                count32++;
                state[1] = D_8007EBD4->bits;
                D_8007EBD4++;
                spr32++;
                state += 2;
            }
        }
        run += 3;
    }
    while (1) {
        if (run[0] == 0x7FFF) {
            run++;
            break;
        }
        if (run[0] == 0x7FFE) {
            func_80044A68(mode++, 0, 1, *page++, 0);
        } else {
            run[1] = count32;
            for (n = run[2]; n; n--) {
                SetSprt(spr32);
                func_80046870(spr32, 1);
                if (!(D_8007EBD4->flags & 0x80))
                    func_80046848(spr32, 0);
                else
                    func_80046848(spr32, 1);
                spr32->r0 = 0x80;
                spr32->g0 = 0x80;
                spr32->b0 = 0x80;
                spr32->x0 = D_8007EBD4->x;
                spr32->y0 = D_8007EBD4->y;
                spr32->u0 = D_8007EBD4->u;
                spr32->v0 = D_8007EBD4->v;
                spr32->w = 32;
                spr32->h = 32;
                spr32->clut = D_8007EBD4->clut;
                state[0] = D_8007EBD4->flags;
                count32++;
                state[1] = D_8007EBD4->bits;
                D_8007EBD4++;
                spr32++;
                state += 2;
            }
        }
        run += 3;
    }
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_build_bg);
#endif

/* Links the background into a buffer's ordering table each frame: layer 1 at the back, culled by row and column;
 * layer 2 at each tile's depth with its page; layers 3 and 4 at their slots, wrapping tiles that left the view round
 * to its other side. Groups show only in the state bits D_8009ACE6 has on. */
#ifdef NON_MATCHING
/* Register allocation, and the run pointer's induction variable (&run[2] against &run[1]). */
void field_link_bg(FieldBuffer *buf)
{
    FieldMap *map;
    short *run;
    short n, i;
    unsigned char group;
    unsigned int *ot;

    run = (short *)(*D_8009D848 + 1);
    while (1) {
        if (run[0] == 0x7FFF) {
            run++;
            break;
        }
        if (run[0] == 0x7FFE) {
            addPrim(&buf->ot[0xFFF], &buf->modes[run[1]]);
        } else if (run[0] > D_80071A48[0].y - 0x100 && run[0] < D_80071A48[0].y) {
            for (i = run[1], n = run[2]; n; n--, i++) {
                if (buf->spr16[i].x0 > D_80071A48[0].x - 0x150 && buf->spr16[i].x0 < D_80071A48[0].x)
                    addPrim(&buf->ot[0xFFF], &buf->spr16[i]);
            }
        }
        run += 3;
    }

    while (1) {
        if (run[0] == 0x7FFF) {
            run++;
            break;
        }
        if (run[0] > D_80071A48[0].y - 0x100 && run[0] < D_80071A48[0].y) {
            for (i = run[1], n = run[2]; n; n--, i++) {
                if (buf->spr16[i].x0 > D_80071A48[0].x - 0x150 && buf->spr16[i].x0 < D_80071A48[0].x) {
                    group = buf->state[i][0] & 0x3F;
                    if (!group || D_8009ABF4.bg_groups[group] & buf->state[i][1]) {
                        ot = &buf->ot[buf->spr16[i].r0 + (buf->spr16[i].g0 << 8)];
                        addPrim(ot, &buf->spr16[i]);
                        addPrim(ot, &buf->modes[i - D_8011448C]);
                    }
                }
            }
        }
        run += 3;
    }

    map = D_800716C4;
    addPrim(&buf->ot[D_8009ABF4.bg_depth[1]], &buf->env[3]);
    while (1) {
        if (run[0] == 0x7FFF) {
            addPrim(&buf->ot[D_8009ABF4.bg_depth[1]], &buf->env[1]);
            run++;
            break;
        }
        if (run[0] == 0x7FFE) {
            addPrim(&buf->ot[D_8009ABF4.bg_depth[1]], &buf->modes[run[1] + D_801144D0]);
        } else {
            for (i = run[1], n = run[2]; n; n--, i++) {
                if (!(buf->spr32[i].x0 > D_80071A48[1].x - 0x160 && buf->spr32[i].x0 < D_80071A48[1].x)) {
                    if (buf->spr32[i].x0 < D_80071A48[1].x - 0xA0)
                        buf->spr32[i].x0 += map->wrap[0][0];
                    else
                        buf->spr32[i].x0 -= map->wrap[0][0];
                }
                if (!(buf->spr32[i].y0 > D_80071A48[1].y - 0x100 && buf->spr32[i].y0 < D_80071A48[1].y)) {
                    if (buf->spr32[i].y0 < D_80071A48[1].y - 0x70)
                        buf->spr32[i].y0 += map->wrap[0][1];
                    else
                        buf->spr32[i].y0 -= map->wrap[0][1];
                }
                group = buf->state[i + D_801144C8][0] & 0x3F;
                if (!group || D_8009ABF4.bg_groups[group] & buf->state[i + D_801144C8][1])
                    addPrim(&buf->ot[D_8009ABF4.bg_depth[1]], &buf->spr32[i]);
            }
        }
        run += 3;
    }

    map = D_800716C4;
    addPrim(&buf->ot[D_8009ABF4.bg_depth[0]], &buf->env[4]);
    while (1) {
        if (run[0] == 0x7FFF) {
            addPrim(&buf->ot[D_8009ABF4.bg_depth[0]], &buf->env[2]);
            run++;
            break;
        }
        if (run[0] == 0x7FFE) {
            addPrim(&buf->ot[D_8009ABF4.bg_depth[0]], &buf->modes[run[1] + D_801144D0]);
        } else {
            for (i = run[1], n = run[2]; n; n--, i++) {
                if (!(buf->spr32[i].x0 > D_80071A48[2].x - 0x160 && buf->spr32[i].x0 < D_80071A48[2].x)) {
                    if (buf->spr32[i].x0 < D_80071A48[2].x - 0xA0)
                        buf->spr32[i].x0 += map->wrap[1][0];
                    else
                        buf->spr32[i].x0 -= map->wrap[1][0];
                }
                if (!(buf->spr32[i].y0 > D_80071A48[2].y - 0x100 && buf->spr32[i].y0 < D_80071A48[2].y)) {
                    if (buf->spr32[i].y0 < D_80071A48[2].y - 0x70)
                        buf->spr32[i].y0 += map->wrap[1][1];
                    else
                        buf->spr32[i].y0 -= map->wrap[1][1];
                }
                if (buf->spr32[i].x0 > D_80071A48[2].x - 0x160 && buf->spr32[i].x0 < D_80071A48[2].x) {
                    group = buf->state[i + D_801144C8][0] & 0x3F;
                    if (!group || D_8009ABF4.bg_groups[group] & buf->state[i + D_801144C8][1])
                        addPrim(&buf->ot[D_8009ABF4.bg_depth[0]], &buf->spr32[i]);
                }
            }
        }
        run += 3;
    }
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_link_bg);
#endif

/* Linear easing: from + (to - from) * step / frames, dividing first when the product could overflow. */
int field_ease_linear(int from, int to, int frames, int step)
{
    int d = to - from;

    if (d > -0x80000 && d < 0x80000)
        from += d * step / frames;
    else
        from += d / frames * step;
    return from;
}

/* Smooth easing: a half cosine from `from` to `to` over `frames`. */
int field_ease_smooth(int from, int to, int frames, int step)
{
    int t = (step << 12) / frames / 32 - 0x80;
    int d = to - from;

    return from + (field_dir_y(t) + 0x1000) * d / 8192;
}

/* A field position to its background pixel through the map's camera. */
int field_project(SVECTOR *pos, DVECTOR *sxy)
{
    int p, flag, z;

    PushMatrix();
    SetRotMatrix(&D_80071E40->m);
    SetTransMatrix(&D_80071E40->m);
    SetGeomOffset(0, 0);
    z = RotTransPers(pos, (long *)sxy, (long *)&p, (long *)&flag);
    PopMatrix();
    return z;
}

void field_swing(FieldSwing *s)
{
    if (s->mode == 1) {
        if (!s->phase) {
            s->step = 0;
            s->from = 0;
            s->to = (short)(D_800E0638[s->index] * s->amplitude) / 256;
            s->phase = 1;
            s->index++;
        } else if (s->step > s->frames) {
            s->step = 0;
            s->from = s->to;
            if (s->from < 0)
                s->to = (short)(D_800E0638[s->index] * s->amplitude) / 256;
            else
                s->to = -(short)(D_800E0638[s->index] * s->amplitude) / 256;
            s->index++;
        } else {
            s->step++;
            s->value = field_ease_smooth(s->from, s->to, s->frames, s->step);
        }
    } else if (s->phase == 1) {
        if (s->step > s->frames) {
            s->from = s->to;
            s->step = 0;
            s->to = 0;
            s->phase = 0;
            s->index++;
        } else {
            s->step++;
            s->value = field_ease_smooth(s->from, s->to, s->frames, s->step);
        }
    } else if (s->frames == s->step) {
        s->value = 0;
    } else {
        s->step++;
        s->value = field_ease_smooth(s->from, s->to, s->frames, s->step);
    }
}

/* Applies the camera's mode once, on the first frame after it was set. */
void field_camera_mode_start(void)
{
    if (D_8009ABF4.scroll_state)
        return;
    switch (D_8009ABF4.scroll_mode) {
    case 0:
        D_8009A100 = 0;
        D_80071E38 = 0;
        D_80071E3C = 0;
        D_8009ABF4.scroll_state = 2;
        break;
    case 1:
        D_8009A100 = 1;
        D_8009ABF4.scroll_state = 1;
        break;
    case 2:
    case 3:
        D_8009A100 = 1;
        D_80075CF8 = 0;
        D_8009ABF4.scroll_state = 1;
        D_8009C558 = D_8009ABF4.scroll_frames;
        D_80075E14 = D_80071E38;
        D_80075E1C = D_80071E3C;
        break;
    case 4:
        D_8009A100 = 1;
        D_8009ABF4.scroll_state = 2;
        D_80071E38 = D_8009ABF4.scroll_x;
        D_80071E3C = D_8009ABF4.scroll_y;
        break;
    case 5:
    case 6:
        D_8009A100 = 1;
        D_80075CF8 = 0;
        D_8009ABF4.scroll_state = 1;
        D_8009C558 = D_8009ABF4.scroll_frames;
        D_80075E14 = D_80071E38;
        D_80075E1C = D_80071E3C;
        D_80075E18 = D_8009ABF4.scroll_x;
        D_80075E20 = D_8009ABF4.scroll_y;
        break;
    case 7:
    case 8:
    case 9:
        break;
    }
}

/* Scroll modes 1 and 2: puts the camera at its nearest point on a diagonal of its range, 1 from (X0, Y0) to (X1, Y1),
 * 2 from (X0, Y1) to (X1, Y0). Mode 2's squared length takes (min y - max y) * dy, not dy * dy, as the game does. */
#define X0 (map->scroll_min_x + 160)
#define X1 (map->scroll_max_x - 160)
#define Y0 (map->scroll_min_y + 120)
#define Y1 (map->scroll_max_y - 120)
#ifdef NON_MATCHING
/* Register naming only: v0 and v1 swap in the products. */
void field_scroll_diagonal(FieldMap *map, DVECTOR *cam)
{
    int t, len, x, y;

    if (map->scroll_mode == 1) {
        t = -((X0 - cam->vx) * (X1 - X0) + (Y0 - cam->vy) * (Y1 - Y0));
        len = ((X1 - X0) * (X1 - X0) + (Y1 - Y0) * (Y1 - Y0)) >> 8;
        x = t * (X1 - X0) / len;
        y = t * (Y1 - Y0) / len;
        cam->vx = (x >> 8) + X0;
        cam->vy = (y >> 8) + Y0;
    }
    if (map->scroll_mode == 2) {
        t = -((X0 - cam->vx) * (X1 - X0) + (Y1 - cam->vy) * (Y0 - Y1));
        len = ((X1 - X0) * (X1 - X0) + (map->scroll_min_y - map->scroll_max_y) * (Y0 - Y1)) >> 8;
        x = t * (X1 - X0) / len;
        y = t * (Y0 - Y1) / len;
        cam->vx = (x >> 8) + X0;
        cam->vy = (y >> 8) + Y1;
    }
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_scroll_diagonal);
#endif
#undef X0
#undef X1
#undef Y0
#undef Y1

/* Keeps the camera within the map's scroll box, less half the screen. */
void field_clamp_scroll(DVECTOR *cam)
{
    if (cam->vx > D_800716C4->scroll_max_x - 160)
        cam->vx = D_800716C4->scroll_max_x - 160;
    if (cam->vx < D_800716C4->scroll_min_x + 160)
        cam->vx = D_800716C4->scroll_min_x + 160;
    if (cam->vy > D_800716C4->scroll_max_y - 120)
        cam->vy = D_800716C4->scroll_max_y - 120;
    if (cam->vy < D_800716C4->scroll_min_y + 120)
        cam->vy = D_800716C4->scroll_min_y + 120;
}

/* The player's focus point (at the map's focus height) on the background. */
int field_player_focus(DVECTOR *sxy)
{
    unsigned char *player = &D_8009ABF4.scroll_model;
    SVECTOR pos;

    pos.vx = D_80074EA4[*player].x >> 12;
    pos.vy = D_80074EA4[*player].y >> 12;
    pos.vz = (D_80074EA4[*player].z >> 12) + D_8009ABF4.view_offset;
    return field_project(&pos, sxy);
}

/* Moves the camera each frame by its mode: on the player, eased to the player or eased to a point. */
void field_camera_move(void)
{
    DVECTOR player;

    if (D_8009ABF4.scroll_state != 1)
        return;
    switch (D_8009ABF4.scroll_mode) {
    case 0:
        break;
    case 1:
        field_player_focus(&player);
        field_clamp_scroll(&player);
        D_80071E38 = -player.vx;
        D_80071E3C = -player.vy;
        break;
    case 2:
        field_player_focus(&player);
        field_clamp_scroll(&player);
        D_80071E38 = field_ease_linear(D_80075E14, -player.vx, D_8009C558, D_80075CF8);
        D_80071E3C = field_ease_linear(D_80075E1C, -player.vy, D_8009C558, D_80075CF8);
        if (D_8009C558 == D_80075CF8)
            D_8009ABF4.scroll_state = 2;
        else
            D_80075CF8++;
        break;
    case 3:
        field_player_focus(&player);
        field_clamp_scroll(&player);
        D_80071E38 = field_ease_smooth(D_80075E14, -player.vx, D_8009C558, D_80075CF8);
        D_80071E3C = field_ease_smooth(D_80075E1C, -player.vy, D_8009C558, D_80075CF8);
        if (D_8009C558 == D_80075CF8)
            D_8009ABF4.scroll_state = 2;
        else
            D_80075CF8++;
        break;
    case 4:
        break;
    case 5:
        D_80071E38 = field_ease_linear(D_80075E14, D_80075E18, D_8009C558, D_80075CF8);
        D_80071E3C = field_ease_linear(D_80075E1C, D_80075E20, D_8009C558, D_80075CF8);
        if (D_8009C558 == D_80075CF8)
            D_8009ABF4.scroll_state = 2;
        else
            D_80075CF8++;
        break;
    case 6:
        D_80071E38 = field_ease_smooth(D_80075E14, D_80075E18, D_8009C558, D_80075CF8);
        D_80071E3C = field_ease_smooth(D_80075E1C, D_80075E20, D_8009C558, D_80075CF8);
        if (D_8009C558 == D_80075CF8)
            D_8009ABF4.scroll_state = 2;
        else
            D_80075CF8++;
        break;
    case 7:
    case 8:
    case 9:
        break;
    }
}

/* Places the camera for a frame: layers 3 and 4 scroll, the focus height eases, the view follows the player (in the
 * scroll box) unless the script or a movie holds it, and each of the buffer's draw areas gets its offset and the
 * shake. Buffer 1 is drawn 232 lines down. */
#define LAYER_SCROLL(c, k, a) \
    (short)(((c) * map->parallax[k][a] >> 8) + (map->start[k][a] >> 4)) % (map->wrap[k][a] << 4)
#ifdef NON_MATCHING
/* The map->start updates (the game stores the sum and reloads it) and register allocation in the long SetDrawEnv runs. */
void field_set_view(FieldBuffer *buf)
{
    FieldMap *map;
    SVECTOR pos;
    DVECTOR cam;
    short l3x, l3y, l4x, l4y;

    map = D_800716C4;
    map->start[0][0] += D_8009ABF4.bg_scroll[0];
    map->start[0][0] %= map->wrap[0][0] << 4;
    map->start[0][1] += D_8009ABF4.bg_scroll[1];
    map->start[0][1] %= map->wrap[0][1] << 4;
    map->start[1][0] += D_8009ABF4.bg_scroll[2];
    map->start[1][0] %= map->wrap[1][0] << 4;
    map->start[1][1] += D_8009ABF4.bg_scroll[3];
    map->start[1][1] %= map->wrap[1][1] << 4;
    SetGeomScreen(D_80071E40->h);

    if (!D_80114488 || D_8009ABF4.bg_movie) {
        if (!D_8009A100) {
            switch (D_8009ABF4.view_ease) {
            case 1:
                D_8009ABF4.view_offset = (unsigned char)field_ease_linear(D_8009ABF4.view_from, D_8009ABF4.view_to, D_8009ABF4.view_frames, D_8009ABF4.view_frame);
                if (D_8009ABF4.view_frame == D_8009ABF4.view_frames)
                    D_8009ABF4.view_ease = 3;
                else
                    D_8009ABF4.view_frame++;
                break;
            case 2:
                D_8009ABF4.view_offset = (unsigned char)field_ease_smooth(D_8009ABF4.view_from, D_8009ABF4.view_to, D_8009ABF4.view_frames, D_8009ABF4.view_frame);
                if (D_8009ABF4.view_frame == D_8009ABF4.view_frames)
                    D_8009ABF4.view_ease = 3;
                else
                    D_8009ABF4.view_frame++;
                break;
            }
            /* the player's point with the model's offsets: where the focus would be unclamped, for D_80114464/68 */
            pos.vx = (D_80074EA4[D_800965E0].x >> 12) + D_80074EA4[D_800965E0].ofs[0].cur;
            pos.vy = (D_80074EA4[D_800965E0].y >> 12) + D_80074EA4[D_800965E0].ofs[1].cur;
            pos.vz = (D_80074EA4[D_800965E0].z >> 12) + D_80074EA4[D_800965E0].ofs[2].cur + (D_8009ABF4.scale >> 2);
            field_project(&pos, &cam);
            D_80114464 = cam.vx + D_8007EB90;
            pos.vx = D_80074EA4[D_800965E0].x >> 12;
            D_80114468 = cam.vy + D_8007EB94;
            pos.vy = D_80074EA4[D_800965E0].y >> 12;
            pos.vz = (D_80074EA4[D_800965E0].z >> 12) + D_8009ABF4.view_offset;
            D_800E48EC = field_project(&pos, &cam);
            D_800E48E4 = cam;
            field_clamp_scroll(&cam);
            field_scroll_diagonal(D_800716C4, &cam);
            map = D_800716C4;
            l3x = LAYER_SCROLL(cam.vx, 0, 0);
            l3y = LAYER_SCROLL(cam.vy, 0, 1);
            l4x = LAYER_SCROLL(cam.vx, 1, 0);
            l4y = LAYER_SCROLL(cam.vy, 1, 1);
            D_80114468 -= cam.vy;
            D_80114464 -= cam.vx;
            if (buf == &D_800E4DF0[0]) {
                D_80113F2C[0].ofs[0] = D_8009ABF4.shake_x.value + (D_8007EB90 - cam.vx);
                D_80113F2C[0].ofs[1] = D_8009ABF4.shake_y.value + (D_8007EB94 - cam.vy);
                func_80044AC0(&buf->env[0], &D_80113F2C[0]);
                D_80114154[0].ofs[0] = D_8009ABF4.shake_x.value + (D_8007EB90 - cam.vx);
                D_80114154[0].ofs[1] = D_8009ABF4.shake_y.value + (D_8007EB94 - cam.vy);
                func_80044AC0(&buf->env[3], &D_80114154[0]);
                D_8011420C[0].ofs[0] = D_8009ABF4.shake_x.value + (D_8007EB90 - cam.vx);
                D_8011420C[0].ofs[1] = D_8009ABF4.shake_y.value + (D_8007EB94 - cam.vy);
                func_80044AC0(&buf->env[4], &D_8011420C[0]);
                D_80113FE4[0].ofs[0] = D_8009ABF4.shake_x.value + (D_8007EB90 - l3x);
                D_80113FE4[0].ofs[1] = D_8009ABF4.shake_y.value + (D_8007EB94 - l3y);
                func_80044AC0(&buf->env[1], &D_80113FE4[0]);
                D_8011409C[0].ofs[0] = D_8009ABF4.shake_x.value + (D_8007EB90 - l4x);
                D_8011409C[0].ofs[1] = D_8009ABF4.shake_y.value + (D_8007EB94 - l4y);
                func_80044AC0(&buf->env[2], &D_8011409C[0]);
            } else {
                D_80113F2C[1].ofs[0] = D_8009ABF4.shake_x.value + (D_8007EB90 - cam.vx);
                D_80113F2C[1].ofs[1] = D_8009ABF4.shake_y.value + (D_8007EB94 - cam.vy) + 232;
                func_80044AC0(&D_800E4DF0[1].env[0], &D_80113F2C[1]);
                D_80114154[1].ofs[0] = D_8009ABF4.shake_x.value + (D_8007EB90 - cam.vx);
                D_80114154[1].ofs[1] = D_8009ABF4.shake_y.value + (D_8007EB94 - cam.vy) + 232;
                func_80044AC0(&D_800E4DF0[1].env[3], &D_80114154[1]);
                D_8011420C[1].ofs[0] = D_8009ABF4.shake_x.value + (D_8007EB90 - cam.vx);
                D_8011420C[1].ofs[1] = D_8009ABF4.shake_y.value + (D_8007EB94 - cam.vy) + 232;
                func_80044AC0(&D_800E4DF0[1].env[4], &D_8011420C[1]);
                D_80113FE4[1].ofs[0] = D_8009ABF4.shake_x.value + (D_8007EB90 - l3x);
                D_80113FE4[1].ofs[1] = D_8009ABF4.shake_y.value + (D_8007EB94 - l3y) + 232;
                func_80044AC0(&D_800E4DF0[1].env[1], &D_80113FE4[1]);
                D_8011409C[1].ofs[0] = D_8009ABF4.shake_x.value + (D_8007EB90 - l4x);
                D_8011409C[1].ofs[1] = D_8009ABF4.shake_y.value + (D_8007EB94 - l4y) + 232;
                func_80044AC0(&D_800E4DF0[1].env[2], &D_8011409C[1]);
            }
            D_80071E38 = -cam.vx;
            D_80071E3C = -cam.vy;
            D_80071A48[0].x = cam.vx + 320 - D_8007EB90 - D_8009ABF4.shake_x.value;
            D_80071A48[1].x = l3x + 320 - D_8007EB90 - D_8009ABF4.shake_x.value;
            D_80071A48[1].y = l3y + 232 - D_8007EB94 - D_8009ABF4.shake_y.value;
            D_80071A48[0].y = cam.vy + 232 - D_8007EB94 - D_8009ABF4.shake_y.value;
            D_80071A48[2].x = l4x + 320 - D_8007EB90 - D_8009ABF4.shake_x.value;
            D_80071A48[2].y = l4y + 232 - D_8007EB94 - D_8009ABF4.shake_y.value;
        } else {
            map = D_800716C4;
            l3x = LAYER_SCROLL(-D_80071E38, 0, 0);
            l3y = LAYER_SCROLL(-D_80071E3C, 0, 1);
            l4x = LAYER_SCROLL(-D_80071E38, 1, 0);
            l4y = LAYER_SCROLL(-D_80071E3C, 1, 1);
            if (buf == &D_800E4DF0[0]) {
                D_80113F2C[0].ofs[0] = D_8009ABF4.shake_x.value + (D_8007EB90 - D_80071E40->ofs_x + D_80071E38);
                D_80113F2C[0].ofs[1] = D_8009ABF4.shake_y.value + (D_8007EB94 + D_80071E40->ofs_y + D_80071E3C);
                func_80044AC0(&buf->env[0], &D_80113F2C[0]);
                D_80114154[0].ofs[0] = D_8009ABF4.shake_x.value + (D_8007EB90 - D_80071E40->ofs_x + D_80071E38);
                D_80114154[0].ofs[1] = D_8009ABF4.shake_y.value + (D_8007EB94 + D_80071E40->ofs_y + D_80071E3C);
                func_80044AC0(&buf->env[3], &D_80114154[0]);
                D_8011420C[0].ofs[0] = D_8009ABF4.shake_x.value + (D_8007EB90 - D_80071E40->ofs_x + D_80071E38);
                D_8011420C[0].ofs[1] = D_8009ABF4.shake_y.value + (D_8007EB94 + D_80071E40->ofs_y + D_80071E3C);
                func_80044AC0(&buf->env[4], &D_8011420C[0]);
                D_80113FE4[0].ofs[0] = D_8009ABF4.shake_x.value + (D_8007EB90 - D_80071E40->ofs_x - l3x);
                D_80113FE4[0].ofs[1] = D_8009ABF4.shake_y.value + (D_8007EB94 + D_80071E40->ofs_y - l3y);
                func_80044AC0(&buf->env[1], &D_80113FE4[0]);
                D_8011409C[0].ofs[0] = D_8009ABF4.shake_x.value + (D_8007EB90 - D_80071E40->ofs_x - l4x);
                D_8011409C[0].ofs[1] = D_8009ABF4.shake_y.value + (D_8007EB94 + D_80071E40->ofs_y - l4y);
                func_80044AC0(&buf->env[2], &D_8011409C[0]);
            } else {
                D_80113F2C[1].ofs[0] = D_8009ABF4.shake_x.value + (D_8007EB90 - D_80071E40->ofs_x + D_80071E38);
                D_80113F2C[1].ofs[1] = D_8009ABF4.shake_y.value + (D_8007EB94 + D_80071E40->ofs_y + D_80071E3C) + 232;
                func_80044AC0(&D_800E4DF0[1].env[0], &D_80113F2C[1]);
                D_80114154[1].ofs[0] = D_8009ABF4.shake_x.value + (D_8007EB90 - D_80071E40->ofs_x + D_80071E38);
                D_80114154[1].ofs[1] = D_8009ABF4.shake_y.value + (D_8007EB94 + D_80071E40->ofs_y + D_80071E3C) + 232;
                func_80044AC0(&D_800E4DF0[1].env[3], &D_80114154[1]);
                D_8011420C[1].ofs[0] = D_8009ABF4.shake_x.value + (D_8007EB90 - D_80071E40->ofs_x + D_80071E38);
                D_8011420C[1].ofs[1] = D_8009ABF4.shake_y.value + (D_8007EB94 + D_80071E40->ofs_y + D_80071E3C) + 232;
                func_80044AC0(&D_800E4DF0[1].env[4], &D_8011420C[1]);
                D_80113FE4[1].ofs[0] = D_8009ABF4.shake_x.value + (D_8007EB90 - D_80071E40->ofs_x - l3x);
                D_80113FE4[1].ofs[1] = D_8009ABF4.shake_y.value + (D_8007EB94 + D_80071E40->ofs_y - l3y) + 232;
                func_80044AC0(&D_800E4DF0[1].env[1], &D_80113FE4[1]);
                D_8011409C[1].ofs[0] = D_8009ABF4.shake_x.value + (D_8007EB90 - D_80071E40->ofs_x - l4x);
                D_8011409C[1].ofs[1] = D_8009ABF4.shake_y.value + (D_8007EB94 + D_80071E40->ofs_y - l4y) + 232;
                func_80044AC0(&D_800E4DF0[1].env[2], &D_8011409C[1]);
            }
            D_80071A48[0].x = 320 - D_80071E38 - D_8007EB90 - D_8009ABF4.shake_x.value;
            D_80071A48[0].y = 232 - D_80071E3C - D_8007EB94 - D_8009ABF4.shake_y.value;
            D_80071A48[1].x = l3x + 320 - D_8007EB90 - D_8009ABF4.shake_x.value;
            D_80071A48[1].y = l3y + 232 - D_8007EB94 - D_8009ABF4.shake_y.value;
            D_80071A48[2].x = l4x + 320 - D_8007EB90 - D_8009ABF4.shake_x.value;
            D_80071A48[2].y = l4y + 232 - D_8007EB94 - D_8009ABF4.shake_y.value;
        }
    } else {
        if (D_8009ABF4.move_cam == 1) {
            if (buf == &D_800E4DF0[0]) {
                D_80113F2C[0].ofs[0] = D_8007EB90 + D_80071E38;
                D_80113F2C[0].ofs[1] = D_8007EB94 + D_80071E3C;
                func_80044AC0(&buf->env[0], &D_80113F2C[0]);
            } else {
                D_80113F2C[1].ofs[0] = D_8007EB90 + D_80071E38;
                D_80113F2C[1].ofs[1] = D_8007EB94 + D_80071E3C + 232;
                func_80044AC0(&D_800E4DF0[1].env[0], &D_80113F2C[1]);
            }
        } else if (buf == &D_800E4DF0[0]) {
            D_80113F2C[0].ofs[0] = D_8007EB90 - D_80071E40->ofs_x;
            D_80113F2C[0].ofs[1] = D_8007EB94 + D_80071E40->ofs_y;
            func_80044AC0(&buf->env[0], &D_80113F2C[0]);
        } else {
            D_80113F2C[1].ofs[0] = D_8007EB90 - D_80071E40->ofs_x;
            D_80113F2C[1].ofs[1] = D_8007EB94 + D_80071E40->ofs_y + 232;
            func_80044AC0(&D_800E4DF0[1].env[0], &D_80113F2C[1]);
        }
    }
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_set_view);
#endif
#undef LAYER_SCROLL

/* Puts the player where the map was entered: at (x, y) on its triangle's plane, or the triangle's middle; sets its
 * size. Then clears every model's pad turn. */
void field_place_player(void)
{
    VECTOR e1, e2, p;
    short i;

    if (!D_8009ABF4.player_locked) {
        D_800965E0 = D_8009ABF4.player;
        D_80074EA4[D_800965E0].triangle = D_8009ABF4.arrival_triangle;
        if (D_8009ABF4.arrival_x == 0x7FFF) {
            D_80074EA4[D_800965E0].x = ((D_800E4274[D_80074EA4[D_800965E0].triangle * 3].vx +
                                         D_800E4274[D_80074EA4[D_800965E0].triangle * 3 + 1].vx +
                                         D_800E4274[D_80074EA4[D_800965E0].triangle * 3 + 2].vx) /
                                        3)
                                       << 12;
            D_80074EA4[D_800965E0].y = ((D_800E4274[D_80074EA4[D_800965E0].triangle * 3].vy +
                                         D_800E4274[D_80074EA4[D_800965E0].triangle * 3 + 1].vy +
                                         D_800E4274[D_80074EA4[D_800965E0].triangle * 3 + 2].vy) /
                                        3)
                                       << 12;
            D_80074EA4[D_800965E0].z = ((D_800E4274[D_80074EA4[D_800965E0].triangle * 3].vz +
                                         D_800E4274[D_80074EA4[D_800965E0].triangle * 3 + 1].vz +
                                         D_800E4274[D_80074EA4[D_800965E0].triangle * 3 + 2].vz) /
                                        3)
                                       << 12;
        } else {
            D_80074EA4[D_800965E0].x = D_8009ABF4.arrival_x << 12;
            D_80074EA4[D_800965E0].y = D_8009ABF4.arrival_y << 12;
            field_vec_sub(&e1, &D_800E4274[D_80074EA4[D_800965E0].triangle * 3 + 1],
                         &D_800E4274[D_80074EA4[D_800965E0].triangle * 3]);
            field_vec_sub(&e2, &D_800E4274[D_80074EA4[D_800965E0].triangle * 3 + 2],
                         &D_800E4274[D_80074EA4[D_800965E0].triangle * 3 + 1]);
            p.vx = D_8009ABF4.arrival_x;
            p.vy = D_8009ABF4.arrival_y;
            D_80074EA4[D_800965E0].z =
                field_plane_height(&e1, &e2, &p, &D_800E4274[D_80074EA4[D_800965E0].triangle * 3]) << 12;
        }
        D_80074EA4[D_800965E0].radius = (D_8009ABF4.scale * 17) >> 8;
        D_80074EA4[D_800965E0].speed = D_8009ABF4.scale * 2;
        D_80074EA4[D_800965E0].anim_speed = 0x10;
    }
    for (i = 0; i < D_8009ABF4.models; i++)
        D_80074EA4[i].turn = 0;
}

void field_pad_turn(int unused, short i)
{
    if (D_8009ABF4.player_locked)
        return;
    if (D_8009ABF4.keys_alt[0] & 8)
        D_80074EA4[i].turn = 0xE0;
    else if (D_8009ABF4.keys_alt[0] & 4)
        D_80074EA4[i].turn = 0x20;
    else
        D_80074EA4[i].turn = 0;
}

/* Advances model i's animation: the player's loops, the others stop at their last frame. */
void field_model_animate(int i)
{
    Anim *anims;
    Figure *lm;
    int n;

    n = D_8008357C[i].slot;
    if (n == 0xFF)
        return;
    lm = &D_8004A62C->figures[n];
    anims = (Anim *)(lm->anims + lm->base);
    if (D_8009ABF4.frozen)
        return;
    D_80074EA4[i].frame += D_80074EA4[i].anim_speed;
    if (i == D_800965E0 && !D_8009ABF4.player_locked) {
        D_80074EA4[i].last_frame = anims[D_80074EA4[i].anim].nframes - 1;
        if (D_80074EA4[i].last_frame << 4 < D_80074EA4[i].frame)
            D_80074EA4[i].frame = 0;
    } else if (D_80074EA4[i].last_frame << 4 < D_80074EA4[i].frame)
        D_80074EA4[i].frame = D_80074EA4[i].last_frame << 4;
}

/* The models' frame, given the pad's buttons: shown or not, turns, offsets, the player's walk by the pad, walks to a
 * point, jumps and climbs (a climb by the pad for the player, by itself for the others). */
#define GRAVITY -16000
#ifdef NON_MATCHING
/* Register allocation and the frame (0xB8 against the game's 0x98); the case and loop structure is the game's. */
void field_models_update(int pad)
{
    VECTOR e1, e2, p;
    Anim *anims;
    Figure *lm;
    short i;
    int n, moved;

    for (i = 0; i < D_8009ABF4.models; i++) {
        n = D_8008357C[i].slot;
        if (n == 0xFF)
            continue;
        if (D_80074EA4[i].visible == 1)
            D_8004A62C->figures[n].on = 1;
        else
            D_8004A62C->figures[n].on = 0;
    }

    for (i = 0; i < D_8009ABF4.models; i++) {
        switch (D_80074EA4[i].turn_ease) {
        case 1:
            D_80074EA4[i].facing = field_ease_linear(D_80074EA4[i].turn_from, D_80074EA4[i].turn_to,
                                                D_80074EA4[i].turn_frames, D_80074EA4[i].turn_frame);
            if (D_80074EA4[i].turn_frame == D_80074EA4[i].turn_frames)
                D_80074EA4[i].turn_ease = 3;
            else
                D_80074EA4[i].turn_frame++;
            break;
        case 2:
            D_80074EA4[i].facing = field_ease_smooth(D_80074EA4[i].turn_from, D_80074EA4[i].turn_to,
                                                D_80074EA4[i].turn_frames, D_80074EA4[i].turn_frame);
            if (D_80074EA4[i].turn_frame == D_80074EA4[i].turn_frames)
                D_80074EA4[i].turn_ease = 3;
            else
                D_80074EA4[i].turn_frame++;
            break;
        }
    }

    for (i = 0; i < D_8009ABF4.models; i++) {
        switch (D_80074EA4[i].ofs_ease) {
        case 1:
            D_80074EA4[i].ofs[0].cur = field_ease_linear(D_80074EA4[i].ofs[0].from, D_80074EA4[i].ofs[0].to,
                                               D_80074EA4[i].ofs_frames, D_80074EA4[i].ofs_frame);
            D_80074EA4[i].ofs[1].cur = field_ease_linear(D_80074EA4[i].ofs[1].from, D_80074EA4[i].ofs[1].to,
                                               D_80074EA4[i].ofs_frames, D_80074EA4[i].ofs_frame);
            D_80074EA4[i].ofs[2].cur = field_ease_linear(D_80074EA4[i].ofs[2].from, D_80074EA4[i].ofs[2].to,
                                               D_80074EA4[i].ofs_frames, D_80074EA4[i].ofs_frame);
            if (D_80074EA4[i].ofs_frame == D_80074EA4[i].ofs_frames)
                D_80074EA4[i].ofs_ease = 3;
            else
                D_80074EA4[i].ofs_frame++;
            if (i == D_800965E0)
                field_lines_clear_talkable(D_8007E7AC);
            break;
        case 2:
            D_80074EA4[i].ofs[0].cur = field_ease_smooth(D_80074EA4[i].ofs[0].from, D_80074EA4[i].ofs[0].to,
                                               D_80074EA4[i].ofs_frames, D_80074EA4[i].ofs_frame);
            D_80074EA4[i].ofs[1].cur = field_ease_smooth(D_80074EA4[i].ofs[1].from, D_80074EA4[i].ofs[1].to,
                                               D_80074EA4[i].ofs_frames, D_80074EA4[i].ofs_frame);
            D_80074EA4[i].ofs[2].cur = field_ease_smooth(D_80074EA4[i].ofs[2].from, D_80074EA4[i].ofs[2].to,
                                               D_80074EA4[i].ofs_frames, D_80074EA4[i].ofs_frame);
            if (D_80074EA4[i].ofs_frame == D_80074EA4[i].ofs_frames)
                D_80074EA4[i].ofs_ease = 3;
            else
                D_80074EA4[i].ofs_frame++;
            if (i == D_800965E0)
                field_lines_clear_talkable(D_8007E7AC);
            break;
        }
    }

    /* The player by the pad: up 0x1000, right 0x2000, down 0x4000, left 0x8000, run 0x40. */
    for (i = 0; i < D_8009ABF4.models; i++) {
        if (D_80074EA4[i].move_mode)
            continue;
        if (i == D_800965E0 && D_8009ABF4.player_locked != 1) {
            field_pad_turn(pad, i);
            D_80074EA4[D_800965E0].anim = D_8009ABF4.player_anim[0];
            if (pad & 0x40) {
                if (!D_8009ABF4.bg_movie)
                    D_80074EA4[D_800965E0].speed = D_8009ABF4.scale * 8;
                else
                    D_80074EA4[D_800965E0].speed = D_8009ABF4.scale * 12;
            } else {
                if (!D_8009ABF4.bg_movie)
                    D_80074EA4[D_800965E0].speed = D_8009ABF4.scale * 2;
                else
                    D_80074EA4[D_800965E0].speed = D_8009ABF4.scale * 3;
            }
            if (pad & 0xF000) {
                if (pad & 0x1000) {
                    D_80074EA4[i].dir = 0;
                    if (pad & 0x8000)
                        D_80074EA4[i].dir = 0x20;
                    if (pad & 0x2000)
                        D_80074EA4[i].dir = 0xE0;
                } else if (pad & 0x4000) {
                    D_80074EA4[i].dir = 0x80;
                    if (pad & 0x8000)
                        D_80074EA4[i].dir = 0x60;
                    if (pad & 0x2000)
                        D_80074EA4[i].dir = 0xA0;
                } else {
                    if (pad & 0x2000)
                        D_80074EA4[i].dir = 0xC0;
                    if (pad & 0x8000)
                        D_80074EA4[i].dir = 0x40;
                }
                D_80074EA4[i].dir += D_800716C4->turn + D_80074EA4[i].turn;
                moved = field_model_step(i);
                if (!D_80074EA4[i].keep_facing)
                    D_80074EA4[i].facing = D_80074EA4[i].dir;
                if (D_8009ABF4.request != 1 && moved == 1)
                    field_step_encounter();
            }
        }
        field_model_animate(i);
    }

    for (i = 0; i < D_8009ABF4.models; i++) {
        if (D_80074EA4[i].move_mode != 1 || D_8009ABF4.frozen == 1)
            continue;
        D_80074EA4[i].turn = 0;
        if (!field_walk_to_step(&D_80074EA4[i], D_80074EA4[i].reach))
            D_80074EA4[i].move_state = 2;
        else {
            D_80074EA4[i].move_state = 1;
            field_model_step(i);
            if (!D_80074EA4[i].keep_facing)
                D_80074EA4[i].facing = D_80074EA4[i].dir;
        }
        field_model_animate(i);
        if (i == D_800965E0)
            field_lines_clear_talkable(D_8007E7AC);
    }

    for (i = 0; i < D_8009ABF4.models; i++) {
        if (D_80074EA4[i].move_mode != 3)
            continue;
        if (!D_80074EA4[i].move_state) {
            D_80074EA4[i].from_x = D_80074EA4[i].x;
            D_80074EA4[i].from_y = D_80074EA4[i].y;
            D_80074EA4[i].from_z = D_80074EA4[i].z;
            D_80074EA4[i].turn = 0;
            field_vec_sub(&e1, &D_800E4274[D_80074EA4[i].to_triangle * 3 + 1],
                         &D_800E4274[D_80074EA4[i].to_triangle * 3]);
            field_vec_sub(&e2, &D_800E4274[D_80074EA4[i].to_triangle * 3 + 2],
                         &D_800E4274[D_80074EA4[i].to_triangle * 3 + 1]);
            p.vx = D_80074EA4[i].to_x / 4096;
            p.vy = D_80074EA4[i].to_y / 4096;
            D_80074EA4[i].to_z = field_plane_height(&e1, &e2, &p, &D_800E4274[D_80074EA4[i].to_triangle * 3]) << 12;
            D_80074EA4[i].step = 0;
            D_80074EA4[i].move_state = 1;
            /* the speed up that lands it on the target's floor after steps frames */
            D_80074EA4[i].jump_speed = (D_80074EA4[i].to_z - D_80074EA4[i].from_z) / D_80074EA4[i].steps -
                                       D_80074EA4[i].steps * GRAVITY / 2;
        } else if (D_80074EA4[i].step == D_80074EA4[i].steps) {
            D_80074EA4[i].move_state = 2;
            D_80074EA4[i].triangle = D_80074EA4[i].to_triangle;
        } else {
            D_80074EA4[i].step++;
            D_80074EA4[i].x = field_ease_linear(D_80074EA4[i].from_x, D_80074EA4[i].to_x, D_80074EA4[i].steps,
                                           D_80074EA4[i].step);
            D_80074EA4[i].y = field_ease_linear(D_80074EA4[i].from_y, D_80074EA4[i].to_y, D_80074EA4[i].steps,
                                           D_80074EA4[i].step);
            D_80074EA4[i].z = D_80074EA4[i].step * D_80074EA4[i].jump_speed +
                              D_80074EA4[i].step * (D_80074EA4[i].step * GRAVITY) / 2 + D_80074EA4[i].from_z;
        }
        field_model_animate(i);
        if (i == D_800965E0)
            field_lines_clear_talkable(D_8007E7AC);
    }

    /* Climbs up or down (mode 4) by up and down, the sense by reach. */
    for (i = 0; i < D_8009ABF4.models; i++) {
        if (D_80074EA4[i].move_mode != 4 || (n = D_8008357C[i].slot) == 0xFF)
            continue;
        lm = &D_8004A62C->figures[n];
        anims = (Anim *)(lm->anims + lm->base);
        if (!D_80074EA4[i].move_state) {
            D_80074EA4[i].from_x = D_80074EA4[i].x;
            D_80074EA4[i].from_y = D_80074EA4[i].y;
            D_80074EA4[i].from_z = D_80074EA4[i].z;
            D_80074EA4[i].turn = 0;
            e1.vx = (D_80074EA4[i].to_x - D_80074EA4[i].from_x) / 4096;
            e1.vy = (D_80074EA4[i].to_y - D_80074EA4[i].from_y) / 4096;
            e1.vz = (D_80074EA4[i].to_z - D_80074EA4[i].from_z) / 4096;
            D_80074EA4[i].steps = SquareRoot0(e1.vx * e1.vx + e1.vy * e1.vy + e1.vz * e1.vz) / 4;
            D_80074EA4[i].step = 0;
            D_80074EA4[i].move_state = 1;
            D_80074EA4[i].last_frame = anims[D_80074EA4[i].anim].nframes - 1;
            if (i == D_800965E0)
                field_lines_clear_talkable(D_8007E7AC);
            continue;
        }
        if (i == D_800965E0 && !D_8009ABF4.player_locked) {
            if (!D_80074EA4[i].reach) {
                if (pad & 0x1000) {
                    if (!D_80074EA4[i].step)
                        D_80074EA4[i].move_state = 2;
                    else {
                        D_80074EA4[i].step--;
                        D_80074EA4[i].frame -= D_80074EA4[i].anim_speed;
                        if (D_80074EA4[i].frame < 0)
                            D_80074EA4[i].frame = D_80074EA4[i].last_frame << 4;
                    }
                }
                if (!(pad & 0x4000))
                    goto climb4;
            } else {
                if (pad & 0x4000) {
                    if (!D_80074EA4[i].step)
                        D_80074EA4[i].move_state = 2;
                    else {
                        D_80074EA4[i].step--;
                        D_80074EA4[i].frame -= D_80074EA4[i].anim_speed;
                        if (D_80074EA4[i].frame < 0)
                            D_80074EA4[i].frame = D_80074EA4[i].last_frame << 4;
                    }
                }
                if (!(pad & 0x1000))
                    goto climb4;
            }
        }
        if (D_80074EA4[i].step == D_80074EA4[i].steps) {
            D_80074EA4[i].move_state = 2;
            D_80074EA4[i].triangle = D_80074EA4[i].to_triangle;
        } else {
            D_80074EA4[i].step++;
            D_80074EA4[i].frame += D_80074EA4[i].anim_speed;
            if (D_80074EA4[i].last_frame << 4 < D_80074EA4[i].frame)
                D_80074EA4[i].frame = 0;
        }
    climb4:
        D_80074EA4[i].x = field_ease_linear(D_80074EA4[i].from_x, D_80074EA4[i].to_x, D_80074EA4[i].steps,
                                       D_80074EA4[i].step);
        D_80074EA4[i].y = field_ease_linear(D_80074EA4[i].from_y, D_80074EA4[i].to_y, D_80074EA4[i].steps,
                                       D_80074EA4[i].step);
        D_80074EA4[i].z = field_ease_linear(D_80074EA4[i].from_z, D_80074EA4[i].to_z, D_80074EA4[i].steps,
                                       D_80074EA4[i].step);
    }

    /* Climbs sideways (mode 5) by left and right, the sense by reach. */
    for (i = 0; i < D_8009ABF4.models; i++) {
        if (D_80074EA4[i].move_mode != 5 || (n = D_8008357C[i].slot) == 0xFF)
            continue;
        lm = &D_8004A62C->figures[n];
        anims = (Anim *)(lm->anims + lm->base);
        if (!D_80074EA4[i].move_state) {
            D_80074EA4[i].from_x = D_80074EA4[i].x;
            D_80074EA4[i].from_y = D_80074EA4[i].y;
            D_80074EA4[i].from_z = D_80074EA4[i].z;
            D_80074EA4[i].turn = 0;
            e1.vx = (D_80074EA4[i].to_x - D_80074EA4[i].from_x) / 4096;
            e1.vy = (D_80074EA4[i].to_y - D_80074EA4[i].from_y) / 4096;
            e1.vz = (D_80074EA4[i].to_z - D_80074EA4[i].from_z) / 4096;
            D_80074EA4[i].steps = SquareRoot0(e1.vx * e1.vx + e1.vy * e1.vy + e1.vz * e1.vz) / 4;
            D_80074EA4[i].step = 0;
            D_80074EA4[i].move_state = 1;
            D_80074EA4[i].last_frame = anims[D_80074EA4[i].anim].nframes - 1;
            if (i == D_800965E0)
                field_lines_clear_talkable(D_8007E7AC);
            continue;
        }
        if (i == D_800965E0 && !D_8009ABF4.player_locked) {
            if (!D_80074EA4[i].reach) {
                if (pad & 0x8000) {
                    if (!D_80074EA4[i].step)
                        D_80074EA4[i].move_state = 2;
                    else {
                        D_80074EA4[i].step--;
                        D_80074EA4[i].frame -= D_80074EA4[i].anim_speed;
                        if (D_80074EA4[i].frame < 0)
                            D_80074EA4[i].frame = D_80074EA4[i].last_frame << 4;
                    }
                }
                if (!(pad & 0x2000))
                    goto climb5;
            } else {
                if (pad & 0x2000) {
                    if (!D_80074EA4[i].step)
                        D_80074EA4[i].move_state = 2;
                    else {
                        D_80074EA4[i].step--;
                        D_80074EA4[i].frame -= D_80074EA4[i].anim_speed;
                        if (D_80074EA4[i].frame < 0)
                            D_80074EA4[i].frame = D_80074EA4[i].last_frame << 4;
                    }
                }
                if (!(pad & 0x8000))
                    goto climb5;
            }
        }
        if (D_80074EA4[i].step == D_80074EA4[i].steps) {
            D_80074EA4[i].move_state = 2;
            D_80074EA4[i].triangle = D_80074EA4[i].to_triangle;
        } else {
            D_80074EA4[i].step++;
            D_80074EA4[i].frame += D_80074EA4[i].anim_speed;
            if (D_80074EA4[i].last_frame << 4 < D_80074EA4[i].frame)
                D_80074EA4[i].frame = 0;
        }
    climb5:
        D_80074EA4[i].x = field_ease_linear(D_80074EA4[i].from_x, D_80074EA4[i].to_x, D_80074EA4[i].steps,
                                       D_80074EA4[i].step);
        D_80074EA4[i].y = field_ease_linear(D_80074EA4[i].from_y, D_80074EA4[i].to_y, D_80074EA4[i].steps,
                                       D_80074EA4[i].step);
        D_80074EA4[i].z = field_ease_linear(D_80074EA4[i].from_z, D_80074EA4[i].to_z, D_80074EA4[i].steps,
                                       D_80074EA4[i].step);
    }
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_models_update);
#endif
#undef GRAVITY

void field_take_exit(FieldExit *e)
{
    D_8009ABF4.request = 1;
    D_8009ABF4.map = e->map;
    D_8009ABF4.arrival_x = e->x;
    D_8009ABF4.arrival_y = e->y;
    D_8009ABF4.arrival_triangle = e->triangle;
    D_8009ABF4.arrival_facing = e->facing;
}

/* On OK, marks the model the player talks to: the one within talk reach whose direction is nearest the player's
 * facing (within 0x40). */
#ifdef NON_MATCHING
/* Only the scheduling of `li 0x40` and `li 1` in the last `if (who != player && best != 0x40)`. */
void field_pick_talk_target(void)
{
    VECTOR me, other;
    short off[16];
    int dist;
    int i;
    short who, best;

    if (!(D_8009ABF4.keys_alt[0] & 0x20) || (D_8009ABF4.keys_alt[1] & 0x20))
        return;
    me.vx = D_80074EA4[D_800965E0].x >> 12;
    me.vy = D_80074EA4[D_800965E0].y >> 12;
    me.vz = D_80074EA4[D_800965E0].z >> 12;
    for (i = 0; i < D_8009ABF4.models; i++) {
        off[i] = 0x100;
        if (i == D_800965E0 || D_80074EA4[i].talk_off)
            continue;
        other.vx = D_80074EA4[i].x >> 12;
        other.vy = D_80074EA4[i].y >> 12;
        other.vz = D_80074EA4[i].z >> 12;
        if (me.vx == other.vx && me.vy == other.vy)
            continue;
        if (me.vz - other.vz < -255 || me.vz - other.vz > 255)
            continue;
        off[i] = (D_80074EA4[D_800965E0].facing - field_direction_to(&me, &other, &dist)) & 0xFF;
        if (off[i] > 0x80)
            off[i] = 0x100 - off[i];
        if (dist >= D_80074EA4[i].talk_radius + D_80074EA4[D_800965E0].radius)
            off[i] = 0x100;
    }
    best = 0x40;
    who = D_800965E0;
    for (i = 0; i < D_8009ABF4.models; i++) {
        if (off[i] < best) {
            best = off[i];
            who = i;
        }
    }
    if (who != D_800965E0 && best != 0x40)
        D_80074EA4[who].talked = 1;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_pick_talk_target);
#endif

int field_dir_x(unsigned char i)
{
    return D_800DF120[i].sin;
}

int field_dir_y(unsigned char i)
{
    return D_800DF120[i].cos;
}

/* The direction (0-255) from one point to another; *dist gets the squared distance, then the distance. */
unsigned char field_direction_to(VECTOR *from, VECTOR *to, int *dist)
{
    int dx = to->vx - from->vx;
    int dy = to->vy - from->vy;
    int d;
    int r;

    *dist = dx * dx + dy * dy;
    d = SquareRoot0(*dist);
    *dist = d;
    dx = ((dx << 12) / d) / 32;
    dy = ((dy << 12) / d) / 32;
    if (dx * dx > dy * dy) {
        if (dx > 0) {
            if (dy > 0)
                r = (unsigned char)D_800DEF88[dy];
            else
                r = -(unsigned char)D_800DEF88[-dy];
        } else {
            if (dy > 0)
                r = -0x80 - (unsigned char)D_800DEF88[dy];
            else
                r = (unsigned char)D_800DEF88[-dy] - 0x80;
        }
    } else {
        if (dy > 0) {
            if (dx > 0)
                r = 0x40 - (unsigned char)D_800DEF88[dx];
            else
                r = (unsigned char)D_800DEF88[-dx] + 0x40;
        } else {
            if (dx > 0)
                r = (unsigned char)D_800DEF88[dx] - 0x40;
            else
                r = -0x40 - (unsigned char)D_800DEF88[-dx];
        }
    }
    return r + 0x40;
}

/* A step of a model's walk to (to_x, to_y): 0 when it's there (or, given a reach, still within it of the target). */
int field_walk_to_step(FieldModel *m, short reach)
{
    VECTOR from, to;
    int dist, near;

    from.vx = m->x >> 12;
    from.vy = m->y >> 12;
    to.vx = m->to_x >> 12;
    to.vy = m->to_y >> 12;
    dist = (to.vx - from.vx) * (to.vx - from.vx) + (to.vy - from.vy) * (to.vy - from.vy);
    near = (m->radius + reach) * (m->radius + reach) + 0x1000;
    if (reach && dist <= near)
        return 0;
    if (dist < (m->speed * m->speed) >> 16 || dist < 4) {
        m->x = m->to_x;
        m->y = m->to_y;
        return 0;
    }
    m->dir = field_direction_to(&from, &to, &dist) - m->turn;
    return 1;
}

/* Walks *tri over the walkmesh to the triangle holding pos (x, y 20.12) and sets pos->vz to its height there. When an
 * edge on the way is a wall (or a locked triangle), stops there: *wall gets the edge, and the result is 8 or -8 by
 * the side move goes along it; 0 when nothing stopped it. */
#ifdef NON_MATCHING
/* GCC keeps the edge words from the side tests in t4-t6 for the wall copy (the game reloads them), and lays the third
 * edge's accept branch out the other way. */
int field_walk_mesh(WalkPos *tri, VECTOR *pos, VECTOR *move, VECTOR *wall)
{
    SVECTOR *v;
    int c0, c1, c2, t;
    unsigned short n;
    int slide = 0;
    WalkScratch *w = (WalkScratch *)0x1F800000;

    w->p.vx = pos->vx / 4096;
    w->p.vy = pos->vy / 4096;
    w->p.vz = 0;
    D_80113F28 = 0xFFFF;
    for (;;) {
        field_vec_sub(&w->edge[0], &D_800E4274[tri->triangle * 3 + 1], &D_800E4274[tri->triangle * 3]);
        field_vec_sub(&w->edge[1], &D_800E4274[tri->triangle * 3 + 2], &D_800E4274[tri->triangle * 3 + 1]);
        field_vec_sub(&w->edge[2], &D_800E4274[tri->triangle * 3], &D_800E4274[tri->triangle * 3 + 2]);
        t = tri->triangle * 3;
        v = &D_800E4274[t];
        c0 = (w->p.vx - v[0].vx) * w->edge[0].vy - (w->p.vy - v[0].vy) * w->edge[0].vx;
        c1 = (w->p.vx - v[1].vx) * w->edge[1].vy - (w->p.vy - v[1].vy) * w->edge[1].vx;
        c2 = (w->p.vx - v[2].vx) * w->edge[2].vy - (w->p.vy - v[2].vy) * w->edge[2].vx;
        if (c0 >= 0 && c1 >= 0 && c2 >= 0)
            break;
        if (c0 < 0) {
            n = D_80114458[t];
            if ((short)n < 0 || D_8009ABF4.locked_tris[(short)n >> 3] >> ((short)n - ((short)n >> 3) * 8) & 1) {
                wall->vx = w->edge[0].vx;
                wall->vy = w->edge[0].vy;
                wall->vz = w->edge[0].vz;
                if (w->edge[0].vx * move->vx + w->edge[0].vy * move->vy >= 0)
                    slide = 8;
                else
                    slide = -8;
                D_801144CC = 0;
                D_80113F28 = tri->triangle;
                break;
            }
            tri->triangle = n;
        } else if (c1 < 0) {
            n = D_80114458[t + 1];
            if ((short)n < 0 || D_8009ABF4.locked_tris[(short)n >> 3] >> ((short)n - ((short)n >> 3) * 8) & 1) {
                wall->vx = w->edge[1].vx;
                wall->vy = w->edge[1].vy;
                wall->vz = w->edge[1].vz;
                if (w->edge[1].vx * move->vx + w->edge[1].vy * move->vy >= 0)
                    slide = 8;
                else
                    slide = -8;
                D_801144CC = 1;
                D_80113F28 = tri->triangle;
                break;
            }
            tri->triangle = n;
        } else if (c2 < 0) {
            n = D_80114458[t + 2];
            if ((short)n < 0 || D_8009ABF4.locked_tris[(short)n >> 3] >> ((short)n - ((short)n >> 3) * 8) & 1) {
                wall->vx = w->edge[2].vx;
                wall->vy = w->edge[2].vy;
                wall->vz = w->edge[2].vz;
                if (w->edge[2].vx * move->vx + w->edge[2].vy * move->vy >= 0)
                    slide = 8;
                else
                    slide = -8;
                D_801144CC = 2;
                D_80113F28 = tri->triangle;
                break;
            }
            tri->triangle = n;
        }
    }
    pos->vz = field_plane_height(&w->edge[0], &w->edge[1], &w->p, &D_800E4274[tri->triangle * 3]);
    return slide;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_walk_mesh);
#endif

void field_vec_sub(VECTOR *out, SVECTOR *a, SVECTOR *b)
{
    out->vx = a->vx - b->vx;
    out->vy = a->vy - b->vy;
    out->vz = a->vz - b->vz;
}

/* The height of a walkmesh triangle's plane at (p->vx, p->vy): a and b are two edges, v a vertex. */
int field_plane_height(VECTOR *a, VECTOR *b, VECTOR *p, SVECTOR *v)
{
    VECTOR n;

    n.vx = -a->vy * b->vz + b->vy * a->vz;
    n.vy = -a->vz * b->vx + a->vx * b->vz;
    n.vz = -a->vx * b->vy + b->vx * a->vy;
    a->vx = v->vx;
    a->vy = v->vy;
    a->vz = v->vz;
    return (n.vx * a->vx + n.vy * a->vy + n.vz * a->vz - n.vx * p->vx - n.vy * p->vy) / n.vz;
}

/* A step of model i in its direction, slowed by the floor's slope. Three probes (ahead, and 0x20 to either side) look
 * for walls and models; it turns 8 away from one side's hit and tries again, up to 16 times (2 after a solid line
 * stopped the player). Returns 1 when it moved. The player's step also runs the lines, exits and triggers and picks
 * the walk or run animation. */
#ifdef NON_MATCHING
/* The game spills i, the probes' results and the slope factors to the stack (frame 0x78); GCC allocates differently
 * and is 25 instructions longer. The logic follows the game branch by branch. */
int field_model_step(short i)
{
    MoveScratch *w = (MoveScratch *)0x1F800040;
    unsigned short tri;
    SVECTOR *v;
    unsigned int tries;
    int sx, sy;
    int left, right, ahead, left_hit, right_hit, ahead_hit, wall;
    Figure *lm;
    short *anim;

    tri = D_80074EA4[i].triangle;
    v = &D_800E4274[tri * 3];
    w->edge0.vx = v[1].vx - v[0].vx;
    w->edge0.vy = v[1].vy - v[0].vy;
    w->edge0.vz = v[1].vz - v[0].vz;
    w->edge1.vx = v[2].vx - v[1].vx;
    w->edge1.vy = v[2].vy - v[1].vy;
    w->edge1.vz = v[2].vz - v[1].vz;
    OuterProduct0(&w->edge0, &w->edge1, &w->normal);
    w->normal.vx /= 256;
    w->normal.vy /= 256;
    w->normal.vz /= 256;
    VectorNormal(&w->normal, &w->normal);
    w->normal.vx = (w->normal.vz << 12) /
                   SquareRoot12(w->normal.vx * w->normal.vx / 4096 + w->normal.vz * w->normal.vz / 4096);
    w->normal.vy = (w->normal.vz << 12) /
                   SquareRoot12(w->normal.vy * w->normal.vy / 4096 + w->normal.vz * w->normal.vz / 4096);
    if (w->normal.vx > 0x1000)
        w->normal.vx = 0x1000;
    if (w->normal.vx < -0x1000)
        w->normal.vx = -0x1000;
    if (w->normal.vy > 0x1000)
        w->normal.vy = 0x1000;
    if (w->normal.vy < -0x1000)
        w->normal.vy = -0x1000;
    if (w->normal.vz > 0x1000)
        w->normal.vz = 0x1000;
    if (w->normal.vz < -0x1000)
        w->normal.vz = -0x1000;
    sx = w->normal.vx < 0 ? -w->normal.vx : w->normal.vx;
    sy = w->normal.vy < 0 ? -w->normal.vy : w->normal.vy;

    tries = 0;
    for (;;) {
        tries++;
        if (i == D_800965E0 && D_80071C0C == 1) {
            if (tries >= 3) {
                D_80071C0C = 0;
                break;
            }
        } else if (tries >= 17)
            break;
        w->to.vx = (short)field_dir_x(D_80074EA4[i].dir) * sx / 4096;
        w->to.vy = -((short)field_dir_y(D_80074EA4[i].dir) * sy) / 4096;
        w->to.vx = D_80074EA4[i].speed * w->to.vx / 256;
        w->to.vy = D_80074EA4[i].speed * w->to.vy / 256;
        w->to.vx += D_80074EA4[i].x;
        w->to.vy += D_80074EA4[i].y;
        w->to.vz = D_80074EA4[i].z;

        w->step.vx = (short)field_dir_x(D_80074EA4[i].dir + 0x20) * D_80074EA4[i].radius;
        w->step.vy = -(short)field_dir_y(D_80074EA4[i].dir + 0x20) * D_80074EA4[i].radius;
        w->probe.vz = w->to.vz;
        w->probe.vx = w->to.vx + w->step.vx;
        w->probe.vy = w->to.vy + w->step.vy;
        left = field_walk_mesh((WalkPos *)&tri, &w->probe, &w->step, &w->edge1);
        left_hit = field_model_bump(i, &w->probe) != 0;
        tri = D_80074EA4[i].triangle;

        w->step.vx = (short)field_dir_x(D_80074EA4[i].dir - 0x20) * D_80074EA4[i].radius;
        w->step.vy = -(short)field_dir_y(D_80074EA4[i].dir - 0x20) * D_80074EA4[i].radius;
        w->probe.vz = w->to.vz;
        w->probe.vx = w->to.vx + w->step.vx;
        w->probe.vy = w->to.vy + w->step.vy;
        right = field_walk_mesh((WalkPos *)&tri, &w->probe, &w->step, &w->normal);
        right_hit = field_model_bump(i, &w->probe) != 0;
        tri = D_80074EA4[i].triangle;

        w->step.vx = (short)field_dir_x(D_80074EA4[i].dir) * D_80074EA4[i].radius;
        w->step.vy = -(short)field_dir_y(D_80074EA4[i].dir) * D_80074EA4[i].radius;
        w->probe.vz = w->to.vz;
        w->probe.vx = w->to.vx + w->step.vx;
        w->probe.vy = w->to.vy + w->step.vy;
        ahead = field_walk_mesh((WalkPos *)&tri, &w->probe, &w->step, &w->edge0);
        ahead_hit = 0;
        if (field_model_bump(i, &w->probe))
            ahead_hit = (ahead == 0) << 3;

        if (!ahead && !left && !right && !ahead_hit && !left_hit && !right_hit)
            break;
        if (i == D_800965E0 && !D_8009ABF4.player_locked) {
            if (ahead_hit || left_hit || right_hit)
                break;
        } else if (ahead && !left && !right)
            D_80074EA4[i].dir -= ahead;
        else if (ahead_hit && !left_hit && !right_hit)
            D_80074EA4[i].dir -= ahead_hit;
        if (left) {
            if (right)
                break;
            D_80074EA4[i].dir -= 8;
        } else if (left_hit)
            D_80074EA4[i].dir -= 8;
        else if (right || right_hit)
            D_80074EA4[i].dir += 8;
    }

    wall = field_walk_mesh((WalkPos *)&D_80074EA4[i].triangle, &w->to, &w->step, &w->edge0);
    if (i == D_800965E0 && !D_8009ABF4.player_locked) {
        D_80071C0C = field_check_lines(&D_80074EA4[i], D_8007E7AC, &w->to);
        if (!D_8009ABF4.exits_off)
            field_check_exits(&D_80074EA4[i], D_800716C4->exits, &w->to);
        field_check_triggers(&D_80074EA4[i], D_800716C4->triggers, &w->to);
    }
    if (ahead || left || right || ahead_hit || left_hit || right_hit || wall)
        return 0;
    D_80074EA4[i].x = w->to.vx;
    D_80074EA4[i].y = w->to.vy;
    D_80074EA4[i].z = w->to.vz << 12;
    if (D_80074EA4[i].move_mode || i != D_800965E0)
        return 1;
    D_80074EA4[i].anim_speed = 0x10;
    anim = D_80114454 & 0x40 ? &D_8009ABF4.player_anim[2] : &D_8009ABF4.player_anim[1];
    lm = &D_8004A62C->figures[D_8008357C[i].slot];
    D_80074EA4[i].anim = *anim < lm->nanims ? *(unsigned char *)anim : 0;
    return 1;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_model_step);
#endif

/* Whether model i at p (x, y 20.12, z whole) runs into another model. */
int field_model_bump(short i, VECTOR *p)
{
    short j;
    int hit = 0;
    int dz, r, dx, dy;
    int ri = D_80074EA4[i].radius;

    for (j = 0; j < D_8009ABF4.models; j++) {
        if (j == i || D_80074EA4[j].solid_off)
            continue;
        dz = (D_80074EA4[j].z >> 12) - p->vz;
        if (dz < -126 || dz > 127)
            continue;
        r = (ri + D_80074EA4[j].radius) >> 1;
        r *= r;
        dx = (D_80074EA4[j].x - p->vx) >> 12;
        dy = (D_80074EA4[j].y - p->vy) >> 12;
        if (dx * dx + dy * dy < r) {
            hit = 1;
            if (i == D_800965E0)
                D_80074EA4[j].touched = 1;
        }
    }
    return hit;
}

/* The squared distance from p to the foot of its perpendicular on line l (stored in *foot), or -1 when the foot falls
 * outside the line's span on x or y. */
int field_line_distance(FieldLine *l, VECTOR *p, VECTOR *foot)
{
    int t;

    t = -(((l->x0 - p->vx) * (l->x1 - l->x0) + (l->y0 - p->vy) * (l->y1 - l->y0) + (l->z0 - p->vz) * (l->z1 - l->z0))
          << 8) /
        ((l->x1 - l->x0) * (l->x1 - l->x0) + (l->y1 - l->y0) * (l->y1 - l->y0) + (l->z1 - l->z0) * (l->z1 - l->z0));
    foot->vx = (t * (l->x1 - l->x0) >> 8) + l->x0;
    foot->vy = (t * (l->y1 - l->y0) >> 8) + l->y0;
    foot->vz = (t * (l->z1 - l->z0) >> 8) + l->z0;
    t = l->x0 - foot->vx;
    if ((t >= 0 && l->x1 - foot->vx <= 0) || (t <= 0 && l->x1 - foot->vx >= 0)) {
        t = l->y0 - foot->vy;
        if ((t >= 0 && l->y1 - foot->vy <= 0) || (t <= 0 && l->y1 - foot->vy >= 0))
            t = (foot->vx - p->vx) * (foot->vx - p->vx) + (foot->vy - p->vy) * (foot->vy - p->vy) +
                (foot->vz - p->vz) * (foot->vz - p->vz);
        else
            t = -1;
    } else
        t = -1;
    return t;
}

/* The model (moving from last) against the script lines: entering, leaving, crossing, and facing one within reach.
 * Returns whether a solid one stops it. */
int field_check_lines(FieldModel *m, FieldLineEvent *e, VECTOR *last)
{
    VECTOR *pos = (VECTOR *)0x1F800000;
    VECTOR *was = (VECTOR *)0x1F800010;
    VECTOR *foot = (VECTOR *)0x1F800020;
    int dist;
    int i, now, before;
    int hit = 0;

    pos->vx = m->x >> 12;
    pos->vy = m->y >> 12;
    pos->vz = m->z >> 12;
    was->vx = last->vx >> 12;
    was->vy = last->vy >> 12;
    was->vz = m->z >> 12;
    for (i = 0; i < 32; i++, e++) {
        if (e->on != 1)
            continue;
        e->talkable = 0;
        dist = field_line_distance(&e->line, pos, foot);
        if (dist != -1 && dist < m->radius * m->radius) {
            if (e->solid == 1)
                hit = 1;
            if (!e->inside)
                e->entered = 1;
            e->inside = 1;
            now = (e->line.x1 - e->line.x0) * (pos->vy - e->line.y0) -
                  (pos->vx - e->line.x0) * (e->line.y1 - e->line.y0);
            before = (e->line.x1 - e->line.x0) * (was->vy - e->line.y0) -
                     (was->vx - e->line.x0) * (e->line.y1 - e->line.y0);
            if ((now >= 0 && before < 0) || (before >= 0 && now < 0) || (now > 0 && before <= 0) ||
                (before > 0 && now <= 0))
                e->crossed = 1;
            if (pos->vx != foot->vx || pos->vy != foot->vy) {
                e->facing = field_direction_to(pos, foot, &dist);
                if (((e->facing - m->dir + 0x40) & 0xFF) >= 0x80)
                    continue;
            }
            e->near = 1;
            e->talkable = 1;
        } else {
            if (e->inside == 1)
                e->left = 1;
            e->inside = 0;
        }
    }
    return hit;
}

/* Checks the model against the script lines: entering, leaving, and talking (OK pressed while facing one). */
void field_check_line_talk(FieldModel *m, FieldLineEvent *e)
{
    VECTOR *pos = (VECTOR *)0x1F800000;
    VECTOR *foot = (VECTOR *)0x1F800010;
    int i, d;

    pos->vx = m->x >> 12;
    pos->vy = m->y >> 12;
    pos->vz = m->z >> 12;
    for (i = 0; i < 32; i++, e++) {
        if (e->on != 1 || m->move_mode)
            continue;
        d = field_line_distance(&e->line, pos, foot);
        if (d != -1 && d < m->radius * m->radius) {
            if (!e->inside)
                e->entered = 1;
            e->inside = 1;
        } else {
            if (e->inside == 1)
                e->left = 1;
            e->inside = 0;
        }
        if (e->talkable == 1 && ((e->facing - m->dir + 0x20) & 0xFF) < 0x40 && (D_8009ABF4.keys_alt[0] & 0x20) &&
            !(D_8009ABF4.keys_alt[1] & 0x20))
            e->talk = 1;
    }
}

void field_lines_clear_talkable(FieldLineEvent *r)
{
    int i;

    for (i = 31; i >= 0; i--, r++)
        r->talkable = 0;
}

/* Takes an exit when the model, within its radius of the line, crossed it since its last position. */
void field_check_exits(FieldModel *m, FieldExit *e, VECTOR *last)
{
    VECTOR *pos = (VECTOR *)0x1F800000;
    VECTOR *was = (VECTOR *)0x1F800010;
    VECTOR *foot = (VECTOR *)0x1F800020;
    int i, d, now, before;

    pos->vx = m->x >> 12;
    pos->vy = m->y >> 12;
    pos->vz = m->z >> 12;
    was->vx = last->vx >> 12;
    was->vy = last->vy >> 12;
    was->vz = m->z >> 12;
    for (i = 0; i < 12; i++, e++) {
        if (e->map == 0x7FFF)
            continue;
        d = field_line_distance(&e->line, pos, foot);
        if (d == -1 || d >= m->radius * m->radius)
            continue;
        now = (e->line.x1 - e->line.x0) * (pos->vy - e->line.y0) - (pos->vx - e->line.x0) * (e->line.y1 - e->line.y0);
        before = (e->line.x1 - e->line.x0) * (was->vy - e->line.y0) - (was->vx - e->line.x0) * (e->line.y1 - e->line.y0);
        if ((now >= 0 && before < 0) || (before >= 0 && now < 0) || (now > 0 && before <= 0) ||
            (before > 0 && now <= 0))
            field_take_exit(e);
    }
}

/* Even kinds set the group's bit, odd ones clear it; returns whether the bit changed. */
short field_trigger_set(FieldTrigger *t, unsigned char kind)
{
    int changed = 0;
    unsigned char bit;

    switch (kind) {
    case 0:
    case 2:
    case 4:
        bit = 1 << t->bit;
        if (!(D_8009ABF4.bg_groups[t->group] & bit))
            changed = 1;
        D_8009ABF4.bg_groups[t->group] |= bit;
        break;
    case 1:
    case 3:
    case 5:
        bit = ~(1 << t->bit);
        if ((unsigned char)(D_8009ABF4.bg_groups[t->group] | bit) == 0xFF)
            changed = 1;
        D_8009ABF4.bg_groups[t->group] &= bit;
        break;
    }
    return changed;
}

/* The map's triggers against the model: touching a line (facing within 0x40 of it, or standing on it) sets or clears
 * its background bit by kind; kinds 2-5 undo it when not touching (4 and 5 only on one side). A change plays the
 * trigger's sound. */
void field_check_triggers(FieldModel *m, FieldTrigger *t)
{
    VECTOR *foot = (VECTOR *)0x1F800020;
    unsigned short sounds[4] = {0, 0x36, 0x7A, 0x12A};
    VECTOR *pos = (VECTOR *)0x1F800000;
    int dist;
    int i;

    pos->vx = m->x >> 12;
    pos->vy = m->y >> 12;
    pos->vz = m->z >> 12;
    for (i = 0; i < 12; i++, t++) {
        if (t->group == 0xFF)
            continue;
        dist = field_line_distance(&t->line, pos, foot);
        if (dist != -1 && dist < m->radius * m->radius) {
            if (pos->vx == foot->vx && pos->vy == foot->vy) {
                if (field_trigger_set(t, t->kind) == 1)
                    play_effect_alone(sounds[t->sound]);
            } else if (((field_direction_to(pos, foot, &dist) - m->dir + 0x40) & 0xFF) < 0x80) {
                if (field_trigger_set(t, t->kind) == 1)
                    play_effect_alone(sounds[t->sound]);
            }
            continue;
        }
        if (t->kind >= 4 && (t->line.x1 - t->line.x0) * (pos->vy - t->line.y0) -
                                    (t->line.y1 - t->line.y0) * (pos->vx - t->line.x0) >
                                0)
            continue;
        if (t->kind == 2 || t->kind == 4) {
            if (field_trigger_set(t, 1) == 1)
                play_effect_alone(sounds[t->sound]);
        }
        if (t->kind == 3 || t->kind == 5) {
            if (field_trigger_set(t, 0) == 1)
                play_effect_alone(sounds[t->sound]);
        }
    }
}

/* At load even kinds start with their bit clear, odd ones with it set. */
void field_triggers_reset(FieldTrigger *t)
{
    int i;

    for (i = 0; i < 12; i++, t++) {
        if (t->group == 0xFF)
            continue;
        switch (t->kind) {
        case 0:
        case 2:
        case 4:
            field_trigger_set(t, 1);
            break;
        case 1:
        case 3:
        case 5:
            field_trigger_set(t, 0);
            break;
        }
    }
}

/* Loads the map's models: its .BSX (LZS) to 0x801B0000, then each model set up. */
#define SCRATCH_HOW ((FaceArgs *)0x1F800000)
#define SCRATCH_PTR ((char **)0x1F800000)
void field_load_models(void)
{
    unsigned int i;

    D_800DFCA0 = (Tdb *)0x80128000;
    D_800E0204 = D_80075E10 = field_assign_model_slots(D_8007E770, (char *)D_8004A62C);
    /* Two spellings of the entry: the game adds the index twice and still schedules the loads as a struct's. */
    cd_read_lzs((&D_800DA5B8[D_8009A05C].bsx)->lba, (&D_800DA5B8[D_8009A05C])->bsx.size, (void *)0x801B0000, 0);
    while (cd_step())
        ;
    SCRATCH_PTR[0] = D_800DF08C;
    SCRATCH_PTR[1] = D_800DF0D4;
    D_80075E10 = field_load_bcx_models(D_8007E770, D_8004A62C, D_80075E10, 1);
    D_80075E10 = (char *)field_setup_bsx_models(D_8007E770, D_8004A62C, (unsigned char *)"", (void *)0x801B0000);
    for (i = 1; i < D_8004A62C->count; i++)
        D_8004A62C->figures[i].on = 0;
    for (i = 0; i < D_8004A62C->count; i++) {
        SCRATCH_HOW->right_eye = 1;
        SCRATCH_HOW->mouth = 0;
        SCRATCH_HOW->slot = i;
        /* Through a plain pointer: the game lets the next load pass this store, not the struct ones. */
        *(unsigned char *)0x1F800000 = 1;
        field_load_face(&D_8004A62C->figures[i], (unsigned char *)SCRATCH_HOW);
    }
    field_clear_model_slots();
}
#undef SCRATCH_HOW
#undef SCRATCH_PTR

/* The models' frame: pose the ones on screen, draw them, finish loading, blink. */
#ifdef NON_MATCHING
/* Frame 0x98 against the game's 0x80, the loops strength-reduced differently, the count's load order. */
void field_models_draw(unsigned int *ot)
{
    SVECTOR pos;
    long sxy[2];
    MATRIX m;
    ModelEntry *slots, *slot;
    Figure *lm;
    int i, kind;
    unsigned char *how = (unsigned char *)0x1F800000;

    D_800DF114 = frame;
    D_800DF118 = ot;
    slots = (ModelEntry *)(D_8007E770 + 4);
    for (i = 0, slot = slots; i < D_8009ABF4.models; i++, slot++) {
        if (slot->slot == 0xFF)
            continue;
        pos.vx = (D_80074EA4[i].x >> 12) + D_80074EA4[i].ofs[0].cur;
        pos.vy = (D_80074EA4[i].y >> 12) + D_80074EA4[i].ofs[1].cur;
        pos.vz = (D_80074EA4[i].z >> 12) + D_80074EA4[i].ofs[2].cur - 10;
        D_8004A62C->figures[slot->slot].x = pos.vx;
        D_8004A62C->figures[slot->slot].y = pos.vy;
        D_8004A62C->figures[slot->slot].z = pos.vz;
        if (field_project(&pos, (DVECTOR *)sxy) >= 0xF00)
            continue;
        D_8004A62C->figures[slot->slot].rz = D_80074EA4[i].facing;
        kind = D_8004A62C->figures[slot->slot].x01;
        if (kind == 4 || kind == 8 || kind == 9 || kind == 11 || kind == 12) {
            m.m[0][0] = m.m[1][1] = m.m[2][2] = 0x1000;
            m.t[0] = m.t[1] = m.t[2] = 0;
            m.m[2][1] = m.m[2][0] = m.m[1][2] = m.m[1][0] = m.m[0][2] = m.m[0][1] = 0;
            *(int *)0x1F800000 = 3;
            field_pose_figure(&D_8004A62C->figures[slot->slot], &m, D_80074EA4[i].anim, D_80074EA4[i].frame >> 4);
            *(MATRIX *)D_8004A62C->figures[slot->slot].work = D_80071E40->m;
        } else {
            *(int *)0x1F800000 = 3;
            field_pose_figure(&D_8004A62C->figures[slot->slot], &D_80071E40->m, D_80074EA4[i].anim,
                         D_80074EA4[i].frame >> 4);
        }
    }
    for (i = 0, slot = slots; i < D_8009ABF4.models; i++, slot++) {
        if (slot->slot == 0xFF)
            continue;
        pos.vx = D_80074EA4[i].x >> 12;
        pos.vy = D_80074EA4[i].y >> 12;
        pos.vz = (D_80074EA4[i].z >> 12) - 10;
        if (field_project(&pos, (DVECTOR *)sxy) >= 0xF00)
            continue;
        lm = &D_8004A62C->figures[slot->slot];
        kind = lm->x01;
        if (kind == 4 || kind == 8 || kind == 9 || kind == 11 || kind == 12)
            field_draw_figure(&D_8004A62C->figures[slot->slot]);
        else {
            /* drawn as kind -1, then given its kind back */
            lm->x01 = -1;
            field_draw_figure(&D_8004A62C->figures[slot->slot]);
            D_8004A62C->figures[slot->slot].x01 = kind;
        }
    }
    for (i = 0, slot = slots; i < D_8009ABF4.models; i++, slot++) {
        if (slot->slot == 0xFF || D_80074EA4[i].kawai_state != 1)
            continue;
        pos.vx = D_80074EA4[i].x >> 12;
        pos.vy = D_80074EA4[i].y >> 12;
        pos.vz = (D_80074EA4[i].z >> 12) - 10;
        if (field_project(&pos, (DVECTOR *)sxy) >= 0xF00)
            continue;
        if (field_run_model_handler(&D_8004A62C->figures[slot->slot], D_80074EA4[i].kawai_op, slot->slot, &D_80071E40->m) == 1)
            D_80074EA4[i].kawai_state = 2;
    }
    for (i = 0, slot = slots; i < D_8009ABF4.models; i++, slot++) {
        if (slot->slot == 0xFF || D_80074EA4[i].blink_off == 1)
            continue;
        if (!D_80074EA4[i].blink) {
            how[0] = 2;
            how[1] = 2;
            how[2] = 0;
            how[3] = i;
            D_80074EA4[i].blink = (D_800E0638[D_801144D8++] & 0x1F) + 0x40;
        } else {
            how[0] = 1;
            how[1] = 1;
            how[2] = 0;
            how[3] = i;
            D_80074EA4[i].blink--;
        }
        field_load_face(&D_8004A62C->figures[i], how);
    }
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_models_draw);
#endif

void field_nothing(void)
{
}

void field_set_camera(void)
{
    if (!D_80114488 || D_8009ABF4.move_cam == 1)
        D_80071E40 = *D_80083578;
    else
        D_80071E40 = movie_camera_ptr;
}

void field_step_movie(void)
{
    unsigned char *request;

    if (D_800965E8 == 1) {
        if (!cd_step())
            D_800965E8 = 2;
        return;
    }
    request = &D_8009ABF4.request;
    if (*request == 20) {
        movie_stop();
        goto stopped;
    }
    switch (cd_step()) {
    case 0:
        if (*request == 3 && !D_8009ABF4.result) {
            if ((unsigned int)D_80075E10 < 0x801B0000)
                movie_open(D_80075E10, D_8009ABF4.map);
            else
                movie_open((char *)0x801B0000, D_8009ABF4.map);
            D_8009ABF4.result = 1;
            D_800E4D44 = 1;
        }
        if ((short)D_80114488 != 1)
            break;
        D_801142C8 = 1;
    stopped:
        D_80114488 = 0;
        D_800E4D44 = 0;
        D_8009ABF4.result = 2;
        break;
    case 10:
        if (*request == 3)
            D_8009ABF4.result = 2;
        if (*request == 4) {
            D_8009ABF4.result = 1;
            movie_start();
            D_80114488 = 1;
        }
        break;
    }
}

void field_init_rain(FieldBuffer *buf)
{
    int i;

    for (i = 0; i < 64; i++) {
        LINE_F2 *line;

        D_800E42D8[i].on = 0;
        D_800E42D8[i].seed = i * 4;
        D_800E42D8[i].timer = i % 8;
        line = &buf->rain[i];
        SetLineF2(line);
        func_80046848(line, 1);
        buf->rain[i].r0 = 16;
        buf->rain[i].g0 = 16;
        buf->rain[i].b0 = 16;
    }
    func_80044A68(&buf->rain_mode, 0, 0, GetTPage(0, 1, 0, 0), 0);
}

void field_draw_rain(unsigned int *ot, LINE_F2 *line, MATRIX *camera, DR_MODE *mode)
{
    long p, flag;
    int i;

    PushMatrix();
    SetRotMatrix(camera);
    SetTransMatrix(camera);
    for (i = 0; i < 64; i++) {
        if (D_800E42D8[i].on == 1) {
            RotTransPers(&D_800E42D8[i].a, (long *)&line->x0, &p, &flag);
            RotTransPers(&D_800E42D8[i].b, (long *)&line->x1, &p, &flag);
            AddPrim(ot, line);
        }
        line++;
    }
    PopMatrix();
    addPrim(ot, mode);
}

void field_update_rain(void)
{
    int i, n, pl;

    if (!(D_8009CBDC.banks[0x483] & 0x80)) {
        if (D_800E48D8)
            D_800E48D8--;
    } else if (D_800E48D8 != 0xFF)
        D_800E48D8++;
    n = D_800E48D8 >> 2;
    pl = D_800965E0;
    for (i = 0; i < 64; i++) {
        if (!D_800E42D8[i].timer) {
            if (i < n) {
                D_800E42D8[i].on = 1;
                D_800E42D8[i].seed++;
                D_800E42D8[i].timer = 7;
                D_800E42D8[i].b.vx = (D_80074EA4[pl].x >> 12) + D_800E0638[(unsigned char)D_800E42D8[i].seed] * 12 - 0x600;
                D_800E42D8[i].b.vy = (D_80074EA4[pl].y >> 12) + D_800E0638[(unsigned char)(D_800E42D8[i].seed * 3)] * 12 - 0x600;
                D_800E42D8[i].a.vx = D_800E42D8[i].b.vx;
                D_800E42D8[i].a.vy = D_800E42D8[i].b.vy;
                D_800E42D8[i].z = (D_80074EA4[pl].z >> 12) - 0x300;
            } else {
                D_800E42D8[i].timer = 1;
                D_800E42D8[i].on = 0;
            }
        }
        D_800E42D8[i].b.vz = D_800E42D8[i].z + (D_800E42D8[i].timer & 7) * 128;
        D_800E42D8[i].a.vz = D_800E42D8[i].z + (short)((D_800E42D8[i].timer & 7) * 128 + 0x100);
        D_800E42D8[i].timer--;
    }
}

unsigned char field_rand(void)
{
    D_8009C540++;
    if (!D_8009C540)
        D_8009AD2C += 13;
    return D_800E0638[D_8009C540] - D_8009AD2C;
}

unsigned char field_rand_battle(void)
{
    D_80071C20++;
    return D_800E0638[D_80071C20];
}

/* A step's random encounter: the danger rises by the player's step over the rate, and a battle comes when a random
 * byte falls under the danger times the party's rate / 4096; a battle the same as the last is rolled once more. */
#ifdef NON_MATCHING
/* Register choice only: the loop counter and the battle pointer (a0/a1) swap, and one delay slot is filled
 * differently. */
void field_step_encounter(void)
{
    EncounterTable *t;
    int roll, sum, next; /* compared as bytes */
    short *battle;
    int i, steps;
    unsigned short rate;

    if (!D_8009ABF4.battle_table)
        t = D_80071A54;
    else
        t = D_80071A54 + 1;
    D_8009C6D8 += 0x20;
    if (D_8009C6D8)
        return;
    func_800262D8();
    D_8009CBDC.banks[0x306 + 0]++;
    if (!D_8009CBDC.banks[0x306 + 0] && D_8009CBDC.banks[0x306 + 1] != 0xFF)
        D_8009CBDC.banks[0x306 + 1]++;
    rate = t->rate;
    if (!(rate & 1) || D_80114488 || D_8009ABF4.battle_off)
        return;
    steps = rate >> 8;
    D_8007173C += D_80074EA4[D_800965E0].speed / steps;
    if (field_rand() < (D_80062F1B & 0x7F))
        D_800716D0 = 4;
    else
        D_800716D0 = 0;
    if (field_rand() >= (unsigned int)(D_8007173C * D_80062F19) >> 12)
        return;
    field_cancel_read_ahead();
    D_8009ABF4.request = 2;
    D_8007EBC8 = 1;
    i = field_rand_battle() >> 2;
    sum = !(D_80062F1B & 0x80) ? (short)t->special[0] >> 10 : (short)t->special[0] >> 11;
    if ((unsigned char)i < (unsigned char)sum) {
        D_800716D0 = 0;
        D_8009ABF4.map = t->special[0] & 0x3FF;
        return;
    }
    sum += !(D_80062F1B & 0x80) ? (short)t->special[1] >> 10 : (short)t->special[1] >> 11;
    if ((unsigned char)i < (unsigned char)sum) {
        D_800716D0 = 0;
        D_8009ABF4.map = t->special[1] & 0x3FF;
        return;
    }
    next = sum + ((short)t->special[2] >> 10);
    if ((unsigned char)i < (unsigned char)next) {
        D_8009ABF4.map = t->special[2] & 0x3FF;
        return;
    }
    sum = next + (!(D_80062F1B & 0x80) ? (short)t->special[3] >> 10 : (short)t->special[3] >> 11);
    if ((unsigned char)i < (unsigned char)sum) {
        D_8009ABF4.map = t->special[3] & 0x3FF;
        return;
    }
    sum = 0;
    roll = field_rand_battle() >> 2;
    D_8009ABF4.map = t->battles[5] & 0x3FF;
    for (i = 0; i < 5; i++) {
        sum += (short)t->battles[i] >> 10;
        if ((unsigned char)roll < (unsigned char)sum) {
            D_8009ABF4.map = t->battles[i] & 0x3FF;
            break;
        }
    }
    battle = &D_8009ABF4.map;
    if (*battle != D_8007E774) {
        D_8007E774 = *battle;
        return;
    }
    sum = 0;
    roll = field_rand_battle() >> 2;
    *battle = t->battles[5] & 0x3FF;
    for (i = 0; i < 5; i++) {
        sum += (short)t->battles[i] >> 10;
        if ((unsigned char)roll < (unsigned char)sum) {
            D_8007E774 = D_8009ABF4.map = t->battles[i] & 0x3FF;
            return;
        }
    }
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_step_encounter);
#endif

/* The exits' arrows: 24 16x16 sprites with the palette at (256, 489), and their draw mode. */
void field_init_arrows(SPRT_16 *s, DR_MODE *mode)
{
    short i;

    for (i = 0; i < 24; i++, s++) {
        SetSprt16(s);
        func_80046870(s, 1);
        func_80046848(s, 0);
        s->r0 = 0x80;
        s->g0 = 0x80;
        s->b0 = 0x80;
        s->clut = GetClut(256, 489);
    }
    func_80044A68(mode, 0, 1, GetTPage(0, 0, 960, 256), 0);
}

/* Draws an arrow at each flagged exit's middle and the shown markers, as 16x16 sprites 7 left and 8 up of their
 * places on screen. */
void field_draw_arrows(FieldBuffer *buf, MATRIX *camera, FieldExit *exits)
{
    SVECTOR v;
    long p, flag;
    short i;

    if (!((D_8009CBDC.banks[0x31E] == 1 && !D_8009ABF4.player_locked) || D_8009CBDC.banks[0x31E] == 2))
        return;
    /* The sprites are reached as (array + n)[i], index first, as the game adds them. */
    PushMatrix();
    SetRotMatrix(camera);
    SetTransMatrix(camera);
    for (i = 0; i < 12; i++) {
        if (D_800716C4->arrows[i] != 1)
            continue;
        v.vx = (exits[i].line.x0 + exits[i].line.x1) / 2;
        v.vy = (exits[i].line.y0 + exits[i].line.y1) / 2;
        v.vz = (exits[i].line.z0 + exits[i].line.z1) / 2;
        if (!v.vx && !v.vy)
            continue;
        RotTransPers(&v, (long *)&v, &p, &flag);
        (buf->arrows + 0)[i].u0 = ((D_8011446C << 2) & 0x30) + 0x30;
        (buf->arrows + 0)[i].v0 = 0xD0;
        (buf->arrows + 0)[i].x0 = v.vx - 7;
        (buf->arrows + 0)[i].y0 = v.vy - 8;
        addPrim(buf->ot, &(buf->arrows + 0)[i]);
    }
    for (i = 0; i < 12; i++) {
        if (!D_800716C4->markers[i].kind)
            continue;
        v.vx = D_800716C4->markers[i].x;
        v.vy = D_800716C4->markers[i].y;
        v.vz = D_800716C4->markers[i].z;
        RotTransPers(&v, (long *)&v, &p, &flag);
        (buf->arrows + 12)[i].u0 = ((D_8011446C << 2) & 0x30) + 0x30;
        (buf->arrows + 12)[i].v0 = 0xD0;
        buf->arrows[i + 12].x0 = v.vx - 7;
        buf->arrows[i + 12].y0 = v.vy - 8;
        if (D_800716C4->markers[i].kind == 2)
            buf->arrows[i + 12].clut = GetClut(256, 488);
        addPrim(buf->ot, &(buf->arrows + 12)[i]);
    }
    PopMatrix();
    addPrim(buf->ot, &buf->arrow_mode);
    D_8011446C = D_8011446C + 1;
}

/* Sets up the map's models from its .BSX (read from the disc to bsx, or already there and copied to the free
 * pointer): the textures, what each model's block adds to its figure, the work area (the models' entries), and for
 * each model its primitives, face palette, pose and lights. */
#define COPY_PART(d, s)                                                                                                \
    {                                                                                                                  \
        COPY_ANIM(d, s);                                                                                               \
        ((int *)(d))[4] = ((int *)(s))[4];                                                                             \
        ((int *)(d))[5] = ((int *)(s))[5];                                                                             \
        ((int *)(d))[6] = ((int *)(s))[6];                                                                             \
        ((int *)(d))[7] = ((int *)(s))[7];                                                                             \
    }
#define COPY_MODEL(d, s)                                                                                               \
    {                                                                                                                  \
        COPY_PART(d, s);                                                                                               \
        ((int *)(d))[8] = ((int *)(s))[8];                                                                             \
        ((int *)(d))[9] = ((int *)(s))[9];                                                                             \
        ((int *)(d))[10] = ((int *)(s))[10];                                                                           \
        ((int *)(d))[11] = ((int *)(s))[11];                                                                           \
    }
#define PUT_LIGHT(ls, l, k)                                                                                            \
    {                                                                                                                  \
        (ls)->rgb[k][0] = (l)->rgb[0];                                                                                 \
        (ls)->rgb[k][1] = (l)->rgb[1];                                                                                 \
        (ls)->rgb[k][2] = (l)->rgb[2];                                                                                 \
        (ls)->v[k][0] = (l)->v[0];                                                                                     \
        (ls)->v[k][1] = (l)->v[0] >> 8;                                                                                \
        (ls)->v[k][2] = (l)->v[1];                                                                                     \
        (ls)->v[k][3] = (l)->v[1] >> 8;                                                                                \
        (ls)->v[k][4] = (l)->v[2];                                                                                     \
        (ls)->v[k][5] = (l)->v[2] >> 8;                                                                                \
    }
#ifdef NON_MATCHING
/* Register choice only (the first two loops' temporaries shifted by one; the game spills the work pointer, frame 0xA8
 * against 0xA0). */
BsxModel *field_setup_bsx_models(ModelList *list, FigureFile *file, unsigned char *from_disc, char *bsx)
{
    ModelEntry *e = (ModelEntry *)(list + 1);
    unsigned char *scratch = (unsigned char *)0x1F800000;
    BsxHeader *h;
    BsxModel *b, *work;
    unsigned char *tex;
    Figure *m;
    MATRIX root;
    RECT r;
    DiscFile *bsx_file;
    Part *parts;
    Anim *anims;
    int *src, *dst, *bones;
    char *delta, *prims;
    unsigned int i, j, n, count;
    int k, q, words;
    unsigned char *buffer;
    unsigned int slot;

    bsx_file = *(DiscFile **)scratch;
    if (*from_disc) {
        cd_read_lzs(bsx_file->lba, bsx_file->size, bsx, 0);
        while (cd_step())
            ;
    } else {
        src = (int *)bsx;
        dst = (int *)D_800E0204;
        words = (*(unsigned int *)bsx >> 2) + ((*(unsigned int *)bsx & 3) != 0);
        q = words / 4;
        for (k = 0; k < q; k++, src += 4, dst += 4) {
            dst[0] = src[0];
            dst[1] = src[1];
            dst[2] = src[2];
            dst[3] = src[3];
        }
        for (k = q * 4; k < words; k++)
            *dst++ = *src++;
        bsx = D_800E0204;
    }
    h = (BsxHeader *)(bsx + ((int *)bsx)[1]);
    tex = (unsigned char *)h + h->tex;
    if (((int *)tex)[1] & ~0xFF)
        field_apply_tex_patches((int *)(tex + (tex[5] << 16 | *(unsigned short *)(tex + 6))));
    field_load_tex_images((char *)tex);
    DrawSync(0);
    delta = bsx - 0x80000000;
    count = h->count;
    for (i = 0; i < count; i++) {
        if (!e[i].load)
            continue;
        b = &((BsxModel *)(h + 1))[i];
        m = &file->figures[e[i].slot];
        m->scale = b->scale;
        src = (int *)((char *)b + b->data);
        n = b->lights[0].count;
        bones = (int *)m->base;
        for (j = 0; j < n; j++)
            bones[b->lights[0].first + j] = *src++;
        parts = (Part *)(m->base + m->parts);
        n = b->lights[1].count;
        for (j = 0; j < n; j++, src += 8) {
            COPY_PART(&parts[b->lights[1].first + j], src);
            parts[b->lights[1].first + j].base = delta + src[6];
        }
        anims = (Anim *)(m->base + m->anims);
        n = b->lights[2].count;
        for (j = 0; j < n; j++, src += 4) {
            COPY_ANIM(&anims[b->lights[2].first + j], src);
            anims[b->lights[2].first + j].base = delta + src[3];
        }
    }
    work = (BsxModel *)((char *)h + h->work);
    b = (BsxModel *)(h + 1);
    for (i = 0; i < count; i++)
        COPY_MODEL(&work[i], &b[i]);
    prims = (char *)h;
    buffer = &D_800DF114;
    for (i = 0; i < count; i++) {
        if (!e[i].load)
            continue;
        slot = e[i].slot;
        prims = field_setup_figure_prims(&file->figures[slot], prims, slot);
        if (file->figures[slot].face < 33) {
            /* Its face's palette, at (320, 480 + slot), and its face images. */
            r.x = 320;
            r.y = 480 + slot;
            r.w = 16;
            r.h = 1;
            func_80044000(&r, (char *)D_800DFCA0 + D_800DFCA0->palettes + file->figures[slot].face * 32);
            scratch[0] = 0;
            scratch[1] = 0;
            scratch[2] = 0;
            scratch[3] = slot;
            field_load_face(&file->figures[slot], scratch);
        }
        root.m[0][0] = root.m[1][1] = root.m[2][2] = 0x1000;
        root.t[0] = root.t[1] = root.t[2] = 0;
        root.m[0][1] = root.m[0][2] = root.m[1][0] = root.m[1][2] = root.m[2][0] = root.m[2][1] = 0;
        *(int *)0x1F800000 = 1; /* the pose's flags: the animation's offsets */
        field_pose_figure(&file->figures[slot], &root, 0, 0);
        ((LightScratch *)scratch)->ambient[0] = work[i].ambient[0];
        ((LightScratch *)scratch)->ambient[1] = work[i].ambient[1];
        ((LightScratch *)scratch)->ambient[2] = work[i].ambient[2];
        PUT_LIGHT((LightScratch *)scratch, &work[i].lights[0], 0);
        PUT_LIGHT((LightScratch *)scratch, &work[i].lights[1], 1);
        PUT_LIGHT((LightScratch *)scratch, &work[i].lights[2], 2);
        ((LightScratch *)scratch)->x1E = 0;
        field_bake_figure_light(&file->figures[slot], (unsigned char *)scratch);
        /* Both primitive buffers. */
        scratch[0] = 0;
        scratch[1] = 0;
        scratch[2] = 0;
        scratch[3] = 0;
        scratch[4] = 0;
        scratch[5] = 0;
        scratch[6] = 1;
        field_tint_figure(&file->figures[slot], scratch);
        *buffer ^= 1;
        scratch[0] = 0;
        scratch[1] = 0;
        scratch[2] = 0;
        scratch[3] = 0;
        scratch[4] = 0;
        scratch[5] = 0;
        scratch[6] = 1;
        field_tint_figure(&file->figures[slot], scratch);
        *buffer ^= 1;
    }
    D_800E0200 = (FieldBoneSprite *)work;
    return work;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_setup_bsx_models);
#endif
#undef COPY_PART
#undef COPY_MODEL
#undef PUT_LIGHT

char *field_setup_figure_prims(Figure *m, char *work, int variant)
{
    unsigned int i;
    Part *parts;

    m->work = work;
    work += m->nbones * 32;
    parts = (Part *)(m->base + m->parts);
    for (i = 0; i < m->nparts; i++)
        work = field_setup_part_prims(&parts[i], work, 0, variant);
    field_scale_figure(m, m->scale, 0);
    return work;
}

/* Sets up a part's primitives in both buffers from its polygons: colours, texture coordinates, CLUT and texture page
 * (moved to texture variant `variant`), and the kinds; the vertices are filled each frame. */
char *field_setup_part_prims(Part *p, char *prims, int relocate, int variant)
{
    unsigned int buf;
    int du4, dv4, du8, dv8;
    unsigned int i, n;
    unsigned int *src;
    unsigned char *flags;
    char *out;
    int du, dv, dy;
    int *texinfo;
    unsigned short *uvs;

    texinfo = (int *)(p->base + p->texinfo);
    uvs = (unsigned short *)(p->base + p->uvs);

    if (relocate)
        p->base = (char *)p + 0x20;
    p->prims = prims;
    du4 = variant % 4 << 6;
    dv4 = variant / 4 << 5;
    du8 = variant % 8 << 5;
    dv8 = variant / 8 << 5;
    for (buf = 0; buf < 2; buf++) {
        out = prims;
        flags = (unsigned char *)(p->base + p->flags);
        if (buf)
            out += p->size;
        src = (unsigned int *)(p->base + p->polys);
        n = p->n_gt4;
        for (i = 0; i < n; i++, out += sizeof(POLY_GT4), src += 6) {
            POLY_GT4 *poly = (POLY_GT4 *)out;
            unsigned int uv, info;
            unsigned char flag;

            *(unsigned int *)&poly->r0 = src[1];
            *(unsigned int *)&poly->r1 = src[2];
            *(unsigned int *)&poly->r2 = src[3];
            *(unsigned int *)&poly->r3 = src[4];
            uv = src[5];
            *(unsigned short *)&poly->u0 = uvs[uv & 0xFF];
            *(unsigned short *)&poly->u1 = uvs[(uv & 0xFF00) >> 8];
            *(unsigned short *)&poly->u2 = uvs[uv >> 16 & 0xFF];
            *(unsigned short *)&poly->u3 = uvs[uv >> 24];
            flag = *flags++;
            info = texinfo[flag & 0xF];
            dy = (info & 0x3F) != 2 ? variant : 0;
            poly->clut = getClut((info & 0x3F0000) >> 12, ((info & 0x7FC00000) >> 22) + dy);
            poly->tpage = getTPage((info & 0xC0) >> 6, flag >> 5 & 3, (info & 0xF00) >> 2, (info >> 12 & 1) << 8);
            if ((info & 0x3F) == 0)
                du = du4, dv = dv4;
            else if ((info & 0x3F) == 1)
                du = du8, dv = dv8;
            else
                du = dv = 0;
            setlen(poly, 12);
            poly->code = 0x3C;
            poly->u0 += du;
            poly->v0 += dv;
            poly->u1 += du;
            poly->v1 += dv;
            poly->u2 += du;
            poly->v2 += dv;
            poly->u3 += du;
            poly->v3 += dv;
            if (flag & 0x10)
                poly->code = 0x3E;
        }
        n = p->n_gt3;
        for (i = 0; i < n; i++, out += sizeof(POLY_GT3), src += 5) {
            POLY_GT3 *poly = (POLY_GT3 *)out;
            unsigned int uv, info;
            unsigned char flag;

            *(unsigned int *)&poly->r0 = src[1];
            *(unsigned int *)&poly->r1 = src[2];
            *(unsigned int *)&poly->r2 = src[3];
            uv = src[4];
            *(unsigned short *)&poly->u0 = uvs[uv & 0xFF];
            *(unsigned short *)&poly->u1 = uvs[(uv & 0xFF00) >> 8];
            *(unsigned short *)&poly->u2 = uvs[uv >> 16 & 0xFF];
            flag = *flags++;
            info = texinfo[flag & 0xF];
            dy = (info & 0x3F) != 2 ? variant : 0;
            poly->clut = getClut((info & 0x3F0000) >> 12, ((info & 0x7FC00000) >> 22) + dy);
            poly->tpage = getTPage((info & 0xC0) >> 6, flag >> 5 & 3, (info & 0xF00) >> 2, (info >> 12 & 1) << 8);
            if ((info & 0x3F) == 0)
                du = du4, dv = dv4;
            else if ((info & 0x3F) == 1)
                du = du8, dv = dv8;
            else
                du = dv = 0;
            setlen(poly, 9);
            poly->code = 0x34;
            poly->u0 += du;
            poly->v0 += dv;
            poly->u1 += du;
            poly->v1 += dv;
            poly->u2 += du;
            poly->v2 += dv;
            if (flag & 0x10)
                poly->code = 0x36;
        }
        n = p->n_ft4;
        for (i = 0; i < n; i++, out += sizeof(POLY_FT4), src += 3) {
            POLY_FT4 *poly = (POLY_FT4 *)out;
            unsigned int uv, info;
            unsigned char flag;

            *(unsigned int *)&poly->r0 = src[1];
            uv = src[2];
            *(unsigned short *)&poly->u0 = uvs[uv & 0xFF];
            *(unsigned short *)&poly->u1 = uvs[(uv & 0xFF00) >> 8];
            *(unsigned short *)&poly->u2 = uvs[uv >> 16 & 0xFF];
            *(unsigned short *)&poly->u3 = uvs[uv >> 24];
            flag = *flags++;
            info = texinfo[flag & 0xF];
            dy = (info & 0x3F) != 2 ? variant : 0;
            poly->clut = getClut((info & 0x3F0000) >> 12, ((info & 0x7FC00000) >> 22) + dy);
            poly->tpage = getTPage((info & 0xC0) >> 6, flag >> 5 & 3, (info & 0xF00) >> 2, (info >> 12 & 1) << 8);
            if ((info & 0x3F) == 0)
                du = du4, dv = dv4;
            else if ((info & 0x3F) == 1)
                du = du8, dv = dv8;
            else
                du = dv = 0;
            setlen(poly, 9);
            poly->code = 0x2C;
            poly->u0 += du;
            poly->v0 += dv;
            poly->u1 += du;
            poly->v1 += dv;
            poly->u2 += du;
            poly->v2 += dv;
            poly->u3 += du;
            poly->v3 += dv;
            if (flag & 0x10)
                poly->code = 0x2E;
        }
        n = p->n_ft3;
        for (i = 0; i < n; i++, out += sizeof(POLY_FT3), src += 3) {
            POLY_FT3 *poly = (POLY_FT3 *)out;
            unsigned int uv, info;
            unsigned char flag;

            *(unsigned int *)&poly->r0 = src[1];
            uv = src[2];
            *(unsigned short *)&poly->u0 = uvs[uv & 0xFF];
            *(unsigned short *)&poly->u1 = uvs[(uv & 0xFF00) >> 8];
            *(unsigned short *)&poly->u2 = uvs[uv >> 16 & 0xFF];
            flag = *flags++;
            info = texinfo[flag & 0xF];
            dy = (info & 0x3F) != 2 ? variant : 0;
            poly->clut = getClut((info & 0x3F0000) >> 12, ((info & 0x7FC00000) >> 22) + dy);
            poly->tpage = getTPage((info & 0xC0) >> 6, flag >> 5 & 3, (info & 0xF00) >> 2, (info >> 12 & 1) << 8);
            if ((info & 0x3F) == 0)
                du = du4, dv = dv4;
            else if ((info & 0x3F) == 1)
                du = du8, dv = dv8;
            else
                du = dv = 0;
            setlen(poly, 7);
            poly->code = 0x24;
            poly->u0 += du;
            poly->v0 += dv;
            poly->u1 += du;
            poly->v1 += dv;
            poly->u2 += du;
            poly->v2 += dv;
            if (flag & 0x10)
                poly->code = 0x26;
        }
        n = p->n_f3;
        for (i = 0; i < n; i++, out += sizeof(POLY_F3), src += 2) {
            POLY_F3 *poly = (POLY_F3 *)out;

            *(unsigned int *)&poly->r0 = src[1];
            setlen(poly, 4);
            poly->code = 0x20;
        }
        n = p->n_f4;
        for (i = 0; i < n; i++, out += sizeof(POLY_F4), src += 2) {
            POLY_F4 *poly = (POLY_F4 *)out;

            *(unsigned int *)&poly->r0 = src[1];
            setlen(poly, 5);
            poly->code = 0x28;
        }
        n = p->n_g3;
        for (i = 0; i < n; i++, out += sizeof(POLY_G3), src += 4) {
            POLY_G3 *poly = (POLY_G3 *)out;

            *(unsigned int *)&poly->r0 = src[1];
            *(unsigned int *)&poly->r1 = src[2];
            *(unsigned int *)&poly->r2 = src[3];
            setlen(poly, 6);
            poly->code = 0x30;
        }
        n = p->n_g4;
        for (i = 0; i < n; i++, out += sizeof(POLY_G4), src += 5) {
            POLY_G4 *poly = (POLY_G4 *)out;

            *(unsigned int *)&poly->r0 = src[1];
            *(unsigned int *)&poly->r1 = src[2];
            *(unsigned int *)&poly->r2 = src[3];
            *(unsigned int *)&poly->r3 = src[4];
            setlen(poly, 8);
            poly->code = 0x38;
        }
    }
    return prims + p->size * 2;
}

void field_load_tex_images(char *block)
{
    RECT r;
    unsigned int i, n;
    TexImage *img;

    n = (unsigned char)block[4];
    img = (TexImage *)(block + 8);
    for (i = 0; i < n; i++) {
        r.x = img[i].x;
        r.y = img[i].y;
        r.w = img[i].w;
        r.h = img[i].h;
        func_80044000(&r, block + img[i].offset);
    }
}

#ifdef NON_MATCHING
/* Register choice only in the two FIELD.TDB cases (the TDB pointer and the index swap). */
void field_apply_tex_patches(int *block)
{
    TexPatch *p;
    int i, n;

    if (!block)
        return;
    n = block[0];
    if (!n)
        return;
    p = (TexPatch *)(block + 2);
    for (i = 0; i < n; i++) {
        switch (p[i].kind) {
        case 0:
            memcpy(p[i].to.dest, (char *)block + p[i].offset, p[i].size);
            break;
        case 1:
            if (p[i].to.index < D_800DFCA0->nimages)
                ((TdbImage *)((char *)D_800DFCA0 + D_800DFCA0->images))[p[i].to.index] =
                    *(TdbImage *)((char *)block + p[i].offset);
            break;
        case 2:
            if (p[i].to.index < D_800DFCA0->npalettes)
                ((TdbPalette *)((char *)D_800DFCA0 + D_800DFCA0->palettes))[p[i].to.index] =
                    *(TdbPalette *)((char *)block + p[i].offset);
            break;
        case 3:
            func_80044000(&p[i].to.rect, (char *)block + p[i].offset);
            break;
        }
    }
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_apply_tex_patches);
#endif

/* Gives each model to load a figure in file (0xFF: none) and sets them up from the list; their data follows the
 * figures. */
char *field_assign_model_slots(ModelList *list, char *data)
{
    FigureFile *file = (FigureFile *)data;
    ModelEntry *e = (ModelEntry *)(list + 1);
    unsigned int i;
    Figure *m;
    int bones;

    file->count = 0;
    for (i = 0; i < list->count; i++) {
        if (e[i].load) {
            e[i].slot = file->count;
            file->count++;
        } else
            e[i].slot = 0xFF;
    }
    file->x02 = 0;
    file->x01 = 0;
    file->figures = (Figure *)(file + 1);
    file->x08 = 0;
    data += sizeof(FigureFile) + file->count * sizeof(Figure);
    for (i = 0; i < list->count; i++) {
        if (!e[i].load)
            continue;
        /* The party's models have at least three animations. */
        if (e[i].bcx >= 1 && e[i].bcx <= 9 && e[i].nanims < 3)
            e[i].nanims = 3;
        m = &file->figures[e[i].slot];
        m->on = 1;
        m->x01 = -1;
        m->nbones = e[i].nbones;
        m->nparts = e[i].nparts;
        m->nanims = e[i].nanims;
        m->rx = m->ry = m->rz = 0;
        m->x = m->y = m->z = 0;
        m->bcx = e[i].bcx;
        m->face = e[i].face;
        m->scale = 0x1000;
        m->parts = bones = e[i].nbones * 4;
        m->anims = bones + e[i].nparts * 32;
        m->base = data;
        m->work = 0;
        data += e[i].nbones * 4 + e[i].nparts * 32 + e[i].nanims * 16;
    }
    D_800E0204 = 0;
    return data;
}

#define MODEL_SCRATCH ((ModelLoadScratch *)0x1F800000)
char *field_load_bcx_models(ModelList *list, FigureFile *file, char *dest, int tdb)
{
    DiscFile *bcx = MODEL_SCRATCH->bcx;
    DiscFile *tdb_file = MODEL_SCRATCH->tdb;
    unsigned int i;

    for (i = 0; i < list->count; i++) {
        /* The CD layer works in the scratchpad too. */
        MODEL_SCRATCH->bcx = bcx;
        dest = field_load_bcx(list, file, dest, i);
    }
    if (tdb) {
        cd_read_lzs(tdb_file->lba, tdb_file->size, D_800DFCA0, 0);
        while (cd_step())
            ;
    }
    return dest;
}
#undef MODEL_SCRATCH

#define COPY_PART(d, s)                                                                                                \
    {                                                                                                                  \
        ((int *)(d))[0] = ((int *)(s))[0];                                                                             \
        ((int *)(d))[1] = ((int *)(s))[1];                                                                             \
        ((int *)(d))[2] = ((int *)(s))[2];                                                                             \
        ((int *)(d))[3] = ((int *)(s))[3];                                                                             \
        ((int *)(d))[4] = ((int *)(s))[4];                                                                             \
        ((int *)(d))[5] = ((int *)(s))[5];                                                                             \
        ((int *)(d))[6] = ((int *)(s))[6];                                                                             \
        ((int *)(d))[7] = ((int *)(s))[7];                                                                             \
    }
#ifdef NON_MATCHING
/* Register choice only: the list and entries pointers (s3/s4) and the figure and count temporaries swap. */
char *field_load_bcx(ModelList *list, FigureFile *file, char *dest, int i)
{
    ModelEntry *e = (ModelEntry *)(list + 1);
    DiscFile *bcx = ((ModelLoadScratch *)0x1F800000)->bcx;
    Figure *src, *m;
    Part *sp, *dp;
    Anim *sa, *da;
    int *sb, *db;
    char *delta;
    unsigned int j, n, o;
    int k;

    if (!e[i].load)
        return dest;
    k = e[i].bcx;
    if (k < 1 || k > 9)
        return dest;
    if (!e[i].loaded) {
        switch (k) {
        case 1:
            cd_read_lzs(bcx[0].lba, bcx[0].size, dest, 0);
            break;
        case 2:
            cd_read_lzs(bcx[1].lba, bcx[1].size, dest, 0);
            break;
        case 3:
            cd_read_lzs(bcx[2].lba, bcx[2].size, dest, 0);
            break;
        case 4:
            cd_read_lzs(bcx[3].lba, bcx[3].size, dest, 0);
            break;
        case 5:
            cd_read_lzs(bcx[4].lba, bcx[4].size, dest, 0);
            break;
        case 6:
            cd_read_lzs(bcx[5].lba, bcx[5].size, dest, 0);
            break;
        case 7:
            cd_read_lzs(bcx[6].lba, bcx[6].size, dest, 0);
            break;
        case 8:
            cd_read_lzs(bcx[7].lba, bcx[7].size, dest, 0);
            break;
        case 9:
            cd_read_lzs(bcx[8].lba, bcx[8].size, dest, 0);
            break;
        }
        while (cd_step())
            ;
        for (j = 0; j < list->count; j++)
            if (e[j].bcx == k)
                e[j].loaded = 1;
        /* The .BCX: a size, its header's offset; its pointers are kept as offsets from 0x80000000. */
        m = &file->figures[e[i].slot];
        src = (Figure *)(dest + ((int *)dest)[1]);
        delta = dest - 0x80000000;
        src->base = delta + (int)src->base;
        n = src->nbones;
        sb = (int *)src->base;
        db = (int *)m->base;
        for (j = 0; j < n; j++)
            db[j] = sb[j];
        n = src->nparts;
        dp = (Part *)(m->base + m->parts);
        sp = (Part *)(src->base + src->parts);
        for (j = 0; j < n; j++) {
            COPY_PART(&dp[j], &sp[j]);
            dp[j].base = delta + (int)sp[j].base;
        }
        n = src->nanims;
        da = (Anim *)(m->base + m->anims);
        sa = (Anim *)(src->base + src->anims);
        for (j = 0; j < n; j++) {
            COPY_ANIM(&da[j], &sa[j]);
            da[j].base = delta + (int)sa[j].base;
        }
        D_800E0204 = (char *)src;
        return (char *)src;
    }
    /* Loaded for an earlier model: the same bones, parts and animations. */
    for (o = 0; o < i; o++) {
        if (e[o].bcx == k) {
            m = &file->figures[e[i].slot];
            src = &file->figures[o];
            n = src->nbones;
            sb = (int *)src->base;
            db = (int *)m->base;
            for (j = 0; j < n; j++)
                db[j] = sb[j];
            n = src->nparts;
            dp = (Part *)(m->base + m->parts);
            sp = (Part *)(src->base + src->parts);
            for (j = 0; j < n; j++)
                COPY_PART(&dp[j], &sp[j]);
            n = src->nanims;
            da = (Anim *)(m->base + m->anims);
            sa = (Anim *)(src->base + src->anims);
            for (j = 0; j < n; j++)
                COPY_ANIM(&da[j], &sa[j]);
            break;
        }
    }
    D_800E0204 = dest;
    return dest;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_load_bcx);
#endif
#undef COPY_PART

#ifdef NON_MATCHING
/* Hand-written in the game, as HIGHWAY's highway_draw_figure (the same instructions): this C is HIGHWAY's with the
 * field's globals. */
void field_draw_figure(Figure *m)
{
    MATRIX *scratch = (MATRIX *)0x1F800000;
    unsigned int w = *(unsigned int *)m;
    unsigned int pw, i;
    Part *part;
    MATRIX *root, *bone;

    if (!(w & 0xFF))
        return;
    part = (Part *)(m->parts + m->base);
    root = (MATRIX *)m->work;
    for (i = 0; i < w >> 24; i++, part++) {
        pw = *(unsigned int *)part;
        if (!(pw & 0xFF))
            continue;
        if ((signed char)(w >> 8) != -1) {
            /* The game reaches the bone as (pw & 0xFFFF) >> 3 here but (pw & 0xFF00) >> 3 below. */
            bone = (MATRIX *)((char *)root + ((pw & 0xFFFF) >> 3));
            gte_CompMatrix(root, bone, scratch);
            gte_SetRotMatrix_r(scratch);
            gte_SetTransMatrix_r(scratch);
        } else {
            bone = (MATRIX *)((char *)root + ((pw & 0xFF00) >> 3));
            gte_SetRotMatrix_r(bone);
            gte_SetTransMatrix_r(bone);
        }
        field_project_part(part);
    }
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_draw_figure);
#endif

#ifdef NATIVE
#define gte_ldv3c(v)                                                                                                   \
    (gte_write(0, ((unsigned int *)(v))[0]), gte_write(1, ((unsigned int *)(v))[1]),                                   \
     gte_write(2, ((unsigned int *)(v))[2]), gte_write(3, ((unsigned int *)(v))[3]),                                   \
     gte_write(4, ((unsigned int *)(v))[4]), gte_write(5, ((unsigned int *)(v))[5]))
#define gte_lwc2_m(reg, x) gte_write(reg, (x))
#define gte_op_now(cmd) gte_cmd((cmd) & 0x1FFFFFF)
#define gte_rtpt() gte_cmd(0x280030)
#define gte_st1(p) (((int *)(p))[0] = gte_read(14), ((int *)(p))[1] = gte_read(19))
#define gte_st3(p)                                                                                                     \
    (((int *)(p))[0] = gte_read(12), ((int *)(p))[2] = gte_read(13), ((int *)(p))[4] = gte_read(14),                   \
     ((int *)(p))[1] = gte_read(17), ((int *)(p))[3] = gte_read(18), ((int *)(p))[5] = gte_read(19))
#else
#define gte_ldv3c(v)                                                                                                   \
    __asm__ volatile("lwc2 $0, 0(%0)\nlwc2 $1, 4(%0)\nlwc2 $2, 8(%0)\nlwc2 $3, 12(%0)\nlwc2 $4, 16(%0)\n"              \
                     "lwc2 $5, 20(%0)"                                                                                 \
                     :                                                                                                 \
                     : "r"(v))
#define gte_lwc2_m(reg, x) __asm__ volatile("lwc2 $" #reg ", %0" : : "m"(x))
#define gte_op_now(cmd) __asm__ volatile(".word " #cmd)
#define gte_rtpt() __asm__ volatile("nop\nnop\n.word 0x4A280030")
#define gte_st1(p) __asm__ volatile("swc2 $14, 0(%0)\nswc2 $19, 4(%0)" : : "r"(p) : "memory")
#define gte_st3(p)                                                                                                     \
    __asm__ volatile("swc2 $12, 0(%0)\nswc2 $13, 8(%0)\nswc2 $14, 16(%0)\nswc2 $17, 4(%0)\nswc2 $18, 12(%0)\n"         \
                     "swc2 $19, 20(%0)"                                                                                \
                     :                                                                                                 \
                     : "r"(p)                                                                                          \
                     : "memory")
#endif
#define QUADS(T, step)                                                                                                 \
    for (i = 0; i < count; prim += sizeof(T)) {                                                                        \
        T *poly = (T *)prim;                                                                                           \
                                                                                                                       \
        w = *src;                                                                                                      \
        a = &pv[w & 0xFF];                                                                                             \
        b = &pv[(w & 0xFF00) >> 8];                                                                                    \
        c = &pv[w >> 16 & 0xFF];                                                                                       \
        d = &pv[w >> 24];                                                                                              \
        xa = a->sxy;                                                                                                   \
        xb = b->sxy;                                                                                                   \
        xc = c->sxy;                                                                                                   \
        gte_mtc2(12, xa);                                                                                              \
        gte_mtc2(14, xc);                                                                                              \
        gte_mtc2(13, xb);                                                                                              \
        i++;                                                                                                           \
        src += step;                                                                                                   \
        gte_op_now(0x4B400006);                                                                                        \
        tag = *(unsigned int *)poly;                                                                                   \
        *(int *)&poly->x0 = xa;                                                                                        \
        *(int *)&poly->x1 = xb;                                                                                        \
        *(int *)&poly->x2 = xc;                                                                                        \
        if (gte_mfc2_nop(24) <= 0) {                                                                                   \
            *(unsigned int *)poly = tag & hi;                                                                          \
        } else {                                                                                                       \
            *(int *)&poly->x3 = d->sxy;                                                                                \
            e = &ot[(a->sz + b->sz + c->sz + d->sz) / 16];                                                             \
            link = *e;                                                                                                 \
            *(unsigned int *)poly = (tag & hi) | (link & lo);                                                          \
            *e = (link & hi) | ((unsigned int)poly & lo);                                                              \
        }                                                                                                              \
    }
#define TRIS(T, step)                                                                                                  \
    for (i = 0; i < count; prim += sizeof(T)) {                                                                        \
        T *poly = (T *)prim;                                                                                           \
                                                                                                                       \
        w = *src;                                                                                                      \
        a = &pv[w & 0xFF];                                                                                             \
        b = &pv[(w & 0xFF00) >> 8];                                                                                    \
        c = &pv[w >> 16 & 0xFF];                                                                                       \
        xa = a->sxy;                                                                                                   \
        xb = b->sxy;                                                                                                   \
        xc = c->sxy;                                                                                                   \
        gte_mtc2(12, xa);                                                                                              \
        gte_mtc2(14, xc);                                                                                              \
        gte_mtc2(13, xb);                                                                                              \
        i++;                                                                                                           \
        src += step;                                                                                                   \
        gte_op_now(0x4B400006);                                                                                        \
        tag = *(unsigned int *)poly;                                                                                   \
        *(int *)&poly->x0 = xa;                                                                                        \
        *(int *)&poly->x1 = xb;                                                                                        \
        *(int *)&poly->x2 = xc;                                                                                        \
        if (gte_mfc2_nop(24) <= 0) {                                                                                   \
            *(unsigned int *)poly = tag & hi;                                                                          \
        } else {                                                                                                       \
            gte_lwc2_m(17, a->sz);                                                                                     \
            gte_lwc2_m(18, b->sz);                                                                                     \
            gte_lwc2_m(19, c->sz);                                                                                     \
            gte_op_now(0x4B58002D);                                                                                    \
            e = &ot[gte_mfc2_nop(7)];                                                                                  \
            link = *e;                                                                                                 \
            *(unsigned int *)poly = (tag & hi) | (link & lo);                                                          \
            *e = (link & hi) | ((unsigned int)poly & lo);                                                              \
        }                                                                                                              \
    }
#ifdef NON_MATCHING
/* Hand-written in the game, as HIGHWAY's highway_project_part: this C is HIGHWAY's with the field's globals. */
void field_project_part(Part *p)
{
    ProjVert *pv = (ProjVert *)0x1F800008;
    ProjVert *out = (ProjVert *)0x1F800008;
    unsigned int *ot = D_800DF118;
    unsigned int hi = 0xFF000000, lo = 0xFFFFFF;
    unsigned int i, n, count, counts, w, tag, link, *e;
    int xa, xb, xc;
    unsigned int *src;
    char *prim;
    ProjVert *a, *b, *c, *d;

    n = p->nverts;
    count = p->nverts / 3;
    src = (unsigned int *)(p->base + 4);
    for (i = 0; i < count; i++, src += 6, out += 3) {
        gte_ldv3c(src);
        gte_rtpt();
        gte_st3(out);
    }
    for (i = count * 3; i < n; i++, src += 2, out++) {
        gte_ldv0_r(src);
        gte_rtps();
        gte_st1(out);
    }
    prim = p->prims;
    if (D_800DF114)
        prim += p->size;
    counts = *(unsigned int *)&p->n_gt4;
    count = counts & 0xFF;
    QUADS(POLY_GT4, 6)
    count = (counts & 0xFF00) >> 8;
    TRIS(POLY_GT3, 5)
    count = counts >> 16 & 0xFF;
    QUADS(POLY_FT4, 3)
    count = counts >> 24;
    TRIS(POLY_FT3, 3)
    counts = *(unsigned int *)&p->n_f3;
    count = counts & 0xFF;
    TRIS(POLY_F3, 2)
    count = (counts & 0xFF00) >> 8;
    QUADS(POLY_F4, 2)
    count = counts >> 16 & 0xFF;
    TRIS(POLY_G3, 4)
    count = counts >> 24;
    QUADS(POLY_G4, 5)
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_project_part);
#endif
#undef QUADS
#undef TRIS
#undef gte_ldv3c
#undef gte_lwc2_m
#undef gte_op_now
#undef gte_rtpt
#undef gte_st1
#undef gte_st3

#ifdef NATIVE
#define gte_mfc2(reg) ((int)gte_read(reg))
#else
#define gte_mfc2(reg)                                                                                                  \
    ({                                                                                                                 \
        int _v;                                                                                                        \
        __asm__ volatile("mfc2 %0, $" #reg : "=r"(_v));                                                                \
        _v;                                                                                                            \
    })
#endif
#define gte_gpf0() gte_op(0x4B90003D)
#define gte_gpf12() gte_op(0x4B98003D)
#define gte_mac12_rtir()                                                                                               \
    {                                                                                                                  \
        gte_mtc2(9, gte_mfc2(25) >> 12 & 0xFFFF);                                                                      \
        gte_mtc2(10, gte_mfc2(26) >> 12 & 0xFFFF);                                                                     \
        gte_mtc2(11, gte_mfc2(27) >> 12 & 0xFFFF);                                                                     \
        gte_rtir();                                                                                                    \
    }
#ifdef NON_MATCHING
/* Hand-written in the game, as HIGHWAY's highway_pose_figure: this C is HIGHWAY's with the field's globals. */
void field_pose_figure(Figure *m, MATRIX *root, int anim, int frame)
{
    PoseScratch *sp = (PoseScratch *)0x1F800000;
    MATRIX *w;
    MATRIX *out;
    MATRIX *parent;
    Anim *q;
    unsigned char *frame_angles;
    unsigned int *rec;
    unsigned int sa, sb, sc, ha, hb, hc, word, bone, extra, i0, i1;
    int c0, c1, c2, a, b, c;
    int i, n, count;

    if (!m->on)
        return;
    gte_SetRotMatrix_r(root);
    gte_SetTransMatrix_r(root);
    w = &sp->m[0];
    if (sp->flags & 2) {
        /* The root: the figure's position (a VECTOR at 0x08) through root, and its angles (bytes 1-3 of the word at
         * 0x04) turned by root's rotation, one column at a time. */
        gte_ldlv0((char *)m + 8);
        gte_rt();
        word = *(unsigned int *)((char *)m + 4);
        gte_stlvl(&w->t);
        sa = *(unsigned int *)&D_800DF120[word >> 8 & 0xFF];
        sb = *(unsigned int *)&D_800DF120[word >> 16 & 0xFF];
        sc = *(unsigned int *)&D_800DF120[word >> 24];
        ha = sa >> 16;
        hb = sb >> 16;
        hc = sc >> 16;
        gte_mtc2(8, -((int)sa >> 16));
        gte_mtc2(9, sb & 0xFFFF);
        gte_mtc2(10, hb & 0xFFFF);
        gte_gpf12();
        gte_mtc2(9, gte_mfc2(25) & 0xFFFF);
        gte_mtc2(10, sa & 0xFFFF);
        gte_mtc2(11, gte_mfc2(26) & 0xFFFF);
        gte_rtir();
        c0 = gte_mfc2(9);
        c1 = gte_mfc2(10);
        c2 = gte_mfc2(11);
        gte_mtc2(8, sa);
        gte_mtc2(9, sb);
        gte_mtc2(10, hb);
        w->m[0][1] = c0;
        w->m[1][1] = c1;
        gte_gpf12();
        w->m[2][1] = c2;
        a = gte_mfc2(25) & 0xFFFF;
        b = gte_mfc2(26) & 0xFFFF;
        gte_mtc2(8, sc);
        gte_mtc2(9, a);
        gte_mtc2(10, ha);
        gte_mtc2(11, b);
        c = -sb;
        gte_gpf0();
        gte_mtc2(8, hc);
        gte_mtc2(9, hb);
        gte_mtc2(10, 0);
        gte_mtc2(11, c & 0xFFFF);
        gte_gpl0();
        gte_mac12_rtir()
        c0 = gte_mfc2(9);
        c1 = gte_mfc2(10);
        c2 = gte_mfc2(11);
        gte_mtc2(8, hc);
        gte_mtc2(9, a);
        gte_mtc2(10, ha);
        gte_mtc2(11, b);
        w->m[0][0] = c0;
        w->m[1][0] = c1;
        gte_gpf0();
        w->m[2][0] = c2;
        gte_mtc2(8, -(short)sc);
        gte_mtc2(9, hb);
        gte_mtc2(10, 0);
        gte_mtc2(11, c & 0xFFFF);
        gte_gpl0();
        gte_mac12_rtir()
        w->m[0][2] = gte_mfc2(9);
        w->m[1][2] = gte_mfc2(10);
        w->m[2][2] = gte_mfc2(11);
    } else
        *w = *root;
    q = (Anim *)(m->anims + m->base) + anim;
    sp->frame_values = (short *)(q->ofs_a + q->base) + frame;
    sp->fixed_values = (short *)(q->ofs_b + q->base);
    frame_angles = (unsigned char *)(*(unsigned short *)&q->x0A + q->base) + frame;
    n = m->nbones;
    count = q->nframes;
    rec = (unsigned int *)(q->base + 4);
    for (i = 0; i < n; i++, rec += 2) {
        /* A bone's word: its length, its parent (-1: the root) and whether it is drawn (its matrix kept). */
        bone = ((unsigned int *)m->base)[i];
        out = &sp->m[i + 1];
        parent = &sp->m[(signed char)(bone >> 16) + 1];
        w = (int)bone >> 24 ? (MATRIX *)(m->work + i * 32) : 0;
        out->t[2] = (short)bone;
        gte_SetRotMatrix_r(parent);
        gte_SetTransMatrix_r(parent);
        /* Its record: three angles, each fixed or (bits 0-2) an index into the frame's angle bytes. */
        word = rec[0];
        a = word >> 8 & 0xFF;
        b = word >> 16 & 0xFF;
        c = word >> 24;
        gte_mtc2(8, count);
        gte_mtc2(9, a);
        gte_mtc2(10, b);
        gte_mtc2(11, c);
        gte_gpf0();
        if (word & 1)
            a = frame_angles[gte_mfc2(25)];
        if (word & 2)
            b = frame_angles[gte_mfc2(26)];
        if (word & 4)
            c = frame_angles[gte_mfc2(27)];
        sa = *(unsigned int *)&D_800DF120[a];
        sb = *(unsigned int *)&D_800DF120[b];
        sc = *(unsigned int *)&D_800DF120[c];
        ha = sa >> 16;
        hb = sb >> 16;
        hc = sc >> 16;
        gte_mtc2(8, ha);
        gte_mtc2(9, sb & 0xFFFF);
        gte_mtc2(10, hb);
        gte_gpf12();
        gte_mtc2(9, gte_mfc2(25) & 0xFFFF);
        gte_mtc2(10, -sa & 0xFFFF);
        gte_mtc2(11, gte_mfc2(26) & 0xFFFF);
        gte_rtir();
        out->t[0] = 0;
        out->t[1] = 0;
        c0 = gte_mfc2(9);
        c1 = gte_mfc2(10);
        c2 = gte_mfc2(11);
        gte_mtc2(8, sa);
        gte_mtc2(9, sb & 0xFFFF);
        gte_mtc2(10, hb);
        out->m[0][2] = c0;
        out->m[1][2] = c1;
        gte_gpf12();
        out->m[2][2] = c2;
        if (w)
            w->m[0][2] = c0;
        i0 = gte_mfc2(25) & 0xFFFF;
        i1 = gte_mfc2(26) & 0xFFFF;
        gte_mtc2(8, sc);
        gte_mtc2(9, i0);
        gte_mtc2(10, ha);
        gte_mtc2(11, i1);
        gte_gpf0();
        if (w)
            w->m[1][2] = c1;
        gte_mtc2(8, hc);
        gte_mtc2(9, hb);
        gte_mtc2(10, 0);
        gte_mtc2(11, -sb & 0xFFFF);
        gte_gpl0();
        if (w)
            w->m[2][2] = c2;
        gte_mac12_rtir()
        c0 = gte_mfc2(9);
        c1 = gte_mfc2(10);
        c2 = gte_mfc2(11);
        gte_mtc2(8, hc);
        gte_mtc2(9, i0);
        gte_mtc2(10, ha);
        gte_mtc2(11, i1);
        out->m[0][0] = c0;
        out->m[1][0] = c1;
        gte_gpf0();
        out->m[2][0] = c2;
        if (w)
            w->m[0][0] = c0;
        gte_mtc2(8, sc);
        gte_mtc2(9, -(short)hb & 0xFFFF);
        gte_mtc2(10, 0);
        gte_mtc2(11, sb & 0xFFFF);
        gte_gpl0();
        if (w)
            w->m[1][0] = c1;
        gte_mac12_rtir()
        if (w)
            w->m[2][0] = c2;
        c0 = gte_mfc2(9);
        c1 = gte_mfc2(10);
        c2 = gte_mfc2(11);
        /* Its offsets: each from the frame's values (bits 4-6), the fixed ones, or (0xFF) none; z adds to the
         * length, x and y replace. */
        if (sp->flags & 1) {
            gte_mtc2(8, count);
            extra = rec[1];
            if (word & 0x40) {
                gte_mtc2(9, (extra & 0xFF0000) >> 16);
                gte_gpf0();
                out->t[2] += sp->frame_values[gte_mfc2(25)];
            } else if ((extra & 0xFF0000) != 0xFF0000)
                out->t[2] += sp->fixed_values[(extra & 0xFF0000) >> 16];
            if (word & 0x10) {
                gte_mtc2(9, extra & 0xFF);
                gte_gpf0();
                out->t[0] = sp->frame_values[gte_mfc2(25)];
            } else if ((extra & 0xFF) != 0xFF)
                out->t[0] = sp->fixed_values[extra & 0xFF];
            if (word & 0x20) {
                gte_mtc2(9, (extra & 0xFF00) >> 8);
                gte_gpf0();
                out->t[1] = sp->frame_values[gte_mfc2(25)];
            } else if ((extra & 0xFF00) != 0xFF00)
                out->t[1] = sp->fixed_values[(extra & 0xFF00) >> 8];
        }
        /* The place: the offsets through the parent's matrix. */
        gte_ldlv0(&out->t);
        out->m[0][1] = c0;
        out->m[1][1] = c1;
        gte_rt();
        out->m[2][1] = c2;
        if (w) {
            w->m[0][1] = c0;
            w->m[1][1] = c1;
            w->m[2][1] = c2;
        }
        gte_stlvl(&out->t);
        if (w)
            gte_stlvl(&w->t);
    }
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_pose_figure);
#endif
#undef gte_gpf0
#undef gte_gpf12
#undef gte_mac12_rtir
#undef gte_mfc2

/* Scales a whole figure by scale (0x1000 is 1): its parts' vertices, its bones' lengths and its animations. */
void field_scale_figure(Figure *m, short scale, int force)
{
    MATRIX *mat = (MATRIX *)0x1F800000;
    SVECTOR *in = (SVECTOR *)0x1F800020;
    VECTOR *out = (VECTOR *)0x1F800028;
    unsigned int i;
    unsigned int n;
    Part *parts;
    Anim *pieces;
    short *len;

    n = m->nparts;
    parts = (Part *)(m->parts + m->base);
    for (i = 0; i < n; i++)
        field_scale_part(&parts[i], scale, force);
    mat->m[0][0] = scale;
    mat->m[1][1] = scale;
    mat->m[2][2] = scale;
    mat->t[0] = mat->t[1] = mat->t[2] = 0;
    mat->m[0][1] = mat->m[0][2] = mat->m[1][0] = mat->m[1][2] = mat->m[2][0] = mat->m[2][1] = 0;
    gte_SetRotMatrix_r(mat);
    gte_SetTransMatrix_r(mat);
    /* The lengths are ints; their low halves are turned three at a time, the rest one by one. */
    n = m->nbones / 3;
    len = (short *)m->base;
    for (i = 0; i < n; i++) {
        in->vx = len[i * 6];
        in->vy = len[i * 6 + 2];
        in->vz = len[i * 6 + 4];
        gte_ldv0_r(in);
        gte_rt();
        gte_stlvnl_r(out);
        len[i * 6] = out->vx;
        len[i * 6 + 2] = out->vy;
        len[i * 6 + 4] = out->vz;
    }
    for (i = n * 3; i < m->nbones; i++) {
        in->vx = len[i * 2];
        gte_ldv0_r(in);
        gte_rt();
        gte_stlvnl_r(out);
        len[i * 2] = out->vx;
    }
    n = m->nanims;
    pieces = (Anim *)(m->anims + m->base);
    for (i = 0; i < n; i++)
        field_scale_anim(&pieces[i], scale, force);
}

/* Scales a part's vertices by scale (0x1000 is 1), once: the flag word before them says it is done, unless forced. */
void field_scale_part(Part *p, short scale, int force)
{
    MATRIX *m = (MATRIX *)0x1F800000;
    VECTOR *out = (VECTOR *)0x1F800020;
    SVECTOR *v;
    unsigned int i, n;

    if ((*(int *)p->base & 1) && !force)
        return;
    m->m[0][0] = scale;
    m->m[1][1] = scale;
    m->m[2][2] = scale;
    m->t[0] = m->t[1] = m->t[2] = 0;
    m->m[0][1] = m->m[0][2] = m->m[1][0] = m->m[1][2] = m->m[2][0] = m->m[2][1] = 0;
    gte_SetRotMatrix_r(m);
    gte_SetTransMatrix_r(m);
    n = p->nverts;
    v = (SVECTOR *)(p->base + 4);
    for (i = 0; i < n; i++) {
        gte_ldv0_r(&v[i]);
        gte_rt();
        gte_stlvnl_r(out);
        v[i].vx = out->vx;
        v[i].vy = out->vy;
        v[i].vz = out->vz;
    }
    *(int *)p->base |= 1;
}

/* Scales an animation's coordinates (shorts, by threes where they can) by scale (0x1000 is 1), once: the flag word
 * before them says it is done, unless forced. */
#ifdef NON_MATCHING
/* Register choice only: the outer counter and the group pointer, the second section's counter and offset swap (as
 * highway.c's twin). */
void field_scale_anim(Anim *q, short scale, int force)
{
    MATRIX *m = (MATRIX *)0x1F800000;
    SVECTOR *in = (SVECTOR *)0x1F800000;
    VECTOR *out = (VECTOR *)0x1F800008;
    unsigned int g, i, n, n3, count;
    Short3 *v;
    short *s;

    if (*(int *)q->base && !force)
        return;
    m->m[0][0] = scale;
    m->m[1][1] = scale;
    m->m[2][2] = scale;
    m->t[0] = m->t[1] = m->t[2] = 0;
    m->m[0][1] = m->m[0][2] = m->m[1][0] = m->m[1][2] = m->m[2][0] = m->m[2][1] = 0;
    gte_SetRotMatrix_r(m);
    gte_SetTransMatrix_r(m);
    n = q->groups;
    count = q->nframes;
    for (g = 0; g < n; g++) {
        s = (short *)(q->base + q->ofs_a) + g * count;
        v = (Short3 *)s;
        n3 = count / 3;
        for (i = 0; i < n3; i++) {
            in->vx = v[i].x;
            in->vy = v[i].y;
            in->vz = v[i].z;
            gte_ldv0_r(in);
            gte_rt();
            gte_stlvnl_r(out);
            v[i].x = out->vx;
            v[i].y = out->vy;
            v[i].z = out->vz;
        }
        for (i = n3 * 3; i < count; i++) {
            in->vx = s[i];
            gte_ldv0_r(in);
            gte_rt();
            gte_stlvnl_r(out);
            s[i] = out->vx;
        }
    }
    n = q->n_b;
    n3 = n / 3;
    for (i = 0; i < n3; i++) {
        v = (Short3 *)(q->base + q->ofs_b);
        in->vx = v[i].x;
        in->vy = v[i].y;
        in->vz = v[i].z;
        gte_ldv0_r(in);
        gte_rt();
        gte_stlvnl_r(out);
        v[i].x = out->vx;
        v[i].y = out->vy;
        v[i].z = out->vz;
    }
    for (i = n3 * 3; i < n; i++) {
        s = (short *)(q->base + q->ofs_b);
        in->vx = s[i];
        gte_ldv0_r(in);
        gte_rt();
        gte_stlvnl_r(out);
        s[i] = out->vx;
    }
    *(int *)q->base = 1;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_scale_anim);
#endif

/* Clears the models' 16 slots. */
void field_clear_model_slots(void)
{
    unsigned char (*slot)[2] = D_800DFDFC.pairs;
    int i, n = 16;

    slot[0][0] = n;
    for (i = 0; i < n; i++) {
        slot[i + 1][0] = 0;
        slot[i + 1][1] = 0;
    }
}

/* Runs a model's handler (picked by x01, -1 for none) with b, model idx and mat (the camera). */
#define PUT16(p, x) ((p)[0] = (x), (p)[1] = (unsigned short)(x) >> 8)
#define PUT32(p, x) ((p)[0] = (x), (p)[1] = (x) >> 8, (p)[2] = (x) >> 16, (p)[3] = (x) >> 24)
#ifdef NON_MATCHING
/* Register choice (the game keeps b and mat in t2/t0); case 5 loads the turned vector before the stores, and the game
 * masks the high bytes of b[6..19] through a register. */
int field_run_model_handler(Figure *m, unsigned char *b, int idx, MATRIX *mat)
{
#ifndef NATIVE
    SVECTOR unused[9]; /* never used, but the game keeps its stack room */
#endif
    Part *parts;
    MATRIX *bones;
    unsigned char *msg, (*slot)[2];
    int i;

    if (D_8009A048[idx] == 1 || D_8009A048[idx] == 2) {
        if (m->x01 != 13) {
            m->x01 = 13;
            D_8009A048[idx] = -1;
        }
    }
    if (m->x01 == -1) {
        parts = (Part *)(m->parts + m->base);
        for (i = 0; i < m->nparts; i++)
            parts[i].visible = 1;
        return 1;
    }
    switch (m->x01) {
    case 0:
        b[3] = idx;
        D_800DF11C[m->x01](m, b);
        m->x01 = -1;
        return 1;
    case 6:
    case 7:
    case 8:
    case 9:
    case 11:
    case 12:
        slot = D_800DFDFC.pairs;
        if (!b[0]) {
            slot[idx + 1][0] = 0;
            slot[idx + 1][1] = idx;
            b[1] = idx;
            return D_800DF11C[m->x01](m, b);
        }
        if (slot[idx + 1][0] == 1)
            return D_800DF11C[m->x01](m, slot[idx + 1]);
        if (b[0] != 1)
            return 1;
        slot[idx + 1][0] = 1;
        slot[idx + 1][1] = idx;
        return D_800DF11C[m->x01](m, slot[idx + 1]);
    case 1:
    case 2:
    case 3:
    case 4:
    case 10:
        D_800DF11C[m->x01](m, b);
        m->x01 = -1;
        return 1;
    case 5: {
        SVECTOR *v = (SVECTOR *)0x1F800200;
        unsigned short *out = (unsigned short *)0x1F800208;

        msg = D_800DFDFC.args;
        v->vx = b[0] | b[1] << 8;
        v->vy = b[2] | b[3] << 8;
        v->vz = b[4] | b[5] << 8;
        gte_SetRotMatrix_r(mat);
        gte_SetTransMatrix_r(mat);
        gte_ldv0_r(v);
        gte_rt();
        gte_stsv_r(out);
        PUT16(&msg[0], out[0]);
        PUT16(&msg[2], out[1]);
        PUT16(&msg[4], out[2]);
        PUT16(&msg[6], b[6] | b[7] << 8);
        PUT16(&msg[8], b[8] | b[9] << 8);
        PUT16(&msg[10], b[10] | b[11] << 8);
        PUT16(&msg[12], b[12] | b[13] << 8);
        PUT16(&msg[14], b[14] | b[15] << 8);
        PUT16(&msg[16], b[16] | b[17] << 8);
        PUT16(&msg[18], b[18] | b[19] << 8);
        D_800DF11C[m->x01](m, msg);
        m->x01 = -1;
        return 1;
    }
    case 13:
        msg = D_800DFDFC.args;
        slot = D_800DFDFC.pairs;
        if (b[0] == 2) {
            D_8009A048[idx] = -1;
            m->x01 = -1;
            slot[idx + 1][0] = 0;
            parts = (Part *)(m->parts + m->base);
            bones = (MATRIX *)m->work;
            for (i = 0; i < m->nparts; i++) {
                parts[i].visible = 1;
                gte_SetRotMatrix_r(&bones[parts[i].bone]);
                gte_SetTransMatrix_r(&bones[parts[i].bone]);
                field_project_part(&parts[i]);
            }
            return 0;
        }
        if (slot[idx + 1][0] == 1) {
            D_8009A048[idx] = 2;
            msg[0] = 1;
        } else if (D_8009A048[idx] == -1) {
            D_8009A048[idx] = 1;
            msg[0] = 0;
        } else if (D_8009A048[idx] == 1) {
            D_8009A048[idx] = 2;
            slot[idx + 1][0] = 1;
            slot[idx + 1][1] = idx;
            msg[0] = 1;
        }
        msg[1] = idx;
        PUT16(&msg[2], mat->m[0][0]);
        PUT16(&msg[4], mat->m[0][1]);
        PUT16(&msg[6], mat->m[0][2]);
        PUT16(&msg[8], mat->m[1][0]);
        PUT16(&msg[10], mat->m[1][1]);
        PUT16(&msg[12], mat->m[1][2]);
        PUT16(&msg[14], mat->m[2][0]);
        PUT16(&msg[16], mat->m[2][1]);
        PUT16(&msg[18], mat->m[2][2]);
        /* the game copies the last row twice */
        PUT16(&msg[14], mat->m[2][0]);
        PUT16(&msg[16], mat->m[2][1]);
        PUT16(&msg[18], mat->m[2][2]);
        PUT32(&msg[20], mat->t[0]);
        PUT32(&msg[24], mat->t[1]);
        PUT32(&msg[28], mat->t[2]);
        D_800DF11C[m->x01](m, msg);
        return 0;
    }
    return 1;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_run_model_handler);
#endif
#undef PUT16
#undef PUT32

/* Lights a model's vertex colours once (b: the back colour, the light colours by column, then the light directions),
 * each visible part with the lights turned into its bone's space. */
#ifdef NON_MATCHING
/* Matches on its own (the batch's draft), but in the whole file field_setup_part_prims, compiled before it, changes GCC 2.6.3's
 * register choice for the back colour's three bytes (state cc1 carries from one function to the next: dropping any one
 * of field_setup_part_prims's loops gives it back). */
int field_light_figure(Figure *m, unsigned char *b)
{
    MATRIX light;
    MATRIX *color;
#ifndef NATIVE
    SVECTOR unused[7]; /* never used, but the game keeps its stack room */
#endif
    MATRIX *lm;
    MATRIX *bones = (MATRIX *)m->work;
    Part *parts = (Part *)(m->parts + m->base);
    unsigned int i;

    gte_SetBackColor(b[0], b[1], b[2]);
    color = (MATRIX *)0x1F800200;
    color->m[0][0] = b[3] << 4;
    color->m[1][0] = b[4] << 4;
    color->m[2][0] = b[5] << 4;
    color->m[0][1] = b[6] << 4;
    color->m[1][1] = b[7] << 4;
    color->m[2][1] = b[8] << 4;
    color->m[0][2] = b[9] << 4;
    color->m[1][2] = b[10] << 4;
    color->m[2][2] = b[11] << 4;
    color->t[0] = color->t[1] = color->t[2] = 0;
    gte_SetColorMatrix_r(color);
    light.m[0][0] = b[12] | b[13] << 8;
    light.m[0][1] = b[14] | b[15] << 8;
    light.m[0][2] = b[16] | b[17] << 8;
    light.m[1][0] = b[18] | b[19] << 8;
    light.m[1][1] = b[20] | b[21] << 8;
    light.m[1][2] = b[22] | b[23] << 8;
    light.m[2][0] = b[24] | b[25] << 8;
    light.m[2][1] = b[26] | b[27] << 8;
    light.m[2][2] = b[29] << 8 | b[28];
    light.t[0] = light.t[1] = light.t[2] = 0;
    for (i = 0; i < m->nparts; i++) {
        if (parts[i].visible) {
            lm = (MATRIX *)0x1F800220;
            gte_CompMatrix_r(&light, &bones[parts[i].bone], lm);
            gte_SetLightMatrix_r(lm);
        }
        field_light_part_prims(&parts[i]);
    }
    return 1;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_light_figure);
#endif

/* Lights a part's colours in the buffer being built with nccs (the light, colour and back colour matrices set): each
 * polygon's stored colour by its normal, into the primitives already linked, keeping their kinds. */
#define LIGHT(T, step, corners, pitch)                                                                                 \
    for (i = 0; i < n; i++, out += sizeof(T), src = (PolyRGB *)((char *)src + step)) {                                 \
        T *poly = (T *)out;                                                                                            \
                                                                                                                       \
        if (*(int *)poly) {                                                                                            \
            PolyRGB *s = src;                                                                                          \
            unsigned char code = poly->code;                                                                           \
            unsigned char *rgb = &poly->r0;                                                                            \
                                                                                                                       \
            for (j = 0; j < corners; j++, rgb += pitch) {                                                              \
                gte_ldv0_r(&normals[src->c[j][3]]);                                                                    \
                gte_ldrgb_r(s->c[j]);                                                                                  \
                gte_nccs();                                                                                            \
                gte_strgb(22, rgb);                                                                                    \
            }                                                                                                          \
            poly->code = code;                                                                                         \
        }                                                                                                              \
    }
#define LIGHT1(T, step)                                                                                                \
    for (i = 0; i < n; i++, out += sizeof(T), src = (PolyRGB *)((char *)src + step)) {                                 \
        T *poly = (T *)out;                                                                                            \
        unsigned char *rgb = &poly->r0;                                                                                \
                                                                                                                       \
        if (*(int *)poly) {                                                                                            \
            unsigned char code = poly->code;                                                                           \
                                                                                                                       \
            gte_ldv0_r(&normals[src->c[0][3]]);                                                                        \
            gte_ldrgb_r(src->c[0]);                                                                                    \
            gte_nccs();                                                                                                \
            gte_strgb(22, rgb);                                                                                        \
            poly->code = code;                                                                                         \
        }                                                                                                              \
    }
#ifdef NON_MATCHING
/* Register allocation: the game moves p to t8 and gives a0 to the normal pointer, so every register is shifted. */
void field_light_part_prims(Part *p)
{
    SVECTOR *normals = D_800DF520;
    PolyRGB *src = (PolyRGB *)(p->base + p->polys);
    char *out = p->prims;
    unsigned int i, j, n, counts;

    if (D_800DF114)
        out += p->size;
    counts = *(unsigned int *)&p->n_gt4;
    n = counts & 0xFF;
    LIGHT(POLY_GT4, 0x18, 4, 12)
    n = (counts & 0xFF00) >> 8;
    LIGHT(POLY_GT3, 0x14, 3, 12)
    n = counts >> 16 & 0xFF;
    LIGHT1(POLY_FT4, 0xC)
    n = counts >> 24;
    LIGHT1(POLY_FT3, 0xC)
    counts = *(unsigned int *)&p->n_f3;
    n = counts & 0xFF;
    LIGHT1(POLY_F3, 8)
    n = (counts & 0xFF00) >> 8;
    LIGHT1(POLY_F4, 8)
    n = counts >> 16 & 0xFF;
    LIGHT(POLY_G3, 0x10, 3, 8)
    n = counts >> 24;
    LIGHT(POLY_G4, 0x14, 4, 8)
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_light_part_prims);
#endif
#undef LIGHT
#undef LIGHT1

/* Tints every part of a model by the RGB offset in b (x, y, z as little-endian shorts, then whether to tint every
 * primitive or only the linked ones). */
int field_tint_figure(Figure *m, unsigned char *b)
{
#ifndef NATIVE
    SVECTOR unused; /* never used, but the game keeps its stack room */
#endif
    unsigned int i;
    unsigned int n = m->nparts;
    Part *parts = (Part *)(m->base + m->parts);
    short x = b[1] << 8 | b[0], y = b[3] << 8 | b[2], z = b[5] << 8 | b[4];

    *(int *)0x1F800200 = b[6];
    for (i = 0; i < n; i++)
        field_tint_part(&parts[i], x, y, z);
    return 1;
}

/* Tints a part's primitives in the buffer being drawn: each corner's colour from its polygon plus (x, y, z) (an RGB
 * offset), keeping the primitives' kinds. With bit 0 of the scratchpad flag clear, only linked primitives. */
#ifdef NATIVE
#define gte_ldir_rgb(p)                                                                                                \
    (gte_write(9, ((unsigned char *)(p))[0]), gte_write(10, ((unsigned char *)(p))[1]),                                \
     gte_write(11, ((unsigned char *)(p))[2]))
#else
#define gte_ldir_rgb(p)                                                                                                \
    __asm__ volatile("lbu $12, 0(%0)\nlbu $13, 1(%0)\nlbu $14, 2(%0)\nmtc2 $12, $9\nmtc2 $13, $10\nmtc2 $14, $11"      \
                     :                                                                                                 \
                     : "r"(p)                                                                                          \
                     : "$12", "$13", "$14")
#endif
#define TINT(c)                                                                                                        \
    {                                                                                                                  \
        gte_ldmac(r, g, b);                                                                                            \
        gte_ldir_rgb(c);                                                                                               \
        gte_gpl0();                                                                                                    \
    }
void field_tint_part(Part *p, short x, short y, short z)
{
    char *out = p->prims;
    PolyRGB *src = (PolyRGB *)(p->base + p->polys);
    int r, g, b;
    unsigned int i, n, counts;
    unsigned char code;

    if (D_800DF114)
        out += p->size;
    gte_ldir0(16);
    r = x << 4;
    g = y << 4;
    b = z << 4;
    if (*(int *)0x1F800200 & 1) {
        counts = *(unsigned int *)&p->n_gt4;
        n = counts & 0xFF;
        for (i = 0; i < n; i++, out += sizeof(POLY_GT4), src = (PolyRGB *)((char *)src + 0x18)) {
            POLY_GT4 *poly = (POLY_GT4 *)out;

            code = poly->code;
            TINT(src->c[0]);
            TINT(src->c[1]);
            TINT(src->c[2]);
            gte_strgb(20, &poly->r0);
            gte_strgb(21, &poly->r1);
            gte_strgb(22, &poly->r2);
            TINT(src->c[3]);
            gte_strgb(22, &poly->r3);
            poly->code = code;
        }
        n = (counts & 0xFF00) >> 8;
        for (i = 0; i < n; i++, out += sizeof(POLY_GT3), src = (PolyRGB *)((char *)src + 0x14)) {
            POLY_GT3 *poly = (POLY_GT3 *)out;

            code = poly->code;
            TINT(src->c[0]);
            TINT(src->c[1]);
            TINT(src->c[2]);
            gte_strgb(20, &poly->r0);
            gte_strgb(21, &poly->r1);
            gte_strgb(22, &poly->r2);
            poly->code = code;
        }
        n = counts >> 16 & 0xFF;
        for (i = 0; i < n; i++, out += sizeof(POLY_FT4), src = (PolyRGB *)((char *)src + 0xC)) {
            POLY_FT4 *poly = (POLY_FT4 *)out;

            code = poly->code;
            TINT(src->c[0]);
            gte_strgb(22, &poly->r0);
            poly->code = code;
        }
        n = counts >> 24;
        for (i = 0; i < n; i++, out += sizeof(POLY_FT3), src = (PolyRGB *)((char *)src + 0xC)) {
            POLY_FT3 *poly = (POLY_FT3 *)out;

            code = poly->code;
            TINT(src->c[0]);
            gte_strgb(22, &poly->r0);
            poly->code = code;
        }
        counts = *(unsigned int *)&p->n_f3;
        n = counts & 0xFF;
        for (i = 0; i < n; i++, out += sizeof(POLY_F3), src = (PolyRGB *)((char *)src + 8)) {
            POLY_F3 *poly = (POLY_F3 *)out;

            code = poly->code;
            TINT(src->c[0]);
            gte_strgb(22, &poly->r0);
            poly->code = code;
        }
        n = (counts & 0xFF00) >> 8;
        for (i = 0; i < n; i++, out += sizeof(POLY_F4), src = (PolyRGB *)((char *)src + 8)) {
            POLY_F4 *poly = (POLY_F4 *)out;

            code = poly->code;
            TINT(src->c[0]);
            gte_strgb(22, &poly->r0);
            poly->code = code;
        }
        n = counts >> 16 & 0xFF;
        for (i = 0; i < n; i++, out += sizeof(POLY_G3), src = (PolyRGB *)((char *)src + 0x10)) {
            POLY_G3 *poly = (POLY_G3 *)out;

            code = poly->code;
            TINT(src->c[0]);
            TINT(src->c[1]);
            TINT(src->c[2]);
            gte_strgb(20, &poly->r0);
            gte_strgb(21, &poly->r1);
            gte_strgb(22, &poly->r2);
            poly->code = code;
        }
        n = counts >> 24;
        for (i = 0; i < n; i++, out += sizeof(POLY_G4), src = (PolyRGB *)((char *)src + 0x14)) {
            POLY_G4 *poly = (POLY_G4 *)out;

            code = poly->code;
            TINT(src->c[0]);
            TINT(src->c[1]);
            TINT(src->c[2]);
            gte_strgb(20, &poly->r0);
            gte_strgb(21, &poly->r1);
            gte_strgb(22, &poly->r2);
            TINT(src->c[3]);
            gte_strgb(22, &poly->r3);
            poly->code = code;
        }
        return;
    }
    /* Only the primitives linked into an ordering table this frame (a tag's address is 0 otherwise). */
    counts = *(unsigned int *)&p->n_gt4;
    n = counts & 0xFF;
    for (i = 0; i < n; i++, out += sizeof(POLY_GT4), src = (PolyRGB *)((char *)src + 0x18)) {
        POLY_GT4 *poly = (POLY_GT4 *)out;

        if (!(poly->tag << 8))
            continue;
        code = poly->code;
        TINT(src->c[0]);
        TINT(src->c[1]);
        TINT(src->c[2]);
        gte_strgb(20, &poly->r0);
        gte_strgb(21, &poly->r1);
        gte_strgb(22, &poly->r2);
        TINT(src->c[3]);
        gte_strgb(22, &poly->r3);
        poly->code = code;
    }
    n = (counts & 0xFF00) >> 8;
    for (i = 0; i < n; i++, out += sizeof(POLY_GT3), src = (PolyRGB *)((char *)src + 0x14)) {
        POLY_GT3 *poly = (POLY_GT3 *)out;

        if (!(poly->tag << 8))
            continue;
        code = poly->code;
        TINT(src->c[0]);
        TINT(src->c[1]);
        TINT(src->c[2]);
        gte_strgb(20, &poly->r0);
        gte_strgb(21, &poly->r1);
        gte_strgb(22, &poly->r2);
        poly->code = code;
    }
    n = counts >> 16 & 0xFF;
    for (i = 0; i < n; i++, out += sizeof(POLY_FT4), src = (PolyRGB *)((char *)src + 0xC)) {
        POLY_FT4 *poly = (POLY_FT4 *)out;

        if (!(poly->tag << 8))
            continue;
        code = poly->code;
        TINT(src->c[0]);
        gte_strgb(22, &poly->r0);
        poly->code = code;
    }
    n = counts >> 24;
    for (i = 0; i < n; i++, out += sizeof(POLY_FT3), src = (PolyRGB *)((char *)src + 0xC)) {
        POLY_FT3 *poly = (POLY_FT3 *)out;

        if (!(poly->tag << 8))
            continue;
        code = poly->code;
        TINT(src->c[0]);
        gte_strgb(22, &poly->r0);
        poly->code = code;
    }
    counts = *(unsigned int *)&p->n_f3;
    n = counts & 0xFF;
    for (i = 0; i < n; i++, out += sizeof(POLY_F3), src = (PolyRGB *)((char *)src + 8)) {
        POLY_F3 *poly = (POLY_F3 *)out;

        if (!(poly->tag << 8))
            continue;
        code = poly->code;
        TINT(src->c[0]);
        gte_strgb(22, &poly->r0);
        poly->code = code;
    }
    n = (counts & 0xFF00) >> 8;
    for (i = 0; i < n; i++, out += sizeof(POLY_F4), src = (PolyRGB *)((char *)src + 8)) {
        POLY_F4 *poly = (POLY_F4 *)out;

        if (!(poly->tag << 8))
            continue;
        code = poly->code;
        TINT(src->c[0]);
        gte_strgb(22, &poly->r0);
        poly->code = code;
    }
    n = counts >> 16 & 0xFF;
    for (i = 0; i < n; i++, out += sizeof(POLY_G3), src = (PolyRGB *)((char *)src + 0x10)) {
        POLY_G3 *poly = (POLY_G3 *)out;

        if (!(poly->tag << 8))
            continue;
        code = poly->code;
        TINT(src->c[0]);
        TINT(src->c[1]);
        TINT(src->c[2]);
        gte_strgb(20, &poly->r0);
        gte_strgb(21, &poly->r1);
        gte_strgb(22, &poly->r2);
        poly->code = code;
    }
    n = counts >> 24;
    for (i = 0; i < n; i++, out += sizeof(POLY_G4), src = (PolyRGB *)((char *)src + 0x14)) {
        POLY_G4 *poly = (POLY_G4 *)out;

        if (!(poly->tag << 8))
            continue;
        code = poly->code;
        TINT(src->c[0]);
        TINT(src->c[1]);
        TINT(src->c[2]);
        gte_strgb(20, &poly->r0);
        gte_strgb(21, &poly->r1);
        gte_strgb(22, &poly->r2);
        TINT(src->c[3]);
        gte_strgb(22, &poly->r3);
        poly->code = code;
    }
}
#undef TINT
#undef gte_ldir_rgb

/* Loads a model's face into its slot of VRAM (slots below 33 only): two eye images side by side and a mouth image,
 * picked by b[0], b[1] and b[2] from the face's lists; b[3] is the slot. */
#ifdef NON_MATCHING
/* Scheduling and the a1/a0 choice while computing the image pointers. */
int field_load_face(Figure *m, unsigned char *b)
{
    RECT r;
    char *img;
    int slot = b[3];

    if (slot < 33) {
        img = (char *)D_800DFCA0 + D_800DFCA0->images + D_800DFCA4[m->face][b[0]] * 512;
        r.x = slot % 4 * 16 + 0x300;
        r.y = slot / 4 * 32 + 0x100;
        r.w = 8;
        r.h = 32;
        func_80044000(&r, img);
        img = (char *)D_800DFCA0 + D_800DFCA0->images + D_800DFCA4[m->face][b[1]] * 512;
        r.x = slot % 4 * 16 + 0x308;
        r.y = slot / 4 * 32 + 0x100;
        r.w = 8;
        r.h = 32;
        func_80044000(&r, img);
        img = (char *)D_800DFCA0 + D_800DFCA0->images + D_800DFD94[m->face][b[2]] * 512;
        r.x = slot % 8 * 8 + 0x300;
        r.y = slot / 8 * 32 + 0x1A0;
        r.w = 8;
        r.h = 32;
        func_80044000(&r, img);
    }
    return 1;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_load_face);
#endif

/* Lights a model's polygon colours in place once (b: the back colour, the light colours by column, the light
 * directions, then whether to light them again), each visible part with the lights turned into its bone's space (and
 * by the root's turn when the model has one). */
#ifdef NON_MATCHING
/* Register choice: the game rematerialises every scratchpad constant into a3, GCC keeps some in t0/a2. */
int field_bake_figure_light(Figure *m, unsigned char *b)
{
    MATRIX light;
    MATRIX *color;
#ifndef NATIVE
    SVECTOR unused[7]; /* never used, but the game keeps its stack room */
#endif
    MATRIX *lm, *lm2;
    int force;
    MATRIX *bones = (MATRIX *)m->work;
    Part *parts = (Part *)(m->parts + m->base);
    unsigned int i;

    gte_SetBackColor(b[0], b[1], b[2]);
    color = (MATRIX *)0x1F800200;
    color->m[0][0] = b[3] << 4;
    color->m[1][0] = b[4] << 4;
    color->m[2][0] = b[5] << 4;
    color->m[0][1] = b[6] << 4;
    color->m[1][1] = b[7] << 4;
    color->m[2][1] = b[8] << 4;
    color->m[0][2] = b[9] << 4;
    color->m[1][2] = b[10] << 4;
    color->m[2][2] = b[11] << 4;
    color->t[0] = color->t[1] = color->t[2] = 0;
    gte_SetColorMatrix_r(color);
    light.m[0][0] = b[12] | b[13] << 8;
    light.m[0][1] = b[14] | b[15] << 8;
    light.m[0][2] = b[16] | b[17] << 8;
    light.m[1][0] = b[18] | b[19] << 8;
    light.m[1][1] = b[20] | b[21] << 8;
    light.m[1][2] = b[22] | b[23] << 8;
    light.m[2][0] = b[24] | b[25] << 8;
    light.m[2][1] = b[26] | b[27] << 8;
    light.m[2][2] = b[29] << 8 | b[28];
    light.t[0] = light.t[1] = light.t[2] = 0;
    force = b[30];
    for (i = 0; i < m->nparts; i++) {
        if (parts[i].visible) {
            lm = (MATRIX *)0x1F800220;
            if (m->x01 != -1) {
                lm2 = (MATRIX *)0x1F800240;
                gte_CompMatrix_r(bones, &bones[parts[i].bone], lm);
                gte_CompMatrix_r(&light, lm, lm2);
                gte_SetLightMatrix_r(lm2);
            } else {
                gte_CompMatrix_r(&light, &bones[parts[i].bone], lm);
                gte_SetLightMatrix_r(lm);
            }
        }
        field_bake_part_light(&parts[i], force);
    }
    return 1;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_bake_figure_light);
#endif

/* Lights a part's polygon colours in place with nccs (the light, colour and back colour matrices set), once: bit 1
 * of the flag word before its vertices says it is done, unless forced. */
#define BAKE(c, s)                                                                                                     \
    {                                                                                                                  \
        gte_ldv0_r(&normals[(c)[3]]);                                                                                  \
        gte_ldrgb_r(s);                                                                                                \
        gte_nccs();                                                                                                    \
        gte_strgb(22, lit);                                                                                            \
        (c)[0] = lit[0];                                                                                               \
        (c)[1] = lit[1];                                                                                               \
        (c)[2] = lit[2];                                                                                               \
    }
#define BAKE_1(step)                                                                                                   \
    for (i = 0; i < n; i++, src = (PolyRGB *)((char *)src + step))                                                     \
        BAKE(src->c[0], src->c[0])
#define BAKE_N(step, corners)                                                                                          \
    for (i = 0; i < n; i++, src = (PolyRGB *)((char *)src + step)) {                                                   \
        PolyRGB *s = src;                                                                                                   \
        for (j = 0; j < corners; j++)                                                                                  \
            BAKE(src->c[j], s->c[j])                                                                                   \
    }
void field_bake_part_light(Part *p, int force)
{
    SVECTOR *normals = D_800DF520;
    unsigned char *lit = (unsigned char *)0x1F800000;
    PolyRGB *src;
    unsigned int i, j, n, counts;

    if ((*(int *)p->base & 2) && !force)
        return;
    src = (PolyRGB *)(p->base + p->polys);
    counts = *(unsigned int *)&p->n_gt4;
    n = counts & 0xFF;
    BAKE_N(0x18, 4)
    n = (counts & 0xFF00) >> 8;
    BAKE_N(0x14, 3)
    n = counts >> 16 & 0xFF;
    BAKE_1(0xC)
    n = counts >> 24;
    BAKE_1(0xC)
    counts = *(unsigned int *)&p->n_f3;
    n = counts & 0xFF;
    BAKE_1(8)
    n = (counts & 0xFF00) >> 8;
    BAKE_1(8)
    n = counts >> 16 & 0xFF;
    BAKE_N(0x10, 3)
    n = counts >> 24;
    BAKE_N(0x14, 4)
    *(int *)p->base |= 2;
}
#undef BAKE
#undef BAKE_1
#undef BAKE_N

/* Turns semi-transparency and plain texturing (no shading) on or off (*b) for every primitive of a model, in both
 * buffers. */
#define SEMI_SHADE(T)                                                                                                  \
    for (j = 0; j < n; prim += sizeof(T), j++) {                                                                       \
        if (on)                                                                                                        \
            ((T *)prim)->code |= 2;                                                                                    \
        else                                                                                                           \
            ((T *)prim)->code &= ~2;                                                                                   \
        if (on)                                                                                                        \
            ((T *)prim)->code |= 1;                                                                                    \
        else                                                                                                           \
            ((T *)prim)->code &= ~1;                                                                                   \
    }
int field_set_figure_semitrans(Figure *m, unsigned char *b)
{
    Part *parts = (Part *)(m->parts + m->base);
    Part *part;
    int on = *b;
    unsigned int i, buf, j, n;
    char *prim;

    for (i = 0; i < m->nparts; i++) {
        part = &parts[i];
        for (buf = 0; buf < 2; buf++) {
            prim = part->prims;
            if (buf)
                prim += part->size;
            n = part->n_gt4;
            SEMI_SHADE(POLY_GT4)
            n = part->n_gt3;
            SEMI_SHADE(POLY_GT3)
            n = part->n_ft4;
            SEMI_SHADE(POLY_FT4)
            n = part->n_ft3;
            SEMI_SHADE(POLY_FT3)
            n = part->n_f3;
            SEMI_SHADE(POLY_F3)
            n = part->n_f4;
            SEMI_SHADE(POLY_F4)
            n = part->n_g3;
            SEMI_SHADE(POLY_G3)
            n = part->n_g4;
            SEMI_SHADE(POLY_G4)
        }
    }
    return 1;
}
#undef SEMI_SHADE

/* Tints a model by depth (b: x, y, z an RGB offset, the near limit and the flags as little-endian shorts; see
 * field_fade_part), each part with its bone's matrix set. */
#ifdef NON_MATCHING
/* Two temporaries' registers swap while decoding b[6] and the base. */
int field_fade_figure(Figure *m, unsigned char *b)
{
#ifndef NATIVE
    SVECTOR unused[3]; /* never used, but the game keeps its stack room */
#endif
    unsigned int i;
    unsigned int n = m->nparts;
    int x = b[0] | b[1] << 8, y = b[2] | b[3] << 8, z = b[4] | b[5] << 8, w = b[6] | b[7] << 8;
    Part *parts = (Part *)(m->parts + m->base);
    int v = (short)(b[8] | b[9] << 8);

    for (i = 0; i < n; i++) {
        MATRIX *mt;

        *(short *)0x1F800204 = w;
        *(int *)0x1F800200 = v;
        mt = &((MATRIX *)m->work)[parts[i].bone];
        gte_SetRotMatrix_r(mt);
        gte_SetTransMatrix_r(mt);
        field_fade_part(&parts[i], x, y, z);
    }
    return 1;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_fade_figure);
#endif

/* Tints a part's primitives in the buffer being drawn by (x, y, z) (an RGB offset) where they are nearer than the
 * scratchpad's limit (its vertices' depths from the rotation set; flag 4: by y instead of z), keeping their kinds;
 * the rest get their stored colours back. Flag 1: each Gouraud corner by its own vertex; flag 2: every primitive,
 * else only the linked ones. */
#ifdef NATIVE
#define gte_ldir_word(c) (gte_write(9, (c) & 0xFF), gte_write(10, (c) >> 8 & 0xFF), gte_write(11, (c) >> 16 & 0xFF))
#define gte_stmac2_r(p) (*(int *)(p) = gte_read(26))
#define gte_stmac3_r(p) (*(int *)(p) = gte_read(27))
#else
#define gte_ldir_word(c)                                                                                               \
    __asm__ volatile("andi $12, %0, 0xFF\nmtc2 $12, $9\nsrl $12, %0, 8\nandi $12, $12, 0xFF\nmtc2 $12, $10\n"         \
                     "srl $12, %0, 16\nandi $12, $12, 0xFF\nmtc2 $12, $11"                                             \
                     :                                                                                                 \
                     : "r"(c)                                                                                          \
                     : "$12")
#define gte_stmac2_r(p) __asm__ volatile("swc2 $26, 0(%0)" : : "r"(p) : "memory")
#define gte_stmac3_r(p) __asm__ volatile("swc2 $27, 0(%0)" : : "r"(p) : "memory")
#endif
#define AVG3(w) ((depth[(w) & 0xFF] + depth[(w) >> 8 & 0xFF] + depth[(w) >> 16 & 0xFF]) / 3)
#define AVG4(w) ((depth[(w) & 0xFF] + depth[(w) >> 8 & 0xFF] + depth[(w) >> 16 & 0xFF] + depth[(w) >> 24]) / 4)
#define FADE(c, dst)                                                                                                   \
    {                                                                                                                  \
        gte_ldmac(r, g, b);                                                                                            \
        gte_ldir_word(c);                                                                                              \
        gte_gpl0();                                                                                                    \
        gte_strgb(22, dst);                                                                                            \
    }
#define FADE_1(T, step, avg, all)                                                                                      \
    for (i = 0; i < n; i++, out += sizeof(T), src = (PolyRGB *)((char *)src + step)) {                                 \
        T *poly = (T *)out;                                                                                            \
        unsigned int w;                                                                                                \
        unsigned char code;                                                                                            \
                                                                                                                       \
        if (!(all) && !(poly->tag << 8))                                                                               \
            continue;                                                                                                  \
        w = src->x00;                                                                                                  \
        code = poly->code;                                                                                             \
        if (avg(w) < (short)lim)                                                                                       \
            FADE(*(unsigned int *)src->c, &poly->r0)                                                                   \
        else                                                                                                           \
            *(unsigned int *)&poly->r0 = *(unsigned int *)src->c;                                                      \
        poly->code = code;                                                                                             \
    }
#define FADE_N(T, step, corners, pitch, avg, all)                                                                      \
    for (i = 0; i < n; i++, out += sizeof(T), src = (PolyRGB *)((char *)src + step)) {                                 \
        T *poly = (T *)out;                                                                                            \
        unsigned int w, *c = (unsigned int *)src->c;                                                                   \
        unsigned char code;                                                                                            \
                                                                                                                       \
        if (!(all) && !(poly->tag << 8))                                                                               \
            continue;                                                                                                  \
        w = src->x00;                                                                                                  \
        code = poly->code;                                                                                             \
        if (flags & 1) {                                                                                               \
            for (j = 0; j < corners; j++) {                                                                            \
                if (depth[w >> (j * 8) & 0xFF] < (short)lim)                                                           \
                    FADE(c[j], &poly->r0 + j * pitch)                                                                  \
                else                                                                                                   \
                    *(unsigned int *)(&poly->r0 + j * pitch) = c[j];                                                   \
            }                                                                                                          \
        } else if (avg(w) < (short)lim) {                                                                              \
            for (j = 0; j < corners; j++)                                                                              \
                FADE(c[j], &poly->r0 + j * pitch)                                                                      \
        } else {                                                                                                       \
            for (j = 0; j < corners; j++)                                                                              \
                *(unsigned int *)(&poly->r0 + j * pitch) = c[j];                                                       \
        }                                                                                                              \
        poly->code = code;                                                                                             \
    }
#define FADE_PART(all)                                                                                                 \
    {                                                                                                                  \
        counts = *(unsigned int *)&p->n_gt4;                                                                           \
        n = counts & 0xFF;                                                                                             \
        FADE_N(POLY_GT4, 0x18, 4, 12, AVG4, all)                                                                       \
        n = (counts & 0xFF00) >> 8;                                                                                    \
        FADE_N(POLY_GT3, 0x14, 3, 12, AVG3, all)                                                                       \
        n = counts >> 16 & 0xFF;                                                                                       \
        FADE_1(POLY_FT4, 0xC, AVG4, all)                                                                               \
        n = counts >> 24;                                                                                              \
        FADE_1(POLY_FT3, 0xC, AVG3, all)                                                                               \
        counts = *(unsigned int *)&p->n_f3;                                                                            \
        n = counts & 0xFF;                                                                                             \
        FADE_1(POLY_F3, 8, AVG3, all)                                                                                  \
        n = (counts & 0xFF00) >> 8;                                                                                    \
        FADE_1(POLY_F4, 8, AVG4, all)                                                                                  \
        n = counts >> 16 & 0xFF;                                                                                       \
        FADE_N(POLY_G3, 0x10, 3, 8, AVG3, all)                                                                         \
        n = counts >> 24;                                                                                              \
        FADE_N(POLY_G4, 0x14, 4, 8, AVG4, all)                                                                         \
    }
#ifdef NON_MATCHING
/* The game's depth loop and its G3/G4 corner loops are software-pipelined by hand (loads hoisted across the GTE ops);
 * GCC's is 77 instructions longer. The behaviour is the same. */
void field_fade_part(Part *p, short x, short y, short z)
{
    int *depth = (int *)0x1F800010;
    int flags = *(int *)0x1F800200;
    unsigned short lim = *(unsigned short *)0x1F800204;
    SVECTOR *v = (SVECTOR *)(p->base + 4);
    char *out;
    PolyRGB *src;
    int r, g, b;
    unsigned int i, j, n, counts;

    n = p->nverts;
    if (flags & 4) {
        for (i = 0; i < n; i++) {
            gte_ldv0_r(&v[i]);
            gte_rt();
            gte_stmac2_r(&depth[i]);
        }
    } else {
        for (i = 0; i < n; i++) {
            gte_ldv0_r(&v[i]);
            gte_rt();
            gte_stmac3_r(&depth[i]);
        }
    }
    out = p->prims;
    src = (PolyRGB *)(p->base + p->polys);
    if (D_800DF114)
        out += p->size;
    gte_ldir0(16);
    r = x << 4;
    g = y << 4;
    b = z << 4;
    if (flags & 2)
        FADE_PART(1)
    else
        FADE_PART(0)
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_fade_part);
#endif
#undef AVG3
#undef AVG4
#undef FADE
#undef FADE_1
#undef FADE_N
#undef FADE_PART
#undef gte_ldir_word
#undef gte_stmac2_r
#undef gte_stmac3_r

int field_fx_ramp3(Figure *model, unsigned char *cmd)
{
#ifndef NATIVE
    unsigned char unused[0x38]; /* the game's frame keeps room nothing uses */
#endif
    FieldFxSlot *s = &D_800DFDFC.slots[cmd[1]];
    int hit;

    switch (cmd[0]) {
    case 0:
        s->move3.cur[0] = cmd[2] | cmd[3] << 8;
        s->move3.cur[1] = cmd[4] | cmd[5] << 8;
        s->move3.cur[2] = cmd[6] | cmd[7] << 8;
        s->move3.end[0] = cmd[8] | cmd[9] << 8;
        s->move3.end[1] = cmd[10] | cmd[11] << 8;
        s->move3.end[2] = cmd[12] | cmd[13] << 8;
        s->move3.step[0] = cmd[14] | cmd[15] << 8;
        s->move3.step[1] = cmd[16] | cmd[17] << 8;
        s->move3.step[2] = cmd[18] | cmd[19] << 8;
        s->move3.arg = cmd[20];
        s->move3.done = 0;
        return 1;
    case 1:
        hit = 0;
        D_800DFDFC.args[0] = s->move3.cur[0];
        D_800DFDFC.args[1] = s->move3.cur[0] >> 8;
        D_800DFDFC.args[2] = s->move3.cur[1];
        D_800DFDFC.args[3] = s->move3.cur[1] >> 8;
        D_800DFDFC.args[4] = s->move3.cur[2];
        D_800DFDFC.args[5] = s->move3.cur[2] >> 8;
        D_800DFDFC.args[6] = s->move3.arg;
        field_tint_figure(model, D_800DFDFC.args);
        if (s->move3.done == 0) {
            s->move3.cur[0] += s->move3.step[0];
            if (s->move3.step[0] >= 0 ? s->move3.cur[0] >= s->move3.end[0] : s->move3.cur[0] <= s->move3.end[0]) {
                s->move3.cur[0] = s->move3.end[0];
                hit |= 1;
            }
            s->move3.cur[1] += s->move3.step[1];
            if (s->move3.step[1] >= 0 ? s->move3.cur[1] >= s->move3.end[1] : s->move3.cur[1] <= s->move3.end[1]) {
                s->move3.cur[1] = s->move3.end[1];
                hit |= 2;
            }
            s->move3.cur[2] += s->move3.step[2];
            if (s->move3.step[2] >= 0 ? s->move3.cur[2] >= s->move3.end[2] : s->move3.cur[2] <= s->move3.end[2]) {
                s->move3.cur[2] = s->move3.end[2];
                hit |= 4;
            }
            if (hit == 7)
                s->move3.done++;
            return 0;
        }
        return 1;
    }
    return 1;
}

int field_fx_pass_args(Figure *model, unsigned char *cmd)
{
#ifndef NATIVE
    unsigned char unused[0x38]; /* the game's frame keeps room nothing uses */
#endif
    FieldFxSlot *s = &D_800DFDFC.slots[cmd[1]];

    switch (cmd[0]) {
    case 0:
        s->raw.b[0] = cmd[2];
        s->raw.b[1] = cmd[3];
        s->raw.b[2] = cmd[4];
        s->raw.b[3] = cmd[5];
        s->raw.b[4] = cmd[6];
        s->raw.b[5] = cmd[7];
        s->raw.b[6] = cmd[8];
        s->raw.b[7] = cmd[9];
        s->raw.b[8] = cmd[10];
        s->raw.b[9] = cmd[11];
        s->raw.b[10] = cmd[12];
        s->raw.b[11] = cmd[13];
        s->raw.h[0] = cmd[14] | cmd[15] << 8;
        s->raw.h[1] = cmd[16] | cmd[17] << 8;
        s->raw.h[2] = cmd[18] | cmd[19] << 8;
        s->raw.h[3] = cmd[20] | cmd[21] << 8;
        s->raw.h[4] = cmd[22] | cmd[23] << 8;
        s->raw.h[5] = cmd[24] | cmd[25] << 8;
        s->raw.h[6] = cmd[26] | cmd[27] << 8;
        s->raw.h[7] = cmd[28] | cmd[29] << 8;
        s->raw.h[8] = cmd[30] | cmd[31] << 8;
        return 1;
    case 1:
        D_800DFDFC.args[0] = s->raw.b[0];
        D_800DFDFC.args[1] = s->raw.b[1];
        D_800DFDFC.args[2] = s->raw.b[2];
        D_800DFDFC.args[3] = s->raw.b[3];
        D_800DFDFC.args[4] = s->raw.b[4];
        D_800DFDFC.args[5] = s->raw.b[5];
        D_800DFDFC.args[6] = s->raw.b[6];
        D_800DFDFC.args[7] = s->raw.b[7];
        D_800DFDFC.args[8] = s->raw.b[8];
        D_800DFDFC.args[9] = s->raw.b[9];
        D_800DFDFC.args[10] = s->raw.b[10];
        D_800DFDFC.args[11] = s->raw.b[11];
        D_800DFDFC.args[12] = s->raw.h[0];
        D_800DFDFC.args[13] = s->raw.h[0] >> 8;
        D_800DFDFC.args[14] = s->raw.h[1];
        D_800DFDFC.args[15] = s->raw.h[1] >> 8;
        D_800DFDFC.args[16] = s->raw.h[2];
        D_800DFDFC.args[17] = s->raw.h[2] >> 8;
        D_800DFDFC.args[18] = s->raw.h[3];
        D_800DFDFC.args[19] = s->raw.h[3] >> 8;
        D_800DFDFC.args[20] = s->raw.h[4];
        D_800DFDFC.args[21] = s->raw.h[4] >> 8;
        D_800DFDFC.args[22] = s->raw.h[5];
        D_800DFDFC.args[23] = s->raw.h[5] >> 8;
        D_800DFDFC.args[24] = s->raw.h[6];
        D_800DFDFC.args[25] = s->raw.h[6] >> 8;
        D_800DFDFC.args[26] = s->raw.h[7];
        D_800DFDFC.args[27] = s->raw.h[7] >> 8;
        D_800DFDFC.args[28] = s->raw.h[8];
        D_800DFDFC.args[29] = s->raw.h[8] >> 8;
        field_light_figure(model, D_800DFDFC.args);
        break;
    }
    return 0;
}

int field_fx_ramp4(Figure *model, unsigned char *cmd)
{
#ifndef NATIVE
    unsigned char unused[0x50]; /* the game's frame keeps room nothing uses */
#endif
    FieldFxSlot *s = &D_800DFDFC.slots[cmd[1]];
    int hit;

    switch (cmd[0]) {
    case 0:
        s->move4.cur[0] = cmd[2] | cmd[3] << 8;
        s->move4.cur[1] = cmd[4] | cmd[5] << 8;
        s->move4.cur[2] = cmd[6] | cmd[7] << 8;
        s->move4.cur[3] = cmd[8] | cmd[9] << 8;
        s->move4.end[0] = cmd[10] | cmd[11] << 8;
        s->move4.end[1] = cmd[12] | cmd[13] << 8;
        s->move4.end[2] = cmd[14] | cmd[15] << 8;
        s->move4.end[3] = cmd[16] | cmd[17] << 8;
        s->move4.step[0] = cmd[18] | cmd[19] << 8;
        s->move4.step[1] = cmd[20] | cmd[21] << 8;
        s->move4.step[2] = cmd[22] | cmd[23] << 8;
        s->move4.step[3] = cmd[24] | cmd[25] << 8;
        s->move4.arg = cmd[26];
        s->move4.done = 0;
        return 1;
    case 1:
        hit = 0;
        D_800DFDFC.args[0] = s->move4.cur[0];
        D_800DFDFC.args[1] = s->move4.cur[0] >> 8;
        D_800DFDFC.args[2] = s->move4.cur[1];
        D_800DFDFC.args[3] = s->move4.cur[1] >> 8;
        D_800DFDFC.args[4] = s->move4.cur[2];
        D_800DFDFC.args[5] = s->move4.cur[2] >> 8;
        D_800DFDFC.args[6] = s->move4.cur[3];
        D_800DFDFC.args[7] = s->move4.cur[3] >> 8;
        D_800DFDFC.args[8] = s->move4.arg;
        field_fade_figure(model, D_800DFDFC.args);
        if (s->move4.done == 0) {
            s->move4.cur[0] += s->move4.step[0];
            if (s->move4.step[0] >= 0 ? s->move4.cur[0] >= s->move4.end[0] : s->move4.cur[0] <= s->move4.end[0]) {
                s->move4.cur[0] = s->move4.end[0];
                hit |= 1;
            }
            s->move4.cur[1] += s->move4.step[1];
            if (s->move4.step[1] >= 0 ? s->move4.cur[1] >= s->move4.end[1] : s->move4.cur[1] <= s->move4.end[1]) {
                s->move4.cur[1] = s->move4.end[1];
                hit |= 2;
            }
            s->move4.cur[2] += s->move4.step[2];
            if (s->move4.step[2] >= 0 ? s->move4.cur[2] >= s->move4.end[2] : s->move4.cur[2] <= s->move4.end[2]) {
                s->move4.cur[2] = s->move4.end[2];
                hit |= 4;
            }
            s->move4.cur[3] += s->move4.step[3];
            if (s->move4.step[3] >= 0 ? s->move4.cur[3] >= s->move4.end[3] : s->move4.cur[3] <= s->move4.end[3]) {
                s->move4.cur[3] = s->move4.end[3];
                hit |= 8;
            }
            if (hit == 15)
                s->move4.done++;
            return 0;
        }
        return 1;
    }
    return 1;
}

#ifdef NATIVE
#define gte_SetColorMatrix(r)                                                                                          \
    (gte_write_ctrl(16, ((unsigned int *)(r))[0]), gte_write_ctrl(17, ((unsigned int *)(r))[1]),                       \
     gte_write_ctrl(18, ((unsigned int *)(r))[2]), gte_write_ctrl(19, ((unsigned int *)(r))[3]),                       \
     gte_write_ctrl(20, ((unsigned int *)(r))[4]))
#define gte_SetLightMatrix(r)                                                                                          \
    (gte_write_ctrl(8, ((unsigned int *)(r))[0]), gte_write_ctrl(9, ((unsigned int *)(r))[1]),                         \
     gte_write_ctrl(10, ((unsigned int *)(r))[2]), gte_write_ctrl(11, ((unsigned int *)(r))[3]),                       \
     gte_write_ctrl(12, ((unsigned int *)(r))[4]))
#else
#define gte_SetColorMatrix(r)                                                                                          \
    __asm__ volatile("lw $12, 0(%0)\n"                                                                                 \
                     "lw $13, 4(%0)\n"                                                                                 \
                     "ctc2 $12, $16\n"                                                                                 \
                     "ctc2 $13, $17\n"                                                                                 \
                     "lw $12, 8(%0)\n"                                                                                 \
                     "lw $13, 12(%0)\n"                                                                                \
                     "lw $14, 16(%0)\n"                                                                                \
                     "ctc2 $12, $18\n"                                                                                 \
                     "ctc2 $13, $19\n"                                                                                 \
                     "ctc2 $14, $20"                                                                                   \
                     :                                                                                                 \
                     : "r"(r)                                                                                          \
                     : "$12", "$13", "$14")
#define gte_SetLightMatrix(r)                                                                                          \
    __asm__ volatile("lw $12, 0(%0)\n"                                                                                 \
                     "lw $13, 4(%0)\n"                                                                                 \
                     "ctc2 $12, $8\n"                                                                                  \
                     "ctc2 $13, $9\n"                                                                                  \
                     "lw $12, 8(%0)\n"                                                                                 \
                     "lw $13, 12(%0)\n"                                                                                \
                     "lw $14, 16(%0)\n"                                                                                \
                     "ctc2 $12, $10\n"                                                                                 \
                     "ctc2 $13, $11\n"                                                                                 \
                     "ctc2 $14, $12"                                                                                   \
                     :                                                                                                 \
                     : "r"(r)                                                                                          \
                     : "$12", "$13", "$14")
#endif
#ifdef NON_MATCHING
/* The colour matrix's three values: the game keeps a redundant `and ~0xFF` on the high byte that GCC folds before the
 * << 4, so the -256 constant and the scratch pointer get other registers. */
int field_fx_point_light(Figure *model, unsigned char *cmd)
{
    SVECTOR light;
    Part *parts = (Part *)((unsigned char *)model->base + model->parts);
    MATRIX *mats = (MATRIX *)model->work;
    MATRIX *m = (MATRIX *)0x1F800200;
    unsigned int i;
    int r;

    gte_SetBackColor(cmd[14] | cmd[15] << 8, cmd[16] | cmd[17] << 8, cmd[18] | cmd[19] << 8);
    r = cmd[8] | cmd[9] << 8 & ~0xFF;
    m->m[0][0] = r << 4;
    r = cmd[10] | cmd[11] << 8 & ~0xFF;
    m->m[1][0] = r << 4;
    r = cmd[12] | cmd[13] << 8 & ~0xFF;
    m->m[2][0] = r << 4;
    m->m[0][1] = 0;
    m->m[1][1] = 0;
    m->m[2][1] = 0;
    m->m[0][2] = 0;
    m->m[1][2] = 0;
    m->m[2][2] = 0;
    gte_SetColorMatrix(m);
    m->m[1][0] = 0;
    m->m[1][1] = 0;
    m->m[1][2] = 0;
    m->m[2][0] = 0;
    m->m[2][1] = 0;
    m->m[2][2] = 0;
    gte_SetLightMatrix(m);
    light.vx = cmd[0] | cmd[1] << 8 & ~0xFF;
    light.vy = cmd[2] | cmd[3] << 8 & ~0xFF;
    light.vz = cmd[4] | cmd[5] << 8 & ~0xFF;
    light.pad = cmd[6] | cmd[7] << 8 & ~0xFF;
    for (i = 0; i < model->nparts; i++) {
        if (parts[i].visible) {
            gte_SetRotTrans(&mats[parts[i].bone]);
            field_part_point_light(&parts[i], &light);
        }
    }
    return 1;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_fx_point_light);
#endif
#undef gte_SetColorMatrix
#undef gte_SetLightMatrix

#ifdef NATIVE
#define gte_ReadRotTrans_r(m)                                                                                          \
    {                                                                                                                  \
        int _i;                                                                                                        \
        for (_i = 0; _i < 8; _i++)                                                                                     \
            ((unsigned int *)(m))[_i] = gte_read_ctrl(_i);                                                             \
    }
#define gte_ldL1_r(v) (gte_write_ctrl(8, ((unsigned int *)(v))[0]), gte_write_ctrl(9, ((unsigned int *)(v))[1]))
#else
#define gte_ReadRotTrans_r(m)                                                                                          \
    __asm__ volatile("cfc2 $12, $0\n"                                                                                  \
                     "cfc2 $13, $1\n"                                                                                  \
                     "sw $12, 0(%0)\n"                                                                                 \
                     "sw $13, 4(%0)\n"                                                                                 \
                     "cfc2 $12, $2\n"                                                                                  \
                     "cfc2 $13, $3\n"                                                                                  \
                     "cfc2 $14, $4\n"                                                                                  \
                     "sw $12, 8(%0)\n"                                                                                 \
                     "sw $13, 12(%0)\n"                                                                                \
                     "sw $14, 16(%0)\n"                                                                                \
                     "cfc2 $12, $5\n"                                                                                  \
                     "cfc2 $13, $6\n"                                                                                  \
                     "cfc2 $14, $7\n"                                                                                  \
                     "sw $12, 20(%0)\n"                                                                                \
                     "sw $13, 24(%0)\n"                                                                                \
                     "sw $14, 28(%0)"                                                                                  \
                     :                                                                                                 \
                     : "r"(m)                                                                                          \
                     : "$12", "$13", "$14", "memory")
#define gte_ldL1_r(v)                                                                                                  \
    __asm__ volatile("lw $12, 0(%0)\nlw $13, 4(%0)\nctc2 $12, $8\nctc2 $13, $9" : : "r"(v) : "$12", "$13")
#endif
#define FIELD_LIGHT_FLAT(count, prim_size, rec_size)                                                                   \
    for (i = 0; i < (count); i++) {                                                                                    \
        if (*(int *)prims) {                                                                                           \
            lv = &lights[polys[0]];                                                                                    \
            tmp->vx = lv->vx * lv->pad >> 12;                                                                          \
            code = prims[7];                                                                                           \
            tmp->vy = lv->vy * lv->pad >> 12;                                                                          \
            tmp->vz = lv->vz * lv->pad >> 12;                                                                          \
            gte_ldv0_r(tmp);                                                                                           \
            gte_rtv0();                                                                                                \
            gte_stsv_r(tmp);                                                                                           \
            gte_ldL1_r(tmp);                                                                                           \
            gte_ldv0_r(&D_800DF520[polys[7]]);                                                                         \
            gte_ldrgb_r(polys + 4);                                                                                    \
            gte_nccs();                                                                                                \
            gte_strgb2_r(prims + 4);                                                                                   \
            prims[7] = code;                                                                                           \
        }                                                                                                              \
        prims += (prim_size);                                                                                          \
        polys += (rec_size);                                                                                           \
    }
#define FIELD_LIGHT_SMOOTH(count, prim_size, rec_size, corners, colour_size)                                           \
    for (i = 0; i < (count); i++) {                                                                                    \
        if (*(int *)prims) {                                                                                           \
            code = prims[7];                                                                                           \
            for (k = 0; k < (corners); k++) {                                                                          \
                lv = &lights[polys[k]];                                                                                \
                tmp->vx = lv->vx * lv->pad >> 12;                                                                      \
                tmp->vy = lv->vy * lv->pad >> 12;                                                                      \
                tmp->vz = lv->vz * lv->pad >> 12;                                                                      \
                gte_ldv0_r(tmp);                                                                                       \
                gte_rtv0();                                                                                            \
                gte_stsv_r(tmp);                                                                                       \
                gte_ldL1_r(tmp);                                                                                       \
                gte_ldv0_r(&D_800DF520[polys[k * 4 + 7]]);                                                             \
                gte_ldrgb_r((int *)(polys + 4) + k);                                                                        \
                gte_nccs();                                                                                            \
                gte_strgb2_r(prims + k * (colour_size) + 4);                                                           \
            }                                                                                                          \
            prims[7] = code; /* the colour's top byte overwrote the GPU code */                                        \
        }                                                                                                              \
        prims += (prim_size);                                                                                          \
        polys += (rec_size);                                                                                           \
    }
#ifdef NON_MATCHING
/* Register allocation in the eight polygon loops; the vertex loop and the frame match. */
void field_part_point_light(Part *part, SVECTOR *light)
{
    SVECTOR *lights = (SVECTOR *)0x1F800040; /* per vertex: the way to the light, and its falloff (4.12) */
    MATRIX *m = (MATRIX *)0x1F800020;
    int *pos = (int *)0x1F800000;
    SVECTOR *tmp = (SVECTOR *)0x1F800000;
    SVECTOR *verts;
    unsigned char *polys;
    unsigned char *prims;
    SVECTOR *lv;
    unsigned int kinds;
    unsigned int n;
    unsigned int i;
    unsigned int k;
    short lx, ly, lz;
    int dx, dy, dz;
    int d, t;
    unsigned char code;

    n = part->nverts;
    light->pad++;
    verts = (SVECTOR *)(part->base + 4);
    lx = light->vx;
    ly = light->vy;
    lz = light->vz;
    for (i = 0; i < n; i++) {
        gte_ldv0_r(&verts[i]);
        gte_rt();
        gte_stlvnl_r(pos);
        dx = lx - pos[0];
        dy = ly - pos[1];
        dz = lz - pos[2];
        d = SquareRoot0(dx * dx + dy * dy + dz * dz) + 2;
        lights[i].vx = (dx << 12) / d;
        lights[i].vy = (dy << 12) / d;
        lights[i].vz = (dz << 12) / d;
        t = light->pad - d;
        if (t < 0)
            t = 0;
        lights[i].pad = (t << 12) / light->pad;
    }
    gte_ReadRotTrans_r(m);
    TransposeMatrix(m, (MATRIX *)0x1F800000);
    gte_SetRotTrans((MATRIX *)0x1F800000);
    polys = part->base + part->polys;
    prims = part->prims;
    if (D_800DF114)
        prims += part->size;
    kinds = *(unsigned int *)&part->n_gt4;
    n = kinds & 0xFF;
    FIELD_LIGHT_SMOOTH(n, 0x34, 0x18, 4, 12);
    n = (kinds & 0xFF00) >> 8;
    FIELD_LIGHT_SMOOTH(n, 0x28, 0x14, 3, 12);
    n = kinds >> 16 & 0xFF;
    FIELD_LIGHT_FLAT(n, 0x28, 0xC);
    n = kinds >> 24;
    FIELD_LIGHT_FLAT(n, 0x20, 0xC);
    kinds = *(unsigned int *)&part->n_f3;
    n = kinds & 0xFF;
    FIELD_LIGHT_FLAT(n, 0x14, 8);
    n = (kinds & 0xFF00) >> 8;
    FIELD_LIGHT_FLAT(n, 0x18, 8);
    n = kinds >> 16 & 0xFF;
    FIELD_LIGHT_SMOOTH(n, 0x1C, 0x10, 3, 8);
    n = kinds >> 24;
    FIELD_LIGHT_SMOOTH(n, 0x24, 0x14, 4, 8);
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_part_point_light);
#endif
#undef FIELD_LIGHT_FLAT
#undef FIELD_LIGHT_SMOOTH
#undef gte_ReadRotTrans_r
#undef gte_ldL1_r

#ifdef NON_MATCHING
/* The game computes (z0 + z1) >> 1 and throws it away, then always clears z2 (the sprites go in slot 0): the same
 * behaviour, but without the dead sum the z and p0 registers swap. */
int field_fx_bone_glow(Figure *model, unsigned char *cmd)
{
    MATRIX ident;
    SVECTOR v;
    DVECTOR sxy;
#ifndef NATIVE
    VECTOR unused;
#endif
    int idx = cmd[1];
    FieldFxSlot *s = &D_800DFDFC.slots[idx];
    unsigned int *ot;
    FieldBone *bones;
    FieldBoneSprite *sprites;
    FieldBoneSprite *sp;
    POLY_FT4 *q;
    int *z;
    short *p1;
    short *p0;
    int buf;
    int n;
    int i;
    int t;
    short size, half;

    switch (cmd[0]) {
    case 0:
        s->bones.level = cmd[2] | cmd[3] << 8;
        s->bones.v[0] = cmd[4] | cmd[5] << 8;
        s->bones.v[1] = cmd[6] | cmd[7] << 8;
        s->bones.v[2] = cmd[8] | cmd[9] << 8;
        s->bones.frame = 0;
        s->bones.tick = 0;
        s->bones.arg = cmd[10];
        field_fx_bone_glow_init(model, idx);
        break;
    case 1:
        D_800DFDFC.args[0] = s->bones.v[0];
        D_800DFDFC.args[1] = s->bones.v[0] >> 8;
        D_800DFDFC.args[2] = s->bones.v[1];
        D_800DFDFC.args[3] = s->bones.v[1] >> 8;
        D_800DFDFC.args[4] = s->bones.v[2];
        D_800DFDFC.args[5] = s->bones.v[2] >> 8;
        D_800DFDFC.args[6] = s->bones.level;
        D_800DFDFC.args[7] = s->bones.level >> 8;
        ot = D_800DF118;
        D_800DFDFC.args[8] = s->bones.arg;
        field_fade_figure(model, D_800DFDFC.args);
        if (!D_80074EA4[idx].anim)
            break;
        n = model->nbones;
        bones = (FieldBone *)model->base;
        ident.m[2][2] = 0x1000;
        ident.m[1][1] = 0x1000;
        ident.m[0][0] = 0x1000;
        ident.t[2] = 0;
        ident.t[1] = 0;
        ident.t[0] = 0;
        ident.m[2][1] = 0;
        ident.m[2][0] = 0;
        ident.m[1][2] = 0;
        ident.m[1][0] = 0;
        ident.m[0][2] = 0;
        ident.m[0][1] = 0;
        sprites = &D_800E0200[idx * 30];
        buf = D_800DF114;
        for (i = 1; i < n; i++) {
            sp = &sprites[i];
            if (!bones[i].shown)
                continue;
            gte_SetRotTrans(&((MATRIX *)model->work)[i]);
            p0 = (short *)0x1F800200;
            p1 = (short *)0x1F800208;
            z = (int *)0x1F800210;
            v.vx = 0;
            v.vy = 0;
            v.vz = 0;
            gte_ldv0_r(&v);
            gte_rtps();
            gte_stsv_r(p0);
            gte_stsz_r(z);
            v.vx = 0;
            v.vy = 0;
            v.vz = ~sp->tip;
            gte_ldv0_r(&v);
            gte_rtps();
            gte_stsv_r(p1);
            gte_stsz_r(&z[1]);
            /* where the bone crosses the level, as a fraction of it (4.12) */
            if (p1[2] != p0[2] &&
                (unsigned int)(t = ((s->bones.level - p0[2]) << 12) / (p1[2] - p0[2])) <
                    0x1200) {
                sp->shown = 1;
                sp->z = s->bones.level;
                sp->x = (t * (p1[0] - p0[0]) >> 12) + p0[0];
                sp->y = (t * (p1[1] - p0[1]) >> 12) + p0[1];
                gte_SetRotTrans(model->work);
                v.vx = sp->x;
                v.vy = sp->y;
                v.vz = sp->z;
                gte_ldv0_r(&v);
                gte_rtps();
                gte_stsxy_r(&sxy);
                gte_stsz_r(&z[2]);
                size = -(z[2] * 20 / 2048) + 40;
                if (size < 8)
                    size = 8;
                q = &sp->quad[buf];
                half = size / 2;
                q->x0 = sxy.vx - half;
                q->y0 = sxy.vy - half;
                q->x1 = size + (sxy.vx - half);
                q->y1 = sxy.vy - half;
                q->x2 = sxy.vx - half;
                q->y2 = size + (sxy.vy - half);
                q->x3 = size + (sxy.vx - half);
                q->y3 = size + (sxy.vy - half);
                q->u0 = s->bones.frame * 32;
                q->v0 = 0x90;
                q->u1 = s->bones.frame * 32 + 32;
                q->v1 = 0x90;
                q->u2 = s->bones.frame * 32;
                q->v2 = 0xB0;
                q->u3 = s->bones.frame * 32 + 32;
                q->v3 = 0xB0;
            } else {
                sp->shown = 0;
            }
            /* The game works a depth out of the two ends here and drops it: the sprites always go in slot 0. */
            z[2] -= sp->tip / 8 < 0;
            if (z[2])
                z[2] = 0;
            if (sp->shown == 1)
                addPrim(ot + z[2], &sp->quad[buf]);
        }
        break;
    }
    if (++s->bones.tick >= 3) {
        s->bones.tick = 0;
        if (++s->bones.frame >= 4)
            s->bones.frame = 0;
    }
    return 0;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_fx_bone_glow);
#endif

#define setPolyFT4(p) (setlen(p, 9), setcode(p, 0x2C))
void field_fx_bone_glow_init(Figure *model, int idx)
{
    FieldBoneSprite *sprites = &D_800E0200[idx * 30];
    unsigned short clut = getClut(704, 432);
    unsigned short tpage = getTPage(1, 0, 704, 256);
    FieldBone *bones = (FieldBone *)model->base;
    FieldBoneSprite *sp;
    int i;
    int n = 31;

    for (i = 1; i < n; i++) {
        sp = &sprites[i];
        setPolyFT4(&sp->quad[0]);
        setPolyFT4(&sp->quad[1]);
        setSemiTrans(&sp->quad[0], 1);
        setSemiTrans(&sp->quad[1], 1);
        sp->quad[0].b0 = sp->quad[1].b0 = 0x80;
        sp->quad[0].g0 = sp->quad[1].g0 = 0x80;
        sp->quad[0].r0 = sp->quad[1].r0 = 0x80;
        sp->quad[1].clut = clut;
        sp->quad[0].clut = clut;
        sp->quad[1].tpage = tpage;
        sp->quad[0].tpage = tpage;
        sp->x = 0;
        sp->y = 0;
        sp->z = 0;
        sp->tip = -bones[i].length;
        sp->shown = 0;
    }
}
#undef setPolyFT4

int field_fx_show_parts(Figure *model, unsigned char *cmd)
{
    int n = cmd[0];
    unsigned char *parts;
    int i;
    int part;

    if (n > 0) {
        parts = (unsigned char *)(model->base + model->parts);
        for (i = 0; i < n; i++) {
            part = cmd[i * 2 + 1];
            if (part < model->nparts)
                parts[part * 32] = cmd[i * 2 + 2];
        }
    }
    return 1;
}

#ifdef NON_MATCHING
/* Only stack placement (the game spills model at sp+0x10 with free slots behind) and two register picks. */
int field_fx_reflect(Figure *model, unsigned char *cmd)
{
#ifndef NATIVE
    VECTOR unused; /* the game's frame keeps room nothing uses */
#endif
    FieldFxSlot *s = &D_800DFDFC.slots[cmd[1]];
    Part *parts;
    SVECTOR *n, *pt, *up, *cross, *axis;
    MATRIX *to, *rot, *back, *part, *undo;
    MATRIX *mats;
    short *v;
    short cs, sn;
    int ax, ay, az;
    int xx, yy, zz, xy, xz, yz, xs, ys, zs;
    int c1;
    unsigned int i;
    unsigned int k;

    switch (cmd[0]) {
    case 0:
        n = (SVECTOR *)0x1F800208;
        pt = (SVECTOR *)0x1F800210;
        up = (SVECTOR *)0x1F800218;
        s->plane.normal_in[0] = cmd[2] | cmd[3] << 8;
        s->plane.normal_in[1] = cmd[4] | cmd[5] << 8;
        s->plane.normal_in[2] = cmd[6] | cmd[7] << 8;
        s->plane.dist = cmd[8] | cmd[9] << 8;
        ((SVECTOR *)0x1F800200)->vx = s->plane.normal_in[0];
        ((SVECTOR *)0x1F800200)->vy = s->plane.normal_in[1];
        ((SVECTOR *)0x1F800200)->vz = s->plane.normal_in[2];
        ((SVECTOR *)0x1F800200)->pad = 0;
        VectorNormalSS((SVECTOR *)0x1F800200, n);
        cross = (SVECTOR *)0x1F800220;
        s->plane.normal[0] = n->vx;
        s->plane.normal[1] = n->vy;
        axis = (SVECTOR *)0x1F800228;
        s->plane.normal[2] = n->vz;
        /* the point where the plane meets the first axis the normal isn't flat on */
        if (n->vz) {
            pt->vy = 0;
            pt->vx = 0;
            pt->vz = (s->plane.dist << 12) / n->vz;
        } else if (n->vy) {
            pt->vz = 0;
            pt->vx = 0;
            pt->vy = (s->plane.dist << 12) / n->vy;
        } else if (n->vx) {
            pt->vz = 0;
            pt->vy = 0;
            pt->vx = (s->plane.dist << 12) / n->vx;
        } else {
            return 1;
        }
        s->plane.point[0] = pt->vx;
        s->plane.point[1] = pt->vy;
        s->plane.point[2] = pt->vz;
        /* the turn taking the normal onto z: its cosine and sine, and the axis it turns about */
        up->vx = 0;
        up->vy = 0;
        up->vz = 0x1000;
        cs = (n->vx * up->vx + n->vy * up->vy + n->vz * up->vz) / 4096;
        cross->vx = (n->vy * up->vz - up->vy * n->vz) / 4096;
        cross->vy = (up->vx * n->vz - n->vx * up->vz) / 4096;
        cross->vz = (n->vx * up->vy - up->vx * n->vy) / 4096;
        sn = SquareRoot0(cross->vx * cross->vx + cross->vy * cross->vy + cross->vz * cross->vz);
        VectorNormalSS(cross, axis);
        if (!axis->vx && !axis->vy && !axis->vz) {
            s->plane.rot[0][0] = 0x1000;
            s->plane.rot[0][1] = 0;
            s->plane.rot[0][2] = 0;
            s->plane.rot[1][0] = 0;
            s->plane.rot[1][1] = 0x1000;
            s->plane.rot[1][2] = 0;
            s->plane.rot[2][0] = 0;
            s->plane.rot[2][1] = 0;
            s->plane.rot[2][2] = 0x1000;
        } else {
            ax = axis->vx;
            ay = axis->vy;
            az = axis->vz;
            xx = ax * ax;
            yy = ay * ay;
            zz = az * az;
            xy = ax * ay;
            xz = ax * az;
            yz = ay * az;
            xs = ax * sn;
            ys = ay * sn;
            zs = az * sn;
            c1 = 0x1000 - cs;
            s->plane.rot[0][0] = (xx + cs * ((0x1000000 - xx) / 4096)) / 4096;
            s->plane.rot[0][1] = (xy / 4096 * c1 - zs) / 4096;
            s->plane.rot[0][2] = (xz / 4096 * c1 + ys) / 4096;
            s->plane.rot[1][0] = (xy / 4096 * c1 + zs) / 4096;
            s->plane.rot[1][1] = (yy + cs * ((0x1000000 - yy) / 4096)) / 4096;
            s->plane.rot[1][2] = (yz / 4096 * c1 - xs) / 4096;
            s->plane.rot[2][0] = (xz / 4096 * c1 - ys) / 4096;
            s->plane.rot[2][1] = (yz / 4096 * c1 + xs) / 4096;
            s->plane.rot[2][2] = (zz + cs * ((0x1000000 - zz) / 4096)) / 4096;
        }
        parts = (Part *)((unsigned char *)model->base + model->parts);
        for (k = 0; k < model->nparts; k++)
            parts[k].visible = 0;
        break;
    case 1:
        v = (short *)0x1F800200;
        to = (MATRIX *)0x1F800208;
        rot = (MATRIX *)0x1F800228;
        back = (MATRIX *)0x1F800248;
        part = (MATRIX *)0x1F800268;
        parts = (Part *)((unsigned char *)model->base + model->parts);
        mats = (MATRIX *)model->work;
        to->m[2][2] = 0x1000;
        to->m[1][1] = 0x1000;
        to->m[0][0] = 0x1000;
        to->t[2] = 0;
        to->t[1] = 0;
        to->t[0] = 0;
        to->m[2][1] = 0;
        to->m[2][0] = 0;
        to->m[1][2] = 0;
        to->m[1][0] = 0;
        to->m[0][2] = 0;
        to->m[0][1] = 0;
        rot->t[2] = 0;
        rot->t[1] = 0;
        rot->t[0] = 0;
        back->t[2] = 0;
        back->t[1] = 0;
        back->t[0] = 0;
        undo = (MATRIX *)0x1F800288;
        v[0] = s->plane.normal[0];
        v[1] = s->plane.normal[1];
        v[2] = s->plane.normal[2];
        v[3] = 0;
        for (i = 0; i < model->nparts; i++) {
            to->t[0] = -s->plane.point[0];
            to->t[1] = -s->plane.point[1];
            to->t[2] = -s->plane.point[2];
            rot->m[0][0] = s->plane.rot[0][0];
            rot->m[0][1] = s->plane.rot[0][1];
            rot->m[0][2] = s->plane.rot[0][2];
            rot->m[1][0] = s->plane.rot[1][0];
            rot->m[1][1] = s->plane.rot[1][1];
            rot->m[1][2] = s->plane.rot[1][2];
            rot->m[2][0] = s->plane.rot[2][0];
            rot->m[2][1] = s->plane.rot[2][1];
            rot->m[2][2] = s->plane.rot[2][2];
            gte_CompMatrix_r(to, &mats[parts[i].bone], part);
            gte_CompMatrix_r(rot, part, part);
            to->t[0] = s->plane.point[0];
            to->t[1] = s->plane.point[1];
            to->t[2] = s->plane.point[2];
            TransposeMatrix(rot, back);
            gte_CompMatrix_r(mats, to, undo);
            gte_CompMatrix_r(undo, back, undo);
            field_draw_part_reflected(&parts[i], (SVECTOR *)v, part, undo);
        }
        return 0;
    }
    return 1;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_fx_reflect);
#endif

/* Draws a part reflected: its vertices turned by `turn` and kept on one side of the plane (z cleared past it; the
 * side by whether `plane` points straight down), projected by `view`, then its polygons linked. */
#ifdef NATIVE
#define gte_avsz3() gte_cmd(0x158002D)
#define gte_ldsxy3_r(a, b, c) (gte_write(12, (a)), gte_write(13, (b)), gte_write(14, (c)))
#define gte_ldsz3_r(a, b, c) (gte_write(17, (a)), gte_write(18, (b)), gte_write(19, (c)))
#define gte_nclip() gte_cmd(0x1400006)
#else
#define gte_avsz3() __asm__ volatile("nop\nnop\n.word 0x4B58002D")
#define gte_ldsxy3_r(a, b, c) __asm__ volatile("mtc2 %0, $12\nmtc2 %2, $14\nmtc2 %1, $13" : : "r"(a), "r"(b), "r"(c))
#define gte_ldsz3_r(a, b, c) __asm__ volatile("mtc2 %0, $17\nmtc2 %1, $18\nmtc2 %2, $19" : : "r"(a), "r"(b), "r"(c))
#define gte_nclip() __asm__ volatile("nop\nnop\n.word 0x4B400006")
#endif
#define FX_QUADS(T, step, check_d)                                                                                     \
    for (i = 0; i < n; i++, prim += sizeof(T), rec += step) {                                                          \
        T *poly = (T *)prim;                                                                                           \
        FieldVert *a, *b, *c, *d;                                                                                      \
        unsigned int w;                                                                                                \
        int xa, xb, xc, xd;                                                                                            \
                                                                                                                       \
        w = *rec;                                                                                                      \
        a = &verts[w & 0xFF];                                                                                          \
        b = &verts[(w & 0xFF00) >> 8];                                                                                 \
        c = &verts[w >> 16 & 0xFF];                                                                                    \
        d = &verts[w >> 24];                                                                                           \
        xa = a->sxy;                                                                                                   \
        xb = b->sxy;                                                                                                   \
        xc = c->sxy;                                                                                                   \
        xd = d->sxy;                                                                                                   \
        gte_ldsxy3_r(xa, xb, xc);                                                                                      \
        gte_nclip();                                                                                                   \
        *(int *)&poly->x0 = xa;                                                                                        \
        *(int *)&poly->x1 = xb;                                                                                        \
        *(int *)&poly->x2 = xc;                                                                                        \
        *(int *)&poly->x3 = xd;                                                                                        \
        if (gte_mfc2_nop(24) <= 0 || !(a->z || b->z || c->z || (check_d && d->z)))                                     \
            setaddr(poly, 0);                                                                                          \
        else                                                                                                           \
            addPrim(ot + ((a->sz + b->sz + c->sz + d->sz) >> 4), poly);                                                \
    }
#define FX_TRIS(T, step)                                                                                               \
    for (i = 0; i < n; i++, prim += sizeof(T), rec += step) {                                                          \
        T *poly = (T *)prim;                                                                                           \
        FieldVert *a, *b, *c;                                                                                          \
        unsigned int w;                                                                                                \
        int xa, xb, xc, otz;                                                                                           \
                                                                                                                       \
        w = *rec;                                                                                                      \
        a = &verts[w & 0xFF];                                                                                          \
        b = &verts[(w & 0xFF00) >> 8];                                                                                 \
        c = &verts[w >> 16 & 0xFF];                                                                                    \
        xa = a->sxy;                                                                                                   \
        xb = b->sxy;                                                                                                   \
        xc = c->sxy;                                                                                                   \
        gte_ldsxy3_r(xa, xb, xc);                                                                                      \
        gte_nclip();                                                                                                   \
        *(int *)&poly->x0 = xa;                                                                                        \
        *(int *)&poly->x1 = xb;                                                                                        \
        *(int *)&poly->x2 = xc;                                                                                        \
        if (gte_mfc2_nop(24) <= 0 || !(a->z || b->z || c->z)) {                                                        \
            setaddr(poly, 0);                                                                                          \
        } else {                                                                                                       \
            gte_ldsz3_r(a->sz, b->sz, c->sz);                                                                          \
            gte_avsz3();                                                                                               \
            otz = gte_mfc2_nop(7);                                                                                     \
            addPrim(ot + otz, poly);                                                                                   \
        }                                                                                                              \
    }
void field_draw_part_reflected(Part *part, SVECTOR *plane, MATRIX *turn, MATRIX *view)
{
    unsigned int *ot = D_800DF118;
    FieldVert *verts;
    FieldVert *v;
    unsigned int *rec;
    char *prim;
    unsigned int counts, i, n;
    int down;

    gte_SetRotTrans(turn);
    rec = (unsigned int *)part->base + 1;
    n = part->nverts;
    verts = D_800E01FC;
    down = plane->vx == 0 && plane->vy == 0 && plane->vz == -0x1000;
    for (i = 0; i < n; i++) {
        v = &verts[i];
        gte_ldv0_r(rec);
        gte_rt();
        rec += 2;
        gte_stsv_r(&v->x);
        if (down) {
            if (v->z > 0)
                v->z = 0;
        } else {
            if (v->z < 0)
                v->z = 0;
        }
    }
    gte_SetRotTrans(view);
    for (i = 0; i < n; i++) {
        gte_ldv0_r(&verts[i].x);
        gte_rtps();
        gte_stsxy_r(&verts[i].sxy);
        gte_stsz_r(&verts[i].sz);
    }
    prim = part->prims;
    if (D_800DF114)
        prim += part->size;
    counts = *(unsigned int *)&part->n_gt4;
    n = counts & 0xFF;
    FX_QUADS(POLY_GT4, 6, 1)
    n = (counts & 0xFF00) >> 8;
    FX_TRIS(POLY_GT3, 5)
    n = counts >> 16 & 0xFF;
    FX_QUADS(POLY_FT4, 3, 1)
    n = counts >> 24;
    FX_TRIS(POLY_FT3, 3)
    counts = *(unsigned int *)&part->n_f3;
    n = counts & 0xFF;
    FX_TRIS(POLY_F3, 2)
    n = (counts & 0xFF00) >> 8;
    FX_QUADS(POLY_F4, 2, 0)
    n = counts >> 16 & 0xFF;
    FX_TRIS(POLY_G3, 4)
    n = counts >> 24;
    FX_QUADS(POLY_G4, 5, 0)
}
#undef FX_QUADS
#undef FX_TRIS
#undef gte_avsz3
#undef gte_ldsxy3_r
#undef gte_ldsz3_r
#undef gte_nclip

#ifdef NATIVE
#define gte_ldtr(x, y, z) (gte_write_ctrl(5, (x)), gte_write_ctrl(6, (y)), gte_write_ctrl(7, (z)))
#else
#define gte_ldtr(x, y, z) __asm__ volatile("ctc2 %0, $5\nctc2 %1, $6\nctc2 %2, $7" : : "r"(x), "r"(y), "r"(z))
#endif
#define MIRROR_FLAGS ((unsigned int *)0x1F8003EC)
#define MIRROR_M ((MATRIX *)0x1F800000)
int field_fx_mirror(Figure *model, unsigned char *cmd)
{
    FieldFxSlot *s = &D_800DFDFC.slots[cmd[1]];
    MATRIX *m;
    SVECTOR row;
    int *src;
    int *dst;
#ifndef NATIVE
    MATRIX unused_m;
#endif
#ifndef NATIVE
    VECTOR unused_v;
#endif
    Part *parts;
#ifndef NATIVE
    Part *p;
#endif
    unsigned int count;
    unsigned int i;

    switch (cmd[0]) {
    case 0:
        s->mirror.plane.v[0] = cmd[2] | cmd[3] << 8;
        s->mirror.plane.v[1] = cmd[4] | cmd[5] << 8;
        s->mirror.plane.v[2] = cmd[6] | cmd[7] << 8;
        s->mirror.plane.v[3] = cmd[8] | cmd[9] << 8;
        s->mirror.plane.v[4] = cmd[10] | cmd[11] << 8;
        s->mirror.plane.v[5] = cmd[12] | cmd[13] << 8;
        s->mirror.plane.v[6] = cmd[14] | cmd[15] << 8;
        s->mirror.plane.v[7] = cmd[16] | cmd[17] << 8;
        s->bytes[0x10] = cmd[18];
        if ((s->mirror.flags & 0x18) != 0x18)
            return 1;
        s->mirror.plane.v[3] = -s->mirror.plane.v[3];
        s->mirror.plane.v[7] = -s->mirror.plane.v[7];
        break;
    case 1:
        count = model->nparts;
        MIRROR_V[0] = s->mirror.plane.v[0];
        MIRROR_V[1] = s->mirror.plane.v[1];
        MIRROR_V[2] = s->mirror.plane.v[2];
        MIRROR_V[3] = s->mirror.plane.v[3];
        MIRROR_V[4] = s->mirror.plane.v[4];
        MIRROR_V[5] = s->mirror.plane.v[5];
        MIRROR_V[6] = s->mirror.plane.v[6];
        MIRROR_V[7] = s->mirror.plane.v[7];
        *MIRROR_FLAGS = s->bytes[0x10];
        parts = (Part *)((unsigned char *)model->base + model->parts);
        for (i = 0; i < count; i++) {
            m = MIRROR_M;
            if (*MIRROR_FLAGS & 0x10) {
                gte_SetRotMatrix_r(model->work);
                gte_ldclmv_r(&((MATRIX *)model->work)[parts[i].bone]);
                gte_rtir();
                gte_stclmv_r(m);
                gte_ldclmv_r((char *)&((MATRIX *)model->work)[parts[i].bone] + 2);
                gte_rtir();
                gte_stclmv_r((char *)m + 2);
                gte_ldclmv_r((char *)&((MATRIX *)model->work)[parts[i].bone] + 4);
                gte_rtir();
                gte_stclmv_r((char *)m + 4);
                gte_SetTransMatrix_r(model->work);
                gte_ldlv0_r(((MATRIX *)model->work)[parts[i].bone].t);
                gte_rt();
                gte_stlvl_r(m->t);
            } else {
                src = (int *)&((MATRIX *)model->work)[parts[i].bone];
                dst = (int *)m;
                dst[0] = src[0];
                dst[1] = src[1];
                dst[2] = src[2];
                dst[3] = src[3];
                dst[4] = src[4];
                dst[5] = src[5];
                dst[6] = src[6];
                dst[7] = src[7];
            }
            switch (*MIRROR_FLAGS & 0xC) {
            case 0:
                row.vx = m->m[0][0];
                row.vy = m->m[0][1];
                row.vz = m->m[0][2];
                m->t[0] -= MIRROR_V[3];
                gte_ldv0_r(&row);
                gte_ldtr(m->t[0], m->t[0], m->t[0]);
                break;
            case 4:
                if (!(*MIRROR_FLAGS & 0x10)) {
                    m->t[1] -= MIRROR_V[3];
                } else {
                    m->m[1][0] = -m->m[1][0];
                    m->m[1][1] = -m->m[1][1];
                    m->m[1][2] = -m->m[1][2];
                    m->t[1] = -m->t[1] - MIRROR_V[3];
                }
                row.vx = m->m[1][0];
                row.vy = m->m[1][1];
                row.vz = m->m[1][2];
                gte_ldv0_r(&row);
                gte_ldtr(m->t[1], m->t[1], m->t[1]);
                break;
            case 8:
                if (!(*MIRROR_FLAGS & 0x10)) {
                    m->t[2] -= MIRROR_V[3];
                } else {
                    m->m[2][0] = -m->m[2][0];
                    m->m[2][1] = -m->m[2][1];
                    m->m[2][2] = -m->m[2][2];
                    m->t[2] = -m->t[2] - MIRROR_V[3];
                }
                row.vx = m->m[2][0];
                row.vy = m->m[2][1];
                row.vz = m->m[2][2];
                gte_ldv0_r(&row);
                gte_ldtr(m->t[2], m->t[2], m->t[2]);
                break;
            }
            field_mirror_fade_part(&parts[i]);
        }
        return 0;
    }
    return 1;
}
#undef MIRROR_FLAGS
#undef MIRROR_M
#undef gte_ldtr

/* Colours a part's polygons for the mirror: rt with the plane's normal as V0 (field_fx_mirror loaded it and the plane's
 * offset as the translation) gives each vertex's distance to the plane, three vertices at a time. */
#if defined(NATIVE) && defined(NON_MATCHING)
static unsigned int *rows_ahead; /* gte_fetch_rows' rows, for gte_ldrows_ahead */
#endif
#ifdef NATIVE
#define gte_SetFarColor4(r, g, b) (gte_write_ctrl(21, (r) << 4), gte_write_ctrl(22, (g) << 4), gte_write_ctrl(23, (b) << 4))
#define gte_fetch_rows(w) (rows_ahead = (unsigned int *)(w))
#define gte_intpl_ir(ir0, r, g, b)                                                                                     \
    (gte_write(8, (ir0)), gte_write(9, (r)), gte_write(10, (g)), gte_write(11, (b)), gte_cmd(0x980011))
#define gte_ldir_bytes(c) (gte_write(9, (c) & 0xFF), gte_write(10, (c) >> 8 & 0xFF), gte_write(11, (c) >> 16 & 0xFF))
#define gte_ldrow1_r(p) (gte_write_ctrl(0, ((unsigned int *)(p))[0]), gte_write_ctrl(1, ((unsigned int *)(p))[1]))
#define gte_ldrow3_r(w) (gte_write_ctrl(3, ((unsigned int *)(w))[4]), gte_write_ctrl(4, ((unsigned int *)(w))[5]))
#define gte_ldrows_ahead()                                                                                             \
    (gte_write_ctrl(0, rows_ahead[0]), gte_write_ctrl(1, (rows_ahead[1] & 0xFFFF) | rows_ahead[2] << 16),              \
     gte_write_ctrl(2, rows_ahead[2] >> 16 | (rows_ahead[3] & 0xFFFF) << 16))
#define gte_stir(r, g, b) ((r) = gte_read(9), (g) = gte_read(10), (b) = gte_read(11))
#else
#define gte_SetFarColor4(r, g, b)                                                                                      \
    __asm__ volatile("sll $12, %0, 4\nsll $13, %1, 4\nsll $14, %2, 4\nctc2 $12, $21\nctc2 $13, $22\nctc2 $14, $23"     \
                     :                                                                                                 \
                     : "r"(r), "r"(g), "r"(b)                                                                          \
                     : "$12", "$13", "$14")
#define gte_fetch_rows(w)                                                                                              \
    __asm__ volatile("lw $12, %0\nlw $13, %1\nlw $14, %2\nlw $15, %3"                                                  \
                     :                                                                                                 \
                     : "m"((w)[0]), "m"((w)[1]), "m"((w)[2]), "m"((w)[3])                                              \
                     : "$12", "$13", "$14", "$15")
#define gte_intpl_ir(ir0, r, g, b)                                                                                     \
    __asm__ volatile("mtc2 %0, $8\nmtc2 %1, $9\nmtc2 %2, $10\nmtc2 %3, $11\nnop\nnop\n.word 0x4A980011"                \
                     :                                                                                                 \
                     : "r"(ir0), "r"(r), "r"(g), "r"(b))
#define gte_ldir_bytes(c)                                                                                              \
    __asm__ volatile("andi $12, %0, 0xFF\nmtc2 $12, $9\nsrl $12, %0, 8\nandi $12, $12, 0xFF\nmtc2 $12, $10\n"          \
                     "srl $12, %0, 16\nandi $12, $12, 0xFF\nmtc2 $12, $11"                                             \
                     :                                                                                                 \
                     : "r"(c)                                                                                          \
                     : "$12")
#define gte_ldrow1_r(p) __asm__ volatile("lw $12, 0(%0)\nlw $13, 4(%0)\nctc2 $12, $0\nctc2 $13, $1" : : "r"(p) : "$12", "$13")
#define gte_ldrow3_r(w)                                                                                                \
    __asm__ volatile("lw $12, %0\nlw $13, %1\nctc2 $12, $3\nctc2 $13, $4\nlw $14, %2"                                 \
                     :                                                                                                 \
                     : "m"((w)[4]), "m"((w)[5]), "m"((w)[2])                                                           \
                     : "$12", "$13", "$14")
#define gte_ldrows_ahead()                                                                                             \
    __asm__ volatile("ctc2 $12, $0\nandi $13, $13, 0xFFFF\nsll $12, $14, 16\nor $13, $13, $12\nctc2 $13, $1\n"        \
                     "srl $13, $14, 16\nandi $12, $15, 0xFFFF\nsll $12, $12, 16\nor $14, $13, $12\nctc2 $14, $2"          \
                     :                                                                                                 \
                     :                                                                                                 \
                     : "$12", "$13", "$14", "$15")
#define gte_stir(r, g, b) __asm__ volatile("mfc2 %0, $9\nmfc2 %1, $10\nmfc2 %2, $11" : "=r"(r), "=r"(g), "=r"(b))
#endif
#define FADE_CORNERS(T, step, corners, stride, ir0, ldmac)                                                             \
    for (i = 0; i < n; i++, prim += sizeof(T), rec += step) {                                                          \
        if (*(unsigned int *)prim << 8) {                                                                                           \
            unsigned int w = rec[0];                                                                                   \
            unsigned char code = prim[7];                                                                              \
                                                                                                                       \
            for (k = 0; k < corners; k++) {                                                                            \
                FieldPlaneVert *v = &pv[w >> k * 8 & 0xFF];                                                            \
                unsigned int c = rec[1 + k];                                                                           \
                                                                                                                       \
                if ((short)v->past) {                                                                                  \
                    gte_intpl_ir(v->depth, r, g, b);                                                                   \
                    ldmac;                                                                                             \
                    gte_gpl0();                                                                                        \
                    gte_strgb2_r(prim + 4 + k * stride);                                                               \
                } else {                                                                                               \
                    *(unsigned int *)(prim + 4 + k * stride) = c;                                                      \
                }                                                                                                      \
            }                                                                                                          \
            prim[7] = code;                                                                                            \
        }                                                                                                              \
    }
#define FADE_FLAT(T, step, sum)                                                                                        \
    for (i = 0; i < n; i++, prim += sizeof(T), rec += step) {                                                          \
        if (*(unsigned int *)prim << 8) {                                                                                           \
            unsigned int w = rec[0];                                                                                   \
            unsigned char code = prim[7];                                                                              \
            int x = sum;                                                                                               \
                                                                                                                       \
            if (x) {                                                                                                   \
                int fx, fy, fz;                                                                                        \
                gte_intpl_ir(((x - level) << 12) / range, r, g, b);                                                    \
                gte_stir(fx, fy, fz);                                                                                  \
                gte_mtc2(8, 0x10);                                                                                     \
                gte_mtc2(25, (int)(short)fx);                                                                               \
                gte_mtc2(26, (int)(short)fy);                                                                               \
                gte_mtc2(27, (int)(short)fz);                                                                               \
                gte_ldir_bytes(rec[1]);                                                                                \
                gte_gpl0();                                                                                            \
                gte_strgb2_r(prim + 4);                                                                                \
            } else {                                                                                                   \
                *(unsigned int *)(prim + 4) = rec[1];                                                                  \
            }                                                                                                          \
            prim[7] = code;                                                                                            \
        }                                                                                                              \
    }
#define LDMAC_FADED                                                                                                    \
    {                                                                                                                  \
        int x, y, z;                                                                                                   \
        gte_stir(x, y, z);                                                                                             \
        gte_mtc2(8, 0x10);                                                                                             \
        gte_mtc2(25, (int)(short)x);                                                                                        \
        gte_mtc2(26, (int)(short)y);                                                                                        \
        gte_mtc2(27, (int)(short)z);                                                                                        \
        gte_ldir_bytes(c);                                                                                             \
    }
#define LDMAC_OWN                                                                                                      \
    {                                                                                                                  \
        gte_mtc2(8, 1);                                                                                                \
        gte_mtc2(25, (c & 0xFF) << 4);                                                                                 \
        gte_mtc2(26, (c >> 8 & 0xFF) << 4);                                                                            \
        gte_mtc2(27, (c >> 16 & 0xFF) << 4);                                                                           \
    }
#define PAST(sh) pv[w >> (sh) & 0xFF].past
#define PAST16(sh) (unsigned short)pv[w >> (sh) & 0xFF].past
#ifdef NON_MATCHING
/* Registers throughout and some scheduling; the game carries $12-$15 from one asm block to the next in the vertex
 * loop. */
void field_mirror_fade_part(Part *part)
{
    FieldPlaneVert *pv = (FieldPlaneVert *)0x1F800000;
    SVECTOR *verts;
    unsigned int *rec;
    unsigned char *prim;
    unsigned int counts, i, j, k, n;
    short level, range;
    int r, g, b;
    int d;

    n = part->nverts;
    level = MIRROR_V[3];
    range = MIRROR_V[7] - level;
    gte_fetch_rows((int *)part->base + 1);
    verts = (SVECTOR *)(part->base + 1);
    for (i = 0; i < n / 3; i++) {
        j = i * 3;
        gte_ldrows_ahead();
        gte_ldrow3_r((int *)&verts[j]);
        gte_rt();
        gte_fetch_rows((int *)&verts[j + 3]);
        d = gte_mfc2_nop(25);
        pv[j].past = (unsigned int)d >> 31;
        pv[j].depth = (d << 12) / range;
        j++;
        d = gte_mfc2_nop(26);
        pv[j].past = (unsigned int)d >> 31;
        pv[j].depth = (d << 12) / range;
        j++;
        d = gte_mfc2_nop(27);
        pv[j].past = (unsigned int)d >> 31;
        pv[j].depth = (d << 12) / range;
    }
    for (i *= 3; i < n; i++) {
        gte_ldrow1_r(&verts[i]);
        gte_rt();
        d = gte_mfc2_nop(25);
        pv[i].past = (unsigned int)d >> 31;
        pv[i].depth = (d << 12) / range;
    }

    prim = (unsigned char *)part->prims;
    rec = (unsigned int *)((char *)part->base + part->polys);
    if (D_800DF114)
        prim += part->size;
    gte_mtc2(8, 0x10);
    r = MIRROR_V[0] << 4;
    g = MIRROR_V[1] << 4;
    b = MIRROR_V[2] << 4;
    gte_SetFarColor4((int)MIRROR_V[4], (int)MIRROR_V[5], (int)MIRROR_V[6]);

    counts = *(unsigned int *)&part->n_gt4;
    n = counts & 0xFF;
    FADE_CORNERS(POLY_GT4, 6, 4, 12, 0x10, LDMAC_FADED)
    n = (counts & 0xFF00) >> 8;
    FADE_CORNERS(POLY_GT3, 5, 3, 12, 0x10, LDMAC_FADED)
    n = counts >> 16 & 0xFF;
    FADE_FLAT(POLY_FT4, 3, PAST(0) + PAST(8) + PAST(16) + PAST(24) - 2)
    n = counts >> 24;
    FADE_FLAT(POLY_FT3, 3, (short)(PAST16(0) + PAST16(8) + PAST16(16) - 2))
    counts = *(unsigned int *)&part->n_f3;
    n = counts & 0xFF;
    FADE_FLAT(POLY_F3, 2, (short)(PAST16(0) + PAST16(8) + PAST16(16) - 2))
    n = (counts & 0xFF00) >> 8;
    FADE_FLAT(POLY_F4, 2, (short)(PAST16(0) + PAST16(8) + PAST16(16) + PAST16(24) - 2))
    n = counts >> 16 & 0xFF;
    FADE_CORNERS(POLY_G3, 4, 3, 8, 1, LDMAC_OWN)
    n = counts >> 24;
    FADE_CORNERS(POLY_G4, 5, 4, 8, 1, LDMAC_OWN)
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_mirror_fade_part);
#endif
#undef FADE_CORNERS
#undef FADE_FLAT
#undef LDMAC_FADED
#undef LDMAC_OWN
#undef PAST
#undef PAST16
#undef gte_SetFarColor4
#undef gte_fetch_rows
#undef gte_intpl_ir
#undef gte_ldir_bytes
#undef gte_ldrow1_r
#undef gte_ldrow3_r
#undef gte_ldrows_ahead
#undef gte_stir

#ifdef NON_MATCHING
/* Registers for the scratchpad pointers and the scale; the 0xFF0000 mask the game keeps in a1 for both t[1] and t[2];
 * the byte-load order of those words. */
int field_model_glow(Figure *fig, unsigned char *cmd)
{
    FieldFxSlot *glow = &D_800DFDFC.slots[cmd[1]];
    Part *parts;
    MATRIX *bones;
    unsigned char *light;
    SVECTOR *pos, *out;
    MATRIX *m;
    int i, scale;
#ifndef NATIVE
    int unused[16]; /* never used, but it gives the game's frame */
#endif

    switch (cmd[0]) {
    case 0:
        {
        Part *model;
        int k;

        model = (Part *)(fig->parts + fig->base);
        for (k = 0; k < fig->nparts; k++)
            model[k].visible = 0;
        glow->glow.wait = 100;
        glow->glow.radius = 0x800;
        glow->glow.phase = 0;
        glow->glow.timer = 0;
        glow->glow.state = 0;
        glow->move3.end[1] = 0;
        glow->move3.end[2] = 0;
        glow->move3.step[0] = 0;
        glow->glow.step = 16;
        glow->glow.shift_x = 4;
        glow->glow.shift_y = 4;
        glow->glow.shift_z = 5;
        glow->glow.phase_shift = 0;
        glow->glow.lift = 0;
        /* fitted to the models it is used on, told apart by their model' vertex and polygon counts */
        if (fig->nparts == 1) {
            if (model->nverts == 0x36 && model->n_g4 == 0x30) {
                glow->glow.step = 32;
                glow->glow.radius = 0x400;
                glow->glow.wait = 16;
                glow->glow.shift_z = 9;
            } else if (model->nverts == 0x1E && model->n_g4 > 26) {
                glow->glow.radius = 0x200;
                glow->glow.shift_x = 7;
                glow->glow.shift_y = 7;
                glow->glow.shift_z = 6;
                glow->glow.lift = 16;
            } else if ((model->nverts == 0x22 && (model->n_g3 == 0x3E || model->n_g3 == 0x3F || model->n_g3 == 0x3B))
                       || (model->nverts == 0x21 && model->n_g3 == 0x36)) {
                glow->glow.radius = 0xE0;
                glow->glow.shift_x = 6;
                glow->glow.shift_y = 6;
                glow->glow.shift_z = 7;
            } else if (model->nverts == 0x48 && model->n_g3 == 0x8C)
                glow->glow.step = 32;
            else if (model->nverts == 0x28 && model->n_g3 == 0x24) {
                glow->glow.step = 12;
                glow->glow.radius = 0x400;
                glow->glow.shift_x = 7;
                glow->glow.shift_y = 7;
                glow->glow.shift_z = 7;
            }
        } else if (fig->nparts == 4) {
            if (model[0].nverts == 0x18 && model[1].nverts == 0x20) {
                glow->glow.step = 24;
                glow->glow.radius = 0x400;
                glow->glow.shift_z = 6;
                glow->glow.shift_x = 5;
                glow->glow.shift_y = 5;
                glow->glow.lift = 40;
            } else if (model[0].nverts == 0x10 && model[1].nverts == 0x22) {
                glow->glow.radius = 0x400;
                glow->glow.shift_x = 6;
                glow->glow.shift_y = 6;
                glow->glow.shift_z = 5;
                glow->glow.step = 16;
                glow->glow.lift = 16;
            } else if (model[0].nverts == 0x24 && model[1].nverts == 0x24) {
                glow->glow.step = 8;
                glow->glow.radius = 0x800;
                glow->glow.shift_x = 6;
                glow->glow.shift_y = 6;
                glow->glow.shift_z = 5;
                glow->glow.lift = 64;
            }
        } else if (fig->nparts == 2 || fig->nparts == 3) {
            glow->glow.step = 24;
            glow->glow.radius = 0x400;
            glow->glow.shift_x = 5;
            glow->glow.shift_y = 5;
            glow->glow.shift_z = 5;
            glow->glow.lift = 16;
        }
        }
        return 1;
    case 1:
        if (!fig->on)
            return 0;
        light = D_800DFDFC.args;
        parts = (Part *)(fig->parts + fig->base);
        bones = (MATRIX *)fig->work;
        for (i = 0; i < fig->nparts; i++) {
            gte_SetRotMatrix_r(&bones[parts[i].bone]);
            gte_SetTransMatrix_r(&bones[parts[i].bone]);
            field_project_part(&parts[i]);
        }
        pos = (SVECTOR *)0x1F800200;
        out = (SVECTOR *)0x1F800208;
        m = (MATRIX *)0x1F800210;
        scale = fig->scale > 512 ? fig->scale / 512 : 1;
        pos->vx = (D_800DF120[(unsigned char)glow->glow.phase].cos >> glow->glow.shift_x) * scale;
        pos->vy = (-D_800DF120[(unsigned char)glow->glow.phase].sin >> glow->glow.shift_y) * scale;
        pos->vz = ((D_800DF120[(unsigned char)(glow->glow.phase >> glow->glow.phase_shift)].sin >> glow->glow.shift_z) + glow->glow.lift)
                * scale;
        pos->vx += fig->x;
        pos->vy += fig->y;
        pos->vz += fig->z;
        m->m[0][0] = cmd[2] | cmd[3] << 8;
        m->m[0][1] = cmd[4] | cmd[5] << 8;
        m->m[0][2] = cmd[6] | cmd[7] << 8;
        m->m[1][0] = cmd[8] | cmd[9] << 8;
        m->m[1][1] = cmd[10] | cmd[11] << 8;
        m->m[1][2] = cmd[12] | cmd[13] << 8;
        m->m[2][0] = cmd[14] | cmd[15] << 8;
        m->m[2][1] = cmd[16] | cmd[17] << 8;
        m->m[2][2] = cmd[18] | cmd[19] << 8;
        m->t[0] = cmd[23] << 24 | cmd[22] << 16 | cmd[21] << 8 | cmd[20];
        m->t[1] = cmd[27] << 24 | (cmd[26] << 16 & 0xFF0000) | cmd[25] << 8 | cmd[24];
        m->t[2] = cmd[31] << 24 | (cmd[30] << 16 & 0xFF0000) | cmd[29] << 8 | cmd[28];
        gte_SetRotMatrix_r(m);
        gte_SetTransMatrix_r(m);
        gte_ldv0_r(pos);
        gte_rt();
        gte_stsv_r(out);
        light[0] = out->vx;
        light[1] = (unsigned short)out->vx >> 8;
        light[2] = out->vy;
        light[3] = (unsigned short)out->vy >> 8;
        light[4] = out->vz;
        light[5] = (unsigned short)out->vz >> 8;
        i = glow->glow.radius * scale;
        light[6] = i;
        light[7] = i >> 8;
        light[8] = glow->move3.end[1];
        light[9] = (unsigned short)glow->move3.end[1] >> 8;
        light[10] = glow->move3.end[2];
        light[11] = (unsigned short)glow->move3.end[2] >> 8;
        light[12] = glow->move3.step[0];
        light[13] = (unsigned short)glow->move3.step[0] >> 8;
        light[14] = 0xC0;
        light[15] = 0;
        light[16] = 0xC0;
        light[17] = 0;
        light[18] = 0xC0;
        light[19] = 0;
        for (i = 0; i < fig->nparts; i++)
            parts[i].visible = 1;
        /* the parts the light leaves alone */
        if (fig->nparts == 4) {
            if (parts[0].nverts == 0x18 && parts[1].nverts == 0x20) {
                parts[3].visible = 0;
                parts[0].visible = 0;
            } else if (parts[0].nverts == 0x10 && parts[1].nverts == 0x22) {
                parts[2].visible = 0;
                parts[0].visible = 0;
            } else if (parts[0].nverts == 0x24 && parts[1].nverts == 0x24) {
                parts[1].visible = 0;
                parts[0].visible = 0;
            }
        }
        field_fx_point_light(fig, light);
        for (i = 0; i < fig->nparts; i++)
            parts[i].visible = 0;
        switch (glow->glow.state) {
        case 0:
            if (++glow->glow.timer >= glow->glow.wait) {
                glow->move3.end[1] = 0x400;
                glow->move3.end[2] = 0x400;
                glow->move3.step[0] = 0x400;
                glow->glow.phase = 0;
                glow->glow.state = 1;
            }
            break;
        case 1:
            if ((glow->glow.phase += glow->glow.step) >= 0x120) {
                glow->glow.timer = 0;
                glow->move3.end[1] = 0;
                glow->move3.end[2] = 0;
                glow->move3.step[0] = 0;
                glow->glow.state = 2;
            }
            break;
        case 2:
            if (++glow->glow.timer >= 10) {
                glow->move3.end[1] = 0x400;
                glow->move3.end[2] = 0x400;
                glow->move3.step[0] = 0x400;
                glow->glow.phase = 0;
                glow->glow.state = 3;
            }
            break;
        case 3:
            if ((glow->glow.phase += glow->glow.step) >= 0x120) {
                glow->glow.timer = 0;
                glow->move3.end[1] = 0;
                glow->move3.end[2] = 0;
                glow->move3.step[0] = 0;
                glow->glow.state = 0;
            }
            break;
        }
        break;
    }
    return 0;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_model_glow);
#endif

void field_scripts_start(FieldState *state, FieldModel *models, ScriptHeader *scripts)
{
    int flags = ((short *)&state->keys[0])[1]; /* the second pad's held buttons */

    D_8009C6E0 = state;
    D_8009C544 = models;
    D_8009C6DC = (unsigned char *)scripts;
    D_80095DCC = 0;
    D_8007EBE0 = 1;
    D_8009FE8C = 0;
    if (flags & 0x100) {
        D_80095DCC = 1;
        D_80099FFC = 4;
    }
    if (scripts->version[0] < 2)
        SystemError('K', 10);
    if (scripts->version[0] >= 3 || scripts->version[1] >= 6)
        SystemError('K', 12);
    if (scripts->version[1] < 5)
        SystemError('K', 11);
    field_dialogue_init();
    field_reset_entities();
    field_run_init_scripts();
    if (!D_800716D4) {
        field_clear_sound_request();
        snd_request.id = 0xF2;
        snd_submit_request();
    }
}

void field_scripts_frame(void *ot)
{
    if (D_8007EBE0) {
        field_windows_clear();
        field_init_debug_cursor();
        field_debug_menus_init();
        field_debug_menus_setup();
        D_80095DCC = 0;
        D_8009FE8C = 0;
        D_8007EBE0 = 0;
        if (((ScriptHeader *)D_8009C6DC)->version[1] < 5)
            SystemError('K', 11);
        if (((ScriptHeader *)D_8009C6DC)->version[0] < 2)
            SystemError('K', 10);
        if (((ScriptHeader *)D_8009C6DC)->version[0] >= 3 || ((ScriptHeader *)D_8009C6DC)->version[1] >= 6)
            SystemError('K', 12);
    }
    if (D_80099FFC != 4 && (D_80099FFC != 5 || D_80070788))
        field_run_scripts();
    if (D_80071E2C)
        func_8001F1BC((struct Window *)D_80083274, 4, ot, D_8009C6E0->buffer ^ 1);
    field_debug_cursor_toggle(ot);
}

#ifdef NON_MATCHING
/* Only `li a3, 8` and `li v1, 0xFF` swap before the last fill loop (D_8009AD30). */
void field_reset_entities(void)
{
    int i, j;
    unsigned char *vars;

    D_8009C6E0->request = 0;
    D_8009C6E0->map = 0;
    D_8009C6E0->result = 0;
    D_8009C6E0->models = ((ScriptHeader *)D_8009C6DC)->models;
    D_8009C6E0->player = 0;
    D_8009C6E0->player_anim[0] = 0;
    D_8009C6E0->player_anim[1] = 1;
    D_8009C6E0->player_anim[2] = 2;
    D_8009C6E0->player_locked = 0;
    D_80081DC4 = 0;
    D_8009C6E0->frozen = 0;
    D_8009C6E0->menu_off = 0;
    D_8009C6E0->x35 = 0;
    D_8009C6E0->battle_off = 0;
    D_8009C6E0->exits_off = 0;
    D_8009C6E0->scroll_off = 0;
    D_8009C6E0->music = 0;
    D_8009C6E0->battle_music = 0;
    D_8009C6E0->x40 = 0;
    D_8009C6E0->battle_mode = 0;
    D_8009C6E0->battle_mode_hi = 0;
    D_8009C6E0->battle_table = 0;
    D_8009C6E0->view_frames = 0;
    D_8009C6E0->view_frame = 0;
    D_8009C6E0->view_ease = 0;
    D_8009C6E0->view_from = 0;
    D_8009C6E0->view_to = 0;
    D_8009C6E0->shake_x.mode = 0;
    D_8009C6E0->shake_y.mode = 0;
    D_8009C6E0->shake_x.phase = 0;
    D_8009C6E0->shake_y.phase = 0;
    D_8009C6E0->shake_x.amplitude = 0;
    D_8009C6E0->shake_y.amplitude = 0;
    D_8009C6E0->shake_x.frames = 0;
    D_8009C6E0->shake_y.frames = 0;
    D_8009C6E0->shake_x.step = 0;
    D_8009C6E0->shake_y.step = 0;
    D_8009C6E0->bg_movie = 0;
    D_8009C6E0->scroll_mode = 0;
    D_8009C6E0->scale = ((ScriptHeader *)D_8009C6DC)->x08;
    vars = D_80075E24;
    for (i = 255; i >= 0; i--)
        vars[i] = 0;
    for (i = 0; i < 8; i++) {
        for (j = 0; j < ((ScriptHeader *)D_8009C6DC)->entities; j++) {
            D_80071748[j][i] = 0;
            D_800833F8[j][i] = 0;
            D_80071A88[j][i] = 0xFF;
            D_801142D4[j][i] = 0;
        }
    }
    for (i = 0; i < ((ScriptHeader *)D_8009C6DC)->entities; i++) {
        D_8009A1C4[i] = 7;
        D_8007EB98[i] = 0xFF;
        D_800716DC[i] = 0;
        D_80081D90[i] = 0;
        D_8007078C[i] = 0xFF;
        D_80114498[i] = 0;
    }
    for (i = 0; i < ((ScriptHeader *)D_8009C6DC)->models; i++) {
        D_8009C544[i].character = 0;
        D_8009C544[i].x = 0;
        D_8009C544[i].y = 0;
        D_8009C544[i].z = 0;
        D_8009C544[i].triangle = 0;
        D_8009C544[i].to_triangle = 0;
        D_8009C544[i].dir = 0;
        D_8009C544[i].facing = 0;
        D_8009C544[i].turn_ease = 0;
        D_8009C544[i].turn_frames = 0;
        D_8009C544[i].turn_frame = 0;
        D_8009C544[i].turn_from = 0;
        D_8009C544[i].turn_to = 0;
        D_8009C544[i].ofs[0].cur = 0;
        D_8009C544[i].ofs[1].cur = 0;
        D_8009C544[i].ofs[2].cur = 0;
        D_8009C544[i].ofs[0].from = 0;
        D_8009C544[i].ofs[1].from = 0;
        D_8009C544[i].ofs[2].from = 0;
        D_8009C544[i].ofs[0].to = 0;
        D_8009C544[i].ofs[1].to = 0;
        D_8009C544[i].ofs[2].to = 0;
        D_8009C544[i].ofs_frames = 0;
        D_8009C544[i].ofs_frame = 0;
        D_8009C544[i].ofs_ease = 0;
        D_8009C544[i].anim = 0;
        D_8009C544[i].anim_speed = 16;
        D_8009C544[i].to_x = 0;
        D_8009C544[i].to_y = 0;
        D_8009C544[i].to_z = 0;
        D_8009C544[i].frame = 0;
        D_8009C544[i].last_frame = 0;
        D_8009C544[i].visible = 0;
        D_8009C544[i].speed = D_8009C6E0->scale * 2;
        D_8009C544[i].move_mode = 0;
        D_8009C544[i].reach = 0;
        D_8009C544[i].move_state = 0;
        D_8009C544[i].talked = 0;
        D_8009C544[i].touched = 0;
        D_8009C544[i].solid_off = 0;
        D_8009C544[i].talk_off = 0;
        D_8009C544[i].keep_facing = 0;
        D_8009C544[i].radius = D_8009C6E0->scale * 30 / 512;
        D_8009C544[i].talk_radius = D_8009C6E0->scale * 80 / 512;
        D_8008325C[i] = 0;
        D_800756E8[i] = 0;
        D_8009D828[i] = 16;
        D_80082248[i] = 16;
        D_8009C544[i].kawai_state = 0;
        D_8009C544[i].kawai_step = 0;
        D_8009C544[i].kawai_op = 0;
        D_8009C544[i].blink_off = 0;
        D_8009C544[i].blink = 0;
    }
    for (i = 0; i < 64; i++)
        D_8009C6E0->bg_groups[i] = 0;
    for (i = 0; i < 64; i++)
        D_8009C6E0->locked_tris[i] = 0;
    for (i = 0; i < 64; i++)
        for (j = 15; j >= 0; j--)
            D_80095DE0[i][j] = 0;
    for (i = 0; i < 32; i++) {
        D_8007E7AC[i].talk = 0;
        D_8007E7AC[i].near = 0;
        D_8007E7AC[i].crossed = 0;
        D_8007E7AC[i].inside = 0;
        D_8007E7AC[i].entered = 0;
        D_8007E7AC[i].left = 0;
        D_8007E7AC[i].on = 0;
        D_8007E7AC[i].entity = 0;
        D_8007E7AC[i].solid = 0;
        D_8007E7AC[i].line.x0 = 0;
        D_8007E7AC[i].line.y0 = 0;
        D_8007E7AC[i].line.z0 = 0;
        D_8007E7AC[i].line.x1 = 0;
        D_8007E7AC[i].line.y1 = 0;
        D_8007E7AC[i].line.z1 = 0;
    }
    D_80095D84 = 0;
    vars = D_8009AD30;
    for (i = 8; i >= 0; i--)
        vars[i] = 0xFF;
    D_800E48F0 = 0xFF;
    D_80071C1C = 0;
    D_8009CBDC.banks[0x1F] |= 3;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_reset_entities);
#endif

void field_run_init_scripts(void)
{
    short ofs;

    D_8009C6C4 = 0;
    for (D_800722C4 = 0; D_800722C4 < ((ScriptHeader *)D_8009C6DC)->entities; D_800722C4++) {
        if (D_80071E24 & 3) {
            field_strcpy(D_800E4254, D_800E0628);
            field_strcat(D_800E4254, (char *)D_8009C6DC + 0x20 + D_800722C4 * 8);
            if (D_80071E24 & 1)
                field_debug_menu_set_line(4, 0, D_800E4254);
            if (D_80071E24 & 2)
                field_debug_log(D_800E4254);
        }
        ofs = ((ScriptHeader *)D_8009C6DC)->musics * 4;
        D_800831FC[D_800722C4] = ((((ScriptHeader *)D_8009C6DC)->entities * 8 + D_800722C4 * 64) + ofs + (D_8009C6DC + 0x20))[0];
        D_800831FC[D_800722C4] |= (((((ScriptHeader *)D_8009C6DC)->entities * 8 + D_800722C4 * 64) + (D_8009C6DC + 0x20)) + ofs)[1] << 8;
        while ((D_8009A058 = ((unsigned char *)D_8009C6DC)[D_800831FC[D_800722C4]]) != 0)
            field_ops[D_8009A058]();
        D_800831FC[D_800722C4]++;
    }
    D_800722C4 = 0;
}

void field_mark_party_models(void)
{
    short i, j;
    int entity, model;

    for (i = 0; i < 3; i++) {
        if (D_8009CBDC.banks[0x109 + i] == 0xFF)
            continue;
        entity = D_8009AD30[D_8009CBDC.banks[0x109 + i]];
        if (entity == 0xFF)
            continue;
        model = D_8007EB98[entity];
        if (model != 0xFF && model < D_8007E770->count)
            D_8008357C[model].load = 1;
    }
    for (i = 0; i < D_8007E770->count; i++) {
        if (D_8008357C[i].load)
            continue;
        for (j = 0; j < ((ScriptHeader *)D_8009C6DC)->entities; j++) {
            model = D_8007EB98[j];
            if (model != i)
                continue;
            D_8007EB98[j] = 0xFF;
            D_8009C544[model].visible = 0;
            D_8009C544[model].solid_off = 1;
            D_8009C544[model].talk_off = 1;
        }
    }
}

#define STEP_SHOWN(on)                                                                                                 \
    (D_80099FFC == 5 && ((on) & 1) && (!(D_80071E24 & 4) || D_80114498[D_800722C4]))
#ifdef NON_MATCHING
/* The clock block: the hours' store comes before the second volatile read (the game's after its multu), `subu a0`
 * against `subu v1`, one delay slot. */
void field_run_scripts(void)
{
    static const char blank[8] = "";
    unsigned short hours, rest;
    volatile unsigned int *clock;
    int talked, i, n, tries;

    talked = 0;
    clock = &D_8009CBDC.clock.play;
    hours = clock[0] / 3600;
    if (hours > 255)
        hours = 255;
    D_8009CBDC.banks[0x10] = hours;
    rest = clock[0] % 3600;
    D_8009CBDC.banks[0x11] = rest / 60;
    rest = rest % 60;
    if (D_8009CBDC.banks[0x12] != rest) {
        D_8009CBDC.banks[0x12] = rest;
        D_8009CBDC.banks[0x13] = 0;
    } else
        D_8009CBDC.banks[0x13]++;
    clock = &D_8009CBDC.clock.countdown;
    hours = clock[0] / 3600;
    if (hours > 255)
        hours = 255;
    D_8009CBDC.banks[0x14] = hours;
    rest = clock[0] % 3600;
    D_8009CBDC.banks[0x15] = rest / 60;
    rest = rest % 60;
    if (D_8009CBDC.banks[0x16] != rest) {
        D_8009CBDC.banks[0x16] = rest;
        D_8009CBDC.banks[0x17] = 30;
    } else if (D_8009CBDC.banks[0x17])
        D_8009CBDC.banks[0x17]--;

    n = ((ScriptHeader *)D_8009C6DC)->models;
    for (i = 0; i < n; i++) {
        if (D_8009C544[i].talked) {
            if (!D_8009C6E0->player_locked && !talked) {
                field_request_event(D_8009C544[i].entity, 1, 1);
                talked = 1;
            }
            D_8009C544[i].talked = 0;
        }
        if (D_8009C544[i].touched) {
            field_request_event(D_8009C544[i].entity, 1, 2);
            D_8009C544[i].touched = 0;
        }
    }
    for (i = 0; i < D_80095D84; i++) {
        if (D_8007E7AC[i].talk) {
            if (!D_8009C6E0->player_locked)
                field_request_event(D_8007E7AC[i].entity, 1, 1);
            D_8007E7AC[i].talk = 0;
        }
        if (D_8007E7AC[i].near) {
            field_request_event(D_8007E7AC[i].entity, 1, 2);
            D_8007E7AC[i].near = 0;
        }
        if (D_8007E7AC[i].crossed) {
            field_request_event(D_8007E7AC[i].entity, 1, 3);
            D_8007E7AC[i].crossed = 0;
        }
        if (D_8007E7AC[i].entered) {
            field_request_event(D_8007E7AC[i].entity, 1, 5);
            D_8007E7AC[i].entered = 0;
        }
        if (D_8007E7AC[i].left) {
            field_request_event(D_8007E7AC[i].entity, 1, 6);
            D_8007E7AC[i].left = 0;
        }
        if (D_8007E7AC[i].inside)
            field_request_event(D_8007E7AC[i].entity, 1, 4);
    }

    n = ((ScriptHeader *)D_8009C6DC)->entities;
    do {
        if (D_800722C4 >= ((ScriptHeader *)D_8009C6DC)->entities)
            D_800722C4 = 0;
        if (D_80071E24 & 3)
            field_debug_screen(4, D_800722C4);
        if (!D_80081D90[D_800722C4] || D_800E48F0 == D_800722C4) {
            for (tries = 8; tries; tries--) {
                if (STEP_SHOWN(D_8009D820))
                    for (i = 1; i < 9; i++)
                        field_debug_menu_set_line(3, i, blank);
                D_8009A058 = ((unsigned char *)D_8009C6DC)[D_800831FC[D_800722C4]];
                if (field_ops[D_8009A058]()) {
                    if (STEP_SHOWN(D_8009D820)) {
                        D_800722C4++;
                        goto done;
                    }
                    break;
                }
                if (STEP_SHOWN(D_8009D820)) {
                    if (++D_8009A064 >= 8) {
                        D_8009A064 = 0;
                        D_800722C4++;
                    }
                    goto done;
                }
            }
        }
        D_800722C4++;
        n--;
        if (STEP_SHOWN(D_80071E24))
            break;
    } while (n);
done:
    if (D_80099FFC == 5)
        D_80070788 = 0;
    field_step_animations();
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_run_scripts);
#endif
#undef STEP_SHOWN

#define ENT_MODEL D_8009C544[D_8007EB98[i]]
#define NFRAMES(m)                                                                                                     \
    ((Anim *)(D_8004A62C->figures[D_8008357C[m].slot].anims + D_8004A62C->figures[D_8008357C[m].slot].base))           \
        [D_80074EA4[m].anim].nframes
#ifdef NON_MATCHING
/* The loop registers (t2/t0/t1 against t1/a3/t0) and the schedule of the frame count. */
void field_step_animations(void)
{
    int i;

#define ENT_MODEL D_8009C544[D_8007EB98[i]]
    for (i = 0; i < ((ScriptHeader *)D_8009C6DC)->entities; i++) {
        if (D_8007EB98[i] == 0xFF)
            continue;
        if (D_8009C6E0->player == D_8007EB98[i] && !D_8009C6E0->player_locked)
            continue;
        switch (D_800756E8[D_8007EB98[i]]) {
        case 0:
            if (ENT_MODEL.anim != D_8008325C[D_8007EB98[i]]) {
                ENT_MODEL.anim = D_8008325C[D_8007EB98[i]];
                ENT_MODEL.anim_speed = D_80082248[D_8007EB98[i]];
                ENT_MODEL.frame = 0;
                ENT_MODEL.last_frame = NFRAMES(D_8007EB98[i]) - 1;
            } else {
                ENT_MODEL.last_frame = NFRAMES(D_8007EB98[i]) - 1;
                if (ENT_MODEL.frame >> 4 >= ENT_MODEL.last_frame)
                    ENT_MODEL.frame = 0;
            }
            break;
        case 1:
            if (ENT_MODEL.frame >> 4 >= ENT_MODEL.last_frame)
                ENT_MODEL.frame = 0;
            break;
        case 2:
            if (ENT_MODEL.frame >> 4 < ENT_MODEL.last_frame)
                break;
            D_800756E8[D_8007EB98[i]] = 4;
        case 3:
        case 4:
            ENT_MODEL.frame = ENT_MODEL.last_frame << 4;
            break;
        case 5:
            if (ENT_MODEL.frame >> 4 >= ENT_MODEL.last_frame)
                D_800756E8[D_8007EB98[i]] = 0;
            break;
        case 6:
            if (ENT_MODEL.frame >> 4 >= ENT_MODEL.last_frame)
                D_800756E8[D_8007EB98[i]] = 3;
            break;
        }
    }
#undef ENT_MODEL
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_step_animations);
#endif
#undef ENT_MODEL
#undef NFRAMES

int field_request_event(short entity, short priority, short slot)
{
    unsigned short pos;
    unsigned char busy;

    if (D_8009D820 & 3) {
        switch (slot) {
        case 1:
            field_strcpy(D_800E4288, "Talk=");
            break;
        case 2:
            field_strcpy(D_800E4288, "Push=");
            break;
        case 3:
            field_strcpy(D_800E4288, "Acrs=");
            break;
        case 4:
            field_strcpy(D_800E4288, "Toch=");
            break;
        case 5:
            field_strcpy(D_800E4288, "TochON =");
            break;
        case 6:
            field_strcpy(D_800E4288, "TochOFF=");
            break;
        }
        field_strcat(D_800E4288, (char *)D_8009C6DC + 0x20 + entity * 8);
        field_trace_value(D_800E4288, 0, 0);
    }
    if (D_8009A1C4[entity] > priority) {
        if ((busy = D_800833F8[entity][priority]))
            return busy;
        pos = (slot * 2 + (((ScriptHeader *)D_8009C6DC)->entities * 8 + entity * 64) + (short)(((ScriptHeader *)D_8009C6DC)->musics * 4) + (D_8009C6DC + 0x20))[0];
        pos |= (slot * 2 + ((((ScriptHeader *)D_8009C6DC)->entities * 8 + entity * 64) + (D_8009C6DC + 0x20)) + (short)(((ScriptHeader *)D_8009C6DC)->musics * 4))[1] << 8;
        if (((unsigned char *)D_8009C6DC)[pos]) {
            D_801142D4[entity][priority] = slot;
            D_80071748[entity][D_8009A1C4[entity]] = D_800831FC[entity];
            D_800831FC[entity] = pos;
            D_8009A1C4[entity] = priority;
            if (D_8007EB98[entity] != 0xFF) {
                if (D_8009C544[D_8007EB98[entity]].move_mode == 1) {
                    D_8009C544[D_8007EB98[entity]].anim = 0;
                    D_8009C544[D_8007EB98[entity]].frame = 0;
                    D_8009C544[D_8007EB98[entity]].last_frame = 0;
                }
                D_8009C544[D_8007EB98[entity]].move_mode = 0;
            }
            D_800716DC[entity] = 0;
            if (D_8009D820 & 3)
                field_trace_value("=recieved", 0, 0);
        } else {
            if (D_8009D820 & 3)
                field_trace_value("=ret", 0, 0);
        }
        return 1;
    } else {
        if (D_8009D820 & 3)
            field_trace_value("=ignored", 0, 0);
        return 0;
    }
    /* never reached; the game's rodata keeps its "" after "=ignored" */
    if (D_8009D820 & 3)
        field_trace_value("", 0, 0);
}

void field_init_debug_cursor(void)
{
    int tpage;

    D_80114464 = 0x7FFF;
    D_80114468 = 0x7FFF;
    D_80114490 = 0;
    setlen(&D_800E48F4[0], 9), setcode(&D_800E48F4[0], 0x2C);
    setlen(&D_800E48F4[1], 9), setcode(&D_800E48F4[1], 0x2C);
    D_800E48F4[0].code &= ~2;
    D_800E48F4[1].code &= ~2;
    D_800E48F4[0].code |= 1;
    D_800E48F4[1].code |= 1;
    tpage = getTPage(0, 0, 960, 256);
    D_800E48F4[1].tpage = tpage;
    D_800E48F4[0].tpage = tpage;
    D_800E48F4[1].clut = getClut(256, 481);
    D_800E48F4[0].clut = getClut(256, 481);
    D_800E48F4[0].r0 = 0;
    D_800E48F4[1].r0 = 0;
    D_800E48F4[0].g0 = 0;
    D_800E48F4[1].g0 = 0;
    D_800E48F4[0].b0 = 0;
    D_800E48F4[1].b0 = 0;
}

void field_debug_cursor_toggle(void *ot)
{
    unsigned char *toggle, *debug;

    if (D_8009C6E0->keys_alt[2] & 0x100) {
        toggle = &D_8009CBDC.banks[0x31E];
        *toggle ^= 1;
    }
    debug = &D_8009CBDC.banks[0x31E];
    if ((*debug == 1 && !D_8009C6E0->player_locked) || (*debug & 2))
        field_draw_debug_cursor(ot);
}

void field_draw_debug_cursor(void *ot)
{
    short x, y;
    int raw;
#ifndef NATIVE
    int unused[2]; /* never used, but it gives the game's 16-byte frame */
#endif

    if (D_80071C1C)
        return;
    if (D_80114464 == 0x7FFF && D_80114468 == 0x7FFF)
        return;
    x = D_80114464;
    if (x > 320)
        x = 320;
    if (D_80114464 < 0)
        x = 0;
    raw = D_80114468;
    y = raw;
    if (raw > 224)
        y = 224;
    if (raw < 0)
        y = 0;
    D_80114490 ^= 1;
    /* the arrow points away from the edge it is near */
    if (x > 290) {
        D_800E48F4[D_80114490].u0 = 0x8F;
        D_800E48F4[D_80114490].u1 = 0x7F;
        D_800E48F4[D_80114490].u2 = 0x8F;
        D_800E48F4[D_80114490].u3 = 0x7F;
        D_800E48F4[D_80114490].x0 = x - 16;
        D_800E48F4[D_80114490].x1 = x;
        D_800E48F4[D_80114490].x2 = x - 16;
        D_800E48F4[D_80114490].x3 = x;
    } else {
        D_800E48F4[D_80114490].u0 = 0x80;
        D_800E48F4[D_80114490].u1 = 0x90;
        D_800E48F4[D_80114490].u2 = 0x80;
        D_800E48F4[D_80114490].u3 = 0x90;
        D_800E48F4[D_80114490].x0 = x;
        D_800E48F4[D_80114490].x1 = x + 16;
        D_800E48F4[D_80114490].x2 = x;
        D_800E48F4[D_80114490].x3 = x + 16;
    }
    if (y < 17) {
        D_800E48F4[D_80114490].v0 = 0x6F;
        D_800E48F4[D_80114490].v1 = 0x6F;
        D_800E48F4[D_80114490].v2 = 0x5F;
        D_800E48F4[D_80114490].v3 = 0x5F;
        D_800E48F4[D_80114490].y0 = y;
        D_800E48F4[D_80114490].y1 = y;
        D_800E48F4[D_80114490].y2 = y + 16;
        D_800E48F4[D_80114490].y3 = y + 16;
    } else {
        D_800E48F4[D_80114490].v0 = 0x60;
        D_800E48F4[D_80114490].v1 = 0x60;
        D_800E48F4[D_80114490].v2 = 0x70;
        D_800E48F4[D_80114490].v3 = 0x70;
        D_800E48F4[D_80114490].y0 = y - 16;
        D_800E48F4[D_80114490].y1 = y - 16;
        D_800E48F4[D_80114490].y2 = y;
        D_800E48F4[D_80114490].y3 = y;
    }
    addPrim(ot, &D_800E48F4[D_80114490]);
}

/* The debug screen: an entity's scripts, model or line, and (but on page 4, the script trace's) the camera, the
 * player's triangle and the game's state. */
#define LINE D_8007E7AC[D_8007078C[entity]]
#define ENT_MODEL D_8009C544[D_8007EB98[entity]]
#define SHOWN ((D_80071E24 & 1) | D_8009FE8C)
#define WALK ((Triangle *)D_800E4274)[D_80074EA4[*player].triangle]
void field_debug_screen(short page, short entity)
{
    short *player;

    if (page == 4) {
        if ((D_80071E24 & 4) && !D_80114498[entity])
            return;
        D_800716C8 = entity;
        if (D_80114498[entity])
            field_debug_menu_set_rgb(4, 0x7F, 1, 0x7F);
        else
            field_debug_menu_set_rgb(4, 7, 15, 31);
        field_strcpy(D_800E4254, D_800E0628);
    } else
        field_strcpy(D_800E4254, "ctrl:");
    field_strcat(D_800E4254, (char *)D_8009C6DC + 0x20 + entity * 8);
    if (SHOWN)
        field_debug_menu_set_line(page, 0, D_800E4254);
    if (D_80071E24 & 2)
        field_debug_log(D_800E4254);

    field_strcpy(D_800E4254, "RqLv=");
    field_hex1(D_8009A1C4[entity], D_800E4288);
    field_strcat(D_800E4254, D_800E4288);
    field_strcat(D_800E4254, " Tg=");
    switch (D_801142D4[entity][D_8009A1C4[entity]]) {
    case 0:
        field_strcat(D_800E4254, "dft");
        break;
    case 1:
        field_strcat(D_800E4254, "tlk");
        break;
    case 2:
        field_strcat(D_800E4254, "psh");
        break;
    default:
        field_hex2(D_801142D4[entity][D_8009A1C4[entity]], D_800E4288);
        field_strcat(D_800E4254, D_800E4288);
        break;
    }
    if (SHOWN)
        field_debug_menu_set_line(page, 1, D_800E4254);
    if (D_80071E24 & 2)
        field_debug_log(D_800E4254);

    if (D_8007EB98[entity] == 0xFF) {
        if (D_8007078C[entity] == 0xFF) {
            field_strcpy(D_800E4254, "Abst");
            if (SHOWN)
                field_debug_menu_set_colour(page, 2, 6);
        } else {
            field_strcpy(D_800E4254, "line=");
            field_hex2(D_8007078C[entity], D_800E4288);
            field_strcat(D_800E4254, D_800E4288);
            if (LINE.on)
                field_strcat(D_800E4254, " on");
            else
                field_strcat(D_800E4254, " off");
            if (SHOWN)
                field_debug_menu_set_colour(page, 2, 3);
        }
    } else {
        field_strcpy(D_800E4254, "man=");
        field_hex2(D_8007EB98[entity], D_800E4288);
        field_strcat(D_800E4254, D_800E4288);
        field_strcat(D_800E4254, " dir=");
        field_hex2(ENT_MODEL.facing, D_800E4288);
        field_strcat(D_800E4254, D_800E4288);
        if (SHOWN)
            field_debug_menu_set_colour(page, 2, 2);
    }
    if (SHOWN)
        field_debug_menu_set_line(page, 2, D_800E4254);
    if (D_80071E24 & 2)
        field_debug_log(D_800E4254);

    if (D_8007EB98[entity] != 0xFF) {
        field_strcpy(D_800E4254, "X=");
        field_hex4(ENT_MODEL.x >> 12, D_800E4288);
        field_strcat(D_800E4254, D_800E4288);
        field_strcat(D_800E4254, " Y=");
        field_hex4(ENT_MODEL.y >> 12, D_800E4288);
        field_strcat(D_800E4254, D_800E4288);
        if (SHOWN) {
            field_debug_menu_set_line(page, 3, D_800E4254);
            field_debug_menu_set_colour(page, 3, 1);
        }
        if (D_80071E24 & 2)
            field_debug_log(D_800E4254);
        field_strcpy(D_800E4254, "Z=");
        field_hex4(ENT_MODEL.z >> 12, D_800E4288);
        field_strcat(D_800E4254, D_800E4288);
        field_strcat(D_800E4254, " I=");
        field_hex4((unsigned short)ENT_MODEL.triangle, D_800E4288);
        field_strcat(D_800E4254, D_800E4288);
        if (SHOWN)
            field_debug_menu_set_line(page, 4, D_800E4254);
        if (D_80071E24 & 2)
            field_debug_log(D_800E4254);
        field_hex1(D_800756E8[D_8007EB98[entity]], D_800E4254);
        field_strcat(D_800E4254, "am");
        field_hex2(ENT_MODEL.anim, D_800E4288);
        field_strcat(D_800E4254, D_800E4288);
        field_strcat(D_800E4254, ".");
        field_hex4(ENT_MODEL.frame, D_800E4288);
        field_strcat(D_800E4254, D_800E4288);
        field_strcat(D_800E4254, ".");
        field_hex2(ENT_MODEL.last_frame, D_800E4288);
        field_strcat(D_800E4254, D_800E4288);
        if (SHOWN) {
            field_debug_menu_set_line(page, 5, D_800E4254);
            field_debug_menu_set_colour(page, 5, 7);
        }
        if (D_80071E24 & 2)
            field_debug_log(D_800E4254);
        if (ENT_MODEL.visible)
            field_strcpy(D_800E4254, "V");
        else
            field_strcpy(D_800E4254, ".");
        if (ENT_MODEL.talk_off)
            field_strcat(D_800E4254, ".");
        else
            field_strcat(D_800E4254, "T");
        if (ENT_MODEL.solid_off)
            field_strcat(D_800E4254, ".");
        else
            field_strcat(D_800E4254, "S");
        field_strcat(D_800E4254, ":TR");
        field_hex2((unsigned short)ENT_MODEL.talk_radius, D_800E4288);
        field_strcat(D_800E4254, D_800E4288);
        field_strcat(D_800E4254, ".SR");
        field_hex2((unsigned short)ENT_MODEL.radius, D_800E4288);
        field_strcat(D_800E4254, D_800E4288);
        if (SHOWN)
            field_debug_menu_set_line(page, 6, D_800E4254);
        if (D_80071E24 & 2)
            field_debug_log(D_800E4254);
        field_strcpy(D_800E4254, "MS");
        field_hex4((unsigned short)ENT_MODEL.speed, D_800E4288);
        field_strcat(D_800E4254, D_800E4288);
        field_strcat(D_800E4254, " AS");
        field_hex4(ENT_MODEL.anim_speed, D_800E4288);
        field_strcat(D_800E4254, D_800E4288);
        if (SHOWN) {
            field_debug_menu_set_line(page, 7, D_800E4254);
            field_debug_menu_set_colour(page, 7, 7);
        }
        if (D_80071E24 & 2)
            field_debug_log(D_800E4254);
    } else if (D_8007078C[entity] != 0xFF) {
        field_strcpy(D_800E4254, "AX");
        field_hex4(LINE.line.x0, D_800E4288);
        field_strcat(D_800E4254, D_800E4288);
        field_strcat(D_800E4254, " AY");
        field_hex4(LINE.line.y0, D_800E4288);
        field_strcat(D_800E4254, D_800E4288);
        if (SHOWN)
            field_debug_menu_set_line(page, 3, D_800E4254);
        if (D_80071E24 & 2)
            field_debug_log(D_800E4254);
        field_strcpy(D_800E4254, "AZ");
        field_hex4(LINE.line.z0, D_800E4288);
        field_strcat(D_800E4254, D_800E4288);
        if (SHOWN)
            field_debug_menu_set_line(page, 4, D_800E4254);
        if (D_80071E24 & 2)
            field_debug_log(D_800E4254);
        field_strcpy(D_800E4254, "BX");
        field_hex4(LINE.line.x1, D_800E4288);
        field_strcat(D_800E4254, D_800E4288);
        field_strcat(D_800E4254, " BY");
        field_hex4(LINE.line.y1, D_800E4288);
        field_strcat(D_800E4254, D_800E4288);
        if (SHOWN)
            field_debug_menu_set_line(page, 5, D_800E4254);
        if (D_80071E24 & 2)
            field_debug_log(D_800E4254);
        field_strcpy(D_800E4254, "BZ");
        field_hex4(LINE.line.z1, D_800E4288);
        field_strcat(D_800E4254, D_800E4288);
        if (SHOWN)
            field_debug_menu_set_line(page, 6, D_800E4254);
        if (D_80071E24 & 2)
            field_debug_log(D_800E4254);
        field_debug_menu_set_line(page, 7, (const char *)&D_800A0270);
    } else if (SHOWN) {
        field_debug_menu_set_line(page, 3, (const char *)&D_800A0270);
        field_debug_menu_set_line(page, 4, (const char *)&D_800A0270);
        field_debug_menu_set_line(page, 5, (const char *)&D_800A0270);
        field_debug_menu_set_line(page, 6, (const char *)&D_800A0270);
        field_debug_menu_set_line(page, 7, (const char *)&D_800A0270);
    }
    if (page == 4)
        return;

    field_strcpy(D_800E4254, D_800A0274);
    field_hex4(D_80071E38, D_800E4288);
    field_strcat(D_800E4254, D_800E4288);
    field_strcat(D_800E4254, D_800A0278);
    field_hex4(D_80071E3C, D_800E4288);
    field_strcat(D_800E4254, D_800E4288);
    if (SHOWN) {
        field_debug_menu_set_line(page, 8, D_800E4254);
        field_debug_menu_set_colour(page, 8, 3);
    }
    if (D_80071E24 & 2)
        field_debug_log(D_800E4254);

    field_strcpy(D_800E4254, D_800A027C);
    player = &D_8009ABF4.player;
    field_hex4(WALK.v[0].vx, D_800E4288);
    field_strcat(D_800E4254, D_800E4288);
    if (SHOWN) {
        field_debug_menu_set_line(page, 9, D_800E4254);
        field_debug_menu_set_colour(page, 9, 2);
    }
    if (D_80071E24 & 2)
        field_debug_log(D_800E4254);
    field_strcpy(D_800E4254, D_800A0288);
    field_hex4(WALK.v[0].vy, D_800E4288);
    field_strcat(D_800E4254, D_800E4288);
    field_strcat(D_800E4254, D_800A028C);
    field_hex4(WALK.v[0].vz, D_800E4288);
    field_strcat(D_800E4254, D_800E4288);
    if (SHOWN)
        field_debug_menu_set_line(page, 10, D_800E4254);
    if (D_80071E24 & 2)
        field_debug_log(D_800E4254);

    field_strcpy(D_800E4254, D_800A0290);
    field_hex4(WALK.v[1].vx, D_800E4288);
    field_strcat(D_800E4254, D_800E4288);
    if (SHOWN) {
        field_debug_menu_set_line(page, 11, D_800E4254);
        field_debug_menu_set_colour(page, 11, 4);
    }
    if (D_80071E24 & 2)
        field_debug_log(D_800E4254);
    field_strcpy(D_800E4254, D_800A0288);
    field_hex4(WALK.v[1].vy, D_800E4288);
    field_strcat(D_800E4254, D_800E4288);
    field_strcat(D_800E4254, D_800A028C);
    field_hex4(WALK.v[1].vz, D_800E4288);
    field_strcat(D_800E4254, D_800E4288);
    if (SHOWN)
        field_debug_menu_set_line(page, 12, D_800E4254);
    if (D_80071E24 & 2)
        field_debug_log(D_800E4254);

    field_strcpy(D_800E4254, D_800A029C);
    field_hex4(WALK.v[2].vx, D_800E4288);
    field_strcat(D_800E4254, D_800E4288);
    if (SHOWN) {
        field_debug_menu_set_line(page, 13, D_800E4254);
        field_debug_menu_set_colour(page, 13, 3);
    }
    if (D_80071E24 & 2)
        field_debug_log(D_800E4254);
    field_strcpy(D_800E4254, D_800A0288);
    field_hex4(WALK.v[2].vy, D_800E4288);
    field_strcat(D_800E4254, D_800E4288);
    field_strcat(D_800E4254, D_800A028C);
    field_hex4(WALK.v[2].vz, D_800E4288);
    field_strcat(D_800E4254, D_800E4288);
    if (SHOWN)
        field_debug_menu_set_line(page, 14, D_800E4254);
    if (D_80071E24 & 2)
        field_debug_log(D_800E4254);

    field_strcpy(D_800E4254, D_800A02A8);
    field_hex4(ENT_MODEL.ofs[0].cur, D_800E4288);
    field_strcat(D_800E4254, D_800E4288);
    if (SHOWN) {
        field_debug_menu_set_line(page, 15, D_800E4254);
        field_debug_menu_set_colour(page, 15, 2);
    }
    if (D_80071E24 & 2)
        field_debug_log(D_800E4254);
    field_strcpy(D_800E4254, D_800A0288);
    field_hex4(ENT_MODEL.ofs[1].cur, D_800E4288);
    field_strcat(D_800E4254, D_800E4288);
    field_strcat(D_800E4254, D_800A028C);
    field_hex4(ENT_MODEL.ofs[2].cur, D_800E4288);
    field_strcat(D_800E4254, D_800E4288);
    if (SHOWN)
        field_debug_menu_set_line(page, 16, D_800E4254);
    if (D_80071E24 & 2)
        field_debug_log(D_800E4254);

    field_strcpy(D_800E4254, D_800A02B4);
    field_hex4(D_8009CBDC.banks[0] | D_8009CBDC.banks[1] << 8, D_800E4288);
    field_strcat(D_800E4254, D_800E4288);
    if (D_8009C6E0->player_locked)
        if (D_80081DC4)
            field_strcat(D_800E4254, ".");
        else
            field_strcat(D_800E4254, D_800A02B8);
    else
        if (D_80081DC4)
            field_strcat(D_800E4254, D_800A02BC);
        else
            field_strcat(D_800E4254, D_800A02C0);
    field_strcat(D_800E4254, D_800A02C4);
    field_hex1(D_8009CBDC.party[0], D_800E4288);
    field_strcat(D_800E4254, D_800E4288);
    field_hex1(D_8009CBDC.party[1], D_800E4288);
    field_strcat(D_800E4254, D_800E4288);
    field_hex1(D_8009CBDC.party[2], D_800E4288);
    field_strcat(D_800E4254, D_800E4288);
    if (D_8009C6E0->battle_off)
        field_strcat(D_800E4254, D_800A02C8);
    else
        field_strcat(D_800E4254, D_800A02C0);
    if (SHOWN) {
        field_debug_menu_set_line(page, 17, D_800E4254);
        field_debug_menu_set_colour(page, 17, 6);
    }
    if (D_80071E24 & 2)
        field_debug_log(D_800E4254);

    field_strcpy(D_800E4254, D_800A02CC);
    field_hex4(((unsigned short *)&D_80075E10)[1], D_800E4288);
    field_strcat(D_800E4254, D_800E4288);
    field_strcat(D_800E4254, D_800A02D0);
    field_hex4(((unsigned short *)&D_80075E10)[0], D_800E4288);
    field_strcat(D_800E4254, D_800E4288);
    if (D_800716D4)
        field_strcat(D_800E4254, D_800A02D4);
    if (SHOWN) {
        field_debug_menu_set_line(page, 18, D_800E4254);
        /* the heap's top by colour, blinking when nearly full */
        if ((unsigned int)D_80075E10 > 0x801AFFFF) {
            if (D_8009CBDC.banks[0x13] & 0x10)
                field_debug_menu_set_colour(page, 18, 5);
            else
                field_debug_menu_set_colour(page, 18, 3);
        }
        if ((unsigned int)D_80075E10 > 0x801ADFFF)
            field_debug_menu_set_colour(page, 18, 5);
        else if ((unsigned int)D_80075E10 > 0x801AAFFF)
            field_debug_menu_set_colour(page, 18, 4);
        else if ((unsigned int)D_80075E10 > 0x801A7FFF)
            field_debug_menu_set_colour(page, 18, 1);
        else if ((unsigned int)D_80075E10 > 0x801A3FFF)
            field_debug_menu_set_colour(page, 18, 3);
        else if ((unsigned int)D_80075E10 > 0x8019FFFF)
            field_debug_menu_set_colour(page, 18, 2);
        else if ((unsigned int)D_80075E10 > 0x80197FFF)
            field_debug_menu_set_colour(page, 18, 0);
        else
            field_debug_menu_set_colour(page, 18, 7);
    }
    if (D_80071E24 & 2)
        field_debug_log(D_800E4254);

    field_hex1(D_8009CBDC.banks[0x109 + 0], D_800E4288);
    field_strcpy(D_800E4254, D_800E4288);
    field_hex1(D_8009CBDC.banks[0x109 + 1], D_800E4288);
    field_strcat(D_800E4254, D_800E4288);
    field_hex1(D_8009CBDC.banks[0x109 + 2], D_800E4288);
    field_strcat(D_800E4254, D_800E4288);
    if (D_8009CBDC.joined & 0x1)
        field_strcat(D_800E4254, D_800A02D8);
    else
        field_strcat(D_800E4254, ".");
    if (D_8009CBDC.joined & 0x2)
        field_strcat(D_800E4254, D_800A02C4);
    else
        field_strcat(D_800E4254, ".");
    if (D_8009CBDC.joined & 0x4)
        field_strcat(D_800E4254, "T");
    else
        field_strcat(D_800E4254, ".");
    if (D_8009CBDC.joined & 0x8)
        field_strcat(D_800E4254, D_800A02DC);
    else
        field_strcat(D_800E4254, ".");
    if (D_8009CBDC.joined & 0x10)
        field_strcat(D_800E4254, D_800A02E0);
    else
        field_strcat(D_800E4254, ".");
    if (D_8009CBDC.joined & 0x20)
        field_strcat(D_800E4254, D_800A02E4);
    else
        field_strcat(D_800E4254, ".");
    if (D_8009CBDC.joined & 0x40)
        field_strcat(D_800E4254, D_800A02E8);
    else
        field_strcat(D_800E4254, ".");
    if (D_8009CBDC.joined & 0x80)
        field_strcat(D_800E4254, "V");
    else
        field_strcat(D_800E4254, ".");
    if (D_8009CBDC.joined & 0x100)
        field_strcat(D_800E4254, D_800A02EC);
    else
        field_strcat(D_800E4254, ".");
    if (D_8009CBDC.joined & 0x200)
        field_strcat(D_800E4254, D_800A02F0);
    else
        field_strcat(D_800E4254, ".");
    if (D_8009CBDC.joined & 0x400)
        field_strcat(D_800E4254, D_800A02F4);
    else
        field_strcat(D_800E4254, ".");
    if (SHOWN) {
        field_debug_menu_set_line(page, 19, D_800E4254);
        field_debug_menu_set_colour(page, 19, 0);
    }
    if (D_80071E24 & 2)
        field_debug_log(D_800E4254);
}
#undef LINE
#undef ENT_MODEL
#undef SHOWN
#undef WALK

static const int D_800A0270 = 0x00000000;

static const char D_800A0274[] = "SX";

static const char D_800A0278[] = " SY";

static const char D_800A027C[] = "B-R    X=";

static const char D_800A0288[] = "Y=";

static const char D_800A028C[] = " Z=";

static const char D_800A0290[] = "R-G    X=";

static const char D_800A029C[] = "G-B    X=";

static const char D_800A02A8[] = "Offset X=";

static const char D_800A02B4[] = "SF";

static const char D_800A02B8[] = "/";

static const char D_800A02BC[] = "+";

static const char D_800A02C0[] = "*";

static const char D_800A02C4[] = "B";

static const char D_800A02C8[] = ">";

static const char D_800A02CC[] = "DP ";

static const char D_800A02D0[] = " ";

static const char D_800A02D4[] = "M";

static const char D_800A02D8[] = "C";

static const char D_800A02DC[] = "E";

static const char D_800A02E0[] = "R";

static const char D_800A02E4[] = "Y";

static const char D_800A02E8[] = "K";

static const char D_800A02EC[] = "D";

static const char D_800A02F0[] = "U";

static const char D_800A02F4[] = "F";

void field_trace_op(const char *name, int bytes)
{
    int i, n;

    if ((D_80071E24 & 4) && !D_80114498[D_800722C4])
        return;
    field_strcpy(D_800E4254, D_800E0630);
    field_strcat(D_800E4254, name);
    if (D_8009D820 & 1)
        field_debug_menu_set_line(3, 0, D_800E4254);
    if (D_8009D820 & 2)
        field_debug_log(D_800E4254);
    n = bytes + 1;
    for (; bytes; bytes--) {
        i = n - bytes;
        field_strcpy(D_800E4254, "arg");
        field_hex1(i, D_800E4288);
        field_strcat(D_800E4254, D_800E4288);
        field_strcat(D_800E4254, "=");
        field_hex2((D_8009C6DC + D_800831FC[D_800722C4])[i], D_800E4288);
        field_strcat(D_800E4254, D_800E4288);
        if (D_8009D820 & 1)
            field_debug_menu_set_line(3, (short)i, D_800E4254);
        if (D_8009D820 & 2)
            field_debug_log(D_800E4254);
    }
}

void field_trace_value(const char *name, int value, int kind)
{
    if ((D_80071E24 & 4) && !D_80114498[D_800722C4])
        return;
    field_strcpy(D_800E4254, name);
    switch (kind) {
    case 1:
        field_hex1(value, D_800E4288);
        break;
    case 2:
        field_hex2(value, D_800E4288);
        break;
    case 4:
        field_hex4(value, D_800E4288);
        break;
    default:
        field_strcpy(D_800E4288, (const char *)&D_800A0270);
        break;
    }
    field_strcat(D_800E4254, D_800E4288);
    if (D_8009D820 & 1)
        field_debug_menu_add(2, D_800E4254);
    if (D_8009D820 & 2)
        field_debug_log(D_800E4254);
}

static const char D_800A0300[] = "G cons=";

static const char D_800A0308[] = "G indx=";

static const char D_800A0310[] = "G glov=";

static const char D_800A0318[] = "G mapv=";

static const char D_800A0320[] = "G data err=";

static const char D_800A032C[] = "Bad Event arg!";

unsigned char field_get_byte(short nibble, short offset)
{
    unsigned char bank;
    int addr;
    unsigned char value;

#ifdef NATIVE
    bank = 0; /* a nibble outside 1-6 leaves the bank unset in the game; the PC takes bank 0 */
#endif
    switch (nibble) {
    case 1:
        bank = SCRIPT[1] >> 4;
        break;
    case 2:
        bank = SCRIPT[1] & 0xF;
        break;
    case 3:
        bank = SCRIPT[2] >> 4;
        break;
    case 4:
        bank = SCRIPT[2] & 0xF;
        break;
    case 5:
        bank = SCRIPT[3] >> 4;
        break;
    case 6:
        bank = SCRIPT[3] & 0xF;
        break;
    }
    switch (bank) {
    case 0:
        value = SCRIPT[offset];
        if (D_8009D820 & 3)
            field_trace_value((char *)D_800A0300, value, 2);
        return value;
    case 1:
    case 2:
        addr = SCRIPT[offset];
        value = D_8009CBDC.banks[addr];
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0308, addr, 4);
            field_trace_value((char *)D_800A0310, value, 2);
        }
        return value;
    case 3:
    case 4:
        addr = SCRIPT[offset] | 0x100;
        value = D_8009CBDC.banks[addr];
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0308, addr, 4);
            field_trace_value((char *)D_800A0310, value, 2);
        }
        return value;
    case 11:
    case 12:
        addr = SCRIPT[offset] | 0x200;
        value = D_8009CBDC.banks[addr];
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0308, addr, 4);
            field_trace_value((char *)D_800A0310, value, 2);
        }
        return value;
    case 13:
    case 14:
        addr = SCRIPT[offset] | 0x300;
        value = D_8009CBDC.banks[addr];
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0308, addr, 4);
            field_trace_value((char *)D_800A0310, value, 2);
        }
        return value;
    case 7:
    case 15:
        addr = SCRIPT[offset] | 0x400;
        value = D_8009CBDC.banks[addr];
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0308, addr, 4);
            field_trace_value((char *)D_800A0310, value, 2);
        }
        return value;
    case 5:
    case 6:
        addr = SCRIPT[offset];
        value = D_80075E24[addr];
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0308, addr, 4);
            field_trace_value((char *)D_800A0318, value, 2);
        }
        return value;
    }
    if (D_8009D820 & 3)
        field_trace_value((char *)D_800A0320, bank, 2);
    field_debug_message(D_800A032C);
    return 0;
}

static const char D_800A0394[] = "S indx=";

static const char D_800A039C[] = "S glov=";

static const char D_800A03A4[] = "S mapv=";

static const char D_800A03AC[] = "S data err=";

#ifndef NATIVE
static const char D_800A03B8[] = ""; /* padding before the jump tables */
#endif

void field_set_byte(short nibble, short offset, unsigned char value)
{
    unsigned char bank;
    int addr;

#ifdef NATIVE
    bank = 0; /* a nibble outside 1-6 leaves the bank unset in the game; the PC takes bank 0 */
#endif
    switch (nibble) {
    case 1:
        bank = SCRIPT[1] >> 4;
        break;
    case 2:
        bank = SCRIPT[1] & 0xF;
        break;
    case 3:
        bank = SCRIPT[2] >> 4;
        break;
    case 4:
        bank = SCRIPT[2] & 0xF;
        break;
    case 5:
        bank = SCRIPT[3] >> 4;
        break;
    case 6:
        bank = SCRIPT[3] & 0xF;
        break;
    }
    switch (bank) {
    case 1:
    case 2:
        addr = SCRIPT[offset];
        D_8009CBDC.banks[addr] = value;
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0394, addr, 4);
            field_trace_value((char *)D_800A039C, value, 2);
        }
        return;
    case 3:
    case 4:
        addr = SCRIPT[offset] | 0x100;
        D_8009CBDC.banks[addr] = value;
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0394, addr, 4);
            field_trace_value((char *)D_800A039C, value, 2);
        }
        return;
    case 11:
    case 12:
        addr = SCRIPT[offset] | 0x200;
        D_8009CBDC.banks[addr] = value;
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0394, addr, 4);
            field_trace_value((char *)D_800A039C, value, 2);
        }
        return;
    case 13:
    case 14:
        addr = SCRIPT[offset] | 0x300;
        D_8009CBDC.banks[addr] = value;
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0394, addr, 4);
            field_trace_value((char *)D_800A039C, value, 2);
        }
        return;
    case 7:
    case 15:
        addr = SCRIPT[offset] | 0x400;
        D_8009CBDC.banks[addr] = value;
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0394, addr, 4);
            field_trace_value((char *)D_800A039C, value, 2);
        }
        return;
    case 5:
    case 6:
        addr = SCRIPT[offset];
        D_80075E24[addr] = value;
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0394, addr, 4);
            field_trace_value((char *)D_800A03A4, value, 2);
        }
        return;
    }
    if (D_8009D820 & 3)
        field_trace_value((char *)D_800A03AC, bank, 2);
    field_debug_message(D_800A032C);
}

short field_get_word(short nibble, short offset)
{
    unsigned char bank;
    int addr;
    short value;

#ifdef NATIVE
    bank = 0; /* a nibble outside 1-6 leaves the bank unset in the game; the PC takes bank 0 */
#endif
    switch (nibble) {
    case 1:
        bank = SCRIPT[1] >> 4;
        break;
    case 2:
        bank = SCRIPT[1] & 0xF;
        break;
    case 3:
        bank = SCRIPT[2] >> 4;
        break;
    case 4:
        bank = SCRIPT[2] & 0xF;
        break;
    case 5:
        bank = SCRIPT[3] >> 4;
        break;
    case 6:
        bank = SCRIPT[3] & 0xF;
        break;
    }
    switch (bank) {
    case 0:
        value = SCRIPT[offset];
        value |= SCRIPT[offset + 1] << 8;
        if (D_8009D820 & 3)
            field_trace_value((char *)D_800A0300, value, 4);
        return value;
    case 1:
        addr = SCRIPT[offset];
        value = D_8009CBDC.banks[addr];
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0308, addr, 4);
            field_trace_value((char *)D_800A0310, value, 4);
        }
        return value;
    case 2:
        addr = SCRIPT[offset];
        value = D_8009CBDC.banks[addr];
        value |= D_8009CBDC.banks[addr + 1] << 8;
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0308, addr, 4);
            field_trace_value((char *)D_800A0310, value, 4);
        }
        return value;
    case 3:
        addr = SCRIPT[offset] | 0x100;
        value = D_8009CBDC.banks[addr];
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0308, addr, 4);
            field_trace_value((char *)D_800A0310, value, 4);
        }
        return value;
    case 4:
        addr = SCRIPT[offset] | 0x100;
        value = D_8009CBDC.banks[addr];
        value |= D_8009CBDC.banks[addr + 1] << 8;
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0308, addr, 4);
            field_trace_value((char *)D_800A0310, value, 4);
        }
        return value;
    case 11:
        addr = SCRIPT[offset] | 0x200;
        value = D_8009CBDC.banks[addr];
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0308, addr, 4);
            field_trace_value((char *)D_800A0310, value, 4);
        }
        return value;
    case 12:
        addr = SCRIPT[offset] | 0x200;
        value = D_8009CBDC.banks[addr];
        value |= D_8009CBDC.banks[addr + 1] << 8;
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0308, addr, 4);
            field_trace_value((char *)D_800A0310, value, 4);
        }
        return value;
    case 13:
        addr = SCRIPT[offset] | 0x300;
        value = D_8009CBDC.banks[addr];
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0308, addr, 4);
            field_trace_value((char *)D_800A0310, value, 4);
        }
        return value;
    case 14:
        addr = SCRIPT[offset] | 0x300;
        value = D_8009CBDC.banks[addr];
        value |= D_8009CBDC.banks[addr + 1] << 8;
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0308, addr, 4);
            field_trace_value((char *)D_800A0310, value, 4);
        }
        return value;
    case 15:
        addr = SCRIPT[offset] | 0x400;
        value = D_8009CBDC.banks[addr];
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0308, addr, 4);
            field_trace_value((char *)D_800A0310, value, 4);
        }
        return value;
    case 7:
        addr = SCRIPT[offset] | 0x400;
        value = D_8009CBDC.banks[addr];
        value |= D_8009CBDC.banks[addr + 1] << 8;
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0308, addr, 4);
            field_trace_value((char *)D_800A0310, value, 4);
        }
        return value;
    case 5:
        addr = SCRIPT[offset];
        value = D_80075E24[addr];
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0308, addr, 4);
            field_trace_value((char *)D_800A0318, value, 4);
        }
        return value;
    case 6:
        addr = SCRIPT[offset];
        value = D_80075E24[addr];
        value |= D_80075E24[addr + 1] << 8;
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0308, addr, 4);
            field_trace_value((char *)D_800A0318, value, 4);
        }
        return value;
    }
    if (D_8009D820 & 3)
        field_trace_value((char *)D_800A0320, bank, 2);
    field_debug_message(D_800A032C);
    return 0;
}

void field_set_word(short nibble, short offset, short value)
{
    unsigned char bank;
    int addr;

#ifdef NATIVE
    bank = 0; /* a nibble outside 1-6 leaves the bank unset in the game; the PC takes bank 0 */
#endif
    switch (nibble) {
    case 1:
        bank = SCRIPT[1] >> 4;
        break;
    case 2:
        bank = SCRIPT[1] & 0xF;
        break;
    case 3:
        bank = SCRIPT[2] >> 4;
        break;
    case 4:
        bank = SCRIPT[2] & 0xF;
        break;
    case 5:
        bank = SCRIPT[3] >> 4;
        break;
    case 6:
        bank = SCRIPT[3] & 0xF;
        break;
    }
    switch (bank) {
    case 1:
        addr = SCRIPT[offset];
        D_8009CBDC.banks[addr] = value;
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0394, addr, 4);
            field_trace_value((char *)D_800A039C, value, 2);
        }
        return;
    case 2:
        addr = SCRIPT[offset];
        D_8009CBDC.banks[addr] = value;
        D_8009CBDC.banks[addr + 1] = value >> 8;
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0394, addr, 4);
            field_trace_value((char *)D_800A039C, value, 4);
        }
        return;
    case 3:
        addr = SCRIPT[offset] | 0x100;
        D_8009CBDC.banks[addr] = value;
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0394, addr, 4);
            field_trace_value((char *)D_800A039C, value, 2);
        }
        return;
    case 4:
        addr = SCRIPT[offset] | 0x100;
        D_8009CBDC.banks[addr] = value;
        D_8009CBDC.banks[addr + 1] = value >> 8;
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0394, addr, 4);
            field_trace_value((char *)D_800A039C, value, 4);
        }
        return;
    case 11:
        addr = SCRIPT[offset] | 0x200;
        D_8009CBDC.banks[addr] = value;
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0394, addr, 4);
            field_trace_value((char *)D_800A039C, value, 2);
        }
        return;
    case 12:
        addr = SCRIPT[offset] | 0x200;
        D_8009CBDC.banks[addr] = value;
        D_8009CBDC.banks[addr + 1] = value >> 8;
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0394, addr, 4);
            field_trace_value((char *)D_800A039C, value, 4);
        }
        return;
    case 13:
        addr = SCRIPT[offset] | 0x300;
        D_8009CBDC.banks[addr] = value;
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0394, addr, 4);
            field_trace_value((char *)D_800A039C, value, 2);
        }
        return;
    case 14:
        addr = SCRIPT[offset] | 0x300;
        D_8009CBDC.banks[addr] = value;
        D_8009CBDC.banks[addr + 1] = value >> 8;
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0394, addr, 4);
            field_trace_value((char *)D_800A039C, value, 4);
        }
        return;
    case 15:
        addr = SCRIPT[offset] | 0x400;
        D_8009CBDC.banks[addr] = value;
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0394, addr, 4);
            field_trace_value((char *)D_800A039C, value, 2);
        }
        return;
    case 7:
        addr = SCRIPT[offset] | 0x400;
        D_8009CBDC.banks[addr] = value;
        D_8009CBDC.banks[addr + 1] = value >> 8;
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0394, addr, 4);
            field_trace_value((char *)D_800A039C, value, 4);
        }
        return;
    case 5:
        addr = SCRIPT[offset];
        D_80075E24[addr] = value;
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0394, addr, 4);
            field_trace_value((char *)D_800A03A4, value, 2);
        }
        return;
    case 6:
        addr = SCRIPT[offset];
        D_80075E24[addr] = value;
        D_80075E24[addr + 1] = value >> 8;
        if (D_8009D820 & 3) {
            field_trace_value((char *)D_800A0394, addr, 4);
            field_trace_value((char *)D_800A03A4, value, 4);
        }
        return;
    }
    if (D_8009D820 & 3)
        field_trace_value((char *)D_800A03AC, bank, 2);
    field_debug_message(D_800A032C);
}

int field_op_bad(void)
{
    if (D_8009D820 & 3) {
        field_hex2(D_8009A058, D_800E4288);
        field_strcat(D_800E4288, "???");
        field_trace_op(D_800E4288, 8);
        field_debug_menu_set_rgb(3, 0x7F, 0, 0);
    } else
        field_debug_message("Bad Event code!");
    return 1;
}

int field_op_skip_yield(void)
{
    D_800831FC[D_800722C4]++;
    return 1;
}

int field_op_wait(void)
{
    if (D_8009D820 & 3)
        field_trace_op("wait", 2);
    if (D_800716DC[D_800722C4] == 0) {
        D_800716DC[D_800722C4] = SCRIPT[1];
        D_800716DC[D_800722C4] |= SCRIPT[2] << 8;
        if (D_8009D820 & 3)
            field_trace_value("wait_st=", D_800716DC[D_800722C4], 4);
        if (D_800716DC[D_800722C4] != 0)
            return 1;
        D_800831FC[D_800722C4] += 3;
        return 1;
    }
    if (D_800716DC[D_800722C4] == 1) {
        if (D_8009D820 & 3)
            field_trace_value("wait_end=", 1, 4);
        D_800716DC[D_800722C4] = 0;
        D_800831FC[D_800722C4] += 3;
        return 0;
    }
    if (D_8009D820 & 3)
        field_trace_value("wait=", D_800716DC[D_800722C4], 4);
    D_800716DC[D_800722C4]--;
    return 1;
}

int field_op_set(void)
{
    if (D_8009D820 & 3)
        field_trace_op("set", 3);
    field_set_byte(1, 2, field_get_byte(2, 3));
    D_800831FC[D_800722C4] += 4;
    return 0;
}

int field_op_set2(void)
{
    if (D_8009D820 & 3)
        field_trace_op("set2", 4);
    field_set_word(1, 2, field_get_word(2, 3));
    D_800831FC[D_800722C4] += 5;
    return 0;
}

int field_op_lbyte(void)
{
    if (D_8009D820 & 3)
        field_trace_op("lbyte", 3);
    field_set_byte(1, 2, field_get_byte(2, 3));
    D_800831FC[D_800722C4] += 4;
    return 0;
}

int field_op_hbyte(void)
{
    if (D_8009D820 & 3)
        field_trace_op("hbyte", 4);
    field_set_byte(1, 2, field_get_word(2, 3) >> 8);
    D_800831FC[D_800722C4] += 5;
    return 0;
}

int field_op_2byte(void)
{
    int lo;

    if (D_8009D820 & 3)
        field_trace_op("2byte", 5);
    lo = field_get_byte(2, 4);
    field_set_word(1, 3, lo | field_get_byte(4, 5) << 8);
    D_800831FC[D_800722C4] += 6;
    return 0;
}

int field_op_setx(void)
{
    unsigned char bank;
    short addr;
    unsigned char value;

    if (D_8009D820 & 3)
        field_trace_op("setx", 6);
    bank = SCRIPT[1] >> 4;
    addr = field_get_word(2, 3) + SCRIPT[3];
    value = field_get_byte(4, 5);
    switch (bank) {
    case 15:
        addr += 0x100;
    case 13:
        addr += 0x100;
    case 11:
        addr += 0x100;
    case 3:
        addr += 0x100;
    case 1:
        if (addr >= 0x500)
            addr = 0x4FF;
        D_8009CBDC.banks[addr] = value;
        break;
    case 5:
        if (addr >= 0x100)
            addr = 0xFF;
        D_80075E24[addr] = value;
        break;
    }
    D_800831FC[D_800722C4] += 7;
    return 0;
}

int field_op_getx(void)
{
    unsigned char bank;
    short addr;
    unsigned char value;

#ifdef NATIVE
    value = 0; /* a bank outside 1, 3, 5, 11, 13, 15 leaves it unset in the game */
#endif
    if (D_8009D820 & 3)
        field_trace_op("getx", 6);
    bank = SCRIPT[1] >> 4;
    addr = field_get_word(2, 3) + SCRIPT[3];
    switch (bank) {
    case 15:
        addr += 0x100;
    case 13:
        addr += 0x100;
    case 11:
        addr += 0x100;
    case 3:
        addr += 0x100;
    case 1:
        if (addr >= 0x500)
            addr = 0x4FF;
        value = D_8009CBDC.banks[addr];
        break;
    case 5:
        if (addr >= 0x100)
            addr = 0xFF;
        value = D_80075E24[addr];
        break;
    }
    field_set_byte(4, 5, value);
    D_800831FC[D_800722C4] += 7;
    return 0;
}

int field_op_srchx(void)
{
    unsigned char bank;
    short first, last, i;
    unsigned char value;

    if (D_8009D820 & 3)
        field_trace_op("srchx", 8);
    bank = SCRIPT[1] >> 4;
    first = field_get_word(2, 5) + SCRIPT[4];
    last = field_get_word(3, 7) + SCRIPT[4];
    value = field_get_byte(4, 9);
    switch (bank) {
    case 15:
        first += 0x100;
        last += 0x100;
    case 13:
        first += 0x100;
        last += 0x100;
    case 11:
        first += 0x100;
        last += 0x100;
    case 3:
        first += 0x100;
        last += 0x100;
    case 1:
        if (first >= 0x500)
            first = 0x4FF;
        if (last >= 0x500)
            last = 0x4FF;
        for (i = first; i <= last; i++) {
            if (D_8009CBDC.banks[i] == value) {
                field_set_word(6, 10, i);
                goto done;
            }
        }
        break;
    case 5:
        if (first >= 0x100)
            first = 0xFF;
        if (last >= 0x100)
            last = 0xFF;
        for (i = first; i <= last; i++) {
            if (D_80075E24[i] == value) {
                field_set_word(6, 10, i);
                goto done;
            }
        }
        break;
    }
    field_set_word(6, 10, -1);
done:
    D_800831FC[D_800722C4] += 11;
    return 0;
}

int field_op_biton(void)
{
    int bits;

    if (D_8009D820 & 3)
        field_trace_op("biton", 3);
    bits = field_get_byte(1, 2) | 1 << field_get_byte(2, 3);
    field_set_byte(1, 2, bits);
    D_800831FC[D_800722C4] += 4;
    return 0;
}

int field_op_bitof(void)
{
    int bits;

    if (D_8009D820 & 3)
        field_trace_op("bitof", 3);
    bits = field_get_byte(1, 2) & ~(1 << field_get_byte(2, 3));
    field_set_byte(1, 2, bits);
    D_800831FC[D_800722C4] += 4;
    return 0;
}

int field_op_bitxr(void)
{
    int bits;

    if (D_8009D820 & 3)
        field_trace_op("bitxr", 3);
    bits = field_get_byte(1, 2) ^ 1 << field_get_byte(2, 3);
    field_set_byte(1, 2, bits);
    D_800831FC[D_800722C4] += 4;
    return 0;
}

#ifdef NON_MATCHING
/* GCC computes the slot's offset (count * 24) before the first value from the script, where the game reads the value
 * first, so the registers differ; the `return 0` lands after the count++ store. */
int field_op_line(void)
{
    if (D_8009D820 & 3)
        field_trace_op("line", 8);
    if (D_80095D84 < 32) {
        D_8007078C[D_800722C4] = D_80095D84;
        D_8007E7AC[D_80095D84].line.x0 = SCRIPT[1] | SCRIPT[2] << 8;
        D_8007E7AC[D_80095D84].line.y0 = SCRIPT[3] | SCRIPT[4] << 8;
        D_8007E7AC[D_80095D84].line.z0 = SCRIPT[5] | SCRIPT[6] << 8;
        D_8007E7AC[D_80095D84].line.x1 = SCRIPT[7] | SCRIPT[8] << 8;
        D_8007E7AC[D_80095D84].line.y1 = SCRIPT[9] | SCRIPT[10] << 8;
        D_8007E7AC[D_80095D84].line.z1 = SCRIPT[11] | SCRIPT[12] << 8;
        D_8007E7AC[D_80095D84].on = 1;
        D_8007E7AC[D_80095D84].entity = D_800722C4;
        D_80095D84++;
        D_800831FC[D_800722C4] += 13;
    } else {
        field_debug_message("many lineobj!");
        D_800831FC[D_800722C4] += 13;
    }
    return 0;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_op_line);
#endif

int field_op_sline(void)
{
    unsigned char line;

    if (D_8009D820 & 3)
        field_trace_op("sline", 8);
    line = D_8007078C[D_800722C4];
    D_8007E7AC[line].line.x0 = field_get_word(1, 4);
    D_8007E7AC[line].line.y0 = field_get_word(2, 6);
    D_8007E7AC[line].line.z0 = field_get_word(3, 8);
    D_8007E7AC[line].line.x1 = field_get_word(4, 10);
    D_8007E7AC[line].line.y1 = field_get_word(5, 12);
    D_8007E7AC[line].line.z1 = field_get_word(6, 14);
    D_800831FC[D_800722C4] += 16;
    return 0;
}

int field_op_linon(void)
{
    if (D_8009D820 & 3)
        field_trace_op("linon", 1);
    D_8007E7AC[D_8007078C[D_800722C4]].on = SCRIPT[1];
    if (SCRIPT[1] == 0)
        D_8007E7AC[D_8007078C[D_800722C4]].inside = 0;
    D_800831FC[D_800722C4] += 2;
    return 0;
}

int field_op_slip(void)
{
    if (D_8009D820 & 3)
        field_trace_op("slip", 1);
    D_8007E7AC[D_8007078C[D_800722C4]].solid = SCRIPT[1];
    D_800831FC[D_800722C4] += 2;
    return 0;
}

int field_op_if(void)
{
    if (D_8009D820 & 3)
        field_trace_op("if", 5);
    if (field_compare_byte()) {
        if (D_8009D820 & 3)
            field_trace_value("if=true", 0, 0);
        D_800831FC[D_800722C4] += 6;
    } else {
        if (D_8009D820 & 3)
            field_trace_value("if=false", 0, 0);
        D_800831FC[D_800722C4] += SCRIPT[5] + 5;
    }
    return 0;
}

int field_op_lif(void)
{
    if (D_8009D820 & 3)
        field_trace_op("lif", 6);
    if (field_compare_byte()) {
        if (D_8009D820 & 3)
            field_trace_value("lif=true", 0, 0);
        D_800831FC[D_800722C4] += 7;
    } else {
        if (D_8009D820 & 3)
            field_trace_value("lif=false", 0, 0);
        D_800831FC[D_800722C4] += (SCRIPT[5] | SCRIPT[6] << 8) + 5;
    }
    return 0;
}

static const char D_800A0674[] = "ope err=";

#ifndef NATIVE
static const char D_800A0680[] = ""; /* padding before the jump tables */
#endif

int field_compare_byte(void)
{
    unsigned char result;

#ifdef NATIVE
    result = 0; /* an unknown operator returns whatever the register held in the game; the PC returns false */
#endif
    switch (SCRIPT[4]) {
    case 0:
        result = field_get_byte(1, 2) == field_get_byte(2, 3);
        break;
    case 1:
        result = field_get_byte(1, 2) != field_get_byte(2, 3);
        break;
    case 2:
        result = field_get_byte(1, 2) > field_get_byte(2, 3);
        break;
    case 3:
        result = field_get_byte(1, 2) < field_get_byte(2, 3);
        break;
    case 4:
        result = field_get_byte(1, 2) >= field_get_byte(2, 3);
        break;
    case 5:
        result = field_get_byte(1, 2) <= field_get_byte(2, 3);
        break;
    case 6:
        result = field_get_byte(1, 2) & field_get_byte(2, 3);
        break;
    case 7:
        result = field_get_byte(1, 2) ^ field_get_byte(2, 3);
        break;
    case 8:
        result = field_get_byte(1, 2) | field_get_byte(2, 3);
        break;
    case 9:
        result = field_get_byte(1, 2) & 1 << field_get_byte(2, 3);
        break;
    case 10:
        result = field_get_byte(1, 2) & 1 << field_get_byte(2, 3);
        result = result == 0;
        break;
    default:
        if (D_8009D820 & 3)
            field_trace_value((char *)D_800A0674, SCRIPT[4], 2);
        break;
    }
    return result;
}

int field_op_if2(void)
{
    if (D_8009D820 & 3)
        field_trace_op((char *)D_800A06B0, 7);
    if (field_compare_word()) {
        if (D_8009D820 & 3)
            field_trace_value((char *)D_800A06B4, 0, 0);
        D_800831FC[D_800722C4] += 8;
    } else {
        if (D_8009D820 & 3)
            field_trace_value((char *)D_800A06C0, 0, 0);
        D_800831FC[D_800722C4] += SCRIPT[7] + 7;
    }
    return 0;
}

int field_op_lif2(void)
{
    if (D_8009D820 & 3)
        field_trace_op((char *)D_800A06CC, 8);
    if (field_compare_word()) {
        if (D_8009D820 & 3)
            field_trace_value((char *)D_800A06D4, 0, 0);
        D_800831FC[D_800722C4] += 9;
    } else {
        if (D_8009D820 & 3)
            field_trace_value((char *)D_800A06E0, 0, 0);
        D_800831FC[D_800722C4] += (SCRIPT[7] | SCRIPT[8] << 8) + 7;
    }
    return 0;
}

static const char D_800A06B0[] = "if2";

static const char D_800A06B4[] = "if2=true";

static const char D_800A06C0[] = "if2=false";

static const char D_800A06CC[] = "lif2";

static const char D_800A06D4[] = "lif2=true";

static const char D_800A06E0[] = "lif2=false";

int field_compare_word(void)
{
    unsigned char result;

#ifdef NATIVE
    result = 0; /* an unknown operator returns whatever the register held in the game; the PC returns false */
#endif
    switch (SCRIPT[6]) {
    case 0:
        result = field_get_word(1, 2) == field_get_word(2, 4);
        break;
    case 1:
        result = field_get_word(1, 2) != field_get_word(2, 4);
        break;
    case 2:
        result = field_get_word(1, 2) > field_get_word(2, 4);
        break;
    case 3:
        result = field_get_word(1, 2) < field_get_word(2, 4);
        break;
    case 4:
        result = field_get_word(1, 2) >= field_get_word(2, 4);
        break;
    case 5:
        result = field_get_word(1, 2) <= field_get_word(2, 4);
        break;
    case 6:
        result = field_get_word(1, 2) & field_get_word(2, 4);
        break;
    case 7:
        result = field_get_word(1, 2) ^ field_get_word(2, 4);
        break;
    case 8:
        result = field_get_word(1, 2) | field_get_word(2, 4);
        break;
    case 9:
        result = field_get_word(1, 2) & 1 << field_get_word(2, 4);
        break;
    case 10:
        result = field_get_word(1, 2) & 1 << field_get_word(2, 4);
        result = result == 0;
        break;
    default:
        if (D_8009D820 & 3)
            field_trace_value((char *)D_800A0674, SCRIPT[6], 2);
        break;
    }
    return result;
}

int field_op_if2u(void)
{
    if (D_8009D820 & 3)
        field_trace_op((char *)D_800A06B0, 7);
    if (field_compare_u16()) {
        if (D_8009D820 & 3)
            field_trace_value((char *)D_800A06B4, 0, 0);
        D_800831FC[D_800722C4] += 8;
    } else {
        if (D_8009D820 & 3)
            field_trace_value((char *)D_800A06C0, 0, 0);
        D_800831FC[D_800722C4] += SCRIPT[7] + 7;
    }
    return 0;
}

int field_op_lif2u(void)
{
    if (D_8009D820 & 3)
        field_trace_op((char *)D_800A06CC, 8);
    if (field_compare_u16()) {
        if (D_8009D820 & 3)
            field_trace_value((char *)D_800A06D4, 0, 0);
        D_800831FC[D_800722C4] += 9;
    } else {
        if (D_8009D820 & 3)
            field_trace_value((char *)D_800A06E0, 0, 0);
        D_800831FC[D_800722C4] += (SCRIPT[7] | SCRIPT[8] << 8) + 7;
    }
    return 0;
}

/* The compare of the if family's u16 forms: operand 2 (bank 1) against operand 4 (bank 2) by the operator at 6. */
int field_compare_u16(void)
{
    unsigned char result;

#ifdef NATIVE
    result = 0; /* an unknown operator returns whatever the register held in the game; the PC returns false */
#endif
    switch (OP(6)) {
    case 0:
        result = (unsigned short)field_get_word(1, 2) == (unsigned short)field_get_word(2, 4);
        break;
    case 1:
        result = (unsigned short)field_get_word(1, 2) != (unsigned short)field_get_word(2, 4);
        break;
    case 2:
        result = (unsigned short)field_get_word(1, 2) > (unsigned short)field_get_word(2, 4);
        break;
    case 3:
        result = (unsigned short)field_get_word(1, 2) < (unsigned short)field_get_word(2, 4);
        break;
    case 4:
        result = (unsigned short)field_get_word(1, 2) >= (unsigned short)field_get_word(2, 4);
        break;
    case 5:
        result = (unsigned short)field_get_word(1, 2) <= (unsigned short)field_get_word(2, 4);
        break;
    case 6:
        result = (unsigned short)field_get_word(1, 2) & (unsigned short)field_get_word(2, 4);
        break;
    case 7:
        result = (unsigned short)field_get_word(1, 2) ^ (unsigned short)field_get_word(2, 4);
        break;
    case 8:
        result = (unsigned short)field_get_word(1, 2) | (unsigned short)field_get_word(2, 4);
        break;
    case 9:
        result = field_get_word(1, 2) & 1 << field_get_word(2, 4);
        break;
    case 10:
        result = field_get_word(1, 2) & 1 << field_get_word(2, 4);
        result = !result;
        break;
    default:
        /* result is left unset, as the game does */
        if (D_8009D820 & 3)
            field_trace_value(D_800A0674, OP(6), 2);
    }
    return result;
}

int field_op_key_held(void)
{
    TRACE("key!", 3);
    return field_key_jump(!(OP(2) & 2) ? D_8009C6E0->keys[0] : D_8009C6E0->keys_alt[0]);
}

int field_op_keyon(void)
{
    TRACE("keyon", 3);
    return field_key_jump(!(OP(2) & 2) ? D_8009C6E0->keys[2] : D_8009C6E0->keys_alt[2]);
}

int field_op_keyof(void)
{
    TRACE("keyof", 3);
    return field_key_jump(!(OP(2) & 2) ? D_8009C6E0->keys[3] : D_8009C6E0->keys_alt[3]);
}

/* key!, keyon, keyof: skip the jump when any button of the operand's mask is in keys. */
int field_key_jump(unsigned short keys)
{
    unsigned short mask = OP(1);
    mask |= OP(2) << 8;

    if (D_8009D820 & 3) {
        field_trace_value("key now=", keys, 4);
        field_trace_value("key chk=", mask, 4);
    }
    if (keys & mask) {
        if (D_8009D820 & 3)
            field_trace_value("key=true", 0, 0);
        SCRIPT_POS += 4;
    } else {
        if (D_8009D820 & 3)
            field_trace_value("key=false", 0, 0);
        SCRIPT_POS += OP(3) + 3;
    }
    return 0;
}

int field_op_req(void)
{
    TRACE("req", 2);
    return field_request_script(1, OP(1), OP(2) >> 5, OP(2) & 0x1F);
}

int field_op_reqsw(void)
{
    TRACE("reqsw", 2);
    return field_request_script(2, OP(1), OP(2) >> 5, OP(2) & 0x1F);
}

int field_op_reqew(void)
{
    TRACE("reqew", 2);
    return field_request_script(3, OP(1), OP(2) >> 5, OP(2) & 0x1F);
}

int field_op_preq(void)
{
    unsigned char entity;

    TRACE("preq", 2);
    entity = D_8009CBDC.banks[0x109 + OP(1)];
    if (entity == 0xFF)
        entity = 0xFF;
    else
        entity = D_8009AD30[entity];
    return field_request_script(1, entity, OP(2) >> 5, OP(2) & 0x1F);
}

int field_op_prqsw(void)
{
    unsigned char entity;

    TRACE("prqsw", 2);
    entity = D_8009CBDC.banks[0x109 + OP(1)];
    if (entity == 0xFF)
        entity = 0xFF;
    else
        entity = D_8009AD30[entity];
    return field_request_script(2, entity, OP(2) >> 5, OP(2) & 0x1F);
}

int field_op_prqew(void)
{
    unsigned char entity;

    TRACE("prqew", 2);
    entity = D_8009CBDC.banks[0x109 + OP(1)];
    if (entity == 0xFF)
        entity = 0xFF;
    else
        entity = D_8009AD30[entity];
    return field_request_script(3, entity, OP(2) >> 5, OP(2) & 0x1F);
}

/* req, reqsw, reqew and the p forms: run the entity's script slot at the priority. wait: 1 give up if busy, 2 wait
 * to place it, 3 wait for it to end too. 0 to advance, 1 to run the op again. */
#ifdef NON_MATCHING
/* The second byte of the script-offset read adds the base after (e*64 + count*8) in the game, and case 3's constant 1
 * shares v0 with the return here. */
int field_request_script(wait, entity, priority, slot)
short wait;
unsigned char entity;
unsigned char priority;
unsigned char slot;
{
    short music;

    if (entity == 0xFF) {
        if (D_8009D820 & 3)
            field_trace_value("rqew=no one", 0, 0);
        SCRIPT_POS += 3;
        return 0;
    }
    if (D_8009D820 & 3) {
        field_strcpy(D_800E4288, "rq=");
        field_strcat(D_800E4288, (char *)&D_8009C6DC[entity * 8 + 0x20]);
        field_strcat(D_800E4288, D_800A02B8);
        field_trace_value(D_800E4288, slot, 2);
    }
    switch (wait) {
    case 1:
    case 2:
        break;
    case 3:
        if (D_80071A88[entity][priority] == D_800722C4) {
            switch (D_800833F8[entity][priority]) {
            case 1:
                if (D_8009D820 & 3)
                    field_trace_value("rqew=wait", 0, 0);
                return 1;
            case 2:
                if (D_8009D820 & 3)
                    field_trace_value("rqew=end", 0, 0);
                D_800833F8[entity][priority] = 0;
                D_80071A88[entity][priority] = 0xFF;
                SCRIPT_POS += 3;
                return 0;
            }
        }
    }
    if (D_8009A1C4[entity] == priority) {
        switch (wait) {
        case 1:
            goto skip;
        case 2:
        case 3:
            if (D_8009D820 & 3)
                field_trace_value("rqw=busy", 0, 0);
        }
        return 1;
    }
    if (D_8009A1C4[entity] < priority) {
        /* something more urgent runs: queue it at its level */
        if (D_80071748[entity][priority]) {
            switch (wait) {
            case 1:
            skip:
                SCRIPT_POS += 3;
                if (D_8009D820 & 3)
                    field_trace_value("rq=skip", 0, 0);
                return 0;
            case 2:
            case 3:
                if (D_8009D820 & 3)
                    field_trace_value("rqw=busy", 0, 0);
            }
            return 1;
        }
        music = *(unsigned short *)(D_8009C6DC + 6) * 4;
        D_80071748[entity][priority] = D_8009C6DC[D_8009C6DC[2] * 8 + entity * 64 + slot * 2 + music + 0x20];
        D_80071748[entity][priority] |= *(D_8009C6DC + entity * 64 + D_8009C6DC[2] * 8 + slot * 2 + music + 0x21) << 8;
        if (D_8009D820 & 3)
            field_trace_value("rq=send", 0, 0);
        switch (wait) {
        case 1:
        case 2:
            SCRIPT_POS += 3;
            return 0;
        case 3:
            D_80071A88[entity][priority] = D_800722C4;
            D_800833F8[entity][priority] = 1;
        }
        return 1;
    }
    /* less urgent runs: save its place and start this one */
    if (!D_800833F8[entity][priority]) {
        D_801142D4[entity][priority] = slot;
        D_80071748[entity][D_8009A1C4[entity]] = D_800831FC[entity];
        music = *(unsigned short *)(D_8009C6DC + 6) * 4;
        D_800831FC[entity] = D_8009C6DC[D_8009C6DC[2] * 8 + entity * 64 + slot * 2 + music + 0x20];
        D_800831FC[entity] |= *(D_8009C6DC + entity * 64 + D_8009C6DC[2] * 8 + slot * 2 + music + 0x21) << 8;
        D_8009A1C4[entity] = priority;
        if (D_8007EB98[entity] != 0xFF)
            D_8009C544[D_8007EB98[entity]].move_mode = 0;
        D_800716DC[entity] = 0;
        if (D_8009D820 & 3)
            field_trace_value("rq=send", 0, 0);
        switch (wait) {
        case 1:
        case 2:
            SCRIPT_POS += 3;
            return 0;
        case 3:
            D_80071A88[entity][priority] = D_800722C4;
            D_800833F8[entity][priority] = 1;
        }
        return 1;
    }
    if (D_8009D820 & 3)
        field_trace_value("rqw=busy*", 0, 0);
    return 1;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_request_script);
#endif

#ifdef NON_MATCHING
/* The game reloads the entity and the level between the level < 7 test and the ++ in the fall-back loop; GCC keeps
 * them. */
int field_op_ret(void)
{
    TRACE("ret", 0);
    if (D_8009A1C4[D_800722C4] >= 7)
        return 1;
    if (D_800833F8[D_800722C4][D_8009A1C4[D_800722C4]] == 1)
        D_800833F8[D_800722C4][D_8009A1C4[D_800722C4]] = 2;
    /* fall back to the next level that has a script */
    for (D_8009A1C4[D_800722C4]++; !(SCRIPT_POS = D_80071748[D_800722C4][D_8009A1C4[D_800722C4]]); D_8009A1C4[D_800722C4]++) {
        if (D_8009A1C4[D_800722C4] >= 7)
            break;
    }
    D_80071748[D_800722C4][D_8009A1C4[D_800722C4]] = 0;
    if (D_8009D820 & 3)
        field_trace_value(D_800A0810, D_8009A1C4[D_800722C4], 2);
    return 0;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_op_ret);
#endif

#if !defined(NATIVE) || defined(NON_MATCHING)
static const char D_800A0810[] = "ret=";
#endif

#ifdef NON_MATCHING
/* The slot gets the second OP(1) load (a double andi) in the game, and the second byte of the script-offset read is
 * summed in another order. */
int field_op_retto(void)
{
    unsigned char *state;
    int priority;
    unsigned char slot;
    short music;

    TRACE("retto", 1);
    priority = OP(1) >> 5;
    slot = OP(1) & 0x1F;
    /* end every level more urgent than the one to return to */
    while (D_8009A1C4[D_800722C4] < priority - 1) {
        if (D_8009A1C4[D_800722C4] >= 7)
            break;
        state = &D_800833F8[D_800722C4][D_8009A1C4[D_800722C4]];
        if (*state == 1)
            *state = 2;
        D_8009A1C4[D_800722C4]++;
        D_80071748[D_800722C4][D_8009A1C4[D_800722C4]] = 0;
    }
    D_801142D4[D_800722C4][priority] = slot;
    music = *(unsigned short *)(D_8009C6DC + 6) * 4;
    SCRIPT_POS = D_8009C6DC[D_8009C6DC[2] * 8 + D_800722C4 * 64 + slot * 2 + music + 0x20];
    SCRIPT_POS |= *(D_8009C6DC + D_800722C4 * 64 + D_8009C6DC[2] * 8 + slot * 2 + music + 0x21) << 8;
    D_8009A1C4[D_800722C4] = priority;
    if (D_8009D820 & 3)
        field_trace_value(D_800A0810, D_8009A1C4[D_800722C4], 2);
    return 0;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_op_retto);
#endif

int field_op_back(void)
{
    TRACE("back", 1);
    SCRIPT_POS -= OP(1);
    return 1;
}

int field_op_lback(void)
{
    TRACE("lback", 2);
    SCRIPT_POS -= OP(1) | OP(2) << 8;
    return 1;
}

int field_op_skip(void)
{
    TRACE("skip", 1);
    SCRIPT_POS += OP(1) + 1;
    return 0;
}

int field_op_lskip(void)
{
    unsigned short n;

    TRACE("lskip", 2);
    n = OP(1) | OP(2) << 8;
    SCRIPT_POS += n + 1;
    return 0;
}

int field_op_mjump(void)
{
    TRACE("mjump", 8);
    switch (D_8009C6E0->request) {
    case 0:
        D_8009C6E0->request = 1;
        D_8009C6E0->result = 0;
        D_8009C6E0->map = OP(1);
        D_8009C6E0->map |= OP(2) << 8;
        D_8009C6E0->arrival_x = OP(3);
        D_8009C6E0->arrival_x |= OP(4) << 8;
        D_8009C6E0->arrival_y = OP(5);
        D_8009C6E0->arrival_y |= OP(6) << 8;
        D_8009C6E0->arrival_triangle = OP(7);
        D_8009C6E0->arrival_triangle |= OP(8) << 8;
        D_8009C6E0->arrival_facing = OP(9);
        return 1;
    case 1:
        if (D_8009C6E0->result == 2) {
            SCRIPT_POS += 10;
            D_8009C6E0->request = 0;
            return 0;
        }
    }
    if (D_8009D820 & 3)
        field_trace_value(D_800A0848, D_8009C6E0->request, 2);
    return 1;
}

int field_op_pmjmp(void)
{
    TRACE(D_800A0854, 8);
    D_80095DD0 = OP(1);
    D_80095DD0 |= OP(2) << 8;
    SCRIPT_POS += 3;
    return 0;
}

int field_op_pmjmp_wait(void)
{
    TRACE(D_800A0854, 8);
    if (D_800965E8 != 2)
        return 1;
    SCRIPT_POS += 1;
    return 0;
}

static const char D_800A0848[] = "evt cmd=";

static const char D_800A0854[] = "pmjmp";

int field_op_mgame(void)
{
    TRACE("mgame", 8);
    switch (D_8009C6E0->request) {
    case 0:
        D_8009C6E0->request = 0xC;
        D_8009C6E0->result = 0;
        D_8009C6E0->map = OP(1);
        D_8009C6E0->map |= OP(2) << 8;
        D_8009C6E0->arrival_x = OP(3);
        D_8009C6E0->arrival_x |= OP(4) << 8;
        D_8009C6E0->arrival_y = OP(5);
        D_8009C6E0->arrival_y |= OP(6) << 8;
        D_8009C6E0->arrival_triangle = OP(7);
        D_8009C6E0->arrival_triangle |= OP(8) << 8;
        D_8009C6E0->arrival_facing = OP(9);
        D_8009C6E0->bg_groups[0] = OP(10);
        return 1;
    case 0xC:
        if (D_8009C6E0->result == 2) {
            SCRIPT_POS += 11;
            D_8009C6E0->request = 0;
            return 0;
        }
    }
    return 1;
}

int field_op_batle(void)
{
    TRACE("batle", 3);
    switch (D_8009C6E0->request) {
    case 0:
        field_windows_clear();
        D_8009C6E0->request = 2;
        D_8009C6E0->map = field_get_word(2, 2);
        D_8007EBE0 = 1;
        D_8009C6E0->result = 0;
        return 1;
    case 2:
        if (D_8009C6E0->result == 2) {
            SCRIPT_POS += 4;
            D_8009C6E0->request = 0;
            D_8009C6E0->result = 0;
            return 0;
        }
    }
    return 1;
}

void field_clear_sound_request(void)
{
    int i;
    SoundCommand *r = &snd_request;

    r->id = 0;
    for (i = 5; i >= 0; i--)
        r->arg[i] = 0;
}

int field_op_akao(void)
{
    TRACE("akao", 3);
    field_clear_sound_request();
    snd_request.id = OP(4);
    snd_request.arg[0] = field_get_byte(1, 5);
    snd_request.arg[1] = field_get_word(2, 6);
    snd_request.arg[2] = field_get_word(3, 8);
    snd_request.arg[3] = field_get_word(4, 10);
    snd_request.arg[4] = field_get_word(6, 12);
    snd_submit_request();
    SCRIPT_POS += 14;
    return 0;
}

int field_op_akao2(void)
{
    TRACE("akao2", 3);
    field_clear_sound_request();
    snd_request.id = OP(4);
    snd_request.arg[0] = field_get_word(1, 5);
    snd_request.arg[1] = field_get_word(2, 7);
    snd_request.arg[2] = field_get_word(3, 9);
    snd_request.arg[3] = field_get_word(4, 11);
    snd_request.arg[4] = field_get_word(6, 13);
    snd_submit_request();
    SCRIPT_POS += 15;
    return 0;
}

int field_op_se(void)
{
    TRACE("se", 3);
    field_clear_sound_request();
    snd_request.id = 0x20;
    snd_request.arg[0] = field_get_byte(2, 4);
    snd_request.arg[1] = field_get_word(1, 2);
    snd_submit_request();
    SCRIPT_POS += 5;
    return 0;
}

int field_op_music(void)
{
    TRACE("music", 1);
    field_clear_sound_request();
    snd_request.id = 0x10;
    return field_send_music();
}

int field_op_musvt(void)
{
    TRACE("musvt", 1);
    field_clear_sound_request();
    snd_request.id = 0x14;
    return field_send_music();
}

int field_op_musvm(void)
{
    TRACE("musvm", 1);
    field_clear_sound_request();
    snd_request.id = 0x15;
    return field_send_music();
}

int field_op_cmusc(void)
{
    int done;

    TRACE("cmusc", 5);
    field_clear_sound_request();
    snd_request.id = OP(3);
    snd_request.arg[1] = field_get_word(3, 4);
    snd_request.arg[2] = field_get_word(4, 6);
    done = field_send_music();
    SCRIPT_POS += 6;
    return done;
}

/* Ask for the music block the operand names, unless the music is held. */
int field_send_music(void)
{
    unsigned char n;

    if (!D_800716D4) {
        n = OP(1);
        if (D_8009D820 & 3)
            field_trace_value("music=", n, 2);
        D_8009C6E0->music = (unsigned char *)(snd_request.arg[0] = (long)(field_music_offset(n) + D_8009C6DC));
        snd_submit_request();
    }
    SCRIPT_POS += 2;
    return 0;
}

#ifdef NON_MATCHING
/* The registers of the first two byte loads swap. */
unsigned int field_music_offset(short n)
{
    unsigned char *p = &D_8009C6DC[n * 4 + D_8009C6DC[2] * 8];

    return p[0x21] << 8 | p[0x20] | p[0x22] << 16 | p[0x23] << 24;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_music_offset);
#endif

int field_op_bmusc(void)
{
    unsigned char n;

    TRACE("bmusc", 1);
    if (!D_800716D4) {
        n = OP(1);
        if (D_8009D820 & 3)
            field_trace_value(D_800A08B0, n, 2);
        D_8009C6E0->battle_music = field_music_offset(n) + D_8009C6DC;
    } else
        D_8009C6E0->battle_music = 0;
    SCRIPT_POS += 2;
    return 0;
}

static const char D_800A08B0[] = "bmusic=";

int field_op_fmusc(void)
{
    unsigned char n;

    TRACE("fmusc", 1);
    if (!D_800716D4) {
        n = OP(1);
        if (D_8009D820 & 3)
            field_trace_value(D_800A08B0, n, 2);
        D_8009C6E0->music = field_music_offset(n) + D_8009C6DC;
    } else
        D_8009C6E0->music = 0;
    SCRIPT_POS += 2;
    return 0;
}

int field_op_tutor(void)
{
    unsigned char n;

    TRACE("tutor", 1);
    if (D_8009C6E0->request == 0) {
        D_8009C6E0->request = 9;
        D_8007EBE0 = 1;
        D_8009C6E0->map = 1;
        D_8009C6E0->result = 0;
        n = OP(1);
        if (D_8009D820 & 3)
            field_trace_value("data=", n, 2);
        D_800E48E0 = field_music_offset(n) + D_8009C6DC;
        return 1;
    } else if (D_8009C6E0->request == 9) {
        if (D_8009D820 & 3)
            field_trace_value(D_800A08D0, D_8009C6E0->result, 2);
        if (D_8009C6E0->result == 2) {
            D_8009C6E0->request = 0;
            D_8009C6E0->result = 0;
            SCRIPT_POS += 2;
            return 0;
        }
    }
    return 1;
}

static const char D_800A08D0[] = "evt result=";

int field_op_mulck(void)
{
    TRACE("mulck", 1);
    D_800716D4 = OP(1);
    SCRIPT_POS += 2;
    return 0;
}

int field_op_bgmovie(void)
{
    TRACE("bgmovie", 1);
    D_8009C6E0->bg_movie = OP(1);
    SCRIPT_POS += 2;
    return 0;
}

int field_op_scrlo(void)
{
    TRACE("scrlo", 1);
    D_8009C6E0->scroll_off = OP(1);
    SCRIPT_POS += 2;
    return 0;
}

int field_op_dskcg(void)
{
    TRACE("dskcg", 1);
    switch (D_8009C6E0->request) {
    case 0:
        D_8009C6E0->request = 0xD;
        D_8009CBDC.banks[0x300] = OP(1);
        return 1;
    case 0xD:
        if (D_8009C6E0->result == 2) {
            D_8009C6E0->request = 0;
            SCRIPT_POS += 2;
            return 0;
        }
    }
    return 1;
}

int field_op_uc(void)
{
    TRACE("uc", 1);
    D_80081DC4 = D_8009C6E0->player_locked = OP(1);
    if (!D_80081DC4)
        D_800756E8[D_8009C6E0->player] = 0;
    SCRIPT_POS += 2;
    return 0;
}

int field_op_btlon(void)
{
    TRACE("btlon", 1);
    D_8009C6E0->battle_off = OP(1);
    SCRIPT_POS += 2;
    return 0;
}

int field_op_mpdsp(void)
{
    TRACE("mpdsp", 1);
    D_8009C6E0->map_shown = OP(1);
    SCRIPT_POS += 2;
    return 0;
}

int field_op_mvcam(void)
{
    TRACE("mvcam", 1);
    D_8009C6E0->move_cam = OP(1);
    SCRIPT_POS += 2;
    return 0;
}

int field_op_gmovr(void)
{
    TRACE("gmovr", 0);
    D_8009C6E0->request = 0x1A;
    D_8009C6E0->result = 0;
    return 1;
}

int field_op_cc(void)
{
    TRACE("cc", 1);
    if (D_8007EB98[OP(1)] != 0xFF)
        D_8009C6E0->player = D_8007EB98[OP(1)];
    SCRIPT_POS += 2;
    return 0;
}

int field_op_char(void)
{
    TRACE("char", 1);
    D_8007EB98[D_800722C4] = D_8009C6C4++;
    D_8009C544[D_8007EB98[D_800722C4]].character = OP(1);
    D_8009C544[D_8007EB98[D_800722C4]].visible = 1;
    D_8009C544[D_8007EB98[D_800722C4]].entity = D_800722C4;
    SCRIPT_POS += 2;
    return 0;
}

int field_op_dfanm(void)
{
    TRACE("dfanm", 2);
    if (D_8007EB98[D_800722C4] != 0xFF) {
        D_8008325C[D_8007EB98[D_800722C4]] = OP(1);
        D_80082248[D_8007EB98[D_800722C4]] = D_8009D828[D_8007EB98[D_800722C4]] / OP(2);
        if (D_800756E8[D_8007EB98[D_800722C4]] == 3)
            D_800756E8[D_8007EB98[D_800722C4]] = 0;
    }
    SCRIPT_POS += 3;
    return 1;
}

int field_op_ccanm(void)
{
    TRACE("ccanm", 3);
    switch (OP(3)) {
    case 0:
        D_8009C6E0->player_anim[0] = OP(1);
        break;
    case 1:
        D_8009C6E0->player_anim[1] = OP(1);
        break;
    case 2:
        D_8009C6E0->player_anim[2] = OP(1);
        break;
    }
    SCRIPT_POS += 4;
    return 0;
}

void field_start_anim(void)
{
    Figure *file;
    unsigned char *anims;

    D_8009C544[D_8007EB98[D_800722C4]].anim = OP(1);
    D_8009C544[D_8007EB98[D_800722C4]].anim_speed = D_8009D828[D_8007EB98[D_800722C4]] / OP(2);
    D_8009C544[D_8007EB98[D_800722C4]].frame = 0;
    file = &D_8004A62C->figures[D_8008357C[D_8007EB98[D_800722C4]].slot];
    anims = (unsigned char *)(file->anims + file->base);
    D_8009C544[D_8007EB98[D_800722C4]].last_frame = *(unsigned short *)(anims + D_80074EA4[D_8007EB98[D_800722C4]].anim * 16) - 1;
}

int field_op_anime(void)
{
    TRACE("anime", 2);
    if (D_8007EB98[D_800722C4] == 0xFF) {
        SCRIPT_POS += 3;
        return 0;
    }
    switch (D_800756E8[D_8007EB98[D_800722C4]]) {
    case 0:
    case 1:
    case 3:
        field_start_anim();
        if (D_8009A058 == 0xAE) {
            D_800756E8[D_8007EB98[D_800722C4]] = 5;
            SCRIPT_POS += 3;
            return 0;
        }
        D_800756E8[D_8007EB98[D_800722C4]] = 2;
        break;
    case 4:
        D_800756E8[D_8007EB98[D_800722C4]] = 0;
        SCRIPT_POS += 3;
        return 0;
    }
    return 1;
}

int field_op_anim_hold(void)
{
    TRACE("anim!", 2);
    if (D_8007EB98[D_800722C4] == 0xFF) {
        SCRIPT_POS += 3;
        return 0;
    }
    switch (D_800756E8[D_8007EB98[D_800722C4]]) {
    case 0:
    case 1:
    case 3:
        field_start_anim();
        if (D_8009A058 == 0xAF) {
            D_800756E8[D_8007EB98[D_800722C4]] = 6;
            SCRIPT_POS += 3;
            return 0;
        }
        D_800756E8[D_8007EB98[D_800722C4]] = 2;
        break;
    case 4:
        D_800756E8[D_8007EB98[D_800722C4]] = 3;
        SCRIPT_POS += 3;
        return 0;
    }
    return 1;
}

#ifdef NON_MATCHING
/* Register allocation in the file lookup and the min(last) stores only. */
int field_op_canim(void)
{
    short speed;
    short last;
    short frames;
    Figure *file;
    unsigned char *anims;

    TRACE("canim", 4);
    if (D_8007EB98[D_800722C4] == 0xFF) {
        SCRIPT_POS += 5;
        return 0;
    }
    switch (D_800756E8[D_8007EB98[D_800722C4]]) {
    case 0:
    case 1:
    case 3:
        /* the animation, its first and last frame and the speed divisor */
        speed = OP(4);
        D_8009C544[D_8007EB98[D_800722C4]].anim = OP(1);
        D_8009C544[D_8007EB98[D_800722C4]].anim_speed = D_8009D828[D_8007EB98[D_800722C4]] / speed;
        D_8009C544[D_8007EB98[D_800722C4]].frame = OP(2) / speed << 4;
        last = OP(3) / speed;
        file = &D_8004A62C->figures[D_8008357C[D_8007EB98[D_800722C4]].slot];
        anims = file->anims + file->base;
        frames = *(unsigned short *)(anims + D_80074EA4[D_8007EB98[D_800722C4]].anim * 16) - 1;
        if (frames < last)
            D_8009C544[D_8007EB98[D_800722C4]].last_frame = frames;
        else
            D_8009C544[D_8007EB98[D_800722C4]].last_frame = last;
        if (D_8009A058 == 0xB0) {
            D_800756E8[D_8007EB98[D_800722C4]] = 5;
            SCRIPT_POS += 5;
            return 0;
        }
        D_800756E8[D_8007EB98[D_800722C4]] = 2;
        break;
    case 4:
        D_800756E8[D_8007EB98[D_800722C4]] = 0;
        SCRIPT_POS += 5;
        return 0;
    }
    return 1;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_op_canim);
#endif

#ifdef NON_MATCHING
/* Register allocation in the file lookup and the min(last) stores only (as canim). */
int field_op_canm_hold(void)
{
    short speed;
    short last;
    short frames;
    Figure *file;
    unsigned char *anims;

    TRACE("canm!", 4);
    if (D_8007EB98[D_800722C4] == 0xFF) {
        SCRIPT_POS += 5;
        return 0;
    }
    switch (D_800756E8[D_8007EB98[D_800722C4]]) {
    case 0:
    case 1:
    case 3:
        /* the animation, its first and last frame and the speed divisor */
        speed = OP(4);
        D_8009C544[D_8007EB98[D_800722C4]].anim = OP(1);
        D_8009C544[D_8007EB98[D_800722C4]].anim_speed = D_8009D828[D_8007EB98[D_800722C4]] / speed;
        D_8009C544[D_8007EB98[D_800722C4]].frame = OP(2) << 4;
        last = OP(3) / speed;
        file = &D_8004A62C->figures[D_8008357C[D_8007EB98[D_800722C4]].slot];
        anims = file->anims + file->base;
        frames = *(unsigned short *)(anims + D_80074EA4[D_8007EB98[D_800722C4]].anim * 16) - 1;
        if (frames < last)
            D_8009C544[D_8007EB98[D_800722C4]].last_frame = frames;
        else
            D_8009C544[D_8007EB98[D_800722C4]].last_frame = last;
        if (D_8009A058 == 0xB1) {
            D_800756E8[D_8007EB98[D_800722C4]] = 6;
            SCRIPT_POS += 5;
            return 0;
        }
        D_800756E8[D_8007EB98[D_800722C4]] = 2;
        break;
    case 4:
        D_800756E8[D_8007EB98[D_800722C4]] = 3;
        SCRIPT_POS += 5;
        return 0;
    }
    return 1;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_op_canm_hold);
#endif

int field_op_animw(void)
{
    TRACE("animw", 0);
    if (D_8007EB98[D_800722C4] == 0xFF) {
        SCRIPT_POS += 1;
        return 0;
    }
    switch (D_800756E8[D_8007EB98[D_800722C4]]) {
    case 2:
    case 5:
    case 6:
        return 1;
    case 4:
        D_800756E8[D_8007EB98[D_800722C4]] = 0;
    }
    SCRIPT_POS += 1;
    return 0;
}

int field_op_animb(void)
{
    TRACE("animb", 0);
    if (D_8007EB98[D_800722C4] != 0xFF) {
        D_8009C544[D_8007EB98[D_800722C4]].last_frame = (short)D_8009C544[D_8007EB98[D_800722C4]].frame >> 4;
        D_800756E8[D_8007EB98[D_800722C4]] = 3;
    }
    SCRIPT_POS += 1;
    return 0;
}

#ifdef NON_MATCHING
/* Register allocation in the animation-length lookup only. */
int field_op_move(void)
{
    FieldModel *model;
    Figure *file;
    unsigned char *anims;

    TRACE("move", 5);
    if (D_8007EB98[D_800722C4] == 0xFF) {
        SCRIPT_POS += 6;
        return 0;
    }
    D_8009C544[D_8007EB98[D_800722C4]].reach = 0;
    D_8009C544[D_8007EB98[D_800722C4]].keep_facing = 0;
    D_8009C544[D_8007EB98[D_800722C4]].to_x = field_get_word(1, 2) << 12;
    D_8009C544[D_8007EB98[D_800722C4]].to_y = field_get_word(2, 4) << 12;
    model = &D_8009C544[D_8007EB98[D_800722C4]];
    /* walk or run by the model's speed */
    if (D_8009C6E0->scale * 3 < model->speed) {
        if (model->anim != 2) {
            model->anim = 2;
            goto start;
        }
    } else if (model->anim != 1) {
        model->anim = 1;
    start:
        D_8009C544[D_8007EB98[D_800722C4]].anim_speed = 16;
        D_8009C544[D_8007EB98[D_800722C4]].frame = 0;
        file = &D_8004A62C->figures[D_8008357C[D_8007EB98[D_800722C4]].slot];
        anims = file->anims + file->base;
        D_8009C544[D_8007EB98[D_800722C4]].last_frame = *(unsigned short *)(anims + D_80074EA4[D_8007EB98[D_800722C4]].anim * 16) - 1;
    }
    D_800756E8[D_8007EB98[D_800722C4]] = 1;
    if (D_8009C544[D_8007EB98[D_800722C4]].move_mode == 1) {
        switch (D_8009C544[D_8007EB98[D_800722C4]].move_state) {
        case 1:
            return 1;
        case 2:
            D_8009C544[D_8007EB98[D_800722C4]].move_mode = 0;
            D_8009C544[D_8007EB98[D_800722C4]].move_state = 0;
            D_800756E8[D_8007EB98[D_800722C4]] = 0;
            SCRIPT_POS += 6;
            return 0;
        }
    }
    D_8009C544[D_8007EB98[D_800722C4]].move_mode = 1;
    D_8009C544[D_8007EB98[D_800722C4]].move_state = 0;
    return 1;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_op_move);
#endif

int field_op_fmove(void)
{
    TRACE("fmove", 5);
    if (D_8007EB98[D_800722C4] == 0xFF) {
        SCRIPT_POS += 6;
        return 0;
    }
    D_8009C544[D_8007EB98[D_800722C4]].reach = 0;
    D_8009C544[D_8007EB98[D_800722C4]].keep_facing = 0;
    D_8009C544[D_8007EB98[D_800722C4]].to_x = field_get_word(1, 2) << 12;
    D_8009C544[D_8007EB98[D_800722C4]].to_y = field_get_word(2, 4) << 12;
    if (D_8009C544[D_8007EB98[D_800722C4]].move_mode == 1) {
        switch (D_8009C544[D_8007EB98[D_800722C4]].move_state) {
        case 1:
            return 1;
        case 2:
            D_8009C544[D_8007EB98[D_800722C4]].move_mode = 0;
            D_8009C544[D_8007EB98[D_800722C4]].move_state = 0;
            SCRIPT_POS += 6;
            return 0;
        }
    }
    D_8009C544[D_8007EB98[D_800722C4]].move_mode = 1;
    D_8009C544[D_8007EB98[D_800722C4]].move_state = 0;
    return 1;
}

int field_op_cmove(void)
{
    TRACE("cmove", 5);
    if (D_8007EB98[D_800722C4] == 0xFF) {
        SCRIPT_POS += 6;
        return 0;
    }
    D_8009C544[D_8007EB98[D_800722C4]].reach = 0;
    D_8009C544[D_8007EB98[D_800722C4]].keep_facing = 1;
    D_8009C544[D_8007EB98[D_800722C4]].to_x = field_get_word(1, 2) << 12;
    D_8009C544[D_8007EB98[D_800722C4]].to_y = field_get_word(2, 4) << 12;
    if (D_8009C544[D_8007EB98[D_800722C4]].move_mode == 1) {
        switch (D_8009C544[D_8007EB98[D_800722C4]].move_state) {
        case 1:
            return 1;
        case 2:
            D_8009C544[D_8007EB98[D_800722C4]].keep_facing = 0;
            D_8009C544[D_8007EB98[D_800722C4]].move_mode = 0;
            D_8009C544[D_8007EB98[D_800722C4]].move_state = 0;
            SCRIPT_POS += 6;
            return 0;
        }
    }
    D_8009C544[D_8007EB98[D_800722C4]].move_mode = 1;
    D_8009C544[D_8007EB98[D_800722C4]].move_state = 0;
    return 1;
}

int field_op_fcfix(void)
{
    TRACE("fcfix", 1);
    if (D_8007EB98[D_800722C4] != 0xFF)
        D_8009C544[D_8007EB98[D_800722C4]].keep_facing = OP(1);
    SCRIPT_POS += 2;
    return 0;
}

int field_op_jump(void)
{
    TRACE("jump", 8);
    if (D_8007EB98[D_800722C4] == 0xFF) {
        SCRIPT_POS += 11;
        return 0;
    }
    if (D_8009C544[D_8007EB98[D_800722C4]].move_mode == 3) {
        switch (D_8009C544[D_8007EB98[D_800722C4]].move_state) {
        case 1:
            return 1;
        case 2:
            D_8009C544[D_8007EB98[D_800722C4]].move_mode = 0;
            D_8009C544[D_8007EB98[D_800722C4]].move_state = 0;
            SCRIPT_POS += 11;
            return 0;
        }
    }
    D_8009C544[D_8007EB98[D_800722C4]].move_mode = 3;
    D_8009C544[D_8007EB98[D_800722C4]].move_state = 0;
    D_8009C544[D_8007EB98[D_800722C4]].to_x = field_get_word(1, 3) << 12;
    D_8009C544[D_8007EB98[D_800722C4]].to_y = field_get_word(2, 5) << 12;
    D_8009C544[D_8007EB98[D_800722C4]].to_triangle = field_get_word(3, 7);
    D_8009C544[D_8007EB98[D_800722C4]].steps = field_get_word(4, 9);
    return 1;
}

int field_op_lader(void)
{
    FieldModel *m;
    int mv;
    Anim *anims;

    if (D_8009D820 & 3)
        field_trace_op("lader", 8);
    if (D_8007EB98[D_800722C4] == 0xFF) {
        D_800831FC[D_800722C4] += 15;
        return 0;
    }
    m = &D_8009C544[D_8007EB98[D_800722C4]];
    mv = m->move_mode;
    /* lader moves are 4 and 5 */
    if (mv < 6) {
        if (mv >= 4) {
            switch (m->move_state) {
            case 1:
                return 1;
            case 2:
                m->move_mode = 0;
                D_8009C544[D_8007EB98[D_800722C4]].move_state = 0;
                D_800831FC[D_800722C4] += 15;
                return 0;
            }
        }
    }
    switch (OP(11)) {
    case 0:
        D_8009C544[D_8007EB98[D_800722C4]].move_mode = 4;
        D_8009C544[D_8007EB98[D_800722C4]].reach = 0;
        break;
    case 1:
        D_8009C544[D_8007EB98[D_800722C4]].move_mode = 4;
        D_8009C544[D_8007EB98[D_800722C4]].reach = 1;
        break;
    case 2:
        D_8009C544[D_8007EB98[D_800722C4]].move_mode = 5;
        D_8009C544[D_8007EB98[D_800722C4]].reach = 0;
        break;
    case 3:
        D_8009C544[D_8007EB98[D_800722C4]].move_mode = 5;
        D_8009C544[D_8007EB98[D_800722C4]].reach = 1;
        break;
    }
    D_8009C544[D_8007EB98[D_800722C4]].move_state = 0;
    D_8009C544[D_8007EB98[D_800722C4]].to_x = (short)field_get_word(1, 3) << 12;
    D_8009C544[D_8007EB98[D_800722C4]].to_y = (short)field_get_word(2, 5) << 12;
    D_8009C544[D_8007EB98[D_800722C4]].to_z = (short)field_get_word(3, 7) << 12;
    D_8009C544[D_8007EB98[D_800722C4]].to_triangle = field_get_word(4, 9);
    D_8009C544[D_8007EB98[D_800722C4]].anim = OP(12);
    D_8009C544[D_8007EB98[D_800722C4]].anim_speed = D_8009D828[D_8007EB98[D_800722C4]] / OP(14);
    D_8009C544[D_8007EB98[D_800722C4]].frame = 0;
    anims = (Anim *)(D_8004A62C->figures[D_8008357C[D_8007EB98[D_800722C4]].slot].anims +
                          D_8004A62C->figures[D_8008357C[D_8007EB98[D_800722C4]].slot].base);
    D_8009C544[D_8007EB98[D_800722C4]].last_frame = anims[D_80074EA4[D_8007EB98[D_800722C4]].anim].nframes - 1;
    D_800756E8[D_8007EB98[D_800722C4]] = 0;
    D_8009C544[D_8007EB98[D_800722C4]].facing = OP(13);
    return 1;
}

int field_op_pmova(void)
{
    unsigned char ent;

    if (D_8009D820 & 3)
        field_trace_op("pmova", 1);
    if (D_8009CBDC.banks[0x109 + OP(1)] == 0xFF)
        ent = 0xFF;
    else
        ent = D_8009AD30[D_8009CBDC.banks[0x109 + OP(1)]];
    return field_move_to_entity(ent);
}

int field_op_mova(void)
{
    if (D_8009D820 & 3)
        field_trace_op("mova", 1);
    return field_move_to_entity(OP(1));
}

/* mova's work: walk the running entity to entity `target`; 1 while under way. */
#ifdef NON_MATCHING
/* Registers only: in the walk/run animation lookup a0/a1 and v1/a0 swap (lader's identical lookup matches). */
int field_move_to_entity(unsigned char target)
{
    FieldModel *m;

    if (D_8007EB98[D_800722C4] == 0xFF || D_8007EB98[target] == 0xFF) {
        D_800831FC[D_800722C4] += 2;
        return 0;
    }
    D_8009C544[D_8007EB98[D_800722C4]].reach = D_8009C544[D_8007EB98[target]].radius;
    D_8009C544[D_8007EB98[D_800722C4]].keep_facing = 0;
    D_8009C544[D_8007EB98[D_800722C4]].to_x = D_8009C544[D_8007EB98[target]].x;
    D_8009C544[D_8007EB98[D_800722C4]].to_y = D_8009C544[D_8007EB98[target]].y;
    m = &D_8009C544[D_8007EB98[D_800722C4]];
    if (m->move_mode == 1) {
        switch (m->move_state) {
        case 1:
            /* walk or run by the speed, starting the animation when it changes */
            if (D_8009C6E0->scale * 3 < m->speed) {
                if (m->anim == 2)
                    goto moving;
                m->anim = 2;
            } else {
                if (m->anim == 1)
                    goto moving;
                m->anim = 1;
            }
            D_8009C544[D_8007EB98[D_800722C4]].anim_speed = 16;
            D_8009C544[D_8007EB98[D_800722C4]].frame = 0;
            D_8009C544[D_8007EB98[D_800722C4]].last_frame =
                ((Anim *)(D_8004A62C->figures[D_8008357C[D_8007EB98[D_800722C4]].slot].anims +
                               D_8004A62C->figures[D_8008357C[D_8007EB98[D_800722C4]].slot].base))
                    [D_80074EA4[D_8007EB98[D_800722C4]].anim].nframes - 1;
        moving:
            D_800756E8[D_8007EB98[D_800722C4]] = 1;
            return 1;
        case 2:
            m->move_mode = 0;
            D_800756E8[D_8007EB98[D_800722C4]] = 0;
            D_800831FC[D_800722C4] += 2;
            return 0;
        }
    }
    D_8009C544[D_8007EB98[D_800722C4]].move_mode = 1;
    D_8009C544[D_8007EB98[D_800722C4]].move_state = 0;
    return 1;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_move_to_entity);
#endif

int field_op_dira(void)
{
    if (D_8009D820 & 3)
        field_trace_op("dira", 1);
    return field_face_entity(OP(1));
}

int field_op_pdira(void)
{
    unsigned char ent;

    if (D_8009D820 & 3)
        field_trace_op("pdira", 1);
    if (D_8009CBDC.banks[0x109 + OP(1)] == 0xFF)
        ent = 0xFF;
    else
        ent = D_8009AD30[D_8009CBDC.banks[0x109 + OP(1)]];
    return field_face_entity(ent);
}

/* dira's work: face the running entity toward entity `target`. */
int field_face_entity(short target)
{
    VECTOR from, to;
    int dist;

    if (D_8007EB98[D_800722C4] == 0xFF || D_8007EB98[target] == 0xFF) {
        D_800831FC[D_800722C4] += 2;
        return 0;
    }
    from.vx = D_8009C544[D_8007EB98[D_800722C4]].x >> 12;
    from.vy = D_8009C544[D_8007EB98[D_800722C4]].y >> 12;
    from.vz = D_8009C544[D_8007EB98[D_800722C4]].z >> 12;
    to.vx = D_8009C544[D_8007EB98[target]].x >> 12;
    to.vy = D_8009C544[D_8007EB98[target]].y >> 12;
    to.vz = D_8009C544[D_8007EB98[target]].z >> 12;
    /* the same spot has no direction */
    if (from.vx == to.vx && from.vy == to.vy)
        from.vx++;
    D_8009C544[D_8007EB98[D_800722C4]].facing = field_direction_to(&from, &to, &dist);
    D_8009C544[D_8007EB98[D_800722C4]].turn_ease = 0;
    D_8009C544[D_8007EB98[D_800722C4]].turn_frame = 0;
    D_800831FC[D_800722C4] += 2;
    return 1;
}

int field_op_tura(void)
{
    if (D_8009D820 & 3)
        field_trace_op("tura", 3);
    return field_turn_to_entity(OP(1));
}

int field_op_ptura(void)
{
    unsigned char ent;

    if (D_8009D820 & 3)
        field_trace_op("ptura", 3);
    if (D_8009CBDC.banks[0x109 + OP(1)] == 0xFF)
        ent = 0xFF;
    else
        ent = D_8009AD30[D_8009CBDC.banks[0x109 + OP(1)]];
    return field_turn_to_entity(ent);
}

/* tura's work: turn the running entity toward entity `target` (OP(2) frames, OP(3) the way as for turnr). */
int field_turn_to_entity(short target)
{
    VECTOR from, to;
    int dist;
    short d;

    if (D_8007EB98[D_800722C4] == 0xFF || D_8007EB98[target] == 0xFF) {
        D_800831FC[D_800722C4] += 4;
        return 0;
    }
    if (D_8009C544[D_8007EB98[D_800722C4]].turn_ease == 3) {
        D_8009C544[D_8007EB98[D_800722C4]].turn_ease = 0;
        D_8009C544[D_8007EB98[D_800722C4]].turn_frame = 0;
        D_8009C544[D_8007EB98[D_800722C4]].turn_frames = 0;
        D_800831FC[D_800722C4] += 4;
        return 0;
    }
    if (D_8009C544[D_8007EB98[D_800722C4]].turn_frame != 0 && D_8009C544[D_8007EB98[D_800722C4]].turn_ease == 2 &&
        D_8009C544[D_8007EB98[D_800722C4]].turn_frames == OP(2))
        return 1;
    D_8009C544[D_8007EB98[D_800722C4]].turn_from = D_8009C544[D_8007EB98[D_800722C4]].facing;
    D_8009C544[D_8007EB98[D_800722C4]].turn_ease = 2;
    D_8009C544[D_8007EB98[D_800722C4]].turn_frames = OP(2);
    from.vx = D_8009C544[D_8007EB98[D_800722C4]].x >> 12;
    from.vy = D_8009C544[D_8007EB98[D_800722C4]].y >> 12;
    from.vz = D_8009C544[D_8007EB98[D_800722C4]].z >> 12;
    to.vx = D_8009C544[D_8007EB98[target]].x >> 12;
    to.vy = D_8009C544[D_8007EB98[target]].y >> 12;
    to.vz = D_8009C544[D_8007EB98[target]].z >> 12;
    /* the same spot has no direction */
    if (from.vx == to.vx && from.vy == to.vy)
        from.vx++;
    D_8009C544[D_8007EB98[D_800722C4]].turn_to = (unsigned char)field_direction_to(&from, &to, &dist);
    switch (OP(3)) {
    case 2:
        d = D_8009C544[D_8007EB98[D_800722C4]].turn_to - D_8009C544[D_8007EB98[D_800722C4]].turn_from;
        if (d < 0)
            d = ~d + 1;
        if (d > 0x80) {
            if (D_8009C544[D_8007EB98[D_800722C4]].turn_to > D_8009C544[D_8007EB98[D_800722C4]].turn_from)
                D_8009C544[D_8007EB98[D_800722C4]].turn_to -= 0x100;
            else
                D_8009C544[D_8007EB98[D_800722C4]].turn_to += 0x100;
        }
        break;
    case 1:
        if (D_8009C544[D_8007EB98[D_800722C4]].facing < D_8009C544[D_8007EB98[D_800722C4]].turn_to)
            D_8009C544[D_8007EB98[D_800722C4]].turn_to -= 0x100;
        break;
    case 0:
        if (D_8009C544[D_8007EB98[D_800722C4]].turn_to < D_8009C544[D_8007EB98[D_800722C4]].facing)
            D_8009C544[D_8007EB98[D_800722C4]].turn_to += 0x100;
        break;
    }
    return 1;
}

int field_op_ofstd(void)
{
    if (D_8007EB98[D_800722C4] != 0xFF) {
        if (D_8009D820 & 3) {
            switch (OP(3)) {
            case 0:
                field_trace_op("ofstd", 5);
                break;
            case 1:
                field_trace_op("ofstl", 5);
                break;
            case 2:
                field_trace_op("ofstc", 5);
                break;
            }
        }
        D_8009C544[D_8007EB98[D_800722C4]].ofs_frame = 0;
        D_8009C544[D_8007EB98[D_800722C4]].ofs_frames = field_get_word(4, 10);
        D_8009C544[D_8007EB98[D_800722C4]].ofs[0].to = field_get_word(1, 4);
        D_8009C544[D_8007EB98[D_800722C4]].ofs[1].to = field_get_word(2, 6);
        D_8009C544[D_8007EB98[D_800722C4]].ofs[2].to = field_get_word(3, 8);
        if ((D_8009C544[D_8007EB98[D_800722C4]].ofs_ease = OP(3)) != 0) {
            D_8009C544[D_8007EB98[D_800722C4]].ofs[0].from = D_8009C544[D_8007EB98[D_800722C4]].ofs[0].cur;
            D_8009C544[D_8007EB98[D_800722C4]].ofs[1].from = D_8009C544[D_8007EB98[D_800722C4]].ofs[1].cur;
            D_8009C544[D_8007EB98[D_800722C4]].ofs[2].from = D_8009C544[D_8007EB98[D_800722C4]].ofs[2].cur;
        } else {
            D_8009C544[D_8007EB98[D_800722C4]].ofs[0].cur = D_8009C544[D_8007EB98[D_800722C4]].ofs[0].to;
            D_8009C544[D_8007EB98[D_800722C4]].ofs[1].cur = D_8009C544[D_8007EB98[D_800722C4]].ofs[1].to;
            D_8009C544[D_8007EB98[D_800722C4]].ofs[2].cur = D_8009C544[D_8007EB98[D_800722C4]].ofs[2].to;
        }
    }
    D_800831FC[D_800722C4] += 12;
    return 0;
}

int field_op_ofstw(void)
{
    FieldModel *m;

    if (D_8009D820 & 3)
        field_trace_op("ofstw", 0);
    if (D_8007EB98[D_800722C4] == 0xFF) {
        D_800831FC[D_800722C4] += 1;
        return 0;
    }
    m = &D_8009C544[D_8007EB98[D_800722C4]];
    if (m->ofs_ease == 0 || m->ofs_ease == 3) {
        m->ofs_ease = 0;
        D_8009C544[D_8007EB98[D_800722C4]].ofs_frame = 0;
        D_8009C544[D_8007EB98[D_800722C4]].ofs_frames = 0;
        D_800831FC[D_800722C4] += 1;
        return 0;
    }
    return 1;
}

int field_op_turnw(void)
{
    if (D_8007EB98[D_800722C4] == 0xFF) {
        D_800831FC[D_800722C4] += 1;
        return 0;
    }
    if (D_8009D820 & 3)
        field_trace_op("turnw", 0);
    if (D_8009C544[D_8007EB98[D_800722C4]].turn_ease == 0) {
        D_800831FC[D_800722C4] += 1;
        return 0;
    }
    if (D_8009C544[D_8007EB98[D_800722C4]].turn_ease != 3)
        return 1;
    D_8009C544[D_8007EB98[D_800722C4]].turn_ease = 0;
    D_8009C544[D_8007EB98[D_800722C4]].turn_frame = 0;
    D_8009C544[D_8007EB98[D_800722C4]].turn_frames = 0;
    D_800831FC[D_800722C4] += 1;
    return 0;
}

int field_op_turn(void)
{
    int to;

    if (D_8007EB98[D_800722C4] != 0xFF) {
        if (D_8009D820 & 3) {
            switch (OP(5)) {
            case 1:
                field_trace_op("turn", 5);
                break;
            case 2:
                field_trace_op("turnc", 5);
                break;
            }
        }
        if (D_8009C544[D_8007EB98[D_800722C4]].turn_ease == 3) {
            D_8009C544[D_8007EB98[D_800722C4]].turn_ease = 0;
            D_8009C544[D_8007EB98[D_800722C4]].turn_frame = 0;
            D_8009C544[D_8007EB98[D_800722C4]].turn_frames = 0;
            D_800831FC[D_800722C4] += 6;
            return 0;
        }
        to = VIEW(field_get_word, int (*)(int, int))(2, 2);
        /* the same turn already under way */
        if (D_8009C544[D_8007EB98[D_800722C4]].turn_frame != 0 &&
            (short)to == D_8009C544[D_8007EB98[D_800722C4]].turn_to &&
            D_8009C544[D_8007EB98[D_800722C4]].turn_ease == OP(5) &&
            D_8009C544[D_8007EB98[D_800722C4]].turn_frames == OP(4))
            return 1;
        D_8009C544[D_8007EB98[D_800722C4]].turn_from = D_8009C544[D_8007EB98[D_800722C4]].facing;
        D_8009C544[D_8007EB98[D_800722C4]].turn_ease = OP(5);
        D_8009C544[D_8007EB98[D_800722C4]].turn_frames = OP(4);
        D_8009C544[D_8007EB98[D_800722C4]].turn_to = to;
    } else {
        D_800831FC[D_800722C4] += 6;
        return 0;
    }
    return 1;
}

int field_op_turnr(void)
{
    short d;

    if (D_8007EB98[D_800722C4] != 0xFF) {
        if (D_8009D820 & 3) {
            switch (OP(5)) {
            case 1:
                field_trace_op(OP(3) ? "turnl" : "turnr", 5);
                break;
            case 2:
                field_trace_op(OP(3) ? "trnlc" : "trnrc", 5);
                break;
            }
        }
        if (D_8009C544[D_8007EB98[D_800722C4]].turn_ease == 3) {
            D_8009C544[D_8007EB98[D_800722C4]].turn_ease = 0;
            D_8009C544[D_8007EB98[D_800722C4]].turn_frame = 0;
            D_8009C544[D_8007EB98[D_800722C4]].turn_frames = 0;
            D_800831FC[D_800722C4] += 6;
            return 0;
        }
        if (D_8009C544[D_8007EB98[D_800722C4]].turn_frame != 0 &&
            D_8009C544[D_8007EB98[D_800722C4]].turn_ease == OP(5) &&
            D_8009C544[D_8007EB98[D_800722C4]].turn_frames == OP(4))
            return 1;
        D_8009C544[D_8007EB98[D_800722C4]].turn_from = D_8009C544[D_8007EB98[D_800722C4]].facing;
        D_8009C544[D_8007EB98[D_800722C4]].turn_ease = OP(5);
        D_8009C544[D_8007EB98[D_800722C4]].turn_frames = OP(4);
        D_8009C544[D_8007EB98[D_800722C4]].turn_to = (unsigned char)field_get_byte(2, 2);
        /* unwrap the target so the turn goes the way asked: 0 one way, 1 the other, 2 the shorter */
        switch (OP(3)) {
        case 2:
            d = D_8009C544[D_8007EB98[D_800722C4]].turn_to - D_8009C544[D_8007EB98[D_800722C4]].turn_from;
            if (d < 0)
                d = ~d + 1;
            if (d > 0x80) {
                if (D_8009C544[D_8007EB98[D_800722C4]].turn_to > D_8009C544[D_8007EB98[D_800722C4]].turn_from)
                    D_8009C544[D_8007EB98[D_800722C4]].turn_to -= 0x100;
                else
                    D_8009C544[D_8007EB98[D_800722C4]].turn_to += 0x100;
            }
            break;
        case 1:
            if (D_8009C544[D_8007EB98[D_800722C4]].facing < D_8009C544[D_8007EB98[D_800722C4]].turn_to)
                D_8009C544[D_8007EB98[D_800722C4]].turn_to -= 0x100;
            break;
        case 0:
            if (D_8009C544[D_8007EB98[D_800722C4]].turn_to < D_8009C544[D_8007EB98[D_800722C4]].facing)
                D_8009C544[D_8007EB98[D_800722C4]].turn_to += 0x100;
            break;
        }
    } else {
        D_800831FC[D_800722C4] += 6;
        return 0;
    }
    return 1;
}

int field_op_dir(void)
{
    if (D_8007EB98[D_800722C4] != 0xFF) {
        if (D_8009D820 & 3)
            field_trace_op("dir", 2);
        D_8009C544[D_8007EB98[D_800722C4]].facing = field_get_byte(2, 2);
        D_8009C544[D_8007EB98[D_800722C4]].turn_ease = 0;
        D_8009C544[D_8007EB98[D_800722C4]].turn_frame = 0;
        D_800831FC[D_800722C4] += 3;
        return 1;
    }
    D_800831FC[D_800722C4] += 3;
    return 0;
}

int field_op_slidr(void)
{
    if (D_8007EB98[D_800722C4] != 0xFF) {
        if (D_8009D820 & 3)
            field_trace_op("slidR", 2);
        D_8009C544[D_8007EB98[D_800722C4]].radius = (unsigned char)field_get_byte(2, 2) * D_8009C6E0->scale / 512;
    }
    D_800831FC[D_800722C4] += 3;
    return 0;
}

int field_op_sldr2(void)
{
    if (D_8007EB98[D_800722C4] != 0xFF) {
        if (D_8009D820 & 3)
            field_trace_op("sldR2", 3);
        D_8009C544[D_8007EB98[D_800722C4]].radius = (short)field_get_word(2, 2) * D_8009C6E0->scale / 512;
    }
    D_800831FC[D_800722C4] += 4;
    return 0;
}

int field_op_talkr(void)
{
    if (D_8007EB98[D_800722C4] != 0xFF) {
        if (D_8009D820 & 3)
            field_trace_op("talkR", 2);
        D_8009C544[D_8007EB98[D_800722C4]].talk_radius = (unsigned char)field_get_byte(2, 2) * D_8009C6E0->scale / 512;
    }
    D_800831FC[D_800722C4] += 3;
    return 0;
}

int field_op_tlkr2(void)
{
    if (D_8007EB98[D_800722C4] != 0xFF) {
        if (D_8009D820 & 3)
            field_trace_op("tlkR2", 3);
        D_8009C544[D_8007EB98[D_800722C4]].talk_radius = (short)field_get_word(2, 2) * D_8009C6E0->scale / 512;
    }
    D_800831FC[D_800722C4] += 4;
    return 0;
}

int field_op_msped(void)
{
    if (D_8007EB98[D_800722C4] != 0xFF) {
        if (D_8009D820 & 3)
            field_trace_op("msped", 3);
        D_8009C544[D_8007EB98[D_800722C4]].speed = (short)field_get_word(2, 2) * D_8009C6E0->scale / 512;
    }
    D_800831FC[D_800722C4] += 4;
    return 0;
}

int field_op_asped(void)
{
    short speed;
    unsigned char model;

    if (D_8007EB98[D_800722C4] != 0xFF) {
        if (D_8009D820 & 3)
            field_trace_op("asped", 3);
        speed = field_get_word(2, 2);
        model = D_8007EB98[D_800722C4];
        D_8009C544[model].anim_speed = speed;
        D_8009D828[model] = speed;
    }
    D_800831FC[D_800722C4] += 4;
    return 0;
}

int field_op_gtdir(void)
{
    unsigned char ent = OP(2);

    if (D_8007EB98[ent] != 0xFF) {
        if (D_8009D820 & 3)
            field_trace_op("gtdir", 3);
        field_set_byte(2, 3, D_8009C544[D_8007EB98[ent]].facing);
    }
    D_800831FC[D_800722C4] += 4;
    return 0;
}

int field_op_pgtdr(void)
{
    unsigned char slot = OP(2);
    unsigned char ent;

    if (slot < 3 && D_8009CBDC.banks[0x109 + slot] != 0xFF && (ent = D_8009AD30[D_8009CBDC.banks[0x109 + slot]]) != 0xFF &&
        D_8007EB98[ent] != 0xFF) {
        if (D_8009D820 & 3)
            field_trace_op("pgtdr", 3);
        field_set_byte(2, 3, D_8009C544[D_8007EB98[ent]].facing);
    }
    D_800831FC[D_800722C4] += 4;
    return 0;
}

int field_op_getai(void)
{
    unsigned char ent = OP(2);

    if (D_8007EB98[ent] != 0xFF) {
        if (D_8009D820 & 3)
            field_trace_op("getai", 3);
        field_set_word(2, 3, D_8009C544[D_8007EB98[ent]].triangle);
    }
    D_800831FC[D_800722C4] += 4;
    return 0;
}

int field_op_getaxy(void)
{
    unsigned char ent = OP(2);

    if (D_8007EB98[ent] != 0xFF) {
        if (D_8009D820 & 3)
            field_trace_op("getaxy", 4);
        field_set_word(1, 3, D_8009C544[D_8007EB98[ent]].x >> 12);
        field_set_word(2, 4, D_8009C544[D_8007EB98[ent]].y >> 12);
    }
    D_800831FC[D_800722C4] += 5;
    return 0;
}

int field_op_axyzi(void)
{
    unsigned char ent = OP(3);

    if (D_8009D820 & 3)
        field_trace_op("axyzi", 7);
    if (D_8007EB98[ent] != 0xFF) {
        field_set_word(1, 4, D_8009C544[D_8007EB98[ent]].x >> 12);
        field_set_word(2, 5, D_8009C544[D_8007EB98[ent]].y >> 12);
        field_set_word(3, 6, D_8009C544[D_8007EB98[ent]].z >> 12);
        field_set_word(4, 7, D_8009C544[D_8007EB98[ent]].triangle);
    }
    D_800831FC[D_800722C4] += 8;
    return 0;
}

int field_op_pxyzi(void)
{
    unsigned char ent = OP(3);

    if (D_8009D820 & 3)
        field_trace_op("pxyzi", 7);
    if (ent < 3 && D_8009CBDC.banks[0x109 + ent] < 9) {
        ent = D_8009AD30[D_8009CBDC.banks[0x109 + ent]];
        if (D_8007EB98[ent] != 0xFF) {
            field_set_word(1, 4, D_8009C544[D_8007EB98[ent]].x >> 12);
            field_set_word(2, 5, D_8009C544[D_8007EB98[ent]].y >> 12);
            field_set_word(3, 6, D_8009C544[D_8007EB98[ent]].z >> 12);
            field_set_word(4, 7, D_8009C544[D_8007EB98[ent]].triangle);
        }
    }
    D_800831FC[D_800722C4] += 8;
    return 0;
}

int field_op_visi(void)
{
    if (D_8009D820 & 3)
        field_trace_op("visi", 1);
    if (D_8007EB98[D_800722C4] != 0xFF)
        D_8009C544[D_8007EB98[D_800722C4]].visible = OP(1);
    D_800831FC[D_800722C4] += 2;
    return 0;
}

int field_op_tlkon(void)
{
    if (D_8009D820 & 3)
        field_trace_op("tlkon", 1);
    if (D_8007EB98[D_800722C4] != 0xFF)
        D_8009C544[D_8007EB98[D_800722C4]].talk_off = OP(1);
    D_800831FC[D_800722C4] += 2;
    return 0;
}

int field_op_xyzi(void)
{
    if (D_8007EB98[D_800722C4] != 0xFF) {
        if (D_8009D820 & 3)
            field_trace_op("xyzi", 8);
        D_8009C544[D_8007EB98[D_800722C4]].x = (short)field_get_word(1, 3) << 12;
        D_8009C544[D_8007EB98[D_800722C4]].y = (short)field_get_word(2, 5) << 12;
        D_8009C544[D_8007EB98[D_800722C4]].z = (short)field_get_word(3, 7) << 12;
        D_8009C544[D_8007EB98[D_800722C4]].triangle = field_get_word(4, 9);
    }
    D_800831FC[D_800722C4] += 11;
    return 1;
}

int field_op_xyz(void)
{
    if (D_8007EB98[D_800722C4] != 0xFF) {
        if (D_8009D820 & 3)
            field_trace_op("xyz", 8);
        D_8009C544[D_8007EB98[D_800722C4]].x = (short)field_get_word(1, 3) << 12;
        D_8009C544[D_8007EB98[D_800722C4]].y = (short)field_get_word(2, 5) << 12;
        D_8009C544[D_8007EB98[D_800722C4]].z = (short)field_get_word(3, 7) << 12;
    }
    D_800831FC[D_800722C4] += 9;
    return 1;
}

int field_op_xyi(void)
{
    if (D_8007EB98[D_800722C4] != 0xFF) {
        if (D_8009D820 & 3)
            field_trace_op("xyi", 8);
        D_8009C544[D_8007EB98[D_800722C4]].x = (short)field_get_word(1, 3) << 12;
        D_8009C544[D_8007EB98[D_800722C4]].y = (short)field_get_word(2, 5) << 12;
        D_8009C544[D_8007EB98[D_800722C4]].triangle = field_get_word(3, 7);
    }
    D_800831FC[D_800722C4] += 9;
    return 1;
}

int field_op_mes(void)
{
    if (D_8009D820 & 3)
        field_trace_op("mes", 2);
    if (field_message(OP(1), OP(2))) {
        D_800831FC[D_800722C4] += 3;
        return 0;
    }
    return 1;
}

int field_op_mpnam(void)
{
    if (D_8009D820 & 3)
        field_trace_op("mpnam", 1);
    field_dialogue_to_string(OP(1));
    D_800831FC[D_800722C4] += 2;
    return 0;
}

int field_op_ask(void)
{
    unsigned short choice;

    if (D_8009D820 & 3)
        field_trace_op("ask", 6);
    choice = (unsigned char)field_get_byte(2, 6);
    if (field_ask(OP(2), OP(3), OP(4), OP(5), (short *)&choice)) {
        field_set_byte(2, 6, choice);
        D_8009C6E0->player_locked = D_80081DC4;
        D_800831FC[D_800722C4] += 7;
        return 0;
    }
    field_set_byte(2, 6, choice);
    D_8009C6E0->player_locked = 1;
    return 1;
}

int field_op_wcls_force(void)
{
    unsigned short *pos;
    short win;

    if (D_8009D820 & 3)
        field_trace_op("wcls!", 0);
    pos = &D_800831FC[D_800722C4];
    win = (D_8009C6DC + *pos)[1];
    if (D_8008326C[win] == 0xFF) {
        *pos += 2;
        return 0;
    }
    VIEW(field_window_close, int (*)(int))(win);
    VIEW(field_message, int (*)(unsigned char, unsigned char))(win, 0);
    return 1;
}

int field_op_wsizw(void)
{
    short win;

    if (D_8009D820 & 3)
        field_trace_op("wsizw", 8);
    win = OP(1);
    if (D_8008326C[win] == 0xFF)
        return field_op_wsize();
    if (D_8008326C[win] == D_800722C4) {
        VIEW(field_window_close, int (*)(int))(win);
        VIEW(field_message, int (*)(unsigned char, unsigned char))(win, 0);
    }
    return 1;
}

int field_op_wsize(void)
{
    short x, y, w, h;

    if (D_8009D820 & 3)
        field_trace_op("wsize", 8);
    x = OP(2) | OP(3) << 8;
    y = OP(4) | OP(5) << 8;
    w = OP(6) | OP(7) << 8;
    h = OP(8) | OP(9) << 8;
    field_window_size(OP(1), x, y, w, h);
    D_800831FC[D_800722C4] += 10;
    return 0;
}

int field_op_wrow(void)
{
    if (D_8009D820 & 3)
        field_trace_op("wrow", 2);
    field_window_set_height(OP(1), OP(2) << 4 | 9);
    D_800831FC[D_800722C4] += 3;
    return 0;
}

int field_op_wmove(void)
{
    if (D_8009D820 & 3)
        field_trace_op("wmove", 8);
    VIEW(field_window_move, void (*)(int, short, short))(OP(1), OP(2) | OP(3) << 8, OP(4) | OP(5) << 8);
    D_800831FC[D_800722C4] += 6;
    return 0;
}

int field_op_wrest(void)
{
    if (D_8009D820 & 3)
        field_trace_op("wrest", 1);
    field_window_reset(OP(1));
    D_800831FC[D_800722C4] += 2;
    return 0;
}

int field_op_wclse(void)
{
    if (D_8009D820 & 3)
        field_trace_op("wclse", 1);
    if (field_window_close(OP(1))) {
        D_800831FC[D_800722C4] += 2;
        return 0;
    }
    return 1;
}

int field_op_wmode(void)
{
    if (D_8009D820 & 3)
        field_trace_op("wmode", 3);
    field_window_set_x19(OP(1), OP(2), OP(3));
    D_800831FC[D_800722C4] += 4;
    return 0;
}

int field_op_and(void)
{
    unsigned char v;

    if (D_8009D820 & 3)
        field_trace_op("and", 3);
    v = field_get_byte(1, 2) & field_get_byte(2, 3);
    field_set_byte(1, 2, v);
    D_800831FC[D_800722C4] += 4;
    return 0;
}

int field_op_and2(void)
{
    short v;

    if (D_8009D820 & 3)
        field_trace_op("and2", 3);
    v = field_get_word(1, 2) & field_get_word(2, 3);
    field_set_word(1, 2, v);
    D_800831FC[D_800722C4] += 5;
    return 0;
}

int field_op_or(void)
{
    unsigned char v;

    if (D_8009D820 & 3)
        field_trace_op("or", 3);
    v = field_get_byte(1, 2) | field_get_byte(2, 3);
    field_set_byte(1, 2, v);
    D_800831FC[D_800722C4] += 4;
    return 0;
}

int field_op_or2(void)
{
    short v;

    if (D_8009D820 & 3)
        field_trace_op("or2", 3);
    v = field_get_word(1, 2) | field_get_word(2, 3);
    field_set_word(1, 2, v);
    D_800831FC[D_800722C4] += 5;
    return 0;
}

int field_op_xor(void)
{
    unsigned char v;

    if (D_8009D820 & 3)
        field_trace_op("xor", 3);
    v = field_get_byte(1, 2) ^ field_get_byte(2, 3);
    field_set_byte(1, 2, v);
    D_800831FC[D_800722C4] += 4;
    return 0;
}

int field_op_xor2(void)
{
    short v;

    if (D_8009D820 & 3)
        field_trace_op("xor2", 3);
    v = field_get_word(1, 2) ^ field_get_word(2, 3);
    field_set_word(1, 2, v);
    D_800831FC[D_800722C4] += 5;
    return 0;
}

int field_op_plus(void)
{
    unsigned char v;

    if (D_8009D820 & 3)
        field_trace_op("plus", 3);
    v = field_get_byte(1, 2) + field_get_byte(2, 3);
    field_set_byte(1, 2, v);
    D_800831FC[D_800722C4] += 4;
    return 0;
}

int field_op_plus_sat(void)
{
    unsigned char a, b;
    short v;

    if (D_8009D820 & 3)
        field_trace_op("plus!", 3);
    a = field_get_byte(1, 2);
    b = field_get_byte(2, 3);
    v = a + b;
    if (v > 255)
        v = 255;
    field_set_byte(1, 2, v);
    D_800831FC[D_800722C4] += 4;
    return 0;
}

int field_op_plus2(void)
{
    short v;

    if (D_8009D820 & 3)
        field_trace_op("plus2", 3);
    v = field_get_word(1, 2) + field_get_word(2, 3);
    field_set_word(1, 2, v);
    D_800831FC[D_800722C4] += 5;
    return 0;
}

int field_op_pls2_sat(void)
{
    short a;
    int v;

    if (D_8009D820 & 3)
        field_trace_op("pls2!", 3);
    a = field_get_word(1, 2);
    v = a + (short)field_get_word(2, 3);
    if (v > 0x7FFF)
        v = 0x7FFF;
    field_set_word(1, 2, v);
    D_800831FC[D_800722C4] += 5;
    return 0;
}

int field_op_minus(void)
{
    unsigned char v;

    if (D_8009D820 & 3)
        field_trace_op("minus", 3);
    v = field_get_byte(1, 2) - field_get_byte(2, 3);
    field_set_byte(1, 2, v);
    D_800831FC[D_800722C4] += 4;
    return 0;
}

int field_op_mins_sat(void)
{
    unsigned char a, b;
    short v;

    if (D_8009D820 & 3)
        field_trace_op("mins!", 3);
    a = field_get_byte(1, 2);
    b = field_get_byte(2, 3);
    v = a - b;
    if (v < 0)
        v = 0;
    field_set_byte(1, 2, v);
    D_800831FC[D_800722C4] += 4;
    return 0;
}

int field_op_mins2(void)
{
    short v;

    if (D_8009D820 & 3)
        field_trace_op("mins2", 3);
    v = field_get_word(1, 2) - field_get_word(2, 3);
    field_set_word(1, 2, v);
    D_800831FC[D_800722C4] += 5;
    return 0;
}

int field_op_mns2_sat(void)
{
    short a;
    int v;

    if (D_8009D820 & 3)
        field_trace_op("mns2!", 3);
    a = field_get_word(1, 2);
    v = a - (short)field_get_word(2, 3);
    /* the game's clamp: anything below 0x8000, so every result but an overflow becomes -0x8000 */
    if (v < 0x8000)
        v = 0x8000;
    field_set_word(1, 2, v);
    D_800831FC[D_800722C4] += 5;
    return 0;
}

int field_op_mul(void)
{
    unsigned char v;

    if (D_8009D820 & 3)
        field_trace_op("mul", 3);
    v = field_get_byte(1, 2) * field_get_byte(2, 3);
    field_set_byte(1, 2, v);
    D_800831FC[D_800722C4] += 4;
    return 0;
}

int field_op_mul2(void)
{
    short a;

    if (D_8009D820 & 3)
        field_trace_op("mul2", 3);
    a = field_get_word(1, 2);
    field_set_word(1, 2, a * field_get_word(2, 3));
    D_800831FC[D_800722C4] += 5;
    return 0;
}

int field_op_div(void)
{
    unsigned char a;

    if (D_8009D820 & 3)
        field_trace_op("div", 3);
    a = field_get_byte(1, 2);
    field_set_byte(1, 2, a / field_get_byte(2, 3));
    D_800831FC[D_800722C4] += 4;
    return 0;
}

int field_op_div2(void)
{
    short a;

    if (D_8009D820 & 3)
        field_trace_op("div2", 3);
    a = field_get_word(1, 2);
    field_set_word(1, 2, a / field_get_word(2, 3));
    D_800831FC[D_800722C4] += 5;
    return 0;
}

int field_op_remai(void)
{
    unsigned char a;

    if (D_8009D820 & 3)
        field_trace_op("remai", 3);
    a = field_get_byte(1, 2);
    field_set_byte(1, 2, a % field_get_byte(2, 3));
    D_800831FC[D_800722C4] += 4;
    return 0;
}

int field_op_rema2(void)
{
    short a;

    if (D_8009D820 & 3)
        field_trace_op("rema2", 3);
    a = field_get_word(1, 2);
    field_set_word(1, 2, a % field_get_word(2, 3));
    D_800831FC[D_800722C4] += 5;
    return 0;
}

int field_op_inc(void)
{
    if (D_8009D820 & 3)
        field_trace_op("inc", 2);
    field_set_byte(2, 2, field_get_byte(2, 2) + 1);
    D_800831FC[D_800722C4] += 3;
    return 0;
}

int field_op_inc_sat(void)
{
    short v;

    if (D_8009D820 & 3)
        field_trace_op("inc!", 2);
    v = field_get_byte(2, 2) + 1;
    if (v > 0xFF)
        v = 0xFF;
    field_set_byte(2, 2, v);
    D_800831FC[D_800722C4] += 3;
    return 0;
}

int field_op_inc2(void)
{
    if (D_8009D820 & 3)
        field_trace_op("inc2", 3);
    field_set_word(2, 2, field_get_word(2, 2) + 1);
    D_800831FC[D_800722C4] += 3;
    return 0;
}

int field_op_inc2_sat(void)
{
    int v;

    if (D_8009D820 & 3)
        field_trace_op("inc2!", 3);
    v = field_get_word(2, 2) + 1;
    if (v > 0x7FFF)
        v = 0x7FFF;
    field_set_word(2, 2, v);
    D_800831FC[D_800722C4] += 3;
    return 0;
}

int field_op_dec(void)
{
    if (D_8009D820 & 3)
        field_trace_op("dec", 2);
    field_set_byte(2, 2, field_get_byte(2, 2) - 1);
    D_800831FC[D_800722C4] += 3;
    return 0;
}

int field_op_dec_sat(void)
{
    short v;

    if (D_8009D820 & 3)
        field_trace_op("dec!", 2);
    v = field_get_byte(2, 2) - 1;
    if (v < 0)
        v = 0;
    field_set_byte(2, 2, v);
    D_800831FC[D_800722C4] += 3;
    return 0;
}

int field_op_dec2(void)
{
    if (D_8009D820 & 3)
        field_trace_op("dec2", 3);
    field_set_word(2, 2, field_get_word(2, 2) - 1);
    D_800831FC[D_800722C4] += 3;
    return 0;
}

int field_op_dec2_sat(void)
{
    int v;

    if (D_8009D820 & 3)
        field_trace_op("dec2!", 3);
    v = field_get_word(2, 2) - 1;
    /* the game's clamp: 0x8000 where -0x8000 was meant, so the variable always ends -0x8000 */
    if (v < 0x8000)
        v = 0x8000;
    field_set_word(2, 2, v);
    D_800831FC[D_800722C4] += 3;
    return 0;
}

int field_op_randm(void)
{
    if (D_8009D820 & 3)
        field_trace_op("randm", 2);
    D_80095DC8 += D_8004A630;
    field_set_byte(2, 2, D_800E0638[D_80095DC8]);
    D_800831FC[D_800722C4] += 3;
    return 0;
}

int field_op_rdmsd(void)
{
    unsigned char v;

    if (D_8009D820 & 3)
        field_trace_op("rdmsd", 2);
    v = field_get_byte(2, 2);
    D_8004A630 = (v << 4) + 1;
    D_800831FC[D_800722C4] += 3;
    return 0;
}

int field_op_bgon(void)
{
    unsigned char group;

    if (D_8009D820 & 3)
        field_trace_op("bgon", 3);
    group = field_get_byte(1, 2);
    D_8009C6E0->bg_groups[group] |= 1 << field_get_byte(2, 3);
    SCRIPT_POS += 4;
    return 0;
}

int field_op_bgoff(void)
{
    unsigned char group;

    if (D_8009D820 & 3)
        field_trace_op("bgoff", 3);
    group = field_get_byte(1, 2);
    D_8009C6E0->bg_groups[group] &= ~(1 << field_get_byte(2, 3));
    SCRIPT_POS += 4;
    return 0;
}

int field_op_bgclr(void)
{
    if (D_8009D820 & 3)
        field_trace_op("bgclr", 3);
    D_8009C6E0->bg_groups[field_get_byte(2, 2)] = 0;
    SCRIPT_POS += 3;
    return 0;
}

int field_op_bgrol(void)
{
    if (D_8009D820 & 3)
        field_trace_op(D_800A0BE0, 3);
    D_8009C6E0->bg_groups[field_get_byte(2, 2)] <<= 1;
    SCRIPT_POS += 3;
    return 0;
}

int field_op_bgrol2(void)
{
    if (D_8009D820 & 3)
        field_trace_op(D_800A0BE0, 3);
    D_8009C6E0->bg_groups[field_get_byte(2, 2)] >>= 1;
    SCRIPT_POS += 3;
    return 0;
}

static const char D_800A0BE0[] = "bgrol";

int field_op_pmvie(void)
{
    if (D_8009D820 & 3)
        field_trace_op("pmvie", 1);
    if (D_800716CC) {
        SCRIPT_POS += 2;
        return 0;
    }
    switch (D_8009C6E0->request) {
    case 3:
        switch (D_8009C6E0->result) {
        case 1:
            return 1;
        case 2:
            D_8009C6E0->request = 0;
            D_8009C6E0->result = 0;
            SCRIPT_POS += 2;
            return 0;
        }
        break;
    case 0:
        D_8009C6E0->request = 3;
        D_8009C6E0->map = SCRIPT[1];
        D_8009C6E0->result = 0;
        break;
    }
    return 1;
}

int field_op_movie(void)
{
    if (D_8009D820 & 3)
        field_trace_op("movie", 0);
    D_80071C1C = 1;
    if (D_800716CC) {
        D_801144D4 = 0;
        SCRIPT_POS += 1;
        return 0;
    }
    switch (D_8009C6E0->request) {
    case 4:
        switch (D_8009C6E0->result) {
        case 1:
            return 1;
        case 2:
            D_8009C6E0->request = 0;
            D_8009C6E0->result = 0;
            SCRIPT_POS += 1;
            return 0;
        }
        break;
    case 0x14:
        SCRIPT_POS += 1;
        return 0;
    case 0:
        D_8009C6E0->request = 4;
        D_8009C6E0->result = 0;
        break;
    }
    return 1;
}

int field_op_mvief(void)
{
    if (D_8009D820 & 3)
        field_trace_op("mvief", 2);
    if (D_800716CC) {
        field_set_word(2, 2, D_801144D4);
        D_801144D4++;
        SCRIPT_POS += 3;
        return 0;
    }
    field_set_word(2, 2, D_8009C6E0->movie_frame);
    SCRIPT_POS += 3;
    return 0;
}

int field_op_mpjpo(void)
{
#ifndef NATIVE
    unsigned char unused[1]; /* dead, but the game's frame has room for it */
#endif

    if (D_8009D820 & 3)
        field_trace_op("mpjpo", 0);
    D_8009C6E0->exits_off = SCRIPT[1];
    SCRIPT_POS += 2;
    return 0;
}

int field_op_scr2d(void)
{
    if (D_8009D820 & 3)
        field_trace_op("scr2d", 5);
    D_8009C6E0->scroll_mode = 4;
    D_8009C6E0->scroll_x = field_get_word(1, 2);
    D_8009C6E0->scroll_y = field_get_word(2, 4);
    D_8009C6E0->scroll_state = 0;
    SCRIPT_POS += 6;
    return 0;
}

int field_op_scrlc(void)
{
#ifndef NATIVE
    unsigned char unused[1]; /* dead, but the game's frame has room for it */
#endif

    if (D_8009D820 & 3)
        field_trace_op("scrlc", 0);
    D_8009C6E0->scroll_mode = SCRIPT[4];
    D_8009C6E0->scroll_model = D_8009C6E0->player;
    D_8009C6E0->scroll_frames = field_get_word(2, 2);
    D_8009C6E0->scroll_state = 0;
    SCRIPT_POS += 5;
    return 0;
}

int field_op_scrla(void)
{
#ifndef NATIVE
    unsigned char *op;
#endif
    unsigned char entity;

    if (D_8009D820 & 3)
        field_trace_op("scrla", 0);
    entity = SCRIPT[4];
    if (D_8007EB98[entity] != 0xFF) {
        D_8009C6E0->scroll_mode = SCRIPT[5];
        D_8009C6E0->scroll_model = D_8007EB98[entity];
        D_8009C6E0->scroll_frames = field_get_word(2, 2);
        D_8009C6E0->scroll_state = 0;
    }
    SCRIPT_POS += 6;
    return 0;
}

int field_op_scrlp(void)
{
    int member;
    short entity;

    if (D_8009D820 & 3)
        field_trace_op("scrlp", 0);
    member = D_8009CBDC.banks[0x109 + SCRIPT[4]];
    if (member == 0xFF)
        entity = 0xFF;
    else
        entity = D_8009AD30[member];
    if (D_8007EB98[entity] != 0xFF) {
        D_8009C6E0->scroll_mode = SCRIPT[5];
        D_8009C6E0->scroll_model = D_8007EB98[entity];
        D_8009C6E0->scroll_frames = field_get_word(2, 2);
        D_8009C6E0->scroll_state = 0;
    }
    SCRIPT_POS += 6;
    return 0;
}

int field_op_scrcc(void)
{
    if (D_8009D820 & 3)
        field_trace_op("scrcc", 0);
    D_8009C6E0->scroll_mode = 0;
    D_8009C6E0->scroll_model = D_8009C6E0->player;
    D_8009C6E0->scroll_state = 0;
    SCRIPT_POS += 1;
    return 0;
}

int field_op_scr2dc(void)
{
    if (D_8009D820 & 3)
        field_trace_op("scr2dc", 8);
    D_8009C6E0->scroll_mode = 6;
    D_8009C6E0->scroll_x = field_get_word(1, 3);
    D_8009C6E0->scroll_y = field_get_word(2, 5);
    D_8009C6E0->scroll_frames = field_get_word(4, 7);
    D_8009C6E0->scroll_state = 0;
    SCRIPT_POS += 9;
    return 0;
}

int field_op_scr2dl(void)
{
    if (D_8009D820 & 3)
        field_trace_op("scr2dl", 8);
    D_8009C6E0->scroll_mode = 5;
    D_8009C6E0->scroll_x = field_get_word(1, 3);
    D_8009C6E0->scroll_y = field_get_word(2, 5);
    D_8009C6E0->scroll_frames = field_get_word(4, 7);
    D_8009C6E0->scroll_state = 0;
    SCRIPT_POS += 9;
    return 0;
}

int field_op_scrlw(void)
{
    if (D_8009D820 & 3)
        field_trace_op("scrlw", 0);
    if (D_8009C6E0->scroll_state == 2) {
        switch (D_8009C6E0->scroll_mode) {
        case 1:
        case 2:
        case 3:
            D_8009C6E0->scroll_mode = 1;
            break;
        case 5:
        case 6:
            D_8009C6E0->scroll_mode = 4;
            break;
        }
        D_8009C6E0->scroll_state = 0;
        SCRIPT_POS += 1;
        return 0;
    }
    return 1;
}

int field_op_stpal(void)
{
    RECT r;

    if (D_8009D820 & 3)
        field_trace_op("stpal", 4);
    field_rect_clear(&r);
    r.y = field_get_byte(1, 2) + 480;
    r.x = 0;
    r.w = SCRIPT[4] + 1;
    r.h = 1;
    func_80044064(&r, D_80095DE0[field_get_byte(2, 3)]);
    SCRIPT_POS += 5;
    return 0;
}

#ifdef NON_MATCHING
/* Only the tail: the script position's address in v1/v0 where the game has a0/v1 (one more nop). */
int field_op_stpls(void)
{
    RECT r;

    if (D_8009D820 & 3)
        field_trace_op("stpls", 4);
    field_rect_clear(&r);
    r.y = SCRIPT[1] + 480;
    r.x = SCRIPT[3];
    r.w = SCRIPT[4] + 1;
    r.h = 1;
    func_80044064(&r, &D_80095DE0[SCRIPT[2]][r.x]);
    SCRIPT_POS += 5;
    return 0;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_op_stpls);
#endif

int field_op_ldpal(void)
{
    RECT r;

    if (D_8009D820 & 3)
        field_trace_op("ldpal", 4);
    field_rect_clear(&r);
    r.y = field_get_byte(2, 3) + 480;
    r.x = 0;
    r.w = SCRIPT[4] + 1;
    r.h = 1;
    func_80044000(&r, D_80095DE0[field_get_byte(1, 2)]);
    SCRIPT_POS += 5;
    return 0;
}

#ifdef NON_MATCHING
/* Only the tail: the script position's address in v1/v0 where the game has a0/v1 (one more nop). */
int field_op_ldpls(void)
{
    RECT r;

    if (D_8009D820 & 3)
        field_trace_op("ldpls", 4);
    field_rect_clear(&r);
    r.y = SCRIPT[2] + 480;
    r.x = SCRIPT[3];
    r.w = SCRIPT[4] + 1;
    r.h = 1;
    func_80044000(&r, &D_80095DE0[SCRIPT[1]][r.x]);
    SCRIPT_POS += 5;
    return 0;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_op_ldpls);
#endif

void field_rect_clear(RECT *r)
{
    r->x = 0;
    r->y = 0;
    r->w = 0;
    r->h = 0;
}

int field_op_cppal(void)
{
    short count;
    unsigned char src, dst;
    short i;

    if (D_8009D820 & 3)
        field_trace_op(D_800A0C68, 4);
    count = SCRIPT[4] + 1;
    src = field_get_byte(1, 2);
    dst = field_get_byte(2, 3);
    for (i = 0; i < count; i++)
        D_80095DE0[dst][i] = D_80095DE0[src][i];
    SCRIPT_POS += 5;
    return 0;
}

int field_op_cppal2(void)
{
    short count;
    unsigned char src_pal, dst_pal;
    short i, j;
    short end;

    if (D_8009D820 & 3)
        field_trace_op(D_800A0C68, 7);
    count = field_get_byte(4, 7) + 1;
    src_pal = SCRIPT[3];
    dst_pal = SCRIPT[4];
    i = field_get_byte(1, 5);
    j = field_get_byte(2, 6);
    for (end = i + count; i < end; i++, j++)
        D_80095DE0[dst_pal][j] = D_80095DE0[src_pal][i];
    SCRIPT_POS += 8;
    return 0;
}

#ifdef NON_MATCHING
/* Register allocation only: start in a3 against the game's t1, so the two palette bases trade t0, t1 and a3. */
int field_op_rtpal(void)
{
    short count;
    unsigned char src, dst;
    int start;
    short i, j;

    if (D_8009D820 & 3)
        field_trace_op(D_800A0C70, 6);
    count = SCRIPT[6] + 1;
    src = field_get_byte(1, 3);
    dst = field_get_byte(2, 4);
    start = field_get_byte(4, 5);
    for (i = start, j = 0; i <= count; j++, i++)
        D_80095DE0[dst][i] = D_80095DE0[src][j];
    for (j = count - start, i = 0; j <= count; j++, i++)
        D_80095DE0[dst][i] = D_80095DE0[src][j];
    SCRIPT_POS += 7;
    return 0;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_op_rtpal);
#endif

#ifdef NON_MATCHING
/* The game's loop bound has a copy (t1) GCC doesn't make; the same register shuffle as rtpal. */
int field_op_rtpal2(void)
{
    short count;
    int end;
    unsigned char src_pal, dst_pal;
    int first;
    short start;
    short i, j;

    if (D_8009D820 & 3)
        field_trace_op(D_800A0C70, 7);
    count = field_get_byte(4, 7) + 1;
    src_pal = SCRIPT[3];
    dst_pal = SCRIPT[4];
    first = field_get_byte(1, 5);
    start = field_get_byte(2, 6);
    end = count + first;
    for (i = start, j = first; i <= end; j++, i++)
        D_80095DE0[dst_pal][i] = D_80095DE0[src_pal][j];
    for (j = end - start, i = first; j <= end; j++, i++)
        D_80095DE0[dst_pal][i] = D_80095DE0[src_pal][j];
    SCRIPT_POS += 8;
    return 0;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_op_rtpal2);
#endif

int field_op_adpal(void)
{
    short count;
    unsigned char src, dst;
    int r, g, b;
    short i;
    unsigned short c;
    short cr, cg, cb;

    if (D_8009D820 & 3)
        field_trace_op(D_800A0C78, 8);
    count = SCRIPT[9] + 1;
    src = field_get_byte(1, 4);
    dst = field_get_byte(2, 5);
    b = field_get_byte(3, 6);
    g = field_get_byte(4, 7);
    r = field_get_byte(5, 8);
    /* the deltas are signed bytes, widened to 16 bits */
    if (b & 0x80)
        b ^= 0xFF00;
    if (g & 0x80)
        g ^= 0xFF00;
    if (r & 0x80)
        r ^= 0xFF00;
    for (i = 0; i < count; i++) {
        c = D_80095DE0[src][i];
        cr = r + (c & 0x1F);
        if (cr > 0x1F)
            cr = 0x1F;
        if (cr < 0)
            cr = 0;
        cg = g + (c >> 5 & 0x1F);
        if (cg > 0x1F)
            cg = 0x1F;
        if (cg < 0)
            cg = 0;
        cb = b + (c >> 10 & 0x1F);
        if (cb > 0x1F)
            cb = 0x1F;
        if (cb < 0)
            cb = 0;
        D_80095DE0[dst][i] = cr | (cb << 10 | cg << 5) | (c & 0x8000);
        /* 0 is transparent: a colour that wasn't stays drawn */
        if (!D_80095DE0[dst][i] && c)
            D_80095DE0[dst][i] = 0x8000;
    }
    SCRIPT_POS += 10;
    return 0;
}

int field_op_adpal2(void)
{
    short count, end;
    unsigned char src_pal, dst_pal;
    int r, g, b;
    short i;
    short start;
    unsigned short c;
    short cr, cg, cb;

    if (D_8009D820 & 3)
        field_trace_op(D_800A0C78, 8);
    count = field_get_byte(6, 10) + 1;
    src_pal = SCRIPT[4];
    dst_pal = SCRIPT[5];
    start = field_get_byte(1, 6);
    b = field_get_byte(2, 7);
    g = field_get_byte(3, 8);
    r = field_get_byte(4, 9);
    /* the deltas are signed bytes, widened to 16 bits */
    if (b & 0x80)
        b ^= 0xFF00;
    if (g & 0x80)
        g ^= 0xFF00;
    if (r & 0x80)
        r ^= 0xFF00;
    for (i = start, end = start + count; i < end; i++) {
        c = D_80095DE0[src_pal][i];
        cr = r + (c & 0x1F);
        if (cr > 0x1F)
            cr = 0x1F;
        if (cr < 0)
            cr = 0;
        cg = g + (c >> 5 & 0x1F);
        if (cg > 0x1F)
            cg = 0x1F;
        if (cg < 0)
            cg = 0;
        cb = b + (c >> 10 & 0x1F);
        if (cb > 0x1F)
            cb = 0x1F;
        if (cb < 0)
            cb = 0;
        D_80095DE0[dst_pal][i] = cr | (cb << 10 | cg << 5) | (c & 0x8000);
        /* 0 is transparent: a colour that wasn't stays drawn */
        if (!D_80095DE0[dst_pal][i] && c)
            D_80095DE0[dst_pal][i] = 0x8000;
    }
    SCRIPT_POS += 11;
    return 0;
}

int field_op_mppal2(void)
{
    short count;
    unsigned char src, dst;
    unsigned int b;
    unsigned short g, r;
    short i;
    unsigned short c;
    unsigned int cr, cg, cb;

    if (D_8009D820 & 3)
        field_trace_op(D_800A0C80, 8);
    count = SCRIPT[9] + 1;
    src = field_get_byte(1, 4);
    dst = field_get_byte(2, 5);
    b = field_get_byte(3, 6);
    g = field_get_byte(4, 7);
    r = field_get_byte(5, 8);
    /* each component times its factor / 128, transparent colours kept */
    for (i = 0; i < count; i++) {
        c = D_80095DE0[src][i];
        if (!c)
            continue;
        cr = (unsigned)(r * ((short)c << 1 & 0x3E)) >> 7;
        cg = (unsigned)(g * (c >> 4 & 0x3F)) >> 7;
        cb = b * (c >> 9 & 0x3F) >> 7;
        if (cb > 0x1F)
            cb = 0x1F;
        if (cg > 0x1F)
            cg = 0x1F;
        if (cr > 0x1F)
            cr = 0x1F;
        D_80095DE0[dst][i] = cr | (cb << 10 | cg << 5) | (c & 0x8000);
        if (!D_80095DE0[dst][i])
            D_80095DE0[dst][i] = 0x8000;
    }
    SCRIPT_POS += 10;
    return 0;
}

int field_op_mppal(void)
{
    short count, end;
    unsigned char src_pal, dst_pal;
    unsigned int b;
    unsigned short g, r;
    short i;
    short start;
    unsigned short c;
    unsigned int cr, cg, cb;

    if (D_8009D820 & 3)
        field_trace_op(D_800A0C80, 8);
    count = field_get_byte(6, 10) + 1;
    src_pal = SCRIPT[4];
    dst_pal = SCRIPT[5];
    start = field_get_byte(1, 6);
    b = field_get_byte(2, 7);
    g = field_get_byte(3, 8);
    r = field_get_byte(4, 9);
    /* each component times its factor / 128, transparent colours kept */
    for (i = start, end = start + count; i < end; i++) {
        c = D_80095DE0[src_pal][i];
        if (!c)
            continue;
        cr = (unsigned)(r * ((short)c << 1 & 0x3E)) >> 7;
        cg = (unsigned)(g * (c >> 4 & 0x3F)) >> 7;
        cb = b * (c >> 9 & 0x3F) >> 7;
        if (cb > 0x1F)
            cb = 0x1F;
        if (cg > 0x1F)
            cg = 0x1F;
        if (cr > 0x1F)
            cr = 0x1F;
        D_80095DE0[dst_pal][i] = cr | (cb << 10 | cg << 5) | (c & 0x8000);
        if (!D_80095DE0[dst_pal][i])
            D_80095DE0[dst_pal][i] = 0x8000;
    }
    SCRIPT_POS += 11;
    return 0;
}

void field_player_from_party(void)
{
    unsigned char member, entity;

    member = D_8009CBDC.banks[0x109 + 0];
    if (member == 0xFF)
        return;
    entity = D_8009AD30[member];
    if (entity == 0xFF)
        return;
    if (D_8007EB98[entity] == 0xFF)
        return;
    D_8009C6E0->player = D_8007EB98[entity];
}

static const char D_800A0C68[] = "cppal";

#if !defined(NATIVE) || defined(NON_MATCHING)
static const char D_800A0C70[] = "rtpal";
#endif

static const char D_800A0C78[] = "adpal";

static const char D_800A0C80[] = "mppal";

int field_op_pc(void)
{
    unsigned char character;
    int i;

    if (D_8009D820 & 3)
        field_trace_op("pc", 1);
    character = SCRIPT[1];
    D_8009AD30[character] = D_800722C4;
    for (i = 0; i < 3; i++) {
        if (D_8009CBDC.banks[0x109 + i] == character) {
            /* the leader is the player; the others follow hidden */
            if (i) {
                MODEL(D_800722C4)->visible = 0;
                MODEL(D_800722C4)->solid_off = 1;
                MODEL(D_800722C4)->talk_off = 1;
            } else {
                D_8009C6E0->player = D_8007EB98[D_800722C4];
            }
            SCRIPT_POS += 2;
            return 0;
        }
    }
    D_8009AD30[character] = D_800722C4;
    MODEL(D_800722C4)->visible = 0;
    MODEL(D_800722C4)->solid_off = 1;
    MODEL(D_800722C4)->talk_off = 1;
    SCRIPT_POS += 2;
    return 0;
}

#ifdef NON_MATCHING
/* The game recomputes 1 << c inside the second loop and masks c at each use; GCC hoists the shift. */
int field_op_prtyp(void)
{
    unsigned char character;
    int i;

    if (D_8009D820 & 3)
        field_trace_op("prtyp", 1);
    character = SCRIPT[1];
    for (i = 0; i < 3; i++) {
        if (D_8009CBDC.banks[0x109 + i] == character) {
            SCRIPT_POS += 2;
            field_player_from_party();
            field_party_to_save(0);
            return 0;
        }
    }
    for (i = 0; i < 3; i++) {
        if (D_8009CBDC.banks[0x109 + i] == 0xFF) {
            D_8009CBDC.banks[0x109 + i] = character;
            if (character != 0xFF)
                D_8009CBDC.joined |= 1 << character;
            if (D_8009D820 & 3)
                field_trace_value("p+ ef=", D_8009AD30[character], 2);
            goto done;
        }
    }
    /* no empty slot: the third member is replaced */
    D_8009CBDC.banks[0x109 + 2] = character;
    if (character != 0xFF)
        D_8009CBDC.joined |= 1 << character;
    if (D_8009D820 & 3)
        field_trace_value("p+ lf=", D_8009AD30[character], 2);
done:
    SCRIPT_POS += 2;
    field_player_from_party();
    field_party_to_save(1);
    return 0;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_op_prtyp);
#endif

int field_op_prtym(void)
{
    int i;
    unsigned char member;

    if (D_8009D820 & 3)
        field_trace_op("prtym", 1);
    member = SCRIPT[1];
    for (i = 0; i < 3; i++) {
        if (D_8009CBDC.banks[0x109 + i] == member) {
            D_8009CBDC.banks[0x109 + i] = 0xFF;
            field_party_to_save(1);
            field_player_from_party();
            SCRIPT_POS += 2;
            return 0;
        }
    }
    field_party_to_save(1);
    field_player_from_party();
    SCRIPT_POS += 2;
    return 0;
}

int field_op_prtye(void)
{
    unsigned char list[3];
    int i;

    if (D_8009D820 & 3)
        field_trace_op("prtye", 3);
    for (i = 0; i < 3; i++)
        list[i] = SCRIPT[i + 1];
    field_party_set(list);
    SCRIPT_POS += 4;
    return 0;
}

int field_op_sptye(void)
{
    unsigned char list[3];
    int i;

    if (D_8009D820 & 3)
        field_trace_op("sptye", 5);
    for (i = 0; i < 3; i++)
        list[i] = field_get_byte(i + 1, i + 3);
    field_party_set(list);
    SCRIPT_POS += 6;
    return 0;
}

int field_op_gptye(void)
{
    int i;

    if (D_8009D820 & 3)
        field_trace_op("gptye", 5);
    for (i = 0; i < 3; i++)
        field_set_byte(i + 1, i + 3, D_8009CBDC.banks[0x109 + i]);
    SCRIPT_POS += 6;
    return 0;
}

/* Sets the party from a list of three (0xFE in it means none): members already in keep their slots. */
#ifdef NON_MATCHING
/* In the last loop the game loads list[i] again for the joined shift; GCC reuses the compare's load. */
void field_party_set(unsigned char *list)
{
    int i, j;

    for (i = 0; i < 3; i++) {
        if (list[i] == 0xFF)
            continue;
        for (j = 0; j < 3; j++) {
            if (list[i] == D_8009CBDC.banks[0x109 + j])
                D_8009CBDC.banks[0x109 + j] = 0xFF;
        }
    }
    for (i = 0; i < 3; i++) {
        if (D_8009CBDC.banks[0x109 + i] == 0xFF)
            continue;
        for (j = 0; j < 3; j++) {
            if (list[j] == 0xFF) {
                list[j] = D_8009CBDC.banks[0x109 + i];
                j = 3;
            }
        }
    }
    for (i = 0; i < 3; i++) {
        if (list[i] == 0xFE)
            list[i] = 0xFF;
        D_8009CBDC.banks[0x109 + i] = list[i];
        if (list[i] != 0xFF)
            D_8009CBDC.joined |= 1 << list[i];
    }
    field_party_to_save(1);
    field_player_from_party();
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_party_set);
#endif

void field_party_diff(unsigned char *from, unsigned char *to, unsigned char *added, unsigned char *dropped)
{
    int i, j;

    for (i = 0; i < 3; i++) {
        added[i] = 0xFF;
        dropped[i] = 0xFF;
    }
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            if (to[i] == from[j])
                goto kept;
        }
        *added++ = to[i];
    kept:;
    }
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            if (from[i] == to[j])
                goto stays;
        }
        *dropped++ = from[i];
    stays:;
    }
}

/* The save's party made the scripts' one, members kept in their slots. */
void field_party_to_save(int unused)
{
    unsigned char added[8], dropped[8];

    field_party_diff(D_8009CBDC.party, &D_8009CBDC.banks[0x109], added, dropped);
    field_party_drop(D_8009CBDC.party, dropped);
    field_party_fill(D_8009CBDC.party, added);
    D_80071E34 = 1;
}

/* The scripts' party made the save's one. */
void field_party_from_save(void)
{
    unsigned char added[8], dropped[8];

    field_party_diff(&D_8009CBDC.banks[0x109], D_8009CBDC.party, added, dropped);
    field_party_drop(&D_8009CBDC.banks[0x109], dropped);
    field_party_fill(&D_8009CBDC.banks[0x109], added);
}

void field_party_drop(unsigned char *party, unsigned char *dropped)
{
    int i, j;

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            if (dropped[i] == party[j])
                party[j] = 0xFF;
        }
    }
}

void field_party_fill(unsigned char *party, unsigned char *added)
{
    int i, j;

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            if (party[j] == 0xFF) {
                party[j] = added[i];
                break;
            }
        }
    }
}

int field_op_prtyq(void)
{
    int i;
    unsigned char character;

    if (D_8009D820 & 3)
        field_trace_op("prtyq", 2);
    character = SCRIPT[1];
    for (i = 0; i < 3; i++) {
        if (D_8009CBDC.banks[0x109 + i] == character) {
            if (D_8009D820 & 3)
                field_trace_value("prty=TRUE", 0, 0);
            SCRIPT_POS += 3;
            return 0;
        }
    }
    if (D_8009D820 & 3)
        field_trace_value("prty=FALSE", 0, 0);
    SCRIPT_POS += SCRIPT[2] + 2;
    return 0;
}

int field_op_membq(void)
{
    if (D_8009D820 & 3)
        field_trace_op("membq", 2);
    if (D_8009CBDC.joined >> SCRIPT[1] & 1) {
        if (D_8009D820 & 3)
            field_trace_value("memb=TRUE", 0, 0);
        SCRIPT_POS += 3;
        return 0;
    }
    if (D_8009D820 & 3)
        field_trace_value("memb=FALSE", 0, 0);
    SCRIPT_POS += SCRIPT[2] + 2;
    return 0;
}

int field_op_mmb(void)
{
    short character;
    short i;

    if (D_8009D820 & 3)
        field_trace_op("mmb+-", 3);
    character = SCRIPT[2];
    if (SCRIPT[1]) {
        D_8009CBDC.joined |= 1 << character;
    } else {
        D_8009CBDC.joined &= ~(1 << character);
        for (i = 0; i < 3; i++) {
            if (D_8009CBDC.banks[0x109 + i] == character)
                D_8009CBDC.banks[0x109 + i] = 0xFF;
        }
    }
    SCRIPT_POS += 3;
    return 0;
}

int field_op_mmblk(void)
{
    if (D_8009D820 & 3)
        field_trace_op("mmblk", 3);
    D_8009CBDC.locked |= 1 << SCRIPT[1];
    SCRIPT_POS += 2;
    return 0;
}

int field_op_mmbuk(void)
{
    if (D_8009D820 & 3)
        field_trace_op("mmbuk", 3);
    D_8009CBDC.locked &= ~(1 << SCRIPT[1]);
    SCRIPT_POS += 2;
    return 0;
}

int field_op_solid(void)
{
    if (D_8009D820 & 3)
        field_trace_op("solid", 1);
    if (D_8007EB98[D_800722C4] != 0xFF)
        MODEL(D_800722C4)->solid_off = SCRIPT[1];
    SCRIPT_POS += 2;
    return 0;
}

int field_op_vwoft(void)
{
    if (D_8009D820 & 3)
        field_trace_op("vwoft", 6);
    if (!SCRIPT[6]) {
        D_8009C6E0->view_offset = field_get_word(1, 2);
        D_8009C6E0->view_frames = 0;
        D_8009C6E0->view_frame = 0;
        D_8009C6E0->view_ease = 0;
        D_8009C6E0->view_from = 0;
        D_8009C6E0->view_to = 0;
        SCRIPT_POS += 7;
        return 0;
    }
    D_8009C6E0->view_from = D_8009C6E0->view_offset;
    D_8009C6E0->view_to = field_get_word(1, 2);
    D_8009C6E0->view_frames = field_get_word(2, 4);
    D_8009C6E0->view_ease = SCRIPT[6];
    D_8009C6E0->view_frame = 0;
    SCRIPT_POS += 7;
    return 0;
}

int field_op_join(void)
{
    unsigned char member;
    short done1, done2;
    short i;

    if (D_8009D820 & 3)
        field_trace_op("join", 1);
    D_800E48F0 = D_800722C4;
    done1 = D_8009CBDC.banks[0x109 + 1] != 0xFF ? field_join_step(D_8009AD30[D_8009CBDC.banks[0x109 + 1]], SCRIPT[1]) : 1;
    done2 = D_8009CBDC.banks[0x109 + 2] != 0xFF ? field_join_step(D_8009AD30[D_8009CBDC.banks[0x109 + 2]], SCRIPT[1]) : 1;
    if (done1 && done2) {
        for (i = 0; i < 3; i++) {
            member = D_8009CBDC.banks[0x109 + i];
            if (member == 0xFF)
                continue;
            D_80081D90[D_8009AD30[member]] = 0;
            /* the leader is solid again */
            if (i == 0 && D_8009AD30[member] != 0xFF)
                MODEL(D_8009AD30[member])->solid_off = 0;
        }
        D_8009C6E0->player_locked = D_80081DC4;
        SCRIPT_POS += 2;
        D_800E48F0 = 0xFF;
        return 0;
    }
    D_8009C6E0->player_locked = 1;
    if (D_8009CBDC.banks[0x109 + 0] != 0xFF) {
        unsigned char leader = D_8009AD30[D_8009CBDC.banks[0x109 + 0]];

        if (leader == 0xFF)
            return 1;
        D_80081D90[leader] = 1;
        MODEL(leader)->move_mode = 0;
        MODEL(leader)->move_state = 0;
        MODEL(leader)->solid_off = 1;
    }
    return 1;
}

#ifdef NON_MATCHING
/* Only the four x/y sign extensions: the game's `sll s1, v0; sra s1, s1` against `sll v0, v0; sra s1, v0`. */
int field_op_split(void)
{
    unsigned char member;
    int x, y;
    short done1, done2;
    short i;

    if (D_8009D820 & 3)
        field_trace_op("split", 8);
    D_800E48F0 = D_800722C4;
    if ((done1 = D_8009CBDC.banks[0x109 + 1]) == 0xFF) {
        done1 = 1;
    } else {
        x = field_get_word(1, 4);
        y = field_get_word(2, 6);
        done1 = field_split_step(D_8009AD30[done1], x, y, field_get_byte(3, 8), SCRIPT[0xE]);
    }
    if ((done2 = D_8009CBDC.banks[0x109 + 2]) == 0xFF) {
        done2 = 1;
    } else {
        x = field_get_word(4, 9);
        y = field_get_word(5, 11);
        done2 = field_split_step(D_8009AD30[done2], x, y, field_get_byte(6, 13), SCRIPT[0xE]);
    }
    if (done1 && done2) {
        for (i = 0; i < 3; i++) {
            member = D_8009CBDC.banks[0x109 + i];
            if (member == 0xFF)
                continue;
            D_80081D90[D_8009AD30[member]] = 0;
            /* the leader is solid again */
            if (i == 0 && D_8009AD30[member] != 0xFF)
                MODEL(D_8009AD30[member])->solid_off = 0;
        }
        D_8009C6E0->player_locked = D_80081DC4;
        SCRIPT_POS += 15;
        D_800E48F0 = 0xFF;
        return 0;
    }
    D_8009C6E0->player_locked = 1;
    if (D_8009CBDC.banks[0x109 + 0] != 0xFF) {
        unsigned char leader = D_8009AD30[D_8009CBDC.banks[0x109 + 0]];

        if (leader == 0xFF)
            return 1;
        D_80081D90[leader] = 1;
        MODEL(leader)->move_mode = 0;
        MODEL(leader)->move_state = 0;
        MODEL(leader)->solid_off = 1;
    }
    return 1;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_op_split);
#endif

/* join's step for one member: turn to the leader, walk to it, then hide. 1 once gone. */
short field_join_step(short entity, short speed)
{
    VECTOR from, to;
    int distance;
    short leader;

    if (D_8009CBDC.banks[0x109 + 0] == 0xFF)
        return 1;
    leader = D_8009AD30[D_8009CBDC.banks[0x109 + 0]];
    if (D_8009D820 & 3) {
        field_trace_value("join p0=", leader, 2);
        if (D_8009D820 & 3)
            field_trace_value("join p1=", entity, 2);
    }
    if (leader == 0xFF || entity == 0xFF)
        return 1;
    switch (D_80081D90[entity]) {
    case 0:
        from.vx = MODEL(entity)->x >> 12;
        from.vy = MODEL(entity)->y >> 12;
        from.vz = MODEL(entity)->z >> 12;
        to.vx = MODEL(leader)->x >> 12;
        to.vy = MODEL(leader)->y >> 12;
        to.vz = MODEL(leader)->z >> 12;
        field_model_set_turn(entity, MODEL(entity)->facing, field_direction_to(&from, &to, &distance));
        D_80081D90[entity] = 2;
        break;
    case 1:
        if (field_model_end_move(entity)) {
            MODEL(entity)->solid_off = 1;
            MODEL(entity)->talk_off = 1;
            MODEL(entity)->visible = 0;
            D_80081D90[entity] = 3;
            return 1;
        }
        break;
    case 2:
        if (field_model_end_turn(entity)) {
            field_member_walk_start(entity, MODEL(leader)->x >> 12, MODEL(leader)->y >> 12, speed, 0);
            D_80081D90[entity] = 1;
            if (D_8009D820 & 3)
                field_trace_value("end setmove", 0, 0);
        }
        break;
    case 3:
        return 1;
    }
    return 0;
}

/* split's step for one member: walk to (x, y), then turn to the direction. 1 once there. */
short field_split_step(short entity, short x, short y, unsigned char direction, short speed)
{
    if (D_8009D820 & 3)
        field_trace_value("split p1=", entity, 2);
    if (entity == 0xFF)
        return 1;
    switch (D_80081D90[entity]) {
    case 0:
        field_member_walk_start(entity, x, y, speed, 1);
        D_80081D90[entity] = 1;
        break;
    case 1:
        if (field_model_end_move(entity)) {
            MODEL(entity)->solid_off = 0;
            MODEL(entity)->talk_off = 0;
            field_model_set_turn(entity, MODEL(entity)->facing, direction);
            D_80081D90[entity] = 2;
        }
        break;
    case 2:
        if (field_model_end_turn(entity)) {
            D_80081D90[entity] = 3;
            return 1;
        }
        break;
    case 3:
        return 1;
    }
    return 0;
}

/* Starts a party member's walk to (x, y), from the leader's place if from_leader. */
#ifdef NON_MATCHING
/* The animation end only: the game computes m * 0x84 after the model file and adds data and anims the other way round. */
void field_member_walk_start(short entity, short x, short y, short speed, unsigned short from_leader)
{
    VECTOR from, to;
    int distance;
    short leader;

    if (D_8009CBDC.banks[0x109 + 0] == 0xFF)
        return;
    leader = D_8009AD30[D_8009CBDC.banks[0x109 + 0]];
    if (leader == 0xFF)
        return;
    if (D_8009D820 & 3) {
        field_trace_value("set move x=", x, 4);
        if (D_8009D820 & 3)
            field_trace_value("set move y=", y, 4);
    }
    MODEL(entity)->visible = 1;
    MODEL(entity)->solid_off = 1;
    MODEL(entity)->talk_off = 1;
    if (from_leader) {
        MODEL(entity)->x = MODEL(leader)->x;
        MODEL(entity)->y = MODEL(leader)->y;
        MODEL(entity)->z = MODEL(leader)->z;
        MODEL(entity)->triangle = MODEL(leader)->triangle;
    }
    MODEL(entity)->reach = 0;
    MODEL(entity)->keep_facing = 0;
    MODEL(entity)->to_x = x << 12;
    MODEL(entity)->to_y = y << 12;
    D_800E42A8[D_8007EB98[entity]] = MODEL(entity)->speed;
    from.vx = MODEL(entity)->x >> 12;
    from.vy = MODEL(entity)->y >> 12;
    from.vz = MODEL(entity)->z >> 12;
    to.vx = x;
    to.vy = y;
    to.vz = MODEL(entity)->z >> 12;
    field_direction_to(&from, &to, &distance);
    MODEL(entity)->speed = (distance << 8) / speed;
    /* long walks run */
    if (MODEL(entity)->speed > 0x600) {
        if (MODEL(entity)->anim != 2) {
            MODEL(entity)->anim = 2;
            MODEL(entity)->anim_speed = 0x10;
        MODEL(entity)->frame = 0;
        MODEL(entity)->last_frame = *(unsigned short *)(D_8004A62C->figures[D_8008357C[D_8007EB98[entity]].slot].base + D_8004A62C->figures[D_8008357C[D_8007EB98[entity]].slot].anims + D_80074EA4[D_8007EB98[entity]].anim * 16) - 1;
        }
    } else {
        if (MODEL(entity)->anim != 1) {
            MODEL(entity)->anim = 1;
            MODEL(entity)->anim_speed = 0x10;
        MODEL(entity)->frame = 0;
        MODEL(entity)->last_frame = *(unsigned short *)(D_8004A62C->figures[D_8008357C[D_8007EB98[entity]].slot].base + D_8004A62C->figures[D_8008357C[D_8007EB98[entity]].slot].anims + D_80074EA4[D_8007EB98[entity]].anim * 16) - 1;
        }
    }
    D_800756E8[D_8007EB98[entity]] = 1;
    MODEL(entity)->move_mode = 1;
    MODEL(entity)->move_state = 0;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_member_walk_start);
#endif

int field_model_end_move(short entity)
{
    if (D_8009C544[D_8007EB98[entity]].move_state != 2)
        return 0;
    if (D_8009D820 & 3)
        field_trace_value("end move", 0, 0);
    D_8009C544[D_8007EB98[entity]].move_mode = 0;
    D_8009C544[D_8007EB98[entity]].move_state = 0;
    D_800756E8[D_8007EB98[entity]] = 0;
    D_8009C544[D_8007EB98[entity]].speed = D_800E42A8[D_8007EB98[entity]];
    return 1;
}

void field_model_set_turn(int entity, int from, int to)
{
    FieldModel *m;
    short diff;

    if (D_8009D820 & 3)
        field_trace_value("set turn=", to & 0xFF, 2);
    if (D_8007EB98[(short)entity] == 0xFF)
        return;
    D_8009C544[D_8007EB98[(short)entity]].turn_from = from & 0xFF;
    D_8009C544[D_8007EB98[(short)entity]].turn_ease = 2;
    D_8009C544[D_8007EB98[(short)entity]].turn_frame = 0;
    D_8009C544[D_8007EB98[(short)entity]].turn_frames = 16;
    D_8009C544[D_8007EB98[(short)entity]].turn_to = to & 0xFF;
    m = &D_8009C544[D_8007EB98[(short)entity]];
    diff = m->turn_to - m->turn_from;
    if (diff < 0)
        diff = ~diff + 1;
    if (diff > 128) {
        if ((short)m->turn_to > (short)m->turn_from)
            m->turn_to -= 256;
        else
            m->turn_to += 256;
    }
}

int field_model_end_turn(short entity)
{
    if (D_8007EB98[entity] == 0xFF)
        return 1;
    if (D_8009C544[D_8007EB98[entity]].turn_ease != 3)
        return 0;
    if (D_8009D820 & 3)
        field_trace_value("end turn", 0, 0);
    D_8009C544[D_8007EB98[entity]].turn_ease = 0;
    D_8009C544[D_8007EB98[entity]].turn_frame = 0;
    D_8009C544[D_8007EB98[entity]].turn_frames = 0;
    return 1;
}

int field_op_fade(void)
{
    if (D_8009D820 & 3)
        field_trace_op("fade", 8);
    D_8009C6E0->fade_type = OP(7);
    switch (D_8009C6E0->fade_type) {
    case 0:
        break;
    case 1:
    case 5:
    case 7:
    case 9:
        D_8009C6E0->fade_level = OP(8) + 1;
        break;
    case 2:
    case 6:
    case 8:
    case 10:
        D_8009C6E0->fade_level = OP(8);
        break;
    }
    D_8009C6E0->fade_end = OP(6);
    D_8009C6E0->fade_r = field_get_byte(1, 3) & 0xFF;
    D_8009C6E0->fade_g = field_get_byte(2, 4) & 0xFF;
    D_8009C6E0->fade_b = field_get_byte(4, 5) & 0xFF;
    D_800831FC[D_800722C4] += 9;
    return 0;
}

int field_op_nfade(void)
{
    if (D_8009D820 & 3)
        field_trace_op("nfade", 8);
    D_8009C6E0->fade_type = OP(3);
    D_8009C6E0->nfade_r = field_get_byte(1, 4) & 0xFF;
    D_8009C6E0->nfade_g = field_get_byte(2, 5) & 0xFF;
    D_8009C6E0->nfade_b = field_get_byte(3, 6) & 0xFF;
    D_8009C6E0->fade_level = 0;
    D_8009C6E0->fade_end = field_get_word(4, 7);
    D_800831FC[D_800722C4] += 9;
    return 0;
}

int field_op_fadew(void)
{
    if (D_8009D820 & 3)
        field_trace_op("fadew", 0);
    switch (D_8009C6E0->fade_type) {
    case 0:
    case 4:
        break;
    case 1:
    case 5:
    case 7:
    case 9:
        if (!D_8009C6E0->fade_level)
            break;
        return 1;
    case 2:
    case 6:
    case 8:
    case 10:
        if (D_8009C6E0->fade_level >= 0xFF)
            break;
        return 1;
    default:
        if (D_8009C6E0->fade_level == D_8009C6E0->fade_end)
            break;
        return 1;
    }
    D_800831FC[D_800722C4] += 1;
    return 0;
}

int field_op_idlck(void)
{
    short tri;
    int byte, bit;

    if (D_8009D820 & 3)
        field_trace_op("idlck", 3);
    tri = OP(1) | OP(2) << 8;
    byte = tri / 8;
    bit = tri - byte * 8;
    if (OP(3))
        D_8009C6E0->locked_tris[byte] |= 1 << bit;
    else
        D_8009C6E0->locked_tris[byte] &= ~(1 << bit);
    D_800831FC[D_800722C4] += 4;
    return 0;
}

#ifdef NON_MATCHING
/* Only `andi v0` and `li a0, 2` swap after the first call (scheduling). */
int field_op_gwcol(void)
{
    int i;

    if (D_8009D820 & 3)
        field_trace_op("gwcol", 6);
    i = (field_get_byte(1, 3) & 0xFF) * 3;
    field_set_byte(2, 4, D_80049208[i]);
    field_set_byte(3, 5, D_80049208[i + 1]);
    field_set_byte(4, 6, D_80049208[i + 2]);
    D_800831FC[D_800722C4] += 7;
    return 0;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_op_gwcol);
#endif

#ifdef NON_MATCHING
/* Only `andi v0` and `li a0, 2` swap after the first call (scheduling), as gwcol. */
int field_op_swcol(void)
{
    int i;

    if (D_8009D820 & 3)
        field_trace_op("swcol", 6);
    i = (field_get_byte(1, 3) & 0xFF) * 3;
    D_80049208[i] = field_get_byte(2, 4);
    D_80049208[i + 1] = field_get_byte(3, 5);
    D_80049208[i + 2] = field_get_byte(4, 6);
    D_800831FC[D_800722C4] += 7;
    return 0;
}
#else
INCLUDE_ASM("asm/overlay/field/nonmatchings/field", field_op_swcol);
#endif

int field_op_lstmp(void)
{
    if (D_8009D820 & 3)
        field_trace_op("lstmp", 2);
    field_set_word(2, 2, D_8009C6E0->last_tri);
    D_800831FC[D_800722C4] += 3;
    return 0;
}

int field_op_shake(void)
{
    unsigned char axes;

    if (D_8009D820 & 3)
        field_trace_op("shake", 7);
    axes = OP(3);
    if (axes & 1) {
        D_8009C6E0->shake_x.mode = 1;
        D_8009C6E0->shake_x.amplitude = field_get_byte(1, 4) & 0xFF;
        D_8009C6E0->shake_x.frames = field_get_byte(2, 5) & 0xFF;
    } else {
        D_8009C6E0->shake_x.mode = 0;
    }
    if (axes & 2) {
        D_8009C6E0->shake_y.mode = 1;
        D_8009C6E0->shake_y.amplitude = field_get_byte(3, 6) & 0xFF;
        D_8009C6E0->shake_y.frames = field_get_byte(4, 7) & 0xFF;
    } else {
        D_8009C6E0->shake_y.mode = 0;
    }
    D_800831FC[D_800722C4] += 8;
    return 0;
}

int field_op_stitm(void)
{
    unsigned short item;

    if (D_8009D820 & 3)
        field_trace_op("stitm", 4);
    item = (field_get_byte(2, 4) & 0xFF) << 9;
    item |= field_get_word(1, 2);
    if (D_8009D820 & 3)
        field_trace_value("S item=", item, 4);
    func_80025380(item);
    D_800831FC[D_800722C4] += 5;
    return 0;
}

int field_op_dlitm(void)
{
    unsigned short item;

    if (D_8009D820 & 3)
        field_trace_op("dlitm", 4);
    item = (field_get_byte(2, 4) & 0xFF) << 9;
    item |= field_get_word(1, 2);
    if (D_8009D820 & 3)
        field_trace_value("G item=", item, 4);
    func_80025288(item);
    D_800831FC[D_800722C4] += 5;
    return 0;
}

int field_op_ckitm(void)
{
    unsigned short have;

    if (D_8009D820 & 3)
        field_trace_op("ckitm", 4);
    have = func_80025310(field_get_word(1, 2));
    if (D_8009D820 & 3)
        field_trace_value("C item=", have, 4);
    if (have == 0xFFFF)
        have = 0;
    field_set_byte(2, 4, have >> 9);
    D_800831FC[D_800722C4] += 5;
    return 0;
}

int field_op_spcal(void)
{
    int i;
    unsigned char *name;
    unsigned short base, len;

    if (D_8009D820 & 3)
        field_trace_op("spcal", 8);
    switch (OP(1)) {
    case 0xFF:
        if (D_8009D820 & 3)
            field_trace_op("clitm", 8);
        for (i = 0; i < 0x200; i++)
            func_80025288(i | 99U << 9);
        D_800831FC[D_800722C4] += 2;
        return 0;
    case 0xFE:
        if (D_8009D820 & 3)
            field_trace_op("rsglb", 8);
        func_80033A90();
        D_800831FC[D_800722C4] += 2;
        return 0;
    case 0xFD:
        if (D_8009D820 & 3)
            field_trace_op("spcnm", 8);
        field_set_char_name(OP(2), OP(3));
        D_800831FC[D_800722C4] += 4;
        return 0;
    case 0xFC:
        if (D_8009D820 & 3)
            field_trace_op("mvlck", 2);
        D_800716CC = OP(2);
        D_800831FC[D_800722C4] += 3;
        return 0;
    case 0xFB:
        if (D_8009D820 & 3)
            field_trace_op("btlck", 2);
        D_80071E30 = OP(2);
        D_800831FC[D_800722C4] += 3;
        return 0;
    case 0xFA:
        if (D_8009D820 & 3)
            field_trace_op("flitm", 8);
        for (i = 0; i < 0x200; i++)
            func_80025380(i | 99U << 9);
        D_800831FC[D_800722C4] += 2;
        return 0;
    case 0xF9:
        if (D_8009D820 & 3)
            field_trace_op("flmat", 8);
        for (i = 0; i < 80; i++)
            func_8002542C(i);
        D_800831FC[D_800722C4] += 2;
        return 0;
    case 0xF8:
        if (D_8009D820 & 3)
            field_trace_op("smspd", 3);
        D_8009CBDC.message_speed = ~field_get_byte(4, 3);
        D_800831FC[D_800722C4] += 4;
        return 0;
    case 0xF7:
        if (D_8009D820 & 3)
            field_trace_op("gmspd", 3);
        field_set_byte(4, 3, ~D_8009CBDC.message_speed);
        D_800831FC[D_800722C4] += 4;
        return 0;
    case 0xF6:
        if (D_8009D820 & 3)
            field_trace_op("pname", 8);
        name = func_800257CC(field_get_byte(3, 3) & 0xFF);
        base = 0;
        len = OP(5);
        /* the bank's place in the saved variables, as func_800BEE10 has them */
        switch (OP(2) & 0xF) {
        case 15:
            base += 0x100;
        case 13:
            base += 0x100;
        case 11:
            base += 0x100;
        case 3:
            base += 0x100;
        }
        for (i = 0; i < len; i++)
            D_8009CBDC.banks[base + i] = *name++;
        D_8009CBDC.banks[base + i] = 0xFF;
        D_800831FC[D_800722C4] += 6;
        return 0;
    case 0xF5:
        if (D_8009D820 & 3)
            field_trace_op("arrow", 8);
        D_80071C1C = OP(2);
        D_800831FC[D_800722C4] += 3;
        return 0;
    default:
        if (D_8009D820 & 3)
            field_trace_op("?????", 8);
        D_800831FC[D_800722C4] += 2;
        return 0;
    }
    return 0;
}

int field_op_bgscr(void)
{
    if (D_8009D820 & 3)
        field_trace_op("bgscr", 8);
    switch (OP(2)) {
    case 2:
        D_8009C6E0->bg_scroll[0] = field_get_word(1, 3);
        D_8009C6E0->bg_scroll[1] = field_get_word(2, 5);
        break;
    case 3:
        D_8009C6E0->bg_scroll[2] = field_get_word(1, 3);
        D_8009C6E0->bg_scroll[3] = field_get_word(2, 5);
        break;
    }
    D_800831FC[D_800722C4] += 7;
    return 0;
}

int field_op_bgdph(void)
{
    if (D_8009D820 & 3)
        field_trace_op("bgdph", 8);
    switch (OP(2)) {
    case 2:
        D_8009C6E0->bg_depth[1] = field_get_word(1, 3);
        break;
    case 3:
        D_8009C6E0->bg_depth[0] = field_get_word(1, 3);
        break;
    }
    D_800831FC[D_800722C4] += 5;
    return 0;
}

int field_op_smtra(void)
{
    int materia;

    if (D_8009D820 & 3)
        field_trace_op("smtra", 6);
    materia = field_get_byte(1, 3) & 0xFF;
    materia |= (field_get_byte(2, 4) & 0xFF) << 8;
    materia |= (field_get_byte(3, 5) & 0xFF) << 16;
    if (func_8002542C(materia | field_get_byte(4, 6) << 24) == -1)
        D_8009CBDC.banks[0x31F] = 0;
    else
        D_8009CBDC.banks[0x31F] = 1;
    D_800831FC[D_800722C4] += 7;
    return 0;
}

int field_op_dmtra(void)
{
    int materia;

    if (D_8009D820 & 3)
        field_trace_op("dmtra", 7);
    materia = field_get_byte(1, 3) & 0xFF;
    materia |= (field_get_byte(2, 4) & 0xFF) << 8;
    materia |= (field_get_byte(3, 5) & 0xFF) << 16;
    materia |= field_get_byte(4, 6) << 24;
    func_80025648(materia, OP(7));
    D_800831FC[D_800722C4] += 8;
    return 0;
}

int field_op_cmtra(void)
{
    int materia;

    if (D_8009D820 & 3)
        field_trace_op("cmtra", 8);
    materia = field_get_byte(1, 4) & 0xFF;
    materia |= (field_get_byte(2, 5) & 0xFF) << 8;
    materia |= (field_get_byte(3, 6) & 0xFF) << 16;
    materia |= field_get_byte(4, 7) << 24;
    field_set_byte(6, 9, func_80025650(materia, OP(8)));
    D_800831FC[D_800722C4] += 10;
    return 0;
}

int field_op_menu(void)
{
    if (D_8009D820 & 3)
        field_trace_op(D_800A0F38, 3);
    if (D_8009D820 & 3)
        field_trace_value(D_800A0848, D_8009C6E0->request, 2);
    if (!D_8009C6E0->request) {
        D_8009C6E0->request = OP(2);
        D_8009C6E0->map = field_get_byte(2, 3) & 0xFF;
        D_8007EBE0 = 1;
        D_8009C6E0->result = 0;
        /* menu 9 with no argument opens straight away */
        if ((*(int *)D_8009C6E0 /* request and map in one load */ & ~0xFF) == 0x900)
            D_800831FC[D_800722C4] += 4;
        return 1;
    }
    if (D_8009C6E0->request == OP(2)) {
        if (D_8009D820 & 3)
            field_trace_value(D_800A08D0, D_8009C6E0->result, 1);
        if (D_8009C6E0->result == 2) {
            D_800831FC[D_800722C4] += 4;
            D_8009C6E0->request = 0;
            D_8009C6E0->result = 0;
            field_party_from_save();
            return 0;
        }
    } else if (OP(2) == 0x14 && D_8009C6E0->request == 4) {
        D_8009C6E0->request = OP(2);
        D_8009C6E0->result = 0;
    }
    return 1;
}

int field_op_menu_4A(void)
{
    if (D_8009D820 & 3)
        field_trace_op(D_800A0F38, 1);
    D_8009C6E0->menu_off = OP(1);
    D_800831FC[D_800722C4] += 2;
    return 0;
}

static const char D_800A0F38[] = "menu";

int field_op_getpc(void)
{
    int slot;

    if (D_8009D820 & 3)
        field_trace_op("getpc", 3);
    slot = OP(2);
    if (slot < 3)
        field_set_byte(2, 3, D_8009CBDC.party[slot]);
    D_800831FC[D_800722C4] += 4;
    return 0;
}

int field_op_mpara(void)
{
    int set, i;

    if (D_8009D820 & 3)
        field_trace_op("mpara", 4);
    set = OP(2);
    i = field_get_byte(1, 3) & 0xFF;
    D_800E4214[set][i] = OP(1) & 0xF;
    D_800E4D48[set][i] = OP(4);
    D_800831FC[D_800722C4] += 5;
    return 0;
}

int field_op_mpra2(void)
{
    int set, i;

    if (D_8009D820 & 3)
        field_trace_op("mpra2", 5);
    set = OP(2);
    i = field_get_byte(1, 3) & 0xFF;
    D_800E4214[set][i] = OP(1) & 0xF;
    D_800E4D48[set][i] = OP(4);
    D_800E4D48[set][i] |= OP(5) << 8;
    D_800831FC[D_800722C4] += 6;
    return 0;
}

int field_op_sin(void)
{
    int v;

    if (D_8009D820 & 3)
        field_trace_op("sin", 8);
    v = rsin((short)field_get_word(1, 3));
    v *= (short)field_get_word(2, 5);
    v += (short)field_get_word(3, 7);
    field_set_word(4, 9, v >> 12);
    D_800831FC[D_800722C4] += 10;
    return 0;
}

int field_op_cos(void)
{
    int v;

    if (D_8009D820 & 3)
        field_trace_op("cos", 8);
    v = rcos((short)field_get_word(1, 3));
    v *= (short)field_get_word(2, 5);
    v += (short)field_get_word(3, 7);
    field_set_word(4, 9, v >> 12);
    D_800831FC[D_800722C4] += 10;
    return 0;
}

void field_party_update(void)
{
    short i;

    for (i = 0; i < 3; i++) {
        if (D_8009CBDC.party[i] != 0xFF) {
            func_80020058(i);
            member_update(i);
        }
    }
    party_effects_sum();
}

void field_party_full_heal(void)
{
    int i;

    field_party_update();
    for (i = 0; i < 3; i++) {
        func_800258BC(i, 10000);
        func_80025A44(i, 10000);
        if (D_8009CBDC.party[i] != 0xFF && character_record[D_8009CBDC.party[i]] < 9)
            D_8009C738[character_record[D_8009CBDC.party[i]]].flags = 0;
    }
}

int field_op_mhmmx(void)
{
    unsigned char party[3];
    unsigned char *p;
    int i;

    if (D_8009D820 & 3)
        field_trace_op("mhmmx", 0);
    for (i = 0; i < 3; i++)
        party[i] = D_8009CBDC.party[i];
    /* all nine characters, three at a time */
    for (i = 2, p = &D_8009CBDC.party[2]; i >= 0; i--)
        *p-- = i;
    field_party_full_heal();
    for (i = 2; i >= 0; i--)
        D_8009CBDC.party[i] = i + 3;
    field_party_full_heal();
    for (i = 2; i >= 0; i--)
        D_8009CBDC.party[i] = i + 6;
    field_party_full_heal();
    for (i = 0; i < 3; i++)
        D_8009CBDC.party[i] = party[i];
    field_party_full_heal();
    D_800831FC[D_800722C4] += 1;
    return 0;
}

int field_op_hmpmx(void)
{
    int i;

    if (D_8009D820 & 3)
        field_trace_op("hmpmx", 0);
    field_party_update();
    for (i = 0; i < 3; i++) {
        func_800258BC(i, 10000);
        func_80025A44(i, 10000);
    }
    D_800831FC[D_800722C4] += 1;
    return 0;
}

int field_op_mp_up(void)
{
    int id, i;

    if (D_8009D820 & 3)
        field_trace_op("mp+", 4);
    field_party_update();
    id = OP(2);
    if (D_8009CBDC.banks[0x109 + id] != 0xFF) {
        id = D_8009CBDC.banks[0x109 + id];
        for (i = 0; i < 3; i++)
            if (D_8009CBDC.party[i] == id)
                func_80025A44(i, (short)field_get_word(2, 3));
    }
    D_800831FC[D_800722C4] += 5;
    return 0;
}

int field_op_mp_down(void)
{
    int id, i;

    if (D_8009D820 & 3)
        field_trace_op("mp-", 4);
    field_party_update();
    id = OP(2);
    if (D_8009CBDC.banks[0x109 + id] != 0xFF) {
        id = D_8009CBDC.banks[0x109 + id];
        for (i = 0; i < 3; i++)
            if (D_8009CBDC.party[i] == id)
                func_80025988(i, (short)field_get_word(2, 3));
    }
    D_800831FC[D_800722C4] += 5;
    return 0;
}

int field_op_hp_up(void)
{
    int id, i;

    if (D_8009D820 & 3)
        field_trace_op("hp+", 4);
    field_party_update();
    id = OP(2);
    if (D_8009CBDC.banks[0x109 + id] != 0xFF) {
        id = D_8009CBDC.banks[0x109 + id];
        for (i = 0; i < 3; i++)
            if (D_8009CBDC.party[i] == id)
                func_800258BC(i, (short)field_get_word(2, 3));
    }
    D_800831FC[D_800722C4] += 5;
    return 0;
}

int field_op_hp_down(void)
{
    int id, i;

    if (D_8009D820 & 3)
        field_trace_op("hp-", 4);
    field_party_update();
    id = OP(2);
    if (D_8009CBDC.banks[0x109 + id] != 0xFF) {
        id = D_8009CBDC.banks[0x109 + id];
        for (i = 0; i < 3; i++)
            if (D_8009CBDC.party[i] == id)
                func_80025800(i, (short)field_get_word(2, 3));
    }
    D_800831FC[D_800722C4] += 5;
    return 0;
}

int field_op_gold_up(void)
{
    unsigned int gil;
    if (D_8009D820 & 3)
        field_trace_op("gold+", 5);
    gil = field_get_word(1, 2) & 0xFFFF;
    gil |= field_get_word(2, 4) << 16;
    func_80025B48(gil);
    D_800831FC[D_800722C4] += 6;
    return 0;
}

int field_op_gold_down(void)
{
    unsigned int gil;
    if (D_8009D820 & 3)
        field_trace_op("gold-", 5);
    gil = field_get_word(1, 2) & 0xFFFF;
    gil |= field_get_word(2, 4) << 16;
    func_80025B10(gil);
    D_800831FC[D_800722C4] += 6;
    return 0;
}

int field_op_chgld(void)
{
    int gil;

    if (D_8009D820 & 3)
        field_trace_op("chgld", 3);
    gil = func_80025B7C();
    field_set_word(1, 2, gil);
    field_set_word(2, 3, gil >> 16);
    D_800831FC[D_800722C4] += 4;
    return 0;
}

int field_op_chmph(void)
{
    if (D_8009D820 & 3)
        field_trace_op("chmph", 3);
    field_set_word(1, 2, seq_song_bar_number);
    field_set_byte(2, 3, seq_song_bar_beat);
    D_800831FC[D_800722C4] += 4;
    return 0;
}

int field_op_chmst(void)
{
    int playing;

    if (D_8009D820 & 3)
        field_trace_op("chmst", 2);
    playing = seq_song_active_voices != 0;
    field_set_byte(2, 2, effect_voices ? playing | 2 : playing);
    D_800831FC[D_800722C4] += 3;
    return 0;
}

int field_op_sttim(void)
{
    int seconds;

    if (D_8009D820 & 3)
        field_trace_op("sttim", 5);
    seconds = (field_get_byte(1, 3) & 0xFF) * 3600;
    seconds += (field_get_byte(2, 4) & 0xFF) * 60;
    seconds += field_get_byte(4, 5) & 0xFF;
    D_8009CBDC.clock.countdown = seconds;
    D_800831FC[D_800722C4] += 6;
    return 0;
}

int field_op_wspcl(void)
{
    int w;
#ifndef NATIVE
    int unused[1]; /* a stack slot the game reserves */
#endif

    if (D_8009D820 & 3)
        field_trace_op("wspcl", 5);
    w = OP(1);
    D_80083274[w].special = OP(2);
    D_80083274[w].special_x = OP(3);
    D_80083274[w].special_y = OP(4);
    D_800831FC[D_800722C4] += 5;
    return 0;
}

int field_op_wnumb(void)
{
    int w, n;

    if (D_8009D820 & 3)
        field_trace_op("wnumb", 7);
    w = OP(2);
    n = (short)field_get_word(1, 3);
    n |= field_get_word(2, 5) << 16;
    D_80083274[w].number = n;
    D_80083274[w].digits = OP(7);
    D_800831FC[D_800722C4] += 8;
    return 0;
}

int field_op_btlmd(void)
{
    if (D_8009D820 & 3)
        field_trace_op("btlmd", 2);
    D_8009C6E0->battle_mode = OP(1);
    D_8009C6E0->battle_mode_hi = OP(2);
    D_800831FC[D_800722C4] += 3;
    return 0;
}

int field_op_btmd2(void)
{
    if (D_8009D820 & 3)
        field_trace_op("btmd2", 2);
    D_8009C6E0->battle_mode = OP(1);
    D_8009C6E0->battle_mode |= OP(2) << 8;
    D_8009C6E0->battle_mode_hi = OP(3);
    D_8009C6E0->battle_mode_hi &= 0xFF;
    D_800831FC[D_800722C4] += 5;
    return 0;
}

int field_op_btrlt(void)
{
    if (D_8009D820 & 3)
        field_trace_op("btrlt", 2);
    field_set_word(2, 2, *(short *)&D_800707BE);
    D_800831FC[D_800722C4] += 3;
    return 0;
}

int field_op_btltb(void)
{
#ifndef NATIVE
    int unused[1]; /* a stack slot the game reserves */
#endif

    if (D_8009D820 & 3)
        field_trace_op("btltb", 1);
    D_8009C6E0->battle_table = OP(1);
    D_800831FC[D_800722C4] += 2;
    return 0;
}

int field_op_blink(void)
{
    if (D_8009D820 & 3)
        field_trace_op("blink", 8);
    if (D_8007EB98[D_800722C4] != 0xFF)
        D_8009C544[D_8007EB98[D_800722C4]].blink_off = OP(1);
    D_800831FC[D_800722C4] += 2;
    return 0;
}

int field_op_kawai(void)
{
    unsigned char *op;
    unsigned short len;
    unsigned char code, x; /* left unset when the entity has no model, as in the game */

#ifdef NATIVE
    code = 0; /* unset when the entity has no model, in the game */
    x = 0;
#endif
    if (D_8009D820 & 3)
        field_trace_op("kawai", 8);
    len = OP(1);
    if (D_8007EB98[D_800722C4] != 0xFF) {
        x = OP(2);
        D_8004A62C->figures[D_8008357C[D_8007EB98[D_800722C4]].slot].x01 = x;
        D_8009C544[D_8007EB98[D_800722C4]].kawai_state = 1;
        D_8009C544[D_8007EB98[D_800722C4]].kawai_step = 0;
        D_8009C544[D_8007EB98[D_800722C4]].kawai_op = &OP(3);
        code = x;
    }
    if (!code) {
        op = D_8009C544[D_8007EB98[D_800722C4]].kawai_op;
        if (op[0] == 1 && op[1] == 1 && op[2] == 0) {
            D_8009C544[D_8007EB98[D_800722C4]].blink_off = 0;
            D_8009C544[D_8007EB98[D_800722C4]].blink = 0;
        } else {
            D_8009C544[D_8007EB98[D_800722C4]].blink_off = 1;
        }
    }
    D_800831FC[D_800722C4] += len;
    return 0;
}

int field_op_kawiw(void)
{
    FieldModel *m;
    int e;

    if (D_8009D820 & 3)
        field_trace_op("kawiw", 0);
    e = D_800722C4;
    if (D_8007EB98[e] != 0xFF) {
        m = &D_8009C544[D_8007EB98[e]];
        if (m->kawai_state == 1)
            return 1;
        m->kawai_state = 0;
        D_800831FC[e] += 1;
        return 0;
    }
    D_800831FC[e] += 1;
    return 0;
}

void field_stub(void)
{
}

/* The debug log: the trace lines go nowhere in this build. */
void field_debug_log(char *line)
{
}

void field_debug_message(const char *text)
{
    field_debug_menu_place(0, 100, 100, 150, 12);
    field_debug_menu_set_rgb(0, 0x7F, 0, 0);
    field_debug_menu_add(0, text);
    D_80095DCC = 1;
    D_80099FFC = 4;
}

void field_dialogue_init(void)
{
    int i;

    D_80071E2C = 0;
    for (i = 0; i < 4; i++)
        field_window_reset(i);
    if (*(unsigned short *)(D_8009C6DC + 4))
        D_8007E7A8 = D_8009C6DC + *(unsigned short *)(D_8009C6DC + 4);
    else
        D_8007E7A8 = 0;
}

void field_window_reset(short w)
{
    int i;

    if (w == 1)
        D_80083274[w].y = 8;
    else
        D_80083274[w].y = 149;
    D_80083274[w].x = 8;
    D_80083274[w].w = 304;
    D_80083274[w].h = 73;
    D_80083274[w].open_w = 1;
    D_80083274[w].open_h = 1;
    D_80083274[w].state = 0;
    D_80083274[w].x19 = 0;
    D_80083274[w].special = 0;
    D_80083274[w].x1C = 0;
    D_80083274[w].digits = 6;
    D_80083274[w].special_x = 0;
    D_80083274[w].special_y = 0;
    D_80083274[w].flags = 0;
    D_8008326C[w] = 0xFF;
    for (i = 0; i < 8; i++) {
        D_800E4214[w][i] = 0;
        D_800E4D48[w][i] = 0;
    }
    D_8011445C[w] = 0;
    if (D_8009D820 & 3)
        field_trace_value("mes reset=", w, 1);
}

int field_window_close(short w)
{
    switch (D_80083274[w].state) {
    case 1:
        return 0;
    case 2:
    case 4:
    case 6:
    case 8:
    case 11:
    case 13:
        D_80083274[w].state = 7;
        break;
    }
    return 1;
}

void field_window_set_x19(short w, unsigned char x19, short flags)
{
    D_80083274[w].x19 = x19;
    D_80083274[w].flags = flags;
}

void field_windows_clear(void)
{
    int i;

    for (i = 0; i < 4; i++) {
        D_80083274[i].state = 0;
        D_80083274[i].chars = 0;
        D_8008326C[i] = 0xFF;
        D_8011445C[i] = 0;
    }
    D_80071E2C = 0;
}

void field_window_size(short w, short x, short y, short width, short height)
{
    if (x < 8) {
        if (D_8009D820 & 3)
            field_trace_value("win limit x=", x, 2);
        x = 8;
    }
    if (x + width > 312) {
        if (D_8009D820 & 3)
            field_trace_value("win limit x=", x + width, 3);
        x = 312 - width;
    }
    if (y < 8) {
        if (D_8009D820 & 3)
            field_trace_value("win limit y=", y, 2);
        y = 8;
    }
    if (y + height > 224) {
        if (D_8009D820 & 3)
            field_trace_value("win limit y=", y + height, 3);
        y = 224 - height;
    }
    D_80083274[w].x = x;
    D_80083274[w].y = y;
    D_80083274[w].w = width;
    D_80083274[w].h = height;
}

void field_window_move(short w, int dx, int dy)
{
    D_80083274[w].x += dx;
    D_80083274[w].y += dy;
}

void field_window_set_height(short w, short h)
{
    D_80083274[w].h = h;
}

int field_message(w, str)
unsigned char w, str;
{
    int page_end; /* a variable of its own in the game: GCC would fold the - 1 otherwise */

    switch (D_80083274[w].state) {
    case 0:
        if (field_message_open(w, str))
            return 1;
        break;
    case 1:
        field_win_open_step(w);
        break;
    case 2:
        field_win_text_step(w);
        break;
    case 8:
        field_win_scroll_step(w);
        break;
    case 12:
        field_win_page_scroll_step(w);
        break;
    case 13:
        if (D_8009C6E0->keys_alt[2] & 0x20)
            D_80083274[w].state = 2;
        break;
    case 3:
        if (!D_8011445C[w])
            D_80083274[w].state = 2;
        else
            D_8011445C[w]--;
        break;
    case 4:
        if (D_8009C6E0->keys_alt[2] & 0x20) {
            if (D_80083274[w].lines == (D_80083274[w].h - 9) / 16 + (page_end = D_801142CC[w] - 1)) {
                D_80083274[w].state = 8;
                D_80083274[w].scroll -= 2;
                D_801142CC[w]++;
            }
        }
        break;
    case 6:
        if (!(D_80083274[w].flags & 1) && (D_8009C6E0->keys_alt[2] & 0x20)) {
            D_80083274[w].state = 7;
            field_win_close_step(w);
        }
        break;
    case 14:
        if (D_8009C6E0->keys_alt[2] & 0x20)
            field_win_text_clear(w);
        break;
    case 11:
        if (D_8009C6E0->keys_alt[2] & 0x20) {
            D_80083274[w].state = 12;
            D_800E424C[w] = D_80083274[w].lines * 16 + 17;
            D_80083274[w].scroll -= 2;
        }
        break;
    case 9:
        field_win_text_clear(w);
        break;
    case 5:
    case 7:
        if (field_win_close_step(w))
            return 1;
        break;
    }
    return 0;
}

int field_ask(w, str, first, last, choice)
unsigned char w, str, first, last;
short *choice;
{
    int page_end; /* as in field_message */

    switch (D_80083274[w].state) {
    case 0:
        if (field_message_open(w, str))
            return 1;
        break;
    case 1:
        field_win_open_step(w);
        break;
    case 2:
        field_win_text_step(w);
        break;
    case 8:
        field_win_scroll_step(w);
        break;
    case 12:
        field_win_page_scroll_step(w);
        break;
    case 13:
        if (D_8009C6E0->keys_alt[2] & 0x20)
            D_80083274[w].state = 2;
        break;
    case 3:
        if (!D_8011445C[w])
            D_80083274[w].state = 2;
        else
            D_8011445C[w]--;
        break;
    case 4:
        if (D_8009C6E0->keys_alt[2] & 0x20) {
            if (D_80083274[w].lines == (D_80083274[w].h - 9) / 16 + (page_end = D_801142CC[w] - 1)) {
                D_80083274[w].state = 8;
                D_80083274[w].scroll -= 2;
                D_801142CC[w]++;
            }
        }
        break;
    case 6:
        if (D_80083274[w].flags & 1)
            break;
        D_80083274[w].x1A = 1;
        if (D_8009C6E0->keys[2] & 0x1000) {
            if (first < *choice)
                field_play_cursor_sound();
            (*choice)--;
        }
        if (D_8009C6E0->keys[2] & 0x4000) {
            if (*choice < last)
                field_play_cursor_sound();
            (*choice)++;
        }
        if (*choice < first)
            *choice = first;
        if (last < *choice)
            *choice = last;
        D_80083274[w].cursor_x = 5;
        D_80083274[w].cursor_y = *choice * 16 + 6;
        if (D_8009C6E0->keys_alt[2] & 0x20) {
            field_play_cursor_sound();
            D_80083274[w].state = 7;
            field_win_close_step(w);
        }
        break;
    case 14:
        if (D_8009C6E0->keys_alt[2] & 0x20)
            field_win_text_clear(w);
        break;
    case 11:
        if (D_8009C6E0->keys_alt[2] & 0x20) {
            D_80083274[w].state = 12;
            D_800E424C[w] = D_80083274[w].lines * 16 + 17;
            D_80083274[w].scroll -= 2;
        }
        break;
    case 9:
        field_win_text_clear(w);
        break;
    case 5:
    case 7:
        if (field_win_close_step(w)) {
            D_80083274[w].x1A = 0;
            return 1;
        }
        D_80083274[w].x1A ^= 1;
        break;
    }
    return 0;
}

void field_play_cursor_sound(void)
{
    field_clear_sound_request();
    snd_request.id = 0x30;
    snd_request.arg[0] = 1;
    snd_request.arg[1] = 0x40;
    snd_submit_request();
}

int field_message_open(short w, short str)
{
    if (!D_8007E7A8) {
        field_debug_message(D_800A10DC);
        return 1;
    }
    if (D_8008326C[w] != 0xFF) {
        if (D_8009D820 & 3)
            field_trace_value(D_800A10EC, w, 1);
        return 0;
    }
    D_8008326C[w] = D_800722C4;
    D_80083274[w].open_w = D_80083274[w].w / 4;
    D_80083274[w].open_h = D_80083274[w].h / 4;
    if (D_80083274[w].open_h < 8)
        D_80083274[w].open_h = 8;
    if (D_80083274[w].open_w < 8)
        D_80083274[w].open_w = 8;
    D_80083274[w].text = D_800E4944[w];
    D_80083274[w].scroll = 0;
    D_80083274[w].chars = 0;
    D_80083274[w].len = 0;
    D_80083274[w].lines = 0;
    D_80083274[w].x1A = 0;
    D_800E4944[w][0] = 0xFF;
    /* the string's offset, from the table after the count */
    D_800E4234[w] = D_8007E7A8;
    D_800E4234[w] += D_8007E7A8[str * 2 + 2];
    D_800E4234[w] += D_8007E7A8[str * 2 + 3] << 8;
    D_80071E2C++;
    D_80114480[w] = 1;
    D_80114470[w] = 0;
    D_801142CC[w] = 0;
    D_800E4278[w] = 0;
    D_800E4280[w] = 0;
    D_8011451C[w] = -1;
    D_80083274[w].state = 1;
    return 0;
}

void field_win_open_step(short win)
{
    if (D_8008326C[win] != D_800722C4) {
        if (D_8009D820 & 3)
            field_trace_value(D_800A10EC, win, 1);
        return;
    }
    D_80083274[win].open_w += D_80083274[win].w / 4;
    if (D_80083274[win].open_w < 8)
        D_80083274[win].open_w = 8;
    if (D_80083274[win].w < D_80083274[win].open_w)
        D_80083274[win].open_w = D_80083274[win].w;
    D_80083274[win].open_h += D_80083274[win].h / 4;
    if (D_80083274[win].open_h < 8)
        D_80083274[win].open_h = 8;
    if (D_80083274[win].h < D_80083274[win].open_h)
        D_80083274[win].open_h = D_80083274[win].h;
    if (D_80083274[win].open_w == D_80083274[win].w && D_80083274[win].open_h == D_80083274[win].h)
        D_80083274[win].state = 2;
}

static const char D_800A10DC[] = "No mes data!";

static const char D_800A10EC[] = "mes busy=";

/* Window win's text for this frame: copies from the dialogue into its line buffer as many characters as the speed
 * pays for, spelling out the codes (names, joined punctuation, variables) and stopping at a page end, a wait or the
 * string's end. */
void field_win_text_step(short win)
{
    int step;
    short cost;
    unsigned char *name;
    unsigned char id;
    unsigned short v;
    unsigned short len;
    short i;

    if (D_8008326C[win] != D_800722C4) {
        if (D_8009D820 & 3)
            field_trace_value(D_800A10EC, win, 1);
        return;
    }
    if (D_80083274[win].flags & 2) {
        step = 0x100;
        cost = 1;
    } else {
        if (D_8009C6E0->keys_alt[0] & 0x20) {
            if (++D_80114480[win] > 0x80)
                D_80114480[win] = 0x80;
        } else {
            if (--D_80114480[win] < 2)
                D_80114480[win] = 1;
        }
        if (D_8009D7D0 < 0x80) {
            step = ((0x80 - D_8009D7D0) >> 5) + 2;
            cost = 1;
        } else {
            step = 2;
            cost = ((D_8009D7D0 - 0x80) >> 5) + 1;
        }
    }
    D_80114470[win] += step + cost * (D_80114480[win] >> 4);
    while (D_80114470[win] > cost) {
        switch (*D_800E4234[win]) {
        case 0xFF:
            D_80083274[win].state = 6;
            D_80114470[win] = 0;
            goto end;
        case 0xE7:
            if (D_80083274[win].lines == (D_80083274[win].h - 9) / 16 - 1 + D_801142CC[win]) {
                D_80083274[win].state = 4;
                D_80114480[win] = 1;
                D_80114470[win] = 0;
                goto end;
            }
            D_800E4944[win][D_80083274[win].len] = *D_800E4234[win];
            D_800E4234[win]++;
            D_80083274[win].len++;
            D_80083274[win].lines++;
            break;
        case 0xE8:
        case 0xE9:
            D_800E4234[win]++;
            D_80083274[win].state = 14;
            D_80114480[win] = 1;
            D_80114470[win] = 0;
            goto end;
        case 0xE1:
            D_800E4234[win]++;
            for (i = 0; i < 4; i++) {
                D_800E4944[win][D_80083274[win].len] = 0;
                D_80083274[win].len++;
                D_80083274[win].chars++;
            }
            break;
        case 0xE0:
            D_800E4234[win]++;
            for (i = 0; i < 10; i++) {
                D_800E4944[win][D_80083274[win].len] = 0;
                D_80083274[win].len++;
                D_80083274[win].chars++;
            }
            break;
        case 0xE2:
            D_800E4234[win]++;
            D_800E4944[win][D_80083274[win].len] = 0x0C;
            D_80083274[win].len++;
            D_800E4944[win][D_80083274[win].len] = 0;
            D_80083274[win].len++;
            D_80083274[win].chars += 2;
            break;
        case 0xE3:
            D_800E4234[win]++;
            D_800E4944[win][D_80083274[win].len] = 0x0E;
            D_80083274[win].len++;
            D_800E4944[win][D_80083274[win].len] = 2;
            D_80083274[win].len++;
            D_80083274[win].chars += 2;
            break;
        case 0xE4:
            D_800E4234[win]++;
            D_800E4944[win][D_80083274[win].len] = 0xA9;
            D_80083274[win].len++;
            D_800E4944[win][D_80083274[win].len] = 2;
            D_80083274[win].len++;
            D_80083274[win].chars += 2;
            break;
        case 0xEA:
        case 0xEB:
        case 0xEC:
        case 0xED:
        case 0xEE:
        case 0xEF:
        case 0xF0:
        case 0xF1:
        case 0xF2:
            v = *D_800E4234[win] - 0xEA;
            name = func_800257CC(v);
            if (name[D_800E4278[win]] == 0xFF || D_800E4278[win] >= 9) {
                D_800E4234[win]++;
                D_800E4278[win] = 0;
                break;
            }
            D_800E4944[win][D_80083274[win].len] = name[D_800E4278[win]];
            D_80083274[win].len++;
            D_800E4278[win]++;
            D_80083274[win].chars++;
            D_80114470[win] -= cost;
            break;
        case 0xF3:
        case 0xF4:
        case 0xF5:
            /* a party member by slot, dots for an empty one */
            id = D_8009CBDC.banks[0x109 + *D_800E4234[win] - 0xF3];
            if (id == 0xFF) {
                if (D_800E4278[win] >= 9) {
                    D_800E4234[win]++;
                    D_800E4278[win] = 0;
                    break;
                }
                D_800E4944[win][D_80083274[win].len] = 0xA9;
                D_80083274[win].len++;
                D_800E4278[win]++;
                D_80083274[win].chars++;
                D_80114470[win] -= cost;
                break;
            }
            name = func_800257CC(id);
            if (name[D_800E4278[win]] == 0xFF || D_800E4278[win] >= 9) {
                D_800E4234[win]++;
                D_800E4278[win] = 0;
                break;
            }
            D_800E4944[win][D_80083274[win].len] = name[D_800E4278[win]];
            D_80083274[win].len++;
            D_800E4278[win]++;
            D_80083274[win].chars++;
            D_80114470[win] -= cost;
            break;
        case 0xFE:
            D_800E4944[win][D_80083274[win].len] = *D_800E4234[win];
            D_800E4234[win]++;
            D_80083274[win].len++;
            switch (*D_800E4234[win]) {
            case 0xDC:
                D_80083274[win].len--;
                D_800E4234[win]++;
                D_80083274[win].state = 13;
                D_80114480[win] = 1;
                D_80114470[win] = 0;
                goto end;
            case 0xE0:
                D_80083274[win].len--;
                D_800E4234[win]++;
                D_80083274[win].state = 11;
                D_80114480[win] = 1;
                D_80114470[win] = 0;
                goto end;
            case 0xDE:
            case 0xDF:
            case 0xE1:
                /* a variable in digits, one per pass: the FE stays in front until they run out */
                D_80083274[win].len--;
                D_800E4234[win]--;
                if (D_8011451C[win] == -1) {
                    v = field_win_text_var(win);
                    if (D_8009D820 & 3)
                        field_trace_value("mpara=", v, 4);
                    switch (D_800E4234[win][1]) {
                    case 0xDE:
                        field_text_decimal(v, D_801144DC[win]);
                        break;
                    case 0xE1:
                        field_text_decimal_padded(v, D_801144DC[win]);
                        break;
                    case 0xDF:
                        field_text_hex(v, D_801144DC[win]);
                        break;
                    }
                    D_8011451C[win]++;
                    break;
                }
                if (D_801144DC[win][D_8011451C[win]] == 0xFF || D_8011451C[win] >= 16) {
                    D_800E4234[win] += 2;
                    D_8011451C[win] = -1;
                    D_800E4280[win]++;
                    break;
                }
                D_800E4944[win][D_80083274[win].len] = D_801144DC[win][D_8011451C[win]];
                D_80083274[win].len++;
                D_8011451C[win]++;
                D_80083274[win].chars++;
                D_80114470[win] -= cost;
                break;
            case 0xE2:
                /* a string from the variables: its address and length follow */
                D_80083274[win].len--;
                D_800E4234[win]--;
                if (D_8011451C[win] == -1) {
                    v = D_800E4234[win][2];
                    v |= D_800E4234[win][3] << 8;
                    len = D_800E4234[win][4];
                    len |= D_800E4234[win][5] << 8;
                    if (D_8009D820 & 3)
                        field_trace_value("gstr=", v, 4);
                    if (D_8009D820 & 3)
                        field_trace_value("glen=", len, 4);
                    for (i = 0; i < len; i++)
                        D_801144DC[win][i] = D_8009CBDC.banks[v + i];
                    D_801144DC[win][i] = 0xFF;
                    D_8011451C[win]++;
                    break;
                }
                if (D_801144DC[win][D_8011451C[win]] == 0xFF) {
                    D_800E4234[win] += 6;
                    D_8011451C[win] = -1;
                    break;
                }
                D_800E4944[win][D_80083274[win].len] = D_801144DC[win][D_8011451C[win]];
                D_80083274[win].len++;
                D_8011451C[win]++;
                D_80083274[win].chars++;
                D_80114470[win] -= cost;
                break;
            case 0xD2:
            case 0xD3:
            case 0xD4:
            case 0xD5:
            case 0xD6:
            case 0xD7:
            case 0xD8:
            case 0xD9:
            case 0xDA:
            case 0xDB:
            case 0xE9:
                D_800E4944[win][D_80083274[win].len] = *D_800E4234[win];
                D_800E4234[win]++;
                D_80083274[win].len++;
                break;
            case 0xDD:
                /* a wait: its frames follow */
                D_80083274[win].state = 3;
                D_800E4234[win]++;
                D_80083274[win].len++;
                D_8011445C[win] = *D_800E4234[win];
                D_800E4234[win]++;
                D_80083274[win].len++;
                D_8011445C[win] |= *D_800E4234[win] << 8;
                D_800E4234[win]++;
                D_80083274[win].len++;
                goto end;
            default:
                goto put;
            }
            break;
        case 0xFA:
        case 0xFB:
        case 0xFC:
        case 0xFD:
            D_800E4944[win][D_80083274[win].len] = *D_800E4234[win];
            D_800E4234[win]++;
            D_80083274[win].len++;
        default:
        put:
            D_800E4944[win][D_80083274[win].len] = *D_800E4234[win];
            D_800E4234[win]++;
            D_80083274[win].len++;
            D_80083274[win].chars++;
            D_80114470[win] -= cost;
            break;
        }
    }
end:
    D_800E4944[win][D_80083274[win].len] = 0xFF;
}

void field_win_scroll_step(short win)
{
    if (D_8008326C[win] != D_800722C4) {
        if (D_8009D820 & 3)
            field_trace_value(D_800A10EC, win, 1);
        return;
    }
    if (D_80083274[win].scroll & 0xF)
        D_80083274[win].scroll -= 2;
    else
        D_80083274[win].state = 2;
}

void field_win_page_scroll_step(short win)
{
    short y;

    if (D_8008326C[win] != D_800722C4) {
        if (D_8009D820 & 3)
            field_trace_value(D_800A10EC, win, 1);
        return;
    }
    y = D_80083274[win].scroll;
    if (y + D_800E424C[win] > 0) {
        D_80083274[win].scroll = y - (D_80114480[win] >> 2);
        if (D_8009C6E0->keys_alt[0] & 0x20) {
            if (++D_80114480[win] > 0x80)
                D_80114480[win] = 0x80;
        } else {
            if (--D_80114480[win] < 2)
                D_80114480[win] = 1;
        }
    } else {
        D_80083274[win].state = 9;
    }
}

void field_win_text_clear(short win)
{
    if (D_8008326C[win] != D_800722C4) {
        if (D_8009D820 & 3)
            field_trace_value(D_800A10EC, win, 1);
        return;
    }
    D_80083274[win].state = 2;
    D_80083274[win].len = 0;
    D_80083274[win].chars = 0;
    D_80083274[win].scroll = 0;
    D_80083274[win].lines = 0;
    D_800E4944[win][0] = 0xFF;
    D_801142CC[win] = 0;
    D_80114480[win] = 1;
}

int field_win_close_step(short win)
{
    if (D_8008326C[win] != D_800722C4) {
        if (D_8009D820 & 3)
            field_trace_value(D_800A10EC, win, 1);
        RETURN_VOID; /* the game returns what the trace left in v0: 0 unless it printed */
    }
    if (D_80083274[win].open_w < 8)
        D_80083274[win].open_w = 8;
    else
        D_80083274[win].open_w -= D_80083274[win].w / 4;
    if (D_80083274[win].open_h < 8)
        D_80083274[win].open_h = 8;
    else
        D_80083274[win].open_h -= D_80083274[win].h / 4;
    if (D_80083274[win].open_w < 9) {
        if (D_80083274[win].open_h < 9) {
            D_80083274[win].chars = 0;
            D_80083274[win].state = 0;
            D_8008326C[win] = 0xFF;
            D_80071E2C--;
            return 1;
        }
        return 0;
    }
    return 0;
}

#define BYTE(bank, a) bank[(unsigned short)(a)]
#define WIN_VAR(win) D_800E4D48[win][D_800E4280[win]]
int field_win_text_var(short win)
{
    int v;
    unsigned short a;

    switch (D_800E4214[win][D_800E4280[win]]) {
    case 0:
        v = WIN_VAR(win);
        break;
    case 1:
        v = BYTE(D_8009CBDC.banks, WIN_VAR(win));
        break;
    case 2:
        a = WIN_VAR(win);
        v = D_8009CBDC.banks[a];
        v |= D_8009CBDC.banks[a + 1] << 8;
        break;
    case 3:
        v = BYTE(D_8009CBDC.banks, WIN_VAR(win) + 0x100);
        break;
    case 4:
        a = WIN_VAR(win) + 0x100;
        v = D_8009CBDC.banks[a];
        v |= D_8009CBDC.banks[a + 1] << 8;
        break;
    case 11:
        v = BYTE(D_8009CBDC.banks, WIN_VAR(win) + 0x200);
        break;
    case 12:
        a = WIN_VAR(win) + 0x200;
        v = D_8009CBDC.banks[a];
        v |= D_8009CBDC.banks[a + 1] << 8;
        break;
    case 13:
        v = BYTE(D_8009CBDC.banks, WIN_VAR(win) + 0x300);
        break;
    case 15:
        v = BYTE(D_8009CBDC.banks, WIN_VAR(win) + 0x400);
        break;
    case 14:
        a = WIN_VAR(win) + 0x300;
        v = D_8009CBDC.banks[a];
        v |= D_8009CBDC.banks[a + 1] << 8;
        break;
    case 7:
        a = WIN_VAR(win) + 0x400;
        v = D_8009CBDC.banks[a];
        v |= D_8009CBDC.banks[a + 1] << 8;
        break;
    case 5:
        v = BYTE(D_80075E24, WIN_VAR(win));
        break;
    case 6:
        a = WIN_VAR(win);
        v = D_80075E24[a];
        v |= D_80075E24[a + 1] << 8;
        break;
    default:
        v = 0;
        break;
    }
    return v;
}
#undef BYTE
#undef WIN_VAR

/* v in decimal, in the game's text, without leading zeros */
void field_text_decimal(unsigned short v, unsigned char *out)
{
    int started = 0;
    short div = 10000;
    short n = 0;
    short d;

    do {
        d = v / div;
        if (started || d) {
            started = 1;
            out[n] = D_800E0738[d];
            n++;
        }
        v -= d * div;
        div /= 10;
    } while (div > 1);
    out[n] = D_800E0738[v];
    out[n + 1] = 0xFF;
}

/* v in decimal, in the game's text, leading zeros as spaces */
void field_text_decimal_padded(unsigned short v, unsigned char *out)
{
    int started = 0;
    short div = 10000;
    short n = 0;
    short d;

    do {
        d = v / div;
        if (started || d) {
            started = 1;
            out[n] = D_800E0738[d];
            n++;
        } else {
            out[n] = 0;
            n++;
        }
        v -= d * div;
        div /= 10;
    } while (div > 1);
    out[n] = D_800E0738[v];
    out[n + 1] = 0xFF;
}

/* v in hex, in the game's text, without leading zeros */
void field_text_hex(unsigned short v, unsigned char *out)
{
    int started = 0;
    short div = 0x1000;
    short n = 0;
    short d;

    do {
        d = v / div;
        if (started || d) {
            started = 1;
            out[n] = D_800E0738[d];
            n++;
        }
        v -= d * div;
        div /= 16;
    } while (div > 1);
    out[n] = D_800E0738[v];
    out[n + 1] = 0xFF;
}

/* The map's dialogue string idx into D_8009D5F0 (23 bytes at most, then FF), the names and the joined punctuation
 * spelt out. */
int field_dialogue_to_string(short idx)
{
    unsigned char *p;
    unsigned char *name;
    short m;
    short n;

    if (!D_8007E7A8) {
        field_debug_message(D_800A10DC);
        return 0;
    }
    p = D_8007E7A8;
    m = 0;
    n = 0;
    p += D_8007E7A8[idx * 2 + 2];
    p += D_8007E7A8[idx * 2 + 3] << 8;
    do {
        switch (*p) {
        case 0xE2:
            D_8009CBDC.banks[0x368 + n] = 0x0C;
            n++;
            D_8009CBDC.banks[0x368 + n] = 0;
            n++;
            p++;
            break;
        case 0xE3:
            p++;
            D_8009CBDC.banks[0x368 + n] = 0x0E;
            n++;
            D_8009CBDC.banks[0x368 + n] = 2;
            n++;
            break;
        case 0xE4:
            p++;
            D_8009CBDC.banks[0x368 + n] = 0xA9;
            n++;
            D_8009CBDC.banks[0x368 + n] = 2;
            n++;
            break;
        case 0xEA:
        case 0xEB:
        case 0xEC:
        case 0xED:
        case 0xEE:
        case 0xEF:
        case 0xF0:
        case 0xF1:
        case 0xF2:
            name = func_800257CC((short)(*p - 0xEA));
            if (name[m] == 0xFF || m >= 9) {
                p++;
                m = 0;
            } else {
                D_8009CBDC.banks[0x368 + n] = name[m];
                m++;
                n++;
            }
            break;
        case 0xFA:
        case 0xFB:
        case 0xFC:
        case 0xFD:
        case 0xFE:
            D_8009CBDC.banks[0x368 + n] = *p++;
            n++;
        default:
            D_8009CBDC.banks[0x368 + n] = *p++;
            n++;
            break;
        case 0xFF:
            goto end;
        }
    } while (n < 23);
end:
    D_8009CBDC.banks[0x368 + n] = 0xFF;
    return 1;
}

/* A character's name from the map's dialogue string idx. */
void field_set_char_name(short id, short idx)
{
    unsigned char *p;
    unsigned char *name;
    short n;

    if (!D_8007E7A8) {
        field_debug_message(D_800A10DC);
        return;
    }
    p = D_8007E7A8;
    n = 0;
    p += D_8007E7A8[idx * 2 + 2];
    p += D_8007E7A8[idx * 2 + 3] << 8;
    name = func_800257CC(id);
    while (*p != 0xFF) {
        *name++ = *p++;
        n++;
    }
    if (n < 9)
        *name = 0xFF;
}

/* From here on (the debug menus) the prims' lengths are set through P_TAG's len field: prims.h's char-cast setlen
 * gives other code. */
#ifndef NATIVE
#undef setlen
#define setlen(p, l) (((P_TAG *)(p))->len = (l))
#endif
#define setLineF3(p) (setlen(p, 5), setcode(p, 0x48), (p)->pad = 0x55555555)
#define setShadeTex(p, tge) ((tge) ? setcode(p, (p)->code | 1) : setcode(p, (p)->code & ~1))
#define setSprt8(p) (setlen(p, 3), setcode(p, 0x74))
#define setTile(p) (setlen(p, 3), setcode(p, 0x60))
void field_debug_menus_init(void)
{
    int i;
    int m;
    unsigned short tpage;
#ifndef NATIVE
    int unused[8]; /* the game's frame has 32 bytes nothing uses */
#endif

    for (m = 0; m < 6; m++)
        D_800E0748[m].hidden = 1;
    D_8009D824 = 1;
    D_800E1024 = 0;
    D_80071C08 = 0;
    D_800E4210 = 0;
    for (i = 0; i < 344; i++) {
        setSprt8(&D_800E1028[0][i]);
        setSprt8(&D_800E1028[1][i]);
        setShadeTex(&D_800E1028[0][i], 1);
        setShadeTex(&D_800E1028[1][i], 1);
    }
    for (i = 0; i < 8; i++)
        D_800E4200[i] = getClut(256, 487 - i);
    for (i = 0; i < 12; i++) {
        setTile(&D_800E3FA8[0][i]);
        setTile(&D_800E3FA8[1][i]);
        setSemiTrans(&D_800E3FA8[0][i], 1);
        setSemiTrans(&D_800E3FA8[1][i], 1);
    }
    for (i = 0; i < 24; i++) {
        setLineF3(&D_800E3B28[0][i]);
        setLineF3(&D_800E3B28[1][i]);
    }
    tpage = getTPage(0, 0, 960, 256);
    for (i = 0; i < 6; i++) {
        func_80044A68(&D_800E4128[0][i], 0, 0, tpage, 0);
        func_80044A68(&D_800E4128[1][i], 0, 0, tpage, 0);
    }
}
#undef setLineF3
#undef setShadeTex
#undef setSprt8
#undef setTile

void field_debug_menus_setup(void)
{
    field_debug_menu_place(5, 0x6C, 0, 0x6C, 0x52);
    field_strcpy(D_800E4254, "Authr:");
    field_strcat(D_800E4254, (char *)D_8009C6DC + 0x10);
    field_debug_menu_add(5, D_800E4254);
    field_strcpy(D_800E4254, "Event:");
    field_strcat(D_800E4254, (char *)D_8009C6DC + 0x18);
    field_debug_menu_add(5, D_800E4254);
    field_debug_menu_add(5, "  Go");
    field_debug_menu_add(5, "  Stop");
    field_debug_menu_add(5, "  Step");
    field_debug_menu_set_line(5, 5, "  Actor OFF");
    field_debug_menu_set_line(5, 6, "  Info  OFF");
    field_debug_menu_put_away(5);
    field_debug_menu_place(4, 0x6C, 0x52, 0x6C, 0x52);
    field_debug_menu_add(4, D_800E0628);
    field_debug_menu_put_away(4);
    field_debug_menu_place(3, 0x6C, 0xA4, 0x6C, 0x5C);
    field_debug_menu_add(3, D_800E0630);
    field_debug_menu_put_away(3);
    field_debug_menu_place(1, 0, 0, 0x6C, 0xCA);
    field_debug_menu_add(1, D_800E0628);
    field_debug_menu_put_away(1);
    D_80099FFC = 3;
    D_8007EBCC = 4;
    D_8007EBDC = 8;
    D_80071E24 = 0;
    D_8009D820 = 0;
    D_80070788 = 0;
    D_80071C08 = 5;
    field_debug_menu_mark(5, 4);
}

short field_debug_menu_open(int x, int y, int w, short h)
{
    short i;

    for (i = 0; i < 6; i++) {
        if (D_800E0748[i].hidden) {
            field_debug_menu_set_rect(i, x, y, w, h);
            field_debug_menu_clear(i);
            return i;
        }
    }
    field_debug_menu_set_rect(0, x, y, w, h);
    field_debug_menu_clear(0);
    return 0;
}

void field_debug_menu_place(short m, short x, short y, short w, short h)
{
    field_debug_menu_set_rect(m, x, y, w, h);
    if (D_800E0748[m].hidden != 2) {
        field_debug_menu_clear(m);
        return;
    }
    D_800E0748[m].hidden = 0;
    D_8009D824 = 1;
}

void field_debug_menu_set_rect(short m, short x, short y, short w, short h)
{
    D_800E0748[m].x = x;
    D_800E0748[m].y = y;
    D_800E0748[m].w = w;
    D_8009D824 = 1;
    D_800E0748[m].h = h;
}

void field_debug_menu_move(short m, short dx, short dy)
{
    D_8009D824 = 1;
    D_800E0748[m].x += dx;
    D_800E0748[m].y += dy;
}

void field_debug_menu_resize(short m, short dw, short dh)
{
    D_8009D824 = 1;
    D_800E0748[m].w += dw;
    D_800E0748[m].h += dh;
}

int field_debug_menu_shown(short m)
{
    return !D_800E0748[m].hidden;
}

void field_debug_menu_clear(short m)
{
    int i;

    for (i = 0; i < 24; i++) {
        D_800E0748[m].lines[i][0] = 0;
        D_800E0748[m].line_attr[i] = 0;
    }
    D_800E0748[m].r = 7;
    D_800E0748[m].g = 15;
    D_800E0748[m].b = 31;
    D_800E0748[m].mark = 0;
    D_800E0748[m].cursor = 0;
    D_800E0748[m].hidden = 0;
    D_8009D824 = 1;
}

void field_debug_menus_flip(void)
{
    D_800E41B8 = 0;
    D_800E41C0 = 0;
    D_800E41BC = 0;
    D_800E41C4 = 0;
    D_800E1024 ^= 1;
}

void field_debug_menus_draw(unsigned int *ot)
{
    int i;

    if (D_8009D824) {
        field_debug_menus_flip();
        func_8004418C(D_800E41C8[D_800E1024], 7);
        for (i = 0; i < 6; i++)
            if (!D_800E0748[i].hidden)
                field_debug_menu_build(i);
        D_8009D824 = 0;
    }
    addPrims(ot, D_800E41C8[D_800E1024], &D_800E41C8[D_800E1024][6]);
}

#define LINE (&D_800E3B28[D_800E1024][D_800E41BC])
#define BOX (&D_800E3FA8[D_800E1024][D_800E41C0])
#define OT (&D_800E41C8[D_800E1024][m])
void field_debug_menu_build(short m)
{
    short i;
    short y;

    if (D_800E41BC >= 24)
        return;
    i = 0;
    for (y = D_800E0748[m].y + 2; y < D_800E0748[m].y + D_800E0748[m].h - 8; y += 10) {
        field_debug_text(m, i, (unsigned char *)D_800E0748[m].lines[i], D_800E0748[m].x + 2, y);
        i++;
    }
    if (D_800E0748[m].mark) {
        LINE->x0 = D_800E0748[m].x + 2;
        LINE->y0 = D_800E0748[m].y + (D_800E0748[m].mark - 1) * 10 + 10;
        LINE->x1 = D_800E0748[m].x - 2 + D_800E0748[m].w;
        LINE->y1 = D_800E0748[m].y + (D_800E0748[m].mark - 1) * 10 + 10;
        LINE->x2 = D_800E0748[m].x - 2 + D_800E0748[m].w;
        LINE->y2 = D_800E0748[m].y + (D_800E0748[m].mark - 1) * 10;
        LINE->r0 = D_800E0748[m].r | 0x3F;
        LINE->g0 = D_800E0748[m].g >> 1;
        LINE->b0 = D_800E0748[m].b;
        addPrim(OT, LINE);
        D_800E41BC++;
        LINE->x0 = D_800E0748[m].x + 2;
        LINE->y0 = D_800E0748[m].y + (D_800E0748[m].mark - 1) * 10 + 10;
        LINE->x1 = D_800E0748[m].x + 2;
        LINE->y1 = D_800E0748[m].y + (D_800E0748[m].mark - 1) * 10;
        LINE->x2 = D_800E0748[m].x - 2 + D_800E0748[m].w;
        LINE->y2 = D_800E0748[m].y + (D_800E0748[m].mark - 1) * 10;
        LINE->r0 = D_800E0748[m].r << 2 | 0x7F;
        LINE->g0 = D_800E0748[m].g | 0x3F;
        LINE->b0 = D_800E0748[m].b << 1 | 0x3F;
        addPrim(OT, LINE);
        D_800E41BC++;
        BOX->x0 = D_800E0748[m].x + 2;
        BOX->y0 = D_800E0748[m].y + (D_800E0748[m].mark - 1) * 10;
        BOX->w = D_800E0748[m].w - 4;
        BOX->h = 10;
        BOX->r0 = D_800E0748[m].r << 1 | 0x7F;
        BOX->g0 = D_800E0748[m].g >> 1;
        BOX->b0 = D_800E0748[m].b | 0x3F;
        addPrim(OT, BOX);
        D_800E41C0++;
    } else {
        if (D_800E0748[m].cursor)
            i = D_800E0748[m].cursor - 1;
        else
            i = (D_800E0748[m].h + 2) / 10 - 1;
        LINE->x0 = D_800E0748[m].x + 2;
        LINE->y0 = D_800E0748[m].y + i * 10 + 10;
        LINE->x1 = D_800E0748[m].x - 2 + D_800E0748[m].w;
        LINE->y1 = D_800E0748[m].y + i * 10 + 10;
        LINE->x2 = D_800E0748[m].x - 2 + D_800E0748[m].w;
        LINE->y2 = D_800E0748[m].y + i * 10;
        LINE->r0 = D_800E0748[m].r >> 1 | 0x3F;
        LINE->g0 = D_800E0748[m].g << 2 | 0x7F;
        LINE->b0 = D_800E0748[m].b | 0x3F;
        addPrim(OT, LINE);
        D_800E41BC++;
    }
    LINE->x0 = D_800E0748[m].x;
    LINE->y0 = D_800E0748[m].y + D_800E0748[m].h;
    LINE->x1 = D_800E0748[m].x + D_800E0748[m].w;
    LINE->y1 = D_800E0748[m].y + D_800E0748[m].h;
    LINE->x2 = D_800E0748[m].x + D_800E0748[m].w;
    LINE->y2 = D_800E0748[m].y;
    if (m == D_80071C08) {
        LINE->r0 = D_800E0748[m].r >> 1;
        LINE->g0 = D_800E0748[m].g >> 1;
        LINE->b0 = D_800E0748[m].b >> 1;
    } else {
        LINE->r0 = D_800E0748[m].r;
        LINE->g0 = D_800E0748[m].g;
        LINE->b0 = D_800E0748[m].b;
    }
    addPrim(OT, LINE);
    D_800E41BC++;
    LINE->x0 = D_800E0748[m].x;
    LINE->y0 = D_800E0748[m].y + D_800E0748[m].h;
    LINE->x1 = D_800E0748[m].x;
    LINE->y1 = D_800E0748[m].y;
    LINE->x2 = D_800E0748[m].x + D_800E0748[m].w;
    LINE->y2 = D_800E0748[m].y;
    if (m == D_80071C08) {
        LINE->r0 = D_800E0748[m].r << 2 | 0x7F;
        LINE->g0 = D_800E0748[m].g << 2 | 0x7F;
        LINE->b0 = D_800E0748[m].b << 2 | 0x7F;
    } else {
        LINE->r0 = D_800E0748[m].r << 1 | 0x3F;
        LINE->g0 = D_800E0748[m].g << 1 | 0x3F;
        LINE->b0 = D_800E0748[m].b << 1 | 0x3F;
    }
    addPrim(OT, LINE);
    D_800E41BC++;
    BOX->x0 = D_800E0748[m].x;
    BOX->y0 = D_800E0748[m].y;
    BOX->w = D_800E0748[m].w;
    BOX->h = D_800E0748[m].h;
    if (m == D_80071C08) {
        BOX->r0 = D_800E0748[m].r << 1;
        BOX->g0 = D_800E0748[m].g << 1;
        BOX->b0 = D_800E0748[m].b << 1;
    } else {
        BOX->r0 = D_800E0748[m].r;
        BOX->g0 = D_800E0748[m].g;
        BOX->b0 = D_800E0748[m].b;
    }
    switch (D_800E4210) {
    case 1:
        setSemiTrans(BOX, 1);
        addPrim(OT, BOX);
        D_800E41C0++;
        break;
    case 2:
        setSemiTrans(BOX, 0);
        addPrim(OT, BOX);
        D_800E41C0++;
        break;
    case 3: /* no box: kept apart from the default for the game's switch tree */
        break;
    }
    addPrim(OT, &D_800E4128[D_800E1024][D_800E41C4]);
    D_800E41C4++;
}
#undef LINE
#undef BOX
#undef OT

#define CH (&D_800E1028[D_800E1024][D_800E41B8])
void field_debug_text(short m, short line, unsigned char *s, int x, int y)
{
    unsigned char c;

    while (*s) {
        if (D_800E0748[m].x + D_800E0748[m].w - 8 < x)
            return;
        if (D_800E41B8 >= 344)
            return;
        switch (*s) {
        case ' ':
            c = 0x3F;
            break;
        case ':':
            c = 0xD5;
            break;
        case '.':
            c = 0xB2;
            break;
        case '+':
            c = 0xB3;
            break;
        case '/':
            c = 0xD4;
            break;
        case '-':
            c = 0xD0;
            break;
        case '*':
            c = 0xCF;
            break;
        case '!':
            c = 0xAE;
            break;
        case '?':
            c = 0xAF;
            break;
        case '=':
            c = 0xDA;
            break;
        case '#':
            c = 0xD6;
            break;
        case '>':
            c = 0xD9;
            break;
        default:
            if (*s < ':')
                c = *s + 3;
            else if (*s >= 'a')
                c = *s + 0x53;
            else
                c = *s + 0x73;
            break;
        }
        s++;
        CH->u0 = (c & 0xF) * 8 - 128;
        CH->v0 = (c >> 4) * 8 - 128;
        CH->x0 = x;
        CH->y0 = y;
        D_800E1028[D_800E1024][D_800E41B8].clut = D_800E4200[D_800E0748[m].line_attr[line]];
        addPrim(&D_800E41C8[D_800E1024][m], CH);
        D_800E41B8++;
        x += 8;
    }
}
#undef CH

int field_debug_menu_add(short m, const char *s)
{
    field_strcpy(D_800E0748[m].lines[D_800E0748[m].cursor], s);
    D_800E0748[m].cursor++;
    if ((D_800E0748[m].h - 8) / 10 < D_800E0748[m].cursor)
        D_800E0748[m].cursor = 0;
    D_8009D824 = 1;
    return 1;
}

int field_debug_menu_add_colour(short m, char *s, char attr)
{
    field_strcpy(D_800E0748[m].lines[D_800E0748[m].cursor], s);
    D_800E0748[m].line_attr[D_800E0748[m].cursor] = attr;
    D_800E0748[m].cursor++;
    if ((D_800E0748[m].h - 8) / 10 < D_800E0748[m].cursor)
        D_800E0748[m].cursor = 0;
    D_8009D824 = 1;
    return 1;
}

int field_debug_menu_set_line(short m, short line, const char *s)
{
    field_strcpy(D_800E0748[m].lines[line], s);
    D_8009D824 = 1;
    return 1;
}

int field_debug_menu_set_colour(short m, short line, char attr)
{
    D_800E0748[m].line_attr[line] = attr;
    return 1;
}

void field_debug_menu_mark(short m, short v)
{
    D_800E0748[m].mark = v;
    D_8009D824 = 1;
}

void field_debug_menu_set_rgb(short m, char r, char g, char b)
{
    if (D_800E0748[m].hidden)
        return;
    D_800E0748[m].r = r;
    D_800E0748[m].g = g;
    D_800E0748[m].b = b;
    D_8009D824 = 1;
}

void field_debug_menu_close(short m)
{
    D_800E0748[m].hidden = 1;
    D_8009D824 = 1;
}

void field_debug_menu_put_away(short m)
{
    D_800E0748[m].hidden = 2;
    D_8009D824 = 1;
}

void field_debug_menus_cycle_blend(void)
{
    D_800E4210 = (D_800E4210 + 1) & 3;
}

void field_strcpy(char *dst, const char *src)
{
    while (*src)
        *dst++ = *src++;
    *dst = 0;
}

void field_strcat(char *dst, const char *src)
{
    if (*dst) {
        dst++;
        while (*dst++)
            ;
        dst--;
    }
    while (*src)
        *dst++ = *src++;
    *dst = 0;
}

int field_strlen(char *s)
{
    int n = 0;

    while (*s) {
        s++;
        n++;
    }
    return n;
}

void field_memcpy(char *dst, char *src, int n)
{
    while (n--)
        *dst++ = *src++;
}

void field_hex1(int v, char *out)
{
    out[1] = 0;
    out[0] = D_800E0208[v & 0xF];
}

void field_hex2(int v, char *out)
{
    out[2] = 0;
    out[0] = D_800E0208[(v & 0xF0) >> 4];
    out[1] = D_800E0208[v & 0xF];
}

void field_hex4(int v, char *out)
{
    out[4] = 0;
    out[0] = D_800E0208[(v & 0xF000) >> 12];
    out[1] = D_800E0208[(v & 0xF00) >> 8];
    out[2] = D_800E0208[(v & 0xF0) >> 4];
    out[3] = D_800E0208[v & 0xF];
}

/* v in decimal without leading zeros, at least one digit */
void field_decimal(int v, char *out)
{
    int started = 0;
    int div = 10000;
    int n = 0;
    int d;

    do {
        d = v / div;
        if (started || d) {
            started = 1;
            out[n++] = D_800E0208[d];
        }
        v -= d * div;
        div /= 10;
    } while (div > 1);
    out[n] = D_800E0208[v];
    out[n + 1] = 0;
}
