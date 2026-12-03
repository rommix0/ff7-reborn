/* MAGIC/TIFA.BIN, Tifa's limit breaks: 0x801B0000-0x801BCF88 (a switch table, then the code), then its texture,
 * models and sprites; past the file the packet buffers, the sparks, the trails and their places. GCC 2.6.3,
 * ASPSX 2.21, -G0, divides checked (--expand-div). */

#include "magic.h"

/* Runs calls on a stack at the top of the scratchpad, as the game does for its heavier per-frame work. */
#ifdef NATIVE
#define SetSpadStack(addr)
#define ResetSpadStack()
#else
#define SetSpadStack(addr)                                                                                             \
    __asm__ volatile("move $8, %0\nsw $29, 0($8)\naddiu $8, $8, -4\nmove $29, $8" : : "r"(addr) : "$8", "memory")
#define ResetSpadStack() __asm__ volatile("addiu $sp, $sp, 4\nlw $sp, 0($sp)" : : : "memory")
#endif

/* libgte's inline macros as this file has them: straight from pointers' registers, single GTE moves and commands;
 * the NATIVE forms run them on the PC's GTE. */
#undef gte_ldv0
#ifdef NATIVE
unsigned int gte_read_ctrl(int reg);
#define gte_ldv0(v) (gte_write(0, ((unsigned int *)(v))[0]), gte_write(1, ((unsigned int *)(v))[1]))
#define gte_ldv3(a, b, c)                                                                                              \
    (gte_ldv0(a), gte_write(2, ((unsigned int *)(b))[0]), gte_write(3, ((unsigned int *)(b))[1]),                      \
     gte_write(4, ((unsigned int *)(c))[0]), gte_write(5, ((unsigned int *)(c))[1]))
#define gte_rtpt() gte_cmd(0x280030)
#define gte_rtps() gte_cmd(0x180001)
#define gte_nclip() gte_cmd(0x1400006)
#define gte_avsz3() gte_cmd(0x158002D)
#define gte_avsz4() gte_cmd(0x168002E)
#define gte_dpcs() gte_cmd(0x780010)
#define gte_dpct() gte_cmd(0xF8002A)
#define gte_stopz(p) (*(int *)(p) = gte_read(24))
#define gte_stotz(p) (*(int *)(p) = gte_read(7))
#define gte_stszotz(p) (*(int *)(p) = (int)gte_read(19) >> 2)
#define gte_stsxy(p) (*(int *)(p) = gte_read(14))
#define gte_stsxy3(a, b, c) (*(int *)(a) = gte_read(12), *(int *)(b) = gte_read(13), *(int *)(c) = gte_read(14))
#define gte_ldrgb(p) gte_write(6, *(unsigned int *)(p))
#define gte_ldrgb3(a, b, c)                                                                                            \
    (gte_write(20, *(unsigned int *)(a)), gte_write(21, *(unsigned int *)(b)), gte_write(22, *(unsigned int *)(c)),    \
     gte_write(6, *(unsigned int *)(c)))
#define gte_lddp(v) gte_write(8, (v))
#define gte_strgb(p) (*(unsigned int *)(p) = gte_read(22))
#define gte_strgb3(a, b, c)                                                                                            \
    (*(unsigned int *)(a) = gte_read(20), *(unsigned int *)(b) = gte_read(21), *(unsigned int *)(c) = gte_read(22))
#define gte_stflg(p) (*(int *)(p) = gte_read_ctrl(31))
#define gte_SetFarColor(r, g, b) (gte_write_ctrl(21, (r) << 4), gte_write_ctrl(22, (g) << 4), gte_write_ctrl(23, (b) << 4))
#else
#define gte_ldv0(v) __asm__ volatile("lwc2 $0, 0(%0)\nlwc2 $1, 4(%0)" : : "r"(v))
#define gte_ldv3(a, b, c)                                                                                              \
    __asm__ volatile("lwc2 $0, 0(%0)\nlwc2 $1, 4(%0)\nlwc2 $2, 0(%1)\nlwc2 $3, 4(%1)\nlwc2 $4, 0(%2)\nlwc2 $5, 4(%2)" \
                     :                                                                                                 \
                     : "r"(a), "r"(b), "r"(c))
#define gte_rtpt() __asm__ volatile("nop\nnop\n.word 0x4A280030")
#define gte_rtps() __asm__ volatile("nop\nnop\n.word 0x4A180001")
#define gte_nclip() __asm__ volatile("nop\nnop\n.word 0x4B400006")
#define gte_avsz3() __asm__ volatile("nop\nnop\n.word 0x4B58002D")
#define gte_avsz4() __asm__ volatile("nop\nnop\n.word 0x4B68002E")
#define gte_dpcs() __asm__ volatile("nop\nnop\n.word 0x4A780010")
#define gte_dpct() __asm__ volatile("nop\nnop\n.word 0x4AF8002A")
#define gte_stopz(p) __asm__ volatile("swc2 $24, 0(%0)" : : "r"(p) : "memory")
#define gte_stotz(p) __asm__ volatile("swc2 $7, 0(%0)" : : "r"(p) : "memory")
#define gte_stszotz(p)                                                                                                 \
    __asm__ volatile("mfc2 $12, $19\nnop\nsra $12, $12, 2\nsw $12, 0(%0)" : : "r"(p) : "$12", "memory")
#define gte_stsxy(p) __asm__ volatile("swc2 $14, 0(%0)" : : "r"(p) : "memory")
#define gte_stsxy3(a, b, c)                                                                                            \
    __asm__ volatile("swc2 $12, 0(%0)\nswc2 $13, 0(%1)\nswc2 $14, 0(%2)" : : "r"(a), "r"(b), "r"(c) : "memory")
#define gte_ldrgb(p) __asm__ volatile("lwc2 $6, 0(%0)" : : "r"(p))
#define gte_ldrgb3(a, b, c)                                                                                            \
    __asm__ volatile("lwc2 $20, 0(%0)\nlwc2 $21, 0(%1)\nlwc2 $22, 0(%2)\nlwc2 $6, 0(%2)" : : "r"(a), "r"(b), "r"(c))
#define gte_lddp(v) __asm__ volatile("mtc2 %0, $8" : : "r"(v))
#define gte_strgb(p) __asm__ volatile("swc2 $22, 0(%0)" : : "r"(p) : "memory")
#define gte_strgb3(a, b, c)                                                                                            \
    __asm__ volatile("swc2 $20, 0(%0)\nswc2 $21, 0(%1)\nswc2 $22, 0(%2)" : : "r"(a), "r"(b), "r"(c) : "memory")
#define gte_stflg(p) __asm__ volatile("cfc2 $12, $31\nnop\nsw $12, 0(%0)" : : "r"(p) : "$12", "memory")
#define gte_SetFarColor(r, g, b)                                                                                       \
    __asm__ volatile("sll $12, %0, 4\nsll $13, %1, 4\nsll $14, %2, 4\nctc2 $12, $21\nctc2 $13, $22\nctc2 $14, $23"     \
                     :                                                                                                 \
                     : "r"(r), "r"(g), "r"(b)                                                                          \
                     : "$12", "$13", "$14")
#endif

/* libgte's colour. */
typedef struct {
    unsigned char r, g, b, cd;
} CVECTOR;

/* libgpu's two-colour line. */
typedef struct {
    unsigned int tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char r1, g1, b1, p1;
    short x1, y1;
} LINE_G2;

/* libgpu's drawing-area primitive. */
typedef struct {
    unsigned int tag;
    unsigned int code[2];
} DR_AREA;

/* A flipbook as battle_draw_sprite_set draws it (BATTLE.X's). */
typedef struct {
    unsigned char *data;
    unsigned char r, g, b, code;
    unsigned short frame;
    unsigned short clut;
} BattleSpriteSet;

/* The scratchpad while a model is drawn (MORPH): the vertices (a key frame's, for the morph drawer), the part (a
 * size in bytes, the vertices, then the polygon lists), where it goes, and the drawers' work. */
typedef struct {
    void *frame;
    void *part;
    unsigned int *ot;
    int depth; /* the ordering table's, in bits */
    void *packet;
    int flags; /* 1 both faces, 2 the grey as the far colour */
    unsigned int tpage; /* the first list's page, in the high half */
    int opz; /* nclip's */
    int pad20;
    int otz;
    int pad28;
    int flag; /* the GTE's */
    unsigned int rgb;
    int pad34[6];
    SVECTOR v3; /* a quad's fourth corner */
} TifaMorph;

/* A model's polygons as the drawers read them: corners (byte offsets into the vertices), the grey (low byte) and the
 * texture's corners, the first with the CLUT; the shaded triangles' corners each carry a colour. */
typedef struct {
    unsigned short v[3];
    unsigned short shade;
    unsigned int uv0;
    unsigned short uv1, uv2;
} TifaTexTri;
typedef struct {
    unsigned short v[4];
    unsigned int uv0;
    unsigned short uv1, uv2, uv3;
    unsigned short shade;
} TifaTexQuad;
typedef struct {
    unsigned short v[3], pad;
    unsigned int c[3];
} TifaTri;

/* A trail: a ring of the last size places (points), head the next to fill, prev the last filled, prev2 the one
 * before (as lgirl's). */
typedef struct {
    int head, tail, count, size;
    int prev, prev2;
    SVECTOR *points[48];
} TifaTrail;

/* The scratchpad as the trail ribbons use it: three points put on screen at a time, and the last three. */
typedef struct {
    unsigned char pad0[0x24];
    long z, z_prev;
    long pad2C[2];
    SVECTOR off;
    SVECTOR tip; /* a ribbon's newest point */
    SVECTOR a, b;
    long pad54[8];
    long sxy[3];
    long pad80[5];
    long sxy_prev[3];
    long padA0[5];
    unsigned int far, col, out, out_prev;
    unsigned int far2, col2, out2, out2_prev;
} TifaScratch;
#define S ((TifaScratch *)0x1F800000)

/* The scratchpad as the fan and spark drawers use it: the fan's middle and rim on screen, the sparks' colours and a
 * direction. */
typedef struct {
    unsigned char pad0[0x24];
    long z;
    long pad28[3];
    SVECTOR mid;
    long pad3C[30];
    long mid_sxy, sxy, sxy_prev;
    long padC0;
    unsigned int col, col2;
    long padCC[20];
    VECTOR dir;
} TifaFan;
#define FAN ((TifaFan *)0x1F800000)

/* The scratchpad as the band drawer uses it: its outer and inner rims on screen, this point and the last. */
typedef struct {
    unsigned char pad0[0x24];
    long z;
    long pad28[36];
    long outer, outer_prev;
    long padC0[2];
    long inner, inner_prev;
} TifaBand;
#define BAND ((TifaBand *)0x1F800000)

#define DRAW ((BattleDraw *)0x1F800000)
#define MORPH ((TifaMorph *)0x1F800000)

/* A ribbon task: draws three trails (trail, +1, +2) as ribbons, shortening them from frame start. */
typedef struct {
    short state, frame;
    short pad4[10];
    short trail, start;
} TifaRibbon;

/* A limit's own task, started by the entry: the target and the limit's level. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short xC, xE;
    short x10[2];
    short target, level;
    short x18;
} TifaMove;

/* A burst, a puff or a ring: scale grows by grow (grow slowing by 1/slow); x18 and x1A the CLUT or the last frame and
 * the frame the fade starts. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short scale, grow;
    short x10, slow;
    short pad14[2];
    short x18, x1A;
} TifaPuff;

/* Sends out sparks: per_frame a frame until until, at speed, each living life frames; ends at end. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short scale, speed;
    short until, per_frame;
    short pad14[2];
    short end, life;
} TifaSparks;

/* A spark: flies, shrinking faster as it ages. */
typedef struct {
    short on, frame;
    SVECTOR pos;
    SVECTOR vel;
    short shade, size;
} TifaSpark;

/* A streak spinning round tifa_spot: a triangle from the middle, out along dir by len, across along axis by width;
 * the axis turns a little each frame. */
typedef struct {
    short state, frame;
    SVECTOR dir; /* pad: how far along the axis dir follows it */
    SVECTOR axis;
    short width, grow;
    short len, stretch;
    short end, follow;
} TifaSwirl;

void tifa_load(void);
void tifa_begin(int targets, int attacker, int limit);
int OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2);
int SquareRoot12(int a);
int SquareRoot0(int a);
int ratan2(int y, int x);
int VectorNormal(VECTOR *v0, VECTOR *v1);
void VectorNormalSS(SVECTOR *v0, SVECTOR *v1);
int rsin(int a);
int rcos(int a);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *TransposeMatrix(MATRIX *m0, MATRIX *m1);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
long RotTransPers(SVECTOR *v, long *sxy, long *p, long *flag);
long RotAverage3(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, long *sxy0, long *sxy1, long *sxy2, long *p, long *flag);
void DpqColor(CVECTOR *v0, long p, CVECTOR *v1);
void ReadGeomOffset(long *x, long *y);
void SetGeomOffset(long x, long y);
void func_80044AC0(DR_ENV *p, DRAWENV *env); /* SetDrawEnv */
void func_80044978(DR_AREA *p, RECT *r); /* SetDrawArea */
void func_800449FC(DR_OFFSET *p, short *ofs); /* SetDrawOffset */
MATRIX *battle_place_scaled(SVECTOR *pos, int scale, int dist);
POLY_FT4 *battle_draw_sprite_set(BattleSpriteSet *set, unsigned int *ot, int shift, POLY_FT4 *p);
void battle_start_sprite(SVECTOR *pos, short x, short y);
void battle_start_bone_sprites(int actor);
int battle_pan_of(SVECTOR *v);

void tifa_axis_matrix(int angle, MATRIX *m, VECTOR *axis);
void tifa_ribbon_step1(TifaScratch *s, int n, int last);
void tifa_trail_turn(TifaTrail *r, SVECTOR *places, SVECTOR *p, SVECTOR *mid, int step);
void tifa_trail_turn2(TifaTrail *r, SVECTOR *places, SVECTOR *p, SVECTOR *mid, int step);
void tifa_trail_add(TifaTrail *r, SVECTOR *p);
void tifa_fist_ribbons_task(void);

extern unsigned int *D_8016209C; /* BATTLE.X's: the model drawn into the picture */
/* BATTLE.X's fade (D_800F5B70): the stage's far colour and how far. */
typedef struct {
    unsigned char r, g, b, pad;
    short fade;
} TifaFade;
extern TifaFade D_800F5B70;
extern unsigned char tifa_burst_model[], tifa_ring_model[]; /* the burst's and the ring's models */
extern unsigned char tifa_sections[]; /* what the entry hands BATTLE.X */
extern BattleSpriteSet tifa_puff_sprites, tifa_puff2_sprites, tifa_puff3_sprites; /* the puffs' flipbooks */
extern int tifa_burst_sizes[5], tifa_burst2_sizes[5]; /* the bursts' sizes, a frame each */
extern unsigned int tifa_draw_mode0[2], tifa_draw_mode1[2]; /* drawing modes around the picture */
extern DR_ENV tifa_picture_env; /* the picture's drawing environment */
extern DR_AREA tifa_back_area; /* the area drawn back to */
extern DR_OFFSET tifa_back_offset; /* and its offset */
extern short tifa_back_xy[2];
extern TifaSpark *tifa_sparks; /* the sparks, 100 */
extern unsigned char *tifa_packets; /* the packet buffers */
extern void *tifa_packet; /* the next free packet */
extern int *tifa_flip; /* the flip task's record: ended by a word store */
extern int tifa_attacker; /* the attacker */
extern SVECTOR tifa_spot; /* what the streaks spin round */
extern int tifa_next_trail; /* the next trail */
extern TifaTrail tifa_trails[8];
extern SVECTOR tifa_trail_places[8][48]; /* the trails' places */
extern SVECTOR tifa_fan_rim_points[32], tifa_band_outer[32], tifa_band_inner[32]; /* rims: the fan's, the band's outer and inner */

/* A Dolphin Blow piece (splash drop, ring, column or dolphin): waits till frame start, then moves and fades till end. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short a, da, b, db;
    short scale, clut;
    short x18, x1A;
    short end, start;
} TifaPiece;

/* A ray of Somersault's burst: a direction, turned about its own axis. */
typedef struct {
    short state, frame;
    SVECTOR dir;
    short ax, ay, az;
    short x12;
    short x14, x16, x18, x1A, x1C, x1E;
} TifaRay;

/* A shard of Final Heaven's burst (tifa_swirl_task's): flies out along dir, turning about axis. */
typedef struct {
    short state, frame;
    SVECTOR dir; /* pad: its spin */
    short ax, ay, az, x12;
    short x14, x16, x18, x1A, x1C, x1E;
} TifaShard;

/* A Meteor Strike streak: from the target toward tifa_hold_pos, a frame each. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short size, x0E, x10, x12;
    short target, x16;
    short end;
} TifaStreak;

/* Final Heaven's glow at tifa_hands: waits 12 frames, swells, throbs, shrinks. */
typedef struct {
    short state, frame;
    short pad4[4];
    short size, grow, phase;
} TifaGlow;

/* A Final Heaven spark: a line from pos back along its way, drawn in toward tifa_hands till it gets there. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short tail, slow, speed, green;
    short pad14[2];
    short last, dist; /* the distance left, last frame's and this one's */
} TifaHeavenSpark;

