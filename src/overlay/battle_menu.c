/* BATTLE/BATTLE.X, code 0x800D84F8-0x800E7A38, rodata 0x800A0DD4-0x800A1158. */

#include "common.h"
#include "main.h"
#include "prims.h"
#include "battlex.h"

/* The exe's pad state. Not menu.h's declarations: the battle's menus reload the pad's repeat at every use (a
 * volatile), where menu.h has it plain for the menus. */
typedef struct PadState {
    unsigned short held, prev, pressed, repeat;
} PadState;
extern PadState field_pad1;
extern unsigned short D_80062D7C; /* pressed */
extern volatile unsigned short D_80062D7E; /* repeat */

/* A battle window (0x98 bytes, 0x800F1E54): its frame, the clip its contents draw to, the boxes drawn in it and the
 * script of sprites its contents start with. */
typedef struct {
    short x, y, w, h;
    short clip_x, clip_y, clip_w, clip_h; /* clip_x/y from the frame's corner */
    short nbox;
    struct {
        short x0, y0, x1, y1;
    } box[16];
    unsigned char pad92[2];
    short *script; /* a count, then the sprites */
} BattleWindow;
extern BattleWindow D_800F1E54[29];
extern unsigned char D_800F514C[32]; /* each window's state: 1 opening, 2 open, 3 closing */

/* Each member's 32 menu cursors (0x240 bytes): [0] commands, [1] items, [2] magic, [3] summons, [4] E.Skill,
 * [5] limits, [7], [8] two-choice prompts, [31] Manipulate's list. */
extern MenuCursor D_800F90B4[3][32];

/* A command menu's entry (6 bytes), 16 a member. */
typedef struct {
    unsigned char id, x1, x2, flags; /* flags & 2: not usable */
    unsigned char pad4[2];
} BattleMenuEntry;
extern BattleMenuEntry D_80166F78[][16];

extern volatile int D_800F1998; /* frames shown */
extern unsigned char D_80062D99; /* pause asked for */
extern short D_800FAFD4; /* the list's index */
extern short D_800F38A2; /* the targets */

/* The item list's count: the cursor stores wait for its load, as a struct's field. */
extern struct {
    unsigned char count;
} battle_items_rows;

/* The play time in seconds (main.c's), read as a volatile struct's field. */
extern struct {
    volatile unsigned int time;
} D_8009D264;

extern unsigned char D_80062D98; /* the game paused: tasks stand still */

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
extern struct {
    short v;
} D_800F5B74; /* in a struct: the game reloads after storing it */
extern struct {
    SVECTOR a, b;
} D_800F4E6C[2]; /* the ends a frame and two frames ago */
/* What battle_draw_shards draws: a model's data, flags (8 semi-transparent, 0x10 no depth cue, 0x20 both faces, 0x40 each
 * polygon's own texture page, 0x80 each its own grey, 0x100 its high bits into the colour word, 0x200 v mirrored), what
 * is added to the texture coordinates, the colour (or the depth cue's factor), the texture page and the CLUT, and an
 * offset for each polygon in turn. */
/* A triangle (16 bytes) and a quad (20) of the model: its vertices as byte offsets from the vertex list, a colour (low
 * byte) and page (high), the texture coordinates with the CLUT. */
extern int D_800F199C; /* how many D_800F9780 holds */
extern int D_800F9780[];
extern unsigned char D_800F19A4; /* the VSync mode: the video frames to a battle frame */

/* The other frame's buffers, as the game reaches them: by D_800F8368 at each use. */
#define OTHER_FRAME(f) D_800FAFF4[D_800F8368 == 0].f
#define LINK(f) ((unsigned int)(!D_800F8368 ? &D_800FAFF4[1].f : &D_800FAFF4[0].f) & 0xFFFFFF)
/* The battle frame's tile over the menu's area, tagged by bytes as libgpu's setlen and setcode do. */
typedef struct {
    unsigned char addr[3], len;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    short w, h;
} BattleTile;
extern int D_800F1990; /* the frame last shown */
extern int D_800F1994; /* which of the menu's two lists is built */
extern short D_800F198C;
extern unsigned char D_801620A0; /* set: the screen isn't cleared */
extern unsigned char D_80163C7C;
extern int D_80062FDC;
extern unsigned int D_800F508C[2][4]; /* the menu's lists */
extern unsigned int D_800F4E8C[2][64];
extern BattleTile D_800F512C[2];
extern DR_ENV D_800F50AC;
extern DRAWENV D_800F57D8; /* the menu's area */
extern short D_800F3896; /* the window the cursor is in */
extern struct {
    short x, y;
} D_800F3898; /* the cursor's place on screen */
extern unsigned char D_800F38A0;
extern unsigned char D_800F38A1;
extern unsigned char D_80162974; /* set: the menu dimmed */
extern volatile unsigned short D_80166F70;
extern volatile unsigned short D_80166F60;
extern volatile unsigned short D_80166F5C;
extern short D_801518E0;
extern unsigned char D_800F57D4;
extern void (*D_800F2F8C[])(void);
extern int D_800F311C;
extern int D_800FAFEC;
extern int D_800FAFF0;
#define setSemiTrans(p, abe) ((abe) ? setcode(p, (p)->code | 2) : setcode(p, (p)->code & ~2))
#define setShadeTex(p, tge) ((tge) ? setcode(p, (p)->code | 1) : setcode(p, (p)->code & ~1))
extern SPRT D_800F516C[2]; /* the target cursor */
extern DRAWENV D_800F551C[2];
extern DR_ENV D_800F531C[2];
extern short D_800FAFE4; /* the cursor's look */
#define setSprt(p) (setlen(p, 4), setcode(p, 0x64))
#define setRGB0(p, r, g, b) ((p)->r0 = (r), (p)->g0 = (g), (p)->b0 = (b))
#define setXY0(p, x, y) ((p)->x0 = (x), (p)->y0 = (y))
#define setWH(p, _w, _h) ((p)->w = (_w), (p)->h = (_h))
#define setTile(p) (setlen(p, 3), setcode(p, 0x60))
extern SPRT D_800F5194[2][4];
extern TILE D_800F525C[2][6]; /* the cursor's tiles, six a buffer */
extern DR_ENV D_800F539C[2];
extern DR_ENV D_800F541C[2];
extern SPRT D_800F5234[2];
extern DR_ENV D_800F549C[2];
extern unsigned char D_800FAFDC;
extern short D_800F310E;
extern short D_800F3120;
extern unsigned char D_800F38A9;
extern unsigned char D_80077F64[];
extern short D_800F3122;
extern unsigned short D_800F3124[5]; /* powers of ten */
extern unsigned char D_800F55D8[]; /* the text built */
extern unsigned char D_800492FC[5];
extern unsigned char *D_800F55D4; /* the text of windows 0x17 and 0x19 */
extern unsigned char *font_widths; /* by glyph: the left gap in bits 5-7 and the width below */
#define PRIM(type) ((type *)D_80163C74)
#define NEXT(type) ((type *)(D_80163C74 = PRIM(type) + 1) - 1)
extern union {
    unsigned char *b;
    unsigned short *h;
} D_80167A80; /* the window's script, being read */
extern RECT D_800FA674[3]; /* texture windows */
extern unsigned char D_80049208[12]; /* the window's four corner colours */
extern int D_800F3138;
extern int D_800F313C;
extern int D_800F3140;
extern unsigned char D_800F1E4F;
extern short D_800F1E50;
extern PartyMember members[3];
extern unsigned char D_8009CBDC[];
extern unsigned char D_8009D302; /* 0x40: the target cursor shows */
extern unsigned char D_800F3144[];
extern unsigned char D_800F38A6;
extern unsigned char D_800F5628; /* the windows drawn this frame */
extern unsigned char D_800F3148[]; /* the pause window's text */
extern unsigned char D_800F38A7;
extern unsigned char D_800F389C;
extern unsigned char D_80158CFC;
extern unsigned char D_80151698;
extern short D_800F389E;
extern unsigned short D_801516F8;
extern int D_800F99E4;
extern unsigned char D_800F5630;
extern unsigned char D_800F5638;
extern unsigned char D_800F563C;
extern unsigned short D_800F314E;
extern unsigned short D_800F562C;
extern unsigned short D_800F5634;
extern unsigned char D_800F38A4;
extern unsigned char D_800F38A5;
extern unsigned char D_800F389D;
extern unsigned char D_800F977C;
extern short D_800F3894;
extern unsigned char D_800F3150;
extern unsigned int save_gil;
extern unsigned int D_80151840;
extern unsigned char D_800F3163[];
extern int D_800F57CC;
extern unsigned char D_8009CA5E;
extern unsigned char D_80166F75;
extern short D_8016208C;
extern unsigned char D_800F3168[];
extern short D_80162970; /* the limit window's rows */
extern unsigned char D_80163604;
extern unsigned char D_8009D2FC;
extern void (*D_800F300C[32])(void); /* each window's handler */
extern unsigned char text_page_per_line;
extern unsigned char D_801635F8;
extern unsigned char D_80163600;
extern short D_800F3110;
extern int D_800F316C[4]; /* what each digit of the clock counts */
/* A gauge as the exe's func_80027408 draws it. */
typedef struct {
    short x, y, w, h;
    short value, max;
    short mode;   /* 0: no second bar, 1: a green one, else a red one */
    short value2; /* the second bar's */
    unsigned char r, g, b;
} Gauge;
extern int D_8015174C[];
extern int D_801517C8[];
extern int D_8015178C[];
extern int D_8015187C[];
extern unsigned char D_801031F4[];
extern unsigned char D_80151688[];
extern short D_800F32C8;   /* the shown HP and MP are set up */
extern short D_800F32C4;
extern short D_800F32C6;
extern int D_801516A4[3];
extern int D_801516CC[3];
extern unsigned char D_800F3184[][10];
extern unsigned int D_800F9F28[3]; /* each member's statuses */
extern int D_800F32E4[3]; /* the status each member's window shows, of those it has */
extern struct {
    unsigned short flags; /* bit 0: the member can't act */
    unsigned char pad2[14];
} D_801636C4[3];
extern unsigned char D_800F32CC[][3]; /* limit bar colours: [0] Fury, [2] Sadness, [0-7] a full bar's cycle */
/* Each member's lists for the battle's menus (0x440 bytes, 0x8009D8F8). */
typedef struct {
    unsigned char limits[0x5C]; /* the Limit list's ids */
    unsigned char pad5C[0x3E4];
} MemberMenu;
extern MemberMenu D_8009D8F8[3];
extern unsigned char D_800F32F3[]; /* by limit level: its label's v in the texture */
extern unsigned char D_800F32EF[]; /* by the list's length: the window's height + 6 */
extern TILE D_800F5740[2];         /* the window's background, by draw buffer */
extern unsigned char D_800F32F8[];
extern unsigned char D_800F3314[];
extern unsigned char D_800F3318[];
extern unsigned char D_800F3320[];
extern unsigned char D_800F33A0[];
extern unsigned char D_800F33AA;
extern unsigned char D_800F5760;
extern unsigned char D_800F5764;
extern unsigned char D_800F33AC[];        /* by speed: steps a symbol takes */
extern short D_800F338C[];                /* by reel: how far it has turned, in steps */
extern unsigned char D_800F332C[3][16];   /* the reels' symbols */
extern unsigned char D_800F335C[3][8][2]; /* by reel and symbol: its picture's u and v */
extern unsigned char D_800F576C[3];       /* by reel: the symbol it shows */
extern unsigned char D_800F5770[2];       /* how far the second and third reels may still slip */
extern unsigned char D_800F5768;          /* the reels slip into a line */
extern unsigned char D_800F5774;
extern unsigned char D_8009C84E;
extern unsigned short D_8009C862;
extern unsigned char D_80163B70[];
extern unsigned char D_800F33B0[][16];    /* the reels' symbols */
extern unsigned char D_800F3468;
extern int D_800F5778[];
extern unsigned char D_800F381C[];
extern unsigned char D_8009D2F8;
extern unsigned char D_8009D2F9;
extern unsigned char D_8009D2FA;
extern unsigned char D_8009D2FB;
extern unsigned char D_800F346C[];
extern unsigned char D_800F3478[];
extern unsigned char D_800F3490[];
extern unsigned char D_800F34A6[];
extern unsigned char D_800F34BC[];
extern unsigned char D_800F34E8[][32]; /* a title, then each symbol's name */
extern short D_800F3808[];           /* by reel: how far it has turned, in eighths of a symbol */
extern unsigned char D_800F3450[];   /* by symbol: its palette's row */
extern unsigned char D_800F9DA0;   /* effects of the slots' outcome, a bit each */
extern unsigned char D_800F384A[];
extern unsigned char D_800F3828[][0x22];
extern unsigned char D_800F38A8;
extern unsigned char D_80163626;  /* the command's target kind */

void func_8002708C(int x, int y, int glyph, int color);
void RotMatrix(SVECTOR *r, MATRIX *m);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void battle_sound_id(int id);
int func_800484A8(void);
int IsIdleGPU(int max);
void ContinueDraw(unsigned int *ot, int mode);
void func_8001CB48(void);
void func_8001C980(void);
void func_8004418C(unsigned int *ot, int n);
void func_8004433C(unsigned int *ot);
void func_800444AC(DISPENV *env);
void func_80043814(DRAWENV *env, int x, int y, int w, int h);
void func_80044AC0(void *p, DRAWENV *env);
void PutDrawEnv(DRAWENV *env);
void battle_link_frame(void);
void battle_cursor_reset(void);
void battle_set_prim_buffer(void);
void battle_update_target_cursor(unsigned int *ot);
void battle_draw_windows(unsigned int *ot);
void battle_menu_frame(void);
void battle_atb_frame(void);
void InitGeom(void);
void SetGeomOffset(int x, int y);
void SetGeomScreen(int h);
void SetDefDispEnv(DISPENV *env, int x, int y, int w, int h);
int battle_slot_title_width(void);
void battle_draw_target_hand(unsigned int *ot, short x, short y);
void battle_save_cursor_back(unsigned int *ot, short x, short y);
void battle_restore_cursor_back(unsigned int *ot, int x, int y);
void battle_draw_target_cursor(unsigned int *ot, short i);
void battle_draw_target_cursor2(unsigned int *ot, short i);
void func_800269C0(void *buf);
unsigned char *kind_text(int kind, int index, int names);
void battle_number_text(int n);
void SetSprt(void *p);
void SetSprt8(void *text);
void SetSprt16(void *text);
void SetTile(TILE *p);
void func_80044A68(void *p, int dfe, int dtd, int tpage, RECT *tw);
void battle_draw_enemy_marker(unsigned char i);
void battle_draw_window_text(unsigned int *ot, short win, unsigned char kind, unsigned short id, int unused);
void func_80026A00(unsigned int *ot);
void func_80026F44(int x, int y, unsigned char *text, int color);
void battle_draw_party_window(void);
void battle_draw_command_menu(void);
void battle_draw_item_list(void);
void battle_draw_magic_list(void);
void battle_draw_eskill_list(void);
void battle_draw_summon_list(void);
void battle_draw_limit_list(void);
void battle_draw_gil_window(void);
void battle_draw_restore_window(void);
void battle_draw_list9(void);
void battle_limit_slots(void);
void battle_draw_slot_reels(void);
void battle_cait_slots(void);
void battle_draw_slot_titles(void);
void func_80026A34(int dfe, int dtd, int tpage, RECT *tw);
void func_8001DE0C(RECT *r, int x, int y, int w, int h);
void func_8001E040(RECT *r);
void battle_window_clip_ot(unsigned int *ot, short win);
void battle_draw_window_boxes(unsigned int *ot, short win);
void battle_draw_window_contents(unsigned int *ot, short win);
int func_80026B70(unsigned char *text);
void battle_draw_pause(unsigned int *ot);
void battle_window_close(short win);
void battle_draw_window(unsigned int *ot, short win);
void battle_draw_cursor(unsigned int *ot);
void battle_sound_30_now(unsigned short x);
void battle_request_turn(short actor, short kind, short a, short b);
int battle_issue_command(void);
void func_800264A8(MenuCursor *cursor);
void battle_target_start(void);
void battle_sound_2b(unsigned short id);
void battle_on_limit_ready(void);
void battle_gauges_update(void);
short battle_menu_list_first(void);
void battle_window_open(short x, short y, short win);
void battle_check_commands(int member, int kind);
int attack_byte_10(int kind, int index);
void battle_slots_init(void);
void battle_slots_read_n(void);
int battle_slots_state_n(void);
void battle_slots_reset(void);
void battle_slots_read(void);
int battle_slots_state(void);
void func_80026448(MenuCursor *c, int col, int row, int cols, int rows, int pad0, int top, int pad4, int total, int padE, int scroll_step, int wrap_x, int wrap_y, unsigned short scrolling);
void battle_cait_load_reel(void);
void battle_set_answer(int a);
void battle_slots_stop_start(void);
int battle_cait_reel_stopped(void);
void battle_menu_list_rotate(void);
void battle_window_open_step(short i);
void battle_window_close_step(short i);
void battle_target_mask_by_kind(void);
void battle_target_input(void);
void battle_issue_two_commands(void);
void battle_windows_clear(void);
void func_80028CA0(short x, short y, int u, int v, int w, int h, int pal, int semi);
void func_80027408(Gauge *g);
void func_80027354(short x, short y, unsigned char *text, unsigned char pal);
int battle_window_state(short win);
void battle_draw_member_gauges(short m);
void func_80026B5C(void);
int func_80026C5C(int x, int y, int color, unsigned short ch);
void func_800285AC(int x, int y, int value, int h, int r, int g, int b);
void func_80028E00(int x, int y, int n, int digits, int color);
void battle_draw_item_icon(short x, short y, int id);
void battle_window_clip(short win);
void battle_draw_mp_window(int x, int y, int kind);
void func_80028930(short x, short y, short w, short h);
int battle_abs(int x);
int func_8002603C(unsigned char materia);
int battle_materia_kind_is(int kind, int x);
int battle_last_member_id(void);
int battle_last_member_slot(void);
void battle_remove_materia_kind(int character, int kind);
int func_80023788(int t);
int battle_target_group(void);
void battle_target_next(int mode);
int abs(int x);
short battle_target_nearest(short from, short side, short dir);
void battle_view_matrix(MATRIX *m, SVECTOR *eye, SVECTOR *rot);
void battle_look_at(MATRIX *m, SVECTOR *eye, SVECTOR *at, VECTOR *up);
void battle_look_at2(MATRIX *m, SVECTOR *eye, SVECTOR *at, VECTOR *up);
void battle_nothing_8A04(void);
int battle_abs2(int n);
void battle_nothing2_8A24(void);
void battle_list_clear(void);
void battle_list_add(int x);
void battle_nothing3_8A70(void);
void battle_set_vsync(unsigned char n);
int battle_end_frame(void);
void battle_unpause(void);
int battle_show_frame(void);
void battle_init_screen(int w, int h, int proj, unsigned char r, unsigned char g, unsigned char b);
void battle_nothing4_93DC(void);
void sub_800DBF7C(void);
void battle_show_name_window(short a, short b);
void battle_show_message(short a);
void battle_draw_help(unsigned int *ot);
void battle_menu_reset(void);
void battle_manipulate_select(void);
void battle_manipulate_spare(void);
void battle_window_open_none(void);
void battle_window_spare_none(void);
void battle_window_frame_none(void);
void battle_restore_window_open(void);
void battle_restore_window_frame(void);
void battle_restore_window_spare(void);
void battle_party_window_open(void);
void battle_menu_update(void);
void battle_party_window_spare(void);
void battle_coin_open(void);
void battle_coin_select(void);
void battle_coin_spare(void);
void battle_command_menu_open(void);
void battle_command_menu(void);
void battle_command_menu_spare(void);
void battle_item_menu_open(void);
void battle_item_select(void);
void battle_item_menu_spare(void);
void battle_magic_menu_open(void);
void battle_magic_select(void);
void battle_magic_menu_spare(void);
void battle_change_open(void);
void battle_change_select(void);
void battle_change_spare(void);
void battle_defend_open(void);
void battle_defend_select(void);
void battle_defend_spare(void);
void battle_summon_menu_open(void);
void battle_summon_select(void);
void battle_summon_menu_spare(void);
void battle_eskill_menu_open(void);
void battle_eskill_select(void);
void battle_eskill_menu_spare(void);
void battle_limit_menu_open(void);
void battle_limit_select(void);
void battle_limit_menu_spare(void);
void battle_tifa_slots_open(void);
void battle_tifa_slots_select(void);
void battle_tifa_slots_spare(void);
void battle_cait_slots_open(void);
void battle_cait_slots_select(void);
void battle_cait_slots_spare(void);
void battle_arena_prompt_open(void);
void battle_arena_prompt(void);
void battle_arena_prompt_spare(void);
void battle_yes_no_open(void);
void battle_yes_no(void);
void battle_menu_init(void);
void battle_draw_clock(void *ot, int x, int y, int time);
int battle_cloud_hp_fraction(void);
void battle_draw_menu_text(int y, int i);
void battle_cait_payout(void);

/* menu.h's scroll bar (battle_menu.c doesn't include menu.h: see PadState). */
typedef struct ScrollBar {
    short shown; /* rows on screen */
    short total; /* rows in the list */
    short top;   /* the first row shown */
    short x, y, w, h;
} ScrollBar;
void func_80028484(ScrollBar *s);

void func_80020058(int slot);
void member_update(unsigned char slot);

/* end of declarations */

