/* WORLD/WORLD.BIN, the world map: 0x800A0B40-0x800BD130 (its data follows to 0x800BFBF0). One object with
 * world_figure.c's model code after it: GCC 2.6.3 -O2 -G0 (no -fforce-addr: a global used twice is reached by
 * %hi/%lo at each use), ASPSX 2.21 with its divide checks. The terrain streamed in blocks and meshes, the camera, the
 * entities and their scripts, the sky and lights, the effects, the models, the save, random battles and the dialogue
 * window (FIELD.BIN's window code with one window). */

#include "world.h"
#include "sound.h"

int abs(int x);
int rsin(int a);
int rcos(int a);

/* GetGraphType decides the texture page's layout. */
#define getTPage(tp, abr, x, y)                                                                                        \
    (func_80043CC0() == 1 || func_80043CC0() == 2                                                                      \
         ? (((tp) & 3) << 9) | (((abr) & 3) << 7) | (((y) & 0x300) >> 3) | (((x) & 0x3FF) >> 6)                        \
         : (((tp) & 3) << 7) | (((abr) & 3) << 5) | (((y) & 0x100) >> 4) | (((x) & 0x3FF) >> 6) | (((y) & 0x200) << 2))
#define setSemiTrans(p, abe) ((abe) ? setcode(p, (p)->code | 2) : setcode(p, (p)->code & ~2))
/* libgpu's setlen through the tag's bitfield, as the game writes it (prims.h's byte store folds the offset into the
 * address instead). */
#ifdef NATIVE
#define setlen_tag(p, l) setlen(p, l)
#else
#define setlen_tag(p, l) (((P_TAG *)(p))->len = (l))
#endif
#define ABS(x) ((x) > 0 ? (x) : -(x))
#define ABS_DIFF(a, b) ((a) - (b) > 0 ? (a) - (b) : (b) - (a))

/* libgte's inline macros as the game has them: each operand moved to $12-$14 by its own statement (inline_c.h), and
 * single GTE moves and commands; the NATIVE forms run them on the PC's GTE. */
#ifdef NATIVE
#define gte_rtps() gte_cmd(0x180001)
#define gte_rtpt() gte_cmd(0x280030)
#define gte_op(cmd) gte_cmd((cmd) & 0x1FFFFFF)
#define gte_mtc2(reg, v) gte_write(reg, (v))
#define gte_ctc2(reg, v) gte_write_ctrl(reg, (v))
#define gte_mfc2(reg) ((int)gte_read(reg))
#define gte_ldv3(a, b, c)                                                                                              \
    (gte_write(0, ((unsigned int *)(a))[0]), gte_write(1, ((unsigned int *)(a))[1]),                                   \
     gte_write(2, ((unsigned int *)(b))[0]), gte_write(3, ((unsigned int *)(b))[1]),                                   \
     gte_write(4, ((unsigned int *)(c))[0]), gte_write(5, ((unsigned int *)(c))[1]))
#define gte_stsxy(p) (*(unsigned int *)(p) = gte_read(14))
#define gte_stsz(p) (*(unsigned int *)(p) = gte_read(19))
#define gte_stszotz(p) (*(int *)(p) = (int)gte_read(19) >> 2)
#define gte_stsxy3(a, b, c)                                                                                            \
    (*(unsigned int *)(a) = gte_read(12), *(unsigned int *)(b) = gte_read(13), *(unsigned int *)(c) = gte_read(14))
#define gte_stsz3(a, b, c)                                                                                             \
    (*(unsigned int *)(a) = gte_read(17), *(unsigned int *)(b) = gte_read(18), *(unsigned int *)(c) = gte_read(19))
#else
#define gte_rtps() __asm__ volatile("nop\nnop\n.word 0x4A180001")
#define gte_rtpt() __asm__ volatile("nop\nnop\n.word 0x4A280030")
#define gte_op(cmd) __asm__ volatile("nop\nnop\n.word " #cmd)
#define gte_mtc2(reg, v) __asm__ volatile("mtc2 %z0, $" #reg : : "rJ"(v))
#define gte_ctc2(reg, v) __asm__ volatile("ctc2 %z0, $" #reg : : "rJ"(v))
#define gte_mfc2(reg)                                                                                                  \
    ({                                                                                                                 \
        int _v;                                                                                                        \
        __asm__ volatile("mfc2 %0, $" #reg "\nnop" : "=r"(_v));                                                        \
        _v;                                                                                                            \
    })
#define gte_ldv3(a, b, c)                                                                                              \
    {                                                                                                                  \
        __asm__ volatile("move $12, %0" : : "r"(a) : "$12");                                                           \
        __asm__ volatile("move $13, %0" : : "r"(b) : "$13");                                                           \
        __asm__ volatile("move $14, %0" : : "r"(c) : "$14");                                                           \
        __asm__ volatile("lwc2 $0, 0($12)\nlwc2 $1, 4($12)\nlwc2 $2, 0($13)\nlwc2 $3, 4($13)\nlwc2 $4, 0($14)\n"      \
                         "lwc2 $5, 4($14)");                                                                           \
    }
#define gte_stsxy(p) __asm__ volatile("move $12, %0\nswc2 $14, 0($12)" : : "r"(p) : "$12", "memory")
#define gte_stsz(p) __asm__ volatile("move $12, %0\nswc2 $19, 0($12)" : : "r"(p) : "$12", "memory")
#define gte_stszotz(p)                                                                                                 \
    __asm__ volatile("move $12, %0\nmfc2 $13, $19\nnop\nsra $13, $13, 2\nsw $13, 0($12)"                               \
                     :                                                                                                 \
                     : "r"(p)                                                                                          \
                     : "$12", "$13", "memory")
#define gte_stsxy3(a, b, c)                                                                                            \
    {                                                                                                                  \
        __asm__ volatile("move $12, %0" : : "r"(a) : "$12");                                                           \
        __asm__ volatile("move $13, %0" : : "r"(b) : "$13");                                                           \
        __asm__ volatile("move $14, %0" : : "r"(c) : "$14");                                                           \
        __asm__ volatile("swc2 $12, 0($12)\nswc2 $13, 0($13)\nswc2 $14, 0($14)" : : : "memory");                       \
    }
#define gte_stsz3(a, b, c)                                                                                             \
    {                                                                                                                  \
        __asm__ volatile("move $12, %0" : : "r"(a) : "$12");                                                           \
        __asm__ volatile("move $13, %0" : : "r"(b) : "$13");                                                           \
        __asm__ volatile("move $14, %0" : : "r"(c) : "$14");                                                           \
        __asm__ volatile("swc2 $17, 0($12)\nswc2 $18, 0($13)\nswc2 $19, 0($14)" : : : "memory");                       \
    }
#endif

/* A call the game makes without the callee's prototype in sight (other parameter or return types than its
 * definition's): the cast to the type it saw gives its code. The PC calls through the real prototype. */
#ifdef NATIVE
#define VIEW(f, ...) (f)
#else
#define VIEW(f, ...) ((__VA_ARGS__)f)
#endif

typedef struct CVECTOR {
    unsigned char r, g, b, cd;
} CVECTOR;

/* The frame: two of them, each its environments, its ordering table and its packet buffer. */
typedef struct WorldFrame {
    DRAWENV draw;
    DISPENV disp;
    unsigned int ot[4096];
    char *packets;
} WorldFrame;

/* The container's animated textures (section 3): images to load in turn, each a word, a RECT and the pixels. */
typedef struct WorldTexAnimEntry {
    unsigned int offset; /* of the first image, from the table */
    unsigned short size; /* of each image */
    unsigned char frames;
    unsigned char ticks; /* vsyncs per frame */
} WorldTexAnimEntry;
typedef struct WorldTexAnim {
    unsigned int count;
    WorldTexAnimEntry anims[1];
} WorldTexAnim;

/* A terrain block (0xB800 bytes, 23 sectors): one of the 9 slots that hold them (at D_800E5714), or a request for
 * one; the same 8 bytes. */
typedef struct WorldBlock {
    struct WorldBlock *next;
    short block; /* the world's block, 9 by 7 */
    short slot;  /* a request's slot, once it has one */
} WorldBlock;

/* A terrain triangle (12 bytes): its corners (vertex numbers), its type (low 5 bits the ground type, 0xE0 all set:
 * no way across), the corners' UVs and the texture word (low 9 bits the texture; in its high byte 0x40 marks it
 * walked by the path search). type | flags << 8 is the ground type the models' masks test. */
typedef struct WorldTriangle {
    unsigned char corner[3];
    unsigned char type;
    unsigned char uv[3][2];
    unsigned char tex;
    unsigned char flags;
} WorldTriangle;

/* A mesh of the terrain (8192 units square), unpacked into its own buffer at D_800E5A38. */
typedef struct WorldMesh {
    struct WorldMesh *next;
    WorldTriangle *triangles; /* 0x04 */
    SVECTOR *vertices;        /* 0x08 */
    SVECTOR *normals;         /* 0x0C */
    short x, z;               /* 0x10: in meshes (36 by 28); compared as one word too */
    short triangle_count;     /* 0x14 */
    short age;                /* 0x16: frames since it was last wanted */
} WorldMesh;

/* A mesh waiting for its block to be read before it's unpacked. */
typedef struct WorldMeshJob {
    struct WorldMeshJob *next;
    WorldMesh *mesh;
} WorldMeshJob;

/* A probe of the ground (0x30 bytes): rows of five (a middle and four round it) fan out from the player each frame,
 * and the first row whose five all find the ground gives the player's ground. */
typedef struct WorldProbe {
    VECTOR pos;              /* 0x00 */
    SVECTOR local;           /* 0x10: in its mesh */
    WorldMesh *mesh;         /* 0x18 */
    WorldTriangle *triangle; /* 0x1C */
    short x, z;              /* 0x20: its mesh; compared as one word too */
    short state;     /* 0x24: 1 placed, 2 on the ground (near the player's height), 3 not, 4 its mesh isn't unpacked */
    short direction; /* 0x26 */
    short height;    /* 0x28 */
    short type;      /* 0x2A: the triangle's ground type */
    unsigned char pad2C[4];
} WorldProbe;

/* One of an entity's last grounds, newest first: the triangle and its mesh's place. */
typedef struct GroundCache {
    WorldTriangle *tri;
    short x, z;
} GroundCache;

/* A script call saved on an entity's stack: where to go back to. */
typedef struct WorldScriptFrame {
    short pc;
    unsigned char wait;
    unsigned char prio;
} WorldScriptFrame;

/* A world map entity (0xE0 bytes, a list from D_8010AD38; D_80109D74 runs the system scripts): the party, vehicles,
 * the scripts' actors. */
typedef struct WorldEntity {
    struct WorldEntity *next;  /* 0x00: the list's (or the free list's) next */
    struct WorldEntity *link;  /* 0x04: what it ran into, or got off (a press runs its function 3 or 4) */
    struct WorldEntity *rider; /* 0x08: the one inside it, carried and posed with it */
    VECTOR pos;                /* 0x0C */
    VECTOR prev;               /* 0x1C: where it was before this frame's move; its vehicle slot keeps it */
    WorldScriptFrame calls[4]; /* 0x2C */
    short dir;                 /* 0x3C */
    short dir_add;             /* 0x3E */
    short dir_goal;            /* 0x40 */
    short height;              /* 0x42: the ground's height under it */
    short lift;                /* 0x44 */
    short pc;                  /* 0x46: its script's next word (0: none) */
    short ground;              /* 0x48 */
    short ground_type;         /* 0x4A: the ground's type in the low 5 bits, more above */
    short move_dir;            /* 0x4C: the way wait_move moves it */
    short unk4E;               /* 0x4E */
    unsigned char model;       /* 0x50 */
    unsigned char flags; /* 0x51: 1 moved, 2 on a loaded mesh (drawn), 4 keeps its height, 8 no block scripts nor saved
                          * place, 0x10 no scripts, 0x20 animation holds its last frame, 0x40 speed x16, 0x80 height
                          * held */
    unsigned char callee;    /* 0x52: the model whose function its script ran last */
    unsigned char frame;     /* 0x53 */
    unsigned char depth;     /* 0x54: calls saved */
    unsigned char speed;     /* 0x55: a step per frame (x16 with flag 0x40) */
    unsigned char wait;      /* 0x56: frames left of wait_move */
    unsigned char prio;      /* 0x57: its script's priority */
    unsigned char unk58;     /* 0x58: frame rate in the high nibble (ticks a frame) */
    unsigned char tick;      /* 0x59: ticks toward the next frame */
    char unk5A[2];           /* 0x5A */
    unsigned char lift_step; /* 0x5C: the lift goes down by it (signed) each frame of wait_move */
    signed char anim;        /* 0x5D: the animation scripts set (0: by its speed) */
    signed char last_mode;   /* 0x5E: its model's mode when last drawn (-1 on clear) */
    signed char rise;        /* 0x5F: y goes up by it each frame of wait_move */
    GroundCache grounds[6];  /* 0x60 */
    POLY_FT4 shadow[2];      /* 0x90: per buffer; pad1 and pad2 keep its offset from the focus */
} WorldEntity;

/* A vehicle's saved place (6 at D_8010AD50, 8 bytes each). */
typedef struct WorldPlace {
    int xw; /* x in bits 0-18, the model in 19-23, the direction >> 4 in 24-31 */
    int zw; /* z in bits 0-17, y from 18 */
} WorldPlace;

/* A value on the script machine's stack: the word and the push's opcode (0x110 a value, else a variable). */
typedef struct WorldScriptValue {
    int value;
    unsigned short type;
} WorldScriptValue;

/* An entry of the scripts' table: the key and the word its script starts at. */
typedef struct WorldScriptKey {
    unsigned short key;
    unsigned short pc;
} WorldScriptKey;

/* A light zone (16 at D_8010B178): near it the light and the sky take its colours. */
typedef struct WorldZone {
    VECTOR pos;     /* 0x00 */
    CVECTOR light;  /* 0x10: light 0's colour; cd (0x13) on */
    CVECTOR top;    /* 0x14: the sky's top colour */
    CVECTOR bottom; /* 0x18: its bottom colour */
    int outer;      /* 0x1C: reach where the base colours are back, in 1024s past inner */
    int inner;      /* 0x20: reach of the full colours, in 1024s */
} WorldZone;

/* The screen layers (world_layers_update): 0 a fade (a TILE), 1 and 2 scrolling textured overlays; per buffer. */
typedef union WorldLayerPrim {
    TILE tile;
    SPRT sprt;
} WorldLayerPrim;

/* The marsh creature's trail (48 points at D_8010C2AC, a ring; D_8010C42C the head's): its place from (0x34000,
 * 0x20000), its direction and height. 12 sprites (D_8010C430, per buffer) are drawn at every fourth point. */
typedef struct WorldTrailPoint {
    unsigned short x, z;
    unsigned short direction;
    unsigned short y;
} WorldTrailPoint;

/* One triangle of the path search's trail (a stack): its mesh, the triangle and the edges tried (1 corners 0-1,
 * 2 corners 1-2, 4 corners 2-0). */
typedef struct WorldPathStep {
    WorldMesh *mesh;
    WorldTriangle *tri;
    unsigned char tried;
} WorldPathStep;

/* Three spots of the world (D_800C68E8) where the ground sways and pushes the party while it is stirred up (count
 * goes up 10 a frame while the player moves on ground type 0xE there, to 100, and runs down a step a frame). */
typedef struct WorldSpot {
    short x, z;            /* its centre in its mesh */
    short dir;             /* the way it sways */
    short count;           /* 0-100 */
    signed char verts[12]; /* the mesh's vertices it moves, -1 ends */
} WorldSpot;

/* A frame of an effect's animation (D_800C6A10): a kind runs on through the entries after it. */
typedef struct FxKind {
    unsigned char frames; /* frames it shows; 0x80: the run's last */
    unsigned char mode;   /* bits 0-1 the blend; bits 2-4 how it fades (world_fx_update) */
    unsigned char w, h;   /* half its size, in 8ths */
    unsigned char u0, v0, u1, v1;
    unsigned short clut;
    short unkA;
} FxKind;
/* One of the world's 32 effects (smoke, dust, splashes): a camera-facing or flat textured quad. */
typedef struct Fx {
    struct Fx *next;
    VECTOR pos;           /* pos.pad: its fade has turned */
    short vx, vy, vz;     /* its speed */
    short dir;            /* its facing, for one that turns */
    unsigned char kind;   /* its D_800C6A10 entry */
    unsigned char frames; /* frames left of that entry */
    unsigned char turn;   /* turned by dir, not facing the camera */
    unsigned char fall;   /* taken off vy each frame */
    short shade;          /* its grey */
    short pad22;
    POLY_FT4 poly[2];
} Fx;
/* Two emitters (D_8010D9B8): every `period` frames, effect `type` at the entity with model `model`. */
typedef struct FxEmitter {
    signed char model, type, period, timer;
} FxEmitter;
/* The scratchpad: what world_fx_start starts the next effect with, each item reached through its own address
 * (through one struct pointer GCC folds the fields to constant addresses, the game keeps them in a register). */
#define FX_POS ((VECTOR *)0x1F800000)
#define FX_VEL ((SVECTOR *)0x1F800010) /* its speed, turned by the yaw it is given */
#define FX_OFF ((SVECTOR *)0x1F800018) /* its place from FX_POS, turned by the other angle */
#define FX_DIR (*(short *)0x1F800020)

/* A tint: an offset added to every colour of a model's packets. */
typedef struct Tint {
    short r, g, b, pad;
} Tint;
/* A tint as world_tint_figure takes it, in the scratchpad (not aligned for the shorts). */
typedef struct TintScratch {
    unsigned char r[2], g[2], b[2];
    unsigned char on;
} TintScratch;
/* The lights as world_bake_figure_light takes them, in the scratchpad (not aligned for the shorts): field.c's
 * LightScratch. */
typedef struct LightScratch {
    unsigned char ambient[3];
    unsigned char rgb[3][3];
    unsigned char v[3][6]; /* each light's direction, three s16 */
    unsigned char x1E;
} LightScratch;

/* A region's encounters on one kind of ground (32 bytes). A battle word is its chance (compared whole against a
 * random byte << 8, so the top bits weigh) and its battle (low 10 bits). */
typedef struct WorldEncounters {
    unsigned short rate;       /* bit 0: on; high byte: the danger's divisor */
    unsigned short battles[6]; /* tried in turn against one roll */
    unsigned short special[4]; /* two back attacks, a pincer (2+ members), a side attack */
    unsigned short chocobo[4]; /* on chocobo tracks with the lure */
    unsigned short pad1E;
} WorldEncounters;
/* A battle by threshold: Yuffie's by level, the chocobos' with their rating. */
typedef struct BattlePick {
    unsigned short key, value;
} BattlePick;

/* Where a field exit lands (script enter_field (a, b): entry (a - 1) * 2 + (b & 1)). */
typedef struct FieldEntry {
    short x, y;
    unsigned short triangle;
    unsigned short field;
    unsigned char facing, pad9[3];
} FieldEntry;

/* A vertex as the scratchpad holds them (8 bytes). */
typedef struct WorldVertex {
    short x, y, z, pad;
} WorldVertex;

/* The exe's types the world map shares with the field (field.c's). */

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
    short scale;                                      /* 0x10: the map's unit, 512 = 1 */
    unsigned char view_frames, view_frame, view_ease; /* 0x12: the focus height's easing: 1 linear, 2 smooth, 3 done */
    unsigned char pad15;
    short view_offset;        /* 0x16: the camera's height offset */
    short view_from, view_to; /* 0x18 */
    unsigned char pad1C;
    unsigned char scroll_mode;       /* 0x1D: 0 follow the model, 1-3 to a model, 4 at once, 5 linear, 6 smooth */
    unsigned char scroll_model;      /* 0x1E */
    unsigned char scroll_state;      /* 0x1F: 0 not applied yet, 2 done */
    short scroll_frames;             /* 0x20 */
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
    unsigned int keys[4];          /* 0x68: the pad: held, previous, pressed, released */
    unsigned int keys_alt[4];      /* 0x78: the same for the other mapping */
    short movie_frame;             /* 0x88 */
    FieldSwing shake_x, shake_y;   /* 0x8A */
    short bg_scroll[4];            /* 0xA6: layers 3 and 4's x and y per frame (bgscr) */
    unsigned short bg_depth[2];    /* 0xAE: layers 4 and 3's slots in the ordering table (bgdph) */
    unsigned char locked_tris[64]; /* 0xB2: a bit per walkmesh triangle (idlck) */
    unsigned char bg_groups[64];   /* 0xF2: the state bits each background group shows in; [0] also mgame's game */
} FieldState;

/* The world map's messages as a field's scripts section (world_dialogue_init points the window code at them): a head
 * whose text offset (8) gives the dialogue right after it. */
typedef struct WorldMessages {
    unsigned char version[2];
    unsigned char entities;
    unsigned char models;
    unsigned short text;
    unsigned short musics;
    short table[63]; /* 0x800BE5F0: a count (62), then each string's offset from the table; the strings follow */
} WorldMessages;

/* A dialogue window (0x30 bytes, four at D_80083274; the world map uses the first). */
typedef struct FieldWindow {
    unsigned char *text;  /* its own copy of the string, D_801162B4 */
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
    unsigned char special; /* 0x1B: 1 a clock, 2 a number */
    unsigned char x1C;
    unsigned char digits; /* 0x1D */
    unsigned char pad1E[2];
    int number;               /* 0x20 */
    short cursor_x, cursor_y; /* 0x24: ask's pointer */
    short special_x, special_y;
    short state;          /* 0x2C: 0 closed, 1 opening ... 7 closing */
    unsigned short flags; /* 0x2E: bit 0 keeps it open, bit 1 the text all at once */
} FieldWindow;

/* The game clock (main.c's, volatile there): the play time and the countdown, in seconds, and their fractions. */
typedef struct GameClock {
    unsigned int play;
    unsigned int countdown;
    unsigned int play_frac;
    unsigned int countdown_frac;
} GameClock;

/* The world map's part of the save: the field's banks 0x380-0x3FF (0x8009D608), which add up to 0. */
typedef struct WorldBank {
    unsigned char pad0[6];
    unsigned char x06;           /* 0x8009D60E: bit 4 */
    unsigned char pad7[0x2D];
    unsigned short last_battle;  /* 0x8009D63C */
    unsigned short x36;          /* 0x8009D63E: the wide-probe countdown */
    WorldPlace places[6];        /* 0x8009D640: the vehicles' places */
    unsigned int vehicles[3];    /* 0x8009D670: models 21-23, x in the low half, z in the high; 0 none */
    int spots;                   /* 0x8009D67C: the swaying spots' counts and frame */
    unsigned short where;        /* 0x8009D680: bits 0-11 the yaw, 12-13 the view, 14-15 the minimap's mode */
    unsigned char pad7A;
    unsigned char visitor;         /* 0x8009D683: the next visitor model */
    unsigned char chocobo_rating;  /* 0x8009D684 */
    unsigned char kind;            /* 0x8009D685: the player's model (43: the Highwind with a chocobo) */
    unsigned char view;            /* 0x8009D686: the map (0, 2, 3) */
    unsigned char sum;             /* 0x8009D687: makes the bytes add up to 0 */
} WorldBank;
/* The field's variable banks (0x8009D288, 0x500 bytes) as the world map reads them. */
typedef struct WorldBanks {
    unsigned short progress; /* 0x000: the story's progress */
    unsigned char pad002[0x1A];
    unsigned short menu_shown;  /* 0x01C (0x8009D2A4): bit n shows the field menu's entry n */
    unsigned short menu_locked; /* 0x01E: and greys it out */
    unsigned char pad020[0x3F];
    unsigned char countdown_on; /* 0x05F (0x8009D2E7) */
    unsigned char pad060[0x1A];
    unsigned char x07A;         /* 0x07A (0x8009D302): bit 0 */
    unsigned char pad07B[0x8E];
    unsigned char party[3];     /* 0x109 (0x8009D391): the party as the scripts see it */
    unsigned char pad10C[0x79];
    unsigned char x185;         /* 0x185 (0x8009D40D): bit 0 Yuffie can be met */
    unsigned char pad186[0x1E2];
    unsigned char place_name[0x18]; /* 0x368 (0x8009D5F0) */
    WorldBank world;            /* 0x380 */
    unsigned char pad400[0x100];
} WorldBanks;
/* The save from its party on (field.c's FieldSave; the save starts at 0x8009C6E4, menu.h's save_data), D_8009CBDC:
 * the clock and the field's variable banks (bank 1/2 at 0, 3/4 at 0x100, 11/12 at 0x200, 13/14 at 0x300, 15 at
 * 0x400). */
typedef struct FieldSave {
    unsigned char party[4]; /* 0x8009CBDC: character ids, 0xFF none */
    unsigned char pad4[0x684];
    GameClock clock; /* 0x8009D264: not volatile here (a volatile member makes every access to the save volatile) */
    unsigned char pad698[0x14];
    union {
        unsigned char bytes[0x500]; /* 0x8009D288 */
        WorldBanks w;
    } banks;
    unsigned short locked; /* 0x8009D788: bit n, character n can't be swapped out */
    unsigned short joined; /* 0x8009D78A: bit n, character n has joined */
    unsigned char padBB0[0x44];
    unsigned char message_speed; /* 0x8009D7D0: the text speed setting, inverted */
} FieldSave;
#define WORLD D_8009CBDC.banks.w.world

/* The exe's globals (as field.c has them). */
extern unsigned char D_80062F19;      /* party_effects[1]: the encounter rate */
extern unsigned char D_80062F1A;      /* party_effects[2]: the chocobo lure */
extern unsigned char D_80062F1B;      /* party_effects[3]: bit 7 halves the special battles' chances */
extern unsigned char D_80071E2C;      /* windows open */
extern unsigned char D_80071E30;      /* btlck */
extern unsigned char D_80071E34;      /* the party changed */
extern unsigned char D_800722C4;      /* the entity whose script runs */
extern unsigned char D_80075E24[256]; /* the scratch bank (banks 5, 6) */
extern unsigned char D_8008326C[];    /* each window's owner entity, 0xFF free */
extern FieldWindow D_80083274[4];
extern volatile short D_80095DD4;     /* the CD busy */
extern FieldState D_8009ABF4;
extern unsigned char *D_8009C6DC; /* the scripts section */
extern FieldState *D_8009C6E0;
extern FieldSave D_8009CBDC;
/* FieldSave.clock as main.c's volatile object of its own: world_start_countdown writes the countdown through a volatile
 * access (the save's clock isn't volatile: a volatile member would make every access to the save volatile). */
extern volatile GameClock D_8009D264;
extern unsigned char D_8009D820; /* debug: bits 0-1 trace */
struct Window; /* text_draw.c's windows */

/* The exe's functions the world map calls. */
int IsIdleGPU(int max);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
MATRIX *MulRotMatrix0(MATRIX *m0, MATRIX *m1);
void OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
void PutDrawEnv(DRAWENV *env);
MATRIX *ReadRotMatrix(MATRIX *m);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
void RotMatrixX(int a, MATRIX *m);
void RotMatrixY(int a, MATRIX *m);
MATRIX *RotMatrixYXZ(SVECTOR *r, MATRIX *m);
void RotMatrixZ(int a, MATRIX *m);
VECTOR *RotTrans(SVECTOR *v0, VECTOR *v1, long *flag);
void SetBackColor(int r, int g, int b);
void SetColorMatrix(MATRIX *m);
void SetDefDispEnv(DISPENV *env, int x, int y, int w, int h);
void SetDispMask(int mask);
void SetFarColor(int r, int g, int b);
void SetGeomOffset(int x, int y);
void SetGeomScreen(int h);
void SetLightMatrix(MATRIX *m);
void SetRotMatrix(MATRIX *m);
void SetTransMatrix(MATRIX *m);
MATRIX *TransMatrix(MATRIX *m, VECTOR *v);
void cd_cancel(void);
void cd_init(void);
int cd_read_lzs(unsigned int lba, unsigned int size, void *dest, void (*callback)(void));
unsigned int func_8001C808(void);
unsigned int func_8001C8D4(void);
void func_8001F1BC(struct Window *windows, int count, void *ot, int buf);
void func_80024A3C(int a);
int func_80025658(int n);
unsigned char *func_800257CC(int id);
void func_80026090(void);
void func_800260DC(void);
void func_800262D8(void);
void func_80043814(DRAWENV *env, int x, int y, int w, int h);
void func_80043938(int mode);
int func_80043CC0(void);
void func_80044000(RECT *r, void *p);
void func_80044064(RECT *r, void *p);
void func_80044244(unsigned int *ot, int n);
void func_8004433C(unsigned int *ot);
void func_800444AC(DISPENV *env);
void func_80044A68(DR_MODE *p, int dfe, int dtd, int tpage, RECT *tw);
int func_800484A8(void);

/* The world map's globals. */
extern unsigned int *D_800BD130; /* the frame's ordering table */
extern int D_800BD134; /* how near a triangle must be to be checked against the screen's middle */
extern int D_800BD138; /* map 2's fog depth (0 elsewhere) */
extern int D_800BD13C; /* set: a near triangle covers the screen's middle (160, 160) */
extern WorldTriangle *D_800BD140;
extern WorldTriangle *D_800BD144; /* a triangle to look for: cleared once it is drawn */
extern unsigned int D_800BD148[512]; /* the terrain's texture words */
extern BattlePick D_800BD948[8]; /* Yuffie: the level below which, her battle */
extern BattlePick D_800BD968[32]; /* the chocobo battles: battle, the chocobo's rating */
extern WorldEncounters D_800BD9E8[16][4]; /* by region, then ground slot */
extern short D_800BE1E8[]; /* arctangents, 512 */
extern WorldMessages D_800BE5E8;
extern FieldEntry D_800BF5F0[];
extern int D_800C65EC; /* the projection's distance */
extern int D_800C6614[]; /* the party chocobo's ground masks, by world_chocobo_kind's kind */
extern int D_800C6628[4]; /* the views' tilts */
extern int D_800C6638[4]; /* and distances */
extern SPRT D_800C6648[2]; /* the blinking sprite, by frame */
extern unsigned char D_800C6670[4]; /* the map's width in blocks, by kind */
extern unsigned char D_800C6674[4]; /* its height */
extern unsigned char D_800C6678[26][8]; /* per model, an 8 by 8 bit shape of what it blocks (row by row) */
extern unsigned char D_800C6748[]; /* per model: its place slot, 6 and up none */
extern CVECTOR D_800C6768; /* the sky's top colour */
extern CVECTOR D_800C676C; /* its bottom colour */
extern POLY_G4 D_800C6770[2]; /* the sky's gradient, one per buffer */
extern POLY_FT4 D_800C67B8[2]; /* the sun (or moon?), per buffer */
extern MATRIX D_800C6808; /* the light matrix */
extern MATRIX D_800C6828; /* map 2's */
extern MATRIX D_800C6848; /* the colour matrix */
extern int D_800C6868[]; /* per step: the shift added to the colours */
extern int D_800C68A8[]; /* per step: the colours' scale */
extern WorldSpot D_800C68E8[3];
extern unsigned char D_800C6924[][4]; /* per effect: its first kind, whether it turns */
extern FxKind D_800C6A10[];
extern Tint D_800C70DC[7];
extern signed char D_800C7114[][32]; /* per container: each model id's header (1-based), -1 none */
extern unsigned char D_800C72B4[16][4]; /* each region's four ground types */
extern unsigned char D_800C72F4[16]; /* each region's chance of Yuffie */
extern unsigned char D_800C7304[]; /* the digits in the game's text */
extern POLY_FT4 D_800C7314[2]; /* the large map */
extern SPRT D_800C7364[2]; /* the small map */
extern POLY_G3 D_800C738C[2]; /* the camera's arrow */
extern unsigned int D_800C73C4[6]; /* each marker's colour */
extern unsigned char D_800C73DC[6]; /* the vehicles' models marked ([0]: the player) */
extern DiscFile D_800C73E4[]; /* the containers, by number */
extern DiscFile D_800C744C[]; /* the same for the S ones */
extern DiscFile D_800C74A4[]; /* by kind: the blocks again, 2 by 2 together */
extern DiscFile D_800C74C4[]; /* WM0-WM3.BSZ */
extern DiscFile D_800C74E4[]; /* WM*.MAP by map kind */
extern unsigned char *D_800C80BC;
extern int D_800C84C4; /* the climb, eased */
extern int D_800C84C8; /* the buttons last frame */
extern short D_800C84CC; /* the direction pressed (a facing from the camera), -1 none */
extern short D_800C84D0; /* the speed, eased, while flying or on map 2 */
extern int D_800C84D4; /* the yaw when the zoom began, -0x800 to 0x7FF */
extern int D_800C84D8; /* it's past 128 */
extern int D_800C84DC;
extern int D_800C84E0; /* D_800C84D8 last frame */
extern int D_800C84E4; /* D_800BD13C eased (7/8 of the old), in 256ths */
extern int D_800C84E8; /* a countdown */
extern int D_800C84EC; /* frames it has been */
extern int D_800C84F0; /* the VSync count last frame */
extern WorldFrame D_800C84F4[2];
extern char *D_800D05DC; /* the packet buffer's start */
extern char *D_800D05E0; /* the next free packet */
extern WorldFrame *D_800D05E4;
extern int D_800D05E8; /* which frame */
extern unsigned int D_800D05EC[0x1C00]; /* section 4: the event scripts */
extern WorldTexAnim D_800D75EC; /* section 3: the animated textures */
extern int D_800E55EC;
extern int D_800E55F0; /* the screen centre's row */
extern int D_800E55F4; /* the sky shown */
extern int D_800E55F8; /* the party above the ground's height + 200 */
extern int D_800E55FC; /* the controls on */
extern int D_800E5600;
extern int D_800E5604;
extern int D_800E5608; /* the yaw turned toward */
extern int D_800E560C; /* the yaw */
extern int D_800E5610; /* the tilt */
extern int D_800E5614; /* the camera's distance */
extern int D_800E5618; /* the camera's control: 0 turn only, 1 also tilt and distance by hand */
extern int D_800E561C; /* its turn per frame */
extern int D_800E5620; /* the tilt's */
extern int D_800E5624; /* the distance's */
extern int D_800E5628;
extern int D_800E5630; /* screen shake on */
extern int D_800E5634; /* the map: 0 the world, 2 and 3 the two others */
extern int D_800E5638; /* the distance eased toward */
extern int D_800E563C; /* the tilt eased toward */
extern int D_800E5640; /* the height zoomed to */
extern int D_800E5644; /* the height's step while leaving */
extern unsigned int D_800E5648; /* the view mode */
extern int D_800E564C; /* the screen centre's row eased toward */
extern unsigned int D_800E5650; /* the one before */
extern int D_800E5654; /* the roll */
extern int D_800E5658; /* the zoom's direction */
extern int D_800E565C; /* its speed */
extern int D_800E5660; /* the zoom, 0-256 */
extern int D_800E5664; /* added to the view's tilt */
extern int D_800E5668; /* the facing */
extern int D_800E566C; /* the world map's state */
extern int D_800E5670; /* frames of the halved move left */
extern int D_800E5674; /* the party chocobo's kind */
extern int D_800E5678; /* the curve's depth */
extern void *D_800E567C; /* the main loop's preloaded images (LZS, at 0x801B0000), or 0 */
extern DR_MODE D_800E5680[2];
extern MATRIX D_800E5698; /* the camera's rotation */
extern MATRIX D_800E56B8; /* its translation */
extern short D_800E56D8; /* the pitch */
extern DR_MODE D_800E56DC[2];
extern int D_800E56F4; /* the sprite's state: 1 waiting, 2 blinking, 3 still */
extern int D_800E56F8; /* the focus is easing toward its target */
extern VECTOR D_800E56FC; /* the player's ground */
extern int D_800E570C; /* which 8 rows of probes are this frame's */
extern int D_800E5710; /* frames since the other rows were last tried */
extern unsigned char *D_800E5714; /* the slots' memory */
extern WorldBlock D_800E5718[9]; /* the slots */
extern WorldBlock *D_800E5760; /* the free slots */
extern WorldBlock *D_800E5764; /* slots read, the latest wanted first */
extern WorldBlock *D_800E5768; /* slots being read */
extern WorldBlock D_800E576C[20];
extern WorldBlock *D_800E580C; /* the free requests */
extern WorldBlock *D_800E5810; /* requests waiting for the CD */
extern int D_800E5814; /* frames the read in flight may still take */
extern int D_800E5818; /* frames with 3 or more slots being read */
extern int D_800E581C; /* the file's block being read */
extern int D_800E5820; /* the slot being read, -1 none */
extern int D_800E5824; /* map_stage */
extern int D_800E5828;
extern WorldMeshJob D_800E582C[64];
extern WorldMeshJob *D_800E5A2C; /* jobs waiting */
extern WorldMeshJob *D_800E5A30; /* free jobs */
extern int D_800E5A34; /* set when this frame's unpacking is done */
extern unsigned char D_800E5A38[32][0x1200];
extern WorldMesh D_80109A38[32];
extern WorldMesh *D_80109D38; /* free meshes */
extern WorldMesh *D_80109D3C; /* meshes unpacked */
extern WorldMesh *D_80109D40; /* meshes wanted, not unpacked yet */
extern VECTOR D_80109D44; /* the focus */
extern int D_80109D54;
extern int D_80109D58;
extern WorldMesh *D_80109D5C; /* the mesh the player stands on */
extern WorldTriangle *D_80109D60; /* its triangle */
extern int D_80109D64;
extern int D_80109D68;
extern int D_80109D6C;
extern int D_80109D70;
extern WorldEntity D_80109D74; /* the system scripts' entity */
extern WorldEntity D_80109E54; /* the model the Highwind carries */
extern WorldEntity D_80109F34[16]; /* the pool */
extern WorldEntity *D_8010AD34; /* the free list */
extern WorldEntity *D_8010AD38; /* the list */
extern WorldEntity *D_8010AD3C; /* the current one (the scripts') */
extern WorldEntity *D_8010AD40; /* the player */
extern short D_8010AD44;
extern short D_8010AD48;
extern short D_8010AD4C;
extern WorldPlace *D_8010AD50;
extern int D_8010AD54;
extern int D_8010AD58;
extern int D_8010AD5C; /* the player's climb step */
extern int D_8010AD60;
extern int D_8010AD64; /* the chocobo's sink into a river */
extern WorldScriptKey *D_8010AD68; /* the scripts' table */
extern unsigned short *D_8010AD6C; /* their code */
extern WorldScriptValue D_8010AD70[4]; /* the stack */
extern WorldScriptValue *D_8010AD90; /* its top */
extern unsigned char *D_8010AD94[4]; /* the variables' areas: the save's, then three on the scratch area */
extern unsigned char D_8010ADA4[64]; /* the scripts' scratch area */
extern WorldEntity *D_8010ADE4; /* the entity whose script runs */
extern int D_8010ADE8;
extern int D_8010ADEC; /* system script 1 ran: its end starts every entity's function 1 */
extern short D_8010ADF0; /* the ground type whose block script last ran */
extern VECTOR D_8010ADF4[3]; /* places save_pos keeps */
extern int D_8010AE24[2]; /* the first two buttons let go this frame (0x20 + their bit) */
extern int D_8010AE2C[2]; /* the first two buttons pressed this frame */
extern VECTOR D_8010AE34; /* where restore_player_pos puts the player */
extern int D_8010AE44; /* the clouds' scroll, 0-255 */
extern int D_8010AE48; /* the yaw they were last scrolled for */
extern int D_8010AE4C; /* the ground type under the player */
extern int D_8010AE50;
extern int D_8010AE54; /* a bit per level entered (world_level_enter), highest the current */
extern int D_8010AE58; /* the random byte last taken */
extern unsigned char D_8010AE5C[0x209]; /* the random bytes */
extern DR_MODE D_8010B068[2]; /* the sky gradient's draw mode (dither off), per buffer */
extern int D_8010B080; /* the horizon's row */
extern POLY_FT4 D_8010B084[2][3]; /* the clouds, per buffer */
extern int D_8010B174; /* the sun is drawn */
extern WorldZone D_8010B178[16];
extern WorldZone *D_8010B3B8; /* the zone the point_ commands set */
extern WorldLayerPrim D_8010B3BC[2][3];
extern DR_MODE D_8010B434[2][3];
extern int D_8010B47C[3]; /* per layer: the step per frame (layer 0's in 256ths of its level + 128) */
extern int D_8010B488[3]; /* the level (the layer's grey) */
extern int D_8010B494[3]; /* the level it stops at going up */
extern int D_8010B4A0[3]; /* frames until the layer fades back out; layers 1, 2 also scroll by it */
extern SVECTOR D_8010B4AC[256];
extern int D_8010BCAC[256];
extern unsigned short D_8010C0AC[256];
extern WorldTrailPoint D_8010C2AC[48];
extern WorldTrailPoint *D_8010C42C;
extern POLY_FT4 D_8010C430[2][12];
extern short D_8010C7F0; /* the direction it heads */
extern short D_8010C7F4; /* frames until it picks a new turn */
extern short D_8010C7F8; /* its turn per frame */
extern int D_8010C800; /* it stands on the ground (the last ground test) */
extern int D_8010C804; /* it's out */
extern int D_8010C808;
extern GroundCache D_8010C80C[6];
extern WorldPathStep D_8010C83C[40]; /* the trail */
extern WorldPathStep *D_8010CA1C; /* the trail's head, 0 when no search runs */
extern WorldPathStep *D_8010CA20; /* its last step, once the search ends */
extern WorldMesh *D_8010CA24[20]; /* the meshes whose marks are cleared */
extern WorldMesh **D_8010CA74; /* the end of the used ones */
extern int D_8010CA78; /* the side the path left the mesh by: 1 -x, 2 -z, 3 +x, 4 +z */
extern short D_8010CA7C; /* the block it goes on in */
extern short D_8010CA80;
extern SVECTOR D_8010CA84; /* where it enters that block's mesh */
extern int D_8010CA8C; /* the search: 0 idle, 1 running, 2 a full trail, 3 no way */
extern VECTOR D_8010CA90[3]; /* per walker: the point it heads for */
extern WorldPathStep *D_8010CAC0[3]; /* per walker (0, or the chocobos 0x29 and 0x2A): its step on the trail */
extern int D_8010CACC[3]; /* per walker: steps left to walk */
extern int D_8010CAD8[3]; /* per walker: its heading */
extern int D_8010CAE4[3]; /* per walker: its distance to the point last frame */
extern int D_8010CAF0; /* how the trail was taken (world_walk_start's mode) */
extern int D_8010CAF4;
extern int D_8010CAF8; /* head for the fixed point, else away from the player */
extern short D_8010CAFC; /* which of models 0x15-0x17 comes next */
extern short D_8010CB00; /* the turn it gives: +-16 */
extern short D_8010CB04; /* frames left of this round */
extern short D_8010CB08; /* the frame the model shows at */
extern short D_8010CB0C; /* the round's length */
extern short D_8010CB10; /* the heading it was shown at */
extern int D_8010CB14; /* the sway's frame */
extern int D_8010CB18;
extern int D_8010CB1C;
extern int D_8010CB20;
extern Fx D_8010CB24[32];
extern Fx *D_8010D9A4; /* the free ones */
extern Fx *D_8010D9A8; /* the live ones */
extern Fx *D_8010D9AC;
extern Fx *D_8010D9B0;
extern unsigned int D_8010D9B4; /* frames counted */
extern FxEmitter D_8010D9B8[2];
extern unsigned int D_8010D9C0[0x2000]; /* the songs */
extern unsigned int *D_801159C0[7]; /* each song's start in it */
extern int D_801159DC; /* music on */
extern int D_801159E0; /* the music playing (1-7) */
extern signed char D_801159E8[43]; /* per model id: its header in the loaded file, -1 not there */
extern signed char D_80115A14[43]; /* per WM3.BSZ model: set up */
extern unsigned int *D_80115A40; /* WM3.BSZ as read */
extern unsigned char *D_80115A44; /* where the next model's packets go */
extern int D_80115A48; /* the leader's models are in */
extern int D_80115A4C; /* the container's are in */
extern int D_80115A50; /* WM3.BSZ is in */
extern int D_80115A54;
extern int D_80115A58; /* the container (WMn.TXZ) the models come from */
extern int D_80115A5C;
extern int D_80115A60; /* a model file being read */
extern int D_80115A64;
extern int D_80115A68; /* the container is 3, 4, 6 or 8 */
extern unsigned char D_80115A6C[];
extern int D_8011626C; /* the exit kind: 1 a battle, 2 a reset */
extern int D_80116270; /* the exit key (the field to enter) */
extern int D_80116274; /* the battle */
extern int D_80116278; /* the countdown runs */
extern int D_8011627C; /* frames walked toward the next roll */
extern int D_80116280; /* random battles on (script set_encounters) */
extern int D_80116284; /* the danger */
extern short D_80116288; /* the question's first choice line */
extern short D_8011628C; /* and its last */
extern short D_80116290; /* the answer */
extern unsigned char *D_80116298; /* the dialogue, 0 for none */
extern short D_8011629C[]; /* the text speed's acceleration */
extern short D_801162A0[]; /* the text speed's credit */
extern short D_801162A4[]; /* the page */
extern short D_801162A8[]; /* the page scroll's distance */
extern short D_801162AC[]; /* the place in a name */
extern unsigned char *D_801162B0[]; /* the place in the string */
extern unsigned char D_801162B4[][256]; /* the text */
extern unsigned char D_801163B4[][4]; /* the variables' banks */
extern unsigned short D_801163B8[][4]; /* the variables' addresses */
extern short D_801163C0[]; /* the next variable */
extern short D_801163C4[]; /* the place in the spelt-out variable, -1 none */
extern unsigned char D_801163C8[][8]; /* a variable spelt out */
extern short D_801163D0[]; /* the wait's frames */
extern int D_801163D4; /* getting on: 1 asked, 2 next frame */
extern int D_801163D8; /* frames to wait */
extern int D_801163DC; /* frames the button (0x40) has been held */
extern unsigned char D_801163E0[8];
extern unsigned char *D_801163E8;
extern int D_801163EC; /* model 5 holds its height when got on */
extern SPRT_8 D_801163F0[2][6]; /* their markers, by buffer */
extern DR_MODE D_801164B0[2];
extern DR_MODE D_801164C8[2];
extern DR_MODE D_801164E0[2];
extern int D_801164F8; /* the map shown: 0 small, 1 large, 2 none */
extern int D_801164FC;
extern int D_80116500; /* its scale: 8 small, 24 large */
extern int D_80116508; /* the focus's height */
extern int D_8011650C; /* ticks this frame */
extern int D_80116510;
extern unsigned char D_8013A800; /* the container's section 0: its model count */
extern Figure *D_8013A804; /* and its first header */
extern unsigned int D_8014A608; /* the leader's file at 0x8014A600: section 1's offset from byte 4 */
extern Figure *D_8014A610; /* section 0: the model */
static const char D_800A09AC[13];
static const char D_800A09BC[10];

void world_error(int code);
void world_flip_frame(void);
int world_frame_index(void);
char *world_alloc_packets(int n);
void world_read_file(unsigned int lba, unsigned int size, void *dest, int lzs);
void world_clear_unread_flag(void);
void world_load_container(short container);
void world_init_packets(void);
void world_begin_frame(void);
void world_end_frame(short n);
void world_set_shake(int on);
unsigned int *world_sky_ot(void);
int world_ground_allowed(int ground, unsigned char model);
int world_find_ground(WorldMesh *mesh, SVECTOR *pos, GroundCache *cache, short *height, WorldTriangle **tri_out, short *type_out, unsigned char model);
unsigned int world_get_view(void);
int world_get_yaw(void);
void world_set_yaw_target(int yaw);
void world_set_yaw(int yaw);
void world_set_camera_control(int mode);
int world_get_camera_control(void);
int world_get_roll(void);
void world_set_roll(int v);
int world_get_map(void);
void world_camera(int yaw);
void world_mesh_matrix(SVECTOR *corner);
void world_camera_matrix(void);
int world_get_pitch(void);
void world_set_view(unsigned int view);
void world_set_controls(int on, int kind);
int world_controls_on(void);
void world_controls(void);
void world_set_facing(short a);
int world_no_hold(void);
void world_apply_zoom(void);
int world_get_curve(void);
short world_ease_camera(void);
void world_set_zoom_dir(int v);
int world_get_zoom_dir(void);
void world_place_model(Figure *p, SVECTOR *ang, MATRIX *m, int leader);
void world_reload_portraits(void);
void world_wait_gpu(void);
void world_state_step(void);
void world_ease_tilt_offset(void);
void world_leave_up(void);
void world_leave_down(void);
void world_enter_field_now(int a);
void world_enter_field(int a);
void world_start_battle(int n);
void world_soft_reset(void);
int world_get_view_setting(void);
void world_set_view_setting(int v);
void *world_message_entry(short n);
void world_init_blink(void);
void world_set_blink(int mode);
void world_draw_blink(void);
void world_set_turn_step(int v);
void world_set_tilt_step(int v);
void world_set_distance_step(int v);
void world_step_camera_targets(void);
void world_set_distance_target(int v);
void world_set_tilt_target(int v);
void world_set_chocobo_kind(int v);
int world_chocobo_kind(void);
void world_nothing(void);
int world_main(int *exit, int *field, void *a2, void *images);
void world_reset_block_slots(void);
short world_block_at(short x, short z);
void world_want_blocks(VECTOR *pos);
WorldBlock *world_request_slot(WorldBlock *n);
WorldBlock *world_take_slot(void);
void world_start_request(WorldBlock *n, WorldBlock *prev);
void world_read_nearest(short x, short z);
void world_read_block(WorldBlock *n);
void world_poll_read(void);
void world_read_done(void);
short world_count_reading(void);
void world_init_mesh_jobs(void);
WorldBlock *world_find_slot(short block);
int world_is_reading(short block);
void world_queue_mesh(WorldMesh *m);
void world_queue_block_meshes(WorldBlock *s);
void world_lzs_decode(int *src, unsigned char *dst);
void world_unpack_mesh(WorldMesh *m, WorldBlock *s);
void world_unpack_meshes(void);
int world_age_meshes(void);
void world_init_meshes(void);
int world_mesh_offset(WorldMesh *m, short x, short z, short *dx, short *dz);
void world_want_meshes(VECTOR *focus, short yaw);
WorldMesh *world_alloc_mesh(void);
void world_mesh_of(VECTOR *pos, SVECTOR *local, short *mx, short *mz);
void world_wrap(VECTOR *pos);
void world_move_focus(VECTOR *target, int ease);
void world_get_focus(VECTOR *v);
void world_focus_local(SVECTOR *local);
void world_place_mesh(void *arg);
WorldProbe *world_probe_mesh(WorldMesh *m, WorldProbe (*rows)[5], int x, int z);
void world_place_probes(WorldProbe *row, SVECTOR *v, SVECTOR *angle, int d);
void world_draw_terrain(VECTOR *cam, VECTOR *before, VECTOR *after, short yaw);
int world_get_wide_probes(void);
void world_set_wide_probes(int v);
void world_terrain_nothing(void);
void world_init_terrain(void);
void world_stop_streaming(void);
void world_cancel_read(void);
void world_streaming_on(void);
int world_streaming(void);
void world_terrain_frame(int yaw, int draw);
void world_want_ground_event(void);
int world_ground_probed(void);
int world_mesh_unpacked(short x, short z);
void world_load_blocks_now(void);
unsigned char *world_free_slots_from(short n);
void world_on_lost_ground(int n);
void world_set_map_stage(int stage);
void world_ground_normal(VECTOR *sum);
void world_init_entities(WorldPlace *places);
WorldEntity *world_new_entity(void);
void world_reset_entity_modes(void);
void world_clear_entity(WorldEntity *e);
void world_free_entity(WorldEntity *e);
void world_unlink_entity(WorldEntity *e);
void world_link_entity(WorldEntity *e);
int world_any_wm3_model(void);
void world_board(void);
void world_player_get_off(void);
void world_current_get_off(void);
int world_current_has_rider(void);
void world_free_player(void);
void world_free_current(void);
void world_free_player_rider(void);
void world_free_current_rider(void);
void world_forget_mesh_grounds(short id, short fn);
void world_select_player(void);
void world_set_player(void);
void *world_player_grounds(void);
int world_current_model(void);
int world_player_model(void);
WorldEntity *world_current();
int world_player_model_in(int mask);
int world_current_model_in(int mask);
int world_bit(int bits, unsigned char n);
int world_player_on_chocobo(void);
int world_entity_on_chocobo(void);
int world_model_is_chocobo(unsigned char model);
void world_entity_set_model(int model);
void world_entity_set_dir(short dir);
void world_player_set_dir(int dir);
void world_entity_aim(short dir);
void world_entity_face(short dir);
void world_turn_toward(WorldEntity *e, short dir);
void world_entity_turn_toward(short dir);
void world_player_turn_toward(short dir);
void world_entity_ease_turn(short add);
int world_entity_facing(void);
int world_player_facing(void);
void world_entity_add_y(int dy);
int world_entity_moved(void);
int world_player_moved(void);
void world_player_set_hold(int on);
int world_player_held(void);
int world_player_ground_height(void);
int world_select_entity(int model);
void world_select_player_link(void);
int world_entity_other_active(void);
void world_player_set_model(int model);
void world_player_set_ground_type(int type);
int world_player_ground_type(void);
int world_player_region(void);
int world_player_on_chocobo_tracks(void);
int world_player_ground_event(void);
int world_model_sink(short ground, unsigned char model);
void world_entity_place(WorldEntity *e, VECTOR *pos);
void world_place_entity(VECTOR *pos);
void world_place_player(VECTOR *pos);
void world_warp_player(VECTOR *pos);
void world_move_player(VECTOR *pos);
void world_player_set_y(int y);
void world_player_set_y_kept(int y);
void world_player_set_unk4E(int n);
void world_entity_get_pos(VECTOR *out);
void world_player_get_pos(VECTOR *out);
void world_entity_get_prev(VECTOR *out);
void world_player_get_prev(VECTOR *out);
void world_entity_undo_move(void);
void world_player_undo_move(void);
void world_player_clear_loaded(void);
void world_entity_set_anim(int n);
int world_entity_blocks(WorldEntity *a, WorldEntity *b);
WorldEntity *world_entity_find_block();
WorldEntity *world_entity_collide(void);
WorldEntity *world_entity_link(void);
void world_player_set_loaded(void);
void world_mesh_ground_entities(WorldMesh *mesh);
void world_entity_move(int dx, int dz);
void world_set_held_pose(int a, int b, int c);
int world_curve_drop(int x, int z);
int world_gait_step(unsigned char *p);
void world_entity_pose(WorldEntity *e);
void world_get_tilt(SVECTOR *v);
void world_entity_shadow(WorldEntity *e);
void world_entity_end_frame(WorldEntity *e);
void world_entities_end_frame(void);
void world_entities_pose(void);
void world_script_init(WorldScriptKey *table);
void world_script_start(int key, int prio);
void world_player_set_no_scripts(int off);
void world_script_call_self(int fn);
void world_script_call(int model, int fn);
void world_script_system(int n);
void world_script_mesh(int a, int b);
int world_script_pop(void);
void world_script_assign(int value);
void world_script_operator(unsigned short op);
void world_script_push(unsigned short op);
int world_script_flow(unsigned short op);
int world_script_command(unsigned short op);
void world_script_run(WorldEntity *e);
void world_scripts_run(void);
void world_block_script_step(void);
int world_scripts_busy(void);
void world_place_save(WorldEntity *e);
void world_places_save(void);
void world_place_restore(WorldEntity *e);
void world_pad_edges(unsigned int now, unsigned int old);
void world_set_restore_pos(VECTOR *q);
void world_levels_clear(void);
int world_level_enter(short n);
void world_level_leave(short n);
void world_random_refill(void);
void world_random_seed(int seed);
int world_random_byte(void);
int world_distance(VECTOR *a, VECTOR *b);
void world_turn_y(SVECTOR *v, short angle);
short world_atan2(int x, int z);
short world_angle_to(VECTOR *a, VECTOR *b);
void world_sky_init(void);
POLY_G4 *world_sky_gradient(void);
DR_MODE *world_sky_mode(void);
int world_horizon_row(void);
void world_sky_place(short yaw);
void world_clouds_init(void);
void world_clouds_draw(short yaw);
void world_set_sun(int on);
void world_zones_clear(void);
void world_lights_reset(void);
void world_point_select(unsigned int zone, int on);
void world_point_block(unsigned int bx, unsigned int bz);
void world_point_pos(int x, int z);
void world_point_rgb1(int r, int g, int b);
void world_point_outer(int n);
void world_point_inner(int n);
void world_point_rgb2(int r, int g, int b);
void world_point_rgb3(int r, int g, int b);
void world_zones_apply(VECTOR *pos);
int world_point_distance(VECTOR *p);
short world_point_angle(VECTOR *p);
void world_layers_init(void);
void world_layers_update(void);
void world_fade_in(int speed, int mode);
void world_fade_out(int speed, int mode);
void world_layer_show(int i);
void world_layer_hide(int i);
void world_layer_flash(int i);
int world_fade_idle(void);
void world_palette_read(void);
void world_palette_step(int n);
void world_creature_init(void);
void world_creature_place(void);
void world_creature_start(void);
int world_creature_near(void);
int world_creature_side(void);
void world_creature_step(void);
void world_creature_draw(void);
void world_creature_ground(WorldMesh *m);
void world_creature_update(void);
void world_path_clear(void);
void world_path_mesh_reset(WorldMesh *m);
int world_path_cross(unsigned char a, unsigned char b);
int world_path_choose(unsigned char a, unsigned char b, unsigned char c);
void world_path_step(void);
void world_path_enter_mesh(WorldMesh *mesh);
void world_path_start(WorldMesh *mesh, WorldTriangle *tri);
void world_path_update(void);
int world_path_pick_edge(WorldPathStep *s);
void world_path_step_pos(WorldPathStep *s, VECTOR *out);
void world_walk_start(int mode);
void world_walk_end(int kind);
void world_walk_update(void);
void world_path_frame(void);
void world_walk_set_mode(int v);
int world_path_result(void);
int world_walk_busy(void);
void world_path_request(void);
void world_visitor_init(int v);
int world_visitor_update(int run, int show);
int world_visitor_next(void);
void world_spots_load(unsigned int v);
int world_spots_save(void);
WorldSpot *world_spot_at(short mx, short mz);
void world_spot_sway(short mx, short mz);
void world_spot_push(int *x, int *z);
void world_spots_update(void);
void world_fx_init(void);
void world_fx_start(short dir, short yaw, short type, unsigned char fall);
void world_fx_quad(POLY_FT4 *p, FxKind *k, SVECTOR *pos, short flat);
void world_fx_draw(void);
void world_fx_update(void);
void world_fx_entity(WorldEntity *ent, int moving);
void world_fx_player_puff(void);
void world_fx_at_entity(WorldEntity *ent, int type);
void world_fx_emitter_set(int i, int model, int type, int period);
void world_fx_emitter_stop(int i);
void world_fx_frame(void);
void world_shadow_init(POLY_FT4 *p, RECT *r);
void world_project_shadow(short hw, short hd, short y, short dir, POLY_FT4 *p, short dy);
void world_draw_shadow(WorldEntity *e);
void world_figure_parts_on(Figure *m);
void world_draw_entity_model(Figure *m, WorldEntity *e, int anim, int frame, SVECTOR *a);
void world_tint_model(short id, short tint);
void world_load_songs(unsigned int *file);
void world_set_music_on(int on);
void world_play_song(int song);
void world_replay_song(void);
int world_song(void);
void world_play_sound(int id);
void world_stop_sounds(void);
void world_music_volume(int volume);
void world_sound_cmd_bd(int a, int b);
void world_loop_effect(int id);
void world_models_init(void);
void world_light_model(Figure *m);
void world_read_leader(int id);
void world_leader_read_done(void);
void world_leader_read_callback(void);
void world_setup_container_models(void);
void world_read_party_models(void);
void world_party_models_read_done(void);
void world_party_models_read_callback(void);
void world_free_party_models(void);
void world_models_step(void);
Figure *world_find_model(int id);
void world_set_container(short container);
void world_cancel_model_read(void);
void world_set_container_flag(int v);
int world_container_flag(void);
int world_texture_set(void);
int world_progress_1000s(void);
int world_saved_view(void);
void world_restore(int *exit, int *field, int restart);
void world_save(void);
void world_exit(int *exit, int *field, int *battle);
void world_restore_vehicle(void);
void world_set_field_entry(int exit);
void world_exit_battle(int battle);
void world_start_countdown(int seconds);
void world_stop_countdown(void);
void world_exit_reset(void);
int world_exit_kind(void);
int world_exit_key(void);
void world_sync_party(unsigned char *old, unsigned char *party, int notify);
int world_leader_model(void);
void world_update_party(void);
void world_set_place_name(short id);
void world_set_chocobo_rating(int v);
int world_chocobo_rating(void);
int world_battle_mode_bit3(void);
int world_encounter_rate(void);
int world_special_chance(void);
int world_specials_halved(void);
int world_chocobo_lure(void);
int world_yuffie_on(void);
int world_back_attacks_on(void);
int world_party_two_plus(void);
int world_side_attacks_on(void);
void world_reset_danger(void);
void world_encounter_delay_long(void);
void world_encounter_delay_short(void);
void world_set_encounters(int on);
int world_pick_battle(void);
void world_random_battle(void);
void world_messages_init(WorldMessages *messages);
void world_show_message(int str);
void world_show_question(int str, int first, int last);
int world_window_busy(void);
int world_close_window(void);
void world_windows_step(void);
short world_answer(void);
void world_set_window(short *rect);
void world_window0_set_x19(short x19, short flags);
void world_trace_value(const char *name, int value, int kind);
void world_debug_message(const char *text);
void world_dialogue_init(void);
void world_window_reset(short w);
int world_window_close(short w);
void world_window_set_x19(short w, unsigned char x19, short flags);
void world_windows_clear(void);
void world_window_size(short w, short x, short y, short width, short height);
void world_window_move(short w, int dx, int dy);
void world_window_set_height(short w, short h);
int world_message(int w, int str);
int world_ask(int w, int str, int first, int last, short *choice);
void world_play_cursor_sound(void);
int world_message_open(short w, short str);
void world_win_open_step(short win);
void world_win_text_step(short win);
void world_win_scroll_step(short win);
void world_win_page_scroll_step(short win);
void world_win_text_clear(short win);
int world_win_close_step(short win);
int world_win_text_var(short win);
void world_text_decimal(unsigned short v, unsigned char *out);
void world_text_decimal_padded(unsigned short v, unsigned char *out);
void world_text_hex(unsigned short v, unsigned char *out);
int world_dialogue_to_string(short idx);
void world_set_char_name(short id, short idx);
void world_reset_riding(void);
void world_set_camera_offset(int distance);
void world_push_ridden(unsigned char v);
int world_pop_ridden(void);
int world_peek_ridden(void);
void world_set_ridden_base(int v);
int world_ridden_any(void);
void world_get_on(void);
int world_can_get_off(void);
void world_get_off(void);
void world_set_boarding(void);
void world_vehicle_button(int ask);
int world_boarding(void);
void world_set_model5_holds(int v);
void world_minimap_init(void);
void world_draw_minimap(short yaw);
void world_set_map_mode(short v);
short world_map_mode(void);
void world_restore_map_mode(void);
void world_curve(unsigned int *v, int curve);
void world_project(void);
void world_build_triangles(WorldTriangle *tri, WorldTriangle *end, unsigned char *normals, POLY_GT3 *p);
int world_triangle_height(unsigned int *tri, short *p, int *y);

/* end of declarations */

/* The error stop: does nothing in this build (the code is ignored). */
void world_error(int code)
{
}

void world_flip_frame(void)
{
    D_800D05E8 = D_800D05E8 == 0;
    D_800BD130 = D_800C84F4[D_800D05E8].ot;
    D_800D05E4 = &D_800C84F4[D_800D05E8];
    D_800D05E0 = D_800D05DC = D_800C84F4[D_800D05E8].packets;
    D_800C752C[0] = D_800D05E8;
}

int world_frame_index(void)
{
    return D_800D05E8;
}

/* Takes n 40-byte packets from the frame's buffer (0x20800 bytes). Out of room it stops on the error, which does
 * nothing here, and returns whatever was in s0, as the game does. */
char *world_alloc_packets(int n)
{
    char *p;
    char *end = D_800D05E0 + n * 40;

#ifdef NATIVE
    p = 0; /* a full buffer leaves p unset in the game (the error stop is empty); the PC returns 0 */
#endif

    if (end < D_800D05DC + 0x20800) {
        p = D_800D05E0;
        D_800D05E0 = end;
    } else {
        world_error(1);
    }
    return p;
}

/* Reads a file (unpacking it when lzs is set) and waits; after 10000 frames, or a refused start, the CD starts over. */
void world_read_file(unsigned int lba, unsigned int size, void *dest, int lzs)
{
    int (*read)(unsigned int, unsigned int, void *, void (*)(void));
    int i;

    for (;;) {
        read = cd_read;
        if (lzs) {
            read = cd_read_lzs;
        }
        if (read(lba, size, dest, 0)) {
            i = 10000;
        } else {
            for (i = 0; i < 10000; i++) {
                if (!cd_step()) {
                    break;
                }
                VSync(0);
            }
        }
        if (i < 10000) {
            break;
        }
        cd_init();
    }
}

void world_clear_unread_flag(void)
{
    D_800E55EC = 0;
}

/* Loads the world map's container WMn.TXZ (with preloaded images, those and the WMnS.TXZ copy, its models' section
 * moved to 0x8013A800 where the other is read): the screen, the texture words and images, the animated textures,
 * the scripts; then the models, and the camera and the rest of the state to their starts. */
void world_load_container(short container)
{
    unsigned int *base;
    unsigned int *src;
    unsigned int *end;
    unsigned int *dst;
    RECT r;
    int i;

    D_800C84F4[0].packets = (char *)0x801BD800;
    D_800C84F4[1].packets = (char *)0x801DE000;
    func_80043814(&D_800C84F4[0].draw, 0, 8, 320, 224);
    func_80043814(&D_800C84F4[1].draw, 0, 240, 320, 224);
    D_800C84F4[1].draw.isbg = 1;
    D_800C84F4[0].draw.isbg = 1;
    D_800C84F4[0].draw.r0 = 0;
    D_800C84F4[0].draw.g0 = 0;
    D_800C84F4[0].draw.b0 = 0;
    D_800C84F4[1].draw.r0 = 0;
    D_800C84F4[1].draw.g0 = 0;
    D_800C84F4[1].draw.b0 = 0;
    SetDefDispEnv(&D_800C84F4[0].disp, 0, 240, 320, 224);
    SetDefDispEnv(&D_800C84F4[1].disp, 0, 8, 320, 224);
    D_800C84F4[1].disp.screen.y = 8;
    D_800C84F4[0].disp.screen.y = 8;
    D_800C84F4[1].disp.screen.h = 224;
    D_800C84F4[0].disp.screen.h = 224;
    if (container >= 11) {
        D_800E567C = 0;
    }
    if (D_800E567C) {
        world_lzs_decode(D_800E567C, (void *)0x80117000);
        world_read_file(DISC_FILE(D_800C744C[container]), (void *)0x80190000, 1);
        while (D_80095DD4)
            ;
        for (src = (unsigned int *)0x80117000; *src; src += *src / 4) {
            func_80044000((RECT *)(src + 1), src + 3);
        }
        base = (unsigned int *)0x80190004;
        D_800E567C = 0;
        DrawSync(0);
        src = base + base[0] / 4;
        end = src + base[1] / 4;
        for (dst = (unsigned int *)0x8013A800; src < end;) {
            *dst++ = *src++;
        }
    } else {
        world_read_file(DISC_FILE(D_800C73E4[container]), (void *)0x8013A7CC, 1);
        while (D_80095DD4)
            ;
        base = (unsigned int *)0x8013A7D0;
    }
    for (i = 0, src = base + base[2] / 4; src < base + base[2] / 4 + 512; i++) {
        D_800BD148[i] = *src++;
    }
    for (src = base + (base[2] / 4 + 512); *src; src += *src / 4) {
        func_80044000((RECT *)(src + 1), src + 3);
    }
    src = base + base[3] / 4;
    for (i = 0; i < 0x3800; i++) {
        ((unsigned int *)&D_800D75EC)[i] = *src++;
    }
    if (D_800E5634 >= 2) {
        ((unsigned int *)&D_800D75EC)[0] = 0;
    }
    src = base + base[4] / 4;
    for (i = 0; i < 0x1C00; i++) {
        D_800D05EC[i] = *src++;
    }
    world_load_songs(base);
    world_models_init();
    world_set_container(container);
    world_load_tex_images((char *)(base + base[1] / 4));
    r.w = 320;
    r.x = 0;
    r.y = 0;
    r.h = 480;
    ClearImage(&r, 0, 0, 0);
    if (D_800E5634 == 2) {
        world_palette_read();
        for (i = 1; i < 16; i++) {
            world_palette_step(i);
            DrawSync(0);
        }
    }
    D_8011650C = 2;
    D_800E55FC = 1;
    D_800E55F0 = D_800E564C = 160;
    D_800E5610 = 1500;
    D_800E5614 = 10000;
    D_800E5600 = 0;
    D_800E55F4 = 0;
    D_800E55F8 = 0;
    D_800E5628 = 0;
    D_800E563C = 0;
    D_800E5658 = 0;
    D_800E565C = 0;
    D_800E5660 = 0;
    D_800E5654 = 0;
    D_800E5604 = 0;
    D_800E560C = 0;
    D_800E5608 = 0;
    D_80116508 = 0;
    D_800E5664 = 0;
    D_800BD144 = 0;
    D_800E5624 = 0;
    D_800E5620 = 0;
    D_800E561C = 0;
    D_800E5668 = 0;
    D_800E5670 = 0;
    D_800E5674 = 0;
    D_800E5678 = 5000;
    D_800E5630 = 0;
    D_800D05E8 = 0;
    D_800E5618 = 0;
}

/* Readies both frames' packet buffers as 0xD00 POLY_GT3s for the terrain, and their draw modes (dither on). */
void world_init_packets(void)
{
    POLY_GT3 *p;
    int i, j;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 0xD00; j++) {
            p = (POLY_GT3 *)D_800C84F4[i].packets + j;
            setlen(p, 9);
            setcode(p, 0x34);
        }
        func_80044A68(&D_800E5680[i], 0, 1, 0, 0);
    }
    world_sky_init();
}

/* Starts a frame: flips the buffers, sets the projection (shaken by a random few pixels when on) and clears the
 * ordering table. */
void world_begin_frame(void)
{
    world_flip_frame();
    SetGeomScreen(D_800C65EC);
    if (D_800E5630) {
        int x = (world_random_byte() >> 6) + 158;
        SetGeomOffset(x, (world_random_byte() >> 6) + (D_800E55F0 - 2));
    } else {
        SetGeomOffset(160, D_800E55F0);
    }
    D_800C752C[1] = 12;
    D_800C7530 = D_800BD130;
    func_80044244(D_800BD130, 0x1000);
}

/* Ends a frame: links the draw mode and the sky at entry 2500, steps the animated textures, waits for vsync n (0 for
 * 1) and draws from entry 2500 down. */
void world_end_frame(short n)
{
    WorldTexAnimEntry *e;
    unsigned int *img;
    unsigned int i;
    int top;

    addPrim(D_800BD130 + 2500, &D_800E5680[world_frame_index()]);
    top = 2500;
    if (D_800E55F4) {
        addPrim(D_800BD130 + 2500, world_sky_gradient());
        addPrim(D_800BD130 + 2500, world_sky_mode());
    }
    VSync(1);
    for (i = 0, e = D_800D75EC.anims; i < D_800D75EC.count; e++, i++) {
        img = (unsigned int *)&D_800D75EC + e->offset / 4 + e->size / 4 * (VSync(-1) / e->ticks % e->frames);
        func_80044000((RECT *)(img + 1), img + 3);
    }
    DrawSync(0);
    VSync(n - (n == 1));
    func_80043938(1);
    PutDrawEnv(&D_800D05E4->draw);
    func_800444AC(&D_800D05E4->disp);
    func_8004433C(D_800BD130 + top);
}

void world_set_shake(int on)
{
    D_800E5630 = on;
}

/* The ordering table's entry the sky links at (2500), or none on map 2. */
unsigned int *world_sky_ot(void)
{
    return D_800E55F4 ? D_800BD130 + 2500 : 0;
}

/* Whether model `model` may stand on ground of type `ground` (the triangle's type byte: low 5 bits the kind, a mask
 * bit each; 0xE0 in the top bits closes it to some). The leader and the vehicles each have their masks, other ones
 * on map 2 (world_boarding 2); the model driven while world_player_ground_type is 13 or 14 takes the leader's on foot. */
int world_ground_allowed(int ground, unsigned char model)
{
    int open = (ground & 0xE0) != 0xE0;
    int driven = 0;

    if (world_player_ground_type() == 13 || world_player_ground_type() == 14) {
        if (world_player_model() == model) {
            driven = 1;
        }
    }
    switch (model) {
    case 0:
    case 1:
    case 2:
        return (driven ? 0x20006000 : 0x721B6F83) >> (ground & 0x1F) & 1;
    case 4:
        if (world_boarding() == 2) {
            return ((driven ? 0x20006000 : 0x321B6F83) >> (ground & 0x1F) & 1) && open;
        }
        return (driven ? 0x20006000 : 0x321B6F83) >> (ground & 0x1F) & 1;
    case 19:
        if (world_boarding() == 2) {
            return ((driven ? 0x20006000 : 0x321B6F83) >> (ground & 0x1F) & 1) && open;
        }
        return (driven ? 0x20006000 : D_800C6614[world_chocobo_kind()]) >> (ground & 0x1F) & 1;
    case 3:
        if (world_boarding() == 2) {
            return (0x21B6F83 >> (ground & 0x1F) & 1) && open;
        }
        if (D_800E5658 < 0) {
            return (ground & 0x1F) == 0;
        }
        break;
    case 5:
        if (world_player_held()) {
            if (world_boarding() == 2) {
                return 0x70 >> (ground & 0x1F) & 1;
            }
            if (D_800E5658 >= 0) {
                break;
            }
            return 0x70 >> (ground & 0x1F) & 1;
        }
        if (world_boarding() == 2) {
            return 0x20800 >> (ground & 0x1F) & 1;
        }
        return 0x70 >> (ground & 0x1F) & 1;
    case 6:
        if (world_boarding() == 2) {
            return (0x21B6F83 >> (ground & 0x1F) & 1) && open;
        }
        return 0x331B6F13 >> (ground & 0x1F) & 1;
    case 13:
        if (world_boarding() == 2) {
            return (0x21B6F83 >> (ground & 0x1F) & 1) && open;
        }
        return 0x4048008 >> (ground & 0x1F) & 1;
    case 8:
        return 0x4040008 >> (ground & 0x1F) & 1;
    case 100:
        return (ground & 0x1F) == 7;
    }
    return 1;
}

/* Finds the ground under pos for model: the cached triangles first, else the mesh's whose height is nearest *height
 * (the lowest for models 3 and 5 and on map 2), cached as the newest. Gives its height, type and triangle; returns
 * whether the model may stand there. */
int world_find_ground(WorldMesh *mesh, SVECTOR *pos, GroundCache *cache, short *height, WorldTriangle **tri_out,
                 short *type_out, unsigned char model)
{
    SVECTOR *p = (SVECTOR *)0x1F8003F8;
    int h;
    int best;
    int found = 0;
    WorldTriangle *tri;
    int type;
    int best_h;
    int y;
    int ty;
    int d;
    GroundCache *c;
    WorldTriangle *t;

#ifdef NATIVE
    type = best_h = 0; /* when no triangle is found the game stores whatever its registers hold */
#endif
    *p = *pos;
    best = 0x7FFFFFFF;
    y = *height;
    tri = 0;
    if (cache) {
        for (c = cache; c < cache + 6; c++) {
            if (found > 0) {
                break;
            }
            /* the mesh's x and z compared as one word */
            if (c->tri && *(int *)&c->x == *(int *)&mesh->x && world_triangle_height((unsigned int *)c->tri, (short *)p, &h)) {
                found = -1;
                best_h = h;
                type = c->tri->type | c->tri->flags << 8;
                if (world_ground_allowed(type, model)) {
                    tri = c->tri;
                    found = 1;
                }
            }
        }
    }
    if (!found) {
        for (t = mesh->triangles; t < mesh->triangles + mesh->triangle_count; t++) {
            if (world_triangle_height((unsigned int *)t, (short *)p, &h)) {
                ty = t->type | t->flags << 8;
                if (model != 3 && model != 5 && D_800E5634 != 2) {
                    d = h - y;
                    if (d <= 0) {
                        d = y - h;
                    }
                } else {
                    d = h;
                }
                if (d < best) {
                    found++;
                    tri = t;
                    type = ty;
                    best = d;
                    best_h = h;
                }
            }
        }
        if (found) {
            if (cache && tri) {
                for (c = cache + 4; c >= cache; c--) {
                    c[1] = c[0];
                }
                cache->tri = tri;
                cache->x = mesh->x;
                cache->z = mesh->z;
            }
            if (!world_ground_allowed(type, model)) {
                tri = 0;
                found = 0;
            }
        }
    }
    if (type_out) {
        *type_out = type;
    }
    if (height) {
        *height = best_h;
    }
    if (tri_out) {
        *tri_out = tri;
    }
    return found > 0;
}

unsigned int world_get_view(void)
{
    return D_800E5648;
}

/* the yaw */

int world_get_yaw(void)
{
    return D_800E560C & 0xFFF;
}

/* the yaw turned toward */

void world_set_yaw_target(int yaw)
{
    D_800E5608 = yaw & 0xFFF;
}

void world_set_yaw(int yaw)
{
    D_800E560C = D_800E5608 = yaw & 0xFFF;
}

/* Mode 1 also snaps the view's tilt and distance targets to the view's own. */
void world_set_camera_control(int mode)
{
    D_800E5618 = mode;
    if (mode == 1) {
        D_800E5638 = D_800C6638[D_800E5648];
        D_800E563C = D_800C6628[D_800E5648];
    }
}

int world_get_camera_control(void)
{
    return D_800E5618;
}

int world_get_roll(void)
{
    return D_800E5654;
}

void world_set_roll(int v)
{
    D_800E5654 = v;
}

int world_get_map(void)
{
    return D_800E5634;
}

/* The camera for a yaw: the eye tilted back by the eased tilt at the eased distance, its pitch from the arctangent
 * of its height over the focus against its depth, then the rotation (roll after pitch and yaw) and translation. */
void world_camera(int yaw)
{
    SVECTOR ang;
    VECTOR t;
    VECTOR eye;
    MATRIX m;
    MATRIX roll;
    long v; /* RotTrans's flag, then the table index */

    ang.vx = world_ease_camera();
    ang.vz = 0;
    ang.vy = 0;
    RotMatrix(&ang, &m);
    t.vz = 0;
    t.vy = 0;
    t.vx = 0;
    TransMatrix(&m, &t);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    ang.vy = 0;
    ang.vx = 0;
    ang.vz = D_800E5614;
    RotTrans(&ang, &eye, &v);
    t.vx = 0;
    t.vy = 0;
    v = eye.vy * 16 - D_80116508;
    t.vz = D_800E5614;
    TransMatrix(&D_800E56B8, &t);
    v = (v << 8) / (eye.vz << 4);
    if (v < 0) {
        v = 0;
    } else if (v >= 0x200) {
        v = 0x1FF;
    }
    ang.vx = D_800BE1E8[v] + 0x800;
    ang.vy = yaw;
    ang.vz = 0;
    D_800E56D8 = ang.vx;
    RotMatrix(&ang, &m);
    ang.vy = 0;
    ang.vx = 0;
    ang.vz = D_800E5654;
    RotMatrix(&ang, &roll);
    MulMatrix0(&roll, &m, &D_800E5698);
}

/* Puts the camera's rotation in the GTE and its translation moved by a mesh's corner from the focus (at the focus's
 * height below). */
void world_mesh_matrix(SVECTOR *corner)
{
    MATRIX m;
    SVECTOR v;
    VECTOR t;
    long flag;

    v = *corner;
    v.vy = -D_80116508;
    SetRotMatrix(&D_800E5698);
    SetTransMatrix(&D_800E56B8);
    RotTrans(&v, &t, &flag);
    TransMatrix(&m, &t);
    SetTransMatrix(&m);
}

void world_camera_matrix(void)
{
    SetRotMatrix(&D_800E5698);
    SetTransMatrix(&D_800E56B8);
}

/* the pitch */

int world_get_pitch(void)
{
    return D_800E56D8;
}

/* Sets the view mode: the centre row 120 in view 0, else 160. */
void world_set_view(unsigned int view)
{
    D_800E5650 = D_800E5648;
    D_800E5648 = view;
    if (view < 2 && D_800E5634 != 3) {
        D_800E5608 = 0;
    }
    D_800E564C = D_800E5648 == 0 ? 120 : 160;
    D_800E5604 = D_800E5648 != 3 ? 120 : 0;
}

void world_set_controls(int on, int kind)
{
    VECTOR v;

    if (on) {
        if (kind == D_800E5600 || D_800E5600 == 6) {
            D_800E55FC = 1;
            world_player_get_pos(&v);
            world_move_focus(&v, kind != 3 || D_800E5600 == 6);
        }
    } else {
        D_800E55FC = 0;
        D_800E5600 = kind;
    }
}

int world_controls_on(void)
{
    return D_800E55FC;
}

#ifdef NON_MATCHING
/* NON_MATCHING: register allocation in the turn and view-test code (view kept in a0, not a1), the speed
 * select if-converted where the game branches, D_800E5654 not reloaded before world_set_held_pose, the
 * bank exponent's two adds merged. */
/* The controls each frame: the views (L2/R2, L1/R1 to view 2), turning (L1/R1, and the d-pad in some views), the
 * move from the d-pad turned by the yaw (flying in view 3: square to fly, up and down to climb, banking into turns),
 * the minimap (START, SELECT), triangle for the menu, X to get off; then the camera's centre row and yaw eased. */
void world_controls(void)
{
    MATRIX m;
    SVECTOR v;
    SVECTOR ang;
    VECTOR out;
    VECTOR t;
    long flag;
    int dx;
    int dz;
    int vehicle;
    unsigned int pad;
    int speed;
    int flying;
    int roll;
    int climb;
    int sh;
    int a;

    dz = 0;
    dx = 0;
    world_select_player();
    vehicle = world_player_model();
    if (D_800E55FC) {
        if (D_800E5628 <= 0 && world_ground_probed()) {
            pad = func_8001C8D4();
            if (!(D_800E5648 == 2 || D_800E5648 == 3) && D_800E5634 != 3 && (pad & 0xC)) {
                world_set_view(2);
            }
            if (vehicle == 5 && (pad & 0x40)) {
                pad &= ~0xF000;
            }
            if (world_player_model_in(0x2000) && D_800E5648 == 2 && D_800E5634 != 2 && (pad & 0x20)) {
                pad &= ~0x4000;
            }
            if (world_player_on_chocobo()) {
                speed = D_8011650C * 60;
            } else {
                switch (vehicle) {
                case 3:
                    speed = D_8011650C * 120;
                    break;
                case 5:
                    speed = D_8011650C * 60;
                    break;
                case 6:
                    speed = D_8011650C * 45;
                    break;
                default:
                    speed = D_8011650C * 30;
                    break;
                }
            }
            if (((pad & 1) && !(D_800C84C8 & 1)) || ((pad & 2) && !(D_800C84C8 & 2))) {
                if (D_800E5648 != 3 && !D_800E563C && !(D_800E5634 == 2 || D_800E5634 == 3)) {
                    world_set_view(D_800E5648 == 0 ? 2 : 0);
                    D_800E564C = D_800E5648 == 0 ? 120 : 160;
                }
            }
            if (world_player_model_in(0x2000) && D_800E5648 == 2 && D_800E5634 != 2 && (pad & 0x20)) {
                pad |= 0x1000;
            }
            D_800C84CC = -1;
            if (pad & 0x8000) {
                dx = -speed;
                D_800C84CC = -0x400;
            }
            if (pad & 0x2000) {
                dx = speed;
                D_800C84CC = 0x400;
            }
            if (pad & 0x1000) {
                if (D_800C84CC == -1) {
                    dz = -speed;
                    D_800C84CC = 0x800;
                } else {
                    dz = -(speed * 3) >> 2;
                    D_800C84CC += D_800C84CC >> 1;
                    dx = dx * 3 >> 2;
                }
            }
            if (pad & 0x4000) {
                if (D_800C84CC == -1) {
                    dz = speed;
                    D_800C84CC = 0;
                } else {
                    dz = speed * 3 >> 2;
                    D_800C84CC -= D_800C84CC >> 1;
                    dx = dx * 3 >> 2;
                }
            }
            if (D_800E5648 == 2 || D_800E5648 == 3 || D_800E5634 == 3) {
                flying = 0;
                if (D_800E5648 == 3 && (pad & 0x80)) {
                    flying = 1;
                }
                if (D_800E5634 == 3) {
                    D_800E5608 += world_visitor_update(pad & 0xF000, (pad & 0x20) && !(D_800C84C8 & 0x20));
                } else if (!flying) {
                    int turn, amt, sh;

                    /* L1 or left turn left (down and right in view 2, where down and left go to the side) */
                    turn = ((D_800E5648 == 2 && D_800E5634 != 2 && (pad & 0x4000) ? pad >> 13 : pad >> 15) & 1) + (pad >> 2 & 1);
                    if (turn) {
                        amt = D_8011650C * 8 * turn;
                        sh = 0;
                        if (D_800E5634 == 2 && !(pad & 4)) {
                            sh = 1;
                        }
                        if (pad & 0x5000) {
                            D_800E5608 -= amt >> sh;
                        } else {
                            D_800E5608 -= (amt * 2) >> sh;
                        }
                    }
                    turn = ((D_800E5648 == 2 && D_800E5634 != 2 && (pad & 0x4000) ? pad >> 15 : pad >> 13) & 1) + (pad >> 3 & 1);
                    if (turn) {
                        amt = D_8011650C * 8 * turn;
                        sh = 0;
                        if (D_800E5634 == 2 && !(pad & 8)) {
                            sh = 1;
                        }
                        if (pad & 0x5000) {
                            D_800E5608 += amt >> sh;
                        } else {
                            D_800E5608 += (amt * 2) >> sh;
                        }
                    }
                }
                if (D_800E5608 < 0) {
                    D_800E5608 += 0x1000;
                } else if (D_800E5608 >= 0x1000) {
                    D_800E5608 -= 0x1000;
                }
                roll = 0;
                if (pad & 0x8000) {
                    roll = 0x80;
                } else if (pad & 0x2000) {
                    roll = -0x80;
                }
                if (D_800E5648 == 3 || D_800E5634 == 2) {
                    if (flying) {
                        if (pad & 0xF000) {
                            a = speed;
                        } else {
                            a = 0;
                        }
                    } else if (pad & 0x20) {
                        a = speed;
                    } else {
                        a = 0;
                    }
                    D_800C84D0 = D_800E5634 == 2 ? a : (D_800C84D0 * 3 + a) >> 2;
                    if (flying) {
                        if (pad & 0x8000) {
                            dx = -D_800C84D0;
                        } else if (pad & 0x2000) {
                            dx = D_800C84D0;
                        } else {
                            dx = 0;
                        }
                        if (pad & 0x1000) {
                            dz = -D_800C84D0;
                        } else if (pad & 0x4000) {
                            dz = D_800C84D0;
                        } else {
                            dz = 0;
                        }
                    } else {
                        dx = 0;
                        dz = -D_800C84D0;
                    }
                    if (!(pad & 0x20)) {
                        roll = 0;
                    }
                } else if (D_800C84CC != -1) {
                    world_entity_aim(D_800C84CC - D_800E5608);
                }
                v.vx = dx;
                v.vy = 0;
                v.vz = dz;
                ang.vz = 0;
                ang.vx = 0;
                ang.vy = -D_800E5608;
                RotMatrix(&ang, &m);
                t.vz = 0;
                t.vy = 0;
                t.vx = 0;
                TransMatrix(&m, &t);
                SetRotMatrix(&m);
                SetTransMatrix(&m);
                RotTrans(&v, &out, &flag);
                dx = out.vx;
                dz = out.vz;
                climb = 0;
                if (D_800E5648 == 3 && !flying) {
                    world_player_get_pos(&t);
                    if (((pad & 0x1000) && t.vy > 500 && D_800E55F8 && world_player_ground_type() != 27) || D_800E5640 < t.vy) {
                        climb = 10;
                        world_entity_add_y(-(D_8011650C * 50));
                    } else if ((pad & 0x4000) && t.vy < D_800E5640 - D_8011650C * 50) {
                        climb = -10;
                        world_entity_add_y(D_8011650C * 50);
                    }
                }
                if (D_800E5634 == 2) {
                    world_player_get_pos(&t);
                    if ((pad & 0x1000) && t.vy >= -4999 && D_800E55F8) {
                        climb = 10;
                        world_entity_add_y(-(D_8011650C * 30));
                    }
                    if ((pad & 0x4000) && t.vy < -3000) {
                        climb = -10;
                        world_entity_add_y(D_8011650C * 30);
                    }
                }
                if (D_800E5648 == 3) {
                    speed = 0; /* reused: banking */
                    if ((world_entity_moved() && (D_800E5654 < 0 ? -D_800E5654 : D_800E5654) >= 16) || roll) {
                        speed = 1;
                    }
                    if (D_8011650C == 1) {
                        sh = (speed * 2 | 1) + 3;
                    } else {
                        sh = speed * 2 + 3;
                    }
                    D_800C84C4 = (D_800C84C4 * 3 + climb) >> 2;
                    D_800E5654 = (((1 << sh) - 1) * D_800E5654 + roll + (1 << (sh - 1))) >> sh;
                    VIEW(world_set_held_pose, void (*)(short, short, short))(D_800C84C4 + 4, D_800E5654 * 4, -D_800E5654 * 2);
                }
                if (!roll && (D_800E5654 < 0 ? -D_800E5654 : D_800E5654) < 5) {
                    D_800E5654 = 0;
                }
                if (D_800E5634 != 3) {
                    if (D_800C84CC != -1) {
                        D_800C84CC += 0x800;
                        if (D_800C84CC > 0x800) {
                            D_800C84CC -= 0x1000;
                        }
                        if (!(pad & 0x4000)) {
                            D_800C84CC >>= 1;
                        }
                        D_800E5668 = D_800C84CC;
                    } else {
                        D_800C84CC = D_800E5668;
                    }
                    world_entity_aim(0x800 - D_800E5608 + (D_800E5648 == 2 && D_800E5634 != 2 ? D_800C84CC : 0));
                }
            } else {
                D_800E5654 >>= 1;
                if (D_800C84CC != -1) {
                    world_entity_aim(D_800C84CC);
                }
            }
            if (vehicle == 6) {
                if (pad & 0xF000) {
                    if (!(D_800C84C8 & 0xF000)) {
                        world_sound_cmd_bd(8, 32);
                    }
                } else if (D_800C84C8 & 0xF000) {
                    world_sound_cmd_bd(8, 0);
                }
            }
            if (world_player_model_in(0x2000) && (pad & 0x40) && !(D_800C84C8 & 0x40)) {
                if (D_800E5634 == 2 && world_player_ground_type() == 3) {
                    world_leave_up();
                } else if (world_player_ground_type() == 3) {
                    world_leave_down();
                }
            }
            if (((pad & 0x800) && !(D_800C84C8 & 0x800)) || ((pad & 0x100) && !(D_800C84C8 & 0x100))) {
                if (!D_800E5634) {
                    world_set_map_mode((world_map_mode() + 1) % 3);
                } else {
                    world_set_map_mode(world_map_mode() == 0 ? 2 : 0);
                }
            }
            if ((pad & 0x10) && !(D_800C84C8 & 0x10) && D_800E566C == 1) {
                if (vehicle == 3) {
                    world_script_system(6);
                } else if (world_player_model_in(0x47) && world_player_ground_type() != 14) {
                    world_fade_out(16, 1);
                    world_set_controls(0, 1);
                    D_800E566C = 2;
                }
            }
            if (pad & 0xA00C) {
                world_random_byte();
            }
            D_800C84C8 = pad;
            if (world_player_ground_type() == 14) {
                world_spot_push(&dx, &dz);
            }
            if (vehicle == 5) {
                world_loop_effect(dx | dz ? 0x1ED : -0x1ED);
            }
            world_entity_move(dx, dz);
            world_entity_collide();
        }
    }
    if (!D_800E55FC && world_player_ground_type() == 14) {
        world_spot_push(&dx, &dz);
        world_entity_move(dx, dz);
        world_entity_collide();
    }
    if (D_800E5648 != 3) {
        D_800E55F0 = (D_800E55F0 * 3 + D_800E564C) >> 2;
    }
    if (D_800E560C < D_800E5608 - 0x800) {
        D_800E560C += 0x1000;
    } else if (D_800E5608 + 0x800 < D_800E560C) {
        D_800E560C -= 0x1000;
    }
    D_800E560C = D_8011650C == 1 ? (D_800E560C * 31 + D_800E5608) >> 5 : (D_800E560C * 15 + D_800E5608) >> 4;
}
#else
INCLUDE_ASM("asm/overlay/world/nonmatchings/world", world_controls);
#endif

/* A facing a from the camera, as a world facing. */
void world_set_facing(short a)
{
    D_800E5668 = a - 0x800 + D_800E5608;
}

int world_no_hold(void)
{
    return !D_800E5628;
}

/* Zooms the view in by D_800E5660 / 256: the centre row, projection, distance and curve. */
void world_apply_zoom(void)
{
    D_800E55F0 = D_800E5650 == 0 ? 120 - (D_800E5660 * 30 >> 8) : 160 - (D_800E5660 * 70 >> 8);
    D_800C65EC = 400 - (D_800E5660 * 200 >> 8);
    D_800E5614 = 10000 - (D_800E5660 * 6000 >> 8);
    D_800E5678 = 5000 - (D_800E5660 * 2500 >> 8);
}

/* the curve's depth */

int world_get_curve(void)
{
    return D_800E5678;
}

/* Steps the zoom (view 3 and a height of 2000, 4000 when world_player_model is 3; the yaw turned back to 0 with it) and
 * eases the tilt and distance toward the view's (7/8 of the old a tick, 3/4 for two); returns the tilt to look
 * down at, blended toward one from the focus's height as the zoom goes in. */
short world_ease_camera(void)
{
    VECTOR pos;
    VECTOR pos2;
    int y;
    unsigned int view;
    int tilt;
    int dist;

    if (D_800E5658) {
        if (!D_800E565C) {
            if (D_800E5658 > 0) {
                world_set_view(3);
                D_800E5640 = world_player_model() == 3 ? 4000 : 2000;
            }
            D_800C84D4 = D_800E5608;
            if (D_800E5608 >= 0x800) {
                D_800C84D4 = D_800E5608 - 0x1000;
            }
        }
        D_800E565C = D_800E5660 < 0x80 ? D_800E565C + D_8011650C : -D_8011650C + D_800E565C;
        if (D_800E565C) {
            D_800E5660 += D_800E565C;
            if (D_800E5660 < 0) {
                D_800E5660 = 0;
            } else if (D_800E5660 > 256) {
                D_800E5660 = 256;
            }
            world_apply_zoom();
            world_player_get_pos(&pos);
            world_player_get_prev(&pos2);
            y = world_player_ground_height();
            world_player_set_y_kept(y + (((D_800E5658 > 0 ? D_800E5640 : pos2.vy) - y) * D_800E5660 >> 8));
            if (D_800E5650 < 2) {
                D_800E5608 = D_800E5660 * D_800C84D4 >> 8;
            }
        } else {
            if (D_800E5658 < 0) {
                world_set_view(D_800E5650);
                world_set_controls(0, 2);
            }
            D_800E5658 = 0;
        }
    }
    view = D_800E5658 < 0 && D_800E5650 == 0 ? 0 : D_800E5648;
    tilt = D_800E563C;
    if (!tilt) {
        tilt = D_800C6628[view] + D_800E5664;
    }
    D_800E5610 = D_8011650C == 1 ? (D_800E5610 * 7 + tilt) >> 3 : (D_800E5610 * 3 + tilt) >> 2;
    dist = D_800E5638;
    if (!dist) {
        dist = D_800C6638[view];
    }
    D_800E5614 = D_8011650C == 1 ? (D_800E5614 * 7 + dist) >> 3 : (D_800E5614 * 3 + dist) >> 2;
    return (((D_80116508 >> 5) + 0x6D6) * D_800E5660 + (256 - D_800E5660) * D_800E5610) >> 8;
}

void world_set_zoom_dir(int v)
{
    D_800E5658 = v;
}

int world_get_zoom_dir(void)
{
    return D_800E5658;
}

/* A model's root matrix m: turned by ang (x, then z, then y) under the camera, moved to the camera's translation in
 * quarters (eighths while D_800E5670 counts down, for the leader) plus its offset p turned by the camera. */
void world_place_model(Figure *p, SVECTOR *ang, MATRIX *m, int leader)
{
    MATRIX r;
    VECTOR t;
    SVECTOR v;

    r.m[0][0] = r.m[1][1] = r.m[2][2] = 0x1000;
    r.m[0][1] = r.m[0][2] = r.m[1][0] = r.m[1][2] = r.m[2][0] = r.m[2][1] = 0;
    RotMatrixX(ang->vx, &r);
    RotMatrixZ(ang->vz, &r);
    RotMatrixY(ang->vy, &r);
    MulMatrix0(&D_800E5698, &r, m);
    SetRotMatrix(&D_800E5698);
    if (D_800E5670 > 0 && leader) {
        t.vx = D_800E56B8.t[0] / 8;
        t.vy = D_800E56B8.t[1] / 8;
        t.vz = D_800E56B8.t[2] / 8;
        if (--D_800E5670 == 0) {
            world_play_song(D_80116510);
        }
    } else {
        t.vx = D_800E56B8.t[0] / 4;
        t.vy = D_800E56B8.t[1] / 4;
        t.vz = D_800E56B8.t[2] / 4;
    }
    TransMatrix(m, &t);
    SetTransMatrix(m);
    v.vx = p->x;
    v.vy = p->y;
    v.vz = p->z;
    gte_ldv0(&v);
    gte_rt();
    gte_stlvnl(&t);
    p->x = p->y = p->z = 0;
    TransMatrix(m, &t);
}

/* Reloads the menu's portraits after a party change, as the main loop does. */
void world_reload_portraits(void)
{
    if (D_80071E34 == 1) {
        func_800260DC();
        func_80026090();
        D_80071E34 = 0;
    }
}

void world_wait_gpu(void)
{
    int busy;

    while ((busy = func_800484A8()) == -1)
        VSync(0);
    if (busy)
        while (IsIdleGPU(1))
            ;
}

/* The world map's state each frame: 0 the camera swinging down to the view on arrival (sky on halfway), 2 the menu
 * once the fade is done, 3 on to 9, 4 and 5 rising away until the fade is done (then 6 or 7), below 0 a count up to
 * showing the screen. */
void world_state_step(void)
{
    VECTOR pos;

    switch (D_800E566C) {
    case 0:
        if (D_800E5638) {
            D_800E5638 += 80;
            if (D_800E5638 >= D_800C6638[D_800E5648] >> 1 && D_800E5634 != 2) {
                D_800E55F4 = 1;
            }
            if (D_800E5638 >= D_800C6638[D_800E5648]) {
                D_800E5638 = 0;
                if (!D_800E563C) {
                    D_800E566C = 1;
                }
            }
        }
        if (D_800E563C) {
            D_800E563C += 3;
            if (D_800E563C >= D_800C6628[D_800E5648]) {
                D_800E563C = 0;
                if (D_800E5634 != 2) {
                    D_800E55F4 = 1;
                }
                if (!D_800E5638) {
                    D_800E566C = 1;
                }
            }
        }
        break;
    case 2:
        if (world_fade_idle()) {
            world_set_place_name(world_player_region());
            world_save();
            world_level_enter(3);
            world_reload_portraits();
            world_wait_gpu();
            func_80024A3C(0);
            world_level_leave(3);
            world_set_controls(1, 1);
            world_update_party();
            world_init_packets();
            world_begin_frame();
            world_fade_in(16, 1);
            D_800E566C = 1;
        }
        break;
    case 4:
    case 5:
        world_player_get_pos(&pos);
        world_player_set_y(pos.vy + D_800E5644);
        D_800E5644 += D_800E5644 >> 2;
        if (world_fade_idle()) {
            D_800E566C = D_800E566C == 4 ? 6 : 7;
        }
        break;
    case 3:
        D_800E566C = 9;
        break;
    default:
        if (D_800E566C < 0 && ++D_800E566C == 0) {
            SetDispMask(1);
            if (D_800E5634 != 2) {
                D_800E55F4 = 1;
            }
            D_800E566C = 1;
            world_fade_in(16, 1);
        }
        break;
    }
}

/* While the map runs (not in mode 2): once D_800BD13C has stayed high (or world_player_moved says so) for 15 frames past a
 * change, D_800E5664 slides by 5 a frame toward -350, or back toward 0 once it drops. */
void world_ease_tilt_offset(void)
{
    if (D_800E566C != 1 || D_800E5634 == 2) {
        return;
    }
    D_800C84E4 = (D_800C84E4 * 7 + (D_800BD13C << 8)) >> 3;
    D_800C84D8 = D_800C84E4 > 128;
    D_800C84EC = D_800C84D8 ? D_800C84EC + 1 : 0;
    if (D_800C84E0 != D_800C84D8) {
        D_800C84DC = 0;
        D_800C84E8 = 15;
    }
    if (world_player_moved() || D_800C84EC >= 15) {
        if (D_800C84E8-- < 0) {
            D_800C84DC = 1;
        }
    }
    if (D_800C84DC) {
        if (D_800C84D8) {
            if (D_800E5664 >= -349) {
                D_800E5664 -= 5;
            }
        } else if (D_800E5664 < 0) {
            D_800E5664 += 5;
        }
    }
    D_800C84E0 = D_800C84D8;
}

void world_leave_up(void)
{
    D_800E566C = 5;
    D_800E5644 = 20;
    world_set_field_entry(0);
    world_set_controls(0, 0);
    world_fade_out(16, 1);
}

void world_leave_down(void)
{
    D_800E566C = 4;
    D_800E5644 = -20;
    world_set_field_entry(0);
    world_set_controls(0, 0);
    world_fade_out(16, 1);
}

void world_enter_field_now(int a)
{
    world_set_field_entry(a);
    D_800E566C = 8;
}

void world_enter_field(int a)
{
    if (D_800E566C <= 0) {
        D_800E563C = 0;
        D_800E5638 = 0;
        D_800E55F4 = 1;
        D_800E566C = 1;
    }
    if (D_800E566C == 1) {
        D_800E566C = 3;
        world_set_controls(0, 0);
        world_set_field_entry(a);
    }
}

/* Starts battle n (script command `battle`), or, while D_80071E30 is set, waits 30 frames instead. */
void world_start_battle(int n)
{
    if (D_800E566C <= 0) {
        D_800E563C = 0;
        D_800E5638 = 0;
        D_800E55F4 = 1;
        D_800E566C = 1;
    }
    if (D_800E566C == 1 || D_800E566C == 2) {
        if (!D_80071E30) {
            D_800E566C = 3;
            world_set_controls(0, 0);
            world_exit_battle(n);
        } else {
            D_800E5670 = 30;
            world_encounter_delay_long();
        }
    }
}

void world_soft_reset(void)
{
    if (D_800E566C <= 0) {
        D_800E563C = 0;
        D_800E5638 = 0;
        D_800E55F4 = 1;
        D_800E566C = 1;
    }
    if (D_800E566C == 1) {
        D_800E566C = 3;
        world_set_controls(0, 0);
        world_exit_reset();
    }
}

/* The view as a 4-bit setting: the view mode in bits 0-1, world_map_mode's in 2-3. */
int world_get_view_setting(void)
{
    return (D_800E5648 & 3) | (world_map_mode() << 2 & 0xC);
}

/* Sets what world_get_view_setting reads back. */
void world_set_view_setting(int v)
{
    world_set_view(v & 3);
    world_set_map_mode(v >> 2 & 3);
}

/* Entry n of the offset table after the messages' head, or 0 past its count. */
void *world_message_entry(short n)
{
    if (n < 0) {
        return 0;
    }
    return n < D_800BE5E8.table[0] ? (char *)D_800BE5E8.table + D_800BE5E8.table[n + 1] : 0;
}

/* Readies the two frames' sprites and their draw modes (the page at (576, 256)). */
void world_init_blink(void)
{
    int i;

    D_800E56F4 = 0;
    for (i = 0; i < 2; i++) {
        setlen_tag(&D_800C6648[i], 4);
        setcode(&D_800C6648[i], 0x64);
        func_80044A68(&D_800E56DC[i], 0, 0, getTPage(0, 0, 576, 256), 0);
    }
}

void world_set_blink(int mode)
{
    switch (mode) {
    case 1:
        world_set_controls(0, 4);
        world_fade_out(4, 1);
        break;
    case 4:
        world_set_controls(1, 4);
        world_fade_in(16, 1);
        mode = 0;
        break;
    }
    D_800E56F4 = mode;
}

/* A sprite from the page at (576, 256): it blinks between rows 0x80 and 0x90 every 16 vsyncs, and stays on row 0xA0
 * once a frame has taken 4 or 5 vsyncs. */
void world_draw_blink(void)
{
    int buf = world_frame_index();
    int t;

    switch (D_800E56F4) {
    case 1:
        if (world_fade_idle()) {
            D_800E56F4 = 2;
        }
        break;
    case 2:
        t = VSync(-1);
        D_800C6648[buf].v0 = ((t >> 2) & 0x10) - 0x80;
        addPrim(D_800BD130, &D_800C6648[buf]);
        addPrim(D_800BD130, &D_800E56DC[buf]);
        if (t - D_800C84F0 == 4 || t - D_800C84F0 == 5) {
            D_800E56F4 = 3;
        }
        D_800C84F0 = t;
        break;
    case 3:
        D_800C6648[buf].v0 = 0xA0;
        addPrim(D_800BD130, &D_800C6648[buf]);
        addPrim(D_800BD130, &D_800E56DC[buf]);
        break;
    }
}

void world_set_turn_step(int v)
{
    D_800E561C = v;
}

void world_set_tilt_step(int v)
{
    D_800E5620 = v;
}

void world_set_distance_step(int v)
{
    D_800E5624 = v;
}

/* Steps the camera's targets by the per-frame changes, the distance held to 1000-15000 and the tilt to
 * 0x480-0x780. */
void world_step_camera_targets(void)
{
    switch (D_800E5618) {
    case 0:
        D_800E563C = 0;
        D_800E5638 = 0;
        D_800E5608 += D_800E561C;
        break;
    case 1:
        D_800E5608 += D_800E561C;
        D_800E5638 += D_800E5624;
        if (D_800E5638 > 15000) {
            D_800E5638 = 15000;
        } else if (D_800E5638 < 1000) {
            D_800E5638 = 1000;
        }
        D_800E563C += D_800E5620;
        if (D_800E563C > 0x780) {
            D_800E563C = 0x780;
        } else if (D_800E563C < 0x480) {
            D_800E563C = 0x480;
        }
        break;
    }
}

void world_set_distance_target(int v)
{
    D_800E5638 = v;
}

void world_set_tilt_target(int v)
{
    D_800E563C = v;
}

void world_set_chocobo_kind(int v)
{
    D_800E5674 = v;
}

int world_chocobo_kind(void)
{
    return D_800E5674;
}

/* Does nothing. */
void world_nothing(void)
{
}

#ifdef NON_MATCHING
/* NON_MATCHING: register allocation only: the map choice and the container argument get a0 where the
 * game uses v1/v0. */
/* The world map's entry: sets up the map for where the party arrives (exit, field), runs the frame loop while the
 * state is below 6, hands the exit back, and goes round again (after a battle or the menu) while it's below 9.
 * Returns the frame buffer last shown. */
int world_main(int *exit, int *field, void *a2, void *images)
{
    VECTOR pos;
    int container;
    int map;
    short load;
    int d;
    int h;

    D_800E566C = 0;
    D_800E567C = images;
    D_800E566C = 0;
    do {
        if (*exit) {
            map = world_saved_view();
        } else {
            map = 2;
            if (!(D_800E566C == 6 || *field == 30 || *field == 31 || *field == 42 || *field == 56)) {
                map = 0;
                if (D_800E566C != 7) {
                    map = *field >= 60 ? 3 : 0;
                }
            }
        }
        D_800E5634 = map;
        container = world_texture_set();
        if (!*exit && *field >= 36 && *field < 40) {
            world_load_container(container > 0 ? 10 : 9);
        } else {
            load = container;
            if (D_800E5634) {
                load = D_800E5634 + 9;
            }
            world_load_container(load);
        }
        world_stop_sounds();
        world_set_container_flag(container == 3 || container == 4 || container == 6 || container == 8);
        D_800E5648 = 0;
        world_minimap_init();
        world_init_terrain();
        world_restore(exit, field, D_800E5634 != 3);
        if (D_800E5634 == 2) {
            world_set_view(2);
        }
        D_800E5604 = 0;
        world_apply_zoom();
        world_init_packets();
        world_levels_clear();
        world_zones_clear();
        world_layers_init();
        world_path_clear();
        world_reset_danger();
        world_set_encounters(1);
        world_init_blink();
        world_messages_init(&D_800BE5E8);
        world_creature_init();
        world_clouds_init();
        world_fx_init();
        world_reset_entity_modes();
        world_reset_riding();
        world_music_volume(0x7F);
        world_script_init((WorldScriptKey *)D_800D05EC);
        world_script_system(0);
        world_scripts_run();
        D_800E5640 = world_player_model() == 3 ? 4000 : 2000;
        if (*exit == 1 || *exit == 2 || D_800E566C == 6 || D_800E566C == 7) {
            world_restore_vehicle();
            if (D_800E566C == 6 || D_800E566C == 7) {
                world_on_lost_ground(3000);
            }
        }
        if (D_800E5634 == 2) {
            world_player_set_hold(1);
            world_player_set_y(-3000);
        }
        world_load_blocks_now();
        VIEW(world_find_model, void (*)(short))(world_leader_model());
        if (world_song() < 6) {
            world_set_music_on(1);
        }
        if (world_song()) {
            world_replay_song();
        } else {
            world_play_song(1);
        }
        world_controls();
        D_800E566C = -15;
        do {
            world_begin_frame();
            D_800BD13C = 0;
            world_entities_end_frame();
            world_player_get_pos(&pos);
            d = pos.vy - D_80116508;
            if (d <= 0) {
                d = D_80116508 - pos.vy;
            }
            if (D_800E5618 != 2) {
                D_80116508 = world_player_moved() || d > 200 ? (D_80116508 * 7 + pos.vy) >> 3
                             : d > 50                    ? (pos.vy > D_80116508 ? D_80116508 + 50 : D_80116508 - 50)
                                                         : pos.vy;
            }
            world_controls();
            world_step_camera_targets();
            world_player_get_pos(&pos);
            world_zones_apply(&pos);
            world_scripts_run();
            world_camera((short)D_800E560C);
            VIEW(world_terrain_frame, void (*)(short, int))(D_800E560C, 1);
            world_block_script_step();
            world_ease_tilt_offset();
            world_state_step();
            if (D_800E566C < 9) {
                world_windows_step();
            }
            world_spots_update();
            if ((D_800E5648 == 3 && !D_800E5658) || (D_800E5634 == 2 && world_ground_probed())) {
                world_player_get_pos(&pos);
                h = world_player_ground_height();
                D_800E55F8 = h + 200 < pos.vy;
                if (!D_800E55F8 && !D_800E5658) {
                    if (world_player_model_in(0x2000)) {
                        world_player_set_y(h + 200 < -2999 ? h + 200 : -3000);
                    } else if (world_player_model() == 3 || h < 2000) {
                        world_player_set_y(h + 200);
                    } else {
                        world_player_undo_move();
                    }
                }
            }
            world_sky_place(D_800E560C);
            world_clouds_draw(D_800E560C);
            world_draw_blink();
            world_layers_update();
            if (D_800E566C < 9 && D_800E5634 != 3) {
                world_draw_minimap(D_800E560C);
            }
            world_vehicle_button(0);
            world_path_frame();
            SetGeomScreen(D_800C65EC);
            if (D_800E566C >= 0) {
                world_entities_pose();
            }
            world_fx_frame();
            world_creature_update();
            world_models_step();
            if (D_800E566C == 1) {
                world_random_battle();
            }
            world_end_frame(D_8011650C == 1 ? D_8011650C - 1 : D_8011650C);
            if ((func_8001C808() & 0x90F) == 0x90F) {
                world_soft_reset();
            }
        } while (D_800E566C < 6);
        world_script_system(1);
        while (world_scripts_busy()) {
            world_scripts_run();
        }
        world_stop_streaming();
        world_exit(exit, field, a2);
        if (*exit == 1) {
            VIEW(world_level_enter, void (*)(int))(3);
            world_reload_portraits();
        }
        world_stop_sounds();
        while (DrawSync(1))
            ;
        world_wait_gpu();
    } while (D_800E566C < 9);
    return world_frame_index();
}
#else
INCLUDE_ASM("asm/overlay/world/nonmatchings/world", world_main);
#endif

/* Empties the terrain's block slots and read requests. */
void world_reset_block_slots(void)
{
    short i;

    D_800E5714 = (unsigned char *)0x80156000;
    for (i = 0; i < 8; i++) {
        D_800E5718[i].next = &D_800E5718[i + 1];
    }
    D_800E5718[i].next = 0;
    D_800E5760 = D_800E5718;
    D_800E5768 = 0;
    D_800E5764 = 0;
    for (i = 0; i < 19; i++) {
        D_800E576C[i].next = &D_800E576C[i + 1];
    }
    D_800E576C[i].next = 0;
    D_800E580C = D_800E576C;
    D_800E5810 = 0;
    D_800E5814 = 0;
    D_800E5818 = 0;
    D_800E581C = 0;
    D_800E5820 = -1;
    D_800E5824 = 0;
}

/* the world's block at block (x, z), wrapped round 9 by 7 */
short world_block_at(short x, short z)
{
    if (x < 0)
        x += 9;
    if (x >= 9)
        x -= 9;
    if (z < 0)
        z += 7;
    if (z >= 7)
        z -= 7;
    return x + z * 9;
}

/* Wants the 2 by 2 blocks round pos: those already read move to the front, those being read stay, the rest are
 * requested. */
void world_want_blocks(VECTOR *pos)
{
    WorldBlock *list, *n, *prev, *s, *sprev;
    int x, z;
    int x0, z0, x1, z1;

    x0 = (pos->vx - 0x4000) / 0x8000;
    z0 = (pos->vz - 0x4000) / 0x8000;
    x1 = (pos->vx + 0x4000) / 0x8000;
    z1 = (pos->vz + 0x4000) / 0x8000;
    list = 0;
    for (z = z0; z <= z1; z++) {
        for (x = x0; x <= x1; x++) {
            n = D_800E580C;
            if (!n)
                world_error(10);
            D_800E580C = n->next;
            n->next = list;
            list = n;
            n->block = world_block_at(x, z);
        }
    }
    sprev = 0;
    for (s = D_800E5764; s;) {
        prev = 0;
        for (n = list; n && n->block != s->block; n = n->next)
            prev = n;
        if (n) {
            if (prev)
                prev->next = n->next;
            else
                list = n->next;
            n->next = D_800E580C;
            D_800E580C = n;
            if (sprev) {
                sprev->next = s->next;
                s->next = D_800E5764;
                D_800E5764 = s;
                s = sprev->next;
                continue;
            }
        }
        sprev = s;
        s = s->next;
    }
    for (s = D_800E5768; s; s = s->next) {
        prev = 0;
        for (n = list; n && n->block != s->block; n = n->next)
            prev = n;
        if (n) {
            if (prev)
                prev->next = n->next;
            else
                list = n->next;
            n->next = D_800E580C;
            D_800E580C = n;
        }
    }
    for (n = list; n;)
        n = world_request_slot(n);
}

/* Gives request n a slot and queues it, or drops it when there's none; returns the next. */
WorldBlock *world_request_slot(WorldBlock *n)
{
    WorldBlock *s = world_take_slot();
    WorldBlock *next;

    if (s) {
        n->slot = s - D_800E5718;
        D_800E5718[n->slot].block = n->block;
        next = n->next;
        n->next = D_800E5810;
        D_800E5810 = n;
    } else {
        next = n->next;
        n->next = D_800E580C;
        D_800E580C = n;
    }
    return next;
}

/* A slot to read into: a free one, else the one read longest ago; it joins the slots being read. */
WorldBlock *world_take_slot(void)
{
    WorldBlock *s, *prev;

    if (D_800E5760) {
        s = D_800E5760;
        D_800E5760 = s->next;
    } else {
        s = D_800E5764;
        if (s) {
            prev = 0;
            while (s->next) {
                prev = s;
                s = s->next;
            }
            if (prev)
                prev->next = 0;
            else
                s = 0;
        }
    }
    if (s) {
        s->next = D_800E5768;
        D_800E5768 = s;
    }
    return s;
}

/* Takes request n (after prev) off the queue and starts its read. */
void world_start_request(WorldBlock *n, WorldBlock *prev)
{
    if (prev)
        prev->next = n->next;
    else
        D_800E5810 = n->next;
    world_read_block(n);
    n->next = D_800E580C;
    D_800E580C = n;
}

/* Starts the read of the waiting request nearest (x, z), round the world, when the CD is free. */
void world_read_nearest(short x, short z)
{
    WorldBlock *n, *prev, *best, *best_prev;
    int best_d, bx, bz, dx, dz;

    if (D_800E5814 || !D_800E5810 || !world_level_enter(0))
        return;
    best_prev = 0;
    best = 0;
    best_d = 0x7FFF;
    prev = 0;
    for (n = D_800E5810; n; n = n->next) {
        bz = n->block / 4;
        bx = n->block - bz * 4;
        dx = bx - x;
        if (dx <= 0)
            dx = x - bx;
        if (dx >= 19)
            dx = 36 - dx;
        dz = bz - z;
        if (dz <= 0)
            dz = z - bz;
        if (dz >= 15)
            dz = 28 - dz;
        if (dx + dz < best_d) {
            best_d = dx + dz;
            best = n;
            best_prev = prev;
        }
        prev = n;
    }
    if (!best)
        world_error(34);
    world_start_request(best, best_prev);
}

/* Starts reading request n's block into its slot: the file's block for the world's (map_stage's swaps on map 0;
 * maps 2 and 3 repeat 3 by 4 and 2 by 2 blocks). */
void world_read_block(WorldBlock *n)
{
    int kind = world_get_map();
    int b, x, z, stage;

    if (!kind) {
        stage = D_800E5824;
        if (stage < 1 || n->block != 0x32) {
            if (stage < 2 || n->block != 0x29) {
                if (stage < 2 || n->block != 0x2A) {
                    if (stage < 3 || n->block != 0x3C) {
                        if (stage < 4 || n->block != 0x2F) {
                            if (stage < 4 || n->block != 0x30)
                                goto keep;
                            D_800E581C = 0x44;
                        } else
                            D_800E581C = 0x43;
                    } else
                        D_800E581C = 0x42;
                } else
                    D_800E581C = 0x41;
            } else
                D_800E581C = 0x40;
        } else
            D_800E581C = 0x3F;
        goto read;
    }
keep:
    D_800E581C = n->block;
read:
    b = D_800E581C;
    if (kind == 2) {
        z = D_800E581C / 9 - 2;
        if (z < 0)
            z += 4;
        else if (z >= 4)
            z -= 4;
        x = D_800E581C % 9 - 3;
        if (x < 0)
            x += 3;
        else if (x >= 3)
            x -= 3;
        b = z * 3 + x;
    } else if (kind == 3) {
        z = b / 9;
        if (z >= 3)
            z -= 7;
        if (z < 0)
            z += 2;
        else if (z >= 2)
            z -= 2;
        x = D_800E581C % 9;
        if (x >= 4)
            x -= 9;
        if (x < 0)
            x += 2;
        else if (x >= 2)
            x -= 2;
        b = z * 2 + x;
    }
    cd_read(D_800C74E4[kind].lba + b * 23, 0xB800, D_800E5714 + n->slot * 23 * 2048, world_read_done);
    cd_step();
    D_800E5814 = D_8011650C * 5;
    D_800E5820 = n->slot;
}

/* Polls the read: once done, its slot joins those read and the meshes waiting for it are queued. */
void world_poll_read(void)
{
    WorldBlock *s, *prev;

    if (D_800E5814 >= D_8011650C * 5)
        cd_step();
    if (D_800E5814 < D_8011650C * 5 && D_800E5820 >= 0) {
        prev = 0;
        for (s = D_800E5768; s && s != &D_800E5718[D_800E5820]; s = s->next)
            prev = s;
        if (!s)
            world_error(11);
        if (prev)
            prev->next = s->next;
        else
            D_800E5768 = s->next;
        s->next = D_800E5764;
        D_800E5764 = s;
        world_queue_block_meshes(s);
        D_800E5820 = -1;
    }
    D_800E5814 -= D_800E5814 && D_800E5814 < D_8011650C * 5;
}

/* The read's callback. */
void world_read_done(void)
{
    if (D_800E5820 >= 0) {
        D_800E5814 = D_8011650C * 5 - 1;
        world_level_leave(0);
    }
}

/* how many slots are being read */
short world_count_reading(void)
{
    WorldBlock *s;
    int n = 0;

    for (s = D_800E5768; s; s = s->next)
        n++;
    return n;
}

void world_init_mesh_jobs(void)
{
    short i;

    for (i = 0; i < 63; i++)
        D_800E582C[i].next = &D_800E582C[i + 1];
    D_800E582C[i].next = 0;
    D_800E5A30 = D_800E582C;
    D_800E5A2C = 0;
    D_800E5A34 = 0;
}

/* the slot holding block, moved to the front of those read */
WorldBlock *world_find_slot(short block)
{
    WorldBlock *s, *prev = 0;

    for (s = D_800E5764; s && s->block != block; s = s->next)
        prev = s;
    if (s && prev) {
        prev->next = s->next;
        s->next = D_800E5764;
        D_800E5764 = s;
    }
    return s;
}

/* whether block is being read */
int world_is_reading(short block)
{
    WorldBlock *s;

    for (s = D_800E5768; s && s->block != block; s = s->next)
        ;
    return s != 0;
}

/* Queues mesh m for unpacking, unless one at its place is. */
void world_queue_mesh(WorldMesh *m)
{
    WorldMeshJob *j;

    for (j = D_800E5A2C; j && *(int *)&j->mesh->x != *(int *)&m->x; j = j->next)
        ;
    if (j)
        return;
    if (!D_800E5A30)
        world_error(22);
    j = D_800E5A30;
    D_800E5A30 = j->next;
    j->next = D_800E5A2C;
    D_800E5A2C = j;
    j->mesh = m;
}

/* Queues the wanted meshes of slot s's block. */
void world_queue_block_meshes(WorldBlock *s)
{
    WorldMesh *m;

    for (m = D_80109D40; m; m = m->next)
        if ((m->z >> 2) * 9 + (m->x >> 2) == s->block)
            world_queue_mesh(m);
}

#ifdef NON_MATCHING
/* NON_MATCHING: registers only: the lo/from and hi/stop pairs swapped (a0 <-> v1). */
/* Unpacks LZS (a u32 length, then the data) to dst. */
void world_lzs_decode(int *src, unsigned char *dst)
{
    unsigned char *start = dst;
    unsigned char *in = (unsigned char *)src;
    unsigned char *end = in + *src + 3;
    unsigned char *from, *stop;
    int left = 0, flags, lo, hi;

    in += 4;
    for (;; flags >>= 1, left--) {
        if (!left) {
            left = 8;
            if (in >= end)
                return;
            flags = *in++;
        }
        if (flags & 1) {
            if (in >= end)
                return;
            *dst++ = *in++;
        } else {
            if (in >= end)
                return;
            lo = *in++;
            hi = *in++;
            lo |= (hi & 0xF0) << 4;
            from = dst - ((dst - start + 0xFEE - lo) & 0xFFF);
            stop = dst + (hi & 0xF) + 3;
            for (; from < start; from++)
                *dst++ = 0;
            while (dst < stop)
                *dst++ = *from++;
        }
    }
}
#else
INCLUDE_ASM("asm/overlay/world/nonmatchings/world", world_lzs_decode);
#endif

/* Unpacks mesh m from slot s's block into its buffer. */
void world_unpack_mesh(WorldMesh *m, WorldBlock *s)
{
    unsigned char *block = D_800E5714 + (s - D_800E5718) * 23 * 2048;
    unsigned short *buf = (unsigned short *)D_800E5A38[m - D_80109A38];

    world_lzs_decode((int *)(block + (((unsigned int *)block)[(m->z & 3) << 2 | (m->x & 3)] >> 2 << 2)), (unsigned char *)buf);
    m->triangles = (WorldTriangle *)(buf + 2);
    m->triangle_count = buf[0];
    m->vertices = (SVECTOR *)(m->triangles + m->triangle_count);
    m->normals = m->vertices + (short)buf[1];
}

/* Unpacks the queued meshes whose blocks are read, until the frame's time is up (D_800E5A34). */
void world_unpack_meshes(void)
{
    WorldMeshJob *j, *next;
    WorldMesh *m, *prev;
    WorldBlock *s;
    int block, done;

    next = D_800E5A2C;
    if (next) {
        do {
            j = next;
            if (!j->mesh)
                world_error(12);
            block = (j->mesh->z >> 2) * 9 + (j->mesh->x >> 2);
            for (s = D_800E5764; s && s->block != block; s = s->next)
                ;
            if (s) {
                world_unpack_mesh(j->mesh, s);
                prev = 0;
                for (m = D_80109D40; m && m != j->mesh; m = m->next)
                    prev = m;
                if (!m)
                    world_error(23);
                if (prev)
                    prev->next = m->next;
                else
                    D_80109D40 = m->next;
                m->next = D_80109D3C;
                D_80109D3C = m;
                D_800E5A2C = j->next;
                j->next = D_800E5A30;
                D_800E5A30 = j;
            }
            next = D_800E5A2C;
            done = D_800E5A34;
        } while (next && !done);
    }
    D_800E5A34 = 1;
}

/* Ages the wanted meshes: one not wanted for 150 frames is freed, with its job. Returns how many are left. */
int world_age_meshes(void)
{
    int left = 0;
    WorldMesh *m, *prev = 0;
    WorldMeshJob *j, *jprev;

    for (m = D_80109D40; m;) {
        if (m->age++ >= 150) {
            if (prev)
                prev->next = m->next;
            else
                D_80109D40 = m->next;
            m->next = D_80109D38;
            D_80109D38 = m;
            jprev = 0;
            for (j = D_800E5A2C; j && j->mesh != m; j = j->next)
                jprev = j;
            if (j) {
                if (jprev)
                    jprev->next = j->next;
                else
                    D_800E5A2C = j->next;
                j->next = D_800E5A30;
                D_800E5A30 = j;
            }
            if (prev)
                m = prev->next;
            else
                m = D_80109D40;
        } else {
            prev = m;
            m = m->next;
            left++;
        }
    }
    return left;
}

void world_init_meshes(void)
{
    short i;

    for (i = 0; i < 31; i++)
        D_80109A38[i].next = &D_80109A38[i + 1];
    D_80109A38[i].next = 0;
    D_80109D38 = D_80109A38;
    D_80109D40 = 0;
    D_80109D3C = 0;
}

/* Which of the 5 by 5 meshes round the focus are in sight: the 3 by 3 in the middle always, the others when their
 * corner lies between the two edges of the view, the yaw's direction turned 0x380 either way. */
void world_cull_meshes(VECTOR *focus, int yaw, int (*shown)[5])
{
    MATRIX m;
    SVECTOR ahead = {0, 0, -4096};
    SVECTOR angle = {0, 0, 0};
    VECTOR in, d, left_cross, right_cross, left, right;
    VECTOR origin = {0, 0, 0};
    long flag;
    short x, z;

    TransMatrix(&m, &origin);
    SetTransMatrix(&m);
    angle.vy = -yaw + 0x380;
    RotMatrix(&angle, &m);
    SetRotMatrix(&m);
    RotTrans(&ahead, &left, &flag);
    angle.vy = -yaw - 0x380;
    RotMatrix(&angle, &m);
    SetRotMatrix(&m);
    RotTrans(&ahead, &right, &flag);
    in.vx = (focus->vx & 0x1FFF) - 0x1000;
    in.vy = 0;
    in.vz = (focus->vz & 0x1FFF) - 0x1000;
    d.vy = 0;
    for (z = -2; z < 3; z++) {
        for (x = -2; x < 3; x++) {
            if ((x < 0 ? -x : x) < 2 && (z < 0 ? -z : z) < 2) {
                shown[z + 2][x + 2] = 1;
                continue;
            }
            d.vx = (x << 13) - in.vx;
            d.vz = (z << 13) - in.vz;
            OuterProduct12(&left, &d, &left_cross);
            OuterProduct12(&right, &d, &right_cross);
            shown[z + 2][x + 2] = left_cross.vy < 0 && right_cross.vy > 0;
        }
    }
}

/* Mesh m's place from (x, z), the shorter way round the world; whether it's in the 5 by 5 round there. */
int world_mesh_offset(WorldMesh *m, short x, short z, short *dx, short *dz)
{
    *dx = m->x - x;
    if (*dx >= 19)
        *dx -= 36;
    else if (*dx < -18)
        *dx += 36;
    *dz = m->z - z;
    if (*dz >= 15)
        *dz -= 28;
    else if (*dz < -14)
        *dz += 28;
    return (*dx < 0 ? -*dx : *dx) < 3 && (*dz < 0 ? -*dz : *dz) < 3;
}

/* Wants the meshes in sight round the focus that aren't wanted yet: queued for unpacking when their block is read,
 * else the block is requested (unless it's being read). */
void world_want_meshes(VECTOR *focus, short yaw)
{
    int shown[5][5];
    short mx, mz, dx, dz, x, z;
    short block;
    WorldMesh *m;
    WorldBlock *n;

    if (world_age_meshes() >= 16)
        return;
    world_mesh_of(focus, 0, &mx, &mz);
    world_cull_meshes(focus, yaw, shown);
    for (m = D_80109D3C; m; m = m->next)
        if (world_mesh_offset(m, mx, mz, &dx, &dz))
            shown[dz + 2][dx + 2] = 0;
    for (m = D_80109D40; m; m = m->next)
        if (world_mesh_offset(m, mx, mz, &dx, &dz))
            shown[dz + 2][dx + 2] = 0;
    for (dz = 0; dz < 5; dz++) {
        for (dx = 0; dx < 5; dx++) {
            if (!shown[dz][dx])
                continue;
            x = dx + mx - 2;
            if (x < 0)
                x += 36;
            else if (x >= 36)
                x -= 36;
            z = dz + mz - 2;
            if (z < 0)
                z += 28;
            else if (z >= 28)
                z -= 28;
            m = world_alloc_mesh();
            if (!m)
                continue;
            m->z = z;
            m->x = x;
            block = (z >> 2) * 9 + (x >> 2);
            if (world_find_slot(block)) {
                world_queue_mesh(m);
            } else if (!world_is_reading(block)) {
                if (!D_800E580C)
                    world_error(15);
                n = D_800E580C;
                D_800E580C = n->next;
                n->block = block;
                world_request_slot(n);
            }
        }
    }
}

/* A mesh record for a wanted mesh: a free one, else the unpacked one wanted longest ago (its scripts stopped). */
WorldMesh *world_alloc_mesh(void)
{
    WorldMesh *m = 0, *prev;

    if (D_80109D38) {
        m = D_80109D38;
        D_80109D38 = m->next;
    } else if (D_80109D3C) {
        m = D_80109D3C;
        prev = 0;
        while (m->next) {
            prev = m;
            m = m->next;
        }
        if (prev)
            prev->next = 0;
        else
            D_80109D3C = 0;
        world_forget_mesh_grounds(m->x, m->z);
    }
    if (m) {
        m->next = D_80109D40;
        D_80109D40 = m;
        m->age = 0;
    }
    return m;
}

/* pos's mesh (wrapped round 36 by 28) and its place in the mesh */
void world_mesh_of(VECTOR *pos, SVECTOR *local, short *mx, short *mz)
{
    if (mx) {
        *mx = pos->vx >> 13;
        if (*mx < 0)
            *mx += 36;
        else if (*mx >= 36)
            *mx -= 36;
    }
    if (mz) {
        *mz = pos->vz >> 13;
        if (*mz < 0)
            *mz += 28;
        else if (*mz >= 28)
            *mz -= 28;
    }
    if (local) {
        local->vx = pos->vx & 0x1FFF;
        local->vy = 0;
        local->vz = pos->vz & 0x1FFF;
    }
}

/* wraps pos round the world (0x48000 by 0x38000) */
void world_wrap(VECTOR *pos)
{
    if (!pos)
        return;
    if (pos->vx > 0x47FFF)
        pos->vx -= 0x48000;
    else if (pos->vx < 0)
        pos->vx += 0x48000;
    if (pos->vz > 0x37FFF)
        pos->vz -= 0x38000;
    else if (pos->vz < 0)
        pos->vz += 0x38000;
}

/* Moves the focus to target: at once, or a quarter of the way each frame while easing (ease < 0 stops it; a set
 * ease starts it on a frame whose unpacking is done), till it's within 11. */
void world_move_focus(VECTOR *target, int ease)
{
    int d;

    if (world_get_camera_control() == 2)
        return;
    if (ease < 0)
        D_800E56F8 = 0;
    else if (D_800E5A34)
        D_800E56F8 |= ease;
    if (D_800E56F8) {
        d = target->vx - D_80109D44.vx;
        if (d > 0x24000)
            D_80109D44.vx += 0x48000;
        else if (d < -0x24000)
            D_80109D44.vx -= 0x48000;
        d = target->vz - D_80109D44.vz;
        if (d > 0x1C000)
            D_80109D44.vz += 0x38000;
        else if (d < -0x1C000)
            D_80109D44.vz -= 0x38000;
        D_80109D44.vx = (D_80109D44.vx * 3 + target->vx) >> 2;
        D_80109D44.vz = (D_80109D44.vz * 3 + target->vz) >> 2;
        world_wrap(&D_80109D44);
        D_800E56F8 = ABS(target->vx - D_80109D44.vx) + ABS(target->vz - D_80109D44.vz) >= 11;
    } else {
        D_80109D44 = *target;
    }
}

/* the focus */

void world_get_focus(VECTOR *v)
{
    if (v)
        *v = D_80109D44;
}

/* the focus's place in its mesh */
void world_focus_local(SVECTOR *local)
{
    if (local)
        world_mesh_of(&D_80109D44, local, 0, 0);
}

void world_place_mesh(void *arg)
{
    if (world_get_camera_control() != 2)
        world_mesh_matrix(arg);
}

#ifdef NON_MATCHING
/* NON_MATCHING: registers only (the other probe, the row index and x take each other's saved register). */
/* Samples the ground of mesh m (at x, z) for its placed probes of the 8 rows (mode 2 with world_player_on_chocobo set: a probe also
 * fails 200 or more off the player's height); returns the first placed probe of another mesh. Done after the first
 * row when it all found the ground. */
WorldProbe *world_probe_mesh(m, rows, x, z)
WorldMesh *m;
WorldProbe (*rows)[5];
short x, z;
{
    VECTOR pos;
    WorldProbe *p, *other = 0;
    int model, r = 0, all;
    void *threads;

    world_player_get_pos(&pos);
    threads = world_player_grounds();
    model = world_current_model();
    if (world_boarding() == 2 && world_player_on_chocobo()) {
        for (r = 0; r < 8; r++) {
            for (p = rows[r]; p < rows[r] + 5; p++) {
                if (p->state != 1)
                    continue;
                if (p->x == x && p->z == z) {
                    p->mesh = m;
                    p->height = pos.vy;
                    if (VIEW(world_find_ground, int (*)(WorldMesh *, SVECTOR *, void *, short *, WorldTriangle **, short *, int))(m, &p->local, threads, &p->height, &p->triangle, &p->type, (unsigned char)model) &&
                        ABS(p->height - pos.vy) < 200)
                        p->state = 2;
                    else
                        p->state = 3;
                } else if (!other) {
                    other = p;
                }
            }
            all = rows[r][0].state == 2 && rows[r][1].state == 2 && rows[r][2].state == 2 && rows[r][3].state == 2 &&
                  rows[r][4].state == 2;
            if (r == 0 && all)
                return other;
        }
    } else {
        do {
            for (p = rows[r]; p < rows[r] + 5; p++) {
                if (p->state != 1)
                    continue;
                if (p->x == x && p->z == z) {
                    p->mesh = m;
                    p->height = pos.vy;
                    if (VIEW(world_find_ground, int (*)(WorldMesh *, SVECTOR *, void *, short *, WorldTriangle **, short *, int))(m, &p->local, threads, &p->height, &p->triangle, &p->type, (unsigned char)model))
                        p->state = 2;
                    else
                        p->state = 3;
                } else if (!other) {
                    other = p;
                }
            }
            all = rows[r][0].state == 2 && rows[r][1].state == 2 && rows[r][2].state == 2 && rows[r][3].state == 2 &&
                  rows[r][4].state == 2;
            if (r == 0 && all)
                return other;
        } while (++r < 8);
    }
    return other;
}
#else
INCLUDE_ASM("asm/overlay/world/nonmatchings/world", world_probe_mesh);
#endif

/* Places a row of five probes: v turned by angle (and moved by the translation set), then that d off either way in x and in z. */
void world_place_probes(WorldProbe *row, SVECTOR *v, SVECTOR *angle, int d)
{
    MATRIX m;
    VECTOR p;

    RotMatrix(angle, &m);
    SetRotMatrix(&m);
    gte_ldv0(v);
    gte_rt();
    gte_stlvnl(&p);
    row[0].pos = p;
    world_mesh_of(&row[0].pos, &row[0].local, &row[0].x, &row[0].z);
    row[0].state = 1;
    row[0].height = 0;
    row[0].triangle = 0;
    row[0].direction = angle->vy;
    row[1].pos = p;
    row[1].pos.vx -= d;
    world_mesh_of(&row[1].pos, &row[1].local, &row[1].x, &row[1].z);
    row[1].state = 1;
    row[1].height = 0;
    row[1].triangle = 0;
    row[1].direction = angle->vy;
    row[2].pos = p;
    row[2].pos.vx += d;
    world_mesh_of(&row[2].pos, &row[2].local, &row[2].x, &row[2].z);
    row[2].state = 1;
    row[2].height = 0;
    row[2].triangle = 0;
    row[2].direction = angle->vy;
    row[3].pos = p;
    row[3].pos.vz -= d;
    world_mesh_of(&row[3].pos, &row[3].local, &row[3].x, &row[3].z);
    row[3].state = 1;
    row[3].height = 0;
    row[3].triangle = 0;
    row[3].direction = angle->vy;
    row[4].pos = p;
    row[4].pos.vz += d;
    world_mesh_of(&row[4].pos, &row[4].local, &row[4].x, &row[4].z);
    row[4].state = 1;
    row[4].height = 0;
    row[4].triangle = 0;
    row[4].direction = angle->vy;
}

#ifdef NON_MATCHING
/* NON_MATCHING: register allocation (s0/s1 and s6/s7 swapped throughout); the "mark the probes of this
 * mesh" loop (GCC merges the two pointers the game keeps) and the block order of the other set's loop. */
/* whether a row of five probes all found the ground */
#define ROW_FOUND(r) \
    ((r)[0].state == 2 && (r)[1].state == 2 && (r)[2].state == 2 && (r)[3].state == 2 && (r)[4].state == 2)
/* a row's middle probe gives the player's ground */
#define SET_GROUND(r) \
    { \
        D_800E56FC = (r)[0].pos; \
        D_800E56FC.vy = (r)[0].height; \
        ground = &D_800E56FC; \
        world_player_set_ground_type((r)[0].type); \
        world_move_player(&D_800E56FC); \
        if (D_80109D54) { \
            D_80109D54 = 0; \
            world_path_start((r)[0].mesh, (r)[0].triangle); \
        } \
        D_80109D5C = (r)[0].mesh; \
        D_80109D60 = (r)[0].triangle; \
        D_800BD140 = (r)[0].triangle; \
        world_entity_ease_turn((r)[0].direction); \
    }
/* Draws the terrain: first the meshes under the probes (8 rows of five fanned out from the player toward d, this
 * frame's set, or every 8 frames the other, which find the player's ground on the way), then the unpacked meshes in
 * sight round the player. Each mesh is turned and moved into place, curved, projected and its triangles linked. */
void world_draw_terrain(VECTOR *cam, VECTOR *before, VECTOR *after, short yaw)
{
    WorldProbe probes[16][5];
    WorldProbe *found[10];
    SVECTOR d, angle, corner, local, flocal;
    VECTOR focus;
    MATRIX m;
    int shown[5][5];
    short mx, mz, fx, fz, dx, dz;
    WorldProbe(*row)[5];
    WorldProbe **p, **end, **q, *o, *pr;
    WorldMesh *mesh, *prev, *head = 0, *tail = 0;
    VECTOR *ground = 0;
    int dist, shift, step;

    D_80109D58 = 0;
    d.vy = 0;
    dist = after->vx - cam->vx;
    if (dist < -0x24000)
        dist += 0x48000;
    else if (dist > 0x23FFF)
        dist -= 0x48000;
    d.vx = dist;
    dist = after->vz - cam->vz;
    if (dist < -0x1C000)
        dist += 0x38000;
    else if (dist > 0x1BFFF)
        dist -= 0x38000;
    d.vz = dist;
    TransMatrix(&m, cam);
    angle.vz = 0;
    angle.vx = 0;
    world_mesh_of(before, &local, &mx, &mz);
    world_move_focus(before, 0);
    world_get_focus(&focus);
    world_mesh_of(&focus, &flocal, &fx, &fz);
    if (fx - mx >= 19)
        fx -= 36;
    else if (fx - mx < -18)
        fx += 36;
    if (fz - mz >= 15)
        fz -= 28;
    else if (fz - mz < -14)
        fz += 28;
    if (fx > mx)
        flocal.vx += 0x2000;
    else if (fx < mx)
        flocal.vx -= 0x2000;
    if (fz > mz)
        flocal.vz += 0x2000;
    else if (fz < mz)
        flocal.vz -= 0x2000;
    angle.vy = 0;
    SetTransMatrix(&m);
    dist = 200;
    if (world_player_model() == 5)
        dist = 350;
    shift = 0;
    if (D_80109D64 == 1 || D_80109D6C)
        shift = 1;
    step = (0x500 << shift) >> 3;
    for (row = probes; row < probes + 8; row++) {
        world_place_probes(*row, &d, &angle, dist);
        angle.vy += step;
    }
    angle.vy = 0;
    for (row = probes + 8; row < probes + 16; row++) {
        world_place_probes(*row, &d, &angle, dist);
        angle.vy -= step;
    }

    found[0] = probes[0];
    end = found + 1;
    for (p = found; p < end;) {
        fx = (*p)->x;
        fz = (*p)->z;
        if (p == found)
            world_player_set_loaded();
        p++;
        prev = 0;
        for (mesh = D_80109D3C; mesh; mesh = mesh->next) {
            if (mesh->x == fx && mesh->z == fz)
                break;
            prev = mesh;
        }
        if (!mesh) {
            world_player_clear_loaded();
            goto rest;
        }
        if (prev)
            prev->next = mesh->next;
        else
            D_80109D3C = mesh->next;
        mesh->next = 0;
        if (!head)
            head = tail = mesh;
        if (!tail)
            world_error(17);
        tail->next = mesh;
        tail = mesh;
        world_mesh_offset(mesh, mx, mz, &dx, &dz);
        corner.vx = (dx << 13) - flocal.vx;
        corner.vy = -flocal.vy;
        corner.vz = (dz << 13) - flocal.vz;
        world_mesh_matrix(&corner);
        world_curve((unsigned int *)mesh->vertices, world_get_curve());
        ReadRotMatrix(&m);
        if (p == found + 1)
            world_spot_sway(mx, mz);
        o = VIEW(world_probe_mesh, WorldProbe * (*)(WorldMesh *, WorldProbe (*rows)[5], short, short))(mesh, probes + D_800E570C * 8, fx, fz);
        if (o) {
            for (q = p; q < end; q++)
                if (*(int *)&(*q)->x == *(int *)&o->x)
                    break;
            if (q >= end) {
                if (end < found + 10)
                    *end++ = o;
                else
                    world_error(20);
            }
        }
        o = VIEW(world_probe_mesh, WorldProbe * (*)(WorldMesh *, WorldProbe (*rows)[5], short, short))(mesh, D_800E570C ? probes : probes + 8, fx, fz);
        if (o) {
            for (q = p; q < end; q++)
                if (*(int *)&(*q)->x == *(int *)&o->x)
                    break;
            if (q >= end) {
                if (end < found + 10)
                    *end++ = o;
                else
                    world_error(21);
            }
        }
        for (row = probes; row < probes + 16; row++)
            for (pr = *row; pr < *row + 5; pr++)
                if (pr->x == fx && pr->z == fz && pr->state == 1)
                    pr->state = 4;
        SetRotMatrix(&m);
        world_mesh_ground_entities(mesh);
        world_mesh_matrix(&corner);
        world_project();
        world_build_triangles(mesh->triangles, mesh->triangles + mesh->triangle_count, (unsigned char *)mesh->normals,
                     (POLY_GT3 *)VIEW(world_alloc_packets, void * (*)(short))(mesh->triangle_count));
    }

    for (row = probes + D_800E570C * 8; row < probes + D_800E570C * 8 + 8; row++)
        if (ROW_FOUND(*row))
            break;
    if (row < probes + D_800E570C * 8 + 8) {
        SET_GROUND(*row);
    } else if (D_800E5710 >= 8) {
        for (row = D_800E570C ? probes : probes + 8; row < (D_800E570C ? probes : probes + 8) + 8; row++)
            if (ROW_FOUND(*row))
                break;
        if (row < (D_800E570C ? probes : probes + 8) + 8) {
            SET_GROUND(*row);
            D_800E5710 = 0;
            D_800E570C = !D_800E570C;
        }
    }
    D_80109D58 = 1;
    if (ground) {
        if (D_80109D64)
            D_80109D64 = 0;
    } else if (D_80109D64 == 2) {
        D_80109D64 = 1;
    }
    D_80109D6C -= D_80109D6C > 0;

rest:
    if (!ground) {
        world_player_undo_move();
        if (world_player_ground_type() == 14)
            D_80109D6C = 5;
    }
    D_800E5710++;
    world_mesh_of(before, &local, &fx, &fz);
    world_cull_meshes(before, yaw, shown);
    prev = 0;
    for (mesh = D_80109D3C; mesh;) {
        if (world_mesh_offset(mesh, fx, fz, &dx, &dz) && shown[dz + 2][dx + 2]) {
            corner.vx = (dx << 13) - flocal.vx;
            corner.vy = -flocal.vy;
            corner.vz = (dz << 13) - flocal.vz;
            world_mesh_matrix(&corner);
            world_curve((unsigned int *)mesh->vertices, world_get_curve());
            world_mesh_ground_entities(mesh);
            world_mesh_matrix(&corner);
            world_project();
            world_build_triangles(mesh->triangles, mesh->triangles + mesh->triangle_count, (unsigned char *)mesh->normals,
                         (POLY_GT3 *)VIEW(world_alloc_packets, void * (*)(short))(mesh->triangle_count));
            if (prev)
                prev->next = mesh->next;
            else
                D_80109D3C = mesh->next;
            mesh->next = 0;
            if (!head)
                head = tail = mesh;
            if (!tail)
                world_error(19);
            tail->next = mesh;
            tail = mesh;
            if (prev)
                mesh = prev->next;
            else
                mesh = D_80109D3C;
        } else {
            prev = mesh;
            mesh = mesh->next;
        }
    }
    /* the meshes drawn go to the front: the ones out of sight are reused first */
    if (head && tail) {
        tail->next = D_80109D3C;
        D_80109D3C = head;
    }
}
#else
INCLUDE_ASM("asm/overlay/world/nonmatchings/world", world_draw_terrain);
#endif

int world_get_wide_probes(void)
{
    return D_80109D6C;
}

void world_set_wide_probes(int v)
{
    D_80109D6C = v;
}

void world_terrain_nothing(void)
{
}

void world_init_terrain(void)
{
    world_reset_block_slots();
    world_init_mesh_jobs();
    world_init_meshes();
    D_80109D54 = 0;
    D_80109D58 = 0;
    D_80109D5C = 0;
    D_80109D60 = 0;
    D_800E5828 = 1;
    D_80109D64 = 0;
    D_80109D68 = 0;
    D_80109D6C = 0;
}

void world_stop_streaming(void)
{
    world_cancel_read();
}

/* Gives up the read in flight once it has taken too long: its slot goes back to the free ones. */
void world_cancel_read(void)
{
    WorldBlock *s, *prev;

    D_800E5828 = 0;
    if (D_800E5820 < 0 || D_800E5814 < D_8011650C * 5)
        return;
    cd_cancel();
    prev = 0;
    for (s = D_800E5768; s && s != &D_800E5718[D_800E5820]; s = s->next)
        prev = s;
    if (!s)
        world_error(13);
    if (prev)
        prev->next = s->next;
    else
        D_800E5768 = s->next;
    s->next = D_800E5760;
    D_800E5760 = s;
    D_800E5814 = 0;
    D_800E5820 = -1;
}

void world_streaming_on(void)
{
    D_800E5828 = 1;
}

int world_streaming(void)
{
    return D_800E5828;
}

/* The terrain's frame: streams the blocks and meshes round the player (and a mesh ahead, by the yaw), then draws. */
void world_terrain_frame(yaw, draw)
short yaw;
int draw;
{
    VECTOR before, after, v;
    SVECTOR ahead;
    VECTOR p;
    short mx, mz;
    int reading, n;

    world_select_player();
    world_player_get_pos(&before);
    world_player_get_prev(&v);
    if (D_800E5828) {
        ahead.vy = 0;
        ahead.vx = 0;
        ahead.vz = -0x2000;
        world_turn_y(&ahead, -yaw);
        p.vx = ahead.vx + before.vx;
        p.vy = before.vy;
        p.vz = ahead.vz + before.vz;
        if (p.vx < 0)
            p.vx += 0x48000;
        else if (p.vx > 0x47FFF)
            p.vx -= 0x48000;
        if (p.vz < 0)
            p.vz += 0x38000;
        else if (p.vz > 0x37FFF)
            p.vz -= 0x38000;
        world_want_blocks(&p);
        world_want_meshes(&before, yaw);
        world_mesh_of(&p, 0, &mx, &mz);
        world_read_nearest(mx, mz);
        world_poll_read();
        world_unpack_meshes();
        reading = D_800E5818;
        n = world_count_reading() >= 3 ? D_800E5818 + 1 : 0;
        D_800E5818 = n;
        if (reading < 300) {
            if (n >= 300)
                world_set_blink(1);
        } else if (!n) {
            world_set_blink(4);
        }
    }
    if (world_boarding() == 2)
        world_set_camera_offset(0);
    else if (D_80109D64 == 1)
        world_set_camera_offset(D_80109D68);
    world_player_get_pos(&after);
    D_800BD134 = 0x157C;
    D_800BD138 = world_get_map() == 2 ? 0x3E80 : 0;
    if (draw)
        world_draw_terrain(&v, &before, &after, yaw);
    if (world_no_hold())
        world_terrain_nothing();
}

void world_want_ground_event(void)
{
    D_80109D54 = 1;
}

int world_ground_probed(void)
{
    return D_80109D58;
}

/* whether the mesh at (x, z) is unpacked */
int world_mesh_unpacked(short x, short z)
{
    WorldMesh *m;

    for (m = D_80109D3C; m; m = m->next)
        if (m->x == x && m->z == z)
            break;
    return m != 0;
}

#ifdef NON_MATCHING
/* NON_MATCHING: the game recomputes (j * 2 + i) * 8 each time and shares the store of the last two kinds;
 * GCC strength-reduces it. */
/* Reads the 2 by 2 blocks round the player at once into slots 0-3 (map_stage's swaps on map 0 have their own). */
void world_load_blocks_now(void)
{
    VECTOR pos;
    int x, z, kind, b, i, j;
    WorldBlock *s;

    world_player_get_pos(&pos);
    x = (pos.vx - 0x4000) >> 15;
    z = (pos.vz - 0x4000) >> 15;
    kind = world_get_map();
    if (kind == 2) {
        x -= 3;
        z -= 2;
    }
    if (x < 0)
        x += D_800C6670[kind];
    if (z < 0)
        z += D_800C6674[kind];
    b = D_800C6670[kind] * z + x;
    if (!kind) {
        if (D_800E5824 >= 1 && x >= 4 && x < 6 && z >= 4 && z < 6)
            b = (z - 4) * 2 + x + 0x3B;
        if (D_800E5824 >= 2 && x >= 4 && x < 7 && z >= 3 && z < 5)
            b = (z - 3) * 3 + x + 0x3F;
        if (D_800E5824 >= 3 && x >= 5 && x < 7 && z >= 5)
            b = z * 2 + x + 0x3A;
        if (D_800E5824 >= 4 && x >= 1 && x < 4 && z >= 4 && z < 6)
            b = (z - 4) * 3 + x + 0x4C;
    }
    cd_read(D_800C74A4[kind].lba + b * 92, 0x2E000, D_800E5714, 0);
    while (cd_step())
        ;
    D_800E5760 = &D_800E5718[4];
    D_800E5764 = &D_800E5718[0];
    D_800E5718[3].next = 0;
    for (j = 0; j < 2; j++) {
        for (i = 0; i < 2; i++) {
            s = &D_800E5718[j * 2 + i];
            if (kind == 2)
                s->block = ((z + j) % 4 + 2) * 9 + (x + i) % 3 + 3;
            else if (kind == 3)
                s->block = ((z + j) & 1) * 9 + ((x + i) & 1);
            else
                s->block = (z + j) % 7 * 9 + (x + i) % 9;
        }
    }
}
#else
INCLUDE_ASM("asm/overlay/world/nonmatchings/world", world_load_blocks_now);
#endif

/* Drops every request and read, and frees the slots from n on; returns the memory from slot n (for other use). */
unsigned char *world_free_slots_from(short n)
{
    WorldBlock *s, *prev, *p;

    if (D_800E5828)
        world_error(14);
    s = 0;
    for (p = D_800E5810; p; p = p->next)
        s = p;
    if (s) {
        s->next = D_800E580C;
        D_800E580C = D_800E5810;
        D_800E5810 = 0;
    }
    prev = 0;
    for (s = D_800E5768; s; s = s->next)
        prev = s;
    if (prev) {
        prev->next = D_800E5760;
        D_800E5760 = D_800E5768;
        D_800E5768 = 0;
    }
    prev = 0;
    for (s = D_800E5764; s;) {
        if (s >= &D_800E5718[n]) {
            if (prev)
                prev->next = s->next;
            else
                D_800E5764 = s->next;
            s->next = D_800E5760;
            D_800E5760 = s;
            if (prev)
                s = prev->next;
            else
                s = D_800E5764;
        } else {
            prev = s;
            s = s->next;
        }
    }
    return D_800E5714 + n * 23 * 2048;
}

void world_on_lost_ground(int n)
{
    D_80109D64 = 2;
    D_80109D68 = n;
}

/* map_stage: which of the swapped blocks the world shows */
void world_set_map_stage(int stage)
{
    D_800E5824 = stage;
}

/* the sum of the player's triangle's corner normals */
void world_ground_normal(VECTOR *sum)
{
    SVECTOR *a = &D_80109D5C->normals[D_80109D60->corner[0]];
    SVECTOR *b = &D_80109D5C->normals[D_80109D60->corner[1]];
    SVECTOR *c = &D_80109D5C->normals[D_80109D60->corner[2]];

    sum->vx = a->vx + b->vx + c->vx;
    sum->vy = a->vy + b->vy + c->vy;
    sum->vz = a->vz + b->vz + c->vz;
}

#ifdef NON_MATCHING
/* NON_MATCHING: the game's free-list loop has no counter (an offset only, bgez); GCC 2.6.3 keeps the int
 * counter in every form tried. */
void world_init_entities(WorldPlace *places)
{
    int i;

    for (i = 14; i >= 0; i--)
        D_80109F34[i].next = &D_80109F34[i + 1];
    D_80109F34[15].next = 0;
    D_8010AD34 = D_80109F34;
    D_8010AD40 = 0;
    D_8010AD3C = 0;
    D_8010AD38 = 0;
    world_clear_entity(&D_80109D74);
    world_clear_entity(&D_80109E54);
    D_80109E54.model = 9;
    D_80109D74.next = 0;
    D_80109E54.next = 0;
    world_set_held_pose(0, 0, 0);
    D_8010AD50 = places;
    D_8010AD58 = 0;
    D_8010AD54 = 0;
    D_8010AD64 = 0;
    D_8010AD60 = 0;
    D_8010AD5C = 0;
}
#else
INCLUDE_ASM("asm/overlay/world/nonmatchings/world", world_init_entities);
#endif

/* A new entity from the free list, first in the list and current. */
WorldEntity *world_new_entity(void)
{
    WorldEntity *e = D_8010AD34;

    if (!e)
        world_error(50);
    D_8010AD34 = e->next;
    e->next = D_8010AD38;
    D_8010AD3C = e;
    D_8010AD38 = e;
    world_clear_entity(e);
    return e;
}

/* the player */

void world_reset_entity_modes(void)
{
    WorldEntity *e;

    for (e = D_8010AD38; e; e = e->next)
        e->last_mode = -1;
}

/* Clears entity e but its link (x5E's -1 is cleared too). */
void world_clear_entity(WorldEntity *e)
{
    int *p;

    e->last_mode = -1;
    for (p = (int *)&e->link; p < (int *)(e + 1); p++)
        *p = 0;
}

void world_free_entity(WorldEntity *e)
{
    world_unlink_entity(e);
    e->next = D_8010AD34;
    D_8010AD34 = e;
}

/* Takes entity e off the list and out of every link to it. */
void world_unlink_entity(WorldEntity *e)
{
    WorldEntity *p, *prev;
    Figure *model;

    if (e == D_8010AD3C)
        D_8010AD3C = 0;
    if (e == D_8010AD40)
        D_8010AD40 = 0;
    for (p = D_8010AD38; p; p = p->next) {
        if (p->link == e)
            p->link = 0;
        if (p->rider == e)
            p->rider = 0;
    }
    prev = 0;
    for (p = D_8010AD38; p && p != e; p = p->next)
        prev = p;
    if (p) {
        if (prev)
            prev->next = p->next;
        else
            D_8010AD38 = p->next;
    }
    if (p)
        p->next = 0;
    model = world_find_model(e->model);
    if (model && model->x01 == 12) {
        world_figure_parts_on(model);
        e->last_mode = -1;
    }
}

/* Puts e back on the list unless it's linked already. */
void world_link_entity(WorldEntity *e)
{
    if (e && !e->next) {
        e->next = D_8010AD38;
        D_8010AD38 = e;
    }
}

/* whether some entity has a model of WM3.BSZ's (32 on) */
int world_any_wm3_model(void)
{
    WorldEntity *e;

    for (e = D_8010AD38; e && e->model < 32; e = e->next)
        ;
    return e != 0;
}

/* The player boards the current entity, which becomes the player. */
void world_board(void)
{
    WorldEntity *player = D_8010AD40;

    if (player && D_8010AD3C && !D_8010AD3C->rider) {
        world_unlink_entity(player);
        D_8010AD3C->rider = player;
        D_8010AD40 = D_8010AD3C;
    }
}

/* The player's rider gets off where it is and becomes the player. */
void world_player_get_off(void)
{
    WorldEntity *rider, *old;

    if (!D_8010AD40 || !(rider = D_8010AD40->rider))
        return;
    world_link_entity(rider);
    rider->link = D_8010AD40;
    rider->pos = D_8010AD40->pos;
    rider->prev = D_8010AD40->prev;
    rider->dir_goal = D_8010AD40->dir_goal;
    rider->move_dir = D_8010AD40->move_dir;
    rider->dir = D_8010AD40->dir;
    rider->dir_add = D_8010AD40->dir_add;
    rider->flags |= 2;
    old = D_8010AD40;
    D_8010AD40 = rider;
    old->rider = 0;
}

/* The current entity's rider gets off where it is and becomes current. */
void world_current_get_off(void)
{
    WorldEntity *rider, *old;

    if (!D_8010AD3C || !(rider = D_8010AD3C->rider))
        return;
    world_link_entity(rider);
    rider->link = D_8010AD3C;
    rider->pos = D_8010AD3C->pos;
    rider->prev = D_8010AD3C->prev;
    rider->dir_goal = D_8010AD3C->dir_goal;
    rider->move_dir = D_8010AD3C->move_dir;
    rider->dir = D_8010AD3C->dir;
    rider->dir_add = D_8010AD3C->dir_add;
    rider->flags |= 2;
    old = D_8010AD3C;
    D_8010AD3C = rider;
    old->rider = 0;
}

/* the player */

int world_current_has_rider(void)
{
    if (!D_8010AD3C)
        return 0;
    return D_8010AD3C->rider != 0;
}

void world_free_player(void)
{
    if (D_8010AD40)
        world_free_entity(D_8010AD40);
}

void world_free_current(void)
{
    if (D_8010AD3C)
        world_free_entity(D_8010AD3C);
}

/* Frees the player's rider. */
void world_free_player_rider(void)
{
    if (D_8010AD40 && D_8010AD40->rider) {
        world_free_entity(D_8010AD40->rider);
        D_8010AD40->rider = 0;
    }
}

/* Frees the current entity's rider. */
void world_free_current_rider(void)
{
    if (D_8010AD3C && D_8010AD3C->rider) {
        world_free_entity(D_8010AD3C->rider);
        D_8010AD3C->rider = 0;
    }
}

/* Stops every entity's script threads running (id, fn). */
void world_forget_mesh_grounds(short id, short fn)
{
    WorldEntity *e;
    GroundCache *t;

    for (e = D_8010AD38; e; e = e->next)
        for (t = e->grounds; t < e->grounds + 6; t++)
            if (t->x == id && t->z == fn)
                t->tri = 0;
}

/* the player */

void world_select_player(void)
{
    if (D_8010AD40)
        D_8010AD3C = D_8010AD40;
}

/* the player */

void world_set_player(void)
{
    if (D_8010AD3C)
        D_8010AD40 = D_8010AD3C;
}

/* the player */

void *world_player_grounds(void)
{
    void *threads = 0;

    if (D_8010AD40)
        threads = D_8010AD40->grounds;
    return threads;
}

/* the player */

int world_current_model(void)
{
    int model = 0;

    if (D_8010AD3C)
        model = D_8010AD3C->model;
    return model;
}

/* the player */

int world_player_model(void)
{
    int model = 0;

    if (D_8010AD40)
        model = D_8010AD40->model;
    return model;
}

/* the player */

/* Old-style: world_fx_frame calls it with an argument it never reads. */
WorldEntity *world_current()
{
    return D_8010AD3C;
}

/* whether the player's model is one of the mask's */
int world_player_model_in(int mask)
{
    if (D_8010AD40 && D_8010AD40->model < 32)
        return mask >> D_8010AD40->model & 1;
    return 0;
}

/* the player */

int world_current_model_in(int mask)
{
    if (D_8010AD3C && D_8010AD3C->model < 32)
        return mask >> D_8010AD3C->model & 1;
    return 0;
}

int world_bit(int bits, unsigned char n)
{
    return n < 32 ? (bits >> n) & 1 : 0;
}

int world_player_on_chocobo(void)
{
    WorldEntity *e = D_8010AD40;
    int r;

    if (e) {
        r = 0;
        if (e->model == 4 || e->model == 19 || (e->model >= 41 && e->model <= 42))
            r = 1;
    } else
        r = 0;
    return r;
}

int world_entity_on_chocobo(void)
{
    WorldEntity *e = D_8010AD3C;
    int r;

    if (e) {
        r = 0;
        if (e->model == 4 || e->model == 19 || (e->model >= 41 && e->model <= 42))
            r = 1;
    } else
        r = 0;
    return r;
}

int world_model_is_chocobo(unsigned char model)
{
    int r = 0;

    if (model == 4 || model == 19 || (model >= 41 && model <= 42))
        r = 1;
    return r;
}

/* Sets the current entity's model and its shadow's texture rectangle; 5, 13 and 28 cast none of their own. */
void world_entity_set_model(int model)
{
    RECT uv;

    if (!D_8010AD3C)
        return;
    D_8010AD3C->model = model;
    switch (model) {
    case 3:
        if (!world_container_flag())
            D_8010AD3C->rider = &D_80109E54;
        uv.x = 24;
        uv.y = 72;
        uv.w = 14;
        uv.h = 31;
        break;
    case 10:
        uv.x = 0x90;
        uv.y = 0;
        uv.w = 15;
        uv.h = 15;
        D_8010AD3C->unk58 = 0x80;
        break;
    case 11:
        uv.x = 0;
        uv.y = 56;
        uv.w = 23;
        uv.h = 47;
        D_8010AD3C->unk58 = 0x20;
        break;
    case 4:
        world_tint_model(4, 0);
    default:
        uv.x = 24;
        uv.y = 56;
        uv.w = 15;
        uv.h = 15;
        D_8010AD3C->unk58 = 0x20;
        break;
    case 5:
    case 13:
    case 28:
        break;
    }
    world_shadow_init(D_8010AD3C->shadow, &uv);
    world_place_restore(D_8010AD3C);
}

void world_entity_set_dir(short dir)
{
    if (D_8010AD3C) {
        D_8010AD3C->dir_goal = dir;
        D_8010AD3C->move_dir = dir;
        D_8010AD3C->dir_add = 0;
    }
}

void world_player_set_dir(int dir)
{
    if (D_8010AD40) {
        D_8010AD40->dir_goal = dir;
        D_8010AD40->move_dir = dir;
        D_8010AD40->dir_add = 0;
    }
}

void world_entity_aim(short dir)
{
    if (D_8010AD3C) {
        D_8010AD3C->dir_goal = dir;
        D_8010AD3C->move_dir = dir;
    }
}

void world_entity_face(short dir)
{
    if (D_8010AD3C) {
        D_8010AD3C->dir_goal = dir;
        D_8010AD3C->dir = dir;
        D_8010AD3C->move_dir = dir;
        D_8010AD3C->dir_add = 0;
    }
}

/* Turns e toward dir by the shorter way round, eased (7/8 of the old in mode 1, else 3/4). */
void world_turn_toward(WorldEntity *e, short dir)
{
    short cw, d, ccw;
    int v;

    if (!e)
        return;
    if (dir < 0)
        dir += 0x1000;
    d = e->dir - dir > 0 ? e->dir - dir : dir - e->dir;
    cw = abs(e->dir - dir + 0x1000);
    ccw = e->dir - dir - 0x1000 > 0 ? e->dir - dir - 0x1000 : 0x1000 - (e->dir - dir);
    if (d > cw) {
        if (ccw < cw)
            dir += 0x1000;
        else
            dir -= 0x1000;
    } else if (d > ccw)
        dir += 0x1000;
    if (D_8011650C == 1)
        v = (unsigned int)(e->dir * 7 + dir) >> 3;
    else
        v = (unsigned int)(e->dir * 3 + dir) >> 2;
    e->dir = v;
    if ((short)v < 0)
        e->dir = v + 0x1000;
    else if ((short)v >= 0x1000)
        e->dir = v - 0x1000;
}

void world_entity_turn_toward(short dir)
{
    world_turn_toward(D_8010AD3C, dir);
}

void world_player_turn_toward(short dir)
{
    world_turn_toward(D_8010AD40, dir);
}

/* Eases the current entity's added turn toward add, slower while it moves (flag 1). */
void world_entity_ease_turn(short add)
{
    WorldEntity *e;
    int v;

    if (D_8010AD3C) {
        e = D_8010AD3C;
        if (D_8011650C == 1) {
            if (e->flags & 1)
                v = (unsigned int)(e->dir_add * 15 + add) >> 4;
            else
                v = (unsigned int)(e->dir_add * 3 + add) >> 2;
        } else {
            if (e->flags & 1)
                v = (unsigned int)(e->dir_add * 7 + add) >> 3;
            else
                v = (unsigned int)(e->dir_add + add) >> 1;
        }
        e->dir_add = v;
    }
}

int world_entity_facing(void)
{
    int r;

    if (D_8010AD3C)
        r = (short)(D_8010AD3C->dir + D_8010AD3C->dir_add);
    else
        r = 0;
    return r;
}

int world_player_facing(void)
{
    int r;

    if (D_8010AD40)
        r = (short)(D_8010AD40->dir + D_8010AD40->dir_add);
    else
        r = 0;
    return r;
}

void world_entity_add_y(int dy)
{
    if (D_8010AD3C)
        D_8010AD3C->pos.vy += dy;
}

int world_entity_moved(void)
{
    int r;

    if (D_8010AD3C)
        r = D_8010AD3C->flags & 1;
    else
        r = 0;
    return r;
}

int world_player_moved(void)
{
    int r;

    if (D_8010AD40)
        r = D_8010AD40->flags & 1;
    else
        r = 0;
    return r;
}

void world_player_set_hold(int on)
{
    if (!D_8010AD40)
        return;
    if (on)
        D_8010AD40->flags |= 0x80;
    else
        D_8010AD40->flags &= ~0x80;
}

int world_player_held(void)
{
    int r;

    if (D_8010AD40)
        r = D_8010AD40->flags >> 7;
    else
        r = 0;
    return r;
}

int world_player_ground_height(void)
{
    int r;

    if (D_8010AD40)
        r = D_8010AD40->height;
    else
        r = 0;
    return r;
}

/* Makes the first entity with this model the current one. */
int world_select_entity(int model)
{
    WorldEntity *e;

    for (e = D_8010AD38; e; e = e->next)
        if (e->model == model)
            break;
    if (e)
        D_8010AD3C = e;
    return e != 0;
}

void world_select_player_link(void)
{
    if (D_8010AD40 && D_8010AD40->link)
        D_8010AD3C = D_8010AD40->link;
}

/* Whether the current entity is another than the player and doesn't carry flag 0x10. */
int world_entity_other_active(void)
{
    WorldEntity *player = D_8010AD40;
    WorldEntity *e;
    int off;
    int r = 0;

    if (player && (e = D_8010AD3C) && player != e) {
        off = e->flags & 0x10;
        r = !off;
    }
    return r;
}

void world_player_set_model(int model)
{
    if (D_8010AD40)
        D_8010AD40->model = model;
}

void world_player_set_ground_type(int type)
{
    if (D_8010AD40)
        D_8010AD40->ground_type = type;
}

int world_player_ground_type(void)
{
    int r;

    if (D_8010AD40)
        r = D_8010AD40->ground_type & 0x1F;
    else
        r = 0;
    return r;
}

int world_player_region(void)
{
    int r;

    if (D_8010AD40)
        r = D_8010AD40->ground_type >> 9 & 0x1F;
    else
        r = 0;
    return r;
}

int world_player_on_chocobo_tracks(void)
{
    int r;

    if (D_8010AD40)
        r = D_8010AD40->ground_type >> 15 & 1;
    else
        r = 0;
    return r;
}

int world_player_ground_event(void)
{
    int r;

    if (D_8010AD40)
        r = D_8010AD40->ground_type >> 5 & 7;
    else
        r = 0;
    return r;
}

/* How far a model sits below the ground's height on this ground type; the chocobo (19) sinks into the river slowly. */
int world_model_sink(short ground, unsigned char model)
{
    int type = ground & 0x1F;
    int limit;

    switch (model) {
    case 13:
        return -0xF0;
    case 8:
        return -15;
    case 25:
        return 0;
    case 19:
        if ((type >= 3 && type <= 6) || type == 26) {
            if (D_8010AD40->flags & 1) {
                if (D_8010AD64 >= 0)
                    return D_8010AD64;
                D_8010AD64 += 20;
                if (D_8010AD64 > 0)
                    D_8010AD64 = 0;
            } else {
                limit = type == 4 || type == 6 ? -50 : -250;
                if (D_8010AD64 > limit)
                    D_8010AD64 -= 10;
                else if (D_8010AD64 < limit - 20)
                    D_8010AD64 = limit;
            }
            return D_8010AD64;
        }
        D_8010AD64 = 0;
        break;
    }
    return type == 1 || type == 25 ? -0xC0 : type == 4 || type == 7 ? -0x40 : 0;
}

/* Puts e at pos (wrapped round the world); its height from pos unless it keeps its own (flag 0x80). */
void world_entity_place(WorldEntity *e, VECTOR *pos)
{
    if (!pos || !e)
        return;
    world_wrap(pos);
    if (e->flags & 0x80) {
        e->pos.vx = pos->vx;
        e->pos.vz = pos->vz;
    } else {
        e->pos = *pos;
        e->pos.vy += world_model_sink(e->ground_type, e->model);
    }
    e->height = pos->vy;
    if (e->pos.vx != e->prev.vx || e->pos.vz != e->prev.vz)
        e->flags |= 1;
    else
        e->flags &= ~1;
}

void world_place_entity(VECTOR *pos)
{
    world_entity_place(D_8010AD3C, pos);
}

void world_place_player(VECTOR *pos)
{
    world_entity_place(D_8010AD40, pos);
}

void world_warp_player(VECTOR *pos)
{
    world_entity_place(D_8010AD40, pos);
    if (D_8010AD40)
        D_8010AD40->prev = D_8010AD40->pos;
}

#ifdef NON_MATCHING
/* NON_MATCHING: the snap test (the game keeps `up ^ 1` as xori, GCC folds it into beq up, 1) and the
 * step part loads prev before pos. */
/* Moves the player to pos, easing its height over steps: a climb starts at +-1 and doubles each frame it moves. */
void world_move_player(VECTOR *pos)
{
    int type = world_player_ground_type();
    WorldEntity *e;
    int up, step, dir, prev;

    world_entity_place(D_8010AD40, pos);
    if (type == 1 || type == 25)
        D_8010AD60 = 30;
    else if (type == 2 || type == 12)
        D_8010AD60 = 0;
    if (!(D_8010AD40->flags & 0x80) && D_8010AD60) {
        D_8010AD60 -= D_8010AD40->flags & 1;
        if (D_8010AD5C) {
            up = D_8010AD40->pos.vy > D_8010AD40->prev.vy;
            if (D_8010AD5C > 0 ? up ^ 1 : up) {
                D_8010AD5C = 0;
                D_8010AD40->pos.vy = D_8010AD40->prev.vy;
            } else if (D_8010AD40->flags & 1) {
                if (D_8010AD40->pos.vy > D_8010AD40->prev.vy) {
                    if (D_8010AD5C < D_8010AD40->pos.vy - D_8010AD40->prev.vy) {
                        D_8010AD40->pos.vy = D_8010AD40->prev.vy + D_8010AD5C;
                        D_8010AD5C *= 2;
                    } else
                        D_8010AD5C = 0;
                } else if (D_8010AD40->pos.vy - D_8010AD40->prev.vy < D_8010AD5C) {
                    D_8010AD40->pos.vy = D_8010AD40->prev.vy + D_8010AD5C;
                    D_8010AD5C *= 2;
                } else
                    D_8010AD5C = 0;
            } else
                D_8010AD40->pos.vy = D_8010AD40->prev.vy;
        } else {
            e = D_8010AD40;
            prev = e->prev.vy;
            step = e->pos.vy - prev;
            if (step < -50)
                dir = -1;
            else if (step <= 50)
                return;
            else
                dir = 1;
            e->pos.vy = prev;
            D_8010AD5C = dir;
        }
    } else {
        D_8010AD5C = 0;
        D_8010AD60 = 0;
    }
}
#else
INCLUDE_ASM("asm/overlay/world/nonmatchings/world", world_move_player);
#endif

void world_player_set_y(int y)
{
    if (D_8010AD40)
        D_8010AD40->pos.vy = y;
}

void world_player_set_y_kept(int y)
{
    if (D_8010AD40) {
        D_8010AD40->pos.vy = y;
        D_8010AD40->flags |= 4;
    }
}

void world_player_set_unk4E(int n)
{
    if (D_8010AD40)
        D_8010AD40->unk4E = n;
}

void world_entity_get_pos(VECTOR *out)
{
    if (out && D_8010AD3C)
        *out = D_8010AD3C->pos;
#ifdef NATIVE
    /* without the entity the game leaves *out as it was (the callers' locals unset); the PC gives the origin */
    else if (out)
        out->vx = out->vy = out->vz = 0;
#endif
}

void world_player_get_pos(VECTOR *out)
{
    if (out && D_8010AD40)
        *out = D_8010AD40->pos;
#ifdef NATIVE
    /* without the entity the game leaves *out as it was (the callers' locals unset); the PC gives the origin */
    else if (out)
        out->vx = out->vy = out->vz = 0;
#endif
}

void world_entity_get_prev(VECTOR *out)
{
    if (out && D_8010AD3C)
        *out = D_8010AD3C->prev;
#ifdef NATIVE
    /* without the entity the game leaves *out as it was (the callers' locals unset); the PC gives the origin */
    else if (out)
        out->vx = out->vy = out->vz = 0;
#endif
}

void world_player_get_prev(VECTOR *out)
{
    if (out && D_8010AD40)
        *out = D_8010AD40->prev;
#ifdef NATIVE
    /* without the entity the game leaves *out as it was (the callers' locals unset); the PC gives the origin */
    else if (out)
        out->vx = out->vy = out->vz = 0;
#endif
}

/* Puts the entity back where it was (its height too unless flag 4 holds it) and marks it still. */
void world_entity_undo_move(void)
{
    WorldEntity *e = D_8010AD3C;

    if (!e)
        return;
    if (e->flags & 4) {
        e->pos.vx = e->prev.vx;
        e->pos.vz = e->prev.vz;
    } else
        e->pos = e->prev;
    D_8010AD3C->flags &= ~1;
}

/* Puts the entity back where it was (its height too unless flag 4 holds it) and marks it still. */
void world_player_undo_move(void)
{
    WorldEntity *e = D_8010AD40;

    if (!e)
        return;
    if (e->flags & 4) {
        e->pos.vx = e->prev.vx;
        e->pos.vz = e->prev.vz;
    } else
        e->pos = e->prev;
    D_8010AD40->flags &= ~1;
}

void world_player_clear_loaded(void)
{
    if (D_8010AD40)
        D_8010AD40->flags &= ~2;
}

void world_entity_set_anim(int n)
{
    if (D_8010AD3C)
        D_8010AD3C->anim = n;
}

/* Whether b blocks a: 0 no, 1 their shapes overlap, 2 they overlap and a hasn't moved away since its last place. */
int world_entity_blocks(WorldEntity *a, WorldEntity *b)
{
    int dx, dz, dist;
    unsigned int col, row;
    int hit = 0;

    if (a && b && a != b && !(a->flags & 0x80) && !(b->flags & 0x80) && a->model < 26 && b->model < 26 &&
        !(b->model >= 21 && b->model <= 22) && b->model != 23) {
        dx = b->pos.vx - a->pos.vx;
        if (dx > 0x24000)
            dx -= 0x48000;
        else if (dx < -0x24000)
            dx += 0x48000;
        dz = b->pos.vz - a->pos.vz;
        if (dz > 0x1C000)
            dz -= 0x38000;
        else if (dz < -0x1C000)
            dz += 0x38000;
        if (abs(dx) < 0x400 && abs(dz) < 0x400) {
            col = (dx + 0x400) >> 8;
            row = (dz + 0x400) >> 8;
            dist = abs(dx) + abs(dz);
            if (col < 8 && row < 8) {
                hit = 0;
                if ((D_800C6678[a->model][row] >> col) & 1 || (D_800C6678[b->model][7 - row] >> (7 - col)) & 1)
                    hit = 1;
                if (hit) {
                    dx = b->pos.vx - a->prev.vx;
                    if (dx > 0x24000)
                        dx -= 0x48000;
                    else if (dx < -0x24000)
                        dx += 0x48000;
                    dz = b->pos.vz - a->prev.vz;
                    if (dz > 0x1C000)
                        dz -= 0x38000;
                    else if (dz < -0x1C000)
                        dz += 0x38000;
                    if (abs(dx) + abs(dz) <= dist)
                        hit = 2;
                }
            }
        }
    }
    return hit;
}

/* Finds the entity the current one runs into and links it; none if it's the submarine and world_get_map says no. */
WorldEntity *world_entity_find_block()
{
    int hit = 0;
    WorldEntity *e = 0;

    if (D_8010AD3C) {
        if (D_8010AD3C->model != 13 || world_get_map()) {
            for (e = D_8010AD38; e; e = e->next)
                if ((hit = world_entity_blocks(D_8010AD3C, e)))
                    break;
            if (e)
                D_8010AD3C->link = e;
        }
    }
    return hit < 2 ? e : 0;
}

WorldEntity *world_entity_collide(void)
{
    WorldEntity *e = world_entity_find_block(D_8010AD3C);

    if (e)
        world_entity_undo_move();
    return e;
}

WorldEntity *world_entity_link(void)
{
    WorldEntity *e = 0;

    if (D_8010AD3C)
        e = D_8010AD3C->link;
    return e;
}

void world_player_set_loaded(void)
{
    if (D_8010AD40)
        D_8010AD40->flags |= 2;
}

/* A mesh just unpacked: sets every entity on it but the player onto its ground. */
void world_mesh_ground_entities(WorldMesh *mesh)
{
    WorldEntity *e;
    SVECTOR at;
    short mx, mz;

    for (e = D_8010AD38; e; e = e->next) {
        if (e == D_8010AD40)
            continue;
        world_mesh_of(&e->pos, &at, &mx, &mz);
        if (mx != mesh->x || mz != mesh->z)
            continue;
        world_find_ground(mesh, &at, e->grounds, &e->height, 0, &e->ground_type, e->model);
        if (!(e->flags & 0x80))
            e->pos.vy = e->height + world_model_sink(e->ground_type, e->model);
        e->flags |= 2;
    }
    world_creature_ground(mesh);
    world_path_enter_mesh(mesh);
}

/* Moves the current entity by (dx, dz), wrapping round the world. */
void world_entity_move(int dx, int dz)
{
    if (!D_8010AD3C || (!dx && !dz))
        return;
    D_8010AD3C->pos.vx += dx;
    D_8010AD3C->pos.vz += dz;
    if (D_8010AD3C->pos.vx < 0)
        D_8010AD3C->pos.vx += 0x48000;
    if (D_8010AD3C->pos.vx >= 0x48000)
        D_8010AD3C->pos.vx -= 0x48000;
    if (D_8010AD3C->pos.vz < 0)
        D_8010AD3C->pos.vz += 0x38000;
    if (D_8010AD3C->pos.vz >= 0x38000)
        D_8010AD3C->pos.vz -= 0x38000;
    D_8010AD3C->flags |= 1;
}

void world_set_held_pose(int a, int b, int c)
{
    D_8010AD44 = a;
    D_8010AD48 = b;
    D_8010AD4C = c;
}

/* How far the world's curve drops a point (x, z from the focus) at the camera's height, in quarters. */
int world_curve_drop(int x, int z)
{
    SVECTOR v = {0, 0, 0, 0};
    int drop;
    int sxy;
    short sx;

    world_mesh_matrix(&v);
    v.vx = x;
    v.vy = 0;
    v.vz = z;
    gte_ldv0(&v);
    gte_rtps();
    gte_stszotz(&drop);
    gte_stsxy(&sxy);
    sx = sxy;
    drop -= world_get_curve();
    drop = drop > 0 ? (drop * drop >> 12) + (sx * sx >> 10) : 0;
    return drop >> 2;
}

/* Steps a state through 1-4 by the player's ground (11 and 4 the two kinds it waits on) and the counter at p, which
 * restarts at each change. */
int world_gait_step(unsigned char *p)
{
    int old = D_80109D70;
    int type = world_player_ground_type();

    switch (D_80109D70) {
    case 1:
        if (type == 11)
            D_80109D70 = 2;
        break;
    case 2:
        if (*p >= 6)
            D_80109D70 = 3;
        break;
    case 3:
        if (type != 4 && type != 11)
            D_80109D70 = 4;
        break;
    case 4:
        if (*p >= 6)
            D_80109D70 = 1;
        break;
    default:
        D_80109D70 = 1;
        break;
    }
    if (D_80109D70 != old)
        *p = 0;
    return D_80109D70;
}

#ifdef NON_MATCHING
/* NON_MATCHING: anim and dz swap registers, the anim < 0 path merges differently, and the game reloads
 * +0x58 before each of the frame-tick divisions. */
/* Places an entity's model for the frame: its animation (by its speed unless a script set one), its root at its
 * offset from the focus in quarters less the curve's drop, the model it carries with it, its shadow's offset. */
void world_entity_pose(WorldEntity *e)
{
    Figure *fig, *carried;
    Anim *a;
    VECTOR focus;
    SVECTOR rot;
    VECTOR v;
    int dist2, dx, dz, d, drop, frame;
    short anim;
    unsigned char t;
    int q;

    if (e->flags & 8)
        e->flags &= ~2;
    if (!e || !D_8010AD40 || !(e->flags & 2))
        return;
    fig = world_find_model(e->model);
    if (!fig) {
        e->flags &= ~2;
        return;
    }
    carried = 0;
    if (e->rider) {
        carried = world_find_model(e->rider->model);
        if (!carried) {
            e->rider->flags &= ~2;
            return;
        }
    }
    dist2 = 0;
    if (e->anim) {
        anim = e->anim;
        if (e->anim < 0)
            anim = 0;
    } else {
        dx = e->pos.vx - e->prev.vx > 0 ? e->pos.vx - e->prev.vx : e->prev.vx - e->pos.vx;
        if (dx > 0x23FFF)
            dx = 0x48000 - dx;
        d = e->pos.vz - e->prev.vz > 0 ? e->pos.vz - e->prev.vz : e->prev.vz - e->pos.vz;
        if (d > 0x1BFFF)
            d = 0x38000 - d;
        dist2 = dx * dx + d * d;
        anim = dist2 >= 100;
        if (e->model == 6) {
            e->unk58 = (e == D_8010AD40) << 5;
            if (dist2)
                anim = world_gait_step(&e->frame);
            else
                anim = 0;
        } else if (world_bit(0x2000, e->model))
            e->unk58 = dist2 > 0 ? 0x20 : 0;
    }
    fig->x01 = -1;
    if (anim >= fig->nanims)
        anim = fig->nanims - 1;
    a = (Anim *)(fig->anims + fig->base) + anim;
    if (e->frame >= a->nframes)
        e->frame = e->flags & 0x20 ? a->nframes - 1 : 0;
    dz = 0;
    dx = 0;
    rot.vz = 0;
    rot.vy = 0;
    rot.vx = 0;
    drop = 0;
    if ((e->flags & 0x80) && e == D_8010AD40) {
        fig->rx = D_8010AD44 - 0x40;
        fig->ry = 0;
        fig->rz = 0;
        fig->x = 0;
        fig->y = (e->pos.vy - D_80116508) / 4;
        fig->z = 0;
        rot.vy = D_8010AD48 + e->dir + e->dir_add;
        rot.vz = D_8010AD4C;
    } else {
        world_get_focus(&focus);
        dx = e->pos.vx - focus.vx;
        if (dx < -0x24000)
            dx += 0x48000;
        else if (dx > 0x23FFF)
            dx -= 0x48000;
        fig->x = dx / 4;
        dz = e->pos.vz - focus.vz;
        if (dz < -0x1C000)
            dz += 0x38000;
        else if (dz > 0x1BFFF)
            dz -= 0x38000;
        fig->z = dz / 4;
        if (e != D_8010AD40)
            drop = world_curve_drop(dx, dz);
        fig->y = (e->pos.vy - D_80116508 + e->lift - drop) / 4;
        fig->rx = 0xC0;
        fig->ry = (e->dir + e->dir_add) >> 4;
        fig->rz = 0;
    }
    if (carried) {
        carried->x = fig->x;
        carried->y = fig->y;
        carried->z = fig->z;
        carried->rx = fig->rx;
        carried->ry = fig->ry;
        carried->rz = fig->rz;
    }
    if (e->model == 6) {
        frame = e->frame;
        if (D_8010AD40->model == e->model && (D_8010AD40->flags & 1)) {
            world_ground_normal(&v);
            D_8010AD54 = (D_8010AD54 * 3 - world_atan2(v.vz, -v.vy)) >> 2;
            D_8010AD58 = (D_8010AD58 * 3 - world_atan2(v.vx, -v.vy)) >> 2;
        }
        rot.vx = D_8010AD54;
        rot.vz = D_8010AD58;
        world_draw_entity_model(fig, e, anim, frame, &rot);
    } else
        world_draw_entity_model(fig, e, anim, e->frame, &rot);
    if (carried) {
        if (e->model == 3) {
            if (e->rider)
                world_draw_entity_model(carried, 0, 0, e->rider->frame, &rot);
        } else
            world_draw_entity_model(carried, 0, anim ? 3 : 2, e->frame, &rot);
    }
    world_fx_entity(e, e->flags & 1);
    if (e->unk58 >> 4) {
        t = e->tick + D_8011650C;
        q = t / (e->unk58 >> 4);
        e->tick = t;
        t = e->tick % (e->unk58 >> 4);
        e->frame += q;
        e->tick = t;
    }
    if (e->model == 3) {
        if (e->flags & 0x80)
            e->unk58 = 0x20;
        else if (e->unk58)
            e->unk58++;
        if (dist2 >= 200 && e->rider) {
            if (++e->rider->frame >= ((Anim *)(carried->base + carried->anims))->nframes)
                e->rider->frame = 0;
        }
    } else if (e->model == 5) {
        if (e == D_8010AD40)
            e->unk58 = 0x20;
        else if (e->unk58)
            e->unk58++;
    }
    {
        POLY_FT4 *shadow = &e->shadow[world_frame_index()];

        rot.vz = 0;
        rot.vx = 0;
        if (e->model == 3) {
            rot.vx = -10;
            rot.vz = 0x50;
        } else if (e->model == 11)
            rot.vz = -0x168;
        world_turn_y(&rot, e->dir + e->dir_add + world_get_roll() * 4);
        shadow->pad1 = dx + rot.vx;
        e->ground = e->height - drop;
        shadow->pad2 = dz + rot.vz;
    }
}
#else
INCLUDE_ASM("asm/overlay/world/nonmatchings/world", world_entity_pose);
#endif

void world_get_tilt(SVECTOR *v)
{
    if (v) {
        v->vx = D_8010AD54;
        v->vy = 0;
        v->vz = D_8010AD58;
    }
}

/* Casts e's shadow: the leader (unless boarding, 0x5D 2-5) and the chocobos on the ground types in 0x311B6F05 (not
 * the player mid-climb), the Highwind (3) and model 11 anywhere. */
void world_entity_shadow(WorldEntity *e)
{
    if (!e || !D_8010AD40 || !(e->flags & 2))
        return;
    if ((((world_bit(7, e->model) && !(e->anim >= 2 && e->anim <= 5)) || world_model_is_chocobo(e->model)) &&
         !(e == D_8010AD40 && D_8010AD5C) && (0x311B6F05 >> (e->ground_type & 0x1F)) & 1) ||
        e->model == 3 || e->model == 11)
        world_draw_shadow(e);
}

/* Ends the frame for e: drops what it ran into once either moves, and keeps where it is. */
void world_entity_end_frame(WorldEntity *e)
{
    if (e->link && ((e->flags & 1) || (e->link->flags & 1)))
        e->link = 0;
    e->prev = e->pos;
}

void world_entities_end_frame(void)
{
    WorldEntity *e;

    for (e = D_8010AD38; e; e = e->next)
        world_entity_end_frame(e);
    for (e = D_8010AD38; e; e = e->next)
        e->flags &= ~7;
}

void world_entities_pose(void)
{
    WorldEntity *e;

    for (e = D_8010AD38; e; e = e->next)
        world_entity_pose(e);
    for (e = D_8010AD38; e; e = e->next)
        world_entity_shadow(e);
}

#ifdef NON_MATCHING
/* NON_MATCHING: the save_pos loop: the game reaches vy/vz through a stepped pointer and vx indexed, GCC
 * indexes all three. */
/* Starts the script machine on a container's scripts (the table, the code 0x400 bytes on). */
void world_script_init(WorldScriptKey *table)
{
    unsigned char *scratch = D_8010ADA4;
    int i;

    D_8010AD68 = table;
    D_8010AD6C = (unsigned short *)(table + 256);
    D_8010AD90 = D_8010AD70;
    D_8010AD94[0] = D_8009CBDC.banks.bytes;
    D_8010AD94[3] = scratch;
    D_8010AD94[2] = scratch;
    D_8010AD94[1] = scratch;
    D_8010ADE4 = 0;
    D_8010ADF0 = 0;
    D_8010ADEC = 0;
    D_8010ADE8 = 0;
    for (i = 63; i >= 0; i--)
        scratch[i] = 0;
    for (i = 0; i < 3; i++) {
        D_8010ADF4[i].vz = 0;
        D_8010ADF4[i].vy = 0;
        D_8010ADF4[i].vx = 0;
    }
    D_8010AE24[1] = 0;
    D_8010AE24[0] = 0;
    D_8010AE2C[1] = 0;
    D_8010AE2C[0] = 0;
    D_8010AE34.vz = 0;
    D_8010AE34.vy = 0;
    D_8010AE34.vx = 0;
}
#else
INCLUDE_ASM("asm/overlay/world/nonmatchings/world", world_script_init);
#endif

/* Starts the script with this key on the current entity at this priority, if it outranks the one running (3 also
 * replaces 3) or none runs; a running one is saved to go back to, and comes back if there's no such script. */
void world_script_start(int key, int prio)
{
    WorldScriptFrame *f;
    WorldScriptKey *k;
    int step;
    int saved = 0;

    if (!D_8010AD3C)
        return;
    if (D_8010AD3C->prio >= prio && !(D_8010AD3C->prio == prio && prio == 3) && D_8010AD3C->pc)
        return;
    if (D_8010AD3C->depth >= 4)
        world_error(0x41);
    if (D_8010AD3C->pc) {
        f = &D_8010AD3C->calls[D_8010AD3C->depth++];
        f->pc = D_8010AD3C->pc;
        f->wait = D_8010AD3C->wait;
        f->prio = D_8010AD3C->prio;
        saved = 1;
    }
    k = &D_8010AD68[128];
    for (step = 64; step; step >>= 1) {
        if (k->key == key)
            break;
        if (k->key < key)
            k += step;
        else
            k -= step;
    }
    if (k->key == key) {
        D_8010AD3C->pc = k->pc;
        D_8010AD3C->prio = prio;
    } else {
        D_8010AD3C->pc = 0;
        D_8010AD3C->prio = 0;
    }
    if (saved && !D_8010AD3C->pc) {
        f = &D_8010AD3C->calls[--D_8010AD3C->depth];
        D_8010AD3C->pc = f->pc;
        D_8010AD3C->wait = f->wait;
        D_8010AD3C->prio = f->prio;
    }
}

void world_player_set_no_scripts(int off)
{
    if (!D_8010AD40)
        return;
    if (off)
        D_8010AD40->flags |= 0x10;
    else
        D_8010AD40->flags &= ~0x10;
}

/* Runs function fn of the current entity, at priority fn - 2 (0-3). */
void world_script_call_self(int fn)
{
    int key, prio;

    if (!D_8010AD3C || (D_8010AD3C->flags & 0x10))
        return;
    prio = fn - 2;
    key = fn & 0xFF;
    if (prio < 0)
        prio = 0;
    if (prio >= 4)
        prio = 3;
    world_script_start(key, prio);
}

/* Runs function fn of the entity with this model, at priority fn - 2 (0-3). */
void world_script_call(int model, int fn)
{
    int key, prio;

    world_select_entity(model);
    if (!D_8010AD3C || (D_8010AD3C->flags & 0x10))
        return;
    prio = fn - 2;
    key = (model << 8 & 0x3F00) | 0x4000 | (fn & 0xFF);
    if (prio < 0)
        prio = 0;
    if (prio >= 4)
        prio = 3;
    world_script_start(key, prio);
}

/* Runs system script n on the system entity. */
void world_script_system(int n)
{
    int key, prio;

    D_8010AD3C = &D_80109D74;
    if (n == 1)
        D_8010ADEC = n;
    prio = n - 2;
    key = n & 0xFF;
    if (prio < 0)
        prio = 0;
    if (prio >= 4)
        prio = 3;
    world_script_start(key, prio);
}

/* Runs the script of the player's mesh for t (a + 5b) on the system entity. */
void world_script_mesh(a, b)
short a, b;
{
    short mx, mz;

    D_8010AD3C = &D_80109D74;
    world_mesh_of(&D_8010AD40->pos, 0, &mx, &mz);
    world_script_start(0x8000 | ((mz * 36 + mx) << 4 & 0x3FF0) | ((a + b * 5) & 0xF), 3);
}

/* Pops a value off the script stack: a pushed value, a variable (bit, byte or s16 of an area) or a special one. */
int world_script_pop(void)
{
    WorldScriptValue *top;
    unsigned int area;
    unsigned char *p;
    int v = 0;

    D_8010AD90--;
    if ((void *)D_8010AD90 <= (void *)&D_8010AD68)
        world_error(0x3E);
    top = D_8010AD90;
    area = top->type & 3;
    if (area < 3) {
        switch (top->type & ~3) {
        case 0x110:
            v = top->value;
            break;
        case 0x114:
            v = (D_8010AD94[area][top->value >> 3] >> (top->value & 7)) & 1;
            break;
        case 0x118:
            v = D_8010AD94[area][top->value];
            break;
        case 0x11C:
            p = D_8010AD94[area] + top->value;
            if ((int)p & 1)
                world_error(0x3F);
            v = *(short *)p;
            break;
        }
        return v;
    }
    switch (top->value) {
    case 0:
        v = D_8010AD3C->pos.vx >> 13;
        break;
    case 1:
        v = D_8010AD3C->pos.vz >> 13;
        break;
    case 2:
        v = D_8010AD3C->pos.vx & 0x1FFF;
        break;
    case 3:
        v = D_8010AD3C->pos.vz & 0x1FFF;
        break;
    case 4:
        v = (D_8010AD3C->dir_goal >> 4) & 0xFF;
        break;
    case 5:
        v = world_exit_kind();
        break;
    case 6:
        v = world_exit_key();
        break;
    case 7:
        v = world_get_view_setting();
        break;
    case 8:
        v = world_player_model();
        break;
    case 15:
        v = D_8010AD3C->model;
        break;
    case 9:
        v = world_chocobo_rating();
        break;
    case 10:
        v = world_battle_mode_bit3();
        break;
    case 11:
        v = world_creature_side();
        break;
    case 12:
        v = world_answer();
        break;
    case 13:
        v = D_8010AD3C->ground_type >> 5 & 7;
        break;
    case 14:
        v = world_leader_model();
        break;
    case 16:
        v = world_random_byte();
        break;
    case 17:
        v = D_8010AE24[0];
        break;
    case 18:
        v = D_8010AE24[1];
        break;
    case 19:
        v = D_8010AE2C[0];
        break;
    case 20:
        v = D_8010AE2C[1];
        break;
    }
    return v;
}

/* Pops a variable off the script stack and sets it to value, which it pushes back. */
void world_script_assign(int value)
{
    WorldScriptValue *top;
    unsigned char *p;
    int bit;

    D_8010AD90--;
    if ((void *)D_8010AD90 <= (void *)&D_8010AD68)
        world_error(0x3E);
    top = D_8010AD90;
    p = D_8010AD94[top->type & 3];
    switch (top->type & ~3) {
    case 0x114:
        p += top->value >> 3;
        bit = 1 << (top->value & 7);
        *p &= ~bit;
        *p |= value ? bit : 0;
        break;
    case 0x118:
        p[top->value] = value;
        break;
    case 0x11C:
        p += top->value;
        if ((int)p & 1)
            world_error(0x3F);
        *(short *)p = value;
        break;
    default:
        world_error(0x40);
        break;
    }
    D_8010AD90->value = value;
    D_8010AD90->type = 0x110;
    D_8010AD90++;
}

/* Runs a script operator: its operands popped, the result pushed as a value. */
void world_script_operator(unsigned short op)
{
    VECTOR pos;
    WorldEntity *self;
    WorldScriptValue *top;
    int a, b;
    unsigned int slot;

    switch (op) {
    case 0x15:
        D_8010AD90->value = -world_script_pop();
        break;
    case 0x17:
        D_8010AD90->value = !world_script_pop();
        break;
    case 0x30:
        b = world_script_pop();
        D_8010AD90->value = world_script_pop() * b;
        break;
    case 0x40:
        b = world_script_pop();
        D_8010AD90->value = world_script_pop() + b;
        break;
    case 0x41:
        b = world_script_pop();
        D_8010AD90->value = world_script_pop() - b;
        break;
    case 0x60:
        b = world_script_pop();
        D_8010AD90->value = world_script_pop() < b;
        break;
    case 0x61:
        b = world_script_pop();
        D_8010AD90->value = world_script_pop() > b;
        break;
    case 0x62:
        b = world_script_pop();
        D_8010AD90->value = world_script_pop() <= b;
        break;
    case 0x63:
        b = world_script_pop();
        D_8010AD90->value = world_script_pop() >= b;
        break;
    case 0x70:
        b = world_script_pop();
        D_8010AD90->value = world_script_pop() == b;
        break;
    case 0x71:
        b = world_script_pop();
        D_8010AD90->value = world_script_pop() != b;
        break;
    case 0x50:
        b = world_script_pop();
        D_8010AD90->value = world_script_pop() << b;
        break;
    case 0x51:
        b = world_script_pop();
        D_8010AD90->value = world_script_pop() >> b;
        break;
    case 0x80:
        b = world_script_pop();
        D_8010AD90->value = world_script_pop() & b;
        break;
    case 0xA0:
        b = world_script_pop();
        D_8010AD90->value = world_script_pop() | b;
        break;
    case 0xB0:
        b = world_script_pop();
        a = world_script_pop();
        D_8010AD90->value = a && b;
        break;
    case 0xC0:
        b = world_script_pop();
        a = world_script_pop();
        D_8010AD90->value = a || b;
        break;
    case 0xE0:
        world_script_assign(world_script_pop());
        break;
    case 0x18:
        world_point_select(world_script_pop(), -1);
        world_entity_get_pos(&pos);
        D_8010AD90->value = world_point_distance(&pos) >> 5;
        break;
    case 0x19:
        /* The zero lands in the slot above the operand, so an id with no entity gives itself back. */
        D_8010AD90->value = 0;
        self = D_8010AD3C;
        if (world_select_entity(world_script_pop()))
            D_8010AD90->value = world_distance(&D_8010AD3C->pos, &self->pos) >> 4;
        D_8010AD3C = self;
        break;
    case 0x1A:
        slot = world_script_pop();
        pos = D_8010AD3C->pos;
        top = D_8010AD90;
        pos.vy = 0;
        if (slot < 3)
            top->value = world_distance(&pos, &D_8010ADF4[slot]) >> 4;
        else
            top->value = 0;
        break;
    case 0x1B:
        world_point_select(world_script_pop(), -1);
        world_entity_get_pos(&pos);
        D_8010AD90->value = world_point_angle(&pos) >> 4;
        break;
    }
    D_8010AD90->type = 0x110;
    D_8010AD90++;
}

/* A push: 0x100 empties the stack, the others push the next word with the opcode as its type. */
void world_script_push(unsigned short op)
{
    WorldScriptValue *top;

    if (op == 0x100) {
        D_8010AD90 = D_8010AD70;
        return;
    }
    if (!D_8010AD90 || !D_8010ADE4)
        world_error(0x3D);
    top = D_8010AD90;
    top->type = op;
    D_8010AD90 = top + 1;
    top->value = D_8010AD6C[D_8010ADE4->pc++];
}

/* The jumps, the return and the calls; whether the script stops here this frame. */
int world_script_flow(unsigned short op)
{
    WorldEntity *e, *self;
    WorldScriptFrame *f;
    int to;
    int stop = 0;

    switch (op) {
    case 0x200:
        to = D_8010AD6C[D_8010ADE4->pc++];
        D_8010ADE4->pc = to;
        break;
    case 0x201:
        to = D_8010AD6C[D_8010ADE4->pc++];
        if (!world_script_pop())
            D_8010ADE4->pc = to;
        break;
    case 0x203:
        if (D_8010ADE4->depth) {
            f = &D_8010ADE4->calls[--D_8010ADE4->depth];
            D_8010ADE4->pc = f->pc;
            D_8010ADE4->wait = f->wait;
            D_8010ADE4->prio = f->prio;
        } else {
            self = D_8010ADE4;
            self->prio = 0;
            self->pc = 0;
            if (D_8010ADEC) {
                if (D_8010ADE4 == &D_80109D74)
                    for (e = D_8010AD38; e; e = e->next)
                        world_script_call(e->model, 1);
            } else if (D_8010ADE4 == &D_80109D74)
                world_script_system(2);
            else
                world_script_call(D_8010ADE4->model, 2);
            stop = 1;
        }
        break;
    default:
        /* 0x204 + n: function n of the entity with the model popped, or of the current one past 0x3F */
        D_8010ADE4->callee = world_script_pop();
        if (D_8010ADE4->callee < 0x40)
            world_script_call(D_8010ADE4->callee, op - 0x204);
        else {
            D_8010ADE4->callee = D_8010AD3C->model;
            world_script_call_self(op - 0x204);
        }
        stop = 1;
        break;
    }
    return stop;
}

#ifdef NON_MATCHING
/* NON_MATCHING: commands 0x333/0x347 share their tail the other way round; registers in 0x344's copy;
 * the operand order of the `|` in the tail 0x308/0x309 share. */
/* Runs a script command (0x300-0x355), its arguments popped in reverse of their pushes; 1 when it waits, its word
 * given back so it runs again next frame. */
int world_script_command(unsigned short op)
{
    SVECTOR step;
    RECT r;
    VECTOR pos;
    WorldEntity *e;
    int n, a, b;
    int dir, face, speed;
    short point_dir;

    if (!D_8010AD3C)
        world_error(0x43);
    switch (op) {
    case 0x300:
        n = world_script_pop();
        if (world_select_entity(n))
            return 0;
        world_new_entity();
        world_entity_set_model(n);
        world_script_call(n, 0);
        return 0;
    case 0x343:
        VIEW(world_push_ridden, void (*)(int))(D_8010AD3C->model);
        e = D_8010AD3C;
        world_unlink_entity(e);
        n = world_script_pop();
        if (!world_select_entity(n)) {
            world_new_entity();
            world_entity_set_model(n);
        }
        D_8010AD3C->rider = e;
        D_8010AD3C->flags |= 2;
        break;
    case 0x302:
        world_set_player();
        VIEW(world_set_facing, void (*)(int))(D_8010AD40->dir_goal);
        return 0;
    case 0x330:
        world_select_entity(world_script_pop());
        return 0;
    case 0x346:
        D_8010AD3C->model = world_script_pop();
        break;
    case 0x307:
        world_set_controls(world_script_pop(), 3);
        return 0;
    case 0x336:
        D_8010AD3C->speed = world_script_pop();
        D_8010AD3C->flags |= 0x40;
        break;
    case 0x303:
        D_8010AD3C->speed = world_script_pop();
        D_8010AD3C->flags &= ~0x40;
        break;
    case 0x304:
        dir = world_script_pop() << 4 & 0xFF0;
        D_8010AD3C->dir_goal = dir;
        D_8010AD3C->move_dir = dir;
        if (D_8010AD3C != D_8010AD40)
            break;
        VIEW(world_set_facing, void (*)(int))(D_8010AD3C->dir_goal);
        return 0;
    case 0x328:
        D_8010AD3C->move_dir = world_script_pop() << 4 & 0xFFF;
        break;
    case 0x333:
        e = D_8010AD3C;
        n = world_script_pop() << 4;
        if (D_8010AD3C && world_select_entity(world_script_pop()))
            e->dir_goal = VIEW(world_angle_to, int (*)(VECTOR *, VECTOR *))(&e->pos, &D_8010AD3C->pos) + n;
        D_8010AD3C = e;
        return 0;
    case 0x344:
        n = world_script_pop();
        if ((unsigned int)n < 3) {
            D_8010ADF4[n] = D_8010AD3C->pos;
            D_8010ADF4[n].vy = 0;
            return 0;
        }
        break;
    case 0x345:
        n = world_script_pop();
        if ((unsigned int)n >= 3)
            break;
        face = VIEW(world_angle_to, int (*)(VECTOR *, VECTOR *))(&D_8010AD3C->pos, &D_8010ADF4[n]);
        D_8010AD3C->dir_goal = face;
        D_8010AD3C->move_dir = face;
        break;
    case 0x308:
        a = world_script_pop();
        n = world_script_pop();
        D_8010AD3C->pos.vx = n << 13 | (D_8010AD3C->pos.vx & 0x1FFF);
        D_8010AD3C->pos.vz = (D_8010AD3C->pos.vz & 0x1FFF) | a << 13;
        if (D_8010AD3C->pos.vx != D_8010AD3C->prev.vx || D_8010AD3C->pos.vz != D_8010AD3C->prev.vz)
            D_8010AD3C->flags |= 1;
        break;
    case 0x309:
        a = world_script_pop();
        n = world_script_pop();
        D_8010AD3C->pos.vx = (n & 0x1FFF) | (D_8010AD3C->pos.vx & ~0x1FFF);
        D_8010AD3C->pos.vz = (D_8010AD3C->pos.vz & ~0x1FFF) | (a & 0x1FFF);
        if (D_8010AD3C->pos.vx != D_8010AD3C->prev.vx || D_8010AD3C->pos.vz != D_8010AD3C->prev.vz)
            D_8010AD3C->flags |= 1;
        break;
    case 0x347:
        e = D_8010AD3C;
        if (e && world_select_entity(world_script_pop())) {
            e->pos = D_8010AD3C->pos;
            e->prev = D_8010AD3C->prev;
            e->flags |= 1;
        }
        D_8010AD3C = e;
        return 0;
    case 0x30E:
        if (world_script_pop())
            D_8010AD3C->flags &= ~0x20;
        else
            D_8010AD3C->flags |= 0x20;
        D_8010AD3C->anim = world_script_pop();
        D_8010AD3C->frame = 0;
        break;
    case 0x353:
        world_warp_player(&D_8010AE34);
        return 0;
    case 0x30A:
        D_8010AD3C->lift_step = world_script_pop();
        break;
    case 0x30B:
        D_8010AD3C->lift = world_script_pop();
        break;
    case 0x33A:
        D_8010AD3C->rise = world_script_pop();
        D_8010AD3C->flags |= 0x80;
        break;
    case 0x34F:
        D_8010AD3C->pos.vy = world_script_pop();
        D_8010AD3C->flags |= 0x80;
        break;
    case 0x30D:
        world_entity_undo_move();
        return 0;
    case 0x30C:
        if (world_entity_other_active())
            world_vehicle_button(1);
        return 0;
    case 0x31A:
        world_free_current();
        return 0;
    case 0x338:
        D_8010AD3C->flags &= ~8;
        break;
    case 0x339:
        D_8010AD3C->flags |= 8;
        break;
    case 0x348:
        a = world_script_pop();
        world_fade_in(world_script_pop(), a);
        return 0;
    case 0x33B:
        a = world_script_pop();
        world_fade_out(world_script_pop(), a);
        return 0;
    case 0x310:
        a = world_script_pop();
        world_point_select(world_script_pop(), a);
        return 0;
    case 0x311:
        a = world_script_pop();
        world_point_block(world_script_pop(), a);
        return 0;
    case 0x312:
        a = world_script_pop();
        world_point_pos(world_script_pop(), a);
        return 0;
    case 0x313:
        b = world_script_pop();
        a = world_script_pop();
        world_point_rgb1(world_script_pop(), a, b);
        return 0;
    case 0x314:
        world_point_inner(world_script_pop());
        world_point_outer(world_script_pop());
        return 0;
    case 0x315:
        b = world_script_pop();
        a = world_script_pop();
        world_point_rgb2(world_script_pop(), a, b);
        return 0;
    case 0x316:
        b = world_script_pop();
        a = world_script_pop();
        world_point_rgb3(world_script_pop(), a, b);
        return 0;
    case 0x31C:
        world_set_camera_control(world_script_pop());
        return 0;
    case 0x31E:
        world_set_yaw_target(world_script_pop() << 4);
        return 0;
    case 0x32F:
        world_set_yaw(world_script_pop() << 4);
        return 0;
    case 0x31F:
        world_set_turn_step(world_script_pop());
        return 0;
    case 0x329:
        world_set_tilt_step(world_script_pop());
        return 0;
    case 0x32A:
        world_set_distance_step(world_script_pop());
        return 0;
    case 0x352:
        world_set_shake(world_script_pop());
        return 0;
    case 0x31D:
        world_play_sound(world_script_pop());
        return 0;
    case 0x320:
        world_creature_start();
        return 0;
    case 0x317:
        world_set_music_on(1);
        world_play_song(4);
        world_start_battle(world_script_pop());
        return 0;
    case 0x355:
        world_start_countdown(world_script_pop());
        return 0;
    case 0x32B:
        world_set_encounters(world_script_pop());
        return 0;
    case 0x318:
        a = world_script_pop();
        world_enter_field(world_script_pop() << 8 | a);
        return 0;
    case 0x33D:
        world_enter_field_now(world_script_pop());
        return 0;
    case 0x319:
        world_set_view_setting(world_script_pop());
        return 0;
    case 0x305:
        D_8010ADE4->wait = world_script_pop();
        break;
    case 0x331:
        world_get_off();
        return 0;
    case 0x33C:
        world_leave_up();
        return 0;
    case 0x335:
        world_player_get_off();
        return 0;
    case 0x354:
        if (world_script_pop())
            D_8010AD3C->flags &= ~0x10;
        else
            D_8010AD3C->flags |= 0x10;
        break;
    case 0x332:
        D_8010AD3C->flags |= 0x10;
        world_walk_set_mode(3);
        return 0;
    case 0x337:
        world_set_model5_holds(world_script_pop());
        return 0;
    case 0x34B:
        n = world_script_pop();
        world_set_chocobo_kind(n);
        VIEW(world_tint_model, void (*)(int, short))(19, n);
        return 0;
    case 0x34C:
        VIEW(world_tint_model, void (*)(int, short))(13, world_script_pop() + 5);
        return 0;
    case 0x321:
        if (!D_8010AD3C)
            return 0;
        world_point_select(world_script_pop(), -1);
        world_entity_get_pos(&pos);
        point_dir = world_point_angle(&pos);
        D_8010AD3C->dir = point_dir;
        D_8010AD3C->dir_goal = point_dir;
        D_8010AD3C->move_dir = point_dir;
        D_8010AD3C->dir_add = 0;
        break;
    case 0x349:
        world_set_map_stage(world_script_pop());
        return 0;
    case 0x34A:
        n = world_script_pop();
        world_fx_at_entity(D_8010AD3C, n);
        return 0;
    case 0x34D:
        b = world_script_pop();
        a = world_script_pop();
        n = world_script_pop();
        if (!D_8010AD3C)
            break;
        world_fx_emitter_set(n, D_8010AD3C->model, a, b);
        return 0;
    case 0x34E:
        world_fx_emitter_stop(world_script_pop());
        return 0;
    case 0x350:
        world_set_sun(world_script_pop());
        return 0;
    case 0x33E:
        world_set_music_on(1);
        n = world_script_pop();
        world_play_song(n);
        if (n)
            world_set_music_on(0);
        return 0;
    case 0x351:
        world_music_volume(world_script_pop());
        return 0;
    case 0x324:
        r.h = world_script_pop();
        r.w = world_script_pop();
        r.y = world_script_pop();
        r.x = world_script_pop();
        world_set_window((short *)&r);
        return 0;
    case 0x32C:
        a = world_script_pop();
        VIEW(world_window0_set_x19, void (*)(int, int))(world_script_pop(), a);
        return 0;
    case 0x325:
        VIEW(world_show_message, void (*)(short))(world_script_pop());
        return 0;
    case 0x326:
        b = world_script_pop();
        a = world_script_pop();
        VIEW(world_show_question, void (*)(short, short, short))(world_script_pop(), a, b);
        return 0;
    case 0x327:
        if (world_answer() >= 0 || D_8010ADEC)
            return 0;
        D_8010AD3C->pc--;
        return 1;
    case 0x32D:
        if (D_8010ADEC)
            return 0;
        n = world_close_window();
        D_8010AD3C->pc -= n;
        return n;
    case 0x32E:
        if (D_8010ADEC)
            return 0;
        n = world_window_busy();
        D_8010AD3C->pc -= n;
        return n;
    case 0x334:
        if (D_8010ADEC)
            return 0;
        e = D_8010AD3C;
        world_select_entity(D_8010ADE4->callee);
        n = D_8010AD3C->prio != 0;
        D_8010AD3C = e;
        e->pc -= n;
        return n;
    case 0x33F:
        world_want_ground_event();
        return 0;
    case 0x341:
        if (D_8010ADEC)
            break;
        n = !world_path_result();
        D_8010ADE4->pc -= n;
        return n;
    case 0x340:
        world_walk_start(world_script_pop());
        return 0;
    case 0x342:
        if (D_8010ADEC)
            return 0;
        n = world_walk_busy();
        D_8010ADE4->pc -= n;
        return n;
    case 0x306:
        if (D_8010ADE8) {
            D_8010ADE4->pc--;
            return 1;
        }
        if (--D_8010ADE4->wait)
            D_8010ADE4->pc--;
        else
            D_8010ADE8 = 1;
        step.vy = 0;
        step.vx = 0;
        speed = D_8010AD3C->speed;
        if (D_8010AD3C->flags & 0x40)
            speed <<= 4;
        step.vz = speed;
        world_turn_y(&step, D_8010AD3C->move_dir);
        world_entity_move(step.vx, step.vz);
        D_8010AD3C->lift -= (signed char)D_8010AD3C->lift_step;
        D_8010AD3C->pos.vy += D_8010AD3C->rise;
        return D_8010ADE4->wait != 0;
    }
    return 0;
}
#else
INCLUDE_ASM("asm/overlay/world/nonmatchings/world", world_script_command);
#endif

/* Runs the current thread's script until a flow op or a command says to stop (a return, a wait); then, on a press,
 * the touched entity's function 3 (4 with button 0x20). */
void world_script_run(WorldEntity *e) {
    unsigned int op;
    int yield;

    D_8010ADE8 = 0;
    if (D_8010ADE4->pc) {
        yield = 0;
        do {
            op = D_8010AD6C[D_8010ADE4->pc++];
            if (op < 0x100) {
                world_script_operator(op);
            } else if (op < 0x200) {
                world_script_push(op);
            } else if (op < 0x300) {
                yield = world_script_flow(op);
            } else {
                yield = world_script_command(op);
            }
        } while (!yield);
    }
    world_entity_turn_toward(e->dir_goal);
    if (e->link && !D_8010ADEC && world_controls_on())
        world_script_call(e->link->model, (func_8001C8D4() & 0x20) ? 4 : 3);
}

/* Runs the system thread, then each entity's. */
void world_scripts_run(void) {
    WorldEntity *e;

    D_8010AD3C = D_8010ADE4 = &D_80109D74;
    world_script_run(&D_80109D74);
    for (e = D_8010AD38; e; e = e->next) {
        D_8010ADE4 = D_8010AD3C = e;
        world_script_run(e);
    }
}

/* Runs the map block's script for the ground the player steps on. */
void world_block_script_step(void) {
    int type;

    if (D_8010ADEC || D_8010AD40->flags & 8)
        return;
    if (world_player_model_in(0x2000)) {
        if (D_8010AD40->pos.vy - D_8010AD40->height >= 500)
            return;
    } else if (D_8010AD40->flags & 0x80) {
        return;
    }
    type = world_player_ground_event();
    if (type >= 3) {
        if (D_8010ADF0 != type) {
            D_8010ADF0 = type;
            VIEW(world_script_mesh, void (*)(short, int))(type - 3, 0);
        }
        if (type == 7 && !world_player_model_in(0x2000))
            world_player_undo_move();
    } else {
        D_8010ADF0 = 0;
    }
}

/* Whether any script is running. */
int world_scripts_busy(void) {
    WorldEntity *e = D_8010AD38;
    int busy = D_80109D74.pc != 0;

    for (; e && !busy; e = e->next)
        busy |= e->pc != 0;
    return busy;
}

/* Keeps e's place in its vehicle slot. */
void world_place_save(WorldEntity *e) {
    unsigned int slot = D_800C6748[e->model];
    WorldPlace *p;

    if (slot >= 6)
        return;
    p = &D_8010AD50[slot];
    p->xw = (e->prev.vx & 0x7FFFF) | ((e->model << 19) & 0xF80000) | ((e->dir_goal << 20) & 0xFF000000);
    p->zw = (e->prev.vz & 0x3FFFF) | (e->prev.vy << 18);
}

void world_places_save(void) {
    WorldEntity *e;

    for (e = D_8010AD38; e; e = e->next)
        if (!(e->flags & 8))
            world_place_save(e);
}

/* Puts e back at its vehicle slot's place. */
void world_place_restore(WorldEntity *e) {
    WorldPlace *p;

    for (p = D_8010AD50; p < D_8010AD50 + 6; p++)
        if ((p->xw >> 19 & 0x1F) == e->model)
            break;
    if (p >= D_8010AD50 + 6 || !e)
        return;
    e->pos.vx = e->prev.vx = p->xw & 0x7FFFF;
    e->pos.vy = e->prev.vy = p->zw >> 18;
    e->pos.vz = e->prev.vz = p->zw & 0x3FFFF;
    e->move_dir = e->dir = e->dir_goal = (p->xw >> 20) & 0xFF0;
    e->dir_add = 0;
}

/* The first two keys pressed and released since last (0x20 + bit number; 0x26 first for bit 6). */
void world_pad_edges(unsigned int now, unsigned int old) {
    unsigned int bits = now & ~old;
    unsigned int n = 0;
    unsigned int k;
    int *keys = D_8010AE2C;
    unsigned int first = 0x40;

    D_8010AE24[1] = 0;
    D_8010AE24[0] = 0;
    D_8010AE2C[1] = 0;
    keys[0] = 0;
    if (bits & first) {
        keys[0] = 0x26;
        n = 1;
        bits &= ~first;
    }
    for (k = 0; n < 2 && bits; k++) {
        if (bits & 1)
            keys[n++] = k + 0x20;
        bits >>= 1;
    }
    bits = ~now & old;
    n = 0;
    if (bits & first) {
        D_8010AE24[0] = 0x26;
        n = 1;
        bits &= ~first;
    }
    for (k = 0; n < 2 && bits; k++) {
        if (bits & 1)
            D_8010AE24[n++] = k + 0x20;
        bits >>= 1;
    }
}

void world_set_restore_pos(VECTOR *q) {
    D_8010AE34 = *q;
}

void world_levels_clear(void) {
    D_8010AE54 = 0;
}

/* Enters level n (a bit of D_8010AE54): 1 when it is already the top one or above every set one. */
int world_level_enter(short n) {
    if ((D_8010AE54 >> n) & 1 && !(D_8010AE54 & (-1 << (n + 1))))
        return 1;
    if (D_8010AE54 < (1 << n)) {
        if (D_8010AE54 == 1)
            world_cancel_read();
        else if (D_8010AE54 & 4)
            world_cancel_model_read();
        D_8010AE54 |= 1 << n;
        return 1;
    }
    return 0;
}

/* Leaves level n; error 0x50 when it isn't the top one. */
void world_level_leave(short n) {
    unsigned int bit;

    if (D_8010AE54 & (-1 << (n + 1)) || !((D_8010AE54 >> n) & 1))
        world_error(0x50);
    D_8010AE54 &= ~(1 << n);
    if (n) {
        for (bit = 1 << (n - 1); bit && !(bit & D_8010AE54); bit >>= 1)
            ;
        if (bit == 1)
            world_streaming_on();
    }
}

/* The next 521 random bytes: each the xor of the bytes 32 and 521 back (a lagged Fibonacci generator). */
void world_random_refill(void) {
    int i;

    for (i = 0; i < 32; i++)
        D_8010AE5C[i] ^= D_8010AE5C[i + 0x1E9];
    for (i = 32; i < 0x209; i++)
        D_8010AE5C[i] ^= D_8010AE5C[i - 32];
}

/* Seeds the random bytes: 17 words of a linear congruential generator's top bits, the rest by shifts and xors. */
void world_random_seed(int seed) {
    unsigned int words[0x209];
    unsigned int w = 0;
    int i, j;

    for (i = 0; i < 17; i++) {
        for (j = 31; j >= 0; j--) {
            seed = seed * 0x5D588B65 + 1;
            w = (w >> 1) | (seed & 0x80000000);
        }
        words[i] = w;
    }
    words[16] = (words[16] << 23) ^ (words[0] >> 9) ^ words[15];
    for (i = 17; i < 0x209; i++)
        words[i] = (words[i - 17] << 23) ^ (words[i - 16] >> 9) ^ words[i - 1];
    for (i = 0; i < 0x209; i++)
        D_8010AE5C[i] = words[i];
    world_random_refill();
    world_random_refill();
    world_random_refill();
    D_8010AE58 = 0x208;
}

/* The next random byte (the script's `random`). */
int world_random_byte(void) {
    if (++D_8010AE58 >= 0x209) {
        world_random_refill();
        D_8010AE58 = 0;
    }
    return D_8010AE5C[D_8010AE58];
}

/* The x + y + z distance between two places, x and z the short way round the world. */
int world_distance(VECTOR *a, VECTOR *b) {
    int dx, dy, dz;

    dx = a->vx - b->vx;
    if (dx <= 0)
        dx = b->vx - a->vx;
    if (dx > 0x23FFF)
        dx = 0x48000 - dx;
    dy = a->vy - b->vy;
    if (dy <= 0)
        dy = b->vy - a->vy;
    dz = a->vz - b->vz;
    if (dz <= 0)
        dz = b->vz - a->vz;
    if (dz > 0x1BFFF)
        dz = 0x38000 - dz;
    return dx + dy + dz;
}

/* Turns v about y by angle. */
void world_turn_y(SVECTOR *v, short angle) {
    MATRIX m;
    SVECTOR rot;
    VECTOR out;

    if (!v)
        return;
    out.vx = out.vy = out.vz = 0;
    rot.vx = rot.vz = 0;
    rot.vy = angle;
    RotMatrix(&rot, &m);
    SetRotMatrix(&m);
    TransMatrix(&m, &out);
    SetTransMatrix(&m);
    gte_ldv0(v);
    gte_rt();
    gte_stlvnl(&out);
    v->vx = out.vx;
    v->vy = out.vy;
    v->vz = out.vz;
}

/* The angle of (x, z), 4096 to a turn. */
short world_atan2(int x, int z) {
    short a = 0;

    if (x || z) {
        if (z >= 0) {
            if (x >= 0) {
                if (x >= z)
                    a = 0x400 - D_800BE1E8[(z << 8) / x];
                else
                    a = D_800BE1E8[(x << 8) / z];
            } else {
                x = -x;
                if (z >= x)
                    a = -D_800BE1E8[(x << 8) / z];
                else
                    a = D_800BE1E8[(z << 8) / x] - 0x400;
            }
        } else if (x < 0) {
            x = -x;
            z = -z;
            if (x >= z)
                a = -D_800BE1E8[(z << 8) / x] - 0x400;
            else
                a = D_800BE1E8[(x << 8) / z] - 0x800;
        } else {
            z = -z;
            if (z >= x)
                a = 0x800 - D_800BE1E8[(x << 8) / z];
            else
                a = D_800BE1E8[(z << 8) / x] + 0x400;
        }
    }
    return a;
}

/* The angle from a to b on the ground. */
short world_angle_to(VECTOR *a, VECTOR *b) {
    return world_atan2(b->vx - a->vx, b->vz - a->vz);
}

/* Sets up the sky's gradient quads in the base colours. */
void world_sky_init(void) {
    POLY_G4 *p;
    CVECTOR *top, *bottom;
    int i;

    for (i = 0, top = &D_800C6768, bottom = &D_800C676C; i < 2; i++) {
        p = &D_800C6770[i];
        p->r0 = p->r1 = top->r;
        p->g0 = p->g1 = top->g;
        p->b0 = p->b1 = top->b;
        p->r2 = p->r3 = bottom->r;
        p->g2 = p->g3 = bottom->g;
        p->b2 = p->b3 = bottom->b;
        setlen(p, 8);
        setcode(p, 0x38);
        func_80044A68(&D_8010B068[i], 0, 1, 0, 0);
    }
    D_8010B080 = 0;
}

/* the buffer drawn into */

POLY_G4 *world_sky_gradient(void) {
    return &D_800C6770[world_frame_index()];
}

DR_MODE *world_sky_mode(void) {
    return &D_8010B068[world_frame_index()];
}

int world_horizon_row(void) {
    return D_8010B080;
}

/* Places the sky's gradient: the horizon's row from a point far ahead, then the quad from 24 rows above the screen
 * to it, turned by the roll about the screen's centre column. */
void world_sky_place(short yaw) {
    POLY_G4 *p = &D_800C6770[world_frame_index()];
    SVECTOR v;
    SVECTOR rot;
    VECTOR out;
    MATRIX m;
    int y;

    v.vx = 0;
    v.vy = -D_80116508;
    v.vz = -0x4000;
    world_turn_y(&v, -yaw);
    world_mesh_matrix(&v);
    v.vx = v.vy = v.vz = 0;
    gte_ldv0(&v);
    gte_rtps();
    gte_stsxy(&y);
    rot.vx = rot.vy = 0;
    y = ((unsigned short *)&y)[1] + 26;
    D_8010B080 = y;
    rot.vz = world_get_roll();
    RotMatrix(&rot, &m);
    SetRotMatrix(&m);
    out.vx = 160;
    out.vy = y;
    out.vz = 0;
    TransMatrix(&m, &out);
    SetTransMatrix(&m);
    v.vz = 0;
    v.vx = -180;
    v.vy = -y - 24;
    gte_ldv0(&v);
    gte_rt();
    gte_stlvnl(&out);
    p->x0 = out.vx;
    p->y0 = out.vy;
    v.vx = 180;
    v.vy = -y - 24;
    gte_ldv0(&v);
    gte_rt();
    gte_stlvnl(&out);
    p->x1 = out.vx;
    p->y1 = out.vy;
    v.vx = -180;
    v.vy = 0;
    gte_ldv0(&v);
    gte_rt();
    gte_stlvnl(&out);
    p->x2 = out.vx;
    p->y2 = out.vy;
    v.vx = 180;
    v.vy = 0;
    gte_ldv0(&v);
    gte_rt();
    gte_stlvnl(&out);
    p->x3 = out.vx;
    p->y3 = out.vy;
}

/* Sets up the cloud quads and the sun's. */
void world_clouds_init(void) {
    POLY_FT4 *p, *sun;
    int i;

    for (i = 0; i < 2; i++) {
        for (p = D_8010B084[i]; p < D_8010B084[i] + 3; p++) {
            setlen(p, 9);
            setcode(p, 0x2C);
            p->r0 = p->g0 = p->b0 = 0x40;
            p->v0 = p->v1 = 0xC0;
            p->v2 = p->v3 = 0xFF;
            p->clut = 0x7B0F;
            setSemiTrans(p, 1);
            p->tpage = getTPage(0, 1, 0x240, 0x100);
        }
        sun = &D_800C67B8[i];
        setlen(sun, 9);
        setcode(sun, 0x2E);
        D_800C67B8[i].tpage = getTPage(0, 1, 0x2C0, 0x100);
    }
    D_8010B174 = 0;
}

/* Draws the clouds: a 64-row strip (curve >> 8) + 44 rows above the horizon, scrolled by the yaw turned since last
 * time (times the curve over 10000), in two quads or three, turned by the roll; and the sun when it's set. */
void world_clouds_draw(short yaw) {
    SVECTOR pts[12];
    SVECTOR rot;
    VECTOR out[12];
    MATRIX m;
    POLY_FT4 *p, *sun;
    unsigned int *ot;
    int buf, curve, top, d, turned, sx, i;
    short a;

    a = yaw;
    buf = world_frame_index();
    p = D_8010B084[buf];
    ot = world_sky_ot();
    if (!ot)
        return;
    curve = world_get_curve();
    if (!curve)
        curve = 1;
    top = -((curve >> 8) + 44) + world_horizon_row();
    if (yaw - D_8010AE48 > 0x800)
        a = yaw - 0x1000;
    else if (D_8010AE48 - yaw > 0x800)
        a = yaw + 0x1000;
    d = (a - D_8010AE48) * curve / 10000;
    D_8010AE44 -= d;
    if (D_8010AE44 < 0)
        D_8010AE44 += 0x100;
    else if (D_8010AE44 >= 0x100)
        D_8010AE44 -= 0x100;
    turned = d * 10000 / curve;
    pts[0].vx = pts[1].vx = -160;
    pts[6].vx = pts[7].vx = 160;
    pts[0].vy = pts[2].vy = pts[4].vy = pts[6].vy = top - 0x40;
    sx = (-(a << 20) >> 20) * (curve - 500) / 10000;
    pts[1].vy = pts[3].vy = pts[5].vy = pts[7].vy = top;
    pts[2].vx = pts[3].vx = D_8010AE44 - 0x160;
    pts[4].vx = pts[5].vx = D_8010AE44 - 0x60;
    pts[8].vy = pts[10].vy = top - 0x70;
    pts[9].vy = pts[11].vy = top - 0x30;
    pts[8].vx = pts[9].vx = sx - 0x48;
    pts[10].vx = pts[11].vx = sx + 0x48;
    rot.vx = rot.vy = 0;
    D_8010AE48 = (turned + D_8010AE48) & 0xFFF;
    rot.vz = world_get_roll();
    RotMatrix(&rot, &m);
    SetRotMatrix(&m);
    m.t[0] = 160;
    m.t[1] = 40;
    SetTransMatrix(&m);
    for (i = 0; i < 12; i++) {
        gte_ldv0(&pts[i]);
        gte_rt();
        gte_stlvnl(&out[i]);
    }
    if (D_8010AE44 < 0xC0) {
        p->x0 = out[0].vx;
        p->x2 = out[1].vx;
        p->x1 = out[4].vx;
        p->x3 = out[5].vx;
        p->y0 = out[0].vy;
        p->y2 = out[1].vy;
        p->y1 = out[4].vy;
        p->y3 = out[5].vy;
        p->u0 = p->u2 = -0x40 - D_8010AE44;
        p->u1 = p->u3 = 0xFF;
        addPrim(ot, p);
    } else {
        p->x0 = out[0].vx;
        p->x2 = out[1].vx;
        p->x1 = out[2].vx;
        p->x3 = out[3].vx;
        p->y0 = out[0].vy;
        p->y2 = out[1].vy;
        p->y1 = out[2].vy;
        p->y3 = out[3].vy;
        p->u0 = p->u2 = -0x41 - D_8010AE44;
        p->u1 = p->u3 = 0xFF;
        addPrim(ot, p);
        p++;
        p->x0 = out[2].vx;
        p->x2 = out[3].vx;
        p->x1 = out[4].vx;
        p->x3 = out[5].vx;
        p->y0 = out[2].vy;
        p->y2 = out[3].vy;
        p->y1 = out[4].vy;
        p->y3 = out[5].vy;
        p->u0 = p->u2 = 0;
        p->u1 = p->u3 = 0xFF;
        addPrim(ot, p);
    }
    p++;
    p->x0 = out[4].vx;
    p->x2 = out[5].vx;
    p->x1 = out[6].vx;
    p->x3 = out[7].vx;
    p->y0 = out[4].vy;
    p->y2 = out[5].vy;
    p->y1 = out[6].vy;
    p->y3 = out[7].vy;
    p->u0 = p->u2 = 0;
    p->u1 = p->u3 = ~D_8010AE44;
    addPrim(ot, p);
    if (D_8010B174 && out[10].vx > 0 && out[8].vx < 320) {
        sun = &D_800C67B8[buf];
        sun->x0 = out[8].vx;
        sun->y0 = out[8].vy;
        sun->x2 = out[9].vx;
        sun->y2 = out[9].vy;
        sun->x1 = out[10].vx;
        sun->y1 = out[10].vy;
        sun->x3 = out[11].vx;
        sun->y3 = out[11].vy;
        addPrim(ot, sun);
    }
}

/* draw the sun (D_800C67B8) */

void world_set_sun(int on) {
    D_8010B174 = on;
}

/* Turns every light zone off. */
void world_zones_clear(void) {
    int i;

    for (i = 0; i < 16; i++) {
        D_8010B178[i].light.cd = 0;
        D_8010B178[i].pos.vy = 0;
    }
    D_8010B3B8 = 0;
    world_lights_reset();
}

/* The base lights: map 2 has its own light matrix and a bluer back colour. */
void world_lights_reset(void) {
    SetLightMatrix(world_get_map() == 2 ? &D_800C6828 : &D_800C6808);
    if (world_get_map() == 2)
        SetBackColor(0x20, 0x20, 0x30);
    else
        SetBackColor(0x40, 0x40, 0x40);
    SetColorMatrix(&D_800C6848);
    SetFarColor(0, 0, 0);
}

/* point_select: picks the zone the point_ commands set; on -1 keeps it as it is. */
void world_point_select(unsigned int zone, int on) {
    if (zone >= 16)
        return;
    D_8010B3B8 = &D_8010B178[zone];
    if (on != -1)
        D_8010B3B8->light.cd = on;
}

/* Sets the zone's block: the high bits of x and z. */
void world_point_block(unsigned int bx, unsigned int bz) {
    WorldZone *z = D_8010B3B8;

    if (!z || bx >= 36 || bz >= 28)
        return;
    z->pos.vx &= 0x1FFF;
    z->pos.vz &= 0x1FFF;
    z->pos.vx |= bx << 13;
    z->pos.vz |= bz << 13;
}

/* Sets the zone's place in its block: the low 13 bits of x and z. */
void world_point_pos(int x, int z) {
    WorldZone *p = D_8010B3B8;

    if (!p)
        return;
    p->pos.vx &= ~0x1FFF;
    p->pos.vz &= ~0x1FFF;
    p->pos.vx |= x & 0x1FFF;
    p->pos.vz |= z & 0x1FFF;
}

/* the zone the point_ commands set */

void world_point_rgb1(int r, int g, int b) {
    if (!D_8010B3B8)
        return;
    D_8010B3B8->light.r = r;
    D_8010B3B8->light.g = g;
    D_8010B3B8->light.b = b;
}

/* the zone the point_ commands set */

void world_point_outer(int n) {
    if (D_8010B3B8)
        D_8010B3B8->outer = n;
}

/* the zone the point_ commands set */

void world_point_inner(int n) {
    if (D_8010B3B8)
        D_8010B3B8->inner = n;
}

/* the zone the point_ commands set */

void world_point_rgb2(int r, int g, int b) {
    if (!D_8010B3B8)
        return;
    D_8010B3B8->top.r = r;
    D_8010B3B8->top.g = g;
    D_8010B3B8->top.b = b;
}

/* the zone the point_ commands set */

void world_point_rgb3(int r, int g, int b) {
    if (!D_8010B3B8)
        return;
    D_8010B3B8->bottom.r = r;
    D_8010B3B8->bottom.g = g;
    D_8010B3B8->bottom.b = b;
}

/* Within a zone's inner reach of pos, light 0's colour is 7 times the zone's and the sky the zone's colours; they
 * fade back to the base ones at the outer reach past that. The last zone in reach wins; the sky is dithered only
 * outside every inner reach. */
void world_zones_apply(VECTOR *pos) {
    MATRIX cm; /* only light 0's column is set: the others take what's on the stack */
    int buf;
    POLY_G4 *sky;
    WorldZone *z;
    int i, d, reach, rest, any, inside;
    unsigned int c;

    any = 0;
    inside = 0;
    buf = world_frame_index();
    sky = &D_800C6770[buf];
    for (i = 0; i < 16; i++) {
        z = &D_8010B178[i];
        if (!z->light.cd)
            continue;
        d = world_distance(pos, &z->pos) - (z->inner << 10);
        if (d < 0) {
            d = 0;
            inside = 1;
        }
        reach = z->outer << 10;
        if (d >= reach)
            continue;
        rest = reach - d;
        cm.m[0][0] = d * D_800C6848.m[0][0] / reach + rest * z->light.r * 7 / reach;
        cm.m[1][0] = d * D_800C6848.m[1][0] / reach + rest * z->light.g * 7 / reach;
        cm.m[2][0] = d * D_800C6848.m[2][0] / reach + rest * z->light.b * 7 / reach;
        SetColorMatrix(&cm);
        any = 1;
        c = (d * D_800C6768.r + rest * z->top.r) / reach;
        if (c > 255)
            c = 255;
        sky->r0 = sky->r1 = c;
        c = (d * D_800C6768.g + rest * z->top.g) / reach;
        if (c > 255)
            c = 255;
        sky->g0 = sky->g1 = c;
        c = (d * D_800C6768.b + rest * z->top.b) / reach;
        if (c > 255)
            c = 255;
        sky->b0 = sky->b1 = c;
        c = (d * D_800C676C.r + rest * z->bottom.r) / reach;
        if (c > 255)
            c = 255;
        sky->r2 = sky->r3 = c;
        c = (d * D_800C676C.g + rest * z->bottom.g) / reach;
        if (c > 255)
            c = 255;
        sky->g2 = sky->g3 = c;
        c = (d * D_800C676C.b + rest * z->bottom.b) / reach;
        if (c > 255)
            c = 255;
        sky->b2 = sky->b3 = c;
    }
    if (!any) {
        SetColorMatrix(&D_800C6848);
        world_sky_init();
    }
    func_80044A68(&D_8010B068[buf], 0, any ? !inside : 0, 0, 0);
}

/* The distance from p to the zone (point_distance). */
int world_point_distance(VECTOR *p) {
    WorldZone *z = D_8010B3B8;

    if (z)
        return world_distance(p, &z->pos);
    return 0;
}

/* The angle from p to the zone (point_angle). */
short world_point_angle(VECTOR *p) {
    if (!D_8010B3B8)
        return 0;
    return world_angle_to(p, &D_8010B3B8->pos);
}

#ifdef NON_MATCHING
/* NON_MATCHING: the game keeps the 0x66 code in a0 for both sprites, GCC loads it twice (one more li and
 * a moved store). */
/* Sets up the screen layers: a fade tile and two textured overlays per buffer, the fade full (the screen black). */
void world_layers_init(void) {
    TILE *tile;
    int i;

    for (i = 0; i < 2; i++) {
        D_8010B3BC[i][0].tile.x0 = D_8010B3BC[i][0].tile.y0 = 0;
        tile = &D_8010B3BC[i][0].tile;
        setlen(tile, 3);
        tile->w = 320;
        tile->h = 240;
        setcode(tile, 0x62);
        func_80044A68(&D_8010B434[i][0], 0, 1, getTPage(0, 2, 0, 0), 0);
        setcode(&D_8010B3BC[i][1].sprt, 0x66);
        setlen_tag(&D_8010B3BC[i][1].sprt, 4);
        D_8010B3BC[i][1].sprt.x0 = D_8010B3BC[i][1].sprt.y0 = 0;
        D_8010B3BC[i][1].sprt.u0 = D_8010B3BC[i][1].sprt.v0 = 0;
        D_8010B3BC[i][1].sprt.clut = 0x780E;
        D_8010B3BC[i][1].sprt.w = 320;
        D_8010B3BC[i][1].sprt.h = 240;
        setcode(&D_8010B3BC[i][2].sprt, 0x66);
        setlen_tag(&D_8010B3BC[i][2].sprt, 4);
        D_8010B3BC[i][2].sprt.x0 = D_8010B3BC[i][2].sprt.y0 = 0;
        D_8010B3BC[i][2].sprt.u0 = D_8010B3BC[i][2].sprt.v0 = 0;
        D_8010B3BC[i][2].sprt.clut = 0x780F;
        D_8010B3BC[i][2].sprt.w = 320;
        D_8010B3BC[i][2].sprt.h = 240;
        func_80044A68(&D_8010B434[i][1], 0, 1, getTPage(0, 1, 0x180, 0x100), 0);
        func_80044A68(&D_8010B434[i][2], 0, 1, getTPage(0, 1, 0x1C0, 0x100), 0);
    }
    D_8010B494[0] = D_8010B488[0] = 0xFF;
    D_8010B47C[0] = D_8010B47C[1] = D_8010B47C[2] = 0;
    D_8010B4A0[0] = D_8010B4A0[1] = D_8010B4A0[2] = 0;
    D_8010B488[1] = D_8010B488[2] = 0;
    D_8010B494[1] = D_8010B494[2] = 0x80;
}
#else
INCLUDE_ASM("asm/overlay/world/nonmatchings/world", world_layers_init);
#endif

/* Steps the layers' fades and links the visible ones. */
void world_layers_update(void) {
    int buf = world_frame_index();
    int i;

    for (i = 0; i < 3; i++) {
        D_8010B3BC[buf][i].tile.r0 = D_8010B3BC[buf][i].tile.g0 = D_8010B3BC[buf][i].tile.b0 = D_8010B488[i];
        if (D_8010B47C[i]) {
            D_8010B488[i] += i ? D_8010B47C[i] : (D_8010B488[0] + 0x80) * D_8010B47C[0] >> 8;
            if (D_8010B488[i] <= 0) {
                D_8010B488[i] = 0;
                D_8010B47C[i] = 0;
            } else if (D_8010B488[i] >= D_8010B494[i]) {
                D_8010B488[i] = D_8010B494[i];
                D_8010B47C[i] = 0;
            }
        }
        if (D_8010B488[i]) {
            addPrim(D_800BD130, &D_8010B3BC[buf][i]);
            addPrim(D_800BD130, &D_8010B434[buf][i]);
        }
        if (D_8010B4A0[i] && !--D_8010B4A0[i])
            world_layer_hide(i);
    }
    D_8010B3BC[buf][1].sprt.u0 = rsin((VSync(-1) << 4) & 0xFF0) >> 3;
    D_8010B3BC[buf][1].sprt.v0 = D_8010B4A0[1] << 3;
    D_8010B3BC[buf][2].sprt.u0 = rcos((VSync(-1) << 4) & 0xFF0) >> 4;
    D_8010B3BC[buf][2].sprt.v0 = D_8010B4A0[2] << 2;
}

/* Fades the screen in (layer 0 down) by speed; mode 1 subtracts its grey, else adds it. */
void world_fade_in(int speed, int mode) {
    int i;

    if (D_8010B488[0] > 0) {
        D_8010B47C[0] = -speed;
        for (i = 0; i < 2; i++)
            func_80044A68(&D_8010B434[i][0], 0, 1, getTPage(0, mode == 1 ? 2 : 1, 0x180, 0x100), 0);
    } else {
        D_8010B47C[0] = 0;
    }
}

/* Fades the screen out (layer 0 up) by speed; mode 1 subtracts its grey, else adds it. */
void world_fade_out(int speed, int mode) {
    int i;

    if (D_8010B488[0] < D_8010B494[0]) {
        D_8010B47C[0] = speed;
        for (i = 0; i < 2; i++)
            func_80044A68(&D_8010B434[i][0], 0, 1, getTPage(0, mode == 1 ? 2 : 1, 0x180, 0x100), 0);
    } else {
        D_8010B47C[0] = 0;
    }
}

/* Starts layer i fading in. */
void world_layer_show(int i) {
    D_8010B47C[i] = (D_8010B488[i] < D_8010B494[i]) << 4;
}

/* Starts layer i fading out. */
void world_layer_hide(int i) {
    D_8010B47C[i] = D_8010B488[i] > 0 ? -16 : 0;
}

/* Shows layer i for 100 frames. */
void world_layer_flash(int i) {
    world_layer_show(i);
    D_8010B4A0[i] = 100;
}

int world_fade_idle(void) {
    return !D_8010B47C[0];
}

/* Reads the palette at (0, 480) back and takes its colours apart. */
void world_palette_read(void) {
    RECT r;
    SVECTOR *c, *end;
    unsigned short *p;
    int i;

    setRECT(&r, 0, 480, 256, 1);
    func_80044064(&r, D_8010C0AC);
    DrawSync(0);
    p = D_8010C0AC;
    end = D_8010B4AC + 256;
    for (c = end - 256; c < end; c++, p++) {
        c->vx = (*p << 10) & 0x7C00;
        c->vy = (*p << 5) & 0x7C00;
        c->vz = *p & 0x7C00;
    }
    for (i = 0; i < 256; i++)
        D_8010BCAC[i] = world_random_byte() << 2;
}

#ifdef NON_MATCHING
/* NON_MATCHING: prologue scheduling only: the game computes &m before the palette pointer. */
/* Puts the palette's colours back scaled and shifted (by step n's values), with their jitter, into row 480 + n. */
void world_palette_step(int n) {
    VECTOR c;
    MATRIX m;
    RECT r;
    long flag;
    int j;
    SVECTOR *v, *end;
    unsigned short *p;
    int *jitter;

    p = D_8010C0AC;
    setRECT(&r, 0, n + 480, 256, 1);
    m.m[0][0] = m.m[1][1] = m.m[2][2] = D_800C68A8[n] << 5;
    m.m[0][1] = m.m[0][2] = m.m[1][0] = m.m[1][2] = m.m[2][0] = m.m[2][1] = 0;
    m.t[1] = m.t[0] = 0;
    m.t[2] = D_800C6868[n] << 5;
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    end = D_8010B4AC + 256;
    jitter = D_8010BCAC;
    for (v = end - 256; v < end; v++, p++) {
        RotTrans(v, &c, &flag);
        j = *jitter++;
        c.vx += j;
        c.vy += j;
        c.vz += j;
        *p = ((c.vx >> 10) & 0x1F) | ((c.vy >> 5) & 0x3E0) | (c.vz & 0x7C00);
    }
    func_80044000(&r, D_8010C0AC);
}
#else
INCLUDE_ASM("asm/overlay/world/nonmatchings/world", world_palette_step);
#endif

/* Sets up the marsh creature's 12 sprites and its state. */
void world_creature_init(void) {
    POLY_FT4 *p;
    int i, j;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 12; j++) {
            p = &D_8010C430[i][j];
            p->r0 = p->g0 = p->b0 = 0x80;
            setlen(p, 9);
            setcode(p, 0x2C);
            p->clut = j < 4 ? ((0x1E8 - j) << 6) | 4 : j < 8 ? 0x7904 : ((0x1EC - j) << 6) | 4;
            p->tpage = getTPage(0, 0, 0x3C0, 0);
            p->u2 = j < 4 ? (7 - j) << 4 : j < 8 ? 0x30 : (11 - j) << 4;
            p->v0 = p->v1 = 0xE0;
            p->u0 = p->u2;
            p->u2 = p->u0;
            p->v2 = p->v3 = p->v0 + 15;
            p->u1 = p->u3 = p->u0 + 15;
        }
    }
    D_8010C7F8 = 0;
    D_8010C7F4 = 0;
    D_8010C808 = 0;
    D_8010C804 = 0;
    D_8010C800 = 0;
    for (i = 5; i >= 0; i--)
        D_8010C80C[i].tri = 0;
}

/* Puts the whole trail at one of two starting places, by which half of the marsh the player is in. */
void world_creature_place(void) {
    VECTOR pos;
    WorldTrailPoint *p;

    world_player_get_pos(&pos);
    if (pos.vz <= 0x23A97) {
        for (p = D_8010C2AC; p < D_8010C2AC + 48; p++) {
            p->x = 0x2008;
            p->z = 0x6338;
            p->direction = p->y = 0;
        }
    } else {
        for (p = D_8010C2AC; p < D_8010C2AC + 48; p++) {
            p->x = 0x1D4C;
            p->z = 0x11F8;
            p->direction = p->y = 0;
        }
    }
    D_8010C7F0 = 0x400;
    D_8010C42C = D_8010C2AC;
}

/* Brings the marsh creature out, once. */
void world_creature_start(void) {
    if (!D_8010C804) {
        world_creature_place();
        D_8010C804 = 1;
    }
}

/* Whether it's out and the player is in its marsh's square (x 0x30000-0x3FFFF, z 0x1C000-0x2BFFF). */
int world_creature_near(void) {
    VECTOR pos;
    int in;

    world_player_get_pos(&pos);
    in = D_8010C804 && pos.vx >= 0x30000 && pos.vx <= 0x3FFFF && pos.vz >= 0x1C000 && pos.vz <= 0x2BFFF;
    return in;
}

int world_creature_side(void) {
    return D_8010C808;
}

#ifdef NON_MATCHING
/* NON_MATCHING: two operand-order swaps (addu v1, a0, v1) in the two "turned" distance sums. */
/* Moves the head a step: in the marsh towards the player (keeping a turn either way that brings it nearer), else
 * turning by a random amount for a random time. */
void world_creature_step(void) {
    SVECTOR step;
    VECTOR pos;
    WorldTrailPoint *next;
    int dx, dz, t;
    short d, turn;

    step.vx = step.vy = 0;
    step.vz = 100;
    world_turn_y(&step, D_8010C7F0);
    next = D_8010C42C + 1;
    if (next >= D_8010C2AC + 48)
        next = D_8010C2AC;
    next->x = D_8010C42C->x + step.vx;
    next->z = D_8010C42C->z + step.vz;
    next->direction = D_8010C7F0;
    if ((world_player_model_in(7) || world_player_on_chocobo()) && world_player_ground_type() == 7) {
        world_player_get_pos(&pos);
        pos.vx -= 0x34000;
        pos.vz -= 0x20000;
        dx = next->x - pos.vx;
        if (dx <= 0)
            dx = pos.vx - next->x;
        t = next->z - pos.vz > 0 ? dx + (next->z - pos.vz) : dx + (pos.vz - next->z);
        d = t;
        if (d > 300)
            turn = 300000 / d;
        else
            turn = 0;
        step.vx = step.vy = 0;
        step.vz = 100;
        world_turn_y(&step, turn + D_8010C7F0);
        dx = D_8010C42C->x + step.vx - pos.vx;
        if (dx <= 0)
            dx = pos.vx - (D_8010C42C->x + step.vx);
        dz = D_8010C42C->z + step.vz - pos.vz;
        if (dz > 0)
            dz = dx + dz;
        else
            dz = dx + (pos.vz - (D_8010C42C->z + step.vz));
        if ((short)dz < d) {
            next->x = D_8010C42C->x + step.vx;
            next->z = D_8010C42C->z + step.vz;
            next->direction = turn + D_8010C7F0;
        }
        step.vx = step.vy = 0;
        step.vz = 100;
        world_turn_y(&step, D_8010C7F0 - turn);
        dx = D_8010C42C->x + step.vx - pos.vx;
        if (dx <= 0)
            dx = pos.vx - (D_8010C42C->x + step.vx);
        dz = D_8010C42C->z + step.vz - pos.vz;
        if (dz > 0)
            dz = dx + dz;
        else
            dz = dx + (pos.vz - (D_8010C42C->z + step.vz));
        if ((short)dz < d) {
            next->x = D_8010C42C->x + step.vx;
            next->z = D_8010C42C->z + step.vz;
            next->direction = D_8010C7F0 - turn;
        }
        D_8010C7F0 = next->direction;
    } else if (D_8010C7F4-- <= 0) {
        D_8010C7F4 = (world_random_byte() + 0x40) >> 2;
        D_8010C7F8 = (world_random_byte() - 0x80) >> 2;
    }
    D_8010C42C = next;
    D_8010C7F0 += D_8010C7F8;
    if (D_8010C7F0 < 0)
        D_8010C7F0 += 0x1000;
    else if (D_8010C7F0 >= 0x1000)
        D_8010C7F0 -= 0x1000;
}
#else
INCLUDE_ASM("asm/overlay/world/nonmatchings/world", world_creature_step);
#endif

/* Draws a sprite at every fourth point of the trail. */
void world_creature_draw(void) {
    int buf = world_frame_index();
    VECTOR focus;
    WorldTrailPoint *t;
    POLY_FT4 *p;
    int d;

    world_get_focus(&focus);
    t = D_8010C42C - 1;
    if (t < D_8010C2AC)
        t = &D_8010C2AC[47];
    for (p = D_8010C430[buf]; p < D_8010C430[buf] + 12; p++) {
        t += 4;
        if (t >= D_8010C2AC + 48)
            t -= 48;
        if (!world_mesh_unpacked((t->x >> 13) + 26, (t->z >> 13) | 16))
            continue;
        d = t->x + 0x34000 - focus.vx;
        if (d < -30000 || d > 30000)
            continue;
        p->pad1 = d;
        d = t->z + 0x20000 - focus.vz;
        if (d < -30000 || d > 30000)
            continue;
        p->pad2 = d;
        world_project_shadow(300, 300, t->y - world_curve_drop(p->pad1, p->pad2) * 4, t->direction + 0x800, p, 0);
    }
}

/* Puts the head on the ground when it's on mesh m. */
void world_creature_ground(WorldMesh *m) {
    VECTOR pos;
    SVECTOR local;
    short bx, bz;

    if (!world_creature_near())
        return;
    pos.vx = D_8010C42C->x + 0x34000;
    pos.vz = D_8010C42C->z + 0x20000;
    world_mesh_of(&pos, &local, &bx, &bz);
    if (bx != m->x || bz != m->z)
        return;
    D_8010C800 = world_find_ground(m, &local, D_8010C80C, (short *)&D_8010C42C->y, 0, 0, 100);
    if (!D_8010C800)
        D_8010C42C->y = 0;
}

/* Each frame, with the player in its square: moves and draws the marsh creature; within 200 of the player (while
 * world_player_model_in(7) or world_player_on_chocobo() holds) it starts system script 7 and goes. Then notes the ground type. */
void world_creature_update(void) {
    VECTOR pos;
    int type, v, dx, d;

    world_player_get_pos(&pos);
    if (world_creature_near()) {
        if (!D_8010C800) {
            D_8010C42C->x = (D_8010C42C->x * 63 + 10000) >> 6;
            D_8010C42C->z = (D_8010C42C->z * 63 + 15000) >> 6;
            D_8010C7F0 = D_8010C42C->direction + 0x800;
        }
        D_8010C800 = 0;
        dx = pos.vx - D_8010C42C->x - 0x34000;
        if (dx <= 0)
            dx = 0x34000 - (pos.vx - D_8010C42C->x);
        d = pos.vz - D_8010C42C->z - 0x20000 > 0 ? dx + (pos.vz - D_8010C42C->z - 0x20000)
                                                 : dx + (0x20000 - (pos.vz - D_8010C42C->z));
        if (d > 200 || (!world_player_model_in(7) && !world_player_on_chocobo())) {
            world_creature_step();
        } else {
            world_script_system(7);
            D_8010C804 = 0;
        }
        world_creature_draw();
    }
    type = world_player_ground_type() & 0x1F;
    v = world_player_model();
    if (v != D_8010AE50)
        type = D_8010AE4C;
    D_8010AE50 = v;
    if (type == 7 && !D_8010AE4C)
        D_8010C808 = pos.vx > 0x36000;
    D_8010AE4C = type;
}

/* Clears the path search. */
void world_path_clear(void) {
    D_8010CA20 = 0;
    D_8010CA1C = 0;
    D_8010CA78 = 0;
    D_8010CA74 = 0;
    D_800BD144 = 0;
    D_8010CAF0 = 0;
    D_8010CA8C = 0;
    D_8010CAC0[2] = 0;
    D_8010CAC0[1] = 0;
    D_8010CAC0[0] = 0;
    D_8010CAF4 = 0;
}

/* Clears the path search's marks on mesh m, once. */
void world_path_mesh_reset(WorldMesh *m) {
    WorldMesh **p;
    WorldTriangle *t;

    if (!m)
        return;
    for (p = D_8010CA24; p < D_8010CA74; p++)
        if (*p == m)
            break;
    if (p < D_8010CA74)
        return;
    if (D_8010CA74 >= D_8010CA24 + 20)
        world_error(0x47);
    *D_8010CA74++ = m;
    for (t = m->triangles; t < m->triangles + m->triangle_count; t++)
        t->flags &= ~0x40;
}

/* Steps the path over the top triangle's edge (a, b): 0 into the next triangle (pushed), 1 blocked, 2 off the
 * mesh into the next block (D_8010CA78-D_8010CA84 say where), 3 the stack is full. */
int world_path_cross(unsigned char a, unsigned char b) {
    WorldTriangle *t;
    WorldPathStep *s;
    short ax, az, bx, bz;
    int edge = 0;
    int ret;

    for (t = D_8010CA1C->mesh->triangles; t < D_8010CA1C->mesh->triangles + D_8010CA1C->mesh->triangle_count && !edge; t++) {
        if (t == D_8010CA1C->tri)
            continue;
        if ((a == t->corner[0] && b == t->corner[1]) || (a == t->corner[1] && b == t->corner[0]))
            edge = 1;
        else if ((a == t->corner[1] && b == t->corner[2]) || (a == t->corner[2] && b == t->corner[1]))
            edge = 2;
        else if ((a == t->corner[2] && b == t->corner[0]) || (a == t->corner[0] && b == t->corner[2]))
            edge = 4;
    }
    t--;
    if (edge) {
        if (t->flags & 0x40 || (t->type & 0xE0) == 0xE0 || !((0x321B6F83 >> (t->type & 0x1F)) & 1)) {
            ret = 1;
        } else {
            t->flags |= 0x40;
            s = D_8010CA1C++;
            if (D_8010CA1C < &D_8010C83C[40]) {
                ret = 0;
                s[1].tri = t;
                s[1].tried = edge;
                s[1].mesh = s[0].mesh;
            } else {
                ret = 3;
            }
        }
    } else if (D_8010CA1C < &D_8010C83C[39]) {
        ax = D_8010CA1C->mesh->vertices[a].vx;
        az = D_8010CA1C->mesh->vertices[a].vz;
        bx = D_8010CA1C->mesh->vertices[b].vx;
        bz = D_8010CA1C->mesh->vertices[b].vz;
        D_8010CA7C = D_8010CA1C->mesh->x;
        D_8010CA80 = D_8010CA1C->mesh->z;
        D_8010CA84.vy = 0;
        ret = 2;
        if (ax < 10 && bx < 10) {
            if (--D_8010CA7C < 0)
                D_8010CA7C = 35;
            D_8010CA84.vx = 0x1FF6;
            D_8010CA84.vz = (az + bz) >> 1;
            D_8010CA78 = 1;
        } else if (az < 10 && bz < 10) {
            if (--D_8010CA80 < 0)
                D_8010CA80 = 27;
            D_8010CA84.vx = (ax + bx) >> 1;
            D_8010CA84.vz = 0x1FF6;
            D_8010CA78 = 2;
        } else if (ax > 0x1FF6 && bx > 0x1FF6) {
            if (++D_8010CA7C >= 36)
                D_8010CA7C = 0;
            D_8010CA84.vx = 10;
            D_8010CA84.vz = (az + bz) >> 1;
            D_8010CA78 = 3;
        } else if (az > 0x1FF6 && bz > 0x1FF6) {
            if (++D_8010CA80 >= 28)
                D_8010CA80 = 0;
            D_8010CA84.vx = (ax + bx) >> 1;
            D_8010CA84.vz = 10;
            D_8010CA78 = 4;
        } else {
            ret = 1;
        }
    } else {
        ret = 3;
    }
    return ret;
}

/* Whether the path should leave the top triangle by edge (a, b) rather than (b, c): the one whose midpoint is
 * nearer (0x3A681, 0x2195F), or farther from the player (x + z distances, the midpoints in the top mesh's block). */
int world_path_choose(unsigned char a, unsigned char b, unsigned char c) {
    SVECTOR *v = D_8010CA1C->mesh->vertices;
    VECTOR t;
    int bc, ab, d, e;

    if (D_8010CAF8) {
        t.vx = 0x3A681;
        t.vz = 0x2195F;
        bc = t.vx - ((v[b].vx + v[c].vx) >> 1) - (D_8010CA1C->mesh->x << 13);
        if (bc <= 0)
            bc = (D_8010CA1C->mesh->x << 13) - (t.vx - ((v[b].vx + v[c].vx) >> 1));
        ab = t.vx - ((v[a].vx + v[b].vx) >> 1) - (D_8010CA1C->mesh->x << 13);
        if (ab <= 0)
            ab = (D_8010CA1C->mesh->x << 13) - (t.vx - ((v[a].vx + v[b].vx) >> 1));
        ab = t.vz - ((v[a].vz + v[b].vz) >> 1) - (D_8010CA1C->mesh->z << 13) > 0 ? ab + (t.vz - ((v[a].vz + v[b].vz) >> 1) - (D_8010CA1C->mesh->z << 13)) : ab + ((D_8010CA1C->mesh->z << 13) - (t.vz - ((v[a].vz + v[b].vz) >> 1)));
        return ab < (t.vz - ((v[b].vz + v[c].vz) >> 1) - (D_8010CA1C->mesh->z << 13) > 0 ? bc + (t.vz - ((v[b].vz + v[c].vz) >> 1) - (D_8010CA1C->mesh->z << 13)) : bc + ((D_8010CA1C->mesh->z << 13) - (t.vz - ((v[b].vz + v[c].vz) >> 1))));
    }
    world_player_get_pos(&t);
    bc = t.vx - ((v[b].vx + v[c].vx) >> 1) - (D_8010CA1C->mesh->x << 13);
    if (bc <= 0)
        bc = (D_8010CA1C->mesh->x << 13) - (t.vx - ((v[b].vx + v[c].vx) >> 1));
    d = t.vx - ((v[a].vx + v[b].vx) >> 1) - (D_8010CA1C->mesh->x << 13);
    if (d <= 0)
        d = (D_8010CA1C->mesh->x << 13) - (t.vx - ((v[a].vx + v[b].vx) >> 1));
    ab = t.vz - ((v[a].vz + v[b].vz) >> 1) - (D_8010CA1C->mesh->z << 13);
    if (ab > 0)
        e = d + ab;
    else
        e = d + ((D_8010CA1C->mesh->z << 13) - (t.vz - ((v[a].vz + v[b].vz) >> 1)));
    return e > (t.vz - ((v[b].vz + v[c].vz) >> 1) - (D_8010CA1C->mesh->z << 13) > 0 ? bc + (t.vz - ((v[b].vz + v[c].vz) >> 1) - (D_8010CA1C->mesh->z << 13)) : bc + ((D_8010CA1C->mesh->z << 13) - (t.vz - ((v[b].vz + v[c].vz) >> 1))));
}

/* One step of the path search: leave the head's triangle by the edge that heads the right way, else the next best,
 * else back up. */
void world_path_step(void)
{
    WorldPathStep *s = D_8010CA1C;
    WorldTriangle *t;
    int res = 1;
    int edge;

    if (!s || D_8010CA78 || (D_800BD144 && !D_8010CAF8))
        goto wait;
    D_800BD144 = t = s->tri;
    switch (s->tried & 7) {
    case 0:
        edge = world_path_pick_edge(D_8010CA1C);
        D_8010CA1C->tried |= edge;
        switch (edge) {
        case 1:
            res = world_path_cross(t->corner[0], t->corner[1]);
            break;
        case 2:
            res = world_path_cross(t->corner[1], t->corner[2]);
            break;
        case 4:
            res = world_path_cross(t->corner[2], t->corner[0]);
            break;
        }
        break;
    case 6:
        D_8010CA1C->tried = 7;
        res = world_path_cross(t->corner[0], t->corner[1]);
        break;
    case 5:
        D_8010CA1C->tried = 7;
        res = world_path_cross(t->corner[1], t->corner[2]);
        break;
    case 3:
        D_8010CA1C->tried = 7;
        res = world_path_cross(t->corner[2], t->corner[0]);
        break;
    case 4:
        if (world_path_choose(t->corner[0], t->corner[1], t->corner[2])) {
            D_8010CA1C->tried = 5;
            res = world_path_cross(t->corner[0], t->corner[1]);
        } else {
            D_8010CA1C->tried = 6;
            res = world_path_cross(t->corner[1], t->corner[2]);
        }
        break;
    case 1:
        if (world_path_choose(t->corner[1], t->corner[2], t->corner[0])) {
            D_8010CA1C->tried = 3;
            res = world_path_cross(t->corner[1], t->corner[2]);
        } else {
            D_8010CA1C->tried = 5;
            res = world_path_cross(t->corner[2], t->corner[0]);
        }
        break;
    case 2:
        if (world_path_choose(t->corner[2], t->corner[0], t->corner[1])) {
            D_8010CA1C->tried = 6;
            res = world_path_cross(t->corner[2], t->corner[0]);
        } else {
            D_8010CA1C->tried = 3;
            res = world_path_cross(t->corner[0], t->corner[1]);
        }
        break;
    case 7:
        if (--D_8010CA1C < D_8010C83C)
            res = 4;
        break;
    }
    goto end;
wait:
    if (D_8010CA78 < 0) {
        D_8010CA78 = 0;
        if (--D_8010CA1C < D_8010C83C)
            res = 4;
    } else {
        D_8010CA78 = 0;
        if (D_8010CA1C)
            res = 3;
    }
end:
    if (res == 3 || res == 4) {
        s = D_8010CA1C;
        D_8010CA1C = 0;
        D_8010CA20 = s;
        if (s >= D_8010C83C + 40)
            D_8010CA20 = s - 1;
        D_8010CA8C = res == 3 ? 2 : 3;
    }
}

/* A mesh came in: if the path search waits for it, go on from the triangle it enters, with the edges on the side it
 * came from marked tried. */
void world_path_enter_mesh(WorldMesh *mesh)
{
    short y;
    WorldTriangle *t;
    int tried;

    if (!D_8010CA78 || !mesh)
        return;
    if (D_8010CA7C != mesh->x || D_8010CA80 != mesh->z)
        return;
    world_path_mesh_reset(mesh);
    if (world_find_ground(mesh, &D_8010CA84, 0, &y, &t, 0, 0) && !(t->flags & 0x40) && (t->type & 0xE0) != 0xE0
        && ((0x321B6F83 >> (t->type & 0x1F)) & 1)) {
        if (++D_8010CA1C < D_8010C83C + 40) {
            tried = 0;
            switch (D_8010CA78) {
            case 1:
                if (mesh->vertices[t->corner[0]].vx > 0x1FF6 && mesh->vertices[t->corner[1]].vx > 0x1FF6)
                    tried = 1;
                else if (mesh->vertices[t->corner[1]].vx > 0x1FF6 && mesh->vertices[t->corner[2]].vx > 0x1FF6)
                    tried = 2;
                else if (mesh->vertices[t->corner[2]].vx > 0x1FF6 && mesh->vertices[t->corner[0]].vx > 0x1FF6)
                    tried = 4;
                break;
            case 2:
                if (mesh->vertices[t->corner[0]].vz > 0x1FF6 && mesh->vertices[t->corner[1]].vz > 0x1FF6)
                    tried = 1;
                else if (mesh->vertices[t->corner[1]].vz > 0x1FF6 && mesh->vertices[t->corner[2]].vz > 0x1FF6)
                    tried = 2;
                else if (mesh->vertices[t->corner[2]].vz > 0x1FF6 && mesh->vertices[t->corner[0]].vz > 0x1FF6)
                    tried = 4;
                break;
            case 3:
                if (mesh->vertices[t->corner[0]].vx < 10 && mesh->vertices[t->corner[1]].vx < 10)
                    tried = 1;
                else if (mesh->vertices[t->corner[1]].vx < 10 && mesh->vertices[t->corner[2]].vx < 10)
                    tried = 2;
                else if (mesh->vertices[t->corner[2]].vx < 10 && mesh->vertices[t->corner[0]].vx < 10)
                    tried = 4;
                break;
            case 4:
                if (mesh->vertices[t->corner[0]].vz < 10 && mesh->vertices[t->corner[1]].vz < 10)
                    tried = 1;
                else if (mesh->vertices[t->corner[1]].vz < 10 && mesh->vertices[t->corner[2]].vz < 10)
                    tried = 2;
                else if (mesh->vertices[t->corner[2]].vz < 10 && mesh->vertices[t->corner[0]].vz < 10)
                    tried = 4;
                break;
            }
            if (!tried)
                world_error(0x48);
            D_8010CA1C->mesh = mesh;
            D_8010CA1C->tri = t;
            D_8010CA1C->tried = tried;
            D_8010CA78 = 0;
        } else
            world_error(0x49);
    } else
        D_8010CA78 = -1;
}

void world_path_start(WorldMesh *mesh, WorldTriangle *tri)
{
    VECTOR pos;

    if (D_8010CA8C != 0 && D_8010CA8C != 2 && D_8010CA8C != 3)
        return;
    D_8010CA1C = D_8010C83C;
    D_8010C83C[0].mesh = mesh;
    D_8010C83C[0].tri = tri;
    D_8010C83C[0].tried = 0;
    D_8010CA20 = 0;
    D_8010CA78 = 0;
    D_8010CA74 = D_8010CA24;
    world_path_mesh_reset(mesh);
    if (tri)
        tri->flags |= 0x40;
    D_800BD144 = 0;
    D_8010CA8C = 1;
    world_player_get_pos(&pos);
    D_8010CAF8 = pos.vx >= 0x36000 && pos.vx < 0x40000 && pos.vz >= 0x1C000 && pos.vz < 0x26000;
}

void world_path_update(void)
{
    world_path_step();
}

/* The edge of the head's triangle that faces the way to go most nearly: 1, 2 or 4 as in WorldPathStep.tried. */
int world_path_pick_edge(WorldPathStep *s)
{
    VECTOR centre, mid, from;
    WorldTriangle *t = s->tri;
    SVECTOR *v = s->mesh->vertices;
    int edge = 1;
    int heading, d, best;

    world_get_yaw();
    centre.vx = (v[t->corner[0]].vx + v[t->corner[1]].vx + v[t->corner[2]].vx) / 3;
    centre.vz = (v[t->corner[0]].vz + v[t->corner[1]].vz + v[t->corner[2]].vz) / 3;
    if (D_8010CAF8) {
        from.vx = (s->mesh->x << 13) + centre.vx;
        from.vz = (s->mesh->z << 13) + centre.vz;
        mid.vx = 0x3A681;
        mid.vz = 0x2195F;
        heading = world_angle_to(&from, &mid);
    } else
        heading = world_get_yaw();
    mid.vx = (v[t->corner[0]].vx + v[t->corner[1]].vx) >> 1;
    mid.vz = (v[t->corner[0]].vz + v[t->corner[1]].vz) >> 1;
    best = (world_angle_to(&centre, &mid) - heading) & 0xFFF;
    if (best >= 0x800)
        best = 0x1000 - best;
    mid.vx = (v[t->corner[1]].vx + v[t->corner[2]].vx) >> 1;
    mid.vz = (v[t->corner[1]].vz + v[t->corner[2]].vz) >> 1;
    d = (world_angle_to(&centre, &mid) - heading) & 0xFFF;
    if (d >= 0x800)
        d = 0x1000 - d;
    if (d < best) {
        best = d;
        edge = 2;
    }
    mid.vx = (v[t->corner[2]].vx + v[t->corner[0]].vx) >> 1;
    mid.vz = (v[t->corner[2]].vz + v[t->corner[0]].vz) >> 1;
    d = (world_angle_to(&centre, &mid) - heading) & 0xFFF;
    if (d >= 0x800)
        d = 0x1000 - d;
    if (d < best)
        edge = 4;
    return edge;
}

void world_path_step_pos(WorldPathStep *s, VECTOR *out)
{
    WorldTriangle *t;
    SVECTOR *v;

    if (!out)
        return;
    t = s->tri;
    v = s->mesh->vertices;
    out->vx = (v[t->corner[0]].vx + v[t->corner[1]].vx + v[t->corner[2]].vx) / 3 + (s->mesh->x << 13);
    out->vy = 0;
    out->vz = (v[t->corner[0]].vz + v[t->corner[1]].vz + v[t->corner[2]].vz) / 3 + (s->mesh->z << 13);
}

/* Start the current entity (or, mode 3, the wild chocobo) along the trail the search found. */
void world_walk_start(int mode)
{
    VECTOR pos;
    int id, i;

    if (D_8010CA8C != 2)
        return;
    id = world_current_model();
    i = id == 0x29 ? 1 : (id == 0x2A) * 2;
    switch (mode) {
    case 1:
        D_8010CAC0[i] = D_8010CA20;
        D_8010CACC[i] = 5;
        world_path_step_pos(D_8010CAC0[i], &pos);
        world_place_entity(&pos);
        break;
    case 2:
        D_8010CAC0[i] = &D_8010C83C[2] < D_8010CA20 ? &D_8010C83C[2] : D_8010CA20;
        D_8010CACC[i] = 7;
        world_path_step_pos(D_8010CAC0[i], &pos);
        world_place_entity(&pos);
        break;
    case 3:
        D_8010CAC0[i] = D_8010C83C < D_8010CA20 ? D_8010C83C : D_8010CA20;
        world_select_entity(4);
        world_path_step_pos(D_8010CAC0[i], &pos);
        world_place_entity(&pos);
        D_8010CACC[i] = 7;
        break;
    }
    D_8010CAF0 = mode;
}

/* The walk along the trail is over: put the walker away as world_walk_start's mode says. */
void world_walk_end(int kind)
{
    world_select_entity(D_8010CAF0 == 3 ? 4 : kind == 1 ? 0x29 : kind == 2 ? 0x2A : 0x26);
    switch (D_8010CAF0) {
    case 3:
        world_free_current();
        D_8010CAF0 = 0;
        break;
    case 1:
        if (world_current_has_rider()) {
            world_set_player();
            world_set_boarding();
        } else
            world_script_call(world_current_model(), 5);
        break;
    case 2:
        world_free_current_rider();
        world_free_current();
        break;
    }
}

/* Walk each walker one frame along the trail: toward the centre of its next triangle (halfway to the one after),
 * taking the next once it stops getting closer. */
void world_walk_update(void)
{
    SVECTOR step;
    VECTOR pos, next;
    int i, d;
    int *p;

    for (i = 0; i < 3; i++) {
        if (!D_8010CACC[i])
            continue;
        world_select_entity(D_8010CAF0 == 3 ? 4 : i == 1 ? 0x29 : i == 2 ? 0x2A : 0x26);
        world_entity_get_pos(&pos);
        if (D_8010CACC[i] & 4) {
            if (!pos.vx && !pos.vz) {
                world_path_step_pos(D_8010CAC0[i], &pos);
                world_place_entity(&pos);
            } else
                D_8010CACC[i] += 4;
            continue;
        }
        if (!(D_8010CACC[i] & 8))
            continue;
        if (D_8010CACC[i] & 1) {
            D_8010CACC[i] &= ~1;
            D_8010CAC0[i] += (D_8010CACC[i] & 2) - 1;
            world_path_step_pos(D_8010CAC0[i], &D_8010CA90[i]);
            if (D_8010CAC0[i] > D_8010C83C && D_8010CAC0[i] < D_8010CA20) {
                world_path_step_pos(D_8010CAC0[i] + (D_8010CACC[i] & 2) - 1, &next);
                D_8010CA90[i].vx = (next.vx + D_8010CA90[i].vx) >> 1;
                D_8010CA90[i].vz = (next.vz + D_8010CA90[i].vz) >> 1;
            }
            D_8010CAD8[i] = world_angle_to(&pos, &D_8010CA90[i]);
            D_8010CAE4[i] = 0x7FFF;
        }
        step.vy = 0;
        step.vx = 0;
        step.vz = 120;
        world_entity_set_dir(D_8010CAD8[i]);
        world_turn_y(&step, D_8010CAD8[i]);
        world_entity_move(step.vx, step.vz);
        d = ABS_DIFF(pos.vx, D_8010CA90[i].vx) + ABS_DIFF(pos.vz, D_8010CA90[i].vz);
        if (d > D_8010CAE4[i]) {
            p = &D_8010CACC[i];
            *p = *p & 2 ? (D_8010CAC0[i] < D_8010CA20 ? *p | 1 : 0)
                        : (D_8010CAC0[i] > &D_8010C83C[i] + (i > 0) ? D_8010CACC[i] | 1 : 0);
        }
        D_8010CAE4[i] = d;
        if (D_8010CAF8 && ABS_DIFF(pos.vx, 0x3A681) + ABS_DIFF(pos.vz, 0x2195F) < 2000)
            D_8010CACC[i] = 0;
        if (D_8010CACC[i])
            continue;
        world_walk_end(i);
        if (D_8010CAF0 == 2 && (i == 2 || (i == 1 && !world_select_entity(0x2A)))) {
            world_set_camera_control(0);
            world_set_controls(1, 5);
        }
    }
}

void world_path_frame(void)
{
    world_path_update();
    if (D_8010CAF4) {
        if (D_8010CA8C == 3) {
            D_8010CAF4 = 0;
            D_8010CA8C = 0;
            world_set_controls(1, 5);
        } else if (D_8010CA8C == 2) {
            world_set_camera_control(1);
            world_set_distance_target(6000);
            world_set_tilt_target(1500);
            world_script_system(8);
            D_8010CAF4 = 0;
        }
    }
    if (D_8010CAF0 == 3 && (D_8010CA8C == 2 || D_8010CA8C == 3) && !D_8010CACC[0] && !D_8010CACC[1])
        world_walk_start(3);
    world_walk_update();
}

void world_walk_set_mode(int v)
{
    D_8010CAF0 = v;
}

int world_path_result(void)
{
    if (D_8010CA8C != 2)
        return -(D_8010CA8C == 3);
    return 1;
}

int world_walk_busy(void)
{
    return D_8010CACC[0] || D_8010CACC[1] || D_8010CACC[2];
}

void world_path_request(void)
{
    D_8010CAF4 = 1;
    if (D_8010CA8C != 1)
        D_8010CA8C = 0;
}

void world_visitor_init(int v)
{
    D_8010CAFC = v;
    D_8010CB10 = 0;
    D_8010CB0C = 0;
    D_8010CB08 = 0;
    D_8010CB04 = 0;
    D_8010CB00 = 0;
}

int world_visitor_update(int run, int show)
{
    VECTOR pos;
    SVECTOR off;
    int dir = world_get_yaw();
    int yaw = dir;

    if (D_8010CB04 == D_8010CB08) {
        D_8010CB10 = world_entity_facing() + dir;
        world_layer_flash(1);
        world_layer_flash(2);
    } else if (D_8010CB04 < D_8010CB08)
        world_entity_aim(D_8010CB10 - dir);
    D_8010CB04 -= run || D_8010CB04 < D_8010CB08;
    if (D_8010CB04 <= 0) {
        D_8010CB04 = D_8010CB0C = world_random_byte() + 0x80;
        D_8010CB08 = (world_random_byte() >> 3) + 0x40;
        D_8010CB00 = ((world_random_byte() & 2) - 1) << 4;
    }
    if (D_8010CB04 >= D_8010CB08 && show) {
        if (!world_select_entity(D_8010CAFC + 0x15)) {
            world_new_entity();
            world_entity_set_model(D_8010CAFC + 0x15);
        }
        off.vy = 0;
        off.vx = 0;
        off.vz = 300;
        D_8010CAFC = (D_8010CAFC + 1) % 3;
        dir = -yaw;
        world_turn_y(&off, dir);
        world_player_get_pos(&pos);
        pos.vx += off.vx;
        pos.vz += off.vz;
        world_place_entity(&pos);
        world_entity_face(dir);
        world_select_player();
    }
    return D_8010CB04 < D_8010CB08 ? D_8010CB00 : 0;
}

int world_visitor_next(void)
{
    return D_8010CAFC;
}

void world_spots_load(unsigned int v)
{
    D_800C68E8[0].count = v & 0xFF;
    D_800C68E8[1].count = (v >> 8) & 0xFF;
    D_800C68E8[2].count = (v >> 16) & 0xFF;
    D_8010CB14 = v >> 24;
    D_8010CB1C = 0;
    D_8010CB18 = 0;
}

int world_spots_save(void)
{
    return D_800C68E8[0].count | D_800C68E8[1].count << 8 | D_800C68E8[2].count << 16 | D_8010CB14 << 24;
}

WorldSpot *world_spot_at(short mx, short mz)
{
    return mx == 5 && mz == 0x12 ? &D_800C68E8[0]
         : mx == 4 && mz == 0x11 ? &D_800C68E8[1]
         : mx == 4 && mz == 0xE  ? &D_800C68E8[2] : 0;
}

#define MESH_V ((SVECTOR *)0x1F800000) /* the mesh being drawn's vertices, copied to the scratchpad */
/* The ground of the mesh (mx, mz) sways if it holds a stirred-up spot: its vertices tilt about a point 20000 below,
 * and the party is pushed: toward the spot (world_get_wide_probes), else by the tilt, more the nearer it stands. */
void world_spot_sway(short mx, short mz)
{
    SVECTOR rot, v;
    VECTOR t, r;
    MATRIX m;
    WorldSpot *s;
    signed char *vi;
    int ang, k, i;

    s = world_spot_at(mx, mz);
    if (s && s->count) {
        rot.vx = 0;
        ang = (D_8010CB14 << 6) & 0xFFF;
        rot.vy = s->dir;
        D_8010CB14++;
        rot.vz = s->count * rsin(ang) >> 17;
        RotMatrix(&rot, &m);
        SetRotMatrix(&m);
        t.vz = 0;
        t.vx = 0;
        t.vy = 20000;
        TransMatrix(&m, &t);
        SetTransMatrix(&m);
        for (vi = s->verts; vi < s->verts + 12; vi++) {
            i = *vi;
            if (i < 0)
                break;
            v.vx = 0;
            v.vy = MESH_V[i].vy - 20000;
            v.vz = 0;
            gte_ldv0(&v);
            gte_rt();
            gte_stlvnl(&t);
            MESH_V[i].vx += t.vx;
            MESH_V[i].vy = t.vy;
            MESH_V[i].vz += t.vz;
        }
        world_player_get_pos(&t);
        world_mesh_of(&t, &v, 0, 0);
        if (world_get_wide_probes()) {
            SVECTOR push = {0, 0, 40};

            world_turn_y(&push, world_atan2(s->x - v.vx, s->z - v.vz));
            D_8010CB18 = push.vx;
            D_8010CB1C = push.vz;
        } else {
#define NEAR (0xDAC - (v.vx - s->x > 0 ? v.vx - s->x : s->x - v.vx) - (v.vz - s->z > 0 ? v.vz - s->z : s->z - v.vz))
            k = NEAR < 0 ? 0 : s->count * NEAR >> 12;
#undef NEAR
            rot.vx = 0;
            rot.vy = s->dir;
            rot.vz = k * rcos(ang) >> 16;
            RotMatrix(&rot, &m);
            SetRotMatrix(&m);
            v.vx = 0;
            v.vz = 0;
            v.vy = t.vy - 20000;
            gte_ldv0(&v);
            gte_rt();
            gte_stlvnl(&r);
            D_8010CB18 = r.vx >> 4;
            D_8010CB1C = r.vz >> 4;
        }
    } else {
        D_8010CB1C = 0;
        D_8010CB18 = 0;
    }
}

/* the push the spot under the party gives this frame */

void world_spot_push(int *x, int *z)
{
    if (x)
        *x += D_8010CB18;
    if (z)
        *z += D_8010CB1C;
}

void world_spots_update(void)
{
    int pos[4];
    short mx, mz;
    WorldSpot *s;

    if (world_player_ground_type() == 0xE && (func_8001C8D4() & 0xF000)) {
        world_player_get_pos((VECTOR *)pos);
        world_mesh_of((VECTOR *)pos, 0, &mx, &mz);
        s = world_spot_at(mx, mz);
        if (s && s->count < 100)
            s->count += 10;
        world_loop_effect(0xCB);
    }
    for (s = D_800C68E8; s < D_800C68E8 + 3; s++) {
        s->count -= s->count > 0;
        if (s->count == 1)
            world_loop_effect(-0xCB);
    }
}

void world_fx_init(void)
{
    int i;

    for (i = 0; i < 31; i++)
        D_8010CB24[i].next = &D_8010CB24[i + 1];
    D_8010CB24[i].next = 0;
    D_8010D9A4 = D_8010CB24;
    D_8010D9B0 = 0;
    D_8010D9AC = 0;
    D_8010D9A8 = 0;
    D_8010D9B4 = 0;
    for (i = 0; i < 2; i++)
        D_8010D9B8[i].period = 0;
}

/* Start an effect of the given type from the scratchpad (FX_POS etc.): its speed turned by yaw, its place by dir. */
void world_fx_start(short dir, short yaw, short type, unsigned char fall)
{
    MATRIX m;
    SVECTOR rot;
    VECTOR v;
    Fx *e = D_8010D9A4;
    int i;

    if (!e)
        return;
    D_8010D9A4 = e->next;
    e->next = D_8010D9A8;
    D_8010D9A8 = e;
    m.t[0] = m.t[1] = m.t[2] = 0;
    SetTransMatrix(&m);
    rot.vz = 0;
    rot.vx = 0;
    rot.vy = yaw;
    RotMatrix(&rot, &m);
    SetRotMatrix(&m);
    gte_ldv0(FX_VEL);
    gte_rt();
    gte_stlvnl(&v);
    e->vx = v.vx;
    e->vy = v.vy;
    e->vz = v.vz;
    e->pos = *FX_POS;
    rot.vy = dir;
    RotMatrix(&rot, &m);
    SetRotMatrix(&m);
    gte_ldv0(FX_OFF);
    gte_rt();
    gte_stlvnl(&v);
    e->pos.vx = FX_POS->vx + v.vx;
    e->pos.vy = FX_POS->vy + v.vy;
    e->pos.vz = FX_POS->vz + v.vz;
    e->dir = FX_DIR ^ 0x800;
    e->fall = fall;
    e->kind = D_800C6924[type][0];
    e->turn = D_800C6924[type][1];
    e->frames = D_800C6A10[e->kind].frames & 0x7F;
    e->pos.pad = 0;
    for (i = 0; i < 2; i++) {
        SetPolyFT4(&e->poly[i]);
        e->poly[i].r0 = e->poly[i].g0 = e->poly[i].b0 = e->shade =
            (D_800C6A10[e->kind].mode & 0x1C) != 8 ? 0x80 : 0;
    }
}

/* Build an effect's quad: its corners turned by the rotation already set (flat: lying in x and z, else upright),
 * then placed at pos under the camera and linked at its nearest corner's depth. */
void world_fx_quad(POLY_FT4 *p, FxKind *k, SVECTOR *pos, short flat)
{
    SVECTOR c, q0, q1, q2, q3;
    VECTOR t, r;
    MATRIX m;
    int z[3];
    int d, zmin; /* d: the page, then the triangle's nearest depth */
    unsigned int *ot;

    t.vx = t.vy = t.vz = 0;
    TransMatrix(&m, &t);
    SetTransMatrix(&m);
    c.vx = -k->w * 8;
    if (flat) {
        c.vy = 0;
        c.vz = -k->h * 8;
    } else {
        c.vy = -k->h * 8;
        c.vz = 0;
    }
    gte_ldv0(&c);
    gte_rt();
    gte_stlvnl(&r);
    q0.vx = r.vx;
    q0.vy = r.vy;
    q0.vz = r.vz;
    c.vx += k->w * 16;
    gte_ldv0(&c);
    gte_rt();
    gte_stlvnl(&r);
    q1.vx = r.vx;
    q1.vy = r.vy;
    q1.vz = r.vz;
    if (flat)
        c.vz += k->h * 16;
    else
        c.vy += k->h * 16;
    gte_ldv0(&c);
    gte_rt();
    gte_stlvnl(&r);
    q3.vx = r.vx;
    q3.vy = r.vy;
    q3.vz = r.vz;
    c.vx -= k->w * 16;
    gte_ldv0(&c);
    gte_rt();
    gte_stlvnl(&r);
    q2.vx = r.vx;
    q2.vy = r.vy;
    q2.vz = r.vz;
    p->u0 = p->u2 = k->u0;
    p->u1 = p->u3 = k->u1;
    p->v0 = p->v1 = k->v0;
    p->v2 = p->v3 = k->v1;
    p->clut = k->clut;
    if (func_80043CC0() == 1 || func_80043CC0() == 2)
        d = (k->mode & 3) << 7 | 0x2A;
    else
        d = (k->mode & 3) << 5 | 0x1A;
    p->tpage = d;
    p->code |= 2;
    world_camera_matrix();
    gte_ldv0(pos);
    gte_rt();
    gte_stlvnl(&r);
    TransMatrix(&m, &r);
    SetTransMatrix(&m);
    gte_ldv3(&q0, &q1, &q2);
    gte_rtpt();
    gte_stsxy3(&p->x0, &p->x1, &p->x2);
    gte_stsz3(&z[0], &z[1], &z[2]);
    d = z[0];
    if (z[1] < d)
        d = z[1];
    if (z[2] < d)
        d = z[2];
    z[0] = d;
    gte_ldv0(&q3);
    gte_rtps();
    gte_stsxy(&p->x3);
    gte_stsz(&z[1]);
    zmin = z[0];
    if (z[1] < zmin)
        zmin = z[1];
    z[0] = zmin >>= 4;
    if (zmin >= 0 && zmin < 0x1000) {
        ot = D_800BD130 + zmin;
        addPrim(ot, p);
    }
}

/* Draw the live effects near the camera's focus: turned ones by their facing, the rest facing the camera. */
void world_fx_draw(void)
{
    VECTOR focus;
    SVECTOR pos, rot;
    MATRIX turn, face, yaw;
    Fx *e;
    int dx, dy, dz;

    rot.vx = 0;
    rot.vy = -world_get_yaw();
    rot.vz = 0;
    RotMatrixYXZ(&rot, &yaw);
    rot.vx = -world_get_pitch();
    RotMatrixYXZ(&rot, &face);
    world_get_focus(&focus);
    for (e = D_8010D9A8; e; e = e->next) {
        dx = e->pos.vx - focus.vx;
        dy = e->pos.vy - D_80116508;
        dz = e->pos.vz - focus.vz;
        if (dx <= -30000 || dx >= 30000 || dz <= -30000 || dz >= 30000)
            continue;
        pos.vx = dx;
        pos.vy = dy - world_curve_drop(dx, dz);
        pos.vz = dz;
        if (e->turn) {
            rot.vz = 0;
            rot.vx = 0;
            rot.vy = e->dir;
            RotMatrix(&rot, &turn);
            SetRotMatrix(&turn);
        } else
            SetRotMatrix(&face);
        world_fx_quad(&e->poly[world_frame_index()], &D_800C6A10[e->kind], &pos, e->turn);
    }
}

/* Move and fade the live effects one frame; one whose last frame ends goes on the ended list (a looping one, mode
 * 0x18, starts its run over). */
void world_fx_update(void)
{
    Fx *e = D_8010D9A8;
    Fx *prev = 0;
    FxKind *k;
    POLY_FT4 *p;
    int h;

    while (e) {
        p = &e->poly[world_frame_index()];
        e->pos.vx += e->vx;
        e->pos.vy += e->vy;
        e->pos.vz += e->vz;
        e->vy -= e->fall;
        k = &D_800C6A10[e->kind];
        if (k->mode == 2)
            p->r0 = p->g0 = p->b0 = --e->shade;
        else
            switch (k->mode & 0x1C) {
            case 4:
                e->shade -= 12;
                if (e->shade < 0)
                    e->shade = 0;
                p->r0 = p->g0 = p->b0 = e->shade;
                k->w = k->h += 16;
                break;
            case 8:
                if (!e->pos.pad) {
                    if ((p->r0 = p->g0 = p->b0 = e->shade += 8) >= 0x80)
                        e->pos.pad = 1;
                    break;
                }
                e->shade -= 8;
                if (e->shade < 0)
                    e->shade = 0;
                p->r0 = p->g0 = p->b0 = e->shade;
                break;
            case 0xC:
                if (!e->pos.pad) {
                    e->pos.pad = 1;
                    e->vy = 200;
                    e->fall = 30;
                }
                break;
            case 0x10:
                e->shade -= 16;
                if (e->shade < 0)
                    e->shade = 0;
                p->r0 = p->g0 = p->b0 = e->shade;
                break;
            case 0x14:
                e->shade -= 8;
                if (e->shade < 0)
                    e->shade = 0;
                p->r0 = p->g0 = p->b0 = e->shade;
                break;
            case 0x18:
                h = k->h;
                k->w = k->h = k->w < 0x20 ? (k->w & 0xF ? h + 3 : h - 5) : h;
                break;
            }
        if (!--e->frames) {
            e->frames = D_800C6A10[++e->kind].frames;
            if (e->frames & 0x80) {
                if ((k->mode & 0x1C) == 0x18) {
                    for (;;) {
                        e->frames = D_800C6A10[--e->kind].frames;
                        if (e->frames & 0x80)
                            break;
                    }
                    e->frames &= 0x7F;
                } else {
                    if (prev)
                        prev->next = e->next;
                    else
                        D_8010D9A8 = e->next;
                    e->next = D_8010D9AC;
                    D_8010D9AC = e;
                    if (!D_8010D9B0)
                        D_8010D9B0 = e;
                    e = prev ? prev->next : D_8010D9A8;
                    continue;
                }
            }
        }
        prev = e;
        e = e->next;
    }
    D_8010D9B4++;
}

#ifdef NON_MATCHING
/* NON_MATCHING: in the model 6 branch the effect type and the 0x1F800018 address take each other's
 * register (s1/s2). */
/* An entity's effects for this frame (moving: it moved): the Highwind's spray and wake, footprints and splashes by
 * ground type for the party and the chocobos, the buggy's dust, the boats' wakes. */
void world_fx_entity(WorldEntity *ent, int moving)
{
    VECTOR r;
    SVECTOR tilt;
    MATRIX m;
    int dir, ground, roll, a, b, d, type;

    dir = ent->dir + ent->dir_add;
    ground = ent->ground_type & 0x1F;
    FX_DIR = dir;
    *FX_POS = ent->prev;
    FX_VEL->vz = 0;
    FX_VEL->vy = 0;
    FX_VEL->vx = 0;
    FX_OFF->vz = 0;
    FX_OFF->vy = 0;
    FX_OFF->vx = 0;
    if (ent->model == 3) {
        if (moving && world_container_flag() && world_get_zoom_dir() >= 0
            && ABS_DIFF(ent->pos.vx, ent->prev.vx) + ABS_DIFF(ent->pos.vz, ent->prev.vz) > 100) {
            a = D_8010D9B4 % 3;
            b = D_8010D9B4 % 6;
            roll = world_get_roll();
            d = dir + roll * 4;
            *FX_POS = ent->pos;
            FX_OFF->vx = 300;
            FX_OFF->vy = 400 - (roll < 0 ? 0 : roll);
            FX_OFF->vz = -90;
            world_fx_start(d, 0, roll * 4 >= 200 ? a + 0x27 : a + 0x24, 0);
            world_fx_start(d, 0, b + 0x32, 0);
            FX_OFF->vx = -300;
            FX_OFF->vy = (roll > 0 ? 0 : roll) + 400;
            world_fx_start(d, 0, roll * 4 > -200 ? a + 0x27 : a + 0x24, 0);
            world_fx_start(d, 0, b + 0x32, 0);
            FX_OFF->vy = 300;
            FX_OFF->vx = 0;
            FX_OFF->vz = -300;
            world_fx_start(d, 0, a + 0x2A, 0);
            world_fx_start(d, 0, b + 0x32, 0);
        }
        if (ground >= 3 && ground < 8 && ent->pos.vy < ent->height + 1000 && !(ent->frame % 3)) {
            FX_OFF->vz = 0;
            FX_OFF->vy = 0;
            FX_OFF->vx = 0;
            FX_VEL->vx = (ent->pos.vx - ent->prev.vx) >> 1;
            FX_VEL->vy = 50;
            FX_VEL->vz = (ent->pos.vz - ent->prev.vz) >> 1;
            if ((FX_VEL->vx < 0 ? -FX_VEL->vx : FX_VEL->vx)
                    + (FX_VEL->vz < 0 ? -FX_VEL->vz : FX_VEL->vz) >= 26) {
                FX_POS->vx -= FX_VEL->vx * 4;
                FX_POS->vy = ent->height;
                FX_POS->vz -= FX_VEL->vz * 4;
                world_fx_start(0, 0x700, 0, 0);
                world_fx_start(0, 0x900, 1, 0);
            }
        }
        return;
    }
    if (moving && world_model_is_chocobo(ent->model) && (ent->frame == 2 || ent->frame == 14) && ((0x1110701 >> ground) & 1)) {
        FX_VEL->vx = ent->pos.vx - ent->prev.vx;
        FX_VEL->vy = 100;
        FX_VEL->vz = ent->pos.vz - ent->prev.vz;
        FX_POS->vx -= FX_VEL->vx;
        FX_POS->vy += 100;
        FX_POS->vz -= FX_VEL->vz;
        world_fx_start(0, 0x800, ground == 10 ? 5 : 6, 50);
        return;
    }
    if (ground == 10 && world_get_map() != 3 && moving) {
        if (world_bit(7, ent->model) && (ent->frame == 1 || ent->frame == 8)) {
            FX_OFF->vz = 40;
            world_fx_start(ent->frame >> 3 ? dir + 0x400 : dir + 0xC00, 0, ent->frame >> 3 ? 2 : 3, 0);
            return;
        }
        if (world_model_is_chocobo(ent->model) && (ent->frame == 1 || ent->frame == 13)) {
            FX_OFF->vz = 120;
            world_fx_start(ent->frame >> 3 ? dir + 0xC00 : dir + 0x400, 0, 4, 0);
        }
        return;
    }
    if (world_bit(7, ent->model) && ((ground & 0xF) == 8 || ground == 0x1C) && (ent->frame == 1 || ent->frame == 8)) {
        FX_VEL->vx = 0;
        FX_VEL->vy = 20;
        FX_VEL->vz = 0;
        world_fx_start(0, 0, 8, 0);
        return;
    }
    if (world_bit(0x20, ent->model) && !world_player_held()) {
        if (!moving || ent->frame % 3)
            return;
        FX_OFF->vx = 400;
        world_fx_start(dir, 0, 9, 0);
        FX_OFF->vx = -500;
        world_fx_start(dir, 0, 9, 0);
        return;
    }
    if (moving && (world_bit(7, ent->model) || world_model_is_chocobo(ent->model)) && (ground == 1 || ground == 0x19)
        && !(ent->frame % 3)) {
        FX_POS->vy += 300;
        world_fx_start(dir, 0, 10, 0);
        return;
    }
    if (world_bit(7, ent->model) && ground == 7) {
        if (moving && (ent->frame == 1 || ent->frame == 8)) {
            FX_VEL->vx = ent->pos.vx - ent->prev.vx;
            FX_VEL->vz = ent->pos.vz - ent->prev.vz;
            world_fx_start(0, 0x800, 12, 0);
        }
        return;
    }
    if (!moving)
        return;
    if (world_model_is_chocobo(ent->model) && ground >= 3 && ground < 8 && (ent->frame == 1 || ent->frame == 13)) {
        FX_OFF->vz = -100;
        world_fx_start(dir, 0, 13, 0);
        return;
    }
    if (!moving)
        return;
    if (ent->model == 6) {
        if ((ground == 1 || ground == 0x19) && !(ent->frame % 3)) {
            FX_POS->vy += 300;
            world_fx_start(0, 0, 14, 0);
            return;
        }
        if (ent->frame % 3)
            return;
        type = ground == 4 ? 15 : 16;
        FX_VEL->vy = 20;
        FX_OFF->vy = 100;
        FX_OFF->vz = -300;
        FX_OFF->vx = 150;
        m.t[0] = m.t[1] = m.t[2] = 0;
        SetTransMatrix(&m);
        m.m[0][0] = m.m[1][1] = m.m[2][2] = 0x1000;
        m.m[0][1] = m.m[0][2] = m.m[1][0] = m.m[1][2] = m.m[2][0] = m.m[2][1] = 0;
        world_get_tilt(&tilt);
        RotMatrixY(dir, &m);
        RotMatrixX(tilt.vx, &m);
        RotMatrixZ(tilt.vz, &m);
        SetRotMatrix(&m);
        gte_ldv0(FX_OFF);
        gte_rt();
        gte_stlvnl(&r);
        FX_OFF->vx = r.vx;
        FX_OFF->vy = r.vy;
        FX_OFF->vz = r.vz;
        world_fx_start(0, 0, type, 10);
        SetRotMatrix(&m);
        FX_OFF->vx = -150;
        FX_OFF->vy = 100;
        FX_OFF->vz = -300;
        gte_ldv0(FX_OFF);
        gte_rt();
        gte_stlvnl(&r);
        FX_OFF->vx = r.vx;
        FX_OFF->vy = r.vy;
        FX_OFF->vz = r.vz;
        world_fx_start(0, 0, type, 10);
        return;
    }
    if (ent->model == 13) {
        if (world_get_map() == 2 && !(ent->frame & 7)) {
            FX_OFF->vy = 200;
            FX_OFF->vz = -400;
            FX_VEL->vy = 50;
            world_fx_start(dir, dir, 0x11, 0);
            return;
        }
        if (world_get_map())
            return;
        FX_OFF->vy = 240;
        FX_OFF->vz = -500;
        world_fx_start(dir, 0, (D_8010D9B4 & 3) + 0x2D, 0);
        return;
    }
    /* the model and its frame's low bits read as one word */
    if ((*(unsigned int *)&ent->model & 0x0F0000FF) == 0x1E) {
        FX_OFF->vx = 600;
        FX_OFF->vy = 1000;
        FX_OFF->vz = -400;
        FX_VEL->vy = 50;
        world_fx_start(dir, dir, 0x11, 0);
        FX_OFF->vx = -600;
        FX_OFF->vy = 1000;
        FX_OFF->vz = -400;
        FX_VEL->vy = 50;
        world_fx_start(dir, dir, 0x11, 0);
        return;
    }
    if ((*(unsigned int *)&ent->model & 0x030000FF) == 8) {
        FX_OFF->vz = -700;
        world_fx_start(dir, 0, 0x12, 0);
    }
}
#else
INCLUDE_ASM("asm/overlay/world/nonmatchings/world", world_fx_entity);
#endif

/* Effect 7 at the player, rising. */
void world_fx_player_puff(void)
{
    FxKind *k;

    FX_VEL->vx = 0;
    FX_VEL->vy = 50;
    FX_VEL->vz = 0;
    FX_DIR = 0;
    world_player_get_pos(FX_POS);
    FX_OFF->vz = 0;
    FX_OFF->vy = 0;
    FX_OFF->vx = 0;
    world_fx_start(0, 0, 7, 0);
    k = &D_800C6A10[D_800C6924[7][0]];
    k->w = k->h = 16;
}

/* Start effect `type` (1-6, 20-23) at an entity. */
void world_fx_at_entity(WorldEntity *ent, int type)
{
    FxKind *k;
    int r;

    FX_DIR = ent->dir;
    *FX_POS = ent->prev;
    FX_VEL->vz = 0;
    FX_VEL->vy = 0;
    FX_VEL->vx = 0;
    FX_OFF->vz = 0;
    FX_OFF->vy = 0;
    FX_OFF->vx = 0;
    switch (type) {
    case 20:
    case 21:
    case 22:
        FX_OFF->vy = !world_get_view() ? 600 : 300;
        FX_OFF->vz = -200;
        world_fx_start(ent->dir, 0, type, 0);
        break;
    case 23:
        FX_OFF->vy = !world_get_view() ? 600 : 300;
        FX_OFF->vz = -200;
        FX_VEL->vy = 50;
        world_fx_start(ent->dir, 0, type, 0);
        break;
    case 1:
        /* a ring of eight puffs */
        FX_DIR = 0;
        FX_OFF->vz = 500;
        FX_VEL->vz = 30;
        world_fx_start(0, 0, 0x1C, 0);
        FX_OFF->vz = -500;
        FX_VEL->vz = -30;
        world_fx_start(0, 0, 0x20, 0);
        FX_OFF->vz = 0x161;
        FX_VEL->vz = 0x15;
        FX_OFF->vx = 0x161;
        FX_VEL->vx = 0x15;
        world_fx_start(0, 0, 0x23, 0);
        FX_OFF->vx = -0x161;
        FX_VEL->vx = -0x15;
        world_fx_start(0, 0, 0x1D, 0);
        FX_OFF->vz = -0x161;
        FX_VEL->vz = -0x15;
        world_fx_start(0, 0, 0x1F, 0);
        FX_OFF->vx = 0x161;
        FX_VEL->vx = 0x15;
        world_fx_start(0, 0, 0x21, 0);
        FX_OFF->vz = 0;
        FX_VEL->vz = 0;
        FX_OFF->vx = 500;
        FX_VEL->vx = 30;
        world_fx_start(0, 0, 0x22, 0);
        FX_OFF->vx = -500;
        FX_VEL->vx = -30;
        world_fx_start(0, 0, 0x1E, 0);
        break;
    case 2:
        r = world_random_byte() << 4;
        FX_VEL->vx = rcos(r) >> 6;
        FX_VEL->vy = 120;
        FX_OFF->vz = 500;
        world_fx_start(r, 0, 0x31, 20);
        break;
    case 3:
        FX_OFF->vy = 300;
        FX_OFF->vz = -1000;
        FX_VEL->vy = 20;
        FX_VEL->vz = -10;
        world_fx_start(ent->dir, ent->dir + (world_random_byte() - 0x80) * 8, 0x38, 1);
        break;
    case 4:
        FX_OFF->vx = 30;
        FX_OFF->vy = 400;
        FX_OFF->vz = 500;
        world_fx_start(ent->dir, 0, 0x39, 0);
        k = &D_800C6A10[D_800C6924[0x39][0]];
        k->w = k->h = 11;
        break;
    case 5:
        FX_OFF->vx = 30;
        FX_OFF->vy = 400;
        FX_OFF->vz = 500;
        world_fx_start(ent->dir, 0, 0x3A, 0);
        break;
    case 6:
        FX_VEL->vy = 50;
        FX_DIR = 0;
        world_fx_start(0, 0, 7, 0);
        k = &D_800C6A10[D_800C6924[7][0]];
        k->w = k->h = 16;
        break;
    }
}

void world_fx_emitter_set(int i, int model, int type, int period)
{
    FxEmitter *em = &D_8010D9B8[i];

    em->model = model;
    em->type = type;
    em->period = period;
    em->timer = 0;
}

void world_fx_emitter_stop(int i)
{
    D_8010D9B8[i].period = 0;
}

/* The effects' frame: free last frame's ended ones, draw and move the rest, run the emitters. */
void world_fx_frame(void)
{
    FxEmitter *em;
    Fx *free;

    if (D_8010D9AC && D_8010D9B0) {
        free = D_8010D9A4;
        D_8010D9A4 = D_8010D9AC;
        D_8010D9B0->next = free;
        D_8010D9B0 = 0;
        D_8010D9AC = 0;
    }
    world_fx_draw();
    world_fx_update();
    for (em = D_8010D9B8; em < D_8010D9B8 + 2; em++) {
        if (em->period <= 0 || em->timer-- >= 2)
            continue;
        if (world_select_entity(em->model)) {
            em->timer = em->period;
            world_fx_at_entity(world_current(em->model), em->type);
        } else
            em->period = 0;
    }
}

/* Set up an entity's two shadow quads: grey 0x20, subtracting, palette 0x7CC4, the texture rectangle r. */
void world_shadow_init(POLY_FT4 *p, RECT *r)
{
    int i;

    if (!p || !r)
        return;
    for (i = 0; i < 2; i++, p++) {
        ((unsigned char *)&p->tag)[3] = 9;
        p->code = 0x2E;
        p->r0 = p->g0 = p->b0 = 0x20;
        p->clut = 0x7CC4;
        p->tpage = func_80043CC0() == 1 || func_80043CC0() == 2 ? 0x129 : 0x59;
        p->u0 = p->u2 = r->x;
        p->v0 = p->v1 = r->y;
        p->u1 = p->u3 = r->x + r->w;
        p->v2 = p->v3 = r->y + r->h;
    }
}

/* Project an entity's shadow quad: hw by hd about its place (the caller leaves x and z in the quad's pads), at
 * height y, turned by dir; dy moves it down the screen. Linked at its nearest corner's depth. */
void world_project_shadow(short hw, short hd, short y, short dir, POLY_FT4 *p, short dy)
{
    SVECTOR c0, c1, c2, c3, rot, pos;
    MATRIX turn, m;
    int z[3];
    int d, zmin;
    unsigned int *ot;

    pos.vx = p->pad1;
    pos.vy = -D_80116508;
    pos.vz = p->pad2;
    world_mesh_matrix(&pos);
    c1.vx = c3.vx = hw;
    c2.vz = c3.vz = hd;
    c0.vx = c2.vx = -hw;
    c0.vz = c1.vz = -hd;
    c0.vy = c1.vy = c2.vy = c3.vy = y;
    rot.vx = rot.vz = 0;
    rot.vy = dir;
    RotMatrix(&rot, &turn);
    MulRotMatrix0(&turn, &m);
    SetRotMatrix(&m);
    gte_ldv3(&c0, &c1, &c2);
    gte_rtpt();
    gte_stsxy3(&p->x0, &p->x1, &p->x2);
    gte_stsz3(&z[0], &z[1], &z[2]);
    d = z[0];
    if (z[1] < d)
        d = z[1];
    if (z[2] < d)
        d = z[2];
    z[0] = d;
    gte_ldv0(&c3);
    gte_rtps();
    gte_stsxy(&p->x3);
    p->y0 = dy + p->y0;
    p->y1 = dy + p->y1;
    p->y2 = dy + p->y2;
    p->y3 = dy + p->y3;
    gte_stsz(&z[1]);
    zmin = z[0];
    if (z[1] < zmin)
        zmin = z[1];
    z[0] = zmin >>= 4;
    if (zmin >= 0 && zmin < 0x1000) {
        ot = D_800BD130 + zmin;
        addPrim(ot, p);
    }
}

void world_draw_shadow(WorldEntity *e)
{
    int shade;
    unsigned int size;
    short w;
    POLY_FT4 *p;

    shade = 0x20 - ((e->pos.vy - e->ground) >> 8);
    if (shade < 0)
        shade = 0;
    p = &e->shadow[world_frame_index()];
    p->r0 = p->g0 = p->b0 = shade;
    size = 100 - ((e->pos.vy - e->ground) >> 6);
    switch (e->model) {
    case 4:
    case 19:
    case 41:
    case 42: /* the chocobos */
        size = size * 3 / 2;
        w = size;
        break;
    case 3: /* the Highwind */
        w = size * 2;
        size *= 6;
        break;
    case 11:
        w = size * 6;
        size *= 12;
        break;
    default:
        w = size;
        break;
    }
    world_project_shadow(w, size, e->ground, (unsigned short)e->dir + ((unsigned short)e->dir_add + 0x800) + world_get_roll() * 4, p, 0);
}

void world_figure_parts_on(Figure *m)
{
    Part *part = (Part *)(m->base + m->parts);
    int i;

    if (part) {
        for (i = 0; i < m->nparts; i++)
            part[i].visible = 1;
    }
}

/* Places, poses and draws an entity's model (E null: none). */
void world_draw_entity_model(m, e, anim, frame, a)
Figure *m;
WorldEntity *e;
short anim, frame;
SVECTOR *a;
{
    unsigned char *scratch = (unsigned char *)0x1F800000;
    MATRIX root, unit;
    unsigned char model = 0xFF;
    int ground, fade;
    int *w, *r;

    if (e)
        model = e->model;
    world_place_model(m, a, &root, model == world_player_model());
    ground = e ? e->ground_type & 0x1F : 0;
    m->x01 = -1;
    /* the submarine at the surface: cut at the water */
    if ((((0x060400FA >> ground) & 1) && world_get_map() != 2 && model != 3 && model != 25) || model == 29)
        m->x01 = 12;
    if (e && e->last_mode == 12 && m->x01 <= 0)
        world_figure_parts_on(m);
    if (e)
        e->last_mode = m->x01;
    if (m->x01 > 0 && (m->x01 == 4 || m->x01 == 8 || m->x01 == 9 || m->x01 == 11 || m->x01 == 12)) {
        unit.m[0][0] = unit.m[1][1] = unit.m[2][2] = 0x1000;
        unit.t[0] = unit.t[1] = unit.t[2] = 0;
        unit.m[0][1] = unit.m[0][2] = unit.m[1][0] = unit.m[1][2] = unit.m[2][0] = unit.m[2][1] = 0;
        *(int *)0x1F800000 = 3;
        world_pose_figure(m, &unit, anim, frame);
        w = (int *)m->work;
        r = (int *)&root;
        w[0] = r[0];
        w[1] = r[1];
        w[2] = r[2];
        w[3] = r[3];
        w[4] = r[4];
        w[5] = r[5];
        w[6] = r[6];
        w[7] = r[7];
    } else {
        *(int *)0x1F800000 = 3;
        world_pose_figure(m, &root, anim, frame);
    }
    if (e && m->x01 == 12) {
        scratch[0] = 0;
        scratch[1] = 0;
        scratch[2] = 0;
        scratch[3] = 0;
        scratch[4] = 1;
        scratch[5] = 0;
        scratch[6] = 0;
        scratch[7] = 0;
        scratch[8] = -((e->pos.vy - e->height + e->lift) >> 2);
        scratch[9] = -((e->pos.vy - e->height + e->lift) >> 2) >> 8;
        world_fx_reflect(m, scratch);
        scratch[0] = 1;
        scratch[1] = 0;
        scratch[2] = 0;
        scratch[3] = 0;
        scratch[4] = 0;
        scratch[5] = 0;
        scratch[6] = 0;
        scratch[7] = 0;
        scratch[8] = 0;
        scratch[9] = 0;
        world_fx_reflect(m, scratch);
    }
    if (model == 17 || model == 18 || model == 26 || model == 27 || model == 28 || model == 30) {
        /* fades out past 4000 */
        fade = 255 - ((root.t[2] - 4000) >> 3);
        if (fade < 0)
            fade = 0;
        else if (fade >= 256)
            fade = 255;
        scratch[0] = 0x20;
        scratch[1] = 0x20;
        scratch[2] = 0x30;
        scratch[3] = fade;
        scratch[4] = fade;
        scratch[5] = fade;
        scratch[6] = 0;
        scratch[7] = 0;
        scratch[8] = 0;
        scratch[9] = 0;
        scratch[10] = 0;
        scratch[11] = 0;
        scratch[12] = 0;
        scratch[13] = 0;
        scratch[14] = 0;
        scratch[15] = 0xF0;
        scratch[16] = 0;
        scratch[17] = 0;
        scratch[18] = 0;
        scratch[19] = 0;
        scratch[20] = 0;
        scratch[21] = 0;
        scratch[22] = 0;
        scratch[23] = 0;
        scratch[24] = 0;
        scratch[25] = 0;
        scratch[26] = 0;
        scratch[27] = 0;
        scratch[28] = 0;
        scratch[29] = 0;
        world_light_figure(m, scratch);
        world_lights_reset();
    }
    world_draw_figure(m);
}

void world_tint_model(short id, short tint)
{
    TintScratch *s;
    Figure *m = world_find_model(id);
    Tint *t;
    int i;

    if (!m)
        return;
    s = (TintScratch *)0x1F800000;
    m->x01 = 2;
    for (i = 0, t = &D_800C70DC[tint]; i < 2; i++) {
        s->r[0] = t->r;
        s->r[1] = t->r >> 8;
        s->g[0] = t->g;
        s->g[1] = t->g >> 8;
        s->b[0] = t->b;
        s->b[1] = t->b >> 8;
        s->on = 1;
        world_tint_figure(m, (unsigned char *)s);
        D_800C752C[0] = !D_800C752C[0];
    }
}

/* the music playing */

void world_load_songs(unsigned int *file)
{
    unsigned int *src = file + (file[5] >> 2);
    int i;

    for (i = 0; i < 0x2000; i++)
        D_8010D9C0[i] = *src++;
    for (i = 0; i < 7; i++)
        D_801159C0[i] = &D_8010D9C0[(file[5 + i] - file[5]) >> 2];
    D_801159DC = 0;
    D_801159E0 = 0;
}

/* music on */

void world_set_music_on(int on)
{
    D_801159DC = on;
}

/* the one before */

void world_play_song(int song)
{
    unsigned int *data;

    if (D_801159DC) {
        snd_request.id = song == 1 ? 0x18 : D_801159E0 == 1 ? 0x14 : 0x10;
        data = D_801159C0[song - 1];
        snd_request.arg[1] = 4;
        snd_request.arg[0] = (long)data;
        snd_submit_request();
    }
    D_80116510 = D_801159E0;
    D_801159E0 = song;
}

void world_replay_song(void)
{
    world_play_song(D_801159E0);
}

/* the music playing */

int world_song(void)
{
    return D_801159E0;
}

void world_play_sound(int id)
{
    snd_request.id = 0x30;
    snd_request.arg[0] = id;
    snd_submit_request();
}

void world_stop_sounds(void)
{
    snd_request.id = 0xF1;
    snd_submit_request();
    snd_request.id = 0xE4;
    snd_request.arg[0] = 0;
    snd_submit_request();
    snd_request.id = 0xBC;
    snd_request.arg[0] = 0;
    snd_submit_request();
}

void world_music_volume(int volume)
{
    snd_request.id = 0xC0;
    snd_request.arg[0] = volume;
    snd_submit_request();
}

void world_sound_cmd_bd(int a, int b)
{
    snd_request.id = 0xBD;
    snd_request.arg[0] = a;
    snd_request.arg[1] = b;
    snd_submit_request();
}

/* the looping effect playing */

void world_loop_effect(int id)
{
    if (D_8010CB20 < id) {
        snd_request.id = 0x20;
        D_8010CB20 = id;
        snd_request.arg[0] = 0x40;
        snd_request.arg[1] = id;
    } else {
        if (id != -D_8010CB20)
            return;
        D_8010CB20 = 0;
        snd_request.id = 0xF1;
        snd_submit_request();
        snd_request.id = 0xBC;
        snd_request.arg[0] = 0;
    }
    snd_submit_request();
}

void world_models_init(void)
{
    int i;

    for (i = 0; i < 43; i++) {
        D_801159E8[i] = -1;
        D_80115A14[i] = 0;
    }
    D_80115A40 = 0;
    D_80115A44 = 0;
    D_80115A50 = 0;
    D_80115A4C = 0;
    D_80115A48 = 0;
    D_80115A54 = 0;
    D_80115A64 = 0;
    D_80115A5C = 0;
    D_80115A60 = 0;
    D_80115A58 = 0;
    D_80115A68 = 0;
    D_800C80BC = D_80115A6C;
}

#define PUT_DIR(ls, k, x, y, z)                                                                                        \
    {                                                                                                                  \
        (ls)->v[k][0] = (x) & 0xFF;                                                                                    \
        (ls)->v[k][1] = (x) >> 8 & 0xFF;                                                                               \
        (ls)->v[k][2] = (y) & 0xFF;                                                                                    \
        (ls)->v[k][3] = (y) >> 8 & 0xFF;                                                                               \
        (ls)->v[k][4] = (z) & 0xFF;                                                                                    \
        (ls)->v[k][5] = (z) >> 8 & 0xFF;                                                                               \
    }
/* Lights a model's colours once, posed at frame 0 under no camera: three grey lights and back colour 0x40. */
void world_light_model(Figure *m)
{
    unsigned char *scratch = (unsigned char *)0x1F800000;
    LightScratch *ls = (LightScratch *)scratch;
    unsigned char *buffer;
    MATRIX root;

    root.m[0][0] = root.m[1][1] = root.m[2][2] = 0x1000;
    root.t[0] = root.t[1] = root.t[2] = 0;
    root.m[0][1] = root.m[0][2] = root.m[1][0] = root.m[1][2] = root.m[2][0] = root.m[2][1] = 0;
    *(int *)0x1F800000 = 1; /* the pose's flags */
    world_pose_figure(m, &root, 0, 0);
    ls->ambient[0] = 0x40;
    ls->ambient[1] = 0x40;
    ls->ambient[2] = 0x40;
    ls->rgb[0][0] = 0x6E;
    ls->rgb[0][1] = 0x6E;
    ls->rgb[0][2] = 0x6E;
    ls->rgb[1][0] = 0xAA;
    ls->rgb[1][1] = 0xAA;
    ls->rgb[1][2] = 0xAA;
    ls->rgb[2][0] = 0x3C;
    ls->rgb[2][1] = 0x3C;
    ls->rgb[2][2] = 0x3C;
    PUT_DIR(ls, 0, -659, 411, 4034);
    PUT_DIR(ls, 1, 1536, -3349, -1839);
    PUT_DIR(ls, 2, -2920, -1474, -2484);
    ls->x1E = 0;
    world_bake_figure_light(m, scratch);
    /* both packet buffers */
    buffer = D_800C752C;
    scratch[0] = 0;
    scratch[1] = 0;
    scratch[2] = 0;
    scratch[3] = 0;
    scratch[4] = 0;
    scratch[5] = 0;
    scratch[6] = 1;
    world_tint_figure(m, scratch);
    *buffer ^= 1;
    scratch[0] = 0;
    scratch[1] = 0;
    scratch[2] = 0;
    scratch[3] = 0;
    scratch[4] = 0;
    scratch[5] = 0;
    scratch[6] = 1;
    world_tint_figure(m, scratch);
    *buffer ^= 1;
    world_lights_reset();
}
#undef PUT_DIR

#ifdef NON_MATCHING
/* NON_MATCHING: the store D_80115A48 = 0 is scheduled before the table loads (the game's after them). */
void world_read_leader(id)
short id;
{
    if (!D_80115A60 && VIEW(world_level_enter, int (*)(int))(2)) {
        D_80115A48 = 0;
        cd_read_lzs(DISC_FILE(D_800C74C4[id]), (void *)0x8014A600, world_leader_read_callback);
        cd_step();
        D_80115A60 = 1;
    }
    D_80115A5C = id;
}
#else
INCLUDE_ASM("asm/overlay/world/nonmatchings/world", world_read_leader);
#endif

void world_leader_read_done(void)
{
    Figure *m;

    world_load_tex_images((char *)((unsigned int *)0x8014A604 + (D_8014A608 >> 2)));
    m = D_8014A610;
    world_setup_figure_prims(m, (void *)0x8014FC00, 0);
    world_light_model(m);
    D_80115A48 = 1;
    D_801159E8[0] = D_801159E8[1] = D_801159E8[2] = -1;
    D_801159E8[D_80115A5C] = 0;
}

void world_leader_read_callback(void)
{
    if (D_80115A60) {
        D_80115A60 = 0;
        world_level_leave(2);
        world_leader_read_done();
    }
}

void world_setup_container_models(void)
{
    void *work = (void *)0x80117000;
    Figure *m;
    Part *part;
    int i, j;

    for (i = 0; i < D_8013A800; i++)
        work = world_setup_figure_prims(&D_8013A804[i], work, i);
    for (i = 3; i < 32; i++) {
        D_801159E8[i] = D_800C7114[D_80115A58][i];
        if (D_801159E8[i] >= 0 && i == 24) {
            m = &D_8013A804[D_801159E8[24] - 1];
            part = (Part *)(m->base + m->parts);
            for (j = 0; j < m->nparts; j++)
                world_set_part_semitrans(&part[j], 1);
        }
    }
    D_80115A4C = 1;
}

void world_read_party_models(void)
{
    if (D_80115A60)
        return;
    world_cancel_read();
    D_80115A40 = (unsigned int *)world_free_slots_from(2);
    if (world_level_enter(2)) {
        D_80115A60 = 1;
        D_80115A50 = 0;
        cd_read_lzs(D_800C74C4[3].lba, D_800C74C4[3].size, D_80115A40, world_party_models_read_callback);
        cd_step();
    }
}

void world_party_models_read_done(void)
{
    int i;

    D_80115A50 = 1;
    D_80115A44 = (unsigned char *)&D_80115A40[(D_80115A40[2] >> 2) + 1];
    for (i = 32; i < 43; i++) {
        D_801159E8[i] = i - 19;
        if (D_801159E8[i] >= 0 && (i == 41 || i == 42))
            world_tint_model(i, 0);
    }
}

void world_party_models_read_callback(void)
{
    if (D_80115A60) {
        D_80115A60 = 0;
        world_level_leave(2);
        world_party_models_read_done();
    }
}

/* frames to wait before world_streaming_on */

void world_free_party_models(void)
{
    unsigned char *p;
    int i;

    if (!D_80115A50)
        return;
    D_80115A50 = 0;
    D_80115A64 = 3;
    for (i = 42, p = (unsigned char *)&D_80115A14[42]; i >= 0; i--)
        *p-- = 0;
    for (i = 32; i < 43; i++)
        D_801159E8[i] = -1;
}

void world_models_step(void)
{
    if (D_80115A60)
        cd_step();
    if (D_80115A50 && !world_any_wm3_model())
        world_free_party_models();
    if (D_80115A64 && !--D_80115A64)
        world_streaming_on();
}

#ifdef NON_MATCHING
/* NON_MATCHING: v0/v1 swapped in the container branch's return. */
Figure *world_find_model(id)
short id;
{
    Figure *m;
    int n;

    if ((unsigned short)id >= 43)
        id = 0;
    if (D_801159E8[id] < 0) {
        if (id < 3)
            VIEW(world_read_leader, void (*)(short))(id);
        else if (id < 32)
            return 0;
    }
    if (id < 3)
        return D_80115A48 ? D_8014A610 : 0;
    if (id < 32) {
        if (D_80115A4C)
            return &D_8013A804[D_801159E8[id] - 1];
    } else {
        if (!D_80115A50)
            return 0;
        n = D_801159E8[id] - 13;
        if (!D_80115A14[id]) {
            m = &((Figure *)D_80115A40[4])[n];
            if (world_figure_work_size(m) + D_80115A44 > (unsigned char *)0x801BD7FF)
                world_error(8);
            D_80115A44 = (unsigned char *)world_setup_figure_prims(m, (char *)D_80115A44, n);
            /* the chocobos (41, 42) keep their file colours */
            if (id < 41)
                world_light_model(m);
            D_80115A14[id] = 1;
        }
        return &((Figure *)D_80115A40[4])[n];
    }
    return 0;
}
#else
INCLUDE_ASM("asm/overlay/world/nonmatchings/world", world_find_model);
#endif

void world_set_container(short container)
{
    D_80115A58 = container;
    world_setup_container_models();
}

void world_cancel_model_read(void)
{
    cd_cancel();
    D_80115A60 = 0;
}

void world_set_container_flag(int v)
{
    D_80115A68 = v;
}

int world_container_flag(void)
{
    return D_80115A68;
}

int world_texture_set(void)
{
    unsigned int kind = D_8009CBDC.banks.w.progress;
    int bit;

    if (kind < 1000)
        return 0;
    if (kind < 1580) {
        bit = D_8009CBDC.banks.w.x07A & 1;
        if (kind >= 1620)
            return (bit | 2) + 1;
        return bit + 1;
    }
    kind = kind >= 1620;
    if (!(WORLD.x06 & 0x10))
        return kind + 5;
    return (kind | 2) + 5;
}

/* the story's progress (the field's variable 0) */

int world_progress_1000s(void)
{
    return D_8009CBDC.banks.w.progress >= 1000 && D_8009CBDC.banks.w.progress < 1200;
}

int world_saved_view(void)
{
    return WORLD.view;
}

#ifdef NON_MATCHING
/* NON_MATCHING: GCC derives the party, the vehicles and the menu's locked entries from one base register;
 * the game reaches the locked entries by their own address, a variable of their own (world_exit only
 * matches with them a member of the save, so the save keeps them), and the vehicles from the save's. */
/* Starts the world map from the save: EXIT and FIELD how it was entered (null: neither), RESTART a lost battle's. */
void world_restore(int *exit, int *field, int restart)
{
    VECTOR pos;
    int i, sum;
    unsigned int view;

    sum = 0;
    for (i = 0x380; i < 0x400; i++)
        sum += D_8009CBDC.banks.bytes[i];
    if (sum & 0xFF)
        world_error(2);
    if (exit)
        D_8011626C = *exit;
    else
        D_8011626C = 0;
    if (field)
        D_80116270 = *field;
    else
        D_80116270 = 0;
    view = (WORLD.where >> 12) & 3;
    world_set_view(view < 3 ? view : 0);
    if ((!D_8011626C && !D_80116270) || D_8011626C == 1 || D_8011626C == 2)
        world_set_yaw(WORLD.where & 0xFFF);
    world_set_map_mode(WORLD.where >> 14);
    world_sync_party(&D_8009CBDC.banks.bytes[0x109], D_8009CBDC.party, 0);
    world_random_seed(D_8009CBDC.clock.play);
    world_spots_load(WORLD.spots);
    world_set_wide_probes(WORLD.x36);
    world_init_entities(WORLD.places);
    if (restart)
        D_8009CBDC.banks.w.menu_locked &= ~0x300;
    else {
        world_visitor_init(WORLD.visitor);
        if (D_8011626C == 1) {
            for (i = 0; i < 3; i++) {
                if (WORLD.vehicles[i]) {
                    world_new_entity();
                    world_entity_set_model(i + 21);
                    pos.vx = WORLD.vehicles[i] & 0xFFFF;
                    pos.vy = 0;
                    pos.vz = WORLD.vehicles[i] >> 16;
                    world_place_entity(&pos);
                }
            }
        } else {
            for (i = 2; i >= 0; i--)
                WORLD.vehicles[i] = 0;
        }
    }
    world_stop_countdown();
}
#else
INCLUDE_ASM("asm/overlay/world/nonmatchings/world", world_restore);
#endif

void world_save(void)
{
    VECTOR pos;
    int a, b, i;
    int sum;

    if (!world_get_view() && world_get_map() != 3)
        world_set_yaw(0);
    a = world_get_yaw();
    b = world_get_view();
    WORLD.where = (a & 0xFFF) | ((b << 12) & 0x3000) | (world_map_mode() << 14);
    WORLD.kind = world_player_model();
    if (WORLD.kind == 3 && world_model_is_chocobo(world_peek_ridden()))
        WORLD.kind = 43;
    world_places_save();
    WORLD.view = world_get_map();
    WORLD.spots = world_spots_save();
    WORLD.x36 = world_get_wide_probes();
    if (WORLD.view == 3) {
        WORLD.visitor = world_visitor_next();
        for (i = 0; i < 3; i++) {
            if (world_select_entity(i + 21)) {
                world_entity_get_pos(&pos);
                WORLD.vehicles[i] = (pos.vx & 0xFFFF) | pos.vz << 16;
            } else
                WORLD.vehicles[i] = 0;
        }
    }
    sum = 0;
    for (i = 0x380; i < 0x3FF; i++)
        sum += D_8009CBDC.banks.bytes[i];
    WORLD.sum = -sum;
}

void world_exit(int *exit, int *field, int *battle)
{
    int v;

    if (exit)
        *exit = D_8011626C;
    if (field)
        *field = D_80116270;
    if (battle) {
        v = D_80116274;
        if (D_80116278)
            v |= 0x20000000;
        *battle = v;
    }
    D_8009CBDC.banks.w.menu_locked |= 0x300;
    world_save();
}

void world_restore_vehicle(void)
{
    unsigned int n = WORLD.kind;

    if (n < 3)
        return;
    if (n >= 43) {
        world_select_entity(19);
        world_get_on();
        n = 3;
    }
    world_select_entity(n);
    world_get_on();
    world_set_facing(world_entity_facing());
}

void world_set_field_entry(int exit)
{
    FieldEntry *e = &D_800BF5F0[(((exit >> 8) - 1) * 2 & 0x1FE) | (exit & 1)];

    D_8009ABF4.map = e->field;
    D_8009ABF4.arrival_x = e->x;
    D_8009ABF4.arrival_y = e->y;
    D_8011626C = 0;
    D_80116270 = exit;
    D_8009ABF4.arrival_triangle = e->triangle;
    D_8009ABF4.arrival_facing = e->facing;
}

void world_exit_battle(int battle)
{
    if (battle & 0x40000000)
        world_set_field_entry(0x2100);
    D_8011626C = 1;
    D_80116274 = battle;
}

void world_start_countdown(int seconds)
{
    D_8009D264.countdown = seconds;
    D_80116278 = 1;
    D_8009CBDC.banks.w.countdown_on = 1;
}

void world_stop_countdown(void)
{
    D_80116278 = 0;
    D_8009CBDC.banks.w.countdown_on = 0;
}

void world_exit_reset(void)
{
    D_8011626C = 2;
    D_80116270 = 0;
    D_80116274 = 0;
}

/* how the world map ends: 1 a battle, 2 ... */

int world_exit_kind(void)
{
    return D_8011626C;
}

int world_exit_key(void)
{
    return D_80116270;
}

/* Brings the three slots of OLD in line with PARTY (character ids, 0xFF none): who left is cleared, who joined takes
 * the first free slot. The masks take 0xFF as bit 31 (the shift's count is 5 bits). */
void world_sync_party(unsigned char *old, unsigned char *party, int notify)
{
    unsigned int was, now, bits;
    unsigned int i, id;

    was = 1 << old[0] | 1 << old[1] | 1 << old[2];
    now = 1 << party[0] | 1 << party[1] | 1 << party[2];
    if (notify)
        world_pad_edges(was, now);
    bits = was & ~now;
    for (i = 0; i < 3; i++) {
        if (bits & 1 << old[i])
            old[i] = 0xFF;
    }
    bits = ~was & now;
    for (i = 0, id = 0; bits; bits >>= 1, id++) {
        if (bits & 1) {
            while (i < 3 && old[i] != 0xFF)
                i++;
            if (i >= 3)
                break;
            old[i++] = id;
        }
    }
}

int world_leader_model(void)
{
    if (!D_8009CBDC.banks.w.party[0] || !D_8009CBDC.banks.w.party[1])
        return 0;
    if (D_8009CBDC.banks.w.party[2]) {
        if (D_8009CBDC.banks.w.party[0] != 2 && D_8009CBDC.banks.w.party[1] != 2 && D_8009CBDC.banks.w.party[2] != 2) {
            if (D_8009CBDC.banks.w.party[0] == 8 || D_8009CBDC.banks.w.party[1] == 8 || D_8009CBDC.banks.w.party[2] == 8)
                return 2;
            return 0;
        }
        return 1;
    }
    return 0;
}

void world_update_party(void)
{
    int kind;

    /* bank 2's 0x109-0x10B: the party as the world map last saw it */
    world_sync_party(&D_8009CBDC.banks.bytes[0x109], D_8009CBDC.party, world_get_map() != 2);
    if (world_get_map() == 2)
        return;
    kind = (unsigned char)world_leader_model();
    (world_ridden_any() ? world_set_ridden_base : world_player_set_model)(kind);
}

void world_set_place_name(short id)
{
    unsigned char *src = world_message_entry(id);
    unsigned char *save = D_8009CBDC.banks.bytes;
    int i;
    unsigned char c;

    i = 0x368;
    do {
        c = *src++;
        save[i++] = c;
    } while (c != 0xFF && i < 0x380);
}

void world_set_chocobo_rating(int v)
{
    WORLD.chocobo_rating = v;
}

int world_chocobo_rating(void)
{
    return WORLD.chocobo_rating;
}

int world_battle_mode_bit3(void)
{
    return (D_800707BE >> 3) & 1;
}

/* party_effects[1]: the encounter rate */

int world_encounter_rate(void)
{
    unsigned int rate = D_80062F19;

    if (rate > 16)
        rate *= 2;
    return rate;
}

/* party_effects[3] */

int world_special_chance(void)
{
    int chance = D_80062F1B & 0x7F;

    if (chance > 16)
        chance *= 2;
    return chance;
}

/* party_effects[3] */

int world_specials_halved(void)
{
    return D_80062F1B >> 7;
}

/* party_effects[2] */

int world_chocobo_lure(void)
{
    return D_80062F1A;
}

int world_yuffie_on(void)
{
    return D_8009CBDC.banks.w.x185 & 1;
}

int world_back_attacks_on(void)
{
    return 1;
}

/* the party, 0xFF none */

int world_party_two_plus(void)
{
    int n = 0;
    int i;

    for (i = 0; i < 3; i++)
        n += D_8009CBDC.party[i] != 0xFF;
    return n >= 2;
}

int world_side_attacks_on(void)
{
    return 1;
}

void world_reset_danger(void)
{
    D_80116284 = 0;
    world_encounter_delay_long();
}

/* frames walked toward the next encounter roll */

void world_encounter_delay_long(void)
{
    D_8011627C = -140;
}

void world_encounter_delay_short(void)
{
    D_8011627C = -30;
}

/* random battles on */

void world_set_encounters(int on)
{
    D_80116280 = on;
}

/* A step's random battle: the battle, or -1; bit 31 set for the party's special roll (party_effects[3]), bit 30 for
 * Yuffie. */
int world_pick_battle(void)
{
    int flag = 0, chocobo = 0, yuffie = 0;
    int battle = -1;
    int ground, region;
    WorldEncounters *t;
    int steps, roll, sum, i, j, level;

    ground = world_player_ground_type();
    region = world_player_region();
    if (!world_encounter_rate())
        goto done;
    if (region < 0)
        region = 0;
    else if (region >= 16)
        region = 15;
    if (ground == 16)
        ground = 0;
    if (ground == 24)
        ground = 8;
    if (D_800C72B4[region][0] == ground)
        ground = 0;
    else if (D_800C72B4[region][1] == ground)
        ground = 1;
    else if (D_800C72B4[region][2] == ground)
        ground = 2;
    else if (D_800C72B4[region][3] == ground)
        ground = 3;
    else
        ground = 0;
    t = &D_800BD9E8[region][ground];
    steps = t->rate >> 8;
    if (steps)
        D_80116284 += (world_encounter_rate() << 10) / steps;
    else
        D_80116284 += 0x7FFF;
    if (world_random_byte() >= D_80116284 >> 8 || !(t->rate & 1))
        goto done;
    if (world_random_byte() < D_800C72F4[region] && (world_player_ground_type() == 1 || world_player_ground_type() == 25) && world_yuffie_on()) {
        level = func_80025658(0);
        for (j = 0; j < 8; j++) {
            if (D_800BD948[j].key >= level)
                break;
        }
        if (j >= 8)
            j = 7;
        roll = D_800BD948[j].value;
        roll &= 0x3FF;
        battle = world_player_ground_type() == 25 ? roll + 1 : roll;
        yuffie = 1;
        goto done;
    }
    D_80116284 = 0;
    if (world_player_on_chocobo_tracks() && world_chocobo_lure() && world_player_model_in(7)) {
        roll = (world_random_byte() << 12) / world_chocobo_lure();
        if (roll < (sum = t->chocobo[0]))
            battle = t->chocobo[0] & 0x3FF;
        else if (roll < (sum += t->chocobo[1]))
            battle = t->chocobo[1] & 0x3FF;
        else if (roll < (sum += t->chocobo[2]))
            battle = t->chocobo[2] & 0x3FF;
        else if (roll < (sum += t->chocobo[3]))
            battle = t->chocobo[3] & 0x3FF;
        for (j = 0; j < 32; j++) {
            if (D_800BD968[j].key == battle)
                break;
        }
        if (j < 32)
            world_set_chocobo_rating(D_800BD968[j].value);
        chocobo = battle != -1;
    }
    roll = world_random_byte();
    flag = roll < world_special_chance();
    if (!flag) {
        if (world_back_attacks_on() && battle < 0) {
            roll = world_random_byte() << (world_specials_halved() + 8);
            if (roll < (sum = t->special[0]))
                battle = t->special[0] & 0x3FF;
            else if (roll < (sum += t->special[1]))
                battle = t->special[1] & 0x3FF;
        }
        if (world_party_two_plus() && battle < 0) {
            roll = world_random_byte() << 8;
            if (roll < (sum = t->special[2]))
                battle = t->special[2] & 0x3FF;
        }
        if (world_side_attacks_on()) {
            if (battle >= 0)
                goto done;
            roll = world_random_byte() << (world_specials_halved() + 8);
            if (roll < (sum = t->special[3]))
                battle = t->special[3] & 0x3FF;
        }
    }
    if (battle >= 0)
        goto done;
    /* the battles, rolled once more if it's the last one again */
    i = 0;
    do {
        roll = world_random_byte() << 8;
        if (roll < (sum = t->battles[0]))
            battle = t->battles[0] & 0x3FF;
        else if (roll < (sum += t->battles[1]))
            battle = t->battles[1] & 0x3FF;
        else if (roll < (sum += t->battles[2]))
            battle = t->battles[2] & 0x3FF;
        else if (roll < (sum += t->battles[3]))
            battle = t->battles[3] & 0x3FF;
        else if (roll < (sum += t->battles[4]))
            battle = t->battles[4] & 0x3FF;
        else if (roll < (sum += t->battles[5]))
            battle = t->battles[5] & 0x3FF;
    } while (i++ < 1 && battle == WORLD.last_battle);
done:
    if (battle != -1) {
        WORLD.last_battle = battle;
        world_set_music_on(1);
        world_play_song(chocobo ? 5 : 4);
    }
    return battle | flag << 31 | yuffie << 30;
}

void world_random_battle(void)
{
    VECTOR now, before;
    int view = world_get_map();
    int busy, battle;

    if (D_8009ABF4.battle_off || view == 2 || world_walk_busy() || !world_controls_on())
        return;
    busy = world_player_ground_event();
    world_player_get_pos(&now);
    world_player_get_prev(&before);
    if (world_player_model_in(0x47) && D_80116280) {
        if (busy || (now.vx == before.vx && now.vz == before.vz))
            return;
        if (D_8011627C == 8 || D_8011627C == 16)
            func_800262D8();
        if (D_8011627C++ < 16)
            return;
        D_8011627C = 0;
        battle = world_pick_battle();
        if (battle == -1)
            return;
        world_place_player(&before);
        world_start_battle(battle);
    } else
        D_8011627C = 0;
}

void world_messages_init(WorldMessages *messages)
{
    D_8008326C[0] = 0xFF;
    D_800722C4 = 0xFF;
    D_8009C6DC = (unsigned char *)messages;
    messages->text = 8;
    world_dialogue_init();
    D_8009C6E0 = &D_8009ABF4;
}

void world_show_message(int str)
{
    if (!D_80083274[0].state) {
        D_8011628C = 0;
        D_80116288 = 0;
        VIEW(world_message, int (*)(unsigned char, unsigned char))(0, str);
    }
}

void world_show_question(int str, int first, int last)
{
    if (!D_80083274[0].state) {
        D_80116288 = first;
        D_8011628C = last;
        VIEW(world_ask, int (*)(unsigned char, unsigned char, unsigned char, unsigned char, short *))(0, str, D_80116288, D_8011628C, &D_80116290);
    }
}

/* window 0's state */

int world_window_busy(void)
{
    return D_80083274[0].state != 0;
}

int world_close_window(void)
{
    if (D_80083274[0].state && D_80083274[0].state != 7)
        world_window_close(0);
    return D_80083274[0].state != 0;
}

void world_windows_step(void)
{
    unsigned int keys;

    if (!D_80083274[0].state)
        return;
    keys = func_8001C8D4();
    D_8009C6E0->keys[2] = keys & ~D_8009C6E0->keys[0];
    D_8009C6E0->keys[0] = keys;
    keys = func_8001C8D4();
    D_8009C6E0->keys_alt[2] = keys & ~D_8009C6E0->keys_alt[0];
    D_8009C6E0->keys_alt[0] = keys;
    if (D_80116288 || D_8011628C)
        VIEW(world_ask, int (*)(unsigned char, unsigned char, unsigned char, unsigned char, short *))(0, 0, D_80116288, D_8011628C, &D_80116290);
    else
        VIEW(world_message, int (*)(unsigned char, unsigned char))(0, 0);
    func_8001F1BC((struct Window *)D_80083274, 1, D_800BD130, !world_frame_index());
}

/* the answer */

short world_answer(void)
{
    return D_80083274[0].state ? -1 : D_80116290;
}

void world_set_window(short *rect)
{
    if (rect)
        world_window_size(0, rect[0], rect[1], rect[2], rect[3]);
}

void world_window0_set_x19(short x19, short flags)
{
    VIEW(world_window_set_x19, void (*)(int, int, int))(0, x19, flags);
}

/* FIELD's trace, emptied here. */
void world_trace_value(const char *name, int value, int kind)
{
}

/* FIELD's debug message, emptied here. */
void world_debug_message(const char *text)
{
}

void world_dialogue_init(void)
{
    int i;

    D_80071E2C = 0;
    for (i = 0; i < 1; i++)
        world_window_reset(i);
    if (*(unsigned short *)(D_8009C6DC + 4))
        D_80116298 = D_8009C6DC + *(unsigned short *)(D_8009C6DC + 4);
    else
        D_80116298 = 0;
}

void world_window_reset(short w)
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
    for (i = 0; i < 4; i++) {
        D_801163B4[w][i] = 0;
        D_801163B8[w][i] = 0;
    }
    D_801163D0[w] = 0;
    if (D_8009D820 & 3)
        world_trace_value("mes reset=", w, 1);
}

int world_window_close(short w)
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

void world_window_set_x19(short w, unsigned char x19, short flags)
{
    D_80083274[w].x19 = x19;
    D_80083274[w].flags = flags;
}

void world_windows_clear(void)
{
    int i;

    for (i = 0; i < 1; i++) {
        D_80083274[i].state = 0;
        D_80083274[i].chars = 0;
        D_8008326C[i] = 0xFF;
        D_801163D0[i] = 0;
    }
    D_80071E2C = 0;
}

void world_window_size(short w, short x, short y, short width, short height)
{
    if (x < 8) {
        if (D_8009D820 & 3)
            world_trace_value("win limit x=", x, 2);
        x = 8;
    }
    if (x + width > 312) {
        if (D_8009D820 & 3)
            world_trace_value("win limit x=", x + width, 3);
        x = 312 - width;
    }
    if (y < 8) {
        if (D_8009D820 & 3)
            world_trace_value("win limit y=", y, 2);
        y = 8;
    }
    if (y + height > 224) {
        if (D_8009D820 & 3)
            world_trace_value("win limit y=", y + height, 3);
        y = 224 - height;
    }
    D_80083274[w].x = x;
    D_80083274[w].y = y;
    D_80083274[w].w = width;
    D_80083274[w].h = height;
}

void world_window_move(short w, int dx, int dy)
{
    D_80083274[w].x += dx;
    D_80083274[w].y += dy;
}

void world_window_set_height(short w, short h)
{
    D_80083274[w].h = h;
}

int world_message(w, str)
unsigned char w, str;
{
    int page_end; /* a variable of its own in the game: GCC would fold the - 1 otherwise */

    switch (D_80083274[w].state) {
    case 0:
        if (world_message_open(w, str))
            return 1;
        break;
    case 1:
        world_win_open_step(w);
        break;
    case 2:
        world_win_text_step(w);
        break;
    case 8:
        world_win_scroll_step(w);
        break;
    case 12:
        world_win_page_scroll_step(w);
        break;
    case 13:
        if (D_8009C6E0->keys_alt[2] & 0x20)
            D_80083274[w].state = 2;
        break;
    case 3:
        if (!D_801163D0[w])
            D_80083274[w].state = 2;
        else
            D_801163D0[w]--;
        break;
    case 4:
        if (D_8009C6E0->keys_alt[2] & 0x20) {
            if (D_80083274[w].lines == (D_80083274[w].h - 9) / 16 + (page_end = D_801162A4[w] - 1)) {
                D_80083274[w].state = 8;
                D_80083274[w].scroll -= 2;
                D_801162A4[w]++;
            }
        }
        break;
    case 6:
        if (!(D_80083274[w].flags & 1) && (D_8009C6E0->keys_alt[2] & 0x20)) {
            D_80083274[w].state = 7;
            world_win_close_step(w);
        }
        break;
    case 14:
        if (D_8009C6E0->keys_alt[2] & 0x20)
            world_win_text_clear(w);
        break;
    case 11:
        if (D_8009C6E0->keys_alt[2] & 0x20) {
            D_80083274[w].state = 12;
            D_801162A8[w] = D_80083274[w].lines * 16 + 17;
            D_80083274[w].scroll -= 2;
        }
        break;
    case 9:
        world_win_text_clear(w);
        break;
    case 5:
    case 7:
        if (world_win_close_step(w))
            return 1;
        break;
    }
    return 0;
}

int world_ask(w, str, first, last, choice)
unsigned char w, str, first, last;
short *choice;
{
    int page_end; /* as in the message */

    switch (D_80083274[w].state) {
    case 0:
        if (world_message_open(w, str))
            return 1;
        break;
    case 1:
        world_win_open_step(w);
        break;
    case 2:
        world_win_text_step(w);
        break;
    case 8:
        world_win_scroll_step(w);
        break;
    case 12:
        world_win_page_scroll_step(w);
        break;
    case 13:
        if (D_8009C6E0->keys_alt[2] & 0x20)
            D_80083274[w].state = 2;
        break;
    case 3:
        if (!D_801163D0[w])
            D_80083274[w].state = 2;
        else
            D_801163D0[w]--;
        break;
    case 4:
        if (D_8009C6E0->keys_alt[2] & 0x20) {
            if (D_80083274[w].lines == (D_80083274[w].h - 9) / 16 + (page_end = D_801162A4[w] - 1)) {
                D_80083274[w].state = 8;
                D_80083274[w].scroll -= 2;
                D_801162A4[w]++;
            }
        }
        break;
    case 6:
        if (D_80083274[w].flags & 1)
            break;
        D_80083274[w].x1A = 1;
        if (D_8009C6E0->keys[2] & 0x1000) {
            if (first < *choice)
                world_play_cursor_sound();
            (*choice)--;
        }
        if (D_8009C6E0->keys[2] & 0x4000) {
            if (*choice < last)
                world_play_cursor_sound();
            (*choice)++;
        }
        if (*choice < first)
            *choice = first;
        if (last < *choice)
            *choice = last;
        D_80083274[w].cursor_x = 5;
        D_80083274[w].cursor_y = *choice * 16 + 6;
        if (D_8009C6E0->keys_alt[2] & 0x20) {
            world_play_cursor_sound();
            D_80083274[w].state = 7;
            world_win_close_step(w);
        }
        break;
    case 14:
        if (D_8009C6E0->keys_alt[2] & 0x20)
            world_win_text_clear(w);
        break;
    case 11:
        if (D_8009C6E0->keys_alt[2] & 0x20) {
            D_80083274[w].state = 12;
            D_801162A8[w] = D_80083274[w].lines * 16 + 17;
            D_80083274[w].scroll -= 2;
        }
        break;
    case 9:
        world_win_text_clear(w);
        break;
    case 5:
    case 7:
        if (world_win_close_step(w)) {
            D_80083274[w].x1A = 0;
            return 1;
        }
        D_80083274[w].x1A ^= 1;
        break;
    }
    return 0;
}

/* The cursor's sound; FIELD's clears the request first. */
void world_play_cursor_sound(void)
{
    snd_request.id = 0x30;
    snd_request.arg[0] = 1;
    snd_request.arg[1] = 0x40;
    snd_submit_request();
}

int world_message_open(short w, short str)
{
    if (!D_80116298) {
        world_debug_message(D_800A09AC);
        return 1;
    }
    if (D_8008326C[w] != 0xFF) {
        if (D_8009D820 & 3)
            world_trace_value(D_800A09BC, w, 1);
        return 0;
    }
    D_8008326C[w] = D_800722C4;
    D_80083274[w].open_w = D_80083274[w].w / 4;
    D_80083274[w].open_h = D_80083274[w].h / 4;
    if (D_80083274[w].open_h < 8)
        D_80083274[w].open_h = 8;
    if (D_80083274[w].open_w < 8)
        D_80083274[w].open_w = 8;
    D_80083274[w].text = D_801162B4[w];
    D_80083274[w].scroll = 0;
    D_80083274[w].chars = 0;
    D_80083274[w].len = 0;
    D_80083274[w].lines = 0;
    D_80083274[w].x1A = 0;
    D_801162B4[w][0] = 0xFF;
    /* the string's offset, from the table after the count */
    D_801162B0[w] = D_80116298;
    D_801162B0[w] += D_80116298[str * 2 + 2];
    D_801162B0[w] += D_80116298[str * 2 + 3] << 8;
    D_80071E2C++;
    D_8011629C[w] = 1;
    D_801162A0[w] = 0;
    D_801162A4[w] = 0;
    D_801162AC[w] = 0;
    D_801163C0[w] = 0;
    D_801163C4[w] = -1;
    D_80083274[w].state = 1;
    return 0;
}

void world_win_open_step(short win)
{
    if (D_8008326C[win] != D_800722C4) {
        if (D_8009D820 & 3)
            world_trace_value(D_800A09BC, win, 1);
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

static const char D_800A09AC[] = "No mes data!";
static const char D_800A09BC[] = "mes busy=";

/* The window's text for this frame: copies from the dialogue into its line buffer as many characters as the speed
 * pays for, spelling out the names and variables and stopping at a page end, a wait or the string's end. FIELD's
 * also spells out the spacing and joined punctuation codes (E0-E4); here they are copied as they are. */
void world_win_text_step(short win)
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
            world_trace_value(D_800A09BC, win, 1);
        return;
    }
    if (D_80083274[win].flags & 2) {
        step = 0x100;
        cost = 1;
    } else {
        if (D_8009C6E0->keys_alt[0] & 0x20) {
            if (++D_8011629C[win] > 0x80)
                D_8011629C[win] = 0x80;
        } else {
            if (--D_8011629C[win] < 2)
                D_8011629C[win] = 1;
        }
        if (D_8009CBDC.message_speed < 0x80) {
            step = ((0x80 - D_8009CBDC.message_speed) >> 5) + 2;
            cost = 1;
        } else {
            step = 2;
            cost = ((D_8009CBDC.message_speed - 0x80) >> 5) + 1;
        }
    }
    D_801162A0[win] += step + cost * (D_8011629C[win] >> 4);
    while (D_801162A0[win] > cost) {
        switch (*D_801162B0[win]) {
        case 0xFF:
            D_80083274[win].state = 6;
            D_801162A0[win] = 0;
            goto end;
        case 0xE7:
            if (D_80083274[win].lines == (D_80083274[win].h - 9) / 16 - 1 + D_801162A4[win]) {
                D_80083274[win].state = 4;
                D_8011629C[win] = 1;
                D_801162A0[win] = 0;
                goto end;
            }
            D_801162B4[win][D_80083274[win].len] = *D_801162B0[win];
            D_801162B0[win]++;
            D_80083274[win].len++;
            D_80083274[win].lines++;
            break;
        case 0xE8:
        case 0xE9:
            D_801162B0[win]++;
            D_80083274[win].state = 14;
            D_8011629C[win] = 1;
            D_801162A0[win] = 0;
            goto end;
        case 0xEA:
        case 0xEB:
        case 0xEC:
        case 0xED:
        case 0xEE:
        case 0xEF:
        case 0xF0:
        case 0xF1:
        case 0xF2:
            v = *D_801162B0[win] - 0xEA;
            name = func_800257CC(v);
            if (name[D_801162AC[win]] == 0xFF || D_801162AC[win] >= 9) {
                D_801162B0[win]++;
                D_801162AC[win] = 0;
                break;
            }
            D_801162B4[win][D_80083274[win].len] = name[D_801162AC[win]];
            D_80083274[win].len++;
            D_801162AC[win]++;
            D_80083274[win].chars++;
            D_801162A0[win] -= cost;
            break;
        case 0xF3:
        case 0xF4:
        case 0xF5:
            /* a party member by slot, 0xD2s for an empty one */
            id = D_8009CBDC.banks.bytes[0x109 + *D_801162B0[win] - 0xF3];
            if (id == 0xFF) {
                if (D_801162AC[win] >= 9) {
                    D_801162B0[win]++;
                    D_801162AC[win] = 0;
                    break;
                }
                D_801162B4[win][D_80083274[win].len] = 0xD2; /* FIELD's dots are 0xA9 */
                D_80083274[win].len++;
                D_801162AC[win]++;
                D_80083274[win].chars++;
                D_801162A0[win] -= cost;
                break;
            }
            name = func_800257CC(id);
            if (name[D_801162AC[win]] == 0xFF || D_801162AC[win] >= 9) {
                D_801162B0[win]++;
                D_801162AC[win] = 0;
                break;
            }
            D_801162B4[win][D_80083274[win].len] = name[D_801162AC[win]];
            D_80083274[win].len++;
            D_801162AC[win]++;
            D_80083274[win].chars++;
            D_801162A0[win] -= cost;
            break;
        case 0xFE:
            D_801162B4[win][D_80083274[win].len] = *D_801162B0[win];
            D_801162B0[win]++;
            D_80083274[win].len++;
            switch (*D_801162B0[win]) {
            case 0xDC:
                D_80083274[win].len--;
                D_801162B0[win]++;
                D_80083274[win].state = 13;
                D_8011629C[win] = 1;
                D_801162A0[win] = 0;
                goto end;
            case 0xE0:
                D_80083274[win].len--;
                D_801162B0[win]++;
                D_80083274[win].state = 11;
                D_8011629C[win] = 1;
                D_801162A0[win] = 0;
                goto end;
            case 0xDE:
            case 0xDF:
            case 0xE1:
                /* a variable in digits, one per pass: the FE stays in front until they run out */
                D_80083274[win].len--;
                D_801162B0[win]--;
                if (D_801163C4[win] == -1) {
                    v = world_win_text_var(win);
                    if (D_8009D820 & 3)
                        world_trace_value("mpara=", v, 4);
                    switch (D_801162B0[win][1]) {
                    case 0xDE:
                        world_text_decimal(v, D_801163C8[win]);
                        break;
                    case 0xE1:
                        world_text_decimal_padded(v, D_801163C8[win]);
                        break;
                    case 0xDF:
                        world_text_hex(v, D_801163C8[win]);
                        break;
                    }
                    D_801163C4[win]++;
                    break;
                }
                if (D_801163C8[win][D_801163C4[win]] == 0xFF || D_801163C4[win] >= 8) {
                    D_801162B0[win] += 2;
                    D_801163C4[win] = -1;
                    D_801163C0[win]++;
                    break;
                }
                D_801162B4[win][D_80083274[win].len] = D_801163C8[win][D_801163C4[win]];
                D_80083274[win].len++;
                D_801163C4[win]++;
                D_80083274[win].chars++;
                D_801162A0[win] -= cost;
                break;
            case 0xE2:
                /* a string from the variables: its address and length follow */
                D_80083274[win].len--;
                D_801162B0[win]--;
                if (D_801163C4[win] == -1) {
                    v = D_801162B0[win][2];
                    v |= D_801162B0[win][3] << 8;
                    len = D_801162B0[win][4];
                    len |= D_801162B0[win][5] << 8;
                    if (D_8009D820 & 3)
                        world_trace_value("gstr=", v, 4);
                    if (D_8009D820 & 3)
                        world_trace_value("glen=", len, 4);
                    for (i = 0; i < len; i++)
                        D_801163C8[win][i] = D_8009CBDC.banks.bytes[v + i];
                    D_801163C8[win][i] = 0xFF;
                    D_801163C4[win]++;
                    break;
                }
                if (D_801163C8[win][D_801163C4[win]] == 0xFF) {
                    D_801162B0[win] += 6;
                    D_801163C4[win] = -1;
                    break;
                }
                D_801162B4[win][D_80083274[win].len] = D_801163C8[win][D_801163C4[win]];
                D_80083274[win].len++;
                D_801163C4[win]++;
                D_80083274[win].chars++;
                D_801162A0[win] -= cost;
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
                D_801162B4[win][D_80083274[win].len] = *D_801162B0[win];
                D_801162B0[win]++;
                D_80083274[win].len++;
                break;
            case 0xDD:
                /* a wait: its frames follow */
                D_80083274[win].state = 3;
                D_801162B0[win]++;
                D_80083274[win].len++;
                D_801163D0[win] = *D_801162B0[win];
                D_801162B0[win]++;
                D_80083274[win].len++;
                D_801163D0[win] |= *D_801162B0[win] << 8;
                D_801162B0[win]++;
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
            D_801162B4[win][D_80083274[win].len] = *D_801162B0[win];
            D_801162B0[win]++;
            D_80083274[win].len++;
        default:
        put:
            D_801162B4[win][D_80083274[win].len] = *D_801162B0[win];
            D_801162B0[win]++;
            D_80083274[win].len++;
            D_80083274[win].chars++;
            D_801162A0[win] -= cost;
            break;
        }
    }
end:
    D_801162B4[win][D_80083274[win].len] = 0xFF;
}

void world_win_scroll_step(short win)
{
    if (D_8008326C[win] != D_800722C4) {
        if (D_8009D820 & 3)
            world_trace_value(D_800A09BC, win, 1);
        return;
    }
    if (D_80083274[win].scroll & 0xF)
        D_80083274[win].scroll -= 2;
    else
        D_80083274[win].state = 2;
}

void world_win_page_scroll_step(short win)
{
    short y;

    if (D_8008326C[win] != D_800722C4) {
        if (D_8009D820 & 3)
            world_trace_value(D_800A09BC, win, 1);
        return;
    }
    y = D_80083274[win].scroll;
    if (y + D_801162A8[win] > 0) {
        D_80083274[win].scroll = y - (D_8011629C[win] >> 2);
        if (D_8009C6E0->keys_alt[0] & 0x20) {
            if (++D_8011629C[win] > 0x80)
                D_8011629C[win] = 0x80;
        } else {
            if (--D_8011629C[win] < 2)
                D_8011629C[win] = 1;
        }
    } else {
        D_80083274[win].state = 9;
    }
}

void world_win_text_clear(short win)
{
    if (D_8008326C[win] != D_800722C4) {
        if (D_8009D820 & 3)
            world_trace_value(D_800A09BC, win, 1);
        return;
    }
    D_80083274[win].state = 2;
    D_80083274[win].len = 0;
    D_80083274[win].chars = 0;
    D_80083274[win].scroll = 0;
    D_80083274[win].lines = 0;
    D_801162B4[win][0] = 0xFF;
    D_801162A4[win] = 0;
    D_8011629C[win] = 1;
}

int world_win_close_step(short win)
{
    if (D_8008326C[win] != D_800722C4) {
        if (D_8009D820 & 3)
            world_trace_value(D_800A09BC, win, 1);
        return 1;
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
#define WIN_VAR(win) D_801163B8[win][D_801163C0[win]]
int world_win_text_var(short win)
{
    int v;
    unsigned short a;

    switch (D_801163B4[win][D_801163C0[win]]) {
    case 0:
        v = WIN_VAR(win);
        break;
    case 1:
        v = BYTE(D_8009CBDC.banks.bytes, WIN_VAR(win));
        break;
    case 2:
        a = WIN_VAR(win);
        v = D_8009CBDC.banks.bytes[a];
        v |= D_8009CBDC.banks.bytes[a + 1] << 8;
        break;
    case 3:
        v = BYTE(D_8009CBDC.banks.bytes, WIN_VAR(win) + 0x100);
        break;
    case 4:
        a = WIN_VAR(win) + 0x100;
        v = D_8009CBDC.banks.bytes[a];
        v |= D_8009CBDC.banks.bytes[a + 1] << 8;
        break;
    case 11:
        v = BYTE(D_8009CBDC.banks.bytes, WIN_VAR(win) + 0x200);
        break;
    case 12:
        a = WIN_VAR(win) + 0x200;
        v = D_8009CBDC.banks.bytes[a];
        v |= D_8009CBDC.banks.bytes[a + 1] << 8;
        break;
    case 13:
        v = BYTE(D_8009CBDC.banks.bytes, WIN_VAR(win) + 0x300);
        break;
    case 15:
        v = BYTE(D_8009CBDC.banks.bytes, WIN_VAR(win) + 0x400);
        break;
    case 14:
        a = WIN_VAR(win) + 0x300;
        v = D_8009CBDC.banks.bytes[a];
        v |= D_8009CBDC.banks.bytes[a + 1] << 8;
        break;
    case 7:
        a = WIN_VAR(win) + 0x400;
        v = D_8009CBDC.banks.bytes[a];
        v |= D_8009CBDC.banks.bytes[a + 1] << 8;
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
void world_text_decimal(unsigned short v, unsigned char *out)
{
    int started = 0;
    short div = 10000;
    short n = 0;
    short d;

    do {
        d = v / div;
        if (started || d) {
            started = 1;
            out[n] = D_800C7304[d];
            n++;
        }
        v -= d * div;
        div /= 10;
    } while (div > 1);
    out[n] = D_800C7304[v];
    out[n + 1] = 0xFF;
}

/* v in decimal, in the game's text, leading zeros as 0x3F */
void world_text_decimal_padded(unsigned short v, unsigned char *out)
{
    int started = 0;
    short div = 10000;
    short n = 0;
    short d;

    do {
        d = v / div;
        if (started || d) {
            started = 1;
            out[n] = D_800C7304[d];
            n++;
        } else {
            out[n] = 0x3F; /* FIELD's pads with 0 */
            n++;
        }
        v -= d * div;
        div /= 10;
    } while (div > 1);
    out[n] = D_800C7304[v];
    out[n + 1] = 0xFF;
}

/* v in hex, in the game's text, without leading zeros */
void world_text_hex(unsigned short v, unsigned char *out)
{
    int started = 0;
    short div = 0x1000;
    short n = 0;
    short d;

    do {
        d = v / div;
        if (started || d) {
            started = 1;
            out[n] = D_800C7304[d];
            n++;
        }
        v -= d * div;
        div /= 16;
    } while (div > 1);
    out[n] = D_800C7304[v];
    out[n + 1] = 0xFF;
}

/* The dialogue string idx into the banks at 0x368 (23 bytes at most, then FF), the names spelt out; FIELD's also
 * spells out the joined punctuation (E2-E4). */
int world_dialogue_to_string(short idx)
{
    unsigned char *p;
    unsigned char *name;
    short m;
    short n;

    if (!D_80116298) {
        world_debug_message(D_800A09AC);
        return 0;
    }
    p = D_80116298;
    m = 0;
    n = 0;
    p += D_80116298[idx * 2 + 2];
    p += D_80116298[idx * 2 + 3] << 8;
    do {
        switch (*p) {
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
                D_8009CBDC.banks.bytes[0x368 + n] = name[m];
                m++;
                n++;
            }
            break;
        case 0xFA:
        case 0xFB:
        case 0xFC:
        case 0xFD:
        case 0xFE:
            D_8009CBDC.banks.bytes[0x368 + n] = *p++;
            n++;
        default:
            D_8009CBDC.banks.bytes[0x368 + n] = *p++;
            n++;
            break;
        case 0xFF:
            goto end;
        }
    } while (n < 23);
end:
    D_8009CBDC.banks.bytes[0x368 + n] = 0xFF;
    return 1;
}

/* A character's name from the dialogue string idx. */
void world_set_char_name(short id, short idx)
{
    unsigned char *p;
    unsigned char *name;
    short n;

    if (!D_80116298) {
        world_debug_message(D_800A09AC);
        return;
    }
    p = D_80116298;
    n = 0;
    p += D_80116298[idx * 2 + 2];
    p += D_80116298[idx * 2 + 3] << 8;
    name = func_800257CC(id);
    while (*p != 0xFF) {
        *name++ = *p++;
        n++;
    }
    if (n < 9)
        *name = 0xFF;
}

void world_reset_riding(void)
{
    D_801163D4 = 0;
    D_801163D8 = 0;
    D_801163E8 = D_801163E0;
    D_801163EC = 0;
    D_801163DC = 0;
}

void world_set_camera_offset(int distance)
{
    SVECTOR v;
    int kind;

    world_player_undo_move();
    world_select_player();
    v.vy = 0;
    v.vx = 0;
    kind = world_player_model();
    if (kind == 5 || kind == 13) {
        if (distance)
            v.vz = distance;
        else
            v.vz = world_player_held() ? 100 : 800;
        world_turn_y(&v, world_player_facing());
    } else {
        v.vz = 300;
        world_turn_y(&v, world_player_facing() + 0x400);
    }
    world_entity_move(v.vx, v.vz);
}

void world_push_ridden(unsigned char v)
{
    if (D_801163E8 < D_801163E0 + 8)
        *D_801163E8++ = v;
}

int world_pop_ridden(void)
{
    return D_801163E0 < D_801163E8 ? *--D_801163E8 : 0;
}

int world_peek_ridden(void)
{
    int v = 0;

    if (D_801163E0 < D_801163E8)
        v = D_801163E8[-1];
    return v;
}

void world_set_ridden_base(int v)
{
    D_801163E0[0] = v;
}

int world_ridden_any(void)
{
    return D_801163E0 < D_801163E8;
}

void world_get_on(void)
{
    VECTOR pos;

    if (world_player_model() == 5 && D_801163EC) {
        world_player_set_hold(1);
        world_set_zoom_dir(1);
        return;
    }
    if (!world_entity_other_active())
        return;
    world_entity_get_pos(&pos);
    world_move_focus(&pos, world_current_model() == 3 ? -1 : 1);
    world_push_ridden(world_player_model());
    if (world_entity_on_chocobo()) {
        world_board();
        world_play_song(2);
        return;
    }
    world_free_player_rider();
    world_free_player();
    world_set_player();
    switch (world_player_model()) {
    case 3:
        world_player_set_hold(1);
        world_set_zoom_dir(1);
        world_fx_player_puff();
        if (world_song() < 6)
            world_play_song(world_progress_1000s() ? 1 : 3);
        break;
    case 6:
        world_loop_effect(0x1EC);
        break;
    }
}

int world_can_get_off(void)
{
    int ground = world_player_ground_type();

    if (world_player_on_chocobo())
        return (0x221B0F03 >> ground) & 1;
    switch (world_player_model()) {
    case 5:
        return (0x70 >> ground) & 1;
    case 3:
        return ground == 0;
    case 6:
        return (0x221B0F83 >> ground) & 1;
    case 13:
        return 1;
    }
    return 0;
}

void world_get_off(void)
{
    int kind = world_player_model();

    if (D_801163D4)
        return;
    if (world_can_get_off()) {
        if (kind == 3 || (kind == 5 && world_player_held()))
            world_set_zoom_dir(-1);
        else
            world_set_controls(0, 2);
        D_801163D4 = 1;
        if (kind == 3 || kind == 4)
            world_player_set_no_scripts(1);
    }
    if (world_player_ground_type() == 27)
        world_script_system(9);
}

void world_set_boarding(void)
{
    D_801163D4 = 1;
}

/* Getting on and off vehicles (the button 0x40, pressed and let go within 14 frames). */
void world_vehicle_button(int ask)
{
    VECTOR here, there;
    int on_highwind = world_player_model() == 3;
    unsigned int keys;
    int kind, below;
    short angle;
    unsigned char prev;

    if (D_801163D8) {
        D_801163D8--;
        return;
    }
    if (world_get_zoom_dir() || world_get_map() == 3)
        return;
    keys = func_8001C8D4();
    if (!D_801163D4 && ask == 1)
        world_get_on();
    else if (world_controls_on() && !(keys & (world_player_on_chocobo() ? 0xF040 : 0x40)) && D_801163DC >= 1 && D_801163DC <= 14
             && (!world_player_model_in(0x2000) || world_player_ground_type() == 18))
        world_get_off();
    else if (D_801163D4 == 1)
        D_801163D4 = 2;
    else if (D_801163D4 == 2) {
        D_801163D4 = 0;
        world_select_player();
        kind = world_current_model();
        world_entity_get_pos(&here);
        world_entity_get_prev(&there);
        world_set_controls(1, 2);
        if (here.vx != there.vx || here.vz != there.vz) {
            world_encounter_delay_short();
            if (on_highwind) {
                world_player_set_hold(0);
                world_player_set_no_scripts(0);
            }
            world_entity_undo_move();
            world_set_roll(0);
            if (kind == 5 && world_player_held())
                world_player_set_hold(0);
            else {
                if (kind == 4)
                    world_player_set_no_scripts(0);
                world_script_call(kind, 5);
                if (kind == 4)
                    world_player_set_no_scripts(1);
                if (world_entity_on_chocobo()) {
                    angle = VIEW(world_angle_to, int (*)(VECTOR *, VECTOR *))(&there, &here) - 0x400;
                    world_entity_set_dir(angle);
                    world_pop_ridden();
                    below = kind < 41;
                    world_current_get_off();
                    if (below)
                        world_set_player();
                    world_entity_set_anim(2);
                    world_entity_set_dir(angle);
                    world_play_song(1);
                    world_set_controls(0, 6);
                    if (kind == 4)
                        world_want_ground_event();
                    else if (!below) {
                        world_select_entity(world_leader_model());
                        world_set_player();
                    }
                    world_set_restore_pos(&here);
                } else {
                    world_new_entity();
                    prev = world_pop_ridden();
                    if (world_model_is_chocobo(prev)) {
                        VIEW(world_entity_set_model, void (*)(unsigned char))(world_peek_ridden());
                        world_set_player();
                        world_new_entity();
                        VIEW(world_entity_set_model, void (*)(unsigned char))(prev);
                        world_board();
                    } else {
                        VIEW(world_entity_set_model, void (*)(unsigned char))(prev);
                        world_set_player();
                        if (on_highwind)
                            world_restore_map_mode();
                    }
                    world_warp_player(&here);
                    world_play_song(world_player_on_chocobo() ? 2 : 1);
                    if (kind == 6)
                        world_loop_effect(-0x1EC);
                    else if (kind == 5)
                        world_loop_effect(-0x1ED);
                    world_move_focus(&here, 1);
                }
            }
        } else {
            if (world_player_model() == 3 || world_player_model() == 4)
                world_player_set_no_scripts(0);
            if (on_highwind || (world_player_model() == 5 && world_player_held()))
                world_set_zoom_dir(1);
        }
    }
    if (keys & 0x40)
        D_801163DC++;
    else
        D_801163DC = 0;
}

int world_boarding(void)
{
    return D_801163D4;
}

void world_set_model5_holds(int v)
{
    D_801163EC = v;
}

#ifdef NON_MATCHING
/* NON_MATCHING: which addresses GCC strength-reduces in the buffer loop (the game: the FT4 by giv, the
 * SPRT as buf * 5 << 2, the G3 from buf each time) and the marker loop's order. */
void world_minimap_init(void)
{
    POLY_FT4 *ft4;
    SPRT *sprt;
    POLY_G3 *g3;
    SPRT_8 *mark;
    int buf, i;

    for (buf = 0; buf < 2; buf++) {
        ft4 = &D_800C7314[buf];
        setlen(ft4, 9);
        setcode(ft4, 0x2E);
        D_800C7314[buf].tpage = getTPage(0, 0, 704, 256);
        sprt = &D_800C7364[buf];
        setlen(sprt, 4);
        setcode(sprt, 0x66);
        func_80044A68(&D_801164B0[buf], 0, 1, getTPage(0, 0, 576, 256), 0);
        for (i = 0; i < 6; i++) {
            mark = &D_801163F0[buf][i];
            *(unsigned int *)&mark->r0 = D_800C73C4[i];
            setlen(mark, 3);
            mark->u0 = 0x84;
            mark->clut = 0x7CC8;
            setcode(mark, 0x76);
        }
        func_80044A68(&D_801164C8[buf], 0, 1, getTPage(0, 0, 576, 256), 0);
        g3 = &D_800C738C[buf];
        setlen(g3, 6);
        setcode(g3, 0x32);
        func_80044A68(&D_801164E0[buf], 0, 1, getTPage(0, 1, 576, 256), 0);
    }
    D_801164FC = 0;
    D_801164F8 = 0;
    D_80116500 = 8;
}
#undef getTPage
#else
INCLUDE_ASM("asm/overlay/world/nonmatchings/world", world_minimap_init);
#endif

#ifdef NON_MATCHING
/* NON_MATCHING: y0 and the player model swap s7/s8. */
/* The minimap: the map, a blinking marker per vehicle and the player, and the camera's arrow turned by YAW. */
void world_draw_minimap(short yaw)
{
    SVECTOR v;
    VECTOR out, pos;
    MATRIX m;
    SPRT_8 *mark;
    POLY_G3 *arrow;
    SPRT *small;
    POLY_FT4 *large;
    int scale, x0, y0, buf, player, i, t;

    if (D_801164F8 >= 2)
        return;
    if (D_801164F8 == 1 && !world_get_map())
        scale = 24;
    else
        scale = 8;
    D_80116500 = scale;
    x0 = 316 - scale * 11;
    y0 = 220 - scale * 8;
    buf = world_frame_index();
    player = world_player_model();
    for (i = 0; i < 6; i++) {
        if (!i)
            world_select_player();
        else if (D_800C73DC[i] == player || !world_select_entity(D_800C73DC[i]))
            continue;
        world_entity_get_pos(&pos);
        mark = &D_801163F0[buf][i];
        mark->x0 = x0 + (D_80116500 * pos.vx >> 15) - 4;
        mark->y0 = y0 + (D_80116500 * pos.vz >> 15) - 4;
        t = VSync(-1);
        t += i * 4;
        if (i)
            t >>= 1;
        t &= 0x10;
        mark->v0 = D_80116500 >= 9 ? t * 2 + 4 : t + 4;
        addPrim(D_800BD130, mark);
    }
    addPrim(D_800BD130, &D_801164C8[buf]);
    if (world_get_view() == 2 || world_get_view() == 3) {
        i = -16;
        arrow = &D_800C738C[buf];
        world_player_get_pos(&pos);
        arrow->x0 = x0 + (D_80116500 * pos.vx >> 15);
        arrow->y0 = y0 + (D_80116500 * pos.vz >> 15);
        v.vy = 0;
        v.vx = 0;
        v.vz = yaw;
        RotMatrix(&v, &m);
        out.vx = out.vy = out.vz = 0;
        TransMatrix(&m, &out);
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        if (D_80116500 == 8)
            i = -8;
        v.vx = i >> 1;
        v.vy = i;
        gte_ldv0(&v);
        gte_rt();
        gte_stlvnl(&out);
        arrow->x1 = arrow->x0 + out.vx;
        arrow->y1 = arrow->y0 + out.vy;
        v.vx = -v.vx;
        gte_ldv0(&v);
        gte_rt();
        gte_stlvnl(&out);
        arrow->x2 = arrow->x0 + out.vx;
        arrow->y2 = arrow->y0 + out.vy;
        addPrim(D_800BD130, arrow);
        addPrim(D_800BD130, &D_801164E0[buf]);
    }
    if (D_80116500 == 8) {
        small = &D_800C7364[buf];
        small->x0 = x0;
        small->y0 = y0;
        addPrim(D_800BD130, small);
        addPrim(D_800BD130, &D_801164B0[buf]);
    } else {
        large = &D_800C7314[buf];
        large->x1 = large->x3 = x0 + D_80116500 * 9;
        large->x0 = large->x2 = x0;
        large->y2 = large->y3 = y0 + D_80116500 * 7;
        large->y0 = large->y1 = y0;
        addPrim(D_800BD130, large);
    }
}
#else
INCLUDE_ASM("asm/overlay/world/nonmatchings/world", world_draw_minimap);
#endif

void world_set_map_mode(short v)
{
    D_801164F8 = v;
    if (world_player_model() != 3)
        D_801164FC = D_801164F8;
}

short world_map_mode(void)
{
    return D_801164F8;
}

void world_restore_map_mode(void)
{
    if (D_801164F8 == 1)
        D_801164F8 = D_801164FC;
}

#ifdef NON_MATCHING
/* Hand-written in the game (no stack frame, t registers, a loop GCC can't emit); this C does the same
 * with single GTE moves. */
/* Hand-written in the game. The curve: a mesh's vertices (8 bytes each, a fixed 122) copied to the scratchpad and
 * projected; one past depth CURVE (SZ / 4) drops by ((past >> 6) + (|SX - 160| >> 5))^2. Each vertex's drop is
 * applied a step late, so the last one keeps its height. */
void world_curve(unsigned int *v, int curve)
{
    unsigned int *s = (unsigned int *)0x1F800000;
    int depth = 0, sx = 0, drop;

    gte_mtc2(9, 0);
    gte_mtc2(11, 0);
    do {
        gte_mtc2(0, v[0]);
        gte_mtc2(1, v[1]);
        s[0] = v[0];
        s[1] = v[1];
        gte_op(0x4A180001); /* rtps */
        v += 2;
        s += 2;
        depth -= curve;
        if (depth > 0) {
            sx = (short)sx - 160;
            if (sx < 0)
                sx = -sx;
            drop = ((unsigned int)depth >> 6) + ((unsigned int)sx >> 5);
            ((short *)s)[-7] -= drop * drop; /* the vertex before's y */
        }
        depth = gte_mfc2(19) >> 2;
        sx = gte_mfc2(14);
    } while (s < (unsigned int *)0x1F8003D0);
}
#else
INCLUDE_ASM("asm/overlay/world/nonmatchings/world", world_curve);
#endif

#ifdef NON_MATCHING
/* Hand-written in the game (no stack frame, t registers); this C does the same with single GTE moves. */
/* Hand-written in the game. Projects the scratchpad's vertices three at a time (42 times) in place: each 8-byte vertex
 * becomes its SXY, its SZ (16 bits) and two flags, x on screen (< 320) and y (< 240), unsigned. The flags of a group
 * are written while the next is projected, so the last group keeps its SZ's high half. */
void world_project(void)
{
    unsigned char *s = (unsigned char *)0x1F800000;
    unsigned int sxy;
    int n = 42, k;

    do {
        gte_mtc2(0, ((unsigned int *)s)[0]);
        gte_mtc2(1, ((unsigned int *)s)[1]);
        gte_mtc2(2, ((unsigned int *)s)[2]);
        gte_mtc2(3, ((unsigned int *)s)[3]);
        gte_mtc2(4, ((unsigned int *)s)[4]);
        gte_mtc2(5, ((unsigned int *)s)[5]);
        n--;
        gte_op(0x4A280030); /* rtpt */
        if ((unsigned int)s & 0xFFFF) {
            for (k = 0; k < 3; k++) {
                sxy = *(unsigned int *)(s - 0x18 + k * 8);
                s[-0x12 + k * 8] = (sxy & 0xFFFF) < 320;
                s[-0x11 + k * 8] = (sxy >> 16) < 240;
            }
        }
        ((unsigned int *)s)[0] = gte_mfc2(12);
        ((unsigned int *)s)[1] = gte_mfc2(17);
        ((unsigned int *)s)[2] = gte_mfc2(13);
        ((unsigned int *)s)[3] = gte_mfc2(18);
        ((unsigned int *)s)[4] = gte_mfc2(14);
        ((unsigned int *)s)[5] = gte_mfc2(19);
        s += 0x18;
    } while (n > 0);
}
#else
INCLUDE_ASM("asm/overlay/world/nonmatchings/world", world_project);
#endif

#ifdef NON_MATCHING
/* Hand-written in the game (no stack frame, t registers, a loop GCC can't emit); this C does the same
 * with single GTE moves. */
/* Hand-written in the game. Builds the POLY_GT3 packets (from P) of the triangles from TRI to END: one goes when
 * some corner is on screen across and some down (world_project's flags) and it faces the camera (nclip >= 0). Its
 * colours are NCT of its corners' normals (NORMALS, 8 bytes each), its depth its farthest corner's SZ; fog moves
 * the palette down a row per 8 of depth past D_800BD138, at most 15. */
void world_build_triangles(WorldTriangle *tri, WorldTriangle *end, unsigned char *normals, POLY_GT3 *p)
{
    unsigned char *s = (unsigned char *)0x1F800000;
    unsigned int c, z0, z1, z2, flags, far, tex, *ot;
    int i0, i1, i2, x[3], y[3], fog, left, right;

    end--;
    do {
        c = ((unsigned int *)tri)[0] << 3;
        i0 = c & 0x3F8;
        i1 = (c >> 8) & 0x3F8;
        i2 = (c >> 16) & 0x3F8;
        gte_mtc2(12, *(unsigned int *)(s + i0));
        gte_mtc2(13, *(unsigned int *)(s + i1));
        gte_mtc2(14, *(unsigned int *)(s + i2));
        z0 = *(unsigned int *)(s + i0 + 4);
        z1 = *(unsigned int *)(s + i1 + 4);
        z2 = *(unsigned int *)(s + i2 + 4);
        flags = (z0 | z1 | z2) >> 16;
        z0 &= 0xFFFF;
        z1 &= 0xFFFF;
        z2 &= 0xFFFF;
        gte_op(0x4B400006); /* nclip */
        if (!(flags & 0xFF) || !(flags & 0xFF00))
            continue;
        if (D_800BD144 && D_800BD144 == tri)
            D_800BD144 = 0;
        if (gte_mfc2(24) < 0)
            continue;
        if ((int)(z0 - z1) < 0)
            far = (int)(z1 - z2) < 0 ? z2 : z1;
        else
            far = (int)(z0 - z2) < 0 ? z2 : z0;
        gte_mtc2(6, ((unsigned int *)p)[1]);
        gte_mtc2(0, *(unsigned int *)(normals + i0));
        gte_mtc2(1, *(unsigned int *)(normals + i0 + 4));
        gte_mtc2(2, *(unsigned int *)(normals + i1));
        gte_mtc2(3, *(unsigned int *)(normals + i1 + 4));
        gte_mtc2(4, *(unsigned int *)(normals + i2));
        gte_mtc2(5, *(unsigned int *)(normals + i2 + 4));
        if ((int)(far - D_800BD134) <= 0) {
            x[0] = (short)gte_mfc2(12);
            x[1] = (short)gte_mfc2(13);
            x[2] = (short)gte_mfc2(14);
            left = x[0] < 160 || x[1] < 160 || x[2] < 160;
            right = x[0] > 160 || x[1] > 160 || x[2] > 160;
            if (left && right) {
                y[0] = gte_mfc2(12) >> 16;
                y[1] = gte_mfc2(13) >> 16;
                y[2] = gte_mfc2(14) >> 16;
                left = y[0] < 160 || y[1] < 160 || y[2] < 160;
                right = y[0] > 160 || y[1] > 160 || y[2] > 160;
                if (left && right)
                    D_800BD13C = 1;
            }
        }
        *(unsigned int *)&p->x0 = gte_mfc2(12);
        *(unsigned int *)&p->x1 = gte_mfc2(13);
        *(unsigned int *)&p->x2 = gte_mfc2(14);
        gte_op(0x4AD80420); /* nct */
        fog = 0;
        if (D_800BD138 && (int)(far - D_800BD138) > 0) {
            fog = ((far - D_800BD138) >> 3) & 0xFFC0;
            if (fog - 0x3C0 > 0)
                fog = 0x3C0;
        }
        tex = D_800BD148[(((unsigned int *)tri)[2] >> 16) & 0x1FF];
        *(unsigned int *)&p->u2 = ((unsigned int *)tri)[2];
        *(unsigned int *)&p->u1 = (tex >> 16 << 16) | (((unsigned int *)tri)[1] >> 16);
        *(unsigned int *)&p->u0 = (tex + fog) << 16 | (((unsigned int *)tri)[1] & 0xFFFF);
        ot = (unsigned int *)((char *)D_800BD130 + ((far >> 2) & 0xFFFC));
        p->tag = (p->tag & 0xFF000000) | *ot;
        *ot = (unsigned int)p & 0xFFFFFF;
        *(unsigned int *)&p->r0 = gte_mfc2(20);
        *(unsigned int *)&p->r1 = gte_mfc2(21);
        *(unsigned int *)&p->r2 = gte_mfc2(22);
        p++;
    } while (tri++ < end);
}
#else
INCLUDE_ASM("asm/overlay/world/nonmatchings/world", world_build_triangles);
#endif

#ifdef NON_MATCHING
/* Hand-written in the game (no stack frame, t registers); this C does the same with OP, so it leaves the
 * GTE's rotation matrix changed the same way. */
/* An edge's side: the GTE's OP (no shift) with R11, R33 the edge and IR1, IR3 the point, MAC2 = R33 * IR1 - R11 * IR3
 * (R22 and IR2 stay 0). */
#define EDGE(a, b, side)                                                                                               \
    {                                                                                                                  \
        gte_ctc2(0, (b)->x - (a)->x);                                                                                  \
        gte_ctc2(4, (b)->z - (a)->z);                                                                                  \
        gte_mtc2(11, p[2] - (a)->z);                                                                                   \
        gte_mtc2(9, p[0] - (a)->x);                                                                                    \
        gte_op(0x4B70000C);                                                                                            \
        side = gte_mfc2(26);                                                                                           \
    }
/* Hand-written in the game. Whether P (x, z) is inside triangle TRI (three vertex numbers, the scratchpad's vertices)
 * seen from above; if so, the plane's height there in *Y and 1, else 0. Leaves the GTE's rotation matrix changed. */
int world_triangle_height(unsigned int *tri, short *p, int *y)
{
    WorldVertex *s = (WorldVertex *)0x1F800000;
    WorldVertex *v0 = &s[*tri & 0x7F];
    WorldVertex *v1 = &s[(*tri >> 8) & 0x7F];
    WorldVertex *v2 = &s[(*tri >> 16) & 0x7F];
    int side, ny;

    gte_ctc2(2, 0);
    gte_mtc2(10, 0);
    EDGE(v0, v1, side);
    if (side > 0)
        return 0;
    EDGE(v1, v2, side);
    if (side > 0)
        return 0;
    EDGE(v2, v0, side);
    if (side > 0)
        return 0;
    /* the plane's normal, (v1 - v0) x (v2 - v0) */
    gte_ctc2(0, v1->x - v0->x);
    gte_ctc2(2, v1->y - v0->y);
    gte_mtc2(9, v2->x - v0->x);
    gte_mtc2(10, v2->y - v0->y);
    gte_ctc2(4, v1->z - v0->z);
    gte_mtc2(11, v2->z - v0->z);
    gte_op(0x4B70000C);
    ny = gte_mfc2(26) >> 8;
    if (ny)
        *y = (ny * v0->y + (gte_mfc2(25) >> 8) * (v0->x - p[0]) + (gte_mfc2(27) >> 8) * (v0->z - p[2])) / ny;
    else
        *y = (v0->y + v1->y + v2->y) / 3;
    return 1;
}
#undef EDGE
#else
INCLUDE_ASM("asm/overlay/world/nonmatchings/world", world_triangle_height);
#endif