/* A task drawing three trails off the attacker's bone 32 (its fist), fed till frame end, then shrinking away. */
typedef struct {
    short state, frame;
    short pad4[10];
    short trail, end;
} TifaFistTrail;

/* Final Heaven's throw: the target spins up (by spin_x, spin_z) and falls back by fall, speeding by pull; spin_z
 * then counts the landing's shake. */
typedef struct {
    short state, frame;
    short pad4[4];
    short spin_x, spin_z, fall, pull;
    short target;
} TifaThrow;

/* Final Heaven's own task: the target's place and its size from frame 68. */
typedef struct {
    short state, frame;
    SVECTOR pos;
    short size;
    short padE[3];
    short target;
} TifaHeaven;

/* A rock thrown up by Final Heaven: falls, turning, its shadow on the floor shrinking over its last 4 frames. */
typedef struct {
    short state, frame;
    SVECTOR pos; /* pad: the shadow's turn */
    short rx, vy, rz, fall;
    short scale, spin_x;
    short model, spin_z;
    short end, x1E;
} TifaRock;

/* An actor's weapon (battle_scene.c's, 0x40 bytes, D_800FA6D8). */
typedef struct {
    int anim_pos;
    void *parts[1];
    BattleNode bones[1];
    short x3C;
    unsigned char part_flags[1];
    unsigned char pad3F;
} BattleWeapon;
extern BattleWeapon D_800FA6D8[10];

MATRIX *MulMatrix2(MATRIX *m0, MATRIX *m1);
BattleHitRequest *battle_new_hit_request(int kind);
void battle_queue_tim(void *tim, short page, short x, short y);
void battle_queue_load_image(RECT *rect, void *p);
void battle_wait_flag(void);

void tifa_flip_task(void);
int tifa_turn_between(VECTOR *a, VECTOR *b, VECTOR *axis);
void *tifa_draw_morph(TifaMorph *m, int dp);
void tifa_ribbon_step(TifaScratch *s, int n, int last);
void tifa_project3(TifaScratch *s, SVECTOR *a, SVECTOR *b, SVECTOR *c);
void tifa_bone_point(MATRIX *m, SVECTOR *v, SVECTOR *out);
void tifa_draw_picture(RECT *pic, RECT *area);
void tifa_bones_height(int actor, short *lo, short *hi);
void tifa_draw_fan(TifaFan *s, int n, unsigned int col, unsigned int col2);
void tifa_fan_rim(int n, int r);
void tifa_circle(int n, int r, SVECTOR *out);
void tifa_hit_flashes(int right);
void tifa_puff_task(void);
void tifa_puff2_task(void);
void tifa_burst_task(void);
void tifa_burst2_task(void);
void tifa_band_task(void);
void tifa_ring_task(void);
void tifa_ring_slowing_task(void);
void tifa_sparks_task(void);
void tifa_swirl_task(void);
void tifa_beat_rush_task(void);
void tifa_leg_ribbons_task(void);
void tifa_somersault(void);
void tifa_waterkick_ribbon_task(void);
void tifa_waterkick(void);
void tifa_meteodrive_hold_task(void);
void tifa_meteodrive(void);
void tifa_dolphin_drop_task(void);
void tifa_dolphin_ring_task(void);
void tifa_dolphin_column_task(void);
void tifa_dolphin_task(void);
void tifa_dolphin_blow(void);
void tifa_meteor_ring_task(void);
void tifa_meteor_spin_task(void);
void tifa_meteor_streak_task(void);
void tifa_meteor_hold_task(void);
void tifa_meteor_strike_task(void);
void tifa_spark_task(void);
void tifa_final_heaven_task(void);

extern unsigned char D_800FAFDC; /* 1 while Final Heaven runs */
extern short D_800D3544, D_800D3546; /* the renderer's two counters, here debug values */
extern unsigned char tifa_dolphin_part[], tifa_meteor_spin_model[], tifa_streak_model[], tifa_meteor_ring_model[], tifa_column_model[], tifa_dolphin_ring_model[]; /* models */
extern unsigned char tifa_dome_model[], tifa_heaven_ring_model[];
extern unsigned char tifa_tim[]; /* the TIM */
extern void *tifa_dolphin_frames[13]; /* the dolphin's key frames */
extern BattleSpriteSet tifa_splash_set; /* a splash drop */
extern int tifa_splash_frames[6]; /* Dolphin Blow's splash frames */
extern int tifa_splash_heights[6]; /* and the splashes' heights */
extern VECTOR tifa_up; /* straight up */
extern unsigned char *tifa_rock_models[]; /* the rocks' models */
extern RECT tifa_burst_rect; /* the screen copied for the burst */
extern int tifa_rock_sizes[3], tifa_rock_scales[3]; /* the rocks' sizes and the scale they're drawn at */
extern unsigned short tifa_white_pixels[2]; /* two pixels */
extern RECT tifa_white_rect; /* where the pixels go in VRAM */
extern VECTOR tifa_hold_up, tifa_hold_to_attacker, tifa_hold_to_attacker_n, tifa_hold_lift, tifa_hold_lift_n;
extern int tifa_targets; /* the targets */
extern SVECTOR tifa_attacker_pos; /* the attacker's bone 1 */
extern SVECTOR tifa_hold_pos; /* the target's place, kept */
/* The held target (Meteodrive, Meteor Strike, Final Heaven): its turn and flags before, its bones' box (tifa_hold_top.vy
 * its highest, tifa_hold_bottom.vy its lowest point), its bone 0, where the hands are, the turn's axis (pad: flipped), the
 * attacker's step toward it, the actors standing on its spot (lifted with it) and their flags. */
extern SVECTOR tifa_hold_rot;
extern unsigned char tifa_hold_flags;
extern SVECTOR tifa_hold_top, tifa_hold_bottom;
extern SVECTOR tifa_target_bone;
extern SVECTOR tifa_hands;
extern SVECTOR tifa_lift;
extern short D_801F536E;
extern short tifa_step_x, tifa_step_z;
extern VECTOR tifa_hold_axis;
extern int tifa_lifted[10];
extern int tifa_lifted_count;
extern unsigned char tifa_lifted_flags[10];

/* Swaps the packet buffers each frame; ends when it's the last task running. */
void tifa_flip_task(void)
{
    tifa_packet = tifa_packets + (!D_800F8368 ? 0x9960 : 0x14960);
    if (D_80162080 < 2)
        *tifa_flip = -1;
}

void *tifa_start(int targets, int attacker)
{
    tifa_load();
    return tifa_sections;
}

/* The limits' entries: Beat Rush to Final Heaven. */
void tifa_beat_rush_entry(int targets, int attacker)
{
    tifa_begin(targets, attacker, 1);
}

void tifa_somersault_entry(int targets, int attacker)
{
    tifa_begin(targets, attacker, 2);
}

void tifa_waterkick_entry(int targets, int attacker)
{
    tifa_begin(targets, attacker, 3);
}

void tifa_meteodrive_entry(int targets, int attacker)
{
    tifa_begin(targets, attacker, 4);
}

void tifa_dolphin_blow_entry(int targets, int attacker)
{
    tifa_begin(targets, attacker, 5);
}

void tifa_meteor_strike_entry(int targets, int attacker)
{
    tifa_begin(targets, attacker, 6);
}

void tifa_final_heaven_entry(int targets, int attacker)
{
    tifa_begin(targets, attacker, 7);
}

/* The turn from a to b: their cross product, normalised into axis, and the angle between them. */
int tifa_turn_between(VECTOR *a, VECTOR *b, VECTOR *axis)
{
    VECTOR unused; /* the game's frame has room for one */
    int dot = (a->vx * b->vx + a->vy * b->vy + a->vz * b->vz) >> 12;
    int angle;

    OuterProduct12(a, b, axis);
    angle = ratan2(SquareRoot12((axis->vx * axis->vx + axis->vy * axis->vy + axis->vz * axis->vz) >> 12), dot);
    VectorNormal(axis, axis);
    return angle;
}

/* The matrix turning by angle round axis. */
#ifdef NON_MATCHING
/* Register allocation only: x and the constant 0x1000 swap t4 and t5, as in every file that has it. */
void tifa_axis_matrix(int angle, MATRIX *m, VECTOR *axis)
{
    int s = rsin(angle);
    int c = rcos(angle);
    int x = axis->vx;
    int y = axis->vy;
    int z = axis->vz;
    int xx = x * x >> 12;
    int yy = y * y >> 12;
    int zz = z * z >> 12;
    m->m[0][0] = xx + ((0x1000 - xx) * c >> 12);
    m->m[0][1] = ((x * y >> 12) * (0x1000 - c) >> 12) - (z * s >> 12);
    m->m[0][2] = ((x * z >> 12) * (0x1000 - c) >> 12) + (y * s >> 12);
    m->m[1][0] = ((x * y >> 12) * (0x1000 - c) >> 12) + (z * s >> 12);
    m->m[1][1] = yy + ((0x1000 - yy) * c >> 12);
    m->m[1][2] = ((y * z >> 12) * (0x1000 - c) >> 12) - (x * s >> 12);
    m->m[2][0] = ((x * z >> 12) * (0x1000 - c) >> 12) - (y * s >> 12);
    m->m[2][1] = ((y * z >> 12) * (0x1000 - c) >> 12) + (x * s >> 12);
    m->m[2][2] = zz + ((0x1000 - zz) * c >> 12);
}
#else
INCLUDE_ASM("asm/magic/tifa/nonmatchings/tifa", tifa_axis_matrix);
#endif

/* Moves p onto the plane through o with normal n; nothing here calls it. */
void tifa_onto_plane(SVECTOR *p, SVECTOR *o, VECTOR *n)
{
    VECTOR d;
    int dot;

    d.vx = p->vx - o->vx;
    d.vy = p->vy - o->vy;
    d.vz = p->vz - o->vz;
    dot = (n->vx * d.vx + n->vy * d.vy + n->vz * d.vz) >> 12;
    p->vx -= dot * n->vx >> 12;
    p->vy -= dot * n->vy >> 12;
    p->vz -= dot * n->vz >> 12;
}

/* How far below a, along up, the plane through b with normal n is; nothing here calls it. */
short tifa_plane_drop(SVECTOR *a, SVECTOR *b, VECTOR *n)
{
    VECTOR up;
    int da, db;

    up.vx = 0;
    up.vy = -0x1000;
    up.vz = 0;
    da = a->vx * n->vx + a->vy * n->vy + a->vz * n->vz;
    db = b->vx * n->vx + b->vy * n->vy + b->vz * n->vz;
    return (db - da) / ((up.vx * n->vx + up.vy * n->vy + up.vz * n->vz) >> 12);
}

/* Draws shaded triangles of verts, faded toward the far colour by dp (semi-transparent once it fades). */
int *tifa_draw_g3(TifaMorph *m, unsigned char *verts, int *list, int dp)
{
    TifaTri *t = (TifaTri *)(list + 1);
    int count = list[0];
    POLY_G3 *poly = m->packet;
    int shift = 14 - m->depth;
    int i;

    for (i = 0; i < count; i++, t++) {
        gte_ldv3(verts + t->v[0], verts + t->v[1], verts + t->v[2]);
        gte_rtpt();
        gte_nclip();
        gte_stopz(&m->opz);
        if (m->opz <= 0)
            continue;
        gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
        gte_avsz3();
        gte_stotz(&m->otz);
        gte_ldrgb3(&t->c[0], &t->c[1], &t->c[2]);
        gte_lddp(dp);
        gte_dpct();
        gte_strgb3(&poly->r0, &poly->r1, &poly->r2);
        setlen(poly, 6);
        poly->code = dp ? 0x32 : 0x30;
        addPrim(m->ot + (m->otz >> shift), poly);
        poly++;
    }
    m->packet = poly;
    return (int *)t;
}

/* Draws the part's shaded triangles at the key frame's vertices; its other lists are empty. */
void *tifa_draw_morph(TifaMorph *m, int dp)
{
    unsigned int *p = (unsigned int *)((unsigned char *)m->part + 4 + *(unsigned int *)m->part);
    unsigned char *verts = m->frame;

    m->tpage = *p & 0xFFFF0000;
    SetSpadStack(0x1F8003FC);
    tifa_draw_g3(m, verts, (int *)(p + 2), dp);
    ResetSpadStack();
    return m->packet;
}

/* Draws a model's textured triangles, shaded by their grey and faded toward the far colour by dp. */
unsigned short *tifa_draw_ft3(TifaMorph *m, unsigned char *verts, unsigned short *list, int dp)
{
    TifaTexTri *t = (TifaTexTri *)(list + 2);
    int count = list[0];
    POLY_FT3 *poly = m->packet;
    int shift = 14 - m->depth;
    int flags = m->flags;
    int i, grey;

    for (i = 0; i < count; i++, t++) {
        gte_ldv3(verts + t->v[0], verts + t->v[1], verts + t->v[2]);
        gte_rtpt();
        setlen(poly, 7);
        *(unsigned int *)&poly->u1 = t->uv1 | m->tpage;
        *(unsigned int *)&poly->u0 = t->uv0;
        gte_stflg(&m->flag);
        if (m->flag & 0x60000)
            continue;
        gte_nclip();
        *(unsigned short *)&poly->u2 = t->uv2;
        gte_stopz(&m->opz);
        if (m->opz <= 0 && !(flags & 1))
            continue;
        gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
        gte_avsz3();
        gte_stotz(&m->otz);
        grey = t->shade & 0xFF;
        if (flags & 2)
            gte_SetFarColor(grey, grey, grey);
        else
            m->rgb = grey << 16 | grey << 8 | grey;
        gte_ldrgb(&m->rgb);
        gte_lddp(dp);
        gte_dpcs();
        gte_strgb(&poly->r0);
        poly->code = 0x24;
        addPrim(m->ot + (m->otz >> shift), poly);
        poly++;
    }
    m->packet = poly;
    return (unsigned short *)t;
}

/* Draws a model's textured quads, as tifa_draw_ft3 its triangles. */
unsigned short *tifa_draw_ft4(TifaMorph *m, unsigned char *verts, unsigned short *list, int dp)
{
    TifaTexQuad *t = (TifaTexQuad *)(list + 2);
    int count = *(int *)list;
    POLY_FT4 *poly = m->packet;
    int shift = 14 - m->depth;
    int flags = m->flags;
    int i, grey;

    for (i = 0; i < count; i++, t++) {
        gte_ldv3(verts + t->v[0], verts + t->v[1], verts + t->v[2]);
        gte_rtpt();
        m->v3 = *(SVECTOR *)(verts + t->v[3]);
        setlen(poly, 9);
        *(unsigned int *)&poly->u1 = t->uv1 | m->tpage;
        *(unsigned int *)&poly->u0 = t->uv0;
        gte_stflg(&m->flag);
        if (m->flag & 0x60000)
            continue;
        gte_nclip();
        *(unsigned short *)&poly->u2 = t->uv2;
        *(unsigned short *)&poly->u3 = t->uv3;
        gte_stopz(&m->opz);
        if (m->opz <= 0 && !(flags & 1))
            continue;
        gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
        gte_ldv0(&m->v3);
        gte_rtps();
        gte_stsxy(&poly->x3);
        gte_avsz4();
        gte_stotz(&m->otz);
        grey = t->shade & 0xFF;
        if (flags & 2)
            gte_SetFarColor(grey, grey, grey);
        else
            m->rgb = grey << 16 | grey << 8 | grey;
        gte_ldrgb(&m->rgb);
        gte_lddp(dp);
        gte_dpcs();
        gte_strgb(&poly->r0);
        poly->code = 0x2C;
        addPrim(m->ot + (m->otz >> shift), poly);
        poly++;
    }
    m->packet = poly;
    return (unsigned short *)t;
}

/* Draws the part's textured triangles and quads. */
void *tifa_draw_model(TifaMorph *m, int dp)
{
    unsigned char *verts = (unsigned char *)((unsigned int *)m->part + 1);
    unsigned short *p = (unsigned short *)(verts + *(unsigned int *)m->part);

    m->tpage = *(unsigned int *)p & 0xFFFF0000;
    SetSpadStack(0x1F8003FC);
    p = tifa_draw_ft3(m, verts, p, dp);
    tifa_draw_ft4(m, verts, p, dp);
    ResetSpadStack();
    return m->packet;
}