void battle_view_matrix(MATRIX *m, SVECTOR *eye, SVECTOR *rot)
{
    RotMatrix(rot, m);
    gte_SetRotMatrix(m);
    gte_ldv0(eye);
    gte_rtv0();
    gte_stlvnl(m->t);
    m->t[0] = -m->t[0];
    m->t[1] = -m->t[1];
    m->t[2] = -m->t[2];
}

void battle_look_at(MATRIX *m, SVECTOR *eye, SVECTOR *at, VECTOR *up)
{
    VECTOR v, x, y, z;

    v.vx = at->vx - eye->vx;
    v.vy = at->vy - eye->vy;
    v.vz = at->vz - eye->vz;
    VectorNormal(&v, &z);
    if (z.vz == up->vz)
        z.vz++;
    gte_ldopv1(&z);
    gte_ldopv2(up);
    gte_op12();
    gte_stlvnl(&v);
    VectorNormal(&v, &x);
    gte_ldopv1(&z);
    gte_ldopv2(&x);
    gte_op12();
    gte_stlvnl(&v);
    VectorNormal(&v, &y);
    m->m[0][0] = x.vx;
    m->m[0][1] = x.vy;
    m->m[0][2] = x.vz;
    m->m[1][0] = y.vx;
    m->m[1][1] = y.vy;
    m->m[1][2] = y.vz;
    m->m[2][0] = z.vx;
    m->m[2][1] = z.vy;
    m->m[2][2] = z.vz;
    gte_SetRotMatrix(m);
    gte_ldv0(eye);
    gte_rtv0();
    gte_stlvnl(m->t);
    m->t[0] = -m->t[0];
    m->t[1] = -m->t[1];
    m->t[2] = -m->t[2];}

void battle_look_at2(MATRIX *m, SVECTOR *eye, SVECTOR *at, VECTOR *up)
{
    VECTOR v, x, y, z;

    v.vx = at->vx - eye->vx;
    v.vy = at->vy - eye->vy;
    v.vz = at->vz - eye->vz;
    VectorNormal(&v, &z);
    if (z.vz == up->vz)
        z.vz++;
    gte_ldopv1(&z);
    gte_ldopv2(up);
    gte_op12();
    gte_stlvnl(&v);
    VectorNormal(&v, &x);
    gte_ldopv1(&z);
    gte_ldopv2(&x);
    gte_op12();
    gte_stlvnl(&v);
    VectorNormal(&v, &y);
    m->m[0][0] = x.vx;
    m->m[0][1] = x.vy;
    m->m[0][2] = x.vz;
    m->m[1][0] = y.vx;
    m->m[1][1] = y.vy;
    m->m[1][2] = y.vz;
    m->m[2][0] = z.vx;
    m->m[2][1] = z.vy;
    m->m[2][2] = z.vz;
    gte_SetRotMatrix(m);
    gte_ldv0(eye);
    gte_rtv0();
    gte_stlvnl(m->t);
}

void battle_nothing_8A04(void)
{
}

int battle_abs2(int n)
{
    int r = n;

    if (r < 0)
        r = -r;
    return r;
}

void battle_nothing2_8A24(void)
{
}

void battle_list_clear(void)
{
    D_800F199C = 0;
}

void battle_list_add(int x)
{
    D_800F9780[D_800F199C++] = x;
}

void battle_nothing3_8A70(void)
{
}

void battle_set_vsync(unsigned char n)
{
    D_800F19A4 = n;
}

int battle_end_frame(void)
{
    int count;

    DrawSync(0);
    count = VSync(D_800F19A4);
    D_801517C0 = D_801517C0 == &D_800FAFF4[0] ? &D_800FAFF4[1] : &D_800FAFF4[0];
    D_800F8368 ^= 1;
    return count;
}

void battle_sound_id(int id)
{
    snd_request.id = id;
    snd_request.arg[1] = snd_request.arg[0] = (unsigned short)id;
    snd_submit_request();
}

void battle_unpause(void)
{
    if (D_80062D99)
        battle_sound_id(0x98);
    D_80062D99 = 0;
}

void battle_link_frame(void)
{
    OTHER_FRAME(tail[13]) = LINK(tail[0]);
    OTHER_FRAME(tail[1]) = LINK(tail[2]);
    OTHER_FRAME(tail[3]) = LINK(ot[4095]);
    OTHER_FRAME(ot[0]) = LINK(tail[12]);
    OTHER_FRAME(tail[4]) = LINK(tail[29]);
    OTHER_FRAME(tail[30]) = LINK(tail[31]);
}