/* A ribbon's step between its last three points and these: two quads, faded from its two colours by n of last. */
void tifa_ribbon_step(TifaScratch *s, int n, int last)
{
    POLY_G4 *p;
    int dp = 0x1000 / last * n;
    unsigned int out, out_prev, out2, out2_prev;
    int z;

    SetFarColor(((CVECTOR *)&s->far)->r, ((CVECTOR *)&s->far)->g, ((CVECTOR *)&s->far)->b);
    DpqColor((CVECTOR *)&s->col, dp, (CVECTOR *)&s->out);
    out = s->out;
    out_prev = s->out_prev;
    SetFarColor(((CVECTOR *)&s->far2)->r, ((CVECTOR *)&s->far2)->g, ((CVECTOR *)&s->far2)->b);
    DpqColor((CVECTOR *)&s->col2, dp, (CVECTOR *)&s->out2);
    out2 = s->out2;
    out2_prev = s->out2_prev;
    p = tifa_packet;
    z = (s->z + s->z_prev) >> 3;
    *(long *)&p->x0 = s->sxy[0];
    *(long *)&p->x1 = s->sxy[2];
    *(long *)&p->x2 = s->sxy_prev[0];
    *(long *)&p->x3 = s->sxy_prev[2];
    *(unsigned int *)&p->r0 = out;
    *(unsigned int *)&p->r1 = out2;
    *(unsigned int *)&p->r2 = out_prev;
    *(unsigned int *)&p->r3 = out2_prev;
    setlen(p, 8);
    p->code = 0x3A;
    addPrim(&D_801517C0->ot[z], p);
    p++;
    *(long *)&p->x0 = s->sxy[2];
    *(long *)&p->x1 = s->sxy[1];
    *(long *)&p->x2 = s->sxy_prev[2];
    *(long *)&p->x3 = s->sxy_prev[1];
    *(unsigned int *)&p->r0 = out2;
    *(unsigned int *)&p->r1 = out;
    *(unsigned int *)&p->r2 = out2_prev;
    *(unsigned int *)&p->r3 = out_prev;
    setlen(p, 8);
    p->code = 0x3A;
    addPrim(&D_801517C0->ot[z], p);
    p++;
    tifa_packet = p;
}

/* A one-colour ribbon's step: one quad between its last two points and these. */
/* Register allocation only: the two colours and the fourth corner swap v1, a3 and t0. */
#ifdef NON_MATCHING
void tifa_ribbon_step1(TifaScratch *s, int n, int last)
{
    POLY_G4 *p;
    int dp = 0x1000 / last * n;
    unsigned int out, out_prev;
    int z;

    SetFarColor(((CVECTOR *)&s->far)->r, ((CVECTOR *)&s->far)->g, ((CVECTOR *)&s->far)->b);
    DpqColor((CVECTOR *)&s->col, dp, (CVECTOR *)&s->out);
    out = s->out;
    out_prev = s->out_prev;
    p = tifa_packet;
    z = (s->z + s->z_prev) >> 3;
    *(long *)&p->x0 = s->sxy[0];
    *(long *)&p->x1 = s->sxy[1];
    *(long *)&p->x2 = s->sxy_prev[0];
    *(long *)&p->x3 = s->sxy_prev[1];
    setlen(p, 8);
    *(unsigned int *)&p->r2 = out_prev;
    *(unsigned int *)&p->r3 = out_prev;
    *(unsigned int *)&p->r0 = out;
    *(unsigned int *)&p->r1 = out;
    p->code = 0x3A;
    addPrim(&D_801517C0->ot[z], p);
    p++;
    tifa_packet = p;
}
#else
INCLUDE_ASM("asm/magic/tifa/nonmatchings/tifa", tifa_ribbon_step1);
#endif

/* A line from a to b in one colour; nothing here calls it. */
void tifa_line(SVECTOR *a, SVECTOR *b, unsigned int rgb)
{
    LINE_G2 *l;
    long p, flag;
    int z;

    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    l = tifa_packet;
    z = RotTransPers(a, (long *)&l->x0, &p, &flag);
    RotTransPers(b, (long *)&l->x1, &p, &flag);
    setlen(l, 4);
    *(unsigned int *)&l->r0 = rgb;
    *(unsigned int *)&l->r1 = rgb;
    l->code = 0x52;
    addPrim(D_801517C0->ot + (z >> 2), l);
    l++;
    tifa_packet = l;
}

/* Puts three points on screen: their places at the ribbon's three, their depth its. */
void tifa_project3(TifaScratch *s, SVECTOR *a, SVECTOR *b, SVECTOR *c)
{
    gte_ldv3(a, b, c);
    gte_rtpt();
    gte_stsxy3(&s->sxy[0], &s->sxy[1], &s->sxy[2]);
    gte_stszotz(&s->z);
}

/* Adds p to the trail as its newest point, dropping the oldest once it's full. */
void tifa_trail_add(TifaTrail *r, SVECTOR *p)
{
    int head, tail, count, size, last;

    tail = r->tail;
    last = r->head;
    count = r->count;
    r->prev2 = r->prev;
    size = r->size;
    r->prev = last;
    head = last;
    r->points[head] = p;
    head++;
    count++;
    if (head >= size)
        head = 0;
    if (count >= size)
        count = size;
    if (head == tail) {
        if (++tail >= size)
            tail = 0;
        count--;
    }
    r->head = head;
    r->tail = tail;
    r->count = count;
    r->size = size;
}

/* Where v on the node matrix m is in the world. */
void tifa_bone_point(MATRIX *m, SVECTOR *v, SVECTOR *out)
{
    SVECTOR d;
    MATRIX t, n;

    d.vx = m->t[0] - D_800FA63C.m.t[0];
    d.vy = m->t[1] - D_800FA63C.m.t[1];
    d.vz = m->t[2] - D_800FA63C.m.t[2];
    TransposeMatrix(&D_800FA63C.m, &t);
    ApplyMatrixSV(&t, &d, &d);
    MulMatrix0(&t, m, &n);
    ApplyMatrixSV(&n, v, out);
    out->vx += d.vx;
    out->vy += d.vy;
    out->vz += d.vz;
}

/* Draws the attacker's model D_8016209C into the picture's area (pic: its place and size on screen; area: where in
 * VRAM), seen from the front or the back as it faces, then draws back to the frame. */
void tifa_draw_picture(RECT *pic, RECT *area)
{
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    long ox, oy;
    int sx = pic->w / area->w;
    int facing = (D_801518E4[tifa_attacker].node.rot.vy + 0x800) & 0xFFF;
    int sy = pic->h / area->h;

    if (facing) {
        rot.vx = 0x400;
        rot.vy = 0x800;
        rot.vz = 0;
        m.t[0] = pic->x / sx;
        m.t[1] = -(pic->y / sy);
    } else {
        rot.vx = 0x400;
        rot.vy = 0;
        rot.vz = 0;
        m.t[0] = -(pic->x / sx);
        m.t[1] = pic->y / sy;
    }
    m.t[2] = 0x200;
    RotMatrix(&rot, &m);
    scale.vx = 0x1000 / sx;
    scale.vy = 1;
    scale.vz = 0x1000 / sy;
    ScaleMatrix(&m, &scale);
    func_80044AC0(&tifa_picture_env, &D_800FAFF4[D_800F8368 ^ 1].draw);
    AddPrim(&D_801517C0->tail[5], &tifa_picture_env);
    AddPrim(&D_801517C0->tail[5], tifa_draw_mode0);
    ReadGeomOffset(&ox, &oy);
    SetGeomOffset(area->w / 2, area->h / 2);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    MORPH->part = D_8016209C;
    MORPH->depth = 0;
    MORPH->flags = 1;
    MORPH->packet = tifa_packet;
    MORPH->ot = &D_801517C0->tail[5];
    SetFarColor(D_800F5B70.r, D_800F5B70.g, D_800F5B70.b);
    tifa_packet = tifa_draw_model(MORPH, 0x100);
    SetGeomOffset(ox, oy);
    AddPrim(&D_801517C0->tail[5], tifa_draw_mode1);
    func_80044978(&tifa_back_area, area);
    AddPrim(&D_801517C0->tail[5], &tifa_back_area);
    tifa_back_xy[0] = area->x;
    tifa_back_xy[1] = area->y;
    func_800449FC(&tifa_back_offset, tifa_back_xy);
    AddPrim(&D_801517C0->tail[5], &tifa_back_offset);
}

/* The lowest and highest of actor's bones (K&R: callers pass an int unconverted). */
void tifa_bones_height(actor, lo, hi)
short actor;
short *lo, *hi;
{
    SVECTOR v;
    int i, min = 0x7FFF, max = -0x8000;

    for (i = 0; i < D_801518E4[actor].bone_count; i++) {
        battle_bone_position(actor, i, &v);
        if (v.vy < min)
            min = v.vy;
        if (v.vy > max)
            max = v.vy;
    }
    *lo = min;
    *hi = max;
}

/* A fan of n triangles from the middle out to the rim tifa_fan_rim_points, col at the middle and col2 at the rim. */
void tifa_draw_fan(TifaFan *s, int n, unsigned int col, unsigned int col2)
{
    POLY_G3 *p;
    int i;

    s->mid.vx = s->mid.vy = s->mid.vz = 0;
    gte_ldv0(&s->mid);
    gte_rtps();
    gte_stsxy(&s->mid_sxy);
    gte_stszotz(&s->z);
    p = tifa_packet;
    gte_ldv0(tifa_fan_rim_points);
    gte_rtps();
    gte_stsxy(&s->sxy);
    for (i = 1; i <= n; i++) {
        s->sxy_prev = s->sxy;
        gte_ldv0(i == n ? tifa_fan_rim_points : &tifa_fan_rim_points[i]);
        gte_rtps();
        gte_stsxy(&s->sxy);
        *(long *)&p->x0 = s->mid_sxy;
        *(long *)&p->x1 = s->sxy;
        *(long *)&p->x2 = s->sxy_prev;
        setlen(p, 6);
        *(unsigned int *)&p->r0 = col;
        *(unsigned int *)&p->r2 = col2;
        *(unsigned int *)&p->r1 = col2;
        p->code = 0x32;
        addPrim(D_801517C0->ot + (s->z >> 2), p);
        p++;
    }
    tifa_packet = p;
}

/* A band of n quads between the rims tifa_band_outer (col) and tifa_band_inner (col2). */
void tifa_draw_band(TifaBand *s, int n, unsigned int col, unsigned int col2)
{
    POLY_G4 *p = tifa_packet;
    int i;

    gte_ldv0(tifa_band_outer);
    gte_rtps();
    gte_stsxy(&s->outer);
    gte_ldv0(tifa_band_inner);
    gte_rtps();
    gte_stsxy(&s->inner);
    gte_stszotz(&s->z);
    for (i = 1; i <= n; i++) {
        s->outer_prev = s->outer;
        s->inner_prev = s->inner;
        gte_ldv0(i == n ? tifa_band_outer : &tifa_band_outer[i]);
        gte_rtps();
        gte_stsxy(&s->outer);
        gte_ldv0(i == n ? tifa_band_inner : &tifa_band_inner[i]);
        gte_rtps();
        gte_stsxy(&s->inner);
        *(long *)&p->x0 = s->outer_prev;
        *(long *)&p->x1 = s->outer;
        *(long *)&p->x2 = s->inner_prev;
        *(long *)&p->x3 = s->inner;
        setlen(p, 8);
        *(unsigned int *)&p->r1 = col;
        *(unsigned int *)&p->r0 = col;
        *(unsigned int *)&p->r3 = col2;
        *(unsigned int *)&p->r2 = col2;
        p->code = 0x3A;
        addPrim(D_801517C0->ot + (s->z >> 2), p);
        p++;
    }
    tifa_packet = p;
}

/* The fan's rim: n points round a circle of radius r. */
void tifa_fan_rim(int n, int r)
{
    int step = 0x1000 / n;
    int i;

    for (i = 0; i < n; i++) {
        tifa_fan_rim_points[i].vx = r * rcos(i * step) >> 12;
        tifa_fan_rim_points[i].vy = r * rsin(i * step) >> 12;
        tifa_fan_rim_points[i].vz = 0;
    }
}

/* n points round a circle of radius r into out. */
void tifa_circle(int n, int r, SVECTOR *out)
{
    int step = 0x1000 / n;
    int i;

    for (i = 0; i < n; i++) {
        out[i].vx = r * rcos(i * step) >> 12;
        out[i].vy = r * rsin(i * step) >> 12;
        out[i].vz = 0;
    }
}

/* Adds p to the trail, first filling the turn from its last point round mid (more than step apart) with points every
 * step, their distance from mid going evenly from the last's to p's. */
/* Register allocation only: mid, n, i and the angle sit in s4, s0, s1, s5 where the game has s5, s1, s4, s0. */
#ifdef NON_MATCHING
void tifa_trail_turn(TifaTrail *r, SVECTOR *places, SVECTOR *p, SVECTOR *mid, int step)
{
    VECTOR unused; /* the game's frame has room for these */
    SVECTOR unused_s;
    VECTOR from, to, axis, v;
    MATRIX m;
    SVECTOR *last;
    int len, len_to, n, i, dlen;

    if (r->count) {
        last = r->points[r->prev];
        from.vx = last->vx - mid->vx;
        from.vy = last->vy - mid->vy;
        from.vz = last->vz - mid->vz;
        len = SquareRoot0(VectorNormal(&from, &from));
        to.vx = p->vx - mid->vx;
        to.vy = p->vy - mid->vy;
        to.vz = p->vz - mid->vz;
        len_to = SquareRoot0(VectorNormal(&to, &to));
        n = tifa_turn_between(&from, &to, &axis) / step;
        if (n >= 2) {
            if (n >= 4)
                n--;
            dlen = (len_to - len) / n;
            for (i = 1; i < n; i++) {
                tifa_axis_matrix(step * i, &m, &axis);
                ApplyMatrixLV(&m, &from, &v);
                len += dlen;
                places[r->head].vx = (len * v.vx >> 12) + mid->vx;
                places[r->head].vy = (len * v.vy >> 12) + mid->vy;
                places[r->head].vz = (len * v.vz >> 12) + mid->vz;
                tifa_trail_add(r, &places[r->head]);
            }
        }
    }
    places[r->head] = *p;
    tifa_trail_add(r, &places[r->head]);
}
#else
INCLUDE_ASM("asm/magic/tifa/nonmatchings/tifa", tifa_trail_turn);
#endif

/* A copy of tifa_trail_turn. */
/* Register allocation only, as tifa_trail_turn. */
#ifdef NON_MATCHING
void tifa_trail_turn2(TifaTrail *r, SVECTOR *places, SVECTOR *p, SVECTOR *mid, int step)
{
    VECTOR unused; /* the game's frame has room for these */
    SVECTOR unused_s;
    VECTOR from, to, axis, v;
    MATRIX m;
    SVECTOR *last;
    int len, len_to, n, i, dlen;

    if (r->count) {
        last = r->points[r->prev];
        from.vx = last->vx - mid->vx;
        from.vy = last->vy - mid->vy;
        from.vz = last->vz - mid->vz;
        len = SquareRoot0(VectorNormal(&from, &from));
        to.vx = p->vx - mid->vx;
        to.vy = p->vy - mid->vy;
        to.vz = p->vz - mid->vz;
        len_to = SquareRoot0(VectorNormal(&to, &to));
        n = tifa_turn_between(&from, &to, &axis) / step;
        if (n >= 2) {
            if (n >= 4)
                n--;
            dlen = (len_to - len) / n;
            for (i = 1; i < n; i++) {
                tifa_axis_matrix(step * i, &m, &axis);
                ApplyMatrixLV(&m, &from, &v);
                len += dlen;
                places[r->head].vx = (len * v.vx >> 12) + mid->vx;
                places[r->head].vy = (len * v.vy >> 12) + mid->vy;
                places[r->head].vz = (len * v.vz >> 12) + mid->vz;
                tifa_trail_add(r, &places[r->head]);
            }
        }
    }
    places[r->head] = *p;
    tifa_trail_add(r, &places[r->head]);
}
#else
INCLUDE_ASM("asm/magic/tifa/nonmatchings/tifa", tifa_trail_turn2);
#endif

/* Two flashes at the attacker's fist (right, or left) or foot: one there, one scattered a little. */
void tifa_hit_flashes(int right)
{
    SVECTOR v;

    if (right)
        battle_bone_position(tifa_attacker, 0x17, &v);
    else
        battle_bone_position(tifa_attacker, 0x10, &v);
    battle_start_sprite(&v, 0x1000, 0x1000);
    v.vx += rand() % 100 - 50;
    v.vy += rand() % 30;
    v.vz += rand() % 100 - 50;
    battle_start_sprite(&v, 0x1000, 0x1000);
}

/* A puff: its flipbook's 7 frames in palette x18. */
void tifa_puff_task(void)
{
    TifaPuff *t = (TifaPuff *)&D_80162978[D_8015169C];

    tifa_puff_sprites.frame = t->frame | 0x8000;
    tifa_puff_sprites.clut = t->x18 << 6;
    battle_place_scaled(&t->pos, t->scale, -(t->scale >> 3));
    tifa_packet = battle_draw_sprite_set(&tifa_puff_sprites, D_801517C0->ot, 12, tifa_packet);
    if (t->frame >= 7)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

/* Another puff, the same with its own flipbook. */
void tifa_puff2_task(void)
{
    TifaPuff *t = (TifaPuff *)&D_80162978[D_8015169C];

    tifa_puff2_sprites.frame = t->frame | 0x8000;
    tifa_puff2_sprites.clut = t->x18 << 6;
    battle_place_scaled(&t->pos, t->scale, -(t->scale >> 3));
    tifa_packet = battle_draw_sprite_set(&tifa_puff2_sprites, D_801517C0->ot, 12, tifa_packet);
    if (t->frame >= 7)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

/* A third puff, x1A frames long. */
void tifa_puff3_task(void)
{
    TifaPuff *t = (TifaPuff *)&D_80162978[D_8015169C];

    tifa_puff3_sprites.frame = t->frame | 0x8000;
    tifa_puff3_sprites.clut = t->x18 << 6;
    battle_place_scaled(&t->pos, t->scale, -(t->scale >> 3));
    tifa_packet = battle_draw_sprite_set(&tifa_puff3_sprites, D_801517C0->ot, 12, tifa_packet);
    if (t->frame >= t->x1A)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

/* A burst: the model tifa_burst_model at sizes tifa_burst_sizes, a frame each. */
void tifa_burst_task(void)
{
    TifaPuff *t = (TifaPuff *)&D_80162978[D_8015169C];
    int s = t->scale * tifa_burst_sizes[t->frame];

    battle_place_scaled(&t->pos, s << 4 >> 16, -(s >> 16));
    DRAW->model = tifa_burst_model;
    DRAW->flags = 0x88;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    tifa_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, tifa_packet);
    if (t->frame >= 4)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

/* A shorter burst at sizes tifa_burst2_sizes. */
void tifa_burst2_task(void)
{
    TifaPuff *t = (TifaPuff *)&D_80162978[D_8015169C];
    int s = t->scale * tifa_burst2_sizes[t->frame];

    battle_place_scaled(&t->pos, s << 4 >> 16, -(s >> 16));
    DRAW->model = tifa_burst_model;
    DRAW->flags = 0x88;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    tifa_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, tifa_packet);
    if (t->frame >= 2)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

/* A red band facing the camera, growing ever slower and fading from frame x1A to x18. */
void tifa_band_task(void)
{
    TifaPuff *t = (TifaPuff *)&D_80162978[D_8015169C];
    MATRIX *m;
    unsigned int col, out, col2, out2;
    int dp;

    m = battle_place_scaled(&t->pos, t->scale, -(t->scale >> 3));
    if (t->frame >= t->x1A)
        dp = 0x1000 / (t->x18 - t->x1A) * (t->frame - t->x1A);
    else
        dp = 0;
    col = 0x785858;
    col2 = 0x280202;
    SetFarColor(0, 0, 0);
    DpqColor((CVECTOR *)&col, dp, (CVECTOR *)&out);
    DpqColor((CVECTOR *)&col2, dp, (CVECTOR *)&out2);
    if (m->t[2] > 0)
        tifa_draw_band(BAND, 32, out, out2);
    if (t->frame >= t->x18)
        t->state = -1;
    if (D_80062D98)
        return;
    t->scale += t->grow;
    t->grow -= t->grow >> 2;
    t->frame++;
}

/* A ring (the model tifa_ring_model) growing, fading from frame x1A to x18. */
void tifa_ring_task(void)
{
    TifaPuff *t = (TifaPuff *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = tifa_ring_model;
    DRAW->flags = 0x88;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    if (t->frame >= t->x1A)
        DRAW->shade = 0x1000 / (t->x18 - t->x1A) * (t->frame - t->x1A);
    SetFarColor(0, 0, 0);
    tifa_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, tifa_packet);
    if (t->frame >= t->x18)
        t->state = -1;
    if (D_80062D98)
        return;
    t->scale += t->grow;
    t->frame++;
}

/* The ring, its growth slowing by 1/slow a frame. */
void tifa_ring_slowing_task(void)
{
    TifaPuff *t = (TifaPuff *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = tifa_ring_model;
    DRAW->flags = 0x88;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    if (t->frame >= t->x1A)
        DRAW->shade = 0x1000 / (t->x18 - t->x1A) * (t->frame - t->x1A);
    SetFarColor(0, 0, 0);
    tifa_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, tifa_packet);
    if (t->frame >= t->x18)
        t->state = -1;
    if (D_80062D98)
        return;
    t->scale += t->grow;
    t->frame++;
    t->grow -= t->grow / t->slow;
}

/* Sends sparks out of pos and moves and draws them all: each a fan, flying straight and shrinking. */
void tifa_sparks_task(void)
{
    TifaSparks *t = (TifaSparks *)&D_80162978[D_8015169C];
    TifaFan *s = FAN;
    TifaSpark *p;
    MATRIX *m;
    int i, j, size;
    int v; /* a spark's colour, then a new one's speed, then its size factor */

    s->col = 0x523020;
    s->col2 = 0x100402;
    for (i = 0; i < 100; i++) {
        if (!tifa_sparks[i].on)
            continue;
        m = battle_place_scaled(&tifa_sparks[i].pos, tifa_sparks[i].size, -(tifa_sparks[i].size >> 3));
        v = tifa_sparks[i].shade + s->col;
        if (m->t[2] > 0)
            tifa_draw_fan(s, 8, v, s->col2);
        if (D_80062D98)
            continue;
        p = &tifa_sparks[i];
        p->pos.vx += p->vel.vx;
        p->pos.vy += p->vel.vy;
        p->pos.vz += p->vel.vz;
        p->size -= p->frame << 1;
        if (p->frame >= t->life)
            p->on = 0;
        tifa_sparks[i].frame++;
    }
    if (D_80062D98)
        return;
    if (t->frame >= t->end)
        t->state = -1;
    if (t->frame < t->until) {
        size = t->scale * 16;
        for (i = 0; i < t->per_frame; i++) {
            for (j = 0; j < 100; j++) {
                if (!tifa_sparks[j].on)
                    break;
            }
            if (j >= 100)
                break;
            tifa_sparks[j].on = 1;
            tifa_sparks[j].frame = 0;
            tifa_sparks[j].pos = t->pos;
            s->dir.vx = rand() % 4096 - 2048;
            s->dir.vy = rand() % 4096 - 2048;
            s->dir.vz = rand() % 4096 - 2048;
            VectorNormal(&s->dir, &s->dir);
            v = t->speed + rand() % (t->speed >> 1);
            tifa_sparks[j].vel.vx = v * s->dir.vx >> 12;
            tifa_sparks[j].vel.vy = v * s->dir.vy >> 12;
            tifa_sparks[j].vel.vz = v * s->dir.vz >> 12;
            tifa_sparks[j].shade = rand() % 48;
            v = rand() % 2048 + 0xA00;
            tifa_sparks[j].size = size * v >> 12;
        }
    }
    t->frame++;
}

/* A streak spinning round tifa_spot, widening for half its frames and narrowing for the rest. */
void tifa_swirl_task(void)
{
    TifaSwirl *t = (TifaSwirl *)&D_80162978[D_8015169C];
    SVECTOR a, b;
    VECTOR axis;
    MATRIX m;
    long p, flag;
    POLY_G3 *poly;
    int z, k;

    k = t->len;
    a.vx = tifa_spot.vx + (k * t->dir.vx >> 12);
    a.vy = tifa_spot.vy + (k * t->dir.vy >> 12);
    a.vz = tifa_spot.vz + (k * t->dir.vz >> 12);
    k = t->width;
    b.vx = a.vx + (k * t->axis.vx >> 12);
    b.vy = a.vy + (k * t->axis.vy >> 12);
    b.vz = a.vz + (k * t->axis.vz >> 12);
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    poly = tifa_packet;
    z = RotAverage3(&tifa_spot, &a, &b, (long *)&poly->x0, (long *)&poly->x1, (long *)&poly->x2, &p, &flag);
    if (z > 0) {
        *(unsigned int *)&poly->r0 = 0xA08080;
        *(unsigned int *)&poly->r1 = 0x40404;
        *(unsigned int *)&poly->r2 = 0x40404;
        setlen(poly, 6);
        poly->code = 0x32;
        addPrim(D_801517C0->ot + (z >> 2), poly);
        poly++;
    }
    tifa_packet = poly;
    if (t->frame >= t->end)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame < t->end >> 1)
        t->width += t->grow;
    else
        t->width -= t->grow;
    t->len += t->stretch;
    axis.vx = t->dir.vx;
    axis.vy = t->dir.vy;
    axis.vz = t->dir.vz;
    tifa_axis_matrix(rand() % 60 + 30, &m, &axis);
    ApplyMatrixSV(&m, &t->axis, &t->axis);
    if (t->follow) {
        k = t->dir.pad;
        a.vx += k * t->axis.vx >> 12;
        a.vy += k * t->axis.vy >> 12;
        a.vz += k * t->axis.vz >> 12;
        a.vx -= tifa_spot.vx;
        a.vy -= tifa_spot.vy;
        a.vz -= tifa_spot.vz;
        VectorNormalSS(&a, &t->dir);
    }
    t->frame++;
}

/* Beat Rush's ribbons: three trails from the attacker's fist (bone 32), drawn as ribbons, shortening from frame
 * start. */
void tifa_fist_ribbons_task(void)
{
    TifaScratch *s = S;
    TifaRibbon *t = (TifaRibbon *)&D_80162978[D_8015169C];
    TifaTrail *r = &tifa_trails[t->trail];
    TifaTrail *r2 = &tifa_trails[t->trail + 1];
    TifaTrail *r3 = &tifa_trails[t->trail + 2];
    SVECTOR *places = tifa_trail_places[t->trail];
    SVECTOR *places2 = tifa_trail_places[t->trail + 1];
    SVECTOR *places3 = tifa_trail_places[t->trail + 2];
    int i, j, n, last;

    if (!D_80062D98 && t->frame < t->start) {
        s->off.vx = -170;
        s->off.vy = 0;
        s->off.vz = -80;
        tifa_bone_point(&D_801518E4[tifa_attacker].bones[32].m, &s->off, &places[r->head]);
        tifa_trail_add(r, &places[r->head]);
        s->off.vx = -110;
        s->off.vy = -120;
        s->off.vz = -80;
        tifa_bone_point(&D_801518E4[tifa_attacker].bones[32].m, &s->off, &places2[r2->head]);
        tifa_trail_add(r2, &places2[r2->head]);
        s->off.vx = -110;
        s->off.vy = 120;
        s->off.vz = -80;
        tifa_bone_point(&D_801518E4[tifa_attacker].bones[32].m, &s->off, &places3[r3->head]);
        tifa_trail_add(r3, &places3[r3->head]);
    }
    if (!t->frame) {
        t->frame++;
        return;
    }
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    s->far = 0x201010;
    s->col = s->out = 0x60000;
    s->far2 = 0x785858;
    s->col2 = s->out2 = 0x280202;
    i = r->tail;
    last = r->count - 1;
    tifa_project3(s, r2->points[i], r3->points[i], r->points[i]);
    for (n = 1; n <= last; n++) {
        if (i >= r->size)
            i = 0;
        j = i + 1;
        if (j >= r->size)
            j = 0;
        s->sxy_prev[0] = s->sxy[0];
        s->sxy_prev[1] = s->sxy[1];
        s->sxy_prev[2] = s->sxy[2];
        s->z_prev = s->z;
        s->out_prev = s->out;
        s->out2_prev = s->out2;
        tifa_project3(s, r2->points[j], r3->points[j], r->points[j]);
        i++;
        tifa_ribbon_step(s, n, last);
    }
    if (D_80062D98)
        return;
    if (t->frame >= t->start) {
        r->tail++;
        r2->tail++;
        r3->tail++;
        r->count--;
        r2->count--;
        r3->count--;
        if (r->tail >= r->size)
            r->tail = r2->tail = r3->tail = 0;
        if (!r->count)
            t->state = -1;
    }
    t->frame++;
}

/* Beat Rush: punches at frames 5, 9 and 12 (a puff and sound 0x15B each, flashes at 5 and 12, the hit at 12); the
 * ribbons from frames 1 and 7. */
void tifa_beat_rush_task(void)
{
    TifaScratch *s;
    TifaMove *t;
    TifaPuff *p;
    int size, scale;

    if (D_80062D98)
        return;
    t = (TifaMove *)&D_80162978[D_8015169C];
    s = S;
    if (t->frame == 5 || t->frame == 9 || t->frame == 12) {
        p = (TifaPuff *)&D_80162978[battle_task_start(tifa_puff_task)];
        s->off.vx = 0;
        s->off.vy = 0;
        s->off.vz = -300;
        tifa_bone_point(&D_801518E4[tifa_attacker].bones[32].m, &s->off, &p->pos);
        p->pos.vx += rand() % 100 - 50;
        p->pos.vy += rand() % 100 - 50;
        p->pos.vz += rand() % 100 - 50;
        scale = 0x1400;
        if (t->frame == 12)
            size = rand() % 1536 + 0x1000;
        else
            size = rand() % 2048 + 0xA00;
        p->x18 = 2;
        p->scale = scale * size >> 12;
        battle_sound(0x20, battle_pan_of(&p->pos), 0x15B);
    }
    if (t->frame == 1) {
        p = (TifaPuff *)&D_80162978[battle_task_start(tifa_fist_ribbons_task)];
        ((TifaRibbon *)p)->start = 4;
        ((TifaRibbon *)p)->trail = tifa_next_trail;
        tifa_trails[tifa_next_trail].head = tifa_trails[tifa_next_trail].tail = tifa_trails[tifa_next_trail].count = 0;
        tifa_trails[tifa_next_trail].size = 5;
        tifa_next_trail++;
        if (tifa_next_trail >= 8)
            tifa_next_trail = 0;
        tifa_trails[tifa_next_trail].head = tifa_trails[tifa_next_trail].tail = tifa_trails[tifa_next_trail].count = 0;
        tifa_trails[tifa_next_trail].size = 5;
        tifa_next_trail++;
        if (tifa_next_trail >= 8)
            tifa_next_trail = 0;
        tifa_trails[tifa_next_trail].head = tifa_trails[tifa_next_trail].tail = tifa_trails[tifa_next_trail].count = 0;
        tifa_trails[tifa_next_trail].size = 5;
        tifa_next_trail++;
        if (tifa_next_trail >= 8)
            tifa_next_trail = 0;
    }
    if (t->frame == 7) {
        p = (TifaPuff *)&D_80162978[battle_task_start(tifa_fist_ribbons_task)];
        ((TifaRibbon *)p)->start = 6;
        ((TifaRibbon *)p)->trail = tifa_next_trail;
        tifa_trails[tifa_next_trail].head = tifa_trails[tifa_next_trail].tail = tifa_trails[tifa_next_trail].count = 0;
        tifa_trails[tifa_next_trail].size = 7;
        tifa_next_trail++;
        if (tifa_next_trail >= 8)
            tifa_next_trail = 0;
        tifa_trails[tifa_next_trail].head = tifa_trails[tifa_next_trail].tail = tifa_trails[tifa_next_trail].count = 0;
        tifa_trails[tifa_next_trail].size = 7;
        tifa_next_trail++;
        if (tifa_next_trail >= 8)
            tifa_next_trail = 0;
        tifa_trails[tifa_next_trail].head = tifa_trails[tifa_next_trail].tail = tifa_trails[tifa_next_trail].count = 0;
        tifa_trails[tifa_next_trail].size = 7;
        tifa_next_trail++;
        if (tifa_next_trail >= 8)
            tifa_next_trail = 0;
    }
    if (t->frame == 5 || t->frame == 12) {
        battle_start_bone_sprites(tifa_attacker);
        if (t->frame == 12)
            battle_queue_target_hit(t->target);
    }
    if (t->frame >= 20)
        t->state = -1;
    t->frame++;
}

/* Ribbons along a leg: three trails from bone 1 toward bone 23 (600 and 300 along), each filled round bone 1, drawn
 * as tifa_fist_ribbons_task's. */
void tifa_leg_ribbons_task(void)
{
    TifaScratch *s = S;
    TifaRibbon *t = (TifaRibbon *)&D_80162978[D_8015169C];
    TifaTrail *r = &tifa_trails[t->trail];
    TifaTrail *r2 = &tifa_trails[t->trail + 1];
    TifaTrail *r3 = &tifa_trails[t->trail + 2];
    SVECTOR *places = tifa_trail_places[t->trail];
    SVECTOR *places2 = tifa_trail_places[t->trail + 1];
    SVECTOR *places3 = tifa_trail_places[t->trail + 2];
    VECTOR d;
    int i, j, n, last;

    if (!D_80062D98 && t->frame < t->start) {
        s->off.vx = 0;
        s->off.vy = 0;
        s->off.vz = 0;
        tifa_bone_point(&D_801518E4[tifa_attacker].bones[1].m, &s->off, &s->b);
        s->off.vx = 0;
        s->off.vy = 0;
        s->off.vz = 0;
        tifa_bone_point(&D_801518E4[tifa_attacker].bones[23].m, &s->off, &s->a);
        d.vx = s->a.vx - s->b.vx;
        d.vy = s->a.vy - s->b.vy;
        d.vz = s->a.vz - s->b.vz;
        VectorNormal(&d, &d);
        s->tip.vx = s->b.vx + (d.vx * 600 >> 12);
        s->tip.vy = s->b.vy + (d.vy * 600 >> 12);
        s->tip.vz = s->b.vz + (d.vz * 600 >> 12);
        tifa_trail_turn(r, places, &s->tip, &s->b, 0xC0);
        s->tip.vx = s->b.vx + (d.vx * 300 >> 12);
        s->tip.vy = s->b.vy + (d.vy * 300 >> 12);
        s->tip.vz = s->b.vz + (d.vz * 300 >> 12);
        tifa_trail_turn(r2, places2, &s->tip, &s->b, 0xC0);
        s->tip.vx = s->b.vx + (d.vx * 300 >> 12);
        s->tip.vy = s->b.vy + (d.vy * 300 >> 12);
        s->tip.vz = s->b.vz + (d.vz * 300 >> 12);
        tifa_trail_turn(r3, places3, &s->tip, &s->b, 0xC0);
    }
    if (!t->frame) {
        t->frame++;
        return;
    }
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    s->far = 0x201010;
    s->col = s->out = 0x60000;
    s->far2 = 0x785858;
    s->col2 = s->out2 = 0x280202;
    i = r->tail;
    last = r->count - 1;
    tifa_project3(s, r2->points[i], r3->points[i], r->points[i]);
    for (n = 1; n <= last; n++) {
        if (i >= r->size)
            i = 0;
        j = i + 1;
        if (j >= r->size)
            j = 0;
        s->sxy_prev[0] = s->sxy[0];
        s->sxy_prev[1] = s->sxy[1];
        s->sxy_prev[2] = s->sxy[2];
        s->z_prev = s->z;
        s->out_prev = s->out;
        s->out2_prev = s->out2;
        tifa_project3(s, r2->points[j], r3->points[j], r->points[j]);
        i++;
        tifa_ribbon_step(s, n, last);
    }
    if (D_80062D98)
        return;
    if (t->frame >= t->start) {
        r->tail++;
        r2->tail++;
        r3->tail++;
        r->count--;
        r2->count--;
        r3->count--;
        if (r->tail >= r->size)
            r->tail = r2->tail = r3->tail = 0;
        if (!r->count)
            t->state = -1;
    }
    t->frame++;
}


/* Two registers: the game copies rand() to v1 before % 4096, and keeps the x18 value in a0 so its store lands after the trail address. */
#ifdef NON_MATCHING
void tifa_somersault(void)
{
    TifaMove *t;
    TifaPiece *p;
    TifaRay *ray;
    TifaTrail *r;
    SVECTOR unused; /* the game's frame has room for it */
    VECTOR axis, v;
    MATRIX m;
    int i;

    if (D_80062D98)
        return;
    t = (TifaMove *)&D_80162978[D_8015169C];
    if (t->frame == 12) {
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &t->pos);
        p = (TifaPiece *)&D_80162978[battle_task_start(tifa_puff_task)];
        S->off.vx = 0;
        S->off.vy = 0;
        S->off.vz = 0;
        tifa_bone_point(&D_801518E4[tifa_attacker].bones[23].m, &S->off, &S->tip);
        if (t->pos.vy < S->tip.vy)
            t->pos.vy = S->tip.vy;
        p->pos = t->pos;
        p->pos.vx += rand() % 100 - 50;
        p->pos.vy += rand() % 100 - 50;
        p->pos.vz += rand() % 100 - 50;
        i = 0x1400;
        p->a = (rand() % 2048 + 0x1000) * i >> 12;
        p->x18 = 1;
        battle_sound(0x21, battle_pan_of(&t->pos), 0x125, 0xE7);
    }
    if (t->frame == 12) {
        p = (TifaPiece *)&D_80162978[battle_task_start(tifa_sparks_task)];
        p->pos = t->pos;
        p->a = 0x32;
        p->da = 0x8C;
        p->b = 3;
        p->db = 0x14;
        p->x18 = 8;
        p->x1A = 5;
        for (i = 0; i < 100; i++)
            tifa_sparks[i].on = 0;
    }
    if (t->frame >= 12 && t->frame < 14) {
        tifa_spot = t->pos;
        for (i = 0; i < 8; i++) {
            ray = (TifaRay *)&D_80162978[battle_task_start(tifa_swirl_task)];
            ray->x1C = 3;
            ray->x1E = 0;
            axis.vx = rand() % 4096 - 0x800;
            axis.vy = rand() % 4096 - 0x800;
            axis.vz = rand() % 4096 - 0x800;
            VectorNormal(&axis, &axis);
            ray->dir.vx = axis.vx;
            ray->dir.vy = axis.vy;
            ray->dir.vz = axis.vz;
            ray->dir.pad = rand() % 32 + 16;
            ray->x14 = ray->x16 = rand() % 100 + 400;
            ray->x18 = ray->x1A = rand() % 200 + 900;
            v.vx = -axis.vy - axis.vz;
            v.vy = axis.vx - axis.vz;
            v.vz = axis.vx + axis.vy;
            VectorNormal(&v, &v);
            tifa_axis_matrix(rand() % 4096, &m, &axis);
            ApplyMatrixLV(&m, &v, &v);
            ray->ax = v.vx;
            ray->ay = v.vy;
            ray->az = v.vz;
        }
    }
    if (t->frame == 14) {
        p = (TifaPiece *)&D_80162978[battle_task_start(tifa_burst_task)];
        p->pos = t->pos;
        p->a = 0x1000;
    }
    if (t->frame == 11) {
        p = (TifaPiece *)&D_80162978[battle_task_start(tifa_leg_ribbons_task)];
        p->x1A = 6;
        r = tifa_trails;
        p->x18 = tifa_next_trail;
        r[tifa_next_trail].count = 0;
        r[tifa_next_trail].tail = 0;
        tifa_trails[tifa_next_trail].head = 0;
        tifa_trails[tifa_next_trail].size = 10;
        if (++tifa_next_trail >= 8)
            tifa_next_trail = 0;
        r[tifa_next_trail].count = 0;
        r[tifa_next_trail].tail = 0;
        tifa_trails[tifa_next_trail].head = 0;
        tifa_trails[tifa_next_trail].size = 10;
        if (++tifa_next_trail >= 8)
            tifa_next_trail = 0;
        r[tifa_next_trail].count = 0;
        r[tifa_next_trail].tail = 0;
        tifa_trails[tifa_next_trail].head = 0;
        tifa_trails[tifa_next_trail].size = 10;
        if (++tifa_next_trail >= 8)
            tifa_next_trail = 0;
    }
    if (t->frame == 14)
        battle_start_bone_sprites(tifa_attacker);
    if (t->frame == 13)
        battle_queue_target_hit(t->target);
    if (t->frame >= 28)
        t->state = -1;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/tifa/nonmatchings/tifa", tifa_somersault);
#endif

void tifa_waterkick_ribbon_task(void)
{
    TifaScratch *s = S;
    TifaRibbon *t = (TifaRibbon *)&D_80162978[D_8015169C];
    TifaTrail *r = &tifa_trails[t->trail];
    TifaTrail *r2 = &tifa_trails[t->trail + 1];
    TifaTrail *r3 = &tifa_trails[t->trail + 2];
    SVECTOR *places = tifa_trail_places[t->trail];
    SVECTOR *places2 = tifa_trail_places[t->trail + 1];
    SVECTOR *places3 = tifa_trail_places[t->trail + 2];
    VECTOR d;
    int i, j, n, last;

    if (!D_80062D98) {
        s->off.vx = 0;
        s->off.vy = 0;
        s->off.vz = 0;
        tifa_bone_point(&D_801518E4[tifa_attacker].bones[16].m, &s->off, &s->b);
        s->b.vy = 0;
        s->off.vx = 0;
        s->off.vy = 0;
        s->off.vz = 0;
        tifa_bone_point(&D_801518E4[tifa_attacker].bones[23].m, &s->off, &s->a);
        d.vx = s->a.vx - s->b.vx;
        d.vy = 0;
        d.vz = s->a.vz - s->b.vz;
        VectorNormal(&d, &d);
        s->a.vx += d.vx * 300 >> 12;
        s->a.vz += d.vz * 300 >> 12;
        tifa_trail_turn2(r, places, &s->a, &s->b, 0x80);
        s->off.vx = 0;
        s->off.vy = 0;
        s->off.vz = 0;
        tifa_bone_point(&D_801518E4[tifa_attacker].bones[23].m, &s->off, &s->a);
        s->a.vy = -60;
        tifa_trail_turn2(r2, places2, &s->a, &s->b, 0x80);
        s->a.vy = -10;
        tifa_trail_turn2(r3, places3, &s->a, &s->b, 0x80);
    }
    if (!t->frame) {
        t->frame++;
        return;
    }
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    s->far = 0x201010;
    s->col = s->out = 0x60000;
    s->far2 = 0x785858;
    s->col2 = s->out2 = 0x280202;
    i = r->tail;
    last = r->count - 1;
    tifa_project3(s, r2->points[i], r3->points[i], r->points[i]);
    for (n = 1; n <= last; n++) {
        if (i >= r->size)
            i = 0;
        j = i + 1;
        if (j >= r->size)
            j = 0;
        s->sxy_prev[0] = s->sxy[0];
        s->sxy_prev[1] = s->sxy[1];
        s->sxy_prev[2] = s->sxy[2];
        s->z_prev = s->z;
        s->out_prev = s->out;
        s->out2_prev = s->out2;
        tifa_project3(s, r2->points[j], r3->points[j], r->points[j]);
        i++;
        tifa_ribbon_step(s, n, last);
    }
    if (t->frame >= 12)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame >= t->start) {
        for (i = 0; i < 5; i++) {
            r->tail++;
            r2->tail++;
            r3->tail++;
            r->count--;
            r2->count--;
            r3->count--;
            if (r->tail >= r->size)
                r->tail = r2->tail = r3->tail = 0;
            if (!r->count) {
                t->state = -1;
                break;
            }
        }
    }
    t->frame++;
}

/* Scheduling only: the game keeps the x18 value in a0 so its store lands after the trail address (ours v1, stored first). */
#ifdef NON_MATCHING
void tifa_waterkick(void)
{
    TifaScratch *s;
    TifaMove *t;
    TifaPiece *p;
    TifaTrail *r;
    int i, j, n, k;

    if (D_80062D98)
        return;
    t = (TifaMove *)&D_80162978[D_8015169C];
    s = S;
    if (t->frame == 6) {
        p = (TifaPiece *)&D_80162978[battle_task_start(tifa_puff_task)];
        p->pos = t->pos;
        p->pos.vx += rand() % 100 - 50;
        p->pos.vy += rand() % 100 - 50;
        p->pos.vz += rand() % 100 - 50;
        i = 0x1400;
        n = rand() % 2048 + 0x1100;
        p->a = n * i >> 12;
        p->x18 = 1;
        n = rand() % 4 + 6;
        for (i = 0; i < n; i++) {
            p = (TifaPiece *)&D_80162978[battle_task_start(tifa_puff2_task)];
            p->pos = t->pos;
            p->pos.vx += rand() % 700 - 350;
            p->pos.vy += rand() % 700 - 350;
            p->pos.vz += rand() % 700 - 350;
            k = 0xDC0;
            p->a = (rand() % 1280 + 0xA00) * k >> 12;
            p->x18 = 1;
        }
        battle_sound(0x20, battle_pan_of(&t->pos), 0x125);
    }
    if (t->frame == 5) {
        s->off.vx = 0;
        s->off.vy = 200;
        s->off.vz = 0;
        tifa_bone_point(&D_801518E4[tifa_attacker].bones[23].m, &s->off, &tifa_spot);
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &t->pos);
        t->pos.vy = tifa_spot.vy - 0x140;
        p = (TifaPiece *)&D_80162978[battle_task_start(tifa_sparks_task)];
        p->pos = t->pos;
        p->a = 0x32;
        p->da = 0x10E;
        p->b = 3;
        p->db = 0x14;
        p->x18 = 10;
        p->x1A = 6;
        for (i = 0; i < 100; i++)
            tifa_sparks[i].on = 0;
    }
    if (t->frame == 6) {
        p = (TifaPiece *)&D_80162978[battle_task_start(tifa_band_task)];
        p->pos = t->pos;
        p->a = p->da = 0xB75;
        p->x18 = 9;
        p->x1A = 5;
    }
    if (t->frame == 8) {
        p = (TifaPiece *)&D_80162978[battle_task_start(tifa_band_task)];
        p->pos = t->pos;
        p->a = p->da = 0x898;
        p->x18 = 7;
        p->x1A = 3;
    }
    if (!t->frame) {
        p = (TifaPiece *)&D_80162978[battle_task_start(tifa_waterkick_ribbon_task)];
        p->x1A = 7;
        r = tifa_trails;
        p->x18 = tifa_next_trail;
        r[tifa_next_trail].count = 0;
        r[tifa_next_trail].tail = 0;
        tifa_trails[tifa_next_trail].head = 0;
        tifa_trails[tifa_next_trail].size = 20;
        if (++tifa_next_trail >= 8)
            tifa_next_trail = 0;
        r[tifa_next_trail].count = 0;
        r[tifa_next_trail].tail = 0;
        tifa_trails[tifa_next_trail].head = 0;
        tifa_trails[tifa_next_trail].size = 20;
        if (++tifa_next_trail >= 8)
            tifa_next_trail = 0;
        r[tifa_next_trail].count = 0;
        r[tifa_next_trail].tail = 0;
        tifa_trails[tifa_next_trail].head = 0;
        tifa_trails[tifa_next_trail].size = 20;
        if (++tifa_next_trail >= 8)
            tifa_next_trail = 0;
        battle_sound(0x20, battle_pan_of_targets(tifa_targets), 0xE7);
    }
    if (t->frame == 6)
        battle_queue_target_hit(t->target);
    if (t->frame >= 16)
        t->state = -1;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/tifa/nonmatchings/tifa", tifa_waterkick);
#endif

void tifa_meteodrive_hold_task(void)
{
    TifaMove *t;
    SVECTOR v, w, p;
    MATRIX m;
    MATRIX unused; /* the game's frame has room for it */
    int i, j;

    if (D_80062D98)
        return;
    t = (TifaMove *)&D_80162978[D_8015169C];
    if (!t->frame) {
        tifa_hold_pos = D_801518E4[t->target].node.pos;
        tifa_hold_rot = D_801518E4[t->target].node.rot;
        tifa_hold_flags = D_801518E4[t->target].flags25;
        D_801518E4[t->target].node.rot.vy = D_801518E4[t->target].home_facing;
        D_801518E4[t->target].flags25 |= 0x11;
        tifa_lifted_count = 0;
        for (i = 0; i < 10; i++) {
            if (i != t->target && D_801518E4[i].node.pos.vx == tifa_hold_pos.vx &&
                D_801518E4[i].node.pos.vz == tifa_hold_pos.vz) {
                tifa_lifted_flags[i] = D_801518E4[i].flags25;
                D_801518E4[i].flags25 |= 0x11;
                tifa_lifted[tifa_lifted_count] = i;
                tifa_lifted_count++;
            }
        }
        t->frame++;
        return;
    }
    if (t->frame == 1) {
        v.vx = 0;
        v.vy = 0;
        v.vz = -100;
        tifa_bone_point(&D_801518E4[tifa_attacker].bones[32].m, &v, &tifa_hands);
        battle_bone_position(tifa_attacker, 0x1C, &v);
        tifa_hands.vx += (v.vx - tifa_hands.vx) / 4;
        tifa_hands.vy += (v.vy - tifa_hands.vy) / 4;
        tifa_hands.vz += (v.vz - tifa_hands.vz) / 4;
        battle_bone_position(t->target, D_801518E4[t->target].bone[10], &tifa_hold_top);
        tifa_hold_up.vx = 0;
        tifa_hold_up.vy = 0x1000;
        tifa_hold_up.vz = 0;
        tifa_hold_lift.vx = 0;
        tifa_hold_lift.vy = tifa_hold_top.vy - tifa_hold_pos.vy;
        tifa_hold_lift.vz = tifa_hold_top.vz - tifa_hold_pos.vz;
        if (!tifa_hold_lift.vz)
            tifa_hold_lift.vz = -1;
        VectorNormal(&tifa_hold_lift, &tifa_hold_lift_n);
        i = tifa_turn_between(&tifa_hold_lift_n, &tifa_hold_up, &tifa_hold_axis);
        tifa_hold_to_attacker.vx = D_801518E4[tifa_attacker].node.pos.vx - tifa_hold_pos.vx;
        tifa_hold_to_attacker.vy = D_801518E4[tifa_attacker].node.pos.vy;
        tifa_hold_to_attacker.vz = D_801518E4[tifa_attacker].node.pos.vz - tifa_hold_pos.vz;
        VectorNormal(&tifa_hold_to_attacker, &tifa_hold_to_attacker_n);
        j = tifa_hold_to_attacker.vy * tifa_hold_lift.vy + tifa_hold_to_attacker.vz * tifa_hold_lift.vz;
        if (j <= 0) {
            D_801F536E = 1;
            tifa_hold_axis.vx = -tifa_hold_axis.vx;
            tifa_hold_axis.vy = -tifa_hold_axis.vy;
            tifa_hold_axis.vz = -tifa_hold_axis.vz;
            i = 0x1000 - i;
        } else {
            D_801F536E = 0;
        }
        t->xC = i / 14;
    }
    D_800D3544 = tifa_hold_top.vx;
    D_800D3546 = D_801518E4[t->target].node.pos.vx;
    v.vx = 0;
    v.vy = 0;
    v.vz = -100;
    tifa_bone_point(&D_801518E4[tifa_attacker].bones[32].m, &v, &tifa_hands);
    battle_bone_position(tifa_attacker, 0x1C, &v);
    tifa_hands.vx += (v.vx - tifa_hands.vx) / 4;
    tifa_hands.vy += (v.vy - tifa_hands.vy) / 4;
    tifa_hands.vz += (v.vz - tifa_hands.vz) / 4;
    tifa_lift.vx = tifa_hands.vx - tifa_hold_top.vx;
    tifa_lift.vy = tifa_hands.vy - tifa_hold_top.vy;
    tifa_lift.vz = tifa_hands.vz - tifa_hold_top.vz;
    if (t->frame < 15)
        D_801518E4[t->target].node.rot.vx += t->xC;
    tifa_axis_matrix(D_801518E4[t->target].node.rot.vx, &m, &tifa_hold_axis);
    v.vx = tifa_hold_top.vx - tifa_hold_pos.vx;
    v.vy = tifa_hold_top.vy - tifa_hold_pos.vy;
    v.vz = tifa_hold_top.vz - tifa_hold_pos.vz;
    ApplyMatrixSV(&m, &v, &w);
    p.vx = tifa_hold_pos.vx + v.vx - w.vx + tifa_lift.vx;
    p.vy = tifa_hold_pos.vy + v.vy - w.vy + tifa_lift.vy;
    p.vz = tifa_hold_pos.vz + v.vz - w.vz + tifa_lift.vz;
    D_801518E4[t->target].node.pos = p;
    for (i = 0; i < tifa_lifted_count; i++) {
        D_801518E4[tifa_lifted[i]].node.pos = D_801518E4[t->target].node.pos;
        D_801518E4[tifa_lifted[i]].node.rot = D_801518E4[t->target].node.rot;
    }
    if (t->frame >= 47) {
        D_801518E4[t->target].node.pos = tifa_hold_pos;
        D_801518E4[t->target].node.rot = tifa_hold_rot;
        if (!(tifa_hold_flags & 0x10))
            D_801518E4[t->target].flags25 &= ~0x10;
        if (!(tifa_hold_flags & 1))
            D_801518E4[t->target].flags25 &= ~1;
        t->state = -1;
        for (i = 0; i < tifa_lifted_count; i++) {
            j = tifa_lifted[i];
            D_801518E4[j].node.pos = tifa_hold_pos;
            D_801518E4[j].node.rot = tifa_hold_rot;
            if (!(tifa_lifted_flags[j] & 0x10))
                D_801518E4[j].flags25 &= ~0x10;
            if (!(tifa_lifted_flags[j] & 1))
                D_801518E4[j].flags25 &= ~1;
        }
    }
    t->frame++;
}

void tifa_meteodrive(void)
{
    TifaMove *t;
    TifaPiece *p;
    int size, half, span, i;

    if (D_80062D98)
        return;
    t = (TifaMove *)&D_80162978[D_8015169C];
    if (!t->frame) {
        p = (TifaPiece *)&D_80162978[battle_task_start(tifa_meteodrive_hold_task)];
        ((TifaMove *)p)->target = t->target;
    }
    if (t->frame == 0x24)
        battle_sound(0x20, battle_pan_of(&tifa_hands), 0xE7);
    if (t->frame == 0x2A) {
        i = D_801518E4[t->target].size + 0x140;
        p = (TifaPiece *)&D_80162978[battle_task_start(tifa_ring_task)];
        p->pos = tifa_hands;
        p->pos.vy = 0;
        p->x18 = 10;
        p->x1A = 6;
        p->a = p->da = (i << 12) / 3600;
        battle_sound(0x20, battle_pan_of(&tifa_hands), 0x14);
    }
    if (t->frame >= 0x2A && t->frame < 0x2C) {
        size = D_801518E4[t->target].size + 0x140;
        half = size >> 1;
        span = size * 2;
        if (half < 0x140)
            half = 0x140;
        for (i = 0; i < 6; i++) {
            p = (TifaPiece *)&D_80162978[battle_task_start(tifa_puff2_task)];
            p->pos.vx = tifa_hands.vx + rand() % span - size;
            p->pos.vy = -(rand() % size);
            p->pos.vz = tifa_hands.vz + rand() % span - size;
            p->a = half * ((rand() % 2560 + 0x800) << 4) >> 12;
            p->x18 = 0;
        }
    }
    if (t->frame == 0x22) {
        battle_start_bone_sprites(tifa_attacker);
        tifa_hit_flashes(1);
    }
    if (t->frame >= 0x2B && t->frame < 0x2F)
        D_800FA63C.pos.vy = (t->frame & 1) * 160;
    if (t->frame == 0x2B)
        battle_queue_target_hit(t->target);
    if (t->frame >= 0x2F) {
        D_800FA63C.pos.vy = 0;
        t->state = -1;
    }
    t->frame++;
}

/* One store: the game sets r last through the base it CSEs for the call, ours first (store orders and forms tried). */
#ifdef NON_MATCHING
void tifa_dolphin_drop_task(void)
{
    TifaPiece *t = (TifaPiece *)&D_80162978[D_8015169C];
    int c;

    if (t->frame < t->start) {
        if (!D_80062D98)
            t->frame++;
        return;
    }
    c = t->frame >= 2 ? -0x80 - ((t->frame - 2) << 4) : 0x80;
    tifa_splash_set.r = c;
    tifa_splash_set.g = c;
    tifa_splash_set.b = c;
    battle_place_scaled(&t->pos, t->scale, -(t->scale >> 3));
    tifa_packet = battle_draw_sprite_set(&tifa_splash_set, D_801517C0->ot, 12, tifa_packet);
    if (t->frame >= t->end)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vy += t->da;
    t->da += t->db;
    if (t->da > 0)
        t->da >>= 1;
    t->db += t->db >> 5;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/tifa/nonmatchings/tifa", tifa_dolphin_drop_task);
#endif

void tifa_dolphin_ring_task(void)
{
    TifaPiece *t = (TifaPiece *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->a;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = tifa_dolphin_ring_model;
    DRAW->flags = 8;
    DRAW->shade = 0x80;
    DRAW->uv = 0;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    if (t->frame >= t->x1A)
        DRAW->shade = 0x80 - 0x80 / (t->x18 - t->x1A) * (t->frame - t->x1A);
    tifa_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, tifa_packet);
    if (t->frame >= t->x18)
        t->state = -1;
    if (D_80062D98)
        return;
    t->a += t->da;
    t->da -= t->da >> 3;
    t->frame++;
}

void tifa_dolphin_column_task(void)
{
    TifaPiece *t = (TifaPiece *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vz = t->a;
    scale.vy = t->b;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = tifa_column_model;
    DRAW->flags = 8;
    DRAW->shade = 0x80;
    DRAW->uv = 0;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    if (t->frame >= t->x1A)
        DRAW->shade = 0x80 - 0x80 / (t->x18 - t->x1A) * (t->frame - t->x1A);
    tifa_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, tifa_packet);
    if (t->frame >= t->x18)
        t->state = -1;
    if (D_80062D98)
        return;
    t->a += t->da;
    t->da -= t->da >> 3;
    t->b += t->db;
    t->frame++;
}

/* The game keeps the scratchpad (0x1F800000) in s2 for the first store and the call; ours folds it to constants. */
#ifdef NON_MATCHING
void tifa_dolphin_task(void)
{
    TifaPiece *t = (TifaPiece *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;
    TifaMorph *mo;
    int f, k;

    rot.vx = t->x18;
    rot.vy = D_801518E4[tifa_attacker].node.rot.vy + 0x800;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    f = t->frame;
    if (f > 12)
        f = 12;
    mo = MORPH;
    mo->frame = tifa_dolphin_frames[f];
    mo->part = tifa_dolphin_part;
    mo->depth = 12;
    mo->ot = D_801517C0->ot;
    mo->packet = tifa_packet;
    k = 0;
    if (t->frame >= t->start)
        k = 0x1000 / (t->end - t->start) * (t->frame - t->start);
    SetFarColor(0, 0, 0);
    tifa_packet = tifa_draw_morph(mo, k);
    if (t->frame >= t->end)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->a;
    t->pos.vy += t->da;
    t->pos.vz += t->b;
    t->da += t->db;
    if (t->da > 0)
        t->da >>= 2;
    t->db += t->db / 14;
    if (t->frame >= 8) {
        t->x18 += t->x1A;
        t->x1A += 5;
    }
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/tifa/nonmatchings/tifa", tifa_dolphin_task);
#endif

/* Register allocation: the right instructions in other saved registers (the game spills one value to the stack). */
#ifdef NON_MATCHING
void tifa_dolphin_blow(void)
{
    TifaMove *t;
    TifaPiece *p;
    int size, d, i;
    int spread, span, up, rise, drop;

    if (D_80062D98)
        return;
    t = (TifaMove *)&D_80162978[D_8015169C];
    battle_bone_position(tifa_attacker, 1, &tifa_attacker_pos);
    if (t->frame == 10) {
        size = D_801518E4[tifa_attacker].size + 0x32;
        i = D_801518E4[tifa_attacker].node.rot.vy;
        if (size > 0x640)
            size = 0x640;
        if (size < 0x100)
            size = 0x100;
        t->xC = size;
        p = (TifaPiece *)&D_80162978[battle_task_start(tifa_dolphin_task)];
        span = size * 300;
        d = -(span / 256);
        p->pos.vx = tifa_attacker_pos.vx + (d * rsin(i) >> 12);
        p->pos.vz = tifa_attacker_pos.vz + (d * rcos(i) >> 12);
        p->pos.vy -= size * 400 / 256;
        p->a = (tifa_attacker_pos.vx - p->pos.vx) / 20;
        p->da = -(size * 480) / 256;
        p->b = (tifa_attacker_pos.vz - p->pos.vz) / 20;
        p->db = size * 60 / 256;
        p->scale = size * 16;
        p->x18 = 0;
        p->x1A = 5;
        p->end = 20;
        p->start = 14;
        p = (TifaPiece *)&D_80162978[battle_task_start(tifa_dolphin_column_task)];
        p->pos.vx = tifa_attacker_pos.vx + (d * rsin(i) >> 12);
        p->pos.vy = 0;
        p->pos.vz = tifa_attacker_pos.vz + (d * rcos(i) >> 12);
        p->b = (size << 12) / 750;
        p->a = p->da = p->b / 3;
        p->db = -(p->b / 24);
        p->x18 = 20;
        p->x1A = 14;
        p = (TifaPiece *)&D_80162978[battle_task_start(tifa_dolphin_ring_task)];
        p->pos.vx = tifa_attacker_pos.vx + (d * rsin(i) >> 12);
        p->pos.vy = 0;
        p->pos.vz = tifa_attacker_pos.vz + (d * rcos(i) >> 12);
        p->x18 = 20;
        p->x1A = 14;
        p->a = p->da = (size << 12) / 1350;
        battle_sound(0x20, battle_pan_of(&tifa_attacker_pos), 0x196);
    }
    if (t->frame >= 10 && t->frame < 14) {
        size = D_801518E4[tifa_attacker].size;
        i = D_801518E4[tifa_attacker].node.rot.vy;
        if (size > 0x4F2)
            size = 0x4F2;
        if (size < 0x100)
            size = 0x100;
        d = -(t->xC * 300 / 256);
        tifa_spot.vx = tifa_attacker_pos.vx + (d * rsin(i) >> 12);
        tifa_spot.vz = tifa_attacker_pos.vz + (d * rcos(i) >> 12);
        spread = size * 580 / 256;
        span = spread * 2;
        up = size * 470 / 256;
        rise = size * 58 / 256;
        drop = size * 300 / 256;
        for (i = 0; i < 18; i++) {
            p = (TifaPiece *)&D_80162978[battle_task_start(tifa_dolphin_drop_task)];
            p->pos.vx = tifa_spot.vx + rand() % span - spread;
            p->pos.vy = -(rand() % drop);
            p->pos.vz = tifa_spot.vz + rand() % span - spread;
            p->da = -(up + rand() % (up >> 2));
            p->db = rise + rand() % (rise >> 2);
            d = rand() % 1280 + 0x700;
            p->end = 10;
            p->scale = size * (d * 8) >> 12;
            p->start = rand() % 4;
        }
    }
    if (t->frame >= tifa_splash_frames[0] && t->frame <= tifa_splash_frames[5]) {
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &tifa_spot);
        for (i = 0; i < 6; i++) {
            if (t->frame == tifa_splash_frames[i]) {
                p = (TifaPiece *)&D_80162978[battle_task_start(tifa_burst_task)];
                p->pos.vx = tifa_spot.vx + rand() % 500 - 250;
                p->pos.vy = tifa_splash_heights[i];
                p->pos.vz = tifa_spot.vz + rand() % 500 - 250;
                size = rand() % 1024 + 0xD00;
                p->a = size * 2457 >> 12;
            }
        }
    }
    if (t->frame == 10 || t->frame == 16) {
        battle_start_bone_sprites(tifa_attacker);
        tifa_hit_flashes(1);
    }
    if (t->frame == 11)
        battle_queue_target_hit(t->target);
    if (t->frame >= 23)
        t->state = -1;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/tifa/nonmatchings/tifa", tifa_dolphin_blow);
#endif

void tifa_meteor_ring_task(void)
{
    TifaPiece *t = (TifaPiece *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->a;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = tifa_meteor_ring_model;
    DRAW->flags = 8;
    DRAW->shade = 0x80;
    DRAW->uv = 0;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    if (t->frame >= t->x1A)
        DRAW->shade = 0x80 - 0x80 / (t->x18 - t->x1A) * (t->frame - t->x1A);
    tifa_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, tifa_packet);
    if (t->frame >= t->x18)
        t->state = -1;
    if (D_80062D98)
        return;
    t->a += t->da;
    t->da -= t->da / 6;
    t->frame++;
}

void tifa_meteor_spin_task(void)
{
    TifaPiece *t = (TifaPiece *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = t->b;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->a;
    scale.vy += t->a >> 2;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = tifa_meteor_spin_model;
    DRAW->flags = 8;
    DRAW->shade = 0x80;
    DRAW->uv = 0;
    DRAW->tpage = 0x20;
    DRAW->clut = t->clut;
    if (t->frame >= t->x1A)
        DRAW->shade = 0x80 - 0x80 / (t->x18 - t->x1A) * (t->frame - t->x1A);
    tifa_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, tifa_packet);
    if (t->frame >= t->x18)
        t->state = -1;
    if (D_80062D98)
        return;
    t->a += t->da;
    t->da -= t->da / 6;
    t->b += t->db;
    t->db -= t->db / 6;
    t->frame++;
}

void tifa_meteor_streak_task(void)
{
    TifaStreak *t = (TifaStreak *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m, turn;
    VECTOR scale, dir, axis;
    SVECTOR p;
    int len;

    p = D_801518E4[t->target].node.pos;
    dir.vx = tifa_hold_pos.vx - D_801518E4[t->target].node.pos.vx;
    dir.vy = tifa_hold_pos.vy - D_801518E4[t->target].node.pos.vy;
    dir.vz = tifa_hold_pos.vz - D_801518E4[t->target].node.pos.vz;
    VectorNormal(&dir, &dir);
    tifa_axis_matrix(tifa_turn_between(&tifa_up, &dir, &axis), &turn, &axis);
    len = (short)(t->size / 3) * 2;
    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = p.vx + (len * dir.vx >> 12);
    m.t[1] = p.vy + (len * dir.vy >> 12) - tifa_hold_top.vy + tifa_hold_bottom.vy;
    m.t[2] = p.vz + (len * dir.vz >> 12);
    MulMatrix2(&turn, &m);
    scale.vx = scale.vy = scale.vz = (t->size << 12) / 840;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = tifa_streak_model;
    DRAW->flags = 8;
    DRAW->shade = 0x80;
    DRAW->uv = 0;
    DRAW->tpage = 0x20;
    DRAW->clut = (t->frame & 1) << 6;
    tifa_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, tifa_packet);
    if (t->frame >= t->end)
        t->state = -1;
    if (!D_80062D98)
        t->frame++;
}

void tifa_meteor_hold_task(void)
{
    TifaMove *t;
    SVECTOR v;
    SVECTOR unused; /* the game's frame has room for it */
    int i, j;

    if (D_80062D98)
        return;
    t = (TifaMove *)&D_80162978[D_8015169C];
    if (!t->frame) {
        tifa_bones_height(t->target, &tifa_hold_top.vy, &tifa_hold_bottom.vy);
        tifa_attacker_pos = D_801518E4[tifa_attacker].node.pos;
        t->x10[0] = 0x348;
        t->x10[1] = 0x1D2;
        tifa_hold_pos = D_801518E4[t->target].node.pos;
        tifa_hold_rot = D_801518E4[t->target].node.rot;
        tifa_hold_flags = D_801518E4[t->target].flags25;
        D_801518E4[t->target].flags25 |= 0x11;
        tifa_lifted_count = 0;
        for (i = 0; i < 10; i++) {
            if (i != t->target && D_801518E4[i].node.pos.vx == tifa_hold_pos.vx &&
                D_801518E4[i].node.pos.vz == tifa_hold_pos.vz) {
                tifa_lifted_flags[i] = D_801518E4[i].flags25;
                D_801518E4[i].flags25 |= 0x11;
                tifa_lifted[tifa_lifted_count] = i;
                tifa_lifted_count++;
            }
        }
        for (i = 0; i < tifa_lifted_count; i++) {
            tifa_bones_height(tifa_lifted[i], &v.vx, &v.vz);
            if (v.vx < tifa_hold_top.vy)
                tifa_hold_top.vy = v.vx;
            if (tifa_hold_bottom.vy < v.vz)
                tifa_hold_bottom.vy = v.vz;
        }
        t->frame++;
        return;
    }
    v.vx = 0;
    v.vy = 0;
    v.vz = -100;
    tifa_bone_point(&D_801518E4[tifa_attacker].bones[32].m, &v, &tifa_hands);
    if (t->frame >= 31) {
        if (t->frame < 36) {
            D_801518E4[tifa_attacker].node.pos.vy -= t->x10[0];
            tifa_hands.vy -= t->x10[0];
        } else if (t->frame >= 48) {
            if (t->frame < 57)
                D_801518E4[tifa_attacker].node.pos.vy += t->x10[1];
        }
    }
    D_800D3544 = tifa_hold_pos.vy;
    D_800D3546 = tifa_hold_bottom.vy;
    if (t->frame >= 8) {
        if (t->frame < 19) {
            D_801518E4[t->target].node.pos = tifa_hands;
            D_801518E4[t->target].node.pos.vy -= -tifa_hold_pos.vy + tifa_hold_bottom.vy;
        } else if (t->frame < 45) {
            D_801518E4[t->target].node.pos = tifa_hands;
            D_801518E4[t->target].node.pos.vy -= -tifa_hold_pos.vy + tifa_hold_bottom.vy;
            D_801518E4[t->target].node.rot.vy = D_800FA6D8[tifa_attacker].bones[0].rot.vz;
            if (t->frame == 30)
                D_801518E4[t->target].node.pos.vy -= t->x10[0];
            if (t->frame == 44) {
                t->pos = D_801518E4[t->target].node.pos;
                t->pos.vy -= tifa_hold_bottom.vy;
                tifa_lift.vx = (tifa_hold_pos.vx - D_801518E4[t->target].node.pos.vx) / 5;
                tifa_lift.vy = -D_801518E4[t->target].node.pos.vy / 5;
                tifa_lift.vz = (tifa_hold_pos.vz - D_801518E4[t->target].node.pos.vz) / 5;
            }
        } else if (t->frame < 50) {
            t->pos.vx += tifa_lift.vx;
            t->pos.vy += tifa_lift.vy;
            t->pos.vz += tifa_lift.vz;
            D_801518E4[t->target].node.pos = t->pos;
            D_801518E4[t->target].node.pos.vy += tifa_hold_top.vy + tifa_hold_bottom.vy;
            D_801518E4[t->target].node.rot.vx = 0x800;
        } else {
            D_801518E4[t->target].node.pos = tifa_hold_pos;
            D_801518E4[t->target].node.pos.vy = tifa_hold_top.vy;
            D_801518E4[t->target].node.rot.vx = 0x800;
            D_801518E4[t->target].node.rot.vy += (60 - t->frame) << 7;
        }
    }
    for (i = 0; i < tifa_lifted_count; i++) {
        D_801518E4[tifa_lifted[i]].node.pos = D_801518E4[t->target].node.pos;
        D_801518E4[tifa_lifted[i]].node.rot = D_801518E4[t->target].node.rot;
    }
    if (t->frame >= 60) {
        D_801518E4[tifa_attacker].node.pos.vy = tifa_attacker_pos.vy;
        D_801518E4[t->target].node.pos = tifa_hold_pos;
        D_801518E4[t->target].node.rot = tifa_hold_rot;
        if (!(tifa_hold_flags & 0x10))
            D_801518E4[t->target].flags25 &= ~0x10;
        if (!(tifa_hold_flags & 1))
            D_801518E4[t->target].flags25 &= ~1;
        for (i = 0; i < tifa_lifted_count; i++) {
            j = tifa_lifted[i];
            D_801518E4[j].node.pos = tifa_hold_pos;
            D_801518E4[j].node.rot = tifa_hold_rot;
            if (!(tifa_lifted_flags[j] & 0x10))
                D_801518E4[j].flags25 &= ~0x10;
            if (!(tifa_lifted_flags[j] & 1))
                D_801518E4[j].flags25 &= ~1;
        }
        t->state = -1;
    }
    t->frame++;
}
extern unsigned char tifa_lifted_flags[10];             /* their flags25, kept */

/* Meteor Strike: the streak (45) and the rocks' splash (50), the dust (50 to 60), the hit at 55; the camera shakes
 * from 49. */
#ifdef NON_MATCHING
/* The dust's divisor: the game adds 220 to the product before the rand() % 300, GCC folds it the other way (a dozen forms tried). */
void tifa_meteor_strike_task(void)
{
    TifaMove *t;
    TifaPiece *p;
    int n;

    if (D_80062D98)
        return;
    t = (TifaMove *)&D_80162978[D_8015169C];
    if (!t->frame) {
        p = (TifaPiece *)&D_80162978[battle_task_start(tifa_meteor_hold_task)];
        ((TifaMove *)p)->target = t->target;
    }
    if (t->frame == 9)
        battle_sound(0x20, battle_pan_of(&tifa_hands), 0x15);
    else if (t->frame == 31)
        battle_sound(0x20, battle_pan_of(&tifa_hands), 0x21);
    if (t->frame == 45) {
        p = (TifaPiece *)&D_80162978[battle_task_start(tifa_meteor_streak_task)];
        n = D_801518E4[t->target].size + 680;
        if (n > 1900)
            n = 1900;
        ((TifaStreak *)p)->size = t->xC = n;
        ((TifaStreak *)p)->target = t->target;
        ((TifaStreak *)p)->end = 5;
    }
    if (t->frame == 50) {
        p = (TifaPiece *)&D_80162978[battle_task_start(tifa_meteor_spin_task)];
        p->pos = tifa_hold_pos;
        p->pos.vy = 0;
        p->a = p->da = (t->xC << 12) / 2700;
        p->b = rand() % 4096;
        p->db = rand() % 180 + 262;
        p->clut = 0;
        p->x18 = 18;
        p->x1A = 12;
        p = (TifaPiece *)&D_80162978[battle_task_start(tifa_meteor_spin_task)];
        p->pos = tifa_hold_pos;
        p->pos.vy = 0;
        p->a = p->da = (t->xC << 12) / 3300;
        p->b = rand() % 4096;
        p->db = -(rand() % 180 + 262);
        p->clut = 0x40;
        p->x18 = 18;
        p->x1A = 12;
        p = (TifaPiece *)&D_80162978[battle_task_start(tifa_meteor_ring_task)];
        p->pos = tifa_hold_pos;
        p->pos.vy = 0;
        p->a = p->da = (t->xC << 12) / 3390;
        p->x18 = 18;
        p->x1A = 12;
        battle_sound(0x20, battle_pan_of(&tifa_hold_pos), 0xFA);
    }
    if (t->frame >= 50 && t->frame <= 60 && t->frame & 1) {
        p = (TifaPiece *)&D_80162978[battle_task_start(tifa_ring_slowing_task)];
        p->pos.vx = tifa_hold_pos.vx;
        p->pos.vz = tifa_hold_pos.vz;
        n = (t->frame - 50) * (rand() % 55 + 190) + 290;
        p->pos.vy = -(t->xC * n / 800);
        n = rand() % 300 + ((t->frame - 50) * (rand() % 25) + 220);
        p->a = p->da = (t->xC << 12) / n / 4;
        p->db = 5;
        p->x18 = 10;
        p->x1A = 4;
    }
    if (t->frame == 28 || t->frame == 58) {
        battle_start_bone_sprites(tifa_attacker);
        tifa_hit_flashes(1);
        tifa_hit_flashes(0);
    }
    if (t->frame >= 49 && t->frame < 57)
        D_800FA63C.pos.vy = (t->frame & 1) * 250;
    if (t->frame == 55)
        battle_queue_target_hit(t->target);
    if (t->frame >= 60) {
        D_800FA63C.pos.vy = 0;
        t->state = -1;
    }
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/tifa/nonmatchings/tifa", tifa_meteor_strike_task);
#endif

void tifa_fist_trail_task(void)
{
    TifaScratch *s = (TifaScratch *)0x1F800000;
    TifaFistTrail *t = (TifaFistTrail *)&D_80162978[D_8015169C];
    TifaTrail *r0 = &tifa_trails[t->trail], *r1 = &tifa_trails[t->trail + 1], *r2 = &tifa_trails[t->trail + 2];
    SVECTOR *h0 = tifa_trail_places[t->trail], *h1 = tifa_trail_places[t->trail + 1], *h2 = tifa_trail_places[t->trail + 2];
    int i, j, n, last;

    if (!D_80062D98 && t->frame < t->end) {
        s->off.vx = -170;
        s->off.vy = 0;
        s->off.vz = -130;
        tifa_bone_point(&D_801518E4[tifa_attacker].bones[32].m, &s->off, &h0[r0->head]);
        tifa_trail_add(r0, &h0[r0->head]);
        s->off.vx = -110;
        s->off.vy = -120;
        s->off.vz = -130;
        tifa_bone_point(&D_801518E4[tifa_attacker].bones[32].m, &s->off, &h1[r1->head]);
        tifa_trail_add(r1, &h1[r1->head]);
        s->off.vx = -110;
        s->off.vy = 120;
        s->off.vz = -130;
        tifa_bone_point(&D_801518E4[tifa_attacker].bones[32].m, &s->off, &h2[r2->head]);
        tifa_trail_add(r2, &h2[r2->head]);
    }
    if (!t->frame) {
        t->frame++;
        return;
    }
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    s->far = 0x201010;
    s->col = s->out = 0x60000;
    s->far2 = 0x785858;
    s->col2 = s->out2 = 0x280202;
    i = r0->tail;
    last = r0->count - 1;
    tifa_project3(s, r1->points[i], r2->points[i], r0->points[i]);
    for (n = 1; n <= last; n++, i++) {
        if (i >= r0->size)
            i = 0;
        j = i + 1;
        if (j >= r0->size)
            j = 0;
        s->sxy_prev[0] = s->sxy[0];
        s->sxy_prev[1] = s->sxy[1];
        s->sxy_prev[2] = s->sxy[2];
        s->z_prev = s->z;
        s->out_prev = s->out;
        s->out2_prev = s->out2;
        tifa_project3(s, r1->points[j], r2->points[j], r0->points[j]);
        tifa_ribbon_step(s, n, last);
    }
    if (D_80062D98)
        return;
    if (t->frame >= t->end) {
        r0->tail++;
        r1->tail++;
        r2->tail++;
        r0->count--;
        r1->count--;
        r2->count--;
        if (r0->tail >= r0->size)
            r0->tail = r1->tail = r2->tail = 0;
        if (!r0->count)
            t->state = -1;
    }
    t->frame++;
}

/* Throws the target (and whoever stands in its place) up turning, drops it and shakes the camera; puts it all back at
 * frame 31. */
void tifa_throw_task(void)
{
    TifaThrow *t;
    SVECTOR d, o, p;
    MATRIX m;
    int i, k;

    if (D_80062D98)
        return;
    t = (TifaThrow *)&D_80162978[D_8015169C];
    if (!t->frame) {
        tifa_hold_pos = D_801518E4[t->target].node.pos;
        tifa_hold_rot = D_801518E4[t->target].node.rot;
        tifa_hold_flags = D_801518E4[t->target].flags25;
        D_801518E4[t->target].flags25 |= 0x11;
        tifa_lifted_count = 0;
        for (i = 0; i < 10; i++) {
            if (i != t->target && D_801518E4[i].node.pos.vx == tifa_hold_pos.vx &&
                D_801518E4[i].node.pos.vz == tifa_hold_pos.vz) {
                tifa_lifted_flags[i] = D_801518E4[i].flags25;
                D_801518E4[i].flags25 |= 0x11;
                tifa_lifted[tifa_lifted_count] = i;
                tifa_lifted_count++;
            }
        }
        tifa_bones_height(t->target, &tifa_hold_top.vx, &tifa_hold_bottom.vx);
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &tifa_target_bone);
        t->spin_x = rand() % 180 + 168;
        t->spin_z = rand() % 208 + 150;
        t->fall = -(rand() % 100 + 650);
        t->pull = rand() % 14 + 38;
        tifa_lift.vy = tifa_hold_pos.vy;
    } else {
        tifa_lift.vy += t->fall;
        t->fall += t->pull;
        t->pull += t->pull >> 4;
        D_801518E4[t->target].node.rot.vx += t->spin_x;
        D_801518E4[t->target].node.rot.vz += t->spin_z;
        RotMatrixYXZ(&D_801518E4[t->target].node.rot, &m);
        d.vx = tifa_target_bone.vx - tifa_hold_pos.vx;
        d.vy = tifa_target_bone.vy - tifa_hold_pos.vy;
        d.vz = tifa_target_bone.vz - tifa_hold_pos.vz;
        ApplyMatrixSV(&m, &d, &o);
        p.vx = tifa_hold_pos.vx + d.vx - o.vx;
        p.vy = tifa_hold_pos.vy + d.vy - o.vy + tifa_lift.vy - tifa_target_bone.vy;
        p.vz = tifa_hold_pos.vz + d.vz - o.vz;
        if (tifa_lift.vy < tifa_hold_pos.vy) {
            if (t->spin_x)
                D_801518E4[t->target].node.pos = p;
        } else if (t->spin_x && t->spin_z) {
            D_801518E4[t->target].node.pos = tifa_hold_pos;
            D_801518E4[t->target].node.pos.vy = tifa_hold_top.vy;
            D_801518E4[t->target].node.rot.vx = 0x800;
            D_801518E4[t->target].node.rot.vy = (t->spin_x + t->spin_z) << 2;
            D_801518E4[t->target].node.rot.vz = 0;
            t->spin_x = t->spin_z = 0;
            battle_queue_target_hit(t->target);
        }
        if (t->spin_z < 6) {
            D_800FA63C.pos.vy = (t->frame & 1) * 300;
            t->spin_z++;
        } else if (t->spin_z < 8 && !(t->frame & 1))
            D_800FA63C.pos.vy = 0;
        for (i = 0; i < tifa_lifted_count; i++) {
            D_801518E4[tifa_lifted[i]].node.pos = D_801518E4[t->target].node.pos;
            D_801518E4[tifa_lifted[i]].node.rot = D_801518E4[t->target].node.rot;
        }
        if (t->frame >= 31) {
            D_800FA63C.pos.vy = 0;
            D_801518E4[t->target].node.pos = tifa_hold_pos;
            D_801518E4[t->target].node.rot = tifa_hold_rot;
            if (!(tifa_hold_flags & 0x10))
                D_801518E4[t->target].flags25 &= ~0x10;
            if (!(tifa_hold_flags & 1))
                D_801518E4[t->target].flags25 &= ~1;
            for (i = 0; i < tifa_lifted_count; i++) {
                k = tifa_lifted[i];
                D_801518E4[k].node.pos = tifa_hold_pos;
                D_801518E4[k].node.rot = tifa_hold_rot;
                if (!(tifa_lifted_flags[k] & 0x10))
                    D_801518E4[k].flags25 &= ~0x10;
                if (!(tifa_lifted_flags[k] & 1))
                    D_801518E4[k].flags25 &= ~1;
            }
            t->state = -1;
        }
    }
    t->frame++;
}

void tifa_rock_task(void)
{
    TifaRock *t = (TifaRock *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m, shadow;
    VECTOR scale;
    int s, room;

    rot.vx = t->rx;
    rot.vy = 0;
    rot.vz = t->rz;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->scale;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = tifa_rock_models[t->model];
    DRAW->flags = 0x80;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    SetFarColor(0, 0, 0);
    tifa_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, tifa_packet);
    /* The shadow goes in BATTLE.X's own packet buffer, while it has room. */
    room = 0x184000;
    if (!D_800F8368)
        room = 0x168000;
    room += 0x1B000;
    if (((int)D_80163C74 & 0x7FFFFFFF) < room) {
        rot.vx = 0;
        rot.vy = t->pos.pad;
        rot.vz = 0;
        RotMatrix(&rot, &shadow);
        shadow.t[0] = t->pos.vx;
        shadow.t[1] = 0;
        shadow.t[2] = t->pos.vz;
        if (t->frame < t->end - 4)
            s = t->scale;
        else
            s = t->scale - t->scale / 4 * (4 - t->end + t->frame);
        scale.vx = scale.vz = s;
        scale.vy = 0;
        ScaleMatrix(&shadow, &scale);
        CompMatrix(&D_800FA63C.m, &shadow, &shadow);
        SetRotMatrix(&shadow);
        SetTransMatrix(&shadow);
        DRAW->model = tifa_rock_models[t->model];
        DRAW->flags = 0x80;
        DRAW->shade = 0x1000;
        DRAW->uv = 0;
        DRAW->tpage = 0x20;
        DRAW->clut = 0;
        SetFarColor(0, 0, 0);
        D_80163C74 = battle_draw_part(DRAW, D_801517C0->ot, 12, D_80163C74);
    }
    if (t->pos.vy > 0)
        t->state = -1;
    if (t->frame >= t->end)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vy += t->vy;
    t->vy += t->fall;
    t->fall += t->fall >> 4;
    t->rx += t->spin_x;
    t->rz += t->spin_z;
    t->frame++;
}

/* A ring of Final Heaven's blast, turning by b; its height from pos.pad. */
void tifa_heaven_ring_task(void)
{
    TifaPiece *t = (TifaPiece *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = t->b;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vz = t->a;
    scale.vy = t->pos.pad;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = tifa_heaven_ring_model;
    DRAW->flags = 0x88;
    DRAW->uv = 0;
    DRAW->shade = 0;
    DRAW->tpage = 0;
    DRAW->clut = 0;
    if (t->frame >= t->x1A)
        DRAW->shade = 0x1000 / (t->x18 - t->x1A) * (t->frame - t->x1A);
    SetFarColor(0, 0, 0);
    tifa_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, tifa_packet);
    if (t->frame >= t->x18)
        t->state = -1;
    if (D_80062D98)
        return;
    t->a += t->da;
    t->da -= t->da / 6;
    t->b += t->db;
    t->frame++;
}

/* Final Heaven's dome. */
void tifa_dome_task(void)
{
    TifaPiece *t = (TifaPiece *)&D_80162978[D_8015169C];
    SVECTOR rot;
    MATRIX m;
    VECTOR scale;

    rot.vx = 0;
    rot.vy = t->b;
    rot.vz = 0;
    RotMatrix(&rot, &m);
    m.t[0] = t->pos.vx;
    m.t[1] = t->pos.vy;
    m.t[2] = t->pos.vz;
    scale.vx = scale.vy = scale.vz = t->a;
    ScaleMatrix(&m, &scale);
    CompMatrix(&D_800FA63C.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    DRAW->model = tifa_dome_model;
    DRAW->flags = 8;
    DRAW->shade = 0x80;
    DRAW->uv = 0;
    DRAW->tpage = 0x20;
    DRAW->clut = 0;
    if (t->frame >= t->x1A)
        DRAW->shade = 0x80 - 0x80 / (t->x18 - t->x1A) * (t->frame - t->x1A);
    tifa_packet = battle_draw_part(DRAW, D_801517C0->ot, 12, tifa_packet);
    if (t->frame >= t->x18)
        t->state = -1;
    if (D_80062D98)
        return;
    t->a += t->da;
    t->da -= t->da / 6;
    t->frame++;
}

void tifa_glow_task(void)
{
    TifaGlow *t = (TifaGlow *)&D_80162978[D_8015169C];
    unsigned int rgb0, far0, rgb1, far1;
    int dq;

    if (t->frame < 12) {
        if (!D_80062D98)
            t->frame++;
        return;
    }
    dq = 0;
    if (t->frame >= 84)
        dq = (t->frame - 84) << 10;
    rgb0 = 0x108888;
    rgb1 = 0x404;
    SetFarColor(0, 0, 0);
    DpqColor((CVECTOR *)&rgb0, dq, (CVECTOR *)&far0);
    DpqColor((CVECTOR *)&rgb1, dq, (CVECTOR *)&far1);
    battle_place_scaled(&tifa_hands, t->size, -(t->size >> 4));
    tifa_draw_fan(FAN, 32, far0, far1);
    if (t->frame >= 88)
        t->state = -1;
    if (D_80062D98)
        return;
    if (t->frame < 18)
        t->size += t->grow;
    else if (t->frame < 68) {
        t->size += rsin(t->phase) * 240 >> 12;
        t->phase += 0x17C;
    } else {
        t->size -= t->size >> 3;
        if (t->size < 0)
            t->size = 0;
    }
    t->frame++;
}

#ifdef NON_MATCHING
/* Register allocation: the game keeps rgb in s1 and the line in s2, this C the other way round; the paused step's loads are scheduled differently. */
void tifa_spark_task(void)
{
    TifaHeavenSpark *t = (TifaHeavenSpark *)&D_80162978[D_8015169C];
    VECTOR d;
    SVECTOR tail;
    long p, flag;
    LINE_G2 *l;
    unsigned int rgb;
    int len, z;

    d.vx = tifa_hands.vx - t->pos.vx;
    d.vy = tifa_hands.vy - t->pos.vy;
    d.vz = tifa_hands.vz - t->pos.vz;
    len = SquareRoot0(VectorNormal(&d, &d));
    tail.vx = t->pos.vx + (-t->tail * d.vx >> 12);
    tail.vy = t->pos.vy + (-t->tail * d.vy >> 12);
    tail.vz = t->pos.vz + (-t->tail * d.vz >> 12);
    rgb = (t->green + 0x38) << 8 | 0x200020;
    SetRotMatrix(&D_800FA63C.m);
    SetTransMatrix(&D_800FA63C.m);
    l = tifa_packet;
    z = RotTransPers(&t->pos, (long *)&l->x0, &p, &flag);
    RotTransPers(&tail, (long *)&l->x1, &p, &flag);
    setlen(l, 4);
    *(unsigned int *)&l->r1 = rgb;
    *(unsigned int *)&l->r0 = rgb;
    l->code = 0x52;
    addPrim(D_801517C0->ot + (z >> 2), l);
    l++;
    tifa_packet = l;
    t->last = t->dist;
    t->dist = len;
    if (len < 60 || t->last < t->dist || t->tail < 0)
        t->state = -1;
    if (D_80062D98)
        return;
    t->pos.vx += t->speed * d.vx >> 12;
    t->pos.vy += t->speed * d.vy >> 12;
    t->pos.vz += t->speed * d.vz >> 12;
    t->green++;
    t->frame++;
    t->tail -= t->slow;
    t->slow += t->slow >> 3;
}
#else
INCLUDE_ASM("asm/magic/tifa/nonmatchings/tifa", tifa_spark_task);
#endif

/* Final Heaven: the fist glows (from 0) and draws in sparks (12 to 62); at 68 the stage halts and the screen is
 * copied, the burst flies (68 to 70); the attacker steps in (84 to 86); the blow at 82 trails the fist, at 85 the
 * flash, at 89 the dome, the rings, the rocks and the throw; the camera shakes 85 to 94; the stage fades back from
 * 117, the end at 125. */
#ifdef NON_MATCHING
/* Register allocation shifted by one s register throughout, and rand() % n + c terms the game keeps grouped (as in tifa_meteor_strike_task) are folded. */
void tifa_final_heaven_task(void)
{
    /* The glow, the sparks, the flash, the dome, the rings and the trail all through p, as TifaPiece. */
    TifaHeaven *t;
    TifaShard *sh;
    TifaPiece *p;
    TifaRock *rk;
    BattleHitRequest *r;
    VECTOR d, e;
    SVECTOR fist;
    MATRIX m;
    RECT box;
    int i, k, n, half, model, fade;

    fist.vx = 0;
    fist.vy = 0;
    fist.vz = -180;
    tifa_bone_point(&D_801518E4[tifa_attacker].bones[32].m, &fist, &tifa_hands);
    if (D_80062D98)
        return;
    t = (TifaHeaven *)&D_80162978[D_8015169C];
    if (!t->frame) {
        p = (TifaPiece *)&D_80162978[battle_task_start(tifa_glow_task)];
        p->a = 0;
        p->da = 150;
        p->b = 0;
        tifa_fan_rim(32, 0x400);
    }
    if (t->frame == 12)
        battle_sound(0x20, battle_pan_of(&tifa_hands), 0x241);
    if (t->frame >= 12 && t->frame < 62) {
        for (i = 0; i < 6; i++) {
            if (D_80162080 >= 90)
                break;
            p = (TifaPiece *)&D_80162978[battle_task_start(tifa_spark_task)];
            p->pos = tifa_hands;
            d.vx = rand() % 4096 - 0x800;
            d.vy = rand() % 4096 - 0x800;
            d.vz = rand() % 4096 - 0x800;
            VectorNormal(&d, &d);
            k = t->frame * 9 + (rand() % 240 + 350);
            p->pos.vx += k * d.vx >> 12;
            p->pos.vy += k * d.vy >> 12;
            p->pos.vz += k * d.vz >> 12;
            p->a = rand() % 100 + 210;
            p->da = (t->frame >> 1) + (rand() % 16 + 16);
            p->b = (t->frame >> 1) + (rand() % 26 + 22);
            p->x1A = p->x18 = 10000;
            p->db = (t->frame >> 1) + (rand() % 56 + 10);
        }
    }
    if (t->frame == 68) {
        for (i = 0; i < 10; i++)
            D_80151200[i].flagsC |= 2;
        battle_bone_position(t->target, D_801518E4[t->target].bone[0], &t->pos);
        k = D_801518E4[t->target].size + 300;
        if (k < 1000)
            k = 1000;
        if (k > 1900)
            k = 1900;
        t->size = k + (k >> 1);
        box.x = t->pos.vx;
        box.h = box.w = k * 2;
        box.y = t->pos.vz;
        tifa_draw_picture(&box, &tifa_burst_rect);
        battle_bone_position(tifa_attacker, D_801518E4[tifa_attacker].bone[0], &tifa_attacker_pos);
        tifa_step_x = (t->pos.vx - tifa_attacker_pos.vx) / 3;
        tifa_step_z = (t->pos.vz - tifa_attacker_pos.vz) / 3;
        r = battle_new_hit_request(7);
        r->x10 = 0x1A;
        r->dest = tifa_tim;
    }
    if (t->frame >= 68 && t->frame < 71) {
        tifa_spot = tifa_hands;
        for (i = 0; i < 7; i++) {
            sh = (TifaShard *)&D_80162978[battle_task_start(tifa_swirl_task)];
            sh->x1C = 10;
            sh->x1E = 1;
            d.vx = rand() % 4096 - 0x800;
            d.vy = rand() % 4096 - 0x800;
            d.vz = rand() % 4096 - 0x800;
            VectorNormal(&d, &d);
            sh->dir.vx = d.vx;
            sh->dir.vy = d.vy;
            sh->dir.vz = d.vz;
            sh->dir.pad = rand() % 96 + 126;
            sh->x16 = sh->x14 = (rand() % 300 + 1000) / sh->x1C;
            sh->x1A = 0;
            sh->x18 = 4500;
            e.vx = -d.vy - d.vz;
            e.vy = d.vx - d.vz;
            e.vz = d.vx + d.vy;
            VectorNormal(&e, &e);
            tifa_axis_matrix(rand() % 4096, &m, &d);
            ApplyMatrixLV(&m, &e, &e);
            sh->ax = e.vx;
            sh->ay = e.vy;
            sh->az = e.vz;
        }
    }
    if (t->frame == 80) {
        battle_wait_flag();
        battle_queue_tim(tifa_tim, 0, 0, 0);
    }
    if (t->frame == 82) {
        for (i = 0; i < 10; i++)
            D_80151200[i].flagsC &= ~2;
    }
    if (t->frame == 85) {
        p = (TifaPiece *)&D_80162978[battle_task_start(tifa_burst2_task)];
        p->pos = t->pos;
        p->a = (t->size * 3 << 12) / 1000;
    }
    if (t->frame == 89) {
        p = (TifaPiece *)&D_80162978[battle_task_start(tifa_dome_task)];
        p->pos = t->pos;
        p->pos.vy = 0;
        p->a = p->da = (t->size << 12) / 4290;
        p->b = rand() % 4096;
        p->x18 = 18;
        p->x1A = 12;
        for (i = 0; i < 3; i++) {
            n = rand() % 100;
            k = t->size + (i * (n + 100) + 100) + rand() % 200;
            p = (TifaPiece *)&D_80162978[battle_task_start(tifa_heaven_ring_task)];
            p->pos = t->pos;
            p->pos.vy = -(i * (n * 4 + 700) + (rand() % 650 + 500));
            p->pos.pad = 2293;
            p->a = p->da = (k << 12) / 3750;
            p->b = rand() % 4096;
            p->db = rand() % 64 + 46;
            p->x18 = 18;
            p->x1A = 12;
        }
        battle_sound(0x20, battle_pan_of(&t->pos), 0x176);
    }
    if (t->frame >= 89 && t->frame < 95) {
        half = t->size + (t->size >> 1);
        for (i = 0; i < 12; i++) {
            model = rand() % 3;
            rk = (TifaRock *)&D_80162978[battle_task_start(tifa_rock_task)];
            rk->pos = t->pos;
            rk->pos.vx += rand() % (half * 2) - half;
            rk->pos.vy = rk->pos.vy - 450 - rand() % (half >> 2);
            rk->pos.vz += rand() % (half * 2) - half;
            rk->vy = -(rand() % 240 + 380);
            rk->fall = rand() % 16 + 24;
            rk->pos.pad = rk->rx = rk->rz = rand() % 4096;
            rk->spin_x = rand() % 180 + 96;
            rk->spin_z = rand() % 200 + 78;
            k = (tifa_rock_scales[model] << 12) / tifa_rock_sizes[model];
            rk->scale = k * (rand() % 5632 + 1280) >> 12;
            rk->model = model;
            n = rand() % 10;
            rk->end = n + 12;
            rk->x1E = n + 6;
        }
    }
    if (t->frame == 89)
        ((TifaThrow *)&D_80162978[battle_task_start(tifa_throw_task)])->target = t->target;
    if (t->frame == 11 || t->frame == 69)
        battle_start_bone_sprites(tifa_attacker);
    if (t->frame >= 82 && t->frame < 88)
        battle_start_bone_sprites(tifa_attacker);
    if (t->frame >= 85 && t->frame < 95)
        D_800FA63C.pos.vy = (t->frame & 1) * 340;
    if (t->frame >= 84 && t->frame < 87) {
        D_801518E4[tifa_attacker].node.pos.vx += tifa_step_x;
        D_801518E4[tifa_attacker].node.pos.vz += tifa_step_z;
    }
    if (t->frame == 82) {
        p = (TifaPiece *)&D_80162978[battle_task_start(tifa_fist_trail_task)];
        p->x1A = 10;
        p->x18 = tifa_next_trail;
        tifa_trails[tifa_next_trail].count = tifa_trails[tifa_next_trail].tail = tifa_trails[tifa_next_trail].head = 0;
        tifa_trails[tifa_next_trail].size = 16;
        if (++tifa_next_trail >= 8)
            tifa_next_trail = 0;
        tifa_trails[tifa_next_trail].count = tifa_trails[tifa_next_trail].tail = tifa_trails[tifa_next_trail].head = 0;
        tifa_trails[tifa_next_trail].size = 16;
        if (++tifa_next_trail >= 8)
            tifa_next_trail = 0;
        tifa_trails[tifa_next_trail].count = tifa_trails[tifa_next_trail].tail = tifa_trails[tifa_next_trail].head = 0;
        tifa_trails[tifa_next_trail].size = 16;
        if (++tifa_next_trail >= 8)
            tifa_next_trail = 0;
    }
    if (t->frame < 16) {
        D_800F5B70.r = D_800F5B70.g = D_800F5B70.b = 0;
        fade = t->frame << 7;
    } else if (t->frame < 117)
        fade = 0x800;
    else
        fade = 0x800 - ((t->frame - 117) << 8);
    if (t->frame >= 125) {
        fade = 0;
        D_800FA63C.pos.vy = 0;
        t->state = -1;
        D_800FAFDC = 0;
    }
    D_800F5B70.fade = fade;
    t->frame++;
}
#else
INCLUDE_ASM("asm/magic/tifa/nonmatchings/tifa", tifa_final_heaven_task);
#endif

/* Queues the hit's request after 5 frames. */
void tifa_hit_request_task(void)
{
    TifaMove *t = (TifaMove *)&D_80162978[D_8015169C];
    BattleHitRequest *r;

    if (t->frame >= 5) {
        r = battle_new_hit_request(7);
        r->x10 = 0x1A;
        r->dest = tifa_tim;
        t->state = -1;
    }
    t->frame++;
}

/* The first target in mask. */
int tifa_first_target(int mask)
{
    int i, n, first;

    for (i = 0, n = 0; i < 10; i++) {
        if (mask >> i & 1 && ++n == 1)
            first = i;
    }
    return first;
}

/* Loads the TIM and the two white pixels, sets the rings. */
void tifa_load(void)
{
    tifa_packets = tifa_tim;
    tifa_sparks = (TifaSpark *)(tifa_packets + 0x9000);
    battle_queue_tim(tifa_tim, 0, 0, 0);
    battle_queue_load_image(&tifa_white_rect, tifa_white_pixels);
    tifa_fan_rim(8, 0x100);
    tifa_circle(32, 0x200, tifa_band_outer);
    tifa_circle(32, 0x180, tifa_band_inner);
}

/* Starts the file's first task and the limit's own (limit 1 to 7). */
void tifa_begin(int targets, int attacker, int limit)
{
    TifaMove *t;

    tifa_flip = (int *)&D_80162978[battle_task_start(tifa_flip_task)];
    switch (limit) {
    case 0:
        break;
    case 1:
        t = (TifaMove *)&D_80162978[battle_task_start(tifa_beat_rush_task)];
        break;
    case 2:
        t = (TifaMove *)&D_80162978[battle_task_start(tifa_somersault)];
        break;
    case 3:
        t = (TifaMove *)&D_80162978[battle_task_start(tifa_waterkick)];
        break;
    case 4:
        t = (TifaMove *)&D_80162978[battle_task_start(tifa_meteodrive)];
        break;
    case 5:
        t = (TifaMove *)&D_80162978[battle_task_start(tifa_dolphin_blow)];
        break;
    case 6:
        t = (TifaMove *)&D_80162978[battle_task_start(tifa_meteor_strike_task)];
        break;
    case 7:
        t = (TifaMove *)&D_80162978[battle_task_start(tifa_final_heaven_task)];
        D_800FAFDC = 1;
        break;
    }
    t->target = tifa_first_target(targets);
    t->level = limit;
    t->x18 = 0;
    tifa_targets = targets;
    tifa_attacker = attacker;
    tifa_next_trail = 0;
}