#ifdef NON_MATCHING
/* The tile's stores and the D_800F512C base register scheduled differently (2 instructions short). */
int battle_show_frame(void)
{
    int left;
    RECT unused[2]; /* unused, but the game's frame has them */

    D_80062FDC = 0;
    if (D_800F1990 != D_800F8368) {
        D_80062FDC = 1;
        func_800444AC(&D_801517C0->disp);
        PutDrawEnv(&D_801517C0->draw);
        if (!D_801620A0)
            ClearImage(&D_801517C0->draw.clip, D_801517C0->draw.r0, D_801517C0->draw.g0, D_801517C0->draw.b0);
        battle_link_frame();
        func_8004433C(!D_800F8368 ? &D_800FAFF4[1].tail[28] : &D_800FAFF4[0].tail[28]);
        D_800F198C = scene.limits;
        battle_cursor_reset();
        D_800F199C = 0;
    }
    D_800F1994 ^= 1;
    battle_set_prim_buffer();
    func_8004418C(D_800F508C[D_800F1994], 2);
    func_8004418C(D_800F4E8C[D_800F1994], 64);
    left = func_800484A8();
    if (left != -1) {
        battle_update_target_cursor(D_800F508C[D_800F1994]);
        while (IsIdleGPU(1))
            ;
        ContinueDraw(D_800F508C[D_800F1994], left);
    }
    D_800F512C[D_800F1994].len = 3;
    D_800F512C[D_800F1994].code = 0x60;
    (&D_800F512C[D_800F1994])->x0 = 0;
    (&D_800F512C[D_800F1994])->y0 = 0;
    (&D_800F512C[D_800F1994])->w = 320;
    (&D_800F512C[D_800F1994])->h = 74;
    (&D_800F512C[D_800F1994])->r0 = 0;
    (&D_800F512C[D_800F1994])->g0 = 0;
    (&D_800F512C[D_800F1994])->b0 = 0;
    AddPrim(D_800F4E8C[D_800F1994], &D_800F512C[D_800F1994]);
    func_80043814(&D_800F57D8, 0, !D_800F8368 ? 406 : 166, 320, 74);
    D_800F57D8.isbg = 0;
    D_800F57D8.dfe = 1;
    func_80044AC0(&D_800F50AC, &D_800F57D8);
    AddPrim(D_800F4E8C[D_800F1994], &D_800F50AC);
    battle_draw_windows(&D_800F4E8C[D_800F1994][1]);
    left = func_800484A8();
    if (left != -1) {
        while (IsIdleGPU(1))
            ;
        ContinueDraw(D_800F4E8C[D_800F1994], left);
    }
    func_8001CB48();
    if (D_800F1990 != D_800F8368) {
        D_800F1990 = D_800F8368;
        func_8001C980();
        D_80062D98 = D_80062D99;
    }
    if (!D_80062D99)
        battle_menu_frame();
    if ((D_80062D7C & 0x800) && D_80163C7C == 4) {
        D_80062D99 ^= 1;
        battle_sound_id(D_80062D99 ? 0x99 : 0x98);
    }
    if (!D_80062D99)
        battle_atb_frame();
    return ++D_800F1998;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_menu", battle_show_frame);
#endif

void battle_init_screen(int w, int h, int proj, unsigned char r, unsigned char g, unsigned char b)
{
    func_8001CB48();
    func_8001C980();
    InitGeom();
    SetGeomOffset(w / 2, h / 2);
    SetGeomScreen(proj);
    func_80043814(&D_800FAFF4[0].draw, 0, 0, 320, 472);
    D_800FAFF4[0].draw.isbg = 1;
    D_800FAFF4[0].draw.dfe = 1;
    PutDrawEnv(&D_800FAFF4[0].draw);
    VSync(0);
    func_80043814(&D_800FAFF4[0].draw, 0, 0, w, h - 74);
    func_80043814(&D_800FAFF4[1].draw, 0, 240, w, h - 74);
    SetDefDispEnv(&D_800FAFF4[0].disp, 0, 240, w, h);
    SetDefDispEnv(&D_800FAFF4[1].disp, 0, 0, w, h);
    D_800FAFF4[0].draw.clip.y += 8;
    D_800FAFF4[0].draw.clip.h -= 8;
    D_800FAFF4[1].draw.clip.y += 8;
    D_800FAFF4[1].draw.clip.h -= 8;
    D_800FAFF4[0].draw.isbg = D_800FAFF4[1].draw.isbg = 0;
    D_800FAFF4[0].draw.dfe = D_800FAFF4[1].draw.dfe = 0;
    D_800FAFF4[0].draw.dtd = D_800FAFF4[1].draw.dtd = 1;
    D_800FAFF4[1].draw.r0 = D_800FAFF4[0].draw.r0 = r;
    D_800FAFF4[0].draw.g0 = g;
    D_800FAFF4[0].draw.b0 = b;
    D_800FAFF4[1].draw.g0 = g;
    D_800FAFF4[1].draw.b0 = b;
}

void battle_nothing4_93DC(void)
{
}

#ifdef NON_MATCHING
/* Case bodies' code sharing and register use differ. */
void battle_draw_cursor(unsigned int *ot)
{
    int i, x;

    if (D_80162974) {
        setlen(prim_next.tile, 3);
        setcode(prim_next.tile, 0x60);
        func_80046848(prim_next.tile, 1);
        prim_next.tile->x0 = 0;
        prim_next.tile->y0 = 0;
        prim_next.tile->w = 320;
        prim_next.tile->h = 74;
        prim_next.tile->r0 = D_80166F70;
        prim_next.tile->g0 = D_80166F60;
        prim_next.tile->b0 = D_80166F5C;
        AddPrim(&ot[35], prim_next.tile++);
        func_80043814(&D_800F57D8, 0, !D_800F8368 ? 406 : 166, 320, 74);
        D_800F57D8.dfe = 1;
        D_800F57D8.isbg = 0;
        D_800F57D8.tpage = 0x5F;
        func_80044AC0(prim_next.dr_env, &D_800F57D8);
        AddPrim(&ot[35], prim_next.dr_env);
        prim_next.dr_env++;
    }
    switch (D_800F3896) {
    case 1:
        if (D_800F514C[1] != 2)
            return;
        i = D_800F90B4[D_800F38A0][0].col;
        x = D_800F1E54[1].x + i * 44;
        D_800F3898.x = !i ? x - 18 : x - 10;
        D_800F3898.y = D_800F1E54[1].y + D_800F90B4[D_800F38A0][0].row * 12 + 7;
        break;
    case 23:
        if (D_800F514C[24] != 2 || D_801518E0)
            return;
        D_800F3898.x = D_800F1E54[24].x - 18;
        D_800F3898.y = D_800F1E54[24].y + D_800F90B4[D_800F38A1][5].row * 15 + 11;
        break;
    case 2:
    case 3:
        D_800F3898.x = D_800F1E54[D_800F3896].x - 18;
        D_800F3898.y = D_800F1E54[D_800F3896].y + 8;
        break;
    case 5:
        if (D_800F514C[5] != 2)
            return;
        D_800F3898.x = 20;
        D_800F3898.y = D_800F90B4[D_800F38A0][1].row * 16 + 16;
        break;
    case 6:
        if (D_800F514C[6] != 2)
            return;
        D_800F3898.x = D_800F90B4[D_800F38A0][2].col * 78 - 3;
        D_800F3898.y = D_800F90B4[D_800F38A0][2].row * 16 + 16;
        break;
    case 7:
        if (D_800F514C[7] != 2)
            return;
        D_800F3898.x = 30;
        D_800F3898.y = D_800F90B4[D_800F38A0][3].row * 16 + 16;
        break;
    case 4:
        if (D_800F514C[4] != 2)
            return;
        D_800F3898.x = D_800F90B4[D_800F38A0][4].col ? 120 : 0;
        D_800F3898.y = D_800F90B4[D_800F38A0][4].row * 16 + 16;
        break;
    case 20:
        if (D_800F514C[20] != 2)
            return;
        D_800F3898.x = D_800F1E54[20].x - 18;
        D_800F3898.y = D_800F1E54[20].y + D_800F90B4[D_800F38A0][6].row * 12 + 7;
        break;
    case 19:
        if (D_800F514C[19] != 2)
            return;
        D_800F3898.x = D_800F1E54[19].x - 18;
        D_800F3898.y = D_800F1E54[19].y + D_800F90B4[0][31].row * 16 + 8;
        break;
    case 28:
        if (D_800F514C[28] != 2 || D_800F57D4)
            return;
        D_800F3898.y = D_800F1E54[28].y + 31;
        D_800F3898.x = D_800F1E54[28].x + D_800F90B4[0][7].col * 72 + 20;
        break;
    case 9:
        if (D_800F514C[9] != 2)
            return;
        i = battle_slot_title_width();
        D_800F3898.y = D_800F1E54[9].y + 31;
        D_800F3898.x = D_800F1E54[9].x + D_800F90B4[0][8].col * (i + 32) + 10;
        break;
    case 0:
    default:
        return;
    }
    if (field_pad1.held & 0x80)
        return;
    setlen(prim_next.sprt, 4);
    setcode(prim_next.sprt, 0x64);
    func_80046848(prim_next.sprt, 1);
    func_80046870(prim_next.sprt, 1);
    prim_next.sprt->x0 = D_800F3898.x;
    prim_next.sprt->y0 = D_800F3898.y;
    prim_next.sprt->u0 = 0xE0;
    prim_next.sprt->v0 = 8;
    prim_next.sprt->clut = GetClut(0x100, 0x1E1);
    prim_next.sprt->w = 24;
    prim_next.sprt->h = 16;
    AddPrim(&ot[35], prim_next.sprt++);
    func_80043814(&D_800F57D8, 0, !D_800F8368 ? 406 : 166, 320, 74);
    D_800F57D8.dfe = 1;
    D_800F57D8.isbg = 0;
    D_800F57D8.tpage = 0x5F;
    func_80044AC0(prim_next.dr_env, &D_800F57D8);
    AddPrim(&ot[35], prim_next.dr_env);
    prim_next.dr_env++;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_menu", battle_draw_cursor);
#endif

void battle_window_clip(short win)
{
    int cy, y;

    func_80043814(&D_800F57D8, D_800F1E54[win].x, D_800F1E54[win].y + (!D_800F8368 ? 0x196 : 0xA6),
                  D_800F1E54[win].w, D_800F1E54[win].h);
    D_800F57D8.isbg = 0;
    D_800F57D8.dfe = 1;
    D_800F57D8.clip.x = D_800F1E54[win].clip_x + D_800F1E54[win].x;
    cy = D_800F1E54[win].clip_y;
    y = D_800F1E54[win].y;
    D_800F57D8.clip.y = !D_800F8368 ? y + cy + 0x199 : cy + y + 0xA9;
    D_800F57D8.clip.w = D_800F1E54[win].clip_w;
    D_800F57D8.clip.h = D_800F1E54[win].clip_h - 6;
    D_800F57D8.tpage = 0x5F;
    func_80044AC0(prim_next.dr_env, &D_800F57D8);
    AddPrim(prim_ot, prim_next.dr_env);
    prim_next.dr_env++;
}

int battle_window_state(short win)
{
    return D_800F514C[win];
}

void battle_window_open(short x, short y, short win)
{
    D_800F514C[win] = 1;
    if (x != -1 && y != -1) {
        D_800F1E54[win].x = x;
        D_800F1E54[win].y = y;
    }
    D_800F1E54[win].clip_w = 1;
    D_800F1E54[win].clip_h = 1;
    D_800F1E54[win].clip_x = D_800F1E54[win].w / 2;
    D_800F1E54[win].clip_y = D_800F1E54[win].h / 2;
    D_800F2F8C[win]();
}

void battle_window_close(short win)
{
    D_800F514C[win] = 3;
}

void battle_cursor_reset(void)
{
    D_800F311C = 0;
    D_800FAFEC = -0x100;
    D_800FAFF0 = -0x100;
}

void battle_draw_target_hand(unsigned int *ot, short x, short y)
{
    setlen(&D_800F516C[D_800F1994], 4);
    setcode(&D_800F516C[D_800F1994], 0x64);
    setSemiTrans(&D_800F516C[D_800F1994], 1);
    setShadeTex(&D_800F516C[D_800F1994], 1);
    D_800F516C[D_800F1994].x0 = x;
    D_800F516C[D_800F1994].y0 = y;
    if (D_800FAFE4) {
        if (D_800FAFE4 == 2) {
            D_800F516C[D_800F1994].u0 = 0x28;
            D_800F516C[D_800F1994].v0 = 0x10;
            D_800F516C[D_800F1994].clut = GetClut(0x100, 0x1E7);
        } else {
            D_800F516C[D_800F1994].u0 = 0xE0;
            D_800F516C[D_800F1994].v0 = 8;
            D_800F516C[D_800F1994].clut = GetClut(0x100, 0x1E1);
        }
    } else {
        D_800F516C[D_800F1994].u0 = 0xC8;
        D_800F516C[D_800F1994].v0 = 8;
        D_800F516C[D_800F1994].clut = GetClut(0x100, 0x1E1);
    }
    D_800F516C[D_800F1994].w = 0x18;
    D_800F516C[D_800F1994].h = 0x10;
    addPrim(ot, &D_800F516C[D_800F1994]);
    func_80043814(&D_800F551C[D_800F1994], 0, D_800F8368 ? 0 : 0xF0, 0x140, 0xA6);
    D_800F551C[D_800F1994].clip.y += 8;
    D_800F551C[D_800F1994].clip.h -= 8;
    D_800F551C[D_800F1994].isbg = 0;
    D_800F551C[D_800F1994].dfe = 1;
    D_800F551C[D_800F1994].tpage = 0x5F;
    func_80044AC0(&D_800F531C[D_800F1994], &D_800F551C[D_800F1994]);
    addPrim(ot, &D_800F531C[D_800F1994]);
}

#ifdef NON_MATCHING
/* Register allocation and the stack: the game reads x's and (y-16)'s low byte from stack copies (sp+0x18, sp+0x70);
 * the C does it through two unions and a 0x20 pad, which gets the frame size but not the slots nor the same
 * registers. */
void battle_save_cursor_back(unsigned int *ot, short x, short y)
{
    unsigned short tx, ty;
    union {
        short s;
        unsigned char b;
    } ux;
    unsigned char pad[0x20];
    union {
        int i;
        unsigned char b;
    } v;

    ux.s = x;

    if (D_800F8368) {
        if ((unsigned short)(x - 0xE9) < 0x17) {
            setSprt(&D_800F5194[D_800F1994][0]);
            func_80046870(&D_800F5194[D_800F1994][0], 1);
            D_800F5194[D_800F1994][0].u0 = 0;
            D_800F5194[D_800F1994][0].x0 = 0x100 - x;
            D_800F5194[D_800F1994][0].y0 = 0;
            D_800F5194[D_800F1994][0].v0 = y;
            D_800F5194[D_800F1994][0].w = x - 0xE8;
            D_800F5194[D_800F1994][0].h = 0x10;
            addPrim(ot, &D_800F5194[D_800F1994][0]);
            func_80043814(&D_800F551C[D_800F1994], 2, 0x196, 0x18, 0x10);
            D_800F551C[D_800F1994].isbg = 0;
            D_800F551C[D_800F1994].dfe = 1;
            D_800F551C[D_800F1994].tpage = GetTPage(2, 0, 0x100, 0);
            func_80044AC0(&D_800F539C[D_800F1994], &D_800F551C[D_800F1994]);
            addPrim(ot, &D_800F539C[D_800F1994]);
            setSprt(&D_800F5194[D_800F1994][1]);
            func_80046870(&D_800F5194[D_800F1994][1], 1);
            D_800F5194[D_800F1994][1].u0 = ux.b;
            D_800F5194[D_800F1994][1].x0 = 0;
            D_800F5194[D_800F1994][1].y0 = 0;
            D_800F5194[D_800F1994][1].v0 = y;
            D_800F5194[D_800F1994][1].w = 0x100 - x;
            D_800F5194[D_800F1994][1].h = 0x10;
            addPrim(ot, &D_800F5194[D_800F1994][1]);
            setTile(&D_800F525C[D_800F1994][0]);
            setXY0(&D_800F525C[D_800F1994][0], 0, 0);
            setWH(&D_800F525C[D_800F1994][0], 0x18, 0x10);
            setRGB0(&D_800F525C[D_800F1994][0], 0, 0, 0);
            AddPrim(ot, &D_800F525C[D_800F1994][0]);
            func_80043814(&D_800F551C[D_800F1994], 2, 0x196, 0x18, 0x10);
            D_800F551C[D_800F1994].isbg = 0;
            D_800F551C[D_800F1994].dfe = 1;
            D_800F551C[D_800F1994].tpage = GetTPage(2, 0, 0, 0);
            func_80044AC0(&D_800F541C[D_800F1994], &D_800F551C[D_800F1994]);
            addPrim(ot, &D_800F541C[D_800F1994]);
            return;
        }
        ty = !D_800F8368 << 8;
        setSprt(&D_800F5194[D_800F1994][0]);
        func_80046870(&D_800F5194[D_800F1994][0], 1);
        D_800F5194[D_800F1994][0].u0 = ux.b;
        tx = x & 0x100;
        D_800F5194[D_800F1994][0].x0 = 0;
        D_800F5194[D_800F1994][0].y0 = 0;
        D_800F5194[D_800F1994][0].v0 = y + (D_800F8368 ? 0 : -0x10);
        D_800F5194[D_800F1994][0].w = 0x18;
        D_800F5194[D_800F1994][0].h = 0x10;
        addPrim(ot, &D_800F5194[D_800F1994][0]);
        setTile(&D_800F525C[D_800F1994][1]);
        setXY0(&D_800F525C[D_800F1994][1], 0, 0);
        setWH(&D_800F525C[D_800F1994][1], 0x18, 0x10);
        setRGB0(&D_800F525C[D_800F1994][1], 0, 0, 0);
        AddPrim(ot, &D_800F525C[D_800F1994][1]);
        func_80043814(&D_800F551C[D_800F1994], 2, D_800F8368 ? 0x196 : 0xA6, 0x18, 0x10);
        D_800F551C[D_800F1994].isbg = 0;
        D_800F551C[D_800F1994].dfe = 1;
        D_800F551C[D_800F1994].tpage = GetTPage(2, 0, tx, ty);
        func_80044AC0(&D_800F539C[D_800F1994], &D_800F551C[D_800F1994]);
        addPrim(ot, &D_800F539C[D_800F1994]);
        return;
    }
    if ((unsigned short)(x - 0xE9) < 0x17) {
        v.i = y - 0x10;
        setSprt(&D_800F5194[D_800F1994][0]);
        func_80046870(&D_800F5194[D_800F1994][0], 1);
        D_800F5194[D_800F1994][0].u0 = 0;
        D_800F5194[D_800F1994][0].x0 = 0x100 - x;
        D_800F5194[D_800F1994][0].y0 = 0;
        D_800F5194[D_800F1994][0].v0 = v.b;
        D_800F5194[D_800F1994][0].w = x - 0xE8;
        D_800F5194[D_800F1994][0].h = 0x10;
        addPrim(ot, &D_800F5194[D_800F1994][0]);
        func_80043814(&D_800F551C[D_800F1994], 2, 0xA6, 0x18, 0x10);
        D_800F551C[D_800F1994].isbg = 0;
        D_800F551C[D_800F1994].dfe = 1;
        D_800F551C[D_800F1994].tpage = GetTPage(2, 0, 0x100, 0x100);
        func_80044AC0(&D_800F539C[D_800F1994], &D_800F551C[D_800F1994]);
        addPrim(ot, &D_800F539C[D_800F1994]);
        setSprt(&D_800F5194[D_800F1994][1]);
        func_80046870(&D_800F5194[D_800F1994][1], 1);
        D_800F5194[D_800F1994][1].u0 = ux.b;
        D_800F5194[D_800F1994][1].x0 = 0;
        D_800F5194[D_800F1994][1].y0 = 0;
        D_800F5194[D_800F1994][1].v0 = v.b;
        D_800F5194[D_800F1994][1].w = 0x100 - x;
        D_800F5194[D_800F1994][1].h = 0x10;
        addPrim(ot, &D_800F5194[D_800F1994][1]);
        setTile(&D_800F525C[D_800F1994][2]);
        setXY0(&D_800F525C[D_800F1994][2], 0, 0);
        setWH(&D_800F525C[D_800F1994][2], 0x18, 0x10);
        setRGB0(&D_800F525C[D_800F1994][2], 0, 0, 0);
        AddPrim(ot, &D_800F525C[D_800F1994][2]);
        func_80043814(&D_800F551C[D_800F1994], 2, 0xA6, 0x18, 0x10);
        D_800F551C[D_800F1994].isbg = 0;
        D_800F551C[D_800F1994].dfe = 1;
        D_800F551C[D_800F1994].tpage = GetTPage(2, 0, 0, 0x100);
        func_80044AC0(&D_800F541C[D_800F1994], &D_800F551C[D_800F1994]);
        addPrim(ot, &D_800F541C[D_800F1994]);
        return;
    }
    setSprt(&D_800F5194[D_800F1994][0]);
    func_80046870(&D_800F5194[D_800F1994][0], 1);
    D_800F5194[D_800F1994][0].u0 = ux.b;
    D_800F5194[D_800F1994][0].x0 = 0;
    D_800F5194[D_800F1994][0].y0 = 0;
    D_800F5194[D_800F1994][0].v0 = y - 0x10;
    D_800F5194[D_800F1994][0].w = 0x18;
    D_800F5194[D_800F1994][0].h = 0x10;
    addPrim(ot, &D_800F5194[D_800F1994][0]);
    setTile(&D_800F525C[D_800F1994][3]);
    setXY0(&D_800F525C[D_800F1994][3], 0, 0);
    setWH(&D_800F525C[D_800F1994][3], 0x18, 0x10);
    setRGB0(&D_800F525C[D_800F1994][3], 0, 0, 0);
    AddPrim(prim_ot, &D_800F525C[D_800F1994][3]);
    setTile(&D_800F525C[D_800F1994][4]);
    setXY0(&D_800F525C[D_800F1994][4], 0, 0);
    setWH(&D_800F525C[D_800F1994][4], 0x18, 0x10);
    setRGB0(&D_800F525C[D_800F1994][4], 0, 0, 0);
    AddPrim(ot, &D_800F525C[D_800F1994][4]);
    func_80043814(&D_800F551C[D_800F1994], 2, 0xA6, 0x18, 0x10);
    D_800F551C[D_800F1994].isbg = 0;
    D_800F551C[D_800F1994].dfe = 1;
    D_800F551C[D_800F1994].tpage = GetTPage(2, 0, x & 0x100, 0x100);
    func_80044AC0(&D_800F539C[D_800F1994], &D_800F551C[D_800F1994]);
    addPrim(ot, &D_800F539C[D_800F1994]);
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_menu", battle_save_cursor_back);
#endif

void battle_restore_cursor_back(unsigned int *ot, int x, int y)
{
    setSprt(&D_800F5234[D_800F1994]);
    func_80046870(&D_800F5234[D_800F1994], 1);
    D_800F5234[D_800F1994].x0 = 0;
    D_800F5234[D_800F1994].y0 = 0;
    D_800F5234[D_800F1994].u0 = 2;
    D_800F5234[D_800F1994].v0 = D_800F8368 ? 0x96 : 0xA6;
    D_800F5234[D_800F1994].w = 0x18;
    D_800F5234[D_800F1994].h = 0x10;
    addPrim(ot, &D_800F5234[D_800F1994]);
    setTile(&D_800F525C[D_800F1994][5]);
    setXY0(&D_800F525C[D_800F1994][5], 0, 0);
    setWH(&D_800F525C[D_800F1994][5], 0x18, 0x10);
    setRGB0(&D_800F525C[D_800F1994][5], 0, 0, 0);
    AddPrim(ot, &D_800F525C[D_800F1994][5]);
    func_80043814(&D_800F551C[D_800F1994], (short)x, (short)y + (D_800F8368 ? 0 : 0xF0), 0x18, 0x10);
    D_800F551C[D_800F1994].isbg = 0;
    D_800F551C[D_800F1994].dfe = 1;
    D_800F551C[D_800F1994].tpage = GetTPage(2, 0, 0, D_800F8368 ? 0x100 : 0);
    func_80044AC0(&D_800F549C[D_800F1994], &D_800F551C[D_800F1994]);
    addPrim(ot, &D_800F549C[D_800F1994]);
}

void battle_draw_target_cursor(unsigned int *ot, short i)
{
    unsigned char pad[8], unused[8] = {0};
    int x, y;

    if (!D_801518E4[i].home_facing) {
        x = (unsigned short)D_801516FC[i].x0 - 0x18;
        D_800FAFE4 = 1;
    } else {
        x = (unsigned short)D_801516FC[i].x0;
        D_800FAFE4 = 0;
    }
    x &= ~1;
    y = (unsigned short)D_801516FC[i].y0;
    y &= ~1;
    if (D_800FAFDC || D_800F310E) {
        x = 0x20;
        y = 0x86;
        if (D_800F1998 & 8)
            D_800FAFE4 = 2;
        else
            D_800FAFE4 = 1;
    }
    if (!D_800F311C) {
        if ((unsigned short)x < 0x128 && y >= 0x10 && y < 0xA6)
            battle_draw_target_hand(ot, x, y);
        if ((unsigned short)x < 0x128 && y >= 0x10 && y < 0xA6)
            battle_save_cursor_back(ot, x, y);
        D_800FAFEC = (short)x;
        D_800FAFF0 = (short)y;
        D_800F311C = 1;
        return;
    }
    if ((unsigned short)x < 0x128 && y >= 0x10 && y < 0xA6)
        battle_draw_target_hand(ot, x, y);
    if ((unsigned short)x < 0x128 && y >= 0x10 && y < 0xA6)
        battle_save_cursor_back(ot, x, y);
    if (D_800FAFEC >= 0 && D_800FAFEC < 0x128 && D_800FAFF0 >= 0x10 && D_800FAFF0 < 0xA6)
        battle_restore_cursor_back(ot, D_800FAFEC, D_800FAFF0);
    D_800FAFEC = (short)x;
    D_800FAFF0 = (short)y;
}

void battle_draw_target_cursor2(unsigned int *ot, short i)
{
    battle_draw_target_cursor(ot, i);
}

void battle_update_target_cursor(unsigned int *ot)
{
    if (!D_800F3896) {
        battle_draw_target_cursor2(ot, D_800F38A9);
        return;
    }
    if (D_800F3120 && D_800FAFEC >= 0 && D_800FAFEC < 0x128 && D_800FAFF0 >= 0x10 && D_800FAFF0 < 0xA6)
        battle_restore_cursor_back(ot, D_800FAFEC, D_800FAFF0);
}

void battle_set_prim_buffer(void)
{
    func_800269C0(D_80077F64);
}

void sub_800DBF7C(void)
{
    D_800F3122 = 0;
}

void battle_number_text(int n)
{
    unsigned char len, lead;
    int i, d;

    len = 0;
    lead = 1;
    for (i = 0; i < 5; i++) {
        d = n / D_800F3124[i];
        if (!d) {
            if (!lead)
                D_800F55D8[len++] = 0x10;
        } else {
            lead = 0;
            D_800F55D8[len++] = d + 0x10;
        }
        n %= D_800F3124[i];
    }
    D_800F55D8[len++] = 0x10;
    for (i = 0; i < 5; i++)
        D_800F55D8[len++] = D_800492FC[i];
}

#ifdef NON_MATCHING
/* The colour (7) must live in s1 then s6 (the game copies it); ours keeps it in one register, so the registers and
 * the first loop's hoisted constants differ; structure, prims and stores match. */
void battle_draw_window_text(unsigned int *ot, short win, unsigned char kind, unsigned short id, int x5)
{
    unsigned char unused[0x100];
    unsigned char *text, *start;
    int x, y;
    short color;
    short n, *script;
    short w, i;
    unsigned char c, fw, gap, col, row, f8;
    unsigned short clut;
    int u, v;

    f8 = 0;
    x = D_800F1E54[win].x;
    y = D_800F1E54[win].y;
    color = 7;
    switch (win) {
    case 0x16:
        x = D_800F1E54[25].x;
        y = D_800F1E54[25].y;
        win = 0x19;
        switch (kind) {
        case 0:
        case 2:
            text = kind_text(0, id, 8);
            break;
        case 3:
            text = kind_text(6, id, 8);
            break;
        case 4:
            text = kind_text(4, id, 8);
            break;
        case 0x14:
            text = kind_text(3, id, 8);
            break;
        case 0xD:
            text = kind_text(2, id, 8);
            break;
        case 0x20:
            text = kind_text(9, id, 8);
            break;
        case 7:
            battle_number_text(id);
            text = D_800F55D8;
            break;
        case 8:
            text = kind_text(4, id, 8);
            break;
        default:
            text = kind_text(0, 0, 8);
            break;
        }
        break;
    case 0x17:
    case 0x19:
        text = D_800F55D4;
        break;
    }
    start = text;
    w = 0;
    for (i = 0; i < 0x100; i++, text++) {
        c = *text;
        if (c == 0xFF)
            break;
        if (c == 0xFA) {
            text++;
            fw = font_widths[*text + 0xE7];
        } else if (c == 0xFB) {
            text++;
            fw = font_widths[*text + 0x1B9];
        } else if (c == 0xFC) {
            text++;
            fw = font_widths[*text + 0x2A0];
        } else if (c == 0xF8) {
            f8 = 1;
            text++;
            continue;
        } else {
            fw = font_widths[c];
        }
        w = w + (fw >> 5) + (fw & 0x1F);
    }
    text = start;
    w = D_800F1E54[win].w / 2 - w / 2;
    for (i = 0; i < 0x100; i++) {
        c = *text;
        if (c == 0xFF)
            break;
        switch (c) {
        case 0xFA:
            text++;
            col = *text % 21;
            row = *text / 21;
            u = col * 12;
            v = row * 12 + 0x84;
            clut = GetClut(0x100, color + 0x1F0);
            fw = font_widths[*text + 0xE7];
            break;
        case 0xFB:
            text++;
            col = *text % 21;
            row = *text / 21;
            u = col * 12;
            v = row * 12;
            clut = GetClut(0x110, color + 0x1F0);
            fw = font_widths[*text + 0x1B9];
            break;
        case 0xFC:
            text++;
            col = *text % 21;
            row = *text / 21;
            u = col * 12;
            v = row * 12 + 0x84;
            clut = GetClut(0x110, color + 0x1F0);
            fw = font_widths[*text + 0x2A0];
            break;
        case 0xF8:
            text += 2;
            continue;
        default:
            col = *text % 21;
            row = *text / 21;
            u = col * 12;
            v = row * 12;
            clut = GetClut(0x100, color + 0x1F0);
            fw = font_widths[*text];
            break;
        }
        w += fw >> 5;
        gap = fw & 0x1F;
        text++;
        SetSprt(PRIM(SPRT));
        func_80046870(PRIM(SPRT), 1);
        PRIM(SPRT)->x0 = w + x;
        PRIM(SPRT)->u0 = u;
        PRIM(SPRT)->y0 = 6 + y;
        PRIM(SPRT)->v0 = v;
        PRIM(SPRT)->w = 0xC;
        PRIM(SPRT)->h = 0xC;
        PRIM(SPRT)->clut = clut;
        AddPrim(ot, NEXT(SPRT));
        w += gap;
    }
    setRECT(&D_800FA674[2], 0, 0, 0x100, 0x100);
    func_80044A68(PRIM(DR_MODE), 0, 1, 0x3E, &D_800FA674[2]);
    AddPrim(ot, NEXT(DR_MODE));
    script = D_800F1E54[win].script;
    D_80167A80.h = (unsigned short *)script + 1;
    n = *script;
    for (i = 0; i < n; i++) {
        switch (*D_80167A80.b++) {
        case 0:
            SetSprt8(PRIM(SPRT_8));
            func_80046870(PRIM(SPRT_8), 1);
            PRIM(SPRT_8)->clut = GetClut(0x100, *D_80167A80.b++ + 0x1E0);
            PRIM(SPRT_8)->u0 = *D_80167A80.b++;
            PRIM(SPRT_8)->v0 = *D_80167A80.b++;
            PRIM(SPRT_8)->x0 = *D_80167A80.h++ + x;
            PRIM(SPRT_8)->y0 = *D_80167A80.h++ + y;
            AddPrim(ot, NEXT(SPRT_8));
            break;
        case 1:
            SetSprt16(PRIM(SPRT_8));
            func_80046870(PRIM(SPRT_8), 1);
            PRIM(SPRT_8)->clut = GetClut(0x100, *D_80167A80.b++ + 0x1E0);
            PRIM(SPRT_8)->u0 = *D_80167A80.b++;
            PRIM(SPRT_8)->v0 = *D_80167A80.b++;
            PRIM(SPRT_8)->x0 = *D_80167A80.h++ + x;
            PRIM(SPRT_8)->y0 = *D_80167A80.h++ + y;
            AddPrim(ot, NEXT(SPRT_8));
            break;
        case 2:
            SetSprt(PRIM(SPRT));
            func_80046870(PRIM(SPRT), 1);
            PRIM(SPRT)->clut = GetClut(0x100, *D_80167A80.b++ + 0x1E0);
            PRIM(SPRT)->u0 = *D_80167A80.b++;
            PRIM(SPRT)->v0 = *D_80167A80.b++;
            PRIM(SPRT)->x0 = *D_80167A80.h++ + x;
            PRIM(SPRT)->y0 = *D_80167A80.h++ + y;
            PRIM(SPRT)->w = *D_80167A80.h++;
            PRIM(SPRT)->h = *D_80167A80.h++;
            AddPrim(ot, NEXT(SPRT));
            break;
        }
        setRECT(&D_800FA674[1], 0, 0, 0x100, 0x100);
        func_80044A68(PRIM(DR_MODE), 0, 1, 0x3F, &D_800FA674[1]);
        AddPrim(ot, NEXT(DR_MODE));
    }
    {
        short fw5 = D_800F1E54[win].w - 5, fh6 = D_800F1E54[win].h - 6;

        /* a 0xF8 in the text darkens the window */
        if (f8) {
            SetTile(PRIM(TILE));
            func_80046848(PRIM(TILE), 1);
            PRIM(TILE)->x0 = x + 3;
            PRIM(TILE)->y0 = y + 3;
            PRIM(TILE)->w = D_800F1E54[win].w - 6;
            PRIM(TILE)->h = D_800F1E54[win].h - 6;
            PRIM(TILE)->r0 = 0x70;
            PRIM(TILE)->g0 = 0;
            PRIM(TILE)->b0 = 0;
            AddPrim(ot, NEXT(TILE));
            setRECT(&D_800FA674[1], 0, 0, 0x100, 0x100);
            func_80044A68(PRIM(DR_MODE), 0, 1, 0x3F, &D_800FA674[1]);
            AddPrim(ot, NEXT(DR_MODE));
        }
        setRECT(&D_800FA674[1], 0, 0, 0x100, 0x100);
        func_80044A68(PRIM(DR_MODE), 0, 1, 0x3F, &D_800FA674[1]);
        AddPrim(ot, NEXT(DR_MODE));
        SetPolyG4(PRIM(POLY_G4));
        func_80046848(PRIM(POLY_G4), 1);
        PRIM(POLY_G4)->x0 = x + 3;
        PRIM(POLY_G4)->y0 = y + 3;
        PRIM(POLY_G4)->x1 = fw5 + x + 3;
        PRIM(POLY_G4)->y1 = y + 3;
        PRIM(POLY_G4)->x2 = x + 3;
        PRIM(POLY_G4)->y2 = fh6 + y + 3;
        PRIM(POLY_G4)->x3 = fw5 + x + 3;
        PRIM(POLY_G4)->y3 = fh6 + y + 3;
        PRIM(POLY_G4)->r0 = D_80049208[0];
        PRIM(POLY_G4)->g0 = D_80049208[1];
        PRIM(POLY_G4)->b0 = D_80049208[2];
        PRIM(POLY_G4)->r1 = D_80049208[3];
        PRIM(POLY_G4)->g1 = D_80049208[4];
        PRIM(POLY_G4)->b1 = D_80049208[5];
        PRIM(POLY_G4)->r2 = D_80049208[6];
        PRIM(POLY_G4)->g2 = D_80049208[7];
        PRIM(POLY_G4)->b2 = D_80049208[8];
        PRIM(POLY_G4)->r3 = D_80049208[9];
        PRIM(POLY_G4)->g3 = D_80049208[10];
        PRIM(POLY_G4)->b3 = D_80049208[11];
        AddPrim(ot, NEXT(POLY_G4));
        setRECT(&D_800FA674[0], 0x60, 0xE0, 0x20, 0x20);
        func_80044A68(PRIM(DR_MODE), 0, 1, 0x1F, &D_800FA674[0]);
        AddPrim(ot, NEXT(DR_MODE));
    }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_menu", battle_draw_window_text);
#endif

void battle_on_limit_ready(void)
{
}

void battle_show_name_window(short a, short b)
{
    D_800F3138 = 1;
    D_800F313C = a;
    D_800F3140 = b;
}

void battle_show_message(short a)
{
    if (a == -1) {
        D_800F1E4F = 0;
        return;
    }
    D_800F1E4F = 1;
    D_800F1E50 = a;
}

#ifdef NON_MATCHING
/* Our GCC cross-jumps the kind_text calls of the cases into one; the game keeps each call and shares only the store
 * to D_800F55D4. Tried a goto-shaped switch, an unprototyped kind_text, 2.6.3: no change. */
void battle_draw_help(unsigned int *ot)
{
    unsigned char unused[0x108];
    int i;
    MenuCursor *menu;
    unsigned char id;
    unsigned char *text;

    if (D_8009D302 & 0x40) {
        for (i = 4; i < 0xC; i++) {
            if (scene.active2 >> i & 1)
                battle_draw_enemy_marker(i);
        }
    }
    if (D_800F1E4F) {
        D_800F55D4 = kind_text(8, D_800F1E50, 8);
        battle_draw_window_text(ot, 0x19, 0, 0, 0);
    } else if (D_800F3138) {
        battle_draw_window_text(ot, 0x16, D_800F313C, D_800F3140, 0);
        D_800F3138 = 0;
    }
    if (!(config & 0x4000))
        return;
    D_800F55D4 = D_800F3144;
    switch (D_800F3896) {
    case 0:
        if (D_800F310E || D_800FAFDC)
            goto draw;
        if (D_800F38A6 & 4) {
            if (D_800F38A9 >= 3)
                text = kind_text(8, 6, 8);
            else
                text = kind_text(8, 5, 8);
        } else if (D_800F38A9 >= 3) {
            text = kind_text(7, D_800F38A9 - 4, 8);
        } else {
            text = D_8009C738[character_record[D_8009CBDC[D_800F38A9]]].name;
        }
        break;
    case 1:
        if (D_800F514C[1] != 2)
            goto draw;
        menu = D_800F90B4[D_800F38A0];
        text = kind_text(5, members[D_800F38A0].commands[menu[0].col * 4 + menu[0].row].id, 0);
        break;
    case 2:
        if (D_800F514C[2] != 2)
            goto draw;
        text = kind_text(5, 0x12, 0);
        break;
    case 3:
        if (D_800F514C[3] != 2)
            goto draw;
        text = kind_text(5, 0x13, 0);
        break;
    case 5:
        if (D_800F514C[5] != 2)
            goto draw;
        if (battle_items[D_800F90B4[D_800F38A0][1].row + D_800F90B4[D_800F38A0][1].top].id == 0xFFFF)
            goto draw;
        text = kind_text(4, battle_items[D_800F90B4[D_800F38A0][1].row + D_800F90B4[D_800F38A0][1].top].id, 0);
        break;
    case 6:
        if (D_800F514C[6] != 2)
            goto draw;
        menu = D_800F90B4[D_800F38A0];
        id = members[D_800F38A0].spells[menu[2].top * 3 + (menu[2].row * 3 + menu[2].col)].id;
        if (id == 0xFF)
            goto draw;
        text = kind_text(0, id, 0);
        break;
    case 7:
        if (D_800F514C[7] != 2)
            goto draw;
        menu = D_800F90B4[D_800F38A0];
        id = members[D_800F38A0].spells[56 + menu[3].col + menu[3].row + menu[3].top].id;
        if (id == 0xFF)
            goto draw;
        text = kind_text(1, id, 0);
        break;
    case 4:
        if (D_800F514C[4] != 2)
            goto draw;
        menu = D_800F90B4[D_800F38A0];
        id = members[D_800F38A0].spells[72 + menu[4].top * 2 + (menu[4].row * 2 + menu[4].col)].id;
        if (id == 0xFF)
            goto draw;
        text = kind_text(2, id, 0);
        break;
    case 0x18:
        if (D_800F514C[0x18] != 2)
            goto draw;
        text = kind_text(3, members[D_800F38A1].limits[D_800F90B4[D_800F38A1][5].row], 0);
        break;
    case 0x14:
        if (D_800F514C[0x14] != 2)
            goto draw;
        menu = D_800F90B4[D_800F38A0];
        text = kind_text(5, members[D_800F38A0].commands[menu[0].col * 4 + menu[0].row].id, 0);
        break;
    default:
        goto draw;
    }
    D_800F55D4 = text;
draw:
    battle_draw_window_text(ot, 0x17, 0, 0, 0);
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_menu", battle_draw_help);
#endif

void battle_draw_window_contents(unsigned int *ot, short win)
{
    int color, layout;

    func_80026A00(ot);
    switch (win) {
    case 0:
        battle_draw_party_window();
        break;
    case 1:
        VIEW_ARGS(battle_draw_command_menu, void (*)(void *))(((unsigned char (*)[0x240])D_800F90B4)[D_800F38A0]);
        break;
    case 5:
        battle_draw_item_list();
        break;
    case 6:
        battle_draw_magic_list();
        break;
    case 4:
        battle_draw_eskill_list();
        break;
    case 7:
        battle_draw_summon_list();
        break;
    case 2:
        layout = scene.setup.layout;
        color = 7;
        if (layout < 9)
            color = layout < 3 ? 7 : 0;
        func_80026F44(8, 7, kind_text(5, 0x12, 8), color);
        break;
    case 3:
        func_80026F44(9, 7, kind_text(5, 0x13, 8), 7);
        break;
    case 0x18:
        battle_draw_limit_list();
        break;
    case 0x14:
        battle_draw_gil_window();
        break;
    case 0x15:
        battle_draw_restore_window();
        break;
    case 0x13:
        battle_draw_list9();
        break;
    case 0x1A:
        battle_limit_slots();
        break;
    case 0x1B:
        battle_draw_slot_reels();
        break;
    case 0x1C:
        battle_cait_slots();
        break;
    case 9:
        battle_draw_slot_titles();
        break;
    }
}

void battle_window_clip_ot(unsigned int *ot, short win)
{
    int cy, y;

    func_80043814(&D_800F57D8, D_800F1E54[win].x, D_800F1E54[win].y + (!D_800F8368 ? 0x196 : 0xA6),
                  D_800F1E54[win].w, D_800F1E54[win].h);
    D_800F57D8.isbg = 0;
    D_800F57D8.dfe = 1;
    D_800F57D8.clip.x = D_800F1E54[win].clip_x + D_800F1E54[win].x;
    cy = D_800F1E54[win].clip_y;
    y = D_800F1E54[win].y;
    D_800F57D8.clip.y = !D_800F8368 ? y + cy + 0x196 : cy + y + 0xA6;
    D_800F57D8.clip.w = D_800F1E54[win].clip_w;
    /* while windows 4-7 open, window 0 shows only its first row */
    if (win || (field_pad1.held & 0x80))
        D_800F57D8.clip.h = D_800F1E54[win].clip_h;
    else if (D_800F514C[5] == 2 || D_800F514C[6] == 2 || D_800F514C[7] == 2 || D_800F514C[4] == 2)
        D_800F57D8.clip.h = 10;
    else
        D_800F57D8.clip.h = D_800F1E54[win].clip_h;
    D_800F57D8.tpage = 0x5F;
    func_80044AC0(prim_next.dr_env, &D_800F57D8);
    AddPrim(ot, prim_next.dr_env);
    prim_next.dr_env++;
}

void battle_draw_window_boxes(unsigned int *ot, short win)
{
    RECT r, tw;
    short i;
    short x, y, w, h;

    func_80026A00(ot);
    setRECT(&tw, 0, 0, 0xFF, 0xFF);
    func_80026A34(0, 1, GetTPage(0, 1, 0x3C0, 0x100), &tw);
    for (i = 0; i < D_800F1E54[win].nbox; i++) {
        x = D_800F1E54[win].box[i].x0;
        y = D_800F1E54[win].box[i].y0;
        w = D_800F1E54[win].box[i].x1 - x;
        h = D_800F1E54[win].box[i].y1 - y;
        func_8001DE0C(&r, x, y, w, h);
        func_8001E040(&r);
    }
}

void battle_draw_window(unsigned int *ot, short win)
{
    battle_window_clip_ot(ot + D_800F5628 * 5, win);
    battle_draw_window_boxes(ot + (D_800F5628 * 5 + 2), win);
    battle_draw_window_contents(ot + (D_800F5628 * 5 + 4), win);
    D_800F5628++;
}

void battle_draw_pause(unsigned int *ot)
{
    RECT r;
    int w, half;

    func_80026A00(ot);
    func_80043814(&D_800F57D8, 0, !D_800F8368 ? 0x196 : 0xA6, 0x140, 0x4A);
    D_800F57D8.isbg = 0;
    D_800F57D8.dfe = 1;
    func_80044AC0(prim_next.dr_env, &D_800F57D8);
    AddPrim(ot, prim_next.dr_env);
    prim_next.dr_env++;
    w = func_80026B70(D_800F3148);
    half = w / 2;
    func_80026F44(0xA2 - half, 0x59, D_800F3148, D_800F1998 & 0x20 ? 7 : 0);
    func_8001DE0C(&r, 0x9C - half, 0x53, w + 10, 0x18);
    func_8001E040(&r);
    func_80043814(&D_800F57D8, 0, D_800F8368 ? 0 : 0xF0, 0x140, 0xA6);
    D_800F57D8.isbg = 0;
    D_800F57D8.dfe = 1;
    func_80044AC0(prim_next.dr_env, &D_800F57D8);
    AddPrim(ot, prim_next.dr_env);
    prim_next.dr_env++;
}

void battle_draw_windows(unsigned int *ot)
{
    short i;

    if (D_80062D99)
        battle_draw_pause(ot);
    if (D_800F514C[1] && D_8009CBDC[D_800F38A0] == 0xFF) {
        for (i = 1; i < 0x20; i++) {
            if (D_800F514C[i])
                battle_window_close(i);
        }
    }
    D_800F5628 = 0;
    for (i = 0; i < 0x20; i++) {
        /* while windows show, holding square leaves only window 0 */
        if (i && (!D_800F514C[i] || (field_pad1.held & 0x80)))
            continue;
        if (D_800F514C[i])
            battle_draw_window(ot, i);
    }
    battle_draw_cursor(ot);
}

int battle_issue_command(void)
{
    int actor;

    actor = D_800F38A0;
    VIEW(battle_sound_30_now, void (*)(int))(1);
    D_800F99E4 = 1;
    D_800F3896 = -1;
    if (D_800F514C[0x13] == 2) {
        actor = D_80158CFC + 4;
        battle_window_close(0x13);
    }
    if (D_800F514C[6] == 2)
        battle_window_close(6);
    if (D_800F514C[5] == 2)
        battle_window_close(5);
    if (D_800F514C[7] == 2)
        battle_window_close(7);
    if (D_800F514C[4] == 2) {
        battle_window_close(4);
        if (D_800F514C[4] == 2)
            battle_window_close(4);
    }
    if (D_800F514C[1] == 2)
        battle_window_close(1);
    if (D_800F514C[0x14] == 2)
        battle_window_close(0x14);
    switch (D_800F38A6) {
    case 0:
    case 1:
    case 2:
        VIEW(battle_request_turn, void (*)(int, int, int, unsigned short))(actor, D_800F389C, D_800F389E, 1 << D_800F38A7);
        break;
    case 4:
        VIEW(battle_request_turn, void (*)(int, int, int, unsigned short))(actor, D_800F389C, D_800F389E, D_801516F8);
        break;
    case 5:
        switch (scene.setup.layout) {
        case 3:
        case 5:
        case 6:
        case 7:
                VIEW(battle_request_turn, void (*)(int, int, int, unsigned short))(actor, D_800F389C, D_800F389E, scene.sides[D_80151698] & (D_801516F8 & 0xF));
            break;
        default:
                VIEW(battle_request_turn, void (*)(int, int, int, unsigned short))(actor, D_800F389C, D_800F389E, D_801516F8 & 0xF);
            break;
        }
        break;
    case 6:
        if (scene.setup.layout == 4)
            VIEW(battle_request_turn, void (*)(int, int, int, unsigned short))(actor, D_800F389C, D_800F389E, D_801516F8 & (scene.sides[D_80151698] & 0xFFF0));
        else
            VIEW(battle_request_turn, void (*)(int, int, int, unsigned short))(actor, D_800F389C, D_800F389E, D_801516F8 & 0xFFF0);
        break;
    }
    FALL_OFF;
}

void battle_issue_two_commands(void)
{
    unsigned char kind, target, row, new_kind, new_target, new_row;
    unsigned short targets, attack, x_FAFD4, new_targets, new_attack, new_x_FAFD4;

    new_kind = D_800F5630;
    new_attack = D_800F314E;
    new_x_FAFD4 = D_800F562C;
    new_targets = D_800F5634;
    new_target = D_800F5638;
    new_row = D_800F563C;
    attack = D_800F389E;
    x_FAFD4 = D_800FAFD4;
    kind = D_800F38A6;
    targets = D_801516F8;
    target = D_800F38A7;
    row = D_80151698;
    D_800F38A6 = new_kind;
    D_801516F8 = new_targets;
    D_800F38A7 = new_target;
    D_800F389E = new_attack;
    D_800FAFD4 = new_x_FAFD4;
    D_80151698 = new_row;
    battle_issue_command();
    D_800F38A6 = kind;
    D_801516F8 = targets;
    D_800F38A7 = target;
    D_800F389E = attack;
    D_800FAFD4 = x_FAFD4;
    D_80151698 = row;
    battle_issue_command();
}

#ifdef NON_MATCHING
/* The QI constant 1 is loaded into v1 one insn later than the game's (scheduling); store order, types, struct vs
 * scalars tried. */
void battle_menu_reset(void)
{
    MenuCursor *c = &D_800F90B4[0][31];

    c->pad4 = 1;
    c->rows = 3;
    D_800F38A4 = 0;
    c->col = 0;
    c->row = 0;
    c->pad0 = 0;
    c->top = 0;
    c->cols = 1;
    c->total = 3;
    c->wrap_x = 0;
    c->wrap_y = 1;
    c->padE = 0;
    c->scroll_step = 0;
    c->scrolling = 0;
    D_800F389D = 0;
    D_800F38A5 = 1;
    D_800F977C = 0;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_menu", battle_menu_reset);
#endif

void battle_manipulate_select(void)
{
    BattleMenuEntry *list;
    int i;

    if (!D_800F977C) {
        VIEW(battle_sound_30_now, void (*)(int))(2);
        D_800F977C = 1;
    }
    list = D_80166F78[D_80158CFC];
    if (D_800F3896 != 0x13 || D_800F99E4)
        return;
    func_800264A8(&D_800F90B4[0][31]);
    if (!(D_80062D7E & 0x20))
        return;
    D_800F99E4 = 1;
    i = D_800F90B4[0][31].row + D_800F90B4[0][31].top;
    if (!(list[i].flags & 2)) {
        VIEW(battle_sound_30_now, void (*)(int))(1);
        D_800F389C = 0x20;
        D_800F389E = list[i].id;
        D_801516F8 = scene.active2;
        if (!list[i].x1) {
            D_800F3894 = 0x13;
            D_800F3896 = 0;
            D_800F38A2 = list[i].x2;
            battle_target_start();
        }
    } else
        VIEW(battle_sound_30_now, void (*)(int))(3);
}

void battle_manipulate_spare(void)
{
}

void battle_window_open_none(void)
{
}

void battle_window_spare_none(void)
{
}

void battle_window_frame_none(void)
{
}

void battle_restore_window_open(void)
{
}

void battle_restore_window_frame(void)
{
}

void battle_restore_window_spare(void)
{
}

void battle_party_window_open(void)
{
}

void battle_menu_update(void)
{
    short i, changed;
    int m;
    unsigned char *cursor;
    unsigned short *help;

    if (scene.limits != D_800F3150) {
        changed = scene.limits ^ D_800F3150;
        changed &= scene.limits;
        if (changed)
            VIEW(battle_sound_30_now, void (*)(int))(2);
        for (i = 0; i < 3; i++)
            if ((changed >> i) & 1)
                VIEW_ARGS(battle_on_limit_ready, void (*)(int))(D_8009CBDC[i]);
    }
    D_800F3150 = scene.limits;
    if (D_80062D7E & 2) {
        cursor = &D_8009D302;
        *cursor ^= 0x40;
    }
    if (D_80062D7E & 0x100) {
        help = &config;
        *help ^= 0x4000;
    }
    battle_gauges_update();
    if (D_800F514C[0x1C])
        return;
    m = VIEW(battle_menu_list_first, int (*)(void))();
    if ((m & 0xFF) != 0xFF && !D_800F514C[1] && !D_800F514C[0x13]) {
        if ((m & 0xFF) >= 4) {
            D_80158CFC = m - 4;
            D_800F3896 = 0x13;
            VIEW(battle_window_open, void (*)(short, int, int))(-1, -1, 0x13);
        } else {
            D_800F38A0 = m;
            D_800F3896 = 1;
            VIEW(battle_window_open, void (*)(short, int, int))(-1, -1, 1);
        }
    }
    if (D_800F514C[1] && ((m & 0xFF) == 0xFF || (m & 0xFF) != D_800F38A0)) {
        for (i = 1; i < 32; i++)
            if (D_800F514C[i]) {
                battle_window_close(i);
                if ((unsigned short)(i - 0x1A) < 2)
                    VIEW(battle_sound_2b, void (*)(int))(0x1E3);
            }
        D_800F3896 = -1;
    }
    if (D_800F514C[0x13] && ((m & 0xFF) == 0xFF || (m & 0xFF) != D_80158CFC + 4)) {
        for (i = 1; i < 32; i++)
            if (D_800F514C[i])
                battle_window_close(i);
        D_800F3896 = -1;
    }
}

void battle_party_window_spare(void)
{
}

void battle_coin_open(void)
{
    D_80151840 = save_gil;
    if (save_gil > 600000)
        D_80151840 = 600000;
}

void battle_coin_select(void)
{
    unsigned short pad;

    if (D_800F3896 != 0x14 || D_800F99E4)
        return;
    pad = D_80062D7E;
    if (pad & 0x20) {
        D_800F3896 = 0;
        D_800F99E4 = 1;
        D_800F3894 = 0x14;
        D_800F38A2 = 0x17;
        D_800F389E = D_80151840 / 10;
        battle_target_start();
    } else if (pad & 0x40) {
        D_800F99E4 = 1;
        D_800F3896 = 1;
        battle_window_close(0x14);
        VIEW(battle_sound_30_now, void (*)(int))(4);
    } else {
        if (pad & 0x2000)
            D_80151840 += 1000;
        else if (pad & 0x8000)
            D_80151840 -= 1000;
        else if (pad & 0x1000)
            D_80151840 += 10000;
        else if (pad & 0x4000)
            D_80151840 -= 10000;
        if ((int)D_80151840 < 0)
            D_80151840 = 0;
        if (D_80151840 > 600000)
            D_80151840 = 600000;
        if (D_80151840 > save_gil)
            D_80151840 = save_gil;
    }
}

void battle_coin_spare(void)
{
}

void battle_command_menu_open(void)
{
    MenuCursor *c;
    int i;
    short rows;

    D_800F977C = 0;
    battle_check_commands(D_800F38A0, 0);
    i = D_800F38A0;
    rows = members[i].command_rows;
    D_800F1E54[1].w = D_800F3163[rows];
    D_800F1E54[1].box[0].x1 = D_800F3163[rows];
    c = &D_800F90B4[i][0];
    if (!D_800F57CC) {
        c->col = 0;
        c->row = 0;
        c->pad0 = 0;
        c->top = 0;
    }
    c->rows = 4;
    c->total = 4;
    c->cols = rows;
    c->pad4 = rows;
    c->wrap_x = 0;
    c->wrap_y = 1;
    c->padE = 0;
    c->scroll_step = 0;
    c->scrolling = 0;
}

void battle_command_menu(void)
{
    MenuCursor *c;
    MemberCommand *cmds;
    short col, row, dcol, drow;
    int i;

    battle_check_commands(D_800F38A0, 0);
    if (!D_800F977C) {
        VIEW(battle_sound_30_now, void (*)(int))(2);
        D_800F977C = 1;
    }
    c = &D_800F90B4[D_800F38A0][0];
    cmds = members[D_800F38A0].commands;
    if (D_800F3896 != 1 || D_800F99E4)
        return;
    col = c->col;
    row = c->row;
    func_800264A8(c);
    dcol = c->col - col;
    drow = c->row - row;
    for (i = 0; i < 20; i++) {
        if (cmds[c->col * 4 + c->row].id != 0xFF)
            break;
        c->row += drow;
        c->col += dcol;
        c->row &= 3;
        c->col %= members[D_800F38A0].command_rows;
    }
    if (c->col == col && (D_80062D7E & 0x8000)) {
        VIEW(battle_sound_30_now, void (*)(int))(1);
        D_800F389C = 0x12;
        D_800F3896 = 2;
        VIEW(battle_window_open, void (*)(short, int, int))(D_800F1E54[1].x - 0x30, c->row * 12 | 3, 2);
        D_800F99E4 = 1;
    } else if (c->col == col && (D_80062D7E & 0x2000)) {
        VIEW(battle_sound_30_now, void (*)(int))(1);
        D_800F389C = 0x13;
        D_800F3896 = 3;
        VIEW(battle_window_open, void (*)(short, int, int))(D_800F1E54[1].x + D_800F1E54[1].w - 8, c->row * 12 | 3, 3);
        D_800F99E4 = 1;
    } else if (D_80062D7E & 0x20) {
        D_800F38A5 = 1;
        D_800F99E4 = 1;
        if (!(cmds[c->col * 4 + c->row].pad3 & 2)) {
            VIEW(battle_sound_30_now, void (*)(int))(1);
            D_800F389D = cmds[c->col * 4 + c->row].cursor;
            D_800F389C = cmds[c->col * 4 + c->row].id;
            D_801516F8 = scene.active2;
            D_800F38A4 = 0;
            switch (D_800F389D) {
            case 0:
                D_800F38A5 = 1;
                D_800F3894 = 1;
                D_800F3896 = 0;
                D_800F38A2 = cmds[c->col * 4 + c->row].targets;
                battle_target_start();
                break;
            case 7:
                D_800F38A5 = 0;
                D_800F3894 = 1;
                D_800F3896 = 0;
                D_800F38A2 = cmds[c->col * 4 + c->row].targets;
                battle_target_start();
                break;
            case 8:
                D_800F38A4 = 1;
            case 1:
                D_800F3896 = 6;
                VIEW(battle_window_open, void (*)(short, int, int))(-1, -1, 6);
                break;
            case 10:
                D_800F38A4 = 1;
                goto list;
            case 9:
                D_800F38A4 = 1;
            case 2:
                D_800F3896 = 7;
                D_800F99E4 = 1;
                VIEW(battle_window_open, void (*)(short, int, int))(-1, -1, 7);
                break;
            case 4:
                D_800F3896 = 4;
                D_800F99E4 = 1;
                VIEW(battle_window_open, void (*)(short, int, int))(-1, -1, 4);
                break;
            case 11:
                if (D_800F1998 & 0x40) {
                    D_800F3896 = 0x14;
                    D_800F99E4 = 1;
                    VIEW(battle_window_open, void (*)(short, int, int))(-1, -1, 0x14);
                } else {
                    D_800F3896 = 5;
                    D_800F99E4 = 1;
                    D_800F389D = 5;
                    D_800F389C = 8;
                    VIEW(battle_window_open, void (*)(short, int, int))(-1, -1, 5);
                }
                break;
            case 3:
            case 5:
            list:
                D_800F3896 = 5;
                VIEW(battle_window_open, void (*)(short, int, int))(-1, -1, 5);
                break;
            case 6:
                /* Limit: Tifa's and Cait Sith's level-2 limits spin slots first */
                D_800F99E4 = 1;
                D_800F38A1 = D_800F38A0;
                if (D_8009CBDC[D_800F38A1] == 2) {
                    D_800F3896 = 0x1B;
                    VIEW(battle_window_open, void (*)(short, int, int))(-1, -1, 0x1B);
                    VIEW(battle_sound_2b, void (*)(int))(0x1D3);
                } else if (D_8009CBDC[D_800F38A1] == 6 && D_8009CA5E == 2) {
                    D_800F3896 = 0x1A;
                    VIEW(battle_window_open, void (*)(short, int, int))(-1, -1, 0x1A);
                    VIEW(battle_sound_2b, void (*)(int))(0x1D3);
                } else {
                    D_800F3896 = 0x18;
                    VIEW(battle_window_open, void (*)(short, int, int))(-1, -1, 0x18);
                }
                break;
            }
        } else
            VIEW(battle_sound_30_now, void (*)(int))(3);
    }
}

void battle_command_menu_spare(void)
{
}

void battle_item_menu_open(void)
{
    MenuCursor *w = &D_800F90B4[D_800F38A0][1];

    if (!D_800F57CC) {
        w->col = 0;
        w->row = 0;
        w->pad0 = 0;
        w->top = 0;
    }
    w->cols = 1;
    w->rows = 3;
    w->pad4 = 1;
    w->total = battle_items_rows.count * 2;
    w->wrap_x = 2;
    w->wrap_y = 0;
    w->padE = 0;
    w->scroll_step = 0;
    w->scrolling = 0;
}

void battle_item_select(void)
{
    BattleItem *items = battle_items;
    MenuCursor *c = &D_800F90B4[D_800F38A0][1];
    unsigned short pad;
    short i;
    int bad;

    if (D_800F3896 != 5)
        return;
    if (D_80166F75) {
        D_80166F75 = 0;
        D_800F99E4 = 1;
    }
    if (D_800F99E4)
        return;
    func_800264A8(c);
    if (c->scrolling)
        return;
    pad = D_80062D7E;
    if (pad & 0x20) {
        D_800F99E4 = 1;
        i = c->top + (c->col + c->row);
        if (D_800F389D == 3 || D_800F389D == 10)
            bad = items[i].targets & 2;
        else
            bad = items[i].targets & 8;
        if (!bad && items[i].id != 0xFFFF) {
            VIEW(battle_sound_30_now, void (*)(int))(1);
            D_800F389E = items[i].id;
            D_800F38A2 = items[i].kind;
            D_800FAFD4 = i;
            battle_target_start();
            D_800F3896 = 0;
            D_800F3894 = 5;
            D_8016208C = attack_byte_10(4, items[i].id);
            if (D_8016208C != -1)
                VIEW(battle_window_open, void (*)(short, int, int))(-1, -1, 0x15);
        } else
            VIEW(battle_sound_30_now, void (*)(int))(3);
    } else if (pad & 0x40) {
        VIEW(battle_sound_30_now, void (*)(int))(4);
        D_800F99E4 = 1;
        D_800F3896 = 1;
        battle_window_close(5);
    }
}

void battle_item_menu_spare(void)
{
}

void battle_magic_menu_open(void)
{
    MenuCursor *c = &D_800F90B4[D_800F38A0][2];

    if (!D_800F57CC) {
        c->col = 0;
        c->row = 0;
        c->pad0 = 0;
        c->top = 0;
    }
    c->cols = 3;
    c->rows = 3;
    c->pad4 = 3;
    c->total = 0x12;
    c->wrap_x = 2;
    c->wrap_y = 0;
    c->padE = 0;
    c->scroll_step = 0;
    c->scrolling = 0;
    battle_check_commands(D_800F38A0, 1);
}

void battle_magic_select(void)
{
    MemberSpell *spells;
    MenuCursor *c;
    unsigned short pad;
    int i;

    battle_check_commands(D_800F38A0, 1);
    spells = members[D_800F38A0].spells;
    c = &D_800F90B4[D_800F38A0][2];
    if (D_800F3896 != 6 || D_800F99E4)
        return;
    func_800264A8(c);
    if (c->scrolling)
        return;
    pad = D_80062D7E;
    if (pad & 0x20) {
        D_800F99E4 = 1;
        i = c->col + c->row * 3 + c->top * 3;
        if (!(spells[i].pad6 & 2) && spells[i].id != 0xFF) {
            VIEW(battle_sound_30_now, void (*)(int))(1);
            D_800F389E = spells[i].id;
            D_800F38A2 = spells[i].targets;
            D_800FAFD4 = i;
            battle_target_start();
            D_800F3896 = 0;
            D_800F3894 = 6;
            D_8016208C = attack_byte_10(0, spells[i].id);
            if (D_8016208C != -1)
                VIEW(battle_window_open, void (*)(short, int, int))(-1, -1, 0x15);
        } else
            VIEW(battle_sound_30_now, void (*)(int))(3);
    } else if (pad & 0x40) {
        VIEW(battle_sound_30_now, void (*)(int))(4);
        D_800F99E4 = 1;
        D_800F3896 = 1;
        battle_window_close(6);
    }
}

void battle_magic_menu_spare(void)
{
}

void battle_change_open(void)
{
}

void battle_change_select(void)
{
    int layout = scene.setup.layout;
    int ok = 1;

    /* not in a pincer or side attack */
    if (layout < 9)
        ok = layout < 3;
    if (D_800F3896 != 2 || D_800F99E4)
        return;
    if (D_80062D7E & 0x20) {
        if (ok) {
            VIEW(battle_sound_30_now, void (*)(int))(1);
            D_800F99E4 = 1;
            D_800F3896 = -1;
            VIEW(battle_request_turn, void (*)(int, int, int, int))(D_800F38A0, D_800F389C, D_800F389E, D_801516F8);
            battle_window_close(1);
            battle_window_close(2);
        } else
            VIEW(battle_sound_30_now, void (*)(int))(3);
    } else if (D_80062D7E & 0x2040) {
        VIEW(battle_sound_30_now, void (*)(int))(4);
        D_800F99E4 = 1;
        D_800F3896 = 1;
        battle_window_close(2);
    }
}

void battle_change_spare(void)
{
}

void battle_defend_open(void)
{
}

void battle_defend_select(void)
{
    if (D_800F3896 != 3 || D_800F99E4)
        return;
    if (D_80062D7E & 0x20) {
        VIEW(battle_sound_30_now, void (*)(int))(1);
        D_800F99E4 = 1;
        D_800F3896 = -1;
        VIEW(battle_request_turn, void (*)(int, int, int, int))(D_800F38A0, D_800F389C, D_800F389E, D_801516F8);
        battle_window_close(3);
        battle_window_close(1);
    } else if (D_80062D7E & 0x8040) {
        VIEW(battle_sound_30_now, void (*)(int))(4);
        D_800F99E4 = 1;
        D_800F3896 = 1;
        battle_window_close(3);
    }
}

void battle_defend_spare(void)
{
}

void battle_summon_menu_open(void)
{
    MenuCursor *c = &D_800F90B4[D_800F38A0][3];

    if (!D_800F57CC) {
        c->col = 0;
        c->row = 0;
        c->pad0 = 0;
        c->top = 0;
    }
    c->cols = 1;
    c->rows = 3;
    c->pad4 = 1;
    c->total = 0x10;
    c->wrap_x = 2;
    c->wrap_y = 0;
    c->padE = 0;
    c->scroll_step = 0;
    c->scrolling = 0;
    battle_check_commands(D_800F38A0, 2);
}

void battle_summon_select(void)
{
    MemberSpell *spells; /* the summons */
    MenuCursor *c;
    unsigned short pad;
    int i;

    spells = &members[D_800F38A0].spells[56];
    c = &D_800F90B4[D_800F38A0][3];
    battle_check_commands(D_800F38A0, 2);
    if (D_800F3896 != 7 || D_800F99E4)
        return;
    func_800264A8(c);
    if (c->scrolling)
        return;
    pad = D_80062D7E;
    if (pad & 0x20) {
        D_800F99E4 = 1;
        i = c->col + c->row + c->top;
        if (!(spells[i].pad6 & 2) && spells[i].id != 0xFF) {
            VIEW(battle_sound_30_now, void (*)(int))(1);
            D_800F389E = spells[i].id;
            D_800FAFD4 = i;
            D_800F38A2 = spells[i].targets;
            battle_target_start();
            D_800F3896 = 0;
            D_800F3894 = 7;
        } else
            VIEW(battle_sound_30_now, void (*)(int))(3);
    } else if (pad & 0x40) {
        VIEW(battle_sound_30_now, void (*)(int))(4);
        D_800F99E4 = 1;
        D_800F3896 = 1;
        battle_window_close(7);
    }
}

void battle_summon_menu_spare(void)
{
}

void battle_eskill_menu_open(void)
{
    if (!D_800F57CC) {
        D_800F90B4[D_800F38A0][4].col = 0;
        D_800F90B4[D_800F38A0][4].row = 0;
        D_800F90B4[D_800F38A0][4].pad0 = 0;
        D_800F90B4[D_800F38A0][4].top = 0;
    }
    D_800F90B4[D_800F38A0][4].cols = 2;
    D_800F90B4[D_800F38A0][4].rows = 3;
    D_800F90B4[D_800F38A0][4].pad4 = 2;
    D_800F90B4[D_800F38A0][4].total = 0xC;
    D_800F90B4[D_800F38A0][4].wrap_x = 2;
    D_800F90B4[D_800F38A0][4].wrap_y = 0;
    D_800F90B4[D_800F38A0][4].padE = 0;
    D_800F90B4[D_800F38A0][4].scroll_step = 0;
    D_800F90B4[D_800F38A0][4].scrolling = 0;
    battle_check_commands(D_800F38A0, 3);
}

void battle_eskill_select(void)
{
    MemberSpell *spells; /* the enemy skills */
    MenuCursor *c;
    unsigned short pad;
    int i;

    battle_check_commands(D_800F38A0, 3);
    spells = &members[D_800F38A0].spells[72];
    c = &D_800F90B4[D_800F38A0][4];
    if (D_800F3896 != 4 || D_800F99E4)
        return;
    func_800264A8(c);
    if (c->scrolling)
        return;
    pad = D_80062D7E;
    if (pad & 0x20) {
        D_800F99E4 = 1;
        i = c->col + c->row * 2 + c->top * 2;
        if (!(spells[i].pad6 & 2) && spells[i].id != 0xFF) {
            VIEW(battle_sound_30_now, void (*)(int))(1);
            D_800F389E = spells[i].id;
            D_800F38A2 = spells[i].targets;
            D_800FAFD4 = i;
            battle_target_start();
            D_800F3896 = 0;
            D_800F3894 = 4;
        } else
            VIEW(battle_sound_30_now, void (*)(int))(3);
    } else if (pad & 0x40) {
        D_800F99E4 = 1;
        D_800F3896 = 1;
        battle_window_close(4);
    }
}

void battle_eskill_menu_spare(void)
{
}

void battle_limit_menu_open(void)
{
    MenuCursor *c;
    int n, i, member;

    member = D_800F38A1;
    n = members[D_800F38A0].limits[6];
    c = &D_800F90B4[D_800F38A0][5];
    D_80162970 = n;
    if (D_8009CBDC[member] == 0xFF)
        D_80162970 = 1;
    i = n - 1;
    D_800F1E54[24].h = D_800F3168[i];
    D_800F1E54[24].box[0].y1 = D_800F3168[i] - 3;
    if (!D_800F57CC) {
        c->col = 0;
        c->row = 0;
        c->pad0 = 0;
        c->top = 0;
    }
    c->cols = 1;
    c->rows = D_80162970;
    c->pad4 = 1;
    c->total = D_80162970;
    c->wrap_x = 0;
    if (D_80162970 == 1)
        c->wrap_y = 0;
    else
        c->wrap_y = 1;
    c->padE = 0;
    c->scroll_step = 0;
    c->scrolling = 0;
}

void battle_limit_select(void)
{
    unsigned char *limits = members[D_800F38A1].limits;
    MenuCursor *c = &D_800F90B4[D_800F38A1][5];
    unsigned short pad;

    if (D_800F3896 != 0x18 || D_800F99E4)
        return;
    func_800264A8(c);
    pad = D_80062D7E;
    if (pad & 0x20) {
        VIEW(battle_sound_30_now, void (*)(int))(1);
        /* limits[0-2] the limit level's limits, [3-5] their targets, [6] how many */
        D_800F38A2 = (limits + c->row)[3];
        D_800F389E = limits[c->row];
        D_800FAFD4 = c->row;
        battle_target_start();
        D_800F3894 = 0x18;
        D_800F3896 = 0;
        D_800F99E4 = 1;
    } else if (pad & 0x40) {
        VIEW(battle_sound_30_now, void (*)(int))(4);
        D_800F99E4 = 1;
        D_800F3896 = 1;
        battle_window_close(0x18);
    }
}

void battle_limit_menu_spare(void)
{
}

void battle_tifa_slots_open(void)
{
    battle_slots_init();
}

void battle_tifa_slots_select(void)
{
    unsigned char *limits = members[D_800F38A1].limits;
    unsigned short pad;

    if (D_800F3896 != 0x1B || D_800F99E4)
        return;
    pad = D_80062D7E;
    if (pad & 0x20) {
        if (battle_slots_state_n() != 2)
            return;
        D_800F99E4 = 1;
        VIEW(battle_sound_30_now, void (*)(int))(1);
        D_800F38A2 = limits[3];
        D_800F389E = limits[0];
        D_800FAFD4 = 0;
        battle_target_start();
        battle_issue_command();
        battle_slots_read_n();
        battle_window_close(0x1B);
        battle_window_close(1);
    } else if (pad & 0x40) {
        if (battle_slots_state_n())
            return;
        VIEW(battle_sound_30_now, void (*)(int))(4);
        D_800F99E4 = 1;
        D_800F3896 = 1;
        battle_window_close(0x1B);
    }
}

void battle_tifa_slots_spare(void)
{
}

void battle_cait_slots_open(void)
{
    battle_slots_reset();
}

void battle_cait_slots_select(void)
{
    unsigned char *limits = members[D_800F38A1].limits;
    unsigned short pad;

    if (D_800F3896 != 0x1A || D_800F99E4)
        return;
    pad = D_80062D7E;
    if (pad & 0x20) {
        D_800F99E4 = 1;
        if (battle_slots_state() != 2)
            return;
        VIEW(battle_sound_30_now, void (*)(int))(1);
        D_800F38A2 = limits[3];
        D_800F389E = limits[0];
        D_800FAFD4 = 0;
        battle_target_start();
        battle_issue_command();
        battle_slots_read();
        battle_window_close(0x1A);
        battle_window_close(1);
    } else if (pad & 0x40) {
        if (battle_slots_state())
            return;
        VIEW(battle_sound_30_now, void (*)(int))(4);
        D_800F99E4 = 1;
        D_800F3896 = 1;
        battle_window_close(0x1A);
    }
}

void battle_cait_slots_spare(void)
{
}

void battle_arena_prompt_open(void)
{
    int i;

    func_80026448(&D_800F90B4[0][7], 0, 0, 2, 1, 0, 0, 2, 1, 0, 0, 1, 0, 0);
    for (i = 1; i < 28; i++)
        if (D_800F514C[i])
            battle_window_close(i);
    D_800F57D4 = 5;
    battle_cait_load_reel();
}

void battle_arena_prompt(void)
{
    if (D_800F3896 != 0x1C)
        return;
    switch (D_800F57D4) {
    case 0:
        func_800264A8(&D_800F90B4[0][7]);
        if (D_80062D7C & 0x20) {
            if (!D_800F90B4[0][7].col) {
                battle_slots_stop_start();
                D_800F57D4 = 2;
            } else
                battle_set_answer(0);
        }
        break;
    case 1:
        if ((D_80062D7C & 0x20) && battle_cait_reel_stopped())
            D_800F57D4 = 3;
        break;
    case 2:
        if (D_80062D7C & 0x20) {
            VIEW(battle_sound_2b, void (*)(int))(0x1D3);
            D_800F57D4 = 1;
        }
        break;
    case 3:
        if (D_80062D7C & 0x20) {
            battle_set_answer(1);
            battle_window_close(0x1C);
            D_800F57D4 = 4;
            D_8009D2FC = D_80163604;
            D_80163604++;
        }
        break;
    case 5:
        if (D_80062D7C & 0x20)
            D_800F57D4 = 0;
        break;
    }
}

void battle_arena_prompt_spare(void)
{
}

void battle_yes_no_open(void)
{
    int i;

    func_80026448(&D_800F90B4[0][8], 0, 0, 2, 1, 0, 0, 2, 1, 0, 0, 1, 0, 0);
    for (i = 1; i < 32; i++)
        if (i != 9 && D_800F514C[i])
            battle_window_close(i);
}

void battle_yes_no(void)
{
    if (D_800F3896 != 9)
        return;
    func_800264A8(&D_800F90B4[0][8]);
    if (D_80062D7C & 0x20) {
        if (!D_800F90B4[0][8].col)
            battle_set_answer(1);
        else
            battle_set_answer(0);
        battle_window_close(9);
    }
}

void battle_window_open_step(short i)
{
    if (!i) {
        D_800F1E54[i].clip_h += 1;
        D_800F1E54[i].clip_w += D_800F1E54[i].w / 45;
    } else {
        D_800F1E54[i].clip_w += D_800F1E54[i].w / 5;
        D_800F1E54[i].clip_h += D_800F1E54[i].h / 5;
    }
    if (D_800F1E54[i].clip_w > D_800F1E54[i].w) {
        if (D_800F1E54[i].clip_h > D_800F1E54[i].h)
            D_800F514C[i] = 2;
        if (D_800F1E54[i].w < D_800F1E54[i].clip_w)
            D_800F1E54[i].clip_w = D_800F1E54[i].w;
    }
    if (D_800F1E54[i].h < D_800F1E54[i].clip_h)
        D_800F1E54[i].clip_h = D_800F1E54[i].h;
    D_800F1E54[i].clip_x = D_800F1E54[i].w / 2 - D_800F1E54[i].clip_w / 2;
    D_800F1E54[i].clip_y = D_800F1E54[i].h / 2 - D_800F1E54[i].clip_h / 2;
}

void battle_window_close_step(short i)
{
    D_800F1E54[i].clip_w -= D_800F1E54[i].w / 4;
    D_800F1E54[i].clip_h -= D_800F1E54[i].h / 4;
    if (D_800F1E54[i].clip_w <= 0) {
        if (D_800F1E54[i].clip_h <= 0)
            D_800F514C[i] = 0;
        if (D_800F1E54[i].clip_w <= 0)
            D_800F1E54[i].clip_w = 1;
    }
    if (D_800F1E54[i].clip_h <= 0)
        D_800F1E54[i].clip_h = 1;
    D_800F1E54[i].clip_x = D_800F1E54[i].w / 2 - D_800F1E54[i].clip_w / 2;
    D_800F1E54[i].clip_y = D_800F1E54[i].h / 2 - D_800F1E54[i].clip_h / 2;
}

void battle_windows_clear(void)
{
    short i;

    for (i = 0; i < 32; i++)
        D_800F514C[i] = 0;
}

void battle_menu_frame(void)
{
    MenuCursor *c;
    BattleItem *items;
    unsigned short pad;
    short i;

    if (D_800F514C[1] && D_8009CBDC[D_800F38A0] == 0xFF)
        for (i = 1; i < 32; i++)
            if (D_800F514C[i])
                battle_window_close(i);
    c = &D_800F90B4[D_800F38A0][1];
    items = battle_items;
    if (field_pad1.held & 0x80)
        D_800F99E4 = 1;
    else
        D_800F99E4 = 0;
    if (!D_800F99E4 && (D_800F514C[1] == 2 || D_800F514C[0x13] == 2)) {
        /* Triangle passes the turn on, unless a list window is open */
        if (D_800F514C[0x1A] != 2 && D_800F514C[0x1B] != 2 && (D_80062D7C & 0x10)) {
            VIEW(battle_sound_30_now, void (*)(int))(1);
            battle_menu_list_rotate();
            D_800F99E4 = 1;
            D_800F3896 = -1;
            for (i = 1; i < 32; i++)
                if (D_800F514C[i])
                    battle_window_close(i);
        }
    }
    for (i = 0; i < 32; i++)
        switch (D_800F514C[i]) {
        case 0:
            break;
        case 1:
            battle_window_open_step(i);
            break;
        case 2:
            if (i == 0x1C)
                D_800F300C[i]();
            else if (!D_800F514C[0x1C])
                D_800F300C[i]();
            break;
        case 3:
            battle_window_close_step(i);
            break;
        case 4:
            break;
        }
    if (D_800F3896)
        return;
    battle_target_mask_by_kind();
    battle_target_input();
    D_800F310E = 0;
    if (!((D_801516F8 >> D_800F38A9) & 1))
        D_800F310E = 1;
    if (D_80166F75 && (D_800F389D == 10 || D_800F389D == 3 || D_800F389D == 5)) {
        D_800F3120 = 1;
        D_80166F75 = 0;
        D_800F99E4 = 1;
        D_800F3896 = D_800F3894;
        if (D_800F514C[0x15])
            battle_window_close(0x15);
        return;
    }
    if (D_800F99E4)
        return;
    pad = D_80062D7E;
    if (pad & 0x20) {
        if (D_800FAFDC || D_800F310E) {
            VIEW(battle_sound_30_now, void (*)(int))(3);
            D_800F99E4 = 1;
            return;
        }
        if (D_800F38A4) {
            if (D_800F38A4 == 2) {
                if (D_800F389D == 10) {
                    items[c->row + c->top].count--;
                    if (!items[c->row + c->top].count)
                        items[c->row + c->top].id = 0xFFFF;
                }
                battle_issue_two_commands();
            } else {
                if (D_800F389D == 10) {
                    items[c->row + c->top].count--;
                    if (!items[c->row + c->top].count)
                        items[c->row + c->top].id = 0xFFFF;
                }
                D_800F3120 = 1;
                D_800F99E4 = 1;
                D_800F38A4++;
                D_800F314E = D_800F389E;
                D_800F562C = D_800FAFD4;
                D_800F5630 = D_800F38A6;
                D_800F5634 = D_801516F8;
                D_800F5638 = D_800F38A7;
                D_800F563C = D_80151698;
                D_800F3896 = D_800F3894;
                if (D_800F514C[0x15])
                    battle_window_close(0x15);
            }
        } else {
            if (D_800F389D == 3 || D_800F389D == 10 || D_800F389D == 5) {
                items[c->row + c->top].count--;
                if (!items[c->row + c->top].count)
                    items[c->row + c->top].id = 0xFFFF;
            }
            battle_issue_command();
        }
    } else if (pad & 0x40) {
        if (D_800F38A4 == 2 && D_800F389D == 10) {
            if (!items[D_800F562C].count)
                items[D_800F562C].id = D_800F314E;
            items[D_800F562C].count++;
            if (items[D_800F562C].count >= 100)
                items[D_800F562C].count = 99;
        }
        VIEW(battle_sound_30_now, void (*)(int))(4);
        D_800F3120 = 1;
        D_800F99E4 = 1;
        D_800F3896 = D_800F3894;
        if (D_800F514C[0x15])
            battle_window_close(0x15);
    }
}

void battle_menu_init(void)
{

    text_page_per_line = 1;
    D_80163604 = 0;
    D_801635F8 = 0;
    D_80163600 = D_8009D264.time & 0x7F;
    battle_gauges_update();
    D_800F3110 = 1;
    D_800F3896 = -1;
    D_800F3150 = scene.limits;
    battle_windows_clear();
    if (D_800F3110)
        D_800F3110 = 0;
    D_80062D98 = 0;
    D_80062D99 = 0;
    D_800F198C = scene.limits;
    D_800F57CC = (config >> 4) & 3;
}

void battle_draw_clock(void *ot, int x, int y, int time)
{
    SPRT *sprt = D_80163C74;
    DR_MODE *mode;
    RECT tw;
    int i, digit;

    setlen(sprt, 4);
    setcode(sprt, 0x64);
    func_80046870(sprt, 1);
    sprt->x0 = x + 0x20;
    sprt->y0 = y;
    sprt->u0 = time & 1 ? 0xA8 : 0xA0;
    sprt->v0 = 0x50;
    sprt->w = 8;
    sprt->h = 0x15;
    sprt->clut = GetClut(0x100, 0x1EC);
    AddPrim(ot, sprt++);
    if (time >= 6000)
        time = 5999;
    for (i = 0; i < 4; i++) {
        digit = time / D_800F316C[i];
        setlen(sprt, 4);
        setcode(sprt, 0x64);
        func_80046870(sprt, 1);
        sprt->x0 = x;
        sprt->y0 = y;
        sprt->u0 = digit % 5 * 16 + 0xB0;
        sprt->v0 = digit >= 5 ? 0x68 : 0x50;
        sprt->w = 16;
        sprt->h = 0x15;
        sprt->clut = GetClut(0x100, 0x1EC);
        AddPrim(ot, sprt++);
        if (i == 1)
            x += 8;
        x += 16;
        time %= D_800F316C[i];
    }
    setRECT(&tw, 0, 0, 0x100, 0x100);
    func_80044A68((DR_MODE *)sprt, 0, 1, 0x3F, &tw);
    mode = (DR_MODE *)sprt;
    sprt = (SPRT *)(mode + 1);
    AddPrim(ot, mode);
    D_80163C74 = sprt;
}

void battle_draw_item_icon(short x, short y, int id)
{
    unsigned int icon;
    int u, v;

    if (id < 0x80)
        icon = 0;
    else if (id < 0x100) {
        id -= 0x80;
        if (id < 0x10)
            icon = 1;
        else if (id < 0x20)
            icon = 3;
        else if (id < 0x30)
            icon = 2;
        else if (id < 0x3E)
            icon = 5;
        else if (id < 0x49)
            icon = 4;
        else if (id < 0x57)
            icon = 9;
        else if (id < 0x65)
            icon = 6;
        else if (id < 0x72)
            icon = 7;
        else
            icon = 8;
    } else if (id < 0x120)
        icon = 10;
    else
        icon = 11;
    u = (icon & 1) * 16 | 0x60;
    v = (icon >> 1) * 16 + 0x70;
    func_80028CA0(x, y, u, v, 16, 16, 1, 0);
}

int battle_cloud_hp_fraction(void)
{
    int i;

    for (i = 0; i < 3; i++)
        if (!D_8009CBDC[i])
            return members[i].hp * 0xFFFF / members[i].max_hp;
    /* falls off with 0 in v0, the loop's last test */
    FALL_OFF;
}

void battle_draw_member_gauges(short m)
{
    PartyMember *pm = &members[m];
    Gauge g;

    g.x = 0x90;
    g.y = m * 16 + 16;
    g.w = 0x3C;
    g.h = 1;
    g.value = D_8015174C[m] >> 8;
    g.value2 = D_801517C8[m] >> 8;
    g.max = pm->max_hp;
    g.mode = D_801031F4[m];
    g.r = 0;
    g.g = 0x80;
    g.b = 0xFF;
    func_80027408(&g);
    g.x = 0xCF;
    g.y = m * 16 + 16;
    g.w = 0x1E;
    g.h = 1;
    g.value = D_8015178C[m] >> 8;
    g.value2 = D_8015187C[m] >> 8;
    g.max = pm->max_mp;
    g.mode = D_80151688[m];
    g.r = 0;
    g.g = 0xFF;
    g.b = 0x80;
    func_80027408(&g);
}

void battle_gauges_update(void)
{
    PartyMember *party = members;
    short i;
    int target;

    if (!D_800F32C8) {
        for (i = 0; i < 3; i++) {
            D_801516A4[i] = party[i].hp << 8;
            D_801516CC[i] = party[i].mp << 8;
        }
        D_800F32C8 = 1;
    }
    D_800F32C4 += D_800F32C6;
    if (D_800F32C4 > 0xB0)
        D_800F32C6 = -D_800F32C6;
    if (D_800F32C4 < 0) {
        D_800F32C4 = 0;
        D_800F32C6 = -D_800F32C6;
    }
    for (i = 0; i < 3; i++) {
        if (D_8009C738[i].id == 0xFF)
            continue;
        target = party[i].hp << 8;
        if (target < D_801516A4[i]) {
            D_801516A4[i] -= (party[i].max_hp << 8) / 240;
            if (D_801516A4[i] < target)
                D_801516A4[i] = party[i].hp << 8;
            D_8015174C[i] = target;
            D_801517C8[i] = D_801516A4[i];
            D_801031F4[i] = 2;
        } else if (D_801516A4[i] < target) {
            D_801516A4[i] += (party[i].max_hp << 8) / 240;
            if (target < D_801516A4[i])
                D_801516A4[i] = party[i].hp << 8;
            D_8015174C[i] = D_801516A4[i];
            D_801517C8[i] = target;
            D_801031F4[i] = 1;
        } else {
            D_8015174C[i] = target;
            D_801517C8[i] = target;
            D_801031F4[i] = 0;
        }
        target = party[i].mp << 8;
        if (target < D_801516CC[i]) {
            D_801516CC[i] -= (party[i].max_mp << 8) / 240;
            if (D_801516CC[i] < target)
                D_801516CC[i] = party[i].mp << 8;
            D_8015178C[i] = target;
            D_8015187C[i] = D_801516CC[i];
            D_80151688[i] = 2;
        } else if (D_801516CC[i] < target) {
            D_801516CC[i] += (party[i].max_mp << 8) / 240;
            if (target < D_801516CC[i])
                D_801516CC[i] = party[i].mp << 8;
            D_8015178C[i] = D_801516CC[i];
            D_8015187C[i] = target;
            D_80151688[i] = 1;
        } else {
            D_8015187C[i] = target;
            D_8015178C[i] = target;
            D_80151688[i] = 0;
        }
    }
}

void battle_draw_menu_text(int y, int i)
{
    VIEW(func_80027354, void (*)(int, int, unsigned char *, int))(0xB0, y, D_800F3184[i], 3);
}

void battle_draw_party_window(void)
{
    PartyMember *party = members;
    RECT tw;
    short i, j;
    int x, r, g, b;
    short can_act;
    unsigned int statuses;
    unsigned char ch;

    if (units.data.x1EA4)
        func_80028CA0(0x117, 3, 0x60, 8, 0x18, 5, 1, 0);
    else
        func_80028CA0(0x117, 3, 0x70, 0, 0x18, 5, 1, 0);
    func_80028CA0(0xE, 3, 0x80, 0x10, 0x1A, 5, 1, 0);
    func_80028CA0(0x90, 3, 0x50, 0, 0x10, 5, 1, 0);
    func_80028CA0(0xD2, 3, 0x60, 0, 0x10, 5, 1, 0);
    func_80028CA0(0xF0, 3, 0x38, 0, 0x18, 5, 1, 0);
    func_80028CA0(0x5D, 3, 0x38, 8, 0x26, 5, 1, 0);
    if ((VIEW(battle_window_state, short (*)(int))(5) == 2 || VIEW(battle_window_state, short (*)(int))(6) == 2 || VIEW(battle_window_state, short (*)(int))(4) == 2 || VIEW(battle_window_state, short (*)(int))(7) == 2 ||
         VIEW(battle_window_state, short (*)(int))(0x1B) == 2 || VIEW(battle_window_state, short (*)(int))(0x1A) == 2) &&
        !(field_pad1.held & 0x80))
        return;
    func_80026A34(0, 1, 0x5F, 0);
    for (i = 0; i < 3; i++) {
        if (D_8009CBDC[i] == 0xFF)
            continue;
        /* cycle through the statuses the window shows, one each 16 frames */
        statuses = D_800F9F28[i] &= 0xFF9CC7FC;
        if (!(D_800F1998 & 0xF) || !(statuses & (1 << D_800F32E4[i])))
            if (statuses)
                do
                    D_800F32E4[i] = (D_800F32E4[i] + 1) % 27;
                while (!(D_800F9F28[i] & (1 << D_800F32E4[i])));
        can_act = (D_801636C4[i].flags ^ 1) & 1;
        battle_draw_member_gauges(i);
        func_80026A34(0, 1, 0x5F, 0);
        VIEW_ARGS(func_80026B5C, void (*)(int))(8);
        if (members[i].hp == 7777) {
            /* all sevens: the name runs through the colours */
            x = 0xE;
            for (j = 0; j < 13; j++) {
                ch = D_8009C738[character_record[D_8009CBDC[i]]].name[j];
                if (ch == 0xFF)
                    break;
                x = func_80026C5C(x, i * 16 + 8, ((D_800F1998 >> 3) - j) & 7, ch);
            }
            setRECT(&tw, 0, 0, 0xFF, 0xFF);
            func_80044A68(prim_next.dr_mode, 0, 1, 0x3E, &tw);
            AddPrim(prim_ot, prim_next.dr_mode++);
        } else if (VIEW(battle_window_state, short (*)(int))(1) == 2 && D_800F38A0 == i && VIEW(battle_window_state, short (*)(int))(0x18) != 2)
            /* the member choosing blinks */
            func_80026F44(0xE, i * 16 + 8, D_8009C738[character_record[D_8009CBDC[i]]].name,
                          (D_800F1998 >> 3) & 1 ? 0 : 7);
        else
            func_80026F44(0xE, i * 16 + 8, D_8009C738[character_record[D_8009CBDC[i]]].name, can_act ? 7 : 2);
        /* the ATB bar, flashing when full and choosing */
        if (party[i].atb == 0xFFFF) {
            if (VIEW(battle_window_state, short (*)(int))(1) == 2 && D_800F38A0 == i)
                func_800285AC(0x118, i * 16 + 10, party[i].atb >> 11, 6, D_800F32C4, D_800F32C4 / 2, 0);
            else
                func_800285AC(0x118, i * 16 + 10, party[i].atb >> 11, 6, 0x80, 0x80, 0x20);
        } else
            func_800285AC(0x118, i * 16 + 10, party[i].atb >> 11, 6, 0x10, 0x80, 0x40);
        func_80028CA0(0x115, i * 16 + 9, 0x10, 0, 0x28, 0xA, 1, 0);
        /* the limit bar: cycling when full, Fury's and Sadness's colours */
        if ((scene.limits >> i) & 1) {
            r = D_800F32CC[(D_800F1998 >> 1) & 7][0];
            g = D_800F32CC[(D_800F1998 >> 1) & 7][1];
            b = D_800F32CC[(D_800F1998 >> 1) & 7][2];
        } else if (D_800F9F28[i] & 0x10) {
            r = D_800F32CC[0][0];
            g = D_800F32CC[0][1];
            b = D_800F32CC[0][2];
        } else if (D_800F9F28[i] & 0x20) {
            r = D_800F32CC[2][0];
            g = D_800F32CC[2][1];
            b = D_800F32CC[2][2];
        } else {
            r = 0x80;
            g = 0x20;
            b = 0x50;
        }
        func_800285AC(0xF1, i * 16 + 10, party[i].limit_bar >> 11, 6, r, g, b);
        func_80028CA0(0xEE, i * 16 + 9, 0x10, 0, 0x28, 0xA, 1, 0);
        if (VIEW(battle_window_state, short (*)(int))(1) != 2 || (field_pad1.held & 0x80)) {
            /* the barriers */
            func_800285AC(0x62, i * 16 + 9, party[i].pad1C[0] >> 3, 4, 0x80, 0, 0);
            func_800285AC(0x62, i * 16 + 14, party[i].pad1C[1] >> 3, 4, 0x80, 0x40, 0);
            func_80028CA0(0x5F, i * 16 + 8, 0xA0, 0x10, 0x26, 0xC, 1, 0);
        }
        /* HP and MP, yellow under a quarter; a command menu of two or three columns covers them */
        if (party[D_800F38A0].command_rows < 2 || VIEW(battle_window_state, short (*)(int))(1) != 2 || (field_pad1.held & 0x80)) {
            if (can_act)
                func_80028E00(0x90, i * 16 + 8, D_801516A4[i] >> 8, 4,
                              party[i].max_hp / 4 < D_801516A4[i] >> 8 ? 7 : 6);
            else
                func_80028E00(0x90, i * 16 + 8, D_801516A4[i] >> 8, 4, 2);
            func_80028CA0(0xAC, i * 16 + 8, 0xD8, 0, 4, 8, 1, 0);
        }
        if (party[D_800F38A0].command_rows < 3 || VIEW(battle_window_state, short (*)(int))(1) != 2 || (field_pad1.held & 0x80))
            func_80028E00(0xB0, i * 16 + 8, party[i].max_hp, 4, can_act ? 7 : 2);
        if (can_act)
            func_80028E00(0xD0, i * 16 + 8, D_801516CC[i] >> 8, 4, party[i].max_mp / 4 < D_801516CC[i] >> 8 ? 7 : 6);
        else
            func_80028E00(0xD0, i * 16 + 8, D_801516CC[i] >> 8, 4, 2);
        func_80026A34(0, 1, 0x3F, 0);
    }
}

#ifdef NON_MATCHING
/* The game keeps a second induction variable (column x + 6, a stack slot at 0x40) and the command's offset in s3;
 * ours allocates registers differently from there on (frame 0x68 vs 0x70). Logic is the same. */
void battle_draw_command_menu(void)
{
    PartyMember *party = members;
    unsigned char *text;
    int col, cx, row, k, i, x, color, width;

    if (VIEW(battle_window_state, short (*)(int))(5) == 2 || VIEW(battle_window_state, short (*)(int))(6) == 2 || VIEW(battle_window_state, short (*)(int))(4) == 2 || VIEW(battle_window_state, short (*)(int))(7) == 2 ||
        VIEW(battle_window_state, short (*)(int))(0x1B) == 2 || VIEW(battle_window_state, short (*)(int))(0x1A) == 2)
        return;
    for (col = 0, cx = 0; col < party[D_800F38A0].command_rows; col++, cx += 0x2C)
        for (row = 0; row < 4; row++) {
            /* the second column on leaves room for the first's arrows */
            x = cx + 6;
            if (col)
                x = cx + 0xE;
            k = col * 4 + row;
            if (party[D_800F38A0].commands[k].id == 0xFF)
                continue;
            color = party[D_800F38A0].commands[k].pad3 & 2 ? 0 : 7;
            if (party[D_800F38A0].commands[k].id == 0x14) {
                /* its name in colours that run along it */
                text = kind_text(5, 0x14, 8);
                for (i = 0; i < 32 && *text != 0xFF; i++)
                    x = func_80026C5C(x, row * 12 + 5, ((D_800F1998 >> 1) - i) & 7, *text++);
                func_80026A34(0, 1, 0x3E, 0);
            } else if (party[D_800F38A0].commands[k].id == 7)
                func_80026F44(col ? cx + 0xE : cx + 6, row * 12 + 5, kind_text(5, !(D_800F1998 & 0x40) ? 8 : 7, 8), color);
            else {
                func_80026F44(col ? cx + 0xE : cx + 6, row * 12 + 5, kind_text(5, party[D_800F38A0].commands[k].id, 8), color);
                width = func_80026B70(kind_text(5, party[D_800F38A0].commands[k].id, 8));
            }
            if (party[D_800F38A0].commands[k].pad3 & 0x10) {
                /* the arrow of a command with a choice of its own */
                func_80028CA0(col ? width + (cx + 6) + 6 : cx + 6 + width - 2, row * 12 + 7, 0x80, 8,
                              8, 8, 2, 0);
                func_80026A34(0, 1, 0x3F, 0);
            }
        }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_menu", battle_draw_command_menu);
#endif

#ifdef NON_MATCHING
/* Game keeps &battle_items in s6 and recomputes the index per access; y+4/+8/+6 not folded (see 3). */
void battle_draw_item_list(void)
{
    ScrollBar bar;
    BattleItem *item;
    MenuCursor *c = &D_800F90B4[D_800F38A0][(0) + 1];
    short i, n, top, y;
    int step, colour;

    if (battle_items_rows.count >= 4) {
        bar.shown = 3;
        bar.total = battle_items_rows.count * 2;
        bar.top = c->top;
        bar.x = 0x133;
        bar.y = 3;
        bar.w = 10;
        bar.h = 0x32;
        func_80028484(&bar);
    }
    step = c->scroll_step;
    y = step * 4;
    top = c->top;
    n = step * 4 ? 4 : 3;
    for (i = 0; i < n; i++) {
        item = &battle_items[top + i];
        if (D_800F389D == 3 || D_800F389D == 10)
            colour = (item->targets & 2) ? 0 : 7;
        else
            colour = (item->targets & 8) ? 0 : 7;
        if (item->id != 0xFFFF) {
            VIEW_ARGS(battle_draw_item_icon, void (*)(int, int, int, int))(0x2F, step * 4 + (i * 16 + 4), item->id, 0);
            func_8002708C(0xB7, step * 4 + (i * 16 + 8), 0xD5, colour);
            func_80028E00(0xBD, step * 4 + (i * 16 + 8), item->count, 2, colour);
        }
    }
    func_80026A34(0, 1, 0x3F, 0);
    VIEW_ARGS(func_80026B5C, void (*)(int))(8);
    for (i = 0; i < n; i++) {
        item = &battle_items[top + i];
        if (D_800F389D == 3 || D_800F389D == 10)
            colour = (item->targets & 2) ? 0 : 7;
        else
            colour = (item->targets & 8) ? 0 : 7;
        if (item->id != 0xFFFF)
            func_80026F44(0x41, y + (i * 16 + 6), kind_text(4, item->id, 8), colour);
    }
    VIEW(battle_window_clip, void (*)(int))(5);
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_menu", battle_draw_item_list);
#endif

void battle_draw_limit_list(void)
{
    RECT r;
    unsigned char *limits;
    TILE *bg;
    short i;

    if (D_8009CBDC[D_800F38A1] == 0xFF)
        return;
    limits = D_8009D8F8[D_800F38A1].limits;
    VIEW_ARGS(func_80026B5C, void (*)(int))(8);
    for (i = 0; i < D_80162970; i++)
        func_80026F44(8, i * 15 + 10, kind_text(3, limits[i], 8), 7);
    func_80028CA0(5, 4, 0x38, 0, 0x18, 6, 1, 0);
    func_80028CA0(0x22, 4, 0xC8, 0x18, 0x1A, 6, 1, 0);
    func_80028CA0(0x3C, 2, D_800F32F3[D_8009C738[character_record[D_8009CBDC[D_800F38A1]]].limit_level], 0x10, 8, 8,
                  1, 0);
    bg = D_800F5740;
    SetTile(&bg[D_800F8368]);
    func_80046848(&bg[D_800F8368], 1);
    bg[D_800F8368].x0 = 3;
    bg[D_800F8368].y0 = 3;
    bg[D_800F8368].w = 0x82;
    bg[D_800F8368].h = D_800F32EF[D_80162970] - 6;
    bg[D_800F8368].r0 = 0x90;
    bg[D_800F8368].g0 = 0;
    bg[D_800F8368].b0 = 0;
    AddPrim(prim_ot, &bg[D_800F8368]);
    setRECT(&r, 0, 0, 0x100, 0x100);
    func_80026A34(0, 1, 0x3F, &r);
}

void battle_draw_mp_window(int x, int y, int kind)
{
    RECT unused; /* the game reserves it but draws with no texture window */
    MemberSpell *list;
    int k;

    func_80028CA0(x + 3, y, 0, 0x10, 0x28, 0x10, 1, 0);
    switch (kind) {
    case 0:
        list = members[D_800F38A0].spells;
        k = D_800F90B4[D_800F38A0][(1) + 1].col
            + D_800F90B4[D_800F38A0][(1) + 1].row * 3
            + D_800F90B4[D_800F38A0][(1) + 1].top * 3;
        if (list[k].id == 0xFF)
            goto mp;
        if (list[k].uses) {
            func_80026A34(0, 1, 0x3F, 0);
            func_80026F44(x - 5, y + 0x27, kind_text(5, 0xE, 8), 7);
        }
        break;
    case 1:
        list = &members[D_800F38A0].spells[56];
        k = D_800F90B4[D_800F38A0][(2) + 1].col
            + D_800F90B4[D_800F38A0][(2) + 1].row
            + D_800F90B4[D_800F38A0][(2) + 1].top;
        break;
    case 2:
        list = &members[D_800F38A0].spells[72];
        k = D_800F90B4[D_800F38A0][(3) + 1].col
            + D_800F90B4[D_800F38A0][(3) + 1].row * 2
            + D_800F90B4[D_800F38A0][(3) + 1].top * 2;
        break;
    }
    if (list[k].id == 0xFF)
        goto mp;
    if (kind != 2) {
        if (list[k].quadra_uses) {
            func_80026A34(0, 1, 0x3F, 0);
            func_80026F44(x - 5, y + 0x1C, kind_text(5, 0xF, 8), 7);
            if (list[k].quadra_uses != 0xFF)
                ((void (*)())func_80028E00)(x + 0x13, y + 0x1E, list[k].quadra_uses, 2, 7, 0);
            else
                func_80028CA0(x + 0x13, y + 0x1E, 0x90, 0x60, 0x10, 8, 6, 0);
            func_80028CA0(x + 0x23, y + 0x1E, 0x78, 8, 8, 8, 7, 0);
        }
        if (list[k].uses) {
            if (list[k].uses != 0xFF)
                ((void (*)())func_80028E00)(x + 0x13, y + 0x2A, list[k].uses, 2, 7, 0);
            else
                func_80028CA0(x + 0x13, y + 0x2A, 0x90, 0x60, 0x10, 8, 6, 0);
            func_80028CA0(x + 0x23, y + 0x2A, 0x78, 8, 8, 8, 7, 0);
        }
    }
    func_80028E00(x, y + 0x12, list[k].mp, 3, 7);
mp:
    func_80028E00(x + 0x19, y + 0x12, members[D_800F38A0].mp, 3, 7);
    func_80028CA0(x + 0x15, y + 0x12, 0xD8, 0, 4, 8, 1, 0);
}

#ifdef NON_MATCHING
/* Y+6 / y+8 folded into a hoisted constant; list base operand order. */
void battle_draw_magic_list(void)
{
    ScrollBar bar;
    short y, top;
    MemberSpell *list;
    MenuCursor *c = &D_800F90B4[D_800F38A0][(1) + 1];
    MemberSpell *s;
    short i, n;
    int j, x, step;

    bar.shown = 3;
    bar.total = 18;
    bar.top = c->top;
    bar.x = 0xEE;
    bar.y = 3;
    bar.w = 10;
    bar.h = 0x32;
    list = members[D_800F38A0].spells;
    func_80028484(&bar);
    step = c->scroll_step;
    top = c->top * 3;
    y = step * 4;
    VIEW_ARGS(func_80026B5C, void (*)(int))(4);
    n = step * 4 ? 4 : 3;
    for (i = 0; i < n; i++) {
        for (j = 0, x = 0x15; j < 3; j++, x += 0x4E) {
            s = &list[i * 3 + (j + top)];
            if (s->id != 0xFF)
                func_80026F44(x, step * 4 + (i * 16 + 6), kind_text(0, s->id, 8), (s->pad6 & 2) ? 0 : 7);
        }
    }
    for (i = 0; i < n; i++) {
        for (j = 0; j < 3; j++) {
            s = &list[i * 3 + (j + top)];
            if (s->id != 0xFF && (s->pad6 & 0x10))
                func_80028CA0(j * 0x4E + 0x49, y + (i * 16 + 8), 0x80, 8, 8, 8, 2, 0);
        }
    }
    battle_draw_mp_window(0x108, 0, 0);
    VIEW(battle_window_clip, void (*)(int))(6);
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_menu", battle_draw_magic_list);
#endif

#ifdef NON_MATCHING
/* Same y+6 fold; index+base operand order. */
void battle_draw_summon_list(void)
{
    ScrollBar bar;
    MenuCursor *c = &D_800F90B4[D_800F38A0][(2) + 1];
    MemberSpell *list = &members[D_800F38A0].spells[56];
    MemberSpell *s;
    short i;
    short n, top;
    int y, step;

    bar.shown = 3;
    bar.total = 16;
    bar.top = c->top;
    bar.x = 0xEE;
    bar.y = 3;
    bar.w = 10;
    bar.h = 0x32;
    func_80028484(&bar);
    step = c->scroll_step;
    top = c->top;
    VIEW_ARGS(func_80026B5C, void (*)(int))(9);
    y = step * 4;
    n = y ? 4 : 3;
    for (i = 0; i < n; i++) {
        s = &list[top + i];
        if (s->id != 0xFF)
            func_80026F44(0x38, y + (i * 16 + 6), kind_text(1, s->id, 8), (s->pad6 & 2) ? 0 : 7);
    }
    func_80026A34(0, 1, 0x3E, 0);
    battle_draw_mp_window(0x108, 0, 1);
    VIEW(battle_window_clip, void (*)(int))(7);
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_menu", battle_draw_summon_list);
#endif

#ifdef NON_MATCHING
/* Same y+6 fold; register choice. */
void battle_draw_eskill_list(void)
{
    ScrollBar bar;
    MenuCursor *c = &D_800F90B4[D_800F38A0][(3) + 1];
    MemberSpell *list;
    MemberSpell *s;
    short i, n, top;
    int j, x, y, step;

    bar.shown = 3;
    bar.total = 12;
    bar.top = c->top;
    bar.x = 0xEE;
    bar.y = 3;
    bar.w = 10;
    bar.h = 0x32;
    list = &members[D_800F38A0].spells[72];
    func_80028484(&bar);
    step = c->scroll_step;
    top = c->top * 2;
    y = step * 4;
    n = y ? 4 : 3;
    for (i = 0; i < n; i++) {
        for (j = 0, x = 0x18; j < 2; j++, x += 0x78) {
            s = &list[i * 2 + (j + top)];
            if (s->id != 0xFF)
                func_80026F44(x, y + (i * 16 + 6), kind_text(2, s->id, 8), (s->pad6 & 2) ? 0 : 7);
        }
    }
    func_80026A34(0, 1, 0x3E, 0);
    battle_draw_mp_window(0x108, 0, 2);
    VIEW(battle_window_clip, void (*)(int))(4);
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_menu", battle_draw_eskill_list);
#endif

void battle_draw_gil_window(void)
{
    RECT r;
    PrimPtr *next;
    int *gil;

    func_80026F44(10, 6, D_800F32F8, 7);
    func_80026F44(0x20, 0x13, D_800F3314, 5);
    func_80026F44(0x20, 0x1F, D_800F3318, 5);
    func_80026F44(0x20, 0x2B, D_800F3320, 5);
    func_80028E00(0x52, 0x15, D_80151840, 10, 7);
    gil = &save_gil;
    func_80028E00(0x52, 0x21, *gil - D_80151840, 10, 7);
    func_80028E00(0x52, 0x2D, *gil, 10, 7);
    setRECT(&r, 0, 0, 0x100, 0x100);
    func_80026A34(0, 1, 0x3F, &r);
    next = &prim_next;
    SetSprt(next->sprt);
    func_80046870(next->sprt, 1);
    prim_next.sprt->x0 = 3;
    prim_next.sprt->y0 = 3;
    prim_next.sprt->u0 = (D_800F1998 * 2 & 0x3F) + 3;
    prim_next.sprt->v0 = 3 - (D_800F1998 & 0x1F);
    prim_next.sprt->w = 0x9E;
    prim_next.sprt->h = 0x34;
    prim_next.sprt->clut = GetClut(0x110, 0x1E0);
    AddPrim(prim_ot, next->sprt++);
    setRECT(&r, 0xC0, 0x20, 0x40, 0x20);
    func_80026A34(0, 1, 0x1F, &r);
}

#ifdef NON_MATCHING
/* Name call's argument order (colour loaded before the name in the game); registers. */
void battle_draw_restore_window(void)
{
    Gauge bar;
    PartyMember *m = members;
    short i;
    int on;

    VIEW_ARGS(func_80026B5C, void (*)(int))(6);
    for (i = 0; i < 3; i++) {
        if (D_8009CBDC[i] == 0xFF)
            continue;
        func_80026F44(8, i * 16 + 8, D_8009C738[character_record[D_8009CBDC[i]]].name,
                      ((D_801636C4[i].flags ^ 1) & 1) ? 7 : 2);
    }
    for (i = 0; i < 3; i++) {
        if (D_8009CBDC[i] == 0xFF)
            continue;
        on = scene.targets & (1 << i);
        switch (D_8016208C) {
        case 0:
            if (on)
                func_80028E00(0x7B, i * 16 + 10, D_801516A4[i] >> 8, 4,
                              (m[i].max_hp / 4 < D_801516A4[i] >> 8) ? 7 : 6);
            else
                func_80028E00(0x7B, i * 16 + 10, D_801516A4[i] >> 8, 4, 2);
            func_80028CA0(0x97, i * 16 + 10, 0xD8, 0, 4, 8, 1, 0);
            func_80028E00(0x9B, i * 16 + 10, m[i].max_hp, 4, on ? 7 : 2);
            bar.x = 0x7B;
            bar.y = i * 16 + 0x12;
            bar.w = 0x3C;
            bar.h = 1;
            bar.value = D_8015174C[i] >> 8;
            bar.value2 = D_801517C8[i] >> 8;
            bar.max = m[i].max_hp;
            bar.r = 0;
            bar.g = 0x80;
            bar.b = 0xFF;
            bar.mode = D_801031F4[i];
            func_80027408(&bar);
            break;
        case 1:
            if (on)
                func_80028E00(0x7B, i * 16 + 10, D_801516CC[i] >> 8, 4,
                              (m[i].max_mp / 4 < D_801516CC[i] >> 8) ? 7 : 6);
            else
                func_80028E00(0x7B, i * 16 + 10, D_801516CC[i] >> 8, 4, 2);
            func_80028CA0(0x97, i * 16 + 10, 0xD8, 0, 4, 8, 1, 0);
            func_80028E00(0x9B, i * 16 + 10, m[i].max_mp, 4, on ? 7 : 2);
            bar.x = 0x7B;
            bar.y = i * 16 + 0x12;
            bar.w = 0x3C;
            bar.h = 1;
            bar.value = D_8015178C[i] >> 8;
            bar.value2 = D_8015187C[i] >> 8;
            bar.max = m[i].max_mp;
            bar.r = 0;
            bar.g = 0xFF;
            bar.b = 0x80;
            bar.mode = D_80151688[i];
            func_80027408(&bar);
            break;
        case 2:
            D_800F9F28[i] &= 0xFF9CC7FC;
            if (!(D_800F1998 & 0xF) || !(D_800F9F28[i] & (1 << D_800F32E4[i]))) {
                if (!D_800F9F28[i])
                    break;
                do
                    D_800F32E4[i] = (D_800F32E4[i] + 1) % 27;
                while (!(D_800F9F28[i] & (1 << D_800F32E4[i])));
            }
            if (D_800F9F28[i])
                func_80026F44(0x66, i * 16 + 8, D_800F3184[D_800F32E4[i]], 3);
            break;
        }
    }
    func_80028CA0(6, 3, 0x80, 0x10, 0x1A, 5, 1, 0);
    switch (D_8016208C) {
    case 0:
        func_80028CA0(0x7F, 3, 0x50, 0, 0x10, 5, 1, 0);
        break;
    case 1:
        func_80028CA0(0x7F, 3, 0x60, 0, 0x10, 5, 1, 0);
        break;
    case 2:
        func_80028CA0(0x62, 3, 0x80, 0x18, 0x20, 5, 1, 0);
        break;
    }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_menu", battle_draw_restore_window);
#endif

#ifdef NON_MATCHING
/* Only the y+6 fold (see 3). */
void battle_draw_list9(void)
{
    ScrollBar unused;
    short i, n;
    int y;
    int step;
    unsigned char (*list)[6] = ((unsigned char (*)[16][6])D_80166F78)[D_80158CFC];
    MenuCursor *c;

    c = &D_800F90B4[0][(30) + 1];
    step = c->scroll_step;
    VIEW_ARGS(func_80026B5C, void (*)(int))(9);
    y = step * 4;
    n = y ? 4 : 3;
    for (i = 0; i < n; i++)
        func_80026F44(8, y + (i * 16 + 6), kind_text(9, list[c->top + i][0], 8), 7);
    func_80026A34(0, 1, 0x3E, 0);
    VIEW(battle_window_clip, void (*)(int))(0x13);
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_menu", battle_draw_list9);
#endif

void battle_slots_reset(void)
{
    int i;
    unsigned char *p;

    for (i = 2, p = &D_800F33A0[2]; i >= 0; i--)
        *p-- = 0;
    D_800F5760 = 10;
    D_800F33AA = 0;
    D_800F5764 = 2;
}

int battle_slots_state(void)
{
    if (!D_800F33A0[0])
        return 0;
    if (D_800F33AA == 3)
        return 2;
    return 1;
}

#ifdef NON_MATCHING
/* Game keeps &D_800F576C, &D_800F5770, &D_800F338C in registers; jump-table and loop layout. */
void battle_limit_slots(void)
{
    PrimPtr *next;
    unsigned char *sym;
    int i, j, step, top, y, u, v, k, tp_x, tp_y;

    VIEW(func_80028930, void (*)(int, int, int, int))(0x6C, 3, 0x60, 0x32);
    for (i = 0; i < 3; i++) {
        if (!D_800F33A0[i]) {
            D_800F338C[i]++;
            continue;
        }
        if (D_800F338C[i] & (D_800F33AC[D_800F5764] - 1)) {
            D_800F338C[i]++;
            continue;
        }
        switch (i) {
        case 1:
            if (D_800F5768 && D_800F576C[0] != D_800F576C[1] && D_800F5770[0]) {
                D_800F5770[0]--;
                D_800F338C[1]++;
            }
            break;
        case 2:
            if (D_800F5768) {
                if (D_800F576C[1] != D_800F576C[2] && D_800F5770[1]) {
                    D_800F5770[1]--;
                    D_800F338C[2]++;
                }
            } else if (D_800F576C[0] == D_800F576C[1] && D_800F576C[0] == D_800F576C[2]) {
                D_800F338C[2]++;
            }
            break;
        }
    }
    switch (D_800F38A1) {
    case 0:
        tp_x = 0x140;
        tp_y = 0;
        break;
    case 1:
        tp_x = 0x140;
        tp_y = 0x100;
        break;
    case 2:
        tp_x = 0x180;
        tp_y = 0x100;
        break;
    }
    for (i = 0; i < 3; i++) {
        next = &prim_next;
        step = 48 / D_800F33AC[D_800F5764];
        top = (D_800F338C[i] >> (D_800F5764 + 1)) & 0xF;
        y = step * (D_800F338C[i] & (D_800F33AC[D_800F5764] - 1));
        for (j = 0; j < 3; j++, y += 0x30) {
            sym = &D_800F332C[i][(j - top) & 0xF];
            u = D_800F335C[i][*sym][0];
            v = D_800F335C[i][*sym][1];
            SetPolyFT4(next->ft4);
            func_80046870(next->ft4, 1);
            prim_next.ft4->x0 = i * 32 + 0x6C;
            prim_next.ft4->y0 = y - 0x2C;
            prim_next.ft4->x1 = i * 32 + 0x8C;
            prim_next.ft4->y1 = y - 0x2C;
            prim_next.ft4->x2 = i * 32 + 0x6C;
            prim_next.ft4->y2 = y + 4;
            prim_next.ft4->x3 = i * 32 + 0x8C;
            prim_next.ft4->y3 = y + 4;
            prim_next.ft4->u0 = u;
            prim_next.ft4->v0 = v;
            prim_next.ft4->u1 = u + 0x20;
            prim_next.ft4->v1 = v;
            prim_next.ft4->u2 = u;
            prim_next.ft4->v2 = v + 0x30;
            prim_next.ft4->u3 = u + 0x20;
            prim_next.ft4->v3 = v + 0x30;
            prim_next.ft4->clut = GetClut(0x10, *sym ? 0x1E2 : 0x1E1);
            prim_next.ft4->tpage = GetTPage(0, 2, tp_x, tp_y);
            AddPrim(prim_ot, next->ft4);
            next->ft4++;
        }
    }
    if (D_800F5760)
        D_800F5760--;
    if ((D_80062D7C & 0x20) && !D_800F5760 && !D_80062D99) {
        switch (D_800F33AA) {
        case 1:
            if (D_800F5768)
                D_800F5770[0] = 4;
            break;
        case 2:
            if (D_800F5768)
                D_800F5770[1] = 4;
            break;
        }
        if (!D_800F33AA) {
            D_800F5768 = 0;
            switch (D_800F576C[0]) {
            case 0:
                if (!(*&D_8009D264.time & 0x3F))
                    D_800F5768 = 1;
                break;
            case 1:
            case 5:
                if (!(*&D_8009D264.time & 1))
                    D_800F5768 = 1;
                break;
            case 3:
                if (!(*&D_8009D264.time & 3))
                    D_800F5768 = 1;
                break;
            case 2:
            case 4:
                D_800F5768 = 1;
                break;
            }
        }
        D_800F33A0[D_800F33AA] = 1;
        if (D_800F33AA < 4) {
            if (D_800F33AA == 2)
                VIEW(battle_sound_2b, void (*)(int))(0x1E3);
            D_800F33AA++;
        }
    }
    for (i = 0; i < 3; i++) {
        k = D_800F338C[i] & (D_800F33AC[D_800F5764] - 1);
        k = ((D_800F338C[i] >> (D_800F5764 + 1)) & 0xF) + (k != 0);
        D_800F576C[i] = D_800F332C[i][(1 - k) & 0xF];
    }
    VIEW(battle_window_clip, void (*)(int))(0x1A);
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_menu", battle_limit_slots);
#endif

void battle_slots_read(void)
{
    int i, one;
    unsigned char *row;
    short *pos;

    for (i = 0, one = 1, row = D_800F332C[0], pos = D_800F338C; i < 3; i++, row += 16, pos++)
        scene.dice[i] = row[(one - ((*pos >> (D_800F5764 + 1)) & 0xF)) & 0xF];
}

void battle_slots_init(void)
{
    int i, n;
    unsigned char *p;
    unsigned short *bits;

    for (i = 6, p = &D_800F33A0[6]; i >= 0; i--)
        *p-- = 0;
    D_800F5760 = 10;
    D_800F5764 = 2;
    D_800F33AA = 0;
    switch (D_8009C84E) {
    case 1:
        n = 3;
        break;
    case 2:
        n = 6;
        break;
    case 3:
        n = 9;
        break;
    case 4:
        n = 10;
        break;
    }
    D_800F5774 = 0;
    for (i = 0; i < n; i++) {
        bits = &D_8009C862;
        if ((*bits >> i) & 1) {
            D_80163B70[D_800F5774] = i;
            D_800F5774++;
        }
    }
}

int battle_slots_state_n(void)
{
    if (!D_800F33A0[0])
        return 0;
    if (D_800F33AA == D_800F5774)
        return 2;
    return 1;
}

#ifdef NON_MATCHING
/* Inner loop: game hoists (short)x and doesn't strength-reduce j*16; case order. */
void battle_draw_slot_reels(void)
{
    int i, j, x, left;
    short u;

    left = 0xA0 - D_800F5774 * 16;
    VIEW(func_80028930, void (*)(int, int, int, int))(left, 3, D_800F5774 * 32, 0x32);
    for (i = 0, x = left; i < D_800F5774; i++, x += 0x20) {
        for (j = 0; j < 5; j++) {
            switch (D_800F33B0[D_80163B70[i]][(j - D_800F338C[i] / 4) & 0xF]) {
            case 2:
                u = 0xA0;
                break;
            case 1:
                u = 0xC0;
                break;
            case 0:
                u = 0xE0;
                break;
            }
            func_80028CA0(x, j * 16 + ((D_800F338C[i] & 3) - 3) * 4, u, 0x40, 0x20, 0x10, 0xB, 0);
        }
    }
    func_80026A34(0, 1, 0x5F, 0);
    VIEW(battle_window_clip, void (*)(int))(0x1B);
    for (i = 0; i < D_800F5774; i++) {
        if (!D_800F33A0[i])
            D_800F338C[i]++;
        else if (D_800F338C[i] & 3)
            D_800F338C[i]++;
    }
    if (D_800F5760)
        D_800F5760--;
    if ((D_80062D7C & 0x20) && !D_800F5760 && !D_80062D99) {
        D_800F33A0[D_800F33AA] = 1;
        if (D_800F33AA < D_800F5774 && ++D_800F33AA == D_800F5774)
            VIEW(battle_sound_2b, void (*)(int))(0x1E3);
    }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_menu", battle_draw_slot_reels);
#endif

void battle_slots_read_n(void)
{
    int i;

    for (i = 0; i < D_800F5774; i++)
        scene.x16C[i] = D_800F33B0[D_80163B70[i]][(2 - D_800F338C[i] / 4) & 0xF];
}

void battle_slots_stop_start(void)
{
    D_800F3468 = 0;
    D_800F5760 = 10;
}

void battle_cait_load_reel(void)
{
    int *table = (int *)0x801B0000; /* in the module read there */
    int i;

    for (i = 0; i < 3; i++)
        D_800F5778[D_80163604 * 3 + i] = table[D_80163600 * 21 + i * 7 + D_80163604];
}

int battle_cait_reel_stopped(void)
{
    return D_800F381C[D_80163604];
}

int battle_abs(int x)
{
    if (x < 0)
        x = -x;
    return x;
}

#ifdef NON_MATCHING
/* Frame size and spills; j*32 strength-reduced in ours; (j-(pos/8+1)) reassociated. Game passes a RECT by value to
 * func_80026A34 here (cast in the C). */
void battle_cait_slots(void)
{
    RECT r;
    PrimPtr *next;
    int i, j, n, x0, pos, k, sym, u, v, y, gil;
    unsigned char *text;

    switch (D_800F57D4) {
    case 0:
        D_8009D2FC = D_80163604 + 1;
        func_80026F44(16, 8, D_800F346C, 7);
        func_80026F44(0x2E, 0x1C, D_800F3478, 7);
        gil = D_8009D2F8 + (D_8009D2F9 << 8) + (D_8009D2FA << 16) + (D_8009D2FB << 24);
        func_80026F44(0xB0, 0xC, D_800F3490, 5);
        func_80028E00(0xF0, 0x1C, gil, 10, 7);
        break;
    case 1:
        n = D_80163604 + 1;
        x0 = 0xA0 - n * 16;
        VIEW(func_80028930, void (*)(int, int, int, int))(x0, 3, n * 32, 0x32);
        for (i = 0; i < n; i++) {
            for (j = 0; j < 4; j++) {
                next = &prim_next;
                pos = D_800F3808[i];
                k = battle_abs((j - (pos / 8 + 1)) % 3);
                sym = D_800F5778[i * 3 + k] >> 24;
                u = sym % 5 * 32;
                v = sym / 5 * 32;
                y = j * 32 + ((D_800F3808[i] & 7) * 4 - 0x34);
                SetSprt(next->sprt);
                func_80046870(next->sprt, 1);
                prim_next.sprt->x0 = x0 + i * 32;
                prim_next.sprt->y0 = y;
                prim_next.sprt->u0 = u;
                prim_next.sprt->v0 = v;
                prim_next.sprt->w = 0x20;
                prim_next.sprt->h = 0x20;
                prim_next.sprt->clut = GetClut(0x120, D_800F3450[sym] + 0x1E0);
                AddPrim(prim_ot, next->sprt++);
            }
        }
        setRECT(&r, 0, 0, 0x100, 0x100);
        /* The game passes the texture window by value here. */
        ((void (*)(int, int, int, RECT))func_80026A34)(0, 1, 0x58, r);
        VIEW(battle_window_clip, void (*)(int))(0x1C);
        for (i = 0; i < n; i++) {
            if (!D_800F381C[i])
                D_800F3808[i]++;
            else if (D_800F3808[i] & 7)
                D_800F3808[i]++;
        }
        if (D_800F5760)
            D_800F5760--;
        if ((D_80062D7C & 0x20) && !D_800F5760 && !D_80062D99) {
            D_800F381C[D_80163604] = 1;
            VIEW(battle_sound_2b, void (*)(int))(0x1E3);
        }
        break;
    case 2:
        text = D_800F34A6;
        func_80026F44(0xA0 - func_80026B70(text) / 2, 0x16, text, D_800F1998 & 7);
        break;
    case 3:
        func_80026F44(0x89, 0x1C, D_800F34E8[0], 7);
        k = battle_abs((1 - D_800F3808[D_80163604] / 8) % 3);
        func_80026F44(0x55, 0xC, D_800F34E8[(D_800F5778[D_80163604 * 3 + k] >> 24) + 1], D_800F1998 & 7);
        break;
    case 5:
        text = D_800F34BC;
        func_80026F44(0xA0 - func_80026B70(text) / 2, 0xC, text, D_800F1998 & 7);
        break;
    }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_menu", battle_cait_slots);
#endif

int battle_last_member_id(void)
{
    int i, id;

    for (i = 0; i < 3; i++)
        if (D_8009CBDC[i] != 0xFF)
            id = D_8009CBDC[i];
    return id;
}

int battle_last_member_slot(void)
{
    int i, last;

    for (i = 0; i < 3; i++)
        if (D_8009CBDC[i] != 0xFF)
            last = i;
    return last;
}

int battle_materia_kind_is(int kind, int x)
{
    int ret = 0;

    switch (kind) {
    case 0:
        if (x == 4)
            ret = 1;
        break;
    case 1:
        if (x == 10)
            ret = 1;
        break;
    case 2:
        if (x == 5)
            ret = 1;
        break;
    case 3:
        if (x == 9)
            ret = 1;
        break;
    case 4:
        if (x == 8)
            ret = 1;
        break;
    case 5:
        ret = 1;
        break;
    }
    return ret;
}

void battle_remove_materia_kind(int character, int kind)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (D_8009C738[character].weapon_materia[i] != -1
            && battle_materia_kind_is(kind, VIEW(func_8002603C, int (*)(int))(D_8009C738[character].weapon_materia[i])))
            D_8009C738[character].weapon_materia[i] = -1;
        if (D_8009C738[character].armor_materia[i] != -1
            && battle_materia_kind_is(kind, VIEW(func_8002603C, int (*)(int))(D_8009C738[character].armor_materia[i])))
            D_8009C738[character].armor_materia[i] = -1;
    }
}

#ifdef NON_MATCHING
/* Game keeps &D_8009D2F8 in s1 (byte-wise int); register allocation follows from that. */
void battle_cait_payout(void)
{
    unsigned char *won = &D_8009D2F8;
    int last = D_80163604 - 1;
    short *pos = &D_800F3808[last];
    int total, sym, character, place, i;

    total = won[0] + (won[1] << 8) + (won[2] << 16) + (won[3] << 24);
    total += D_800F5778[last * 3 + battle_abs((1 - *pos / 8) % 3)] & 0xFFFFFF;
    won[1] = total >> 8;
    won[2] = total >> 16;
    won[0] = total;
    won[3] = total >> 24;
    sym = (signed char)(D_800F5778[last * 3 + battle_abs((1 - *pos / 8) % 3)] >> 24);
    character = battle_last_member_id();
    place = battle_last_member_slot();
    D_800F9DA0 = 0;
    switch (sym) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        battle_remove_materia_kind(character, sym);
        D_800F90B4[place][0].col = 0;
        D_800F90B4[place][0].row = 0;
        break;
    case 6:
        D_8009C738[character].accessory = 0xFF;
        break;
    case 10:
        D_8009C738[character].stats[4] /= 2;
        break;
    case 15:
        D_8009C738[character].hp -= func_80023788(*&D_8009D264.time) * 30;
        break;
    case 16:
        D_8009C738[character].level -= 5;
        break;
    case 17:
        D_8009C738[character].level -= 10;
        break;
    case 18:
        D_8009C738[character].base_hp /= 2;
        break;
    case 19:
        D_8009C738[character].base_mp /= 2;
        break;
    case 20:
        D_8009C738[character].base_hp /= 2;
        D_8009C738[character].base_mp /= 2;
        break;
    case 21:
        D_8009C738[character].mp = 0;
        break;
    case 23:
        D_800F9DA0 |= 0x10;
        break;
    case 12:
        D_800F9DA0 |= 2;
        break;
    case 13:
        D_800F9DA0 |= 4;
        break;
    case 14:
        D_800F9DA0 |= 8;
        break;
    }
    if (D_8009C738[character].level > 100 || !D_8009C738[character].level)
        D_8009C738[character].level = 1;
    if (D_8009C738[character].hp >= 10000 || !D_8009C738[character].hp)
        D_8009C738[character].hp = 1;
    func_80020058(place);
    member_update(place);
    for (i = 0; i < D_80163604; i++) {
        switch ((signed char)(D_800F5778[i * 3 + battle_abs((1 - D_800F3808[i] / 8) % 3)] >> 24)) {
        case 7:
            D_800F9DA0 |= 0x20;
            break;
        case 8:
            members[place].stats[1] /= 2;
            break;
        case 9:
            members[place].stats[0] /= 2;
            break;
        case 11:
            members[place].weapon.hit /= 2;
            break;
        }
    }
    D_801516A4[place] = members[place].hp << 8;
    D_801516CC[place] = members[place].mp << 8;
    D_800F90B4[place][0].col = 0;
    D_800F90B4[place][0].row = 0;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_menu", battle_cait_payout);
#endif

int battle_slot_title_width(void)
{
    return func_80026B70(D_800F384A);
}

void battle_draw_slot_titles(void)
{
    func_80026F44(16, 8, D_800F3828[0], 7);
    func_80026F44(0x2C, 0x1C, D_800F3828[1], 7);
    func_80026F44(battle_slot_title_width() + 0x4C, 0x1C, D_800F3828[2], 7);
}

void battle_target_mask_by_kind(void)
{
    switch (D_800F38A5) {
    case 0:
        D_801516F8 = scene.uncovered;
        break;
    case 1:
        D_801516F8 = scene.active2;
        break;
    }
}

#ifdef NON_MATCHING
/* Case 2's `mask & 0xFFF0` uses the raw load, not the zero-extended copy. */
void battle_target_next(int mode)
{
    unsigned short mask = D_801516F8;
    int i;

    if (!mask)
        return;
    switch (mode & 3) {
    case 0:
        if (D_800F38A7 < 4 && (mask & 0xF)) {
        party:
            for (i = 0; i < 20; i++) {
                D_800F38A7 = (D_800F38A7 + 1) & 3;
                if ((D_801516F8 >> D_800F38A7) & 1)
                    break;
            }
        } else {
            for (i = 0; i < 20; i++) {
                if (++D_800F38A7 >= 12)
                    D_800F38A7 = 4;
                if ((D_801516F8 >> D_800F38A7) & 1)
                    break;
            }
            if (!((D_801516F8 >> D_800F38A7) & 1))
                goto party;
        }
        break;
    case 1:
        if (mask & 0xF) {
            for (i = 0; i < 20; i++) {
                D_800F38A7 = (D_800F38A7 + 1) & 3;
                if ((mask >> D_800F38A7) & 1)
                    break;
            }
        }
        break;
    case 2:
        if (mask & 0xFFF0) {
            for (i = 0; i < 20; i++) {
                if (++D_800F38A7 >= 12)
                    D_800F38A7 = 4;
                if ((mask >> D_800F38A7) & 1)
                    break;
            }
        }
        break;
    }
    D_800F38A9 = D_800F38A8 = D_800F38A7;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_menu", battle_target_next);
#endif

int battle_target_group(void)
{
    int i;
    int bit = (1 << D_800F38A7) & D_801516F8;

    for (i = 0; i < 3; i++)
        if (bit & scene.sides[i])
            return i;
    /* None: the game falls off the end with the loop's last test, 0, in $v0. */
#ifdef NON_MATCHING
    return 0;
#endif
    FALL_OFF;
}

void battle_target_start(void)
{
    int r = VIEW(battle_window_state, short (*)(int))(1);
    unsigned short b;

    battle_target_mask_by_kind();
    b = D_800F38A2;
    if (b & 4) {
        if (!(b & 0x40)) {
            if (r == 2) {
                if (b & 2) {
                    D_800F38A6 = 2;
                    D_800F38A7 = 4;
                } else {
                    D_800F38A6 = 1;
                    D_800F38A7 = D_800F38A0;
                }
            } else if (b & 2) {
                D_800F38A6 = 1;
                D_800F38A7 = 0;
            } else {
                D_800F38A6 = 2;
                D_800F38A7 = 4;
            }
            D_80151698 = battle_target_group();
            D_800F38A6 |= 4;
        } else {
            D_800F38A6 = 4;
        }
    } else if (b & 2) {
        if (r == 2) {
            if (b & 0x10)
                D_800F38A6 = 2;
            else
                D_800F38A6 = 0;
            D_800F38A7 = 4;
        } else {
            if (b & 0x10)
                D_800F38A6 = 1;
            else
                D_800F38A6 = 0;
            D_800F38A7 = 0;
        }
    } else if (r == 2) {
        if (b & 0x10)
            D_800F38A6 = 1;
        else
            D_800F38A6 = 0;
        D_800F38A7 = D_800F38A0;
    } else {
        if (b & 0x10)
            D_800F38A6 = 2;
        else
            D_800F38A6 = 0;
        D_800F38A7 = D_80158CFC;
    }
    if (!((D_801516F8 >> D_800F38A7) & 1)) {
        battle_target_next(D_800F38A6);
        D_80151698 = battle_target_group();
    }
    D_800F38A9 = D_800F38A8 = D_800F38A7;
}

short battle_target_nearest(short from, short side, short dir)
{
    short ids[12], xs[12], ys[12];
    short n = 0, i, ok, best, found;
    short fx = D_801516FC[from].x0, fy = D_801516FC[from].y0;
    short x, y, d;

    for (i = 0; i < 12; i++) {
        if (i == from)
            continue;
        if (side == 1 && i >= 3)
            continue;
        if (side == 2 && i < 3)
            continue;
        if (!((D_801516F8 >> i) & 1))
            continue;
        x = D_801516FC[i].x0;
        y = D_801516FC[i].y0;
        switch (dir) {
        case 0:
            ok = abs(fx - x) <= abs(fy - y) && fy >= y;
            break;
        case 4:
            ok = abs(fx - x) <= abs(fy - y) && y >= fy;
            break;
        case 2:
            ok = abs(fx - x) >= abs(fy - y) && x >= fx;
            break;
        case 6:
            ok = abs(fx - x) >= abs(fy - y) && fx >= x;
            break;
        case 1:
            ok = fy >= y && x >= fx;
            break;
        case 7:
            ok = fy >= y && fx >= x;
            break;
        case 3:
            ok = y >= fy && x >= fx;
            break;
        case 5:
            ok = y >= fy && fx >= x;
            break;
        }
        if (ok) {
            ids[n] = i;
            xs[n] = x;
            ys[n] = y;
            n++;
        }
    }
    if (!n)
        return from;
    best = 0x7D00;
    for (i = 0; i < n; i++) {
        d = (abs(fx - xs[i]) + abs(fy - ys[i])) >> 1;
        if (d < best) {
            best = d;
            found = ids[i];
        }
    }
    return found;
}

#ifdef NON_MATCHING
/* Layout of the shared group tails (game's jumps); first D_80062D7E load CSE'd in ours. The KB's "L1+R1 tries to
 * run" isn't this function: here 0xC switches one/all. */
void battle_target_input(void)
{
    int dpad = D_80062D7E >> 12;
    unsigned short mask;
    short dir;
    int i;

    switch (D_800F38A6) {
    case 5:
        if (!(D_80062D7E & 0xA000))
            break;
        VIEW(battle_sound_30_now, void (*)(int))(1);
        switch (D_80163626) {
        case 3:
        case 5:
        case 6:
        case 7:
            if (D_800F38A2 & 0x10) {
                if (!(D_800F38A2 & 1))
                    break;
                if (!D_80151698)
                    goto group2;
                goto group0;
            }
            if (!(D_800F38A2 & 1))
                break;
            if (D_80062D7E & 0x2000) {
                if (!D_80151698)
                    goto group2;
                if (D_801516F8 & scene.sides[1]) {
                    D_800F38A6 = 6;
                    D_80151698 = 1;
                }
            } else if (D_80062D7E & 0x8000) {
                if (D_80151698)
                    goto group0;
                if (D_801516F8 & scene.sides[1]) {
                    D_80151698 = 1;
                    D_800F38A6 = 6;
                }
            }
            break;
        case 4:
            if (D_800F38A2 & 0x10)
                break;
            if (!(D_800F38A2 & 1))
                break;
            if (D_80062D7E & 0x8000) {
                if (D_801516F8 & scene.sides[0]) {
                    D_800F38A6 = 6;
                    D_80151698 = 0;
                }
            } else if (D_80062D7E & 0x2000) {
                if (D_801516F8 & scene.sides[2]) {
                    D_800F38A6 = 6;
                    D_80151698 = 2;
                }
            }
            break;
        default:
            if (D_800F38A2 & 0x10)
                break;
            if (D_800F38A2 & 1)
                D_800F38A6 = 6;
            break;
        }
        break;
    case 6:
        if (!(D_80062D7E & 0xA000))
            break;
        VIEW(battle_sound_30_now, void (*)(int))(1);
        switch (D_80163626) {
        case 3:
        case 5:
        case 6:
        case 7:
            if (D_800F38A2 & 0x10)
                break;
            if (!(D_800F38A2 & 1))
                break;
            if (D_80062D7E & 0x2000) {
                if (D_801516F8 & scene.sides[0]) {
                    D_800F38A6 = 5;
                    D_80151698 = 0;
                }
            } else if (D_80062D7E & 0x8000) {
                if (D_801516F8 & scene.sides[2]) {
                    D_800F38A6 = 5;
                    D_80151698 = 2;
                }
            }
            break;
        case 4:
            if (D_800F38A2 & 0x10) {
                if (!(D_800F38A2 & 1))
                    break;
                if (D_80151698)
                    goto group0;
                goto group2;
            }
            if (!(D_800F38A2 & 1))
                break;
            if (D_80062D7E & 0x8000) {
                if (!D_80151698)
                    goto group2;
                if (D_801516F8 & scene.sides[1]) {
                    D_80151698 = 1;
                    D_800F38A6 = 5;
                }
            } else if (D_80062D7E & 0x2000) {
                if (D_80151698)
                    goto group0;
                if (D_801516F8 & scene.sides[1]) {
                    D_80151698 = 1;
                    D_800F38A6 = 5;
                }
            }
            break;
        default:
            if (D_800F38A2 & 0x10)
                break;
            if (D_800F38A2 & 1)
                D_800F38A6 = 5;
            break;
        }
        break;
    group2:
        if (D_801516F8 & scene.sides[2])
            D_80151698 = 2;
        break;
    group0:
        if (D_801516F8 & scene.sides[0])
            D_80151698 = 0;
        break;
    }
    switch (D_800F38A6) {
    case 0:
    case 1:
    case 2:
        if (!((D_801516F8 >> D_800F38A7) & 1)) {
            battle_target_next(D_800F38A6);
        } else if (dpad) {
            VIEW(battle_sound_30_now, void (*)(int))(1);
            switch (dpad) {
            case 1:
                dir = 0;
                break;
            case 4:
                dir = 4;
                break;
            case 2:
                dir = 2;
                break;
            case 8:
                dir = 6;
                break;
            case 3:
                dir = 1;
                break;
            case 9:
                dir = 7;
                break;
            case 6:
                dir = 3;
                break;
            case 12:
                dir = 5;
                break;
            }
            if (D_800F38A2 & 1)
                D_800F38A7 = battle_target_nearest(D_800F38A7, D_800F38A6, dir);
        }
        D_800F38A9 = D_800F38A7;
        break;
    case 4:
        mask = D_801516F8;
        if (!mask)
            break;
        for (i = 0; i < 20; i++) {
            D_800F38A8 = (D_800F38A8 + 1) % 12;
            if ((mask >> D_800F38A8) & 1)
                break;
        }
        D_800F38A9 = D_800F38A8;
        battle_target_group();
        break;
    case 5:
        mask = D_801516F8;
        if (D_80163626 < 8 && D_80163626 >= 3)
            mask &= scene.sides[D_80151698];
        if (!(mask & 0xF))
            break;
        for (i = 0; i < 20; i++) {
            D_800F38A8 = (D_800F38A8 + 1) & 3;
            if ((mask >> D_800F38A8) & 1)
                break;
        }
        D_800F38A9 = D_800F38A8;
        battle_target_group();
        break;
    case 6:
        mask = D_801516F8;
        if (D_80163626 < 8 && D_80163626 >= 3)
            mask &= scene.sides[D_80151698];
        if (!(mask & 0xFFF0))
            break;
        for (i = 0; i < 20; i++) {
            if (++D_800F38A8 >= 12)
                D_800F38A8 = 4;
            if ((mask >> D_800F38A8) & 1)
                break;
        }
        D_800F38A9 = D_800F38A8;
        battle_target_group();
        break;
    }
    if ((D_80062D7E & 0xC) && (D_800F38A2 & 8) && (D_800F38A2 & 1) && !(D_800F38A2 & 0x40)) {
        VIEW(battle_sound_30_now, void (*)(int))(1);
        if (D_800F38A6 & 4) {
            D_800F38A6 &= ~4;
            if (!(D_800F38A2 & 0x10))
                D_800F38A6 = 0;
        } else {
            D_800F38A6 |= 4;
            if (D_800F38A6 == 4)
                D_800F38A6 = D_800F38A9 < 4 ? 5 : 6;
            D_80151698 = battle_target_group();
        }
    }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle_menu", battle_target_input);
#endif

